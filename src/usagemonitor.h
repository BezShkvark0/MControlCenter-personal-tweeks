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

#ifndef MCONTROLCENTER_USAGEMONITOR_H
#define MCONTROLCENTER_USAGEMONITOR_H

#include <QLibrary>
#include <QObject>
#include <QStringList>
#include <QThreadPool>
#include <deque>
#include <optional>
#include <vector>

// Usage readings, each covering the time since the previous one
class UsageHistory {
public:
    void add(qint64 startMs, qint64 endMs, int percent);
    void clear();
    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] qint64 lastEndMs() const;
    // At or above percent for at least the last seconds
    [[nodiscard]] bool isBusy(int percent, int seconds) const;
    // Below percent for at least the last seconds
    [[nodiscard]] bool isIdle(int percent, int seconds) const;

private:
    struct Reading {
        qint64 startMs;
        qint64 endMs;
        int percent;
    };
    std::deque<Reading> readings;

    [[nodiscard]] qint64 timeSpentMs(bool busy, int percent) const;
};

// Usage of all CPU cores together
class CpuUsage {
public:
    void update(qint64 nowMs);
    void clear();
    [[nodiscard]] bool isBusy(int percent, int seconds) const;
    [[nodiscard]] bool isIdle(int percent, int seconds) const;

private:
    UsageHistory history;
    qint64 lastMs = 0;
    qint64 lastBusyTicks = 0;
    qint64 lastTotalTicks = 0;
};

// Usage of NVIDIA and AMD graphics cards, read without waking up a sleeping card
class GpuUsage {
public:
    GpuUsage();
    ~GpuUsage();
    GpuUsage(const GpuUsage &) = delete;
    GpuUsage &operator=(const GpuUsage &) = delete;

    [[nodiscard]] bool isAvailable() const;
    // Unless frequent, an awake card that is able to sleep is only read every 20 seconds, so that the readings
    // don't keep it awake
    void update(qint64 nowMs, bool frequent);
    void clear();
    // Any card
    [[nodiscard]] bool isBusy(int percent, int seconds) const;
    // All cards
    [[nodiscard]] bool isIdle(int percent, int seconds) const;

private:
    struct Gpu {
        QString path;
        QString busId;
        bool isNvidia = false;
        bool canSleep = false;
        int failures = 0;
        qint64 lastReadMs = 0;
        UsageHistory history;
    };
    std::vector<Gpu> gpus;

    // NVML calls run in nvmlPool, one at a time, as they can take a second while the card gets ready
    struct NvmlUtilization {
        unsigned int gpu;
        unsigned int memory;
    };
    QLibrary nvmlLibrary;
    int (*nvmlInit)() = nullptr;
    int (*nvmlShutdown)() = nullptr;
    int (*nvmlGetHandleByPciBusId)(const char *busId, void **device) = nullptr;
    int (*nvmlGetUtilizationRates)(void *device, NvmlUtilization *utilization) = nullptr;
    bool isNvmlOpen = false;
    QThreadPool nvmlPool;
    QObject nvmlResultContext;
    std::vector<size_t> nvmlQueryGpus;
    bool isNvmlQueryRunning = false;
    bool mayKeepNvmlOpen = false;
    int generation = 0;

    [[nodiscard]] bool loadNvml();
    void addReading(Gpu &gpu, qint64 timeMs, std::optional<int> percent);
    void queryNvml(qint64 nowMs, bool keepOpen);
    void closeNvml();
    [[nodiscard]] QList<int> nvmlUtilization(const QStringList &busIds, bool keepOpen);
};

#endif //MCONTROLCENTER_USAGEMONITOR_H
