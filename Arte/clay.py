import numpy as np,math,ctypes
from PIL import Image
from scipy.ndimage import zoom
D=ctypes.CDLL(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'shade.so')) # gcc -O3 -ffast-math -fopenmp -shared -fPIC shade.c -o shade.so -lm
lin=lambda h:np.array([(c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4) for c in (int(h[i:i+2],16)/255 for i in(1,3,5))],np.float32)
CR='#fbf0d4';DK='#1d1410'
def noise(P,f,seed,n=9):
    r=np.random.RandomState(seed);o=0
    for _ in range(n):
        d=r.normal(size=len(P));d/=np.linalg.norm(d);o=o+np.sin(sum(p*q for p,q in zip(P,d))*f*r.uniform(.6,1.7)+r.uniform(0,6.28))
    return o/math.sqrt(n)
def fbm(shape,cell,seed,oct=3,stretch=1.6):
    r=np.random.RandomState(seed);o=np.zeros(shape,np.float32);a=1
    for k in range(oct):
        c=cell/2**k;g=r.normal(size=(int(shape[0]/c)+5,int(shape[1]/c/stretch)+5)).astype(np.float32);z=zoom(g,(c,c*stretch),order=2 if c<6 else 3);o+=a*z[:shape[0],:shape[1]];a*=.5
    return o
