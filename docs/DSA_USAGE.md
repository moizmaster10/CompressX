# CompressX: Data Structures & Algorithms Usage

## 1. Summary Table

| Structure / Algorithm | Source File | Used In (`file: function`) | Purpose | Time | Space | Test File |
|---|---|---|---|---|---|---|
| Arrays / `std::vector` buffers | `src/algorithms/huffman.cpp`, `src/core/file_analyzer.cpp` | `HuffmanCompressor::compress`, `FileAnalyzer::analyze`, `ArchiveWriter::write_archive` | 256-entry frequency histograms, 1 MB block buffers | $O(1)$ index | $O(1)$ / $O(B)$ | `tests/test_algorithms.cpp`, `tests/test_adaptive.cpp` |
| `MinHeap<T>` | `src/dsa/min_heap.hpp` | `src/algorithms/huffman.cpp: HuffmanCompressor::compress` | Extract two lowest-frequency nodes for Huffman tree | $O(\log k)$ push/pop | $O(k)$ | `tests/test_dsa.cpp`, `tests/test_algorithms.cpp` |
| `BinaryTreeNode<T>` | `src/dsa/tree.hpp` | `src/algorithms/huffman.cpp: compute_depths`, `destroy_tree` | Represent and free Huffman code tree | $O(k)$ traversal | $O(k)$ | `tests/test_dsa.cpp`, `tests/test_algorithms.cpp` |
| `Stack<T>` | `src/dsa/stack.hpp` | `src/filesystem/dir_walker.cpp: walk_inputs` | Iterative DFS directory traversal | $O(1)$ push/pop | $O(D)$ depth | `tests/test_dsa.cpp`, `tests/test_archive.cpp` |
| `BoundedQueue<T>` | `src/dsa/queue.hpp` | `src/performance/thread_pool.hpp: ThreadPool::submit` / `worker_loop` | Thread-safe bounded producer-consumer task queue | $O(1)$ locked | $O(\text{cap})$ | `tests/test_dsa.cpp`, `tests/test_adaptive.cpp` |
| `LinkedList<T>` | `src/dsa/linked_list.hpp` | `src/algorithms/lz77.cpp: Lz77LinkedListCompressor::compress` | Sliding-window position list for comparison | $O(1)$ push/pop | $O(W)$ | `tests/test_dsa.cpp`, `tests/test_algorithms.cpp` |
| `std::deque` / `std::unordered_map` | `src/archive/archive_writer.cpp`, `gui/archive_browser.cpp` | `ArchiveWriter::write_archive`, `ArchiveReader::process_file`, `ArchiveBrowser::setArchive` | Ordered in-flight futures; GUI folder node lookup | $O(1)$ avg | $O(P)$ / $O(F)$ | `tests/test_archive.cpp` |
| Canonical Huffman (15-bit) | `src/algorithms/huffman.cpp` | `HuffmanCompressor::compress` / `decompress` | Entropy coding + $2^{15}$ lookup-table decode | $O(n + k \log k)$ enc, $O(m)$ dec | $O(n + 2^{15})$ | `tests/test_algorithms.cpp` |
| LZ77 Hash-Chain | `src/algorithms/lz77.cpp` | `Lz77Compressor::compress` / `decompress` | 64 KB sliding-window match finding (`depth <= 64`) | $O(n \cdot D)$ worst | $O(W)$ | `tests/test_algorithms.cpp` |
| RLE | `src/algorithms/rle.cpp` | `RleCompressor::compress` / `decompress` | Control-byte literal/repeat run encoding | $O(n)$ | $O(n)$ | `tests/test_algorithms.cpp` |
| CRC-32 (Slice-by-8) | `src/integrity/crc32.cpp` | `ArchiveWriter::write_archive`, `ArchiveReader::process_file`, `ReedSolomon` tests | 8-bytes/iter integrity checksums | $O(n)$ | $O(1)$ (8 KB table) | `tests/test_archive.cpp` |
| Entropy & Repetition | `src/core/file_analyzer.cpp` | `FileAnalyzer::analyze`, `AdaptiveSelector::select_and_compress` | 4 KB sample Shannon entropy & magic detection | $O(\min(n, 4096))$ | $O(1)$ | `tests/test_adaptive.cpp` |
| Reed-Solomon GF($2^8$) | `src/integrity/reed_solomon.cpp`, `recovery_manager.cpp` | `RecoveryManager::build_section`, `ArchiveReader::try_recover_block` | Cauchy parity + Gaussian-elimination erasure recovery | $O(k \cdot m \cdot S)$ enc, $O(k^3 + k^2 S)$ dec | $O(m \cdot S + k^2)$ | `tests/test_recovery.cpp` |
| `std::sort` & Bit/LE I/O | `src/algorithms/huffman.cpp`, `src/archive/binary_io.hpp` | `assign_canonical_codes`, `walk_inputs`, `ArchiveWriter` / `ArchiveReader` | Canonical order, deterministic walk, MSB bitstream & LE I/O | $O(n \log n)$ sort, $O(1)$ I/O | $O(1)$ | `tests/test_algorithms.cpp`, `tests/test_archive.cpp` |

