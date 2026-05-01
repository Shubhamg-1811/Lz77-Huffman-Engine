#include "HuffmanCoding.h"
#include <queue>
#include <functional>
#include <algorithm>
#include <stdexcept>
#include <string>

std::vector<int> buildLengths(const std::vector<uint32_t>& freq, int alpha) {
    struct Node { 
        uint64_t w; 
        int sym, l, r; 
    };
    std::vector<Node> nd;
    nd.reserve(alpha*2);

    std::vector<int> syms;
    for (int s = 0; s < alpha; ++s) {
        if (freq[s]) {
            syms.push_back(s);
        }
    }
    while ((int)syms.size() < 2) {
        for (int s = 0; s < alpha && (int)syms.size() < 2; ++s) {
            if (!freq[s]) {
                syms.push_back(s);
            }
        }
    }
    for (int s : syms) {
        nd.push_back({freq[s] ? freq[s] : 1, s, -1, -1});
    }

    auto cmp = [&](int a, int b){ return nd[a].w > nd[b].w; };
    std::priority_queue<int,std::vector<int>,decltype(cmp)> pq(cmp);
    for (int i = 0; i < (int)nd.size(); ++i) {
        pq.push(i);
    }

    while (pq.size() > 1) {
        int a = pq.top(); 
        pq.pop();
        int b = pq.top(); 
        pq.pop();
        int n = (int)nd.size();
        nd.push_back({nd[a].w + nd[b].w, -1, a, b});
        pq.push(n);
    }

    std::vector<int> len(alpha, 0);
    std::function<void(int,int)> dfs = [&](int n, int d) {
        if (nd[n].sym >= 0) { len[nd[n].sym] = std::min(d, 15); return; }
        if (nd[n].l >= 0) dfs(nd[n].l, d+1);
        if (nd[n].r >= 0) dfs(nd[n].r, d+1);
    };
    if (!nd.empty()) {
        dfs((int)nd.size()-1, 0);
    }
    return len;
}

std::vector<uint32_t> makeCodes(const std::vector<int>& len, int alpha) {
    int ml = *std::max_element(len.begin(), len.end());
    std::vector<int> bl(ml+1, 0);
    for (int s = 0; s < alpha; ++s) {
        if (len[s]) {
            bl[len[s]]++;
        }
    }
    std::vector<uint32_t> nc(ml+2, 0);
    uint32_t c = 0;
    for (int b = 1; b <= ml; ++b) { 
        c = (c + bl[b-1]) << 1; 
        nc[b] = c; 
    }

    std::vector<uint32_t> codes(alpha, 0);
    for (int s = 0; s < alpha; ++s) {
        if (len[s]) {
            codes[s] = nc[len[s]]++;
        }
    }
    return codes;
}

static uint32_t revBits(uint32_t v, int n) {
    uint32_t r = 0;
    for (int i = 0; i < n; ++i) { 
        r = (r<<1)|(v&1); 
        v>>=1;
    }
    return r;
}

struct EncTable {
    std::vector<int> len;
    std::vector<uint32_t> code;
    int alpha = 0;

    void build(const std::vector<uint32_t>& freq, int a) {
        alpha = a;
        len = buildLengths(freq, a);
        code = makeCodes(len, a);
    }

    void write(BitWriter& bw, int sym) const {
        bw.write(revBits(code[sym], len[sym]), len[sym]);
    }
};

struct DecTable {
    struct Entry { 
        int16_t sym; 
        int8_t len; 
    };
    std::vector<Entry> table;
    int max_len = 0;

    void build(const std::vector<int>& lens, int alpha) {
        max_len = *std::max_element(lens.begin(), lens.end());
        if (max_len == 0) {
            return;
        }
        auto codes = makeCodes(lens, alpha);
        table.assign(1 << max_len, {-1, -1});

        for (int s = 0; s < alpha; ++s) {
            int L = lens[s];
            if (!L) {
                continue;
            }
            uint32_t rc = revBits(codes[s], L);
            int ext = max_len - L;
            for (int e = 0; e < (1<<ext); ++e) {
                uint32_t idx = rc | ((uint32_t)e << L);
                table[idx] = {(int16_t)s, (int8_t)L};
            }
        }
    }

    int decode(BitReader& br) const {
        uint32_t bits = br.peek(max_len);
        auto& e = table[bits];
        if (e.sym < 0) {
            throw std::runtime_error("Bad Huffman code during decode");
        }
        br.consume(e.len);
        return e.sym;
    }
};

struct LenInfo  { 
    int code, extra, base; 
};

struct DistInfo { 
    int code, extra, base; 
};

