"""merge.py full patch out : lay a region that was rendered again over the full frame, before denoising. Same scene, same camera, same pixels."""
import sys, numpy as np, OpenImageIO as oiio
import os; U=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+"/out/"
def rd(p):
    i=oiio.ImageInput.open(p); s=i.spec(); a=np.asarray(i.read_image(0,0,0,s.nchannels,oiio.UNKNOWN)).reshape(s.height,s.width,s.nchannels); r=(s.x,s.y); i.close(); return a,s,r
F,P,O=sys.argv[1:4]
for e in ("","_aux","_id"):
    a,s,o=rd(U+F+e+".exr"); b,t,q=rd(U+P+e+".exr"); print(e,a.shape,o,b.shape,q,a.dtype)
    x,y=q[0]-o[0],q[1]-o[1]
    if b.shape[:2]==a.shape[:2]: x=y=0
    v=np.abs(b).sum(-1)>0 if b.shape[:2]==a.shape[:2] else None
    if v is not None: a=a.copy(); a[v]=b[v]
    else: a=a.copy(); h,w=b.shape[:2]; a[y:y+h,x:x+w]=b
    w=oiio.ImageOutput.create(U+O+e+".exr"); w.open(U+O+e+".exr",s); w.write_image(a); w.close()
