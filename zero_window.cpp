// Must NOT compile: WindowSize must be > 0 (static_assert).
#include "../SensorReadings.h"
int main() { SensorReadings<int, 0> s; (void)s; }
