#pragma once
/**
 * @file SensorFile.h
 * @brief Loading sensors from a text file.
 *
 * Line format:  name type window reading1 reading2 ...
 * The window size is a compile-time parameter, so only the combinations listed in
 * AnySensor are supported. Lines starting with '#' are comments.
 */
#include "SensorReadings.h"
#include <string>
#include <variant>
#include <vector>

using AnySensor = std::variant<SensorReadings<double, 5>, SensorReadings<int, 8>,
                               SensorReadings<float, 6>, SensorReadings<bool, 8>,
                               SensorReadings<bool, 12>>;

struct NamedSensor {
    std::string name;
    AnySensor sensor;
};

/// @throws std::runtime_error on a missing file, a bad line or an unsupported type/window.
std::vector<NamedSensor> loadSensors(const std::string& path);
