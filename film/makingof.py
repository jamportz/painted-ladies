"""makingof.py still | film [scene ...] : cut the breakdown together. REN = the developed Arnold render to use."""
import sys,os; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","tools"))
import cv2,numpy as np,sys,subprocess,glob,os
from PIL import Image,ImageDraw,ImageFont
from fontTools.ttLib import TTFont
from dev import *
W,H=1920,1080; REN=os.environ.get("REN","f7_A"); G=(255,190,92); IV=(246,240,228)
def font(p,s):
    o="/tmp/"+p+".ttf"
    if not os.path.exists(o): f=TTFont(glob.glob("/tmp/fnt/**/"+p+".woff2",recursive=True)[0]);f.flavor=None;f.save(o)
    return ImageFont.truetype(o,s)
it=lambda s:font("old-standard-tt-latin-400-italic",s);rg=lambda s:font("old-standard-tt-latin-400-normal",s);fr=lambda s:font("libre-franklin-latin-400-normal",s)
def layer(items,shade=.55):
    m=Image.new("RGBA",(W,H),(0,0,0,0));d=ImageDraw.Draw(m)
    for x,y,s,f,c in items: d.multiline_text((x,y),s,font=f,fill=c+(255,),spacing=12)
    a=np.asarray(m).astype(np.float32);al=a[...,3:]/255;sh=cv2.GaussianBlur(a[...,3],(0,0),14)[...,None]/255*shade*1.6;return a[...,2::-1],al,np.clip(sh,0,.75)
def pill(items):
    m=Image.new("RGBA",(W,H),(0,0,0,0));d=ImageDraw.Draw(m)
    for x,y,s,f,c in items: b=d.textbbox((x,y),s,font=f);d.rounded_rectangle((b[0]-18,b[1]-13,b[2]+18,b[3]+13),12,fill=(13,20,26,215));d.text((x,y),s,font=f,fill=c+(255,))
    a=np.asarray(m).astype(np.float32);return a[...,2::-1],a[...,3:]/255,np.zeros((H,W,1),np.float32)
def cap(n,t,s): return layer([(96,84,n,it(54),G),(92,140,t,rg(84),IV),(96,262,s,fr(31),(226,234,238))])
def put(f,l,o=1.): c,a,s=l;f=f*(1-s*o);return f*(1-a*o)+c*a*o
sm=lambda x:(lambda x:x*x*x*(x*(6*x-15)+10))(min(max(x,0),1));lin=lambda t,a,b:min(max((t-a)/(b-a),0),1)
yy,xx=np.mgrid[0:H,0:W].astype(np.float32);DG=xx-(yy-H/2)*.125
def warp(i,z,ax,ay): h,w=i.shape[:2];s=W/w*z;return cv2.warpAffine(i,np.float32([[s,0,ax*W*(1-z)],[0,s,ay*H*(1-z)]]),(W,H),flags=cv2.INTER_CUBIC,borderMode=1).astype(np.float32)
def small(i): return cv2.resize(i,(2048,1152),interpolation=cv2.INTER_AREA)
c169=lambda i,y0:i[y0:y0+round(i.shape[1]*9/16)]
def edge(f,x,w=2.6): e=np.abs(DG-x);f=f+np.exp(-(e/16)**2)[...,None]*np.float32([20,60,90]);b=np.clip(w-e,0,1)[...,None];return f*(1-b)+np.float32([70,178,255])*b
wipe=lambda a,b,x:(lambda l:a*l+b*(1-l))(np.clip(x-DG+.5,0,1)[...,None])
BG=np.float32([32,24,16])*np.ones((H,W,1),np.float32)
def s_open():
    A=cv2.imread(ROOT+"/reference/20922.jpg")[0:4030,0:5700];B=cv2.imread(ROOT+"/reference/20921.jpg");a=small(cv2.resize(c169(A,214),(4096,2304),interpolation=3));T=layer([(96,84,"The making of",it(50),(255,206,120)),(91,132,"Painted Ladies",rg(112),IV)]);C=cap("1","Two photographs","Carol M. Highsmith, 2012. Library of Congress.\nNo 3D scans, models or textures.")
    fw=860;A2=cv2.resize(A,(fw,int(fw*A.shape[0]/A.shape[1])),interpolation=3).astype(np.float32);B2=cv2.resize(B,(fw,int(fw*B.shape[0]/B.shape[1])),interpolation=3).astype(np.float32);n=130
    def F(k):
        t=k/30;f=warp(a,1+.02*t/2,.66,.6);q=sm(lin(t,1.5,2.3))
        if q<=0: return put(f,T,lin(t,.0,.01))
        g=BG.copy()
        for i,(im,x) in enumerate(((A2,96),(B2,W-96-fw))):
            o=sm(lin(t,1.6+.18*i,2.4+.18*i));y=int(400+60*(1-o));h=im.shape[0];h2=min(h,H-y);g[y:y+h2,x:x+fw]=g[y:y+h2,x:x+fw]*(1-o)+im[:h2]*o
        g=put(g,C,q);return f*(1-q)*1.+g*q
    return n,F
