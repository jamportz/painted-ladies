"""widesky.py : the sky for viewpoints nobody photographed. Inside the two photographs' own patches it is their sky; outside, the Preetham model carries it on from the edge."""
import json, numpy as np, cv2
from solve2 import *
from export_exr import exr
from skymap import dirs, preetham
T = json.load(open("tone.json")); H, W = 2048, 4096; v, u = np.meshgrid((np.arange(H) + .5) / H, (np.arange(W) + .5) / W, indexing="ij"); el, az = (.5 - v) * np.pi, (.25 - u) * 2 * np.pi; D = np.stack([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)], -1)
def ray(e, a): e, a = np.radians(e), np.radians(a); return np.stack([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)], -1)
out = {}
for cam, xs, ys, ex in (("A", range(60, 5650, 215), range(60, 2300, 90), 1.0), ("B", range(60, 6700, 230), range(60, 2050, 80), T["exB"])):
    im = cv2.imread(f"ref/{dict(A='20922', B='20921')[cam]}.jpg").astype(np.float32); d, c0 = [], []
    for x in xs:
        for y in ys:
            c = im[y-20:y+20, x-20:x+20].reshape(-1, 3)[:, ::-1]
            if c.std(0).max() < 9 and c[:, 2].mean() > c[:, 0].mean() + 30: d.append(dirs(cam, (x, y))); c0.append(untone(lin(c.mean(0) / 255), T["g"], T["c"]) / ex)
    d, c0 = np.array(d), np.log(np.array(c0)); e, a = np.degrees(np.arcsin(d[:, 2])), np.degrees(np.arctan2(d[:, 1], d[:, 0])); a0 = np.median(a); B = lambda e, a: np.stack([np.ones_like(e), e, e**2, e**3, a, a**2, a * e], -1); q, *_ = np.linalg.lstsq(B(e / 10, (a - a0) / 10), c0, rcond=None)
    E, Z = np.degrees(el), np.degrees(az); ge = np.clip(E, max(.5, e.min()), e.max()); ga = np.clip((Z - a0 + 180) % 360 - 180, (a - a0).min(), (a - a0).max()); M = np.exp(B(ge / 10, ga / 10) @ q); P1 = preetham(ray(np.maximum(E, .5), Z), 2.4); P0 = preetham(ray(ge, ga + a0), 2.4); out[cam] = (M * np.clip(P1 / P0, .3, 3), a0); print(cam, "azimuth %.0f, elevations %.1f to %.1f" % (a0, e.min(), e.max()))
aA, aB = out["A"][1], out["B"][1]; t = np.clip(((np.degrees(az) - aB + 180) % 360 - 180) / (aA - aB), 0, 1); t = (t * t * (3 - 2 * t))[..., None]; M = np.exp((1 - t) * np.log(out["B"][0]) + t * np.log(out["A"][0])); exr("ladies/data/backdrop_wide.exr", M.astype(np.float32))
from solve import tone
s = (np.clip(srgb(np.clip(tone(M, T["g"], T["c"]), 0, 1)), 0, 1) * 255).astype(np.uint8)[..., ::-1]; cv2.imwrite("/tmp/wide.png", cv2.resize(s[:1100], (1600, 430)))
