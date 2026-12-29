// nnue.h - Loi NNUE cho KamiEngine (bao ham trong engine.cpp, ben trong namespace kami::{anon}).
// Mang: 1260 dac trung (2 goc nhin x 14 loai quan tuong doi x 90 o) -> H (int16, tich luy tang dan)
//       -> SCReLU -> noi [ben di, ben kia] (2H) -> 1 dau ra, chon theo 1 trong NB "bucket" (so quan Xe/Ma/Phao con lai).
// Luong tu: acc = round(QA*(b + sum w)) ; a = clamp(acc,0,QA)^2 ; y = sum(Wo*a)/(QB*QA^2) + bo ; cp = y*SC.
// Dinh dang tep mang "KNN1" (little-endian): xem nn::load(). Khong co mang hoac tat => engine giong het ban v23.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <cstdio>
namespace nn {
static const int NIN = 1260 /* so dac trung moi nhom tuong; tong = NIN*kb */, QA = 255, QB = 64, SC = 400, HMAX = 512, NBMAX = 16;
struct Net {
  bool ok = false, wsafe = false; int H = 0, nb = 0, mode = 0, kb = 1;   // kb: so nhom o-tuong (1 = mang cu khong co nhom, 6 = nhom theo o tuong gap doi xung)
           // mode 0: tuyet doi (thay HCE), 1: phan du (cong vao HCE)
  std::vector<int16_t> fw, fb, ow; std::vector<int32_t> ob;
  uint32_t sum = 0;
};
static Net G; static int G_ON = 0, G_MIX = 100;
static inline int fidx(int persp, int pc, int sq) {
  int s = pc >> 3, t = (pc & 7) - 1, rt = (s == persp ? 0 : 7) + t;
  int q = persp ? (9 - sq / 9) * 9 + sq % 9 : sq;
  return rt * 90 + q;
}
// ---- dac trung theo o TUONG (kb=6): nhom = (hang tuong theo goc nhin 0..2) * 2 + (cot tuong sau khi gap doi xung: 3 hoac 4);
// neu tuong o cot 5..8 thi lat TRAI-PHAI toan bo ban cho goc nhin do (co lat = bit thap cua km). km = nhom*2 + co_lat. kb=1: km=0, khong lat.
static inline int kbm(int persp, int ksq, int kb) {
  if (kb <= 1) return 0;
  int r = ksq / 9, c = ksq % 9; int rr = persp ? 9 - r : r; if (rr < 0) rr = 0; if (rr > 2) rr = 2;
  int m = c > 4; int cc = m ? 8 - c : c; if (cc < 3) cc = 3; if (cc > 4) cc = 4;
  return (rr * 2 + (cc - 3)) * 2 + m;
}
static inline int fidxK(int persp, int pc, int sq, int km) {
  int s = pc >> 3, t = (pc & 7) - 1, rt = (s == persp ? 0 : 7) + t; int r = sq / 9, c = sq % 9; if (km & 1) c = 8 - c;
  int q = persp ? (9 - r) * 9 + c : r * 9 + c; return (km >> 1) * NIN + rt * 90 + q;
}
static inline int bucket(int att, int nb) { int a = att > 12 ? 12 : att; int b = (a * nb) / 13; return b >= nb ? nb - 1 : b; }
static inline int32_t rd32(const uint8_t* p) { int32_t v; memcpy(&v, p, 4); return v; }
// header: "KNN1", int32 H, nb, nin (=1260*kb, kb=1 hoac 6), mode, SC, QA, QB, 0 ; roi fw[nin*H] fb[H] ow[nb*2H] (int16) ob[nb] (int32)
static bool load(const uint8_t* d, int n) {
  if (n < 36 || memcmp(d, "KNN1", 4)) return false;
  int H = rd32(d + 4), nb = rd32(d + 8), nin = rd32(d + 12), mode = rd32(d + 16), sc = rd32(d + 20), qa = rd32(d + 24), qb = rd32(d + 28);
  if (H < 8 || H > HMAX || (H & 7) || nb < 1 || nb > NBMAX || (nin != NIN && nin != NIN * 6) || sc != SC || qa != QA || qb != QB || mode < 0 || mode > 1) return false;
  size_t need = 36 + (size_t)nin * H * 2 + (size_t)H * 2 + (size_t)nb * 2 * H * 2 + (size_t)nb * 4;
  if ((size_t)n != need) return false;
  Net t; t.H = H; t.nb = nb; t.mode = mode; t.kb = nin / NIN; const uint8_t* p = d + 36;
  t.fw.resize((size_t)nin * H); memcpy(t.fw.data(), p, t.fw.size() * 2); p += t.fw.size() * 2;
  t.fb.resize(H); memcpy(t.fb.data(), p, (size_t)H * 2); p += (size_t)H * 2;
  t.ow.resize((size_t)nb * 2 * H); memcpy(t.ow.data(), p, t.ow.size() * 2); p += t.ow.size() * 2;
  t.ob.resize(nb); memcpy(t.ob.data(), p, (size_t)nb * 4);
  uint32_t s = 2166136261u; for (int i = 0; i < n; i++) { s ^= d[i]; s *= 16777619u; } t.sum = s;
  { int m = 0; for (int16_t v : t.ow) { int a = v < 0 ? -(int)v : (int)v; if (a > m) m = a; } t.wsafe = (m <= 128); }   // NEON dung (c*w) 16 bit: can |w|<=128
  t.ok = true; G = std::move(t); return true;
}
static std::string info() {
  char b[200];
  if (!G.ok) { snprintf(b, sizeof b, "NNUE: khong co mang"); return b; }
  snprintf(b, sizeof b, "NNUE: %s H=%d nb=%d %s mix=%d%% id=%08x kb=%d", G_ON ? "BAT" : "tat", G.H, G.nb, G.mode ? "phan-du" : "tuyet-doi", G_MIX, G.sum, G.kb);
  return b;
}
}  // namespace nn
