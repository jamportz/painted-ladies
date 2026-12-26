import sys, json, numpy as np, cv2
from scipy.optimize import least_squares
from fit import load
from dev import *
from solve import tone, untone
LEAF = ("leaf", "leaf.new", "bush", "bush.new")
def pick(t, cam="A", keep=1.0):
    """Pixels where both pictures are locally smooth, so that a small misalignment does no harm; foliage in the photo is left out of the buildings."""
    S, K, i, parts, P, b = load(t, cam); L = lambda a: cv2.cvtColor(np.asarray(a, np.float32), cv2.COLOR_RGB2GRAY); sd = lambda a, n: np.sqrt(np.maximum(cv2.blur(a * a, (n, n)) - cv2.blur(a, (n, n)) ** 2, 0))
    lp, ls = np.log(L(P) + .01), np.log(L(S * 2 + K) + .05); leafy = (P[..., 2] < .42 * P[..., 1]) & (P[..., 1] > .72 * P[..., 0]); leafy = cv2.dilate(leafy.astype(np.uint8), np.ones((3, 3), np.uint8)) > 0
    calm = (sd(lp, 5) < .13 * keep) & (sd(ls, 5) < .13 * keep); return S, K, i, parts, P, b, calm, leafy
def skydata(cam, w):
    from skymap import dirs, preetham
    im = cv2.imread(f"ref/{dict(A='20922', B='20921')[cam]}.jpg").astype(np.float32); X = [(x, y) for x in (dict(A=(300, 1200, 2100), B=(400, 2400, 4400, 6200))[cam]) for y in (150, 700, 1300)]; return [(preetham(dirs(cam, p), 2.4), lin(im[p[1]-25:p[1]+25, p[0]-25:p[0]+25].mean((0, 1))[::-1] / 255), w) for p in X]
def solve(ts, prior=.35, verbose=True, tonefix=None, skyw=0.0, cw=.4, start=None):
    R, used = [], []
    for ci, (t, cam) in enumerate(ts):
        S, K, i, parts, P, b, calm, leafy = pick(t, cam)
        for k, n in parts.items():
            if n.startswith("skip:") or n in ("glass", "leadglass", "dark", "core", "bark", "plum", "plum.new", "deck", "flash", "iron", "steel", "6.stone", "wood", "line") or (n.endswith("shutter") and not n.startswith("in:")): continue
            m = i == k
            if n in LEAF: m &= leafy; bins = 4
            else: m &= ~leafy & calm; bins = 5
            if m.sum() < 40: continue
            if n not in used: used.append(n)
            s, q, p = S[m], K[m], P[m]; r = np.log(s.mean(1) + .02) ; a = np.clip(np.searchsorted(np.quantile(r, np.linspace(0, 1, bins + 1)[1:-1]), r), 0, bins - 1); e = np.log(q.mean(1) + .02); c = (e > np.median(e)).astype(int)
            for u in range(bins):
                for v in range(2):
                    j = (a == u) & (c == v)
                    if j.sum() >= 10: R.append((used.index(n), ci, *np.median(s[j], 0), *np.median(q[j], 0), *np.median(p[j], 0), np.sqrt(j.sum())))
    if skyw > 0:
        used.append("sky")
        for ci, (t, cam) in enumerate(ts):
            for m, p, w in skydata(cam, skyw): R.append((len(used) - 1, ci, 0, 0, 0, *m, *p, 30 * w))
    R = np.array(R); pi, ci = R[:, 0].astype(int), R[:, 1].astype(int); s, k, y, w = R[:, 2:5], R[:, 5:8], R[:, 8:11], np.minimum(R[:, 11], 30) / 30; n = len(used); nc = len(ts)
    white = np.array([.05 if u in ("6.trim", "6.scale", "5.trim") else .12 if u == "sky" else prior for u in used]); H = 8 + nc
    def unpack(v): return np.exp(v[:3]), np.exp(v[3:6]), v[6], np.exp(v[7]), np.exp(np.r_[0, v[9:H]]), np.exp(v[H:].reshape(n, 3))
    def model(v): es, ek, g, c, ex, a = unpack(v); return tone(ex[ci][:, None] * a[pi] * (s * es + k * ek), g, c)
    def res(v): return np.concatenate([((srgb(np.clip(model(v), 1e-5, 1.3)) - srgb(y)) / .03 * w[:, None]).ravel(), (v[H:].reshape(n, 3) / white[:, None]).ravel(), [(v[6] - 1.12) / .08, (v[7] - np.log(1.3)) / cw, v[8]], (v[:3] - v[:3].mean() - (v[3:6] - v[3:6].mean())) / .15])
    v0 = np.concatenate([np.log(np.full(3, .045)), np.log(np.full(3, .025)), [1.1, np.log(1.3)], np.zeros(nc), np.zeros(3 * n)])
    if start: v0[:3], v0[3:6], v0[6], v0[7] = np.log(start["sun"]), np.log(start["sky"]), start["g"], np.log(start["c"])
    q = least_squares(res, v0, loss="soft_l1", max_nfev=300); es, ek, g, c, ex, a = unpack(q.x); m = model(q.x); e = np.abs(srgb(np.clip(m, 0, 1)) - srgb(y)) * 255
    if verbose:
        print("sun", es.round(4), "sky", ek.round(4), "sun/sky", (es / ek).round(2), "contrast %.2f shoulder %.2f" % (g, c), "exposures", ex.round(3), "median error %.1f, 90%% under %.0f of 255" % (np.median(e), np.percentile(e, 90)))
        for z, (u, x) in enumerate(zip(used, a)): print("  %-9s %s e%.0f" % (u, x.round(2), np.median(e[pi == z])), end="\n" if z % 4 == 3 else "")
        print()
    return dict(sun=es.tolist(), sky=ek.tolist(), g=float(g), c=float(c), ex=ex.tolist(), gain={u: x.tolist() for u, x in zip(used, a)})
def relight(t, r, cam="A", ex=1.0, gains=True):
    S, K, i, parts, P, b = load(t, cam); G = np.ones(i.shape + (3,))
    if gains:
        for k, n in parts.items():
            if n in r["gain"]: G[i == k] = r["gain"][n]
    x = tone(ex * G * (S * r["sun"] + K * r["sky"]), r["g"], r["c"]); im = (np.clip(srgb(np.clip(x, 0, 1)), 0, 1) * 255).astype(np.uint8)[..., ::-1]; sky = i == 0; im[sky] = (srgb(P[sky]) * 255).round().astype(np.uint8)[..., ::-1]; return im, photo(cam, *im.shape[:2]), i, parts
if __name__ == "__main__":
    ts = [(a.split(":")[0], (a.split(":") + ["A"])[1]) for a in sys.argv[1:]]; r = solve(ts); json.dump(r, open("solve.json", "w"), indent=1); im, p, i, parts = relight(ts[0][0], r); cv2.imwrite(f"/tmp/{ts[0][0]}_s.jpg", np.vstack([p, im]), [1, 92]); print("mean difference off the sky %.1f of 255" % np.abs(p.astype(float) - im)[i > 0].mean())
