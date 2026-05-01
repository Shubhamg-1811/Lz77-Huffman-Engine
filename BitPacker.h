#ifndef BIT_PACKER_H
#define BIT_PACKER_H

#include <vector>
#include <cstdint>
#include <stdexcept>

struct BitWriter {
    std::vector<uint8_t>& buf;
    uint64_t accum = 0;
    int bits = 0;

    explicit BitWriter(std::vector<uint8_t>& b) : buf(b) {}

    void write(uint64_t val, int n) {
        accum |= (val & ((1ULL << n) - 1)) << bits;
        bits += n;
        while (bits >= 8) {
            buf.push_back(static_cast<uint8_t>(accum));
            accum >>= 8;
            bits -= 8;
        }
    }

    void flush() {
        while (bits > 0) {
            buf.push_back(static_cast<uint8_t>(accum & 0xFF));
            accum >>= 8;
            bits -= 8;
        }
        bits = 0;
    }
};

struct BitReader {
    const uint8_t* src;
    size_t size;
    size_t pos = 0;
    uint64_t accum = 0;
    int bits = 0;

    BitReader(const uint8_t* s, size_t sz) : src(s), size(sz) {}

    void refill() {
        while (bits <= 56 && pos < size) {
            accum |= static_cast<uint64_t>(src[pos++]) << bits;
            bits += 8;
        }
    }

    uint32_t read(int n) {
        refill();
        if (bits < n) {
            throw std::runtime_error("Bit underflow");
        }
        uint32_t val = static_cast<uint32_t>(accum & ((1ULL << n) - 1));
        accum >>= n;
        bits -= n;
        return val;
    }

    uint32_t peek(int n) {
        refill();
        if (bits < n) {
            throw std::runtime_error("Bit underflow (peek)");
        }
        return static_cast<uint32_t>(accum & ((1ULL << n) - 1));
    }

    void consume(int n) {
        accum >>= n;
        bits -= n;
    }
};

#endif