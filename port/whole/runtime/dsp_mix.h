// The two whole-number loops of the sound mixer (dsp.cpp) that NEON can do eight samples at a time, with the
// same results. `n` is a multiple of 8.
#pragma once

#include <stdint.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

namespace dspmix {

#ifdef __ARM_NEON
// The volumes of the next eight samples, and the step to the eight after them (16-bit, wrapping).
inline uint16x8_t ramp8(uint16_t volume, uint16_t delta)
{
    static const uint16_t kIndex[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    return vmlaq_n_u16(vdupq_n_u16(volume), vld1q_u16(kIndex), delta);
}

// clamp16(sample * volume >> 15): the shift cuts off, the narrowing saturates.
inline int16x8_t scale8(int16x8_t s, uint16x8_t v)
{
    const int32x4_t lo = vmulq_s32(vmovl_s16(vget_low_s16(s)), vreinterpretq_s32_u32(vmovl_u16(vget_low_u16(v))));
    const int32x4_t hi = vmulq_s32(vmovl_s16(vget_high_s16(s)), vreinterpretq_s32_u32(vmovl_u16(vget_high_u16(v))));
    return vcombine_s16(vqshrn_n_s32(lo, 15), vqshrn_n_s32(hi, 15));
}
#else
inline int16_t scale1(int16_t s, uint16_t v)
{
    const int32_t x = (int32_t) s * (int32_t) v >> 15;
    return (int16_t) (x < -32768 ? -32768 : x > 32767 ? 32767 : x);
}
#endif

// s[i] = s[i] at the volume, which moves by `delta` a sample. Returns the volume after the last one.
inline uint16_t envelope(int16_t* s, int n, uint16_t volume, uint16_t delta)
{
#ifdef __ARM_NEON
    uint16x8_t v = ramp8(volume, delta);
    const uint16x8_t step = vdupq_n_u16((uint16_t) (delta * 8));
    for (int i = 0; i < n; i += 8, v = vaddq_u16(v, step)) {
        vst1q_s16(s + i, scale8(vld1q_s16(s + i), v));
    }
    return (uint16_t) (volume + delta * n);
#else
    for (int i = 0; i < n; i++) {
        s[i] = scale1(s[i], volume);
        volume = (uint16_t) (volume + delta);
    }
    return volume;
#endif
}

// Adds the samples at the volume to the bus; `delta` 0 for no ramp. Returns the last sample added.
inline int16_t mix(int32_t* bus, const int16_t* in, int n, uint16_t& volume, uint16_t delta)
{
#ifdef __ARM_NEON
    uint16x8_t v = ramp8(volume, delta);
    const uint16x8_t step = vdupq_n_u16((uint16_t) (delta * 8));
    int16x8_t x = vdupq_n_s16(0);
    for (int i = 0; i < n; i += 8, v = vaddq_u16(v, step)) {
        x = scale8(vld1q_s16(in + i), v);
        vst1q_s32(bus + i, vaddw_s16(vld1q_s32(bus + i), vget_low_s16(x)));
        vst1q_s32(bus + i + 4, vaddw_s16(vld1q_s32(bus + i + 4), vget_high_s16(x)));
    }
    volume = (uint16_t) (volume + delta * n);
    return vgetq_lane_s16(x, 7);
#else
    int16_t last = 0;
    for (int i = 0; i < n; i++) {
        last = scale1(in[i], volume);
        bus[i] += last;
        volume = (uint16_t) (volume + delta);
    }
    return last;
#endif
}

}  // namespace dspmix
