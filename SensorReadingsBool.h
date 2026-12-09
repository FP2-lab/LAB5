#pragma once
/**
 * @file SensorReadingsBool.h
 * @brief Partial specialization SensorReadings<bool, WindowSize> with bit-packing.
 *        Included at the end of SensorReadings.h.
 */
#include "SensorReadings.h"

/**
 * @brief Boolean sensors (e.g. motion): one reading takes 1 bit instead of 1 byte.
 *        The window is stored in (WindowSize + 7) / 8 bytes.
 */
template <std::size_t WindowSize>
class SensorReadings<bool, WindowSize> {
    static_assert(WindowSize > 0, "SensorReadings<bool, WindowSize>: WindowSize must be > 0");

public:
    using value_type = bool;
    static constexpr std::size_t kPackedBytes = (WindowSize + 7) / 8;

    SensorReadings() : bits_(), head_(0), count_(0) { ++totalSensorsActive_; }

    SensorReadings(const SensorReadings& o) : bits_(), head_(o.head_), count_(o.count_) {
        std::copy(o.bits_, o.bits_ + kPackedBytes, bits_);
        ++totalSensorsActive_;
    }

    SensorReadings& operator=(const SensorReadings& o) {
        if (this != &o) {
            std::copy(o.bits_, o.bits_ + kPackedBytes, bits_);
            head_ = o.head_;
            count_ = o.count_;
        }
        return *this;
    }

    ~SensorReadings() { --totalSensorsActive_; }

    void add(bool value) {
        setBit(head_, value);
        head_ = (head_ + 1) % WindowSize;
        if (count_ < WindowSize) ++count_;
    }

    bool at(std::size_t i) const {
        if (i >= count_) throw std::out_of_range("SensorReadings<bool>::at: index out of range");
        return getBit((oldest() + i) % WindowSize);
    }

    bool latest() const {
        if (count_ == 0) throw std::out_of_range("SensorReadings<bool>::latest: window is empty");
        return at(count_ - 1);
    }

    /// Number of 'true' readings in the window.
    std::size_t countTrue() const {
        std::size_t n = 0;
        for (std::size_t i = 0; i < count_; ++i)
            if (at(i)) ++n;
        return n;
    }

    template <typename Pred>
    std::vector<bool> filter(Pred p) const {
        std::vector<bool> r;
        for (std::size_t i = 0; i < count_; ++i) {
            bool v = at(i);
            if (p(v)) r.push_back(v);
        }
        return r;
    }

    template <typename Pred>
    std::size_t countIf(Pred p) const {
        std::size_t n = 0;
        for (std::size_t i = 0; i < count_; ++i)
            if (p(at(i))) ++n;
        return n;
    }

    /// Raw storage byte (bits in ring-buffer order), used by printReadings<8>.
    unsigned char rawByte(std::size_t i) const {
        if (i >= kPackedBytes) throw std::out_of_range("SensorReadings<bool>::rawByte: index out of range");
        return bits_[i];
    }

    std::size_t size() const { return count_; }
    static constexpr std::size_t capacity() { return WindowSize; }
    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == WindowSize; }
    void clear() { head_ = 0; count_ = 0; }

    static std::size_t getTotalSensorsActive() { return totalSensorsActive_; }

    template <std::size_t V>
    friend void addReading(SensorReadings<bool, V>& s, bool value);

private:
    std::size_t oldest() const { return (head_ + WindowSize - count_) % WindowSize; }

    bool getBit(std::size_t pos) const { return ((bits_[pos / 8] >> (pos % 8)) & 1u) != 0; }
    void setBit(std::size_t pos, bool v) {
        if (v) bits_[pos / 8] = static_cast<unsigned char>(bits_[pos / 8] | (1u << (pos % 8)));
        else   bits_[pos / 8] = static_cast<unsigned char>(bits_[pos / 8] & ~(1u << (pos % 8)));
    }

    unsigned char bits_[kPackedBytes];
    std::size_t head_;
    std::size_t count_;

    static inline std::size_t totalSensorsActive_ = 0;
};
