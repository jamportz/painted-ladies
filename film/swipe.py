"""film.py still|film : photograph -> mesh -> Arnold, one slanted line going out and coming back."""
import sys,os; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","tools"))
import cv2,numpy as np,sys,subprocess,glob,os
from PIL import Image,ImageDraw,ImageFont
from fontTools.ttLib import TTFont
from dev import photo
W,H,FPS,END=1920,1080,30,18.0
def font(pat,size):
    o="/tmp/"+pat+".ttf"
    if not os.path.exists(o): f=TTFont(glob.glob("/tmp/fnt/**/"+pat+".woff2",recursive=True)[0]); f.flavor=None; f.save(o)
    return ImageFont.truetype(o,size)
A=cv2.imread("/tmp/f7_A.png"); h,w=A.shape[:2]; big=2048; k=big/w
S=[cv2.resize(x[150:150+round(w*9/16)],(big,1152),interpolation=cv2.INTER_AREA) for x in(photo("A",h,w,0,0,5700,4030),cv2.imread("/tmp/mesh.png"),A)]
it,ti,ca=font("old-standard-tt-latin-400-italic",50),font("old-standard-tt-latin-400-normal",112),font("libre-franklin-latin-400-normal",27)
def text(draws):
    m=Image.new("RGBA",(W,H),(0,0,0,0)); d=ImageDraw.Draw(m)
    for xy,s,f,c in draws: d.text(xy,s,font=f,fill=c)
    a=np.asarray(m).astype(np.float32); sh=cv2.GaussianBlur(a[...,3],(0,0),9)/255*.45; al=a[...,3]/255; return a[...,2::-1],al[...,None],sh[...,None]
X=96
title=text([((X,84),"The making of",it,(255,206,120,255)),((X-5,132),"Painted Ladies",ti,(246,240,228,255))])
caps=[text([((X,282),s,ca,(240,244,246,255))]) for s in("Photograph: Carol M. Highsmith, Library of Congress","The mesh: 18.1 million triangles, built in C++","Rendered in Arnold","Photograph on the left, Arnold on the right\nPhoto: Carol M. Highsmith, Library of Congress")]
def over(f,t,o): c,a,s=t; f=f*(1-s*o); return f*(1-a*o)+c*a*o
sm=lambda x:(lambda x:x*x*x*(x*(6*x-15)+10))(min(max(x,0),1)); lin=lambda t,a,b:min(max((t-a)/(b-a),0),1)
yy,xx=np.mgrid[0:H,0:W].astype(np.float32); TILT=.125; D=xx-(yy-H/2)*TILT; LO,HI=-90,W+90; MID=.60*W
def frame(t):
    z=1.0+.055*(1-np.cos(np.pi*t/END))/2; s=W/big*z; cx,cy=.66*big,.60*1152; M=np.float32([[s,0,.66*W-s*cx],[0,s,.60*H-s*cy]])
    g=lambda i:cv2.warpAffine(S[i],M,(W,H),flags=cv2.INTER_AREA if 0 else cv2.INTER_LANCZOS4,borderMode=cv2.BORDER_REPLICATE).astype(np.float32)
    if t<1.2: f,x=g(0),None
    elif t<5.0:
        x=LO+(HI-LO)*sm(lin(t,1.2,3.6)); f=g(1) if x>=HI else None
        if f is None: l=np.clip(x-D+.5,0,1)[...,None]; f=g(1)*l+g(0)*(1-l)
    elif t>=11.0:
        x=LO+(HI-LO)*sm(lin(t,11.0,13.6)) if t<13.9 else HI+(LO-HI)*sm(lin(t,13.9,16.5)); l=np.clip(x-D+.5,0,1)[...,None]; f=g(0)*l+g(2)*(1-l)
    else:
        x=HI+(MID-HI)*sm(lin(t,5.0,6.7)) if t<7.6 else MID+(LO-MID)*sm(lin(t,7.6,9.5))
        l=np.clip(x-D+.5,0,1)[...,None]; f=g(1)*l+g(2)*(1-l)
    if x is not None and LO<x<HI:
        e=np.abs(D-x); f=f+np.exp(-(e/16)**2)[...,None]*np.float32([20,60,90]); b=np.clip(2.6-e,0,1)[...,None]; f=f*(1-b)+np.float32([70,178,255])*b
    f=over(f,title,sm(lin(t,0,.01)))
    for i,o in enumerate((1-lin(t,1.5,1.9),lin(t,2.0,2.4)*(1-lin(t,7.7,8.0)),lin(t,8.6,9.1)*(1-lin(t,10.8,11.1))+lin(t,16.6,17.0),lin(t,11.1,11.5)*(1-lin(t,16.2,16.5)))):
        if o>0: f=over(f,caps[i],o)
    return np.clip(f+.5,0,255).astype(np.uint8)
if sys.argv[1]=="still":
    v=[frame(t) for t in(.5,7.1,10,12.2,15.2,17.6)]; r=[cv2.resize(x,(960,540),interpolation=3) for x in v]
    cv2.imwrite("/tmp/zz.jpg",np.vstack([np.hstack(r[i:i+2]) for i in(0,2,4)]),[1,92]); cv2.imwrite("/tmp/mid.png",v[3])
else:
    o="out/Painted Ladies making of.mp4"; tmp="/tmp/film_part.mp4"
    p=subprocess.Popen(["ffmpeg","-y","-loglevel","error","-f","rawvideo","-pix_fmt","bgr24","-s",f"{W}x{H}","-r",str(FPS),"-i","-","-vf","scale=out_color_matrix=bt709:out_range=tv,format=yuv420p","-c:v","libx264","-crf","16","-preset","medium","-colorspace","bt709","-color_primaries","bt709","-color_trc","bt709","-movflags","+faststart",tmp],stdin=subprocess.PIPE)
    for n in range(int(END*FPS)): p.stdin.write(frame(n/FPS).tobytes())
    p.stdin.close(); assert p.wait()==0; os.replace(tmp,o) if os.stat("/tmp").st_dev==os.stat(os.path.dirname(o)).st_dev else __import__("shutil").move(tmp,o); print(os.path.getsize(o))
