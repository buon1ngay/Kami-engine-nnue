#!/usr/bin/env python3
"""Chinh 13 tham so TIM KIEM (cat tia / giam do sau) cho engine NNUE bang SPSA qua tu dau.
Chay o thu muc goc du an (cung cho voi engine.cpp):
  python3 nnue/stune.py run --net build/net.bin --hours 4 --games 48 --ms 50
  python3 nnue/stune.py validate --net build/net.bin --params stune_out/params_best.json --games 300 --ms 100
Moi tham so la HE SO NHAN quanh gia tri mac dinh (1.0 = mac dinh). Ket qua: tuned_search.h (chep vao goc du an de .so dung)."""
import argparse, json, math, os, random, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "stune_out")
SG = os.path.join(ROOT, "build", "sgame")
NAMES = ["futm1", "futm2", "futm3", "lmpt1", "lmpt2", "lmpt3", "le_tinh_diem", "le_null", "le_razor", "qdelta", "nguong_history", "do_sau_null_R", "he_so_lmr"]
DEF = [80, 150, 220, 10, 16, 24, 30, 150, 30, 120, 800, 7, 1.0]   # phai khop SPDEF trong engine.cpp
N = len(NAMES); LO, HI = 0.5, 1.8

def wfile(p, th): open(p, "w").write(" ".join("%.6f" % x for x in th))

def play(net, th_a, th_b, games, ms, seed, tag):
    pa, pb = os.path.join(OUT, "pA_%s.txt" % tag), os.path.join(OUT, "pB_%s.txt" % tag)
    wfile(pa, th_a); wfile(pb, th_b)
    out = subprocess.check_output([SG, str(games), str(ms), str(seed), net, pa, pb], cwd=ROOT).decode()
    for line in out.splitlines():
        if line.startswith("RES"): _, w, d, l = line.split(); return int(w), int(d), int(l)
    raise RuntimeError(out)

def match(net, th_a, th_b, games, ms, seed):
    workers = max(1, os.cpu_count() or 1)
    per = max(2, 2 * math.ceil(games / (2 * workers)))
    with ThreadPoolExecutor(workers) as ex:
        fs = [ex.submit(play, net, th_a, th_b, per, ms, seed * 1000 + i, "w%d" % i) for i in range(workers)]
        r = [f.result() for f in fs]
    return sum(x[0] for x in r), sum(x[1] for x in r), sum(x[2] for x in r)

def header(th):
    vals = ["%.4f" % (DEF[i] * th[i]) for i in range(N)]
    return "// sinh boi nnue/stune.py - tham so tim kiem da chinh cho NNUE. Chep vao goc du an (canh engine.cpp).\n" \
           "// Thu tu: " + ", ".join(NAMES) + "\n#define KAMI_SP_VALUES {" + ",".join(vals) + "}\n"

def save(th, avg, it):
    os.makedirs(OUT, exist_ok=True)
    json.dump({"names": NAMES, "params": th, "iter": it}, open(os.path.join(OUT, "params_last.json"), "w"), indent=1)
    json.dump({"names": NAMES, "default": DEF, "params": avg, "iter": it}, open(os.path.join(OUT, "params_best.json"), "w"), indent=1)
    open(os.path.join(OUT, "tuned_search.h"), "w").write(header(avg))

def run(a):
    os.makedirs(OUT, exist_ok=True)
    rnd = random.Random(a.seed); th = [1.0] * N
    t0 = time.time(); hist = []; it = 0
    while it < a.iters and time.time() - t0 < a.hours * 3600:
        ck = a.c0 / (1 + it) ** 0.101; ak = a.a0 / (1 + it / 50.0) ** 0.602
        delta = [rnd.choice((-1, 1)) for _ in range(N)]
        tp = [min(HI, max(LO, th[i] + ck * delta[i])) for i in range(N)]
        tm = [min(HI, max(LO, th[i] - ck * delta[i])) for i in range(N)]
        w, d, l = match(a.net, tp, tm, a.games, a.ms, it + 1)
        n = w + d + l; s = (w + 0.5 * d) / n if n else 0.5
        for i in range(N):
            th[i] = min(HI, max(LO, th[i] + ak * (2 * s - 1) * delta[i] / (2 * ck)))
        it += 1
        hist.append(list(th)); tail = hist[len(hist) // 2:]      # trung binh nua sau cac vong: giam nhieu
        avg = [sum(h[i] for h in tail) / len(tail) for i in range(N)]
        save(th, avg, it)
        print("vong %d: +%d =%d -%d  (diem %.2f)  %.0f phut" % (it, w, d, l, s, (time.time() - t0) / 60), flush=True)
        if it % 10 == 0: print("  he so:", " ".join("%s=%.2f" % (NAMES[i], avg[i]) for i in range(N)), flush=True)

def report(w, d, l):
    n = w + d + l; sb = (l + 0.5 * d) / n
    var = (l * (1 - sb) ** 2 + d * (0.5 - sb) ** 2 + w * sb ** 2) / n
    elo = 0 if sb <= 0 or sb >= 1 else 400 * math.log10(sb / (1 - sb))
    se = 0 if sb <= 0 or sb >= 1 else (400 / math.log(10)) * math.sqrt(var / n) / (sb * (1 - sb))
    return sb, elo, se

def validate(a):
    os.makedirs(OUT, exist_ok=True)
    th = json.load(open(a.params))["params"]
    w, d, l = match(a.net, [1.0] * N, th, a.games, a.ms, 777)    # A = mac dinh, B = da chinh
    sb, elo, se = report(w, d, l)
    msg = ("Mac dinh %d - hoa %d - da chinh %d | diem ban chinh %.1f%% => Elo(chinh - mac dinh) = %+.0f (sai so ~ +-%.0f) | %s"
           % (w, d, l, 100 * sb, elo, se, "DUNG ban chinh" if sb >= 0.53 else "KHONG dung (chua chac hon mac dinh)"))
    print(msg); open(os.path.join(OUT, "validate_result.txt"), "w").write(msg + "\n")

if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("cmd", choices=["run", "validate"])
    p.add_argument("--net", required=True); p.add_argument("--hours", type=float, default=4); p.add_argument("--iters", type=int, default=100000)
    p.add_argument("--games", type=int, default=48); p.add_argument("--ms", type=int, default=50)
    p.add_argument("--c0", type=float, default=0.10); p.add_argument("--a0", type=float, default=0.03)
    p.add_argument("--seed", type=int, default=1); p.add_argument("--params", default=os.path.join(OUT, "params_best.json"))
    a = p.parse_args()
    {"run": lambda: run(a), "validate": lambda: validate(a)}[a.cmd]()
