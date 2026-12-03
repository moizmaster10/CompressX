# CompressX

A Windows desktop file compression application written in **C++17** with a Qt-free core engine (`compressx_core`), a command-line tool (`cx_cli`), a GoogleTest suite (`compressx_tests`), and a **Qt 6** GUI (`compressx_gui`).

## Key Features
- **Custom DSA & Compression from Scratch**: `MinHeap`, `LinkedList`, `Stack`, `Queue`, `BoundedQueue`, `HashTable`, `BinaryTreeNode`, **Store**, **RLE**, **Canonical Huffman** (15-bit length-limited, table-driven decode), and **LZ77** (64 KB hash-chain).
- **Adaptive Compression**: `FileAnalyzer` samples 4 KB (entropy, repetition, magic bytes) and `AdaptiveSelector` chooses the best algorithm per 1 MB block (`Quick`, `Balanced`, `Max`).
- **Parallel Processing**: `ThreadPool` + `BoundedQueue` for multi-threaded compression and decompression with ordered archive output.
- **Integrity & Recovery**: Slice-by-8 **CRC-32** on blocks/files/footer, plus **Reed-Solomon GF($2^8$)** erasure recovery (`Standard`, `Protected` ~5%, `Maximum` ~15%).
- **Safe Extraction**: Path sanitization against `../` traversal, absolute paths, and drive letters.

## Project Structure
- `src/` — Core engine (`core/`, `algorithms/`, `dsa/`, `archive/`, `integrity/`, `performance/`, `filesystem/`)
- `cli/` — `cx_cli` command-line interface
- `gui/` — Qt 6 Widgets desktop GUI
- `tests/` — GoogleTest unit & integration tests
- `docs/` — [ARCHITECTURE.md](docs/ARCHITECTURE.md), [OVERVIEW.md](docs/OVERVIEW.md), [DSA_USAGE.md](docs/DSA_USAGE.md), [STATUS.md](docs/STATUS.md)
- `EXP.md` — [Simple project & data-structures guide](EXP.md)

## Build & Run
```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:\Qt\6.12.1\msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### CLI Examples
```powershell
.\build\Release\cx_cli.exe compress my_folder -o out.cx --mode quick --protection protected
.\build\Release\cx_cli.exe list out.cx
.\build\Release\cx_cli.exe test out.cx
.\build\Release\cx_cli.exe extract out.cx -d extracted_dir
.\build\Release\cx_cli.exe bench my_file.bin --mode quick
```
