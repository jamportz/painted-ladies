# elev.py house plane_y x0 x1 z0 z1 out [ppm] [A|B|AB] : the photo flattened onto the plane y = plane_y, in metres about the house's own origin
import numpy as np, cv2, sys
from scipy.spatial.transform import Rotation as Rot
import os; ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); C = np.load(ROOT + "/tools/calib.npz"); v = C["v"]; DIM = dict(A=(5718, 4259), B=(6762, 4517)); CAM = dict(A=v[:7], B=v[7:14]); IMG = {}
ORG = {1: (-21.98, -2.22), 2: (-15.24, -1.45), 3: (-7.73, -.65), 4: (0, 0), 5: (7.66, .66), 6: (15.51, 1.50)}
def project(w, X):
    c = CAM[w]; f = np.exp(c[0]); R = Rot.from_euler("ZXY", c[1:4]).as_matrix(); p = (np.asarray(X, float) - c[4:7]) @ R
    return DIM[w][0] / 2 + f * p[..., 0] / p[..., 1], DIM[w][1] / 2 - f * p[..., 2] / p[..., 1]
def img(w):
    if w not in IMG: IMG[w] = cv2.imread(ROOT + f"/reference/{dict(A='20922', B='20921')[w]}.jpg")
    return IMG[w]
def elev(w, h, y, x0, x1, z0, z1, ppm=140, grid=True, step=None):
    ox, oz = ORG[h]; W, H = round((x1 - x0) * ppm), round((z1 - z0) * ppm); gx, gz = np.meshgrid(x0 + (np.arange(W) + .5) / ppm, z1 - (np.arange(H) + .5) / ppm)
    u, q = project(w, np.stack([gx + ox, np.full_like(gx, y), gz + oz], -1)); ss = 1
    r = cv2.remap(img(w), (u - .5).astype(np.float32), (q - .5).astype(np.float32), cv2.INTER_AREA if 0 else cv2.INTER_LINEAR)
    m = 38; S = np.zeros((H + 18, W + m, 3), np.uint8); S[18:, m:] = r; step = step or (.5 if x1 - x0 > 4 else .2 if x1 - x0 > 1.6 else .1)
    for t in np.arange(np.ceil(x0 / step - 1e-6), x1 / step + 1e-6): X = round(m + (t * step - x0) * ppm); cv2.line(S, (X, 13), (X, 18 + (H if grid else 6)), (0, 230, 230), 1, cv2.LINE_AA) if not grid else S.__setitem__((slice(18, None, 3), min(X, S.shape[1] - 1)), (0, 230, 230)); cv2.putText(S, f"{t*step:.1f}", (X - 12, 11), 0, .36, (0, 255, 255), 1, cv2.LINE_AA)
    for t in np.arange(np.ceil(z0 / step - 1e-6), z1 / step + 1e-6): Y = round(18 + (z1 - t * step) * ppm); (S.__setitem__((min(Y, S.shape[0] - 1), slice(m, None, 3)), (0, 230, 230)) if grid else cv2.line(S, (32, Y), (m + 6, Y), (0, 230, 230), 1)); cv2.putText(S, f"{t*step:.1f}", (1, Y + 4), 0, .36, (0, 255, 255), 1, cv2.LINE_AA)
    return S
if __name__ == "__main__":
    a = sys.argv; h = int(a[1]); y, x0, x1, z0, z1 = map(float, a[2:7]); ppm = float(a[8]) if len(a) > 8 else 140; ws = a[9] if len(a) > 9 else "B"
    S = [elev(w, h, y, x0, x1, z0, z1, ppm) for w in ws]; cv2.imwrite(a[7], np.hstack(S), [1, 90]); print(S[0].shape, len(S))
