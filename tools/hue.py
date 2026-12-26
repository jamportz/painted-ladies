"""hue.py name A|B part,part : photo colour over render colour for each part, as medians over its middle tones."""
import sys, json, numpy as np, cv2
from dev import *
from solve import untone
T=json.load(open("tone.json")); t,cam,W=sys.argv[1],sys.argv[2],sys.argv[3].split(",")
L=layers(U+t+".exr")[""][...,:3]; b=layers(U+t+"_aux.exr"); i=ids(U+t+"_id.exr"); N={int(l.split()[0]):l.split()[1] for l in open(U+t+"_parts.txt")}
d=clean(L,b); h,w=d.shape[:2]; P=lin(photo(cam,h,w,*dict(A=(0,0,5700,4030),B=(0,0,6762,4517))[cam])[...,::-1].astype(np.float32)/255); X=untone(np.clip(P,1e-5,.995),T["g"],T["c"])/(T["exB"] if cam=="B" else 1)
for k,n in sorted(N.items(),key=lambda q:q[1]):
    if n not in W and n.split(".")[-1] not in W: continue
    m=i==k
    if m.sum()<60: continue
    f=lambda q:(lambda g:np.median(q[(g>=np.percentile(g,35))&(g<=np.percentile(g,85))],0))(q.mean(1)); p,r=f(X[m]),f(d[m]); print("%-10s n%6d photo %s render %s ratio %s"%(n,m.sum(),p.round(3),r.round(3),(p/r).round(2)))
