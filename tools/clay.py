import cv2,numpy as np
from dev import *
t="f7_A"; b=layers(U+t+"_aux.exr"); print({k:v.shape for k,v in b.items()})
i=ids(U+t+"_id.exr"); N={int(l.split()[0]):l.split()[1] for l in open(U+t+"_parts.txt")}
L=layers(U+t+".exr")[""][...,:3]
key=[k for k in b if "N" in k or "ormal" in k][0]; alb=[k for k in b if "alb" in k.lower()]; n=b[key][...,:3].astype(np.float32); h,w=n.shape[:2]
print(key,alb,[np.round(n[y,x],2) for y,x in((900,3300),(1000,1500))])
n=np.stack([n[...,0],-n[...,2],n[...,1]],-1); n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-4)     # y up to z up
r,d,u=[np.array(v) for v in((.44948415,.89310067,.01830813),(-.89157094,.44725551,.07116020),(.05536481,-.04830837,.99729687))]
nx,ny,nz=n@r,n@u,-(n@d)
lum=cv2.GaussianBlur((L@np.array([.3,.5,.2])).astype(np.float32),(0,0),1.2); a=(b[alb[0]][...,:3].mean(2) if alb else np.full((h,w),.5)).astype(np.float32)
irr=np.clip(lum/np.maximum(cv2.GaussianBlur(a,(0,0),1.2),.03),0,None); land=i>0; irr/=np.percentile(irr[land],90); irr=np.clip(irr,0,1)**.6
isin=lambda *q:np.isin(i,[k for k,v in N.items() if any(s in v for s in q)])
gold=isin("glass","curtain","shade","blind","button","knob","gold","fan"); gm=cv2.GaussianBlur(gold.astype(np.float32),(0,0),.8)[...,None]
leaf=isin("leaf","bush","box","plum","grass"); lm=cv2.GaussianBlur(leaf.astype(np.float32),(0,0),.8)[...,None]
kl=lambda x,y,z:np.clip((nx*x+ny*y+nz*z)/np.sqrt(x*x+y*y+z*z),0,1)[...,None]
key1,rim,fill=kl(-.8,.55,.5),kl(.9,.25,.35),kl(.1,.9,.6); hx=kl(-.42,.35,.84); spec=hx**38
occ=(.30+.70*irr)[...,None]; C=lambda x:np.array([int(x[k:k+2],16) for k in(4,2,0)],np.float32)/255
teal=C("0c2530")*.55+occ*(C("2a7284")*.80*key1+C("174552")*fill*.8+C("5fd0e6")*rim**2*.55)+C("c8f6ff")*spec*.35*occ
au=C("5a3305")*.55+occ*(C("f2a22a")*(.40*fill+.60*key1+.22)+C("ffe39a")*spec*.5)
veg=C("081a20")*.6+occ*(C("1f5a62")*(.75*key1+.35*fill)+C("4fb4c4")*rim**2*.2)
c=teal*(1-lm)+veg*lm; c=c*(1-gm)+au*gm
yy=np.linspace(0,1,h)[:,None,None]; sky=C("0e171c")*(1-yy)+C("16262d")*yy; lf=cv2.GaussianBlur(land.astype(np.float32),(0,0),.6)[...,None]; c=c*lf+sky*(1-lf)
np.save("/tmp/clay.npy",c.astype(np.float32))
m=cv2.imread("/tmp/w2.pgm",0)[:h,:w].astype(np.float32)/255; m=cv2.copyMakeBorder(m,0,h-m.shape[0],0,w-m.shape[1],1)[...,None]
line=C("c9f3fb")*(1-gm)+C("fff0c0")*gm; k=m*(.80-.42*lm-.45*gm); o=c*(1-k)+line*k
cv2.imwrite("/tmp/mesh.png",(np.clip(o,0,1)*255+.5).astype(np.uint8)); cv2.imwrite("/tmp/zz.jpg",np.vstack([cv2.resize((np.clip(o,0,1)*255).astype(np.uint8),(1500,1061),interpolation=3),(np.clip(o,0,1)*255).astype(np.uint8)[500:1300,2300:3800]]),[1,92])