---

## 2. Detailed Breakdown

### Arrays & Fixed Buffers
- **What**: Fixed `std::array<uint64_t, 256>` / `std::array<uint32_t, 256>` histograms and `std::vector<uint8_t>` 1 MB block buffers.
- **Notes**: Direct byte-indexed lookup (`freq[data[i]]`) with zero hashing overhead.
- **Used in**: `HuffmanCompressor::compress`, `FileAnalyzer::analyze`, `ArchiveWriter::write_archive`.
- **Why chosen**: $O(1)$ cache-local indexing beats map/tree frequency counters for 8-bit alphabets.
- **Complexity**: $O(1)$ per byte access, $O(256)$ histogram space.
- **Tests**: `tests/test_algorithms.cpp` (`AllStandardRoundTrips`), `tests/test_adaptive.cpp` (`DetectsMagicAndEntropy`).

### `MinHeap<T, Compare>` (`src/dsa/min_heap.hpp`)
- **What**: Array-backed binary min-heap supporting `push`, `pop`, `top`, `extract_min`.
- **Notes**: Contiguous `std::vector<T>` with `sift_up` and `sift_down`; custom comparator `HuffNodeCmp` breaks frequency ties by `min_sym`.
- **Used in**: `HuffmanCompressor::compress` (`src/algorithms/huffman.cpp`) to repeatedly extract the two lowest-frequency nodes.
- **Why chosen**: Required by project rules (no `std::priority_queue`) and faster than $O(k^2)$ linear scans.
- **Complexity**: $O(\log k)$ `push`/`extract_min`, $O(1)$ `top`, $O(k)$ space ($k \le 256$).
- **Tests**: `tests/test_dsa.cpp` (`MinHeapTest.PushPopOrderAndExceptions`), `tests/test_algorithms.cpp`.

### `BinaryTreeNode<T>` (`src/dsa/tree.hpp`)
- **What**: Heap-allocated binary tree node (`value`, `left`, `right`) with `destroy_tree`.
- **Notes**: Recursive `compute_depths` walks leaves to record bit lengths; `destroy_tree` frees nodes post-order.
- **Used in**: `HuffmanCompressor::compress` (`HuffNode = BinaryTreeNode<HuffEntry>`).
- **Why chosen**: Models variable-length prefix trees directly without pointer-array indirection.
- **Complexity**: $O(k)$ traversal/destruction, $O(h)$ stack space.
- **Tests**: `tests/test_dsa.cpp` (`TreeTest.SizeHeightAndTraversals`), `tests/test_algorithms.cpp`.

### `Stack<T>` (`src/dsa/stack.hpp`)
- **What**: `std::vector`-backed LIFO stack (`push`, `pop`, `top`).
- **Notes**: Stores `StackItem { disk_path, base_dir }`; children are sorted and pushed in reverse for deterministic order.
- **Used in**: `walk_inputs` (`src/filesystem/dir_walker.cpp`) for iterative directory traversal.
- **Why chosen**: Prevents call-stack overflow on deeply nested directory trees.
- **Complexity**: $O(1)$ amortized `push`, $O(1)$ `pop`/`top`, $O(D)$ space for max depth $D$.
- **Tests**: `tests/test_dsa.cpp` (`StackTest.LifoBehavior`), `tests/test_archive.cpp` (`RoundTripMixedFolderByteForByte`).

