#pragma once
#include <Arduino.h>

// Embedded copy of ../../web/index.html. Keep both files identical.
static const char KORTLINJE_WEB_UI[] PROGMEM = R"KORTLINJE(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>KORTLINJE</title>
<style>
:root{--bg:#f4f2ef;--surface:#fff;--surface2:#e9e6e1;--fg:#1c1915;--muted:#8a8178;--line:rgba(0,0,0,.08);--accent:#f07f0c;--on-accent:#fff;--led-bg:#120c06;--led-off:#2a1808;--led-on:#ff8c1a;color-scheme:light dark;font:15px/1.3 -apple-system,BlinkMacSystemFont,system-ui,sans-serif;color:var(--fg);background:var(--bg)}
@media(prefers-color-scheme:dark){:root{--bg:#0e0d0c;--surface:#1a1816;--surface2:#262320;--fg:#f2eee8;--muted:#958b80;--line:rgba(255,255,255,.07);--accent:#ff9a33;--on-accent:#1a0f04;--led-bg:#070503}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{width:100%;height:100%;margin:0;overflow:hidden;background:var(--bg);color:var(--fg)}
button,input,select{font:inherit;color:inherit}
button{appearance:none;display:grid;place-items:center;min-width:44px;min-height:48px;padding:0;background:var(--surface);border:1px solid var(--line);border-radius:12px;touch-action:manipulation;cursor:pointer}
button.on{background:var(--accent);border-color:var(--accent);color:var(--on-accent)}
button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
button:disabled{cursor:default;opacity:.4}
svg{width:24px;height:24px;fill:currentColor;flex:none}
.label{font:600 12px/1.1 -apple-system,BlinkMacSystemFont,system-ui,sans-serif;text-transform:capitalize;color:var(--muted)}
button .label{color:inherit}

.shell{height:100dvh;width:100%;max-width:640px;margin:auto;display:grid;grid-template:"matrix" auto "page" minmax(0,1fr) "tabs" auto/minmax(0,1fr);gap:14px;padding:calc(env(safe-area-inset-top) + 14px) 16px 0}
.matrix{grid-area:matrix;border-radius:14px;padding:12px;background:var(--led-bg);transition:opacity .3s}
.matrix.off{opacity:.35}
canvas{display:block;width:min(100%,calc(28dvh*42/9));height:auto;aspect-ratio:42/9;margin:0 auto}
.page{grid-area:page;min-height:0;display:none;flex-direction:column;gap:12px;overflow-y:auto;padding-bottom:12px;scrollbar-width:none}
.page::-webkit-scrollbar{display:none}
.page.on{display:flex}
.grid4{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}
#fonts{grid-template-columns:repeat(2,minmax(0,1fr))}
.font-btn{width:100%;display:flex;flex-direction:column;align-items:stretch;gap:8px;padding:12px}
.font-btn canvas{width:100%;height:auto;max-width:100%}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.tile{width:100%;min-height:68px;display:flex;flex-direction:column;justify-content:center;gap:7px}
.wx{display:flex;align-items:center;gap:12px;padding:12px 14px;border-radius:12px;background:var(--surface);border:1px solid var(--line);font-variant-numeric:tabular-nums}
.wx svg{color:var(--accent);width:26px;height:26px}
.wx-temp{font-size:24px;font-weight:600;line-height:1}
.wx-meta{margin-left:auto;font-size:13px;color:var(--muted);text-align:right}
.wx[hidden]{display:none}
.value-panel{display:flex;align-items:baseline;justify-content:center;gap:8px;padding:16px;border-radius:12px;background:var(--surface);border:1px solid var(--line)}
.value-panel[hidden]{display:none}
.value{font-size:36px;font-weight:600;line-height:1;font-variant-numeric:tabular-nums}
.unit{font-size:14px;color:var(--muted)}
.controls:empty{display:none}
.controls button{width:100%}
.number{grid-column:span 2;display:flex;align-items:center;gap:6px;height:48px;padding:0 12px;border-radius:12px;background:var(--surface);border:1px solid var(--line)}
.number input{flex:1;min-width:0;height:100%;border:0;background:transparent;text-align:center;font-size:20px;-moz-appearance:textfield}
.number input::-webkit-inner-spin-button,.number input::-webkit-outer-spin-button{-webkit-appearance:none;margin:0}
.segmented{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:2px;padding:4px;border-radius:12px;background:var(--surface2)}
.segmented button{min-width:0;min-height:34px;padding:0 2px;border:0;background:transparent;border-radius:9px;font-weight:600;font-size:13px;white-space:nowrap}
.segmented button.on{background:var(--surface);color:var(--fg)}
.panel{display:none;flex-direction:column;gap:12px}
.panel.on{display:flex}
.group{display:flex;flex-direction:column;gap:8px}
.range{display:flex;align-items:center;gap:12px;height:48px;padding:0 14px;border-radius:12px;background:var(--surface);border:1px solid var(--line)}
.range input{flex:1;min-width:0;accent-color:var(--accent)}
.range span{min-width:1ch;font-weight:600;font-variant-numeric:tabular-nums}
.key{width:100%;min-height:60px;display:flex;flex-direction:column;justify-content:center;gap:5px;padding:4px}
.key b{font-weight:700;font-size:12px}
.key small{font-size:10px;color:var(--muted);max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.key.assigned small{color:var(--accent);font-weight:600}
.key.selected{border:2px solid var(--accent)}
.key.held,.key.flash{background:var(--accent);border-color:var(--accent);color:var(--on-accent)}
.key.held small,.key.flash small{color:inherit}
.row{display:flex;gap:8px;align-items:center}
.row>select,.row>.readout-sm,.row>.field{flex:1;min-width:0}
select,.field{width:100%;height:48px;border-radius:12px;border:1px solid var(--line);background:var(--surface);color:var(--fg);padding:0 12px;font:600 15px system-ui,sans-serif}
select:disabled{opacity:.4}
.row>b{min-width:64px;font-weight:700;font-size:13px}
.apikey{flex:1;min-width:0;height:48px;display:flex;align-items:center;padding:0 14px;border-radius:12px;background:var(--surface2);font:600 13px ui-monospace,Menlo,monospace;overflow-wrap:anywhere;user-select:all}
.readout-sm{height:48px;display:flex;align-items:center;justify-content:space-between;padding:0 14px;border-radius:12px;background:var(--surface2);font-weight:600;font-size:14px;font-variant-numeric:tabular-nums}
.row>button{padding:0 16px;font-weight:600;font-size:14px}
.alarm{display:flex;flex-direction:column;gap:8px;padding:12px;border-radius:12px;background:var(--surface);border:1px solid var(--line)}
.alarm .row>.time{flex:1;min-width:0;font-size:24px;font-weight:600;height:52px;font-variant-numeric:tabular-nums}
.alarm .row>button{width:52px;padding:0}
.alarm.disabled .time{color:var(--muted)}
.days{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:4px}
.days button{min-height:36px;min-width:0;font-weight:600;font-size:13px}
.alarm select{padding:0 6px;font-size:13px;height:44px;min-width:0}
.bar{display:flex;align-items:center;gap:8px;padding:8px 8px 8px 14px;border-radius:12px;background:var(--accent);color:var(--on-accent)}
.bar[hidden]{display:none}
.bar .bar-time{flex:1;font-size:22px;font-weight:600;font-variant-numeric:tabular-nums;display:flex;align-items:center;gap:8px}
.bar button{display:flex;gap:6px;padding:0 14px;font-weight:600;font-size:14px;background:var(--surface);color:var(--fg);border:0}
.bar button[hidden]{display:none}
.settings-head{display:flex;gap:8px;align-items:stretch}
.settings-head .segmented{flex:1;min-width:0}
#lock{width:48px;flex:none}
#lock.pending{animation:blink 1s steps(2) infinite}
.nudge{animation:shake .4s}
@keyframes blink{50%{opacity:.35}}
@keyframes shake{25%{transform:translateX(-4px)}75%{transform:translateX(4px)}}
.version{align-self:center;opacity:.6;text-transform:none}
#settingsPage.locked .panel [disabled]{pointer-events:none}
@media(prefers-reduced-motion:reduce){#lock.pending,.nudge{animation:none}}
.tabs{grid-area:tabs;display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin:0 -16px;padding:8px 16px calc(env(safe-area-inset-bottom) + 8px);border-top:1px solid var(--line)}
.tabs button{border:0;background:transparent;color:var(--muted);display:flex;gap:8px;align-items:center;justify-content:center}
.tabs button.on{background:var(--surface2);color:var(--accent)}

@media(max-height:700px){.shell{gap:10px;padding-top:calc(env(safe-area-inset-top) + 8px)}.matrix{padding:8px}.tile{min-height:58px}}
@media(min-width:860px){
  .shell{max-width:1120px;grid-template:"matrix page" auto "tabs page" 1fr/minmax(0,1.25fr) minmax(340px,1fr);column-gap:32px;padding:32px 32px 0}
  .tabs{margin:0;padding:0;border:0;align-self:start}
  .tabs button{min-height:52px}
  .page{padding-bottom:32px}
}
</style>
</head>
<body>
<div class="shell">
  <div class="matrix off" id="matrixBox"><canvas id="matrix" width="840" height="180" role="img" aria-label="LED matrix"></canvas></div>

  <section class="page on" id="modesPage">
    <div class="bar" id="alarmBar" hidden><span class="bar-time"><i data-icon="alarm"></i><span id="alarmBarText"></span></span><button data-alarm-action="snooze" id="alarmSnooze"><i data-icon="snooze"></i><span>Snooze</span></button><button data-alarm-action="stop"><i data-icon="stop"></i><span>Stop</span></button></div>
    <div class="wx" id="wx" hidden><span id="wxIcon"></span><span class="wx-temp" id="wxTemp"></span><span class="wx-meta" id="wxMeta"></span></div>
    <div class="wx" id="room" hidden><span id="roomIcon"></span><span class="wx-temp" id="roomTemp"></span><span class="wx-meta" id="roomMeta"></span></div>
    <div class="grid4" id="modes"></div>
    <div class="value-panel" id="valuePanel" hidden><span class="value" id="appValue"></span><span class="unit" id="appUnit"></span></div>
    <div class="grid4 controls" id="controls"></div>
  </section>

  <section class="page" id="settingsPage">
    <div class="settings-head"><div class="segmented"><button class="on" data-settings-tab="display">Display</button><button data-settings-tab="buttons">Keys</button><button data-settings-tab="weather">Weather</button><button data-settings-tab="alarm">Alarm</button><button data-settings-tab="api">API</button></div><button id="lock" aria-label="Pair this browser"><i data-icon="lock"></i></button></div>

    <div class="panel on" id="displaySettings">
      <div class="group"><span class="label">Font</span><div class="grid4" id="fonts"></div></div>
      <div class="group"><span class="label">Transition</span><div class="grid4" id="effects"></div></div>
      <div class="group"><span class="label">Brightness</span><div class="range"><input id="brightness" type="range" min="0" max="7" value="7" aria-label="Brightness"><span id="brightnessValue">7</span></div></div>
      <div class="grid2"><button id="invert" aria-label="Invert"><i data-icon="invert"></i></button><button id="preview" aria-label="Play transition"><i data-icon="play"></i></button></div>
    </div>

    <div class="panel" id="buttonsSettings">
      <div class="group"><span class="label">Top</span><div class="grid4" id="topKeys"></div></div>
      <div class="group"><span class="label">Back</span><div class="grid4" id="backKeys"></div></div>
      <div class="row"><b id="editKeyName">SNOOZE</b><select id="editMode" aria-label="Mode"></select></div>
      <div class="row"><div class="readout-sm"><span id="calKey">-</span><span id="calMv">0 mV</span></div><button id="openCalibrate" aria-label="Calibrate"><i data-icon="calibrate"></i></button></div>
    </div>

    <div class="panel" id="weatherSettings">
      <div class="grid2"><input class="field" id="weatherLat" inputmode="decimal" placeholder="Latitude" aria-label="Latitude"><input class="field" id="weatherLon" inputmode="decimal" placeholder="Longitude" aria-label="Longitude"></div>
      <div class="grid2"><button id="saveWeather" aria-label="Save location"><i data-icon="save"></i></button><button id="refreshWeather" aria-label="Refresh"><i data-icon="refresh"></i></button></div>
      <div class="readout-sm"><span id="wxTag">-</span><span id="wxAge"></span></div>
    </div>

    <div class="panel" id="alarmSettings"></div>

    <div class="panel" id="apiSettings">
      <div class="group"><span class="label">Key</span><div class="row"><code class="apikey" id="apiKey">-</code><button id="newApiKey" aria-label="New key"><i data-icon="refresh"></i></button></div></div>
      <div class="group"><span class="label">MQTT</span>
        <input class="field" id="mqttUri" placeholder="mqtts://host:8883" aria-label="MQTT URI" autocomplete="off">
        <div class="grid2"><input class="field" id="mqttUser" placeholder="User" aria-label="MQTT user" autocomplete="off"><input class="field" id="mqttPass" type="password" placeholder="Password" aria-label="MQTT password" autocomplete="new-password"></div>
        <div class="row"><input class="field" id="mqttPrefix" placeholder="kortlinje" aria-label="Topic prefix" autocomplete="off"><button id="saveMqtt" aria-label="Save MQTT"><i data-icon="save"></i></button></div>
        <div class="readout-sm"><span id="mqttState">-</span><span id="mqttTopic"></span></div>
      </div>
      <div class="group"><span class="label">Webhook</span>
        <div class="row"><input class="field" id="webhookUrl" placeholder="https://" aria-label="Webhook URL" autocomplete="off"><button id="saveWebhook" aria-label="Save webhook"><i data-icon="save"></i></button><button id="testWebhook" aria-label="Send test event"><i data-icon="play"></i></button></div>
        <div class="readout-sm"><span id="webhookState">-</span><span id="webhookCount"></span></div>
      </div>
    </div>
    <span class="label version" id="version"></span>
  </section>

  <nav class="tabs"><button class="on" data-tab="modes"><i data-icon="modes"></i><span class="label">Modes</span></button><button data-tab="settings"><i data-icon="settings"></i><span class="label">Settings</span></button></nav>
</div>
<script>
const $=id=>document.getElementById(id);
const paths={"house":"<path d=\"M219.31,108.68l-80-80a16,16,0,0,0-22.62,0l-80,80A15.87,15.87,0,0,0,32,120v96a8,8,0,0,0,8,8h64a8,8,0,0,0,8-8V160h32v56a8,8,0,0,0,8,8h64a8,8,0,0,0,8-8V120A15.87,15.87,0,0,0,219.31,108.68ZM208,208H160V152a8,8,0,0,0-8-8H104a8,8,0,0,0-8,8v56H48V120l80-80,80,80Z\"/>","clock":"<path d=\"M128,24A104,104,0,1,0,232,128,104.11,104.11,0,0,0,128,24Zm0,192a88,88,0,1,1,88-88A88.1,88.1,0,0,1,128,216Zm64-88a8,8,0,0,1-8,8H128a8,8,0,0,1-8-8V72a8,8,0,0,1,16,0v48h48A8,8,0,0,1,192,128Z\"/>","seconds":"<path d=\"M232,136.66A104.12,104.12,0,1,1,119.34,24,8,8,0,0,1,120.66,40,88.12,88.12,0,1,0,216,135.34,8,8,0,0,1,232,136.66ZM120,72v56a8,8,0,0,0,8,8h56a8,8,0,0,0,0-16H136V72a8,8,0,0,0-16,0Zm40-24a12,12,0,1,0-12-12A12,12,0,0,0,160,48Zm36,24a12,12,0,1,0-12-12A12,12,0,0,0,196,72Zm24,36a12,12,0,1,0-12-12A12,12,0,0,0,220,108Z\"/>","date":"<path d=\"M208,32H184V24a8,8,0,0,0-16,0v8H88V24a8,8,0,0,0-16,0v8H48A16,16,0,0,0,32,48V208a16,16,0,0,0,16,16H208a16,16,0,0,0,16-16V48A16,16,0,0,0,208,32ZM72,48v8a8,8,0,0,0,16,0V48h80v8a8,8,0,0,0,16,0V48h24V80H48V48ZM208,208H48V96H208V208Z\"/>","calendar":"<path d=\"M208,32H184V24a8,8,0,0,0-16,0v8H88V24a8,8,0,0,0-16,0v8H48A16,16,0,0,0,32,48V208a16,16,0,0,0,16,16H208a16,16,0,0,0,16-16V48A16,16,0,0,0,208,32ZM72,48v8a8,8,0,0,0,16,0V48h80v8a8,8,0,0,0,16,0V48h24V80H48V48ZM208,208H48V96H208V208Zm-68-76a12,12,0,1,1-12-12A12,12,0,0,1,140,132Zm44,0a12,12,0,1,1-12-12A12,12,0,0,1,184,132ZM96,172a12,12,0,1,1-12-12A12,12,0,0,1,96,172Zm44,0a12,12,0,1,1-12-12A12,12,0,0,1,140,172Zm44,0a12,12,0,1,1-12-12A12,12,0,0,1,184,172Z\"/>","life":"<path d=\"M216,48H40A16,16,0,0,0,24,64V192a16,16,0,0,0,16,16H216a16,16,0,0,0,16-16V64A16,16,0,0,0,216,48ZM104,144V112h48v32Zm48,16v32H104V160ZM40,112H88v32H40Zm64-16V64h48V96Zm64,16h48v32H168Zm48-16H168V64h48ZM88,64V96H40V64ZM40,160H88v32H40Zm176,32H168V160h48v32Z\"/>","snow":"<path d=\"M223.77,150.09a8,8,0,0,1-5.86,9.68l-24.64,6,6.46,24.11a8,8,0,0,1-5.66,9.8A8.25,8.25,0,0,1,192,200a8,8,0,0,1-7.72-5.93l-7.72-28.8L136,141.86v46.83l21.66,21.65a8,8,0,0,1-11.32,11.32L128,203.31l-18.34,18.35a8,8,0,0,1-11.32-11.32L120,188.69V141.86L79.45,165.27l-7.72,28.8A8,8,0,0,1,64,200a8.25,8.25,0,0,1-2.08-.27,8,8,0,0,1-5.66-9.8l6.46-24.11-24.64-6a8,8,0,0,1,3.82-15.54l29.45,7.23L112,128,71.36,104.54l-29.45,7.23A7.85,7.85,0,0,1,40,112a8,8,0,0,1-1.91-15.77l24.64-6L56.27,66.07a8,8,0,0,1,15.46-4.14l7.72,28.8L120,114.14V67.31L98.34,45.66a8,8,0,0,1,11.32-11.32L128,52.69l18.34-18.35a8,8,0,0,1,11.32,11.32L136,67.31v46.83l40.55-23.41,7.72-28.8a8,8,0,0,1,15.46,4.14l-6.46,24.11,24.64,6A8,8,0,0,1,216,112a7.85,7.85,0,0,1-1.91-.23l-29.45-7.23L144,128l40.64,23.46,29.45-7.23A8,8,0,0,1,223.77,150.09Z\"/>","rain":"<path d=\"M158.66,196.44l-32,48a8,8,0,1,1-13.32-8.88l32-48a8,8,0,0,1,13.32,8.88ZM232,92a76.08,76.08,0,0,1-76,76H132.28l-29.62,44.44a8,8,0,1,1-13.32-8.88L113.05,168H76A52,52,0,0,1,76,64a53.26,53.26,0,0,1,8.92.76A76.08,76.08,0,0,1,232,92Zm-16,0A60.06,60.06,0,0,0,96,88.46a8,8,0,0,1-16-.92q.21-3.66.77-7.23A38.11,38.11,0,0,0,76,80a36,36,0,0,0,0,72h80A60.07,60.07,0,0,0,216,92Z\"/>","dither":"<path d=\"M72,60A12,12,0,1,1,60,48,12,12,0,0,1,72,60Zm56-12a12,12,0,1,0,12,12A12,12,0,0,0,128,48Zm68,24a12,12,0,1,0-12-12A12,12,0,0,0,196,72ZM60,116a12,12,0,1,0,12,12A12,12,0,0,0,60,116Zm68,0a12,12,0,1,0,12,12A12,12,0,0,0,128,116Zm68,0a12,12,0,1,0,12,12A12,12,0,0,0,196,116ZM60,184a12,12,0,1,0,12,12A12,12,0,0,0,60,184Zm68,0a12,12,0,1,0,12,12A12,12,0,0,0,128,184Zm68,0a12,12,0,1,0,12,12A12,12,0,0,0,196,184Z\"/>","snake":"<path d=\"M200,168a32.06,32.06,0,0,0-31,24H72a32,32,0,0,1,0-64h96a40,40,0,0,0,0-80H72a8,8,0,0,0,0,16h96a24,24,0,0,1,0,48H72a48,48,0,0,0,0,96h97a32,32,0,1,0,31-40Zm0,48a16,16,0,1,1,16-16A16,16,0,0,1,200,216Z\"/>","pong":"<path d=\"M240,196a16,16,0,0,0-6.65-11.7l-38-27.15,17-16.95a39.67,39.67,0,0,0,11-35.79,99.52,99.52,0,0,0-35.4-57.89A101.93,101.93,0,0,0,122.58,24,100.29,100.29,0,0,0,24,122.58a102.12,102.12,0,0,0,22.55,65.28,99.52,99.52,0,0,0,57.89,35.4,39.68,39.68,0,0,0,35.79-11l16.95-17,27.15,38A16,16,0,0,0,196,240c.44,0,.88.05,1.32.05a16,16,0,0,0,11.31-4.69l26.64-26.64A16,16,0,0,0,240,196ZM59,177.83a86.09,86.09,0,0,1-19-55A84.27,84.27,0,0,1,122.8,40a86.28,86.28,0,0,1,55,19A85.08,85.08,0,0,1,196.58,80.1L80.1,196.58A85.08,85.08,0,0,1,59,177.83ZM197.35,224l-32.63-45.69a8,8,0,0,0-5.85-3.32q-.33,0-.66,0a8,8,0,0,0-5.66,2.34l-23.63,23.63a23.68,23.68,0,0,1-21.36,6.63,80.3,80.3,0,0,1-12.3-3.5l108.8-108.8a80.63,80.63,0,0,1,3.5,12.3,23.67,23.67,0,0,1-6.63,21.36L177.3,152.55a8,8,0,0,0,1,12.17L224,197.35Z\"/>","tempo":"<path d=\"M187.14,114.84l26.78-29.46a8,8,0,0,0-11.84-10.76l-20.55,22.6-17.2-54.07A15.94,15.94,0,0,0,149.08,32H106.91A15.94,15.94,0,0,0,91.66,43.15l-50.91,160A16,16,0,0,0,56,224H200a16,16,0,0,0,15.25-20.85ZM184.72,160H146.08l28.62-31.48ZM106.91,48h42.17l20,62.9L124.46,160H71.27ZM56,208l10.18-32H189.81L200,208Z\"/>","pomodoro":"<path d=\"M200,75.64V40a16,16,0,0,0-16-16H72A16,16,0,0,0,56,40V76a16.07,16.07,0,0,0,6.4,12.8L114.67,128,62.4,167.2A16.07,16.07,0,0,0,56,180v36a16,16,0,0,0,16,16H184a16,16,0,0,0,16-16V180.36a16.09,16.09,0,0,0-6.35-12.77L141.27,128l52.38-39.6A16.05,16.05,0,0,0,200,75.64ZM72,40H184V75.64L178.23,80H77.33L72,76Zm56,78L98.67,96h58.4Zm56,98H72V180l48-36v24a8,8,0,0,0,16,0V144.08l48,36.28Z\"/>","stopwatch":"<path d=\"M128,40a96,96,0,1,0,96,96A96.11,96.11,0,0,0,128,40Zm0,176a80,80,0,1,1,80-80A80.09,80.09,0,0,1,128,216ZM173.66,90.34a8,8,0,0,1,0,11.32l-40,40a8,8,0,0,1-11.32-11.32l40-40A8,8,0,0,1,173.66,90.34ZM96,16a8,8,0,0,1,8-8h48a8,8,0,0,1,0,16H104A8,8,0,0,1,96,16Z\"/>","countdown":"<path d=\"M200,75.64V40a16,16,0,0,0-16-16H72A16,16,0,0,0,56,40V76a16.07,16.07,0,0,0,6.4,12.8L114.67,128,62.4,167.2A16.07,16.07,0,0,0,56,180v36a16,16,0,0,0,16,16H184a16,16,0,0,0,16-16V180.36a16.09,16.09,0,0,0-6.35-12.77L141.27,128l52.38-39.6A16.05,16.05,0,0,0,200,75.64ZM184,216H72V180l56-42,56,42.35Zm0-140.36L128,118,72,76V40H184Z\"/>","sky":"<path d=\"M164,72a76.2,76.2,0,0,0-20.26,2.73,55.63,55.63,0,0,0-9.41-11.54l9.51-13.57a8,8,0,1,0-13.11-9.18L121.22,54A55.9,55.9,0,0,0,96,48c-.58,0-1.16,0-1.74,0L91.37,31.71a8,8,0,1,0-15.75,2.77L78.5,50.82A56.1,56.1,0,0,0,55.23,65.67L41.61,56.14a8,8,0,1,0-9.17,13.11L46,78.77A55.55,55.55,0,0,0,40,104c0,.57,0,1.15,0,1.72L23.71,108.6a8,8,0,0,0,1.38,15.88,8.24,8.24,0,0,0,1.39-.12l16.32-2.88a55.74,55.74,0,0,0,5.86,12.42A52,52,0,0,0,84,224h80a76,76,0,0,0,0-152ZM56,104a40,40,0,0,1,72.54-23.24,76.26,76.26,0,0,0-35.62,40,52.14,52.14,0,0,0-31,4.17A40,40,0,0,1,56,104ZM164,208H84a36,36,0,1,1,4.78-71.69c-.37,2.37-.63,4.79-.77,7.23a8,8,0,0,0,16,.92,58.91,58.91,0,0,1,1.88-11.81c0-.16.09-.32.12-.48A60.06,60.06,0,1,1,164,208Z\"/>","up":"<path d=\"M213.66,165.66a8,8,0,0,1-11.32,0L128,91.31,53.66,165.66a8,8,0,0,1-11.32-11.32l80-80a8,8,0,0,1,11.32,0l80,80A8,8,0,0,1,213.66,165.66Z\"/>","down":"<path d=\"M213.66,101.66l-80,80a8,8,0,0,1-11.32,0l-80-80A8,8,0,0,1,53.66,90.34L128,164.69l74.34-74.35a8,8,0,0,1,11.32,11.32Z\"/>","left":"<path d=\"M165.66,202.34a8,8,0,0,1-11.32,11.32l-80-80a8,8,0,0,1,0-11.32l80-80a8,8,0,0,1,11.32,11.32L91.31,128Z\"/>","right":"<path d=\"M181.66,133.66l-80,80a8,8,0,0,1-11.32-11.32L164.69,128,90.34,53.66a8,8,0,0,1,11.32-11.32l80,80A8,8,0,0,1,181.66,133.66Z\"/>","play":"<path d=\"M232.4,114.49,88.32,26.35a16,16,0,0,0-16.2-.3A15.86,15.86,0,0,0,64,39.87V216.13A15.94,15.94,0,0,0,80,232a16.07,16.07,0,0,0,8.36-2.35L232.4,141.51a15.81,15.81,0,0,0,0-27ZM80,215.94V40l143.83,88Z\"/>","pause":"<path d=\"M200,32H160a16,16,0,0,0-16,16V208a16,16,0,0,0,16,16h40a16,16,0,0,0,16-16V48A16,16,0,0,0,200,32Zm0,176H160V48h40ZM96,32H56A16,16,0,0,0,40,48V208a16,16,0,0,0,16,16H96a16,16,0,0,0,16-16V48A16,16,0,0,0,96,32Zm0,176H56V48H96Z\"/>","reset":"<path d=\"M224,128a96,96,0,0,1-94.71,96H128A95.38,95.38,0,0,1,62.1,197.8a8,8,0,0,1,11-11.63A80,80,0,1,0,71.43,71.39a3.07,3.07,0,0,1-.26.25L44.59,96H72a8,8,0,0,1,0,16H24a8,8,0,0,1-8-8V56a8,8,0,0,1,16,0V85.8L60.25,60A96,96,0,0,1,224,128Z\"/>","refresh":"<path d=\"M240,56v48a8,8,0,0,1-8,8H184a8,8,0,0,1,0-16H211.4L184.81,71.64l-.25-.24a80,80,0,1,0-1.67,114.78,8,8,0,0,1,11,11.63A95.44,95.44,0,0,1,128,224h-1.32A96,96,0,1,1,195.75,60L224,85.8V56a8,8,0,1,1,16,0Z\"/>","tap":"<path d=\"M56,76a60,60,0,0,1,120,0,8,8,0,0,1-16,0,44,44,0,0,0-88,0,8,8,0,1,1-16,0Zm140,44a27.9,27.9,0,0,0-13.36,3.39A28,28,0,0,0,144,106.7V76a28,28,0,0,0-56,0v80l-3.82-6.13a28,28,0,0,0-48.41,28.17l29.32,50A8,8,0,1,0,78.89,220L49.6,170a12,12,0,1,1,20.78-12l.14.23,18.68,30A8,8,0,0,0,104,184V76a12,12,0,0,1,24,0v68a8,8,0,1,0,16,0V132a12,12,0,0,1,24,0v20a8,8,0,0,0,16,0v-4a12,12,0,0,1,24,0v36c0,21.61-7.1,36.3-7.16,36.42a8,8,0,0,0,3.58,10.73A7.9,7.9,0,0,0,208,232a8,8,0,0,0,7.16-4.42c.37-.73,8.85-18,8.85-43.58V148A28,28,0,0,0,196,120Z\"/>","skip":"<path d=\"M200,32a8,8,0,0,0-8,8v69.23L72.43,34.45A15.95,15.95,0,0,0,48,47.88V208.12a16,16,0,0,0,24.43,13.43L192,146.77V216a8,8,0,0,0,16,0V40A8,8,0,0,0,200,32ZM64,207.93V48.05l127.84,80Z\"/>","lap":"<path d=\"M42.76,50A8,8,0,0,0,40,56V224a8,8,0,0,0,16,0V179.77c26.79-21.16,49.87-9.75,76.45,3.41,16.4,8.11,34.06,16.85,53,16.85,13.93,0,28.54-4.75,43.82-18a8,8,0,0,0,2.76-6V56A8,8,0,0,0,218.76,50c-28,24.23-51.72,12.49-79.21-1.12C111.07,34.76,78.78,18.79,42.76,50ZM216,172.25c-26.79,21.16-49.87,9.74-76.45-3.41-25-12.35-52.81-26.13-83.55-8.4V59.79c26.79-21.16,49.87-9.75,76.45,3.4,25,12.35,52.82,26.13,83.55,8.4Z\"/>","meter":"<path d=\"M212.92,17.69a8,8,0,0,0-6.86-1.45l-128,32A8,8,0,0,0,72,56V166.08A36,36,0,1,0,88,196V110.25l112-28v51.83A36,36,0,1,0,216,164V24A8,8,0,0,0,212.92,17.69ZM52,216a20,20,0,1,1,20-20A20,20,0,0,1,52,216ZM88,93.75V62.25l112-28v31.5ZM180,184a20,20,0,1,1,20-20A20,20,0,0,1,180,184Z\"/>","demo":"<path d=\"M232,136.66A104.12,104.12,0,1,1,119.34,24,8,8,0,0,1,120.66,40,88.12,88.12,0,1,0,216,135.34,8,8,0,0,1,232,136.66ZM120,72v56a8,8,0,0,0,8,8h56a8,8,0,0,0,0-16H136V72a8,8,0,0,0-16,0Zm40-24a12,12,0,1,0-12-12A12,12,0,0,0,160,48Zm36,24a12,12,0,1,0-12-12A12,12,0,0,0,196,72Zm24,36a12,12,0,1,0-12-12A12,12,0,0,0,220,108Z\"/>","sun":"<path d=\"M120,40V16a8,8,0,0,1,16,0V40a8,8,0,0,1-16,0Zm72,88a64,64,0,1,1-64-64A64.07,64.07,0,0,1,192,128Zm-16,0a48,48,0,1,0-48,48A48.05,48.05,0,0,0,176,128ZM58.34,69.66A8,8,0,0,0,69.66,58.34l-16-16A8,8,0,0,0,42.34,53.66Zm0,116.68-16,16a8,8,0,0,0,11.32,11.32l16-16a8,8,0,0,0-11.32-11.32ZM192,72a8,8,0,0,0,5.66-2.34l16-16a8,8,0,0,0-11.32-11.32l-16,16A8,8,0,0,0,192,72Zm5.66,114.34a8,8,0,0,0-11.32,11.32l16,16a8,8,0,0,0,11.32-11.32ZM48,128a8,8,0,0,0-8-8H16a8,8,0,0,0,0,16H40A8,8,0,0,0,48,128Zm80,80a8,8,0,0,0-8,8v24a8,8,0,0,0,16,0V216A8,8,0,0,0,128,208Zm112-88H216a8,8,0,0,0,0,16h24a8,8,0,0,0,0-16Z\"/>","cloud":"<path d=\"M160,40A88.09,88.09,0,0,0,81.29,88.67,64,64,0,1,0,72,216h88a88,88,0,0,0,0-176Zm0,160H72a48,48,0,0,1,0-96c1.1,0,2.2,0,3.29.11A88,88,0,0,0,72,128a8,8,0,0,0,16,0,72,72,0,1,1,72,72Z\"/>","wipe":"<path d=\"M189.66,122.34a8,8,0,0,1,0,11.32l-72,72a8,8,0,0,1-11.32-11.32L164.69,136H32a8,8,0,0,1,0-16H164.69L106.34,61.66a8,8,0,0,1,11.32-11.32ZM216,32a8,8,0,0,0-8,8V216a8,8,0,0,0,16,0V40A8,8,0,0,0,216,32Z\"/>","roll":"<path d=\"M117.66,170.34a8,8,0,0,1,0,11.32l-32,32a8,8,0,0,1-11.32,0l-32-32a8,8,0,0,1,11.32-11.32L72,188.69V48a8,8,0,0,1,16,0V188.69l18.34-18.35A8,8,0,0,1,117.66,170.34Zm96-96-32-32a8,8,0,0,0-11.32,0l-32,32a8,8,0,0,0,11.32,11.32L168,67.31V208a8,8,0,0,0,16,0V67.31l18.34,18.35a8,8,0,0,0,11.32-11.32Z\"/>","dissolve":"<path d=\"M197.58,129.06,146,110l-19-51.62a15.92,15.92,0,0,0-29.88,0L78,110l-51.62,19a15.92,15.92,0,0,0,0,29.88L78,178l19,51.62a15.92,15.92,0,0,0,29.88,0L146,178l51.62-19a15.92,15.92,0,0,0,0-29.88ZM137,164.22a8,8,0,0,0-4.74,4.74L112,223.85,91.78,169A8,8,0,0,0,87,164.22L32.15,144,87,123.78A8,8,0,0,0,91.78,119L112,64.15,132.22,119a8,8,0,0,0,4.74,4.74L191.85,144ZM144,40a8,8,0,0,1,8-8h16V16a8,8,0,0,1,16,0V32h16a8,8,0,0,1,0,16H184V64a8,8,0,0,1-16,0V48H152A8,8,0,0,1,144,40ZM248,88a8,8,0,0,1-8,8h-8v8a8,8,0,0,1-16,0V96h-8a8,8,0,0,1,0-16h8V72a8,8,0,0,1,16,0v8h8A8,8,0,0,1,248,88Z\"/>","off":"<path d=\"M128,24A104,104,0,1,0,232,128,104.11,104.11,0,0,0,128,24Zm88,104a87.56,87.56,0,0,1-20.41,56.28L71.72,60.4A88,88,0,0,1,216,128ZM40,128A87.56,87.56,0,0,1,60.41,71.72L184.28,195.6A88,88,0,0,1,40,128Z\"/>","calibrate":"<path d=\"M232,120h-8.34A96.14,96.14,0,0,0,136,32.34V24a8,8,0,0,0-16,0v8.34A96.14,96.14,0,0,0,32.34,120H24a8,8,0,0,0,0,16h8.34A96.14,96.14,0,0,0,120,223.66V232a8,8,0,0,0,16,0v-8.34A96.14,96.14,0,0,0,223.66,136H232a8,8,0,0,0,0-16Zm-96,87.6V200a8,8,0,0,0-16,0v7.6A80.15,80.15,0,0,1,48.4,136H56a8,8,0,0,0,0-16H48.4A80.15,80.15,0,0,1,120,48.4V56a8,8,0,0,0,16,0V48.4A80.15,80.15,0,0,1,207.6,120H200a8,8,0,0,0,0,16h7.6A80.15,80.15,0,0,1,136,207.6ZM128,88a40,40,0,1,0,40,40A40,40,0,0,0,128,88Zm0,64a24,24,0,1,1,24-24A24,24,0,0,1,128,152Z\"/>","invert":"<path d=\"M128,24A104,104,0,1,0,232,128,104.11,104.11,0,0,0,128,24Zm8,16.37a86.4,86.4,0,0,1,16,3V212.67a86.4,86.4,0,0,1-16,3Zm32,9.26a87.81,87.81,0,0,1,16,10.54V195.83a87.81,87.81,0,0,1-16,10.54ZM40,128a88.11,88.11,0,0,1,80-87.63V215.63A88.11,88.11,0,0,1,40,128Zm160,50.54V77.46a87.82,87.82,0,0,1,0,101.08Z\"/>","save":"<path d=\"M219.31,72,184,36.69A15.86,15.86,0,0,0,172.69,32H48A16,16,0,0,0,32,48V208a16,16,0,0,0,16,16H208a16,16,0,0,0,16-16V83.31A15.86,15.86,0,0,0,219.31,72ZM168,208H88V152h80Zm40,0H184V152a16,16,0,0,0-16-16H88a16,16,0,0,0-16,16v56H48V48H172.69L208,83.31ZM160,72a8,8,0,0,1-8,8H96a8,8,0,0,1,0-16h56A8,8,0,0,1,160,72Z\"/>","lock":"<path d=\"M208,80H176V56a48,48,0,0,0-96,0V80H48A16,16,0,0,0,32,96V208a16,16,0,0,0,16,16H208a16,16,0,0,0,16-16V96A16,16,0,0,0,208,80ZM96,56a32,32,0,0,1,64,0V80H96ZM208,208H48V96H208V208Zm-68-56a12,12,0,1,1-12-12A12,12,0,0,1,140,152Z\"/>","unlock":"<path d=\"M208,80H96V56a32,32,0,0,1,32-32c15.37,0,29.2,11,32.16,25.59a8,8,0,0,0,15.68-3.18C171.32,24.15,151.2,8,128,8A48.05,48.05,0,0,0,80,56V80H48A16,16,0,0,0,32,96V208a16,16,0,0,0,16,16H208a16,16,0,0,0,16-16V96A16,16,0,0,0,208,80Zm0,128H48V96H208V208Zm-68-56a12,12,0,1,1-12-12A12,12,0,0,1,140,152Z\"/>","modes":"<path d=\"M104,40H56A16,16,0,0,0,40,56v48a16,16,0,0,0,16,16h48a16,16,0,0,0,16-16V56A16,16,0,0,0,104,40Zm0,64H56V56h48v48Zm96-64H152a16,16,0,0,0-16,16v48a16,16,0,0,0,16,16h48a16,16,0,0,0,16-16V56A16,16,0,0,0,200,40Zm0,64H152V56h48v48Zm-96,32H56a16,16,0,0,0-16,16v48a16,16,0,0,0,16,16h48a16,16,0,0,0,16-16V152A16,16,0,0,0,104,136Zm0,64H56V152h48v48Zm96-64H152a16,16,0,0,0-16,16v48a16,16,0,0,0,16,16h48a16,16,0,0,0,16-16V152A16,16,0,0,0,200,136Zm0,64H152V152h48v48Z\"/>","settings":"<path d=\"M40,88H73a32,32,0,0,0,62,0h81a8,8,0,0,0,0-16H135a32,32,0,0,0-62,0H40a8,8,0,0,0,0,16Zm64-24A16,16,0,1,1,88,80,16,16,0,0,1,104,64ZM216,168H199a32,32,0,0,0-62,0H40a8,8,0,0,0,0,16h97a32,32,0,0,0,62,0h17a8,8,0,0,0,0-16Zm-48,24a16,16,0,1,1,16-16A16,16,0,0,1,168,192Z\"/>","exit":"<path d=\"M205.66,194.34a8,8,0,0,1-11.32,11.32L128,139.31,61.66,205.66a8,8,0,0,1-11.32-11.32L116.69,128,50.34,61.66A8,8,0,0,1,61.66,50.34L128,116.69l66.34-66.35a8,8,0,0,1,11.32,11.32L139.31,128Z\"/>","none":"<path d=\"M224,128a8,8,0,0,1-8,8H40a8,8,0,0,1,0-16H216A8,8,0,0,1,224,128Z\"/>","alarm":"<path d=\"M128,40a96,96,0,1,0,96,96A96.11,96.11,0,0,0,128,40Zm0,176a80,80,0,1,1,80-80A80.09,80.09,0,0,1,128,216ZM61.66,37.66l-32,32A8,8,0,0,1,18.34,58.34l32-32A8,8,0,0,1,61.66,37.66Zm176,32a8,8,0,0,1-11.32,0l-32-32a8,8,0,0,1,11.32-11.32l32,32A8,8,0,0,1,237.66,69.66ZM184,128a8,8,0,0,1,0,16H128a8,8,0,0,1-8-8V80a8,8,0,0,1,16,0v48Z\"/>","bell":"<path d=\"M221.8,175.94C216.25,166.38,208,139.33,208,104a80,80,0,1,0-160,0c0,35.34-8.26,62.38-13.81,71.94A16,16,0,0,0,48,200H88.81a40,40,0,0,0,78.38,0H208a16,16,0,0,0,13.8-24.06ZM128,216a24,24,0,0,1-22.62-16h45.24A24,24,0,0,1,128,216ZM48,184c7.7-13.24,16-43.92,16-80a64,64,0,1,1,128,0c0,36.05,8.28,66.73,16,80Z\"/>","bellOff":"<path d=\"M53.92,34.62A8,8,0,1,0,42.08,45.38L58.82,63.8A79.59,79.59,0,0,0,48,104c0,35.34-8.26,62.38-13.81,71.94A16,16,0,0,0,48,200H88.8a40,40,0,0,0,78.4,0h15.44l19.44,21.38a8,8,0,1,0,11.84-10.76ZM128,216a24,24,0,0,1-22.62-16h45.24A24,24,0,0,1,128,216ZM48,184c7.7-13.24,16-43.92,16-80a63.65,63.65,0,0,1,6.26-27.62L168.09,184Zm166-4.73a8.13,8.13,0,0,1-2.93.55,8,8,0,0,1-7.44-5.08C196.35,156.19,192,129.75,192,104A64,64,0,0,0,96.43,48.31a8,8,0,0,1-7.9-13.91A80,80,0,0,1,208,104c0,35.35,8.05,58.59,10.52,64.88A8,8,0,0,1,214,179.25Z\"/>","snooze":"<path d=\"M152,144a8,8,0,0,1-8,8H112a8,8,0,0,1-6.65-12.44L129.05,104H112a8,8,0,0,1,0-16h32a8,8,0,0,1,6.65,12.44L127,136h17A8,8,0,0,1,152,144Zm69.84,48A15.8,15.8,0,0,1,208,200H167.19a40,40,0,0,1-78.38,0H48a16,16,0,0,1-13.8-24.06C39.75,166.38,48,139.34,48,104a80,80,0,1,1,160,0c0,35.33,8.26,62.38,13.81,71.94A15.89,15.89,0,0,1,221.84,192Zm-71.22,8H105.38a24,24,0,0,0,45.24,0ZM208,184c-7.73-13.27-16-43.95-16-80a64,64,0,1,0-128,0c0,36.06-8.28,66.74-16,80Z\"/>","stop":"<path d=\"M200,40H56A16,16,0,0,0,40,56V200a16,16,0,0,0,16,16H200a16,16,0,0,0,16-16V56A16,16,0,0,0,200,40Zm0,160H56V56H200V200Z\"/>"};
for(const n of ['app1','app2','app3','app4'])paths[n]='<path d="M48 48h64v64H48zM144 48h64v64h-64zM48 144h64v64H48zM144 144h64v64h-64z"/>';
const icon=name=>`<svg viewBox="0 0 256 256" aria-hidden="true">${paths[name]||paths.none}</svg>`;
for(const el of document.querySelectorAll('[data-icon]'))el.outerHTML=icon(el.dataset.icon);
const clockModes=['clock','seconds','date','calendar'],appModes=['countdown','pomodoro','stopwatch','tempo','sky','life','snow','rain','dither','snake','pong','calibrate','app1','app2','app3','app4'];
const fonts=['pixel','thin','segment','tiny5','arcade'],effects=['off','wipe','roll','dissolve'];
const topKeys=['snooze','brightness','mode','bell'],backKeys=['up','down','set','alarm'];
const keyLabel={snooze:'SNOOZE',brightness:'BRIGHT',mode:'MODE',bell:'BELL',up:'UP',down:'DOWN',set:'SET',alarm:'ALARM'};
const keyDefault={snooze:'clock',brightness:'bright',mode:'next',bell:'effect',up:'font +',down:'font -',set:'unlock',alarm:'cal'};
const tile=(attr,name,ico)=>`<button class="tile" ${attr}="${name}" aria-label="${name}">${icon(ico||name)}<span class="label">${name}</span></button>`;
$('modes').innerHTML=[...clockModes,...appModes].map(n=>tile('data-mode',n)).join('');
$('fonts').innerHTML=fonts.map(n=>`<button class="font-btn" data-font="${n}" aria-label="${n}"><canvas data-sample="${n}" role="img" aria-label="${n} sample"></canvas><span class="label">${n}</span></button>`).join('');
const alarmEffects=['flash','invert','pulse','steady'],alarmSounds=['off','beep','chime','melody'],snoozeOpts=[1,3,5,9,10,15,20,30],ringOpts=[1,3,5,10,15,30,60];
let alarms=[];
const opts=(list,fmt)=>list.map(v=>`<option value="${v}">${fmt?fmt(v):v}</option>`).join('');
$('alarmSettings').innerHTML=[0,1,2,3].map(i=>`<div class="alarm" data-alarm="${i}"><div class="row"><input class="field time" type="time" data-f="time" aria-label="Time"><button data-alarm-toggle aria-label="On or off"></button><button data-alarm-test aria-label="Test">${icon('play')}</button></div><div class="days">${'SMTWTFS'.split('').map((d,j)=>`<button data-day="${j}" aria-label="${['Sun','Mon','Tue','Wed','Thu','Fri','Sat'][j]}">${d}</button>`).join('')}</div><div class="grid4"><select data-f="effect" aria-label="Effect">${opts(alarmEffects)}</select><select data-f="sound" aria-label="Sound">${opts(alarmSounds)}</select><select data-f="snooze" aria-label="Snooze minutes">${opts(snoozeOpts,v=>'Zz '+v+'m')}</select><select data-f="ring" aria-label="Ring minutes">${opts(ringOpts,v=>v+'m')}</select></div></div>`).join('');
function renderAlarms(){for(const card of document.querySelectorAll('[data-alarm]')){const a=alarms[card.dataset.alarm];if(!a)continue;card.classList.toggle('disabled',!a.enabled);for(const el of card.querySelectorAll('[data-f]')){el.disabled=!editable();if(document.activeElement!==el)el.value=a[el.dataset.f]}const tg=card.querySelector('[data-alarm-toggle]');tg.disabled=!editable();tg.classList.toggle('on',!!a.enabled);tg.innerHTML=icon(a.enabled?'bell':'bellOff');for(const d of card.querySelectorAll('[data-day]')){d.disabled=!editable();d.classList.toggle('on',!!(a.days>>d.dataset.day&1))}}}
async function loadAlarms(){try{alarms=(await get('/api/alarms')).alarms;renderAlarms()}catch(e){}}
function saveAlarm(i,patch){const a={...alarms[i],...patch};alarms[i]=a;renderAlarms();post('/api/alarm',{index:i,time:a.time,days:a.days,effect:a.effect,sound:a.sound,snooze:a.snooze,ring:a.ring,enabled:a.enabled?'1':'0'}).then(loadAlarms).catch(loadAlarms)}
function renderAlarmBar(){const al=state.status.alarm||{},bar=$('alarmBar');const ringing=al.ringing>=0,snoozed=al.snoozed>=0;bar.hidden=!ringing&&!snoozed;if(bar.hidden)return;const a=alarms[ringing?al.ringing:al.snoozed];const mmss=n=>Math.floor(n/60)+':'+String(n%60).padStart(2,'0');$('alarmBarText').textContent=ringing?(a?a.time:'Alarm'):'Zz '+mmss(al.snooze_s||0);$('alarmSnooze').hidden=!ringing}
document.addEventListener('change',e=>{const card=e.target.closest('[data-alarm]');if(!card||!e.target.dataset.f)return;const f=e.target.dataset.f,v=e.target.value;saveAlarm(Number(card.dataset.alarm),{[f]:['snooze','ring'].includes(f)?Number(v):v})});
let fontSamples=null;
function paintFontSamples(){if(!fontSamples)return;const all=Object.values(fontSamples);let x0=41,x1=0,y0=8,y1=0;for(const b of all)for(let y=0;y<9;y++)for(let x=0;x<42;x++)if(b[y*42+x]==='1'){x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y)}const w=x1-x0+1,h=y1-y0+1;for(const c of document.querySelectorAll('[data-sample]')){const b=fontSamples[c.dataset.sample];if(!b)continue;if(c.width!==w*10){c.width=w*10;c.height=h*10}const g=c.getContext('2d');g.clearRect(0,0,c.width,c.height);g.fillStyle=getComputedStyle(c.parentElement).color;for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++)if(b[y*42+x]==='1')g.fillRect((x-x0)*10+1,(y-y0)*10+1,8,8)}}
async function loadFontSamples(){if(fontSamples)return;try{fontSamples=(await get('/api/fonts')).fonts;paintFontSamples()}catch(e){}}
$('effects').innerHTML=effects.map(n=>tile('data-effect',n)).join('');
$('editMode').innerHTML='<option value="default">default</option><optgroup label="clock">'+clockModes.map(n=>`<option value="${n}">${n}</option>`).join('')+'</optgroup><optgroup label="apps">'+appModes.map(n=>`<option value="${n}">${n}</option>`).join('')+'</optgroup>';
const keyTile=k=>`<button class="key" data-key="${k}" aria-label="${k}"><b>${keyLabel[k]}</b><small></small></button>`;
$('topKeys').innerHTML=topKeys.map(keyTile).join('');$('backKeys').innerHTML=backKeys.map(keyTile).join('');
let pairKey='';try{pairKey=localStorage.getItem('kortlinje-key')||''}catch(e){}
let pairing=false;
const editable=()=>state.paired||state.unlocked;
const state={token:'',mode:'clock',font:'pixel',effect:'off',brightness:7,invert:false,unlocked:false,tab:'modes',settingsTab:'display',status:{},bits:'0'.repeat(378),buttonMap:{},buttons:{},weatherLat:'',weatherLon:'',weather:{},paired:false};
let weatherDirty=false,selectedKey='snooze',lastCounts=null;const flashUntil={},lastKeyAt={top:0,back:0};


const canvas=$('matrix'),ctx=canvas.getContext('2d');
function paint(){const css=getComputedStyle(document.documentElement),on=css.getPropertyValue('--led-on').trim(),off=css.getPropertyValue('--led-off').trim();ctx.clearRect(0,0,840,180);for(let y=0;y<9;y++)for(let x=0;x<42;x++){ctx.fillStyle=state.bits[y*42+x]==='1'?on:off;ctx.fillRect(x*20+2,y*20+2,16,16)}}

function tab(name){state.tab=name;for(const b of document.querySelectorAll('[data-tab]'))b.classList.toggle('on',b.dataset.tab===name);for(const [n,id] of [['modes','modesPage'],['settings','settingsPage']])$(id).classList.toggle('on',n===name)}
function settingsTab(name){state.settingsTab=name;for(const b of document.querySelectorAll('[data-settings-tab]'))b.classList.toggle('on',b.dataset.settingsTab===name);for(const [n,id] of [['display','displaySettings'],['buttons','buttonsSettings'],['weather','weatherSettings'],['alarm','alarmSettings'],['api','apiSettings']])$(id).classList.toggle('on',n===name);if(name==='alarm')loadAlarms();if(name==='api')loadApiKey()}
async function loadApiKey(){if(!pairKey){$('apiKey').textContent='-';return}try{const r=await fetch('/api/key?key='+pairKey);$('apiKey').textContent=r.ok?(await r.json()).api_key:'-';const i=await fetch('/api/integrations?key='+pairKey);if(i.ok)showIntegrations(await i.json(),true)}catch(e){}}
function showIntegrations(d,fill){const m=d.mqtt,w=d.webhook;if(fill){$('mqttUri').value=m.uri;$('mqttUser').value=m.user;$('mqttPrefix').value=m.prefix;$('mqttPass').value='';$('webhookUrl').value=w.url}$('mqttPass').placeholder=m.pass_set?'••••••':'Password';$('mqttState').textContent=!m.uri?'off':m.connected?'connected':'offline';$('mqttTopic').textContent=m.uri?m.prefix+'/…':'';$('webhookState').textContent=!w.url?'off':w.last_status>0?'HTTP '+w.last_status:w.last_status<0?'error':'ready';$('webhookCount').textContent=w.url?w.sent+' / '+w.failed:''}
async function saveIntegrations(data){if(!pairKey)return nudgeLock();const r=await fetch('/api/integrations',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({...data,key:pairKey})});if(r.ok)showIntegrations(await r.json(),false);else $(data.webhook!==undefined?'webhookState':'mqttState').textContent='invalid'}

function renderKeys(){const b=state.buttons,now=Date.now();for(const el of document.querySelectorAll('.key')){const k=el.dataset.key,m=state.buttonMap[k]||'default';el.querySelector('small').textContent=m==='default'?keyDefault[k]:m;el.classList.toggle('assigned',m!=='default');el.classList.toggle('selected',k===selectedKey);const held=(b.top_held&&b.top_key===k)||(b.back_held&&b.back_key===k);el.classList.toggle('held',!!held);el.classList.toggle('flash',!held&&(flashUntil[k]||0)>now)}
$('editKeyName').textContent=keyLabel[selectedKey];const sel=$('editMode');sel.disabled=!editable();if(document.activeElement!==sel)sel.value=state.buttonMap[selectedKey]||'default';
const top=lastKeyAt.top>=lastKeyAt.back,lk=top?b.top_key:b.back_key,lmv=top?b.top_last_press_mv:b.back_last_press_mv;$('calKey').textContent=lk&&lk!=='none'?keyLabel[lk]:(lmv?'?':'-');$('calMv').textContent=(lmv||0)+' mV';$('openCalibrate').classList.toggle('on',state.mode==='calibrate')}
function trackPresses(b){if(lastCounts){const now=Date.now();if(b.top_count!==lastCounts.top){lastKeyAt.top=now;if(b.top_key!=='none')flashUntil[b.top_key]=now+700}if(b.back_count!==lastCounts.back){lastKeyAt.back=now;if(b.back_key!=='none')flashUntil[b.back_key]=now+700}}lastCounts={top:b.top_count,back:b.back_count}}

const deg=v=>Math.round(v)+'°';
const age=s=>s<60?'now':s<3600?Math.floor(s/60)+'m':Math.floor(s/3600)+'h';
function renderWeather(){const r=state.room||{};$('room').hidden=!r.valid;if(r.valid){$('roomIcon').innerHTML=icon('house');$('roomTemp').textContent=r.temp.toFixed(1)+'°';$('roomMeta').textContent=r.humidity+'%'}
const w=state.weather||{};$('wx').hidden=!w.valid;if(w.valid){$('wxIcon').innerHTML=icon(w.condition);$('wxTemp').textContent=deg(w.temp);$('wxMeta').textContent=deg(w.max)+' / '+deg(w.min)+(w.humidity>=0?'  ·  '+w.humidity+'%':'')}
$('wxTag').textContent=w.busy?'…':w.valid?deg(w.temp)+' '+w.condition:w.error?'ERR '+w.error:w.configured?'…':'-';$('wxAge').textContent=w.valid?age(w.age_s):''}

function active(){for(const b of document.querySelectorAll('[data-mode]'))b.classList.toggle('on',b.dataset.mode===state.mode);for(const b of document.querySelectorAll('[data-font]'))b.classList.toggle('on',b.dataset.font===state.font);for(const b of document.querySelectorAll('[data-effect]'))b.classList.toggle('on',b.dataset.effect===state.effect);$('invert').classList.toggle('on',state.invert);const ed=editable();$('lock').classList.toggle('on',ed);$('lock').classList.toggle('pending',pairing);$('lock').innerHTML=icon(ed?'unlock':'lock');$('settingsPage').classList.toggle('locked',!ed);$('saveWeather').disabled=!ed;$('brightness').value=state.brightness;$('brightnessValue').textContent=state.brightness;paintFontSamples();renderKeys();renderAlarms()}

async function get(path){const r=await fetch(path,{cache:'no-store'});if(!r.ok)throw Error(r.status);return r.json()}
async function post(path,data){if(!state.token)throw Error('offline');const r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({...data,token:state.token,...(pairKey?{key:pairKey}:{})})});if(r.status===423){if(state.paired){state.paired=false;pairKey='';try{localStorage.removeItem('kortlinje-key')}catch(e){}active()}nudgeLock()}if(!r.ok){const err=Error(r.status);err.status=r.status;throw err}return r.json()}
async function postRaw(path,data){if(!state.token)throw Error('offline');const r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({...data,token:state.token})});return {status:r.status,body:await r.json().catch(()=>({}))}}
function fail(e){if(!e||!e.status)setConnection(false)}
function nudgeLock(){const l=$('lock');l.classList.remove('nudge');void l.offsetWidth;l.classList.add('nudge')}
async function checkPaired(){if(!pairKey){state.paired=false;return}try{const r=await postRaw('/api/paired',{key:pairKey});state.paired=!!r.body.paired;if(!state.paired){pairKey='';try{localStorage.removeItem('kortlinje-key')}catch(e){}}}catch(e){}}
async function startPairing(){if(pairing||editable())return;pairing=true;active();const nonce=Array.from(crypto.getRandomValues(new Uint8Array(12)),b=>b.toString(16).padStart(2,'0')).join('');try{await postRaw('/api/pair-request',{nonce});const t0=Date.now();while(Date.now()-t0<62000){await new Promise(r=>setTimeout(r,1000));const r=await postRaw('/api/pair',{nonce});if(r.status===200&&r.body.key){pairKey=r.body.key;try{localStorage.setItem('kortlinje-key',pairKey)}catch(e){}state.paired=true;break}if(r.status===409&&!r.body.pending)break}}catch(e){}pairing=false;active();renderAlarms()}
function setConnection(ok){$('matrixBox').classList.toggle('off',!ok)}
async function refresh(){try{const [settings,status,frame,buttons]=await Promise.all([get('/api/settings'),get('/status'),get('/api/frame'),get('/buttons')]);Object.assign(state,{token:settings.token,unlocked:settings.unlocked,status,buttons,mode:frame.mode,bits:frame.bits,font:settings.font,effect:settings.effect,brightness:settings.brightness,invert:settings.invert,buttonMap:settings.button_map||{},weatherLat:settings.weather_lat||'',weatherLon:settings.weather_lon||'',weather:status.weather||{},room:status.room||{}});trackPresses(buttons);if(!weatherDirty){$('weatherLat').value=state.weatherLat;$('weatherLon').value=state.weatherLon}
loadFontSamples();if(!alarms.length)loadAlarms();$('version').textContent='v'+status.version;setConnection(true);paint();active();renderControls();renderWeather();renderAlarmBar()}catch(e){setConnection(false)}}
async function updateFrame(){try{const frame=await get('/api/frame');state.bits=frame.bits;state.mode=frame.mode;setConnection(true);paint();active()}catch(e){setConnection(false)}}
async function pollKeys(){if(document.hidden||state.tab!=='settings'||state.settingsTab!=='buttons')return;try{const b=await get('/buttons');state.buttons=b;trackPresses(b);renderKeys()}catch(e){}}

