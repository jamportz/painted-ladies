"""develop.py name cam : turn a finished render into a picture with the solved tone curve; nothing from the photograph goes in except that curve."""
import sys, json, numpy as np, cv2
from dev import *
from solve import tone
from grain import make
T = json.load(open(ROOT + "/tools/tone.json")); CROP = dict(A=(0, 0, 5700, 4030), B=(0, 0, 6762, 4517))
def picture(t, cam="A", exp=None, grain=.8):
    """Denoise, expose, tone and add the photograph's own kind of grain, which also hides the steps of an 8-bit sky."""
    exp = exp if exp is not None else dict(A=1.0, B=T.get("exB", 1.0))[cam]
    L = layers(U + t + ".exr"); x = L[""][..., :3]; b = layers(U + t + "_aux.exr"); d = clean(x, b); v = srgb(np.clip(tone(d * exp, T["g"], T["c"]), 0, 1)) * 255; G = json.load(open(ROOT + "/tools/grain.json"))[cam]; k = .45 + .55 * np.clip(4 * (v.mean(-1, keepdims=True) / 255) * (1 - v.mean(-1, keepdims=True) / 255), 0, 1); v = v + grain * k * make(*v.shape[:2], G["C"], G["sigma"]) + np.random.default_rng(7).uniform(-.5, .5, v.shape); return np.clip(v + .5, 0, 255).astype(np.uint8)[..., ::-1]
if __name__ == "__main__":
    t, cam = sys.argv[1], (sys.argv + ["A"])[2]; im = picture(t, cam); c = CROP[cam]; p = photo(cam, *im.shape[:2], *c); cv2.imwrite(f"/tmp/{t}.png", im); cv2.imwrite(f"/tmp/{t}.jpg", np.vstack([p, im]), [1, 92])
    i = ids(U + t + "_id.exr"); e = np.abs(p.astype(float) - im); print(im.shape, "mean difference %.1f of 255 over everything, %.1f off the sky, %.1f in the sky" % (e.mean(), e[i > 0].mean(), e[i == 0].mean() if (i == 0).any() else 0))
