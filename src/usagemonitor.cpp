/* Copyright (C) 2026  MControlCenter contributors
 *
 * This file is part of MControlCenter.
 *
 * MControlCenter is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * MControlCenter is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with MControlCenter. If not, see <https://www.gnu.org/licenses/>.
 */

#include "usagemonitor.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>

namespace {
const QString pciDevicesPath = "/sys/bus/pci/devices";
// Longer than the longest usage time that can be set
const qint64 keptReadingsMs = 15 * 60 * 1000;
const qint64 slowGpuReadIntervalMs = 20 * 1000;
const int maxGpuFailures = 3;
const int nvmlSuccess = 0;

QString readText(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromLatin1(file.readAll()).trimmed();
}
}

void UsageHistory::add(qint64 startMs, qint64 endMs, int percent) {
    readings.push_back({startMs, endMs, percent});
    while (readings.front().endMs < endMs - keptReadingsMs)
        readings.pop_front();
}

void UsageHistory::clear() {
    readings.clear();
}

bool UsageHistory::isEmpty() const {
    return readings.empty();
}

qint64 UsageHistory::lastEndMs() const {
    return readings.empty() ? 0 : readings.back().endMs;
}

bool UsageHistory::isBusy(int percent, int seconds) const {
    return timeSpentMs(true, percent) >= seconds * 1000;
}

bool UsageHistory::isIdle(int percent, int seconds) const {
    return timeSpentMs(false, percent) >= seconds * 1000;
}

qint64 UsageHistory::timeSpentMs(bool busy, int percent) const {
    qint64 startMs = lastEndMs();
    for (auto reading = readings.rbegin(); reading != readings.rend() && (reading->percent >= percent) == busy; ++reading)
        startMs = reading->startMs;
    return lastEndMs() - startMs;
}

void CpuUsage::update(qint64 nowMs) {
    QFile file("/proc/stat");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    // cpu user nice system idle iowait irq softirq steal guest guest_nice, where guest time is also counted as user
    const QList<QByteArray> fields = file.readLine().simplified().split(' ');
    if (fields.size() < 9 || fields[0] != "cpu")
        return;
    qint64 busyTicks = fields[1].toLongLong() + fields[2].toLongLong() + fields[3].toLongLong()
                       + fields[6].toLongLong() + fields[7].toLongLong() + fields[8].toLongLong();
    qint64 totalTicks = busyTicks + fields[4].toLongLong() + fields[5].toLongLong();
    if (lastMs > 0 && totalTicks > lastTotalTicks) {
        int percent = qRound(100.0 * (busyTicks - lastBusyTicks) / (totalTicks - lastTotalTicks));
        history.add(lastMs, nowMs, std::clamp(percent, 0, 100));
    }
    lastMs = nowMs;
    lastBusyTicks = busyTicks;
    lastTotalTicks = totalTicks;
}

void CpuUsage::clear() {
    history.clear();
    lastMs = 0;
}

bool CpuUsage::isBusy(int percent, int seconds) const {
    return history.isBusy(percent, seconds);
}

bool CpuUsage::isIdle(int percent, int seconds) const {
    return history.isIdle(percent, seconds);
}

GpuUsage::GpuUsage() : nvmlLibrary("nvidia-ml", 1) {
    nvmlPool.setMaxThreadCount(1);

    QDir devices(pciDevicesPath);
    for (const QString &device : devices.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        Gpu gpu;
        gpu.path = devices.filePath(device);
        gpu.busId = device;
        // Display controllers (VGA, 3D and others)
        if (!readText(gpu.path + "/class").startsWith("0x03"))
            continue;
        QString vendor = readText(gpu.path + "/vendor");
        QString driver = QFileInfo(QFileInfo(gpu.path + "/driver").symLinkTarget()).fileName();
        if (vendor == "0x10de" && driver == "nvidia")
            gpu.isNvidia = true;
        else if (vendor != "0x1002" || driver != "amdgpu" || !QFile::exists(gpu.path + "/gpu_busy_percent"))
            continue;
        gpu.canSleep = readText(gpu.path + "/power/control") == "auto";
        gpus.push_back(gpu);
    }

    if (std::ranges::any_of(gpus, &Gpu::isNvidia) && !loadNvml())
        std::erase_if(gpus, [](const Gpu &gpu) { return gpu.isNvidia; });
}

GpuUsage::~GpuUsage() {
    closeNvml();
    nvmlPool.waitForDone();
}

bool GpuUsage::loadNvml() {
    if (!nvmlLibrary.load())
        return false;
    nvmlInit = reinterpret_cast<decltype(nvmlInit)>(nvmlLibrary.resolve("nvmlInit_v2"));
    nvmlShutdown = reinterpret_cast<decltype(nvmlShutdown)>(nvmlLibrary.resolve("nvmlShutdown"));
    nvmlGetHandleByPciBusId = reinterpret_cast<decltype(nvmlGetHandleByPciBusId)>(
            nvmlLibrary.resolve("nvmlDeviceGetHandleByPciBusId_v2"));
    nvmlGetUtilizationRates = reinterpret_cast<decltype(nvmlGetUtilizationRates)>(
            nvmlLibrary.resolve("nvmlDeviceGetUtilizationRates"));
    return nvmlInit && nvmlShutdown && nvmlGetHandleByPciBusId && nvmlGetUtilizationRates;
}

