#include "SensorFile.h"
#include "SensorAlgorithms.h"
#include <fstream>
#include <sstream>

namespace {

template <typename T, std::size_t W>
NamedSensor make(const std::string& name, std::istringstream& in, int lineNo) {
    SensorReadings<T, W> s;
    double v;
    while (in >> v) addReading(s, static_cast<T>(v));
    if (!in.eof())
        throw std::runtime_error("Line " + std::to_string(lineNo) + ": invalid reading value");
    return NamedSensor{name, AnySensor(s)};
}

NamedSensor parseLine(const std::string& line, int lineNo) {
    std::istringstream in(line);
    std::string name, type;
    std::size_t w;
    if (!(in >> name >> type >> w))
        throw std::runtime_error("Line " + std::to_string(lineNo) + ": invalid format");
    if (type == "double" && w == 5) return make<double, 5>(name, in, lineNo);
    if (type == "int" && w == 8)    return make<int, 8>(name, in, lineNo);
    if (type == "float" && w == 6)  return make<float, 6>(name, in, lineNo);
    if (type == "bool" && w == 8)   return make<bool, 8>(name, in, lineNo);
    if (type == "bool" && w == 12)  return make<bool, 12>(name, in, lineNo);
    throw std::runtime_error("Line " + std::to_string(lineNo) + ": unsupported type/window: " +
                             type + " " + std::to_string(w));
}

}  // namespace

std::vector<NamedSensor> loadSensors(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open file " + path);
    std::vector<NamedSensor> result;
    std::string line;
    int n = 0;
    while (std::getline(f, line)) {
        ++n;
        if (line.empty() || line[0] == '#') continue;
        result.push_back(parseLine(line, n));
    }
    return result;
}
