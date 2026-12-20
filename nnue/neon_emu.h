// neon_emu.h - gia lap cac lenh NEON (arm_neon.h) bang C++ thuan, CHI de kiem thu nnue_simd.h tren may x86 (-DKAMI_NEON_EMU).
// Moi ham lam dung nhu mo ta cua ARM (so hoc vong cho +,-,*, nhan mo rong cho vmlal).
#pragma once
#include <stdint.h>
#include <string.h>
struct int16x4_t { int16_t v[4]; };
struct int16x8_t { int16_t v[8]; };
struct int32x4_t { int32_t v[4]; };
static inline int16x8_t vld1q_s16(const int16_t* p) { int16x8_t r; memcpy(r.v, p, 16); return r; }
static inline void vst1q_s16(int16_t* p, int16x8_t a) { memcpy(p, a.v, 16); }
static inline int16x8_t vdupq_n_s16(int16_t x) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = x; return r; }
static inline int32x4_t vdupq_n_s32(int32_t x) { int32x4_t r; for (int i = 0; i < 4; i++) r.v[i] = x; return r; }
static inline int16x8_t vaddq_s16(int16x8_t a, int16x8_t b) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = (int16_t)(uint16_t)((uint32_t)(uint16_t)a.v[i] + (uint16_t)b.v[i]); return r; }
static inline int16x8_t vsubq_s16(int16x8_t a, int16x8_t b) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = (int16_t)(uint16_t)((uint32_t)(uint16_t)a.v[i] - (uint16_t)b.v[i]); return r; }
static inline int16x8_t vmulq_s16(int16x8_t a, int16x8_t b) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = (int16_t)(uint16_t)((uint32_t)(int32_t)a.v[i] * (uint32_t)(int32_t)b.v[i]); return r; }
static inline int16x8_t vmaxq_s16(int16x8_t a, int16x8_t b) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = a.v[i] > b.v[i] ? a.v[i] : b.v[i]; return r; }
static inline int16x8_t vminq_s16(int16x8_t a, int16x8_t b) { int16x8_t r; for (int i = 0; i < 8; i++) r.v[i] = a.v[i] < b.v[i] ? a.v[i] : b.v[i]; return r; }
static inline int16x4_t vget_low_s16(int16x8_t a) { int16x4_t r; for (int i = 0; i < 4; i++) r.v[i] = a.v[i]; return r; }
static inline int32x4_t vmlal_s16(int32x4_t acc, int16x4_t b, int16x4_t c) { int32x4_t r; for (int i = 0; i < 4; i++) r.v[i] = (int32_t)((uint32_t)acc.v[i] + (uint32_t)((int32_t)b.v[i] * (int32_t)c.v[i])); return r; }
static inline int32x4_t vmlal_high_s16(int32x4_t acc, int16x8_t b, int16x8_t c) { int32x4_t r; for (int i = 0; i < 4; i++) r.v[i] = (int32_t)((uint32_t)acc.v[i] + (uint32_t)((int32_t)b.v[4 + i] * (int32_t)c.v[4 + i])); return r; }
static inline int64_t vaddlvq_s32(int32x4_t a) { return (int64_t)a.v[0] + a.v[1] + a.v[2] + a.v[3]; }
