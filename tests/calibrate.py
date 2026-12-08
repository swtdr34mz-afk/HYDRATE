#!/usr/bin/env python3
"""DURST against a Hydrasynth measured with C0PYC4T: the knob curves in dsp/HydraCal.h moved, round after round, until
C0PYC4T measures DURST as it measured the Hydrasynth (envelopes, filter 1 cutoff); the LFO rate is set straight from Hz.
  tests/calibrate.py <hydrasynth profile.json (FILTER LP12 ADSR)> <hydrasynth profile.json (LFO RATE)> <c0pyc4t/core> [rounds]"""
import json, math, os, re, subprocess, sys
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROF, LFOP, CORE = sys.argv[1], sys.argv[2], sys.argv[3]
ROUNDS = int(sys.argv[4]) if len(sys.argv) > 4 else 4
KN = [0, 14, 29, 43, 57, 71, 86, 100]                         # (the plan's names for k/7)
CAL = os.path.join(ROOT, 'dsp/HydraCal.h')


def value(s):
    a = s.get('analysis') or {}
    g = lambda k: a.get(k) or 0
    t = s['test']
    if t == 'filter': return 0 if a.get('cutoffBeyond') else g('cutoffHz')
    if t == 'amp_attack': return g('riseMs')
    if t == 'amp_decay': return g('decay60Ms') or g('decayMs') * 3
    if t == 'amp_release': return g('release60Ms') or g('releaseMs') * 3
    if t == 'lfo': return g('modHz')
    return None


def tables():
    t = open(CAL).read()
    return {m.group(1): [float(v) for v in re.findall(r'(-?\d+\.\d+)f', m.group(2))] for m in re.finditer(r'(CAL_\w+)\[8\] = \{([^}]*)\}', t)}


def write(tb):
    t = open(CAL).read()
    for k, v in tb.items():
        t = re.sub(r'(%s\[8\] = \{)[^}]*' % k, lambda m: m.group(1) + ', '.join('%.5ff' % x for x in v), t)
    open(CAL, 'w').write(t)


def measure():
    src = ['tests/measure.cpp'] + sorted('dsp/' + f for f in os.listdir(os.path.join(ROOT, 'dsp')) if f.endswith('.cpp')) + [CORE + '/Copycat.cpp']
    subprocess.run(['g++', '-O2', '-std=c++17', '-D_USE_MATH_DEFINES', '-Idsp', '-I' + CORE, *src, '-o', '/tmp/hymeasure'], cwd=ROOT, check=True)
    out = subprocess.run(['/tmp/hymeasure', '1'], capture_output=True, text=True, check=True).stdout
    return {l.split('\t')[0].strip(): float(l.split('\t')[1]) for l in out.splitlines() if '\t' in l}


hw = {s['name'].strip(): value(s) for s in json.load(open(PROF))['steps']}
# the hardware's targets per knob point. The attack is measured only up to the note's length (~5 s): above, the attack
# follows the decay as at the points below (0.24 x). The release at the top went unmeasured: it follows the decay too.
T = {st: [hw.get(f'AMP {st} {k} %') or 0 for k in KN] for st in ('ATTACK', 'DECAY', 'RELEASE')}
T['ATTACK'][6:] = [0.24 * T['DECAY'][6], 0.24 * T['DECAY'][7]]
T['RELEASE'][7] = T['DECAY'][7] * T['RELEASE'][6] / T['DECAY'][6]
CUTS = sorted((int(m.group(1)), h) for n, h in hw.items() if (m := re.match(r'CUTOFF (\d+) %  RESO 0 %$', n)) and h and 10 < h < 15000)
TAB = {'ATTACK': 'CAL_ATK', 'DECAY': 'CAL_DEC', 'RELEASE': 'CAL_REL'}
LIMIT = {'ATTACK': 5000, 'DECAY': 1e9, 'RELEASE': 1e9}       # (DURST's attack measured up to here as well)
for rnd in range(ROUNDS + 1):
    pl = measure(); tb = tables(); err = []
    for st, name in TAB.items():
        for k in range(1, 8):
            h, p = T[st][k], pl.get(f'AMP {st} {KN[k]} %') or 0
            if h < 15: continue
            if p < 15 or p > LIMIT[st]:                           # (out of reach: on from the point below, as the hardware rises)
                if rnd < ROUNDS and T[st][k - 1] > 0: tb[name][k] = tb[name][k - 1] + math.log2(h / T[st][k - 1])
                continue
            r = math.log2(h / p); err.append(abs(r))
            if rnd < ROUNDS: tb[name][k] += 0.85 * r
    px = [int(n.split()[1]) for n in pl if re.match(r'CUTOFF \d+ %  RESO 0 %$', n) and pl[n] > 10]
    corr = []
    for x in px:
        n = f'CUTOFF {x} %  RESO 0 %'
        h = np.exp2(np.interp(x, [c[0] for c in CUTS], [math.log2(c[1]) for c in CUTS]))
        if CUTS[0][0] <= x <= CUTS[-1][0]:
            corr.append((x / 100, math.log2(h / pl[n]))); err.append(abs(corr[-1][1]))
    if rnd < ROUNDS and corr:
        for k in range(8):
            tb['CAL_CUT'][k] += 0.85 * 12.8 * float(np.interp(k / 7, [c[0] for c in corr], [c[1] for c in corr]))
        for k in range(1, 8): tb['CAL_CUT'][k] = max(tb['CAL_CUT'][k], tb['CAL_CUT'][k - 1] + 1)
        tb['CAL_CUT'][7] = min(max(tb['CAL_CUT'][7], 128.0), 140.0)
    print(f'round {rnd}: mean |error| {np.mean(err):.3f} octaves, worst {np.max(err):.3f}')
    if rnd < ROUNDS: write(tb)
# the LFO rate: its Hz straight from the hardware (0 % and 100 %: the range's ends; under 0.3 Hz the take was too short)
L = {s['name'].strip(): value(s) for s in json.load(open(LFOP))['steps']}
hz = [L.get(f'LFO RATE {k} %') or 0 for k in KN]
hz[0], hz[7] = 0.02, 150.0
hz[1] = math.sqrt(hz[0] * hz[2])
tb = tables(); tb['CAL_LFO'] = [math.log2(h) for h in hz]; write(tb)
for st in TAB: print(st, ' '.join(f'{KN[k]}%:{T[st][k]:.0f}/{pl.get(f"AMP {st} {KN[k]} %") or 0:.0f}' for k in range(8)))
print('CUTOFF', ' '.join(f'{x}:{pl[f"CUTOFF {x} %  RESO 0 %"]:.0f}' for x in px), '| hw', CUTS[::4])
print('LFO Hz', [round(h, 2) for h in hz])
