#include "wal.hpp"
#include "codec.hpp"
#include <iostream>
#include <filesystem>
#include <io_utils.hpp>
#include <sys/fcntl.h>
#include <unistd.h>

void check(bool cond, const char* msg){
    if(!cond){
        std::cerr << "FAIL: " << msg << "\n";
        std::exit(1);
    }
}

int main(){
    std::array<uint8_t, 8> buff{};
    uint64_t val = 0x0102030405060708ULL;
    
    encode_u64_le(buff, val);
    check(buff[0] == 0x08, "lowest byte at index 0");
    check(decode_u64_le(buff) == val, "round-trip matches");

    std::string_view s = "123456789";
    std::vector<uint8_t> bytes(s.begin(), s.end());
    check(crc32(bytes) == 0xCBF43926u, "checksum is valid");
    auto flipped = bytes;
    flipped[0] ^= 1;

    check(crc32(flipped) != 0xCBF43926u, "checksum changed after changing data");

    auto dir = std::filesystem::temp_directory_path();
    auto path = dir / "wal_smoke.tmp";
    FileDescriptor f(::open(path.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644));

    check(f.valid() == true, "file descriptor is valid");
    check(write_all(f.fd(), bytes) == 0, "success writing to the disk");
    check(sync_fd(f.fd()) == 0, "file synced to disk");
    check(sync_dir(dir) == 0, "dir synced to disk");
    ::lseek(f.fd(), 0, SEEK_SET);
    std::vector<uint8_t> out(bytes.size());
    ReadResult read_result = read_exact(f.fd(), out);
    check(read_result.status == Status::Ok, "read successful");
    check(out == bytes , "read output matches original");
    std::filesystem::remove(path);
    
    return 0;
}