### `BoundedQueue<T>` (`src/dsa/queue.hpp`)
- **What**: Thread-safe fixed-capacity circular buffer using `std::mutex` and two `std::condition_variable`s (`not_full_`, `not_empty_`).
- **Notes**: Blocks producers when full (`capacity = threads * 4`) and wakes all waiters on `close()`.
- **Used in**: `ThreadPool` (`src/performance/thread_pool.hpp`), backing parallel block compression in `ArchiveWriter::write_archive` and parallel decompression in `ArchiveReader::process_file`.
- **Why chosen**: Prevents unbounded RAM growth when reading multi-GB files faster than workers compress.
- **Complexity**: $O(1)$ `push`/`pop` under lock, $O(\text{capacity})$ space.
- **Tests**: `tests/test_dsa.cpp` (`BoundedQueueTest.MultiThreadedProducerConsumer`), `tests/test_adaptive.cpp` (`ParallelTasksAndReport`).

### `LinkedList<T>` (`src/dsa/linked_list.hpp`)
- **What**: Doubly-linked list with `push_back`, `pop_front`, `erase(Node*)`, `head()`, `tail()`.
- **Notes**: Maintains `head_`, `tail_`, and `size_` for $O(1)$ sliding-window eviction.
- **Used in**: `Lz77LinkedListCompressor::compress` (`src/algorithms/lz77.cpp`) to store recent window positions ($W = 4096$).
- **Why chosen**: Serves as the explicit $O(n \cdot W)$ baseline against the hash-chain LZ77 implementation.
- **Complexity**: $O(1)$ insert/evict, $O(W)$ scan per byte, $O(W)$ space.
- **Tests**: `tests/test_dsa.cpp` (`LinkedListTest.PushPopEraseAndMove`), `tests/test_algorithms.cpp` (`Lz77LinkedListComparisonRoundTrips`).

### `std::deque` & `std::unordered_map`
- **What**: STL deque for sliding-window `std::future` ordering and hash map for GUI folder tree construction.
- **Used in**: `ArchiveWriter::write_archive` & `ArchiveReader::process_file` (`std::deque<std::future<...>>` capped at `2 * threads` for ordered output); `ArchiveBrowser::setArchive` (`gui/archive_browser.cpp`).
- **Complexity**: $O(1)$ deque push/pop, $O(1)$ avg map lookup.
- **Tests**: `tests/test_archive.cpp`.

### Canonical Huffman (`src/algorithms/huffman.cpp`)
- **What**: Length-limited (15-bit) canonical Huffman encoder and $2^{15}$-entry table-driven decoder.
- **Notes**: `enforce_max_length` clamps depths $> 15$ and rebalances the Kraft sum $\sum 2^{15 - L_i} = 2^{15}$; `assign_canonical_codes` sorts by `(len, sym)` and assigns sequential codes. Decoder peeks 15 bits into a 32,768-entry table for single-lookup symbol+length decoding.
- **Used in**: `HuffmanCompressor`, `AdaptiveSelector`.
- **Complexity**: $O(n + k \log k)$ encode; $O(m + 2^{15})$ decode ($O(1)$ per symbol).
- **Tests**: `tests/test_algorithms.cpp` (`AllStandardRoundTrips`, `CorruptInputRejectedGracefully`).

### LZ77 Hash-Chain (`src/algorithms/lz77.cpp`)
- **What**: 64 KB sliding-window (`65535`) compressor with 4-byte minimum match and 8-token flag-byte framing.
- **Notes**: `head[65536]` + `prev[65536]` chain positions sharing a 4-byte Knuth multiplicative hash (`hash4`), bounded to `kMaxChainDepth = 64` (greedy matching, no lazy matching).
- **Used in**: `Lz77Compressor`, `AdaptiveSelector`.
- **Why chosen**: Avoids $O(W)$ brute-force window scans while bounding worst-case CPU per byte.
- **Complexity**: $O(n \cdot D)$ worst-case ($D = 64$), $O(W)$ space.
- **Tests**: `tests/test_algorithms.cpp` (`AllStandardRoundTrips`, `CorruptInputRejectedGracefully`).

