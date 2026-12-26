import numpy as np, cv2
from elev import CAM, DIM
from scipy.spatial.transform import Rotation as Rot
AZ, EL = 7.5, 39.5
def sun(az=AZ, el=EL): a, e = np.radians([az, el]); return np.array([-np.sin(a) * np.cos(e), -np.cos(a) * np.cos(e), np.sin(e)])
def preetham(D, T, s=None):
    """Sky colour (linear sRGB, zenith luminance as in the paper, kcd/m2) along directions D, z up."""
    s = sun() if s is None else s; th = np.arccos(np.clip(D[..., 2], .012, 1)); g = np.arccos(np.clip(D @ s, -1, 1)); ts = np.arccos(s[2]); chi = (4 / 9 - T / 120) * (np.pi - 2 * ts)
    Yz = (4.0453 * T - 4.9710) * np.tan(chi) - .2155 * T + 2.4192; tt = np.array([ts**3, ts**2, ts, 1]); q = np.array([T * T, T, 1])
    xz = q @ np.array([[.00166, -.00375, .00209, 0], [-.02903, .06377, -.03202, .00394], [.11693, -.21196, .06052, .25886]]) @ tt; yz = q @ np.array([[.00275, -.00610, .00317, 0], [-.04214, .08970, -.04153, .00516], [.15346, -.26756, .06670, .26688]]) @ tt
    C = dict(Y=(.1787*T-1.4630, -.3554*T+.4275, -.0227*T+5.3251, .1206*T-2.5771, -.0670*T+.3703), x=(-.0193*T-.2592, -.0665*T+.0008, -.0004*T+.2125, -.0641*T-.8989, -.0033*T+.0452), y=(-.0167*T-.2608, -.0950*T+.0092, -.0079*T+.2102, -.0441*T-1.6537, -.0109*T+.0529))
    F = lambda k, t, g: (1 + C[k][0] * np.exp(C[k][1] / np.cos(t))) * (1 + C[k][2] * np.exp(C[k][3] * g) + C[k][4] * np.cos(g)**2)
    Y, x, y = (z * F(k, th, g) / F(k, 0, ts) for k, z in (("Y", Yz), ("x", xz), ("y", yz))); X, Z = x / y * Y, (1 - x - y) / y * Y
    return np.stack([3.2406 * X - 1.5372 * Y - .4986 * Z, -.9689 * X + 1.8758 * Y + .0415 * Z, .0557 * X - .2040 * Y + 1.0570 * Z], -1)
def dirs(w, px):
    c = CAM[w]; f = np.exp(c[0]); R = Rot.from_euler("ZXY", c[1:4]).as_matrix(); px = np.asarray(px, float); d = np.stack([(px[..., 0] - DIM[w][0] / 2) / f, np.ones(px.shape[:-1]), -(px[..., 1] - DIM[w][1] / 2) / f], -1) @ R.T; return d / np.linalg.norm(d, axis=-1, keepdims=True)
lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
if __name__ == "__main__":
    for w, pts in dict(A=[(200, 100), (200, 900), (200, 1700), (200, 2250), (1500, 100), (1500, 800), (1500, 1300), (3000, 100), (3000, 700), (3000, 1100), (4300, 100), (4300, 500)], B=[(300, 100), (300, 900), (300, 1700), (3300, 100), (3300, 900), (3300, 1700), (3300, 2300), (6400, 100), (6400, 900), (6400, 1700)]).items():
        im = cv2.imread(f"ref/{dict(A='20922', B='20921')[w]}.jpg").astype(np.float32); print(w)
        for p in pts:
            c = im[p[1]-25:p[1]+25, p[0]-25:p[0]+25].mean((0, 1))[::-1]; d = dirs(w, p); m = preetham(d, 2.4); l = lin(c / 255); print("  px", p, "el %.1f az %.1f  from sun %.0f" % (np.degrees(np.arcsin(d[2])), np.degrees(np.arctan2(d[0], d[1])), np.degrees(np.arccos(d @ sun()))), " photo", c.round().astype(int), "linear", l.round(3), " model", m.round(2), " ratio", (l / m).round(4))
