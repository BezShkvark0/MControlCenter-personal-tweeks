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

#ifndef MCONTROLCENTER_TEMPERATUREMONITOR_H
#define MCONTROLCENTER_TEMPERATUREMONITOR_H

#include <QStringList>
#include <deque>
#include <optional>

// Average temperature of the CPU cores, for CPUs whose driver reports each core (Intel coretemp)
class CoreTemperature {
public:
    CoreTemperature();
    [[nodiscard]] std::optional<int> average() const;

private:
    QStringList inputFiles;
};

class TemperatureAverage {
public:
    void add(qint64 timeMs, int temp);
    void clear();
    // Average of the readings from the last seconds, once the readings go back that far
    [[nodiscard]] std::optional<double> average(qint64 nowMs, int seconds) const;

private:
    std::deque<std::pair<qint64, int>> readings;
};

#endif //MCONTROLCENTER_TEMPERATUREMONITOR_H
