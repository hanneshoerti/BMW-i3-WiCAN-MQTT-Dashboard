#pragma once
/*
 * web_pages.h - HTML, CSS und JavaScript der Weboberflaeche
 * ------------------------------------------------------------------------
 * Gestaltung angelehnt an den i3 selbst: Carbon und Graphit, BMW-i-Blau als
 * einziger Akzent (beim Laden pulsierend wie der Ring an der Ladebuchse),
 * Leistungsbalken wie im Kombiinstrument (links Laden, rechts Antrieb).
 * Nur Systemschriften und kein Nachladen von aussen: im Auto gibt es kein Internet.
 * Texte als {{schluessel}}, siehe i18n.cpp.
 */
#include <Arduino.h>

static const char PAGE_HEAD[] PROGMEM = R"HTML(<!DOCTYPE html><html lang='{{lang}}'><head><meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,viewport-fit=cover'><meta name='theme-color' content='#16191d'>
<title>BMW i3</title>
<link rel='icon' href='data:image/svg+xml,<svg xmlns=%22http://www.w3.org/2000/svg%22 viewBox=%220 0 32 32%22><circle cx=%2216%22 cy=%2216%22 r=%2212%22 fill=%22none%22 stroke=%22%231c69d4%22 stroke-width=%225%22/></svg>'>
<style>
:root{
 --base:#16191d;--panel:#1d2126;--panel2:#242930;--line:#2f353d;--text:#e9edf2;--mute:#8c96a3;--faint:#5d6672;
 --blue:#1c69d4;--blue-hi:#4c9bff;--chg:#2fb36b;--chg-hi:#5fdc94;--warn:#f2a33a;--crit:#e5484d;
 --disp:'Bahnschrift','DIN Alternate','DIN Next LT Pro','D-DIN','Roboto Condensed','Arial Narrow',system-ui,sans-serif;
 --body:system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;
 --txt:var(--text);--mut:var(--mute);--c:var(--blue-hi);--g:var(--blue-hi);--r:var(--crit);--o:var(--warn);--card:var(--panel);--card2:var(--panel2)}
*{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--base);color:var(--text);font:15px/1.5 var(--body);font-variant-numeric:tabular-nums}
a{color:var(--blue-hi)}
:focus-visible{outline:2px solid var(--blue-hi);outline-offset:2px}
nav{position:sticky;top:0;z-index:5;display:flex;align-items:center;gap:4px;flex-wrap:wrap;padding:10px max(18px,env(safe-area-inset-left));
 background:color-mix(in srgb,var(--base) 86%,transparent);backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);border-bottom:1px solid var(--line)}
