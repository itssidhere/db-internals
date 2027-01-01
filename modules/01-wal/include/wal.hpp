#pragma once
#include <vector>
#include <cstdint>
#include "io_utils.hpp"
#include <filesystem>
#include <span>

inline constexpr size_t HEADER_SIZE = 17;
inline constexpr uint32_t MAX_RECORD_SIZE = 16 * 1024 * 1024;
inline constexpr uint8_t RECORD_TYPE_FULL = 1;

enum class WalError {
    Ok,
    IoError,
    Corruption,
    PayloadTooLarge,
    InvalidState
};

struct Record {
    uint64_t lsn;
    std::vector<uint8_t> payload;
};

struct WalResult{
    WalError error = WalError::Ok;
    int sys_errno = 0;
};


struct AppendResult{
    WalError error = WalError::Ok;
    int sys_errno = 0;
    uint64_t lsn = 0;
};

struct ReadAllResult{
    WalError error = WalError::Ok;
    int sys_errno = 0;
    std::vector<Record> records;
};


class Wal{
    public:
    Wal() = default;
    ~Wal() = default;

    Wal(const Wal&) = delete;
    Wal& operator=(const Wal&) = delete;

    Wal(Wal&& other) noexcept = default;
    Wal& operator=(Wal&& other) noexcept = default;

    WalResult open(const std::filesystem::path& path);
    AppendResult append(std::span<const uint8_t> payload);
    ReadAllResult read_all();
    WalResult close();

    private:
    FileDescriptor fd_;
    uint64_t next_lsn_ = 1;
    uint64_t write_offset_ = 0;
    bool failed_ = false;

};