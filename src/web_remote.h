#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Preferences.h>
#include "config.h"

struct SharedRobotState {
    float pitchDeg = 0.0f;
    float rawPitchDeg = 0.0f;
    float effectiveSetpointDeg = 0.0f;
    int pwmLeft = 0;
    int pwmRight = 0;
    int32_t encLeft = 0;
    int32_t encRight = 0;
    bool fallen = false;
    bool armed = true;

    float kp = DEFAULT_KP;
    float ki = DEFAULT_KI;
    float kd = DEFAULT_KD;
    float velKp = DEFAULT_VEL_KP;
    float baseSetpointDeg = DEFAULT_BASE_SETPOINT_DEG;
    int pwmDeadzone = DEFAULT_PWM_DEADZONE;
    int maxPwm = DEFAULT_MAX_PWM;
    int drivePwm = DEFAULT_DRIVE_PWM;

    float cmdForward = 0.0f; // Rentang -1.0 (mundur) s/d +1.0 (maju)
    float cmdTurn = 0.0f;    // Rentang -1.0 (kiri) s/d +1.0 (kanan)
    uint32_t lastDriveCmdMs = 0;
    bool requestResetIntegrators = false;
};

// Design Read: mobile-first embedded robotics field controller for Lab B401 team,
// functional instrument style (draft without direction / no DESIGN.md), dial ENERGY 1 / RHYTHM 1 / MOTION 1.
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="id" data-theme="light">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>Kendali Robot Kelompok 13 (Draft tanpa DESIGN.md)</title>
<style>
:root {
  color-scheme: light dark;
  --bg: #F4F5F7;
  --surface: #FFFFFF;
  --border: #5C6470;
  --text: #14181F;
  --muted: #3D4652;
  --accent: #0B57D0;
  --accent-fg: #FFFFFF;
  --danger: #B3261E;
  --danger-fg: #FFFFFF;
  --track: #5C6470;
  --c-kalman: #0B57D0;
  --c-raw: #9A3412;
  --c-sp: #116329;
  --c-pwm: #B3261E;
  --target-size: 44px;
}
html[data-theme="dark"] {
  --bg: #111418;
  --surface: #1A1F26;
  --border: #8A94A6;
  --text: #F1F3F5;
  --muted: #C1C8D4;
  --accent: #669DF6;
  --accent-fg: #0B121E;
  --danger: #F28B82;
  --danger-fg: #200A08;
  --track: #8A94A6;
  --c-kalman: #669DF6;
  --c-raw: #FDBA74;
  --c-sp: #4ADE80;
  --c-pwm: #F28B82;
}
*, *::before, *::after { box-sizing: border-box; }
html, body, .shell, .panel { overflow-anchor: none; }
body {
  margin: 0;
  padding: max(0.75rem, env(safe-area-inset-top, 0px))
           max(0.75rem, env(safe-area-inset-right, 0px))
           calc(2.5rem + env(safe-area-inset-bottom, 0px))
           max(0.75rem, env(safe-area-inset-left, 0px));
  font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  font-size: clamp(0.95rem, 0.9rem + 0.25vw, 1.05rem);
  line-height: 1.45;
  background: var(--bg);
  color: var(--text);
  overflow-wrap: break-word;
  accent-color: var(--accent);
}
h1, h2 {
  margin: 0;
  text-wrap: balance;
}
h1 { font-size: clamp(1.15rem, 1rem + 0.6vw, 1.4rem); }
h2 { font-size: clamp(1rem, 0.95rem + 0.3vw, 1.15rem); margin-block-end: 0.65rem; }
p { margin: 0; text-wrap: pretty; }
code { overflow-wrap: anywhere; }

:where(button, input) {
  font: inherit;
  min-block-size: var(--target-size);
  min-inline-size: var(--target-size);
}
:where(button, input):focus-visible {
  outline: 3px solid var(--accent);
  outline-offset: 3px;
}

.shell {
  max-inline-size: 76rem;
  margin-inline: auto;
  display: grid;
  gap: 0.85rem;
}
.topbar {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: space-between;
  gap: 0.65rem;
  background: var(--surface);
  border: 1.5px solid var(--border);
  border-radius: 6px;
  padding: 0.75rem 0.9rem;
}
.topbar-meta { min-inline-size: 0; }
.draft-note {
  font-size: 0.82rem;
  color: var(--muted);
}
.topbar-actions {
  display: flex;
  flex-wrap: wrap;
  gap: 0.5rem;
}

.btn {
  cursor: pointer;
  border: 1.5px solid var(--border);
  border-radius: 6px;
  background: var(--surface);
  color: var(--text);
  padding: 0.5rem 0.85rem;
  font-weight: 600;
  touch-action: manipulation;
  user-select: none;
  -webkit-user-select: none;
}
.btn:active, .btn[data-pressed="true"] {
  background: var(--accent);
  color: var(--accent-fg);
  border-color: var(--accent);
}
.btn-primary {
  background: var(--accent);
  color: var(--accent-fg);
  border-color: var(--accent);
}
.btn-danger {
  background: var(--danger);
  color: var(--danger-fg);
  border-color: var(--danger);
}

.status-banner {
  border: 1.5px solid var(--border);
  border-radius: 4px;
  background: var(--surface);
  padding: 0.65rem 0.85rem;
  min-block-size: 3.75rem;
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: space-between;
  gap: 0.5rem;
}
.status-banner[data-state="error"] {
  border-width: 2px;
  border-color: var(--danger);
}

.workspace {
  container: work / inline-size;
}
.grid-main {
  display: grid;
  gap: 0.85rem;
  grid-template-columns: 1fr;
}
@media (min-width: 42rem) {
  .grid-main {
    grid-template-columns: minmax(18rem, 1fr) minmax(18rem, 1fr);
  }
  .panel-tuning {
    grid-column: 1 / -1;
  }
}
@media (min-width: 66rem) {
  .grid-main {
    grid-template-columns: 1.1fr 0.9fr 1.2fr;
  }
  .panel-tuning {
    grid-column: auto;
  }
}