static const LenInfo lengthTable[29] = {
    {257,0,3}, {258,0,4}, {259,0,5}, {260,0,6}, {261,0,7}, {262,0,8}, {263,0,9},
    {264,0,10}, {265,1,11}, {266,1,13}, {267,1,15}, {268,1,17}, {269,2,19},
    {270,2,23}, {271,2,27}, {272,2,31}, {273,3,35}, {274,3,43}, {275,3,51},
    {276,3,59}, {277,4,67}, {278,4,83}, {279,4,99}, {280,4,115}, {281,5,131},
    {282,5,163}, {283,5,195}, {284,5,227}, {285,0,258}
};
static const DistInfo distanceTable[30] = {
    {0,0,1}, {1,0,2}, {2,0,3}, {3,0,4}, {4,1,5}, {5,1,7}, {6,2,9}, {7,2,13},
    {8,3,17}, {9,3,25}, {10,4,33}, {11,4,49}, {12,5,65}, {13,5,97}, {14,6,129},
    {15,6,193}, {16,7,257}, {17,7,385}, {18,8,513}, {19,8,769}, {20,9,1025},
    {21,9,1537}, {22,10,2049}, {23,10,3073}, {24,11,4097}, {25,11,6145},
    {26,12,8193}, {27,12,12289}, {28,13,16385}, {29,13,24577}
};

static LenInfo lenCode(int l) {
    for (int i = 28; i >= 0; --i) {
        if (l >= lengthTable[i].base) {
            return lengthTable[i];
        }
    }
    return lengthTable[0];
}
static DistInfo distCode(int d) {
    for (int i = 29; i >= 0; --i) {
        if (d >= distanceTable[i].base) {
            return distanceTable[i];
        }
    }
    return distanceTable[0];
}

std::vector<uint8_t> compressBlock(const uint8_t* data, size_t len) {
    auto tokens = lz77Compress(data, len);
    const int LL = 286, DD = 30;
    std::vector<uint32_t> lf(LL, 0), df(DD, 0);
    for (auto& t : tokens) {
        if (t.is_literal) {
            lf[t.literal]++;
        }
        else { 
            lf[lenCode(t.length).code]++; 
            df[distCode(t.distance).code]++; 
        }
    }
    lf[256]++;

    EncTable le, de;
    le.build(lf, LL);
    de.build(df, DD);

    std::vector<uint8_t> out;
    BitWriter bw(out);
    bw.write(LL, 12);
    for (int s = 0; s < LL; ++s) {
        bw.write(le.len[s], 4);
    }
    bw.write(DD, 12);
    for (int s = 0; s < DD; ++s) {
        bw.write(de.len[s], 4);
    }
    bw.write((uint32_t)tokens.size(), 32);

    for (auto& t : tokens) {
        if (t.is_literal) {
            le.write(bw, t.literal);
        } 
        else {
            auto li = lenCode(t.length);
            le.write(bw, li.code);
            if (li.extra) {
                bw.write(t.length - li.base, li.extra);
            }
            auto di = distCode(t.distance);
            de.write(bw, di.code);
            if (di.extra) {
                bw.write(t.distance - di.base, di.extra);
            }
        }
    }
    le.write(bw, 256);
    bw.flush();
    return out;
}

std::vector<uint8_t> decompressBlock(const uint8_t* data, size_t len) {
    BitReader br(data, len);
    int ll_a = (int)br.read(12);
    std::vector<int> ll_l(ll_a);
    for (int s = 0; s < ll_a; ++s) {
        ll_l[s] = (int)br.read(4);
    }

    int d_a = (int)br.read(12);
    std::vector<int> d_l(d_a);
    for (int s = 0; s < d_a; ++s) {
        d_l[s] = (int)br.read(4);
    }

    uint32_t tc = br.read(32);
    DecTable ll_dec, d_dec;
    ll_dec.build(ll_l, ll_a);
    d_dec.build(d_l, d_a);
    std::vector<uint8_t> out;
    out.reserve(tc*2);

    for (;;) {
        int sym = ll_dec.decode(br);
        if (sym == 256) {
            break;
        }
        if (sym < 256) {
            out.push_back((uint8_t)sym);
        } 
        else {
            int idx = sym - 257;
            if (idx < 0 || idx > 28) {
                throw std::runtime_error("Bad length sym " + std::to_string(sym));
            }
            const auto& li = lengthTable[idx];
            int length = li.base + (li.extra ? (int)br.read(li.extra) : 0);
            int dsym = d_dec.decode(br);
            if (dsym < 0 || dsym >= 30) {
                throw std::runtime_error("Bad dist sym " + std::to_string(dsym));
            }
            const auto& di = distanceTable[dsym];
            int dist = di.base + (di.extra ? (int)br.read(di.extra) : 0);
            if (dist > (int)out.size()) {
                throw std::runtime_error("Back-ref past start");
            }
            size_t base = out.size() - dist;
            for (int k = 0; k < length; ++k) {
                out.push_back(out[base + k]);
            }
        }
    }

    return out;
}