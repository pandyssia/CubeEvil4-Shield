#include "gx_texture.h"

#include <algorithm>
#include <cstring>

namespace re4gx {
namespace {

struct Tile {
  unsigned w, h, bytes;
};

Tile TileOf(unsigned format) {
  switch (format) {
  case kTexI4:
  case kTexC4:
  case kTexCMPR:
    return {8, 8, 32};
  case kTexI8:
  case kTexIA4:
  case kTexC8:
    return {8, 4, 32};
  case kTexRGBA8:
    return {4, 4, 64};
  default: // IA8, RGB565, RGB5A3, C14X2
    return {4, 4, 32};
  }
}

inline std::uint8_t X3(unsigned v) { return static_cast<std::uint8_t>((v << 5) | (v << 2) | (v >> 1)); }
inline std::uint8_t X4(unsigned v) { return static_cast<std::uint8_t>((v << 4) | v); }
inline std::uint8_t X5(unsigned v) { return static_cast<std::uint8_t>((v << 3) | (v >> 2)); }
inline std::uint8_t X6(unsigned v) { return static_cast<std::uint8_t>((v << 2) | (v >> 4)); }

// A texel as one word, its bytes R, G, B, A in memory (every target is little-endian).
inline std::uint32_t Rgba(unsigned r, unsigned g, unsigned b, unsigned a) { return r | g << 8 | b << 16 | a << 24; }
inline unsigned Be16(const std::uint8_t *p) { return static_cast<unsigned>(p[0] << 8 | p[1]); }

inline std::uint32_t Rgb565(unsigned v) { return Rgba(X5(v >> 11), X6((v >> 5) & 63), X5(v & 31), 255); }

inline std::uint32_t Rgb5a3(unsigned v) {
  if (v & 0x8000)
    return Rgba(X5((v >> 10) & 31), X5((v >> 5) & 31), X5(v & 31), 255);
  return Rgba(X4((v >> 8) & 15), X4((v >> 4) & 15), X4(v & 15), X3((v >> 12) & 7));
}

// IA8: the high byte is alpha, the low byte intensity.
inline std::uint32_t Ia8(unsigned v) { return (v & 255) * 0x010101u | (v >> 8) << 24; }

std::uint32_t Palette(unsigned index, const std::uint8_t *tlut, unsigned entries, unsigned format) {
  const unsigned v = tlut && index < entries ? Be16(tlut + index * 2) : 0;
  switch (format) {
  case kTlutRGB565:
    return Rgb565(v);
  case kTlutRGB5A3:
    return Rgb5a3(v);
  default:
    return Ia8(v);
  }
}

// 5/8 + 3/8 blend of the CMPR palette (as the hardware rounds it).
inline unsigned Blend(unsigned a, unsigned b) { return (a * 5 + b * 3) >> 3; }

void CmprBlock(const std::uint8_t *s, std::uint32_t *out, unsigned stride) {
  const unsigned c0 = Be16(s), c1 = Be16(s + 2);
  const unsigned r0 = X5(c0 >> 11), g0 = X6((c0 >> 5) & 63), b0 = X5(c0 & 31);
  const unsigned r1 = X5(c1 >> 11), g1 = X6((c1 >> 5) & 63), b1 = X5(c1 & 31);
  std::uint32_t colors[4];
  colors[0] = Rgba(r0, g0, b0, 255);
  colors[1] = Rgba(r1, g1, b1, 255);
  if (c0 > c1) {
    colors[2] = Rgba(Blend(r0, r1), Blend(g0, g1), Blend(b0, b1), 255);
    colors[3] = Rgba(Blend(r1, r0), Blend(g1, g0), Blend(b1, b0), 255);
  } else {
    colors[2] = Rgba((r0 + r1) / 2, (g0 + g1) / 2, (b0 + b1) / 2, 255);
    colors[3] = colors[2] & 0x00FFFFFFu;  // the same colour, transparent
  }
  for (unsigned y = 0; y < 4; y++, out += stride) {
    const unsigned bits = s[4 + y];
    out[0] = colors[bits >> 6];
    out[1] = colors[(bits >> 4) & 3];
    out[2] = colors[(bits >> 2) & 3];
    out[3] = colors[bits & 3];
  }
}

} // namespace

bool GxIsPaletted(unsigned format) { return format == kTexC4 || format == kTexC8 || format == kTexC14X2; }

unsigned GxPaletteEntries(unsigned format) {
  return format == kTexC4 ? 16 : format == kTexC8 ? 256 : 16384;
}

std::size_t GxTextureLevelBytes(unsigned format, unsigned width, unsigned height) {
  Tile t = TileOf(format);
  return static_cast<std::size_t>((width + t.w - 1) / t.w) * ((height + t.h - 1) / t.h) * t.bytes;
}

bool GxDecodeTexture(const std::uint8_t *data, std::size_t bytes, unsigned format, unsigned width,
                     unsigned height, const std::uint8_t *tlut, unsigned tlutEntries,
                     unsigned tlutFormat, std::vector<std::uint8_t> &rgba) {
  rgba.assign(static_cast<std::size_t>(width) * height * 4, 0);
  const Tile t = TileOf(format);
  const unsigned tilesX = (width + t.w - 1) / t.w, tilesY = (height + t.h - 1) / t.h;
  const bool known = format <= kTexRGBA8 || format == kTexC4 || format == kTexC8 || format == kTexC14X2 ||
                     format == kTexCMPR;
  if (!known || !data || bytes < static_cast<std::size_t>(tilesX) * tilesY * t.bytes)
    return false;
  const unsigned n = t.w * t.h;
  // a 4- or 8-bit palette converted once, not once a texel
  std::uint32_t lut[256];
  if (format == kTexC4 || format == kTexC8)
    for (unsigned i = 0; i < (format == kTexC4 ? 16u : 256u); i++)
      lut[i] = Palette(i, tlut, tlutEntries, tlutFormat);
  std::uint32_t tile[64];  // the largest tile: 8 x 8
  const std::uint8_t *s = data;
  for (unsigned ty = 0; ty < tilesY; ty++) {
    for (unsigned tx = 0; tx < tilesX; tx++, s += t.bytes) {
      // the tile into a w*h block, then the visible part out
      switch (format) {
      case kTexI4:
        for (unsigned i = 0; i < n / 2; i++) {
          tile[i * 2] = X4(s[i] >> 4) * 0x01010101u;
          tile[i * 2 + 1] = X4(s[i] & 15) * 0x01010101u;
        }
        break;
      case kTexI8:
        for (unsigned i = 0; i < n; i++)
          tile[i] = s[i] * 0x01010101u;
        break;
      case kTexIA4:
        for (unsigned i = 0; i < n; i++)
          tile[i] = X4(s[i] & 15) * 0x010101u | static_cast<std::uint32_t>(X4(s[i] >> 4)) << 24;
        break;
      case kTexIA8:
        for (unsigned i = 0; i < n; i++)
          tile[i] = Ia8(Be16(s + i * 2));
        break;
      case kTexRGB565:
        for (unsigned i = 0; i < n; i++)
          tile[i] = Rgb565(Be16(s + i * 2));
        break;
      case kTexRGB5A3:
        for (unsigned i = 0; i < n; i++)
          tile[i] = Rgb5a3(Be16(s + i * 2));
        break;
      case kTexRGBA8: // 32 bytes of A R pairs, then 32 bytes of G B pairs
        for (unsigned i = 0; i < n; i++)
          tile[i] = Rgba(s[i * 2 + 1], s[32 + i * 2], s[32 + i * 2 + 1], s[i * 2]);
        break;
      case kTexC4:
        for (unsigned i = 0; i < n / 2; i++) {
          tile[i * 2] = lut[s[i] >> 4];
          tile[i * 2 + 1] = lut[s[i] & 15];
        }
        break;
      case kTexC8:
        for (unsigned i = 0; i < n; i++)
          tile[i] = lut[s[i]];
        break;
      case kTexC14X2:
        for (unsigned i = 0; i < n; i++)
          tile[i] = Palette(Be16(s + i * 2) & 0x3FFF, tlut, tlutEntries, tlutFormat);
        break;
      case kTexCMPR: // four 4x4 DXT1 blocks: top left, top right, bottom left, bottom right
        for (unsigned b = 0; b < 4; b++)
          CmprBlock(s + b * 8, tile + (b >> 1) * 4 * t.w + (b & 1) * 4, t.w);
        break;
      }
      const unsigned px = tx * t.w;
      if (px >= width)
        continue;
      const std::size_t row = std::min(t.w, width - px) * 4u;
      for (unsigned y = 0; y < t.h && ty * t.h + y < height; y++)
        std::memcpy(rgba.data() + (static_cast<std::size_t>(ty * t.h + y) * width + px) * 4, tile + y * t.w, row);
    }
  }
  return true;
}

} // namespace re4gx