.panel {
  background: var(--surface);
  border: 1.5px solid var(--border);
  border-radius: 6px;
  padding: 0.9rem;
}

.dpad {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 0.65rem;
  margin-block-start: 0.5rem;
}
.drive-btn {
  min-block-size: 3.6rem;
  border-radius: 10px;
  font-size: 0.95rem;
}
.dpad-forward { grid-column: 2; grid-row: 1; }
.dpad-left    { grid-column: 1; grid-row: 2; }
.dpad-hold    { grid-column: 2; grid-row: 2; }
.dpad-right   { grid-column: 3; grid-row: 2; }
.dpad-back    { grid-column: 2; grid-row: 3; }

.hint {
  margin-block-start: 0.7rem;
  font-size: 0.85rem;
  color: var(--muted);
}

.telemetry-list {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(8.5rem, 1fr));
  gap: 0.6rem;
  margin: 0;
}
.metric {
  border: 1.5px solid var(--border);
  border-radius: 6px;
  padding: 0.55rem 0.65rem;
}
.metric dt {
  font-size: 0.82rem;
  color: var(--muted);
}
.metric dd {
  margin: 0.15rem 0 0 0;
  font-size: 1.15rem;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

.slider-group {
  display: grid;
  gap: 0.75rem;
}
.slider-row {
  display: grid;
  gap: 0.2rem;
}
.slider-head {
  display: flex;
  justify-content: space-between;
  gap: 0.5rem;
  font-weight: 600;
  font-variant-numeric: tabular-nums;
}
input[type="range"] {
  --slider-track-size: 0.5rem;
  --slider-thumb-size: 1.35rem;
  appearance: none;
  -webkit-appearance: none;
  inline-size: 100%;
  block-size: 2.75rem;
  margin: 0;
  padding: 0;
  background: transparent;
  cursor: pointer;
}
input[type="range"]::-webkit-slider-runnable-track {
  block-size: var(--slider-track-size);
  border-radius: 999px;
  background: linear-gradient(to right, var(--accent) var(--prog, 50%), var(--track) var(--prog, 50%));
}
input[type="range"]::-webkit-slider-thumb {
  -webkit-appearance: none;
  appearance: none;
  inline-size: var(--slider-thumb-size);
  block-size: var(--slider-thumb-size);
  margin-block-start: calc((var(--slider-track-size) - var(--slider-thumb-size)) / 2);
  border-radius: 50%;
  border: 2px solid var(--surface);
  background: var(--accent);
}
input[type="range"]::-moz-range-track {
  block-size: var(--slider-track-size);
  border-radius: 999px;
  background: var(--track);
}
input[type="range"]::-moz-range-progress {
  block-size: var(--slider-track-size);
  border-radius: 999px;
  background: var(--accent);
}
input[type="range"]::-moz-range-thumb {
  inline-size: var(--slider-thumb-size);
  block-size: var(--slider-thumb-size);
  border-radius: 50%;
  border: 2px solid var(--surface);
  background: var(--accent);
}
.tuning-actions {
  display: flex;
  flex-wrap: wrap;
  gap: 0.55rem;
  margin-block-start: 0.85rem;
}
.panel-serial {
  grid-column: 1 / -1;
  min-inline-size: 0;
}
.serial-head {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: space-between;
  gap: 0.6rem;
  margin-block-end: 0.7rem;
}
.serial-head h2 { margin: 0; }
.serial-actions {
  display: flex;
  flex-wrap: wrap;
  gap: 0.5rem;
}
.serial-grid {
  display: grid;
  gap: 0.85rem;
  grid-template-columns: 1fr;
}
@media (min-width: 56rem) {
  .serial-grid {
    grid-template-columns: minmax(0, 1.35fr) minmax(0, 1fr);
    align-items: start;
  }
}
.serial-col {
  min-inline-size: 0;
  display: grid;
  gap: 0.55rem;
}
.trace-bar {
  display: flex;
  flex-wrap: wrap;
  gap: 0.45rem;
}
.trace-toggle {
  display: inline-flex;
  align-items: center;
  gap: 0.45rem;
  min-block-size: var(--target-size);
  padding: 0.25rem 0.65rem;
  border: 1.5px solid var(--border);
  border-radius: 6px;
  background: var(--bg);
  font-size: 0.88rem;
  font-weight: 600;
  cursor: pointer;
}
.trace-toggle input[type="checkbox"] {
  min-block-size: auto;
  min-inline-size: auto;
  inline-size: 1.15rem;
  block-size: 1.15rem;
  margin: 0;
  cursor: pointer;
}
.swatch {
  inline-size: 0.85rem;
  block-size: 0.28rem;
  border-radius: 2px;
  display: inline-block;
}
.plot-wrap {
  border: 1.5px solid var(--border);
  border-radius: 6px;
  background: var(--surface);
  padding: 0.35rem;
}
.plot-canvas {
  display: block;
  inline-size: 100%;
  block-size: 14.5rem;
}
.serial-status {
  margin: 0 0 0.65rem 0;
  font-size: 0.85rem;
  color: var(--muted);
  font-variant-numeric: tabular-nums;
  min-block-size: 2.8rem;
  contain: layout style;
}
.serial-details {
  border: 1.5px solid var(--border);
  border-radius: 6px;
  background: var(--bg);
}
.serial-details summary {
  cursor: pointer;
  padding: 0.65rem 0.75rem;
  min-block-size: var(--target-size);
  display: flex;
  align-items: center;
  font-weight: 600;
  user-select: none;
}
.serial-details summary:focus-visible {
  outline: 3px solid var(--accent);
  outline-offset: 2px;
}
.serial-log {
  margin: 0;
  padding: 0.65rem 0.75rem;
  border-top: 1.5px solid var(--border);
  background: var(--bg);
  color: var(--text);
  font-family: ui-monospace, "Cascadia Mono", Consolas, monospace;
  font-size: 0.82rem;
  line-height: 1.45;
  block-size: 13.5rem;
  overflow: auto;
  overscroll-behavior: contain;
  white-space: pre;
}
.serial-log:focus-visible {
  outline: 3px solid var(--accent);
  outline-offset: 2px;
}
[hidden] { display: none !important; }
</style>
</head>
<body>
<div class="shell">
  <header class="topbar">
    <div class="topbar-meta">
      <h1>Self-Balancing Robot Kelompok 13</h1>
      <p class="draft-note">Lab B401 Teknik Komputer ITS (v2.9, draft antarmuka tanpa DESIGN.md)</p>
    </div>
    <div class="topbar-actions">
      <button type="button" id="btn-theme" class="btn">Tema Gelap</button>
      <button type="button" id="btn-arm" class="btn btn-danger">Matikan Motor</button>
    </div>
  </header>

  <section id="conn-banner" class="status-banner" data-state="loading" aria-live="polite">
    <p id="conn-text">Memuat telemetri dari ESP32 pada 192.168.4.1...</p>
    <button type="button" id="btn-retry" class="btn" hidden>Sambung Ulang</button>
  </section>

  <main class="workspace">
    <div class="grid-main">
      <section class="panel" aria-labelledby="heading-drive">
        <h2 id="heading-drive">Kemudi Lintasan</h2>
        <div class="dpad" role="group" aria-label="Arah pergerakan robot">
          <button type="button" class="btn drive-btn dpad-forward" data-fwd="1" data-turn="0">Maju</button>
          <button type="button" class="btn drive-btn dpad-left" data-fwd="0" data-turn="-1">Belok Kiri</button>
          <button type="button" class="btn drive-btn dpad-hold" id="btn-brake" data-fwd="0" data-turn="0">Tahan</button>
          <button type="button" class="btn drive-btn dpad-right" data-fwd="0" data-turn="1">Belok Kanan</button>
          <button type="button" class="btn drive-btn dpad-back" data-fwd="-1" data-turn="0">Mundur</button>
        </div>
        <p class="hint">Tahan tombol arah untuk bergerak, lepas untuk kembali menjaga titik seimbang. Di laptop dapat memakai tombol panah atau WASD, serta Spasi untuk memutus arus motor.</p>
      </section>

      <section class="panel" aria-labelledby="heading-telemetry">
        <h2 id="heading-telemetry">Pembacaan Sensor Langsung</h2>
        <p id="telemetry-empty" class="hint">Belum ada sampel sensor yang diterima. Pastikan perangkat ini terhubung ke Wi-Fi <code>Kelompok13-SBR</code>.</p>
        <dl id="telemetry-grid" class="telemetry-list" hidden>
          <div class="metric">
            <dt>Sudut Kalman</dt>
            <dd id="val-pitch">0.00 deg</dd>
          </div>
          <div class="metric">
            <dt>Sudut Raw Accel</dt>
            <dd id="val-raw">0.00 deg</dd>
          </div>
          <div class="metric">
            <dt>Target Sudut</dt>
            <dd id="val-sp">0.00 deg</dd>
          </div>
          <div class="metric">
            <dt>Status Rangka</dt>
            <dd id="val-posture">Siaga</dd>
          </div>
          <div class="metric">
            <dt>PWM Kiri / Kanan</dt>
            <dd id="val-pwm">0 / 0</dd>
          </div>
          <div class="metric">
            <dt>Encoder Kiri / Kanan</dt>
            <dd id="val-enc">0 / 0</dd>
          </div>
        </dl>
      </section>

      <section class="panel panel-tuning" aria-labelledby="heading-tuning">
        <h2 id="heading-tuning">Penyetelan Parameter PID</h2>
        <form id="form-tune" class="slider-group">
          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-kp">Kp (Respon Kemiringan)</label>
              <span id="lbl-kp">18.0</span>
            </div>
            <input type="range" id="sl-kp" min="0" max="120" step="0.5" value="18.0">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-kd">Kd (Peredam Kecepatan Jatuh)</label>
              <span id="lbl-kd">0.65</span>
            </div>
            <input type="range" id="sl-kd" min="0" max="10" step="0.05" value="0.65">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-ki">Ki (Koreksi Error Statis)</label>
              <span id="lbl-ki">0.80</span>
            </div>
            <input type="range" id="sl-ki" min="0" max="40" step="0.2" value="0.80">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-vkp">Rem Anti-Meluncur (Drift / Encoder)</label>
              <span id="lbl-vkp">0.015</span>
            </div>
            <input type="range" id="sl-vkp" min="0" max="0.08" step="0.002" value="0.015">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-sp">Setpoint Alami (derajat)</label>
              <span id="lbl-sp">0.00</span>
            </div>
            <input type="range" id="sl-sp" min="-8" max="8" step="0.02" value="0.00">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-dz">Kompensasi Deadzone PWM</label>
              <span id="lbl-dz">28</span>
            </div>
            <input type="range" id="sl-dz" min="0" max="90" step="1" value="28">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-mpwm">Batas Maksimum PWM</label>
              <span id="lbl-mpwm">255</span>
            </div>
            <input type="range" id="sl-mpwm" min="60" max="255" step="5" value="255">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-drv">Kecepatan Maju / Mundur (PWM)</label>
              <span id="lbl-drv">45</span>
            </div>
            <input type="range" id="sl-drv" min="10" max="120" step="5" value="45">
          </div>

          <div class="tuning-actions">
            <button type="submit" class="btn btn-primary">Simpan Permanen ke Flash ESP32</button>
            <button type="button" id="btn-zero-enc" class="btn">Nolkan Titik Encoder</button>
          </div>
          <p id="tune-feedback" class="hint" aria-live="polite"></p>
        </form>
      </section>

      <section class="panel panel-serial" aria-labelledby="heading-serial">
        <div class="serial-head">
          <h2 id="heading-serial">Serial Plotter &amp; Monitor (Wi-Fi)</h2>
          <div class="serial-actions">
            <button type="button" id="btn-plot-scale" class="btn">Skala: +/-15 deg</button>
            <button type="button" id="btn-plot-pause" class="btn">Jeda</button>
            <button type="button" id="btn-plot-clear" class="btn">Bersihkan</button>
            <button type="button" id="btn-plot-csv" class="btn">Unduh CSV</button>
          </div>
        </div>
        <p id="serial-status" class="serial-status">Belum ada sampel masuk. Hubungkan Wi-Fi ke Kelompok13-SBR untuk merekam grafik dan log.</p>
        <div class="serial-grid">
          <div class="serial-col">
            <div class="trace-bar" role="group" aria-label="Pilih kurva grafik">
              <label class="trace-toggle"><input type="checkbox" id="tr-kalman" checked><span class="swatch" style="background:var(--c-kalman)"></span>Kalman (deg)</label>
              <label class="trace-toggle"><input type="checkbox" id="tr-raw" checked><span class="swatch" style="background:var(--c-raw)"></span>Raw (deg)</label>
              <label class="trace-toggle"><input type="checkbox" id="tr-sp" checked><span class="swatch" style="background:var(--c-sp)"></span>Setpoint</label>
              <label class="trace-toggle"><input type="checkbox" id="tr-pwm" checked><span class="swatch" style="background:var(--c-pwm)"></span>PWM / 10</label>
            </div>
            <div class="plot-wrap">
              <canvas id="plot-canvas" class="plot-canvas" aria-label="Grafik sudut Kalman, Raw, Setpoint, dan PWM secara langsung"></canvas>
            </div>
          </div>
          <div class="serial-col">
            <details id="serial-details" class="serial-details">
              <summary>Log Serial Monitor (terbaru di atas)</summary>
              <pre id="serial-log" class="serial-log" aria-label="Log pembacaan serial langsung">Menunggu data dari 192.168.4.1...</pre>
            </details>
          </div>
        </div>
      </section>
    </div>
  </main>
</div>

<script>
(function() {
  const root = document.documentElement;
  const btnTheme = document.getElementById('btn-theme');
  const btnArm = document.getElementById('btn-arm');
  const btnRetry = document.getElementById('btn-retry');
  const connBanner = document.getElementById('conn-banner');
  const connText = document.getElementById('conn-text');
  const telemetryEmpty = document.getElementById('telemetry-empty');
  const telemetryGrid = document.getElementById('telemetry-grid');
  const tuneFeedback = document.getElementById('tune-feedback');

  let isArmed = true;
  let syncedInitialParams = false;
  let activeFwd = 0;
  let activeTurn = 0;
  let driveTimer = null;

  function applyTheme(theme) {
    root.setAttribute('data-theme', theme);
    btnTheme.textContent = (theme === 'dark') ? 'Tema Terang' : 'Tema Gelap';
    try { localStorage.setItem('sbr_theme', theme); } catch (_) {}
  }
  const savedTheme = (function() {
    try { return localStorage.getItem('sbr_theme'); } catch (_) { return null; }
  })();
  if (savedTheme === 'dark' || savedTheme === 'light') {
    applyTheme(savedTheme);
  } else if (window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches) {
    applyTheme('dark');
  }
  btnTheme.addEventListener('click', function() {
    applyTheme(root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
    if (typeof drawPlot === 'function') drawPlot();
  });

  const sliders = [
    { id: 'sl-kp',   lbl: 'lbl-kp',   key: 'kp',   digits: 1, unit: '' },
    { id: 'sl-kd',   lbl: 'lbl-kd',   key: 'kd',   digits: 2, unit: '' },
    { id: 'sl-ki',   lbl: 'lbl-ki',   key: 'ki',   digits: 2, unit: '' },
    { id: 'sl-vkp',  lbl: 'lbl-vkp',  key: 'vkp',  digits: 3, unit: '' },
    { id: 'sl-sp',   lbl: 'lbl-sp',   key: 'sp',   digits: 2, unit: ' deg' },
    { id: 'sl-dz',   lbl: 'lbl-dz',   key: 'dz',   digits: 0, unit: ' PWM' },
    { id: 'sl-mpwm', lbl: 'lbl-mpwm', key: 'mpwm', digits: 0, unit: ' PWM' },
    { id: 'sl-drv',  lbl: 'lbl-drv',  key: 'drv',  digits: 0, unit: ' PWM' }
  ];

  function syncSliderVisual(el, lblEl, digits, unit) {
    const min = parseFloat(el.min || '0');
    const max = parseFloat(el.max || '100');
    const val = parseFloat(el.value || '0');
    const pct = ((val - min) / (max - min)) * 100;
    el.style.setProperty('--prog', pct.toFixed(1) + '%');
    const text = val.toFixed(digits);
    lblEl.textContent = text;
    el.setAttribute('aria-valuetext', text + unit);
  }

  let tuneDebounce = null;
  function pushTuneLive(saveToFlash) {
    const params = new URLSearchParams();
    sliders.forEach(function(s) {
      params.set(s.key, document.getElementById(s.id).value);
    });
    if (saveToFlash) params.set('save', '1');
    fetch('/api/tune', { method: 'POST', body: params })
      .then(function(r) {
        if (!r.ok) throw new Error('HTTP ' + r.status);
        if (saveToFlash) {
          tuneFeedback.textContent = 'Parameter berhasil disimpan ke memori NVS ESP32.';
        } else {
          tuneFeedback.textContent = 'Parameter aktif diperbarui ke loop kontrol.';
        }
      })
      .catch(function() {
        tuneFeedback.textContent = 'Gagal mengirim parameter. Periksa sambungan Wi-Fi robot.';
      });
  }

  sliders.forEach(function(s) {
    const el = document.getElementById(s.id);
    const lblEl = document.getElementById(s.lbl);
    syncSliderVisual(el, lblEl, s.digits, s.unit);
    el.addEventListener('input', function() {
      syncSliderVisual(el, lblEl, s.digits, s.unit);
      clearTimeout(tuneDebounce);
      tuneDebounce = setTimeout(function() { pushTuneLive(false); }, 90);
    });
  });

  document.getElementById('form-tune').addEventListener('submit', function(ev) {
    ev.preventDefault();
    pushTuneLive(true);
  });

  function sendDrive(fwd, turn) {
    const p = new URLSearchParams();
    p.set('fwd', String(fwd));
    p.set('turn', String(turn));
    fetch('/api/drive', { method: 'POST', body: p, keepalive: true }).catch(function() {});
  }

  function startHoldDrive(fwd, turn, btn) {
    activeFwd = fwd;
    activeTurn = turn;
    document.querySelectorAll('.drive-btn').forEach(function(b) {
      b.setAttribute('data-pressed', b === btn ? 'true' : 'false');
    });
    sendDrive(activeFwd, activeTurn);
    clearInterval(driveTimer);
    if (fwd !== 0 || turn !== 0) {
      driveTimer = setInterval(function() { sendDrive(activeFwd, activeTurn); }, 180);
    }
  }

  function stopHoldDrive() {
    activeFwd = 0;
    activeTurn = 0;
    clearInterval(driveTimer);
    driveTimer = null;
    document.querySelectorAll('.drive-btn').forEach(function(b) {
      b.setAttribute('data-pressed', 'false');
    });
    sendDrive(0, 0);
  }

  document.querySelectorAll('.drive-btn').forEach(function(btn) {
    const fwd = parseFloat(btn.getAttribute('data-fwd') || '0');
    const turn = parseFloat(btn.getAttribute('data-turn') || '0');
    btn.addEventListener('pointerdown', function(ev) {
      ev.preventDefault();
      btn.setPointerCapture(ev.pointerId);
      startHoldDrive(fwd, turn, btn);
    });
    btn.addEventListener('pointerup', stopHoldDrive);
    btn.addEventListener('pointercancel', stopHoldDrive);
    btn.addEventListener('click', function(ev) {
      if (ev.detail === 0) {
        sendDrive(fwd, turn);
        setTimeout(stopHoldDrive, 260);
      }
    });
  });

  const heldKeys = new Set();
  function updateKeyboardDrive() {
    let f = 0, t = 0;
    if (heldKeys.has('ArrowUp') || heldKeys.has('KeyW')) f += 1;
    if (heldKeys.has('ArrowDown') || heldKeys.has('KeyS')) f -= 1;
    if (heldKeys.has('ArrowLeft') || heldKeys.has('KeyA')) t -= 1;
    if (heldKeys.has('ArrowRight') || heldKeys.has('KeyD')) t += 1;
    if (f === 0 && t === 0) {
      stopHoldDrive();
    } else if (f !== activeFwd || t !== activeTurn) {
      startHoldDrive(f, t, null);
    }
  }

  window.addEventListener('keydown', function(ev) {
    if (ev.target && ev.target.tagName === 'INPUT') return;
    if (ev.code === 'Space') {
      ev.preventDefault();
      toggleArm(false);
      return;
    }
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'KeyW', 'KeyA', 'KeyS', 'KeyD'].includes(ev.code)) {
      ev.preventDefault();
      heldKeys.add(ev.code);
      updateKeyboardDrive();
    }
  });
  window.addEventListener('keyup', function(ev) {
    if (heldKeys.delete(ev.code)) {
      updateKeyboardDrive();
    }
  });
  window.addEventListener('blur', function() {
    heldKeys.clear();
    stopHoldDrive();
  });

  let lastArmedUi = null;
  function updateArmButton() {
    if (lastArmedUi === isArmed) return;
    lastArmedUi = isArmed;
    if (isArmed) {
      btnArm.textContent = 'Matikan Motor';
      btnArm.className = 'btn btn-danger';
    } else {
      btnArm.textContent = 'Aktifkan Motor';
      btnArm.className = 'btn btn-primary';
    }
  }

  function toggleArm(nextArmed) {
    const p = new URLSearchParams();
    p.set('arm', nextArmed ? '1' : '0');
    fetch('/api/arm', { method: 'POST', body: p })
      .then(function(r) { return r.json(); })
      .then(function(d) {
        isArmed = !!d.armed;
        updateArmButton();
      })
      .catch(function() {});
  }

  btnArm.addEventListener('click', function() {
    toggleArm(!isArmed);
  });

  document.getElementById('btn-zero-enc').addEventListener('click', function() {
    const p = new URLSearchParams();
    p.set('reset_enc', '1');
    fetch('/api/arm', { method: 'POST', body: p }).then(function() {
      tuneFeedback.textContent = 'Titik acuan encoder di-reset ke nol.';
    }).catch(function() {});
  });

  const plotCanvas = document.getElementById('plot-canvas');
  const plotCtx = plotCanvas.getContext('2d');
  const serialDetails = document.getElementById('serial-details');
  const serialLog = document.getElementById('serial-log');
  const serialStatus = document.getElementById('serial-status');
  const btnPlotScale = document.getElementById('btn-plot-scale');
  const btnPlotPause = document.getElementById('btn-plot-pause');
  const btnPlotClear = document.getElementById('btn-plot-clear');
  const btnPlotCsv = document.getElementById('btn-plot-csv');
  const trKalman = document.getElementById('tr-kalman');
  const trRaw = document.getElementById('tr-raw');
  const trSp = document.getElementById('tr-sp');
  const trPwm = document.getElementById('tr-pwm');

  const MAX_SAMPLES = 150;
  const MAX_LOG_LINES = 20;
  let samples = [];
  let logLines = [];
  let plotPaused = false;
  let plotRange = 15;
  let sampleStartMs = 0;
  let lastLogPaintMs = 0;

  function drawPlot() {
    if (!plotCtx) return;
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const w = Math.max(240, plotCanvas.clientWidth || 300);
    const h = Math.max(160, plotCanvas.clientHeight || 220);
    if (plotCanvas.width !== Math.round(w * dpr) || plotCanvas.height !== Math.round(h * dpr)) {
      plotCanvas.width = Math.round(w * dpr);
      plotCanvas.height = Math.round(h * dpr);
    }
    plotCtx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const cs = getComputedStyle(root);
    const bg = cs.getPropertyValue('--surface').trim() || '#FFFFFF';
    const border = cs.getPropertyValue('--border').trim() || '#5C6470';
    const muted = cs.getPropertyValue('--muted').trim() || '#3D4652';
    const cKalman = cs.getPropertyValue('--c-kalman').trim() || '#0B57D0';
    const cRaw = cs.getPropertyValue('--c-raw').trim() || '#9A3412';
    const cSp = cs.getPropertyValue('--c-sp').trim() || '#116329';
    const cPwm = cs.getPropertyValue('--c-pwm').trim() || '#B3261E';

    plotCtx.fillStyle = bg;
    plotCtx.fillRect(0, 0, w, h);

    const padL = 38, padR = 10, padT = 12, padB = 18;
    const pw = w - padL - padR;
    const ph = h - padT - padB;
    const yRange = plotRange;
    const ticks = (yRange === 15) ? [-15, -10, -5, 0, 5, 10, 15] : [-30, -15, 0, 15, 30];

    function toY(v) {
      const clamped = Math.max(-yRange, Math.min(yRange, v));
      return padT + ((yRange - clamped) / (2 * yRange)) * ph;
    }

    plotCtx.font = '11px ui-monospace, Consolas, monospace';
    plotCtx.textAlign = 'right';
    plotCtx.textBaseline = 'middle';
    ticks.forEach(function(tick) {
      const y = Math.round(toY(tick)) + 0.5;
      plotCtx.strokeStyle = border;
      plotCtx.globalAlpha = (tick === 0) ? 0.65 : 0.25;
      plotCtx.lineWidth = (tick === 0) ? 1.5 : 1;
      plotCtx.beginPath();
      plotCtx.moveTo(padL, y);
      plotCtx.lineTo(w - padR, y);
      plotCtx.stroke();
      plotCtx.globalAlpha = 1;
      plotCtx.fillStyle = muted;
      plotCtx.fillText((tick > 0 ? '+' : '') + tick, padL - 5, y);
    });

    if (samples.length < 2) {
      plotCtx.fillStyle = muted;
      plotCtx.textAlign = 'center';
      plotCtx.fillText('Menunggu minimal 2 sampel...', padL + pw / 2, padT + ph / 2);
      return;
    }

    function drawSeries(key, color, dash, width) {
      plotCtx.save();
      plotCtx.strokeStyle = color;
      plotCtx.lineWidth = width;
      plotCtx.setLineDash(dash);
      plotCtx.beginPath();
      const n = samples.length;
      const denom = Math.max(1, MAX_SAMPLES - 1);
      const xOff = MAX_SAMPLES - n;
      for (let i = 0; i < n; i++) {
        const x = padL + ((xOff + i) / denom) * pw;
        const y = toY(samples[i][key]);
        if (i === 0) plotCtx.moveTo(x, y);
        else plotCtx.lineTo(x, y);
      }
      plotCtx.stroke();
      plotCtx.restore();
    }

    if (trRaw.checked) drawSeries('raw', cRaw, [4, 3], 1.5);
    if (trSp.checked) drawSeries('sp', cSp, [2, 2], 1.75);
    if (trPwm.checked) drawSeries('pwm10', cPwm, [], 1.5);
    if (trKalman.checked) drawSeries('pitch', cKalman, [], 2.2);
  }

  function pushTelemetrySample(d) {
    if (plotPaused) return;
    const now = Date.now();
    if (!sampleStartMs) sampleStartMs = now;
    const tSec = ((now - sampleStartMs) / 1000).toFixed(1);
    const pitch = Number(d.pitch);
    const raw = Number(d.raw);
    const sp = Number(d.sp);
    const pwmL = Number(d.pwmL);
    const pwmR = Number(d.pwmR);
    const pwmAvg = (pwmL + pwmR) / 2;

    samples.push({ t: tSec, raw: raw, pitch: pitch, sp: sp, pwmL: pwmL, pwmR: pwmR, pwm10: pwmAvg / 10 });
    if (samples.length > MAX_SAMPLES) samples.shift();

    const err = pitch - sp;
    const line = '[' + tSec.padStart(5, ' ') + 's] Raw:' + raw.toFixed(2)
      + ' Kalman:' + pitch.toFixed(2)
      + ' SP:' + sp.toFixed(2)
      + ' Err:' + (err >= 0 ? '+' : '') + err.toFixed(2)
      + ' PWM:' + pwmL + '/' + pwmR;
    logLines.unshift(line);
    if (logLines.length > MAX_LOG_LINES) logLines.pop();

    if (serialDetails.open && serialLog.scrollTop <= 4 && (now - lastLogPaintMs >= 500)) {
      lastLogPaintMs = now;
      serialLog.textContent = logLines.join('\n');
    }
    serialStatus.textContent = 'Kalman: ' + pitch.toFixed(2) + ' deg | Target: ' + sp.toFixed(2)
      + ' deg | Error: ' + (err >= 0 ? '+' : '') + err.toFixed(2)
      + ' deg | PWM: ' + pwmL + '/' + pwmR;
    drawPlot();
  }

  serialDetails.addEventListener('toggle', function() {
    if (serialDetails.open && logLines.length) {
      serialLog.textContent = logLines.join('\n');
    }
  });
  serialLog.addEventListener('scroll', function() {
    if (serialDetails.open && serialLog.scrollTop <= 4 && logLines.length) {
      serialLog.textContent = logLines.join('\n');
    }
  });

  [trKalman, trRaw, trSp, trPwm].forEach(function(cb) {
    cb.addEventListener('change', drawPlot);
  });
  window.addEventListener('resize', drawPlot);

  btnPlotScale.addEventListener('click', function() {
    plotRange = (plotRange === 15) ? 35 : 15;
    btnPlotScale.textContent = 'Skala: +/-' + plotRange + ' deg';
    drawPlot();
  });

  btnPlotPause.addEventListener('click', function() {
    plotPaused = !plotPaused;
    btnPlotPause.textContent = plotPaused ? 'Lanjut' : 'Jeda';
    serialStatus.textContent = plotPaused
      ? 'Plotter dan monitor dijeda (' + samples.length + ' sampel tersimpan).'
      : 'Melanjutkan perekaman telemetri langsung...';
  });

  btnPlotClear.addEventListener('click', function() {
    samples = [];
    logLines = [];
    sampleStartMs = 0;
    serialLog.textContent = 'Log dibersihkan. Menunggu sampel berikutnya...';
    serialStatus.textContent = 'Grafik dan log dibersihkan.';
    drawPlot();
  });

  btnPlotCsv.addEventListener('click', function() {
    if (!samples.length) {
      serialStatus.textContent = 'Belum ada sampel untuk diunduh ke CSV.';
      return;
    }
    const rows = ['time_s,raw_deg,kalman_deg,setpoint_deg,pwm_l,pwm_r'];
    samples.forEach(function(s) {
      rows.push([s.t, s.raw.toFixed(2), s.pitch.toFixed(2), s.sp.toFixed(2), s.pwmL, s.pwmR].join(','));
    });
    const blob = new Blob([rows.join('\n')], { type: 'text/csv;charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'telemetri_kelompok13.csv';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    setTimeout(function() { URL.revokeObjectURL(url); }, 1000);
    serialStatus.textContent = 'Berhasil mengunduh ' + samples.length + ' sampel ke telemetri_kelompok13.csv.';
  });

  drawPlot();

  let pollTimer = null;
  let lastConnState = '';
  let pollFailCount = 0;
  function scheduleNextPoll(ms) {
    clearTimeout(pollTimer);
    pollTimer = setTimeout(pollState, ms);
  }

  function pollState() {
    clearTimeout(pollTimer);
    fetch('/api/state', { cache: 'no-store' })
      .then(function(r) {
        if (!r.ok) throw new Error('HTTP ' + r.status);
        return r.json();
      })
      .then(function(d) {
        pollFailCount = 0;
        if (lastConnState !== 'ok') {
          lastConnState = 'ok';
          connBanner.setAttribute('data-state', 'ok');
          connText.textContent = 'Terhubung ke ESP32 (' + (location.host || '192.168.4.1') + '). Loop kendali 200 Hz aktif.';
          btnRetry.hidden = true;
          telemetryEmpty.hidden = true;
          telemetryGrid.hidden = false;
        }

        document.getElementById('val-pitch').textContent = Number(d.pitch).toFixed(2) + ' deg';
        document.getElementById('val-raw').textContent = Number(d.raw).toFixed(2) + ' deg';
        document.getElementById('val-sp').textContent = Number(d.sp).toFixed(2) + ' deg';
        document.getElementById('val-pwm').textContent = d.pwmL + ' / ' + d.pwmR;
        document.getElementById('val-enc').textContent = d.encL + ' / ' + d.encR;

        isArmed = !!d.armed;
        updateArmButton();
        document.getElementById('val-posture').textContent = !isArmed
          ? 'Nonaktif'
          : (d.fallen ? 'Cutoff >40 deg' : 'Seimbang');

        if (!syncedInitialParams) {
          syncedInitialParams = true;
          const map = { kp: d.kp, kd: d.kd, ki: d.ki, vkp: d.vkp, sp: d.baseSp, dz: d.dz, mpwm: d.mpwm, drv: d.drv };
          sliders.forEach(function(s) {
            if (map[s.key] !== undefined) {
              const el = document.getElementById(s.id);
              el.value = map[s.key];
              syncSliderVisual(el, document.getElementById(s.lbl), s.digits, s.unit);
            }
          });
        }

        pushTelemetrySample(d);
        scheduleNextPoll(140);
      })
      .catch(function() {
        pollFailCount++;
        if (pollFailCount >= 3 && lastConnState !== 'error') {
          lastConnState = 'error';
          connBanner.setAttribute('data-state', 'error');
          connText.textContent = 'Koneksi terputus dari ' + (location.host || '192.168.4.1') + '. Periksa Wi-Fi perangkat dan daya robot.';
          btnRetry.hidden = false;
        }
        scheduleNextPoll(500);
      });
  }

  btnRetry.addEventListener('click', pollState);
  pollState();
})();
</script>
</body>
</html>
)rawliteral";

class WebRemoteServer {
public:
    void begin(SharedRobotState* state, portMUX_TYPE* mux) {
        state_ = state;
        mux_ = mux;

        prefs_.begin("sbr13", true);
        portENTER_CRITICAL(mux_);
        state_->kp = prefs_.getFloat("kp", DEFAULT_KP);
        state_->ki = prefs_.getFloat("ki", DEFAULT_KI);
        state_->kd = prefs_.getFloat("kd", DEFAULT_KD);
        state_->velKp = prefs_.getFloat("vkp", DEFAULT_VEL_KP);
        state_->baseSetpointDeg = prefs_.getFloat("sp", DEFAULT_BASE_SETPOINT_DEG);
        state_->pwmDeadzone = prefs_.getInt("dz", DEFAULT_PWM_DEADZONE);
        state_->maxPwm = constrain(prefs_.getInt("mpwm", DEFAULT_MAX_PWM), 60, MOTOR_PWM_MAX);
        state_->drivePwm = constrain(prefs_.getInt("drv", DEFAULT_DRIVE_PWM), 10, 120);
        portEXIT_CRITICAL(mux_);
        prefs_.end();

        bool connectedSta = false;
        if (WIFI_STA_SSID[0] != '\0') {
            WiFi.mode(WIFI_STA);
            WiFi.setHostname(WIFI_MDNS_HOST);
            WiFi.begin(WIFI_STA_SSID, WIFI_STA_PASS);
            Serial.printf("Menghubungkan ke Wi-Fi lokal '%s'...", WIFI_STA_SSID);
            uint32_t startMs = millis();
            while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 8000) {
                delay(250);
                Serial.print(".");
            }
            Serial.println();
            if (WiFi.status() == WL_CONNECTED) {
                connectedSta = true;
                WiFi.setSleep(false);
                if (MDNS.begin(WIFI_MDNS_HOST)) {
                    MDNS.addService("http", "tcp", 80);
                }
                Serial.printf(
                    "Wi-Fi STA terhubung! Buka http://%s atau http://%s.local\n",
                    WiFi.localIP().toString().c_str(),
                    WIFI_MDNS_HOST
                );
            } else {
                Serial.println("Gagal konek Wi-Fi lokal (timeout 8 dtk), beralih ke mode AP cadangan...");
                WiFi.disconnect(true);
            }
        }

        if (!connectedSta) {
            WiFi.mode(WIFI_AP);
            WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS, 6, 0, 4);
            WiFi.setSleep(false);
            Serial.printf("Wi-Fi AP aktif: SSID=%s | Buka http://192.168.4.1\n", WIFI_AP_SSID);
        }

        server_.on("/", HTTP_GET, [this]() {
            server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
            server_.sendHeader("Pragma", "no-cache");
            server_.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
        });

        server_.on("/api/state", HTTP_GET, [this]() { handleState(); });
        server_.on("/api/drive", HTTP_POST, [this]() { handleDrive(); });
        server_.on("/api/tune", HTTP_POST, [this]() { handleTune(); });
        server_.on("/api/arm", HTTP_POST, [this]() { handleArm(); });

        server_.begin();
    }

    void handleClient() {
        server_.handleClient();
    }

