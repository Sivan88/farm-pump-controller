#pragma once
// Single-page dashboard served by the ESP32 itself. No external assets,
// so it works on the farm LAN / AP mode without internet.
static const char DASHBOARD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Farm Pump Controller</title>
<style>
body{font-family:system-ui,sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:14px}
h1{font-size:19px;margin:2px 0} .sub{color:#94a3b8;font-size:12px;margin-bottom:12px}
.card{background:#1e293b;border-radius:12px;padding:14px;margin-bottom:12px}
.row{display:flex;gap:10px;flex-wrap:wrap}.grow{flex:1;min-width:130px}
.big{font-size:38px;font-weight:700}.lbl{color:#94a3b8;font-size:12px;text-transform:uppercase}
.bar{height:18px;background:#334155;border-radius:9px;overflow:hidden;margin:8px 0}
.fill{height:100%;background:linear-gradient(90deg,#0284c7,#38bdf8);transition:width .5s}
button{background:#334155;color:#e2e8f0;border:0;border-radius:9px;padding:11px 14px;font-size:15px;cursor:pointer}
button.on{background:#0284c7}button.go{background:#16a34a}button.stop{background:#dc2626}
button:disabled{opacity:.45}
.pill{display:inline-block;padding:3px 10px;border-radius:99px;background:#334155;font-size:13px}
.ok{color:#4ade80}.bad{color:#f87171}.warn{color:#fbbf24}
input,select{background:#0f172a;color:#e2e8f0;border:1px solid #475569;border-radius:8px;padding:9px;font-size:15px}
label{font-size:13px;color:#94a3b8;display:block;margin:8px 0 3px}
#log{font-family:monospace;font-size:12px;white-space:pre-wrap;max-height:170px;overflow:auto}
progress{width:100%;height:18px}
</style></head><body>
<h1>Farm Pump Controller</h1>
<div class="sub"><span id="fw"></span> · <span id="hw"></span> · <span id="clock"></span> · <span id="net"></span></div>

<div class="card"><div class="lbl">Tank level</div>
<div class="big"><span id="lvl">--</span>%</div>
<div class="bar"><div class="fill" id="lvlbar" style="width:0%"></div></div>
<div><span id="litres"></span> L · <span id="depth"></span> m · start &lt;<span id="sl"></span>% · stop <span id="tl"></span>%</div></div>

<div class="card"><div class="row">
<div class="grow"><div class="lbl">Pump</div><div class="big" id="pump" style="font-size:26px">--</div>
<div id="elec"></div><div id="inhibit" class="warn"></div><div id="fault" class="bad"></div></div>
<div class="grow"><div class="lbl">Inputs</div><div id="inputs" style="font-size:14px;line-height:1.7"></div></div>
</div></div>

<div class="card"><div class="lbl">Mode</div><div class="row" style="margin-top:8px">
<button id="mAUTO" onclick="cmd('mode','AUTO')">AUTO</button>
<button id="mMANUAL" onclick="cmd('mode','MANUAL')">MANUAL</button>
<button id="mOFF" onclick="cmd('mode','OFF')">OFF</button></div>
<div class="row" style="margin-top:10px">
<button class="go" onclick="cmd('start')">Start pump</button>
<button class="stop" onclick="cmd('stop')">Stop</button>
<button onclick="cmd('reset')">Reset fault</button></div>
<div id="msg" style="margin-top:8px"></div></div>

<div class="card"><div class="lbl">Settings</div>
<label>Night window start</label><input type="time" id="nStart">
<label>Night window end</label><input type="time" id="nEnd">
<label>AUTO start level %</label><input type="number" id="startLvl" min="5" max="95">
<label>Stop level %</label><input type="number" id="stopLvl" min="10" max="99">
<label>Max run minutes</label><input type="number" id="maxRun" min="1" max="600">
<label>Bench level % (set simulated tank)</label>
<input type="range" id="setLvl" min="0" max="100" style="width:100%">
<div class="row" style="margin-top:10px"><button class="on" onclick="saveSettings()">Save settings</button>
<button onclick="syncTime()">Sync clock from phone</button></div></div>

<div class="card"><div class="lbl">WiFi setup</div>
<div id="wifiInfo" style="margin:6px 0"></div>
<label>Home / farm router WiFi name (SSID)</label><input type="text" id="wifiSsid" style="width:92%" autocomplete="off">
<label>WiFi password</label><input type="password" id="wifiPass" style="width:92%">
<div class="row" style="margin-top:10px"><button class="on" onclick="saveWifi()">Save WiFi &amp; reboot</button>
<button onclick="forgetWifi()">Forget WiFi</button></div>
<div class="sub">After saving, device reboots and joins your router. Reconnect phone to same WiFi and open http://farmpump.local . If password is wrong, device returns to FarmPump-Setup AP after ~20 s.</div></div>

<div class="card"><div class="lbl">Firmware OTA update</div>
<div id="otaInfo" style="margin:6px 0"></div>
<input type="file" id="otaFile" accept=".bin">
<progress id="otaProg" value="0" max="100" style="display:none"></progress>
<div id="otaStatus"></div>
<div class="row" style="margin-top:10px"><button class="on" id="otaBtn" onclick="doOta()">Upload &amp; update</button></div>
<div class="sub">Pump must be stopped. Do not power off during update. Device reboots automatically.</div></div>

<div class="card"><div class="lbl">Last fill</div><div id="fill">--</div></div>
<div class="card"><div class="lbl">Event log</div><div id="log"></div></div>

<script>
let S=null;
async function poll(){try{let r=await fetch('/api/status');S=await r.json();render();}catch(e){}}
function pill(t,ok){return '<span class="pill '+(ok?'ok':'bad')+'">'+t+'</span> ';}
function render(){if(!S)return;
 fw.textContent='Firmware '+S.firmware;hw.textContent=S.hardware;
 clock.textContent=S.timeSynced?S.time:'clock not synced';net.textContent=S.ip+(S.wifiSta?' (WiFi)':' (AP setup)');
 lvl.textContent=S.levelPct.toFixed(1);lvlbar.style.width=S.levelPct+'%';
 litres.textContent=Math.round(S.litres).toLocaleString();depth.textContent=S.depthM.toFixed(2);
 sl.textContent=S.settings.startLevel;tl.textContent=S.settings.stopLevel;
 pump.textContent=S.state;pump.className='big '+(S.state=='RUNNING'?'ok':S.state=='FAULT'?'bad':'');
 elec.textContent=S.currentA.toFixed(1)+' A · '+Math.round(S.voltageV)+' V · '+Math.round(S.flowLMin)+' L/min'+(S.runSeconds?' · run '+Math.floor(S.runSeconds/60)+'m '+(S.runSeconds%60)+'s':'');
 inhibit.textContent=S.inhibit?('Start inhibited: '+S.inhibit):'';
 fault.textContent=S.fault?('FAULT: '+S.fault):'';
 let i=S.inputs;
 inputs.innerHTML=pill('Changeover '+(i.changeoverBorewell?'BOREWELL':'VFD'),i.changeoverBorewell)
  +pill('Phase '+(i.phaseHealthy?'OK':'FAIL'),i.phaseHealthy)
  +pill('Overload '+(i.overloadTripped?'TRIP':'OK'),!i.overloadTripped)
  +pill('Float HH '+(i.floatHH?'UP':'OK'),!i.floatHH)
  +pill('E-stop '+(i.estopHealthy?'OK':'PRESSED'),i.estopHealthy)
  +pill('Night window '+(S.inNightWindow?'IN':'OUT'),S.inNightWindow);
 ['AUTO','MANUAL','OFF'].forEach(m=>document.getElementById('m'+m).className=(S.mode==m?'on':''));
 if(document.activeElement.tagName!='INPUT'){
  nStart.value=S.settings.nightStart;nEnd.value=S.settings.nightEnd;
  startLvl.value=S.settings.startLevel;stopLvl.value=S.settings.stopLevel;maxRun.value=S.settings.maxRunMin;
  setLvl.value=S.levelPct;}
 wifiInfo.textContent=S.wifiSta?('Connected to '+S.wifiSsid+' · '+S.ip):'AP setup mode — enter router WiFi below';
 otaInfo.textContent='Current: '+S.firmware+' · OTA status: '+S.otaStatus+(S.otaBytes?' · '+S.otaBytes+' bytes':'');
 fill.textContent=S.lastFill.valid?(S.lastFill.startPct.toFixed(1)+'% -> '+S.lastFill.endPct.toFixed(1)+'% · '
   +Math.round(S.lastFill.litres).toLocaleString()+' L · '+Math.floor(S.lastFill.durationS/60)+'m '+(S.lastFill.durationS%60)+'s'):'No fill yet this boot';
 log.textContent=S.events.join('\n');log.scrollTop=log.scrollHeight;
}
async function post(url,obj){let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(obj)});
 let j=await r.json().catch(()=>({}));msg.textContent=j.message||'';msg.className=j.ok?'ok':'bad';poll();}
function cmd(c,v){post('/api/command',{cmd:c,value:v||''});}
function saveSettings(){post('/api/settings',{nightStart:nStart.value,nightEnd:nEnd.value,
 startLevel:+startLvl.value,stopLevel:+stopLvl.value,maxRunMin:+maxRun.value});}
setLvl.onchange=()=>post('/api/command',{cmd:'set_level',value:+setLvl.value});
function saveWifi(){if(!wifiSsid.value){msg.textContent='Enter WiFi name';return;}
 post('/api/wifi',{ssid:wifiSsid.value,password:wifiPass.value});}
function forgetWifi(){post('/api/wifi',{ssid:'__forget__',password:''});}
function syncTime(){post('/api/command',{cmd:'set_time',value:Math.floor(Date.now()/1000)});}
function doOta(){let f=otaFile.files[0];if(!f){otaStatus.textContent='Select a .bin file first';return;}
 if(!f.name.endsWith('.bin')){otaStatus.textContent='File must be .bin';return;}
 let fd=new FormData();fd.append('firmware',f);
 let x=new XMLHttpRequest();x.open('POST','/api/ota');
 otaProg.style.display='block';otaBtn.disabled=true;
 x.upload.onprogress=e=>{if(e.lengthComputable){let p=Math.round(e.loaded/e.total*100);
   otaProg.value=p;otaStatus.textContent='Uploading '+p+'% ('+e.loaded+' / '+e.total+' bytes)';}};
 x.onload=()=>{otaBtn.disabled=false;
   try{let j=JSON.parse(x.responseText);otaStatus.textContent=j.message;
     if(j.ok)otaStatus.textContent+=' Rebooting, reconnect in ~15 s.';
   }catch(e){otaStatus.textContent='Response: '+x.status;}};
 x.onerror=()=>{otaBtn.disabled=false;otaStatus.textContent='Upload failed (connection lost - if update finished, device is rebooting)';};
 otaStatus.textContent='Starting upload...';x.send(fd);}
poll();setInterval(poll,1000);
</script></body></html>
)HTML";
