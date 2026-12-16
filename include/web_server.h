#pragma once
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <time.h>

#include "config.h"
#include "env_sensor.h"
#include "alarm_gesture.h"
#include "stopwatch_timer.h"
#include "dnd_mode.h"

ESP8266WebServer server(80);

static const char INDEX_HTML[] PROGMEM =
"<!DOCTYPE html><html lang='ko'><head><meta charset='UTF-8'>\n"
"<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>\n"
"<title>SmartClock</title><style>\n"
"*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent}\n"
"body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;background:linear-gradient(145deg,#3b124d,#240a33);min-height:100vh;display:flex;justify-content:center;align-items:center;padding:16px;color:#1f2430}\n"
".card{width:100%;max-width:380px;min-height:640px;background:#fff;border-radius:26px;box-shadow:0 24px 60px rgba(0,0,0,.45);padding:20px 24px 28px;display:flex;flex-direction:column;position:relative;overflow:hidden}\n"
".top-bar{display:flex;justify-content:space-between;align-items:center;margin-bottom:22px;gap:6px}\n"
".tabs{display:flex;justify-content:space-between;flex:1;gap:4px}\n"
".tab{background:none;border:none;font-size:13.5px;font-weight:600;color:#9aa0ad;padding:6px 2px 8px;cursor:pointer;position:relative}\n"
".tab.active{color:#1a1d26;font-weight:700}\n"
".tab.active::after{content:'';position:absolute;left:0;right:0;bottom:0;height:3px;border-radius:3px}\n"
".tab[data-tab='clock'].active::after{background:linear-gradient(90deg,#ff2e7a,#b01057)}\n"
".tab[data-tab='alarm'].active::after{background:linear-gradient(90deg,#38b6ff,#6b4eff)}\n"
".tab[data-tab='stopwatch'].active::after{background:linear-gradient(90deg,#ff9900,#e62e00)}\n"
".tab[data-tab='timer'].active::after{background:linear-gradient(90deg,#10d5a0,#2b82c9)}\n"
".help-btn{width:28px;height:28px;border-radius:50%;border:1.5px solid #d5dae6;background:#f7f8fc;color:#5c6375;font-size:14px;font-weight:800;cursor:pointer;display:flex;align-items:center;justify-content:center;flex-shrink:0;margin-left:4px}\n"
".help-btn:active{transform:scale(.92)}\n"
".ring-banner{display:none;background:linear-gradient(90deg,#ff2e7a,#ff6b3d);color:#fff;border-radius:14px;padding:10px 14px;margin-bottom:14px;font-size:13px;font-weight:700;justify-content:space-between;align-items:center}\n"
".ring-banner.show{display:flex}\n"
".ring-banner button{background:#fff;color:#d91b5c;border:none;border-radius:999px;padding:5px 12px;font-size:12px;font-weight:700;cursor:pointer}\n"
".panel{display:none;flex-direction:column;flex:1}.panel.active{display:flex}\n"
".dial-wrap{position:relative;width:220px;height:220px;margin:4px auto 20px;display:flex;justify-content:center;align-items:center}\n"
".dial-svg{width:220px;height:220px;overflow:visible}\n"
".dial-center{position:absolute;text-align:center;pointer-events:none}\n"
".dial-time{font-size:36px;font-weight:800;letter-spacing:-.5px;color:#16181f;line-height:1.1}\n"
".dial-time.sm{font-size:27px}\n"
".dial-sub{margin-top:6px;font-size:11px;font-weight:600;color:#8a909e}\n"
".info-list{list-style:none;margin:4px 0 auto}\n"
".info-list li{display:flex;justify-content:space-between;align-items:center;padding:11px 4px;border-bottom:1px solid #f0f2f6;font-size:14px}\n"
".info-list li:last-child{border-bottom:none}\n"
".info-label{font-weight:600;color:#2b303c}.info-val{font-weight:600;color:#6c7280}.info-val.alert{color:#e11d48;font-weight:700}\n"
".alarm-row{display:flex;justify-content:space-between;align-items:center;padding:18px 2px;border-bottom:1px solid #f0f2f6}\n"
".alarm-big{font-size:34px;font-weight:800;color:#16181f;letter-spacing:-.5px;line-height:1.05}\n"
".alarm-desc{font-size:12px;color:#8a909e;margin-top:4px;font-weight:500}\n"
".switch{position:relative;width:58px;height:32px;display:inline-block;flex-shrink:0}\n"
".switch input{opacity:0;width:0;height:0}\n"
".slider{position:absolute;inset:0;border-radius:32px;background:#dfe3ec;cursor:pointer;transition:.25s}\n"
".slider::before{content:'';position:absolute;width:24px;height:24px;left:4px;top:4px;border-radius:50%;background:#fff;box-shadow:0 2px 6px rgba(0,0,0,.2);transition:.25s}\n"
".switch input:checked+.slider{background:linear-gradient(90deg,#38b6ff,#6c47ff);box-shadow:0 4px 14px rgba(90,95,255,.4)}\n"
".switch input:checked+.slider::before{transform:translateX(26px)}\n"
".edit-box{background:#f7f8fc;border-radius:16px;padding:14px;margin:14px 0 auto;display:flex;flex-direction:column;gap:10px}\n"
".edit-row{display:flex;justify-content:space-between;align-items:center;gap:8px}\n"
".edit-row label{font-size:12px;font-weight:700;color:#5c6375}\n"
".edit-row input,.edit-row select{border:1px solid #e1e5ef;background:#fff;border-radius:10px;padding:7px 10px;font-size:14px;font-weight:700;color:#1f2430;outline:none}\n"
".num-in{width:64px;text-align:center}\n"
".tm-preset{text-align:center;font-size:20px;font-weight:700;color:#c2c7d1;margin-bottom:14px}\n"
".tm-plus-btn{width:44px;height:44px;border-radius:50%;border:none;margin:0 auto 14px;background:linear-gradient(135deg,#16d6a3,#2b82c9);color:#fff;font-size:24px;cursor:pointer;box-shadow:0 8px 18px rgba(30,170,175,.38)}\n"
".btn-row{display:flex;justify-content:center;gap:14px;margin-top:20px}\n"
".pill{border:none;border-radius:999px;height:42px;min-width:82px;padding:0 24px;color:#fff;font-size:14px;font-weight:700;cursor:pointer;display:inline-flex;align-items:center;justify-content:center}\n"
".pill:active{transform:scale(.95)}\n"
".pill.pink{background:linear-gradient(90deg,#ff2b78,#d91464);box-shadow:0 8px 20px rgba(255,43,120,.38)}\n"
".pill.blue{background:linear-gradient(90deg,#35b2ff,#6b4eff);box-shadow:0 8px 20px rgba(82,110,255,.38)}\n"
".pill.orange{background:linear-gradient(90deg,#ff9900,#f04810);box-shadow:0 8px 20px rgba(245,110,20,.38)}\n"
".pill.teal{background:linear-gradient(90deg,#14d4a2,#2b82c9);box-shadow:0 8px 20px rgba(30,165,180,.36);min-width:74px;padding:0 18px}\n"
".pill.soft{background:#eef1f7;color:#4a5162}\n"
".lap-scroll{max-height:150px;overflow-y:auto}\n"
".help-modal{display:none;position:absolute;inset:0;background:rgba(20,10,30,.58);z-index:20;padding:18px;align-items:center;justify-content:center}\n"
".help-modal.show{display:flex}\n"
".help-box{background:#fff;border-radius:20px;width:100%;max-height:100%;overflow-y:auto;padding:20px 18px;box-shadow:0 16px 40px rgba(0,0,0,.3)}\n"
".help-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;padding-bottom:10px;border-bottom:1px solid #eef1f6}\n"
".help-head h3{font-size:16px;font-weight:800;color:#1a1d26}\n"
".help-x{border:none;background:#f1f3f8;color:#4a5162;width:28px;height:28px;border-radius:50%;font-size:16px;font-weight:700;cursor:pointer}\n"
".help-item{margin-bottom:12px;font-size:12.5px;line-height:1.55;color:#454c5c}\n"
".help-item b{display:block;font-size:13px;color:#1a1d26;margin-bottom:2px}\n"
".help-tip{background:#f7f8fc;border-radius:12px;padding:10px 12px;font-size:12px;color:#5c6375;line-height:1.5;margin-top:6px}\n"
"</style></head><body><div class='card'>\n"
"<div class='top-bar'><div class='tabs'>\n"
"<button class='tab active' data-tab='clock' onclick=\"openTab('clock')\">Clock</button>\n"
"<button class='tab' data-tab='alarm' onclick=\"openTab('alarm')\">Alarm</button>\n"
"<button class='tab' data-tab='stopwatch' onclick=\"openTab('stopwatch')\">Stopwatch</button>\n"
"<button class='tab' data-tab='timer' onclick=\"openTab('timer')\">Timer</button>\n"
"</div><button class='help-btn' title='사용 도움말' onclick='toggleHelp(true)'>?</button></div>\n"
"<div id='ringBanner' class='ring-banner'><span id='ringText'>Alarm Ringing!</span><button onclick=\"api('/api/stop')\">소리 끄기</button></div>\n"
"<section id='tab-clock' class='panel active'>\n"
"<div class='dial-wrap'><svg class='dial-svg' viewBox='0 0 220 220'>\n"
"<defs><linearGradient id='gPink' x1='0%' y1='0%' x2='0%' y2='100%'><stop offset='0%' stop-color='#ff2e7a'/><stop offset='100%' stop-color='#8e0e4e'/></linearGradient></defs>\n"
"<g id='ticks-clock'></g><circle cx='110' cy='110' r='76' fill='none' stroke='url(#gPink)' stroke-width='10'/>\n"
"<g id='ptr-clock' transform='rotate(0 110 110)'><polygon points='110,43 105,53 115,53' fill='#ff2e7a'/></g>\n"
"</svg><div class='dial-center'><div id='clkTime' class='dial-time'>--:--</div><div id='clkDate' class='dial-sub'>Syncing...</div></div></div>\n"
"<ul class='info-list'>\n"
"<li><span class='info-label'>Temperature</span><span id='envTemp' class='info-val'>-- °C</span></li>\n"
"<li><span class='info-label'>Humidity</span><span id='envHumid' class='info-val'>-- %</span></li>\n"
"<li><span class='info-label'>Discomfort Index</span><span id='envDI' class='info-val'>--</span></li>\n"
"<li><span class='info-label'>Night DND</span><span id='clkDnd' class='info-val'>OFF</span></li>\n"
"</ul>\n"
"<div class='btn-row'><button class='pill pink' onclick=\"openTab('alarm')\">Set Alarm</button></div>\n"
"</section>\n"
"<section id='tab-alarm' class='panel'>\n"
"<div class='alarm-row'><div><div id='almDisplay' class='alarm-big'>07:00</div><div id='almSub' class='alarm-desc'>Wake up!</div></div>\n"
"<label class='switch'><input id='almToggle' type='checkbox' onchange=\"api('/api/alarm/toggle')\"><span class='slider'></span></label></div>\n"
"<div class='alarm-row'><div><div class='alarm-big' style='font-size:26px'>22:00 ~ 07:00</div><div id='dndSub' class='alarm-desc'>Night DND Mode</div></div>\n"
"<label class='switch'><input id='dndToggle' type='checkbox' onchange=\"api('/api/dnd')\"><span class='slider'></span></label></div>\n"
"<div class='edit-box'>\n"
"<div class='edit-row'><label>알람 시각</label><div><input id='inAlmH' class='num-in' type='number' min='0' max='23' value='7'> : <input id='inAlmM' class='num-in' type='number' min='0' max='59' value='0'></div></div>\n"
"<div class='edit-row'><label>멜로디</label><select id='inAlmMel'></select></div>\n"
"</div>\n"
"<div class='btn-row'><button class='pill blue' onclick='saveAlarm()'>Save Alarm</button><button class='pill soft' onclick=\"api('/api/alarm/test')\">Test</button></div>\n"
"</section>\n"
"<section id='tab-stopwatch' class='panel'>\n"
"<div class='dial-wrap'><svg class='dial-svg' viewBox='0 0 220 220'>\n"
"<defs><linearGradient id='gOrange' x1='0%' y1='0%' x2='0%' y2='100%'><stop offset='0%' stop-color='#ffb300'/><stop offset='100%' stop-color='#e62200'/></linearGradient></defs>\n"
"<g id='ticks-sw'></g><circle cx='110' cy='110' r='76' fill='none' stroke='url(#gOrange)' stroke-width='10'/>\n"
"<circle id='arc-sw' cx='110' cy='110' r='95' fill='none' stroke='#ff9900' stroke-opacity='.28' stroke-width='8' stroke-dasharray='597' stroke-dashoffset='597' transform='rotate(-90 110 110)'/>\n"
"<g id='ptr-sw' transform='rotate(0 110 110)'><polygon points='110,8 104,18 116,18' fill='#e62200'/></g>\n"
"</svg><div class='dial-center'><div id='swTime' class='dial-time sm'>00:00.00</div></div></div>\n"
"<ul id='lapList' class='info-list lap-scroll'><li><span class='info-label' style='color:#b0b6c3'>Lap 기록 없음</span><span class='info-val'>--:--</span></li></ul>\n"
"<div class='btn-row'><button class='pill orange' onclick='resetSw()'>&#9633;</button><button id='swPlayBtn' class='pill orange' onclick=\"api('/api/sw?cmd=toggle')\">&#9654;</button><button class='pill soft' onclick='addLap()'>Lap</button></div>\n"
"</section>\n"
"<section id='tab-timer' class='panel'>\n"
"<div class='dial-wrap'><svg class='dial-svg' viewBox='0 0 220 220'>\n"
"<defs><linearGradient id='gTeal' x1='0%' y1='0%' x2='0%' y2='100%'><stop offset='0%' stop-color='#14e0a0'/><stop offset='100%' stop-color='#2b82c9'/></linearGradient></defs>\n"
"<g id='ticks-tm'></g><circle cx='110' cy='110' r='76' fill='none' stroke='url(#gTeal)' stroke-width='10'/>\n"
"<circle id='arc-tm' cx='110' cy='110' r='95' fill='none' stroke='#14d4a2' stroke-opacity='.28' stroke-width='8' stroke-dasharray='597' stroke-dashoffset='0' transform='rotate(-90 110 110)'/>\n"
"<g id='ptr-tm' transform='rotate(0 110 110)'><polygon points='110,8 104,18 116,18' fill='#e11d48'/></g>\n"
"</svg><div class='dial-center'><div id='tmTime' class='dial-time sm'>00:00</div></div></div>\n"
"<div id='tmPreset' class='tm-preset'>05:00</div>\n"
"<button class='tm-plus-btn' onclick='toggleTmEdit()'>+</button>\n"
"<div id='tmEditBox' class='edit-box' style='display:none;margin-top:0'>\n"
"<div class='edit-row'><label>분 / 초 설정</label><div><input id='inTmM' class='num-in' type='number' min='0' max='99' value='5'> m <input id='inTmS' class='num-in' type='number' min='0' max='59' value='0'> s <button class='pill teal' style='height:32px;min-width:56px;padding:0 12px;font-size:12px' onclick='saveTimer()'>적용</button></div></div>\n"
"</div>\n"
"<div class='btn-row' style='margin-top:auto'><button class='pill teal' onclick=\"api('/api/tm?cmd=reset')\">&#9633;</button><button class='pill teal' onclick=\"api('/api/tm?cmd=start')\">&#9654;</button><button class='pill teal' onclick=\"api('/api/tm?cmd=pause')\">&#10074;&#10074;</button></div>\n"
"</section>\n"
"<div id='helpModal' class='help-modal' onclick=\"if(event.target===this)toggleHelp(false)\">\n"
"<div class='help-box'>\n"
"<div class='help-head'><h3>SmartClock 사용 도움말</h3><button class='help-x' onclick='toggleHelp(false)'>&times;</button></div>\n"
"<div class='help-item'><b>1. Clock (시계 &amp; 실내 환경)</b>현재 시각과 실내 온도, 습도, 불쾌지수 및 야간 방해금지(DND) 상태를 실시간으로 확인합니다.</div>\n"
"<div class='help-item'><b>2. Alarm (알람 &amp; 방해금지)</b>시각과 멜로디를 고른 뒤 <b>Save Alarm</b>을 누르면 저장되며, 스위치로 알람과 야간 방해금지(22:00~07:00)를 켜고 끌 수 있습니다. <b>Test</b>로 멜로디를 미리 들을 수 있습니다.</div>\n"
"<div class='help-item'><b>3. 알람 끄는 방법</b>알람이 울릴 때 시계의 초음파 센서 앞에서 <b>손을 앞뒤로 5회 흔들면</b> 게이지가 차며 해제됩니다. (정지 물체는 오작동 방지로 무시) 또는 웹 상단 배너의 <b>소리 끄기</b>를 누르세요.</div>\n"
"<div class='help-item'><b>4. Stopwatch (스톱워치)</b><b>&#9654;/&#10074;&#10074;</b>로 시작·일시정지, <b>Lap</b>으로 구간 기록, <b>&#9633;</b>로 초기화합니다.</div>\n"
"<div class='help-item'><b>5. Timer (타이머)</b>원형 <b>+</b> 버튼을 눌러 분·초를 적용한 뒤 하단의 <b>&#9654;</b>(시작), <b>&#10074;&#10074;</b>(일시정지), <b>&#9633;</b>(초기화) 버튼으로 조작합니다.</div>\n"
"<div class='help-tip'><b>참고:</b> 본 페이지는 시계와 같은 Wi-Fi에 연결된 기기에서 0.5초마다 자동 동기화됩니다.</div>\n"
"<div class='btn-row' style='margin-top:14px'><button class='pill pink' style='width:100%' onclick='toggleHelp(false)'>확인</button></div>\n"
"</div></div></div>\n"
"<script>\n"
"const pad=n=>String(n).padStart(2,'0');let laps=[],lastSwStr='00:00.00',melLoaded=false,almEdited=false;\n"
"function buildTicks(id,c){let h='';for(let i=0;i<60;i++){let a=i*6,m=i%5===0,r1=m?85:87;h+=`<line x1='110' y1='${110-r1}' x2='110' y2='15' stroke='${c}' stroke-width='${m?1.8:1}' opacity='${m?.75:.4}' transform='rotate(${a} 110 110)'/>`;}document.getElementById(id).innerHTML=h;}\n"
"buildTicks('ticks-clock','#8e0e4e');buildTicks('ticks-sw','#a33b00');buildTicks('ticks-tm','#1f7a8c');\n"
"function openTab(n){document.querySelectorAll('.tab').forEach(t=>t.classList.toggle('active',t.dataset.tab===n));document.querySelectorAll('.panel').forEach(p=>p.classList.toggle('active',p.id==='tab-'+n));}\n"
"function toggleHelp(s){document.getElementById('helpModal').classList.toggle('show',s);}\n"
"function toggleTmEdit(){const e=document.getElementById('tmEditBox');e.style.display=e.style.display==='none'?'flex':'none';}\n"
"function addLap(){laps.unshift(lastSwStr);if(laps.length>10)laps.pop();renderLaps();}\n"
"function resetSw(){laps=[];renderLaps();api('/api/sw?cmd=reset');}\n"
"function renderLaps(){const u=document.getElementById('lapList');u.innerHTML=laps.length?laps.map((t,i)=>`<li><span class='info-label'>Lap ${laps.length-i}</span><span class='info-val'>${t}</span></li>`).join(''):\"<li><span class='info-label' style='color:#b0b6c3'>Lap 기록 없음</span><span class='info-val'>--:--</span></li>\";}\n"
"async function api(u){try{await fetch(u);await poll();}catch(e){}}\n"
"function saveAlarm(){almEdited=false;api(`/api/alarm/set?h=${inAlmH.value}&m=${inAlmM.value}&mel=${inAlmMel.value}`);}\n"
"function saveTimer(){tmEditBox.style.display='none';api(`/api/tm?cmd=set&m=${inTmM.value}&s=${inTmS.value}`);}\n"
"['inAlmH','inAlmM','inAlmMel'].forEach(id=>document.getElementById(id).addEventListener('focus',()=>almEdited=true));\n"
"async function poll(){try{const d=await(await fetch('/api/status')).json();\n"
"ringBanner.classList.toggle('show',d.almRing||d.tmDone);if(d.almRing||d.tmDone)ringText.textContent=d.almRing?'Wake up! 알람이 울리고 있습니다':'타이머가 종료되었습니다!';\n"
"clkTime.textContent=`${pad(d.h)}:${pad(d.m)}`;clkDate.textContent=d.date;document.getElementById('ptr-clock').setAttribute('transform',`rotate(${d.s*6} 110 110)`);\n"
"envTemp.textContent=d.envErr?'Reading...':`${d.temp} °C`;envHumid.textContent=d.envErr?'Reading...':`${d.humid} %`;\n"
"envDI.textContent=d.envErr?'--':`${d.di} (${d.diGrade})`;envDI.className='info-val'+(d.envAlert?' alert':'');clkDnd.textContent=d.dndAct?'ACTIVE':(d.dndEn?'ON':'OFF');\n"
"almDisplay.textContent=`${pad(d.almH)}:${pad(d.almM)}`;almSub.textContent=d.almEn?`Melody: ${d.melName}`:'Alarm OFF';almToggle.checked=d.almEn;dndToggle.checked=d.dndEn;dndSub.textContent=d.dndAct?'방해금지 작동 중':'야간 방해금지 모드';\n"
"if(!melLoaded&&d.melodies){inAlmMel.innerHTML=d.melodies.map((n,i)=>`<option value='${i}'>${n}</option>`).join('');melLoaded=true;}\n"
"if(!almEdited){inAlmH.value=d.almH;inAlmM.value=d.almM;inAlmMel.value=d.almMel;}\n"
"const sw=d.swMs,swM=Math.floor(sw/60000)%100,swS=Math.floor(sw/1000)%60,swC=Math.floor((sw%1000)/10);\n"
"lastSwStr=`${pad(swM)}:${pad(swS)}.${pad(swC)}`;swTime.textContent=lastSwStr;swPlayBtn.innerHTML=d.swRun?'&#10074;&#10074;':'&#9654;';\n"
"const swR=(sw%60000)/60000;document.getElementById('arc-sw').setAttribute('stroke-dashoffset',(597*(1-swR)).toFixed(1));document.getElementById('ptr-sw').setAttribute('transform',`rotate(${(swR*360).toFixed(1)} 110 110)`);\n"
"const rem=d.tmRem,tmM=Math.floor(rem/60000)%100,tmS=Math.floor(rem/1000)%60;tmTime.textContent=`${pad(tmM)}:${pad(tmS)}`;tmPreset.textContent=`${pad(d.tmSetM)}:${pad(d.tmSetS)}`;\n"
"const tot=Math.max(1,(d.tmSetM*60+d.tmSetS)*1000),tmR=Math.min(1,rem/tot);document.getElementById('arc-tm').setAttribute('stroke-dashoffset',(597*(1-tmR)).toFixed(1));document.getElementById('ptr-tm').setAttribute('transform',`rotate(${(tmR*360).toFixed(1)} 110 110)`);\n"
"}catch(e){}}poll();setInterval(poll,500);\n"
"</script></body></html>\n";

