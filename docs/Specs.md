# CompressX: Product Specification (reference document)

NOTE TO AI AGENT: This is a REFERENCE spec, not a task. Do NOT build everything at once.
Only read the sections relevant to the current phase prompt. Sections 18 (methodology) and
22 (first task) are superseded by AGENTS.md and the phase prompts.

Project: CompressX, a Windows desktop file compression and archive manager inspired by
WinRAR and 7-Zip, with a custom compression engine and custom .cx archive format.
Academic DSA project that must also feel like a real application.
, a fully functional Windows desktop file compression and archive management application inspired by WinRAR and 7-Zip.

This is an academic Data Structures and Algorithms (DSA) project, but it must feel and function like a real-world desktop application rather than a basic university assignment.

The project must be implemented primarily in C++, with a modern graphical interface, a custom compression engine, custom DSA implementations, intelligent algorithm selection, corruption detection and recovery, and detailed compression analytics.

Do not treat this as a simple Huffman coding assignment. Build a complete, modular, maintainable and demonstrable application.

---

# 1. PROJECT OBJECTIVE

Develop a Windows application that allows users to:

- Compress individual files.
- Compress multiple files simultaneously.
- Compress entire folders.
- Decompress previously created archives.
- Open and browse archive contents.
- Extract individual files or selected folders.
- Drag and drop files into the application.
- Compress and extract files directly through Windows File Explorer's right-click context menu.
- Automatically select suitable compression algorithms.
- Handle folders containing different types of files.
- Detect corruption and recover damaged data when possible.
- View detailed compression and decompression statistics.

The application must use a custom archive format called `.cx`.

The application should offer an experience comparable to WinRAR and 7-Zip, while implementing its own compression engine and core algorithms.

## Primary objectives

1. Meaningful implementation of DSA concepts.
2. Fast compression and decompression.
3. Intelligent adaptive compression.
4. Support for mixed-content files and folders.
5. Data integrity and corruption recovery.
6. A professional desktop user experience.
7. Measurable performance through benchmarking.

---

# 2. TECHNOLOGY STACK

Use the following technology stack unless a genuine technical limitation requires an alternative. Explain any proposed deviation before implementing it.

| Component | Technology |
|---|---|
| Primary language | C++17 or C++20 |
| Desktop GUI | Qt 6 |
| Build system | CMake |
| Testing | GoogleTest |
| Windows integration | Windows Shell COM APIs |
| Version control | Git |
| Archive format | Custom `.cx` |
| Compression engine | Custom C++ implementation |
| ZIP compatibility | ZIP extraction support |

Prefer modern C++ practices, RAII, smart pointers, clear interfaces, appropriate exception handling and separation of concerns.

Use Qt for:
- Desktop interface.
- File selection dialogs.
- Drag-and-drop.
- Progress indicators.
- Background workers.
- Archive browsing.
- Analytics dashboards.
- Application settings.

Use Windows-specific APIs only where required for File Explorer integration.

The compression engine itself should remain as platform-independent as practical.

---

# 3. APPLICATION INTERFACE AND USER EXPERIENCE

Create a polished native Windows desktop application.

The interface should feel like a modern archive manager, not a generic programming project.

## 3.1 Main application window

Include:

- CompressX branding.
- Navigation/sidebar.
- Add Files button.
- Add Folder button.
- Create Archive button.
- Extract Archive button.
- Open Archive button.
- Drag-and-drop area.
- Recent archives.
- Operation history.
- Settings.
- Analytics section.

## 3.2 Drag-and-drop functionality

Users must be able to:

- Drag individual files into the application.
- Drag multiple files simultaneously.
- Drag entire folders.
- Drag existing `.cx` archives for extraction or browsing.
- Drop files directly into the compression workflow.

Display selected files, file sizes, folder names and total size before compression begins.

## 3.3 Compression dialog

When the user chooses to create an archive, show:

