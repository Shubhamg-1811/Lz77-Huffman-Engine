#include "Lz77Compression.h"
#include <algorithm>

std::vector<Token> lz77Compress(const uint8_t* data, size_t len) {
    std::vector<Token> tokens;
    tokens.reserve(len);

    std::vector<int> head(65536, -1);
    std::vector<int> prev(len, -1);

    auto hash3 = [&](size_t i) -> int {
        if (i + 2 >= len) {
            return 0;
        }
        uint32_t h = (uint32_t)data[i] | ((uint32_t)data[i+1] << 8) | ((uint32_t)data[i+2] << 16);
        h ^= h >> 10;
        h *= 0x9E3779B1u;
        return (int)((h >> 16) & 0xFFFF);
    };

    size_t i = 0;
    while (i < len) {
        if (i + minMatchLength > len) {
            tokens.push_back({true, data[i], 0, 0});
            ++i;
            continue;
        }
        int h = hash3(i);
        int pos = head[h];
        prev[i] = head[h];
        head[h] = (int)i;
        int best_len = minMatchLength - 1;
        int best_dist = 0;

        for (int chain = 256; pos >= 0 && chain-- > 0; pos = prev[pos]) {
            int dist = (int)i - pos;
            if (dist > windowSize) {
                break;
            }
            int mlim = (int)std::min((size_t)maxMatchLength, len - i);
            int mlen = 0;
            while (mlen < mlim && data[pos + mlen] == data[i + mlen]) {
                ++mlen;
            }
            if (mlen > best_len) {
                best_len = mlen;
                best_dist = dist;
                if (best_len == maxMatchLength) {
                    break;
                }
            }
        }

        if (best_len >= minMatchLength) {
            tokens.push_back({false, 0, (uint16_t)best_len, (uint16_t)best_dist});
            for (int k = 1; k < best_len; ++k) {
                int hk = hash3(i + k);
                prev[i + k] = head[hk];
                head[hk] = (int)(i + k);
            }
            i += best_len;
        } 
        else {
            tokens.push_back({true, data[i], 0, 0});
            ++i;
        }
    }
    return tokens;
}