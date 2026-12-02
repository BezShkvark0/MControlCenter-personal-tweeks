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

#include "temperaturemonitor.h"
#include <QDir>
#include <QFile>

namespace {
const QString hwmonPath = "/sys/class/hwmon";
// Longer than the longest averaging time that can be set
const qint64 keptReadingsMs = 10 * 60 * 1000;

QString readText(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromLatin1(file.readAll()).trimmed();
}
}

CoreTemperature::CoreTemperature() {
    QDir hwmonDir(hwmonPath);
    for (const QString &hwmon : hwmonDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QDir dir(hwmonDir.filePath(hwmon));
        if (readText(dir.filePath("name")) != "coretemp")
            continue;
        // Besides "Core N", there is a "Package id N" sensor, which reads like the hottest core
        for (const QString &label : dir.entryList({"temp*_label"}, QDir::Files)) {
            if (readText(dir.filePath(label)).startsWith("Core "))
                inputFiles.append(dir.filePath(QString(label).replace("_label", "_input")));
        }
    }
}

std::optional<int> CoreTemperature::average() const {
    int sum = 0;
    int count = 0;
    for (const QString &file : inputFiles) {
        bool ok = false;
        int milliDegrees = readText(file).toInt(&ok);
        if (ok) {
            sum += milliDegrees;
            count++;
        }
    }
    if (count == 0)
        return std::nullopt;
    return qRound(sum / 1000.0 / count);
}

void TemperatureAverage::add(qint64 timeMs, int temp) {
    readings.emplace_back(timeMs, temp);
    while (readings.front().first < timeMs - keptReadingsMs)
        readings.pop_front();
}

void TemperatureAverage::clear() {
    readings.clear();
}

std::optional<double> TemperatureAverage::average(qint64 nowMs, int seconds) const {
    if (readings.empty() || nowMs - readings.front().first < seconds * 1000)
        return std::nullopt;
    double sum = 0;
    int count = 0;
    for (auto reading = readings.rbegin(); reading != readings.rend() && reading->first > nowMs - seconds * 1000; ++reading) {
        sum += reading->second;
        count++;
    }
    if (count == 0)
        return std::nullopt;
    return sum / count;
}
