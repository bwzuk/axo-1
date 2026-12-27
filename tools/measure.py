#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/measure.py WAV...: loudness (BS.1770 gated), peak, crest, width, the balance by band, each 8 s window's LUFS"""
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter, welch
def kw(x):
    x = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], x, axis=0)
    return lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], x, axis=0)
def lufs(x):
    y = kw(x); n = 17640; h = n // 4
    p = np.array([np.sum(np.mean(y[i:i+n] ** 2, axis=0)) for i in range(0, max(1, len(y) - n), h)]) + 1e-12
    l = -.691 + 10 * np.log10(p); g = l > -70
    if not g.any(): return -99
    r = -.691 + 10 * np.log10(p[g].mean()) - 10; return -.691 + 10 * np.log10(p[g & (l > r)].mean())
B = [(20, 60), (60, 120), (120, 250), (250, 500), (500, 1000), (1000, 2000), (2000, 4000), (4000, 8000), (8000, 16000)]
for f in sys.argv[1:]:
    sr, x = wavfile.read(f); x = x.astype(float) / 32768
    m, s = x.mean(1), (x[:, 0] - x[:, 1]) / 2
    fr, P = welch(m, sr, nperseg=8192)
    tot = P[(fr > 20) & (fr < 16000)].sum()
    b = [10 * np.log10(P[(fr >= lo) & (fr < hi)].sum() / tot + 1e-9) for lo, hi in B]
    w = [lufs(x[i:i + 8 * sr]) for i in range(0, len(x) - 4 * sr, 8 * sr)]
    pk = np.abs(x).max(); rms = np.sqrt((x ** 2).mean()) + 1e-9
    print(f"{f.split('/')[-1]:22s} LUFS {lufs(x):6.1f} pk {20*np.log10(pk+1e-9):5.1f} crest {20*np.log10(pk/rms):4.1f} dc {x.mean():+.4f} S/M {10*np.log10((s**2).mean()/((m**2).mean()+1e-12)+1e-9):5.1f} | " + " ".join(f"{v:5.1f}" for v in b))
    if len(w) > 1: print("    8s:", " ".join(f"{v:.0f}" for v in w))
