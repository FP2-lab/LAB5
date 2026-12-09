// Lab 5, variant 8: tests for SensorReadings<T, WindowSize>.
#include "SensorAlgorithms.h"
#include "SensorFile.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

static int total = 0, failed = 0;
#define CHECK(...) do { ++total; if (!(__VA_ARGS__)) { ++failed; std::cout << "  [FAIL] " #__VA_ARGS__ "\n"; } \
                        else std::cout << "  [ OK ] " #__VA_ARGS__ "\n"; } while (0)
static bool eq(double a, double b) { return std::fabs(a - b) < 1e-6; }

template <typename S>
static S* findSensor(std::vector<NamedSensor>& v, const std::string& name) {
    for (auto& n : v)
        if (n.name == name) return std::get_if<S>(&n.sensor);
    return nullptr;
}

template <typename F>
static bool throwsRuntime(F f) {
    try { f(); } catch (const std::exception& e) { std::cout << "  caught: " << e.what() << "\n"; return true; }
    return false;
}

int main(int argc, char** argv) {
    std::string path = argc > 1 ? argv[1] : "sensors.txt";
    try {
        std::cout << "=== 1. Loading from file ===\n";
        std::vector<NamedSensor> sensors = loadSensors(path);
        for (auto& n : sensors) {
            std::cout << "  " << n.name << ": ";
            std::visit([](const auto& s) { printReadings(s); }, n.sensor);
        }
        CHECK(sensors.size() == 10);
        CHECK((SensorReadings<double, 5>::getTotalSensorsActive() == 2));
        CHECK((SensorReadings<int, 8>::getTotalSensorsActive() == 2));
        CHECK((SensorReadings<float, 6>::getTotalSensorsActive() == 2));
        CHECK((SensorReadings<bool, 8>::getTotalSensorsActive() == 2));
        CHECK((SensorReadings<bool, 12>::getTotalSensorsActive() == 2));

        std::cout << "=== 2. Sliding window and moving average ===\n";
        auto* room = findSensor<SensorReadings<double, 5>>(sensors, "temp_room");
        CHECK(room != nullptr && room->size() == 5);                 // 7 readings, window = 5
        CHECK(eq(room->at(0), 22.0) && eq(room->latest(), 22.9));    // the oldest two were dropped
        CHECK(eq(computeMovingAverage(*room), 22.4));
        CHECK(eq(computeMovingAverage(*room, 2), 22.75));            // last two: (22.6 + 22.9) / 2
        SensorReadings<int, 3> w;
        for (int i = 1; i <= 5; ++i) w.add(i);
        CHECK(w.size() == 3 && w.at(0) == 3 && w.latest() == 5 && w.full());
        CHECK(eq(computeMovingAverage(w), 4.0));
        CHECK(w.minValue() == 3 && w.maxValue() == 5);

        std::cout << "=== 3. Static members (separate counter per instantiation) ===\n";
        {
            std::size_t before = SensorReadings<double, 5>::getTotalSensorsActive();
            SensorReadings<double, 5> a;
            SensorReadings<double, 5> b(a);                          // copy is counted too
            CHECK(SensorReadings<double, 5>::getTotalSensorsActive() == before + 2);
            CHECK((SensorReadings<int, 8>::getTotalSensorsActive() == 2));   // other types untouched
            SensorReadings<double, 5> c;
            c = a;                                                   // assignment: no new object
            CHECK(SensorReadings<double, 5>::getTotalSensorsActive() == before + 3);
        }
        CHECK((SensorReadings<double, 5>::getTotalSensorsActive() == 2));    // all temporaries destroyed

        std::cout << "=== 4. Specialization <bool, N>: bit-packing ===\n";
        CHECK(sizeof(SensorReadings<bool, 64>) < sizeof(SensorReadings<unsigned char, 64>));
        CHECK((SensorReadings<bool, 64>::kPackedBytes == 8));        // 64 readings = 8 bytes
        CHECK((SensorReadings<bool, 12>::kPackedBytes == 2));        // 12 bits = 2 bytes
        std::cout << "  sizeof(<bool,64>) = " << sizeof(SensorReadings<bool, 64>)
                  << ", sizeof(<unsigned char,64>) = " << sizeof(SensorReadings<unsigned char, 64>) << "\n";
        SensorReadings<bool, 4> m;
        for (bool v : {true, false, true, true, false, false}) m.add(v);     // 6 readings, window = 4
        CHECK(m.size() == 4 && m.at(0) == true && m.at(1) == true && m.at(2) == false && m.at(3) == false);
        CHECK(m.countTrue() == 2 && eq(computeMovingAverage(m), 0.5));
        auto* door = findSensor<SensorReadings<bool, 12>>(sensors, "door_open");
        CHECK(door != nullptr && door->countTrue() == 7 && eq(computeMovingAverage(*door), 7.0 / 12.0));

        std::cout << "=== 5. Friend function addReading ===\n";
        SensorReadings<double, 3> d;
        addReading(d, 5);                                            // int -> double (non-deduced)
        addReading(d, 7.5);
        CHECK(d.size() == 2 && eq(d.at(0), 5.0) && eq(d.latest(), 7.5));
        SensorReadings<bool, 8> b8;
        addReading(b8, true);
        addReading(b8, false);
        CHECK(b8.size() == 2 && b8.at(0) == true && b8.at(1) == false);

        std::cout << "=== 6. Filtering ===\n";
        SensorReadings<double, 5> f;
        for (double v : {20.0, 25.0, 30.0, 35.0, 40.0}) f.add(v);
        auto hot = f.filter([](double v) { return v > 28.0; });
        CHECK(hot.size() == 3 && eq(hot[0], 30.0) && eq(hot[2], 40.0));
        CHECK(f.countIf([](double v) { return v < 30.0; }) == 2);
        CHECK(m.countIf([](bool v) { return v; }) == 2);
        CHECK(m.filter([](bool v) { return !v; }).size() == 2);

        std::cout << "=== 7. printReadings: generic / bool / explicit specialization <8> ===\n";
        {
            std::ostringstream o1, o2, o3;
            SensorReadings<int, 3> g; g.add(1); g.add(2); g.add(3);
            printReadings(g, o1);
            CHECK(o1.str() == "[1, 2, 3] (3/3)\n");
            SensorReadings<bool, 12> b12;
            for (bool v : {true, false, true, true}) b12.add(v);
            printReadings(b12, o2);
            CHECK(o2.str() == "bits=1011 (4/12) packed in 2 byte(s)\n");
            SensorReadings<bool, 8> b8s;
            for (bool v : {true, false, true, true}) b8s.add(v);
            printReadings(b8s, o3);
            CHECK(o3.str() == "bits=1011 (4/8) packed in 1 byte, raw=0x0D\n");
            std::cout << "  " << o1.str() << "  " << o2.str() << "  " << o3.str();
        }

        std::cout << "=== 8. Exceptions ===\n";
        SensorReadings<int, 4> empty;
        CHECK(throwsRuntime([&] { empty.at(0); }));
        CHECK(throwsRuntime([&] { empty.latest(); }));
        CHECK(throwsRuntime([&] { computeMovingAverage(empty); }));
        CHECK(throwsRuntime([&] { loadSensors("no_such_file.txt"); }));
        {
            std::ofstream("bad_sensors.txt") << "x double 7 1 2 3\n";           // unsupported window
            CHECK(throwsRuntime([] { loadSensors("bad_sensors.txt"); }));
            std::ofstream("bad_sensors.txt") << "x int 8 1 abc\n";              // bad reading
            CHECK(throwsRuntime([] { loadSensors("bad_sensors.txt"); }));
            std::remove("bad_sensors.txt");
        }

        std::cout << "\nSummary: " << (total - failed) << "/" << total << " checks passed\n";
        return failed ? 1 : 0;
    } catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
        return 2;
    }
}
