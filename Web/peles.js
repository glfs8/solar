/* pecas comuns entre a tela do plugin e a do celular */
const $=i=>document.getElementById(i),mmss=t=>{t=Math.max(0,Math.ceil(t-.02));return`${Math.floor(t/60)}:${String(t%60).padStart(2,'0')}`};
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!==undefined)e.textContent=x;return e};
const set=(e,t)=>{if(e._t!==t){e._t=t;e.textContent=t}},digits=(e,t)=>{if(e._t!==t){e._t=t;e.replaceChildren(...[...t].map(c=>el('i',/\d/.test(c)?'':'c',c)))}};
const fitT=(e,t,size,w)=>{if(e._t===t)return;e._t=t;e.textContent=t;e.style.fontSize=size+'px';const q=e.scrollWidth;if(q>w)e.style.fontSize=size*w/q+'px'};
const pn=(e,i,face,d)=>{const k=d/136;e.style.backgroundSize=`${1600*k}px ${800*k}px`;e.style.backgroundPosition=`${-(200*i+7)*k}px ${-(200*face+26)*k}px`};
const KI={};for(const c of['cream','red']){const i=new Image();i.src=`p_key_${c}.webp`;KI[c]=i}
function skin(){for(const e of document.querySelectorAll('.key,#ls li.cur')){const li=e.tagName==='LI',I=KI[e.classList.contains('on')?'red':'cream'],w=e.offsetWidth-(li?14:0),h=e.offsetHeight-(li?6:0);if(!w||!I.complete||!I.naturalWidth)continue;const k=[w,h,I.src].join();if(e._k===k&&e._c.parentNode===e)continue;
 const c=e._c||(e._c=document.createElement('canvas')),o=10,W=w+2*o,H=h+2*o,s=66,d=44,q=c.getContext('2d'),iw=I.naturalWidth,ih=I.naturalHeight;e._k=k;c.className='sk';c.setAttribute('aria-hidden','true');c.width=W*2;c.height=H*2;c.style.cssText=`left:${(li?4:0)-o}px;top:${(li?3:0)-o}px;width:${W}px;height:${H}px`;
 const xs=[[0,s,0,d],[s,iw-2*s,d,W*2-2*d],[iw-s,s,W*2-d,d]],ys=[[0,s,0,d],[s,ih-2*s,d,H*2-2*d],[ih-s,s,H*2-d,d]];for(const[a,b,x,X]of xs)for(const[u,v,y,Y]of ys)if(X>0&&Y>0)q.drawImage(I,a,u,b,v,x,y,X,Y);e.append(c)}}
/* so ASCII no caminho ate o motor: acento vira \uXXXX e nao se perde em nenhuma ponte */
const pack=c=>JSON.stringify(c).replace(/[^\x20-\x7e]/g,k=>'\\u'+k.charCodeAt(0).toString(16).padStart(4,'0'));
const unpack=d=>{const songs={};for(const g of Object.values(d.songs))songs[g.id]=g;return{...d,songs}};
