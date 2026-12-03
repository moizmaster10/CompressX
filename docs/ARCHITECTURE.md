# CompressX Architecture & `.cx` Binary Format

All multi-byte integers are **little-endian**, fixed-width, and serialized explicitly (no raw struct writes). All lengths are validated on read, and extraction paths are sanitized against `../` traversal.

## `.cx` Archive Layout

```
[ Header ] [ File Table ] [ Blocks ... ] [ Block Index ] [ Recovery (optional) ] [ Footer ]
```

### 1. Header
| Field | Type | Description |
|---|---|---|
| `magic` | `uint8_t[4]` | `"CX\x01\x00"` |
| `version` | `uint16_t` | Format version (`1`) |
| `flags` | `uint16_t` | Archive flags (bit 0: has recovery section) |
| `fileCount` | `uint32_t` | Number of entries in File Table |
| `blockCount` | `uint64_t` | Total number of blocks |

### 2. File Table
Repeated `fileCount` times:
| Field | Type | Description |
|---|---|---|
| `fileId` | `uint32_t` | Unique file identifier (`0 .. fileCount-1`) |
| `pathLen` | `uint16_t` | UTF-8 relative path length in bytes |
| `path` | `uint8_t[pathLen]` | Sanitized relative path (forward slashes) |
| `origSize` | `uint64_t` | Uncompressed file size in bytes |
| `mtime` | `int64_t` | Modification time (Unix epoch seconds) |
| `fileCrc32` | `uint32_t` | CRC-32 of the uncompressed file |

### 3. Blocks
Repeated `blockCount` times:
| Field | Type | Description |
|---|---|---|
| `fileId` | `uint32_t` | Owning file ID |
| `blockId` | `uint32_t` | Zero-based block index within the file |
| `algoId` | `uint8_t` | `0`=Store, `1`=RLE, `2`=Huffman, `3`=LZ77 |
| `flags` | `uint8_t` | Block-level flags |
| `origSize` | `uint32_t` | Uncompressed block size (default max 1 MB) |
| `compSize` | `uint32_t` | Compressed payload size in bytes |
| `crc32` | `uint32_t` | CRC-32 of the uncompressed block data |
| `payload` | `uint8_t[compSize]` | Compressed (or stored) block bytes |

### 4. Block Index
Repeated `blockCount` times for random-access / parallel seek:
| Field | Type | Description |
|---|---|---|
| `fileId` | `uint32_t` | Owning file ID |
| `blockId` | `uint32_t` | Block index within file |
| `offset` | `uint64_t` | Absolute byte offset of block in archive |
| `compSize` | `uint32_t` | Compressed payload size |

### 5. Optional Recovery Section
Present when Header `flags & 0x01` is set. Contains parity/recovery metadata (`uint32_t type`, `uint64_t size`, `uint8_t[size]` data) for damaged-block recovery.

### 6. Footer (16 bytes)
| Field | Type | Description |
|---|---|---|
| `indexOffset` | `uint64_t` | Byte offset of the Block Index |
| `magic` | `uint8_t[4]` | `"CXEND"` (`0x43, 0x58, 0x45, 0x4E`) |
| `footerCrc32` | `uint32_t` | CRC-32 of `indexOffset` + `magic` |
