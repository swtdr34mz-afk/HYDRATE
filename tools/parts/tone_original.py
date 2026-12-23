#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (DURST)
"""ORIGINAL skin: the rendered chassis and buttons in the first panel's tone (measured on its picture: cooler, the caps
near black).   tone_original.py RENDERS res/original"""
import glob, os, shutil, sys
import numpy as np
from PIL import Image
src, dst = sys.argv[1:3]
TINT = np.array([0.98, 1.0, 1.065])
for f in sorted(glob.glob(src + '/btn*_?.png')):
    a = np.asarray(Image.open(f).convert('RGBA')).astype(np.float32)
    a[..., :3] *= 0.62 * TINT
    Image.fromarray(a.clip(0, 255).astype(np.uint8), 'RGBA').save(os.path.join(dst, os.path.basename(f)))
a = np.asarray(Image.open(src + '/chassis.jpg').convert('RGB')).astype(np.float32)
x = np.linspace(0, 1, a.shape[1])[None, :, None]
a = a.mean(axis=2, keepdims=True) * (0.80 + 0.36 * np.clip(x / 0.75, 0, 1)) * TINT        # (the lamp's falloff a little flatter)
a += np.random.default_rng(1).random(a.shape)            # (rounded with a little noise and full colour: no steps in the tone)
Image.fromarray(a.clip(0, 255).astype(np.uint8)).save(dst + '/chassis.jpg', quality=95, subsampling=0)
for f in glob.glob(src + '/knob?.png'):
    shutil.copy(f, dst)
