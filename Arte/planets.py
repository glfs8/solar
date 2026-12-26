from clay import *
mixc=lambda C,c,t:C*(1-t[...,None])+lin(c)*t[...,None]
def bands(cols,edges,f=3,seed=1,amp=.05):
    def fn(D):
        y=D[1]+.16*D[0]+amp*noise(D,f,seed);C=np.broadcast_to(lin(cols[0]),y.shape+(3,));q=np.zeros_like(y)
        for k,(a,b) in enumerate(edges):t=sm(a-.012,a+.012,y)*(1-sm(b-.012,b+.012,y));C=mixc(C,cols[1+k%(len(cols)-1)],t);q+=.03*sm(a-.02,a+.03,y)*(1-sm(b-.03,b+.02,y))
        return C.astype(np.float32),q
    return fn
def spots(base,cols,n,seed,rad=(.18,.4),lift=.035,crater=False):
    r=np.random.RandomState(seed);cs=[]
    while len(cs)<n:
        d=r.normal(size=3);d[2]=abs(d[2]);d/=np.linalg.norm(d);a=r.uniform(*rad);m=np.hypot(d[0],d[1])
        if m<.7 or m>.97 or any(np.arccos(np.clip(d@e,-1,1))<a+b+.05 for e,b in cs):
            rad=(rad[0]*.999,rad[1]*.999);continue
        cs.append((d,a))
    def fn(D):
        C=np.broadcast_to(lin(base),D[0].shape+(3,));q=np.zeros_like(D[0]);w=.05*noise(D,5,seed+4)
        for k,(d,a) in enumerate(cs):
            x=np.arccos(np.clip(sum(p*e for p,e in zip(D,d)),-1,1))+w*a*2.2;C=mixc(C,cols[k%len(cols)],1-sm(a-.02,a+.02,x))
            q+=(-.05*(1-sm(a*.4,a,x))+.05*np.exp(-((x-a)/.07)**2)) if crater else lift*(1-sm(a-.05,a+.03,x))
        return C.astype(np.float32),q
    return fn
def caps(D):
    y=D[1]+.06*noise(D,6,5);C=np.broadcast_to(lin('#3fa39a'),y.shape+(3,));q=np.zeros_like(y)
    for t in(sm(.62,.65,y),1-sm(-.74,-.71,y)):C=mixc(C,CR,t);q+=.05*t
    return C.astype(np.float32),q
K=[bands(['#ee9a4c','#f7cf8a','#cf5f35'],[(.64,.8),(-.62,-.46),(-.9,-.76)]),spots('#9a75b8',['#b893d2'],5,3),spots('#86b050',['#e98a93','#f2b632'],7,8,lift=.045),spots('#e0573e',['#c4422d'],7,5,(.12,.26),crater=True),
bands(['#4a93c4','#f3e9cf','#79b8d8'],[(.6,.72),(.8,.9),(-.62,-.5),(-.88,-.74)],4,7,.07),spots('#f5bd3c',['#e8823a'],9,11,(.09,.2),.05),caps,bands(['#ec8f9b','#f9d6c8'],[(.62,.82),(-.76,-.56)],3,4)]
RING={1:'#f5bd3c',7:'#5aa9b5'}
if __name__=='__main__':
    c=200;s=Clay(8*c,4*c,3.6);R=66
    for i in range(8):
        for j,k in enumerate(['smile','o1','o2','sleep']):
            x,y=c*i+96,c*j+94;r=R*(.86 if i in RING else 1);s.ball(x,y,r,r,'#ffffff',wob=.012,seed=i+1,fn=K[i]);face(s,x,y,r,k,.95)
            if i in RING:
                P=[]
                for u in np.linspace(0,2*np.pi,90):px,pz=1.42*r*math.cos(u),1.42*r*math.sin(u);py=pz*.36;P.append((x+px*math.cos(.35)+py*math.sin(.35),y+py*math.cos(.35)-px*math.sin(.35)+2,r+pz*.95))
                P=np.array(P);f=P[:,2]>r*.75;seg=[]
                for p,ok in zip(P,f):
                    if ok:seg.append(p)
                    elif seg:s.tube(seg,5.4,RING[i],.06);seg=[]
                b=[(p[0],p[1],5) for p,ok in zip(P,f) if not ok];b=sorted(b);s.tube(b,5.4,RING[i],.06)
    s.out('planets.webp',bump=.22,cell=13,q=72)
