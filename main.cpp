#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <vector>
#include <string>
#include <stdexcept>

#include "Lz77Compression.h"
#include "HuffmanCoding.h"
#include "BitPacker.h"

static constexpr size_t blockSize = 65536;
static const uint8_t magic[4] = {'D','F','L','T'};

bool isAlreadyCompressed(const std::vector<uint8_t>& content) {
    if (content.size() < 4) {
        return false;
    }

    auto b0 = content[0];
    auto b1 = content[1];
    auto b2 = content[2];
    auto b3 = content[3];

    // JPEG 
    if (b0 == 0xFF && b1 == 0xD8 && b2 == 0xFF) {
        return true;
    }
    // PNG
    if (b0 == 0x89 && b1 == 0x50 && b2 == 0x4E && b3 == 0x47) {
        return true;
    }
    // ZIP / APK / JAR / DOCX
    if (b0 == 'P' && b1 == 'K' && b2 == 0x03 && b3 == 0x04) {
        return true;
    }
    // GZIP 
    if (b0 == 0x1F && b1 == 0x8B) {
        return true;
    }
    // PDF
    if (b0 == '%' && b1 == 'P' && b2 == 'D' && b3 == 'F') {
        return true;
    }

    return false;
}

void compressFile(const std::string& src, const std::string& dst) {
    std::ifstream fin(src, std::ios::binary);
    if (!fin) {
        throw std::runtime_error("Cannot open: " + src);
    }
    std::vector<uint8_t> input(std::istreambuf_iterator<char>(fin), {});
    fin.close();

    if (isAlreadyCompressed(input)) {
        std::cout << "\n[ABORTED]\n"
                  << "File '" << src << "' is already a compressed format.\n"
                  << "Compressing it further would only increase its size.\n\n";
        return; 
    }

    std::ofstream fout(dst, std::ios::binary);
    if (!fout) {
        throw std::runtime_error("Cannot create: " + dst);
    }
    fout.write((char*)magic, 4);
    uint64_t orig = input.size();
    fout.write((char*)&orig, 8);

    std::vector<std::vector<uint8_t>> blocks;
    for (size_t off=0; off<input.size() || blocks.empty(); ) {
        size_t blen = std::min(blockSize, input.size() - off);
        blocks.push_back(compressBlock(input.data() + off, blen));
        off += blen;
        if (input.empty()) {
            break;
        }
    }

    uint32_t nb = (uint32_t)blocks.size();
    fout.write((char*)&nb, 4);
    for (auto& b : blocks) {
        uint32_t sz = (uint32_t)b.size();
        fout.write((char*)&sz, 4);
        fout.write((char*)b.data(), sz);
    }
    fout.close();

    uintmax_t cs = std::filesystem::file_size(dst);
    std::cout << "\n[COMPRESS]\n"
              << "Input   : " << src  << "  (" << orig << " bytes)\n"
              << "Output  : " << dst  << "  (" << cs   << " bytes)\n"
              << "Ratio   : " << (100.0*cs/(orig?orig:1)) << "%  ("
              << (100.0*(1.0-(double)cs/(orig?orig:1))) << "% saved)\n";
}

void decompressFile(const std::string& src, const std::string& dst) {
    std::ifstream fin(src, std::ios::binary);
    if (!fin) {
        throw std::runtime_error("Cannot open: " + src);
    }
    uint8_t magic[4]; fin.read((char*)magic, 4);
    if (memcmp(magic, magic, 4)) {
        throw std::runtime_error("Not a .dfl file");
    }
    uint64_t orig; fin.read((char*)&orig, 8);
    uint32_t nb;   fin.read((char*)&nb, 4);
    std::ofstream fout(dst, std::ios::binary);
    if (!fout) {
        throw std::runtime_error("Cannot create: " + dst);
    }

    for (uint32_t b=0; b<nb; ++b) {
        uint32_t sz; fin.read((char*)&sz, 4);
        std::vector<uint8_t> blk(sz);
        fin.read((char*)blk.data(), sz);
        auto out = decompressBlock(blk.data(), sz);
        fout.write((char*)out.data(), out.size());
    }
    fout.close(); fin.close();

    uintmax_t actual = std::filesystem::file_size(dst);
    std::cout << "\n[DECOMPRESS]\n"
              << "Input    : " << src << "\n" << "Output   : " << dst << "\n"
              << "Expected : " << orig   << " bytes\n" << "Actual   : " << actual << " bytes\n";
    if (actual != orig) {
        std::cerr << "  *** WARNING: size mismatch! ***\n";
    }
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage:\n"
                  << "  " << argv[0] << " compress   <input>      <output.dfl>\n"
                  << "  " << argv[0] << " decompress <input.dfl>  <output>\n";
        return 1;
    }
    try {
        std::string mode = argv[1];
        if (mode == "compress") {
            compressFile(argv[2], argv[3]);
        } 
        else if (mode == "decompress") {
            decompressFile(argv[2], argv[3]);
        } 
        else {
            std::cerr << "Unknown mode: " << mode << "\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}