// The content hash of the GX decoder (textures, palettes, display lists). The values only tell contents apart
// while the game runs; nothing stores them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace re4gx {

// Eight 32-bit lanes, 32 bytes a step: the vector types compile to NEON on the devices. The last piece is padded
// with zeros; the length goes into the result.
inline std::uint64_t contentHash(const std::uint8_t* p, std::size_t n, std::uint64_t seed)
{
    typedef std::uint32_t V __attribute__((vector_size(16)));
    const std::uint32_t lo = (std::uint32_t) seed ^ 0x9E3779B9u, hi = (std::uint32_t) (seed >> 32) ^ 0x7F4A7C15u;
    V a = {lo, hi, lo + 0x165667B1u, hi + 0x165667B1u};
    V b = {lo + 0x27D4EB2Fu, hi + 0x27D4EB2Fu, lo + 0x85EBCA77u, hi + 0x85EBCA77u};
    auto step = [&](const std::uint8_t* block) {
        V x, y;
        std::memcpy(&x, block, 16);
        std::memcpy(&y, block + 16, 16);
        // xxHash32's round: the multiply after the rotation keeps one bit's change from being undone by a
        // change in a later block
        a += x * 0x85EBCA77u;
        b += y * 0x85EBCA77u;
        a = ((a << 13) | (a >> 19)) * 0x9E3779B1u;
        b = ((b << 13) | (b >> 19)) * 0x9E3779B1u;
    };
    std::size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        step(p + i);
    }
    if (i < n) {
        std::uint8_t tail[32] = {};
        std::memcpy(tail, p + i, n - i);
        step(tail);
    }
    auto rotl = [](std::uint32_t v, int s) { return v << s | v >> (32 - s); };
    auto fmix = [](std::uint32_t h) {
        h ^= h >> 16;
        h *= 0x85EBCA6Bu;
        h ^= h >> 13;
        h *= 0xC2B2AE35u;
        h ^= h >> 16;
        return h;
    };
    // both halves take all eight lanes, so that a change in any lane changes both
    std::uint32_t h1 = (std::uint32_t) n, h2 = (std::uint32_t) n * 0xC2B2AE35u;
    for (int k = 0; k < 4; k++) {
        h1 = rotl(h1 ^ a[k], 7) * 0x9E3779B1u;
        h1 = rotl(h1 ^ b[k], 11) * 0x9E3779B1u;
        h2 = rotl(h2 ^ b[3 - k], 9) * 0x85EBCA77u;
        h2 = rotl(h2 ^ a[3 - k], 13) * 0x85EBCA77u;
    }
    h1 = fmix(h1);
    h2 = fmix(h2);
    return (std::uint64_t) h2 << 32 | h1;
}

}  // namespace re4gx
