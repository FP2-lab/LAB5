// Must NOT compile: T is not an arithmetic type (static_assert).
#include "../SensorReadings.h"
#include <string>
int main() { SensorReadings<std::string, 5> s; (void)s; }
