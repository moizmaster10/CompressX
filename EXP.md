# CompressX — Simple Project & Data Structures Guide

## What is CompressX?
CompressX is a desktop app (and command-line tool) that shrinks files and folders into a single `.cx` archive file, and can later extract them back **byte-for-byte**.

It also:
1. **Checks data for errors** using a checksum (**CRC-32**).
2. **Repairs damaged archives** using extra backup bytes (**Reed-Solomon** parity) if you turn on Protection.
3. **Picks the smartest algorithm automatically** for each 1 MB piece of data (for example, it skips compressing already-compressed files like `.zip`, `.png`, or `.jpg`).

---

## How Compression Works (Step by Step)
1. **Scan Folders**: You pick files or folders. CompressX walks through all subfolders to find every file.
2. **Split into 1 MB Blocks**: Large files are cut into 1 MB chunks so multiple CPU cores can compress them at the same time.
3. **Analyze & Choose**: For each block, `FileAnalyzer` checks how random or repetitive the data is, and `AdaptiveSelector` picks **Store** (no compression), **RLE**, **Huffman**, or **LZ77**.
4. **Write `.cx` File**: Compressed blocks are written in order, followed by a **Block Index** (a table of contents) and an optional **Recovery Section**.

---

## Where Each Data Structure Is Used

### 1. Arrays (`std::array` and `std::vector`)
- **What it is**: A fixed-size or resizable list stored side-by-side in memory.
- **Where we use it**:
  - **Huffman (`src/algorithms/huffman.cpp`)**: A 256-slot array counts how many times each byte (`0..255`) appears.
  - **File Analyzer (`src/core/file_analyzer.cpp`)**: A 256-slot array builds a byte histogram from a 4 KB sample to calculate entropy.
  - **CRC-32 (`src/integrity/crc32.cpp`)**: An `8 x 256` lookup table speeds up error checking.
  - **LZ77 (`src/algorithms/lz77.cpp`)**: `head` and `prev` arrays (size 65,536) jump straight to matching 4-byte patterns.

### 2. Linked Lists (`LinkedList<T>` in `src/dsa/linked_list.hpp`)
- **What it is**: A chain of nodes where each node points to the next and previous node.
- **Where we use it**:
  - **LZ77 Comparison Variant (`src/algorithms/lz77.cpp`, `Lz77LinkedListCompressor`)**: Holds the sliding window of recent byte positions. Adding a new position at the back and removing an old one from the front takes $O(1)$ time.

### 3. Stacks (`Stack<T>` in `src/dsa/stack.hpp`)
- **What it is**: Last-In, First-Out (LIFO) — like a stack of plates.
- **Where we use it**:
  - **Folder Traversal (`src/filesystem/dir_walker.cpp`, `walk_inputs`)**: Instead of using recursion (which can crash on very deep folders), we push subfolders onto a `Stack` and pop them one by one.

### 4. Queues (`BoundedQueue<T>` & `Queue<T>` in `src/dsa/queue.hpp`)
- **What it is**: First-In, First-Out (FIFO) — like a line at a ticket counter.
- **Where we use it**:
  - **Thread Pool (`src/performance/thread_pool.hpp`)**: `BoundedQueue` holds compression/decompression tasks. The main thread puts 1 MB block tasks in, and worker threads take them out. Because the queue has a max size, it stops the app from using too much RAM on huge files.
  - *(Note: `Queue<T>` is also implemented and tested in `tests/test_dsa.cpp` for general FIFO use.)*

### 5. Trees (`BinaryTreeNode<T>` in `src/dsa/tree.hpp`)
- **What it is**: A branching structure with a root, left child, and right child.
- **Where we use it**:
  - **Huffman Tree (`src/algorithms/huffman.cpp`)**: Common bytes sit near the top (short bit codes) and rare bytes sit deeper (longer bit codes).
  - **GUI Archive Browser (`gui/archive_browser.cpp`)**: Displays folders and files inside a `.cx` archive as an expandable tree (`QTreeWidget`).

### 6. Heaps (`MinHeap<T>` in `src/dsa/min_heap.hpp`)
- **What it is**: A binary tree stored in an array where the smallest item is always at the top.
- **Where we use it**:
  - **Building the Huffman Tree (`src/algorithms/huffman.cpp`)**: Repeatedly extracts the two smallest-frequency nodes in $O(\log k)$ time to merge them into a parent node.

### 7. Hash Tables (`HashTable<K, V>` in `src/dsa/hash_table.hpp` & `std::unordered_map`)
- **What it is**: Maps a key to a value in $O(1)$ average time.
- **Where we use it**:
  - **GUI Archive Browser (`gui/archive_browser.cpp`)**: Uses `std::unordered_map` to quickly find parent folder nodes when building the file tree.
  - *(Note: Our custom `HashTable<K, V>` is implemented and tested in `tests/test_dsa.cpp`.)*

### 8. Graphs
- **Where we use it**: **Not used** in CompressX. Our data is hierarchical (folders/trees) or sequential (blocks/streams), so no graph structure is needed.