GR=(np.clip(1-np.hypot(xx/1250,yy/640),0,1)**.8*.85)[...,None]
def s_clip(name,c,dx=0,g=0):
    def mk():
        v=cv2.VideoCapture(f"/tmp/bd/{name}.mp4");n=int(v.get(7));st={"k":-1,"f":None}
        def F(k):
            if k<st["k"]: v.set(1,k);st["k"]=k-1
            while st["k"]<k: ok,q=v.read();st["f"]=q if ok else st["f"];st["k"]+=1
            f=st["f"].astype(np.float32);f=cv2.warpAffine(f,np.float32([[1,0,dx],[0,1,0]]),(W,H),borderMode=1) if dx else f;f=f*(1-GR)+np.float32([26,20,13])*GR if g else f;return put(f,c,sm(lin(k/30,.15,.6)))
        return n,F
    return mk
def s_fit():
    P=cv2.resize(cv2.imread(ROOT+"/reference/20922.jpg")[250:1375,3700:5700],(W,H),interpolation=3).astype(np.float32);w0,w1=[cv2.resize(cv2.imread(f"/tmp/fit{k}.pgm",0),(W,H)).astype(np.float32)[...,None]/255 for k in(0,1)];C=cap("6","Nudged into place","About 6,000 pieces shift\nto meet the photo’s edges.")
    L=pill([(96,890,"Orange: as first built",fr(31),(255,170,70)),(96,956,"Blue: after the fit",fr(31),(120,235,255))])
    def F(k):
        t=k/30;d=1-.55*sm(lin(t,.2,.8));f=P*d;a=sm(lin(t,.5,1.1))*(1-.75*sm(lin(t,2.3,3.1)));b=sm(lin(t,2.0,2.8));f=f*(1-w0*a)+np.float32([50,150,255])*w0*a;f=f*(1-w1*b)+np.float32([255,235,120])*w1*b;return put(put(f,C,sm(lin(t,.15,.6))),L,sm(lin(t,.6,1.1)))
    return 135,F
_c={}
def arn():
    if _c: return _c
    A=cv2.imread(f"/tmp/{REN}.png");h,w=A.shape[:2];b=layers(U+REN+"_aux.exr");land=(ids(U+REN+"_id.exr")>0)[...,None];x=layers(U+REN+".exr")[""][...,:3];sky=np.float32([32,24,16])
    N=np.where(land,(b["N"][...,::-1]*.5+.5)*255,sky);al=np.clip(b["diffuse_albedo"],0,1);Al=np.where(land,srgb(al)[...,::-1]*255,sky);ir=cv2.GaussianBlur(x.astype(np.float32),(0,0),1.)/np.maximum(cv2.GaussianBlur(al.astype(np.float32),(0,0),1.),.04);ir/=np.percentile(ir[land[...,0]],93);Li=np.where(land,srgb(np.clip(ir,0,1))[...,::-1]*255,sky)
    y0=round(150*h/2821)
    for k,v in dict(N=N,Al=Al,Li=Li,A=A,P=photo("A",h,w,0,0,5700,4030)).items(): _c[k]=small(np.clip(v[y0:y0+round(w*9/16)],0,255).astype(np.uint8))
    return _c
def s_pass():
    D=arn();C=cap("7","Rendered in Arnold","18.1 million triangles, 15 minutes\non one cloud machine.");X=[0,W*.33,W*.66];lab=pill([(130,990,"Surface direction",fr(30),IV),(int(W*.33)+90,990,"Paint colour",fr(30),IV),(int(W*.66)+100,990,"Light alone",fr(30),IV)])
    def F(k):
        t=k/30;z=1+.035*t/6;N,Al,Li,A=[warp(D[q],z,.66,.6) for q in("N","Al","Li","A")];a=sm(lin(t,0,1.1));b=sm(lin(t,.3,1.4));f=N;x1=W+120-(W+120-X[1])*a;x2=W+120-(W+120-X[2])*b;f=wipe(f,Al,x1);f=wipe(f,Li,x2) if x2>x1 else f;f=edge(edge(f,x1),x2);f=put(f,lab,sm(lin(t,1.2,1.6))*(1-sm(lin(t,2.7,3.0))))
        if t>2.9: x=-120+(W+240)*sm(lin(t,2.9,5.0));f=wipe(A,f,x);f=edge(f,x) if x<W+110 else A
        return put(f,C,sm(lin(t,.2,.6)))
    return 190,F
