# CompressX Documentation & Technical Overview

## 1. Project Overview
CompressX is a Windows desktop file compression application written in C++17 (with a Qt-free `compressx_core` static library, a CLI `cx_cli`, a GoogleTest suite `compressx_tests`, a separate `compressx_zip_compat` extract-only module, and a Qt 6 GUI `compressx_gui`).

### Feature Status (from [STATUS.md](STATUS.md))
| Feature | Status | Notes |
|---|---|---|
| CMake skeleton & folder layout | Implemented | `CMakeLists.txt`, `src/`, `gui/`, `cli/`, `tests/`, `docs/` |
| Custom DSA structures (`src/dsa/`) | Partial | Implemented & unit-tested in code; pending build/test run |
| Compression algorithms (`Store`, `RLE`, `Huffman`, `LZ77`) | Partial | Implemented & unit-tested in code; pending build/test run |
| `FileAnalyzer` & `AdaptiveSelector` | Partial | Implemented; pending build/test run |
| Parallel `ArchiveWriter` / `ArchiveReader` & `.cx` format | Partial | Implemented; pending build/test run |
| `ReedSolomon` GF(2^8) & `RecoveryManager` | Partial | Implemented; pending build/test run |
| `cx_cli` (`compress`, `extract`, `list`, `test`, `bench`) | Partial | Implemented; pending build/test run |
| Qt 6 GUI (`MainWindow`, `CompressionDialog`, `ArchiveBrowser`, `AnalyticsDashboard`) | Partial | Implemented; pending Qt 6 build & `--smoke` launch |
| `src/zip_compat/` (`ZIP (extract only)`) | Partial | Implemented via `minizip-ng` `FetchContent`; pending build/test run |
| Windows platform integration (`platform/windows/`) | Planned | Not started |
| Inno Setup installer (`.iss`) | Planned | Skipped (`windeployqt` not available in environment) |

---

## 2. DSA Mapping Table

| Structure | Where Used | Time Complexity | Space Complexity |
|---|---|---|---|
| `MinHeap<T>` | `HuffmanCompressor` frequency tree construction | `push`/`pop`: $O(\log n)$, `top`: $O(1)$ | $O(n)$ |
| `BinaryTreeNode<T>` & `tree.hpp` | `HuffmanCompressor` tree representation & traversal | `tree_size`/`tree_height`/`destroy_tree`: $O(n)$ | $O(h)$ stack |
| `Stack<T>` | `dir_walker` iterative directory traversal | `push`: $O(1)$ amortized, `pop`/`top`: $O(1)$ | $O(D)$ depth |
| `LinkedList<T>` | `Lz77LinkedListCompressor` sliding window comparison | `push`/`pop`/`erase(Node*)`: $O(1)$ | $O(W)$ window |
| `Queue<T>` | General FIFO buffering | `push`: $O(1)$ amortized, `pop`/`front`: $O(1)$ | $O(n)$ |
| `BoundedQueue<T>` | `ThreadPool` producer-consumer task queue | `push`/`pop`: $O(1)$ under mutex | $O(\text{capacity})$ |
| `HashTable<K, V>` | Available in `dsa/` for $O(1)$ average key lookup | `insert`/`find`/`erase`: $O(1)$ avg, $O(n)$ worst | $O(n)$ |

---

## 3. Compression Algorithms
- **Store (`algoId = 0`)**: Raw copy when data is incompressible or gain < 3%.
- **RLE (`algoId = 1`)**: Control-byte run-length encoding (`0..127` = literal run of `1..128` bytes; `128..255` = repeat run of `3..130` identical bytes).
- **Huffman (`algoId = 2`)**: Builds a frequency tree using custom `MinHeap<T>`, limits code lengths to 15 bits via Kraft-inequality redistribution, assigns canonical codes, and decodes in $O(1)$ per symbol using a $2^{15}$-entry lookup table.
- **LZ77 (`algoId = 3`)**:
  - `Lz77Compressor`: 64 KB sliding window (`65535` bytes), minimum match length 4, max match 259, 4-byte hash-chain bounded to depth 64.
  - `Lz77LinkedListCompressor`: `LinkedList<size_t>` sliding-window variant for complexity comparison.

---

## 4. Adaptive Selection Logic
1. `FileAnalyzer` samples up to 4 KB to compute a 256-entry byte histogram, Shannon entropy (bits/byte), adjacent-byte repetition score, and magic-byte detection (`PK/ZIP`, `PNG`, `JPEG`, `GZIP`, `ZSTD`, `7Z`).
2. `AdaptiveSelector` combines file-level hints and block-level analysis:
   - **Quick**: Skips to `Store` if `already_compressed` or `entropy > 7.5`; otherwise tries at most 2 candidates (`[RLE, LZ77]` if `repetition_score > 0.45`, else `[LZ77, Huffman]`).
   - **Balanced**: Skips if file hint is compressed and block `entropy > 7.5`; otherwise tries 3 candidates (`RLE`, `Huffman`, `LZ77`).
   - **Max**: Tries all 3 compression candidates.
   - Falls back to `Store` if compression gain is `< 3%`, recording a per-block explanation string with measured numbers.