function appValue(){const s=state.status,m=state.mode;let v='',u='';const mmss=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');if(m==='countdown')v=mmss(s.countdown_remaining_s||0);else if(m==='pomodoro'){v=mmss(s.pomodoro_remaining_s||0);u=s.pomodoro_work?'work':'break'}else if(m==='stopwatch'){v=((s.stopwatch_ms||0)/1000).toFixed(1);u='s'}else if(m==='tempo'){v=s.tempo_bpm||0;u='BPM'}else if(m==='snake')v=s.snake_score||0;else if(m==='pong')v=(s.pong_player||0)+' : '+(s.pong_cpu||0);else if(m==='calibrate'){v=s.calibration_label||'PRESS';u=s.calibration_mv?s.calibration_mv+' mV':''}else if(m==='sky'){const w=s.weather||{};v=s.sky_condition||'';u=w.valid?deg(w.temp):''}$('valuePanel').hidden=v==='';$('appValue').textContent=v;$('appUnit').textContent=u}
function controlButton(action,shape,label){return `<button data-action="${action}" aria-label="${label}">${icon(shape)}</button>`}
function renderControls(){const m=state.mode,c=$('controls');let html='';if(m==='countdown')html=controlButton('toggle','play','Start or pause')+controlButton('reset','reset','Reset')+'<div class="number"><input id="seconds" type="number" min="10" max="5999" aria-label="Seconds"><span class="unit">s</span></div>'+controlButton('configure','play','Set');else if(m==='pomodoro')html=controlButton('toggle','play','Start or pause')+controlButton('reset','reset','Reset')+controlButton('skip','skip','Skip')+controlButton('demo','demo','Demo');else if(m==='stopwatch')html=controlButton('toggle','play','Start or pause')+controlButton('lap','lap','Lap')+controlButton('reset','reset','Reset');else if(m==='tempo')html=controlButton('tap','tap','Tap')+controlButton('meter','meter','Meter')+controlButton('reset','reset','Reset');else if(m==='sky')html=['sun','cloud','rain','snow'].map(n=>`<button data-condition="${n}" aria-label="${n}">${icon(n)}</button>`).join('');else if(m==='snake')html=['up','left','down','right'].map(n=>controlButton(n,n,n)).join('')+controlButton('restart','reset','Restart');else if(m==='pong')html=controlButton('up','up','Up')+controlButton('down','down','Down')+controlButton('restart','reset','Restart');else if(m==='calibrate')html=`<button data-mode="clock" aria-label="Exit">${icon('exit')}</button>`;if(c.dataset.mode!==m){c.innerHTML=html;c.dataset.mode=m;if(m==='countdown')$('seconds').value=state.status.countdown_preset_s||300}const toggle=c.querySelector('[data-action=toggle]');if(toggle)toggle.innerHTML=icon((m==='countdown'?state.status.countdown_running:m==='pomodoro'?state.status.pomodoro_running:state.status.stopwatch_running)?'pause':'play');for(const b of c.querySelectorAll('[data-condition]'))b.classList.toggle('on',b.dataset.condition===state.status.sky_condition);appValue()}

async function mode(name){try{await post('/api/mode',{mode:name});state.mode=name;active();renderControls();await updateFrame()}catch(e){fail(e)}}
async function action(name){try{const m=state.mode,path=['snake','pong'].includes(m)?'/api/game':'/api/app',data={action:name};if(m==='countdown'&&name==='configure')data.seconds=$('seconds').value;await post(path,data);await refresh()}catch(e){fail(e)}}
async function previewStyle(){try{await post('/api/style',{font:state.font,effect:state.effect,brightness:state.brightness,invert:state.invert?'1':'0'});await updateFrame()}catch(e){fail(e);refresh()}}
let previewTimer=0;function queueStyle(){if(!editable()){nudgeLock();refresh();return}active();clearTimeout(previewTimer);previewTimer=setTimeout(previewStyle,120)}

document.addEventListener('click',e=>{if(!editable()&&e.target.closest('#settingsPage .panel')&&!e.target.closest('[data-alarm-test],#preview'))nudgeLock();const b=e.target.closest('button');if(!b)return;const card=b.closest('[data-alarm]');if(card){const i=Number(card.dataset.alarm),a=alarms[i];if(b.hasAttribute('data-alarm-test'))post('/api/alarm-action',{action:'test',index:i}).then(refresh).catch(fail);else if(a&&b.hasAttribute('data-alarm-toggle'))saveAlarm(i,{enabled:!a.enabled});else if(a&&b.dataset.day!==undefined)saveAlarm(i,{days:a.days^(1<<Number(b.dataset.day))});return}if(b.dataset.alarmAction){post('/api/alarm-action',{action:b.dataset.alarmAction}).then(refresh).catch(fail);return}if(b.dataset.tab)tab(b.dataset.tab);else if(b.dataset.settingsTab)settingsTab(b.dataset.settingsTab);else if(b.dataset.key){selectedKey=b.dataset.key;renderKeys()}else if(b.id==='openCalibrate')mode(state.mode==='calibrate'?'clock':'calibrate');else if(b.id==='refreshWeather')post('/api/weather-refresh',{}).then(()=>setTimeout(refresh,600)).catch(fail);else if(b.dataset.mode)mode(b.dataset.mode);else if(b.dataset.font){state.font=b.dataset.font;queueStyle()}else if(b.dataset.effect){state.effect=b.dataset.effect;queueStyle()}else if(b.dataset.action)action(b.dataset.action);else if(b.dataset.condition)post('/api/app',{action:'set',condition:b.dataset.condition}).then(refresh).catch(fail)});
$('editMode').addEventListener('change',e=>{post('/api/button-map',{key:selectedKey,mode:e.target.value}).then(settings=>{state.buttonMap=settings.button_map;e.target.blur();active()}).catch(()=>refresh())});
for(const id of ['weatherLat','weatherLon'])$(id).addEventListener('input',()=>{weatherDirty=true});
$('saveMqtt').addEventListener('click',()=>saveIntegrations({mqtt_uri:$('mqttUri').value.trim(),mqtt_user:$('mqttUser').value.trim(),mqtt_pass:$('mqttPass').value,mqtt_prefix:$('mqttPrefix').value.trim()}).then(()=>{$('mqttPass').value='';setTimeout(loadApiKey,3000)}));
$('saveWebhook').addEventListener('click',()=>saveIntegrations({webhook:$('webhookUrl').value.trim()}));
$('testWebhook').addEventListener('click',async()=>{if(!pairKey)return nudgeLock();await fetch('/api/v1/test-event',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({key:pairKey})});setTimeout(loadApiKey,2500)});
$('newApiKey').addEventListener('click',async()=>{if(!pairKey)return nudgeLock();const r=await fetch('/api/key',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({key:pairKey})});if(r.ok)$('apiKey').textContent=(await r.json()).api_key});
$('saveWeather').addEventListener('click',()=>post('/api/weather-config',{lat:$('weatherLat').value.trim(),lon:$('weatherLon').value.trim()}).then(()=>{weatherDirty=false;setTimeout(refresh,300)}).catch(()=>{$('wxTag').textContent='ERR'}));
$('brightness').addEventListener('input',e=>{state.brightness=Number(e.target.value);queueStyle()});
$('invert').addEventListener('click',()=>{state.invert=!state.invert;queueStyle()});
$('preview').addEventListener('click',()=>post('/api/preview',{font:state.font,effect:state.effect}).then(updateFrame).catch(fail));
$('lock').addEventListener('click',startPairing);
matchMedia('(prefers-color-scheme: dark)').addEventListener('change',()=>{paint();paintFontSamples()});
active();paint();checkPaired().then(refresh);
setInterval(()=>{if(!document.hidden)refresh()},2500);
setInterval(()=>{if(!document.hidden)updateFrame()},350);
setInterval(pollKeys,200);
</script>
</body>
</html>
)KORTLINJE";