- Archive name.
- Destination location.
- Selected files and folders.
- Compression algorithm.
- Automatic/manual selection.
- Compression mode.
- Block size configuration, where appropriate.
- Recovery protection setting.
- Expected storage overhead.
- Start compression button.

## 3.4 Extraction dialog

Include:

- Archive contents.
- Destination selection.
- Extract all.
- Extract selected files.
- Extract selected folders.
- Integrity verification.
- Recovery status.
- Overwrite protection.

## 3.5 Progress and responsiveness

Display:

- Overall progress.
- Current file.
- Current block.
- Processing speed.
- Estimated remaining time.
- Compression or decompression status.
- Cancellation control.

The interface must never freeze during lengthy operations.

Use background workers and appropriate Qt threading mechanisms.

Pause and resume should be supported where technically practical, without corrupting partially written archives.

---

# 4. WINDOWS FILE EXPLORER INTEGRATION

This is a mandatory feature.

Users must be able to interact with CompressX without opening the application manually.

Implement Windows Shell integration.

Investigate and use the appropriate COM-based approach, preferably `IExplorerCommand` for modern Windows context-menu integration.

## 4.1 Right-click on files and folders

Add a CompressX submenu containing:

- Compress to .cx
- Add to archive...
- Analyze file
- Open with CompressX, where applicable

## 4.2 Right-click on .cx archives

Provide:

- Extract here.
- Extract to folder.
- Open archive.
- Test archive integrity.
- View compression report.

## 4.3 File association

Register `.cx` as a supported file type.

Double-clicking a `.cx` file should open it in CompressX.

## 4.4 Implementation requirements

- Support Windows 10 and Windows 11.
- Use a lightweight Shell extension.
- Never run the compression engine directly inside File Explorer's process.
- Pass selected paths to the main application or a dedicated worker process.
- Ensure context-menu actions handle multiple selected files.
- Include proper installation and uninstallation registration.
- Ensure uninstalling CompressX removes its Shell integration and file associations.

Windows Shell integration should be implemented after the compression engine and basic GUI are functional.

---

# 5. CUSTOM COMPRESSION ENGINE

Implement the compression engine in C++.

Do not use existing compression libraries as substitutes for the core algorithms that are required for this project.

The engine must implement:

## 5.1 Run-Length Encoding (RLE)

- Detect consecutive repeated bytes.
- Encode runs efficiently.
- Handle non-repetitive sequences correctly.
- Implement a complete decoder.
- Handle edge cases and binary data.

## 5.2 Huffman Coding

Implement Huffman coding using:

- Byte-frequency analysis.
- A custom min-heap.
- Huffman binary tree construction.
- Code generation.
- Bit-level encoding.
- Bit-level decoding.
- Tree or code-table metadata storage.

The Huffman implementation must not simply delegate heap construction to `std::priority_queue`.

## 5.3 LZ77

Implement an LZ77-based lossless compressor.

Requirements:

- Sliding-window mechanism.
- Search for repeated sequences.
- Generate valid back-references.
- Implement corresponding decompression.
- Support configurable window parameters.
- Optimize searching using appropriate indexing structures.

Compare a custom linked-list-based sliding-window implementation with hash-based lookup where useful.

## 5.4 Additional algorithm

Keep the architecture extensible so that LZW or other algorithms can be introduced later.

## 5.5 Store mode

Implement a no-compression mode.

If a block cannot be compressed efficiently, store it directly rather than wasting CPU time and increasing archive size.

---

# 6. INTELLIGENT ADAPTIVE ALGORITHM SELECTION

This is one of the project's primary distinguishing features.

Develop an adaptive algorithm-selection engine.

It should analyze data and determine the most suitable compression method.

## 6.1 File analysis

Analyze:

- Byte-frequency distribution.
- Estimated entropy.
- Repetition frequency.
- Repeated sequence lengths.
- Data characteristics.
- Whether data is likely already compressed.
- Preliminary compression performance.

