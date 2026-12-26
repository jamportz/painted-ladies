"""grain.py : the photographs' own grain, measured in clear sky at the size of the render: how strong it is in each colour, how the colours move together, and how far it runs from pixel to pixel."""
import json, numpy as np, cv2
from dev import *
CROP = dict(A=(0, 0, 5700, 4030), B=(0, 0, 6762, 4517))
def measure(cam, h, w, box):
    p = photo(cam, h, w, *CROP[cam]).astype(np.float32)[..., ::-1]; y0, y1, x0, x1 = [int(v * s) for v, s in zip(box, (h, h, w, w))]; q = p[y0:y1, x0:x1]; hp = q - cv2.GaussianBlur(q, (0, 0), 5); hp = hp[12:-12, 12:-12]; C = np.cov(hp.reshape(-1, 3).T); g = hp.mean(2); lag = [(g[:, :-k] * g[:, k:]).mean() / (g * g).mean() for k in (1, 2)]
    return C, lag
def make(h, w, C, sigma, seed=7):
    r = np.random.default_rng(seed); n = r.standard_normal((h, w, 3)).astype(np.float32); n = cv2.GaussianBlur(n, (0, 0), sigma) if sigma > .2 else n; n /= n.std((0, 1)); return n @ np.linalg.cholesky(np.asarray(C) + 1e-6 * np.eye(3)).T.astype(np.float32)
if __name__ == "__main__":
    out = {}
    for cam, (h, w), box in (("A", (1692, 2394), (.02, .25, .05, .50)), ("B", (1603, 2400), (.03, .40, .05, .95))):
        C, lag = measure(cam, h, w, box); best = min(((abs((lambda g: (g[:, :-1] * g[:, 1:]).mean() / (g * g).mean())((lambda q: q - cv2.GaussianBlur(q, (0, 0), 5))(make(500, 500, np.eye(3), s).mean(2))) - lag[0]), s) for s in np.arange(.2, 1.4, .05))); T = make(700, 900, C, best[1]); hp = T - cv2.GaussianBlur(T, (0, 0), 5); k = np.sqrt(np.diag(C) / hp.reshape(-1, 3).var(0)).mean(); out[cam] = dict(C=(C * k * k).tolist(), sigma=float(best[1])); print(cam, "std", np.sqrt(np.diag(C)).round(2), "neighbour correlation %.2f %.2f" % tuple(lag), "blur %.2f" % best[1], "colour correlation", (C[0, 1] / np.sqrt(C[0, 0] * C[1, 1])).round(2), (C[1, 2] / np.sqrt(C[1, 1] * C[2, 2])).round(2))
    json.dump(out, open("grain.json", "w"))