static const char* WEB_WDAYS[] = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
static const char* WEB_MONTHS[] = {"January","February","March","April","May","June","July","August","September","October","November","December"};

void handleApiStatus() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);

  char dateBuf[40];
  snprintf(dateBuf, sizeof(dateBuf), "%s %d, %s",
           WEB_WDAYS[t.tm_wday], t.tm_mday, WEB_MONTHS[t.tm_mon]);

  String json = "{";
  json += "\"h\":" + String(t.tm_hour) + ",\"m\":" + String(t.tm_min) + ",\"s\":" + String(t.tm_sec) + ",";
  json += "\"date\":\"" + String(dateBuf) + "\",";
  json += "\"envErr\":" + String(envData.error ? "true" : "false") + ",";
  json += "\"temp\":" + String((int)envData.temp) + ",\"humid\":" + String((int)envData.humid) + ",";
  json += "\"di\":" + String((int)envData.di) + ",\"diGrade\":\"" + String(envData.diGrade) + "\",";
  json += "\"envAlert\":" + String(envData.alertActive ? "true" : "false") + ",";
  json += "\"almH\":" + String(alarmState.hour) + ",\"almM\":" + String(alarmState.min) + ",";
  json += "\"almEn\":" + String(alarmState.enabled ? "true" : "false") + ",";
  json += "\"almMel\":" + String(alarmState.melody) + ",";
  json += "\"melName\":\"" + String(MELODIES[alarmState.melody].name) + "\",";
  json += "\"almRing\":" + String(alarmState.isRinging ? "true" : "false") + ",";
  json += "\"melodies\":[";
  for (int i = 0; i < MELODY_COUNT; i++) {
    if (i > 0) json += ",";
    json += "\"" + String(MELODIES[i].name) + "\"";
  }
  json += "],";
  json += "\"swRun\":" + String(swState.running ? "true" : "false") + ",";
  json += "\"swMs\":" + String(getStopwatchElapsedMs()) + ",";
  json += "\"tmRun\":" + String(timerState.running ? "true" : "false") + ",";
  json += "\"tmDone\":" + String(timerState.done ? "true" : "false") + ",";
  json += "\"tmSetM\":" + String(timerState.setMin) + ",\"tmSetS\":" + String(timerState.setSec) + ",";
  json += "\"tmRem\":" + String(getTimerRemainingMs()) + ",";
  json += "\"dndEn\":" + String(dndState.enabled ? "true" : "false") + ",";
  json += "\"dndAct\":" + String(dndState.activeNow ? "true" : "false");
  json += "}";

  server.send(200, "application/json", json);
}

void initWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/api/status", HTTP_GET, handleApiStatus);

  server.on("/api/alarm/toggle", HTTP_GET, []() {
    alarmState.enabled = !alarmState.enabled;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/alarm/set", HTTP_GET, []() {
    if (server.hasArg("h"))   alarmState.hour   = constrain(server.arg("h").toInt(), 0, 23);
    if (server.hasArg("m"))   alarmState.min    = constrain(server.arg("m").toInt(), 0, 59);
    if (server.hasArg("mel")) alarmState.melody = constrain(server.arg("mel").toInt(), 0, MELODY_COUNT - 1);
    alarmState.enabled = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/alarm/test", HTTP_GET, []() {
    triggerAlarm(true);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/stop", HTTP_GET, []() {
    stopAlarm(false);
    stopTimerAlarm();
    noTone(PIN_BUZZER);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/sw", HTTP_GET, []() {
    String cmd = server.arg("cmd");
    if (cmd == "toggle") toggleStopwatch();
    else if (cmd == "reset") resetStopwatch();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/tm", HTTP_GET, []() {
    String cmd = server.arg("cmd");
    if (cmd == "start" && !timerState.running) startOrPauseTimer();
    else if (cmd == "pause" && timerState.running) startOrPauseTimer();
    else if (cmd == "reset") resetTimer();
    else if (cmd == "set") {
      timerState.running = false;
      if (server.hasArg("m")) timerState.setMin = constrain(server.arg("m").toInt(), 0, 99);
      if (server.hasArg("s")) timerState.setSec = constrain(server.arg("s").toInt(), 0, 59);
      timerState.remainingMs = getTimerSetMs();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/dnd", HTTP_GET, []() {
    dndState.enabled = !dndState.enabled;
    if (!dndState.enabled) dndState.forceTest = false;
    server.send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("[Web] Server started on port 80");
}

void handleWebServer() {
  server.handleClient();
}