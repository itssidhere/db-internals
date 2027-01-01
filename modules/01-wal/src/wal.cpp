#include "wal.hpp"
#include "codec.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
WalResult truncate_tail(int fd, uint64_t offset) {
    if (::ftruncate(fd, static_cast<off_t>(offset)) == -1) {
        return WalResult{WalError::IoError, errno};
    }

    if (auto res = sync_fd(fd); res != 0) {
        return WalResult{WalError::IoError, res};
    }

    if (auto res = ::lseek(fd, static_cast<off_t>(offset), SEEK_SET); res == -1) {
        return WalResult{WalError::IoError, errno};
    }

    return WalResult(WalError::Ok);
}

WalResult check_all_zero(int fd, uint64_t start_offset, uint64_t file_size, bool &all_zero) {
    if (auto res = ::lseek(fd, start_offset, SEEK_SET); res == -1) {
        return WalResult{WalError::IoError, errno};
    }

    std::array<uint8_t, 4096> buf{};
    auto remaining = file_size - start_offset;

    while (remaining > 0) {
        size_t chunk = static_cast<size_t>(std::min<uint64_t>(buf.size(), remaining));
        std::span<uint8_t> slice(buf.data(), chunk);
        auto res = read_exact(fd, slice);

        if (res.status != Status::Ok) {
            return WalResult{WalError::IoError, res.status == Status::Error ? res.err : EIO};
        }

        for (uint8_t b : slice) {
            if (b != 0) {
                all_zero = false;
                return WalResult{WalError::Ok};
            }
        }

        remaining -= chunk;
    }

    all_zero = true;
}
} // namespace

WalResult Wal::close() {
    next_lsn_ = 1;
    write_offset_ = 0;
    failed_ = false;

    if (fd_.valid()) {
        int fd_code = fd_.close();
        if (fd_code == -1) {
            return WalResult{WalError::IoError, errno};
        }
    }

    return WalResult{WalError::Ok};
}

AppendResult Wal::append(std::span<const uint8_t> payload) {

    if (!fd_.valid() || failed_) {
        return AppendResult{WalError::InvalidState};
    }

    if (payload.size() > MAX_RECORD_SIZE) {
        return AppendResult{WalError::PayloadTooLarge};
    }
    std::vector<uint8_t> out(HEADER_SIZE + payload.size());

    std::span<uint8_t, 8> lsn_encoded(out.data() + 4, 8);
    std::span<uint8_t, 4> payload_size(out.data() + 12, 4);

    encode_u64_le(lsn_encoded, next_lsn_);
    encode_u32_le(payload_size, static_cast<uint32_t>(payload.size()));
    out[16] = RECORD_TYPE_FULL;

    std::copy(payload.begin(), payload.end(), out.begin() + HEADER_SIZE);
    auto checksum = crc32(std::span<uint8_t>(out).subspan(4));
    std::span<uint8_t, 4> checksum_bytes(out.data(), 4);
    encode_u32_le(checksum_bytes, checksum);

    int write_error = write_all(fd_.fd(), out);

    if (write_error) {
        failed_ = true;
        return AppendResult{WalError::IoError, write_error};
    }

    int sync_error = sync_fd(fd_.fd());

    if (sync_error) {
        failed_ = true;
        return AppendResult{WalError::IoError, sync_error};
    }

    uint64_t assigned_lsn = next_lsn_;
    next_lsn_ += 1;
    write_offset_ += out.size();

    return AppendResult{WalError::Ok, 0, assigned_lsn};
}

WalResult Wal::open(const std::filesystem::path &path) {
    if (fd_.valid()) {
        return WalResult(WalError::InvalidState);
    }

    FileDescriptor fd;

    int raw_fd = ::open(path.c_str(), O_RDWR | O_CREAT | O_EXCL, 0644);

    if (raw_fd >= 0) {
        fd = FileDescriptor(raw_fd);
        auto parent = path.parent_path().empty() ? std::filesystem::path(".") : path.parent_path();
        if (auto res = sync_dir(parent); res != 0) {
            return WalResult{WalError::IoError, res};
        }

    } else if (errno == EEXIST) {
        raw_fd = ::open(path.c_str(), O_RDWR);

        if (raw_fd == -1) {
            return WalResult{WalError::IoError, errno};
        } else {
            fd = FileDescriptor(raw_fd);
        }
    } else {
        return WalResult{WalError::IoError, errno};
    }
    struct stat st{};
    if (auto res = ::fstat(fd.fd(), &st); res == -1) {
        return WalResult{WalError::IoError, errno};
    }

    uint64_t file_size = static_cast<uint64_t>(st.st_size);
}
