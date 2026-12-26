import numpy as np, sys, json
from scipy.optimize import least_squares
from scipy.spatial.transform import Rotation as Rot
from pts import P
WA, HA, WB, HB = 5718, 4259, 6762, 4517
names = list(P); O = np.array([P[n] for n in names]); N = len(names); I = {n: k for k, n in enumerate(names)}
def proj(c, X, W, H):                       # c: log f, yaw, pitch, roll, position. World: x along the street, y into the houses, z up
    f = np.exp(c[0]); R = Rot.from_euler("ZXY", [c[1], c[2], c[3]]).as_matrix()   # camera looks along +y, x right, z up
    p = (X - c[4:7]) @ R; return np.stack([W / 2 + f * p[:, 0] / p[:, 1], H / 2 - f * p[:, 2] / p[:, 1]], 1), p[:, 1]
pairs_z = [("5.bl%d" % i, "5.br%d" % i) for i in range(8)] + [("4.lf", "4.rf"), ("2.lf", "2.rf"), ("3.la", "3.ra"), ("1.la", "1.ra"), ("4.pl", "4.pr"), ("3.pl", "3.pr"), ("1.pl", "1.pr"), ("6.cl", "6.cr"), ("5.ball0", "5.ball1"), ("2.ball0", "2.ball1"), ("1.ball0", "1.ball1"), ("6.cap1", "6.cap2"), ("6.cap0", "6.cap1")]
planes = [["5.bl%d" % i for i in range(8)] + ["5.br%d" % i for i in range(8)]] + [[f"{h}.{n}" for n in s.split() if f"{h}.{n}" in I] for h in (1, 2, 3, 4, 5, 6) for s in ("wTL wBR tTL tBR", "gTL gBR", "lf rf la ra", "pl pr", "cl cr peak", "ball0 ball1", "cap0 cap1 cap2")]
planes = [[I[n] for n in g if n in I] for g in planes]; planes = [g for g in planes if len(g) > 1]
mids = [("4.lf", "4.rf", "4.fin"), ("2.lf", "2.rf", "2.fin"), ("1.la", "1.ra", "1.fin"), ("6.cl", "6.cr", "6.peak")] + [("5.bl%d" % i, "5.br%d" % i, "5.bl0", "5.br0") for i in range(1, 8)]
same_width = [(("4.lf", "4.rf"), ("2.lf", "2.rf")), (("3.la", "3.ra"), ("1.la", "1.ra")), (("4.pl", "4.pr"), ("3.pl", "3.pr")), (("4.pl", "4.pr"), ("1.pl", "1.pr"))]
def res(v, sig=1.0, full=False):
    a, b, X = v[:7], v[7:14], v[14:].reshape(-1, 3); pa, da = proj(a, X, WA, HA); pb, db = proj(b, X, WB, HB)
    r = [((pa - O[:, :2]) / 2.5).ravel(), ((pb - O[:, 2:]) / 2.0).ravel()]; s = .012 / sig
    r.append(np.array([X[I[p], 2] - X[I[q], 2] for p, q in pairs_z]) / s)
    for g in planes: r.append((X[g, 1] - X[g, 1].mean()) / s)
    m = []
    for t in mids: m.append((X[I[t[0]], 0] + X[I[t[1]], 0]) / 2 - (X[I[t[2]], 0] if len(t) == 3 else (X[I[t[2]], 0] + X[I[t[3]], 0]) / 2))
    r.append(np.array(m) / s); r.append(np.array([(X[I[q[1]], 0] - X[I[q[0]], 0]) - (X[I[w[1]], 0] - X[I[w[0]], 0]) for q, w in same_width]) / (2 * s))
    r.append([(X[I["4.fin"], 0] - X[I["2.fin"], 0] - 15.24) / .02])           # two 25-foot lots set the scale
    r.append([X[I["4.fin"], 0] / .001, X[I["4.wTL"], 1] / .001, X[I["4.wTL"], 2] / .001])
    r.append(np.array([a[3], b[3]]) / .02)
    return (pa, pb, X) if full else np.concatenate([np.ravel(q) for q in r])
best = None; rng = np.random.default_rng(3)
def start(fa, fb, yb, xb, ya, xa):          # rough cameras, then points from a plane y = 0
    b = np.array([np.log(fb), np.arctan2(-(3 - xb), yb) , -.05, 0, xb, -yb, 6.]); a = np.array([np.log(fa), np.arctan2(-(2 - xa), ya), .02, 0, xa, -ya, 1.])
    R = Rot.from_euler("ZXY", b[1:4]).as_matrix(); d = np.stack([(O[:, 2] - WB / 2) / np.exp(b[0]), np.ones(N), -(O[:, 3] - HB / 2) / np.exp(b[0])], 1) @ R.T
    X = b[4:7] + d * ((0 - b[5]) / d[:, 1])[:, None]; return np.concatenate([a, b, X.ravel()])
for k, (fa, fb, yb, xb, ya, xa) in enumerate([(12000, 9000, 65, 10, 30, 35), (9000, 9000, 60, 15, 20, 30), (16000, 12000, 85, 12, 40, 45), (12000, 7500, 55, 8, 25, 40), (20000, 14000, 100, 20, 45, 60)]):
    v = start(fa, fb, yb, xb, ya, xa)
    try:
        for sig in (30, 5, 1): q = least_squares(res, v, args=(sig,), loss="soft_l1", x_scale="jac", max_nfev=300); v = q.x
    except Exception as e: print(k, "failed", e); continue
    pa, pb, X = res(v, full=True); ea = np.linalg.norm(pa - O[:, :2], axis=1); eb = np.linalg.norm(pb - O[:, 2:], axis=1)
    print(f"{k}: cost {q.cost:.1f}  A med {np.median(ea):.1f} max {ea.max():.0f}px  B med {np.median(eb):.1f} max {eb.max():.0f}px   fA {np.exp(v[0]):.0f} fB {np.exp(v[7]):.0f}  posA {np.round(v[4:7], 2)} posB {np.round(v[11:14], 2)}")
    if best is None or q.cost < best[0]: best = (q.cost, v)
v = best[1]; pa, pb, X = res(v, full=True); np.savez("calib.npz", v=v, X=X, names=names)
print("angles A", np.degrees(v[1:4]).round(2), "B", np.degrees(v[8:11]).round(2))
for n, x, u, w in zip(names, X, pa - O[:, :2], pb - O[:, 2:]): print(f"{n:8s} {x[0]:8.3f} {x[1]:8.3f} {x[2]:8.3f}   dA {u[0]:6.1f} {u[1]:6.1f}  dB {w[0]:6.1f} {w[1]:6.1f}")
