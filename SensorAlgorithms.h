#pragma once
/**
 * @file SensorAlgorithms.h
 * @brief Global template functions: addReading (friend), computeMovingAverage, printReadings.
 */
#include "SensorReadings.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>

// ---------- friend functions (direct access to private members) ----------

template <typename T, std::size_t W>
void addReading(SensorReadings<T, W>& s, typename Identity<T>::type value) {
    s.data_[s.head_] = value;
    s.head_ = (s.head_ + 1) % W;
    if (s.count_ < W) ++s.count_;
}

template <std::size_t W>
void addReading(SensorReadings<bool, W>& s, bool value) {
    s.setBit(s.head_, value);
    s.head_ = (s.head_ + 1) % W;
    if (s.count_ < W) ++s.count_;
}

// ---------- computeMovingAverage ----------

/// Average of the last k readings (default: the whole window). For bool - the share of 'true'.
template <typename T, std::size_t W>
double computeMovingAverage(const SensorReadings<T, W>& s, std::size_t k = W) {
    if (s.empty()) throw std::runtime_error("computeMovingAverage: no readings");
    if (k == 0) throw std::invalid_argument("computeMovingAverage: k must be > 0");
    k = std::min(k, s.size());
    double sum = 0.0;
    for (std::size_t i = s.size() - k; i < s.size(); ++i) sum += static_cast<double>(s.at(i));
    return sum / static_cast<double>(k);
}

// ---------- printReadings ----------

/// Generic version: "[1, 2, 3] (3/3)".
template <typename T, std::size_t W>
void printReadings(const SensorReadings<T, W>& s, std::ostream& os = std::cout) {
    os << "[";
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i) os << ", ";
        os << +s.at(i);                      // unary + : char types are printed as numbers
    }
    os << "] (" << s.size() << "/" << W << ")\n";
}

/// Version for SensorReadings<bool, W> (a function template cannot be partially
/// specialized, so this is the overload that plays that role): "bits=1011 (4/12) packed in 2 byte(s)".
template <std::size_t W>
void printReadings(const SensorReadings<bool, W>& s, std::ostream& os = std::cout) {
    os << "bits=";
    for (std::size_t i = 0; i < s.size(); ++i) os << (s.at(i) ? '1' : '0');
    os << " (" << s.size() << "/" << W << ") packed in " << SensorReadings<bool, W>::kPackedBytes
       << " byte(s)\n";
}

/// Explicit (full) specialization for the bool window of exactly 8 readings = one byte.
template <>
inline void printReadings<8>(const SensorReadings<bool, 8>& s, std::ostream& os) {
    os << "bits=";
    for (std::size_t i = 0; i < s.size(); ++i) os << (s.at(i) ? '1' : '0');
    os << " (" << s.size() << "/8) packed in 1 byte, raw=0x";
    std::ios_base::fmtflags f = os.flags();
    char fill = os.fill();
    os << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
       << static_cast<int>(s.rawByte(0));
    os.flags(f);
    os.fill(fill);
    os << "\n";
}
