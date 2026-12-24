#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">

<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESP32 Smart Environment Dashboard — Live IP &amp; GitHub Cloud</title>
  <style>
    :root {
      --bg: #0b1120;
      --bg-elev: #1e293b;
      --bg-card: #131c31;
      --border: #283655;
      --text: #f1f5f9;
      --muted: #94a3b8;
      --primary: #3b82f6;
      --primary-hover: #2563eb;
      --green: #10b981;
      --amber: #f59e0b;
      --rose: #f43f5e;
      --cyan: #06b6d4;
      --radius: 14px;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
    }

    body {
      font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
      background: radial-gradient(circle at 85% 0%, #172554 0%, var(--bg) 52%);
      color: var(--text);
      min-height: 100vh;
      line-height: 1.45;
    }

    /* Header */
    header {
      background: rgba(11, 17, 32, 0.9);
      backdrop-filter: blur(12px);
      border-bottom: 1px solid var(--border);
      position: sticky;
      top: 0;
      z-index: 40;
    }

    .header-inner {
      max-width: 1380px;
      margin: 0 auto;
      padding: 13px 20px;
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 12px;
    }

    .brand-badge {
      width: 40px;
      height: 40px;
      border-radius: 10px;
      background: linear-gradient(135deg, #2563eb, #06b6d4);
      display: grid;
      place-items: center;
      font-weight: 800;
      font-size: 13.5px;
      box-shadow: 0 6px 18px rgba(37, 99, 235, 0.35);
    }

    .brand h1 {
      font-size: 17.5px;
      font-weight: 700;
    }

    .brand p {
      font-size: 12px;
      color: var(--muted);
    }

    .header-right {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 10px;
    }

    .status-pill {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      padding: 6px 13px;
      border-radius: 999px;
      font-size: 12px;
      font-weight: 600;
      background: rgba(16, 185, 129, 0.14);
      border: 1px solid rgba(16, 185, 129, 0.4);
      color: #34d399;
    }

    .status-pill.warn {
      background: rgba(245, 158, 11, 0.15);
      border-color: rgba(245, 158, 11, 0.45);
      color: #fbbf24;
    }

    .status-pill.err {
      background: rgba(244, 63, 94, 0.15);
      border-color: rgba(244, 63, 94, 0.45);
      color: #fda4af;
    }

    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: currentColor;
      box-shadow: 0 0 8px currentColor;
      animation: pulse 2s infinite;
    }

    @keyframes pulse {

      0%,
      100% {
        opacity: 1;
      }

      50% {
        opacity: 0.4;
      }
    }

    .mode-seg {
      display: inline-flex;
      background: var(--bg-elev);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 3px;
    }

    .mode-seg button {
      background: transparent;
      border: none;
      color: var(--muted);
      font-size: 12px;
      font-weight: 600;
      padding: 6px 11px;
      border-radius: 7px;
      cursor: pointer;
      transition: 0.18s;
    }

    .mode-seg button.active {
      background: var(--primary);
      color: #fff;
    }

    /* Tabs */
    .nav-tabs {
      max-width: 1380px;
      margin: 0 auto;
      padding: 12px 20px 0;
      display: flex;
      gap: 8px;
      overflow-x: auto;
    }

    .tab-btn {
      background: rgba(30, 41, 59, 0.65);
      border: 1px solid var(--border);
      color: var(--muted);
      padding: 8px 15px;
      border-radius: 10px;
      font-size: 13px;
      font-weight: 600;
      cursor: pointer;
      display: inline-flex;
      align-items: center;
      gap: 7px;
      white-space: nowrap;
      transition: 0.18s;
    }

    .tab-btn:hover {
      color: var(--text);
      border-color: #475569;
    }

    .tab-btn.active {
      background: rgba(59, 130, 246, 0.18);
      border-color: var(--primary);
      color: #93c5fd;
    }

    .badge {
      background: #1d4ed8;
      color: #fff;
      font-size: 11px;
      padding: 1px 7px;
      border-radius: 999px;
    }

    main {
      max-width: 1380px;
      margin: 0 auto;
      padding: 16px 20px 48px;
    }

    .tab-panel {
      display: none;
    }

    .tab-panel.active {
      display: block;
    }

    /* Connection Hub Banner */
    .conn-hub {
      background: rgba(19, 28, 49, 0.92);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 14px 16px;
      margin-bottom: 16px;
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 14px;
    }

    @media (max-width: 920px) {
      .conn-hub {
        grid-template-columns: 1fr;
      }
    }

    .conn-box {
      background: rgba(11, 17, 32, 0.65);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 11px 13px;
    }

    .conn-box-head {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 12px;
      font-weight: 700;
      margin-bottom: 7px;
      color: #cbd5e1;
    }

    .input-row {
      display: flex;
      gap: 7px;
      flex-wrap: wrap;
    }

    .input-row input {
      flex: 1;
      min-width: 170px;
      background: #0b1120;
      border: 1px solid var(--border);
      color: var(--text);
      padding: 7px 11px;
      border-radius: 8px;
      font-size: 12.5px;
      font-family: Consolas, monospace;
    }

    .input-row input:focus {
      outline: none;
      border-color: var(--primary);
    }

    .helper-note {
      font-size: 11.5px;
      color: var(--muted);
      margin-top: 6px;
    }

    .mixed-warn {
      display: none;
      margin-top: 8px;
      padding: 8px 11px;
      border-radius: 8px;
      background: rgba(245, 158, 11, 0.14);
      border: 1px solid rgba(245, 158, 11, 0.45);
      color: #fde68a;
      font-size: 11.5px;
    }

    /* Buttons */
    .btn {
      background: var(--primary);
      color: #fff;
      border: none;
      padding: 7px 13px;
      border-radius: 8px;
      font-size: 12px;
      font-weight: 600;
      cursor: pointer;
      transition: 0.15s;
      white-space: nowrap;
    }

    .btn:hover {
      background: var(--primary-hover);
    }

    .btn-green {
      background: #059669;
    }

    .btn-green:hover {
      background: #047857;
    }

    .btn-amber {
      background: #d97706;
    }

    .btn-amber:hover {
      background: #b45309;
    }

    .btn-rose {
      background: #e11d48;
    }

    .btn-rose:hover {
      background: #be123c;
    }

    .btn-outline {
      background: var(--bg-elev);
      border: 1px solid var(--border);
      color: var(--text);
    }

    .btn-outline:hover {
      background: #334155;
    }

    /* Cards & Grids */
    .card {
      background: var(--bg-card);
      border: 1px solid var(--border);
      border-radius: var(--radius);
      padding: 17px;
      box-shadow: 0 10px 26px rgba(2, 6, 23, 0.35);
    }

    .kpi-grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(240px, 1fr));
      gap: 15px;
      margin-bottom: 16px;
    }

    .kpi-head {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 12px;
      color: var(--muted);
      font-weight: 700;
      margin-bottom: 6px;
    }

    .pin-tag {
      font-family: Consolas, monospace;
      font-size: 11px;
      padding: 2px 7px;
      border-radius: 6px;
      background: rgba(148, 163, 184, 0.13);
      color: #cbd5e1;
    }

    .kpi-val {
      font-size: 30px;
      font-weight: 800;
      letter-spacing: -0.5px;
      margin: 4px 0 9px;
      display: flex;
      align-items: baseline;
      gap: 8px;
    }

    .kpi-unit {
      font-size: 14.5px;
      color: var(--muted);
      font-weight: 600;
    }

    .meter {
      height: 7px;
      background: #0b1120;
      border-radius: 999px;
      overflow: hidden;
      margin-bottom: 8px;
    }

    .meter-fill {
      height: 100%;
      border-radius: 999px;
      transition: width 0.25s ease;
    }

    .kpi-foot {
      font-size: 11.5px;
      color: var(--muted);
      display: flex;
      justify-content: space-between;
      align-items: center;
    }

    .pill-tag {
      font-size: 11px;
      font-weight: 700;
      padding: 2px 8px;
      border-radius: 6px;
    }

    /* Main Control + Hardware Twin Grid */
    .mid-grid {
      display: grid;
      grid-template-columns: 1.05fr 1.2fr;
      gap: 16px;
      margin-bottom: 16px;
    }

    @media (max-width: 980px) {
      .mid-grid {
        grid-template-columns: 1fr;
      }
    }

    .section-title {
      font-size: 14px;
      font-weight: 700;
      margin-bottom: 13px;
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 8px;
      flex-wrap: wrap;
    }

    /* Relay Control Cards */
    .relay-ctrl-card {
      background: rgba(11, 17, 32, 0.65);
      border: 1px solid var(--border);
      border-radius: 11px;
      padding: 13px 14px;
      margin-bottom: 11px;
      transition: border-color 0.2s;
    }

    .relay-ctrl-card.active-r1 {
      border-color: #f59e0b;
    }

    .relay-ctrl-card.active-r2 {
      border-color: #38bdf8;
    }

    .relay-top {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 8px;
      margin-bottom: 9px;
      flex-wrap: wrap;
    }

    .relay-top h4 {
      font-size: 14px;
      font-weight: 700;
    }

    .relay-top p {
      font-size: 11.5px;
      color: var(--muted);
    }

    .relay-actions {
      display: flex;
      flex-wrap: wrap;
      gap: 7px;
    }

    .thresh-bar {
      display: grid;
      grid-template-columns: 1fr 1fr auto;
      gap: 9px;
      align-items: end;
      background: rgba(11, 17, 32, 0.5);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 11px 12px;
      margin-top: 10px;
    }

    @media (max-width: 560px) {
      .thresh-bar {
        grid-template-columns: 1fr;
      }
    }

    .thresh-bar label {
      display: block;
      font-size: 11px;
      color: var(--muted);
      margin-bottom: 4px;
      font-weight: 600;
    }

    .thresh-bar input {
      width: 100%;
      background: #0b1120;
      border: 1px solid var(--border);
      color: var(--text);
      padding: 6px 9px;
      border-radius: 7px;
      font-family: Consolas, monospace;
      font-size: 13px;
    }

    /* Simulator Panel */
    .sim-panel {
      margin-top: 14px;
      padding-top: 13px;
      border-top: 1px solid var(--border);
    }

    .sim-row {
      margin-bottom: 9px;
    }

    .sim-row label {
      display: flex;
      justify-content: space-between;
      font-size: 12px;
      color: #cbd5e1;
      margin-bottom: 3px;
      font-weight: 600;
    }

    .sim-row input[type="range"] {
      width: 100%;
      accent-color: var(--primary);
      cursor: pointer;
    }

    /* Realistic 0.96" SSD1306 128x64 I2C OLED Module (DisplayKit U8g2) */
    .oled-pcb {
      background: linear-gradient(145deg, #0c2d57 0%, #071c38 100%);
      border: 2.5px solid #1d4ed8;
      border-radius: 14px;
      padding: 12px 16px 15px;
      box-shadow: inset 0 1px 6px rgba(255, 255, 255, 0.08), 0 10px 24px rgba(0, 0, 0, 0.45);
      margin-bottom: 13px;
      position: relative;
    }

    .oled-pcb-top {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 11px;
      color: #93c5fd;
      font-family: Consolas, monospace;
      margin-bottom: 8px;
    }

    .oled-pins {
      display: inline-flex;
      gap: 8px;
      background: rgba(15, 23, 42, 0.75);
      border: 1px solid #334155;
      padding: 2px 9px;
      border-radius: 5px;
      color: #fde047;
      font-weight: 700;
    }

    .oled-bezel {
      background: #030712;
      border-radius: 8px;
      padding: 12px;
      border: 2px solid #1e293b;
      display: flex;
      justify-content: center;
      align-items: center;
      box-shadow: inset 0 0 18px rgba(0, 0, 0, 0.95);
    }

    canvas#oledCanvas {
      width: 100%;
      max-width: 448px;
      aspect-ratio: 2 / 1;
      image-rendering: pixelated;
      background: #020617;
      border-radius: 3px;
      box-shadow: 0 0 20px rgba(56, 189, 248, 0.16);
      cursor: pointer;
    }

    /* Tactile Push Buttons Pin 16 & Pin 17 */
    .hw-buttons {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 11px;
      margin-bottom: 13px;
    }

    .tactile-card {
      background: rgba(11, 17, 32, 0.68);
      border: 1px solid var(--border);
      border-radius: 11px;
      padding: 10px 12px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
    }

    .push-cap {
      width: 42px;
      height: 42px;
      border-radius: 50%;
      background: radial-gradient(circle at 35% 35%, #ef4444, #991b1b);
      border: 3px solid #334155;
      box-shadow: 0 4px 0 #1e293b, 0 6px 12px rgba(0, 0, 0, 0.45);
      cursor: pointer;
      flex-shrink: 0;
      transition: transform 0.08s, box-shadow 0.08s;
    }

    .push-cap.blue {
      background: radial-gradient(circle at 35% 35%, #3b82f6, #1e3a8a);
    }

    .push-cap:active {
      transform: translateY(3px);
      box-shadow: 0 1px 0 #1e293b;
    }

    /* Relay Load Visuals */
    .hw-loads {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }

    @media (max-width: 560px) {

      .hw-loads,
      .hw-buttons {
        grid-template-columns: 1fr;
      }
    }

    .load-card {
      background: rgba(11, 17, 32, 0.68);
      border: 1px solid var(--border);
      border-radius: 11px;
      padding: 12px;
      display: flex;
      align-items: center;
      gap: 12px;
      transition: 0.25s;
    }

    .load-card.lamp-active {
      border-color: #f59e0b;
      box-shadow: 0 0 20px rgba(245, 158, 11, 0.22);
    }

    .load-card.fan-active {
      border-color: #38bdf8;
      box-shadow: 0 0 20px rgba(56, 189, 248, 0.22);
    }

    .load-visual {
      width: 52px;
      height: 52px;
      border-radius: 50%;
      background: #0b1120;
      border: 2px solid #334155;
      display: grid;
      place-items: center;
      flex-shrink: 0;
      transition: 0.25s;
    }

    .lamp-active .load-visual {
      background: radial-gradient(circle, #fef08a 10%, #f59e0b 75%);
      border-color: #fde047;
      box-shadow: 0 0 22px rgba(250, 204, 21, 0.75);
    }

    .fan-active .load-visual {
      border-color: #38bdf8;
      background: rgba(14, 165, 233, 0.16);
    }

    .fan-spin {
      animation: spin 0.65s linear infinite;
    }

    @keyframes spin {
      from {
        transform: rotate(0deg);
      }

      to {
        transform: rotate(360deg);
      }
    }

    .relay-led {
      display: inline-block;
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #475569;
      margin-right: 5px;
    }

    .relay-led.on {
      background: #ef4444;
      box-shadow: 0 0 7px #ef4444;
    }

    /* Chart */
    .chart-wrap {
      width: 100%;
      height: 225px;
      position: relative;
    }

    canvas#telemetryChart {
      width: 100%;
      height: 100%;
      display: block;
    }

    .chart-legend {
      display: flex;
      flex-wrap: wrap;
      gap: 14px;
      font-size: 12px;
      color: var(--muted);
    }

    .leg-dot {
      display: inline-block;
      width: 10px;
      height: 10px;
      border-radius: 3px;
      margin-right: 5px;
    }

    /* Collected Data Table */
    .data-table-wrap {
      overflow-x: auto;
      max-height: 430px;
      overflow-y: auto;
      border: 1px solid var(--border);
      border-radius: 10px;
      background: #0b1120;
    }

    table.log-tbl {
      width: 100%;
      border-collapse: collapse;
      font-size: 12px;
      white-space: nowrap;
    }

    table.log-tbl th {
      background: #1e293b;
      color: #cbd5e1;
      font-weight: 700;
      text-align: left;
      padding: 9px 12px;
      border-bottom: 1px solid var(--border);
      position: sticky;
      top: 0;
      z-index: 2;
    }

    table.log-tbl td {
      padding: 7px 12px;
      border-bottom: 1px solid rgba(40, 54, 85, 0.55);
      font-family: Consolas, monospace;
      color: #e2e8f0;
    }

    table.log-tbl tr:hover td {
      background: rgba(59, 130, 246, 0.08);
    }

    .schem-img-box {
      background: #f8fafc;
      border-radius: 12px;
      padding: 12px;
      border: 1px solid var(--border);
      text-align: center;
    }

    .schem-img-box img {
      max-width: 100%;
      height: auto;
      border-radius: 8px;
    }
  </style>
</head>

<body>

  <!-- HEADER -->
  <header>
    <div class="header-inner">
      <div class="brand">
        <div class="brand-badge">ESP</div>
        <div>
          <h1>ESP32 Home Automation — Blynk, ThingSpeak &amp; IP Dashboard</h1>
          <p>LDR (Pin 36) · DHT22 (Pin 32) · OLED (Pin 21/22) · Buttons (Pin 16/17) · Relays (Pin 13/12)</p>
        </div>
      </div>

      <div class="header-right">
        <div class="status-pill" id="connPill">
          <span class="dot"></span>
          <span id="connText">Connecting...</span>
        </div>
        <div class="mode-seg">
          <button id="btnModeIp" onclick="setMode('ip')">🔌 ESP32 IP</button>
          <button id="btnModeCloud" onclick="setMode('blynk')">☁️ Blynk Cloud</button>
          <button id="btnModeSim" class="active" onclick="setMode('sim')">⚡ Simulator</button>
        </div>
      </div>
    </div>
  </header>

  <!-- TABS -->
  <nav class="nav-tabs">
    <button class="tab-btn active" onclick="openTab('dashboard', this)">🎛️ Live Control &amp; Hardware
      Dashboard</button>
    <button class="tab-btn" onclick="openTab('logs', this)">🗄️ Collected Data Log <span class="badge"
        id="logCountBadge">0</span></button>
    <button class="tab-btn" onclick="openTab('schematic', this)">🔌 Circuit Schematic &amp; Pinout</button>
  </nav>

  <main>

    <!-- CONNECTION HUB (DIRECT ESP32 IP + BLYNK CLOUD & THINGSPEAK) -->
    <div class="conn-hub">
      <div class="conn-box">
        <div class="conn-box-head">
          <span>🔌 Direct ESP32 IP / Hotspot Connection (1s Live)</span>
          <span id="espIpMeta" style="font-family:Consolas,monospace;color:#38bdf8;">esp32.local / 192.168.4.1</span>
        </div>
        <div class="input-row">
          <input type="text" id="inpEspIp" placeholder="e.g. 192.168.4.1 or esp32.local (shown at bottom of OLED)" />
          <button class="btn" onclick="connectEspIp()">Connect IP</button>
          <button class="btn btn-outline" onclick="openDirectEspNode()" title="Open ESP32 IP directly">Open IP ↗</button>
        </div>
        <div class="helper-note">
          Auto-connects to UTS Wi-Fi (<code>http://esp32.local</code>) or Offline Hotspot <code>ESP32_Monitor</code> (<code>http://192.168.4.1</code>).
        </div>
        <div class="mixed-warn" id="httpsMixedWarn">
          <strong>HTTPS GitHub Pages Tip:</strong> On <code>https://*.github.io</code>, switch to <strong>☁️ Blynk Cloud</strong> on the right for 100% HTTPS worldwide live data &amp; relay control (or allow <em>Insecure content</em> in browser Site Settings for local LAN IP).
        </div>
      </div>

      <div class="conn-box">
        <div class="conn-box-head">
          <span>☁️ Blynk IoT Cloud Control (<code>TMPL68qnfeq_C</code>) + ThingSpeak</span>
          <span style="color:#34d399;">TS Key: <code>O3VELJLRQN36OVX2</code></span>
        </div>
        <div class="input-row">
          <input type="text" id="inpBlynkToken" value="GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD" placeholder="Blynk Auth Token" />
          <button class="btn btn-green" onclick="connectBlynkCloud()">Connect Blynk</button>
          <button class="btn btn-outline" onclick="copyPublicShareLink()" title="Copy shareable link">🔗 Share</button>
        </div>
        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:8px;">
          <button class="btn btn-amber" id="btnBlynkV0" onclick="triggerBlynkSwitch(1)" style="flex:1;justify-content:center;">
            ⚡ Blynk Switch 1 (V0 · R1): OFF
          </button>
          <button class="btn" id="btnBlynkV1" onclick="triggerBlynkSwitch(2)" style="flex:1;justify-content:center;">
            ⚡ Blynk Switch 2 (V1 · R2): OFF
          </button>
        </div>
        <div class="helper-note" style="margin-top:7px;">
          Datastreams: <code>V0</code>=Switch 1 (R1), <code>V1</code>=Switch 2 (R2), <code>V2</code>=Temp (°C), <code>V3</code>=Humidity (%), <code>V4</code>=Ambient Light (0–4095).
        </div>
      </div>
    </div>

    <!-- ================================================================
         TAB 1: LIVE DASHBOARD, RELAY CONTROL & COLLECTED DATA PREVIEW
         ================================================================ -->
    <section id="tab-dashboard" class="tab-panel active">

      <!-- 4 KPI TELEMETRY CARDS -->
      <div class="kpi-grid">
        <div class="card">
          <div class="kpi-head">
            <span>LDR LIGHT SENSOR</span>
            <span class="pin-tag">Pin 36 · Blynk V4 / TS F3</span>
          </div>
          <div class="kpi-val">
            <span id="kpiLight">54</span><span class="kpi-unit">%</span>
            <span id="kpiLightBadge" class="pill-tag" style="background:rgba(16,185,129,0.2);color:#34d399;">HIGH</span>
          </div>
          <div class="meter">
            <div id="barLight" class="meter-fill" style="width:54%;background:linear-gradient(90deg,#6366f1,#facc15);">
            </div>
          </div>
          <div class="kpi-foot">
            <span id="kpiLdrRaw">Raw ADC: 2200 / 4095</span>
            <span id="kpiLightRule">Above 2000 &rarr; R1 ON</span>
          </div>
        </div>

        <div class="card">
          <div class="kpi-head">
            <span>DHT22 TEMPERATURE</span>
            <span class="pin-tag">Pin 32 · Blynk V2 / TS F1</span>
          </div>
          <div class="kpi-val">
            <span id="kpiTemp">25.4</span><span class="kpi-unit">°C</span>
            <span id="kpiTempBadge" class="pill-tag" style="background:rgba(244,63,94,0.2);color:#fda4af;">&gt;
              25.0°C</span>
          </div>
          <div class="meter">
            <div id="barTemp" class="meter-fill" style="width:62%;background:linear-gradient(90deg,#3b82f6,#f43f5e);">
            </div>
          </div>
          <div class="kpi-foot">
            <span id="kpiTempRule">Rule: &gt; 25.0°C &rarr; R2 ON</span>
            <span>Below &rarr; R2 OFF</span>
          </div>
        </div>

        <div class="card">
          <div class="kpi-head">
            <span>DHT22 HUMIDITY</span>
            <span class="pin-tag">Pin 32 · Blynk V3 / TS F2</span>
          </div>
          <div class="kpi-val">
            <span id="kpiHum">66.2</span><span class="kpi-unit">% RH</span>
          </div>
          <div class="meter">
            <div id="barHum" class="meter-fill" style="width:66%;background:linear-gradient(90deg,#06b6d4,#3b82f6);">
            </div>
          </div>
          <div class="kpi-foot">
            <span>1-Second Live Refresh</span>
            <span id="kpiDhtStatus">Sensor: OK</span>
          </div>
        </div>

        <div class="card">
          <div class="kpi-head">
            <span>CLOUD &amp; NODE STATUS</span>
            <span class="pin-tag" id="kpiIpBadge">IP: 192.168.4.1</span>
          </div>
          <div class="kpi-val" style="font-size:21px;margin:7px 0 11px;">
            <span id="kpiModeSummary" style="color:#34d399;">AUTO + MANUAL ACTIVE</span>
          </div>
          <div class="kpi-foot">
            <span id="kpiBtnCounts">Btn1(16): 0 · Btn2(17): 0</span>
            <span id="kpiCollectedTotal" style="color:#93c5fd;font-weight:700;">0 records</span>
          </div>
        </div>
      </div>

      <!-- MIDDLE GRID: DASHBOARD RELAY CONTROLS + HARDWARE DIGITAL TWIN -->
      <div class="mid-grid">

        <!-- LEFT: FULL DASHBOARD RELAY & THRESHOLD CONTROL -->
        <div class="card">
          <div class="section-title">
            <span>🎛️ Relay Control (Blynk Switch 1 V0 / Switch 2 V1 + Auto Sensors + Buttons)</span>
          </div>

          <!-- Relay 1 (Pin 13) -->
          <div class="relay-ctrl-card" id="ctrlCardR1">
            <div class="relay-top">
              <div>
                <h4>Relay 1 (R1 — Pin 13) · Blynk Switch 1 (V0) · TS Field 4</h4>
                <p id="r1RuleDesc">LDR &gt; 2000 (&gt; 49%) &rarr; R1 ON, below &rarr; R1 OFF (works with Button R1)</p>
              </div>
              <span class="pill-tag" id="r1ModeBadge"
                style="background:rgba(16,185,129,0.18);color:#34d399;">ON</span>
            </div>
            <div class="relay-actions">
              <button class="btn btn-amber" onclick="sendControl({ r1: 'toggle' })">⚡ Button R1 (V0)</button>
              <button class="btn btn-outline" onclick="sendControl({ r1: 1 })">R1 ON</button>
              <button class="btn btn-outline" onclick="sendControl({ r1: 0 })">R1 OFF</button>
            </div>
          </div>

          <!-- Relay 2 (Pin 12) -->
          <div class="relay-ctrl-card" id="ctrlCardR2">
            <div class="relay-top">
              <div>
                <h4>Relay 2 (R2 — Pin 12) · Blynk Switch 2 (V1) · TS Field 5</h4>
                <p id="r2RuleDesc">Temp &gt; 25.0°C &rarr; R2 ON, below &rarr; R2 OFF (works with Button R2)</p>
              </div>
              <span class="pill-tag" id="r2ModeBadge"
                style="background:rgba(16,185,129,0.18);color:#34d399;">ON</span>
            </div>
            <div class="relay-actions">
              <button class="btn" onclick="sendControl({ r2: 'toggle' })">⚡ Button R2 (V1)</button>
              <button class="btn btn-outline" onclick="sendControl({ r2: 1 })">R2 ON</button>
              <button class="btn btn-outline" onclick="sendControl({ r2: 0 })">R2 OFF</button>
            </div>
          </div>

          <!-- Live Threshold Controls -->
          <div class="thresh-bar">
            <div>
              <label for="inpLightThresh">LDR R1 Threshold (% / 4095)</label>
              <input type="number" id="inpLightThresh" min="1" max="99" step="1" value="49" />
            </div>
            <div>
              <label for="inpTempThresh">Temp R2 Threshold (°C)</label>
              <input type="number" id="inpTempThresh" min="10" max="55" step="0.5" value="25.0" />
            </div>
            <button class="btn btn-outline" onclick="applyThresholds()">Apply Thresholds</button>
          </div>

          <!-- Simulator Sliders (Active in Simulator Mode) -->
          <div class="sim-panel" id="simSlidersBox">
            <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">
              <span style="font-size:12.5px;font-weight:700;color:#93c5fd;">🧪 Simulator Sensor Inputs (Test Rules
                Offline)</span>
            </div>
            <div class="sim-row">
              <label><span>LDR Light Level (Pin 36)</span><span id="lblSimLight">54 % (Raw 2211)</span></label>
              <input type="range" id="rngLight" min="0" max="100" step="1" value="54" oninput="onSimInput()" />
            </div>
            <div class="sim-row">
              <label><span>DHT22 Temperature (Pin 32)</span><span id="lblSimTemp">25.4 °C</span></label>
              <input type="range" id="rngTemp" min="16" max="38" step="0.1" value="25.4" oninput="onSimInput()" />
            </div>
            <div class="sim-row">
              <label><span>DHT22 Humidity (Pin 32)</span><span id="lblSimHum">66.2 %</span></label>
              <input type="range" id="rngHum" min="25" max="98" step="0.2" value="66.2" oninput="onSimInput()" />
            </div>
          </div>
        </div>

        <!-- RIGHT: SSD1306 128x64 U8G2 OLED + PHYSICAL BUTTONS 16/17 + RELAYS 13/12 -->
        <div class="card">
          <div class="section-title">
            <span>📟 SSD1306 128×64 I2C OLED Display (Exact ESP32 Code View)</span>
            <span class="pin-tag">SDA:21 · SCL:22</span>
          </div>

          <div class="oled-pcb">
            <div class="oled-pcb-top">
              <span>0.96" I2C OLED · SSD1306 (0x3C)</span>
              <span class="oled-pins">GND · VCC(3V3) · SCL(22) · SDA(21)</span>
            </div>
            <div class="oled-bezel">
              <canvas id="oledCanvas" width="512" height="256"
                title="True 128x64 OLED preview matching drawOled() in .ino"></canvas>
            </div>
          </div>

          <!-- Push Buttons Pin 16 & Pin 17 -->
          <div class="hw-buttons">
            <div class="tactile-card">
              <div>
                <div style="font-size:13px;font-weight:700;">Button R1 (<code>Pin 16</code>)</div>
                <div style="font-size:11.5px;color:var(--muted);">Press &rarr; Button R1 (ON/OFF)</div>
                <div style="font-size:11px;color:#93c5fd;margin-top:2px;" id="btn1PressLabel">Presses: 0</div>
              </div>
              <button class="push-cap" onclick="pressHardwareButton(1)"
                title="Trigger Button R1"></button>
            </div>

            <div class="tactile-card">
              <div>
                <div style="font-size:13px;font-weight:700;">Button R2 (<code>Pin 17</code>)</div>
                <div style="font-size:11.5px;color:var(--muted);">Press &rarr; Button R2 (ON/OFF)</div>
                <div style="font-size:11px;color:#93c5fd;margin-top:2px;" id="btn2PressLabel">Presses: 0</div>
              </div>
              <button class="push-cap blue" onclick="pressHardwareButton(2)"
                title="Trigger Button R2"></button>
            </div>
          </div>

          <!-- Dual Relays Pin 13 & Pin 12 -->
          <div class="hw-loads">
            <div class="load-card" id="cardR1">
              <div class="load-visual">
                <svg width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="#f8fafc" stroke-width="2"
                  stroke-linecap="round" stroke-linejoin="round">
                  <path d="M9 18h6" />
                  <path d="M10 22h4" />
                  <path
                    d="M15.09 14c.18-.98.65-1.74 1.41-2.5A4.65 4.65 0 0 0 18 8 6 6 0 0 0 6 8c0 1 .23 2.23 1.5 3.5A4.61 4.61 0 0 1 8.91 14" />
                </svg>
              </div>
              <div>
                <div style="font-size:13px;font-weight:700;">Relay 1 (R1) — Lamp</div>
                <div style="font-size:11.5px;color:var(--muted);margin:2px 0;">
                  <span class="relay-led" id="ledR1"></span>IN1: <code>Pin 13</code>
                </div>
                <div id="txtR1State" style="font-size:12px;font-weight:800;color:#fde047;">R1 ON</div>
              </div>
            </div>

            <div class="load-card" id="cardR2">
              <div class="load-visual">
                <svg id="svgFan" width="30" height="30" viewBox="0 0 24 24" fill="none" stroke="#38bdf8"
                  stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <path d="M12 12c0-3 2.5-5.5 5.5-5.5S23 9 23 12H12z" />
                  <path d="M12 12c3 0 5.5 2.5 5.5 5.5S15 23 12 23V12z" />
                  <path d="M12 12c0 3-2.5 5.5-5.5 5.5S1 15 1 12h11z" />
                  <path d="M12 12c-3 0-5.5-2.5-5.5-5.5S9 1 12 1v11z" />
                  <circle cx="12" cy="12" r="2" fill="#38bdf8" />
                </svg>
              </div>
              <div>
                <div style="font-size:13px;font-weight:700;">Relay 2 (R2) — Fan</div>
                <div style="font-size:11.5px;color:var(--muted);margin:2px 0;">
                  <span class="relay-led" id="ledR2"></span>IN2: <code>Pin 12</code>
                </div>
                <div id="txtR2State" style="font-size:12px;font-weight:800;color:#38bdf8;">R2 ON</div>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- LIVE TELEMETRY CHART -->
      <div class="card" style="margin-bottom:16px;">
        <div class="section-title">
          <span>📈 Collected Real-Time Sensor History Chart</span>
          <div class="chart-legend">
            <span><i class="leg-dot" style="background:#f43f5e;"></i>Temp (°C) [Rule &gt; 24°C]</span>
            <span><i class="leg-dot" style="background:#38bdf8;"></i>Humidity (%)</span>
            <span><i class="leg-dot" style="background:#facc15;"></i>Light (%) [Rule &lt; 40%]</span>
          </div>
        </div>
        <div class="chart-wrap">
          <canvas id="telemetryChart"></canvas>
        </div>
      </div>

      <!-- RECENT COLLECTED DATA PREVIEW -->
      <div class="card">
        <div class="section-title">
          <span>🗄️ Live Collected Data Stream (Latest 8 Records — Stored Inside Dashboard)</span>
          <div style="display:flex;gap:8px;flex-wrap:wrap;">
            <button class="btn btn-outline" onclick="exportCsv()">⬇ Export .CSV</button>
            <button class="btn btn-outline" onclick="openTab('logs', document.querySelectorAll('.tab-btn')[1])">View
              Full Dataset &rarr;</button>
          </div>
        </div>
        <div class="data-table-wrap" style="max-height:240px;">
          <table class="log-tbl">
            <thead>
              <tr>
                <th>#</th>
                <th>Timestamp</th>
                <th>Source / IP</th>
                <th>Temp (°C)</th>
                <th>Hum (%)</th>
                <th>Light (%)</th>
                <th>R1 (Pin 13)</th>
                <th>R2 (Pin 12)</th>
                <th>Event</th>
              </tr>
            </thead>
            <tbody id="recentLogsBody"></tbody>
          </table>
        </div>
      </div>
    </section>

    <!-- ================================================================
         TAB 2: FULL COLLECTED DATA LOG & EXPORT (PERSISTED IN DASHBOARD)
         ================================================================ -->
    <section id="tab-logs" class="tab-panel">
      <div class="card">
        <div class="section-title">
          <div>
            <h3 style="font-size:16px;">All Collected ESP32 Sensor &amp; Control Data (1-Second Stream)</h3>
            <p style="font-size:12px;color:var(--muted);font-weight:400;">
              Every 1-second sensor sample and relay/button action from your ESP32 IP or Blynk Cloud (<code>TMPL68qnfeq_C</code>) is collected here.
            </p>
          </div>
          <div style="display:flex;gap:8px;flex-wrap:wrap;align-items:center;">
            <button class="btn btn-green" onclick="captureManualRow()">+ Record Snapshot</button>
            <button class="btn btn-outline" onclick="exportCsv()">⬇ Download .CSV</button>
            <button class="btn btn-rose" onclick="clearCollectedData()">🗑 Clear</button>
          </div>
        </div>

        <div class="data-table-wrap">
          <table class="log-tbl">
            <thead>
              <tr>
                <th>Seq</th>
                <th>Date &amp; Time</th>
                <th>Node IP / Source</th>
                <th>Temperature (°C)</th>
                <th>Humidity (%)</th>
                <th>Light (%)</th>
                <th>LDR Raw</th>
                <th>R1 (Pin 13)</th>
                <th>R2 (Pin 12)</th>
                <th>Mode</th>
                <th>Trigger Event</th>
              </tr>
            </thead>
            <tbody id="fullLogsBody"></tbody>
          </table>
        </div>
      </div>
    </section>

    <!-- ================================================================
         TAB 3: CIRCUIT SCHEMATIC & PINOUT
         ================================================================ -->
    <section id="tab-schematic" class="tab-panel">
      <div class="card">
        <div class="section-title">
          <span>🔌 Pin-Accurate Hardware Wiring Diagram (LDR 36 · DHT22 32 · OLED 21/22 · Buttons 16/17 · Relays 13/12)</span>
          <div style="display:flex;gap:8px;">
            <a href="circuit_schematic.svg" target="_blank" class="btn btn-outline" style="text-decoration:none;">Open
              Vector SVG ↗</a>
            <a href="circuit_schematic.png" target="_blank" class="btn btn-outline" style="text-decoration:none;">Open
              High-Res PNG ↗</a>
          </div>
        </div>
        <div class="schem-img-box">
          <img src="circuit_schematic.svg" onerror="this.src='circuit_schematic.png'"
            alt="ESP32 Pin-Accurate Hardware Schematic" />
        </div>
      </div>
    </section>

  </main>

  <script>
    // ========================================================================
    // PUBLIC GITHUB PAGES DEFAULT CONFIGURATION
    // Pre-configured with your Blynk Auth Token, ThingSpeak Write API Key,
    // and default ESP32 IP so GitHub Pages visitors see live data automatically!
    // ========================================================================
    const PUBLIC_DEFAULT_CONFIG = {
      espIp: '192.168.4.1',
      blynkToken: 'GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD',
      blynkHost: 'sgp1.blynk.cloud',
      thingSpeakKey: 'O3VELJLRQN36OVX2'
    };

    const STORAGE_KEY_LOGS = 'esp32_home_auto_blynk_logs_1s_v4';
    const STORAGE_KEY_CFG = 'esp32_home_auto_conn_cfg_v4';

    const state = {
      mode: 'sim',      // 'ip' | 'blynk' | 'sim'
      espIp: '192.168.4.1',
      blynkToken: 'GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD',
      blynkHost: 'sgp1.blynk.cloud',
      blynkOnline: false,
      lastControlMs: 0,
      connected: false,
      lastEspSeq: 0,
      rssi: -52,
      tempC: 25.4,
      humPct: 66.2,
      dhtValid: true,
      lightPct: 54,
      ldrRaw: 2211,
      r1On: true,
      r2On: true,
      lastSimLdrHigh: true,
      lastSimTempHigh: true,
      tempThreshold: 25.0,
      lightThreshold: 49,
      btn1Count: 0,
      btn2Count: 0,
      oledScreen: 0,
      banner: '',
      bannerUntil: 0,
      pollTimer: null
    };

    let collectedLogs = [];
    let localSeqCounter = 0;

    // ========================================================================
    // TRUE 128x64 1-BIT PIXEL FRAMEBUFFER SSD1306 U8G2 OLED RENDERER
    // Executes the exact same pixel coordinates, XBM icons, bitmap font,
    // and pill switches as drawHomeScreen() / drawSettingsScreen() in .ino!
    // ========================================================================
    const ICON_TEMP_XBM = [
      0xE0, 0x01, 0x60, 0x07, 0x20, 0x3B, 0x60, 0x22, 0x20, 0x3A, 0xE0, 0x0A, 0xE0, 0x3A, 0xA0, 0x02,
      0xA0, 0x3A, 0xA0, 0x03, 0xB0, 0x0D, 0xF0, 0x05, 0xF0, 0x05, 0x20, 0x02, 0xC0, 0x01, 0x00, 0x00
    ];
    const ICON_LED_XBM = [
      0x00, 0x00, 0xC0, 0x03, 0x60, 0x06, 0xB0, 0x0F, 0xD0, 0x0F, 0xD0, 0x0F, 0xD0, 0x0F, 0xF0, 0x0F,
      0x00, 0x00, 0xF8, 0x1F, 0xF8, 0x1F, 0x00, 0x00, 0x60, 0x06, 0x60, 0x06, 0x60, 0x06, 0x00, 0x00
    ];

    // Standard GLCD 5x7 column-major bitmap font (bit 0 = top row, bit 6 = bottom row)
    const FONT_5X7 = {
      ' ': [0x00, 0x00, 0x00, 0x00, 0x00], '%': [0x23, 0x13, 0x08, 0x64, 0x62],
      '(': [0x00, 0x1C, 0x22, 0x41, 0x00], ')': [0x00, 0x41, 0x22, 0x1C, 0x00],
      '-': [0x08, 0x08, 0x08, 0x08, 0x08], '.': [0x00, 0x60, 0x60, 0x00, 0x00],
      '/': [0x20, 0x10, 0x08, 0x04, 0x02], '0': [0x3E, 0x51, 0x49, 0x45, 0x3E],
      '1': [0x00, 0x42, 0x7F, 0x40, 0x00], '2': [0x42, 0x61, 0x51, 0x49, 0x46],
      '3': [0x21, 0x41, 0x45, 0x4B, 0x31], '4': [0x18, 0x14, 0x12, 0x7F, 0x10],
      '5': [0x27, 0x45, 0x45, 0x45, 0x39], '6': [0x3C, 0x4A, 0x49, 0x49, 0x30],
      '7': [0x01, 0x71, 0x09, 0x05, 0x03], '8': [0x36, 0x49, 0x49, 0x49, 0x36],
      '9': [0x06, 0x49, 0x49, 0x29, 0x1E], ':': [0x00, 0x36, 0x36, 0x00, 0x00],
      '<': [0x08, 0x14, 0x22, 0x41, 0x00], '>': [0x00, 0x41, 0x22, 0x14, 0x08],
      'A': [0x7E, 0x11, 0x11, 0x11, 0x7E], 'B': [0x7F, 0x49, 0x49, 0x49, 0x36],
      'C': [0x3E, 0x41, 0x41, 0x41, 0x22], 'D': [0x7F, 0x41, 0x41, 0x22, 0x1C],
      'E': [0x7F, 0x49, 0x49, 0x49, 0x41], 'F': [0x7F, 0x09, 0x09, 0x09, 0x01],
      'G': [0x3E, 0x41, 0x49, 0x49, 0x7A], 'H': [0x7F, 0x08, 0x08, 0x08, 0x7F],
      'I': [0x00, 0x41, 0x7F, 0x41, 0x00], 'L': [0x7F, 0x40, 0x40, 0x40, 0x40],
      'M': [0x7F, 0x02, 0x0C, 0x02, 0x7F], 'N': [0x7F, 0x04, 0x08, 0x10, 0x7F],
      'O': [0x3E, 0x41, 0x41, 0x41, 0x3E], 'P': [0x7F, 0x09, 0x09, 0x09, 0x06],
      'R': [0x7F, 0x09, 0x19, 0x29, 0x46], 'S': [0x46, 0x49, 0x49, 0x49, 0x31],
      'T': [0x01, 0x01, 0x7F, 0x01, 0x01], 'U': [0x3F, 0x40, 0x40, 0x40, 0x3F],
      'W': [0x3F, 0x40, 0x38, 0x40, 0x3F], 'a': [0x20, 0x54, 0x54, 0x54, 0x78],
      'b': [0x7F, 0x48, 0x44, 0x44, 0x38], 'c': [0x38, 0x44, 0x44, 0x44, 0x20],
      'd': [0x38, 0x44, 0x44, 0x48, 0x7F], 'e': [0x38, 0x54, 0x54, 0x54, 0x18],
      'f': [0x08, 0x7E, 0x09, 0x01, 0x02], 'g': [0x0C, 0x52, 0x52, 0x52, 0x3E],
      'h': [0x7F, 0x08, 0x04, 0x04, 0x78], 'i': [0x00, 0x44, 0x7D, 0x40, 0x00],
      'l': [0x00, 0x41, 0x7F, 0x40, 0x00], 'm': [0x7C, 0x04, 0x18, 0x04, 0x78],
      'n': [0x7C, 0x08, 0x04, 0x04, 0x78], 'o': [0x38, 0x44, 0x44, 0x44, 0x38],
      'p': [0x7C, 0x14, 0x14, 0x14, 0x08], 'r': [0x7C, 0x08, 0x04, 0x04, 0x08],
      's': [0x48, 0x54, 0x54, 0x54, 0x20], 't': [0x04, 0x3F, 0x44, 0x40, 0x20],
      'u': [0x3C, 0x40, 0x40, 0x20, 0x7C], 'w': [0x3C, 0x40, 0x30, 0x40, 0x3C]
    };

    const oledCanvas = document.getElementById('oledCanvas');
    const octx = oledCanvas.getContext('2d');
    const OLED_SCALE = 4; // 128x64 -> 512x256 true 4x dot-matrix scaling
    const oledFb = new Uint8Array(128 * 64);

    // Click directly on R1 or R2 pill switches inside the virtual OLED!
    oledCanvas.addEventListener('click', (ev) => {
      const rect = oledCanvas.getBoundingClientRect();
      const ox = ((ev.clientX - rect.left) / rect.width) * 128;
      const oy = ((ev.clientY - rect.top) / rect.height) * 64;
      if (state.oledScreen === 0 && oy >= 32 && oy <= 62) {
        if (ox >= 4 && ox <= 62) sendControl({ r1: 'toggle' });
        else if (ox >= 72 && ox <= 126) sendControl({ r2: 'toggle' });
      } else if (oy <= 11) {
        sendControl({ screen: 'toggle' });
      }
    });

    function fbClear() { oledFb.fill(0); }

    function fbSet(x, y, val = 1) {
      const ix = Math.round(x), iy = Math.round(y);
      if (ix < 0 || ix >= 128 || iy < 0 || iy >= 64) return;
      oledFb[iy * 128 + ix] = val ? 1 : 0;
    }

    function fbHLine(x, y, w, val = 1) {
      for (let i = 0; i < w; i++) fbSet(x + i, y, val);
    }

    function fbVLine(x, y, h, val = 1) {
      for (let i = 0; i < h; i++) fbSet(x, y + i, val);
    }

    function fbDrawXbmp(x0, y0, w, h, bytes) {
      const rowBytes = Math.ceil(w / 8);
      for (let ry = 0; ry < h; ry++) {
        for (let rx = 0; rx < w; rx++) {
          const b = bytes[ry * rowBytes + (rx >> 3)];
          if ((b >> (rx & 7)) & 1) fbSet(x0 + rx, y0 + ry, 1);
        }
      }
    }

    // Bitmap text renderer: advance=6 mimics u8g2_font_6x10_tf, advance=5 mimics u8g2_font_5x7/5x8
    function fbDrawText(x0, y0, str, advance = 6, tall = true) {
      let cx = x0;
      for (let i = 0; i < str.length; i++) {
        const ch = str[i];
        const g = FONT_5X7[ch] || FONT_5X7[ch.toUpperCase()] || FONT_5X7[' '];
        for (let col = 0; col < 5; col++) {
          const mask = g[col];
          for (let row = 0; row < 7; row++) {
            if ((mask >> row) & 1) {
              if (tall) {
                // Stretch 7px glyph height cleanly into 8px tall 6x10 cell
                const py = y0 + row + (row >= 4 ? 1 : 0);
                fbSet(cx + col, py, 1);
                if (row === 3) fbSet(cx + col, y0 + 4, 1);
              } else {
                fbSet(cx + col, y0 + row, 1);
              }
            }
          }
        }
        cx += advance;
      }
    }

    function fbDrawDisc(cx, cy, r, val = 1) {
      for (let dy = -r; dy <= r; dy++) {
        for (let dx = -r; dx <= r; dx++) {
          if (dx * dx + dy * dy <= r * r + 1) fbSet(cx + dx, cy + dy, val);
        }
      }
    }

    // Exact U8g2 pill switch at (x, y, 22, 10, 4) matching drawRelayPillSwitch() in .ino
    function fbDrawPillSwitch(x, y, isOn) {
      const w = 22, h = 10;
      if (isOn) {
        // Filled rounded pill box (w=22, h=10, r=4)
        for (let ry = 0; ry < h; ry++) {
          let inset = 0;
          if (ry === 0 || ry === 9) inset = 3;
          else if (ry === 1 || ry === 8) inset = 1;
          else if (ry === 2 || ry === 7) inset = 1;
          for (let rx = inset; rx < w - inset; rx++) fbSet(x + rx, y + ry, 1);
        }
        // Cutout 3px knob on RIGHT (x + 16, y + 5)
        fbDrawDisc(x + 16, y + 5, 3, 0);
      } else {
        // Outline rounded pill frame (w=22, h=10, r=4)
        fbHLine(x + 3, y, w - 6, 1);
        fbHLine(x + 3, y + h - 1, w - 6, 1);
        fbVLine(x, y + 3, h - 6, 1);
        fbVLine(x + w - 1, y + 3, h - 6, 1);
        fbSet(x + 1, y + 2, 1); fbSet(x + 2, y + 1, 1);
        fbSet(x + w - 2, y + 2, 1); fbSet(x + w - 3, y + 1, 1);
        fbSet(x + 1, y + h - 3, 1); fbSet(x + 2, y + h - 2, 1);
        fbSet(x + w - 2, y + h - 3, 1); fbSet(x + w - 3, y + h - 2, 1);
        // Solid 3px knob on LEFT (x + 5, y + 5) -> matches DisplayKit (14,51) & (85,51)!
        fbDrawDisc(x + 5, y + 5, 3, 1);
      }
    }

    function renderOledScreen() {
      fbClear();
      // Exact pixel-for-pixel match to drawOled() in ESP32_SmartEnv_Cloud.ino!
      fbDrawText(2, 1, 'ESP32 Monitor', 6, true);
      if (state.blynkOnline || state.mode === 'blynk') {
        fbDrawText(92, 2, 'BLYNK', 5, false);
      }
      fbHLine(0, 11, 128, 1);

      if (!state.dhtValid) {
        fbDrawText(2, 15, 'DHT22: Error', 6, true);
      } else {
        fbDrawText(2, 15, `T:${state.tempC.toFixed(1)}C  H:${Math.round(state.humPct)}%`, 6, true);
      }

      const ldrThRaw = Math.round((state.lightThreshold / 100) * 4095);
      const isHigh = state.ldrRaw > ldrThRaw;
      fbDrawText(2, 28, `LDR: ${state.ldrRaw} (${isHigh ? 'HIGH' : 'LOW'})`, 6, true);

      fbDrawText(2, 39, `R1:${state.r1On ? 'ON ' : 'OFF'}`, 6, true);
      fbDrawText(68, 39, `R2:${state.r2On ? 'ON ' : 'OFF'}`, 6, true);

      const ipText = (state.espIp && state.espIp !== '0.0.0.0')
        ? (state.espIp === '192.168.4.1' ? `AP:${state.espIp}` : `IP:${state.espIp}`)
        : 'AP:192.168.4.1';
      fbDrawText(2, 55, ipText.slice(0, 24), 5, false);

      // Flush 128x64 pixel buffer to canvas as crisp individual SSD1306 OLED pixels
      octx.fillStyle = '#030712';
      octx.fillRect(0, 0, oledCanvas.width, oledCanvas.height);

      for (let y = 0; y < 64; y++) {
        for (let x = 0; x < 128; x++) {
          if (oledFb[y * 128 + x]) {
            octx.fillStyle = '#67e8f9';
            octx.fillRect(x * OLED_SCALE, y * OLED_SCALE, OLED_SCALE - 0.5, OLED_SCALE - 0.5);
          } else {
            octx.fillStyle = 'rgba(56, 189, 248, 0.025)';
            octx.fillRect(x * OLED_SCALE, y * OLED_SCALE, OLED_SCALE - 1, OLED_SCALE - 1);
          }
        }
      }
    }

    function showBanner(text, ms = 2400) {
      state.banner = text;
      state.bannerUntil = Date.now() + ms;
      renderUI();
    }

    function setConnectionStatus(label, level = 'ok') {
      const pill = document.getElementById('connPill');
      pill.classList.remove('warn', 'err');
      if (level === 'warn') pill.classList.add('warn');
      if (level === 'err') pill.classList.add('err');
      document.getElementById('connText').textContent = label;
    }

    // ========================================================================
    // THRESHOLD-CROSSING SENSOR CONTROL (AUTO + MANUAL WORK TOGETHER!)
    //   1. LDR > ldrThreshold (2000 / 49%) -> R1 ON, below -> R1 OFF
    //   2. Temp > tempThreshold (25.0°C)   -> R2 ON, below -> R2 OFF
    // ========================================================================
    function evaluateLocalAutoRules(forceInit = false) {
      const prevR1 = state.r1On;
      const prevR2 = state.r2On;
      const ldrHigh = state.lightPct > state.lightThreshold;
      const tempHigh = state.tempC > state.tempThreshold;

      if (forceInit || ldrHigh !== state.lastSimLdrHigh) {
        state.lastSimLdrHigh = ldrHigh;
        state.r1On = ldrHigh;
      }
      if (forceInit || tempHigh !== state.lastSimTempHigh) {
        state.lastSimTempHigh = tempHigh;
        state.r2On = tempHigh;
      }

      if (!forceInit && (state.r1On !== prevR1 || state.r2On !== prevR2)) {
        appendCollectedLog('Auto Threshold');
      }
    }

    // ========================================================================
    // COLLECTED DATA ENGINE (STORED INSIDE DASHBOARD + SYNCED WITH ESP32)
    // ========================================================================
    function pad2(n) { return String(n).padStart(2, '0'); }

    function formatNow() {
      const d = new Date();
      return `${d.getFullYear()}-${pad2(d.getMonth() + 1)}-${pad2(d.getDate())} ${pad2(d.getHours())}:${pad2(d.getMinutes())}:${pad2(d.getSeconds())}`;
    }

    function saveLogsToStorage() {
      try {
        localStorage.setItem(STORAGE_KEY_LOGS, JSON.stringify(collectedLogs.slice(0, 500)));
      } catch (_) { }
    }

    function appendCollectedLog(eventName, customSample = null) {
      const entry = customSample || {
        seq: ++localSeqCounter,
        timestamp: formatNow(),
        source: state.mode === 'ip' ? (state.espIp || 'ESP32-IP')
          : state.mode === 'blynk' ? 'Blynk Cloud'
            : 'Simulator',
        tempC: Number(state.tempC.toFixed(1)),
        humPct: Number(state.humPct.toFixed(1)),
        lightPct: state.lightPct,
        ldrRaw: state.ldrRaw,
        r1On: state.r1On,
        r2On: state.r2On,
        r1Man: state.r1Manual,
        r2Man: state.r2Manual,
        event: eventName
      };

      collectedLogs.unshift(entry);
      if (collectedLogs.length > 500) collectedLogs.length = 500;
      saveLogsToStorage();
      renderLogTables();
      drawChart();
    }

    function ingestEspHistoryArray(historyArr, sourceLabel) {
      if (!Array.isArray(historyArr) || historyArr.length === 0) return;
      let added = false;
      historyArr.forEach(item => {
        if (item.seq <= state.lastEspSeq) return;
        state.lastEspSeq = item.seq;
        localSeqCounter = Math.max(localSeqCounter, item.seq);
        collectedLogs.unshift({
          seq: item.seq,
          timestamp: formatNow(),
          source: sourceLabel,
          tempC: Number(item.tempC),
          humPct: Number(item.humPct),
          lightPct: Number(item.lightPct),
          ldrRaw: Number(item.ldrRaw),
          r1On: Boolean(item.r1On),
          r2On: Boolean(item.r2On),
          r1Man: Boolean(item.r1Man),
          r2Man: Boolean(item.r2Man),
          event: item.event || 'ESP32 Sample'
        });
        added = true;
      });
      if (added) {
        if (collectedLogs.length > 500) collectedLogs.length = 500;
        saveLogsToStorage();
        renderLogTables();
        drawChart();
      }
    }

    function renderLogTables() {
      document.getElementById('logCountBadge').textContent = collectedLogs.length;
      document.getElementById('kpiCollectedTotal').textContent = `${collectedLogs.length} records`;

      // Recent 8 on Dashboard tab
      const recentBody = document.getElementById('recentLogsBody');
      recentBody.innerHTML = collectedLogs.slice(0, 8).map(r => `
        <tr>
          <td>#${r.seq}</td>
          <td>${r.timestamp}</td>
          <td style="color:#93c5fd;">${r.source}</td>
          <td>${Number(r.tempC).toFixed(1)}</td>
          <td>${Number(r.humPct).toFixed(1)}</td>
          <td>${r.lightPct}%</td>
          <td style="color:${r.r1On ? '#fde047' : '#64748b'};font-weight:700;">${r.r1On ? 'OPEN (ON)' : 'CLOSE (OFF)'}</td>
          <td style="color:${r.r2On ? '#38bdf8' : '#64748b'};font-weight:700;">${r.r2On ? 'OPEN (ON)' : 'CLOSE (OFF)'}</td>
          <td>${r.event}</td>
        </tr>
      `).join('');

      // Full dataset tab (supports All / Yesterday / Today filter)
      const filterEl = document.getElementById('logDateFilter');
      const filterVal = filterEl ? filterEl.value : 'all';
      const todayD = new Date();
      const yestD = new Date(todayD); yestD.setDate(yestD.getDate() - 1);
      const todayPrefix = `${todayD.getFullYear()}-${pad2(todayD.getMonth() + 1)}-${pad2(todayD.getDate())}`;
      const yestPrefix  = `${yestD.getFullYear()}-${pad2(yestD.getMonth() + 1)}-${pad2(yestD.getDate())}`;

      const filtered = collectedLogs.filter(r => {
        if (filterVal === 'today') return String(r.timestamp || '').startsWith(todayPrefix);
        if (filterVal === 'yesterday') return String(r.timestamp || '').startsWith(yestPrefix);
        return true;
      });

      const fullBody = document.getElementById('fullLogsBody');
      fullBody.innerHTML = filtered.slice(0, 200).map(r => `
        <tr>
          <td>#${r.seq}</td>
          <td>${r.timestamp}</td>
          <td style="color:#93c5fd;">${r.source}</td>
          <td>${Number(r.tempC).toFixed(1)} °C</td>
          <td>${Number(r.humPct).toFixed(1)} %</td>
          <td>${r.lightPct} %</td>
          <td>${r.ldrRaw}</td>
          <td style="color:${r.r1On ? '#fde047' : '#64748b'};font-weight:700;">${r.r1On ? 'OPEN (ON)' : 'CLOSE (OFF)'}</td>
          <td style="color:${r.r2On ? '#38bdf8' : '#64748b'};font-weight:700;">${r.r2On ? 'OPEN (ON)' : 'CLOSE (OFF)'}</td>
          <td>${(!r.r1Man && !r.r2Man) ? 'AUTO' : 'MANUAL'}</td>
          <td>${r.event}</td>
        </tr>
      `).join('');
    }

    function captureManualRow() {
      appendCollectedLog('Manual Capture');
      showBanner('Row Saved!');
    }

    function clearCollectedData() {
      collectedLogs = [];
      localStorage.removeItem(STORAGE_KEY_LOGS);
      renderLogTables();
      drawChart();
    }

    function exportCsv() {
      const headers = ['Seq', 'Timestamp', 'Source_IP', 'Temperature_C', 'Humidity_Pct', 'Light_Pct', 'LDR_Raw', 'R1_Pin13', 'R2_Pin12', 'Mode', 'Event'];
      const rows = [headers.join(',')];
      [...collectedLogs].reverse().forEach(r => {
        rows.push([
          r.seq, `"${r.timestamp}"`, `"${r.source}"`, r.tempC, r.humPct, r.lightPct, r.ldrRaw,
          r.r1On ? 'OPEN_ON' : 'CLOSE_OFF',
          r.r2On ? 'OPEN_ON' : 'CLOSE_OFF',
          (!r.r1Man && !r.r2Man) ? 'AUTO' : 'MANUAL',
          `"${r.event}"`
        ].join(','));
      });
      const blob = new Blob([rows.join('\n')], { type: 'text/csv' });
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = 'ESP32_Collected_Dashboard_Data.csv';
      a.click();
    }

    function exportJsonSnapshot() {
      const payload = {
        exportedAt: new Date().toISOString(),
        espIp: state.espIp,
        latestState: {
          tempC: state.tempC, humPct: state.humPct, lightPct: state.lightPct,
          r1On: state.r1On, r2On: state.r2On,
          tempThreshold: state.tempThreshold, lightThreshold: state.lightThreshold
        },
        logs: collectedLogs
      };
      const blob = new Blob([JSON.stringify(payload, null, 2)], { type: 'application/json' });
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = 'data_snapshot.json';
      a.click();
    }

    // ========================================================================
    // DIRECT ESP32 IP ENGINE + BLYNK CLOUD HTTPS ENGINE
    // ========================================================================
    function cleanIpHost(raw) {
      return raw.trim().replace(/^https?:\/\//i, '').replace(/\/+$/, '');
    }

    function saveConnConfig() {
      try {
        localStorage.setItem(STORAGE_KEY_CFG, JSON.stringify({
          mode: state.mode, espIp: state.espIp, blynkToken: state.blynkToken
        }));
      } catch (_) { }
    }

    function setMode(newMode) {
      state.mode = newMode;
      if (state.pollTimer) { clearInterval(state.pollTimer); state.pollTimer = null; }

      document.getElementById('btnModeIp').classList.toggle('active', newMode === 'ip');
      document.getElementById('btnModeCloud').classList.toggle('active', newMode === 'blynk');
      document.getElementById('btnModeSim').classList.toggle('active', newMode === 'sim');
      document.getElementById('simSlidersBox').style.display = (newMode === 'sim') ? 'block' : 'none';
      document.getElementById('httpsMixedWarn').style.display = 'none';

      if (newMode === 'ip') {
        if (state.espIp) startEspIpPolling();
        else setConnectionStatus('Enter your ESP32 IP below and click Connect IP', 'warn');
      } else if (newMode === 'blynk') {
        if (state.blynkToken) startBlynkPolling();
        else setConnectionStatus('Enter your Blynk Auth Token below', 'warn');
      } else {
        state.connected = false;
        state.blynkOnline = false;
        setConnectionStatus('Interactive Simulator Active (1s Live)', 'ok');
      }
      saveConnConfig();
      renderUI();
    }

    function connectEspIp() {
      const host = cleanIpHost(document.getElementById('inpEspIp').value);
      if (!host) {
        setConnectionStatus('Please enter a valid ESP32 IP (e.g. 192.168.4.1)', 'warn');
        return;
      }
      state.espIp = host;
      setMode('ip');
    }

    function openDirectEspNode() {
      const host = cleanIpHost(document.getElementById('inpEspIp').value || state.espIp);
      if (!host) return alert('Enter your ESP32 IP address first (shown at bottom of the OLED).');
      window.open(`http://${host}/`, '_blank');
    }

    async function pollEspIpOnce() {
      if (state.mode !== 'ip' || !state.espIp) return;
      const t0 = performance.now();
      try {
        const res = await fetch(`http://${state.espIp}/api/status`, { cache: 'no-store' });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        const d = await res.json();
        const pingMs = Math.round(performance.now() - t0);

        applyRemoteStatusJson(d, state.espIp);
        state.connected = true;
        document.getElementById('httpsMixedWarn').style.display = 'none';
        document.getElementById('espIpMeta').textContent = `${state.espIp} · ${pingMs}ms`;
        setConnectionStatus(`ESP32 IP Live (${state.espIp} · Blynk:${d.blynk ? 'OK' : 'OFF'})`, 'ok');
      } catch (err) {
        state.connected = false;
        if (window.location.protocol === 'https:') {
          document.getElementById('httpsMixedWarn').style.display = 'block';
          setConnectionStatus(`HTTPS Mixed Content blocked http://${state.espIp} — click ☁️ Blynk Cloud!`, 'warn');
        } else {
          setConnectionStatus(`Cannot reach ESP32 at http://${state.espIp} — check Wi-Fi / Hotspot`, 'err');
        }
      }
    }

    function startEspIpPolling() {
      if (state.pollTimer) clearInterval(state.pollTimer);
      setConnectionStatus(`Connecting to ESP32 at http://${state.espIp}...`, 'warn');
      pollEspIpOnce();
      state.pollTimer = setInterval(pollEspIpOnce, 1000);
    }

    // Blynk IoT Cloud HTTPS Live Sync (Works on GitHub Pages worldwide!)
    function connectBlynkCloud() {
      const tok = document.getElementById('inpBlynkToken').value.trim();
      if (!tok) {
        setConnectionStatus('Please paste your Blynk Auth Token', 'warn');
        return;
      }
      state.blynkToken = tok;
      setMode('blynk');
    }

    async function fetchBlynkApi(pathAndQuery) {
      const hosts = [state.blynkHost, state.blynkHost === 'sgp1.blynk.cloud' ? 'blynk.cloud' : 'sgp1.blynk.cloud'];
      for (const h of hosts) {
        try {
          const res = await fetch(`https://${h}/external/api/${pathAndQuery}`, { cache: 'no-store' });
          if (res.ok) {
            state.blynkHost = h;
            return res;
          }
        } catch (_) { }
      }
      return null;
    }

    async function pollBlynkOnce() {
      if (state.mode !== 'blynk' || !state.blynkToken) return;
      try {
        const [resAll, resOnline] = await Promise.all([
          fetchBlynkApi(`getAll?token=${encodeURIComponent(state.blynkToken)}`),
          fetchBlynkApi(`isHardwareConnected?token=${encodeURIComponent(state.blynkToken)}`)
        ]);
        if (!resAll) throw new Error('Blynk unreachable');

        const pins = await resAll.json();
        const hwOnline = resOnline ? ((await resOnline.text()).trim() === 'true') : false;
        state.blynkOnline = hwOnline;

        if (pins && typeof pins === 'object') {
          // Exact TMPL68qnfeq_C Datastreams:
          // V0 = Switch 1 (R1), V1 = Switch 2 (R2), V2 = Temp, V3 = Humidity, V4 = Ambient Light (0-4095)
          const recentlyControlled = (Date.now() - state.lastControlMs) < 2500;
          if (!recentlyControlled) {
            if (pins.v0 !== undefined) state.r1On = Number(pins.v0) !== 0;
            if (pins.v1 !== undefined) state.r2On = Number(pins.v1) !== 0;
          }
          if (pins.v2 !== undefined) state.tempC = Number(pins.v2) || 0;
          if (pins.v3 !== undefined) state.humPct = Number(pins.v3) || 0;
          if (pins.v4 !== undefined) {
            state.ldrRaw = Math.round(Number(pins.v4) || 0);
            state.lightPct = Math.min(100, Math.max(0, Math.round((state.ldrRaw / 4095) * 100)));
          }
        }

        state.connected = true;
        appendCollectedLog('1s Blynk');
        renderUI();
        setConnectionStatus(
          hwOnline
            ? `Blynk Cloud Live (ESP32 Online · ${state.espIp || 'TMPL68qnfeq_C'})`
            : 'Blynk Cloud Connected (Waiting for ESP32 Wi-Fi / Datastreams V0–V4)',
          hwOnline ? 'ok' : 'warn'
        );
      } catch (err) {
        setConnectionStatus('Blynk Cloud error — verify token & V0–V4 datastreams in Blynk Console', 'err');
      }
    }

    function startBlynkPolling() {
      if (state.pollTimer) clearInterval(state.pollTimer);
      setConnectionStatus('Connecting to Blynk IoT Cloud...', 'warn');
      pollBlynkOnce();
      state.pollTimer = setInterval(pollBlynkOnce, 1000);
    }

    function applyRemoteStatusJson(d, sourceTag, eventLabel = '1s Live') {
      if (d.ip) state.espIp = d.ip;
      if (typeof d.blynk === 'boolean') state.blynkOnline = d.blynk;
      if (typeof d.temperatureC === 'number') state.tempC = d.temperatureC;
      if (typeof d.humidityPct === 'number') state.humPct = d.humidityPct;
      if (typeof d.dhtValid === 'boolean') state.dhtValid = d.dhtValid;
      if (typeof d.lightPct === 'number') state.lightPct = d.lightPct;
      if (typeof d.ldrRaw === 'number') state.ldrRaw = d.ldrRaw;
      if (typeof d.r1On === 'boolean') state.r1On = d.r1On;
      if (typeof d.r2On === 'boolean') state.r2On = d.r2On;
      if (typeof d.tempThreshold === 'number') state.tempThreshold = d.tempThreshold;
      if (typeof d.lightThreshold === 'number') state.lightThreshold = d.lightThreshold;
      if (typeof d.btn1Count === 'number') state.btn1Count = d.btn1Count;
      if (typeof d.btn2Count === 'number') state.btn2Count = d.btn2Count;

      appendCollectedLog(eventLabel);
      renderUI();
    }

    // ========================================================================
    // UNIFIED CONTROL DISPATCHER (ESP32 IP / BLYNK CLOUD / SIMULATOR)
    // ========================================================================
    async function sendControl(params) {
      // 1. Direct ESP32 IP REST API
      if (state.mode === 'ip' && state.espIp) {
        const qs = new URLSearchParams(params).toString();
        try {
          const res = await fetch(`http://${state.espIp}/api/control?${qs}`, { cache: 'no-store' });
          if (res.ok) {
            const d = await res.json();
            applyRemoteStatusJson(d, state.espIp, 'Button Control');
            return;
          }
        } catch (_) {
          setConnectionStatus(`Control failed to reach http://${state.espIp}`, 'err');
          return;
        }
      }

      // 2. Apply state locally & push to Blynk Cloud if in Blynk mode
      if (params.tempThresh !== undefined) state.tempThreshold = Number(params.tempThresh);
      if (params.lightThresh !== undefined) state.lightThreshold = Number(params.lightThresh);

      if (params.r1 !== undefined) {
        state.r1On = (params.r1 === 'toggle') ? !state.r1On : Boolean(Number(params.r1));
        state.lastControlMs = Date.now();
        appendCollectedLog(`Button R1 (V0) -> ${state.r1On ? 'ON' : 'OFF'}`);
        if (state.blynkToken && state.mode === 'blynk') {
          await fetchBlynkApi(`update?token=${encodeURIComponent(state.blynkToken)}&v0=${state.r1On ? 1 : 0}`);
        }
      }
      if (params.r2 !== undefined) {
        state.r2On = (params.r2 === 'toggle') ? !state.r2On : Boolean(Number(params.r2));
        state.lastControlMs = Date.now();
        appendCollectedLog(`Button R2 (V1) -> ${state.r2On ? 'ON' : 'OFF'}`);
        if (state.blynkToken && state.mode === 'blynk') {
          await fetchBlynkApi(`update?token=${encodeURIComponent(state.blynkToken)}&v1=${state.r2On ? 1 : 0}`);
        }
      }
      renderUI();
    }

    async function triggerBlynkSwitch(num) {
      const tok = document.getElementById('inpBlynkToken').value.trim();
      if (tok) state.blynkToken = tok;
      if (state.mode === 'sim' && state.blynkToken) {
        setMode('blynk');
      }
      await sendControl(num === 1 ? { r1: 'toggle' } : { r2: 'toggle' });
    }

    function applyThresholds() {
      const lt = parseInt(document.getElementById('inpLightThresh').value, 10);
      const tt = parseFloat(document.getElementById('inpTempThresh').value);
      if (isNaN(lt) || isNaN(tt)) return;
      sendControl({ lightThresh: lt, tempThresh: tt });
      showBanner('Rules Saved');
    }

    function pressHardwareButton(btnNum) {
      if (state.mode === 'ip' || state.mode === 'blynk') {
        sendControl(btnNum === 1 ? { r1: 'toggle' } : { r2: 'toggle' });
        return;
      }
      if (btnNum === 1) {
        state.btn1Count++;
        state.r1On = !state.r1On;
        appendCollectedLog('Button R1 (Pin 16)');
      } else {
        state.btn2Count++;
        state.r2On = !state.r2On;
        appendCollectedLog('Button R2 (Pin 17)');
      }
      renderUI();
    }

    function onSimInput() {
      if (state.mode !== 'sim') return;
      state.lightPct = parseInt(document.getElementById('rngLight').value, 10);
      state.tempC = parseFloat(document.getElementById('rngTemp').value);
      state.humPct = parseFloat(document.getElementById('rngHum').value);
      state.ldrRaw = Math.round((state.lightPct / 100) * 4095);

      document.getElementById('lblSimLight').textContent = `${state.lightPct} % (Raw ${state.ldrRaw})`;
      document.getElementById('lblSimTemp').textContent = `${state.tempC.toFixed(1)} °C`;
      document.getElementById('lblSimHum').textContent = `${state.humPct.toFixed(1)} %`;

      evaluateLocalAutoRules();
      renderUI();
    }

    function copyPublicShareLink() {
      const url = new URL(window.location.href);
      if (state.blynkToken) url.searchParams.set('blynk', state.blynkToken);
      if (state.espIp) url.searchParams.set('ip', state.espIp);
      navigator.clipboard.writeText(url.toString()).then(() => {
        alert('Copied shareable dashboard URL:\n' + url.toString());
      });
    }

    // ========================================================================
    // RENDER DASHBOARD & SSD1306 128x64 OLED
    // ========================================================================
    function renderUI() {
      const isHighLight = state.lightPct > state.lightThreshold;
      const isHighTemp = state.tempC > state.tempThreshold;
      const ldrThRaw = Math.round((state.lightThreshold / 100) * 4095);

      // KPI values
      document.getElementById('kpiLight').textContent = state.lightPct;
      document.getElementById('kpiLdrRaw').textContent = `Raw ADC: ${state.ldrRaw} / 4095`;
      document.getElementById('kpiLightRule').textContent = `Above ${ldrThRaw} (${state.lightThreshold}%) → R1 ON`;
      document.getElementById('barLight').style.width = `${state.lightPct}%`;

      const lb = document.getElementById('kpiLightBadge');
      lb.textContent = isHighLight ? 'HIGH' : 'LOW';
      lb.style.background = isHighLight ? 'rgba(16,185,129,0.2)' : 'rgba(245,158,11,0.2)';
      lb.style.color = isHighLight ? '#34d399' : '#fbbf24';

      document.getElementById('kpiTemp').textContent = state.tempC.toFixed(1);
      document.getElementById('kpiTempRule').textContent = `Above ${state.tempThreshold.toFixed(1)}°C → R2 ON`;
      document.getElementById('barTemp').style.width = `${Math.min(100, Math.max(0, ((state.tempC - 10) / 35) * 100))}%`;

      const tb = document.getElementById('kpiTempBadge');
      tb.textContent = isHighTemp ? `> ${state.tempThreshold.toFixed(1)}°C` : `≤ ${state.tempThreshold.toFixed(1)}°C`;
      tb.style.background = isHighTemp ? 'rgba(244,63,94,0.2)' : 'rgba(59,130,246,0.2)';
      tb.style.color = isHighTemp ? '#fda4af' : '#93c5fd';

      document.getElementById('kpiHum').textContent = state.humPct.toFixed(1);
      document.getElementById('barHum').style.width = `${Math.min(100, Math.max(0, state.humPct))}%`;
      document.getElementById('kpiDhtStatus').textContent = state.dhtValid ? 'Sensor: OK' : 'Sensor: Check Pin 32';

      document.getElementById('kpiIpBadge').textContent =
        (state.espIp && state.espIp !== '0.0.0.0') ? `IP: ${state.espIp}` : 'IP: 192.168.4.1';

      const ms = document.getElementById('kpiModeSummary');
      ms.textContent = state.blynkOnline ? 'BLYNK + THINGSPEAK LIVE' : 'AUTO + MANUAL ACTIVE';
      ms.style.color = '#34d399';

      document.getElementById('kpiBtnCounts').textContent = `Btn1(16): ${state.btn1Count} · Btn2(17): ${state.btn2Count}`;
      document.getElementById('btn1PressLabel').textContent = `Presses: ${state.btn1Count}`;
      document.getElementById('btn2PressLabel').textContent = `Presses: ${state.btn2Count}`;

      // Relay Control Cards
      document.getElementById('ctrlCardR1').classList.toggle('active-r1', state.r1On);
      document.getElementById('ctrlCardR2').classList.toggle('active-r2', state.r2On);
      document.getElementById('r1RuleDesc').textContent =
        `LDR > ${ldrThRaw} (${state.lightThreshold}%) → R1 ON, below → R1 OFF (works with Button R1)`;
      document.getElementById('r2RuleDesc').textContent =
        `Temp > ${state.tempThreshold.toFixed(1)}°C → R2 ON, below → R2 OFF (works with Button R2)`;

      const b1 = document.getElementById('r1ModeBadge');
      b1.textContent = state.r1On ? 'R1 ON' : 'R1 OFF';
      b1.style.background = state.r1On ? 'rgba(245,158,11,0.22)' : 'rgba(148,163,184,0.15)';
      b1.style.color = state.r1On ? '#fde047' : '#94a3b8';

      const b2 = document.getElementById('r2ModeBadge');
      b2.textContent = state.r2On ? 'R2 ON' : 'R2 OFF';
      b2.style.background = state.r2On ? 'rgba(56,189,248,0.22)' : 'rgba(148,163,184,0.15)';
      b2.style.color = state.r2On ? '#38bdf8' : '#94a3b8';

      const bv0 = document.getElementById('btnBlynkV0');
      if (bv0) bv0.textContent = `⚡ Blynk Switch 1 (V0 · R1): ${state.r1On ? 'ON' : 'OFF'}`;
      const bv1 = document.getElementById('btnBlynkV1');
      if (bv1) bv1.textContent = `⚡ Blynk Switch 2 (V1 · R2): ${state.r2On ? 'ON' : 'OFF'}`;

      renderOledScreen();

      // Relay Load Animations
      document.getElementById('cardR1').classList.toggle('lamp-active', state.r1On);
      document.getElementById('cardR2').classList.toggle('fan-active', state.r2On);
      document.getElementById('ledR1').classList.toggle('on', state.r1On);
      document.getElementById('ledR2').classList.toggle('on', state.r2On);
      document.getElementById('svgFan').classList.toggle('fan-spin', state.r2On);

      const t1 = document.getElementById('txtR1State');
      t1.textContent = state.r1On ? 'R1 ON' : 'R1 OFF';
      t1.style.color = state.r1On ? '#fde047' : 'var(--muted)';

      const t2 = document.getElementById('txtR2State');
      t2.textContent = state.r2On ? 'R2 ON' : 'R2 OFF';
      t2.style.color = state.r2On ? '#38bdf8' : 'var(--muted)';
    }

    // ========================================================================
    // CANVAS CHART WITH 24°C & 40% THRESHOLD GUIDES
    // ========================================================================
    const canvas = document.getElementById('telemetryChart');
    const ctx = canvas.getContext('2d');

    function drawChart() {
      const dpr = window.devicePixelRatio || 1;
      const rect = canvas.parentElement.getBoundingClientRect();
      if (rect.width === 0) return;
      canvas.width = rect.width * dpr;
      canvas.height = rect.height * dpr;
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

      const W = rect.width, H = rect.height;
      const padL = 38, padR = 14, padT = 12, padB = 26;
      const plotW = W - padL - padR, plotH = H - padT - padB;

      ctx.clearRect(0, 0, W, H);

      ctx.strokeStyle = 'rgba(148, 163, 184, 0.13)';
      ctx.fillStyle = '#94a3b8';
      ctx.font = '11px Consolas, monospace';
      ctx.lineWidth = 1;
      for (let v = 0; v <= 100; v += 25) {
        const y = padT + plotH - (v / 100) * plotH;
        ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(W - padR, y); ctx.stroke();
        ctx.fillText(String(v), 8, y + 4);
      }

      // Dashed threshold lines (24°C & 40% Light)
      ctx.save();
      ctx.setLineDash([5, 5]);
      const yTempTh = padT + plotH - (state.tempThreshold / 100) * plotH;
      ctx.strokeStyle = 'rgba(244, 63, 94, 0.45)';
      ctx.beginPath(); ctx.moveTo(padL, yTempTh); ctx.lineTo(W - padR, yTempTh); ctx.stroke();

      const yLightTh = padT + plotH - (state.lightThreshold / 100) * plotH;
      ctx.strokeStyle = 'rgba(250, 204, 21, 0.45)';
      ctx.beginPath(); ctx.moveTo(padL, yLightTh); ctx.lineTo(W - padR, yLightTh); ctx.stroke();
      ctx.restore();

      const pts = collectedLogs.slice(0, 35).reverse();
      if (pts.length < 2) return;

      function plotLine(key, color) {
        ctx.strokeStyle = color;
        ctx.lineWidth = 2.3;
        ctx.beginPath();
        pts.forEach((p, i) => {
          const x = padL + (i / (pts.length - 1)) * plotW;
          const val = Math.min(100, Math.max(0, Number(p[key]) || 0));
          const y = padT + plotH - (val / 100) * plotH;
          if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        });
        ctx.stroke();
      }

      plotLine('humPct', '#38bdf8');
      plotLine('lightPct', '#facc15');
      plotLine('tempC', '#f43f5e');

      ctx.fillStyle = '#64748b';
      const step = Math.max(1, Math.floor(pts.length / 6));
      for (let i = 0; i < pts.length; i += step) {
        const x = padL + (i / (pts.length - 1)) * plotW;
        const timePart = (pts[i].timestamp || '').split(' ')[1] || '';
        ctx.fillText(timePart, x - 20, H - 6);
      }
    }
    window.addEventListener('resize', drawChart);

    function openTab(name, btn) {
      document.querySelectorAll('.tab-panel').forEach(p => p.classList.remove('active'));
      document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
      document.getElementById(`tab-${name}`).classList.add('active');
      if (btn) btn.classList.add('active');
      if (name === 'dashboard') setTimeout(drawChart, 30);
    }

    // ========================================================================
    // INITIALIZATION (LOAD SAVED LOGS, URL PARAMS, OR REPO data_snapshot.json)
    // ========================================================================
    (async function initDashboard() {
      // 1. Load previously collected logs from localStorage
      try {
        const saved = JSON.parse(localStorage.getItem(STORAGE_KEY_LOGS) || '[]');
        if (Array.isArray(saved) && saved.length > 0) {
          collectedLogs = saved;
          localSeqCounter = Math.max(...saved.map(x => Number(x.seq) || 0), 0);
        }
      } catch (_) { }

      // 2. If hosted on GitHub Pages with a committed data_snapshot.json, load it when local logs are empty
      if (collectedLogs.length === 0 && window.location.protocol.startsWith('http')) {
        try {
          const snapRes = await fetch('data_snapshot.json', { cache: 'no-store' });
          if (snapRes.ok) {
            const snap = await snapRes.json();
            if (Array.isArray(snap.logs) && snap.logs.length > 0) {
              collectedLogs = snap.logs;
              localSeqCounter = Math.max(...collectedLogs.map(x => Number(x.seq) || 0), 0);
            }
          }
        } catch (_) { }
      }

      // 3. Resolve connection config from URL params -> PUBLIC_DEFAULT_CONFIG -> localStorage
      let savedCfg = {};
      try { savedCfg = JSON.parse(localStorage.getItem(STORAGE_KEY_CFG) || '{}'); } catch (_) { }

      const params = new URLSearchParams(window.location.search);
      const isHostedOnEsp = (window.location.protocol === 'http:' && (/^\d+\.\d+\.\d+\.\d+$/.test(window.location.hostname) || window.location.hostname.endsWith('.local')));
      state.espIp = cleanIpHost(
        isHostedOnEsp ? window.location.host : (params.get('ip') || PUBLIC_DEFAULT_CONFIG.espIp || savedCfg.espIp || '')
      );
      state.blynkToken = (params.get('blynk') || PUBLIC_DEFAULT_CONFIG.blynkToken || savedCfg.blynkToken || '').trim();

      document.getElementById('inpEspIp').value = state.espIp;
      document.getElementById('inpBlynkToken').value = state.blynkToken;

      evaluateLocalAutoRules(true);
      if (collectedLogs.length === 0) {
        appendCollectedLog('Initial Boot');
      } else {
        renderLogTables();
      }
      renderUI();
      setTimeout(drawChart, 50);

      // Auto-connect: Direct IP if opened on ESP32 IP, else Blynk Cloud if on GitHub Pages / HTTPS!
      if (isHostedOnEsp || params.get('ip')) {
        setMode('ip');
      } else if (window.location.protocol === 'https:' || params.get('blynk')) {
        setMode('blynk');
      } else if (savedCfg.mode === 'ip' && state.espIp) {
        setMode('ip');
      } else if (savedCfg.mode === 'blynk' && state.blynkToken) {
        setMode('blynk');
      } else {
        setMode('blynk');
      }

      // Update & display simulator data every 1 second (1000 ms) when in Simulator mode
      setInterval(() => {
        if (state.mode === 'sim') {
          appendCollectedLog('1s Live');
        }
      }, 1000);
    })();
  </script>
</body>

</html>
)rawliteral";