def s_direct():
    D=arn();A=cv2.imread(f"/tmp/{REN}.png");h,w=A.shape[:2];P=photo("A",h,w,0,0,5700,4030);cw=1500;ch=round(cw*9/16)
    crop=lambda i,x,y:cv2.resize(i[y:y+ch,x:x+cw],(2048,1152),interpolation=cv2.INTER_CUBIC)
    V=[(D["P"],D["A"])]+[(crop(P,x,y),crop(A,x,y)) for x,y in((2480,240),(1000,760))];tl=pill([(96,990,"Photograph",fr(30),IV)]);tr=pill([(W-220,990,"Arnold",fr(30),IV)]);cr=pill([(96,84,"Photograph: Carol M. Highsmith, Library of Congress",fr(26),(226,234,238))])
    def F(k):
        t=k/30;i=0 if t<6.2 else 1 if t<9.8 else 2;u=t-(0,6.2,9.8)[i];p,a=[warp(q,1.02+.012*u,.6,.5) for q in V[i]];LO,HI=-110,W+110
        x=(LO+(HI-LO)*sm(lin(u,.4,3.0)) if u<3.2 else HI+(LO-HI)*sm(lin(u,3.2,5.8))) if i==0 else LO+(HI-LO)*sm(lin(u,.3,3.3))
        f=p if x>=HI else a if x<=LO else edge(wipe(p,a,x),x);l=sm((x-330)/160);r=sm((W-330-x)/160);f=put(put(f,tl,l),tr,r);return put(f,cr,1. if i==0 else 0.) if i==0 else f
    return 400,F
def s_end():
    D=arn();T=layer([(96,84,"Painted Ladies",rg(112),IV),(100,236,"Built by Claude in C++. Rendered in Arnold.",fr(34),(240,244,246)),(100,286,"Photograph: Carol M. Highsmith, Library of Congress",fr(26),(226,234,238))])
    return 110,lambda k:put(warp(D["A"],1.02+.02*k/110,.66,.6),T,sm(lin(k/30,.2,.7)))
S=dict(open=s_open,build=s_clip("build",cap("2","Built in code","The white house: 6,480 pieces,\neach one placed by C++.")),explode=s_clip("explode",cap("3","Taken apart","Every board, button and shingle\nis its own piece.")),tree=s_clip("tree",cap("4","Grown, not copied","Limbs traced from the photos,\nthen leaves added one by one."),dx=130),street=s_clip("street",cap("5","The whole street","Nine buildings, all from\nthe same small kit of parts."),g=1),fit=s_fit,passes=s_pass,direct=s_direct,end=s_end)
def fin(f,k,n,first,last): q=1 if (first and k<8) else min(1,(k+1)/8);q=min(q,1 if last else (n-k)/8);return np.clip(BG*(1-q)+f*q+.5,0,255).astype(np.uint8)
if sys.argv[1]=="still":
    r=[]
    for nm,ks in(("direct",(50,110,235,265,330,360)),("end",(80,80))):
        n,F=S[nm]()
        for k in ks: r.append(cv2.resize(np.clip(F(k),0,255).astype(np.uint8),(800,450),interpolation=3))
    cv2.imwrite("/tmp/zz.jpg",np.vstack([np.hstack(r[i:i+2]) for i in range(0,len(r),2)]),[1,90])
else:
    names=list(S)
    for nm in(sys.argv[2:] or names):
        n,F=S[nm]();o=f"/tmp/bd/cut_{nm}.mp4";p=subprocess.Popen(["ffmpeg","-y","-loglevel","error","-f","rawvideo","-pix_fmt","bgr24","-s",f"{W}x{H}","-r","30","-i","-","-vf","scale=out_color_matrix=bt709:out_range=tv,format=yuv420p","-c:v","libx264","-crf","17","-preset","veryfast","-colorspace","bt709","-color_primaries","bt709","-color_trc","bt709",o+".part.mp4"],stdin=subprocess.PIPE)
        for k in range(n): p.stdin.write(fin(F(k),k,n,nm=="open",nm=="end").tobytes())
        p.stdin.close();assert p.wait()==0;os.replace(o+".part.mp4",o);print(nm,n,flush=True)
    open("/tmp/bd/list.txt","w").write("".join(f"file 'cut_{n}.mp4'\n" for n in names))
    if all(os.path.exists(f"/tmp/bd/cut_{n}.mp4") for n in names): subprocess.run(["ffmpeg","-y","-loglevel","error","-f","concat","-i","/tmp/bd/list.txt","-c","copy","-movflags","+faststart","out/Painted Ladies breakdown.mp4"],check=True);print(os.path.getsize("out/Painted Ladies breakdown.mp4"))
