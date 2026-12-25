// Doi chieu nhan NEON (hoac gia lap) voi scalar tren du lieu ngau nhien + cuc doan. Bien dich: -DKAMI_NEON_EMU (x86) hoac tren aarch64.
#include "nnue_simd.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace nn;
static uint32_t rs = 12345; static uint32_t rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int main() {
  int bad = 0; long tests = 0;
#ifdef KAMI_NEON
  printf("NEON path: BAT\n");
#else
  printf("NEON path: TAT (chi scalar)\n");
#endif
  for (int H : {8, 64, 128, 256, 512}) for (int mode = 0; mode < 6; mode++) for (int it = 0; it < 3000; it++) {
    std::vector<int16_t> a(H), w(H), s(H), wa(H), wb(H), wc(H), d1(H), d2(H), r1(H), r2(H);
    for (int i = 0; i < H; i++) {
      int16_t av, wv;
      switch (mode) {
        case 0: av = (int16_t)(rnd() % 700) - 200; wv = (int16_t)(rnd() % 255) - 127; break;       // quanh vung ReLU
        case 1: av = 255; wv = 128; break;                                                         // cuc dai duong
        case 2: av = 255; wv = -128; break;                                                        // cuc dai am
        case 3: av = (int16_t)rnd(); wv = (int16_t)(rnd() % 257) - 128; break;                      // acc tuy y 16 bit
        case 4: av = (rnd() & 1) ? 32767 : -32768; wv = (int16_t)(rnd() % 257) - 128; break;        // bien int16
        default: av = (int16_t)(rnd() % 256); wv = (rnd() & 1) ? 127 : -127; break; }
      a[i] = av; w[i] = wv; s[i] = (int16_t)rnd(); wa[i] = (int16_t)rnd(); wb[i] = (int16_t)rnd(); wc[i] = (int16_t)rnd();
    }
    int64_t x = dotScalar(a.data(), w.data(), H), y = dot(a.data(), w.data(), H, true);
    if (x != y) { if (bad < 5) printf("dot lech H=%d mode=%d: %lld vs %lld\n", H, mode, (long long)x, (long long)y); bad++; }
    mv1(d1.data(), s.data(), wb.data(), wa.data(), H); for (int i = 0; i < H; i++) r1[i] = (int16_t)(s[i] + wb[i] - wa[i]);
    if (d1 != r1) { bad++; if (bad < 5) printf("mv1 lech\n"); }
    mv2(d2.data(), s.data(), wb.data(), wa.data(), wc.data(), H); for (int i = 0; i < H; i++) r2[i] = (int16_t)(s[i] + wb[i] - wa[i] - wc[i]);
    if (d2 != r2) { bad++; if (bad < 5) printf("mv2 lech\n"); }
    tests++;
  }
  printf("%ld bo thu, loi: %d\n", tests, bad); return bad != 0;
}
