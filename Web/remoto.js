/* celular e iPad: ver e livre, comandar pede o pin */
{
let hush=0,S=null,V={},pin='',ok=false,order=null,last='',beat=0,seen=0;try{pin=localStorage.getItem('pin')||''}catch(e){}
const post=async(...c)=>{try{return(await fetch('/cmd',{method:'POST',headers:{'X-Pin':pin},body:pack(c)})).ok}catch(e){return false}};
const send=(...c)=>{post(...c).then(r=>{if(!r&&ok&&performance.now()-seen<2000){ok=false;draw()}})};
for(const n of['play','next','prev','loop'])$(n).onclick=()=>send('press',n);
$('who').onclick=async()=>{if(ok){ok=false;pin='';order=null;try{localStorage.removeItem('pin')}catch(e){}draw();return}$('login').hidden=!$('login').hidden;if(!$('login').hidden)$('pin').focus()};
$('login').onsubmit=async e=>{e.preventDefault();pin=$('pin').value.trim();ok=await post('hello');set($('msg'),ok?'':'wrong pin');hush=ok?0:performance.now()+3000;if(ok){$('login').hidden=true;try{localStorage.setItem('pin',pin)}catch(x){}}$('pin').value='';draw()};
$('send').onclick=()=>{send('prop',order);order=null;draw();set($('msg'),'order sent, waiting for the laptop');hush=performance.now()+3000};$('drop').onclick=()=>{order=null;draw()};
const act=()=>{const w=S.shows[S.sh];return w.o.filter(i=>S.songs[i]&&!w.off.includes(i))};
function draw(){if(!S)return;const o=order||act();$('keys').hidden=!ok;$('send').hidden=$('drop').hidden=!order;set($('who'),ok?'just watch':'control');
 $('rl').className=ok?'':'see';$('rl').replaceChildren(...o.filter(i=>S.songs[i]).map((id,i)=>{const g=S.songs[id],l=el('li',id===V.cur?'cur':id===V.marked?'mark':''),p=el('i','pn');pn(p,g.pl,0,30);const n=el(ok?'button':'span','n',g.n);if(ok)n.onclick=()=>send('press','go:'+id);l.append(p,n,el('span','t',mmss(g.dur)));
  if(ok)for(const[t,d,w]of[['▲',-1,'up'],['▼',1,'down']]){const b=el('button','u',t);b.setAttribute('aria-label',`${g.n} ${w}`);b.disabled=!o[i+d];b.onclick=()=>{const q=[...o];q.splice(i,1);q.splice(i+d,0,id);order=q;draw()};l.append(b)}return l}));requestAnimationFrame(skin)}
function paint(){requestAnimationFrame(paint);const lost=performance.now()-seen>2500;if(lost){set($('msg'),'lost the laptop, trying again');return}if(!S)return;const g=S.songs[V.cur];if(last!==V.cur+'|'+V.marked){last=V.cur+'|'+V.marked;draw();const c=document.querySelector('ol .cur');if(c)c.scrollIntoView({block:'nearest'})}
 if(performance.now()>hush)set($('msg'),V.wrong?`wrong song in ${Math.max(0,Math.ceil(V.wrong.s))}: ${V.wrong.n}`:V.link?(V.note?V.note.n:''):'ableton is not connected');if(!g){set($('rn'),'no songs');return}
 const nx=S.songs[V.next],near=V.on&&V.left<10;set($('rn'),g.n);set($('rk'),[g.key,V.on?(V.loop>=0?`${g.parts[V.part].n}, loop ${V.laps+1}`:g.parts[V.part].n):'stopped'].filter(Boolean).join(', '));digits($('rt'),mmss(V.left||0));$('rt').classList.toggle('end',near);set($('rx'),nx?`${V.marked?'marked':'next'} ${nx.n}${nx.key?', '+nx.key:''}`:'last song');
 pn($('big'),g.pl,V.on?[0,1,2,1][Math.floor(V.beat*2)&3]:3,68);set($('play'),V.on?'stop':'play');$('loop').classList.toggle('on',V.loop>=0);skin()}
const q=new EventSource('/events');q.addEventListener('doc',e=>{S=unpack(JSON.parse(e.data));if(order)order=[...order.filter(i=>act().includes(i)),...act().filter(i=>!order.includes(i))];draw()});q.addEventListener('st',e=>{V=JSON.parse(e.data);seen=performance.now()});q.addEventListener('open',async()=>{if(pin&&!ok){ok=await post('hello');draw()}});
if(!pin)$('login').hidden=false;requestAnimationFrame(paint);
}
