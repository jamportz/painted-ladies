"""limbfit.py : pair the limbs traced in photograph A with those traced in B, and place them in space."""
import numpy as np
from tri3 import ray, meet
from trace_data import *
def dense(p, n=60): p = np.array(p, float); s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; t = np.linspace(0, s[-1], n); return np.c_[np.interp(t, s, p[:, 0]), np.interp(t, s, p[:, 1])]
def pair(a, b, n=14):
    a, b = dense(a, n), dense(b, 80); M = np.zeros((n, 80)); P = np.zeros((n, 80, 3))
    for i, q in enumerate(a):
        for j, r in enumerate(b): P[i, j], M[i, j] = meet(tuple(q), tuple(r))
    C = np.full((n, 80), 1e9); back = np.zeros((n, 80), int); C[0] = M[0]      # the match may only run forwards along both
    for i in range(1, n):
        for j in range(80): k = np.argmin(C[i-1, :j+1]); C[i, j] = M[i, j] + C[i-1, k]; back[i, j] = k
    j = int(np.argmin(C[-1])); idx = [j]
    for i in range(n - 1, 0, -1): j = back[i, j]; idx.append(j)
    idx = idx[::-1]; return np.mean([M[i, k] for i, k in enumerate(idx)]), np.array([P[i, k] for i, k in enumerate(idx)]), idx
if __name__ == "__main__":
  for tree in ("5", "8"):
      print("tree", tree)
      for na, a in LA[tree].items():
        r = sorted(((pair(a, b)[0], nb) for nb, b in LB[tree].items()))[:4]; m, P, idx = pair(a, LB[tree][r[0][1]]); print("  %-6s" % na, ", ".join("%s %.3f" % (n, e) for e, n in r), "| best runs", idx[0], idx[-1], "from", P[0].round(2), "to", P[-1].round(2))
