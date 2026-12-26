import cv2,numpy as np,sys
from dev import photo
D="out/"
def go(t,cam,crop,pre,cut):
    A=cv2.imread(f"/tmp/{t}.png");h,w=A.shape[:2];P=photo(cam,h,w,*crop);y0=int(cut*h);A,P=A[y0:],P[y0:];h=A.shape[0]
    def save(n,p0,p1,first):   # line p0-p1; photo on the left / top side
        S=4;d=np.array(p1,float)-p0;nrm=np.array([d[1],-d[0]])/np.hypot(*d);yy,xx=np.mgrid[0:h,0:w].astype(np.float32);s=(xx-p0[0])*nrm[0]+(yy-p0[1])*nrm[1]
        if first*s[0,0]<0: s=-s
        k=np.clip(s*first+.5,0,1)[...,None];o=P*k+A*(1-k);b=np.clip(w/900-np.abs(s)+.5,0,1)[...,None];o=o*(1-b)+255*b
        cv2.imwrite(D+f"Painted Ladies{pre} {n}.jpg",o.astype(np.uint8),[1,92])
    save("diagonal slash - photo left Arnold right",(w*.62,0),(w*.38,h),1)
    save("horizontal slash - photo top Arnold below",(0,h*.62),(w,h*.42),1)
    return
go("h5_A","A",(0,0,5700,4030),"",0)
