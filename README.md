
# 🚀 Lz77-Huffman-Engine: A Pure C++17 DEFLATE Engine

**Lz77-Huffman-Engine** is a lightweight, zero-dependency, from-scratch implementation of a DEFLATE-style compression engine written entirely in C++17. 

This project demonstrates the fundamental mechanics of modern file compression, combining the dictionary-matching power of LZ77 with the entropy-encoding efficiency of Canonical Huffman Trees.

## ✨ Features

* **Zero Dependencies:** Relies entirely on the C++ Standard Library.
* **Lossless Compression:** Reconstructs original files byte-for-byte perfectly.
* **Optimized LZ77:** Utilizes a 32KB sliding window with a fast hash-chain dictionary search.
* **Canonical Huffman Coding:** Generates deterministic, MSB-first prefix codes for optimal bit-packing.
* **Magic Number Defense:** Automatically intercepts and safely aborts if attempting to compress already-packed formats (e.g., `.jpg`, `.png`, `.zip`, `.gzip`, `.pdf`) to prevent file size inflation.
* **Custom Binary Format (`.dfl`):** Implements a structured block-based file format with embedded metadata.

## 🧠 Architecture & Pipeline

The compression pipeline operates in three distinct phases:

1. **LZ77 Compression (`Lz77Compression.cpp`)**
   Scans the input data using a sliding window. When it finds repeated sequences of bytes, it replaces them with a `<distance, length>` token pointing backward in the file.
2. **Huffman Coding (`HuffmanCoding.cpp`)**
   Calculates the frequency of all literals and LZ77 tokens, building a deterministic tree to assign short binary codes to the most common tokens and longer codes to rare ones.
3. **Bit Packing (`BitPacker.h`)**
   Packs the resulting sequences of `0`s and `1`s directly into bytes (LSB-first) to create the final compressed binary payload.

Decompression is the exact reverse of this pipeline: reading the bitstream, traversing the tree to recreate tokens, and expanding the dictionary matches back into the original file.


## 🛠️ Compilation

Ensure you have a modern C++ compiler that supports C++17.

```bash
# Compile the project using g++
g++ -std=c++17 *.cpp -o my_zipper
```

## 💻 Execution

The command-line interface expects three arguments: the **execution mode**, the **input file**, and the **destination file**.

### Compress a File
```bash
# source.txt file provided for testing
./my_zipper compress source.txt archive.dfl
```

Terminal Output:
```text
[COMPRESS]
Input   : source.txt  (1032 bytes)
Output  : archive.dfl  (409 bytes)
Ratio   : 39.63%  (60.37% saved)
```

### Decompress a File
```bash
# test.dfl file provided for testing
./my_zipper decompress test.dfl unzipped_source.txt
```

Terminal Output:
```text
[DECOMPRESS]
Input    : test.dfl
Output   : unzipped_source.txt
Expected : 1032 bytes
Actual   : 1032 bytes
```

## 🔒 The `.dfl` File Format

This engine writes to a custom binary format structured as follows:

* `[4 bytes]` Magic Number (`DFLT`)
* `[8 bytes]` Original uncompressed size (uint64)
* `[4 bytes]` Number of compressed blocks (uint32)
* **Per Block:**
  * `[4 bytes]` Compressed payload size (uint32)
  * `[N bytes]` Bit-packed payload (Literal/Length tables, Distance tables, Token count, and Huffman-coded token stream).

*** 
