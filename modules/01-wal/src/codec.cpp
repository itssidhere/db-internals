#include "codec.hpp"

void encode_u32_le(std::span<uint8_t, 4> out, uint32_t v) noexcept{
    for(size_t i = 0 ; i < 4 ; i++){
        out[i] = static_cast<uint8_t>(v >> (8 * i));
    }
}

void encode_u64_le(std::span<uint8_t, 8> out, uint64_t v) noexcept{
    for(size_t i = 0 ; i < 8 ; i++){
        out[i] = static_cast<uint8_t>(v >> (8 * i));
    }
}

uint32_t decode_u32_le(std::span<const uint8_t, 4> in) noexcept{
    uint32_t out = 0;
    for(size_t i = 0 ; i < 4 ; i++){
        out |= (static_cast<uint32_t>(in[i]) << (8 * i));
    }
    return out;
}

uint64_t decode_u64_le(std::span<const uint8_t, 8> in) noexcept{
    uint64_t out = 0;
    for(size_t i = 0 ; i < 8 ; i++){
        out |= (static_cast<uint64_t>(in[i]) << (8 * i));
    }
    return out;
}

uint32_t crc32(std::span<const uint8_t> data) noexcept {
    uint32_t crc = 0xFFFFFFFFu;

    for(const uint8_t& byte : data){
        crc ^= byte;
        for(int bit = 0; bit < 8 ; bit++){
            if((crc & 1u) != 0){
            crc = (crc >> 1) ^ 0xEDB88320u;
        }else{
            crc >>= 1;
        }
        }
    }

    return ~crc;
}