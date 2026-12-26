import sys, json, numpy as np, cv2
from scipy.optimize import least_squares
from fit import load
from dev import *
def tone(x, g, c): x = np.maximum(x, 0) ** g; return x * (1 + c) / (x + c)          # contrast g, shoulder c; 1 stays 1
def untone(y, g, c): y = np.clip(y, 0, .995); return (c * y / (1 + c - y)) ** (1 / g)
def solve(t, skip=("glass", "leadglass", "dark", "core", "bark", "plum", "plum.new"), verbose=True, prior=.35):
    S, K, i, parts, P, b = load(t); flat = cv2.erode((cv2.morphologyEx(i.astype(np.uint16), cv2.MORPH_GRADIENT, np.ones((3, 3), np.uint8)) == 0).astype(np.uint8), None) > 0; R = []; used = []
    for k, n in parts.items():
        if n in skip or n.endswith(("shutter",)): continue
        m = i == k
        if (m & flat).sum() > 400: m &= flat
        if m.sum() < 60: continue
        s, q, p = S[m].mean(1), K[m].mean(1), P[m]; a = np.clip(np.searchsorted(np.quantile(s, [.17, .33, .5, .67, .83]), s), 0, 5); c = np.clip(np.searchsorted(np.quantile(q, [.33, .67]), q), 0, 2); used.append(n)
        for u in range(6):
            for v in range(3):
                j = (a == u) & (c == v)
                if j.sum() >= 12: R.append((len(used) - 1, *np.median(S[m][j], 0), *np.median(K[m][j], 0), *np.median(p[j], 0), np.sqrt(j.sum())))
    R = np.array(R); pi = R[:, 0].astype(int); s, k, y, w = R[:, 1:4], R[:, 4:7], R[:, 7:10], np.minimum(R[:, 10], 25) / 25; n = len(used); white = np.array([u in ("6.trim", "6.scale", "5.trim") for u in used])
    def unpack(v): return np.exp(v[:3]), np.exp(v[3:6]), v[6], np.exp(v[7]), np.exp(v[8:].reshape(n, 3))
    def res(v):
        es, ek, g, c, a = unpack(v); m = tone(a[pi] * (s * es + k * ek), g, c); la = v[8:].reshape(n, 3)
        return np.concatenate([((srgb(np.clip(m, 1e-5, 1.2)) - srgb(y)) / .04 * w[:, None]).ravel(), (la / np.where(white[:, None], .06, prior)).ravel(), [(g - 1) / .15, (v[7] - np.log(2)) / 1.0], (v[:3] - v[:3].mean() - (v[3:6] - v[3:6].mean())) / .25])
    v0 = np.concatenate([np.log(np.full(3, .045)), np.log(np.full(3, .030)), [1.0, np.log(2)], np.zeros(3 * n)]); q = least_squares(res, v0, loss="soft_l1", max_nfev=400); es, ek, g, c, a = unpack(q.x)
    if verbose:
        print("sun", es.round(4), "sky", ek.round(4), "sun/sky", (es / ek).round(2), "contrast %.2f shoulder %.2f" % (g, c)); m = tone(a[pi] * (s * es + k * ek), g, c); e = np.abs(srgb(np.clip(m, 0, 1)) - srgb(y)) * 255; print("median error %.1f of 255" % np.median(e))
        for u, x in zip(used, a): print("   %-10s gain %s" % (u, x.round(2)), end="\n" if used.index(u) % 3 == 2 else "")
        print()
    return dict(sun=es.tolist(), sky=ek.tolist(), g=float(g), c=float(c), gain={u: x.tolist() for u, x in zip(used, a)}), (S, K, i, parts, P, b)
if __name__ == "__main__":
    t = sys.argv[1]; r, (S, K, i, parts, P, b) = solve(t); json.dump(r, open("solve.json", "w"), indent=1); G = np.ones(i.shape + (3,))
    for k, n in parts.items():
        if n in r["gain"]: G[i == k] = r["gain"][n]
    x = tone(G * (S * r["sun"] + K * r["sky"]), r["g"], r["c"]); im = (np.clip(srgb(np.clip(x, 0, 1)), 0, 1) * 255).astype(np.uint8)[..., ::-1]; sky = i == 0; im[sky] = (srgb(P[sky]) * 255).astype(np.uint8)[..., ::-1]; p = photo("A", *im.shape[:2]); cv2.imwrite(f"/tmp/{t}_s.jpg", np.vstack([p, im]), [1, 92]); print("mean difference %.1f of 255" % np.abs(p.astype(float) - im)[~sky].mean())