---

## 5. `.cx` Binary Format & Recovery Design
- Full binary layout is specified in [ARCHITECTURE.md](ARCHITECTURE.md): `Header` -> `File Table` -> `Blocks` -> `Block Index` -> `Recovery (optional)` -> `Footer`.
- **Integrity & Recovery**:
  - Slice-by-8 IEEE 802.3 CRC-32 (`0xEDB88320`) protects every block, file, and footer.
  - `ReedSolomon` performs GF($2^8$) (`0x11D`) Cauchy-matrix encoding and Gaussian-elimination erasure reconstruction across groups of up to `k = 20` data blocks:
    - `Standard`: 0 parity blocks (0% overhead)
    - `Protected`: 1 parity block per 20 data blocks (~5% overhead)
    - `Maximum`: 3 parity blocks per 20 data blocks (~15% overhead)
  - On corruption, CRC-32 identifies bad blocks as erasures; `RecoveryManager` reconstructs missing payloads, re-verifies CRC-32 before accepting, and reports unrecoverable blocks and affected files while continuing to extract unaffected files.

---

## 6. Benchmark Results & Limitations
- **Benchmark Results**: Not yet executed. `cmake`, a C++17 compiler, and Qt 6 were not available in the environment `PATH` during implementation, so no real benchmark numbers or hardware measurements exist yet. Use `scripts/generate_datasets.ps1` and `cx_cli bench` once built.
- **Limitations**:
  - Build, GoogleTest suite, benchmarks, and Qt 6 GUI launch smoke test have not been run in this environment.
  - Windows Explorer shell integration (`platform/windows/`) and Inno Setup installer are not implemented yet.
  - `RecoveryManager` protects block payloads; corruption in the archive header or block index itself is detected via CRC/magic checks rather than repaired.

---

## 7. Architecture & Workflow Diagrams

### System Architecture
```mermaid
flowchart LR
    GUI["gui/ (Qt 6 Widgets)"] --> CORE["compressx_core (C++17, No Qt)"]
    CLI["cli/ (cx_cli)"] --> CORE
    GUI --> ZIP["src/zip_compat/ (minizip-ng, Extract Only)"]
    ZIP --> FS["filesystem/path_utils"]
    CORE --> ALG["algorithms/ (Store, RLE, Huffman, LZ77)"]
    CORE --> DSA["dsa/ (MinHeap, Stack, BoundedQueue, Tree)"]
    CORE --> INT["integrity/ (CRC32, ReedSolomon, RecoveryManager)"]
    CORE --> ARC["archive/ (ArchiveWriter, ArchiveReader)"]
    CORE --> PERF["performance/ (ThreadPool, MetricsCollector)"]
```

### Compression Workflow
```mermaid
flowchart TD
    IN["Input Files / Folders"] --> WALK["dir_walker (Iterative Stack)"]
    WALK --> SPLIT["Split into 1 MB Blocks"]
    SPLIT --> ANALYZE["FileAnalyzer (4 KB Sample: Entropy, Magic, Rep)"]
    ANALYZE --> SEL["AdaptiveSelector (Quick / Balanced / Max)"]
    SEL -->|"Gain < 3% or High Entropy"| STORE["Store Block"]
    SEL -->|"Best Gain >= 3%"| COMP["RLE / Huffman / LZ77 Block"]
    STORE --> CRC["Compute Block CRC-32"]
    COMP --> CRC
    CRC --> ORDER["Ordered Write + Block Index + Optional RS Parity + Footer"]
```

### Canonical Huffman Tree (15-Bit Limited)
```mermaid
flowchart TD
    FREQ["Byte Histogram (256 symbols)"] --> HEAP["dsa::MinHeap (Extract 2 Min Nodes)"]
    HEAP --> TREE["BinaryTreeNode Tree"]
    TREE --> DEPTH["Compute Code Depths"]
    DEPTH --> KRAFT["Enforce Max Length <= 15 (Kraft Adjustment)"]
    KRAFT --> CANON["Sort by (Length, Symbol) -> Canonical Codes"]
    CANON --> TABLE["Decode: 2^15 Lookup Table"]
```

### Parallel Thread Pipeline
```mermaid
sequenceDiagram
    participant Reader as Main Thread (File Reader)
    participant Queue as BoundedQueue
    participant Pool as ThreadPool Workers
    participant Writer as Main Thread (Ordered Writer)

    Reader->>Queue: Submit 1 MB Block Tasks (bounded in-flight)
    Queue->>Pool: Pop & Compress / Verify CRC32
    Pool-->>Writer: Resolve std::future in Block Order
    Writer->>Writer: Write Block + Update BlockIndex & Metrics
```
