/* One vertex of the skinning loop (patch 0021, trans.cpp CalcSk1): the palette matrix (12 floats, columns) times
 * the input, three fused multiply-adds a row from the translation, times the store scale, truncated and clamped.
 * With NEON and VFPv4 the three rows are done at once. NEON reads and writes denormals as zero; they are far
 * below one step of the integer result, so the stored values are the same. */
#pragma once

#include "re4_ppc.h"
#if defined(__ARM_NEON) && defined(__ARM_FEATURE_FMA)
#include <arm_neon.h>
#define RE4_SKIN_NEON 1
#endif

static inline void re4_skin_vertex(void* dst, const void* src, unsigned i, const float* m, float ld, float st,
                                   int bytes)
{
#ifdef RE4_SKIN_NEON
    int16x4_t in;
    if (bytes) {
        uint32_t word;
        __builtin_memcpy(&word, (const signed char*) src + i * 4, 4);
        in = vget_low_s16(vmovl_s8(vreinterpret_s8_u32(vdup_n_u32(word))));
    } else {
        in = vld1_s16((const int16_t*) src + i * 4);
    }
    const float32x4_t v = vmulq_n_f32(vcvtq_f32_s32(vmovl_s16(in)), ld);
    /* the fourth column from one float earlier, so as not to read past the matrix */
    const float32x4_t last = vld1q_f32(m + 8);
    float32x4_t r = vextq_f32(last, last, 1);
    r = vfmaq_f32(r, vld1q_f32(m), vdupq_lane_f32(vget_low_f32(v), 0));
    r = vfmaq_f32(r, vld1q_f32(m + 3), vdupq_lane_f32(vget_low_f32(v), 1));
    r = vfmaq_f32(r, vld1q_f32(m + 6), vdupq_lane_f32(vget_high_f32(v), 0));
    /* truncates, saturates, NaN to 0: re4_quantize */
    const int16x4_t q = vqmovn_s32(vcvtq_s32_f32(vmulq_n_f32(r, st)));
    if (bytes) {
        const int8x8_t b = vqmovn_s16(vcombine_s16(q, q));
        signed char* out = (signed char*) dst + i * 3;
        vst1_lane_s8(out, b, 0);
        vst1_lane_s8(out + 1, b, 1);
        vst1_lane_s8(out + 2, b, 2);
    } else {
        int16_t* out = (int16_t*) dst + i * 3;
        vst1_lane_s16(out, q, 0);
        vst1_lane_s16(out + 1, q, 1);
        vst1_lane_s16(out + 2, q, 2);
    }
#else
    float v[3];
    float r[3];
    int k;
    if (bytes) {
        const signed char* in = (const signed char*) src + i * 4;
        for (k = 0; k < 3; k++) {
            v[k] = (float) in[k] * ld;
        }
    } else {
        const short* in = (const short*) src + i * 4;
        for (k = 0; k < 3; k++) {
            v[k] = (float) in[k] * ld;
        }
    }
    for (k = 0; k < 3; k++) {
        r[k] = __builtin_fmaf(m[6 + k], v[2], __builtin_fmaf(m[3 + k], v[1], __builtin_fmaf(m[k], v[0], m[9 + k])));
    }
    for (k = 0; k < 3; k++) {
        if (bytes) {
            ((signed char*) dst)[i * 3 + k] = (signed char) re4_quantize(r[k] * st, -128.0f, 127.0f);
        } else {
            ((short*) dst)[i * 3 + k] = (short) re4_quantize(r[k] * st, -32768.0f, 32767.0f);
        }
    }
#endif
}
