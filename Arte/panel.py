from clay import *
from PIL import ImageDraw,ImageFont
from scipy.ndimage import distance_transform_edt,gaussian_filter
import sys
W,H=1040,760
WIN=(26,26,988,300);LIST=(26,356,604,378);LTC=(656,356,358,92)
#      painel     moldura   fundo     ceu       nuvem     logo      rolinho
PAL=[('#5f8da3','#2c475a','#2a4254','#1d2a4a','#33447a','#ee9a5c',CR),('#d9704a','#7a3320','#4e2215','#33204f','#5a3576','#f5c14e','#fff3d2'),
('#a9cfae','#1f5f68','#1d555d','#123f4c','#23666f','#d1493f','#fbf6e0'),('#554b48','#2b2320','#28201e','#17141f','#322a44','#e8ae3c','#ead9bf')]
def panel(n,c):
    pn,fr,bd,sk,nb,lg,tb=c;s=Clay(W,H,3.4,False);out=rr(3,3,W-6,H-6,26)
    sl,X,Y=s.win(0,0,W,H);X=X+1.1*noise((X/40,Y/40),1.3,2);Y=Y+1.1*noise((X/40,Y/40),1.3,3)
    d=out(X,Y);h=np.zeros_like(X)+20;C=np.broadcast_to(lin(pn),X.shape+(3,)).astype(np.float32)
    for i,y0 in enumerate((350,500,640)):                                  # ondas de tom, como no Gaia
        e=Y-(y0+14*np.sin(X/120+i*1.7));C=C*(1-.13*sm(-1,1,e))[...,None];h+=1.6*np.exp(-(e/4)**2)*((Y>352)&(X>646))
    def well(box,dp,r,col):
        nonlocal h,C
        q=rr(*box,r)(X,Y);t=1-sm(-5,0,q);h=h-dp*t;m=(q<-.5)[...,None];C=np.where(m,col,C);return q
    neb=sm(.1,.35,noise((X/150,Y/60),1.5,8,6))*.75;neb2=sm(.5,.75,noise((X/150,Y/60),1.5,8,6))
    sky=lin(sk)*(1-neb[...,None])+lin(nb)*neb[...,None];sky=sky*(1+.35*neb2)[...,None]
    qs=[(well(WIN,17,24,sky),8),(well(LIST,9,16,lin(bd)),4.6),(well(LTC,9,16,lin(bd)),4.6)]
    qw=qs[0][0];ins=qw<-6;h+=np.where(ins,2.2*neb+1.6*neb2,0)
    for q,r in qs:                                                          # rolinhos claros
        rad=r*(1+.05*noise((X/9,Y/9),.6,int(r*3)));e=np.abs(q-r*.4);m=e<rad;z=20+np.sqrt(np.clip(rad*rad-e*e,0,None));C=np.where(m[...,None],lin(tb),C);h=np.where(m,np.maximum(z,h),h)
    e=np.abs(d+10);rad=11*(1+.04*noise((X/9,Y/9),.5,77));m=e<rad;h=np.where(m,np.maximum(20+np.sqrt(np.clip(rad*rad-e*e,0,None)),h),h);C=np.where((d>-20)[...,None]&(m|(d>-10))[...,None],lin(fr),C)
    h=np.where(d>-10,np.maximum(h,8),h);s.put(sl,h,C.astype(np.float32),d<0)
    r=np.random.RandomState(4)                                             # estrelas de bolinha
    for i in range(80):
        x,y=r.uniform(48,990),r.uniform(44,308);a=r.choice([1.3,1.7,2.4],p=[.5,.35,.15])
        if y<152 and not(300<x<345 or 715<x<745) or (300<x<740 and y>250):continue
        s.ball(x,y,4,a,'#f6e7c4' if r.rand()<.8 else lg,1,1,1)
    k=s.k;im=Image.new('L',(s.W,s.Hh));dr=ImageDraw.Draw(im);f=ImageFont.truetype('sniglet.ttf',int(82*k));by=int(724*k);dr.text((int(668*k),by),'S',font=f,fill=255,anchor='ls',stroke_width=int(2*k),stroke_fill=255);dr.text((int(786*k),by),'lar',font=f,fill=255,anchor='ls',stroke_width=int(2*k),stroke_fill=255)
    a=gaussian_filter(np.asarray(im,np.float32),1.6*k)>118;dt=distance_transform_edt(a)/k;R=9;t=np.clip(1-dt/R,0,1);z=20+gaussian_filter(R*np.sqrt(1-t*t),.7*k)*1.25;s.put((slice(None),slice(None)),z.astype(np.float32),lin(lg),a)
    s.out(f'panel{n}.webp',ss=2,bump=.2,cell=15,q=86)
if __name__=='__main__':
    for n in(map(int,sys.argv[1:]) if len(sys.argv)>1 else range(4)):panel(n,PAL[n])
