// gx_hash.h and dsp_mix.h as the devices compile them (32-bit ARM with NEON, run under qemu in CI), against
// plain loops.
#include <cstdio>
#include <random>
#include <set>
#include <vector>

#include "dsp_mix.h"
#include "gx_hash.h"

namespace {

int failed;
void check(bool ok, const char* what, int run)
{
    if (!ok && failed++ < 10) {
        std::printf("differs: %s, run %d\n", what, run);
    }
}

int16_t oldScale(int16_t s, uint16_t v)
{
    const int32_t x = (int32_t) s * (int32_t) v >> 15;
    return (int16_t) (x < -32768 ? -32768 : x > 32767 ? 32767 : x);
}

}  // namespace

int main()
{
#ifndef __ARM_NEON
    std::printf("built without NEON\n");
    return 1;
#endif
    std::mt19937 random(4);
    // every corner value as often as random ones
    const int16_t edges[] = {-32768, -32767, -1, 0, 1, 32767};
    const uint16_t volumes[] = {0, 1, 0x7FFF, 0x8000, 0x8001, 0xFFFF};
    for (int run = 0; run < 200000; run++) {
        int16_t in[32], a[32], b[32];
        int32_t busA[32], busB[32];
        for (int i = 0; i < 32; i++) {
            in[i] = random() % 2 ? edges[random() % 6] : (int16_t) random();
            a[i] = b[i] = in[i];
            busA[i] = busB[i] = (int32_t) (random() % 2000000) - 1000000;
        }
        const uint16_t volume = run % 2 ? volumes[random() % 6] : (uint16_t) random();
        const uint16_t delta = run % 3 == 0 ? 0 : (uint16_t) random();

        uint16_t v = volume;
        for (int i = 0; i < 32; i++) {
            b[i] = oldScale(b[i], v);
            v = (uint16_t) (v + delta);
        }
        check(dspmix::envelope(a, 32, volume, delta) == v, "envelope volume", run);
        for (int i = 0; i < 32; i++) {
            check(a[i] == b[i], "envelope sample", run);
        }

        uint16_t vb = volume, va = volume;
        int16_t last = 0;
        for (int i = 0; i < 32; i++) {
            last = oldScale(in[i], vb);
            busB[i] += last;
            vb = (uint16_t) (vb + delta);
        }
        check(dspmix::mix(busA, in, 32, va, delta) == last && va == vb, "mix state", run);
        for (int i = 0; i < 32; i++) {
            check(busA[i] == busB[i], "mix bus", run);
        }
    }

    // the hash: the same at any address, different for any flipped bit and any length
    std::set<uint64_t> seen;
    size_t hashes = 0;
    for (size_t n = 0; n <= 200; n++) {
        std::vector<uint8_t> data(n + 3), moved(n + 3);
        for (size_t i = 0; i < n; i++) {
            data[i] = (uint8_t) random();
            moved[i + 3] = data[i];
        }
        const uint64_t h = re4gx::contentHash(data.data(), n, 7);
        check(h == re4gx::contentHash(moved.data() + 3, n, 7), "unaligned hash", (int) n);
        seen.insert(h);
        hashes++;
        for (size_t bit = 0; bit < n * 8; bit++) {
            data[bit / 8] ^= (uint8_t) (1 << bit % 8);
            seen.insert(re4gx::contentHash(data.data(), n, 7));
            data[bit / 8] ^= (uint8_t) (1 << bit % 8);
            hashes++;
        }
    }
    check(seen.size() == hashes, "hash collision", (int) (hashes - seen.size()));
    std::printf("neon test: %zu hashes, %d differ\n", hashes, failed);
    return failed ? 1 : 0;
}
