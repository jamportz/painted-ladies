import OpenImageIO as oiio, numpy as np
def exr(path, a, half=True):
    a = np.ascontiguousarray(np.asarray(a, np.float32)); a = a if a.ndim == 3 else a[..., None]; sp = oiio.ImageSpec(a.shape[1], a.shape[0], a.shape[2], oiio.HALF if half else oiio.FLOAT); sp.attribute("compression", "zip")
    o = oiio.ImageOutput.create(path); assert o.open(path, sp), oiio.geterror(); o.write_image(a); o.close()
