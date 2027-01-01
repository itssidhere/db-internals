#include "io_utils.hpp"
#include <unistd.h>
#include <cerrno>
#include <filesystem>
#include <fcntl.h>

FileDescriptor::~FileDescriptor(){
        close();
}

int FileDescriptor::close() noexcept{
    if(fd_ < 0){
        return 0;
    }

    int fd = fd_;
    fd_ = -1;
    return ::close(fd);
}

FileDescriptor::FileDescriptor(FileDescriptor&& other) noexcept: fd_(other.fd_) {
    other.fd_ = -1;
}

FileDescriptor& FileDescriptor::operator=(FileDescriptor&& other) noexcept{
    if(this == &other){
        return *this;
    }

    close();
    fd_ = other.fd_;
    other.fd_ = -1;
    return *this;
}

int FileDescriptor::fd() const noexcept{
    return fd_;
}


bool FileDescriptor::valid() const noexcept{
    return fd_ >= 0;
}

int write_all(int fd, std::span<const uint8_t> data){
    size_t offset = 0;
    while(offset < data.size()){
        ssize_t res = ::write(fd, data.data() + offset, data.size() - offset);

        if(res > 0){
            offset += static_cast<size_t>(res);
        }else if(res < 0 && errno != EINTR){
            return errno;
        }else if(res == 0){
            return EIO;
        }
    }

    return 0;
}

ReadResult read_exact(int fd, std::span<uint8_t> data){
    size_t offset = 0;
    while(offset < data.size()){
        ssize_t res = ::read(fd, data.data() + offset, data.size() - offset);

        if(res > 0){
            offset += static_cast<size_t>(res);
        }
        else if (res == 0){
            if (offset == 0){
                return ReadResult(Status::Eof, 0, 0);
            }else{
                return ReadResult(Status::ShortRead, offset, 0);
            }
        }
        else if(res == -1 && errno != EINTR) {
            return ReadResult(Status::Error, offset, errno);
        }
    }

    return ReadResult(Status::Ok, offset, 0);
}

int sync_fd(int fd){
    #ifdef __APPLE__
        int x = ::fcntl(fd, F_FULLFSYNC);
        int err = errno;
        if ( x == -1 ){
            if (err == ENOTSUP || err == EINVAL) {
                int fallback = ::fsync(fd);
                if (fallback == -1){
                    return errno;
                }else{
                    return 0;
                }
            }

            return err;
        }

        return 0;
    #else
        int x = ::fsync(fd);
        int err = errno;
        if(x == -1){
            while(err == EINTR){
                int y = ::fsync(fd);
                err = errno;
                if (y == 0){
                    return 0;
                }
            }

            return err;
        }
        
        return 0;
    #endif

}

int sync_dir(const std::filesystem::path& dir){
    FileDescriptor descriptor = FileDescriptor(::open(dir.c_str(), O_RDONLY | O_DIRECTORY));
    if(descriptor.valid()){
        return sync_fd(descriptor.fd());
    }else{
       return errno;
    }
}