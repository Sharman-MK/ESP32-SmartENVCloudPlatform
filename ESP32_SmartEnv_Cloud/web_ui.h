#ifndef WEB_UI_H
#define WEB_UI_H
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESP32 Live Monitor — Analysis, Telegram Bot &amp; Relay Control</title>
  <style>
    :root {
      --bg: #0b1120;
      --bg-card: #131c31;
      --bg-elev: #1e293b;
      --border: #283655;
      --text: #f1f5f9;
      --muted: #94a3b8;
      --primary: #3b82f6;
      --green: #10b981;
      --amber: #f59e0b;
      --rose: #f43f5e;
      --cyan: #06b6d4;
      --radius: 14px;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
      background: radial-gradient(circle at 85% 0%, #172554 0%, var(--bg) 55%);
      color: var(--text);
      min-height: 100vh;
      line-height: 1.45;
    }
    header {
      background: rgba(11, 17, 32, 0.92);
      backdrop-filter: blur(10px);
      border-bottom: 1px solid var(--border);
      position: sticky; top: 0; z-index: 30;
    }
    .header-inner {
      max-width: 1320px; margin: 0 auto; padding: 13px 20px;
      display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 12px;
    }
    .brand { display: flex; align-items: center; gap: 12px; }
    .badge-logo {
      width: 40px; height: 40px; border-radius: 10px;
      background: linear-gradient(135deg, #2563eb, #06b6d4);
      display: grid; place-items: center; font-weight: 800; font-size: 13.5px;
    }
    .brand h1 { font-size: 17.5px; font-weight: 700; }
    .brand p { font-size: 12px; color: var(--muted); }
    .header-right { display: flex; flex-wrap: wrap; align-items: center; gap: 10px; }
    .pill {
      display: inline-flex; align-items: center; gap: 7px;
      padding: 6px 12px; border-radius: 999px; font-size: 12px; font-weight: 600;
      background: rgba(16, 185, 129, 0.14); border: 1px solid rgba(16, 185, 129, 0.4); color: #34d399;
    }
    .pill.warn { background: rgba(245, 158, 11, 0.15); border-color: rgba(245, 158, 11, 0.45); color: #fbbf24; }
    .pill.err  { background: rgba(244, 63, 94, 0.15); border-color: rgba(244, 63, 94, 0.45); color: #fda4af; }
    .dot { width: 8px; height: 8px; border-radius: 50%; background: currentColor; animation: pulse 2s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.4; } }

    .mode-seg {
      display: inline-flex; background: var(--bg-elev); border: 1px solid var(--border);
      border-radius: 10px; padding: 3px;
    }
    .mode-seg button {
      background: transparent; border: none; color: var(--muted);
      font-size: 12px; font-weight: 600; padding: 6px 11px; border-radius: 7px; cursor: pointer;
    }
    .mode-seg button.active { background: var(--primary); color: #fff; }

    main { max-width: 1320px; margin: 0 auto; padding: 18px 20px 48px; }
    .card {
      background: var(--bg-card); border: 1px solid var(--border);
      border-radius: var(--radius); padding: 17px;
      box-shadow: 0 10px 26px rgba(2, 6, 23, 0.35);
    }
    .conn-bar {
      display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 12px;
      margin-bottom: 16px;
    }
    .conn-inputs { display: flex; flex: 1; min-width: 260px; gap: 8px; flex-wrap: wrap; }
    .conn-inputs input {
      flex: 1; min-width: 190px; background: #0b1120; border: 1px solid var(--border);
      color: var(--text); padding: 8px 12px; border-radius: 8px; font-family: Consolas, monospace; font-size: 13px;
    }
    .btn {
      background: var(--primary); color: #fff; border: none; padding: 8px 14px;
      border-radius: 8px; font-size: 12.5px; font-weight: 600; cursor: pointer; white-space: nowrap;
    }
    .btn:hover { filter: brightness(1.1); }
    .btn-green { background: #059669; }
    .btn-amber { background: #d97706; }
    .btn-outline { background: var(--bg-elev); border: 1px solid var(--border); color: var(--text); }
    .btn-relay {
      min-width: 138px; padding: 10px 16px; border-radius: 10px;
      font-size: 13px; font-weight: 700; border: 1.5px solid var(--border);
      background: #1e293b; color: #cbd5e1; cursor: pointer; transition: 0.18s;
    }
    .btn-relay.is-on-r1 {
      background: linear-gradient(135deg, #d97706, #f59e0b);
      border-color: #fde047; color: #0b1120; box-shadow: 0 0 16px rgba(245, 158, 11, 0.35);
    }
    .btn-relay.is-on-r2 {
      background: linear-gradient(135deg, #0284c7, #38bdf8);
      border-color: #7dd3fc; color: #0b1120; box-shadow: 0 0 16px rgba(56, 189, 248, 0.35);
    }

    .kpi-grid {
      display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 15px; margin-bottom: 16px;
    }
    .kpi-head { display: flex; justify-content: space-between; font-size: 12px; color: var(--muted); font-weight: 700; }
    .pin-tag {
      font-family: Consolas, monospace; font-size: 11px; padding: 2px 7px; border-radius: 6px;
      background: rgba(148, 163, 184, 0.14); color: #cbd5e1;
    }
    .kpi-val { font-size: 30px; font-weight: 800; margin: 6px 0 8px; display: flex; align-items: baseline; gap: 8px; }
    .kpi-unit { font-size: 14px; color: var(--muted); font-weight: 600; }
    .meter { height: 7px; background: #0b1120; border-radius: 999px; overflow: hidden; margin-bottom: 8px; }
    .meter-fill { height: 100%; border-radius: 999px; transition: width 0.25s; }
    .kpi-foot { font-size: 11.5px; color: var(--muted); display: flex; justify-content: space-between; }

    .mid-grid { display: grid; grid-template-columns: 1.05fr 1.15fr; gap: 16px; margin-bottom: 16px; }
    @media (max-width: 960px) { .mid-grid { grid-template-columns: 1fr; } }
    .section-title {
      font-size: 14px; font-weight: 700; margin-bottom: 12px;
      display: flex; justify-content: space-between; align-items: center; gap: 8px; flex-wrap: wrap;
    }

    .relay-box {
      background: rgba(11, 17, 32, 0.65); border: 1px solid var(--border);
      border-radius: 11px; padding: 13px; margin-bottom: 11px;
      display: flex; justify-content: space-between; align-items: center; gap: 12px; flex-wrap: wrap;
    }
    .relay-box.on-r1 { border-color: #f59e0b; }
    .relay-box.on-r2 { border-color: #38bdf8; }

    .analysis-grid {
      display: grid; grid-template-columns: repeat(auto-fit, minmax(160px, 1fr)); gap: 10px;
    }
    .stat-mini {
      background: rgba(11, 17, 32, 0.65); border: 1px solid var(--border);
      border-radius: 10px; padding: 10px 12px;
    }
    .stat-mini .lbl { font-size: 11px; color: var(--muted); font-weight: 600; }
    .stat-mini .val { font-size: 17px; font-weight: 800; margin-top: 2px; font-family: Consolas, monospace; }

    /* OLED Preview */
    .oled-pcb {
      background: linear-gradient(145deg, #0c2d57 0%, #071c38 100%);
      border: 2px solid #1d4ed8; border-radius: 12px; padding: 11px 14px; margin-bottom: 12px;
    }
    .oled-pcb-top {
      display: flex; justify-content: space-between; font-size: 11px; color: #93c5fd;
      font-family: Consolas, monospace; margin-bottom: 7px;
    }
    .oled-bezel {
      background: #030712; border-radius: 8px; padding: 10px; border: 2px solid #1e293b;
      display: flex; justify-content: center;
    }
    canvas#oledCanvas {
      width: 100%; max-width: 384px; aspect-ratio: 2 / 1; image-rendering: pixelated; border-radius: 3px;
    }

    .tg-box {
      background: rgba(14, 165, 233, 0.08); border: 1px solid rgba(56, 189, 248, 0.3);
      border-radius: 11px; padding: 12px 14px; font-size: 12.5px;
    }
    .tg-cmds { display: flex; flex-wrap: wrap; gap: 7px; margin-top: 8px; }
    .tg-cmd {
      background: #0b1120; border: 1px solid var(--border); padding: 4px 9px;
      border-radius: 6px; font-family: Consolas, monospace; font-size: 12px; color: #38bdf8;
    }

    .chart-wrap { width: 100%; height: 220px; }
    canvas#telemetryChart { width: 100%; height: 100%; display: block; }

    .tbl-wrap {
      overflow-x: auto; max-height: 290px; overflow-y: auto;
      border: 1px solid var(--border); border-radius: 10px; background: #0b1120;
    }
    table { width: 100%; border-collapse: collapse; font-size: 12px; white-space: nowrap; }
    th {
      background: #1e293b; color: #cbd5e1; text-align: left; padding: 8px 12px;
      position: sticky; top: 0; border-bottom: 1px solid var(--border);
    }
    td { padding: 7px 12px; border-bottom: 1px solid rgba(40, 54, 85, 0.55); font-family: Consolas, monospace; }
  </style>
</head>
<body>

  <header>
    <div class="header-inner">
      <div class="brand">
        <div class="badge-logo">ESP</div>
        <div>
          <h1>ESP32 Live Sensor &amp; Relay Dashboard</h1>
          <p>LDR (Pin 36) · DHT22 (Pin 32) · Relays (13 &amp; 12) · Buttons (16 &amp; 17) · OLED (21/22)</p>
        </div>
      </div>
      <div class="header-right">
        <div class="pill" id="connPill"><span class="dot"></span><span id="connText">Simulator Active</span></div>
        <div class="mode-seg">
          <button id="btnIpMode" onclick="setMode('ip')">🔌 Live ESP32 IP</button>
          <button id="btnSimMode" class="active" onclick="setMode('sim')">⚡ Simulator</button>
        </div>
      </div>
    </div>
  </header>

  <main>
    <!-- ESP32 IP CONNECTION & SHEETS DOWNLOAD BAR -->
    <div class="card conn-bar">
      <div class="conn-inputs">
        <input type="text" id="inpEspIp" placeholder="Enter ESP32 IP shown on OLED (e.g. 192.168.1.105)" />
        <button class="btn" onclick="connectIp()">Connect Live ESP32</button>
      </div>
      <div style="display:flex;gap:7px;flex-wrap:wrap;align-items:center;">
        <span style="font-size:12px;color:var(--muted);font-weight:600;">Download Sheets CSV:</span>
        <button class="btn btn-outline" onclick="downloadRange('1h')">1 Hour</button>
        <button class="btn btn-outline" onclick="downloadRange('1d')">1 Day</button>
        <button class="btn btn-outline" onclick="downloadRange('1w')">1 Week</button>
        <button class="btn btn-green" onclick="downloadRange('1m')">1 Month</button>
      </div>
    </div>

    <!-- 4 KPI CARDS -->
    <div class="kpi-grid">
      <div class="card">
        <div class="kpi-head"><span>DHT22 TEMPERATURE</span><span class="pin-tag">Pin 32</span></div>
        <div class="kpi-val"><span id="kpiTemp">26.2</span><span class="kpi-unit">°C</span></div>
        <div class="meter"><div id="barTemp" class="meter-fill" style="width:65%;background:linear-gradient(90deg,#3b82f6,#f43f5e);"></div></div>
        <div class="kpi-foot"><span>Rule: &gt; 25.0°C &rarr; R2 ON</span><span id="kpiTempState">ABOVE 25°C</span></div>
      </div>

      <div class="card">
        <div class="kpi-head"><span>DHT22 HUMIDITY</span><span class="pin-tag">Pin 32</span></div>
        <div class="kpi-val"><span id="kpiHum">64</span><span class="kpi-unit">% RH</span></div>
        <div class="meter"><div id="barHum" class="meter-fill" style="width:64%;background:linear-gradient(90deg,#06b6d4,#3b82f6);"></div></div>
        <div class="kpi-foot"><span>Live Relative Humidity</span><span id="kpiDhtOk">Sensor: OK</span></div>
      </div>

      <div class="card">
        <div class="kpi-head"><span>LDR LIGHT SENSOR</span><span class="pin-tag">Pin 36</span></div>
        <div class="kpi-val"><span id="kpiLdr">2450</span><span class="kpi-unit">/ 4095</span></div>
        <div class="meter"><div id="barLdr" class="meter-fill" style="width:60%;background:linear-gradient(90deg,#6366f1,#facc15);"></div></div>
        <div class="kpi-foot"><span>Rule: &gt; 2000 &rarr; R1 ON</span><span id="kpiLdrState">HIGH</span></div>
      </div>

      <div class="card">
        <div class="kpi-head"><span>RECORDED SAMPLES</span><span class="pin-tag" id="kpiIpTag">Simulator</span></div>
        <div class="kpi-val"><span id="kpiCount">0</span><span class="kpi-unit">rows</span></div>
        <div class="kpi-foot"><span>Auto + Manual Hybrid</span><span id="kpiLastTime">--:--:--</span></div>
      </div>
    </div>

    <!-- MIDDLE: RELAY CONTROLS + LIVE OLED & TELEGRAM BOT -->
    <div class="mid-grid">
      <div class="card">
        <div class="section-title">
          <span>⚡ Relay Controls &amp; Live Data Analysis</span>
          <span class="pin-tag">Btn1:16 · Btn2:17</span>
        </div>

        <div class="relay-box" id="boxR1">
          <div>
            <div style="font-weight:700;font-size:14px;">Relay 1 (Pin 13) — <span id="lblR1">ON</span></div>
            <div style="font-size:11.5px;color:var(--muted);">Auto: LDR &gt; 2000 ON / &le; 2000 OFF · Physical Button 1 (Pin 16)</div>
          </div>
          <button class="btn-relay" id="btnR1" onclick="pressRelayButton(1)">Button R1: ON</button>
        </div>

        <div class="relay-box" id="boxR2">
          <div>
            <div style="font-weight:700;font-size:14px;">Relay 2 (Pin 12) — <span id="lblR2">ON</span></div>
            <div style="font-size:11.5px;color:var(--muted);">Auto: Temp &gt; 25°C ON / &le; 25°C OFF · Physical Button 2 (Pin 17)</div>
          </div>
          <button class="btn-relay" id="btnR2" onclick="pressRelayButton(2)">Button R2: ON</button>
        </div>

        <!-- LIVE STATISTICAL ANALYSIS -->
        <div class="section-title" style="margin-top:14px;margin-bottom:8px;">
          <span>📊 Live Recorded Analysis</span>
        </div>
        <div class="analysis-grid">
          <div class="stat-mini"><div class="lbl">Temp Min / Max</div><div class="val" id="anTempMinMax">-- / --</div></div>
          <div class="stat-mini"><div class="lbl">Temp Average</div><div class="val" id="anTempAvg">-- °C</div></div>
          <div class="stat-mini"><div class="lbl">LDR Average</div><div class="val" id="anLdrAvg">--</div></div>
          <div class="stat-mini"><div class="lbl">R1 / R2 ON Duty</div><div class="val" id="anDuty">--% / --%</div></div>
        </div>

        <!-- OFFLINE SIMULATOR SLIDERS -->
        <div id="simSliders" style="margin-top:14px;padding-top:12px;border-top:1px solid var(--border);">
          <div style="font-size:12px;font-weight:700;color:#93c5fd;margin-bottom:8px;">🧪 Simulator Sliders (When ESP32 IP is offline)</div>
          <label style="display:flex;justify-content:space-between;font-size:12px;"><span>Temperature</span><span id="simTLbl">26.2 °C</span></label>
          <input type="range" id="rngT" min="15" max="40" step="0.1" value="26.2" style="width:100%;margin-bottom:6px;" oninput="onSimChange()" />
          <label style="display:flex;justify-content:space-between;font-size:12px;"><span>LDR Raw (0–4095)</span><span id="simLLbl">2450</span></label>
          <input type="range" id="rngL" min="0" max="4095" step="25" value="2450" style="width:100%;" oninput="onSimChange()" />
        </div>
      </div>

      <div class="card">
        <div class="section-title">
          <span>📟 SSD1306 128×64 OLED Live Mirror</span>
          <span class="pin-tag">SDA:21 · SCL:22</span>
        </div>

        <div class="oled-pcb">
          <div class="oled-pcb-top">
            <span>U8G2_SSD1306_128X64 (I2C)</span>
            <span id="oledIpTop">ESP32 Monitor</span>
          </div>
          <div class="oled-bezel">
            <canvas id="oledCanvas" width="384" height="192"></canvas>
          </div>
        </div>

        <div class="tg-box">
          <div style="font-weight:700;color:#38bdf8;margin-bottom:4px;">🤖 Telegram Bot Connected (Works on Any Wi-Fi Worldwide)</div>
          <p style="color:var(--muted);">
            Your ESP32 polls Telegram directly over HTTPS and uses <strong>WiFiManager</strong> (<code>ESP32-Monitor</code> setup portal) so anyone with access to the bot can view live graphs &amp; control relays from anywhere:
          </p>
          <div class="tg-cmds">
            <span class="tg-cmd">/live</span>
            <span class="tg-cmd">/view</span>
            <span class="tg-cmd">/Relay 1</span>
            <span class="tg-cmd">/Relay 2</span>
            <span class="tg-cmd">/download</span>
          </div>
        </div>
      </div>
    </div>

    <!-- LIVE CHART -->
    <div class="card" style="margin-bottom:16px;">
      <div class="section-title">
        <span>📈 Real-Time Sensor &amp; Relay Trend</span>
        <div style="font-size:12px;color:var(--muted);">
          <span style="color:#f43f5e;">■ Temp (°C)</span> &nbsp;
          <span style="color:#38bdf8;">■ Humidity (%)</span> &nbsp;
          <span style="color:#facc15;">■ LDR (%)</span>
        </div>
      </div>
      <div class="chart-wrap"><canvas id="telemetryChart"></canvas></div>
    </div>

    <!-- LIVE DATA LOG TABLE -->
    <div class="card">
      <div class="section-title">
        <span>🗄️ Live Recorded Data History</span>
        <button class="btn btn-outline" onclick="clearLogs()">Clear History</button>
      </div>
      <div class="tbl-wrap">
        <table>
          <thead>
            <tr>
              <th>#</th><th>Time</th><th>Temp (°C)</th><th>Humidity (%)</th><th>LDR (0-4095)</th><th>Relay 1 (13)</th><th>Relay 2 (12)</th>
            </tr>
          </thead>
          <tbody id="logBody"></tbody>
        </table>
      </div>
    </div>
  </main>

  <script>
    const STORAGE_KEY = 'esp32_live_logs_v3';
    const state = {
      mode: 'sim',
      espIp: '',
      temp: 26.2,
      hum: 64,
      ldr: 2450,
      dhtValid: true,
      r1: true,
      r2: true,
      lastLdrHigh: true,
      lastTempHigh: true,
      timer: null
    };

    let logs = [];
    try { logs = JSON.parse(localStorage.getItem(STORAGE_KEY) || '[]'); } catch (_) {}

    function pad2(n) { return String(n).padStart(2, '0'); }
    function nowStr() {
      const d = new Date();
      return `${d.getFullYear()}-${pad2(d.getMonth()+1)}-${pad2(d.getDate())} ${pad2(d.getHours())}:${pad2(d.getMinutes())}:${pad2(d.getSeconds())}`;
    }

    function recordPoint() {
      logs.unshift({
        epoch: Math.floor(Date.now() / 1000),
        time: nowStr(),
        temp: Number(state.temp.toFixed(1)),
        hum: Math.round(state.hum),
        ldr: state.ldr,
        r1: state.r1,
        r2: state.r2
      });
      if (logs.length > 2000) logs.length = 2000;
      try { localStorage.setItem(STORAGE_KEY, JSON.stringify(logs.slice(0, 500))); } catch (_) {}
      renderAnalysisAndTable();
      drawChart();
    }

    function renderAnalysisAndTable() {
      document.getElementById('kpiCount').textContent = logs.length;
      if (logs.length === 0) return;
      document.getElementById('kpiLastTime').textContent = logs[0].time.split(' ')[1];

      let minT = Infinity, maxT = -Infinity, sumT = 0, sumL = 0, r1Cnt = 0, r2Cnt = 0;
      logs.forEach(r => {
        if (r.temp < minT) minT = r.temp;
        if (r.temp > maxT) maxT = r.temp;
        sumT += r.temp;
        sumL += r.ldr;
        if (r.r1) r1Cnt++;
        if (r.r2) r2Cnt++;
      });

      document.getElementById('anTempMinMax').textContent = `${minT.toFixed(1)} / ${maxT.toFixed(1)}°C`;
      document.getElementById('anTempAvg').textContent    = `${(sumT / logs.length).toFixed(1)} °C`;
      document.getElementById('anLdrAvg').textContent     = Math.round(sumL / logs.length);
      document.getElementById('anDuty').textContent       = `${Math.round((r1Cnt / logs.length) * 100)}% / ${Math.round((r2Cnt / logs.length) * 100)}%`;

      document.getElementById('logBody').innerHTML = logs.slice(0, 50).map((r, idx) => `
        <tr>
          <td>${logs.length - idx}</td>
          <td>${r.time}</td>
          <td>${r.temp.toFixed(1)}</td>
          <td>${r.hum}%</td>
          <td>${r.ldr}</td>
          <td style="color:${r.r1 ? '#fde047' : '#64748b'};font-weight:700;">${r.r1 ? 'ON' : 'OFF'}</td>
          <td style="color:${r.r2 ? '#38bdf8' : '#64748b'};font-weight:700;">${r.r2 ? 'ON' : 'OFF'}</td>
        </tr>
      `).join('');
    }

    // Pixel-accurate OLED mirror matching drawOled() in ESP32_SmartEnv_Cloud.ino
    const oCanvas = document.getElementById('oledCanvas');
    const oCtx = oCanvas.getContext('2d');
    function drawOledMirror() {
      oCtx.fillStyle = '#030712';
      oCtx.fillRect(0, 0, 384, 192);
      oCtx.fillStyle = '#67e8f9';
      oCtx.strokeStyle = '#67e8f9';
      oCtx.textBaseline = 'top';

      oCtx.font = 'bold 22px Consolas, monospace';
      oCtx.fillText('ESP32 Monitor', 6, 4);

      if (state.espIp) {
        oCtx.font = 'bold 15px Consolas, monospace';
        const w = oCtx.measureText(state.espIp).width;
        oCtx.fillText(state.espIp, 378 - w, 8);
      }
      oCtx.fillRect(0, 33, 384, 3);

      oCtx.font = 'bold 22px Consolas, monospace';
      oCtx.fillText(state.dhtValid ? `T:${state.temp.toFixed(1)}C  H:${Math.round(state.hum)}%` : 'DHT22: Error', 6, 46);
      oCtx.fillText(`LDR: ${state.ldr} (${state.ldr > 2000 ? 'HIGH' : 'LOW'})`, 6, 86);
      oCtx.fillText(`R1:${state.r1 ? 'ON ' : 'OFF'}`, 6, 138);
      oCtx.fillText(`R2:${state.r2 ? 'ON ' : 'OFF'}`, 204, 138);
    }

    function renderUI() {
      document.getElementById('kpiTemp').textContent = state.temp.toFixed(1);
      document.getElementById('barTemp').style.width = `${Math.min(100, Math.max(0, (state.temp / 45) * 100))}%`;
      document.getElementById('kpiTempState').textContent = state.temp > 25 ? 'ABOVE 25°C' : 'BELOW 25°C';
      document.getElementById('kpiDhtOk').textContent = state.dhtValid ? 'Sensor: OK' : 'DHT22: Error';

      document.getElementById('kpiHum').textContent = Math.round(state.hum);
      document.getElementById('barHum').style.width = `${Math.min(100, Math.max(0, state.hum))}%`;

      document.getElementById('kpiLdr').textContent = state.ldr;
      document.getElementById('barLdr').style.width = `${Math.round((state.ldr / 4095) * 100)}%`;
      document.getElementById('kpiLdrState').textContent = state.ldr > 2000 ? 'HIGH' : 'LOW';

      document.getElementById('lblR1').textContent = state.r1 ? 'ON' : 'OFF';
      document.getElementById('lblR2').textContent = state.r2 ? 'ON' : 'OFF';
      document.getElementById('boxR1').classList.toggle('on-r1', state.r1);
      document.getElementById('boxR2').classList.toggle('on-r2', state.r2);

      const b1 = document.getElementById('btnR1');
      b1.textContent = `Button R1: ${state.r1 ? 'ON' : 'OFF'}`;
      b1.classList.toggle('is-on-r1', state.r1);

      const b2 = document.getElementById('btnR2');
      b2.textContent = `Button R2: ${state.r2 ? 'ON' : 'OFF'}`;
      b2.classList.toggle('is-on-r2', state.r2);

      document.getElementById('kpiIpTag').textContent = state.mode === 'ip' && state.espIp ? state.espIp : 'Simulator';

      drawOledMirror();
    }

    // Live Chart
    const cCanvas = document.getElementById('telemetryChart');
    const cCtx = cCanvas.getContext('2d');
    function drawChart() {
      const rect = cCanvas.parentElement.getBoundingClientRect();
      if (!rect.width) return;
      cCanvas.width = rect.width; cCanvas.height = rect.height;
      const W = rect.width, H = rect.height, padL = 36, padR = 12, padT = 12, padB = 24;
      const pw = W - padL - padR, ph = H - padT - padB;
      cCtx.clearRect(0, 0, W, H);

      cCtx.strokeStyle = 'rgba(148,163,184,0.14)';
      cCtx.fillStyle = '#94a3b8'; cCtx.font = '11px Consolas, monospace';
      for (let v = 0; v <= 100; v += 25) {
        const y = padT + ph - (v / 100) * ph;
        cCtx.beginPath(); cCtx.moveTo(padL, y); cCtx.lineTo(W - padR, y); cCtx.stroke();
        cCtx.fillText(String(v), 6, y + 4);
      }

      const pts = logs.slice(0, 30).reverse();
      if (pts.length < 2) return;
      function line(fn, col) {
        cCtx.strokeStyle = col; cCtx.lineWidth = 2.2; cCtx.beginPath();
        pts.forEach((p, i) => {
          const x = padL + (i / (pts.length - 1)) * pw;
          const y = padT + ph - (Math.min(100, Math.max(0, fn(p))) / 100) * ph;
          if (i === 0) cCtx.moveTo(x, y); else cCtx.lineTo(x, y);
        });
        cCtx.stroke();
      }
      line(p => p.hum, '#38bdf8');
      line(p => (p.ldr * 100) / 4095, '#facc15');
      line(p => p.temp, '#f43f5e');
    }
    window.addEventListener('resize', drawChart);

    // Controls & Modes
    function setMode(m) {
      state.mode = m;
      if (state.timer) clearInterval(state.timer);
      document.getElementById('btnIpMode').classList.toggle('active', m === 'ip');
      document.getElementById('btnSimMode').classList.toggle('active', m === 'sim');
      document.getElementById('simSliders').style.display = (m === 'sim') ? 'block' : 'none';

      if (m === 'ip') {
        if (!state.espIp) {
          setPill('Enter ESP32 IP above', 'warn');
        } else {
          pollEsp();
          state.timer = setInterval(pollEsp, 1500);
        }
      } else {
        setPill('Simulator Active', 'ok');
        state.timer = setInterval(() => recordPoint(), 3000);
      }
      renderUI();
    }

    function setPill(txt, cls) {
      const p = document.getElementById('connPill');
      p.className = 'pill ' + (cls === 'ok' ? '' : cls);
      document.getElementById('connText').textContent = txt;
    }

    function connectIp() {
      const raw = document.getElementById('inpEspIp').value.trim().replace(/^https?:\/\//i, '').replace(/\/+$/, '');
      if (!raw) return;
      state.espIp = raw;
      localStorage.setItem('esp32_ip_v3', raw);
      setMode('ip');
    }

    function getApiBase() {
      // When served directly from the ESP32 at http://<ESP_IP>/, use relative paths!
      if (window.location.protocol === 'http:' && window.location.hostname && window.location.hostname !== 'localhost' && window.location.hostname !== '127.0.0.1') {
        return '';
      }
      return state.espIp ? `http://${state.espIp}` : '';
    }

    async function pollEsp() {
      if (state.mode !== 'ip') return;
      const base = getApiBase();
      if (!base && window.location.protocol === 'file:') return;
      try {
        const res = await fetch(`${base}/api/status`, { cache: 'no-store' });
        if (!res.ok) throw new Error();
        const d = await res.json();
        if (d.ip) state.espIp = d.ip;
        state.temp = Number(d.temp);
        state.hum  = Number(d.hum);
        state.dhtValid = Boolean(d.dhtValid);
        state.ldr  = Number(d.ldr);
        state.r1   = Boolean(d.r1);
        state.r2   = Boolean(d.r2);
        setPill(`Live ESP32 (${state.espIp || window.location.hostname})`, 'ok');
        renderUI();
        recordPoint();
      } catch (_) {
        setPill(`Cannot reach ESP32`, 'err');
      }
    }

    async function pressRelayButton(num) {
      if (state.mode === 'ip') {
        const base = getApiBase();
        await fetch(`${base}/api/control?r${num}=toggle`).catch(() => {});
        pollEsp();
      } else {
        if (num === 1) state.r1 = !state.r1;
        else state.r2 = !state.r2;
        renderUI();
        recordPoint();
      }
    }

    function onSimChange() {
      state.temp = parseFloat(document.getElementById('rngT').value);
      state.ldr  = parseInt(document.getElementById('rngL').value, 10);
      document.getElementById('simTLbl').textContent = `${state.temp.toFixed(1)} °C`;
      document.getElementById('simLLbl').textContent = state.ldr;

      // Same crossing logic as ESP32
      const ldrHigh = state.ldr > 2000;
      if (ldrHigh !== state.lastLdrHigh) { state.lastLdrHigh = ldrHigh; state.r1 = ldrHigh; }
      const tempHigh = state.temp > 25.0;
      if (tempHigh !== state.lastTempHigh) { state.lastTempHigh = tempHigh; state.r2 = tempHigh; }
      renderUI();
    }

    function downloadRange(rangeKey) {
      if (state.mode === 'ip') {
        const base = getApiBase();
        window.open(`${base}/api/download?range=${rangeKey}`, '_blank');
        return;
      }
      // Download filtered browser-recorded CSV in Sheets format
      const secMap = { '1h': 3600, '1d': 86400, '1w': 604800, '1m': 2592000 };
      const cutoff = Math.floor(Date.now() / 1000) - (secMap[rangeKey] || 3600);
      const filtered = logs.filter(r => !r.epoch || r.epoch >= cutoff);
      let csv = 'DateTime,Temperature_C,Humidity_Pct,LDR,Relay1,Relay2\n';
      [...filtered].reverse().forEach(r => {
        csv += `"${r.time}",${r.temp},${r.hum},${r.ldr},${r.r1 ? 'ON' : 'OFF'},${r.r2 ? 'ON' : 'OFF'}\n`;
      });
      const a = document.createElement('a');
      a.href = URL.createObjectURL(new Blob([csv], { type: 'text/csv' }));
      a.download = `esp32_data_${rangeKey}.csv`;
      a.click();
    }

    function clearLogs() {
      logs = [];
      localStorage.removeItem(STORAGE_KEY);
      renderAnalysisAndTable();
      drawChart();
    }

    // Boot: auto-connect immediately if served from ESP32!
    const hostedOnEsp = (window.location.protocol === 'http:' && window.location.hostname && window.location.hostname !== 'localhost' && window.location.hostname !== '127.0.0.1');
    state.espIp = hostedOnEsp ? window.location.hostname : (localStorage.getItem('esp32_ip_v3') || '');
    document.getElementById('inpEspIp').value = state.espIp;
    if (logs.length === 0) recordPoint();
    else { renderAnalysisAndTable(); drawChart(); }
    setMode(state.espIp ? 'ip' : 'sim');
  </script>
</body>
</html>

)rawliteral";

#endif
