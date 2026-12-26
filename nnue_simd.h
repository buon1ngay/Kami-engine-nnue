// nnue_simd.h - nhan tinh NNUE: ban scalar (chuan, dung de doi chieu) va ban NEON (arm64).
// NEON chi bat khi bien dich cho aarch64 (hoac -DKAMI_NEON_EMU de thu tren may x86 bang nnue/neon_emu.h). Tat bang -DKAMI_NO_NEON.
// Ca hai ban cho KET QUA GIONG HET (so nguyen chinh xac): nnue/test_simd.cpp doi chieu ngau nhien, gom ca gia tri cuc doan.
#pragma once
#include <cstdint>
#include <cstring>
#if defined(KAMI_NEON_EMU)
#include "nnue/neon_emu.h"
#define KAMI_NEON 1
#elif defined(__aarch64__) && defined(__ARM_NEON) && !defined(KAMI_NO_NEON)
#include <arm_neon.h>
#define KAMI_NEON 1
#endif
namespace nn {
// d = s + wb - wa  (H chia het cho 8; so hoc int16 vong, giong scalar)
static inline void mv1(int16_t* d, const int16_t* s, const int16_t* wb, const int16_t* wa, int H) {
#ifdef KAMI_NEON
  for (int i = 0; i < H; i += 8) vst1q_s16(d + i, vsubq_s16(vaddq_s16(vld1q_s16(s + i), vld1q_s16(wb + i)), vld1q_s16(wa + i)));
#else
  for (int i = 0; i < H; i++) d[i] = (int16_t)(s[i] + wb[i] - wa[i]);
#endif
}
// d = s + wb - wa - wc  (nuoc an quan)
static inline void mv2(int16_t* d, const int16_t* s, const int16_t* wb, const int16_t* wa, const int16_t* wc, int H) {
#ifdef KAMI_NEON
  for (int i = 0; i < H; i += 8)
    vst1q_s16(d + i, vsubq_s16(vsubq_s16(vaddq_s16(vld1q_s16(s + i), vld1q_s16(wb + i)), vld1q_s16(wa + i)), vld1q_s16(wc + i)));
#else
  for (int i = 0; i < H; i++) d[i] = (int16_t)(s[i] + wb[i] - wa[i] - wc[i]);
#endif
}
// sum_i clamp(a[i],0,255)^2 * w[i]   (scalar: cong int32 theo khoi 64 roi sang int64 - an toan voi |w|<=128, moi khoi 64 <= 5.3e8)
static inline int64_t dotScalar(const int16_t* a, const int16_t* w, int H) {
  int64_t raw = 0;
  for (int i0 = 0; i0 < H; i0 += 64) {
    int n = H - i0 < 64 ? H - i0 : 64; int32_t s = 0;
    for (int i = 0; i < n; i++) { int c = a[i0 + i]; c = c < 0 ? 0 : c > 255 ? 255 : c; s += w[i0 + i] * (c * c); }
    raw += s;
  }
  return raw;
}
// safe = (max|w| <= 128): khi do c*w vua trong int16 (255*128=32640) nen NEON dung (c*w)*c bang phep nhan 16 bit + cong tich 32 bit.
// Moi lan cong <= 255*255*128 = 8.3e6, moi lane cong <= H/4 so hang (H=512: 128) => <= 1.07e9 < 2^31: khong tran.
static inline int64_t dot(const int16_t* a, const int16_t* w, int H, bool safe) {
#ifdef KAMI_NEON
  if (safe) {
    const int16x8_t z = vdupq_n_s16(0), mx = vdupq_n_s16(255); int32x4_t acc = vdupq_n_s32(0);
    for (int i = 0; i < H; i += 8) {
      int16x8_t c = vminq_s16(vmaxq_s16(vld1q_s16(a + i), z), mx);
      int16x8_t t = vmulq_s16(c, vld1q_s16(w + i));
      acc = vmlal_s16(acc, vget_low_s16(t), vget_low_s16(c));
      acc = vmlal_high_s16(acc, t, c);
    }
    return vaddlvq_s32(acc);
  }
#endif
  (void)safe;
  return dotScalar(a, w, H);
}
}  // namespace nn
