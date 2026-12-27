from clay import *
from PIL import ImageDraw,ImageFont
from scipy.ndimage import distance_transform_edt,gaussian_filter
import sys
W,H=1040,760
WIN=(26,26,988,300);LIST=(26,356,604,378);LTC=(656,356,358,92)
#      painel     moldura   fundo     ceu       nuvem     logo      rolinho
PAL=[('#5f8da3','#2c475a','#2a4254','#1d2a4a','#33447a','#ee9a5c',CR),('#d9704a','#7a3320','#4e2215','#33204f','#5a3576','#f5c14e','#fff3d2'),
('#a9cfae','#1f5f68','#1d555d','#123f4c','#23666f','#d1493f','#fbf6e0'),('#554b48','#2b2320','#28201e','#17141f','#322a44','#e8ae3c','#ead9bf'),('#17171c','#08080b','#0d0d12','#050509','#1d1934','#f4ecd6','#a9a6bd')]
PRETA=4
def estrela(s,x,y,r,col,z=20,rot=0.):
    def f(X,Y):
        u,v=X-x,Y-y;d=np.hypot(u,v);a=np.arctan2(v,u)+rot;t=np.abs(((a+np.pi/2)/(2*np.pi/5)+.5)%1-.5)*2;return d-r*1.12*(.52/(.52*(1-t)+t))
    s.slab((x-r,y-r,2*r,2*r),f,max(2.2,r*.42),max(1.6,r*.42),col,.08,int(x),base=z,pad=2)
def panel(n,c):
    pn,fr,bd,sk,nb,lg,tb=c;s=Clay(W,H,3.4,False);out=rr(3,3,W-6,H-6,26)
    sl,X,Y=s.win(0,0,W,H);X=X+1.1*noise((X/40,Y/40),1.3,2);Y=Y+1.1*noise((X/40,Y/40),1.3,3)
    d=out(X,Y);h=np.zeros_like(X)+20;C=np.broadcast_to(lin(pn),X.shape+(3,)).astype(np.float32)
    for i,y0 in enumerate((350,500,640)):                                  # ondas de tom, como no Gaia
        e=Y-(y0+14*np.sin(X/120+i*1.7));C=C*(1-.13*sm(-1,1,e))[...,None];h+=1.6*np.exp(-(e/4)**2)*((Y>352)&(X>646)&(n!=PRETA))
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
    if n==PRETA:                                                           # ceu cheio, e estrelas em relevo no painel
        r=np.random.RandomState(12);cols=['#fff6dc','#fff6dc','#ffd98a','#b9c8ff','#ffb9a0'];feitas=[]
        def livre(x,y,d):
            if any(np.hypot(x-a,y-b)<d+e for a,b,e in feitas):return False
            feitas.append((x,y,d));return True
        for i in range(420):
            x,y=r.uniform(44,996),r.uniform(42,310)
            if y<186 and not(302<x<342 or 706<x<742) or (250<x<800 and y>258):continue
            u=np.clip((x-246)/558,0,1)
            if 212<x<838 and abs(y-(252-104*u*(1-u)))<17 or not livre(x,y,5):continue # deixa a trilha da nave limpa
            q=r.rand()
            if q<.12:estrela(s,x,y,r.uniform(4.5,7),cols[r.randint(5)],4,r.uniform(-.2,.2))
            else:s.ball(x,y,4.4,r.choice([.9,1.3,1.8,2.4],p=[.4,.32,.2,.08]),cols[r.randint(5)])
        feitas=[]
        for i in range(700):
            x,y=r.uniform(20,1020),r.uniform(16,744);dentro=any(a-9<x<a+w+9 and b-9<y<b+h+9 for a,b,w,h in(WIN,LIST,LTC))
            if dentro or (656<x<894 and y>648) or not livre(x,y,7):continue
            q=r.rand();borda=not(22<x<1018 and 18<y<742)
            if q<.3 and not borda and x>650:estrela(s,x,y,r.uniform(4.5,9),cols[r.randint(5)],20,r.uniform(-.3,.3))
            else:s.ball(x,y,20.3 if not borda else 26,r.choice([1,1.5,2.1],p=[.45,.35,.2]),cols[r.randint(5)])
    k=s.k;im=Image.new('L',(s.W,s.Hh));dr=ImageDraw.Draw(im);f=ImageFont.truetype('sniglet.ttf',int(82*k));by=int(724*k);dr.text((int(666*k),by),'Lun',font=f,fill=255,anchor='ls',stroke_width=int(2*k),stroke_fill=255);dr.text((int(851*k),by),'r',font=f,fill=255,anchor='ls',stroke_width=int(2*k),stroke_fill=255)
    a=gaussian_filter(np.asarray(im,np.float32),1.6*k)>118;dt=distance_transform_edt(a)/k;R=9;t=np.clip(1-dt/R,0,1);z=20+gaussian_filter(R*np.sqrt(1-t*t),.7*k)*1.25;s.put((slice(None),slice(None)),z.astype(np.float32),lin(lg),a)
    s.out(f'panel{n}.webp',ss=2,bump=.07 if n==PRETA else .2,cell=15,q=86)
if __name__=='__main__':
    for n in(map(int,sys.argv[1:]) if len(sys.argv)>1 else range(len(PAL))):panel(n,PAL[n])
