"""bake.py : write a solve into the scene file: light, paints, haze, and each photograph's own sky as the camera sees it."""
import json, re, sys, numpy as np, cv2
from solve2 import *
from export_exr import exr
from skymap import dirs
CFG = "ladies/data/scene.cfg"
def read(): return {m[1]: np.array([float(x) for x in m[2].split(",")]) for m in (re.match(r"gain\.(\S+) = (.*)", l) for l in open(CFG)) if m}
def write(sun, sky, T, gain):
    L = [l for l in open(CFG) if not re.match(r"(gain\.|sun|sky\.gain|haze|backdrop|#  *sun)", l)]
    open(CFG, "w").writelines(L + ["# sun = azimuth (from straight on, towards the left), elevation, r, g, b, width. Solved from the photographs; develop with contrast %.3f, shoulder %.3f\n" % (T["g"], T["c"]), "sun = 7.5, 39.5, %.4f, %.4f, %.4f, .53\n" % tuple(np.array([88, 86, 78]) * sun), "sky.gain = %.5f, %.5f, %.5f\n" % tuple(sky), "haze = .10, .16, .25\n", "backdrop.image = data/backdrop_A.exr\n"] + ["gain.%s = %s\n" % (k, ", ".join("%.3f" % x for x in v)) for k, v in sorted(gain.items())])
def backdrops(T):
    H, W = 2048, 4096; v, u = np.meshgrid((np.arange(H) + .5) / H, (np.arange(W) + .5) / W, indexing="ij"); el = (.5 - v) * np.pi; az = (.25 - u) * 2 * np.pi
    for cam, xs, ys, ex in (("A", range(60, 5650, 215), range(60, 2300, 90), 1.0), ("B", range(60, 6700, 230), range(60, 2340, 60), T.get("exB", 1.0))):
        im = cv2.imread(f"ref/{dict(A='20922', B='20921')[cam]}.jpg").astype(np.float32); D, C = [], []
        for x in xs:
            for y in ys:
                c = im[y-20:y+20, x-20:x+20].reshape(-1, 3)[:, ::-1]
                if c.std(0).max() < 9 and c[:, 2].mean() > c[:, 0].mean() + 30: D.append(dirs(cam, (x, y))); C.append(untone(lin(c.mean(0) / 255), T["g"], T["c"]) / ex)
        D, C = np.array(D), np.log(np.array(C)); e, a = np.degrees(np.arcsin(D[:, 2])), np.degrees(np.arctan2(D[:, 1], D[:, 0])); a0 = np.median(a); B = lambda e, a: np.stack([np.ones_like(e), e, e**2, e**3, a, a**2, a * e], -1)
        q, *_ = np.linalg.lstsq(B(e / 10, (a - a0) / 10), C, rcond=None); err = np.abs(np.exp(B(e / 10, (a - a0) / 10) @ q) / np.exp(C) - 1); ge = np.clip(np.degrees(el), e.min() - 1.5, e.max() + .7); ga = np.clip((np.degrees(az) - a0 + 180) % 360 - 180, (a - a0).min() - 1, (a - a0).max() + 1)
        M = np.exp(B(ge / 10, ga / 10) @ q); exr(f"ladies/data/backdrop_{cam}.exr", M.astype(np.float32)); print("backdrop", cam, len(D), "samples, typical error %.1f%%" % (100 * np.median(err)))