nav .brand{font:600 18px var(--disp);letter-spacing:.02em;margin-right:16px;display:flex;align-items:center;gap:9px;color:var(--text)}
nav .brand:before{content:'';width:14px;height:14px;border-radius:50%;border:3px solid var(--blue)}
nav .brand .ver{font:500 12px var(--body);color:var(--mute);border:1px solid var(--line);border-radius:10px;padding:1px 7px;letter-spacing:0}
.vers{display:flex;flex-wrap:wrap;gap:8px 28px;align-items:baseline;margin:4px 0 14px}.vers b{font:600 26px var(--disp)}.vers span{color:var(--mute);font-size:13px;margin-right:8px}
nav a{color:var(--mute);text-decoration:none;padding:6px 12px;border-radius:8px;font-weight:500}
nav a:hover{color:var(--text);background:var(--panel)}nav a.act{color:var(--text);background:var(--panel2)}
.w{max-width:1040px;margin:0 auto;padding:18px max(16px,env(safe-area-inset-left)) 28px}
h1{font:600 30px/1.1 var(--disp);margin:8px 0 16px;letter-spacing:.01em}
h2{font:600 19px/1.2 var(--disp);margin:0 0 14px;letter-spacing:.01em}
.card{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:18px;margin:12px 0}
.sub{color:var(--mute);font-size:13px}
/* Formulare (Einstellungen, Update) */
input,select{background:var(--base);color:var(--text);border:1px solid var(--line);padding:9px 11px;border-radius:9px;width:100%;font:inherit}
input:focus,select:focus{border-color:var(--blue)}
input[type=checkbox]{width:auto;accent-color:var(--blue);transform:scale(1.25);margin-right:6px}
.row{display:grid;grid-template-columns:230px 1fr;gap:10px;align-items:center;margin:10px 0}.row label{color:var(--mute)}
.row .h{grid-column:2;color:var(--faint);font-size:13px;margin-top:-4px}
button,input[type=submit]{background:var(--blue);color:#fff;border:none;padding:10px 20px;border-radius:9px;cursor:pointer;font:600 15px var(--body);width:auto}
button:hover,input[type=submit]:hover{background:var(--blue-hi)}
button.red{background:var(--crit)}button.sm{padding:6px 12px;font-size:13px;background:var(--panel2);color:var(--text);border:1px solid var(--line)}
.btns{display:flex;gap:10px;flex-wrap:wrap;margin:14px 0}
.info,.warn{padding:12px 14px;border-radius:10px;margin:12px 0;border:1px solid var(--line)}
.info{background:color-mix(in srgb,var(--blue) 12%,var(--panel))}
.warn{background:color-mix(in srgb,var(--warn) 12%,var(--panel));border-color:color-mix(in srgb,var(--warn) 40%,var(--line))}
table{width:100%;border-collapse:collapse}td,th{padding:8px 10px;border-bottom:1px solid var(--line);text-align:left;vertical-align:top}
th{color:var(--mute);font-weight:500}td:nth-child(3).mono{white-space:nowrap;word-break:normal}.mono{font-family:ui-monospace,Consolas,monospace;font-size:12.5px;word-break:break-all}
progress{width:100%;height:10px;accent-color:var(--blue)}
.badge{font-style:normal;display:inline-block;padding:2px 9px;border-radius:10px;font-size:13px}.on{background:var(--blue);color:#fff}.off{background:var(--crit);color:#fff}
footer{color:var(--faint);font-size:12.5px;text-align:center;padding:24px}
@media(max-width:640px){.row{grid-template-columns:1fr}.row .h{grid-column:1}h1{font-size:26px}}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style></head><body>)HTML";

static const char PAGE_FOOT[] PROGMEM = R"HTML(</div><footer>BMW i3 WiCAN {{fwver}}. {{foot}}</footer></body></html>)HTML";

// ---------------------------------------------------------------------
// Status / Dashboard
// ---------------------------------------------------------------------
static const char PAGE_STATUS[] PROGMEM = R"HTML(
<style>
.w>h1{display:none}
.chips{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin:4px 0 14px}
.chip{display:inline-flex;align-items:center;gap:7px;padding:5px 12px 5px 10px;border-radius:99px;background:var(--panel);border:1px solid var(--line);font-size:13.5px;color:var(--mute)}
.chip i{width:8px;height:8px;border-radius:50%;background:var(--faint)}
.chip.ok{color:var(--text)}.chip.ok i{background:var(--blue-hi);box-shadow:0 0 0 3px color-mix(in srgb,var(--blue) 30%,transparent)}
.chip.bad i{background:var(--crit)}.chip.mid i{background:var(--warn)}
.acts{margin-left:auto;display:flex;align-items:center;gap:8px}
.live{font-size:13px;color:var(--faint)}
.rbtn{font:500 13px var(--body);color:var(--text);background:#1c2430;border:1px solid var(--line);border-radius:16px;padding:5px 12px;cursor:pointer;display:inline-flex;align-items:center;gap:7px}
.rbtn:hover{border-color:var(--blue)}.rbtn:disabled{background:#1c2430;color:var(--mute);border-color:var(--line);cursor:default}
.rbtn i{width:12px;height:12px;border-radius:50%;border:2px solid var(--blue-hi);border-right-color:transparent}.rbtn.go i{animation:spin .8s linear infinite}
.rbtn.lv i{width:9px;height:9px;border:none;background:var(--faint)}
.rbtn.lv.on{border-color:var(--blue);background:color-mix(in srgb,var(--blue) 22%,#1c2430)}.rbtn.lv.on i{background:var(--blue-hi);animation:blink 1.2s ease-in-out infinite}
@keyframes blink{50%{opacity:.25}}
@keyframes spin{to{transform:rotate(360deg)}}
section{--can:#4cc7b1}
/* Hero: Carbon */
.hero{position:relative;border-radius:22px;padding:26px 28px;overflow:hidden;border:1px solid var(--line);
 background:linear-gradient(160deg,rgba(255,255,255,.035),rgba(0,0,0,.25)),
  repeating-linear-gradient(45deg,#1b1e22 0 6px,#16191c 6px 12px),repeating-linear-gradient(-45deg,rgba(255,255,255,.025) 0 6px,transparent 6px 12px);
 display:grid;grid-template-columns:1.25fr 1fr;gap:28px}
.lbl{color:var(--mute);font-size:14px;margin-bottom:2px}
.soc{font:600 clamp(64px,11vw,112px)/.95 var(--disp);letter-spacing:-.01em;display:flex;align-items:baseline;gap:6px}
.soc .est{display:none;font-style:normal;font-size:.5em;color:var(--mute)}.soc.e .est{display:inline}.soc.e span{opacity:.82}
.soc small{font-size:.32em;color:var(--mute);font-weight:500}
.segs{display:grid;grid-template-columns:repeat(20,1fr);gap:3px;height:26px;margin:18px 0 10px}
.segs b{border-radius:3px;background:#2a3038}
.segs b.f{background:var(--blue)}.segs b.lo{background:var(--warn)}.segs b.cr{background:var(--crit)}
.segs b.edge{background:linear-gradient(90deg,var(--blue) var(--p),#2a3038 var(--p))}
.hero.chg .segs b.next{animation:pulse 1.6s ease-in-out infinite}
@keyframes pulse{0%,100%{background:#2a3038}50%{background:var(--chg-hi);box-shadow:0 0 14px var(--chg)}}
.flow{height:6px;border-radius:3px;background:#2a3038;overflow:hidden;position:relative;opacity:.35;transition:opacity .6s}
.hero.chg .flow{opacity:1}
.hero.chg .flow:after{content:'';position:absolute;inset:0;width:200%;
 background:repeating-linear-gradient(90deg,transparent 0 22px,var(--chg) 22px 52px,var(--chg-hi) 52px 60px,transparent 60px 90px);
 animation:flow 1.4s linear infinite}
@keyframes flow{to{transform:translateX(-90px)}}
.state{margin-top:12px;font-size:15px;color:var(--mute);min-height:1.5em}
.hero.chg .state{color:var(--text)}.state b{font-weight:600;color:var(--chg-hi)}
.hero.chg{border-color:color-mix(in srgb,var(--chg) 45%,var(--line));box-shadow:0 0 0 1px color-mix(in srgb,var(--chg) 18%,transparent),0 18px 60px -30px var(--chg)}
.range .big{font:600 clamp(44px,7vw,64px)/1 var(--disp);display:flex;align-items:baseline;gap:6px}
.range .big small{font-size:.38em;color:var(--mute);font-weight:500}
.modes{margin-top:16px;display:grid;gap:9px}
.mode{display:grid;grid-template-columns:86px 1fr 46px;align-items:center;gap:10px;font-size:13.5px;color:var(--mute)}
.mode span:last-child{text-align:right;color:var(--text);font-family:var(--disp);font-size:16px}
.mbar{height:5px;border-radius:3px;background:#2a3038;overflow:hidden}.mbar i{display:block;height:100%;width:0;background:var(--mute);transition:width .8s}
.mode.cur{color:var(--text)}.mode.cur .mbar i{background:var(--blue-hi)}
.out{margin-top:16px;font-size:16px;color:var(--mute)}.out b{font:600 26px var(--disp);color:var(--text);margin:0 2px 0 4px}
.temps{display:flex;flex-wrap:wrap;justify-content:flex-end;gap:4px 22px;align-items:baseline}.temps em{font-style:normal}.temps span{font-size:12.5px;color:var(--mute);margin-right:6px}
.hbar .omark{position:absolute;top:0;bottom:0;width:8px;margin-left:-4px;border-radius:5px;border:2px solid var(--text);background:transparent;transition:left .8s}
.sub .ok{display:inline-block;width:9px;height:9px;border:2px solid var(--text);border-radius:5px;vertical-align:-1px;margin:0 4px 0 2px}
/* Leistungsbalken wie im Kombi */
.power{display:grid;grid-template-columns:auto 1fr;gap:6px 26px;align-items:end}
.pval{font:600 44px/1 var(--disp)}.pval small{font-size:.4em;color:var(--mute);margin-left:4px;font-weight:500}
.pdir{color:var(--mute);font-size:14px}
.meter{grid-column:1/-1;position:relative;height:18px;margin-top:12px;border-radius:9px;background:#2a3038;overflow:hidden}
.meter .zero{position:absolute;top:-3px;bottom:-3px;width:2px;background:var(--text);left:var(--z);z-index:2}
.meter .fill{position:absolute;top:0;bottom:0;transition:left .5s,width .5s,background .5s}
.ticks{grid-column:1/-1;position:relative;height:16px;font-size:11.5px;color:var(--faint)}
.ticks span{position:absolute;transform:translateX(-50%)}
.zones{grid-column:1/-1;display:flex;justify-content:space-between;font-size:12.5px;color:var(--mute);margin-top:-2px}
/* Fernfunktionen */
.rch{display:flex;justify-content:space-between;align-items:flex-start;gap:12px}
.kv.rcs div b.txt{white-space:normal;overflow-wrap:anywhere}
.rcb{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:16px 0 12px}
.rcb button{background:var(--panel2);border:1px solid var(--line);color:var(--text);padding:13px 8px;min-height:48px}
.rcb button:hover{background:var(--panel2);border-color:var(--blue-hi)}
.rcb button:disabled{opacity:.45;cursor:default;border-color:var(--line)}
.rcb button.run{border-color:var(--blue);opacity:1;animation:blink 1.2s ease-in-out infinite}
.rcb button.ask{background:var(--warn);border-color:var(--warn);color:#16191d}
#rc_r.bad{color:var(--warn)}
@media(max-width:760px){.rcb{grid-template-columns:1fr 1fr}}
/* Laden */
.charge{display:none;border-color:color-mix(in srgb,var(--chg) 45%,var(--line));background:linear-gradient(180deg,color-mix(in srgb,var(--chg) 16%,var(--panel)),var(--panel))}
.charge h2{color:var(--chg-hi)}
.charge.on{display:block}
.kv{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:16px}
.kv div span{display:block;color:var(--mute);font-size:13px}.kv div b{font:600 26px/1.2 var(--disp)}
.kv div b small{font-size:.55em;color:var(--mute);font-weight:500;margin-left:3px}
.kv div b.txt{font:600 19px/1.35 var(--disp);white-space:nowrap}
.kv div span em{font-style:normal}
/* Auto: Reifen von oben, Temperaturen von der Seite. Klassen am Kasten: d0-d5 Tuer/Klappe offen (Bits wie KpState.doors),
   lk/ul Schloss, b1/b2 Blinker, chg laedt. Farben --cm Motor, --ci Innen, --ca Akku, --co Aussen,
   --lm/--li/--la/--lo Fuellstand der Thermometer (Symbol #tm) */
.autoc{--ln:#aeb8c4;--of:#ffe04a;position:relative;overflow:hidden;background:linear-gradient(160deg,rgba(255,255,255,.035),rgba(0,0,0,.25)),repeating-linear-gradient(45deg,#1b1e22 0 6px,#16191c 6px 12px),repeating-linear-gradient(-45deg,rgba(255,255,255,.025) 0 6px,transparent 6px 12px)}
.autoc .ah{display:flex;flex-wrap:wrap;align-items:center;gap:6px 18px}.autoc .ah h2{margin:0}
.autoc .ah b{font:600 22px var(--disp);margin-left:auto}.autoc .ah b small{font-size:.65em;color:var(--mute);font-weight:500;margin-left:3px}
.lkt{flex:1 1 140px;min-width:0;font-size:14px;color:var(--mute)}#lkw{display:flex;align-items:center;gap:7px}#lkw[hidden]{display:none}.lkt svg{width:20px;height:20px;overflow:visible;flex:none}
.lkt .sh{transition:transform .35s;transform-origin:15.5px 11px}.ul .lkt .sh{transform:rotate(38deg)}.lkt svg{color:#5fdc94}.ul .lkt svg{color:var(--of)}
.op .lkt{color:var(--of)}
.av{display:grid;grid-template-columns:1fr 1.12fr;gap:20px 34px;align-items:center;margin-top:12px}
.tv{display:grid;grid-template-columns:1fr auto 1fr;gap:0 16px;align-items:center}
.tv .c{display:flex;flex-direction:column;justify-content:space-between;height:286px;padding:22px 0;box-sizing:border-box}
.tv .c.r{text-align:right}.tv span{display:block;white-space:nowrap;color:var(--mute);font-size:13px}.tv .tt{font:600 19px/1.3 var(--disp);color:var(--text)}.tt small{font-size:.7em;color:var(--mute);font-weight:500;margin-left:3px}.tv b{display:block;font:600 28px/1.2 var(--disp);white-space:nowrap}.tv b small{font-size:.5em;color:var(--mute);font-weight:500;margin-left:3px}
.tv .lo b,.tv .lo .tw{color:var(--warn)}.tv .cr b,.tv .cr .tw{color:var(--crit)}.tv .tw:empty{display:none}
.wh{fill:var(--blue-hi);transition:fill .4s}.wh.na{fill:#5b6672}.wh.lo{fill:var(--warn)}.wh.cr{fill:var(--crit)}
.tv svg,.sv svg{overflow:visible}.tv svg{height:286px;width:auto;display:block}.sv svg{width:100%;height:auto;display:block}
.sv text{font-family:var(--disp)}
.lg{display:flex;flex-wrap:wrap;justify-content:space-between;gap:4px 18px;margin-top:12px}.lg span+span{white-space:nowrap}.tm{width:10px;height:19px;vertical-align:-5px;margin:0 6px 0 14px;overflow:visible}.tv .tt .tm{display:inline-block;width:10px;height:19px;margin:0 7px 0 0;vertical-align:-3px}
.mv{transition:transform .7s cubic-bezier(.3,.8,.3,1)}.mv .e,.mv.e{stroke:var(--ln);transition:stroke .4s}.in{opacity:0;transition:opacity .4s}
.t0{transform-origin:22px 108px}.d0 .t0{transform:rotate(62deg)}
.t1{transform-origin:138px 108px}.d1 .t1{transform:rotate(-62deg)}
.t2{transform-origin:21px 208px}.d2 .t2{transform:rotate(-62deg)}
.t3{transform-origin:139px 208px}.d3 .t3{transform:rotate(62deg)}
.t4{transform-origin:80px 88px}.d4 .t4{transform:scaleY(.5)}
.t5{transform-origin:80px 240px}.d5 .t5{transform:scaleY(1.42)}
.s1{transform-origin:122px 118px}.d1 .s1{transform:skewY(13deg) scaleX(.42)}
.s3{transform-origin:283px 118px}.d3 .s3{transform:skewY(-13deg) scaleX(.42)}
.s4{transform-origin:88px 113px}.d4 .s4{transform:rotate(46deg)}
.s5{transform-origin:331px 85px}.d5 .s5{transform:rotate(-70deg)}
.d0 .t0 .e,.d1 .t1 .e,.d2 .t2 .e,.d3 .t3 .e,.d4 .t4 .e,.d5 .t5 .e,.d1 .s1 .e,.d3 .s3 .e,.d4 .s4 .e,.d5 .s5 .e{stroke:var(--of)}
.d0 .i0,.d1 .i1,.d2 .i2,.d3 .i3,.d4 .i4,.d5 .i5{opacity:1}
.bl{opacity:0}.b1 .bl{animation:bl .7s ease-out 1}.b2 .bl{animation:bl .55s ease-out 2}
@keyframes bl{0%,100%{opacity:0}30%,60%{opacity:1}}
.autoc.chg{--ln:#5fdc94;border-color:color-mix(in srgb,var(--chg) 45%,var(--line));box-shadow:0 0 0 1px color-mix(in srgb,var(--chg) 18%,transparent),0 18px 60px -30px var(--chg)}
.autoc.chg .body{filter:drop-shadow(0 0 7px rgba(47,179,107,.75))}.plug{opacity:0;transition:opacity .5s}.chg .plug{opacity:1}
.cb{fill:#2a3038}.cell{fill:var(--ca)}.cell,.pk{transition:fill .6s,stroke .6s}.chg .cell{fill:#5fdc94;animation:cell 1.6s ease-in-out infinite}.chg .pk{stroke:#5fdc94}.chg .nx{animation:nx 1.6s ease-in-out infinite}
@keyframes cell{0%,100%{opacity:.72}50%{opacity:1}}@keyframes nx{0%,100%{fill:#2a3038}50%{fill:#5fdc94}}
@media(max-width:760px){.op .lkt{order:3;flex-basis:100%}.av{grid-template-columns:minmax(0,1fr)}.tv{gap:0 10px}.tv b{font-size:25px}.tv svg{height:262px}.tv .c{height:262px;padding:10px 0}}
@media(prefers-reduced-motion:reduce){.chg .cell,.chg .nx,.b1 .bl,.b2 .bl{animation:none}.mv,.in,.lkt .sh{transition:none}}
/* Batterie */
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.grid2 .card{margin:0}
.metric{display:flex;justify-content:space-between;align-items:baseline;gap:10px}
.metric b{font:600 30px/1.1 var(--disp)}.metric b small{font-size:.5em;color:var(--mute);font-weight:500;margin-left:3px}
.hbar{position:relative;height:10px;border-radius:5px;background:#2a3038;margin:12px 0 8px;overflow:hidden}
.hbar i{position:absolute;top:0;bottom:0;left:0;width:0;border-radius:5px;background:var(--blue);transition:width .8s,left .8s,background .8s}
.hbar .zone{position:absolute;top:0;bottom:0;background:color-mix(in srgb,var(--blue) 20%,transparent)}
.hbar .mark{position:absolute;top:-2px;bottom:-2px;width:3px;border-radius:2px;background:var(--text);transition:left .8s}
.scale{display:flex;justify-content:space-between;font-size:11.5px;color:var(--faint)}
/* Verlauf */
.chart{width:100%;height:190px;display:block}
.chart .grid line{stroke:var(--line);stroke-width:1}
.chart text{fill:var(--faint);font-size:11px;font-family:var(--body)}
.legend{display:flex;flex-wrap:wrap;gap:4px 18px;font-size:13px;color:var(--mute);margin-top:6px}.legend span{white-space:nowrap}
.legend i{display:inline-block;width:14px;height:3px;border-radius:2px;margin-right:6px;vertical-align:middle}
.empty{color:var(--mute);font-size:14px;padding:28px 0;text-align:center}
.legend i.sq{height:8px;width:12px}
/* Fadenkreuz mit Werten (Maus oder Finger) */
.cw{position:relative;touch-action:pan-y;cursor:crosshair}
.hv{display:none;position:absolute;inset:0;pointer-events:none}
.hv .vl{position:absolute;top:0;bottom:16px;width:1px;background:var(--text);opacity:.45}
.hv .dt{position:absolute;width:10px;height:10px;margin:-5px 0 0 -5px;border-radius:50%;border:2px solid var(--panel)}
.hv .d1{background:var(--blue-hi)}.hv .d2{background:var(--mute)}
.hv .tip{position:absolute;top:4px;display:grid;gap:2px;padding:8px 11px;border-radius:10px;border:1px solid var(--line);
 background:color-mix(in srgb,var(--panel2) 95%,transparent);box-shadow:0 10px 28px rgba(0,0,0,.4);font-size:12.5px;color:var(--mute);white-space:nowrap}
.hv .tip b{font:600 14px var(--disp);color:var(--text);margin-bottom:2px}.hv .tip em{font-style:normal;color:var(--text)}
.hv .tip i{display:inline-block;width:10px;height:3px;border-radius:2px;margin-right:7px;vertical-align:middle}
/* CAN-Bus aktiv: Band unter dem Verlauf */
.canbar{position:relative;height:8px;border-radius:4px;background:#2a3038;margin:4px 0 2px;overflow:hidden}
.canbar i{position:absolute;top:0;bottom:0;background:var(--can)}
details.card summary{cursor:pointer;font:600 17px var(--disp);list-style:none}
details.card summary::-webkit-details-marker{display:none}
details.card summary:after{content:'+';float:right;color:var(--mute)}details[open].card summary:after{content:'–'}
details table{margin-top:10px}
@media(max-width:760px){.hero{grid-template-columns:1fr;padding:22px}.grid2{grid-template-columns:1fr}.power{grid-template-columns:1fr}}
</style>
<div class='chips'>
 <span class='chip' id='pa'><i></i><span>--</span></span><span class='chip' id='pc'><i></i><span>CAN</span></span>
 <span class='chip' id='pw'><i></i><span>{{wifi}}</span></span><span class='chip' id='pm'><i></i><span>MQTT</span></span>
 <span class='chip' id='pd'><i></i><span>Display</span></span><span class='chip' id='pk' hidden><i></i><span>K-CAN</span></span><span class='acts'><span class='live' id='age'>{{connecting}}</span><button class='rbtn lv' id='lb' onclick='live()' title='{{live_tip}}'><i></i><span>{{live_btn}}</span></button><button class='rbtn' id='rb' onclick='refr()'><i></i><span>{{refresh}}</span></button></span>
</div>
<section class='hero' id='hero'>
 <div>
  <div class='lbl'>{{soc}}</div>
  <div class='soc'><i class='est' id='socx' title='{{soc_est}}'>≈</i><span id='soc'>--</span><small>%</small></div>
  <div class='segs' id='segs'></div>
  <div class='flow' aria-hidden='true'></div>
  <div class='state' id='state'>&nbsp;</div>
 </div>
 <div class='range'>
  <div class='lbl'>{{range_max}}</div>
  <div class='big'><span id='rw'>--</span><small>km</small></div>
  <div class='modes'>
   <div class='mode' id='m0'><span>Comfort</span><div class='mbar'><i></i></div><span>--</span></div>
   <div class='mode' id='m1'><span>ECO PRO</span><div class='mbar'><i></i></div><span>--</span></div>
   <div class='mode' id='m2'><span>ECO PRO+</span><div class='mbar'><i></i></div><span>--</span></div>
  </div>
  <div class='out' id='out'>&nbsp;</div>
 </div>
</section>
<section class='card'>
 <div class='power'>
  <div><div class='lbl'>{{power}}</div><div class='pval'><span id='pv'>--</span><small>kW</small></div></div>
  <div class='pdir' id='pdir'>&nbsp;</div>
  <div class='meter' id='meter'><div class='fill' id='pfill'></div><div class='zero'></div></div>
  <div class='ticks' id='ticks'></div>
  <div class='zones'><span>{{zone_charge}}</span><span>{{zone_drive}}</span></div>
 </div>
</section>
<section class='card rc' id='rc' hidden>
 <div class='rch'><h2>{{rc_title}}</h2><span class='chip' id='rcm'><i></i><span>--</span></span></div>
 <div class='kv rcs'>
  <div><span>{{rc_lock}}</span><b class='txt' id='rc_l'>--</b></div>
  <div><span>{{rc_doors}}</span><b class='txt' id='rc_d'>--</b></div>
  <div><span>{{rc_clim}}</span><b class='txt' id='rc_k'>--</b></div>
 </div>
 <div class='rcb'><button data-c='klimatisieren'>{{rc_b_clim}}</button><button data-c='verriegeln'>{{rc_b_lock}}</button><button data-c='entriegeln'>{{rc_b_unlock}}</button><button data-c='lichthupe'>{{rc_b_flash}}</button></div>
 <div class='sub' id='rc_r' role='status'>&nbsp;</div>
</section>
<section class='card charge' id='chg'>
 <h2 id='c_h'>{{ac_charging}}</h2>
 <div class='kv'>
  <div><span>{{power}}</span><b id='c_p'>--<small>kW</small></b></div>
  <div><span>{{ac_volt}} <em id='c_ul'>({{phase1}})</em></span><b id='c_u'>--<small>V</small></b></div>
  <div><span>{{ac_curr}} <em id='c_il'>({{phase1}})</em></span><b id='c_i'>--<small>A</small></b></div>
  <div><span>{{chg_end}}</span><b id='c_e'>--</b><span id='c_r'></span></div>
  <div class='aco'><span>{{wallbox}}</span><b id='c_w'>--<small>A</small></b></div>
  <div class='aco'><span>{{grid}}</span><b id='c_hz'>--<small>Hz</small></b></div>
 </div>
</section>
<section class='card autoc' id='car'>
 <div class='ah'><h2>{{car}}</h2><span class='lkt'><span id='lkw' hidden><svg viewBox='0 0 24 24' aria-hidden='true' fill='none' stroke='currentColor' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'><path class='sh' d='M8.5 11V8a3.5 3.5 0 0 1 7 0v3'/><path d='M6 11h12v9H6z'/></svg><span id='lkx'></span></span></span><b id='odo' title='{{odometer}}'>--<small>km</small></b></div>
 <div class='av'>
  <div class='tv'><div class='c'><div id='ty0'><span>{{t_fl}}</span><b>--<small>bar</small></b><span>&nbsp;</span><span class='tt'>&nbsp;</span><span class='tw'></span></div><div id='ty2'><span>{{t_rl}}</span><b>--<small>bar</small></b><span>&nbsp;</span><span class='tt'>&nbsp;</span><span class='tw'></span></div></div>
<svg viewBox='0 0 160 296' aria-hidden='true'><g class='body'><rect x='3' y='42' width='15' height='54' rx='6' class='wh na' id='w0'/><rect x='142' y='42' width='15' height='54' rx='6' class='wh na' id='w1'/><rect x='3' y='216' width='15' height='54' rx='6' class='wh na' id='w2'/><rect x='142' y='216' width='15' height='54' rx='6' class='wh na' id='w3'/>
<path d='M80 5C108 5 127 13 132 33C137 57 139 92 139 130V232C139 262 134 279 123 287C110 295 50 295 37 287C26 279 21 262 21 232V130C21 92 23 57 28 33C33 13 52 5 80 5Z' fill='#1a1f25' stroke='var(--ln)' stroke-width='2'/></g>
<g class='in i4'><path d='M42 18C58 11 102 11 118 18L120 86C96 76 64 76 40 86Z' fill='#050607'/><rect x='58' y='24' width='44' height='26' rx='5' fill='none' stroke='#5b6672' stroke-width='1.5'/></g>
<g class='mv t4'><path class='e' d='M41 18C58 10 102 10 119 18C122 38 123 62 121 86C96 76 64 76 39 86C37 62 38 38 41 18Z' fill='#101316' stroke-width='1.3'/></g>
<path d='M29 40C36 29 44 24 56 22L50 34C42 36 35 42 31 52ZM131 40C124 29 116 24 104 22L110 34C118 36 125 42 129 52Z' fill='#dfe6ee'/>
<path d='M38 98C60 83 100 83 122 98L113 132C94 124 66 124 47 132Z' fill='#26303a' stroke='var(--ln)' stroke-width='1.4'/>
<path d='M47 138C68 131 92 131 113 138V232C92 238 68 238 47 232Z' fill='#101316' stroke='#4a545f' stroke-width='1.2'/>
<path d='M33 106L40 136V206M40 164H22M127 106L120 136V206M120 164H138M40 206V238M120 206V238' fill='none' stroke='#5b6672' stroke-width='1.3'/>
<g class='in i0'><path d='M23 110V163H39V136L32 108Z' fill='#050607'/></g><g class='in i1'><path d='M137 110V163H121V136L128 108Z' fill='#050607'/></g>
<g class='in i2'><path d='M22 165V206H39V165Z' fill='#050607'/></g><g class='in i3'><path d='M138 165V206H121V165Z' fill='#050607'/></g>
<g class='mv t0'><path class='e' d='M21 107L8 112V121L21 119' fill='#1a1f25' stroke-width='1.6' stroke-linejoin='round'/><path class='e' d='M22 108V163' stroke-width='5' stroke-linecap='round'/><path d='M22 110V161' stroke='#1a1f25' stroke-width='1.6'/></g><g class='mv t1'><path class='e' d='M139 107L152 112V121L139 119' fill='#1a1f25' stroke-width='1.6' stroke-linejoin='round'/><path class='e' d='M138 108V163' stroke-width='5' stroke-linecap='round'/><path d='M138 110V161' stroke='#1a1f25' stroke-width='1.6'/></g><g class='mv t2'><path class='e' d='M21 166V208' stroke-width='5' stroke-linecap='round'/><path d='M21 168V206' stroke='#1a1f25' stroke-width='1.6'/></g><g class='mv t3'><path class='e' d='M139 166V208' stroke-width='5' stroke-linecap='round'/><path d='M139 168V206' stroke='#1a1f25' stroke-width='1.6'/></g>
<g class='in i5'><path d='M44 242C67 248 93 248 116 242L125 282C104 289 56 289 35 282Z' fill='#050607'/></g>
<g class='mv t5'><path class='e' d='M45 240C67 246 93 246 115 240L124 281C104 288 56 288 36 281Z' fill='#26303a' fill-opacity='.92' stroke-width='1.5'/><path d='M33 270C34 276 38 280 45 281M127 270C126 276 122 280 115 281' fill='none' stroke='#e5484d' stroke-width='3' stroke-linecap='round'/></g>
<circle class='bl' cx='30' cy='34' r='7' fill='#ffb02e'/><circle class='bl' cx='130' cy='34' r='7' fill='#ffb02e'/><circle class='bl' cx='32' cy='278' r='7' fill='#ffb02e'/><circle class='bl' cx='128' cy='278' r='7' fill='#ffb02e'/></svg>
  <div class='c r'><div id='ty1'><span>{{t_fr}}</span><b>--<small>bar</small></b><span>&nbsp;</span><span class='tt'>&nbsp;</span><span class='tw'></span></div><div id='ty3'><span>{{t_rr}}</span><b>--<small>bar</small></b><span>&nbsp;</span><span class='tt'>&nbsp;</span><span class='tw'></span></div></div></div>
  <div class='sv'>
<svg viewBox='0 0 390 284'>
<path d='M6 211H384' stroke='#3a424c' stroke-width='1.5'/>
<g transform='translate(390 0) scale(-1 1)'><g class='body'><path d='M33 188C25 187 23 180 23 170C22 152 24 140 34 132C48 122 66 117 88 113C106 98 126 84 150 74C178 65 246 63 300 71C314 74 326 79 331 85C340 100 350 116 355 130C359 144 360 160 358 176C357 184 353 188 347 188H339C339 145 271 145 271 188H122C122 145 54 145 54 188Z' fill='#1a1f25'/>
<path class='in i4' d='M36 132C50 123 68 118 90 114L96 128C76 128 60 134 48 142Z' fill='#050607'/><path class='in i5' d='M329 86C339 101 349 117 354 131L338 134L318 90Z' fill='#050607'/>
<path d='M88 113C106 98 126 84 150 74C178 65 246 63 300 71C314 74 326 79 331 85M355 130C359 144 360 160 358 176C357 184 353 188 347 188H339C339 145 271 145 271 188H122C122 145 54 145 54 188H33C25 187 23 180 23 170C22 152 24 140 34 132' fill='none' stroke='var(--ln)' stroke-width='2' stroke-linejoin='round' stroke-linecap='round'/>
<g class='mv s4'><path class='e' d='M34 132C48 122 66 117 88 113' fill='none' stroke-width='3' stroke-linecap='round'/></g>
<g class='mv s5'><path class='e' d='M331 85C340 100 350 116 355 130' fill='none' stroke-width='3' stroke-linecap='round'/><path d='M348 122L353 133' stroke='#e5484d' stroke-width='4.5' stroke-linecap='round'/></g></g>
<path class='in i1' d='M101 117C117 102 135 90 154 82C172 77 190 76 206 76V151H128C121 141 112 128 101 117Z' fill='#050607'/><path class='in i3' d='M212 76C246 75 280 77 303 83C313 93 320 104 324 115L286 120L281 151H212Z' fill='#050607'/>
<g class='in i1'><path d='M163 150L160 118Q160 110 167 111L171 134L188 140V150Z' fill='#3a434d'/></g><g class='in i3'><path d='M250 150L252 118Q253 111 259 113L262 150Z' fill='#3a434d'/></g>
<path d='M27 146C34 140 44 137 54 137C50 146 40 151 26 152Z' fill='#dfe6ee'/>
<rect class='pk' x='128' y='153.5' width='133' height='26' rx='5' fill='#0c0e10' stroke='var(--ca)' stroke-width='1.6'/><g id='cells'></g>
<circle cx='88' cy='180' r='30' fill='#0c0e10' stroke='var(--ln)' stroke-width='2'/><circle cx='88' cy='180' r='20.5' fill='none' stroke='#6b7683' stroke-width='1.4'/><g class='sp'></g><circle cx='305' cy='180' r='30' fill='#0c0e10' stroke='var(--ln)' stroke-width='2'/><circle cx='305' cy='180' r='20.5' fill='none' stroke='#6b7683' stroke-width='1.4'/><g class='sp'></g>
<g class='mv s1'><path d='M99 116C116 101 134 89 154 81C172 76 190 75 207 75V121H99Z' fill='var(--ci)' fill-opacity='.2' stroke='var(--ci)' stroke-width='1.6' stroke-linejoin='round'/><path class='e' d='M103 121C114 130 122 141 128 151H208V121' fill='#1a1f25' stroke-width='1.3' stroke-linejoin='round'/><path d='M190 131H200' stroke='#8c96a3' stroke-width='2' stroke-linecap='round'/></g>
<g class='mv s3'><path d='M214 75C246 74 280 76 304 82C314 92 321 104 325 116L286 121H214Z' fill='var(--ci)' fill-opacity='.2' stroke='var(--ci)' stroke-width='1.6' stroke-linejoin='round'/><path class='e' d='M212 121H286C278 130 272 141 270 151H212Z' fill='#1a1f25' stroke-width='1.3' stroke-linejoin='round'/></g>
<g class='mo' fill='none' stroke='var(--cm)' stroke-linecap='round' stroke-linejoin='round'><path d='M294 142L289 149H321L316 142M298 118V112H312V118' fill='#0c0e10' stroke-width='1.8'/><circle cx='305' cy='131' r='16.5' fill='#0c0e10' stroke-width='1.8'/><circle cx='305' cy='131' r='11.6' stroke-width='4.4' stroke-dasharray='3.4 2.67' stroke-linecap='butt'/><circle cx='305' cy='131' r='6.2' stroke-width='1.5'/><circle cx='305' cy='131' r='2' fill='var(--cm)' stroke='none'/></g>
<g class='plug'><path d='M338 112C366 108 380 126 380 158V211' fill='none' stroke='#5fdc94' stroke-width='3.5' stroke-linecap='round'/><circle cx='338' cy='112' r='6' fill='#0c0e10' stroke='#5fdc94' stroke-width='3'/></g>
<circle class='bl' cx='32' cy='146' r='8' fill='#ffb02e'/><circle class='bl' cx='354' cy='142' r='8' fill='#ffb02e'/></g>
<path d='M196 48V72' fill='none' stroke='var(--ci)' stroke-width='1.4' stroke-dasharray='2 3'/><path d='M85 48V124' fill='none' stroke='var(--cm)' stroke-width='1.4' stroke-dasharray='2 3'/><path d='M196 182V234' fill='none' stroke='var(--ca)' stroke-width='1.4' stroke-dasharray='2 3'/>
<defs><g id='tm'><path d='M-2.6 1.6V-8A2.6 2.6 0 0 1 2.6 -8V1.6A4.4 4.4 0 1 1 -2.6 1.6Z' fill='#0c0e10' stroke='currentColor' stroke-width='1.3'/><circle cy='5.1' r='2.5' fill='currentColor'/><path d='M0 5V-7.6' pathLength='1' fill='none' stroke='currentColor' stroke-width='2.2' style='stroke-dasharray:var(--l,.3) 2'/></g></defs><use href='#tm' x='8' y='11' style='color:var(--cm);--l:var(--lm)'/><text x='21' y='16' font-size='15' fill='#8c96a3'>{{motor_t}}</text><text x='5' y='43' font-size='27' font-weight='600' fill='#e9edf2'><tspan id='x_m'>--</tspan><tspan font-size='15' font-weight='500' fill='#8c96a3'> °C</tspan></text><use href='#tm' x='150' y='11' style='color:var(--ci);--l:var(--li)'/><text x='163' y='16' font-size='15' fill='#8c96a3'>{{inside}}</text><text x='147' y='43' font-size='27' font-weight='600' fill='#e9edf2'><tspan id='x_i'>--</tspan><tspan font-size='15' font-weight='500' fill='#8c96a3'> °C</tspan></text><use href='#tm' x='284' y='11' style='color:var(--co);--l:var(--lo)'/><text x='297' y='16' font-size='15' fill='#8c96a3'>{{outside}}</text><text x='281' y='43' font-size='27' font-weight='600' fill='#e9edf2'><tspan id='x_o'>--</tspan><tspan font-size='15' font-weight='500' fill='#8c96a3'> °C</tspan></text><use href='#tm' x='118' y='245' style='color:var(--ca);--l:var(--la)'/><text x='131' y='250' font-size='15' fill='#8c96a3'>{{battery_s}}</text><text x='115' y='277' font-size='27' font-weight='600' fill='#e9edf2'><tspan id='x_a'>--</tspan><tspan font-size='15' font-weight='500' fill='#8c96a3'> °C</tspan></text>
<text x='214' y='277' font-size='14' fill='#8c96a3' id='x_s'></text></svg>
  </div>
 </div>
 <div class='sub lg'><span id='s_ty'>&nbsp;</span><span><svg class='tm' viewBox='-6 -12 12 23' style='color:#6FB7FF;--l:.3'><use href='#tm'/></svg>{{tl_1}}<svg class='tm' viewBox='-6 -12 12 23' style='color:#5fdc94;--l:.52'><use href='#tm'/></svg>{{tl_2}}<svg class='tm' viewBox='-6 -12 12 23' style='color:#f2a33a;--l:.76'><use href='#tm'/></svg>{{tl_3}}<svg class='tm' viewBox='-6 -12 12 23' style='color:#f05a5f;--l:1'><use href='#tm'/></svg>{{tl_4}}</span></div>
</section>
<div class='grid2'>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{soh_long}}</span><b id='soh'>--<small>%</small></b></div>
  <div class='hbar'><i id='b_soh'></i></div>
  <div class='sub' id='s_soh'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{capacity}}</span><b id='cap'>--<small>Ah</small></b></div>
  <div class='hbar'><i id='b_cap'></i></div>
  <div class='sub' id='s_cap'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{temps}}</span>
   <div class='temps'><b><span>{{battery_s}}</span><em id='tmp'>--</em><small>°C</small></b><b><span>{{outside}}</span><em id='otmp'>--</em><small>°C</small></b></div></div>
  <div class='hbar'><span class='zone' style='left:41.7%;width:33.3%'></span><i id='b_tmp'></i><span class='omark' id='m_out' style='display:none'></span></div>
  <div class='scale'><span>-10</span><span>15</span><span>35</span><span>50 °C</span></div>
  <div class='sub' id='s_tmp'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{cell_v}}</span><b id='cel'>--<small>V</small></b></div>
  <div class='hbar'><i id='b_cel'></i></div>
  <div class='scale'><span>0 mV</span><span>50 mV</span></div>
  <div class='sub' id='s_cel'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{soc_hv}}</span><b id='shv'>--<small>%</small></b></div>
  <div class='hbar'><span class='zone' id='z_win'></span><span class='mark' id='k_shv'></span></div>
  <div class='sub' id='s_shv'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='kv'>
   <div><span>{{hv_volt}}</span><b id='t_u'>--<small>V</small></b></div>
   <div><span>{{hv_curr}}</span><b id='t_i'>--<small>A</small></b></div>
   <div><span>{{v12}}</span><b id='t_b'>--<small>V</small></b></div>
  </div>
 </section>
 <section class='card'>
  <div class='metric'><span class='lbl'>{{aging}}</span><b id='agf'>--<small>%</small></b></div>
  <div class='hbar'><i id='b_agf'></i></div>
  <div class='sub' id='s_agf'>&nbsp;</div>
 </section>
 <section class='card'>
  <div class='kv'>
   <div><span>{{aux}}</span><b id='aux'>--<small>kW</small></b></div>
   <div><span>{{cons_trip}}</span><b id='c_t'>--<small>kWh/100 km</small></b></div>
   <div><span>{{cons_reset}}</span><b id='c_r2'>--<small>kWh/100 km</small></b></div>
   <div><span>{{cons_range}}</span><b id='c_b'>--<small>kWh/100 km</small></b></div>
  </div>
 </section>
</div>
<section class='card'>
 <h2>{{history}}</h2>
 <div class='cw' id='cw1'><svg class='chart' id='chart' viewBox='0 0 1000 190' preserveAspectRatio='none' role='img' aria-label='{{history}}'></svg>
  <div class='hv'><span class='vl'></span><span class='dt d1'></span><span class='dt d2'></span><div class='tip'></div></div></div>
 <div class='canbar' id='canbar' title='{{can_act}}'></div>
 <div class='legend'><span><i style='background:var(--blue-hi)'></i>{{soc}}</span><span><i style='background:var(--mute)'></i>{{power}}</span><span><i class='sq' style='background:var(--can)'></i>{{can_act}}</span></div>
</section>
<section class='card'>
 <h2>{{soh_hist}}</h2>
 <div class='cw' id='cw2'><svg class='chart' id='schart' viewBox='0 0 1000 190' preserveAspectRatio='none' role='img' aria-label='{{soh_hist}}'></svg>
  <div class='hv'><span class='vl'></span><span class='dt d1'></span><span class='dt d2'></span><div class='tip'></div></div></div>
 <div class='legend'><span><i style='background:var(--blue-hi)'></i>SOH</span><span><i style='background:var(--mute)'></i><em id='s_capl' style='font-style:normal'>{{cap_pct}}</em></span></div>
</section>
<details class='card'><summary>{{system}}</summary><table>
 <tr><td>Firmware</td><td id='y_fw'>--</td></tr><tr><td>{{sys_disp}}</td><td id='y_dv'>--</td></tr><tr id='y_kr' hidden><td>{{sys_kcan}}</td><td id='y_kv'>--</td></tr><tr><td>{{home_wifi}}</td><td id='y_w'>--</td></tr>
 <tr><td>Hotspot</td><td id='y_ap'>--</td></tr><tr><td>MQTT</td><td id='y_m'>--</td></tr>
 <tr><td>{{last_resp}}</td><td id='y_l'>--</td></tr><tr><td>{{energy}}</td><td id='y_e'>--</td></tr>
 <tr><td>{{free_mem}}</td><td id='y_h'>--</td></tr><tr><td>{{uptime}}</td><td id='y_up'>--</td></tr>
 <tr><td>{{last_sleep}}</td><td id='y_ls'>--</td></tr>
</table></details>
<script>
const $=i=>document.getElementById(i),DEC='{{dec}}',LANG=document.documentElement.lang;let last=0;
const PMIN=-50,PMAX=125,Z=-PMIN/(PMAX-PMIN)*100;
function f(v,d){return v==null?'--':Number(v).toFixed(d).replace('.',DEC)}
function agoT(x){return '{{ago}}'.replace('%s',x)}
function ago(ms){if(ms==null)return'{{never}}';const s=Math.round(ms/1000);return s<5?'{{just_now}}':agoT(s<120?s+' s':s<7200?Math.round(s/60)+' min':Math.round(s/3600)+' h')}
function dur(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+' d ':'')+(d||h?h+' h ':'')+m+' min'}
function chip(id,t,c){const e=$(id);e.className='chip '+c;e.lastChild.textContent=t}
function num(id,v,d){const e=$(id);e.firstChild.nodeValue=f(v,d)}
function bar(id,frac,col){const e=$(id);e.style.width=Math.max(0,Math.min(100,frac*100))+'%';if(col)e.style.background=col}
function hc(p){return p<70?'var(--crit)':p<80?'var(--warn)':'var(--blue)'}
const segs=$('segs');for(let i=0;i<20;i++)segs.appendChild(document.createElement('b'));
const tk=$('ticks');[-50,0,25,50,75,100,125].forEach(v=>{const s=document.createElement('span');s.style.left=((v-PMIN)/(PMAX-PMIN)*100)+'%';s.textContent=Math.abs(v);tk.appendChild(s)});
$('meter').style.setProperty('--z',Z+'%');
// Auto-Karte: Reifen, Temperaturen, Tueren, Klappen und Schloss
const W4=['vl','vr','hl','hr'];let LCK=0;
$('cells').innerHTML=Array.from({length:8},(x,i)=>['cb','cell'].map(c=>`<rect class='${c}' style='animation-delay:${i*.12}s' x='${243.8-i*15.9}' y='158' width='13' height='17' rx='2.5'/>`).join('')).join('');
document.querySelectorAll('.sp').forEach((e,n)=>{const x=n?305:88;e.innerHTML=[0,1,2,3,4].map(i=>{const a=i*Math.PI*.4-1.57,p=(r,w)=>(x+r*Math.cos(w)).toFixed(1)+' '+(180+r*Math.sin(w)).toFixed(1);
 return `<path d='M${p(5,a)}L${p(20,a+.18)}' stroke='#6b7683' stroke-width='2'/>`}).join('')});
// Farben: unter 10 Grad blau, bis 40 gruen, bis 80 orange, darueber rot, ohne Wert grau
const tcol=t=>t==null?'#5b6672':t<10?'#6FB7FF':t<=40?'#5fdc94':t<=80?'#f2a33a':'#f05a5f';
// Fuellstand der Thermometer: je Farbe eine Stufe, wie in der Legende
const tlev=t=>t==null?0:t<10?.3:t<=40?.52:t<=80?.76:1;
function carUpd(d,v,ch){const c=$('car'),k=d.kc||{},m1=v.motortemp_1,m2=v.motortemp_2,tm=m1==null?m2:m2==null?m1:Math.max(m1,m2),ta=v.temp_avg;
 $('odo').firstChild.nodeValue=v.kilometerstand==null?'--':Math.round(v.kilometerstand).toLocaleString(LANG);
 $('x_m').textContent=m1==null&&m2==null?'--':f(m1,0)+' / '+f(m2,0);$('x_i').textContent=f(v.innentemp,0);$('x_o').textContent=f(v.aussentemp,1);$('x_a').textContent=f(ta,1);
 $('x_s').textContent=ta==null?'':ta<10?'{{cold}}':ta<=40?'{{tb_ok}}':ta<=80?'{{tb_warm}}':'{{tb_hot}}';
 [['--cm',tm],['--ci',v.innentemp],['--co',v.aussentemp],['--ca',ta]].forEach(x=>{c.style.setProperty(x[0],tcol(x[1]));c.style.setProperty(x[0].replace('c','l'),tlev(x[1]))});
 // Akkuzellen = Ladezustand (je 12,5 %, gefuellt von hinten nach vorne; die Zeichnung ist gespiegelt)
 {const n=v.soc==null?0:Math.max(.2,v.soc/12.5),q=$('cells').children;for(let i=0;i<8;i++){const p=Math.max(0,Math.min(1,n-i)),e=q[2*i+1];e.setAttribute('width',p*13);e.setAttribute('x',243.8-i*15.9+13*(1-p));q[2*i].classList.toggle('nx',p<1&&n>=i&&v.soc!=null)}}
 // Reifen: Druck gegen Solldruck (gelb ab 0,2 bar darunter, rot ab 0,4 bar)
 let bat=null;W4.forEach((w,i)=>{const e=$('ty'+i),p=v['reifen_'+w],s=v['reifen_soll_'+w],t=v['reifentemp_'+w],b=v['reifensensor_'+w],q=e.children;
  const x=p!=null&&s!=null?p-s:0,z=x<=-0.4?'cr':x<=-0.2?'lo':'';e.className=z;$('w'+i).setAttribute('class','wh '+(p==null?'na':z));
  q[1].firstChild.nodeValue=f(p,2);q[2].textContent=s!=null?'{{t_set}} '+f(s,2):'\u00a0';q[3].innerHTML=t!=null?`<svg class='tm' viewBox='-6 -12 12 23' style='color:${tcol(t)};--l:${tlev(t)}'><use href='#tm'/></svg>`+f(t,0)+'<small>°C</small>':'&nbsp;';q[4].textContent=z?'{{t_low}}':'';
  if(b!=null)bat=bat==null?b:Math.min(bat,b)});
 $('s_ty').textContent=!W4.some(w=>v['reifen_'+w]!=null)?'{{t_nodata}}':bat==null?'':'{{t_bat}}'.replace('%s',Math.round(bat));
 // Tueren und Schloss nur mit erreichbarem K-CAN-Modul: ein alter Stand waere irrefuehrend
 const on=k.p&&k.on,dr=on&&k.d!=null?k.d:0,l=on?k.l||0:0,N=['{{cd_fl}}','{{cd_fr}}','{{cd_rl}}','{{cd_rr}}','{{rd_hood}}','{{rd_trunk}}'];
 for(let i=0;i<6;i++)c.classList.toggle('d'+i,!!(dr&1<<i));
 c.classList.toggle('op',!!dr);c.classList.toggle('lk',l==1);c.classList.toggle('ul',l>1);c.classList.toggle('chg',ch);
 const t=[];if(l)t.push(['','{{rc_locked}}','{{rc_unlocked}}','{{rc_driver}}'][l]);if(on&&k.d!=null)t.push(dr?'{{c_open}} '+N.filter((x,i)=>dr&1<<i).join(', '):'{{rc_closed}}');
 $('lkw').hidden=!t.length;$('lkw').firstElementChild.style.display=l?'':'none';$('lkx').textContent=t.join(', ');
 // Blinker nur beim Wechsel: verriegelt 1x, entriegelt 2x
 if(l&&LCK&&(l==1)!=(LCK==1)){const b=l==1?'b1':'b2';c.classList.remove('b1','b2');void c.offsetWidth;c.classList.add(b);setTimeout(()=>c.classList.remove(b),1500)}
 LCK=l||LCK}
function upd(d){last=Date.now();const v=d.v;if(d.live!=null){LEND=d.live>0?Date.now()+d.live*1000:0;lshow()}if(d.nom&&d.nom!=NOM){NOM=d.nom;if(SH)schart(SH)}
 chip('pa','{{car}} '+d.mode,d.awake?'ok':'');
 chip('pc',d.resp?'{{can_ok}}':d.busc==0?'{{can_off}}':'{{can_quiet}}',d.resp?'ok':d.busc==3?'bad':'');
 chip('pw',d.sta?'{{wifi}} '+d.rssi+' dBm':'{{wifi_disc}}',d.sta?'ok':'');
 chip('pm','MQTT '+d.mqtt,d.mq==1?'ok':d.mq==0?'':'mid');
 chip('pd',d.disp?'{{disp_conn}}':'Display',d.disp?'ok':'');
 {const k=d.kc||{};$('pk').hidden=!k.p;if(k.p)chip('pk',k.on?'{{kc_chip_on}}':'{{kc_chip_off}}',k.on?'ok':'bad')}
 // Ladezustand + Segmente
 const s=v.soc;num('soc',s,1);$('soc').parentNode.classList.toggle('e',!!d.socest);const n=s==null?0:s/5;
 [...segs.children].forEach((b,i)=>{b.className='';b.style.removeProperty('--p');
  const cls=s<15?'cr':s<30?'lo':'f';if(i+1<=n)b.className=cls;else if(i<n){b.className='edge';b.style.setProperty('--p',((n-i)*100)+'%')}
  if(i==Math.floor(n))b.classList.add('next')});
 const ch=d.chg||(v.ac_spannung>0&&v.ac_strom>0);$('hero').classList.toggle('chg',!!ch);
 const r=d.chgend==null?v.restladezeit:(d.chgend>=0?Math.round(d.chgend/60):0);let end='';if(ch&&r>0)end=new Date(Date.now()+r*60000).toLocaleTimeString(LANG,{hour:'2-digit',minute:'2-digit'});
 $('state').innerHTML=ch?'{{charging_with}}'.replace('%s','<b>'+f(v.ac_leistung>0?v.ac_leistung:v.leistung,1)+' kW</b>')+(end?' – '+'{{done_at}}'.replace('%s','<b>'+end+'</b>'):''):(d.awake?'&nbsp;':'{{car_sleeps}}');
 if(d.socest)$('state').innerHTML+=" <span style='color:var(--mute)'>· {{soc_est}}</span>";
 // Reichweite: gross die maximale Reichweite (ECO PRO+), darunter alle Fahrmodi
 const md=[v.reichweite_comfort,v.reichweite_ecopro,v.reichweite_ecoproplus],ok=md.filter(x=>x!=null),mx=Math.max(1,...ok);
 const rw=v.reichweite??(ok.length?Math.max(...ok):null),rk=v.reichweite_kombi;
 $('rw').textContent=rw==null?'--':Math.round(rw);
 md.forEach((x,i)=>{const e=$('m'+i);e.lastElementChild.textContent=x==null?'--':Math.round(x);e.querySelector('i').style.width=(x==null?0:x/mx*100)+'%';
  e.classList.toggle('cur',x!=null&&rw!=null&&Math.round(x)==Math.round(rw))});
 $('out').innerHTML=rk==null||rw==null||Math.round(rk)==Math.round(rw)?'&nbsp;':'{{in_cluster}}'.replace('%s','<b>'+Math.round(rk)+'</b>');
 // Leistung: positiv = in den Akku
 const p=v.leistung,pf=$('pfill');
 if(p!=null){num('pv',Math.abs(p),Math.abs(p)<10?2:1);const x=Math.max(PMIN,Math.min(PMAX,-p));
  const a=(Math.min(x,0)-PMIN)/(PMAX-PMIN)*100,b=(Math.max(x,0)-PMIN)/(PMAX-PMIN)*100;pf.style.left=a+'%';pf.style.width=(b-a)+'%';
  pf.style.background=p>0.05?(ch?'var(--chg-hi)':'var(--blue-hi)'):(-p>50?'var(--warn)':'var(--text)');
  $('pdir').textContent=p>0.05?'{{p_in}}':p<-0.05?'{{p_out}}':'{{p_none}}'}
 else{$('pv').firstChild.nodeValue='--';pf.style.width=0;$('pdir').innerHTML='&nbsp;'}
 // Laden
 $('chg').classList.toggle('on',!!ch);
 if(ch){num('c_p',v.ac_leistung,2);
  // Mehrphasig: Werte aller Phasen mit Spannung nebeneinander
  const ph=d.dc?[1]:[1,2,3].filter(k=>k==1||(v['ac_spannung_'+k]||0)>50),multi=ph.length>1,
   pv=(b,k,d)=>{const x=v[k==1?b:b+'_'+k];return x==null?'--':f(x,d)};
  $('c_u').firstChild.nodeValue=d.dc?f(v.spannung,0):ph.map(k=>pv('ac_spannung',k,0)).join(' / ');$('c_i').firstChild.nodeValue=d.dc?f(v.strom,1):ph.map(k=>pv('ac_strom',k,1)).join(' / ');
  ['c_u','c_i'].forEach(id=>{$(id).classList.toggle('txt',multi);$(id).parentNode.style.gridColumn=multi?'span 2':''});
  $('c_ul').textContent=$('c_il').textContent=d.dc?'':multi?'('+ph.map(k=>'L'+k).join('/')+')':'({{phase1}})';
  $('c_h').textContent=d.dc?'{{dc_charging}}':'{{ac_charging}}';document.querySelectorAll('.aco').forEach(e=>e.style.display=d.dc?'none':'');
  num('c_w',v.wallbox_strom>0?v.wallbox_strom:null,0);num('c_hz',v.netzfrequenz>0?v.netzfrequenz:null,2);
  $('c_e').textContent=end||'--';$('c_r').textContent=r>0?'{{left}}'.replace('%s',Math.floor(r/60)+' h '+String(r%60).padStart(2,'0')+' min'):''}
 rcUpd(d.kc||{});
 carUpd(d,v,!!ch);
 // Akku-Alterung (aus DFA0)
 {const a=v.alterungsfaktor;num('agf',a,1);if(a!=null)bar('b_agf',Math.min(1,a/100),'var(--blue)');
  const r=v.widerstand,lo=v.zell_soc_min,hi=v.zell_soc_max;let t=[];
  if(r!=null)t.push('{{resist}} '+f(r,3));
  if(lo!=null&&hi!=null)t.push('{{cell_soc}} '+f(lo,1)+'–'+f(hi,1)+' % ('+f(hi-lo,1)+' {{pts}})');
  $('s_agf').textContent=t.join(' · ')||'\u00a0'}
 // Verbrauch
 num('aux',v.nebenverbraucher,2);num('c_t',v.verbrauch_fahrt,1);num('c_r2',v.verbrauch_reset,1);num('c_b',v.verbrauch_reichweite,1);
 // Batterie
 num('soh',v.soh,0);if(v.soh!=null)bar('b_soh',v.soh/100,hc(v.soh));
 $('s_soh').textContent=v.soh==null?'':v.soh>=80?'{{soh_good}}':v.soh>=70?'{{soh_mid}}':'{{soh_low}}';
 const nom=d.nom||(v.kapazitaet>100?120:v.kapazitaet>65?94:60);num('cap',v.kapazitaet,1);
 if(v.kapazitaet!=null){const q=v.kapazitaet/nom;bar('b_cap',q,hc(q*100));
  $('s_cap').textContent='{{cap_of}}'.replace('%p',Math.round(q*100)).replace('%n',nom)+(v.kapazitaet_min!=null?' – {{cells}} '+f(v.kapazitaet_min,1)+'–'+f(v.kapazitaet_max,1)+' Ah':'')}
 $('tmp').textContent=v.temp_avg==null?'--':f(v.temp_avg,1);$('otmp').textContent=v.aussentemp==null?'--':f(v.aussentemp,1);
 {const L=t=>(Math.max(-10,Math.min(50,t))+10)/60*100,m=$('m_out');m.style.display=v.aussentemp==null?'none':'';if(v.aussentemp!=null)m.style.left=L(v.aussentemp)+'%'}
 if(v.temp_min!=null){const L=t=>(Math.max(-10,Math.min(50,t))+10)/60*100,e=$('b_tmp');e.style.left=L(v.temp_min)+'%';e.style.width=Math.max(1.2,L(v.temp_max)-L(v.temp_min))+'%';
  e.style.background=v.temp_max>45?'var(--crit)':(v.temp_max>35||v.temp_min<0)?'var(--warn)':'var(--blue)';
  $('s_tmp').innerHTML='{{battery_s}} min '+f(v.temp_min,1)+' / max '+f(v.temp_max,1)+' °C'+(v.temp_min<0?' – {{cold}}':'')+(v.aussentemp!=null?' &nbsp;<i class=ok></i>{{outside}}':'')}
 num('cel',v.zelle_avg!=null?v.zelle_avg:v.zelle_min,3);
 if(v.zelle_min!=null){const mv=Math.round((v.zelle_max-v.zelle_min)*1000);bar('b_cel',mv/50,mv>30?'var(--crit)':mv>15?'var(--warn)':'var(--blue)');
  $('s_cel').textContent=f(v.zelle_min,3)+' – '+f(v.zelle_max,3)+' V, {{spread}} '+mv+' mV'}
 num('shv',v.soc_hv,1);
 if(v.soc_min!=null){const z=$('z_win');z.style.left=v.soc_min+'%';z.style.width=(v.soc_max-v.soc_min)+'%';$('k_shv').style.left='calc('+(v.soc_hv||0)+'% - 1px)';
  $('s_shv').textContent='{{window}} '+f(v.soc_min,1)+' – '+f(v.soc_max,1)+' % ({{usable}})'}
 num('t_u',v.spannung,1);num('t_i',v.strom,2);num('t_b',d.vbat,1);
 // System
 $('y_fw').textContent=d.fw+', '+d.host;$('y_dv').textContent=d.dver||(d.disp?'{{sys_disp_old}}':'--');
 {const k=d.kc||{};$('y_kr').hidden=!k.p;$('y_kv').textContent=k.fw||'--'}$('y_w').textContent=d.sta?d.ssid+', '+d.ip+', '+d.rssi+' dBm':(d.setup?'{{not_set}}':'{{disconnected}}');
 $('y_ap').textContent=d.apssid+', '+d.apip+', '+d.apn+' {{devices}}';$('y_m').textContent=d.mqtt+(d.mqhost?', '+d.mqhost:'');
 $('y_l').textContent=ago(d.lastresp);$('y_e').textContent='{{v12_short}} '+f(d.vbat,1)+' V, '+(d.sleepin?'{{sleep_in}}'.replace('%s',d.sleepin):d.sleep?'{{sleep_on}}':'{{sleep_off}}')+', {{awake_from}} '+f(d.awakev,1)+' V';
 $('y_h').textContent=Math.round(d.heap/1024)+' kB';$('y_up').textContent=dur(d.up);$('y_ls').textContent=d.ls||'–'}
// Fernfunktionen ueber das K-CAN-Modul
const RCN={1:'entriegeln',2:'verriegeln',3:'klimatisieren',4:'lichthupe'};let RCE='',RCA=null,RCT=0;
function rcUpd(k){const box=$('rc');box.hidden=!k.p;if(!k.p)return;
 chip('rcm',k.on?'{{rc_on}}':'{{rc_off}}',k.on?'ok':'bad');
 $('rc_l').textContent=['{{rc_unk}}','{{rc_locked}}','{{rc_unlocked}}','{{rc_driver}}'][k.l||0];
 const N=['{{rd_fl}}','{{rd_fr}}','{{rd_rl}}','{{rd_rr}}','{{rd_hood}}','{{rd_trunk}}'];
 $('rc_d').textContent=k.d==null?'{{rc_unk}}':N.filter((x,i)=>k.d&1<<i).join(', ')||'{{rc_closed}}';
 $('rc_k').textContent=k.k==null?'{{rc_unk}}':k.k?'{{rc_running}}':'{{off}}';
 const run=k.r==1;if(run)RCE='';
 document.querySelectorAll('.rcb button').forEach(b=>{const c=b.dataset.c,me=run&&RCN[k.c]==c;b.classList.toggle('run',me);
  b.disabled=run||!k.ul});
 const r=$('rc_r');let t='',bad=0;
 if(RCE){t=RCE;bad=1}else if(k.c&&RCN[k.c]){t=k.ct+': '+k.rt+(run?' ...':', '+ago(k.a));bad=k.r>2}
 else if(k.bad){t='{{rc_badbus}}';bad=1}
 if(!k.ul&&!run)t=(t?t+'. ':'')+'{{rc_pw}}';
 r.textContent=t||'\u00a0';r.className='sub'+(bad?' bad':'');
 if(run){clearTimeout(RCT);RCT=setTimeout(poll,700)}}
function rcReset(b){clearTimeout(b.t);RCA=null;b.classList.remove('ask');b.textContent='{{rc_b_unlock}}'}
document.querySelectorAll('.rcb button').forEach(b=>b.onclick=async()=>{const c=b.dataset.c;
 // Entriegeln: zweites Antippen innerhalb von 4 s
 if(c=='entriegeln'&&RCA!=b){RCA=b;b.classList.add('ask');b.textContent='{{rc_sure}}';b.t=setTimeout(()=>rcReset(b),4000);return}
 if(c=='entriegeln')rcReset(b);RCE='';document.querySelectorAll('.rcb button').forEach(x=>x.disabled=true);
 try{const x=await fetch('/api/remote?cmd='+c,{method:'POST',headers:{'X-I3':'1'}}),j=await x.json();if(j.err)RCE=j.err}catch(e){RCE='{{rc_nocon}}'}
 poll()});
// Verlauf (letzte 2 h)
function chart(h){const svg=$('chart'),W=1000,H=190,T=7200,P=h.p||[];
 // CAN-Bus aktiv: zusammenhaengende Bereiche (jeder Punkt steht fuer +-15 s)
 const can=[];P.forEach(p=>{if(!p[3])return;const a=Math.min(T,p[0]+15),b=Math.max(0,p[0]-15),l=can[can.length-1];
  if(l&&a>=l[1]-1)l[1]=Math.min(l[1],b);else can.push([a,b])});
 $('canbar').innerHTML=can.map(c=>`<i style='left:${(1-c[0]/T)*100}%;width:${(c[0]-c[1])/T*100}%'></i>`).join('');
 if(P.length<2){HV.cw1=[];svg.innerHTML="<foreignObject x='0' y='0' width='1000' height='190'><div xmlns='http://www.w3.org/1999/xhtml' class='empty'>{{hist_empty}}</div></foreignObject>";return}
 const X=a=>W-(a/T)*W,Ys=s=>H-16-(s/100)*(H-28),kmax=Math.max(5,...P.map(p=>Math.abs(p[2]||0))),Yp=k=>(H-16)/2-(k/kmax)*((H-28)/2);
 let g=can.map(c=>`<rect x='${X(c[0])}' y='0' width='${X(c[1])-X(c[0])}' height='${H-16}' fill='var(--can)' opacity='.07'/>`).join('')+"<g class='grid'>";[0,25,50,75,100].forEach(s=>g+=`<line x1='0' x2='${W}' y1='${Ys(s)}' y2='${Ys(s)}'/>`);g+='</g>';
 [0,50,100].forEach(s=>g+=`<text x='4' y='${Ys(s)-4}'>${s} %</text>`);
 [120,90,60,30].forEach(m=>g+=`<text x='${X(m*60)+4}' y='${H-3}'>-${m} min</text>`);
 const seg=(fy,key)=>{let d='',prev=null;P.forEach(p=>{if(p[key]==null){prev=null;return}const cmd=(prev==null||prev-p[0]>90)?'M':'L';d+=cmd+X(p[0]).toFixed(1)+','+fy(p[key]).toFixed(1);prev=p[0]});return d};
 svg.innerHTML=g+`<path d='${seg(Yp,2)}' fill='none' stroke='var(--mute)' stroke-width='1.5' vector-effect='non-scaling-stroke'/>`+
  `<path d='${seg(Ys,1)}' fill='none' stroke='var(--blue-hi)' stroke-width='2.5' vector-effect='non-scaling-stroke' stroke-linejoin='round'/>`;
 const t0=Date.now(),L=(c,t)=>`<span><i style='background:${c}'></i>${t}</span>`;
 HV.cw1=P.map(p=>({x:X(p[0])/W*100,y:[p[1]==null?null:Ys(p[1])/H*100,p[2]==null?null:Yp(p[2])/H*100],
  t:`<b>${new Date(t0-p[0]*1000).toLocaleTimeString(LANG,{hour:'2-digit',minute:'2-digit'})}</b>`+
   L('var(--blue-hi)','{{soc}} <em>'+(p[1]==null?'--':f(p[1],1)+' %')+'</em>')+
   L('var(--mute)','{{power}} <em>'+(p[2]==null?'--':f(Math.abs(p[2]),2)+' kW')+'</em>'+(p[2]==null?'':p[2]>0.05?' {{p_in}}':p[2]<-0.05?' {{p_out}}':''))+
   (p[3]==null?'':L('var(--can)',p[3]?'{{can_on}}':'{{can_idle}}'))}));
 hvRe('cw1')}
// Akku-Verlauf (SOH und Kapazitaet in % vom Neuwert, ein Punkt pro Tag)
let NOM=94,SH=null;
function schart(h){SH=h;const svg=$('schart'),W=1000,H=190,P=(h.p||[]).map(p=>[p[0],p[1],p[2]/NOM*100]);
 $('s_capl').textContent='{{cap_pct}}'.replace('%n',NOM);
 if(!P.length){svg.innerHTML="<foreignObject x='0' y='0' width='1000' height='190'><div xmlns='http://www.w3.org/1999/xhtml' class='empty'>{{soh_empty}}</div></foreignObject>";return}
 const d0=P[0][0],d1=Math.max(P[P.length-1][0],d0+30),lo=Math.max(0,Math.floor(Math.min(...P.map(p=>Math.min(p[1],p[2])))/5)*5-5),hi=100;
 const X=d=>20+(d-d0)/(d1-d0)*(W-40),Y=v=>H-18-(v-lo)/(hi-lo)*(H-30);
 let g="<g class='grid'>";for(let v=lo;v<=hi;v+=5)g+=`<line x1='0' x2='${W}' y1='${Y(v)}' y2='${Y(v)}'/>`;g+='</g>';
 for(let v=lo;v<=hi;v+=(hi-lo>20?10:5))g+=`<text x='4' y='${Y(v)-3}'>${v} %</text>`;
 const dt=d=>new Date(d*86400000).toLocaleDateString(LANG,{day:'2-digit',month:'2-digit',year:'2-digit'});
 [d0,(d0+d1)/2,d1].forEach((d,i)=>g+=`<text x='${i==0?20:i==1?W/2-30:W-90}' y='${H-3}'>${dt(Math.round(d))}</text>`);
 const line=(k,c,w)=>`<path d='${P.map((p,i)=>(i&&p[0]-P[i-1][0]<=45?'L':'M')+X(p[0]).toFixed(1)+','+Y(p[k]).toFixed(1)).join('')}' fill='none' stroke='${c}' stroke-width='${w}' vector-effect='non-scaling-stroke'/>`;
 const dots=(k,c)=>P.length>60?'':P.map(p=>`<circle cx='${X(p[0])}' cy='${Y(p[k])}' r='3' fill='${c}'/>`).join('');
 svg.innerHTML=g+line(2,'var(--mute)',1.5)+line(1,'var(--blue-hi)',2.5)+dots(1,'var(--blue-hi)');
 const L=(c,t)=>`<span><i style='background:${c}'></i>${t}</span>`;
 HV.cw2=P.map(p=>({x:X(p[0])/W*100,y:[Y(p[1])/H*100,Y(p[2])/H*100],
  t:`<b>${new Date(p[0]*86400000).toLocaleDateString(LANG,{day:'2-digit',month:'2-digit',year:'numeric'})}</b>`+
   L('var(--blue-hi)','SOH <em>'+p[1]+' %</em>')+L('var(--mute)','{{capacity}} <em>'+f(p[2]/100*NOM,1)+' Ah</em> ('+f(p[2],1)+' %)')}));
 hvRe('cw2')}
// Fadenkreuz: naechster Punkt zur Maus bzw. zum Finger, Werte im Kasten daneben
const HV={},HX={};
function hvShow(id){const w=$(id),h=w.querySelector('.hv'),d=HV[id],x=HX[id];
 if(x==null||!d||!d.length){h.style.display='none';return}
 let b=d[0];for(const p of d)if(Math.abs(p.x-x)<Math.abs(b.x-x))b=p;
 h.style.display='block';h.querySelector('.vl').style.left=b.x+'%';
 h.querySelectorAll('.dt').forEach((e,i)=>{const y=b.y[i];e.style.display=y==null?'none':'';e.style.left=b.x+'%';e.style.top=(y||0)+'%'});
 // Kasten neben die Linie, auf der freieren Seite; nie ueber den Rand hinaus
 const tp=h.querySelector('.tip'),W=w.clientWidth,px=b.x/100*W;tp.innerHTML=b.t;const tw=tp.offsetWidth;
 let l=px>W/2?px-12-tw:px+12;l=Math.max(0,Math.min(W-tw,l));tp.style.left=l+'px'}
function hvRe(id){if(HX[id]!=null)hvShow(id)}
function hvInit(id){const w=$(id),mv=e=>{const r=w.getBoundingClientRect();HX[id]=(e.clientX-r.left)/r.width*100;hvShow(id)};
 w.addEventListener('pointermove',mv);w.addEventListener('pointerdown',mv);
 w.addEventListener('pointerleave',e=>{if(e.pointerType!='touch'){HX[id]=null;hvShow(id)}})}
document.addEventListener('pointerdown',e=>['cw1','cw2'].forEach(id=>{if(!$(id).contains(e.target)&&HX[id]!=null){HX[id]=null;hvShow(id)}}));
hvInit('cw1');hvInit('cw2');
async function shist(){try{const r=await fetch('/api/sohhist',{cache:'no-store'});if(r.ok)schart(await r.json())}catch(e){}setTimeout(shist,600000)}
async function hist(){try{const r=await fetch('/api/hist',{cache:'no-store'});if(r.ok)chart(await r.json())}catch(e){}setTimeout(hist,30000)}
// Live-Modus: Knopf schaltet ihn ein (10 min), die Seite fragt dann jede Sekunde; nur solange sie sichtbar ist (?live=1),
// fragt der Adapter das Auto oefter ab. Im Hintergrund oder geschlossen faellt er von selbst zurueck.
let LEND=0,PT=0;const liveOn=()=>LEND>Date.now();
function lshow(){const b=$('lb'),on=liveOn(),s=on?Math.ceil((LEND-Date.now())/1000):0;b.classList.toggle('on',on);
 b.lastElementChild.textContent=on?'{{live_btn}} · '+Math.floor(s/60)+':'+String(s%60).padStart(2,'0'):'{{live_btn}}'}
async function live(){const on=!liveOn();try{const d=await(await fetch('/api/live?on='+(on?1:0),{method:'POST'})).json();LEND=d.live>0?Date.now()+d.live*1000:0}catch(e){}lshow();poll()}
async function poll(){try{const r=await fetch('/api'+(liveOn()&&!document.hidden?'?live=1':''),{cache:'no-store'});if(r.ok)upd(await r.json())}catch(e){}
 clearTimeout(PT);PT=setTimeout(poll,liveOn()?1000:2000)}
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&liveOn())poll()});
// Knopf "Jetzt abfragen": weckt den Diagnosezugang, liest alles neu, MQTT sendet die Werte mit
async function refr(){const b=$('rb'),t=b.lastElementChild,t0=Date.now();b.disabled=true;b.classList.add('go');t.textContent='{{refreshing}}';
 try{await fetch('/api/refresh',{method:'POST'})}catch(e){}
 const chk=async()=>{try{const d=await(await fetch('/api',{cache:'no-store'})).json();upd(d);
  if(d.lastresp!=null&&d.lastresp<Date.now()-t0+500&&d.lastresp<15000){b.classList.remove('go');t.textContent='{{refresh}}';b.disabled=false;return}}catch(e){}
  if(Date.now()-t0>40000){b.classList.remove('go');t.textContent='{{no_answer}}';setTimeout(()=>{t.textContent='{{refresh}}';b.disabled=false},6000);return}
  setTimeout(chk,1500)};setTimeout(chk,1500)}
setInterval(()=>{const a=last?Math.round((Date.now()-last)/1000):-1;$('age').textContent=a<0?'{{connecting}}':a<5?'live':agoT(a+' s');lshow()},1000);
poll();hist();shist();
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
// Mehr Werte: alle Werte nach Gruppen, mit Pruefstufe
// ---------------------------------------------------------------------
static const char PAGE_MORE[] PROGMEM = R"HTML(
<style>
.badge{font-style:normal;display:inline-block;font-size:11.5px;padding:1px 8px;border-radius:99px;border:1px solid var(--line);color:var(--mute);white-space:nowrap}
.badge.c0{color:var(--warn);border-color:color-mix(in srgb,var(--warn) 45%,var(--line))}
.mv td:nth-child(2){text-align:right;font-family:var(--disp);font-size:16px;white-space:nowrap}
.mv td:nth-child(3){text-align:right;width:1%}
.mv td.na{color:var(--faint)}
.legend2{display:flex;gap:16px;flex-wrap:wrap;font-size:13px;color:var(--mute);margin:-4px 0 14px}
</style>
<div class='info'>{{more_info}}</div>
<div class='legend2' id='lgd' style='display:none'><span><i class='badge c0'>{{chk0}}</i> {{chk0_l}}</span></div>
<div id='groups'><div class='card'>{{connecting}}</div></div>
<script>
const $=i=>document.getElementById(i),DEC='{{dec}}';let META=null,LIVE=0;
function f(v,d){return Number(v).toFixed(d).replace('.',DEC)}
function build(m){META=m;const g=m.g.map((name,gi)=>{const rows=m.v.filter(x=>x[4]==gi).map(x=>
  `<tr><td>${x[1]}</td><td id='v_${x[0]}' class='na'>–</td><td>${x[5]==0?"<i class='badge c0'>{{chk0}}</i>":''}</td></tr>`).join('');
  return rows?`<section class='card'><h2>${name}</h2><table class='mv'><tbody>${rows}</tbody></table></section>`:''}).join('');
 $('groups').innerHTML=g;$('lgd').style.display=m.v.some(x=>x[5]==0)?'':'none'}
function upd(d){LIVE=d.live>0;if(!META)return;const v=d.v;META.v.forEach(x=>{const e=$('v_'+x[0]),y=v[x[0]];if(!e)return;
  if(y==null){e.textContent='–';e.className='na';return}e.className='';
  e.textContent=x[6]?(y>0?'{{yes}}':'{{no}}'):f(y,x[3])+(x[2]?' '+x[2]:'')})}
async function poll(){try{if(!META)build(await(await fetch('/api/meta',{cache:'no-store'})).json());
 const r=await fetch('/api'+(LIVE&&!document.hidden?'?live=1':''),{cache:'no-store'});if(r.ok)upd(await r.json())}catch(e){}setTimeout(poll,LIVE?1000:3000)}
poll();
</script>)HTML";

// ---------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------
static const char PAGE_UPDATE[] PROGMEM = R"HTML(
<div class='warn'>{{upd_warn}}</div>
<div class='card'><h2>{{upd_title}}</h2>
<div class='vers'><div><span>{{installed}}</span><b>{{fwver}}</b></div>
<a href='https://github.com/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard/releases/latest' target='_blank' rel='noopener'>{{newest_on_gh}}</a></div>
<p>{{upd_text}}</p>
<input type='file' id='fw' accept='.bin'><div class='btns'><button onclick='up()'>{{upload}}</button></div>
<progress id='pr' value='0' max='100' style='display:none'></progress><div id='msg' class='sub'></div></div>
<div class='info'>{{upd_safety}}</div>
<div class='card' id='ku' hidden><h2>{{ku_title}}</h2><p>{{ku_text}}</p><p class='sub' id='ku_s'></p>
<input type='file' id='kfw' accept='.bin'><div class='btns'><button onclick='kup()'>{{ku_btn}}</button></div>
<progress id='kpr' value='0' max='100' style='display:none'></progress><div id='kmsg' class='sub'></div></div>
<div class='card' id='du'><h2>{{du_title}}</h2><p>{{du_text}}</p><p class='sub' id='du_s'></p>
<input type='file' id='dfw' accept='.bin'><div class='btns'><button onclick='dup()'>{{du_btn}}</button></div>
<progress id='dpr' value='0' max='100' style='display:none'></progress><div id='dmsg' class='sub'></div></div>
<script>
const D=i=>document.getElementById(i),SL=t=>new Promise(z=>setTimeout(z,t));
async function PJ(u){try{const x=await fetch(u,{method:'POST',headers:{'X-I3':'1'}}),t=await x.text();
 try{return JSON.parse(t)}catch(e){return{err:'{{error}} '+x.status+(t?': '+t:'')}}}catch(e){return{err:'{{error}}: '+e.message}}}
async function dst(){try{const r=await(await fetch('/api/dispupd')).json();D('du_s').textContent=!r.disp?'{{du_noconn}}':r.ver?'{{du_conn}} '+r.ver:'{{du_old}}';return r}catch(e){return{}}}
dst();setInterval(dst,5000);
const VN=v=>(v||'0').split('.').reduce((a,x)=>a*1000+(+x||0),0),KOK=v=>VN(v)>=VN('1.12.5');
async function kst(){try{const r=await(await fetch('/api/kcanupd')).json();D('ku').hidden=!r.paired;
 D('ku_s').textContent=!r.online?'{{ku_off}}':KOK(r.fw)?'{{ku_conn}} '+r.fw:'{{ku_old}}';return r}catch(e){return{}}}
kst();setInterval(kst,5000);
async function kup(){const f=D('kfw').files[0],m=D('kmsg'),p=D('kpr');if(!f){m.textContent='{{choose_file}}';return}
 let r=await kst();if(r.fw&&!KOK(r.fw)){m.textContent='{{ku_old}}';return}
 if(!confirm('{{ku_confirm}}'.replace('%s',f.name)))return;
 m.textContent='{{ku_wait}}';
 r=await PJ('/api/kcanupd/arm');
 if(r.err){m.textContent=r.err;return}
 for(let i=0;i<100&&r.st!='ready'&&r.st!='fail';i++){await SL(500);r=await kst()}
 if(r.st!='ready'){m.textContent=r.err||'{{ku_off}}';return}
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('update',f,f.name);p.style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable){p.value=e.loaded/e.total*100;m.textContent='{{ku_send}} '+Math.round(p.value)+' %'}};
 x.onload=()=>{m.textContent=x.status==200?'{{ku_done}}':'{{error}}: '+x.responseText};
 x.onerror=()=>{m.textContent='{{upd_abort}}'};x.open('POST','/api/kcanupd?size='+f.size);x.setRequestHeader('X-I3','1');x.send(fd)}
async function dup(){const f=D('dfw').files[0],m=D('dmsg'),p=D('dpr');if(!f){m.textContent='{{choose_file}}';return}
 if(!confirm('{{du_confirm}}'.replace('%s',f.name)))return;
 m.textContent='{{du_wait}}';let r=await dst();if(r.disp&&!r.ver){m.textContent='{{du_old}}';return}
 r=await PJ('/api/dispupd/arm');
 if(r.err){m.textContent=r.err;return}
 for(let i=0;i<30&&r.st!='ready';i++){await SL(500);r=await dst()}
 if(r.st!='ready'){m.textContent='{{du_noack}}';return}
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('update',f,f.name);p.style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable){p.value=e.loaded/e.total*100;m.textContent=Math.round(p.value)+' %'}};
 x.onload=()=>{m.textContent=x.status==200?'{{du_done}}':'{{error}}: '+x.responseText};
 x.onerror=()=>{m.textContent='{{upd_abort}}'};x.open('POST','/api/dispupd?size='+f.size);x.setRequestHeader('X-I3','1');x.send(fd)}
function up(){const f=document.getElementById('fw').files[0],m=document.getElementById('msg'),p=document.getElementById('pr');if(!f){m.textContent='{{choose_file}}';return}
 if(!confirm('{{upd_confirm}}'.replace('%s',f.name)))return;
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('update',f,f.name);p.style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable){p.value=e.loaded/e.total*100;m.textContent=Math.round(p.value)+' %'}};
 x.onload=()=>{m.textContent=x.status==200?'{{upd_done}}':'{{error}}: '+x.responseText;if(x.status==200)setTimeout(()=>location.href='/update',15000)};
 x.onerror=()=>{m.textContent='{{upd_abort}}'};x.open('POST','/update');x.send(fd)}
</script>)HTML";

// ---------------------------------------------------------------------
// Einstellungen: K-CAN-Modul koppeln, Zustand, Wartung
// ---------------------------------------------------------------------
static const char KCAN_CARD[] PROGMEM = R"HTML(
<div class='card' id='kc'><h2>{{kc_title}}</h2><p class='sub' id='kc_i'>{{kc_intro}}</p>
<table id='kc_t' hidden><tbody></tbody></table><div class='info' id='kc_m' hidden></div>
<div class='btns'><button type='button' id='kb_p' onclick="kdo('pair')">{{kc_pair}}</button><button type='button' class='sm' id='kb_s' onclick="kdo('stop')" hidden>{{kc_cancel}}</button>
<button type='button' class='sm' id='kb_w' onclick="kdo('maint')" hidden>{{kc_maint}}</button><button type='button' class='sm' id='kb_u' onclick="if(confirm('{{kc_unpair_q}}'))kdo('unpair')" hidden>{{kc_unpair}}</button></div>
<div id='kc_cap' hidden><h3>{{cap_title}}</h3><p class='sub'>{{cap_text}}</p><div class='info' id='cap_s' hidden></div>
<div class='btns'><button type='button' class='sm' id='cb_s' onclick="kdo('cap_start')">{{cap_start}}</button><button type='button' class='sm' id='cb_e' onclick="kdo('cap_send')" hidden>{{cap_end}}</button>
<button type='button' class='sm' id='cb_d' onclick="location.href='/api/kcap.txt'" hidden>{{cap_dl}}</button></div></div></div>
<script>
(()=>{const $=i=>document.getElementById(i);let was=null,msg='';
const E=s=>String(s).replace(/[<&]/g,c=>c=='<'?'&lt;':'&amp;');
const dur=s=>s<120?s+' s':s<7200?Math.round(s/60)+' min':s<172800?Math.round(s/3600)+' h':Math.round(s/86400)+' d';
window.kdo=async d=>{msg='';try{const r=await(await fetch('/api/kcan?do='+d,{method:'POST',headers:{'X-I3':'1'}})).json();
  if(r.err)msg=E(r.err);else if(r.pass)msg='{{kc_maint_t}}'.replace('%s','<b>'+E(r.ssid)+'</b>').replace('%p',"<b class='mono'>"+E(r.pass)+'</b>')}catch(e){msg='{{error}}'}load(1)};
async function load(once){try{const k=(await(await fetch('/api',{cache:'no-store'})).json()).kc||{};
 if(was===0&&k.p){location.reload();return}was=k.p?1:0;
 $('kc_i').hidden=!!k.p;$('kc_t').hidden=!k.p;$('kb_p').hidden=!!k.p||k.pl>0;$('kb_s').hidden=!(k.pl>0);$('kb_w').hidden=$('kb_u').hidden=!k.p;
 const m=k.pl>0?'{{kc_wait}}'.replace('%s',k.pl):msg;$('kc_m').hidden=!m;$('kc_m').innerHTML=m;
 if(k.p){const R=[['{{kc_state}}',k.on?'{{rc_on}}':'{{rc_off}}'],['{{kc_last}}',k.age==null?'{{never}}':'{{ago}}'.replace('%s',dur(Math.round(k.age/1000)))],
  ['Firmware',k.fw||'--'],['MAC',k.mac]];
  if(k.fr!=null)R.push(['{{kc_bus}}',(k.bad?'{{rc_badbus}}':k.bus?'{{kc_awake}}':'{{kc_asleep}}')+', '+k.fr.toLocaleString(document.documentElement.lang)+' {{kc_frames}}, '+k.er+' {{kc_errs}}'],['{{uptime}}',dur(k.up)]);
  const P=n=>String(n).padStart(2,'0'),T=a=>P(a[3])+':'+P(a[4])+':'+P(a[5])+', '+P(a[2])+'.'+P(a[1])+'.'+a[0];
  R.push(['{{kc_clk}}',k.ck===undefined?'{{kc_clk_old}}':!k.cr?'{{kc_clk_none}}':(k.ck?T(k.ck):'{{kc_clk_bad}}')+(k.ca!=null?' ({{ago}})'.replace('%s',dur(k.ca)):'')]);
  if(k.cr)R.push(['{{kc_clk_raw}}',k.cr]);
  if(k.ck!==undefined)R.push(['{{kc_clk_own}}',k.nt?T(k.nt)+(k.ns=='car'?' ({{kc_src_car}})':k.ns=='ntp'?' ({{kc_src_ntp}})':''):'{{kc_clk_unk}}']);
  $('kc_t').tBodies[0].innerHTML=R.map(r=>`<tr><td>${r[0]}</td><td>${E(r[1])}</td></tr>`).join('')}
 // Mitschnitt (cs: 0 nichts, 1 Befehl unterwegs, 2 nimmt auf, 3 kommt an, 4 fertig, 5 Fehler)
 $('kc_cap').hidden=!k.p||k.cs===undefined;
 if(k.p&&k.cs!==undefined){const s=k.cs,run=s>=1&&s<=3;
  const t=s==1?'{{cap_armed}}':s==2?'{{cap_rec}}'.replace('%s',dur(k.csec)):s==3?'{{cap_recv}} '+k.cp+' %':s==4?'{{cap_done}}':s==5?'{{cap_fail}}'+(k.ce?': '+k.ce:''):'';
  const h=k.ch?'{{cap_have}}'.replace('%s',Math.round(k.ch/1024)):'';
  $('cap_s').hidden=!(t||h);$('cap_s').innerHTML=[t,h].filter(x=>x).join('<br>');
  $('cb_s').hidden=run;$('cb_e').hidden=!(s==2||s==5);$('cb_d').hidden=!k.ch||s==3}
 }catch(e){}if(!once)setTimeout(load,2000)}
load()})();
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