private:
    void handleState() {
        SharedRobotState snap{};
        portENTER_CRITICAL(mux_);
        snap = *state_;
        portEXIT_CRITICAL(mux_);

        char buf[384];
        snprintf(
            buf,
            sizeof(buf),
            "{\"pitch\":%.2f,\"raw\":%.2f,\"sp\":%.2f,\"pwmL\":%d,\"pwmR\":%d,"
            "\"encL\":%ld,\"encR\":%ld,\"fallen\":%s,\"armed\":%s,"
            "\"kp\":%.2f,\"ki\":%.2f,\"kd\":%.2f,\"vkp\":%.4f,\"baseSp\":%.2f,\"dz\":%d,\"mpwm\":%d,\"drv\":%d}",
            snap.pitchDeg,
            snap.rawPitchDeg,
            snap.effectiveSetpointDeg,
            snap.pwmLeft,
            snap.pwmRight,
            static_cast<long>(snap.encLeft),
            static_cast<long>(snap.encRight),
            snap.fallen ? "true" : "false",
            snap.armed ? "true" : "false",
            snap.kp,
            snap.ki,
            snap.kd,
            snap.velKp,
            snap.baseSetpointDeg,
            snap.pwmDeadzone,
            snap.maxPwm,
            snap.drivePwm
        );
        server_.send(200, "application/json", buf);
    }

    void handleDrive() {
        float fwd = server_.hasArg("fwd") ? server_.arg("fwd").toFloat() : 0.0f;
        float turn = server_.hasArg("turn") ? server_.arg("turn").toFloat() : 0.0f;
        fwd = constrain(fwd, -1.0f, 1.0f);
        turn = constrain(turn, -1.0f, 1.0f);

        uint32_t now = millis();
        portENTER_CRITICAL(mux_);
        state_->cmdForward = fwd;
        state_->cmdTurn = turn;
        state_->lastDriveCmdMs = now;
        portEXIT_CRITICAL(mux_);

        server_.send(200, "application/json", "{\"ok\":true}");
    }

    void handleTune() {
        float kp, ki, kd, vkp, sp;
        int dz, mpwm, drv;
        portENTER_CRITICAL(mux_);
        if (server_.hasArg("kp")) state_->kp = constrain(server_.arg("kp").toFloat(), 0.0f, 120.0f);
        if (server_.hasArg("ki")) state_->ki = constrain(server_.arg("ki").toFloat(), 0.0f, 40.0f);
        if (server_.hasArg("kd")) state_->kd = constrain(server_.arg("kd").toFloat(), 0.0f, 15.0f);
        if (server_.hasArg("vkp")) state_->velKp = constrain(server_.arg("vkp").toFloat(), 0.0f, 0.25f);
        if (server_.hasArg("sp")) state_->baseSetpointDeg = constrain(server_.arg("sp").toFloat(), -12.0f, 12.0f);
        if (server_.hasArg("dz")) state_->pwmDeadzone = constrain(server_.arg("dz").toInt(), 0, 120);
        if (server_.hasArg("mpwm")) state_->maxPwm = constrain(server_.arg("mpwm").toInt(), 60, MOTOR_PWM_MAX);
        if (server_.hasArg("drv")) state_->drivePwm = constrain(server_.arg("drv").toInt(), 10, 120);
        kp = state_->kp;
        ki = state_->ki;
        kd = state_->kd;
        vkp = state_->velKp;
        sp = state_->baseSetpointDeg;
        dz = state_->pwmDeadzone;
        mpwm = state_->maxPwm;
        drv = state_->drivePwm;
        portEXIT_CRITICAL(mux_);

        if (server_.hasArg("save") && server_.arg("save") == "1") {
            prefs_.begin("sbr13", false);
            prefs_.putFloat("kp", kp);
            prefs_.putFloat("ki", ki);
            prefs_.putFloat("kd", kd);
            prefs_.putFloat("vkp", vkp);
            prefs_.putFloat("sp", sp);
            prefs_.putInt("dz", dz);
            prefs_.putInt("mpwm", mpwm);
            prefs_.putInt("drv", drv);
            prefs_.end();
        }
        server_.send(200, "application/json", "{\"ok\":true}");
    }

    void handleArm() {
        bool armedNow = true;
        portENTER_CRITICAL(mux_);
        if (server_.hasArg("arm")) {
            state_->armed = (server_.arg("arm") == "1");
            state_->requestResetIntegrators = true;
        }
        if (server_.hasArg("reset_enc")) {
            state_->requestResetIntegrators = true;
        }
        armedNow = state_->armed;
        portEXIT_CRITICAL(mux_);

        server_.send(200, "application/json", armedNow ? "{\"armed\":true}" : "{\"armed\":false}");
    }

    WebServer server_{80};
    Preferences prefs_;
    SharedRobotState* state_ = nullptr;
    portMUX_TYPE* mux_ = nullptr;
};
