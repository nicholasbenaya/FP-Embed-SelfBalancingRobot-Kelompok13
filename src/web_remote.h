#pragma once
#include <Arduino.h>
#include <WiFi.h>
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
}
*, *::before, *::after { box-sizing: border-box; }
body {
  margin: 0;
  padding: max(0.75rem, env(safe-area-inset-top, 0px))
           max(0.75rem, env(safe-area-inset-right, 0px))
           max(1.25rem, env(safe-area-inset-bottom, 0px))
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
  font-size: 1.2rem;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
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
[hidden] { display: none !important; }
</style>
</head>
<body>
<div class="shell">
  <header class="topbar">
    <div class="topbar-meta">
      <h1>Self-Balancing Robot Kelompok 13</h1>
      <p class="draft-note">Lab B401 Teknik Komputer ITS (Draft antarmuka tanpa DESIGN.md)</p>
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
            <input type="range" id="sl-kp" min="0" max="60" step="0.5" value="18.0">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-kd">Kd (Peredam Kecepatan Jatuh)</label>
              <span id="lbl-kd">0.65</span>
            </div>
            <input type="range" id="sl-kd" min="0" max="4" step="0.05" value="0.65">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-ki">Ki (Koreksi Error Statis)</label>
              <span id="lbl-ki">0.80</span>
            </div>
            <input type="range" id="sl-ki" min="0" max="15" step="0.1" value="0.80">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-vkp">Kp Encoder (Kunci Titik Diam)</label>
              <span id="lbl-vkp">0.015</span>
            </div>
            <input type="range" id="sl-vkp" min="0" max="0.08" step="0.002" value="0.015">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-sp">Setpoint Alami (derajat)</label>
              <span id="lbl-sp">0.0</span>
            </div>
            <input type="range" id="sl-sp" min="-8" max="8" step="0.1" value="0.0">
          </div>

          <div class="slider-row">
            <div class="slider-head">
              <label for="sl-dz">Kompensasi Deadzone PWM</label>
              <span id="lbl-dz">28</span>
            </div>
            <input type="range" id="sl-dz" min="0" max="90" step="1" value="28">
          </div>

          <div class="tuning-actions">
            <button type="submit" class="btn btn-primary">Simpan Permanen ke Flash ESP32</button>
            <button type="button" id="btn-zero-enc" class="btn">Nolkan Titik Encoder</button>
          </div>
          <p id="tune-feedback" class="hint" aria-live="polite"></p>
        </form>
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
  });

  const sliders = [
    { id: 'sl-kp',  lbl: 'lbl-kp',  key: 'kp',  digits: 1, unit: '' },
    { id: 'sl-kd',  lbl: 'lbl-kd',  key: 'kd',  digits: 2, unit: '' },
    { id: 'sl-ki',  lbl: 'lbl-ki',  key: 'ki',  digits: 2, unit: '' },
    { id: 'sl-vkp', lbl: 'lbl-vkp', key: 'vkp', digits: 3, unit: '' },
    { id: 'sl-sp',  lbl: 'lbl-sp',  key: 'sp',  digits: 1, unit: ' deg' },
    { id: 'sl-dz',  lbl: 'lbl-dz',  key: 'dz',  digits: 0, unit: ' PWM' }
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

  function updateArmButton() {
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

  function pollState() {
    fetch('/api/state', { cache: 'no-store' })
      .then(function(r) {
        if (!r.ok) throw new Error('HTTP ' + r.status);
        return r.json();
      })
      .then(function(d) {
        connBanner.setAttribute('data-state', 'ok');
        connText.textContent = 'Terhubung ke ESP32 (192.168.4.1). Loop kendali 200 Hz aktif.';
        btnRetry.hidden = true;
        telemetryEmpty.hidden = true;
        telemetryGrid.hidden = false;

        document.getElementById('val-pitch').textContent = Number(d.pitch).toFixed(2) + ' deg';
        document.getElementById('val-raw').textContent = Number(d.raw).toFixed(2) + ' deg';
        document.getElementById('val-sp').textContent = Number(d.sp).toFixed(2) + ' deg';
        document.getElementById('val-pwm').textContent = d.pwmL + ' / ' + d.pwmR;
        document.getElementById('val-enc').textContent = d.encL + ' / ' + d.encR;

        isArmed = !!d.armed;
        updateArmButton();
        document.getElementById('val-posture').textContent = !isArmed
          ? 'Motor Nonaktif'
          : (d.fallen ? 'Cutoff Jatuh (>40 deg)' : 'Menjaga Seimbang');

        if (!syncedInitialParams) {
          syncedInitialParams = true;
          const map = { kp: d.kp, kd: d.kd, ki: d.ki, vkp: d.vkp, sp: d.baseSp, dz: d.dz };
          sliders.forEach(function(s) {
            if (map[s.key] !== undefined) {
              const el = document.getElementById(s.id);
              el.value = map[s.key];
              syncSliderVisual(el, document.getElementById(s.lbl), s.digits, s.unit);
            }
          });
        }
      })
      .catch(function() {
        connBanner.setAttribute('data-state', 'error');
        connText.textContent = 'Koneksi terputus dari 192.168.4.1. Pastikan Wi-Fi HP terhubung ke Kelompok13-SBR.';
        btnRetry.hidden = false;
      });
  }

  btnRetry.addEventListener('click', pollState);
  pollState();
  setInterval(pollState, 220);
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
        portEXIT_CRITICAL(mux_);
        prefs_.end();

        WiFi.mode(WIFI_AP);
        WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS, 6, 0, 4);
        WiFi.setSleep(false);

        server_.on("/", HTTP_GET, [this]() {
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

        char buf[320];
        snprintf(
            buf,
            sizeof(buf),
            "{\"pitch\":%.2f,\"raw\":%.2f,\"sp\":%.2f,\"pwmL\":%d,\"pwmR\":%d,"
            "\"encL\":%ld,\"encR\":%ld,\"fallen\":%s,\"armed\":%s,"
            "\"kp\":%.2f,\"ki\":%.2f,\"kd\":%.2f,\"vkp\":%.4f,\"baseSp\":%.2f,\"dz\":%d}",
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
            snap.pwmDeadzone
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
        int dz;
        portENTER_CRITICAL(mux_);
        if (server_.hasArg("kp")) state_->kp = constrain(server_.arg("kp").toFloat(), 0.0f, 120.0f);
        if (server_.hasArg("ki")) state_->ki = constrain(server_.arg("ki").toFloat(), 0.0f, 40.0f);
        if (server_.hasArg("kd")) state_->kd = constrain(server_.arg("kd").toFloat(), 0.0f, 15.0f);
        if (server_.hasArg("vkp")) state_->velKp = constrain(server_.arg("vkp").toFloat(), 0.0f, 0.25f);
        if (server_.hasArg("sp")) state_->baseSetpointDeg = constrain(server_.arg("sp").toFloat(), -12.0f, 12.0f);
        if (server_.hasArg("dz")) state_->pwmDeadzone = constrain(server_.arg("dz").toInt(), 0, 120);
        kp = state_->kp;
        ki = state_->ki;
        kd = state_->kd;
        vkp = state_->velKp;
        sp = state_->baseSetpointDeg;
        dz = state_->pwmDeadzone;
        portEXIT_CRITICAL(mux_);

        if (server_.hasArg("save") && server_.arg("save") == "1") {
            prefs_.begin("sbr13", false);
            prefs_.putFloat("kp", kp);
            prefs_.putFloat("ki", ki);
            prefs_.putFloat("kd", kd);
            prefs_.putFloat("vkp", vkp);
            prefs_.putFloat("sp", sp);
            prefs_.putInt("dz", dz);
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