Do not rely exclusively on filename extensions.

A file called `.txt` should not automatically be assumed to be highly compressible.

## 6.2 Adaptive selection

Support both:

**File-level adaptive selection**
- Analyze the file.
- Select a suitable default algorithm.

**Block-level adaptive selection**
- Divide the file into independently processable blocks.
- Analyze each block.
- Evaluate suitable algorithms.
- Select the best result based on compression benefit and processing cost.
- Store the algorithm identifier in each block's metadata.

The final implementation should combine both approaches.

File-level analysis should guide block-level decisions without preventing individual blocks from selecting a different algorithm.

## 6.3 Selection criteria

Consider:

- Compression ratio.
- Processing time.
- Expected decompression speed.
- Memory usage.
- Block characteristics.

Avoid unnecessarily expensive analysis.

For speed-oriented operation, use quick statistical analysis and limited candidate evaluation.

For balanced operation, allow more thorough comparisons.

## 6.4 Selection explanation

The application should explain decisions.

For example:

"Block 4 was encoded using RLE because repeated byte sequences made it efficient."

Or:

"Block 7 was stored without compression because the compression candidates did not produce a worthwhile reduction."

Do not fabricate statistics. Display actual measurements from the engine.

---

# 7. MIXED-CONTENT COMPRESSION

The application must handle files and folders containing different content types.

For example, a folder could contain:

- JPG images.
- PNG images.
- PDF documents.
- C++ source files.
- CSV datasets.
- TXT files.
- ZIP archives.
- Executables.
- Other binary files.

Requirements:

1. Analyze each file independently.
2. Allow different files to use different algorithms.
3. Allow individual blocks within files to use different algorithms.
4. Avoid repeatedly compressing already-compressed data.
5. Support storing files without compression.
6. Maintain the original directory hierarchy.
7. Preserve filenames and relevant metadata.
8. Store the algorithm information needed for decompression.

The system must handle arbitrary binary files, not only text files.

---

# 8. CUSTOM .CX ARCHIVE FORMAT

Design and implement a documented binary archive format.

The format must be extensible and versioned.

A proposed logical structure:

## Section 1: Archive Header

Contains:
- Magic signature.
- Format version.
- Archive flags.
- Header size.
- Relevant configuration information.

## Section 2: File Metadata

Contains:
- File names.
- Relative paths.
- Original sizes.
- File types.
- Timestamps.
- Relevant file attributes.
- File-to-block relationships.

## Section 3: Compressed Blocks

Each block should contain:
- File identifier.
- Block identifier.
- Compression algorithm identifier.
- Original block size.
- Compressed block size.
- Compression flags.
- Payload.
- Integrity checksum.

## Section 4: Block Index

Contains:
- Compressed block offsets.
- Original block sizes.
- File mappings.
- Algorithm identifiers.
- Relevant indexing metadata.

## Section 5: Recovery Information

Contains optional error-correction information.

## Section 6: Archive Footer

Contains:
- Final archive metadata.
- Integrity information.
- Index location or other necessary footer information.

Document the binary format thoroughly.

Use explicit byte ordering, fixed-width integer types, validated lengths and safe parsing.

Do not rely on writing raw C++ structs directly to disk because padding, alignment and platform differences can make the format unreliable.

## Archive operations

Support:

- Archive creation.
- Archive opening.
- Archive browsing.
- Full extraction.
- Selective file extraction.
- Selective folder extraction.
- Archive integrity testing.
- Archive metadata inspection.
- Empty files.
- Empty directories.
- Multiple files and nested directories.

Archive modification should initially use safe rebuilding rather than risky in-place mutation.

---

# 9. CORRUPTION DETECTION AND RECOVERY

This is another primary distinguishing feature.

Implement both corruption detection and genuine data recovery.

## 9.1 Detection

Use CRC32 checksums for individual compressed blocks.

Requirements:

- Validate archive headers.
- Validate metadata.
- Verify individual blocks.
- Identify corrupted blocks.
- Identify affected files.
- Report corruption clearly.
- Allow unaffected files to be extracted.

Optionally support SHA-256 for stronger integrity verification.

Do not confuse checksums or cryptographic hashes with error-correction mechanisms.

## 9.2 Recovery

Implement Reed-Solomon-based error correction or a suitable well-documented implementation.

The goal is to store additional recovery information so that certain damaged or missing data can be reconstructed.

Requirements:

- Generate recovery information during archive creation.
- Allow configurable recovery overhead.
- Detect damaged blocks.
- Attempt reconstruction.
- Validate reconstructed data after recovery.
- Report successful recovery.
- Report unrecoverable damage.
- Allow healthy files to be extracted independently.

Provide three recovery settings:

1. Standard: Detection only.
2. Protected: Moderate redundancy.
3. Maximum protection: Increased redundancy.

Explain the additional archive size before compression.

Never claim recovery was successful unless the reconstructed data passes verification.

---

# 10. COMPRESSION MODES

Provide three main modes.

## Quick Mode

This is the recommended default and is particularly important for live demonstrations.

Prioritize:

- Fast compression.
- Fast decompression.
- Quick algorithm selection.
- Efficient block sizes.
- Multithreading where beneficial.
- Limited unnecessary analysis.
- Low memory overhead.
- Fast integrity checks.

## Balanced Mode

Prioritize a balance between compression ratio and processing time.

Allow more extensive algorithm evaluation when worthwhile.

## Maximum Compression Mode

Prioritize compression ratio.

Accept longer processing times when additional savings justify the cost.

The application must make the selected mode obvious to users.

Also provide manual algorithm selection for users who want to experiment with individual algorithms.

---

# 11. PERFORMANCE REQUIREMENTS

THIS SECTION IS EXTREMELY IMPORTANT.

The application will be demonstrated live as part of an academic project.

It must not take unnecessarily long to compress or decompress medium-sized files.

The main demonstration workload will involve files between 20 MB and 100 MB.

## 11.1 Proposed performance targets

Treat the following as initial engineering targets that must be measured and optimized against.

| Input size | Compression target | Decompression target |
|---|---:|---:|
| 20 MB | Under 2 seconds | Under 1 second |
| 50 MB | Under 5 seconds | Under 2 seconds |
| 100 MB | Under 10 seconds | Under 4 seconds |

These are goals, not guaranteed timings.

Benchmark on documented hardware with representative datasets and consistent test conditions.

Do not artificially improve results by weakening losslessness, silently omitting verification, or excluding overhead from reported measurements.

## 11.2 Performance optimization

Implement:

- Multithreaded block processing.
- Buffered file I/O.
- Efficient memory management.
- Reusable buffers.
- Bounded producer-consumer queues.
- Efficient bit-level operations.
- Efficient Huffman decoding.
- Fast LZ77 searching.
- Minimal unnecessary allocations.
- Quick adaptive analysis.
- Efficient checksum calculation.

Process independent blocks in parallel where possible.

Use bounded queues to prevent excessive memory consumption.

Do not assume multithreading is always faster. Benchmark thread count and block size to determine appropriate defaults.

## 11.3 Quick Mode performance

Quick Mode must be optimized for the demonstration workload.

The application should:

- Begin processing without unnecessary delays.
- Display progress immediately.
- Use sensible default settings.
- Avoid excessively complicated algorithm searches.
- Keep the UI responsive.
- Report real-time throughput.

## 11.4 Performance measurement

Build a benchmarking system alongside the compression engine.

Measure:

- Compression time.
- Decompression time.
- Compression throughput.
- Decompression throughput.
- Peak memory consumption.
- Original size.
- Compressed size.
- Compression ratio.
- Algorithm-selection overhead.
- Integrity-checking overhead.

Test at least:

- 20 MB text file.
- 50 MB text/source-code file.
- 50 MB repetitive dataset.
- 50 MB mixed-content folder.
- 100 MB binary dataset.
- 100 MB already-compressed dataset.

Report warm-cache and cold-cache conditions where practical.

Compare single-threaded and multithreaded performance.

---

# 12. COMPRESSION ANALYTICS DASHBOARD

Build a dedicated analytics interface.

Display:

- Original file size.
- Compressed file size.
- Space saved in bytes.
- Space saved percentage.
- Compression ratio.
- Compression duration.
- Decompression duration.
- Compression throughput.
- Decompression throughput.
- Selected algorithm.
- Algorithm selection explanation.
- Estimated entropy.
- Number of blocks.
- Per-block algorithm distribution.
- Per-block compression statistics.
- Peak memory usage.
- Integrity verification result.
- Recovery result.

Provide graphical visualizations where appropriate.

Allow users to inspect why the adaptive engine selected a particular algorithm.

All displayed values must come from actual engine measurements.

## Algorithm comparison

Provide an interface for comparing:

- RLE.
- Huffman.
- LZ77.
- Adaptive selection.
- Store mode.

Show the differences in speed, compression ratio and memory usage.

---

# 13. DSA IMPLEMENTATION REQUIREMENTS

This project must meaningfully demonstrate the following data structures and algorithms.

Implement custom versions of the important structures rather than relying exclusively on STL containers.

## Arrays

Applications:
- Byte-frequency tables.
- Compression buffers.
- Block metadata.
- Huffman frequency analysis.

## Linked Lists

Applications:
- Sliding-window management.
- LZ77 dictionary/window experimentation.
- Appropriate metadata management.

## Stacks

Applications:
- Iterative directory traversal.
- Archive parsing.
- Tree traversal or decoding where appropriate.

## Queues

Applications:
- Producer-consumer processing.
- Block scheduling.
- Background compression tasks.

## Heaps

Applications:
- Custom min-heap for Huffman tree construction.
- Priority-based scheduling where useful.

## Trees

Applications:
- Huffman binary tree.
- Encoding and decoding.

## Graphs

Applications:
- Archive file relationships.
- Directory traversal.
- Dependency relationships where applicable.

Represent directory hierarchies naturally as trees, and use generalized graph structures only where genuine relationships require them.

## Hash Tables

Applications:
- LZ77 repeated-pattern lookup.
- Fast indexing.
- Metadata lookup.

## Searching and Sorting

Applications:
- Archive entry lookup.
- Block indexing.
- Analytics.
- File organization.

## Academic requirements

For every major data structure and algorithm:

- Explain its purpose.
- Document its implementation.
- Explain its time complexity.
- Explain its space complexity.
- Demonstrate its practical use in the application.
- Include appropriate test cases.

Avoid adding structures merely to claim DSA coverage.

---

# 14. ZIP COMPATIBILITY

Support our custom `.cx` format as the primary archive format.

Additionally, support extracting existing ZIP archives.

Use a suitable established library for ZIP extraction, such as an appropriately licensed libarchive or minizip configuration.

Keep ZIP extraction separate from our custom compression engine.

The application must clearly distinguish:
- CompressX archive operations.
- ZIP compatibility operations.

RAR and 7z extraction can be considered future extensions.

Do not claim support for archive formats that have not actually been implemented and tested.

---

# 15. SECURITY AND RELIABILITY

Implement:

- Safe archive parsing.
- Input validation.
- Bounds checking.
- Protection against integer overflows.
- Safe memory management.
- File overwrite confirmation.
- Protection against directory traversal during extraction.
- Validation of archive paths.
- Temporary-file handling.
- Safe cancellation.
- Protection against malformed archive metadata.
- Clear error reporting.
- Integrity validation after decompression.

Never blindly trust paths stored inside an archive.

Extraction must not allow malicious entries to write outside the selected destination directory.

Do not overwrite user files without explicit permission.

---

# 16. SOFTWARE ARCHITECTURE

