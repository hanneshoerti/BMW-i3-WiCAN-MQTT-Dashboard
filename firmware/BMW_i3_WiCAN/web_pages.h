#pragma once
/*
 * web_pages.h - HTML, CSS und JavaScript der Weboberflaeche
 * Optik wie beim MXR4000GT-Gateway (dunkel, Karten, Live-Werte alle 2 s).
 */
#include <Arduino.h>

static const char PAGE_HEAD[] PROGMEM = R"HTML(<!DOCTYPE html><html lang='{{lang}}'><head><meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'><title>BMW i3</title>
<link rel='icon' href='data:image/svg+xml,<svg xmlns=%22http://www.w3.org/2000/svg%22 viewBox=%220 0 32 32%22><rect x=%223%22 y=%229%22 width=%2224%22 height=%2214%22 rx=%223%22 fill=%22none%22 stroke=%22%230cf%22 stroke-width=%223%22/><rect x=%2227%22 y=%2213%22 width=%223%22 height=%226%22 fill=%22%230cf%22/><rect x=%227%22 y=%2213%22 width=%2212%22 height=%226%22 fill=%22%230f9%22/></svg>'>
<style>
:root{--bg:#1a1a2e;--card:#16213e;--card2:#1e2a4a;--line:#2a3558;--txt:#e0e0e0;--mut:#8b93a7;--g:#0f9;--c:#0cf;--o:#f90;--r:#f55}
*{box-sizing:border-box}body{font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;margin:0;background:var(--bg);color:var(--txt)}
nav{background:var(--card);padding:10px 20px;display:flex;gap:6px;flex-wrap:wrap;align-items:center;position:sticky;top:0;z-index:5;box-shadow:0 2px 10px #0006}
nav .brand{color:var(--g);font-weight:700;margin-right:14px;display:flex;align-items:center;gap:8px}
nav a{color:var(--c);text-decoration:none;padding:6px 12px;border-radius:6px}nav a:hover,nav a.act{background:var(--c);color:#000}
.w{max-width:960px;margin:0 auto;padding:18px}
h1{color:var(--g);margin:6px 0 12px;font-size:1.7em}h2{color:var(--c);border-bottom:1px solid #444;padding-bottom:5px;margin:4px 0 12px;font-size:1.2em}
.card{background:var(--card);border-radius:10px;padding:16px;margin:10px 0}
.hdr{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:0 0 8px}
.pill{padding:5px 14px;border-radius:20px;font-weight:600;background:#333;color:#ccc;font-size:.9em}
.p-ok{background:var(--g);color:#000}.p-warn{background:var(--o);color:#000}.p-off{background:#3a4466;color:#cfd3dc}.p-err{background:var(--r);color:#fff}
.live{margin-left:auto;color:var(--mut);font-size:.85em;display:flex;align-items:center;gap:6px}
.live i{width:9px;height:9px;border-radius:50%;background:#555;display:inline-block}.live i.on{background:var(--g);box-shadow:0 0 8px var(--g)}
.top{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:10px}.top .card{margin:0;text-align:center}
.top h3{margin:0 0 6px;color:var(--mut);font-weight:500;font-size:.95em}
.sub{color:var(--mut);font-size:.85em;margin-top:6px}
.bat{width:100%;max-width:250px}.gauge{width:100%;max-width:250px}
.b-wall{fill:none;stroke:var(--c);stroke-width:4}.b-cap{fill:var(--c)}.b-in{fill:#0e1730}
.b-fill{fill:var(--g);transition:width 1s ease,fill .8s}.b-num{fill:#fff;font-size:40px;font-weight:700;text-anchor:middle;paint-order:stroke;stroke:#000a;stroke-width:4px}
.b-unit{fill:#fff;font-size:20px}
.g-bg{fill:none;stroke:var(--line);stroke-width:16}
.g-val{fill:none;stroke:var(--g);stroke-width:16;stroke-dasharray:251.33;stroke-dashoffset:251.33;transition:stroke-dashoffset .8s ease,stroke .8s}
.g-num{fill:#fff;font-size:34px;font-weight:700;text-anchor:middle}.g-unit{fill:var(--mut);font-size:12px;text-anchor:middle}.g-lim{fill:#666;font-size:11px;text-anchor:middle}
.big{font-size:3.2em;font-weight:700;color:#fff;line-height:1.1;margin-top:18px}.big small{font-size:.4em;color:var(--mut);font-weight:500;margin-left:4px}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(205px,1fr));gap:10px;margin:10px 0}
.tile{background:var(--card);border-radius:10px;padding:12px 14px}
.tile .l{color:var(--mut);font-size:.78em;text-transform:uppercase;letter-spacing:.05em}
.tile .v{font-size:1.5em;font-weight:700;color:var(--c);margin-top:4px}.tile .s{color:var(--mut);font-size:.8em;margin-top:3px;min-height:1em}
.bar{height:6px;border-radius:3px;background:var(--line);margin-top:8px;overflow:hidden}.bar i{display:block;height:100%;width:0;background:var(--g);transition:width .8s,background .8s}
table{width:100%;border-collapse:collapse;margin:6px 0}td,th{padding:7px 10px;border:1px solid #333;text-align:left;vertical-align:top}
th{background:var(--card);color:var(--c)}tr:hover{background:var(--card2)}td.mono,.mono{font-family:ui-monospace,Consolas,monospace;font-size:.85em;word-break:break-all}
input,select{background:#0f1730;color:var(--txt);border:1px solid #445;padding:8px 10px;border-radius:6px;width:100%;font-size:1em}
input[type=checkbox]{width:auto;transform:scale(1.3);margin-right:6px}
.row{display:grid;grid-template-columns:220px 1fr;gap:10px;align-items:center;margin:9px 0}.row label{color:#aab}
.row .h{grid-column:2;color:var(--mut);font-size:.82em;margin-top:-4px}
@media(max-width:600px){.row{grid-template-columns:1fr}.row .h{grid-column:1}.tiles{grid-template-columns:1fr 1fr}.w{padding:12px}}
button,input[type=submit]{background:var(--c);color:#000;border:none;padding:10px 20px;border-radius:6px;cursor:pointer;font-weight:700;width:auto;font-size:1em}
button.red{background:var(--r);color:#fff}button.grn{background:var(--g)}button.sm{padding:5px 12px;font-size:.85em}
.btns{display:flex;gap:10px;flex-wrap:wrap;margin:12px 0}
.badge{display:inline-block;padding:2px 9px;border-radius:10px;font-size:.85em}.on{background:var(--g);color:#000}.off{background:var(--r);color:#fff}
.warn{border-left:4px solid var(--o);background:#2a2412;padding:10px 14px;border-radius:6px;margin:10px 0;color:#f0e2c0}
.info{border-left:4px solid var(--c);background:#11263a;padding:10px 14px;border-radius:6px;margin:10px 0}
progress{width:100%;height:18px}.c-g{color:var(--g)!important}.c-r{color:var(--r)!important}.c-o{color:var(--o)!important}
footer{color:#667;font-size:.8em;text-align:center;padding:20px}a{color:var(--c)}
</style></head><body>)HTML";

static const char PAGE_FOOT[] PROGMEM = R"HTML(</div><footer>BMW i3 WiCAN · {{foot}}</footer></body></html>)HTML";

// ---------------------------------------------------------------------
// Status / Dashboard
// ---------------------------------------------------------------------
static const char PAGE_STATUS[] PROGMEM = R"HTML(
<div class='hdr'>
 <span id='pa' class='pill'>--</span><span id='pc' class='pill'>CAN</span>
 <span id='pw' class='pill'>{{wifi}}</span><span id='pm' class='pill'>MQTT</span><span id='pd' class='pill p-off'>Display</span>
 <span class='live'><i id='dot'></i><span id='age'>{{connecting}}</span></span>
</div>
<div class='top'>
 <div class='card'><h3>{{soc}}</h3>
  <svg viewBox='0 0 240 120' class='bat'>
   <rect x='8' y='16' width='206' height='88' rx='14' class='b-in'/>
   <rect id='bf' x='14' y='22' width='0' height='76' rx='9' class='b-fill'/>
   <rect x='8' y='16' width='206' height='88' rx='14' class='b-wall'/>
   <rect x='216' y='44' width='14' height='32' rx='4' class='b-cap'/>
   <text x='111' y='74' class='b-num'><tspan id='bt'>--</tspan><tspan class='b-unit' dx='3'>%</tspan></text>
  </svg>
  <div class='sub' id='bs'>&nbsp;</div>
 </div>
 <div class='card'><h3>{{power}}</h3>
  <svg viewBox='0 0 200 125' class='gauge'>
   <path d='M20,105 A80,80 0 0 1 180,105' class='g-bg'/>
   <path id='gp' d='M20,105 A80,80 0 0 1 180,105' class='g-val'/>
   <text x='100' y='88' class='g-num' id='gpt'>--</text><text x='100' y='106' class='g-unit'>kW</text>
   <text x='20' y='122' class='g-lim'>0</text><text x='180' y='122' class='g-lim' id='gpm'>50</text>
  </svg>
  <div class='sub' id='gps'>&nbsp;</div>
 </div>
 <div class='card'><h3>{{range}}</h3>
  <div class='big'><span id='rw'>--</span><small>km</small></div>
  <div class='sub' id='rws'>&nbsp;</div>
 </div>
</div>
<div class='card' id='chg' style='display:none'><h2>⚡ {{ac_charging}}</h2><div class='tiles' style='margin:0'>
 <div class='tile' style='background:#0f1a33'><div class='l'>{{power}}</div><div class='v c-g' id='c_p'>--</div><div class='s'>AC</div></div>
 <div class='tile' style='background:#0f1a33'><div class='l'>{{ac_volt}}</div><div class='v' id='c_u'>--</div><div class='s'>{{phase1}}</div></div>
 <div class='tile' style='background:#0f1a33'><div class='l'>{{ac_curr}}</div><div class='v' id='c_i'>--</div><div class='s'>{{phase1}}</div></div>
 <div class='tile' style='background:#0f1a33'><div class='l'>{{chg_end}}</div><div class='v' id='c_e'>--</div><div class='s' id='c_r'></div></div>
</div></div>
<div class='tiles'>
 <div class='tile'><div class='l'>{{hv_volt}}</div><div class='v' id='t_u'>--</div><div class='s' id='s_u'></div></div>
 <div class='tile'><div class='l'>{{hv_curr}}</div><div class='v' id='t_i'>--</div><div class='s' id='s_i'></div></div>
 <div class='tile'><div class='l'>{{batt_temp}}</div><div class='v' id='t_t'>--</div><div class='s' id='s_t'></div><div class='bar'><i id='b_t'></i></div></div>
 <div class='tile'><div class='l'>{{cell_v}}</div><div class='v' id='t_c'>--</div><div class='s' id='s_c'></div></div>
 <div class='tile'><div class='l'>{{capacity}}</div><div class='v' id='t_k'>--</div><div class='s' id='s_k'></div></div>
 <div class='tile'><div class='l'>SOH</div><div class='v' id='t_h'>--</div><div class='s'>{{soh_long}}</div><div class='bar'><i id='b_h'></i></div></div>
 <div class='tile'><div class='l'>{{soc_hv}}</div><div class='v' id='t_s'>--</div><div class='s' id='s_s'></div></div>
 <div class='tile'><div class='l'>{{v12}}</div><div class='v' id='t_b'>--</div><div class='s' id='s_b'></div></div>
</div>
<div class='card'><h2>{{system}}</h2><table>
 <tr><td>Firmware</td><td id='y_fw'>--</td></tr><tr><td>{{home_wifi}}</td><td id='y_w'>--</td></tr>
 <tr><td>Hotspot</td><td id='y_ap'>--</td></tr><tr><td>MQTT</td><td id='y_m'>--</td></tr>
 <tr><td>{{last_resp}}</td><td id='y_l'>--</td></tr><tr><td>{{energy}}</td><td id='y_e'>--</td></tr>
 <tr><td>{{free_mem}}</td><td id='y_h'>--</td></tr><tr><td>{{uptime}}</td><td id='y_up'>--</td></tr>
</table></div>
<script>
const $=i=>document.getElementById(i),L=251.33,DEC='{{dec}}';let last=0;
function f(v,d){return v==null?'--':Number(v).toFixed(d).replace('.',DEC)}
function agoT(x){return '{{ago}}'.replace('%s',x)}
function pill(id,t,c){const e=$(id);e.textContent=t;e.className='pill '+c}
function dur(s){if(s==null)return'--';const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+' d ':'')+(d||h?h+' h ':'')+m+' min'}
function ago(ms){if(ms==null)return'{{never}}';const s=Math.round(ms/1000);return s<5?'{{just_now}}':agoT(s<120?s+' s':s<7200?Math.round(s/60)+' min':Math.round(s/3600)+' h')}
function cB(p){return p<15?'#f55':p<30?'#f90':'#0f9'}
function bar(id,frac,col){const e=$(id);e.style.width=Math.max(0,Math.min(100,frac*100))+'%';e.style.background=col}
function upd(d){last=Date.now();const v=d.v;
 pill('pa','{{car}} '+d.mode,d.awake?'p-ok':'p-off');
 pill('pc',d.resp?'{{can_ok}}':d.busc==0?'{{can_off}}':'{{can_quiet}}',d.resp?'p-ok':d.busc==3?'p-err':'p-off');
 pill('pw',d.sta?'{{wifi}} '+d.rssi+' dBm':'{{wifi_disc}}',d.sta?'p-ok':'p-off');
 pill('pm','MQTT '+d.mqtt,d.mq==1?'p-ok':d.mq==0?'p-off':'p-warn');
 pill('pd',d.disp?'{{disp_conn}}':'Display',d.disp?'p-ok':'p-off');
 const s=v.soc;$('bt').textContent=s==null?'--':f(s,1);$('bf').setAttribute('width',s==null?0:Math.max(0,Math.min(1,s/100))*194);$('bf').style.fill=cB(s||0);
 $('bs').textContent=d.chg?'⚡ {{charging}}':'';
 const ch=d.chg||(v.ac_spannung>0&&v.ac_strom>0);$('chg').style.display=ch?'':'none';
 if(ch){$('c_p').textContent=f(v.ac_leistung,2)+' kW';$('c_u').textContent=f(v.ac_spannung,0)+' V';$('c_i').textContent=f(v.ac_strom,1)+' A';
  const r=v.restladezeit;if(r>0){const e=new Date(Date.now()+r*60000);$('c_e').textContent=e.toLocaleTimeString(document.documentElement.lang,{hour:'2-digit',minute:'2-digit'});
   $('c_r').textContent='{{left}}'.replace('%s',Math.floor(r/60)+' h '+String(r%60).padStart(2,'0')+' min');$('bs').textContent='⚡ {{charging}} · {{until}} '+$('c_e').textContent}
  else{$('c_e').textContent='--';$('c_r').textContent=''}}
 const p=v.leistung;if(p!=null){const m=p>0.05?(p>11?50:11):(Math.abs(p)>50?125:50),col=p>0.05?'#0f9':'#f55';$('gpm').textContent=m;const e=$('gp');e.style.strokeDashoffset=L*(1-Math.min(1,Math.abs(p)/m));e.style.stroke=col;
  $('gpt').textContent=f(Math.abs(p),Math.abs(p)<10?2:1);$('gps').textContent=p>0.05?'{{p_in}}':p<-0.05?'{{p_out}}':'{{p_none}}';}
 else{$('gpt').textContent='--';$('gp').style.strokeDashoffset=L;$('gps').innerHTML='&nbsp;'}
 $('rw').textContent=v.reichweite==null?'--':Math.round(v.reichweite);$('rws').textContent=v.aussentemp==null?'':'{{outside}} '+f(v.aussentemp,1)+' °C';
 $('t_u').textContent=f(v.spannung,1)+' V';$('t_i').textContent=f(v.strom,2)+' A';$('s_i').textContent=v.strom==null?'':v.strom>0?'{{chg_short}}':'{{dis_short}}';
 $('t_t').textContent=f(v.temp_avg,1)+' °C';$('s_t').textContent=v.temp_min==null?'':'min '+f(v.temp_min,1)+' / max '+f(v.temp_max,1)+' °C';
 if(v.temp_avg!=null)bar('b_t',(v.temp_avg+10)/55,v.temp_max>45?'#f55':v.temp_max>35||v.temp_min<0?'#f90':'#0f9');
 $('t_c').textContent=f(v.zelle_avg!=null?v.zelle_avg:v.zelle_min,3)+' V';
 $('s_c').textContent=v.zelle_min==null?'':f(v.zelle_min,3)+' – '+f(v.zelle_max,3)+' V · Δ '+Math.round((v.zelle_max-v.zelle_min)*1000)+' mV';
 $('t_k').textContent=f(v.kapazitaet,1)+' Ah';$('s_k').textContent=v.kapazitaet_min==null?'':'{{cells}} '+f(v.kapazitaet_min,1)+' – '+f(v.kapazitaet_max,1)+' Ah';
 $('t_h').textContent=v.soh==null?'--':v.soh+' %';if(v.soh!=null)bar('b_h',v.soh/100,v.soh<70?'#f55':v.soh<80?'#f90':'#0f9');
 $('t_s').textContent=f(v.soc_hv,1)+' %';$('s_s').textContent=v.soc_min==null?'':'{{window}} '+f(v.soc_min,1)+' – '+f(v.soc_max,1)+' %';
 $('t_b').textContent=f(d.vbat,1)+' V';$('s_b').textContent='{{awake_from}} '+f(d.awakev,1)+' V';
 $('y_fw').textContent=d.fw+' · '+d.host;$('y_w').textContent=d.sta?d.ssid+' · '+d.ip+' · '+d.rssi+' dBm':(d.setup?'{{not_set}}':'{{disconnected}}');
 $('y_ap').textContent=d.apssid+' · '+d.apip+' · '+d.apn+' {{devices}}';$('y_m').textContent=d.mqtt+(d.mqhost?' · '+d.mqhost:'');
 $('y_l').textContent=ago(d.lastresp);$('y_e').textContent='{{v12_short}} '+f(d.vbat,1)+' V · '+(d.sleepin?'{{sleep_in}}'.replace('%s',d.sleepin):d.sleep?'{{sleep_on}}':'{{sleep_off}}');
 $('y_h').textContent=Math.round(d.heap/1024)+' kB';$('y_up').textContent=dur(d.up);}
async function poll(){try{const r=await fetch('/api',{cache:'no-store'});if(r.ok)upd(await r.json())}catch(e){}setTimeout(poll,2000)}
setInterval(()=>{const a=last?Math.round((Date.now()-last)/1000):-1;$('age').textContent=a<0?'{{connecting}}':a<5?'live':agoT(a+' s');$('dot').className=a>=0&&a<5?'on':''},1000);
poll();
</script>)HTML";

// ---------------------------------------------------------------------
// Diagnose
// ---------------------------------------------------------------------
static const char PAGE_DIAG[] PROGMEM = R"HTML(
<div class='info'>{{diag_info}}</div>
<div class='card'><h2>{{requests}}</h2><table><thead><tr><th>{{value}}</th><th>{{ecu}}</th><th>DID</th><th>{{last_answer}}</th><th>{{ok_fail}}</th></tr></thead><tbody id='rq'></tbody></table></div>
<div class='card'><h2>{{events}}</h2><table><tbody id='lg'></tbody></table>
<div class='btns'><button class='red' onclick="if(confirm('{{restart_q}}'))fetch('/reboot',{method:'POST'}).then(()=>setTimeout(()=>location.reload(),6000))">{{restart}}</button></div></div>
<script>
const $=i=>document.getElementById(i);
function ago(ms){if(ms==null)return'';const s=Math.round(ms/1000);return '{{ago}}'.replace('%s',s<120?s+' s':Math.round(s/60)+' min')}
async function load(){try{const d=await(await fetch('/api/dp',{cache:'no-store'})).json();
 $('rq').innerHTML=d.req.map(r=>`<tr><td>${r.n}</td><td>${r.ecu}</td><td class='mono'>${r.did}</td><td class='mono'>${r.raw||'–'}<br><span style='color:#8b93a7'>${ago(r.age)} ${r.err?'· '+r.err:''}</span></td><td>${r.ok} / ${r.fail}</td></tr>`).join('');
 $('lg').innerHTML=d.log.map(l=>`<tr><td class='mono'>${l}</td></tr>`).join('');}catch(e){}setTimeout(load,3000)}
load();
</script>)HTML";

// ---------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------
static const char PAGE_UPDATE[] PROGMEM = R"HTML(
<div class='warn'>{{upd_warn}}</div>
<div class='card'><h2>{{upd_title}}</h2>
<p>{{upd_text}}</p>
<input type='file' id='fw' accept='.bin'><div class='btns'><button onclick='up()'>{{upload}}</button></div>
<progress id='pr' value='0' max='100' style='display:none'></progress><div id='msg' class='sub'></div></div>
<div class='info'>{{upd_safety}}</div>
<script>
function up(){const f=document.getElementById('fw').files[0],m=document.getElementById('msg'),p=document.getElementById('pr');if(!f){m.textContent='{{choose_file}}';return}
 if(!confirm('{{upd_confirm}}'.replace('%s',f.name)))return;
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('update',f,f.name);p.style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable){p.value=e.loaded/e.total*100;m.textContent=Math.round(p.value)+' %'}};
 x.onload=()=>{m.textContent=x.status==200?'{{upd_done}}':'{{error}}: '+x.responseText;if(x.status==200)setTimeout(()=>location.href='/',15000)};
 x.onerror=()=>{m.textContent='{{upd_abort}}'};x.open('POST','/update');x.send(fd)}
</script>)HTML";

// ---------------------------------------------------------------------
// Einstellungen: Netzwerk-Scan
// ---------------------------------------------------------------------
static const char CONFIG_SCRIPT[] PROGMEM = R"HTML(
<style>
.nets{grid-column:2;display:flex;flex-direction:column;gap:6px}
.nets button{display:flex;justify-content:space-between;align-items:center;width:100%;background:#0f1730;color:var(--txt);
 border:1px solid #445;font-weight:500;text-align:left;padding:10px 12px}
.nets button:hover,.nets button.sel{border-color:var(--c);background:#11263a}
.nets small{color:var(--mut);font-weight:400;margin-left:10px;white-space:nowrap}
@media(max-width:600px){.nets{grid-column:1}}
</style>
<script>
function bars(r){return r>-55?'▂▄▆█':r>-67?'▂▄▆':r>-78?'▂▄':'▂'}
function pick(b,s){document.getElementById('ssid').value=s;document.querySelectorAll('.nets button').forEach(x=>x.classList.remove('sel'));
 b.classList.add('sel');const p=document.getElementById('pass');p.value='';p.focus()}
async function scan(){const b=document.getElementById('sb'),box=document.getElementById('nets');b.textContent='{{searching}}';box.innerHTML='';
 try{await fetch('/scan?start=1');
 for(let i=0;i<12;i++){await new Promise(r=>setTimeout(r,1200));const l=await(await fetch('/scan')).json();
  if(l.length){const seen={};l.sort((a,c)=>c.r-a.r).filter(n=>!seen[n.s]&&(seen[n.s]=1)).forEach(n=>{
    const e=document.createElement('button');e.type='button';e.innerHTML='<span></span><small></small>';
    e.firstChild.textContent=(n.e?'🔒 ':'')+n.s;e.lastChild.textContent=bars(n.r)+' '+n.r+' dBm';
    e.onclick=()=>pick(e,n.s);box.appendChild(e)});
   b.textContent='{{search_again}}';return}}
 b.textContent='{{nothing_found}}'}catch(e){b.textContent='{{error_again}}'}}
</script>)HTML";
