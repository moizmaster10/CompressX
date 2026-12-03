PROJECT: CompressX, a Windows desktop file compression app (C++17, Qt 6, CMake, GoogleTest).
Full spec is in docs/SPEC.md. Read ONLY the sections relevant to the current task.

RULES
1. Work in small steps. Every step must leave the project building and tests passing.
2. Be token-efficient: don't re-print files you didn't change, don't write long
   explanations, don't re-read the whole spec, and don't run the full build repeatedly.
   Build once per milestone, and run only the tests for the module you touched.
3. All compression algorithms (RLE, Huffman, LZ77) and DSA structures (MinHeap, LinkedList,
   Stack, Queue, HashTable, Tree) are written from scratch. No zlib/zstd/lz4, and no
   std::priority_queue for Huffman. STL is allowed for glue code (strings, vectors, threads).
4. The core engine (src/core, algorithms, dsa, archive, integrity) must have NO Qt dependency.
5. Archive format is binary, little-endian, fixed-width ints, explicit serialization (no raw
   struct writes), validated lengths, and extraction path sanitization (no ../ traversal).
6. Never fake benchmark numbers or claim a feature works without a passing test.
7. Never mark a feature done if it's a stub. List stubs/limitations in docs/STATUS.md.
8. After each phase: update docs/STATUS.md (done / in progress / not started), then stop and
   wait for my next instruction.
9. Performance targets (20MB<2s, 50MB<5s, 100MB<10s compress) are goals; measure, don't assume.

PERFORMANCE HINTS
- LZ77: hash-chain with bounded chain depth, 64KB window, min match 4.
- Huffman: canonical codes, table-driven decoding, length-limited to 15 bits.
- Blocks: 1 MB default, processed in parallel with a thread pool and a bounded queue.
- Quick Mode: sample the first 4KB of each block to estimate entropy; skip compression if
  entropy > ~7.5 bits/byte; try at most 2 candidates.
- CRC32: slice-by-8 table.

FOLDER LAYOUT
src/{core,algorithms,dsa,archive,integrity,performance,filesystem,workers}, gui/, cli/,
platform/windows/, tests/, docs/