### RLE (`src/algorithms/rle.cpp`)
- **What**: Byte-aligned run-length encoder (`0..127` literal runs, `128..255` repeat runs of `3..130`).
- **Used in**: `RleCompressor`, `AdaptiveSelector`.
- **Complexity**: $O(n)$ time, $O(n)$ space.
- **Tests**: `tests/test_algorithms.cpp`.

### CRC-32 Slice-by-8 (`src/integrity/crc32.cpp`)
- **What**: IEEE 802.3 (`0xEDB88320`) CRC-32 processing 8 bytes per loop iteration via an `8 x 256` lookup table.
- **Used in**: `ArchiveWriter`, `ArchiveReader` (block, file, and footer CRCs), `test_zip_compat.cpp`.
- **Complexity**: $O(n)$ time (~8x fewer dependent lookups than byte-at-a-time), $O(1)$ (8 KB static table).
- **Tests**: `tests/test_archive.cpp` (`Crc32Test.KnownVectorAndIncremental`, `SelectiveExtractAndFlippedByteDetection`).

### Entropy & Repetition (`src/core/file_analyzer.cpp`)
- **What**: Computes Shannon entropy $H = -\sum p_i \log_2 p_i$, adjacent-byte match ratio, and magic-byte signatures from a 4 KB sample.
- **Used in**: `FileAnalyzer::analyze`, `AdaptiveSelector::select_and_compress`, `ArchiveWriter::write_archive` (file hints).
- **Complexity**: $O(\min(n, 4096))$ time, $O(1)$ space.
- **Tests**: `tests/test_adaptive.cpp` (`DetectsMagicAndEntropy`, `QuickSkipsRandomAndCompressesRepetitive`).

### Reed-Solomon GF($2^8$) (`src/integrity/reed_solomon.cpp`, `recovery_manager.cpp`)
- **What**: Systematic Cauchy-matrix erasure coding over GF($2^8$) (`0x11D` primitive polynomial) with `exp[512]`/`log[256]` tables and Gaussian elimination.
- **Used in**: `RecoveryManager::build_section` (`ArchiveWriter`) and `RecoveryManager::recover_group` (`ArchiveReader::try_recover_block`).
- **Why chosen**: Cauchy submatrices are guaranteed invertible in GF($2^8$) for any $k + m \le 255$.
- **Complexity**: Encode $O(k \cdot m \cdot S)$; Reconstruct $O(k^3 + k^2 \cdot S)$ where $S$ = max shard size in group ($k \le 20$).
- **Tests**: `tests/test_recovery.cpp` (`EncodeReconstructAndTooManyErasures`, `OverheadMatchesProtectionLevel`, `RecoverOneCorruptBlockAndReportUnrecoverable`).

### Sorting & Bit/Binary I/O
- **`std::sort`**: Used in `huffman.cpp` (canonical `(len, sym)` order), `dir_walker.cpp` (deterministic child order), and `archive_reader.cpp` (sorting `block_id`s per file).
- **Bit-level I/O**: `HuffmanCompressor` packs/unpacks MSB-first variable-width codes via a `uint64_t bit_buf`.
- **Explicit LE I/O**: `src/archive/binary_io.hpp` (`write_u16_le`..`read_i64_le`) avoids raw struct writes.

---

## 3. How the Pieces Connect

```mermaid
flowchart LR
    WALK["dir_walker (dsa::Stack)"] --> FILES["File Table + FileAnalyzer (4 KB Sample)"]
    FILES --> CHUNK["1 MB Block Reader"]
    CHUNK --> POOL["ThreadPool (dsa::BoundedQueue)"]
    POOL --> SEL["AdaptiveSelector (Quick / Balanced / Max)"]
    SEL -->|Store| CRC["CRC-32 (Slice-by-8)"]
    SEL -->|RLE| CRC
    SEL -->|"Huffman (MinHeap + BinaryTreeNode)"| CRC
    SEL -->|"LZ77 (Hash-Chain)"| CRC
    CRC --> ORDER["Ordered Writer (std::deque futures)"]
    ORDER --> IDX["Block Index + Optional RS GF(2^8) Parity + Footer"]
```

