#pragma once
#include <span>
#include <cstdint>

void encode_u32_le(std::span<uint8_t, 4> out, uint32_t v) noexcept;
void encode_u64_le(std::span<uint8_t, 8> out, uint64_t v) noexcept;

uint32_t decode_u32_le(std::span<const uint8_t, 4> in) noexcept;
uint64_t decode_u64_le(std::span<const uint8_t, 8> in) noexcept;

uint32_t crc32(std::span<const uint8_t> data) noexcept;