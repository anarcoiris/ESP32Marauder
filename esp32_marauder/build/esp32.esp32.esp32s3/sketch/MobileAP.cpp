#line 1 "C:\\Users\\soyko\\Documents\\esp32_marauder\\ESP32Marauder\\esp32_marauder\\MobileAP.cpp"
#include "MobileAP.h"
#include "CommandLine.h"
#include "WiFiScan.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

extern CommandLine cli_obj;
extern WiFiScan wifi_scan_obj;

#define LOG_BUFFER_SIZE 32768
static char logBuffer[LOG_BUFFER_SIZE];
static size_t logHead = 0;
static bool logWrapped = false;
static uint32_t logSeq = 0;
static SemaphoreHandle_t logMutex = nullptr;

static void ensureLogMutex() {
  if (!logMutex && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
    logMutex = xSemaphoreCreateMutex();
  }
}

void mobileLogWrite(uint8_t c) {
  ensureLogMutex();
  bool locked = false;
  if (logMutex && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
    locked = (xSemaphoreTake(logMutex, pdMS_TO_TICKS(5)) == pdTRUE);
  }
  logBuffer[logHead] = (char)c;
  logHead = (logHead + 1) % LOG_BUFFER_SIZE;
  if (logHead == 0) logWrapped = true;
  logSeq++;
  if (locked) {
    xSemaphoreGive(logMutex);
  }
}

uint32_t getMobileLogSeq() {
  return logSeq;
}

String getMobileLogs() {
  ensureLogMutex();
  bool locked = false;
  if (logMutex && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
    locked = (xSemaphoreTake(logMutex, pdMS_TO_TICKS(25)) == pdTRUE);
  }

  String out = "";
  size_t totalLen = logWrapped ? LOG_BUFFER_SIZE : logHead;
  out.reserve(totalLen + 1);
  if (logWrapped) {
    for (size_t i = logHead; i < LOG_BUFFER_SIZE; i++) {
      out += logBuffer[i];
    }
  }
  for (size_t i = 0; i < logHead; i++) {
    out += logBuffer[i];
  }

  if (locked) {
    xSemaphoreGive(logMutex);
  }
  return out;
}

