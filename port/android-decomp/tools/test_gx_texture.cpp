// GxDecodeTexture against the decoder it replaced, byte for byte: every format, odd sizes, short data and
// palettes, random texels. Runs on any little-endian PC:
//   g++ -O2 -std=c++17 -I ../app/src/main/cpp test_gx_texture.cpp ../app/src/main/cpp/gx_texture.cpp
#include "gx_texture.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

#include "gx_texture_reference.inc"

int main() {
  using namespace re4gx;
  const unsigned formats[] = {kTexI4, kTexI8,  kTexIA4, kTexIA8,    kTexRGB565, kTexRGB5A3,
                              kTexRGBA8, kTexC4, kTexC8, kTexC14X2, kTexCMPR};
  std::mt19937 random(4);
  auto fill = [&](std::vector<std::uint8_t> &v) {
    for (auto &b : v)
      b = static_cast<std::uint8_t>(random());
  };
  unsigned cases = 0, failed = 0;
  for (unsigned format : formats)
    for (unsigned run = 0; run < 400; run++) {
      const unsigned w = run % 7 == 0 ? 256 : 1 + random() % 70, h = run % 7 == 0 ? 128 : 1 + random() % 70;
      std::vector<std::uint8_t> data(GxTextureLevelBytes(format, w, h)), tlut(16384 * 2);
      fill(data);
      fill(tlut);
      const unsigned entries = run % 3 == 0 ? random() % 17000 : 16384, tlutFormat = run % 4;
      const std::uint8_t *lut = run % 11 == 0 ? nullptr : tlut.data();
      const std::size_t bytes = run % 13 == 0 ? data.size() - 1 : data.size();
      std::vector<std::uint8_t> now, was;
      const unsigned n = std::min(entries, 16384u);
      const bool a = GxDecodeTexture(data.data(), bytes, format, w, h, lut, n, tlutFormat, now);
      const bool b = ref::GxDecodeTexture(data.data(), bytes, format, w, h, lut, n, tlutFormat, was);
      cases++;
      if (a != b || now != was) {
        if (failed++ < 10)
          std::printf("differs: format %u, %u x %u, run %u\n", format, w, h, run);
      }
    }
  for (unsigned format : formats) {  // the speed, for the log
    std::vector<std::uint8_t> data(GxTextureLevelBytes(format, 256, 256)), tlut(16384 * 2), out;
    fill(data);
    fill(tlut);
    double ms[2];
    for (int which = 0; which < 2; which++) {
      const auto from = std::chrono::steady_clock::now();
      for (int i = 0; i < 100; i++)
        (which ? GxDecodeTexture : ref::GxDecodeTexture)(data.data(), data.size(), format, 256, 256, tlut.data(),
                                                         16384, 2, out);
      ms[which] = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    }
    std::printf("format %2u: %.1f ms -> %.1f ms (100 x 256 x 256)\n", format, ms[0], ms[1]);
  }
  std::printf("%u cases, %u differ\n", cases, failed);
  return failed ? 1 : 0;
}
