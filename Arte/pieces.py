from clay import *
import json
s=Clay(860,330,4);M={}
def add(n,x,y,w,h):M[n]=[x,y,w,h]
for i in(0,1):                                                            # nave, aponta pra direita
    ox=20+i*190;x,y=ox+82,60;add(f'ship{i}',ox,8,170,112)
    for r,c,l in((13,'#e8502f',34+10*i),(9,'#f5a52e',25+8*i),(5,'#fbe7a0',15+5*i)):s.tube([(x-40-l*t,y+(4*i-2)*math.sin(t*5)*t,20-6*t+(13-r)*1.2) for t in np.linspace(0,1,10)][:7],r,c,.1,i+2)
    for g in(-1,1):s.tube([(x-26+4*t-22*t*t,y+g*(14+26*t),16-4*t) for t in np.linspace(0,1,10)],9,'#d8432a',.04,i+3)
    s.tube([(x-44,y-9,24),(x-44,y+9,24)],8,'#3c5060',.04)
    prof=lambda t:27*math.sin(math.pi*(.17+.83*t))**.75
    sl,X,Y=s.win(x-50,y-34,x+66,y+34);t=np.clip((X-(x-44))/106,0,1);rr_=27*np.sin(np.pi*(.2+.8*t))**.8;v=(Y-y)/np.maximum(rr_,.1);ok=(np.abs(v)<1)&(X>x-44)&(X<x+62);C=np.where((t>.7)[...,None],lin('#d8432a'),np.where((np.abs(t-.12)<.05)[...,None],lin('#f2b632'),lin(CR))).astype(np.float32);s.put(sl,22+rr_*np.sqrt(np.clip(1-v*v,0,1))+1.2*(np.abs(t-.12)<.05),C,ok)
    s.ball(x+6,y,46,13,'#3c5060',1,1,.45);s.ball(x+6,y,49,9.5,'#6fc0d8',1,1,.5);s.ball(x+2.5,y-3.5,53,2.6,'#ffffff',1.3,.8,.5)
for i,(r,c) in enumerate(((4.6,'#8fa0b8'),(4.6,'#f5bd3c'),(8,'#c9d2dc'),(8,'#f08a3c'))):x=430+i*40;s.ball(x,40,r*.8,r,c,wob=.03,seed=i);add(f'b{i}',x-18,22,36,36)
for i,k in enumerate(('smile','o2','sleep')):                              # sol do logo
    x,y=640+i*80,50;add(f'sun{i}',x-40,10,80,80)
    for q in range(11):a=2*np.pi*q/11+.1*i;s.tube([(x+25*math.cos(a),y+25*math.sin(a),6),(x+30.5*math.cos(a),y+30.5*math.sin(a),6)],3.3,'#f5b32e',.05,q)
    s.ball(x,y,14,20.5,'#f5b32e',wob=.015);R=21;q=R/40
    for g in(-1,1):
        if k=='sleep':s.tube([(x+g*8-5+10*t,y-1+3*math.sin(math.pi*t),34) for t in np.linspace(0,1,8)],1.3,DK)
        else:s.ball(x+g*7,y-4,31,5.4,'#fffaf0',.86,1.1,.6);s.ball(x+g*7+1,y-3.4,34,3.1,DK,.85,1.1,.4);s.ball(x+g*7+2,y-5,35.2,1.1,'#ffffff')
    if k=='o2':s.ball(x,y+8,32,4.8,DK,1.2,1,.4);s.ball(x,y+10,33.3,2.8,'#e8707a',1.1,.6,.4)
    else:s.tube([(x-6+12*t,y+6+3.4*math.sin(math.pi*t),34) for t in np.linspace(0,1,8)],1.3,DK)
for i,(n,c) in enumerate((('cream',CR),('red','#e8502f'),('deep','#3c5060'),('yellow','#f7cf7a'))):x=20+i*170;s.slab((x,140,120,64),rr(x,140,120,64,17),9,7,c,.7,i+5);add('key_'+n,x-16,124,152,96)
for i,(z,r) in enumerate(((20,45),(9,43))):x=80+i*130;s.slab((x-46,226,92,92),lambda X,Y:np.hypot(X-x,Y-272)-r,z,min(z,14),'#e8502f',.8,9);add(f'play{i}',x-60,212,120,118)
im=s.out('pieces.png',bump=.2,cell=13)
for n,(x,y,w,h) in M.items():im.crop((x*2,y*2,(x+w)*2,(y+h)*2)).save(f'p_{n}.webp',quality=88,method=5)
json.dump(M,open('pieces.json','w'))
