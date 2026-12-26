"""fit.py : how far each edge of the render sits from the photograph's, measured across the edge, and a smooth 3-D correction that closes the gap."""
import cv2,numpy as np,time,sys
import scipy.sparse as sp, scipy.sparse.linalg as sl
from dev import *
A=cv2.imread("/tmp/h5_A.png"); h,w=A.shape[:2]; P=photo("A",h,w,0,0,5700,4030)
lg=lambda x:np.sqrt(cv2.GaussianBlur(cv2.cvtColor(x,6),(0,0),.8).astype(np.float32)+6)*.6
a,p=lg(A),lg(P); i=ids(U+"h5_A_id.exr"); N={int(l.split()[0]):l.split()[1] for l in open(U+"h5_A_parts.txt")}
soft=np.isin(i,[k for k,v in N.items() if any(q in v for q in("leaf","bush","box","plum","bark","grass","curtain","glass","frost","park","road","line","mark"))])|(i==0)
import os
q0=np.fromfile("/tmp/zA.f32",np.int32);Z=q0[:h*w].copy().view(np.float32).reshape(h,w);PID=q0[h*w:].reshape(h,w)
C=np.array([50.94303213,-24.18692602,-2.86546306]);R=np.array([.44948415,.89310067,.01830813]);D=np.array([-.89157094,.44725551,.07116020]);Up=np.array([.05536481,-.04830837,.99729687]);F,CX,CY=13939.123435*.7,2859*.7,2129.5*.7
shingle=np.isin(i,[k for k,v in N.items() if "roof" in v or "scale" in v or "pent" in v]); inside=cv2.erode(shingle.astype(np.uint8),np.ones((9,9)))>0    # rows of shingles repeat: only their outlines count
# edge points of the render
g=cv2.GaussianBlur(a,(0,0),1.);gx,gy=cv2.Sobel(g,5,1,0),cv2.Sobel(g,5,0,1);m=np.hypot(gx,gy);E=cv2.Canny((gx*300).clip(-32000,32000).astype(np.int16),(gy*300).clip(-32000,32000).astype(np.int16),70,190)>0
E&=cv2.erode((~soft&~inside).astype(np.uint8),np.ones((5,5)))>0; E[:14]=E[-14:]=0;E[:,:14]=E[:,-14:]=0
y,x=np.nonzero(E); rng=np.random.default_rng(1); q=rng.permutation(len(x))[:200000]; x,y=x[q].astype(np.float32),y[q].astype(np.float32); ix,iy=x.astype(int),y.astype(int)
n=np.stack([gx[iy,ix],gy[iy,ix]],1);n/=np.linalg.norm(n,axis=1,keepdims=True);t=np.stack([-n[:,1],n[:,0]],1)
z=np.full(len(ix),1e30,np.float32);pid=np.full(len(ix),-1)
for oy in range(-2,3):
    for ox in range(-2,3): zq=Z[iy+oy,ix+ox];b=zq<z;z[b]=zq[b];pid[b]=PID[iy+oy,ix+ox][b]
