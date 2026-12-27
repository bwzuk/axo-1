#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each layer and each patch alone, before the master: loudness (LUFS), RMS, peak (dBFS, unity)"""
import subprocess, sys, os, itertools
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from scipy.io import wavfile
sys.path.insert(0, 'tools')
tmp = sys.argv[1]
import importlib.util
src = open('tools/measure.py').read().split("B = [")[0]; exec(src)
def run(job):
    name, w, opts = job; f = f"{tmp}/{name}.wav"
    subprocess.run(["node", "tools/listen.mjs", f, str(w), "7", "26", "raw=1", "set=1:0", "set=47:1", *opts], check=True, capture_output=True)
    sr, x = wavfile.read(f); x = x.astype(float) / 32768 * 4; x = x[10 * sr:]
    return name, lufs(x), 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-6), 20 * np.log10(np.abs(x).max() + 1e-6)
W = ["dub", "tek", "psy", "dnb", "ele", "drf"]; L = ["kick", "snare", "hat", "perc", "bass", "chord", "lead", "atmos"]
jobs = [(f"{w}_{l}", i, [f"only={k}", "goto=3"]) for i, w in enumerate(W) for k, l in enumerate(L)]
if len(sys.argv) > 2: jobs = []
jobs += [(f"P_bass{b}", 2 if b in (3, 4) else 3 if b in (5, 6) else 4, ["only=4", f"set=12:{b}", "goto=3"]) for b in range(1, 9)]
jobs += [(f"P_chord{b}", 1, ["only=5", f"set=20:{b}", "goto=3"]) for b in range(1, 8)]
jobs += [(f"P_lead{b}", 1, ["only=6", f"set=28:{b}", "goto=3"]) for b in range(1, 9)]
with ThreadPoolExecutor(12) as ex: R = {r[0]: r[1:] for r in ex.map(run, jobs)}
if len(sys.argv) <= 2:
    print("      " + "".join(f"{l:>21s}" for l in L))
    for w in W: print(w.ljust(6) + "".join(f"{R[f'{w}_{l}'][0]:7.1f}{R[f'{w}_{l}'][1]:7.1f}{R[f'{w}_{l}'][2]:7.1f}" for l in L))
for k, v in R.items():
    if k[:2] == "P_": print(k.ljust(10), " ".join(f"{a:6.1f}" for a in v))
