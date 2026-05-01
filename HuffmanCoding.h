#ifndef HUFFMAN_CODING_H
#define HUFFMAN_CODING_H

#include <vector>
#include <cstdint>
#include <cstddef>
#include "BitPacker.h"
#include "Lz77Compression.h"

std::vector<uint8_t> compressBlock(const uint8_t* data, size_t len);
std::vector<uint8_t> decompressBlock(const uint8_t* data, size_t len);

#endif