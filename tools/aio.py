"""Read Arnold's EXRs."""
import OpenImageIO as oiio, numpy as np
def layers(path):
    """{layer: (h, w, 3 or 1)} from a multi-layer EXR; the main picture is ''."""
    i = oiio.ImageInput.open(path); assert i, path; sp = i.spec(); a = np.asarray(i.read_image(0, 0, 0, sp.nchannels, oiio.FLOAT)).reshape(sp.height, sp.width, sp.nchannels); i.close(); out = {}
    for k, n in enumerate(sp.channelnames):
        l, c = n.rsplit(".", 1) if "." in n else ("", n); out.setdefault(l, {})[c] = a[..., k]
    pick = lambda d: np.stack([d[c] for c in ("RGB" if "R" in d else "XYZ" if "X" in d else sorted(d))], -1)
    return {l: pick(d) for l, d in out.items()}
def ids(path): 
    i = oiio.ImageInput.open(path); sp = i.spec(); a = np.asarray(i.read_image(0, 0, 0, sp.nchannels, oiio.UINT32)).reshape(sp.height, sp.width, sp.nchannels); i.close(); return a[..., 0].astype(int)
