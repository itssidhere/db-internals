# 01-wal — Write-Ahead Log (C++20)

Crash-safe Write-Ahead Log built directly on POSIX syscalls (`open`, `read`, `write`, `ftruncate`, `lseek`, `fsync` / `F_FULLFSYNC`).

## On-Disk Record Format

Records are stored back-to-back in **little-endian** byte order with a **17-byte fixed header**:

![WAL Record Format](docs/wal-record-format.png)

| Field | Bytes | Offset (inclusive) | Description |
| --- | --- | --- | --- |
| `checksum` | 4 B | `0..3` | IEEE CRC32 covering bytes `4..(16 + N)` |
| `lsn` | 8 B | `4..11` | Monotonic `uint64_t` Log Sequence Number (starts at `1`) |
| `length` | 4 B | `12..15` | Payload byte count `N` (`uint32_t`, max `16 MiB`) |
| `type` | 1 B | `16..16` | Record type (`1 = Full`, `0 = Invalid`) |
| `payload` | `N` B | `17..(16 + N)` | Raw payload bytes |