---

## 4. Implemented but Not Yet Used / Not Implemented
- **Implemented but not yet used in production**:
  - `Queue<T>` (`src/dsa/queue.hpp`): Tested in `tests/test_dsa.cpp`; `ArchiveWriter`/`ArchiveReader` use `std::deque<std::future<...>>` instead.
  - `HashTable<K, V>` (`src/dsa/hash_table.hpp`): Open-addressing hash table tested in `tests/test_dsa.cpp`; `ArchiveBrowser` uses `std::unordered_map` and `Lz77Compressor` uses `head`/`prev` arrays.
- **Not implemented**:
  - `Graph` data structure.
  - Binary search on `BlockIndex` (`ArchiveIndex::blocks_for_file` scans `blocks` linearly).
  - LZ77 lazy matching (`Lz77Compressor` uses greedy longest-match).

---

## 5. Viva Questions

1. **Why use a custom `MinHeap` for Huffman instead of `std::priority_queue`?**
   `AGENTS.md` requires all core DSA structures to be built from scratch without `std::priority_queue`. `dsa::MinHeap` gives $O(\log k)$ extraction on a contiguous `std::vector` with a deterministic tie-breaker (`HuffNodeCmp`).
2. **What is the time complexity of building the Huffman tree?**
   Counting frequencies is $O(n)$, and building the tree from $k \le 256$ unique bytes takes $O(k \log k)$ heap operations, so total compression is $O(n + k \log k)$.
3. **Why limit Huffman codes to 15 bits and use a lookup table?**
   Limiting code length to 15 bits via `enforce_max_length` allows a single $2^{15}$-entry (32,768) lookup table in `HuffmanCompressor::decompress`, decoding each symbol in $O(1)$ time instead of walking a tree bit-by-bit.
4. **Why use a `BoundedQueue` in `ThreadPool`?**
   `BoundedQueue` (`capacity = 4 * threads`) applies backpressure to `ArchiveWriter` so reading a 100 MB+ file does not queue hundreds of 1 MB blocks in RAM simultaneously.
5. **How does the LZ77 hash-chain speed up matching vs. `Lz77LinkedListCompressor`?**
   `Lz77Compressor` hashes 4-byte sequences into `head[65536]` and walks at most `kMaxChainDepth = 64` candidates ($O(n \cdot 64)$ worst-case), whereas `Lz77LinkedListCompressor` scans the entire 4 KB window ($O(n \cdot W)$).
6. **Why use a `Stack` in `dir_walker` instead of recursion?**
   An explicit `dsa::Stack<StackItem>` in `walk_inputs` avoids OS call-stack overflow on deeply nested folder hierarchies while keeping memory $O(D)$ for depth $D$.
7. **Why does `ReedSolomon` use a Cauchy matrix over GF($2^8$) instead of a Vandermonde matrix?**
   Every square submatrix of a Cauchy matrix $M_{i,j} = (x_i \oplus y_j)^{-1}$ is guaranteed invertible over GF($2^8$), avoiding singular submatrices during erasure recovery.
8. **How does `ArchiveReader` know which blocks are erasures for Reed-Solomon?**
   Every block stores an uncompressed CRC-32; if decompression fails or the computed CRC-32 mismatches, `ArchiveReader::process_file` treats that block as an erasure and invokes `try_recover_block`, re-verifying CRC-32 after reconstruction.
9. **How does `FileAnalyzer` avoid wasting time on ZIP/PNG/JPEG files?**
   `FileAnalyzer::analyze` inspects the first 4 KB for magic bytes (`PK`, `PNG`, `JPEG`, `GZIP`, `ZSTD`, `7Z`) and Shannon entropy $> 7.5$ bits/byte, allowing `AdaptiveSelector` in `Quick` mode to skip compression immediately and use `Store`.
10. **How are `.cx` archives protected against directory traversal attacks?**
    `ArchiveReader::open` and `extract` validate every path with `is_safe_relative_path` and `resolve_safe_extract_path` (`src/filesystem/path_utils.cpp`), rejecting `..`, `.`, leading `/`, backslashes, and drive letters; `src/zip_compat` reuses the same validator.