Use a modular architecture.

The compression engine must be independent of the GUI.

Suggested architecture:

CompressX/
|
|-- CMakeLists.txt
|
|-- src/
|   |
|   |-- core/
|   |   |-- CompressionEngine
|   |   |-- DecompressionEngine
|   |   |-- CompressionController
|   |   |-- AdaptiveSelector
|   |   |-- FileAnalyzer
|   |
|   |-- algorithms/
|   |   |-- RLE
|   |   |-- Huffman
|   |   |-- LZ77
|   |   |-- Store
|   |
|   |-- dsa/
|   |   |-- CustomMinHeap
|   |   |-- LinkedList
|   |   |-- Stack
|   |   |-- Queue
|   |   |-- HashTable
|   |   |-- Graph
|   |   |-- Tree
|   |
|   |-- archive/
|   |   |-- ArchiveWriter
|   |   |-- ArchiveReader
|   |   |-- ArchiveIndex
|   |   |-- ArchiveMetadata
|   |   |-- ArchiveFormat
|   |
|   |-- integrity/
|   |   |-- CRC32
|   |   |-- IntegrityManager
|   |   |-- RecoveryManager
|   |   |-- ReedSolomon
|   |
|   |-- performance/
|   |   |-- BenchmarkEngine
|   |   |-- MetricsCollector
|   |
|   |-- filesystem/
|   |   |-- FileManager
|   |   |-- DirectoryManager
|   |
|   |-- workers/
|       |-- CompressionWorker
|       |-- ExtractionWorker
|
|-- gui/
|   |-- MainWindow
|   |-- CompressionDialog
|   |-- ExtractionDialog
|   |-- ArchiveBrowser
|   |-- AnalyticsDashboard
|   |-- SettingsWindow
|   |
|-- platform/
|   |-- windows/
|       |-- ShellIntegration
|       |-- FileAssociation
|
|-- cli/
|
|-- tests/
|
|-- docs/
|
|-- resources/

This is a suggested starting structure, not a rigid requirement. Refine it when justified, while preserving separation of concerns.

Use:
- Clear header/source separation.
- Interfaces for compression algorithms.
- Dependency injection where useful.
- Consistent naming conventions.
- Appropriate ownership semantics.
- Well-defined module responsibilities.

---

# 17. TESTING REQUIREMENTS

Testing is mandatory throughout development.

Use GoogleTest or an equivalent C++ testing framework.

## Unit testing

Test:
- Each compression algorithm.
- Each decompression algorithm.
- Custom heaps.
- Huffman trees.
- Linked lists.
- Queues.
- Stacks.
- Hash tables.
- Archive reader/writer.
- Block indexing.
- CRC32.
- Recovery logic.
- Adaptive algorithm selection.

## Round-trip testing

For every supported algorithm:

Original file → Compression → Decompression → Byte-for-byte comparison.

The final decompressed data must exactly match the original.

Test:
- Empty files.
- One-byte files.
- Repeated bytes.
- Random binary data.
- Large files.
- Files with null bytes.
- Different file sizes.
- Mixed-content folders.

## Corruption testing

Intentionally damage archive bytes.

Verify:
- Corruption is detected.
- The correct block is identified.
- Recovery is attempted when recovery information exists.
- Successfully recovered data passes verification.
- Unaffected blocks remain extractable.
- Unrecoverable data is reported accurately.

## Performance testing

Run benchmarks using reproducible datasets and documented hardware.

Avoid using only artificially repetitive data to demonstrate performance.

---



# 18. DEVELOPMENT METHODOLOGY

Build incrementally. Every milestone must leave the project buildable and tested.
Priority order (see AGENTS.md and the phase prompts for details):

