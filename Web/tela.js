/* tela do plugin. Quem decide e o motor em C++: aqui so se mostra e se pede. */
{
const J=window.__JUCE__&&window.__JUCE__.backend,still=matchMedia('(prefers-reduced-motion:reduce)').matches;
let S=null,V={},hist=[],naming=0,editing=null,cfg=false,lib=false,all=false,find='',page=0,note='',noteT=0;
const send=(...c)=>{if(J)J.emitEvent('cmd',pack(c));else fetch('/cmd',{method:'POST',headers:{'X-Pin':new URLSearchParams(location.search).get('pin')||''},body:pack(c)})};
const show=()=>S.shows[S.sh],songs=()=>show().o.filter(i=>S.songs[i]),off=i=>show().off.includes(i),goes=i=>show().go.includes(i),active=()=>songs().filter(i=>!off(i));
const tcs=()=>Object.fromEntries(Object.values(S.songs).map(g=>[g.id,g.tc]));
const mark=()=>{hist.push(JSON.stringify({shows:S.shows,sh:S.sh,tcs:tcs()}));if(hist.length>60)hist.shift()};
const push=()=>{send('doc',{shows:S.shows,sh:S.sh,tcs:tcs()});list()};
const undo=()=>{const h=hist.pop();if(!h)return;const d=JSON.parse(h);S.shows=d.shows;S.sh=d.sh;for(const i in d.tcs)if(S.songs[i])S.songs[i].tc=d.tcs[i];push()};
const flip=(a,i)=>{const k=a.indexOf(i);k<0?a.push(i):a.splice(k,1)};
const tell=t=>{note=t;noteT=performance.now()+2500};
const secs=t=>{const[h,m,s]=t.split(':').map(Number);return h*3600+m*60+s};
const clash=id=>!off(id)&&songs().some(j=>{const a=secs(S.songs[id].tc),b=secs(S.songs[j].tc);return j!==id&&!off(j)&&b<a+S.songs[id].dur&&b+S.songs[j].dur>a});
for(const n of['play','next','prev','loop'])$(n).onclick=()=>send('press',n);
$('fps').onclick=()=>{if(S.src==='track')return;const k=['24','25','29.97df','29.97','30'];send('fps',k[(k.indexOf(S.fps)+1)%5])};$('lm').onclick=()=>S.src!=='track'&&send('mode',S.mode==='run'?'follow':'run');$('hear').onclick=()=>send('ltc',!S.ltc);$('moon').onclick=()=>{cfg=!cfg;lib=false;send('learn','');list()};
/* teclado, quando a janela do plugin esta na frente */
addEventListener('keydown',e=>{if(e.target.tagName==='INPUT'||!S)return;const k=e.key;if((e.ctrlKey||e.metaKey)&&k.toLowerCase()==='z'){e.preventDefault();undo();return}if(e.ctrlKey||e.metaKey||e.altKey)return;
 const a={' ':'play',ArrowRight:'next',ArrowLeft:'prev',l:'loop',L:'loop'}[k];if(a){e.preventDefault();if(!e.repeat)send('press',a)}else if(/^[1-8]$/.test(k)&&!e.repeat){const b=$('pa').children[k-1];if(b)b.click()}});
addEventListener('keyup',e=>{if(e.key===' '&&e.target.tagName==='BUTTON')e.preventDefault()});
/* ---- lista ---- */
function list(){if(!S)return;$('cfg').hidden=!cfg&&!lib;$('ls').hidden=cfg||lib;head();if(cfg){config();return}if(lib){library();return}const u=$('ls'),y=u.scrollTop,o=songs();
 if(!o.length){const l=el('li','how');l.innerHTML=S.lib.length?'this show is empty.<br>open the locators and choose what goes in, in the order you want.':V.link?'no locators in this project yet. in ableton, name them like this:<br><b>Song name / 3:42 / Dm</b><br>no slash is a part of that song, <b>! text</b> is a warning on screen, and <b>end</b> marks where the song finishes.':'waiting for ableton.<br>1. settings, link tempo midi, control surface: pick <b>Lunar</b><br>2. name the song locators <b>Song name / 3:42 / Dm</b>';if(S.lib.length){const b=key('choose songs',()=>{lib=true;list()},'on');b.style.cssText='display:block;height:38px;padding:0 22px;margin-top:18px';l.append(b)}u.replaceChildren(l);skin();return}
 u.replaceChildren(...o.map(id=>{const g=S.songs[id],x=off(id),l=el('li',(id===V.cur?'cur ':'')+(id===V.marked?'mark ':'')+(x?'off':''));l.dataset.id=id;
  const p=el('button','pn');pn(p,g.pl,x?3:0,30);p.title=x?'put back':'skip in this show';p.setAttribute('aria-label',p.title+': '+g.n);p.onclick=()=>{if(id===V.cur&&V.on)return;mark();flip(show().off,id);push()};
  const n=el('button','nm',g.n);n.title=V.on?'mark as next':'go to this song';n.onclick=()=>{if(!moved&&!off(id))send('press','go:'+id)};
  const e=el('button','e'+(goes(id)?'':' no'),'go');e.setAttribute('aria-label',g.n+(goes(id)?': goes straight on':': waits for play'));e.onclick=()=>{mark();flip(show().go,id);push()};
  let t;if(editing===id){t=el('input','tc');t.value=g.tc;t.setAttribute('aria-label','timecode start');const end=ok=>{if(editing!==id)return;editing=null;const m=/^(\d{1,2})(?:[:;.](\d{1,2}))?(?:[:;.](\d{1,2}))?(?:[:;.](\d{1,2}))?$/.exec(t.value.trim());if(ok&&m){const v=[m[1],m[2]||0,m[3]||0,m[4]||0].map(Number);if(v[0]<24&&v[1]<60&&v[2]<60&&v[3]<24){mark();g.tc=v.map(q=>String(q).padStart(2,'0')).join(':');push();return}}if(ok)tell('that timecode does not exist');list()};t.onblur=()=>end(true);t.onkeydown=v=>{v.stopPropagation();if(v.key==='Enter')end(true);if(v.key==='Escape')end(false)};setTimeout(()=>{t.focus();t.select()})}
  else if(S.src==='track')t=el('span','tc trk','from track');
  else{t=el('button','tc'+(clash(id)?' bad':''),g.tc);t.title=clash(id)?'overlaps another song':'edit start';t.onclick=()=>{editing=id;list()}}
  l.append(el('i','g'),p,n,el('span','',g.key),el('span','',mmss(g.dur)),e,t);return l}));u.scrollTop=y;skin()}
const key=(t,f,c='',l)=>{const b=el('button','key sm '+c,t);b.onclick=f;if(l)b.setAttribute('aria-label',l);return b};
function head(){const h=$('hd');
 if(lib){const i=el('input');i.placeholder='search locators';i.value=find;i.setAttribute('aria-label','search locators');i.oninput=()=>{find=i.value;library()};i.onkeydown=e=>e.stopPropagation();h.replaceChildren(i,key(all?'all':'songs',()=>{all=!all;list()},'','which locators to show'),key('add all',()=>{mark();for(const l of S.lib)if(l.k==='song'&&!show().o.includes(l.id))show().o.push(l.id);push()},'','add every song'),key('done',()=>{lib=false;find='';list()},'on'));skin();return}
 if(cfg){h.replaceChildren(el('b','','settings'),key('close',()=>{cfg=false;send('learn','');list()}));skin();return}
 if(S.prop.length){h.replaceChildren(el('b','','new order from remote'),key('accept',()=>{mark();send('accept')},'on'),key('ignore',()=>send('ignore')));skin();return}
 const go=d=>{mark();S.sh=(S.sh+d+S.shows.length)%S.shows.length;push()};let n;
 if(naming){n=el('input');n.maxLength=22;n.value=show().n;n.setAttribute('aria-label','show name');const end=()=>{if(!naming)return;naming=0;if(n.value.trim())show().n=n.value.trim();push()};n.onblur=end;n.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')end()};setTimeout(()=>{n.focus();n.select()})}
 else{const o=active();n=el('b','',`${show().n}, ${o.length} ${o.length===1?'song':'songs'}, ${mmss(o.reduce((a,i)=>a+S.songs[i].dur,0))}`);n.title='double click to rename';if(S.shows.length>1)n.style.fontSize='16px';n.ondblclick=()=>{naming=1;head()}}
 const more=S.shows.length>1;h.replaceChildren(...(more?[key('‹',()=>go(-1),'','previous show')]:[]),n,...(more?[key('›',()=>go(1),'','next show')]:[]),key('locators',()=>{lib=true;list()}),key('new',()=>{mark();const c=JSON.parse(JSON.stringify(show()));c.n='show '+(S.shows.length+1);S.shows.push(c);S.sh=S.shows.length-1;naming=1;push()}),...(more?[key(sure?'sure?':'del',()=>{if(!sure){sure=1;head();setTimeout(()=>{sure=0;head()},2000);return}sure=0;mark();S.shows.splice(S.sh,1);S.sh=Math.max(0,S.sh-1);push()},sure?'on':'','delete show')]:[]),key('undo',undo));skin()}
let sure=0;
/* arrastar */
let dg=null,moved=false;$('ls').addEventListener('pointerdown',e=>{const l=e.target.closest('li');moved=false;if(!l||!l.dataset.id||e.button||e.target.closest('input,.e,.tc,.pn'))return;dg={id:l.dataset.id,y:e.clientY,p:e.pointerId}});
addEventListener('pointermove',e=>{if(!dg||e.pointerId!==dg.p)return;if(!moved){if(Math.abs(e.clientY-dg.y)<6)return;moved=true;mark()}e.preventDefault();const u=$('ls'),r=u.getBoundingClientRect(),h=39*r.height/314;if(e.clientY<r.top+20)u.scrollTop-=10;if(e.clientY>r.bottom-20)u.scrollTop+=10;
 const o=songs(),a=o.indexOf(dg.id),b=Math.max(0,Math.min(o.length-1,Math.floor((e.clientY-r.top)/h+u.scrollTop/39)));if(a!==b){o.splice(a,1);o.splice(b,0,dg.id);show().o=[...o,...show().o.filter(i=>!S.songs[i])];list()}const c=u.children[songs().indexOf(dg.id)];if(c)c.classList.add('drag')});
const drop=()=>{if(!dg)return;dg=null;if(moved){push();setTimeout(()=>moved=false)}};addEventListener('pointerup',drop);addEventListener('pointercancel',drop);
/* ---- todos os locators do projeto ---- */
const KN={part:'part',note:'warning',end:'end',other:'other'};
function library(){const c=$('cfg'),y=c.scrollTop,f=find.trim().toLowerCase(),o=show().o,L=S.lib.filter(l=>(all||f||l.k==='song')&&(!f||l.n.toLowerCase().includes(f)));
 const rows=L.map(l=>{const at=o.filter(i=>S.songs[i]||i===l.id).indexOf(l.id),can=l.k!=='note'&&l.k!=='end',b=el('button','lb'+(at>=0?' in':'')+(l.k==='song'?'':' sub'));b.disabled=!can;b.setAttribute('aria-pressed',at>=0);b.append(el('span','ck',at>=0?String(at+1):can?'+':''),el('span','ln',l.n||'no name'),el('span','lk',l.k==='song'?l.key:KN[l.k]),el('span','ld',l.k==='song'?mmss(l.dur):''),el('span','lp','bar '+l.bar));
  b.onclick=()=>{if(l.id===V.cur&&V.on&&at>=0)return tell('that one is playing');mark();if(at>=0)o.splice(o.indexOf(l.id),1);else o.push(l.id);push()};return b});
 if(!rows.length){const e=el('p','ln',f?'nothing with that name':S.lib.length?'no locator has a duration in its name. switch to all and pick any of them.':'no locators in this project yet');e.style.padding='10px 14px';rows.push(e)}
 c.replaceChildren(...rows);c.scrollTop=y}
/* ---- quadro do sol ---- */
const PAL=[['serra fria','#5f8da3','#ee9a5c'],['barro','#d9704a','#f5c14e'],['menta','#a9cfae','#d1493f'],['carvão','#554b48','#e8ae3c'],['espaço','#101015','#f4ecd6']],KD=['note','cc','program'];
function config(){const c=$('cfg'),y=c.scrollTop,row=(n,...x)=>{const s=el('section');s.append(el('span','',n),...x);return s},R=S.remote||{};
 const pal=PAL.map((p,i)=>{const b=el('button','sw');b.style.background=`linear-gradient(120deg,${p[1]} 58%,${p[2]} 59%)`;b.title=p[0];b.setAttribute('aria-label',p[0]);b.setAttribute('aria-pressed',i===S.pal);b.onclick=()=>send('pal',i);return b});
 const info=el('span');if(R.on){info.append(el('em','',R.url||'starting'),`  pin `,el('em','',R.pin),el('br'),el('small','',R.n===1?'1 screen connected':`${R.n} screens connected`))}else info.append(el('small','','ipad and phone, on the same wifi'));
 const pd=el('div','pd');for(const a of['play','stop','next','prev']){const v=S.pedal[a],d=el('div'),q=v&&v.split(':'),l=S.learn===a;d.append(el('span','',(a==='play'?'play / stop':a)+(v&&!l?`, ${KD[q[0]]} ${q[2]}`:'')),key(l?'press it':v?'clear':'learn',()=>send(v&&!l?'unlearn':'learn',a),l?'on':'',`${a}: ${v?'clear':'learn'} pedal`));pd.append(d)}
 const live=el('small','',V.link?'connected':V.port?'not connected. settings, link tempo midi, control surface: Lunar':'another Lunar is open. keep only one');
 c.replaceChildren(row('colour',...pal),row('remote',key(R.on?'on':'off',()=>send('remote',!R.on),R.on?'on':'','remote'),info),row('ltc',key('from track',()=>send('src','track'),S.src==='track'?'on':''),key('generated',()=>send('src','gen'),S.src==='track'?'':'on'),el('small','',S.src==='track'?'pick the ltc track in the sidechain':'lunar makes it, one hour per song')),row('pedal',pd),row('ableton',live),...(S.bad.length?[row('locators',el('small','','not understood: '+S.bad.slice(0,6).join(', ')))]:[]));c.scrollTop=y;skin()}
/* ---- janela ---- */
const X0=212,X1=838,PY=u=>252-104*u*(1-u),N=35;$('path').innerHTML=Array.from({length:N+24},()=>'<b></b>').join('');const beads=[...$('path').children],SPR=[0,1,2,3].map(i=>`url(p_b${i}.webp)`);
for(const i of['ship0','ship1','moon0','moon1','moon2','play1']){const m=new Image();m.src=`p_${i}.webp`;(window._pre=window._pre||[]).push(m)}
let lastMark='',lastCur,lastP='',tick=0,lastLink;
function paint(g){
 const tr=S.src==='track',ff=tr?V.infps||'':S.fps;$('fps').disabled=$('lm').disabled=tr;set($('fps'),ff?ff+(ff.length<3?' fps':''):'fps');set($('lm'),tr?'ltc from track':S.mode==='run'?'loop: ltc runs':'loop: ltc repeats');set($('hear'),S.ltc?'ltc on':'ltc off');$('hear').classList.toggle('on',S.ltc);$('hear').setAttribute('aria-pressed',S.ltc);
 const lp=V.loop>=0;$('loop').classList.toggle('on',lp);$('loop').setAttribute('aria-pressed',lp);$('play').setAttribute('aria-pressed',!!V.on);
 if(!g){if(lastP!=='-'){lastP='-';$('pa').replaceChildren()}skin();return}
 const n=g.parts.length,per=n>8?7:8;if(lastP.split('|')[0]!==V.cur+V.part)page=Math.floor(V.part/per);const k=[V.cur+V.part,V.cue,n,page,g.parts.map(p=>p.n)].join('|');
 if(k!==lastP){lastP=k;const f=page*per,b=g.parts.slice(f,f+per).map((p,j)=>{const i=f+j,b=el('button','key sm'+(i===V.part?' on':''),p.n);b.title=p.n;if(p.n.length>8)b.style.fontSize=Math.max(11,17*8/p.n.length)+'px';if(V.cue===i)b.style.animation='bl .4s infinite';b.onclick=()=>send('part',i);return b});if(n>8)b.push(key('...',()=>{page=(page+1)%Math.ceil(n/per);paint(g)},'','more parts'));$('pa').replaceChildren(...b)}skin()}
function frame(now){requestAnimationFrame(frame);if(!S)return;const g=S.songs[V.cur];
 if(lastMark!==V.marked){lastMark=V.marked;if(!dg&&!editing&&!naming&&!lib)list()}
 if(lastCur!==V.cur||lastLink!==V.link+''+V.port){lastCur=V.cur;lastLink=V.link+''+V.port;if(!dg&&!editing&&!naming)list();const c=document.querySelector('#ls .cur');if(c){const u=$('ls');if(c.offsetTop<u.scrollTop||c.offsetTop+39>u.scrollTop+314)u.scrollTop=c.offsetTop-78}}
 const T=Math.floor(now/1000*12),w=still?0:(T>>2)%2,ni=V.next,nx=S.songs[ni],left=V.left||0,near=V.on&&left<10;
 if(note&&now>noteT)note='';{const q=V.note;set($('say'),note||(q?(q.s>0?`in ${Math.ceil(q.s)}: `:'')+q.n:''))}
 {const q=V.wrong,w=$('warn');w.hidden=!q;if(q)set(w,`wrong song in ${Math.max(0,Math.ceil(q.s))}: ${q.n}`);for(const i of['path','ship','pt'])$(i).style.opacity=q?0:''}set($('off'),!V.port?'another Lunar is open':!V.link&&g?'ableton script not connected':'');
 if(tick!==T){tick=T;paint(g)}
 if(!g){fitT($('nm'),'no songs',42,290);for(const i of['me','st','pt','tl'])set($(i),'');digits($('tm'),'0:00');digits($('tc'),'00:00:00:00');$('tc').classList.add('off');$('nx').replaceChildren();$('nx')._k=0;$('p0').style.width=$('p1').style.width=0;$('path').style.visibility='hidden';$('ship').style.left='520px';$('ship').style.top='235px';$('ship').style.backgroundImage='url(p_ship0.webp)';$('moon').style.backgroundImage='url(p_moon2.webp)';return}
 $('path').style.visibility='';fitT($('nm'),g.n,42,290);set($('me'),[g.key,mmss(g.dur)].filter(Boolean).join(', '));digits($('tm'),mmss(left));$('tm').classList.toggle('end',near);
 set($('st'),V.loop>=0?`loop, lap ${V.laps+1}`:V.leaving>=0&&V.laps?'leaving the loop':V.on&&!V.in?'not in this show':V.on&&left<=0?'past the end':V.on?'left in this song':V.beat>.1?'cued':'ready');
 const nk=ni+V.marked+goes(V.cur)+(nx?nx.n+nx.key+nx.dur:'');if($('nx')._k!==nk){$('nx')._k=nk;const b=el('b','',nx?nx.n:'end of show');$('nx').replaceChildren(nx?(goes(V.cur)?'next, no gap':V.marked?'marked, press play':'next, press play'):'',b,nx?[nx.key,mmss(nx.dur)].filter(Boolean).join(', '):'');if(b.offsetWidth>280)b.style.fontSize=30*280/b.offsetWidth+'px'}
 const u=Math.max(0,Math.min(1,V.beat/V.len||0)),x=X0+34+(X1-X0-68)*u,y=PY(u);
 if(frame.t!==T){frame.t=T;const sing=V.on?[0,1,2,1][Math.floor(V.beat*2)&3]:3,p0=$('p0'),p1=$('p1');p0.style.cssText=`left:44px;top:${158+(V.on?w*2:0)}px;width:184px;height:146px;transform:rotate(${w?1.2:-1.2}deg)`;pn(p0,g.pl,sing,136);
  if(nx){p1.style.cssText=`left:856px;top:${182+w}px;width:130px;height:104px;transform:rotate(${w?-1:1}deg)`;pn(p1,nx.pl,near?0:3,96)}else p1.style.width=0;
  $('ship').style.backgroundImage=`url(p_ship${V.on?T%2:0}.webp)`;$('moon').style.backgroundImage=`url(p_moon${!V.on?2:[0,0,1,0][Math.floor(V.beat)&3]}.webp)`;$('moon').style.transform=`rotate(${still||!V.on?0:w?5:-5}deg)`;
  beads.forEach((b,i)=>{const big=i>=N,p=big?g.parts[i-N]:null,k=big?(p?p.b/V.len:-1):i/(N-1),d=k<u;if(!(k>=0&&k<=1)||(!big&&g.parts.some(q=>Math.abs(q.b/V.len-k)<.017))){b.style.display='none';return}b.style.display='';b.style.left=X0+34+(X1-X0-68)*k+'px';b.style.top=PY(k)+'px';b.style.backgroundImage=SPR[(big?2:0)+ +d]});
  set($('pt'),V.cue>=0?'to '+g.parts[V.cue].n:g.parts[V.part].n)}
 $('ship').style.left=x+'px';$('ship').style.top=y+3+(V.on&&!still?Math.sin(now/260)*2:0)+'px';$('pt').style.left=Math.max(260,Math.min(790,x))+'px';$('pt').style.top=y+37+'px';
 digits($('tc'),V.tc||'00:00:00:00');$('tc').classList.toggle('off',!V.on||!S.ltc);$('tc').classList.toggle('miss',S.src==='track'&&!!V.on&&!V.sig);set($('tl'),!S.ltc?'ltc off':S.src==='track'?(V.sig?'reading ltc from the track':V.on?'no ltc coming in':'ltc stopped'):V.on?(V.extra?'ltc running past the loop':'sending ltc'):'ltc stopped')}
const fit=()=>{$('pl').style.transform=`scale(${Math.min(innerWidth/1040,innerHeight/760)})`};addEventListener('resize',fit);fit();
const onDoc=d=>{const p=S&&S.pal;S=unpack(d);S.remote=S.remote||{};S.pedal=S.pedal||{};if(p!==S.pal){$('pl').style.backgroundImage=`url(panel${S.pal}.webp)`;document.body.style.background=S.pal===4?'#000':''}lastP='';S.lib=S.lib||[];if(!dg&&!editing&&!naming)(lib&&document.activeElement&&document.activeElement.closest('#hd'))?library():list()},onSt=v=>V=v;
const J2=x=>typeof x==='string'?JSON.parse(x):x;
if(J){J.addEventListener('doc',d=>onDoc(J2(d)));J.addEventListener('st',d=>onSt(J2(d)));send('hello')}else{const q=new EventSource('/events');q.addEventListener('doc',e=>onDoc({...JSON.parse(e.data),lib:S?S.lib:[]}));q.addEventListener('st',e=>onSt(JSON.parse(e.data)))}
window._doc=onDoc;document.addEventListener('contextmenu',e=>e.preventDefault());requestAnimationFrame(frame);document.fonts.ready.then(()=>{$('nm')._t=$('nx')._k=0});
}