sm=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
class Clay:
    """coordenadas em px da tela. k = px de calculo por px da tela"""
    def __init__(s,w,h,k,ground=True):
        s.w,s.h,s.k=w,h,k;s.W,s.Hh=round(w*k),round(h*k);s.H=np.full((s.Hh,s.W),0. if ground else -1e9,np.float32);s.C=np.zeros((s.Hh,s.W,3),np.float32);s.G=np.full((s.Hh,s.W),1 if ground else 0,np.uint8)
    def win(s,x0,y0,x1,y1):
        k=s.k;a,b=max(0,int(x0*k)),min(s.W,int(x1*k)+2);c,d=max(0,int(y0*k)),min(s.Hh,int(y1*k)+2);Y,X=np.mgrid[c:d,a:b].astype(np.float32);return (slice(c,d),slice(a,b)),(X+.5)/k,(Y+.5)/k
    def put(s,sl,z,col,ok):
        """z em px da tela"""
        H=s.H[sl];z=z*s.k;ok=ok&(z>H);H[ok]=z[ok] if np.ndim(z) else z;s.G[sl][ok]=0;c=s.C[sl];c[ok]=col[ok] if np.ndim(col)==3 else col
    def ball(s,cx,cy,cz,r,col,sx=1,sy=1,sz=1,wob=0,seed=1,fn=None):
        R=r*max(sx,sy)*1.12;sl,X,Y=s.win(cx-R,cy-R,cx+R,cy+R);u=(X-cx)/r/sx;v=-(Y-cy)/r/sy;d=np.hypot(u,v);an=np.arctan2(v,u);e=1+wob*noise((np.cos(an),np.sin(an)),2.4,seed) if wob else 1
        d=d/e;w=np.sqrt(np.clip(1-d*d,0,1));C=lin(col);q=0
        if wob:q=wob*noise((u,v,w),3,seed+9)*w
        if fn:C,q2=fn((u/e,v/e,w));q=q+q2*np.minimum(1,w*3)
        s.put(sl,cz+r*sz*(w+q),C,d<1)
    def tube(s,P,r,col,wob=.05,seed=3):
        P=np.asarray(P,float);a=P.min(0)-r*1.4;b=P.max(0)+r*1.4;sl,X,Y=s.win(a[0],a[1],b[0],b[1]);bd=np.full(X.shape,1e9,np.float32);bz=np.zeros(X.shape,np.float32)
        for p,q in zip(P[:-1],P[1:]):
            d=q-p;L=d[0]**2+d[1]**2+1e-9;t=np.clip(((X-p[0])*d[0]+(Y-p[1])*d[1])/L,0,1);e=np.hypot(X-p[0]-t*d[0],Y-p[1]-t*d[1]);m=e<bd;bd[m]=e[m];bz[m]=(p[2]+t*d[2])[m]
        R=r*(1+wob*noise((X/r,Y/r),.5,seed));s.put(sl,bz+np.sqrt(np.clip(R*R-bd*bd,0,None)),lin(col),bd<R)
    def slab(s,box,sdf,h,rad,col,wob=.8,seed=5,base=0,pad=4):
        """placa: sdf<0 dentro, topo a h, canto arredondado rad"""
        x,y,w,hh=box;sl,X,Y=s.win(x-pad,y-pad,x+w+pad,y+hh+pad);d=sdf(X,Y)+wob*noise((X/20,Y/20),1.6,seed);t=np.clip(1+d/rad,0,1);s.put(sl,base+h-rad+rad*np.sqrt(np.clip(1-t*t,0,1))+.35*noise((X/20,Y/20),1.1,seed+2),lin(col) if isinstance(col,str) else col(X,Y),d<0)
    def out(s,path,ss=2,bump=.5,cell=11,seed=4,q=90):
        k=s.k;H=s.H.copy()
        if bump:
            n=fbm(H.shape,cell*k,seed);m=s.G==0;H[m&(H>-1e8)]+=(bump*k*n)[m&(H>-1e8)]
        o=np.zeros((s.Hh,s.W,4),np.float32);f=ctypes.POINTER(ctypes.c_float);C=np.ascontiguousarray(s.C)
        D.shade(H.ctypes.data_as(f),C.ctypes.data_as(f),s.G.ctypes.data_as(ctypes.POINTER(ctypes.c_ubyte)),s.W,s.Hh,ctypes.c_float(k),o.ctypes.data_as(f))
        o[...,:3]*=o[...,3:];a=o[:s.Hh//ss*ss,:s.W//ss*ss].reshape(s.Hh//ss,ss,s.W//ss,ss,4).mean((1,3));A=a[...,3:];c=np.clip(a[...,:3]/np.maximum(A,1e-4),0,1);c=np.where(c<=.0031308,c*12.92,1.055*c**(1/2.4)-.055)
        im=Image.fromarray((np.concatenate([c,np.clip(A,0,1)],-1)*255+.5).astype(np.uint8),'RGBA');im.save(path,quality=q,method=4) if path.endswith('webp') else im.save(path);return im
def rr(x,y,w,h,r):
    def f(X,Y):
        a=np.abs(X-x-w/2)-w/2+r;b=np.abs(Y-y-h/2)-h/2+r;return np.hypot(np.maximum(a,0),np.maximum(b,0))+np.minimum(np.maximum(a,b),0)-r
    return f
def face(s,cx,cy,R,kind,k=1.):
    """pousa na esfera de raio R com centro em z=R"""
    q=R/62*k;z=lambda x,y:R+math.sqrt(max(R*R-x*x-y*y,1));P=lambda x,y,dz=0:(cx+x*q,cy-y*q,z(x*q,y*q)+dz*q)
    B=lambda p,r,c,a,b,h:s.ball(p[0],p[1],p[2],r*q,c,a,b,h)
    for g in(-1,1):
        x=g*15
        if kind=='sleep':s.tube([P(x-10+20*t,8-6*math.sin(math.pi*t),.4) for t in np.linspace(0,1,12)],2.2*q,DK)
        else:
            B(P(x,10,-1),13,'#fffaf0',.86,1.12,.5);B(P(x+2.6,8.5,4),7.2,DK,.85,1.1,.4);B(P(x+4.8,11.8,6.6),2.4,'#ffffff',1,1,.6)
            s.tube([P(x-9+18*t,27.5+4*math.sin(math.pi*t)-g*(t-.5)*3,.5) for t in np.linspace(0,1,10)],2.3*q,DK)
    if kind in('smile','sleep'):w=13 if kind=='smile' else 8;s.tube([P(-w+2*w*t,-13-6*math.sin(math.pi*t),.5) for t in np.linspace(0,1,14)],2.2*q,DK)
    else:a=7 if kind=='o1' else 12;B(P(0,-18,-.5),a,DK,1.2,1,.35);B(P(1,-18-a*.4,a*.28),a*.62,'#e8707a',1.1,.62,.6)
