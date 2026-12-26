
import subprocess, numpy as np, cv2, sys, itertools
import os; R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + "/reference/"; PH = {}
def photo(cam, x0, y0, x1, y1, w, h):
    k = (cam, w, h)
    if k not in PH: a = cv2.imread(R + dict(A="20922", B="20921")[cam] + ".jpg")[y0:y1, x0:x1]; a = cv2.resize(a, (w, h), interpolation=cv2.INTER_AREA).astype(np.float32) / 255; PH[k] = np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4) @ np.array([.114, .587, .299], np.float32)
    return PH[k]
CROP = dict(A=(700, 500, 5700, 3300), B=(860, 2650, 6500, 4150))
def cost(az, el, cam, scale, detail=False):
    x0, y0, x1, y1 = CROP[cam]; r = subprocess.run(["./prev", "out=/tmp/sf" + cam, "cam=" + cam, f"scale={scale}", f"az={az}", f"el={el}", "dome=1", "only=1234567", f"x0={x0}", f"y0={y0}", f"x1={x1}", f"y1={y1}"], cwd=__import__("os").path.dirname(__import__("os").path.dirname(__import__("os").path.abspath(__file__))), capture_output=True, text=True).stdout
    w, h = map(int, r.split(" verts, ")[1].split()[0].split("x")); i = np.fromfile(f"/tmp/sf{cam}.ids", np.uint16).reshape(h, w); s = np.fromfile(f"/tmp/sf{cam}.sun", np.float32).reshape(h, w); names = open(f"/tmp/sf{cam}.names").read().split(); p = photo(cam, x0, y0, x1, y1, w, h); tot = exp = 0; out = {}
    edge = cv2.dilate((cv2.morphologyEx(i, cv2.MORPH_GRADIENT, np.ones((3, 3), np.uint8)) > 0).astype(np.uint8), None) > 0
    for q, n in enumerate(names):
        if n.split(".")[-1] not in ("trim", "body", "panel", "scale", "roof", "pent"): continue
        m = (i == q) & (~edge if n.split(".")[-1] != "trim" else True); c = m.sum()
        if c < 250: continue
        a, b = s[m], np.sqrt(p[m]); v = b.var() * c
        if a.std() < .02: continue
        r = np.corrcoef(np.sqrt(a), b)[0, 1]; e = v * max(r, 0) ** 2; tot += v; exp += e; out[n] = (round(float(r), 2), int(c))
    return (exp / tot, out) if detail else exp / tot
if __name__ == "__main__":
    best = {}
    for step, azs, els in ((0, range(16, 57, 8), range(22, 51, 7)),):
        for az, el in itertools.product(azs, els): best[(az, el)] = [cost(az, el, c, .10) for c in "AB"]
    T = sorted(best.items(), key=lambda t: -sum(t[1])); print([(k, np.round(v, 3)) for k, v in T[:6]]); az, el = T[0][0]
    for d in (4, 2, 1):
        while True:
            C = {(a, e): sum(cost(a, e, c, .14) for c in "AB") for a, e in ((az, el), (az + d, el), (az - d, el), (az, el + d), (az, el - d))}; k = max(C, key=C.get)
            if k == (az, el): break
            az, el = k
        print("step", d, "azimuth", az, "elevation", el, round(C[(az, el)], 4), flush=True)
    print(cost(az, el, "A", .14, True)); print(cost(az, el, "B", .14, True))
