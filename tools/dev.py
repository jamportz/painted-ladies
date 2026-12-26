import sys, numpy as np, cv2, pyoidn
import os; ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from aio import layers, ids
U = ROOT + "/out/"; ct = lambda a: np.ascontiguousarray(np.asarray(a, np.float32))
srgb = lambda x: np.where(x <= .0031308, 12.92 * x, 1.055 * np.maximum(x, 1e-9) ** (1 / 2.4) - .055); lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
def clean(x, b): return np.asarray(pyoidn.denoise(ct(x), albedo=ct(np.clip(b["diffuse_albedo"], 0, 1)), normal=ct(b["N"]), hdr=True))
def crop_of(a):          # the rendered window inside a full frame
    k = np.abs(a).sum(-1) > 0; r, c = np.where(k.any(1))[0], np.where(k.any(0))[0]; return np.s_[r[0]:r[-1] + 1, c[0]:c[-1] + 1]
def photo(cam, h, w, x0=0, y0=0, x1=None, y1=None):
    x1, y1 = x1 or dict(A=5700, B=6762)[cam], y1 or dict(A=4030, B=4517)[cam]
    p = cv2.imread(ROOT + f"/reference/{dict(A='20922', B='20921')[cam]}.jpg")[y0:y1, x0:x1]; return cv2.resize(p, (w, h), interpolation=cv2.INTER_AREA)
if __name__ == "__main__":
    t = sys.argv[1]; e = float(sys.argv[2]) if len(sys.argv) > 2 else .03; x = layers(U + t + ".exr")[""][..., :3]; b = layers(U + t + "_aux.exr"); print(x.shape, {k: v.shape for k, v in b.items()}, "mean", x.mean((0, 1)).round(2)); d = clean(x, b)
    im = (np.clip(srgb(np.clip(d * e, 0, 1)), 0, 1) * 255).astype(np.uint8)[..., ::-1]; p = photo("A", *im.shape[:2]); cv2.imwrite(f"/tmp/{t}.jpg", np.vstack([p, im]), [1, 92])