bool GpuUsage::isAvailable() const {
    return std::ranges::any_of(gpus, [](const Gpu &gpu) { return gpu.failures < maxGpuFailures; });
}

void GpuUsage::update(qint64 nowMs, bool frequent) {
    if (!frequent)
        closeNvml();

    for (size_t i = 0; i < gpus.size(); i++) {
        Gpu &gpu = gpus[i];
        if (gpu.failures >= maxGpuFailures || (gpu.isNvidia && isNvmlQueryRunning))
            continue;
        // Reading the usage wakes up a sleeping card, reading its power state doesn't
        QString status = readText(gpu.path + "/power/runtime_status");
        if (status == "suspended") {
            addReading(gpu, nowMs, 0);
            continue;
        }
        if (status == "suspending" || status == "resuming")
            continue;
        if (!frequent && gpu.canSleep && nowMs - gpu.lastReadMs < slowGpuReadIntervalMs)
            continue;
        gpu.lastReadMs = nowMs;
        if (gpu.isNvidia) {
            nvmlQueryGpus.push_back(i);
        } else {
            bool ok = false;
            int percent = readText(gpu.path + "/gpu_busy_percent").toInt(&ok);
            addReading(gpu, nowMs, ok ? std::optional(percent) : std::nullopt);
        }
    }

    if (!nvmlQueryGpus.empty() && !isNvmlQueryRunning)
        queryNvml(nowMs, frequent);
}

void GpuUsage::clear() {
    generation++;
    for (Gpu &gpu : gpus) {
        gpu.history.clear();
        gpu.lastReadMs = 0;
    }
    closeNvml();
}

bool GpuUsage::isBusy(int percent, int seconds) const {
    return std::ranges::any_of(gpus, [=](const Gpu &gpu) {
        return gpu.failures < maxGpuFailures && gpu.history.isBusy(percent, seconds);
    });
}

bool GpuUsage::isIdle(int percent, int seconds) const {
    return std::ranges::all_of(gpus, [=](const Gpu &gpu) {
        return gpu.failures >= maxGpuFailures || gpu.history.isIdle(percent, seconds);
    });
}

void GpuUsage::addReading(Gpu &gpu, qint64 timeMs, std::optional<int> percent) {
    if (!percent.has_value()) {
        gpu.failures++;
        return;
    }
    gpu.failures = 0;
    qint64 startMs = gpu.history.isEmpty() ? timeMs : gpu.history.lastEndMs();
    gpu.history.add(startMs, timeMs, std::clamp(percent.value(), 0, 100));
}

void GpuUsage::queryNvml(qint64 nowMs, bool keepOpen) {
    QStringList busIds;
    for (size_t i : nvmlQueryGpus)
        busIds.append(gpus[i].busId);
    isNvmlQueryRunning = true;
    mayKeepNvmlOpen = mayKeepNvmlOpen || keepOpen;
    int queryGeneration = generation;

    nvmlPool.start([this, busIds, keepOpen, nowMs, queryGeneration] {
        QList<int> percents = nvmlUtilization(busIds, keepOpen);
        QMetaObject::invokeMethod(&nvmlResultContext, [this, percents, nowMs, queryGeneration] {
            for (size_t n = 0; n < nvmlQueryGpus.size() && queryGeneration == generation; n++) {
                std::optional<int> percent = percents[n] >= 0 ? std::optional(percents[n]) : std::nullopt;
                addReading(gpus[nvmlQueryGpus[n]], nowMs, percent);
            }
            nvmlQueryGpus.clear();
            isNvmlQueryRunning = false;
        });
    });
}

void GpuUsage::closeNvml() {
    if (!mayKeepNvmlOpen)
        return;
    mayKeepNvmlOpen = false;
    nvmlPool.start([this] {
        if (isNvmlOpen) {
            nvmlShutdown();
            isNvmlOpen = false;
        }
    });
}

QList<int> GpuUsage::nvmlUtilization(const QStringList &busIds, bool keepOpen) {
    if (!isNvmlOpen)
        isNvmlOpen = nvmlInit() == nvmlSuccess;
    QList<int> percents;
    for (const QString &busId : busIds) {
        void *device = nullptr;
        NvmlUtilization utilization{};
        if (isNvmlOpen && nvmlGetHandleByPciBusId(busId.toLatin1().constData(), &device) == nvmlSuccess
            && nvmlGetUtilizationRates(device, &utilization) == nvmlSuccess)
            percents.append(int(utilization.gpu));
        else
            percents.append(-1);
    }
    if (isNvmlOpen && !keepOpen) {
        nvmlShutdown();
        isNvmlOpen = false;
    }
    return percents;
}
