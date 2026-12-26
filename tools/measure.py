"""measure.py name A|B : how far a developed render is from its photograph, pixel by pixel and again after both are blurred to the size of a window pane."""
import sys, numpy as np, cv2, flip_evaluator
from dev import *
CROP = dict(A=(0, 0, 5700, 4030), B=(0, 0, 6762, 4517))
def run(t, cam):
    im = cv2.imread(f"/tmp/{t}.png"); h, w = im.shape[:2]; p = photo(cam, h, w, *CROP[cam]); i = ids(U + t + "_id.exr"); land = i > 0; out = {}
    for name, s in (("as rendered", 1), ("blurred over 8 px", 8), ("blurred over 24 px", 24)):
        a, b = im.astype(np.float32), p.astype(np.float32)
        if s > 1: a, b = cv2.GaussianBlur(a, (0, 0), s / 2), cv2.GaussianBlur(b, (0, 0), s / 2)
        e = np.abs(a - b).mean(2); f, m, _ = flip_evaluator.evaluate(np.clip(b[..., ::-1] / 255, 0, 1).astype(np.float32), np.clip(a[..., ::-1] / 255, 0, 1).astype(np.float32), "LDR", inputsRGB=True, applyMagma=False); f = np.asarray(f).reshape(h, w, -1)[..., 0]
        print("%-20s mean difference %5.1f of 255 everywhere, %5.1f off the sky | FLIP %.3f everywhere, %.3f off the sky" % (name, e.mean(), e[land].mean(), m, f[land].mean()))
if __name__ == "__main__": run(sys.argv[1], sys.argv[2])
