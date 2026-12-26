# tri3.py ax,ay:bx,by[:house] ... : the point in space seen at these full-resolution pixels of photos A and B
import sys, numpy as np
from elev import CAM, DIM, ORG
from scipy.spatial.transform import Rotation as Rot
def ray(w, x, y):
    c = CAM[w]; f = np.exp(c[0]); R = Rot.from_euler("ZXY", c[1:4]).as_matrix(); d = R @ np.array([(x - DIM[w][0] / 2) / f, 1, -(y - DIM[w][1] / 2) / f]); return c[4:7], d / np.linalg.norm(d)
def meet(a, b):
    (p, u), (q, v) = ray("A", *a), ray("B", *b); w = p - q; A = np.array([[u @ u, -u @ v], [u @ v, -v @ v]]); s, t = np.linalg.solve(A, [-w @ u, -w @ v]); P, Q = p + s * u, q + t * v; return (P + Q) / 2, np.linalg.norm(P - Q)
def onplane(w, px, axis, value): o, d = ray(w, *px); return o + d * (value - o[axis]) / d[axis]
if __name__ == "__main__":
    for s in sys.argv[1:]:
        f = s.split(":"); a, b = (tuple(map(float, q.split(","))) for q in f[:2]); P, e = meet(a, b); h = int(f[2]) if len(f) > 2 else 6; o = ORG[h]; print(f"{s:42s} world {P.round(3)}  local({h}) {np.round([P[0] - o[0], P[1], P[2] - o[1]], 3)}  miss {e:.3f}")
