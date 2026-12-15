#!/usr/bin/env python3
"""Find the frames where things change in a captured sequence: per-region mean abs diff between frames."""
import sys, glob, numpy as np
from PIL import Image
d = sys.argv[1]
regions = {  # x0,y0,x1,y1 at 1920x1080
  'tiles': (1180, 230, 1700, 420), 'counter': (1500, 820, 1850, 1000), 'story': (60, 820, 1450, 1000),
  'monitor': (120, 150, 1100, 700), 'ivi': (1180, 150, 1780, 700)}
fs = sorted(glob.glob(d + '/f_*.jpg'))
prev = None
for i, f in enumerate(fs):
    im = np.asarray(Image.open(f).convert('L'), dtype=np.int16)
    if prev is not None:
        hits = []
        for k, (x0, y0, x1, y1) in regions.items():
            v = np.abs(im[y0:y1, x0:x1] - prev[y0:y1, x0:x1]).mean()
            if v > 0.8: hits.append(f'{k}={v:.1f}')
        if hits: print(f'{i:4d} {i/30:6.2f}s', ' '.join(hits))
    prev = im
