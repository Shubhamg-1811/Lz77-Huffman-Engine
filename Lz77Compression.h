#ifndef LZ77_COMPRESSION_H
#define LZ77_COMPRESSION_H

#include <vector>
#include <cstdint>
#include <cstddef>

static constexpr int windowSize = 32768;
static constexpr int maxMatchLength = 258;
static constexpr int minMatchLength = 3;

struct Token {
    bool is_literal;
    uint8_t literal;
    uint16_t length;
    uint16_t distance;
};

std::vector<Token> lz77Compress(const uint8_t* data, size_t len);

#endif