1. Skeleton + .cx format doc
2. DSA structures + RLE / Huffman / LZ77 / Store
3. .cx archive writer/reader + CLI
4. Adaptive selection + multithreading + Quick/Balanced/Max modes + benchmarks
5. Qt 6 GUI (drag-drop, progress, browser, analytics)
6. Reed-Solomon recovery
7. OPTIONAL: Windows Explorer integration
8. OPTIONAL: ZIP extraction
9. OPTIONAL: documentation polish and installer

Do not start an optional phase until the core phases pass their tests.

# 19. REQUIRED DOCUMENTATION

Produce documentation explaining:

1. Project overview.
2. Problem statement.
3. Project objectives.
4. Functional requirements.
5. Non-functional requirements.
6. System architecture.
7. DSA implementations.
8. Compression algorithm explanations.
9. Adaptive selection logic.
10. Custom archive format.
11. Corruption detection and recovery.
12. Performance optimization.
13. Benchmark results.
14. Testing methodology.
15. Limitations.
16. Future improvements.
17. Installation and usage instructions.

Include diagrams for:
- System architecture.
- Compression workflow.
- Decompression workflow.
- Huffman tree construction.
- Adaptive algorithm selection.
- Archive format.
- Multithreaded block-processing pipeline.

Clearly distinguish implemented features from planned features.

---

# 20. FINAL ACCEPTANCE CRITERIA

CompressX will be considered successfully implemented when:

[ ] The desktop application launches correctly.

[ ] Users can drag and drop files and folders.

[ ] Users can compress individual files.

[ ] Users can compress multiple files.

[ ] Users can compress folders.

[ ] Users can decompress `.cx` archives.

[ ] Users can browse archive contents.

[ ] Users can selectively extract files.

[ ] RLE is implemented from scratch.

[ ] Huffman coding is implemented from scratch.

[ ] LZ77 is implemented from scratch.

[ ] The adaptive selection engine works.

[ ] Mixed-content folders are supported.

[ ] Different algorithms can be used for different blocks.

[ ] The custom `.cx` format is documented.

[ ] CRC32 validation works.

[ ] Reed-Solomon recovery is implemented and tested.

[ ] Compression analytics show actual measurements.

[ ] The application supports Quick, Balanced and Maximum Compression modes.

[ ] Compression runs in background threads.

[ ] The application remains responsive.

[ ] Windows File Explorer right-click integration works.

[ ] `.cx` file association works.

[ ] Existing ZIP archives can be extracted.

[ ] Round-trip tests verify byte-for-byte correctness.

[ ] Corruption tests demonstrate detection and recovery.

[ ] Performance benchmarks are reproducible.

[ ] The application has an installable Windows build.

[ ] Technical and academic documentation is complete.

---

# 21. ADDITIONAL INSTRUCTIONS TO THE AI DEVELOPER

Follow these rules throughout the project:

1. Do not generate placeholder implementations for important features and present them as complete.
2. Do not claim that an algorithm is implemented when it is merely calling an external library.
3. Do not replace required custom DSA implementations with STL equivalents.
4. Do not sacrifice data integrity for speed.
5. Do not make compression slower through unnecessary analysis.
6. Do not use inefficient algorithms merely to demonstrate DSA.
7. Do not create artificial DSA usage without a meaningful purpose.
8. Do not put all functionality inside `main.cpp`.
9. Maintain modular header and source files.
10. Keep the application buildable at every milestone.
11. Compile and test after implementing each major module.
12. Fix errors before proceeding to dependent modules.
13. Explain important architectural decisions.
14. Document complexity and performance trade-offs.
15. Never fabricate benchmark results.
16. Use actual measurements to justify optimization decisions.
17. Clearly report incomplete features and known limitations.
18. Prioritize correctness, performance, usability and maintainability.
19. Do not implement unnecessary future features until the required functionality works.
20. Ask for clarification when a major architectural decision is ambiguous instead of making risky assumptions.

---

# 22. WORKFLOW

Do not wait for approval between steps. Follow the phase prompt I give you, build it,
test it, update docs/STATUS.md, and stop. The architecture is in docs/ARCHITECTURE.md.