const char MOBILE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Flipper Killer S3</title>
<style>
:root{--bg:#090d13;--panel:#0f1923;--panel2:#152030;--border:#1e3a5f;--ac:#00d4ff;--ac2:#0055ff;--danger:#ff4040;--warn:#ff9500;--ok:#00c851;--text:#d0e8ff;--mut:#6a9abf}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--text);font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;padding-bottom:24px}
header{background:linear-gradient(135deg,#0a1628,#0f2540);border-bottom:1px solid var(--border);padding:12px 16px;display:flex;align-items:center;justify-content:space-between;position:sticky;top:0;z-index:10}
.logo{display:flex;align-items:center;gap:10px}
.logo-icon{width:34px;height:34px;background:linear-gradient(135deg,var(--ac),var(--ac2));border-radius:9px;display:flex;align-items:center;justify-content:center;font-size:20px}
h1{font-size:1rem;font-weight:700;color:#fff;line-height:1.15}
h1 small{font-size:0.63rem;color:var(--mut);font-weight:400;display:block}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ok);animation:blink 2s infinite}
.dot.warn{background:var(--warn)}
.dot.off{background:var(--danger)}
@keyframes blink{0%,100%{opacity:1}50%{opacity:.4}}
.btn-help{background:rgba(0,212,255,.1);border:1px solid var(--border);color:var(--ac);border-radius:20px;padding:6px 12px;font-size:.75rem;cursor:pointer}
.modebar{background:var(--panel);border-bottom:1px solid var(--border);padding:8px 12px;display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px}
.mode-info{display:flex;flex-direction:column;gap:2px;flex:1;min-width:170px}
.mode-title{font-size:.75rem;font-weight:700;color:#fff;display:flex;align-items:center;gap:6px}
.mode-sub{font-size:.64rem;color:var(--mut);line-height:1.3}
.mode-ctrl{display:flex;align-items:center;gap:6px}
.mbtn{background:var(--panel2);border:1px solid var(--border);color:var(--mut);border-radius:8px;padding:6px 10px;font-size:.72rem;font-weight:700;cursor:pointer;transition:.15s}
.mbtn.on{background:rgba(255,149,0,.15);border-color:var(--warn);color:#ffb060}
.msel{background:var(--panel2);border:1px solid var(--border);color:var(--text);border-radius:8px;padding:5px 7px;font-size:.72rem;font-family:monospace}
#banner{display:none;background:rgba(255,149,0,.12);border-bottom:1px solid rgba(255,149,0,.35);color:#ffd080;font-size:.72rem;padding:7px 14px;text-align:center}
#banner.ok{background:rgba(0,200,81,.12);border-color:rgba(0,200,81,.35);color:#80ffaa}
#tut{position:fixed;inset:0;background:rgba(0,0,0,.88);z-index:100;display:flex;align-items:center;justify-content:center;padding:18px;backdrop-filter:blur(4px)}
.tc{background:linear-gradient(135deg,#0f1923,#152030);border:1px solid var(--ac);border-radius:16px;padding:22px;max-width:360px;width:100%;box-shadow:0 0 40px rgba(0,212,255,.2)}
.tdots{display:flex;gap:7px;justify-content:center;margin-bottom:18px}
.tdot{width:8px;height:8px;border-radius:50%;background:var(--border);transition:.3s}
.tdot.a{background:var(--ac)}.tdot.d{background:var(--ok)}
.tico{font-size:2.4rem;text-align:center;margin-bottom:10px}
.ttitle{font-size:1.05rem;font-weight:700;color:#fff;text-align:center;margin-bottom:8px}
.tdesc{font-size:.83rem;color:var(--mut);line-height:1.65;text-align:center;margin-bottom:14px}
.tdesc b{color:var(--text)}
.tcmd{background:rgba(0,212,255,.08);border:1px solid rgba(0,212,255,.25);border-radius:8px;padding:10px 12px;font-size:.76rem;color:var(--ac);font-family:monospace;white-space:pre;margin-bottom:16px}
.tnav{display:flex;gap:8px}
.tnav button{flex:1;padding:10px;border-radius:8px;border:none;font-size:.85rem;font-weight:700;cursor:pointer;transition:.15s}
.tskip{background:rgba(255,255,255,.06);color:var(--mut)}
.tnxt{background:linear-gradient(135deg,var(--ac),var(--ac2));color:#fff}
.tfin{background:linear-gradient(135deg,#00c851,#00864a);color:#fff}
.tabs{display:flex;border-bottom:1px solid var(--border);background:var(--panel);padding:0 10px;overflow-x:auto}
.tab{padding:11px 14px;font-size:.76rem;font-weight:600;color:var(--mut);cursor:pointer;border-bottom:2px solid transparent;transition:.2s;white-space:nowrap}
.tab.on{color:var(--ac);border-bottom-color:var(--ac)}
.panel{display:none;padding:12px}.panel.on{display:block}
.sec{font-size:.68rem;color:var(--mut);font-weight:600;text-transform:uppercase;letter-spacing:.1em;margin-bottom:8px;margin-top:2px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-bottom:12px}
.cb{background:var(--panel2);border:1px solid var(--border);color:var(--text);padding:12px 8px;border-radius:10px;font-size:.77rem;font-weight:600;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:3px;transition:.15s;text-align:center}
.cb:active{transform:scale(.96)}
.cb .em{font-size:1.35rem}.cb .lb{font-size:.72rem}
.cb .hi{font-size:.61rem;color:var(--mut);font-weight:400;line-height:1.3;margin-top:1px}
.cb.acc{background:rgba(0,212,255,.07);border-color:rgba(0,212,255,.28);color:var(--ac)}
.cb.red{background:rgba(255,64,64,.1);border-color:rgba(255,64,64,.35);color:#ff7070;grid-column:span 2}
.cb.orn{background:rgba(255,149,0,.08);border-color:rgba(255,149,0,.3);color:#ffb060}
.cb.wide{grid-column:span 2}
.th{display:flex;align-items:center;justify-content:space-between;padding:10px 14px 4px}
.tl{font-size:.7rem;color:var(--mut);font-weight:600;text-transform:uppercase;letter-spacing:.08em;display:flex;align-items:center;gap:6px}
.tlive{width:6px;height:6px;border-radius:50%;background:var(--ok);animation:blink 1.5s infinite}
.tbtns{display:flex;gap:6px}
.tclr{background:none;border:1px solid var(--border);color:var(--mut);font-size:.7rem;padding:3px 8px;border-radius:5px;cursor:pointer}
#term{background:#000;color:#39ff14;font-family:'Courier New',monospace;font-size:.74rem;padding:10px;margin:6px 14px;border-radius:8px;border:1px solid #152015;height:220px;overflow-y:auto;white-space:pre-wrap;word-break:break-all;line-height:1.45}
.cli{padding:0 14px 14px;display:flex;flex-direction:column;gap:8px}
.crow{display:flex;gap:6px}
.cinput{flex:1;background:var(--panel2);border:1px solid var(--border);color:#fff;padding:10px 12px;border-radius:8px;font-size:.84rem;font-family:monospace}
.cinput:focus{outline:none;border-color:var(--ac)}
.csend{background:linear-gradient(135deg,var(--ac),var(--ac2));color:#000;border:none;padding:0 16px;border-radius:8px;font-weight:700;font-size:.84rem;cursor:pointer}
.chips{display:flex;flex-wrap:wrap;gap:5px}
.chip{background:rgba(0,212,255,.07);border:1px solid rgba(0,212,255,.18);color:var(--mut);font-size:.64rem;padding:4px 9px;border-radius:12px;cursor:pointer;font-family:monospace;transition:.15s}
.chip:active{background:rgba(0,212,255,.18);color:var(--ac)}
</style>
</head>
<body>

<header>
  <div class="logo">
    <div class="logo-icon">&#x26A1;</div>
    <h1>Flipper Killer S3<small id="subhdr">AP-Seguro (WIFI_AP_STA) &middot; 192.168.4.1</small></h1>
  </div>
  <div style="display:flex;align-items:center;gap:10px">
    <div class="dot" id="cdot"></div>
    <button class="btn-help" onclick="showTut()">&#x2753; Guia</button>
  </div>
</header>

<div class="modebar">
  <div class="mode-info">
    <div class="mode-title" id="mtitle">&#x1F6E1;&#xFE0F; Modo AP-Seguro (Por defecto)</div>
    <div class="mode-sub" id="msub">Escaneo AP multicanal y BLE sin desconectar el movil.</div>
  </div>
  <div class="mode-ctrl">
    <button class="mbtn" id="bbtn" onclick="toggleBurst()">&#x26A1; Rafaga: OFF</button>
    <select class="msel" id="bsec" onchange="setBurstDur()">
      <option value="10">10s</option>
      <option value="15" selected>15s</option>
      <option value="30">30s</option>
      <option value="60">60s</option>
    </select>
  </div>
</div>
<div id="banner"></div>

<div id="tut" style="display:none">
  <div class="tc">
    <div class="tdots" id="tdots"></div>
    <div class="tico" id="tico"></div>
    <div class="ttitle" id="ttitle"></div>
    <div class="tdesc" id="tdesc"></div>
    <div class="tcmd" id="tcmd" style="display:none"></div>
    <div class="tnav">
      <button class="tskip" onclick="hideTut()">Saltar</button>
      <button id="tnxt" onclick="nextStep()">Siguiente &rarr;</button>
    </div>
  </div>
</div>

<div class="tabs">
  <div class="tab on" onclick="switchTab('wifi',this)">&#x1F4E1; WiFi</div>
  <div class="tab" onclick="switchTab('ble',this)">&#x1F4FB; BLE</div>
  <div class="tab" onclick="switchTab('cap',this)">&#x1F3A3; Captura</div>
  <div class="tab" onclick="switchTab('sys',this)">&#x2699;&#xFE0F; Sistema</div>
</div>

<div class="panel on" id="panel-wifi">
  <p class="sec">Escaneo &amp; Reconocimiento</p>
  <div class="grid">
    <button class="cb acc" onclick="cmd('scanall')">
      <span class="em">&#x1F50D;</span><span class="lb">Scan AP / All</span>
      <span class="hi">Multicanal sin corte (o completo en Rafaga)</span>
    </button>
    <button class="cb" onclick="cmd('list -a')">
      <span class="em">&#x1F4CB;</span><span class="lb">Ver APs</span>
      <span class="hi">Lista las redes detectadas</span>
    </button>
    <button class="cb" onclick="cmd('sniffbeacon')">
      <span class="em">&#x1F4E1;</span><span class="lb">Sniff Beacons</span>
      <span class="hi">Descubre APs cercanos por canal</span>
    </button>
    <button class="cb" onclick="cmd('scansta')">
      <span class="em">&#x1F4F1;</span><span class="lb">Scan Stations</span>
      <span class="hi">Clientes WiFi (requiere Rafaga)</span>
    </button>
    <button class="cb" onclick="cmd('list -c')">
      <span class="em">&#x1F465;</span><span class="lb">Ver Stations</span>
      <span class="hi">Lista dispositivos detectados</span>
    </button>
    <button class="cb" onclick="cmd('clearlist -a')">
      <span class="em">&#x1F9F9;</span><span class="lb">Limpiar Listas</span>
      <span class="hi">Borra APs y Stations en RAM</span>
    </button>
    <button class="cb red" onclick="cmd('stopscan')">
      <span class="em">&#x1F6D1;</span><span class="lb">Detener Todo &mdash; stopscan</span>
    </button>
  </div>
</div>

<div class="panel" id="panel-ble">
  <p class="sec">Bluetooth Low Energy (100% paralelo sin cortes)</p>
  <div class="grid">
    <button class="cb acc" onclick="cmd('sniffbt')">
      <span class="em">&#x1F535;</span><span class="lb">BLE Scan</span>
      <span class="hi">Detecta dispositivos BT cercanos</span>
    </button>
    <button class="cb" onclick="cmd('list -b')">
      <span class="em">&#x1F4CB;</span><span class="lb">Ver BLE</span>
      <span class="hi">Lista los dispositivos encontrados</span>
    </button>
    <button class="cb orn" onclick="cmd('blespam -t applejuice')">
      <span class="em">&#x1F34E;</span><span class="lb">Apple Spam</span>
      <span class="hi">Notificaciones falsas a iPhone/iPad</span>
    </button>
    <button class="cb orn" onclick="cmd('blespam -t google')">
      <span class="em">&#x1F916;</span><span class="lb">Android Spam</span>
      <span class="hi">Notificaciones falsas a Android</span>
    </button>
    <button class="cb orn" onclick="cmd('blespam -t windows')">
      <span class="em">&#x1FA9F;</span><span class="lb">Windows Spam</span>
      <span class="hi">Popups Swift Pair en Windows</span>
    </button>
    <button class="cb orn" onclick="cmd('blespam -t samsung')">
      <span class="em">&#x1F4F2;</span><span class="lb">Samsung Spam</span>
      <span class="hi">Fast Pair en Galaxy/Samsung</span>
    </button>
    <button class="cb red" onclick="cmd('stopscan')">
      <span class="em">&#x1F6D1;</span><span class="lb">Detener Todo</span>
    </button>
  </div>
</div>

<div class="panel" id="panel-cap">
  <p class="sec">Captura Promiscua &amp; Analisis (usa Modo Rafaga)</p>
  <div class="grid">
    <button class="cb acc" onclick="cmd('sniffpmkid')">
      <span class="em">&#x1F510;</span><span class="lb">PMKID</span>
      <span class="hi">Captura handshakes WPA2 pasivamente</span>
    </button>
    <button class="cb" onclick="cmd('sniffpwn')">
      <span class="em">&#x1F608;</span><span class="lb">Pwnagotchi</span>
      <span class="hi">Detecta Pwnagotchis y WPA en el aire</span>
    </button>
    <button class="cb" onclick="cmd('sniffraw')">
      <span class="em">&#x1F4E6;</span><span class="lb">Raw Packets</span>
      <span class="hi">Captura todos los paquetes 802.11</span>
    </button>
    <button class="cb" onclick="cmd('sniffdeauth')">
      <span class="em">&#x1F575;&#xFE0F;</span><span class="lb">Sniff Deauth</span>
      <span class="hi">Detecta ataques de desautenticacion</span>
    </button>
    <button class="cb orn" onclick="cmd('remoteid scan')">
      <span class="em">&#x1F6E9;&#xFE0F;</span><span class="lb">RemoteID Scan</span>
      <span class="hi">Detecta drones y localiza al piloto</span>
    </button>
    <button class="cb wide" onclick="cmd('channel -s 6')">
      <span class="em">&#x1F4F6;</span><span class="lb">Canal 6 (mas comun)</span>
    </button>
    <button class="cb red" onclick="cmd('stopscan')">
      <span class="em">&#x1F6D1;</span><span class="lb">Detener Captura</span>
    </button>
  </div>
</div>

<div class="panel" id="panel-sys">
  <p class="sec">Dispositivo</p>
  <div class="grid">
    <button class="cb" onclick="cmd('help')">
      <span class="em">&#x1F4D6;</span><span class="lb">Ayuda</span>
      <span class="hi">Lista todos los comandos disponibles</span>
    </button>
    <button class="cb" onclick="cmd('memfree')">
      <span class="em">&#x1F9E0;</span><span class="lb">Memoria</span>
      <span class="hi">Muestra RAM libre disponible</span>
    </button>
    <button class="cb" onclick="cmd('settings')">
      <span class="em">&#x2699;&#xFE0F;</span><span class="lb">Settings</span>
      <span class="hi">Ver configuracion actual</span>
    </button>
    <button class="cb" onclick="showTut()">
      <span class="em">&#x2753;</span><span class="lb">Ver Guia</span>
      <span class="hi">Vuelve a mostrar el tutorial</span>
    </button>
    <button class="cb red" onclick="if(confirm('Reiniciar el dispositivo?'))cmd('reboot')">
      <span class="em">&#x1F504;</span><span class="lb">Reiniciar ESP32</span>
    </button>
  </div>
</div>

<div class="th">
  <div class="tl"><div class="tlive"></div> Terminal en vivo (32 KB)</div>
  <div class="tbtns">
    <button class="tclr" onclick="forceLog()">&#x21BB; refrescar</button>
    <button class="tclr" onclick="clearTerm()">x limpiar</button>
  </div>
</div>
<pre id="term">Conectado a Flipper Killer S3...
Esperando actividad. Pulsa un boton o escribe un comando.
Tip: usa el boton Guia [?] para el tutorial de inicio.
</pre>

<div class="cli">
  <div class="crow">
    <input type="text" class="cinput" id="ci" placeholder="Escribe un comando... (ej: scanall, help)" onkeydown="if(event.key==='Enter')send()">
    <button class="csend" onclick="send()">&#x23CE;</button>
  </div>
  <div class="chips">
    <span class="chip" onclick="fill('scanall')">scanall</span>
    <span class="chip" onclick="fill('stopscan')">stopscan</span>
    <span class="chip" onclick="fill('sniffbt')">sniffbt</span>
    <span class="chip" onclick="fill('remoteid scan')">remoteid</span>
    <span class="chip" onclick="fill('remoteid list')">rid list</span>
    <span class="chip" onclick="fill('sniffpmkid')">sniffpmkid</span>
    <span class="chip" onclick="fill('channel -s 6')">channel -s 6</span>
    <span class="chip" onclick="fill('list -a')">list -a</span>
    <span class="chip" onclick="fill('list -c')">list -c</span>
    <span class="chip" onclick="fill('list -b')">list -b</span>
    <span class="chip" onclick="fill('mobileap burst status')">burst status</span>
    <span class="chip" onclick="fill('help')">help</span>
    <span class="chip" onclick="fill('memfree')">memfree</span>
  </div>
</div>

<script>
var ST=[
  {i:'&#x26A1;',t:'Bienvenido a Flipper Killer S3',
   d:'Este dispositivo ejecuta <b>ESP32 Marauder</b>, firmware de auditoria WiFi y BLE.<br><br>Ahora incluye <b>Modo AP-Seguro</b> (por defecto, sin desconectar el movil) y <b>Modo Rafaga</b> para capturas promiscuas completas.',c:null},
  {i:'&#x1F6E1;&#xFE0F;',t:'Paso 1 - Modo AP-Seguro (Defecto)',
   d:'Con <b>Rafaga: OFF</b>, <b>scanall</b> y <b>BLE</b> corren en todos los canales manteniendo la conexion WiFi con tu movil sin cortes.',
   c:'scanall -> APs multicanal sin corte\nsniffbt -> BLE 100% paralelo'},
  {i:'&#x26A1;',t:'Paso 2 - Modo Rafaga (Burst)',
   d:'Activa <b>Rafaga: ON</b> y elige duracion (10-60s) para desbloquear <b>Stations, PMKID, PCAP y ataques</b>.<br><br>El AP se pausa brevemente, guarda todos los logs (32 KB) y vuelve solo.',
   c:'sniffpmkid / scansta / attack\n-> vuelve al AP con logs completos'},
  {i:'&#x2328;&#xFE0F;',t:'Paso 3 - Linea de comandos',
   d:'El campo inferior ejecuta <b>cualquier comando</b> de Marauder. Tambien puedes controlar el modo desde CLI.',
   c:'mobileap burst on 15\nmobileap burst off'},
  {i:'&#x1F6D1;',t:'Paso 4 - Detener operaciones',
   d:'El boton rojo <b>Detener Todo (stopscan)</b> para inmediatamente cualquier escaneo o ataque activo.<br><br>Si estas en mitad de una rafaga, una pulsacion larga en <b>SW2 (BOOT)</b> la cancela y reactiva el AP.',
   c:'stopscan -> detiene todo\nreboot   -> reinicia ESP32'}
];
var step=0;
function buildDots(){
  var d=document.getElementById('tdots');d.innerHTML='';
  for(var i=0;i<ST.length;i++){
    var s=document.createElement('div');
    s.className='tdot'+(i===step?' a':i<step?' d':'');
    d.appendChild(s);
  }
}
function renderStep(){
  var s=ST[step];
  document.getElementById('tico').innerHTML=s.i;
  document.getElementById('ttitle').textContent=s.t;
  document.getElementById('tdesc').innerHTML=s.d;
  var ce=document.getElementById('tcmd');
  if(s.c){ce.style.display='block';ce.textContent=s.c;}else{ce.style.display='none';}
  var nb=document.getElementById('tnxt');
  if(step===ST.length-1){nb.className='tfin';nb.textContent='Empezar!';}
  else{nb.className='tnxt';nb.innerHTML='Siguiente &rarr;';}
  buildDots();
}
function showTut(){step=0;document.getElementById('tut').style.display='flex';renderStep();}
function hideTut(){document.getElementById('tut').style.display='none';}
function nextStep(){if(step<ST.length-1){step++;renderStep();}else{hideTut();}}
if(!localStorage.getItem('fk_t2')){localStorage.setItem('fk_t2','1');showTut();}

function switchTab(id,el){
  document.querySelectorAll('.tab').forEach(function(t){t.classList.remove('on');});
  document.querySelectorAll('.panel').forEach(function(p){p.classList.remove('on');});
  el.classList.add('on');
  document.getElementById('panel-'+id).classList.add('on');
}

var burstOn=false,burstSec=15,wasOffline=false;
function renderMode(){
  var btn=document.getElementById('bbtn'),sel=document.getElementById('bsec');
  var mt=document.getElementById('mtitle'),ms=document.getElementById('msub'),sh=document.getElementById('subhdr');
  sel.value=String(burstSec);
  if(burstOn){
    btn.className='mbtn on';
    btn.innerHTML='&#x26A1; Rafaga: ON';
    mt.innerHTML='&#x26A1; Modo Rafaga ('+burstSec+'s)';
    ms.textContent='WiFi exclusivo por '+burstSec+'s y retorno automatico con logs completos.';
    sh.innerHTML='Modo Rafaga ('+burstSec+'s) &middot; 192.168.4.1';
  }else{
    btn.className='mbtn';
    btn.innerHTML='&#x26A1; Rafaga: OFF';
    mt.innerHTML='&#x1F6E1;&#xFE0F; Modo AP-Seguro (Por defecto)';
    ms.textContent='Escaneo AP multicanal y BLE sin desconectar el movil.';
    sh.innerHTML='AP-Seguro (WIFI_AP_STA) &middot; 192.168.4.1';
  }
}
function applyBurstHeaders(r){
  var b=r.headers.get('X-MobileAP-Burst'),s=r.headers.get('X-MobileAP-Sec');
  if(b!==null){burstOn=(b==='1');}
  if(s!==null&&parseInt(s,10)>=5){burstSec=parseInt(s,10);}
  renderMode();
}
function toggleBurst(){
  var next=!burstOn;
  fetch('/api/burst?en='+(next?1:0)+'&sec='+encodeURIComponent(document.getElementById('bsec').value))
    .then(function(r){applyBurstHeaders(r);forceLog();})
    .catch(function(){});
}
function setBurstDur(){
  var s=document.getElementById('bsec').value;
  fetch('/api/burst?en='+(burstOn?1:0)+'&sec='+encodeURIComponent(s))
    .then(function(r){applyBurstHeaders(r);})
    .catch(function(){});
}
function showBanner(msg,isOk){
  var b=document.getElementById('banner');
  if(!msg){b.style.display='none';return;}
  b.className=isOk?'ok':'';
  b.textContent=msg;
  b.style.display='block';
}

function cmd(v){
  fetch('/api/cmd?c='+encodeURIComponent(v)).then(function(){
    if(burstOn && /^(scan|sniff|attack|remoteid|evilportal|karma|wardrive)/i.test(v) && !/^sniffbt/i.test(v)){
      showBanner('Rafaga de '+burstSec+'s lanzada ('+v+'). El AP volvera automaticamente al finalizar...',false);
    }
    setTimeout(forceLog,250);
  }).catch(function(){});
}
function send(){var el=document.getElementById('ci'),v=el.value.trim();if(v){cmd(v);el.value='';}}
function fill(v){document.getElementById('ci').value=v;document.getElementById('ci').focus();}

var term=document.getElementById('term'),lastSeq='',lastTxt='';
function fetchLogs(force){
  fetch('/api/log').then(function(r){
    applyBurstHeaders(r);
    var seq=r.headers.get('X-Log-Seq')||'';
    return r.text().then(function(txt){return {seq:seq,txt:txt};});
  }).then(function(d){
    document.getElementById('cdot').className='dot';
    if(wasOffline){
      wasOffline=false;
      showBanner('FlipperKiller-AP reconectado. Logs completos cargados.',true);
      setTimeout(function(){showBanner('',true);},4500);
      force=true;
    }
    if(force||d.seq!==lastSeq||d.txt!==lastTxt){
      lastSeq=d.seq;lastTxt=d.txt;
      term.textContent=d.txt;
      term.scrollTop=term.scrollHeight;
    }
  }).catch(function(){
    wasOffline=true;
    document.getElementById('cdot').className=burstOn?'dot warn':'dot off';
    if(burstOn){
      showBanner('Rafaga en curso / reconectando a FlipperKiller-AP... No cierres esta pagina.',false);
    }else{
      showBanner('Esperando respuesta de 192.168.4.1...',false);
    }
  });
}
function forceLog(){fetchLogs(true);}
function clearTerm(){term.textContent='[Terminal limpiado en pantalla]\n';lastTxt='';}
setInterval(function(){fetchLogs(false);},1000);
fetchLogs(true);
</script>
</body>
</html>
)rawliteral";

MobileAPClass MobileAP;

void MobileAPClass::begin() {
  pinMode(0, INPUT_PULLUP);
  ensureLogMutex();
}

bool MobileAPClass::isExclusiveWifiMode(uint8_t scan_mode) {
  if (scan_mode == WIFI_SCAN_OFF || scan_mode == WIFI_SCAN_AP_MOBILE)
    return false;

  switch (scan_mode) {
    case BT_SCAN_ALL:
    case BT_SCAN_SKIMMERS:
    case BT_SCAN_AIRTAG:
    case BT_SCAN_FLIPPER:
    case BT_SCAN_ANALYZER:
    case BT_SCAN_AIRTAG_MON:
    case BT_SCAN_FLOCK:
    case BT_SCAN_SIMPLE:
    case BT_SCAN_SIMPLE_TWO:
    case BT_SCAN_RAYBAN:
    case BT_SCAN_FOX_HUNT:
    case BT_SCAN_IBEACON:
    case BT_ATTACK_SOUR_APPLE:
    case BT_ATTACK_SWIFTPAIR_SPAM:
    case BT_ATTACK_SPAM_ALL:
    case BT_ATTACK_SAMSUNG_SPAM:
    case BT_ATTACK_GOOGLE_SPAM:
    case BT_ATTACK_FLIPPER_SPAM:
    case BT_ATTACK_APPLE_JUICE:
    case BT_ATTACK_FINDMY_LIVE:
    case BT_SPOOF_AIRTAG:
    case WIFI_SCAN_GPS_DATA:
    case WIFI_SCAN_GPS_NMEA:
    case GPS_TRACKER:
    case GPS_POI:
    case WIFI_SCAN_DISPLAY_AP_INFO:
    case WIFI_PING_SCAN:
    case WIFI_ARP_SCAN:
    case WIFI_PORT_SCAN_ALL:
    case WIFI_SCAN_SSH:
    case WIFI_SCAN_TELNET:
    case WIFI_SCAN_SMTP:
    case WIFI_SCAN_DNS:
    case WIFI_SCAN_HTTP:
    case WIFI_SCAN_HTTPS:
    case WIFI_SCAN_RDP:
      return false;
    default:
      return true;
  }
}

void MobileAPClass::setBurstEnabled(bool en, uint16_t duration_sec) {
  this->burst_enabled = en;
  if (duration_sec > 0) {
    if (duration_sec < 5) duration_sec = 5;
    if (duration_sec > 300) duration_sec = 300;
    this->burst_duration_sec = duration_sec;
  }
  Serial.printf("[MobileAP] Modo Rafaga (Burst): %s (%us)\r\n",
                this->burst_enabled ? "ON" : "OFF",
                (unsigned)this->burst_duration_sec);
}

uint32_t MobileAPClass::getBurstRemainingSec() const {
  if (!this->burst_active) return 0;
  long rem = (long)(this->burst_end_ms - millis());
  if (rem <= 0) return 0;
  return (uint32_t)((rem + 999) / 1000);
}

bool MobileAPClass::enqueueCommand(const String& cmd) {
  bool ok = false;
  portENTER_CRITICAL(&this->cmd_mux);
  if (this->cmd_count < CMD_QUEUE_SIZE) {
    this->cmd_queue[this->cmd_tail] = cmd;
    this->cmd_tail = (this->cmd_tail + 1) % CMD_QUEUE_SIZE;
    this->cmd_count++;
    this->last_enqueue_ms = millis();
    ok = true;
  }
  portEXIT_CRITICAL(&this->cmd_mux);
  return ok;
}

bool MobileAPClass::popCommand(String& out_cmd) {
  bool has = false;
  portENTER_CRITICAL(&this->cmd_mux);
  if (this->cmd_count > 0 && (millis() - this->last_enqueue_ms) >= 120) {
    out_cmd = this->cmd_queue[this->cmd_head];
    this->cmd_queue[this->cmd_head] = "";
    this->cmd_head = (this->cmd_head + 1) % CMD_QUEUE_SIZE;
    this->cmd_count--;
    has = true;
  }
  portEXIT_CRITICAL(&this->cmd_mux);
  return has;
}

void MobileAPClass::registerRoutes() {
  // Pagina principal WebUI
  this->server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", MOBILE_HTML);
  });

  // Endpoints de portal cautivo para redirigir a /
  this->server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });
  this->server.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });

  // Endpoint: Configuracion de modo Rafaga (Burst)
  this->server.on("/api/burst", HTTP_GET, [this](AsyncWebServerRequest *request) {
    bool en = this->burst_enabled;
    uint16_t sec = this->burst_duration_sec;
    if (request->hasParam("en")) {
      en = (request->getParam("en")->value() == "1");
    }
    if (request->hasParam("sec")) {
      sec = (uint16_t)request->getParam("sec")->value().toInt();
    }
    this->setBurstEnabled(en, sec);
    AsyncWebServerResponse *resp = request->beginResponse(200, "text/plain", "OK");
    resp->addHeader("X-MobileAP-Burst", this->burst_enabled ? "1" : "0");
    resp->addHeader("X-MobileAP-Sec", String(this->burst_duration_sec));
    request->send(resp);
  });

  // Endpoint: Ejecucion de comando CLI (encolado hacia loopTask)
  this->server.on("/api/cmd", HTTP_GET, [this](AsyncWebServerRequest *request) {
    if (request->hasParam("c")) {
      String command = request->getParam("c")->value();
      command.trim();
      Serial.print(F("[WebUI] Comando recibido: "));
      Serial.println(command);
      if (this->enqueueCommand(command)) {
        request->send(200, "text/plain", "OK");
      } else {
        request->send(503, "text/plain", "Queue full");
      }
    } else {
      request->send(400, "text/plain", "Missing cmd parameter");
    }
  });

  // Endpoint: Logs en vivo de Marauder (buffer circular de 32 KB + headers de estado)
  this->server.on("/api/log", HTTP_GET, [this](AsyncWebServerRequest *request) {
    uint32_t seq = getMobileLogSeq();
    AsyncWebServerResponse *resp = request->beginResponse(200, "text/plain", getMobileLogs());
    resp->addHeader("X-Log-Seq", String(seq));
    resp->addHeader("X-MobileAP-Burst", this->burst_enabled ? "1" : "0");
    resp->addHeader("X-MobileAP-Sec", String(this->burst_duration_sec));
    resp->addHeader("Cache-Control", "no-store");
    request->send(resp);
  });

  // Fallback para cualquier otra ruta de portal cautivo
  this->server.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });
}

void MobileAPClass::startAP() {
  if (this->ap_active) return;
  Serial.println(F("\n[MobileAP] Iniciando SoftAP Standalone (WIFI_AP_STA)..."));

  this->wifi_managed = true;
  WiFi.mode(WIFI_AP_STA);
  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP("FlipperKiller-AP", "flipperkiller");
  WiFi.setTxPower(WIFI_POWER_13dBm);
  delay(100);

  this->dnsServer.start(53, "*", apIP);

  if (!this->routes_registered) {
    this->registerRoutes();
    this->routes_registered = true;
  }

  this->server.begin();
  this->ap_active = true;

  Serial.println(F("[MobileAP] Red Wi-Fi lista: FlipperKiller-AP (pass: flipperkiller)"));
  Serial.println(F("[MobileAP] Accede desde el movil a: http://192.168.4.1"));
  Serial.printf("[MobileAP] Modo actual: %s (%us)\r\n",
                this->burst_enabled ? "RAFAGA (Burst)" : "AP-SEGURO (sin cortes)",
                (unsigned)this->burst_duration_sec);
}

void MobileAPClass::stopAP(bool for_burst) {
  if (!this->ap_active) return;
  this->dnsServer.stop();
  this->server.end();
  WiFi.softAPdisconnect(true);
  if (for_burst) {
    WiFi.mode(WIFI_OFF);
  } else {
    WiFi.enableAP(false);
  }
  this->ap_active = false;
  if (!for_burst) {
    Serial.println(F("[MobileAP] SoftAP detenido."));
  }
}

void MobileAPClass::enterBurstNow() {
  if (this->burst_active) return;
  Serial.printf("[MobileAP] Iniciando rafaga temporizada (%us). Pausando SoftAP...\r\n",
                (unsigned)this->burst_duration_sec);
  this->stopAP(true);
  this->burst_active = true;
  this->burst_end_ms = millis() + (unsigned long)this->burst_duration_sec * 1000UL;
}

void MobileAPClass::endBurst(bool aborted) {
  if (!this->burst_active) return;
  this->burst_active = false;

  wifi_scan_obj.StartScan(WIFI_SCAN_OFF);

  if (aborted) {
    Serial.println(F("\n[MobileAP] Rafaga abortada manualmente. Reactivando FlipperKiller-AP..."));
  } else {
    Serial.printf("\n[MobileAP] Rafaga de %us completada. Reactivando FlipperKiller-AP...\r\n",
                  (unsigned)this->burst_duration_sec);
  }

  this->startAP();
}

void MobileAPClass::update() {
  // Manejo del boton fisico BOOT (SW2 en GPIO 0)
  if (digitalRead(0) == LOW) {
    if (!this->button_pressed) {
      this->button_pressed = true;
      this->button_press_start = millis();
    } else if (millis() - this->button_press_start > 1200) {
      if (this->burst_active) {
        this->endBurst(true);
      } else if (this->ap_active) {
        this->stopAP(false);
      } else {
        this->startAP();
      }
      this->button_pressed = false;
      while (digitalRead(0) == LOW) delay(50);
    }
  } else {
    this->button_pressed = false;
  }

  if (this->ap_active) {
    this->dnsServer.processNextRequest();
  }

  if (this->burst_active && (long)(millis() - this->burst_end_ms) >= 0) {
    this->endBurst(false);
  }

  String queued_cmd;
  if (this->popCommand(queued_cmd)) {
    cli_obj.runCommand(queued_cmd);
  }
}
