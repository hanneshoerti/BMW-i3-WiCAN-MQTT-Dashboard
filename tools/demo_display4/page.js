// Online-Demo des 4-Zoll-Displays: Messwerte, Touch und Bildausgabe fuer main.cpp
(async function(){
const SC=__SC__,EN=__EN__,FW=__FW__,FAIL=__FAIL__;
const $=i=>document.getElementById(i),cv=$('d4c'),msg=$('d4m');
let m;
try{m=await Display4()}catch(e){msg.textContent=FAIL;return}
const f=(n,r,a)=>m.cwrap('d4_'+n,r,a||[]),N='number';
const D={init:f('init',null,[N]),info:f('info',null,['string',N]),val:f('val',N,['string',N]),
 push:f('push',null,[N,N,N,N,N,N,N]),tick:f('tick',N,[N]),draw:f('draw',null,[N]),fb:f('fb',N),
 touch:f('touch',null,[N,N,N]),bright:f('bright',N),flipped:f('flipped',N),boot:f('boot',null,[N]),page:f('page',null,[N])};

let sc='park';try{sc=sessionStorage.getItem('i3demo')||sc}catch(e){}
if(!SC[sc])sc='park';

// --- Messwerte: gleiche Beispieldaten wie die Weboberflaeche, Namen wie in parse() der Firmware ---
const MAP={soc:'soc',soc_hv:'soc_hv',soc_max:'soc_max',soc_min:'soc_min',t_min:'temp_min',t_max:'temp_max',t_avg:'temp_avg',
 cap:'kapazitaet',cap_min:'kapazitaet_min',cap_max:'kapazitaet_max',soh:'soh',range:'reichweite',out_t:'aussentemp',
 ac_volt:'ac_spannung',ac_curr:'ac_strom',ac_power:'ac_leistung',chg_remain:'restladezeit',
 aux:'nebenverbraucher',cons_trip:'verbrauch_fahrt',cons_reset:'verbrauch_reset',cabin_t:'innentemp'};
['vl','vr','hl','hr'].forEach((w,i)=>{MAP['tire'+i]='reifen_'+w;MAP['soll'+i]='reifen_soll_'+w;MAP['tt'+i]='reifentemp_'+w});
const num=x=>x==null?NaN:x;
let T=0,kw=0;                                    // Sekunden seit Beginn des Szenarios, Leistung (+ = Verbrauch)
function drive(t){                               // ruhige Fahrt mit Beschleunigen und Bremsen
 const w=t%47,b=t%31;
 if(b>25)return -18-9*Math.sin((b-25)/6*Math.PI);
 return Math.max(0.8,13+9*Math.sin(t/9)+6*Math.sin(t/3.7+1)+(w<6?34*Math.sin(w/6*Math.PI):0))}
function step(dt){
 T+=dt;const a=SC[sc],v=a.v,ch=a.chg?1:0,dc=a.dc?1:0;
 for(const k in MAP)D.val(k,num(v[MAP[k]]));
 let volt=v.spannung,soc=v.soc;
 if(sc=='drive'){kw+=(drive(T)-kw)*Math.min(1,dt*2);volt=375-kw*0.32;soc-=T/900}
 else if(ch){kw=-v.leistung+0.03*Math.sin(T/3);const q=T*-kw/3600/30*100;soc=Math.min(100,soc+q);
  D.val('chg_remain',Math.max(1,v.restladezeit-T/60))}
 else kw=-v.leistung+0.15*Math.sin(T/5)+0.08*Math.sin(T/1.3);
 D.val('soc',soc);D.val('volt',volt);D.val('power',-kw);D.val('curr',-kw*1000/volt);
 D.val('c_avg',volt/96);D.val('c_min',volt/96-0.002);D.val('c_max',volt/96+0.002);   // 96 Zellen in Reihe
 D.val('motor_t',Math.max(v.motortemp_1,v.motortemp_2));
 if($('d4tire').checked)D.val('tire1',v.reifen_soll_vr-0.6);
 const n=new Date();
 D.push(1,ch,dc,a.vbat,$('d4door').checked?1:0,$('d4light').checked?1:0,n.getHours()*3600+n.getMinutes()*60+n.getSeconds())}

function scenario(s){
 sc=s;try{sessionStorage.setItem('i3demo',s)}catch(e){}
 document.querySelectorAll('.demo button').forEach(b=>b.classList.toggle('on',b.dataset.sc==s));
 T=0;kw=0;D.draw(0);
 D.push(0,0,0,12.6,0,-1,-1);                     // kurz "Auto schlaeft": neue Fahrt, Hoechstwerte von vorn
 for(let i=0;i<728;i++){step(0.25);D.tick(250)}  // Verlauf der letzten 3 Minuten vorausberechnen
 T=0;D.draw(1)}
window.__demoSet=s=>{scenario(s);D.page(0)};

// --- Bild ---
const g=cv.getContext('2d'),img=g.createImageData(480,480);
let last=0,due=0,bright=-1,flip=-1;
function frame(now){
 requestAnimationFrame(frame);
 const ms=Math.min(100,Math.round(now-last));if(ms<1)return;last=now;   // Tab im Hintergrund: nicht nachholen
 due+=ms;if(due>=250){step(due/1000);due=0}                             // der WiCAN liefert alle 250 ms
 if(D.tick(ms)){const p=D.fb();img.data.set(m.HEAPU8.subarray(p,p+480*480*4));g.putImageData(img,0,0)}
 const b=D.bright(),r=D.flipped();
 // Backlight in Prozent der Lichtmenge, der Filter rechnet mit Gamma
 if(b!=bright){bright=b;cv.style.filter=b<100?'brightness('+Math.pow(b/100,1/2.2).toFixed(3)+')':''}
 if(r!=flip){flip=r;cv.style.transform=r?'rotate(180deg)':''}}

// --- Touch und Maus ---
let down=false;
function pos(e,d){const r=cv.getBoundingClientRect();
 let x=Math.round((e.clientX-r.left)*480/r.width),y=Math.round((e.clientY-r.top)*480/r.height);
 if(D.flipped()){x=479-x;y=479-y}
 D.touch(x,y,d)}
cv.addEventListener('pointerdown',e=>{if(e.button||!e.isPrimary)return;down=true;try{cv.setPointerCapture(e.pointerId)}catch(_){}pos(e,1)});
cv.addEventListener('pointermove',e=>{if(down&&e.isPrimary)pos(e,1)});
['pointerup','pointercancel'].forEach(n=>cv.addEventListener(n,e=>{if(down&&e.isPrimary){down=false;pos(e,0)}}));
cv.addEventListener('contextmenu',e=>e.preventDefault());

// --- BOOT-Taste: kurz = naechste Seite, lang (0,7 s) = Tag/Nacht ---
const bt=$('d4b');let tm=0,long=false;
const press=()=>{long=false;clearTimeout(tm);tm=setTimeout(()=>{long=true;tm=0;D.boot(1)},700)};
const release=()=>{if(tm){clearTimeout(tm);tm=0;if(!long)D.boot(0)}};
bt.addEventListener('pointerdown',e=>{if(!e.button)press()});
bt.addEventListener('pointerup',release);
['pointerleave','pointercancel'].forEach(n=>bt.addEventListener(n,()=>{clearTimeout(tm);tm=0}));
bt.addEventListener('contextmenu',e=>e.preventDefault());
bt.addEventListener('keydown',e=>{if((e.key==' '||e.key=='Enter')&&!e.repeat){e.preventDefault();press()}});
bt.addEventListener('keyup',e=>{if(e.key==' '||e.key=='Enter'){e.preventDefault();release()}});

$('d4door').onchange=()=>D.page(0);              // dort hinblaettern, wo man es sieht
$('d4tire').onchange=()=>D.page(3);
['d4door','d4tire','d4light'].forEach(i=>$(i).checked=false);

D.init(EN?1:0);D.info(FW,94);
scenario(sc);
msg.hidden=true;last=performance.now();requestAnimationFrame(frame);
window.__d4=D;                                   // fuer Tests
})();
