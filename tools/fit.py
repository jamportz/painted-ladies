"""fit.py : load a render's sun and sky layers, its part ids and the photograph, all lined up, for the light solver."""
import numpy as np
from dev import *
def load(t, cam="A"):
    """sun light, sky light (denoised, linear), part id per pixel, {id: part}, photograph 0..1 as RGB, helper layers"""
    L, b = layers(U + t + ".exr"), layers(U + t + "_aux.exr"); i = ids(U + t + "_id.exr"); pick = lambda w: next(L[k] for k in L if w in k.lower())
    parts = {int(l.split()[0]): l.split()[1] for l in open(U + t + "_parts.txt")}; P = photo(cam, *i.shape)[..., ::-1].astype(np.float32) / 255
    return clean(pick("sun")[..., :3], b), clean(pick("sky")[..., :3], b), i, parts, P, b
