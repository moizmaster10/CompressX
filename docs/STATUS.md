# CompressX Status

## Implemented (Build & Test Pending Toolchain)
- **Project Skeleton**: `CMakeLists.txt` (`compressx_core` Qt-free static library, `cx_cli`, `compressx_tests` with GoogleTest `FetchContent`, `compressx_zip_compat` with `minizip-ng` `FetchContent`, optional `compressx_gui` with `Qt6::Widgets`).
- **DSA (`src/dsa/`)**: `MinHeap<T>`, `LinkedList<T>`, `Stack<T>`, `Queue<T>`, `BoundedQueue<T>`, `HashTable<K,V>`, `BinaryTreeNode<T>` & tree utilities, plus `tests/test_dsa.cpp`.
- **Algorithms (`src/algorithms/`)**: `ICompressor`, `StoreCompressor`, `RleCompressor`, `HuffmanCompressor`, `Lz77Compressor`, `Lz77LinkedListCompressor`, plus `tests/test_algorithms.cpp`.
- **Integrity (`src/integrity/`)**: Slice-by-8 `crc32`, `ReedSolomon` (GF(2^8) Cauchy), `RecoveryManager` (`Standard` / `Protected` / `Maximum`), plus `tests/test_recovery.cpp`.
- **Filesystem (`src/filesystem/`)**: `path_utils` (safe extraction path sanitizer) and `dir_walker` (iterative `Stack`).
- **Core (`src/core/`)**: `FileAnalyzer` and `AdaptiveSelector` (`Quick` / `Balanced` / `Max`), plus `tests/test_adaptive.cpp`.
- **Performance (`src/performance/`)**: `ThreadPool` (using `BoundedQueue`) and `MetricsCollector`.
- **Archive (`src/archive/`)**: Parallel `ArchiveWriter` & `ArchiveReader` with `.cx` format, recovery section, and partial extraction, plus `tests/test_archive.cpp`.
- **CLI (`cli/`)**: `cx_cli` (`compress`, `extract`, `list`, `test`, `bench`) and `scripts/generate_datasets.ps1`.
- **GUI (`gui/`)**: `MainWindow`, `CompressionDialog`, `ArchiveBrowser`, `AnalyticsDashboard`, `QThread` workers, and separate `"ZIP (extract only)"` flow.
- **ZIP Compatibility (`src/zip_compat/`)**: Disabled by default (`COMPRESSX_ENABLE_ZIP=OFF`) due to `minizip-ng` CMake `install(TARGETS zlib)` alias error on CMake 4.4 / MSVC; `list_zip` & `extract_zip` + `tests/test_zip_compat.cpp` are guarded behind `COMPRESSX_ENABLE_ZIP`.
- **Documentation (`docs/`)**: `ARCHITECTURE.md`, `OVERVIEW.md`, `STATUS.md`.

## Planned (Not Started)
- Windows platform integration (`platform/windows/`)
- Inno Setup installer (`.iss`) — skipped because `windeployqt` is not available in the environment
- Build, GoogleTest execution, real benchmark runs, and Qt 6 GUI `--smoke` verification (blocked by missing `cmake`, C++17 compiler, and Qt 6 in environment `PATH`)
