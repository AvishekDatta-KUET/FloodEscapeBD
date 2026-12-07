#pragma once
#include <string>

inline std::string dashboardPre()
{
    std::string s;
    s += R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FloodEscape BD - Flood Report</title>
<style>
:root{
 --bg:#eef3f7;--panel:#ffffff;--panel-soft:#f7f9fb;--line:#d8e0e8;
 --text:#17212b;--muted:#667585;--accent:#1769aa;--accent2:#2b8a78;
 --good:#16845b;--warn:#b7791f;--bad:#c0392b;--orange:#c56a22;--purple:#6657a6
}
*{box-sizing:border-box}
html,body{margin:0}
body{font-family:"Segoe UI",Arial,sans-serif;color:var(--text);background:linear-gradient(180deg,#eaf1f6 0,#f4f6f8 180px,#f4f6f8 100%);min-height:100vh;line-height:1.5}
.wrap{max-width:1380px;margin:0 auto;padding:26px 24px 38px}
header{display:flex;gap:24px;align-items:center;justify-content:space-between;flex-wrap:wrap;margin-bottom:20px;padding:20px 22px;background:linear-gradient(135deg,#fff 0%,#f7fafc 100%);border:1px solid var(--line);border-radius:14px;box-shadow:0 5px 18px rgba(31,55,72,.07);position:relative;overflow:hidden}
header:after{content:"";position:absolute;right:-55px;top:-75px;width:190px;height:190px;border-radius:50%;background:rgba(23,105,170,.06)}
.brand{display:flex;gap:14px;align-items:center;position:relative;z-index:1}
.logo{width:56px;height:56px;border-radius:13px;background:linear-gradient(145deg,#1769aa,#2b8a78);display:grid;place-items:center;color:#fff;font-weight:800;font-size:20px;box-shadow:0 5px 12px rgba(23,105,170,.22)}
h1{font-size:28px;margin:0;letter-spacing:-.3px}h1 span{color:var(--accent)}
.sub{color:var(--muted);font-size:14px;margin-top:3px}.chips{display:flex;gap:7px;flex-wrap:wrap;margin-top:9px}
.chip{background:#f5f8fa;border:1px solid #dce4ea;border-radius:20px;padding:4px 10px;font-size:12px;color:#526170}
.gradebox{display:flex;align-items:center;gap:15px;background:#fff;border:1px solid var(--line);border-radius:12px;padding:11px 17px;position:relative;z-index:1;box-shadow:0 2px 8px rgba(31,55,72,.05)}
.gradebox .big{font-size:12px;color:var(--muted)}.gradebox .num{font-size:27px;font-weight:750;color:var(--accent)}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:17px 18px;box-shadow:0 3px 12px rgba(31,55,72,.045);transition:transform .16s ease,box-shadow .16s ease,border-color .16s ease}
.card:hover{transform:translateY(-1px);box-shadow:0 6px 18px rgba(31,55,72,.07);border-color:#c9d5df}
.card h2{font-size:14px;margin:0 0 13px;display:flex;align-items:center;gap:9px;color:#263746;text-transform:none;letter-spacing:0;font-weight:700}
.card h2 i{width:7px;height:7px;border-radius:50%;background:var(--accent2);box-shadow:0 0 0 4px rgba(43,138,120,.10)}
.kpis{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:11px;margin-bottom:17px}
.kpi{padding:13px 15px 12px;border-radius:10px;background:#fff;border:1px solid var(--line);position:relative;overflow:hidden;box-shadow:0 2px 8px rgba(31,55,72,.035);transition:transform .15s ease}
.kpi:hover{transform:translateY(-2px)}
.kpi:before{content:"";position:absolute;left:0;top:0;right:0;height:3px;background:var(--c,var(--accent))}
.kpi .l{font-size:11px;color:var(--muted);text-transform:none;letter-spacing:.1px}.kpi .v{font-size:25px;font-weight:750;margin-top:2px}.kpi .d{font-size:11px;color:var(--muted)}
.grid{display:grid;grid-template-columns:minmax(0,2fr) minmax(320px,1fr);gap:17px;margin-bottom:17px}.col{display:flex;flex-direction:column;gap:17px;min-width:0}
.mapbar{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-bottom:11px}
button,select{font:inherit;color:#334454;background:#fff;border:1px solid #cdd7df;border-radius:7px;padding:7px 11px;cursor:pointer;transition:.15s ease}
button:hover,select:hover{border-color:#8fa5b7;background:#f8fbfd}button.on{background:#e9f3fb;border-color:#1769aa;color:#155b91}
input[type=range]{flex:1;min-width:160px;accent-color:var(--accent)}.tickl{font-variant-numeric:tabular-nums;color:#536575;min-width:150px;text-align:right;font-size:13px}
.mapwrap{position:relative;border-radius:9px;overflow:hidden;border:1px solid #ccd7df;background:#e8eff4;box-shadow:inset 0 0 0 1px rgba(255,255,255,.45)}svg.map{display:block;width:100%;height:auto}
#tip{position:absolute;pointer-events:none;background:#17212b;color:#fff;border:0;border-radius:7px;padding:7px 10px;font-size:12px;display:none;z-index:5;white-space:nowrap;box-shadow:0 5px 14px rgba(0,0,0,.16)}
.legend{display:flex;flex-wrap:wrap;gap:7px 15px;margin-top:10px;font-size:12px;color:var(--muted)}.legend span{display:inline-flex;align-items:center;gap:6px}.sw{width:13px;height:13px;border-radius:3px;display:inline-block;border:1px solid #c6d1da}
table{width:100%;border-collapse:collapse;font-size:13px}th{color:#647482;font-weight:700;text-align:left;padding:8px;border-bottom:2px solid #e5ebf0;font-size:11px;text-transform:none;letter-spacing:.1px}td{padding:8px;border-bottom:1px solid #edf1f4}tr.me td{background:#eef6fb}
.tag{display:inline-block;padding:3px 8px;border-radius:12px;font-size:11px;font-weight:700}.t-SAFE{background:#e8f7f0;color:#176b4d}.t-WARN{background:#fff6df;color:#8a5b0a}.t-DANGER{background:#fff0e5;color:#9a4a12}.t-CRIT{background:#fdecec;color:#a52c24}.t-OPEN{background:#e8f7f0;color:#176b4d}.t-FULL{background:#f0edfb;color:#5a4b91}.t-CLOSED{background:#eef1f4;color:#526170}.t-FLOODED{background:#fdecec;color:#a52c24}
.bar{height:8px;background:#edf1f4;border-radius:5px;overflow:hidden;display:flex;border:0}.bar b{display:block;height:100%}
.sh{display:grid;grid-template-columns:72px 1fr auto;gap:10px;align-items:center;padding:9px 0;border-bottom:1px solid #edf1f4;font-size:13px}.sh small{color:var(--muted)}
.events{max-height:300px;overflow:auto;font-size:12.5px}.ev{padding:8px 10px;border-left:3px solid #cbd5dd;margin-bottom:7px;background:#f8fafb;border-radius:0 6px 6px 0}.ev b{color:#697987;font-weight:700;margin-right:6px;font-variant-numeric:tabular-nums}.ev.e1{border-color:var(--orange)}.ev.e2{border-color:var(--good)}.ev.e3{border-color:var(--bad)}.ev.e4{border-color:var(--accent)}
.charts{display:grid;grid-template-columns:1.4fr 1fr 1fr;gap:17px;margin-bottom:17px}svg.chart{width:100%;height:auto;display:block}.lg{display:flex;flex-wrap:wrap;gap:4px 14px;font-size:12px;color:var(--muted);margin-top:6px}.lg span:before{content:"";display:inline-block;width:9px;height:9px;border-radius:2px;background:var(--c);margin-right:6px}
.two{display:grid;grid-template-columns:1fr 1fr;gap:17px;margin-bottom:17px}.opsrow{display:grid;grid-template-columns:90px 1fr 80px;gap:10px;align-items:center;font-size:13px;margin:7px 0}.opsrow .bar{height:9px}
.dsa{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}.dsa div{background:var(--panel-soft);border:1px solid #dde5eb;border-radius:9px;padding:11px 12px;transition:.15s ease}.dsa div:hover{background:#f1f6f9}.dsa b{display:block;color:#344654;margin-bottom:3px}.dsa span{font-size:12px;color:var(--muted)}
.score{display:flex;gap:20px;align-items:center;flex-wrap:wrap}.fx{font-family:Consolas,"Courier New",monospace;background:#f6f8fa;border:1px solid #dbe3e9;border-radius:7px;padding:8px 10px;font-size:12px;margin:6px 0;overflow:auto}
.files{display:flex;gap:8px;flex-wrap:wrap}.files a{color:#155b91;text-decoration:none;background:#f8fbfd;border:1px solid #d3dfe7;padding:7px 11px;border-radius:7px;font-size:12px;transition:.15s ease}.files a:hover{border-color:#9eb5c5;background:#eef6fb}
footer{color:#71808d;font-size:11px;text-align:center;margin-top:26px;padding-top:15px;border-top:1px solid #dbe3e9}
@keyframes dash{to{stroke-dashoffset:-22}}.route{animation:dash 1s linear infinite}
@media(max-width:1100px){.kpis{grid-template-columns:repeat(3,1fr)}.grid,.charts,.two{grid-template-columns:1fr}.dsa{grid-template-columns:repeat(2,1fr)}}
@media(max-width:650px){.wrap{padding:14px 12px 28px}header{padding:16px}.kpis{grid-template-columns:repeat(2,1fr)}h1{font-size:23px}.gradebox{width:100%;justify-content:space-between}.card{padding:14px}.dsa{grid-template-columns:1fr}.tickl{min-width:auto;text-align:left;width:100%}}
@media print{body{background:#fff;color:#000}.card,.kpi,header{box-shadow:none;background:#fff}.card:hover,.kpi:hover{transform:none}footer{border-top:0}}
</style>
</head>
<body>
<div class="wrap">
<header>
 <div class="brand">
  <div class="logo"><svg width="38" height="38" viewBox="0 0 24 24" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round"><path d="M2 9c2.5-2 4.5-2 7 0s4.5 2 7 0 4-2 6-1"/><path d="M2 15c2.5-2 4.5-2 7 0s4.5 2 7 0 4-2 6-1"/><path d="M12 3v3"/></svg></div>
  <div><h1>Flood<span>Escape</span> BD</h1>
   <div class="sub">Flood evacuation report</div>
   <div class="chips" id="chips"></div></div>
 </div>
 <div class="gradebox"><svg id="gring" width="86" height="86" viewBox="0 0 120 120"></svg>
  <div><div class="big">Final result</div><div class="num" id="scoreNum"></div><div class="big" id="scoreSub"></div></div></div>
</header>

<section class="kpis" id="kpis"></section>

<section class="grid">
 <div class="col">
  <div class="card"><h2><i></i>Flood map <span style="font-weight:400;color:var(--muted);text-transform:none" id="scenName"></span></h2>
   <div class="mapbar">
    <button id="play">&#9654; Start</button>
    <input type="range" id="slider" min="0" value="0">
    <span class="tickl" id="tickl"></span>
    <select id="speed"><option value="1">Normal</option><option value="2">Fast</option><option value="4">Very fast</option></select>
    <button data-v="0" class="vbtn on">Map</button><button data-v="1" class="vbtn">Depth</button><button data-v="2" class="vbtn">People</button>
   </div>
   <div class="mapwrap"><svg class="map" id="map"></svg><div id="tip"></div></div>
   <div class="legend" id="legend"></div>
  </div>
  <div class="card"><h2><i></i>Events</h2><div class="events" id="events"></div></div>
 </div>
 <div class="col">
)HTML";
    s += R"HTML(  <div class="card"><h2><i></i>Priority areas</h2><div id="prio"></div></div>
  <div class="card"><h2><i></i>Shelter status</h2><div id="shelters"></div></div>
  <div class="card"><h2><i></i>Final situation</h2><div class="score"><svg id="donut" width="150" height="150" viewBox="0 0 120 120"></svg><div id="outlg" class="lg" style="flex-direction:column"></div></div></div>
 </div>
</section>

<section class="charts">
 <div class="card"><h2><i></i>Evacuation progress</h2><div id="c1"></div><div class="lg" id="c1l"></div></div>
 <div class="card"><h2><i></i>Water level</h2><div id="c2"></div><div class="lg" id="c2l"></div></div>
 <div class="card"><h2><i></i>Roads, shelters and boats</h2><div id="c3"></div><div class="lg" id="c3l"></div></div>
</section>

<section class="two">
 <div class="card"><h2><i></i>Processing summary</h2><div id="ops"></div></div>
 <div class="card"><h2><i></i>Risk and results</h2>
  <div class="fx" id="fxi"></div><div class="fx" id="fxp"></div>
  <table id="lb"></table></div>
</section>

<section class="card" style="margin-bottom:18px"><h2><i></i>Methods used in the project</h2><div class="dsa" id="dsa"></div></section>
<section class="card"><h2><i></i>Report files</h2><div class="files" id="files"></div></section>
<footer id="foot"></footer>
</div>
<script>
(function(){
"use strict";
var D = )HTML";
    return s;
}
inline std::string dashboardPost()
{
    std::string s;
    s += R"HTML(;
var M = D.meta, W = M.W, H = M.H, S = 26, N = W * H, NS = "http://www.w3.org/2000/svg";
var B36 = "0123456789abcdefghijklmnopqrstuvwxyz";
function $(id){ return document.getElementById(id); }
function el(tag, attrs, parent){ var e = document.createElementNS(NS, tag); for (var k in attrs) e.setAttribute(k, attrs[k]); if (parent) parent.appendChild(e); return e; }
function fmt(n){ return Number(n).toLocaleString("en-US"); }
function hash(i){ var h = (i * 2654435761) >>> 0; h ^= h >>> 15; return (h * 2246822519) >>> 0; }

// ---- decode frames --------------------------------------------------------
var frames = D.frames;
frames.forEach(function(f){
  f.depth = new Float32Array(N);
  for (var i = 0; i < N; i++) f.depth[i] = B36.indexOf(f.d.charAt(i)) / 8;
  f.pop = new Int32Array(N);
  for (var j = 0; j + 1 < f.p.length; j += 2) f.pop[f.p[j]] = f.p[j + 1];
});
var cur = 0, playing = false, timer = null, view = 0;
var TN = {"~":"River",".":"Open ground","=":"Road","h":"House","S":"School","M":"Hospital","A":"Shelter"};
var shelterOf = {};
D.shelters.forEach(function(s, k){ shelterOf[s.cell] = k; });

// ---- header ----------------------------------------------------------------
$("scenName").textContent = " - " + M.scenario;
$("chips").innerHTML = ["User: " + M.player, M.scenario, "Map " + W + "x" + H, M.boatsTotal + " boats", "Generated " + M.generated]
  .map(function(t){ return '<span class="chip">' + t + '</span>'; }).join("");
$("scoreNum").textContent = M.score + " / 1000";
$("scoreSub").textContent = "Grade " + M.grade + (M.finished ? " - simulation finished" : " - simulation in progress") + " (tick " + M.sc.tick + ")";
(function(){
  var g = $("gring"), c = M.score >= 780 ? "#22c55e" : M.score >= 500 ? "#facc15" : "#ef4444", R = 48, C = 2 * Math.PI * R;
  el("circle", {cx: 60, cy: 60, r: R, fill: "none", stroke: "#1b2a4d", "stroke-width": 11}, g);
  el("circle", {cx: 60, cy: 60, r: R, fill: "none", stroke: c, "stroke-width": 11, "stroke-linecap": "round",
    "stroke-dasharray": (C * M.score / 1000) + " " + C, transform: "rotate(-90 60 60)"}, g);
  var t = el("text", {x: 60, y: 73, "text-anchor": "middle", "font-size": 40, "font-weight": 800, fill: c}, g); t.textContent = M.grade;
})();

// ---- KPI cards -------------------------------------------------------------
var kdef = [
  ["Evacuated", "#22c55e"], ["In shelters", "#38bdf8"], ["Trapped", "#ef4444"],
  ["Water level", "#60a5fa"], ["Blocked roads", "#fb923c"], ["Boats busy", "#a78bfa"]];
$("kpis").innerHTML = kdef.map(function(k, i){
  return '<div class="kpi" style="--c:' + k[1] + '"><div class="l">' + k[0] + '</div><div class="v" id="kv' + i + '">0</div><div class="d" id="kd' + i + '"></div></div>';
}).join("");
function updKpis(f){
  var s = f.s, init = Math.max(1, M.sc.initial);
  $("kv0").textContent = fmt(s[1]); $("kd0").textContent = Math.round(100 * s[1] / init) + "% of " + fmt(M.sc.initial) + " people";
  $("kv1").textContent = fmt(s[3]); $("kd1").textContent = fmt(s[2]) + " on the way";
  $("kv2").textContent = fmt(s[4]); $("kd2").textContent = s[10] + " isolated groups";
  $("kv3").textContent = f.lv.toFixed(2) + " m"; $("kd3").textContent = "on land " + fmt(s[0]) + " people";
  $("kv4").textContent = s[5]; $("kd4").textContent = s[6] + " shelters active";
  $("kv5").textContent = s[7] + " / " + s[8]; $("kd5").textContent = s[9] + " connected regions";
}

// ---- map -------------------------------------------------------------------
var map = $("map"); map.setAttribute("viewBox", "0 0 " + (W * S) + " " + (H * S));
var defs = el("defs", {}, map);
var wp = el("pattern", {id: "waves", width: 26, height: 26, patternUnits: "userSpaceOnUse"}, defs);
el("path", {d: "M0 8 Q6.5 3 13 8 T26 8 M0 19 Q6.5 14 13 19 T26 19", fill: "none", stroke: "#93c5fd", "stroke-width": 1.4, opacity: .5}, wp);
var an = el("animateTransform", {attributeName: "patternTransform", type: "translate", from: "0 0", to: "26 0", dur: "4s", repeatCount: "indefinite"}, wp);
var wg = el("linearGradient", {id: "wg", x1: 0, y1: 0, x2: 0, y2: 1}, defs);
el("stop", {offset: "0%", "stop-color": "#1e40af"}, wg); el("stop", {offset: "100%", "stop-color": "#1d4ed8"}, wg);
var gG = el("g", {}, map), gS = el("g", {}, map), gF = el("g", {}, map), gH = el("g", {}, map), gB = el("g", {}, map), gP = el("g", {}, map), gR = el("g", {}, map), gBo = el("g", {}, map);
var floodRect = [], heatRect = [], blkG = [], badge = [], badgeT = [], shBar = [], shRing = [];
function T(x, y){ return (x < 0 || y < 0 || x >= W || y >= H) ? "" : D.types.charAt(y * W + x); }
var GR = ["#2f4a33", "#325036", "#2b432f", "#36563b"];
for (var y = 0; y < H; y++) for (var x = 0; x < W; x++){
  var i = y * W + x, t = D.types.charAt(i), X = x * S, Y = y * S;
  if (t === "~") {
    el("rect", {x: X, y: Y, width: S, height: S, fill: "url(#wg)"}, gG);
    el("rect", {x: X, y: Y, width: S, height: S, fill: "url(#waves)"}, gG);
  } else {
    el("rect", {x: X, y: Y, width: S, height: S, fill: GR[hash(i) % 4]}, gG);
    if (t === ".") { var h2 = hash(i + 7); if (h2 % 3 === 0) el("circle", {cx: X + 6 + h2 % 14, cy: Y + 6 + (h2 >> 4) % 14, r: 2.2, fill: "#3f6b45"}, gG); }
  }
  if (t === "=") {
    el("rect", {x: X, y: Y, width: S, height: S, fill: "#454d5e"}, gS);
    var hz = T(x - 1, y) !== "" && (T(x - 1, y) === "=" || T(x + 1, y) === "="), vt = T(x, y - 1) === "=" || T(x, y + 1) === "=";
    if (hz || !vt) el("line", {x1: X, y1: Y + S / 2, x2: X + S, y2: Y + S / 2, stroke: "#cbd5e1", "stroke-width": 1.4, "stroke-dasharray": "5 4", opacity: .75}, gS);
    if (vt) el("line", {x1: X + S / 2, y1: Y, x2: X + S / 2, y2: Y + S, stroke: "#cbd5e1", "stroke-width": 1.4, "stroke-dasharray": "5 4", opacity: .75}, gS);
  } else if (t === "h") {
    el("rect", {x: X + 5, y: Y + 12, width: 16, height: 11, fill: "#f3d9ae", rx: 1}, gS);
    el("polygon", {points: (X + 3) + "," + (Y + 13) + " " + (X + 13) + "," + (Y + 4) + " " + (X + 23) + "," + (Y + 13), fill: "#c2410c"}, gS);
    el("rect", {x: X + 11, y: Y + 16, width: 4, height: 7, fill: "#7c2d12"}, gS);
  } else if (t === "S") {
    el("rect", {x: X + 3, y: Y + 9, width: 20, height: 14, fill: "#fde68a", rx: 2}, gS);
    el("rect", {x: X + 3, y: Y + 6, width: 20, height: 4, fill: "#d97706"}, gS);
    el("line", {x1: X + 13, y1: Y + 6, x2: X + 13, y2: Y + 0, stroke: "#e5e7eb", "stroke-width": 1.2}, gS);
    el("polygon", {points: (X + 13) + "," + (Y + 0) + " " + (X + 20) + "," + (Y + 2) + " " + (X + 13) + "," + (Y + 4), fill: "#ef4444"}, gS);
    el("rect", {x: X + 7, y: Y + 13, width: 3, height: 4, fill: "#7c4a03"}, gS); el("rect", {x: X + 16, y: Y + 13, width: 3, height: 4, fill: "#7c4a03"}, gS);
  } else if (t === "M") {
    el("rect", {x: X + 3, y: Y + 3, width: 20, height: 20, fill: "#f8fafc", rx: 4, stroke: "#ef4444", "stroke-width": 1.5}, gS);
    el("rect", {x: X + 11, y: Y + 6, width: 4, height: 14, fill: "#dc2626"}, gS); el("rect", {x: X + 6, y: Y + 11, width: 14, height: 4, fill: "#dc2626"}, gS);
  } else if (t === "A") {
    el("polygon", {points: (X + 2) + "," + (Y + 12) + " " + (X + 13) + "," + (Y + 2) + " " + (X + 24) + "," + (Y + 12), fill: "#15803d"}, gS);
    el("rect", {x: X + 4, y: Y + 12, width: 18, height: 11, fill: "#22c55e"}, gS);
    var tx = el("text", {x: X + 13, y: Y + 21, "text-anchor": "middle", "font-size": 10, "font-weight": 800, fill: "#052e16"}, gS); tx.textContent = "A";
    shBar[i] = el("rect", {x: X + 3, y: Y + 23, width: 0, height: 3, fill: "#38bdf8", rx: 1}, gS);
    shRing[i] = el("rect", {x: X + 1.5, y: Y + 1.5, width: S - 3, height: S - 3, fill: "none", stroke: "#22c55e", "stroke-width": 2, rx: 5}, gS);
  }
  if (t !== "~") floodRect[i] = el("rect", {x: X, y: Y, width: S, height: S, fill: "#38bdf8", opacity: 0}, gF);
  heatRect[i] = el("rect", {x: X, y: Y, width: S, height: S, fill: "#000", opacity: 0}, gH);
  blkG[i] = el("g", {opacity: 0}, gB);
  badge[i] = el("circle", {cx: X + S - 7, cy: Y + 7, r: 6.5, fill: "#22c55e", stroke: "#0a1020", "stroke-width": 1.2, opacity: 0}, gP);
  badgeT[i] = el("text", {x: X + S - 7, y: Y + 10, "text-anchor": "middle", "font-size": 8, "font-weight": 800, fill: "#06210f", opacity: 0}, gP);
}
var routeLine = el("polyline", {fill: "none", stroke: "#f0abfc", "stroke-width": 3.2, "stroke-linecap": "round", "stroke-linejoin": "round", "stroke-dasharray": "7 5", class: "route", opacity: .95}, gR);
function pairHtml(arr){ return arr; }
function depthColor(d){ var r = ["#cfeefe", "#9edcfb", "#6cc6f7", "#3ba7ee", "#2386db", "#1b66bd", "#174b94", "#12326b"]; return r[Math.min(7, Math.floor(d / 0.5))]; }
function popColor(n){ return n <= 4 ? "#22c55e" : n <= 8 ? "#a3e635" : n <= 15 ? "#facc15" : n <= 30 ? "#fb923c" : n <= 50 ? "#f97316" : "#ef4444"; }

function drawMap(f){
  for (var i = 0; i < N; i++){
    var t = D.types.charAt(i), d = f.depth[i], n = f.pop[i], k = f.k.charAt(i);
    if (floodRect[i]) floodRect[i].setAttribute("opacity", view === 0 && d > 0.02 ? Math.min(0.78, 0.18 + d * 0.5).toFixed(2) : 0);
    var hr = heatRect[i];
)HTML";
    s += R"HTML(    if (view === 1 && t !== "~") { hr.setAttribute("fill", depthColor(d)); hr.setAttribute("opacity", d > 0.02 ? 0.92 : 0.25); }
    else if (view === 2 && t !== "~") { hr.setAttribute("fill", n > 0 ? popColor(n) : "#0b1328"); hr.setAttribute("opacity", n > 0 ? 0.9 : 0.55); }
    else hr.setAttribute("opacity", 0);
    var g = blkG[i];
    if (k === "1" && t === "=") {
      if (!g.firstChild) { var X = (i % W) * S, Y = Math.floor(i / W) * S;
        el("rect", {x: X, y: Y, width: S, height: S, fill: "#7f1d1d", opacity: .55}, g);
        el("path", {d: "M" + (X + 5) + " " + (Y + 5) + "L" + (X + 21) + " " + (Y + 21) + "M" + (X + 21) + " " + (Y + 5) + "L" + (X + 5) + " " + (Y + 21), stroke: "#fecaca", "stroke-width": 2.4, "stroke-linecap": "round"}, g); }
      g.setAttribute("opacity", 1);
    } else if (k === "2" && t === "=") {
      if (!g.firstChild) { var X2 = (i % W) * S, Y2 = Math.floor(i / W) * S;
        for (var b = 0; b < 3; b++) el("ellipse", {cx: X2 + 7 + b * 6, cy: Y2 + 18 - (b % 2) * 4, rx: 5, ry: 3.2, fill: "#a16207", stroke: "#422006"}, g); }
      g.setAttribute("opacity", 1);
    } else g.setAttribute("opacity", 0);
    if (n > 0 && t !== "=" ) {
      badge[i].setAttribute("opacity", 1); badge[i].setAttribute("fill", popColor(n));
      badgeT[i].setAttribute("opacity", 1); badgeT[i].textContent = n > 99 ? "99+" : n;
    } else { badge[i].setAttribute("opacity", 0); badgeT[i].setAttribute("opacity", 0); }
  }
  // shelters
  f.sh.forEach(function(s, k){
    var c = D.shelters[k].cell, st = s[3], col = st === 0 ? "#22c55e" : st === 1 ? "#a78bfa" : st === 2 ? "#9ca3af" : "#ef4444";
    shRing[c].setAttribute("stroke", col);
    var frac = s[2] > 0 ? Math.min(1, (s[0] + s[1]) / s[2]) : 0;
    shBar[c].setAttribute("width", (S - 6) * frac);
  });
  // route + boats
  var pts = f.r.map(function(c){ return ((c % W) * S + S / 2) + "," + (Math.floor(c / W) * S + S / 2); }).join(" ");
  routeLine.setAttribute("points", pts);
  while (gBo.firstChild) gBo.removeChild(gBo.firstChild);
  f.b.forEach(function(c){
    var X = (c % W) * S + S / 2, Y = Math.floor(c / W) * S + S / 2, g = el("g", {transform: "translate(" + X + "," + Y + ")"}, gBo);
    el("path", {d: "M-10 2 L10 2 L6 9 L-6 9 Z", fill: "#f59e0b", stroke: "#78350f"}, g);
    el("path", {d: "M0 -9 L0 1 L7 1 Z", fill: "#fff7ed"}, g);
  });
}

// ---- side panels -------------------------------------------------------------
var LV = ["SAFE", "WARN", "DANGER", "CRIT"];
function drawPrio(f){
  var rows = f.q.map(function(q, i){
    var sl = q[4], left = sl < -50 ? "CUT OFF" : sl < 0 ? "late" : sl < 8 ? Math.round(sl) + " ticks" : "ok";
    var w = Math.min(100, q[1] * 12);
    return "<tr><td>" + (i + 1) + "</td><td><b>" + q[0] + "</b></td><td><span class='tag t-" + LV[q[3]] + "'>" + LV[q[3]] + "</span></td>" +
      "<td style='width:80px'><div class='bar'><b style='width:" + w + "%;background:" + (q[3] > 1 ? "#ef4444" : q[3] ? "#facc15" : "#22c55e") + "'></b></div></td><td>" + q[2] + "</td><td>" + left + "</td></tr>";
  }).join("");
  $("prio").innerHTML = "<table><tr><th>#</th><th>Zone</th><th>Level</th><th>Risk</th><th>People</th><th>Time</th></tr>" + (rows || "<tr><td colspan=6 style='color:var(--muted)'>No populated areas currently at high risk.</td></tr>") + "</table>";
}
var SN = ["OPEN", "FULL", "CLOSED", "FLOODED"];
function drawShelters(f){
  $("shelters").innerHTML = f.sh.map(function(s, k){
    var cap = Math.max(1, s[2]), a = Math.min(100, 100 * s[0] / cap), b = Math.min(100 - a, 100 * s[1] / cap);
    return "<div class='sh'><b>" + D.shelters[k].label + "</b><div><div class='bar'><b style='width:" + a + "%;background:#38bdf8'></b><b style='width:" + b + "%;background:#7dd3fc88'></b></div>" +
      "<small>" + s[0] + " inside (+" + s[1] + " arriving) / " + s[2] + "</small></div><span class='tag t-" + SN[s[3]] + "'>" + SN[s[3]] + "</span></div>";
  }).join("");
}
function drawEvents(f){
  var list = D.events.filter(function(e){ return e[0] <= f.t; }).slice(-14).reverse();
  $("events").innerHTML = list.map(function(e){
    var x = e[1], c = /^EVENT|WASHED|washed/.test(x) ? "e1" : /COMPLETE|safe|started|Operation/.test(x) ? "e2" : /flooded|stranded|busy|closed/i.test(x) ? "e3" : "e4";
    return "<div class='ev " + c + "'><b>t" + String(e[0]).padStart(3, "0") + "</b>" + x + "</div>";
  }).join("") || "<div class='ev e4'>No events recorded yet.</div>";
}

// ---- charts ------------------------------------------------------------------
function niceMax(v){ if (v <= 0) return 1; var p = Math.pow(10, Math.floor(Math.log10(v))), m = v / p; var st = [1, 1.5, 2, 2.5, 3, 4, 5, 6, 8, 10]; for (var k = 0; k < st.length; k++) if (m <= st[k]) return st[k] * p; return 10 * p; }
var cursors = [];
function lineChart(hostId, legId, series, opt){
  var w = opt.w || 640, h = opt.h || 230, pl = 50, pr = 14, pt = 12, pb = 28;
  var svg = el("svg", {viewBox: "0 0 " + w + " " + h, "class": "chart"}); $(hostId).appendChild(svg);
  var x0 = frames[0].t, x1 = Math.max(x0 + 1, frames[frames.length - 1].t);
  var mx = opt.max || niceMax(Math.max.apply(null, [1].concat.apply([], series.map(function(s){ return s.v; }))));
  function X(t){ return pl + (w - pl - pr) * (t - x0) / (x1 - x0); } function Y(v){ return pt + (h - pt - pb) * (1 - v / mx); }
  for (var g = 0; g <= 4; g++){
    var yy = Y(mx * g / 4);
    el("line", {x1: pl, x2: w - pr, y1: yy, y2: yy, stroke: "#24345a", "stroke-width": 1}, svg);
    var tl = el("text", {x: pl - 7, y: yy + 4, "text-anchor": "end", "font-size": 11, fill: "#8da1c7"}, svg); tl.textContent = opt.dec ? (mx * g / 4).toFixed(1) : Math.round(mx * g / 4);
  }
  for (var q = 0; q <= 5; q++){
    var tt = Math.round(x0 + (x1 - x0) * q / 5), tx = el("text", {x: X(tt), y: h - 8, "text-anchor": "middle", "font-size": 11, fill: "#8da1c7"}, svg); tx.textContent = "t" + tt;
  }
  series.forEach(function(s){
    var pts = frames.map(function(f, i){ return X(f.t).toFixed(1) + "," + Y(s.v[i]).toFixed(1); });
    if (s.area) el("polygon", {points: X(frames[0].t) + "," + Y(0) + " " + pts.join(" ") + " " + X(frames[frames.length - 1].t) + "," + Y(0), fill: s.c, opacity: .16}, svg);
    el("polyline", {points: pts.join(" "), fill: "none", stroke: s.c, "stroke-width": 2.4, "stroke-linejoin": "round"}, svg);
  });
  var cl = el("line", {x1: 0, x2: 0, y1: pt, y2: h - pb, stroke: "#e8eefb", "stroke-width": 1.2, "stroke-dasharray": "4 4", opacity: .7}, svg);
  cursors.push(function(f){ cl.setAttribute("x1", X(f.t)); cl.setAttribute("x2", X(f.t)); });
  $(legId).innerHTML = series.map(function(s){ return "<span style='--c:" + s.c + "'>" + s.n + "</span>"; }).join("");
}
function col(k){ return frames.map(function(f){ return f.s[k]; }); }
lineChart("c1", "c1l", [
  {n: "Evacuated", c: "#22c55e", v: col(1), area: true}, {n: "In shelters", c: "#38bdf8", v: col(3)},
  {n: "On land", c: "#facc15", v: col(0)}, {n: "Trapped", c: "#ef4444", v: col(4)}, {n: "In transit", c: "#a78bfa", v: col(2)}], {w: 640, h: 300});
lineChart("c2", "c2l", [{n: "Water level", c: "#60a5fa", v: frames.map(function(f){ return f.lv; }), area: true}], {dec: true, w: 420, h: 300});
lineChart("c3", "c3l", [{n: "Blocked roads", c: "#fb923c", v: col(5)}, {n: "Active shelters", c: "#22c55e", v: col(6)}, {n: "Boats busy", c: "#a78bfa", v: col(7)}], {w: 420, h: 300});

// ---- static panels -----------------------------------------------------------
(function(){
  var sc = M.sc, tot = Math.max(1, sc.initial), parts = [["In shelters", sc.inShelters, "#22c55e"], ["Safe on high ground", sc.safeLand, "#38bdf8"], ["Still in danger", sc.danger, "#ef4444"]];
  var d = $("donut"), R = 44, C = 2 * Math.PI * R, off = 0;
  el("circle", {cx: 60, cy: 60, r: R, fill: "none", stroke: "#1b2a4d", "stroke-width": 16}, d);
  parts.forEach(function(p){
    var len = C * p[1] / tot;
    if (len > 0) el("circle", {cx: 60, cy: 60, r: R, fill: "none", stroke: p[2], "stroke-width": 16, "stroke-dasharray": len + " " + (C - len), "stroke-dashoffset": -off, transform: "rotate(-90 60 60)"}, d);
    off += len;
  });
  var tx = el("text", {x: 60, y: 66, "text-anchor": "middle", "font-size": 18, "font-weight": 700, fill: "#e8eefb"}, d); tx.textContent = Math.round(100 * (sc.inShelters + sc.safeLand) / tot) + "%";
  $("outlg").innerHTML = parts.map(function(p){ return "<span style='--c:" + p[2] + "'>" + p[0] + ": <b style='color:#e8eefb'>" + fmt(p[1]) + "</b></span>"; }).join("") +
    "<span style='--c:#64748b'>Total population: <b style='color:#e8eefb'>" + fmt(sc.initial) + "</b></span>";
  var o = M.ops, items = [["BFS", o.bfs, "#38bdf8"], ["DFS", o.dfs, "#22c55e"], ["Dijkstra", o.dijkstra, "#a78bfa"], ["Heap", o.heap, "#fb923c"], ["Sorting", o.sort, "#f472b6"],
    ["BST", o.bst, "#facc15"], ["BIT (Fenwick)", o.bit, "#2dd4bf"], ["Expression", o.expr, "#f87171"], ["Topo sort", o.topo, "#94a3b8"]];
  var mxl = Math.log10(Math.max.apply(null, items.map(function(a){ return a[1]; })) + 1) || 1;
  $("ops").innerHTML = items.map(function(a){
)HTML";
    s += R"HTML(    return "<div class='opsrow'><span>" + a[0] + "</span><div class='bar'><b style='width:" + Math.max(2, 100 * Math.log10(a[1] + 1) / mxl) + "%;background:" + a[2] + "'></b></div><span style='text-align:right'>" + fmt(a[1]) + "</span></div>";
  }).join("") + "<div style='color:var(--muted);font-size:12px;margin-top:8px'>Total processing steps: <b style='color:#e8eefb'>" + fmt(o.total) + "</b> | Search-tree height " + M.bstHeight + "</div>";
  $("fxi").textContent = "infix   : " + M.formula.infix; $("fxp").textContent = "postfix : " + M.formula.postfix;
  $("lb").innerHTML = "<tr><th>#</th><th>Commander</th><th>Score</th><th>Ticks</th></tr>" + (D.leaderboard.map(function(r, i){
    return "<tr class='" + (r.me ? "me" : "") + "'><td>" + (i + 1) + "</td><td>" + r.name + "</td><td>" + r.score + "</td><td>" + r.ticks + "</td></tr>";
  }).join("") || "<tr><td colspan=4 style='color:var(--muted)'>No saved scores yet.</td></tr>");
  var dsa = [["Dynamic Array", "Map cells, per-node state, adjacency storage"], ["Stack", "Infix to postfix, postfix evaluation, DFS backtracking, what-if undo"],
    ["Queue (circular array)", "Evacuation task queue, BFS frontier"], ["Singly Linked List", "Evacuation route (shelter path)"],
    ["Circular Linked List", "Rescue boats, round-robin dispatch"], ["Doubly Linked List", "Time-travel history: rewind and forward"],
    ["Max-Heap / Min-Heap", "Emergency priority queue, Dijkstra, convoy arrivals"], ["Binary Search Tree", "Best-fit shelter and location-code search"],
    ["Binary Indexed Tree", "Live population counts and row-range queries"], ["Bubble, Selection, Insertion, Quick, Merge sort", "Risk ranking, algorithm comparison"],
    ["BFS, DFS, Dijkstra", "Routes, region labelling, safety field"], ["Topological sort (Kahn)", "Order of evacuation operations"]];
  $("dsa").innerHTML = dsa.map(function(a){ return "<div><b>" + a[0] + "</b><span>" + a[1] + "</span></div>"; }).join("");
  $("files").innerHTML = D.files.map(function(f){ return "<a href='" + f + "' target='_blank'>" + f + "</a>"; }).join("");
  $("foot").textContent = "FloodEscape BD - Data Structures & Algorithms project - dashboard generated " + M.generated;
  $("legend").innerHTML = [["#2f4a33", "Open ground"], ["#454d5e", "Road"], ["#1d4ed8", "River"], ["#38bdf8", "Flood water"], ["#c2410c", "House"], ["#fde68a", "School"],
    ["#f8fafc", "Hospital"], ["#22c55e", "Shelter"], ["#a78bfa", "Shelter full"], ["#7f1d1d", "Road blocked"], ["#f0abfc", "Evacuation route"], ["#f59e0b", "Rescue boat"]]
    .map(function(a){ return "<span><i class='sw' style='background:" + a[0] + "'></i>" + a[1] + "</span>"; }).join("");
})();

// ---- controller --------------------------------------------------------------
var slider = $("slider"); slider.max = frames.length - 1;
function render(i){
  cur = Math.max(0, Math.min(frames.length - 1, i)); var f = frames[cur];
  slider.value = cur; $("tickl").textContent = "Tick " + f.t + " / " + frames[frames.length - 1].t + "  -  " + f.lv.toFixed(2) + " m";
  updKpis(f); drawMap(f); drawPrio(f); drawShelters(f); drawEvents(f);
  cursors.forEach(function(c){ c(f); });
}
function stop(){ playing = false; clearInterval(timer); $("play").innerHTML = "&#9654; Start"; }
function play(){
  if (cur >= frames.length - 1) cur = 0;
  playing = true; $("play").innerHTML = "&#10074;&#10074; Pause";
  clearInterval(timer);
  timer = setInterval(function(){ if (cur >= frames.length - 1) { stop(); return; } render(cur + 1); }, 420 / Number($("speed").value));
}
$("play").onclick = function(){ playing ? stop() : play(); };
$("speed").onchange = function(){ if (playing) play(); };
slider.oninput = function(){ render(Number(slider.value)); };
Array.prototype.forEach.call(document.querySelectorAll(".vbtn"), function(b){
  b.onclick = function(){ view = Number(b.getAttribute("data-v")); Array.prototype.forEach.call(document.querySelectorAll(".vbtn"), function(o){ o.classList.toggle("on", o === b); }); render(cur); };
});
document.addEventListener("keydown", function(e){
  if (e.key === " ") { e.preventDefault(); playing ? stop() : play(); }
  else if (e.key === "ArrowRight") render(cur + 1); else if (e.key === "ArrowLeft") render(cur - 1);
});
// tooltip
var tip = $("tip"), wrap = document.querySelector(".mapwrap");
map.addEventListener("mousemove", function(e){
  var r = map.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / r.width * W), y = Math.floor((e.clientY - r.top) / r.height * H);
  if (x < 0 || y < 0 || x >= W || y >= H) { tip.style.display = "none"; return; }
  var i = y * W + x, f = frames[cur], t = D.types.charAt(i), lb = D.labels[i] || "(" + x + "," + y + ")";
  var h = "<b>" + lb + "</b> - " + TN[t] + "<br>Water: " + f.depth[i].toFixed(2) + " m";
  if (f.pop[i] > 0) h += "<br>People: " + f.pop[i];
  if (t === "=" ) h += "<br>" + (f.k.charAt(i) === "1" ? "<span style='color:#fca5a5'>Road blocked</span>" : f.k.charAt(i) === "2" ? "Sandbag protection" : "Road open");
  if (t === "A" && shelterOf[i] !== undefined) { var s = f.sh[shelterOf[i]]; h += "<br>Shelter: " + s[0] + " inside, " + s[1] + " arriving, capacity " + s[2] + " (" + SN[s[3]] + ")"; }
  tip.innerHTML = h; tip.style.display = "block";
  var wr = wrap.getBoundingClientRect(); tip.style.left = Math.min(wr.width - 230, e.clientX - wr.left + 14) + "px"; tip.style.top = (e.clientY - wr.top + 14) + "px";
});
map.addEventListener("mouseleave", function(){ tip.style.display = "none"; });
render(frames.length - 1);
})();

</script>
</body>
</html>
)HTML";
    return s;
}
