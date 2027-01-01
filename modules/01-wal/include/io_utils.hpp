#pragma once
#include <span>
#include <cstdint>
#include <filesystem>

enum class Status { Ok, Eof, ShortRead, Error };

class FileDescriptor{
    public:
    FileDescriptor() = default;  
    explicit FileDescriptor(int v) noexcept : fd_(v) {}
    ~FileDescriptor();

    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;

    FileDescriptor(FileDescriptor&& other) noexcept;
    FileDescriptor& operator=(FileDescriptor&& other) noexcept;

    int fd() const noexcept;
    bool valid() const noexcept;
    int close() noexcept;

    private:
    int fd_ = -1;
};


class ReadResult{
    public:
    ReadResult() = default;
    explicit ReadResult(Status status, size_t bytes_read, int err): status(status), bytes_read(bytes_read), err(err){}
    Status status = Status::Ok;
    size_t bytes_read = 0;
    int err = 0;
};

int write_all(int fd, std::span<const uint8_t> data);

int sync_fd(int fd);

int sync_dir(const std::filesystem::path& dir);

ReadResult read_exact(int fd, std::span<uint8_t> data);