z0=z                      # the nearer surface owns the edge
W3=C+z[:,None]*(D+((x+.5-CX)/F)[:,None]*R-((y+.5-CY)/F)[:,None]*Up); ok=(z<130)&(pid>=0); x,y,n,t,z,W3,pid=[v[ok] for v in(x,y,n,t,z,W3,pid)]
blk=(x//150).astype(int)*1000+(y//150).astype(int); ub=np.unique(blk); hold=np.isin(blk,rng.permutation(ub)[:len(ub)//7]) if len(sys.argv)<2 else rng.random(len(x))<.02; print("edge points",len(x),"box",W3.min(0),W3.max(0))
def prof(im,cx,cy,us,vs):
    o=np.zeros((len(cx),len(us)),np.float32)
    for v in vs:
        X=cx[:,None]+n[:,:1]*us+t[:,:1]*v;Y=cy[:,None]+n[:,1:]*us+t[:,1:]*v
        for k in range(0,len(cx),30000): o[k:k+30000]+=cv2.remap(im,X[k:k+30000].astype(np.float32),Y[k:k+30000].astype(np.float32),1,borderMode=cv2.BORDER_REPLICATE)
    return o/len(vs)
def match(d,S,half,vs,st=.5):
    us=np.arange(-half,half+.01,st,np.float32);r=prof(a,x,y,us,vs);r=np.diff(r,axis=1);r/=np.linalg.norm(r,axis=1,keepdims=True)+1e-6
    ul=np.arange(-half-S,half+S+.01,st,np.float32);b=np.diff(prof(p,x+d[:,0],y+d[:,1],ul,vs),axis=1);L=r.shape[1];K=b.shape[1]-L+1;c=np.empty((len(x),K),np.float32)
    for k in range(K): s=b[:,k:k+L];c[:,k]=(s*r).sum(1)/(np.linalg.norm(s,axis=1)+.02)
    j=c.argmax(1);jj=np.clip(j,1,K-2);f=np.arange(len(x));c0,c1,c2=c[f,jj-1],c[f,jj],c[f,jj+1];sub=np.clip(.5*(c0-c2)/(c0-2*c1+c2-1e-9),-1,1)
    far=np.abs(np.arange(K)[None]-j[:,None])>3/st;c_=np.where(far,c,-1).max(1); good=(c1>.75)&(c1-c_>.05)&(j>0)&(j<K-1)
    return (jj+sub)*st-S,good,c1
def stats(s,g,l):
    for nm,k in(("fitted",~hold),("held out",hold)): e=np.abs(s[g&k]);print(f"  {l:12s}{nm:9s} matched {(g&k).sum()/k.sum():.2f}  median {np.median(e):.2f}  75% {np.percentile(e,75):.2f}  90% {np.percentile(e,90):.2f}  within 1px {(e<1).mean():.2f}")
lo=W3.min(0)-.8
def basis(X,c):
    q=(X-lo)/c;k=np.floor(q).astype(int);f=q-k;nd=np.ceil((W3.max(0)+1.6-lo)/c).astype(int)+2;I,V=[],[]
    for m_ in range(8):
        b=np.array([m_&1,m_>>1&1,m_>>2&1]);kk=k+b;I.append(kk[:,0]*nd[1]*nd[2]+kk[:,1]*nd[2]+kk[:,2]);V.append(np.prod(np.where(b,f,1-f),1))
    return sp.csr_matrix((np.concatenate(V),(np.tile(np.arange(len(X)),8),np.concatenate(I))),(len(X),int(np.prod(nd)))),nd
def lap(nd):
    G=np.arange(int(np.prod(nd))).reshape(nd);r=[]
    for ax in range(3):
        u=np.take(G,range(nd[ax]-1),ax).ravel();v=np.take(G,range(1,nd[ax]),ax).ravel();M=len(u);r.append(sp.csr_matrix((np.r_[np.ones(M),-np.ones(M)],(np.r_[:M,:M],np.r_[u,v])),(M,G.size)))
    Q=sp.vstack(r);return Q.T@Q


NP=int(sys.argv[2]); yy,xx=np.nonzero(PID>=0);pp=PID[yy,xx];ct=np.bincount(pp,minlength=NP);x0=np.full(NP,1e9);x1=-x0;y0=x0.copy();y1=-x0
np.minimum.at(x0,pp,xx);np.maximum.at(x1,pp,xx);np.minimum.at(y0,pp,yy);np.maximum.at(y1,pp,yy);sz=np.maximum(np.maximum(x1-x0,y1-y0)/2,6);cx_,cy_=(x0+x1)/2,(y0+y1)/2
seen=ct>0;un=np.full(NP,-1);un[seen]=np.arange(seen.sum());M_=int(seen.sum());th=np.zeros(6*M_)
def rows(X,Y,q,dr,wsign=1.):                               # coefficients of dr . d(X,Y) for piece q
    f=[np.ones(len(X)),(X-cx_[q])/sz[q],(Y-cy_[q])/sz[q]];k=np.arange(len(X));u=un[q]*6
    return sp.csr_matrix((np.concatenate([dr[:,0]*g for g in f]+[dr[:,1]*g for g in f])*wsign,(np.tile(k,6),np.concatenate([u+j for j in range(6)]))),(len(X),6*M_))
def pairs():
    o=[]
    for dy,dx in((0,4),(4,0)):
        a_,b_=PID[:h-dy,:w-dx],PID[dy:,dx:];m=(a_!=b_)&(a_>=0)&(b_>=0)&(np.abs(Z[:h-dy,:w-dx]-Z[dy:,dx:])<.35);Y,X=np.nonzero(m);o.append(np.stack([X+dx/2,Y+dy/2,a_[Y,X],b_[Y,X]],1))
    o=np.concatenate(o);o=o[rng.permutation(len(o))[:120000]];return o[:,0],o[:,1],o[:,2].astype(int),o[:,3].astype(int)
qx,qy,qa,qb=pairs();tiny=sz<34;nmv=sum([[l.split()[0]]*int(l.split()[1]) for l in open("/tmp/pieces.txt")],[]);roofy=np.array(["roof" in q for q in nmv]);jw=np.where(tiny[qa]|tiny[qb]|roofy[qa]|roofy[qb],4.,1.);big=~tiny[pid]   # beads and buttons follow what they sit on;print("pieces seen",M_,"joints",len(qx))
one=lambda u,v,m:np.tile([[u,v]],(m,1)).astype(float)
JX=[rows(qx,qy,qa,one(*e,len(qx)))-rows(qx,qy,qb,one(*e,len(qx))) for e in((1,0),(0,1))]
def disp(): g=lambda e:rows(x,y,pid,one(*e,len(x)))@th;return np.stack([g((1,0)),g((0,1))],1)
def solve(data,wj,sj,ss,small=0):                          # data: (direction, offset, weight, outlier scale); joints: weight and give; ss: how far a piece may stretch, px
    global th
    Js,rs,ws,sg=[],[],[],[]
    for dr,off,wt,sc in data: k=(wt>0)&big;Js.append(rows(x[k],y[k],pid[k],dr[k]));rs.append(off[k]);ws.append(wt[k]);sg.append(np.full(k.sum(),sc))
    for J_ in JX: Js.append(J_);rs.append(np.zeros(len(qx)));ws.append(wj*jw);sg.append(np.full(len(qx),sj))
    J=sp.vstack(Js).tocsr();r,wt,sg=map(np.concatenate,(rs,ws,sg));pr=np.tile([1e-3,1,1,1e-3,1,1],M_);pr[pr==1]=20/ss**2
    for it in range(6): e=J@th-r;ww=wt/(1+(e/sg)**2);M=J.T@sp.diags(ww)@J+sp.diags(pr);th,_=sl.cg(M,J.T@(ww*r),x0=th,maxiter=600,rtol=1e-4,M=sp.diags(1/M.diagonal()))
g2c=lambda q:cv2.merge([cv2.Sobel(cv2.GaussianBlur(q,(0,0),1.6),5,1,0),cv2.Sobel(cv2.GaussianBlur(q,(0,0),1.6),5,0,1)])
ga,gp=g2c(a),g2c(p)
def seeds(d,half,S,step,acc):                               # whole patches matched both ways
    gxy={};key=(x//step).astype(int)*10000+(y//step).astype(int);o=np.argsort(key,kind="stable");u,st,ct=np.unique(key[o],return_index=True,return_counts=True);off=np.zeros((len(x),2));wt=np.zeros(len(x))
    for s0,c0 in zip(st,ct):
        if c0<12: continue
        q=o[s0:s0+c0];X,Y=int(x[q].mean()),int(y[q].mean());dm=np.median(d[q],0);X2,Y2=np.round([X+dm[0],Y+dm[1]]).astype(int)
        if min(X,Y,w-X,h-Y)<=half or min(X2,Y2,w-X2,h-Y2)<=half+S: continue
        m=cv2.matchTemplate(gp[Y2-half-S:Y2+half+S+1,X2-half-S:X2+half+S+1],ga[Y-half:Y+half+1,X-half:X+half+1],cv2.TM_CCOEFF_NORMED);_,v1,_,(mx,my)=cv2.minMaxLoc(m)
        if v1<acc or mx in(0,2*S) or my in(0,2*S): continue
        m2=m.copy();cv2.circle(m2,(mx,my),6,-1,-1)
        if v1-m2.max()<.05: continue
        off[q]=[X2-X+mx-S,Y2-Y+my-S]-d[q];wt[q]=v1
    print("  patches matched",round((wt>0).mean(),2),"typical offset",np.round(np.median(np.hypot(*off[wt>0].T)),1));return off,wt
eX,eY=one(1,0,len(x)),one(0,1,len(x));d=np.zeros((len(x),2));levels=[]
s,gd,_=match(d,12,12,np.arange(-12,13,3));stats(s,gd,"before")
for half,S,step,acc,wj,sj,ss in((130,46,70,.35,1.,3.,2.),(80,24,50,.4,.5,3.,4.),(48,12,36,.45,.3,2.5,6.)):
    off,wt=seeds(d,half,S,step,acc);wt=wt*~hold;tg=d+off;solve([(eX,tg[:,0],wt*.5,3.),(eY,tg[:,1],wt*.5,3.)],wj,sj,ss);d=disp()
for S,half,vr,wj,sj,ss,acc in((12,12,12,.4,2.5,4.,2.),(9,10,10,.3,2.,4.,1.7),(7,10,10,.25,1.5,4.,1.4),(6,9,9,.2,1.2,4.,1.2),(6,9,9,.2,1.,4.,1.)):
    s,gd,cc=match(d,S,half,np.arange(-vr,vr+1,3));solve([(n,(n*d).sum(1)+s,(gd&~hold)*cc,acc)],wj,sj,ss);d=disp();s,gd,_=match(d,8,9,np.arange(-8,9,3));stats(s,gd,f"range {S}")
print("moved, 4K px: median %.1f 95%% %.1f"%tuple(np.percentile(np.hypot(*d.T),[50,95])))
T=np.zeros((NP,11),np.float32);u=un[seen];q=th.reshape(-1,6)[u];T[seen]=np.stack([cx_[seen],cy_[seen],sz[seen],((x1-x0)/2/sz+.5)[seen],((y1-y0)/2/sz+.5)[seen]]+[q[:,j] for j in range(6)],1)
L=[l.split() for l in open("/tmp/pieces.txt")];assert sum(int(c) for _,c in L)==NP;f=open(ROOT+"/data/settle.bin","wb");f.write(np.int32([len(L)]).tobytes());k=0
for nm,c in L: c=int(c);f.write(nm.encode().ljust(32,b"\0"));f.write(np.int32([c]).tobytes());f.write(T[k:k+c].tobytes());k+=c
f.close()
