#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""AXO-1's drum library, synthesised from scratch (no samples of anything): each hit is made here with
far more DSP than the FM-1 could spare, then stored as 8-bit mu-law for the sampler (dsp/axo.c).
  tools/gen_drums.py OUT.h [WAVDIR]"""
import sys
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve

SR = 44100
rs = np.random.RandomState(1998)
def T(d): return np.arange(int(d * SR)) / SR
def N(d): return rs.uniform(-1, 1, int(d * SR))
def bp(x, lo, hi, o=2): return sosfilt(butter(o, [lo, min(hi, SR*.49)], 'band', fs=SR, output='sos'), x)
def hp(x, f, o=2): return sosfilt(butter(o, f, 'high', fs=SR, output='sos'), x)
def lp(x, f, o=2): return sosfilt(butter(o, f, 'low', fs=SR, output='sos'), x)
def ex(d, t): return np.exp(-T(d) / t)
def sat(x, k): return np.tanh(x * k) / np.tanh(k)
def nrm(x, p=.97): return x / np.max(np.abs(x)) * p
def fade(x, ms=6):
    n = min(len(x), int(ms * SR / 1000)); x = x.copy(); x[-n:] *= np.linspace(1, 0, n) ** 2; return x
def tone(d, f0, f1, tp):
    t = T(d); f = f1 + (f0 - f1) * np.exp(-t / tp); return np.sin(2 * np.pi * np.cumsum(f) / SR)
def room(x, amt, t=.09, lo=300, hi=7000, pre=.004):
    ir = N(t * 3) * np.exp(-T(t * 3) / t); ir = bp(ir, lo, hi); ir /= np.sqrt(np.sum(ir ** 2))
    w = fftconvolve(x, np.concatenate([np.zeros(int(pre * SR)), ir]))
    y = np.zeros(len(w)); y[:len(x)] += x; return y + w * amt
def metal(d, base, ratios, fm=0.0):
    t = T(d); y = np.zeros(len(t))
    for i, r in enumerate(ratios):
        p = base * r * t + rs.rand()
        y += np.sign(np.sin(2 * np.pi * p + fm * np.sin(2 * np.pi * p * 1.41)))
    return y / len(ratios)
R808 = [2.0, 3.0, 4.16, 5.43, 6.79, 8.21]
S = {}

def clap(d, tail, f, spread, rm, seed):
    global rs
    rs = np.random.RandomState(seed)
    y = np.zeros(int(d * SR)); t = T(d)
    for k, o in enumerate([0, .0105, .0205, .0305][:spread]):
        i = int(o * SR); e = np.exp(-t[:len(y) - i] / (.0028 if k < spread - 1 else tail))
        y[i:] += N(d)[:len(y) - i] * e * (.75 + .1 * k)
    y = bp(y, f * .62, f * 2.6) + .35 * hp(y, 5200)
    return sat(nrm(room(y, rm, .11, 500, 8000)), 1.8)
S['CLAP'] = clap(.30, .055, 1150, 4, .5, 11)
S['CLAP2'] = clap(.42, .11, 900, 4, 1.1, 12)

def snare(d, f0, f1, tb, tn, nl, lo, hi, k, rm, seed):
    global rs
    rs = np.random.RandomState(seed)
    b = tone(d, f0 * 2.2, f0, .006) * ex(d, tb) + .55 * tone(d, f1 * 1.6, f1, .005) * ex(d, tb * .6)
    n = bp(N(d), lo, hi) ; n /= np.max(np.abs(n)); n *= .75 * ex(d, tn) + .55 * ex(d, tn * .16)
    c = hp(N(d), 3500) * ex(d, .0016)
    return sat(nrm(room(b + nl * n + .5 * c, rm, .06, 400, 9000)), k)
S['SNARE'] = snare(.30, 185, 330, .055, .075, 1.0, 900, 11000, 2.0, .30, 21)
S['SNDNB'] = snare(.30, 196, 392, .075, .060, 1.15, 1500, 13000, 3.4, .55, 22)
S['SNELE'] = snare(.26, 172, 280, .070, .050, .75, 1800, 12000, 1.7, .10, 23)
S['GHOST'] = snare(.14, 215, 410, .022, .030, .9, 1400, 9000, 1.4, .45, 24)
rs = np.random.RandomState(31)
d = .12; S['RIM'] = sat(nrm(room(tone(d, 1900, 1720, .002) * ex(d, .007) + .8 * tone(d, 560, 480, .003) * ex(d, .012) + .3 * hp(N(d), 3000) * ex(d, .002), .5, .05)), 2)

def hat(d, tau, base, nz, hpf, seed, pk=.004):
    global rs
    rs = np.random.RandomState(seed)
    m = metal(d, base, R808, .8); y = (1 - nz) * m + nz * N(d)
    y = hp(bp(y, hpf, 17500, 2), hpf * .9, 2); y /= np.max(np.abs(y))
    e = .65 * ex(d, tau) + .35 * ex(d, pk)
    return sat(nrm(y * e), 1.5)
S['CH'] = hat(.09, .020, 540, .55, 7200, 41)
S['CH2'] = hat(.07, .013, 410, .15, 6400, 42)
S['OH'] = hat(.36, .115, 540, .5, 6400, 43)
S['OH2'] = hat(.30, .090, 410, .2, 5600, 44)
rs = np.random.RandomState(45)
d = .85; bell = sum(np.sin(2*np.pi*f*T(d) + 1.1*np.sin(2*np.pi*f*1.483*T(d))*ex(d, .12)) * a for f, a in ((3170, .6), (4420, .45), (5230, .4), (6890, .35)))
w = bp(metal(d, 620, [2, 2.76, 3.93, 5.31, 7.1, 9.3], 1.2) + .5 * N(d), 4200, 16000)
S['RIDE'] = nrm(.42 * nrm(bell) * (.5 * ex(d, .03) + .5 * ex(d, .30)) + .7 * nrm(w) * (.55 * ex(d, .012) + .3 * ex(d, .28)))
rs = np.random.RandomState(46)
d = 1.7; w = metal(d, 330, [2.1, 3.17, 4.33, 5.77, 7.9, 10.3, 13.1], 2.5) * .55 + N(d)
S['CRASH'] = nrm(sat(nrm(hp(bp(w, 2600, 16500), 2400)) * (.45 * ex(d, .06) + .55 * ex(d, .48)), 1.4))
rs = np.random.RandomState(47)
d = .11; t = T(d); S['SHAKE'] = nrm(bp(N(d), 4800, 12500) * np.minimum(t / .016, 1) ** 1.5 * np.exp(-np.maximum(t - .016, 0) / .020))

def drum(d, f0, f1, tp, ta, nz, k, rm, seed, ov=.25, r=1.59):
    global rs
    rs = np.random.RandomState(seed)
    y = tone(d, f0, f1, tp) * ex(d, ta) + ov * tone(d, f0 * r, f1 * r, tp) * ex(d, ta * .4) + nz * bp(N(d), 1200, 7000) * ex(d, .004)
    return sat(nrm(room(y, rm, .05, 200, 6000)), k)
S['CONGA'] = drum(.26, 320, 262, .010, .070, .5, 1.5, .35, 51)
S['CONGAL'] = drum(.30, 240, 178, .012, .095, .5, 1.6, .35, 52)
S['TOM'] = drum(.42, 210, 104, .030, .130, .35, 2.2, .45, 53)
S['TABLA'] = drum(.24, 260, 415, .018, .055, .6, 1.4, .3, 54, .5, 2.02)
S['BLOCK'] = drum(.11, 1250, 1130, .003, .016, .4, 1.3, .5, 55, .6, 1.52)
rs = np.random.RandomState(56)
d = .24; S['COWB'] = nrm(room(bp(np.sign(np.sin(2*np.pi*562*T(d))) + np.sign(np.sin(2*np.pi*845*T(d))), 520, 3800) * (.6 * ex(d, .010) + .4 * ex(d, .075)), .2))
d = .26; t = T(d); S['METAL'] = nrm(room(np.sin(2*np.pi*740*t + 5*np.sin(2*np.pi*1187*t)*ex(d,.05)) * ex(d, .055), .7, .08))
d = .22; S['ZAP'] = sat(nrm(tone(d, 5200, 110, .022) * ex(d, .060)), 2)
rs = np.random.RandomState(57)
d = .05; S['CLICK'] = nrm(bp(N(d), 1800, 9000) * ex(d, .0022) + .6 * tone(d, 3000, 900, .001) * ex(d, .003))

LOW = {'CRASH': 32000, 'TOM': 22050, 'CONGAL': 22050, 'CONGA': 22050, 'TABLA': 22050, 'COWB': 22050}
MU = 255.0
def mulaw(x):
    y = np.sign(x) * np.log1p(MU * np.abs(x)) / np.log1p(MU)
    return np.clip(np.round(y * 127), -127, 127).astype(int) + 128
def main():
    out = open(sys.argv[1], 'w', newline='\n'); off = 0; rows = []; data = []
    for k, x in S.items():
        x = fade(nrm(x)); cut = np.nonzero(np.abs(x) > .0025)[0][-1] + 1; x = fade(x[:cut]); r = SR
        if k in LOW:
            r = LOW[k]; x = lp(x, r * .45, 6); n = int(len(x) * r / SR); x = np.interp(np.arange(n) * SR / r, np.arange(len(x)), x)
        m = mulaw(nrm(x)); m = np.append(m, [128, 128]); rows.append((k, off, len(m) - 2, r)); data.append(m); off += len(m)
        if len(sys.argv) > 2:
            from scipy.io import wavfile
            wavfile.write(f"{sys.argv[2]}/{k}.wav", r, (nrm(x) * 32767).astype(np.int16))
    d = np.concatenate(data)
    out.write("/* generated by tools/gen_drums.py */\nenum { " + ", ".join(f"S_{r[0]}" for r in rows) + ", S_N };\n")
    out.write("static const struct { uint32_t off, len; uint32_t inc; } SMP[S_N] = {\n" + "".join(f"  {{{r[1]}u, {r[2]}u, {round(r[3] / SR * 65536)}u}}, /* {r[0]} */\n" for r in rows) + "};\n")
    out.write(f"static const uint8_t SMPD[{len(d)}] = {{\n")
    for i in range(0, len(d), 32): out.write(",".join(map(str, d[i:i + 32])) + ",\n")
    out.write("};\n"); print(f"drums: {len(rows)} hits, {len(d)} B")
main()
