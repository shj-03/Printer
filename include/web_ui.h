#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Ender-3 V3 SE · Print Server</title>
<style>
  :root {
    --bg: #0b0f17;
    --surface: #131a26;
    --surface-2: #182232;
    --panel: #0d131d;
    --border: #243146;
    --border-h: #364968;
    --text: #e6edf7;
    --muted: #8b9bb4;
    --blue: #3b82f6;
    --blue-h: #2563eb;
    --green: #10b981;
    --green-h: #059669;
    --amber: #f59e0b;
    --amber-h: #d97706;
    --red: #ef4444;
    --red-h: #dc2626;
    --mono: ui-monospace, SFMono-Regular, 'JetBrains Mono', Consolas, monospace;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Noto Sans KR', sans-serif;
    background: var(--bg);
    color: var(--text);
    line-height: 1.45;
    min-height: 100vh;
  }

  /* Top Sticky Header */
  .topbar {
    position: sticky;
    top: 0;
    z-index: 40;
    background: rgba(11, 15, 23, 0.92);
    backdrop-filter: blur(10px);
    border-bottom: 1px solid var(--border);
    padding: 10px 18px;
  }
  .topbar-inner {
    max-width: 1480px;
    margin: 0 auto;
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
    flex-wrap: wrap;
  }
  .brand-title {
    font-size: 1.1rem;
    font-weight: 700;
    letter-spacing: -0.01em;
    display: flex;
    align-items: center;
    gap: 8px;
  }
  .brand-dot {
    width: 10px;
    height: 10px;
    border-radius: 3px;
    background: var(--blue);
    box-shadow: 0 0 10px rgba(59, 130, 246, 0.6);
  }
  .status-pills {
    display: flex;
    flex-wrap: wrap;
    gap: 8px;
    align-items: center;
  }
  .pill {
    font-size: 0.76rem;
    font-weight: 600;
    padding: 4px 10px;
    border-radius: 999px;
    background: var(--surface);
    border: 1px solid var(--border);
    color: var(--muted);
    display: inline-flex;
    align-items: center;
    gap: 6px;
  }
  .pill-dot { width: 7px; height: 7px; border-radius: 50%; background: var(--muted); }
  .pill.ok { border-color: rgba(16, 185, 129, 0.45); color: #6ee7b7; background: rgba(16, 185, 129, 0.1); }
  .pill.ok .pill-dot { background: var(--green); }
  .pill.warn { border-color: rgba(245, 158, 11, 0.5); color: #fcd34d; background: rgba(245, 158, 11, 0.12); }
  .pill.warn .pill-dot { background: var(--amber); }
  .pill.err { border-color: rgba(239, 68, 68, 0.5); color: #fca5a5; background: rgba(239, 68, 68, 0.12); }
  .pill.err .pill-dot { background: var(--red); }

  .btn-estop {
    background: linear-gradient(180deg, #ef4444, #dc2626);
    color: #fff;
    border: 1px solid #f87171;
    padding: 8px 16px;
    border-radius: 8px;
    font-size: 0.84rem;
    font-weight: 700;
    letter-spacing: 0.02em;
    cursor: pointer;
    box-shadow: 0 0 16px rgba(239, 68, 68, 0.32);
    transition: transform 0.1s, filter 0.15s;
  }
  .btn-estop:hover { filter: brightness(1.08); }
  .btn-estop:active { transform: scale(0.98); }

  /* 3-Column Dashboard Layout */
  .dashboard {
    max-width: 1480px;
    margin: 0 auto;
    padding: 16px 18px 28px;
    display: grid;
    grid-template-columns: minmax(300px, 1fr) minmax(330px, 1.08fr) minmax(310px, 1fr);
    gap: 16px;
    align-items: start;
  }
  @media (max-width: 1120px) {
    .dashboard { grid-template-columns: 1fr 1fr; }
  }
  @media (max-width: 740px) {
    .dashboard { grid-template-columns: 1fr; padding: 12px; }
    .topbar { padding: 10px 12px; }
  }

  .col { display: flex; flex-direction: column; gap: 16px; min-width: 0; }

  /* Cards (Mainsail/Fluidd style) */
  .card {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 10px;
    overflow: hidden;
  }
  .card-hd {
    background: var(--surface-2);
    border-bottom: 1px solid var(--border);
    padding: 10px 14px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
  }
  .card-title {
    font-size: 0.88rem;
    font-weight: 700;
    color: #dbe6f5;
    display: flex;
    align-items: center;
    gap: 7px;
  }
  .card-bd {
    padding: 14px;
    display: flex;
    flex-direction: column;
    gap: 12px;
  }

  /* Buttons & Inputs */
  button {
    font-family: inherit;
    cursor: pointer;
    border: 1px solid transparent;
    border-radius: 7px;
    padding: 7px 12px;
    font-size: 0.82rem;
    font-weight: 600;
    color: var(--text);
    background: var(--blue);
    transition: background 0.15s, border-color 0.15s, opacity 0.15s;
  }
  button:hover:not(:disabled) { background: var(--blue-h); }
  button:disabled { opacity: 0.38; cursor: not-allowed; }
  button.sec { background: #1e293b; border-color: var(--border); color: #dbe6f5; }
  button.sec:hover:not(:disabled) { background: #28364d; border-color: var(--border-h); }
  button.green { background: var(--green); color: #fff; }
  button.green:hover:not(:disabled) { background: var(--green-h); }
  button.amber { background: var(--amber); color: #111827; }
  button.amber:hover:not(:disabled) { background: var(--amber-h); }
  button.red { background: rgba(239, 68, 68, 0.16); border-color: rgba(239, 68, 68, 0.45); color: #fca5a5; }
  button.red:hover:not(:disabled) { background: var(--red); color: #fff; }
  button.sm { padding: 5px 9px; font-size: 0.76rem; }

  input[type="text"], input[type="number"], input[type="password"] {
    font-family: inherit;
    background: var(--panel);
    border: 1px solid var(--border);
    color: var(--text);
    border-radius: 7px;
    padding: 6px 10px;
    font-size: 0.83rem;
    outline: none;
  }
  input:focus { border-color: var(--blue); }

  .row { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; }
  .mono { font-family: var(--mono); font-variant-numeric: tabular-nums; }

  /* Print Progress Card */
  .state-banner {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 10px 12px;
  }
  .state-label { font-size: 0.75rem; color: var(--muted); }
  .state-val { font-size: 1rem; font-weight: 700; letter-spacing: 0.03em; }
  .state-val.PRINTING { color: var(--green); }
  .state-val.PAUSED { color: var(--amber); }
  .state-val.ERROR, .state-val.CANCELLING { color: var(--red); }

  .file-active {
    font-size: 0.84rem;
    color: #cbd5e1;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
  .prog-head {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
  }
  .prog-pct { font-size: 1.45rem; font-weight: 700; }
  .prog-track {
    height: 12px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 999px;
    overflow: hidden;
  }
  .prog-fill {
    height: 100%;
    width: 0%;
    background: linear-gradient(90deg, var(--blue), var(--green));
    transition: width 0.3s ease;
  }
  .stats-grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 8px;
  }
  .stat-cell {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 8px 9px;
  }
  .stat-k { font-size: 0.71rem; color: var(--muted); }
  .stat-v { font-size: 0.85rem; font-weight: 600; margin-top: 2px; }
  .ctrl-btns { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }

  /* Camera Card */
  .cam-stage {
    width: 100%;
    aspect-ratio: 4 / 3;
    background: #06090f;
    border: 1px solid var(--border);
    border-radius: 8px;
    overflow: hidden;
    display: flex;
    align-items: center;
    justify-content: center;
    position: relative;
    color: var(--muted);
    font-size: 0.83rem;
    text-align: center;
    padding: 12px;
  }
  .cam-stage img {
    width: 100%;
    height: 100%;
    object-fit: contain;
    display: none;
  }

  /* Temperature Card */
  .temp-table { display: flex; flex-direction: column; gap: 10px; }
  .temp-row {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 10px 12px;
    display: grid;
    grid-template-columns: 1fr auto;
    gap: 10px;
    align-items: center;
  }
  .temp-name { font-size: 0.78rem; color: var(--muted); font-weight: 600; }
  .temp-reading { font-size: 1.3rem; font-weight: 700; margin-top: 2px; }
  .temp-slash { color: var(--muted); font-weight: 400; font-size: 0.95rem; margin: 0 3px; }
  .temp-target { font-size: 0.95rem; color: #93c5fd; }
  .temp-heat-bar {
    grid-column: 1 / -1;
    height: 4px;
    background: #182232;
    border-radius: 999px;
    overflow: hidden;
  }
  .temp-heat-fill {
    height: 100%;
    width: 0%;
    background: linear-gradient(90deg, #f59e0b, #ef4444);
    transition: width 0.3s;
  }
  .preset-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }

  /* Motion & Extruder Control Card */
  .seg-group {
    display: inline-flex;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 3px;
    gap: 3px;
  }
  .seg-btn {
    background: transparent;
    border: none;
    color: var(--muted);
    padding: 5px 10px;
    border-radius: 6px;
    font-size: 0.78rem;
    font-weight: 600;
  }
  .seg-btn:hover:not(:disabled) { background: rgba(255, 255, 255, 0.05); color: var(--text); }
  .seg-btn.active { background: var(--blue); color: #fff; }

  .motion-wrap {
    display: grid;
    grid-template-columns: 1fr auto;
    gap: 14px;
    align-items: center;
  }
  .xy-pad {
    display: grid;
    grid-template-columns: repeat(3, 52px);
    grid-template-rows: repeat(3, 44px);
    gap: 6px;
    justify-content: start;
  }
  .z-pad {
    display: flex;
    flex-direction: column;
    gap: 6px;
  }
  .z-pad button { height: 44px; min-width: 72px; }
  .quick-motion {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 8px;
  }
  .divider { border-top: 1px solid var(--border); margin: 2px 0; }
  .sub-hd {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 0.78rem;
    color: var(--muted);
    font-weight: 600;
  }
  .guard-note {
    font-size: 0.74rem;
    color: var(--amber);
  }

  /* File Manager Card */
  .dropzone {
    border: 1.5px dashed var(--border-h);
    background: var(--panel);
    border-radius: 8px;
    padding: 16px 12px;
    text-align: center;
    color: var(--muted);
    font-size: 0.82rem;
    cursor: pointer;
    transition: border-color 0.15s, background 0.15s;
  }
  .dropzone:hover, .dropzone.drag {
    border-color: var(--blue);
    background: rgba(59, 130, 246, 0.08);
    color: var(--text);
  }
  .file-list {
    max-height: 250px;
    overflow-y: auto;
    display: flex;
    flex-direction: column;
    gap: 6px;
  }
  .file-item {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 8px 10px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
  }
  .file-meta { min-width: 0; flex: 1; }
  .file-name {
    font-size: 0.83rem;
    font-weight: 600;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
  .file-size { font-size: 0.73rem; color: var(--muted); }
  .file-actions { display: flex; gap: 6px; flex-shrink: 0; }

  /* Console Card */
  .terminal {
    background: #06090f;
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 10px;
    height: 230px;
    overflow-y: auto;
    font-family: var(--mono);
    font-size: 0.76rem;
    line-height: 1.5;
  }
  .log-line { white-space: pre-wrap; word-break: break-all; }
  .log-tx { color: #7dd3fc; }
  .log-rx { color: #cbd5e1; }
  .log-act { color: #fcd34d; font-weight: 600; }
  .log-err { color: #fca5a5; font-weight: 600; }

  /* Modal & Toast */
  .modal-backdrop {
    position: fixed;
    inset: 0;
    background: rgba(3, 6, 12, 0.76);
    display: none;
    align-items: center;
    justify-content: center;
    z-index: 90;
    padding: 16px;
  }
  .modal-backdrop.open { display: flex; }
  .modal-card {
    background: var(--surface);
    border: 1px solid var(--border-h);
    border-radius: 12px;
    width: 100%;
    max-width: 380px;
    padding: 18px;
    display: flex;
    flex-direction: column;
    gap: 12px;
    box-shadow: 0 20px 40px rgba(0, 0, 0, 0.55);
  }
  .modal-title { font-size: 1rem; font-weight: 700; }
  .modal-desc { font-size: 0.85rem; color: var(--muted); line-height: 1.5; word-break: keep-all; }
  .modal-actions { display: flex; justify-content: flex-end; gap: 8px; margin-top: 4px; }

  .toast {
    position: fixed;
    right: 18px;
    bottom: 18px;
    z-index: 95;
    background: var(--surface-2);
    border: 1px solid var(--border-h);
    color: var(--text);
    padding: 10px 14px;
    border-radius: 9px;
    font-size: 0.82rem;
    box-shadow: 0 10px 26px rgba(0, 0, 0, 0.45);
    opacity: 0;
    transform: translateY(8px);
    pointer-events: none;
    transition: opacity 0.2s, transform 0.2s;
  }
  .toast.show { opacity: 1; transform: translateY(0); }
</style>
</head>
<body>

<!-- 상단 고정 헤더 -->
<header class="topbar">
  <div class="topbar-inner">
    <div class="brand">
      <div class="brand-title">
        <span class="brand-dot"></span>
        <span>Ender-3 V3 SE</span>
      </div>
      <div class="status-pills">
        <span id="pill-server" class="pill"><span class="pill-dot"></span><span id="txt-server">서버 연결 확인 중</span></span>
        <span id="pill-usb" class="pill err"><span class="pill-dot"></span><span id="txt-usb">USB: 미연결</span></span>
      </div>
    </div>
    <button class="btn-estop" onclick="triggerEstop()">비상 정지 (M112)</button>
  </div>
</header>

<!-- 반응형 3컬럼 대시보드 -->
<main class="dashboard">

  <!-- 좌측 컬럼: 출력 진행 & 카메라 -->
  <section class="col">
    <!-- 1. 출력 진행 및 제어 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">출력 상태 및 제어</span>
        <span id="action-sync-tag" class="mono" style="font-size:0.72rem;color:var(--amber);"></span>
      </div>
      <div class="card-bd">
        <div class="state-banner">
          <div>
            <div class="state-label">현재 상태</div>
            <div id="st-text" class="state-val mono">IDLE</div>
          </div>
          <div style="text-align:right;min-width:0;max-width:65%;">
            <div class="state-label">작업 파일</div>
            <div id="st-file" class="file-active">대기 중 (선택된 파일 없음)</div>
          </div>
        </div>

        <div>
          <div class="prog-head" style="margin-bottom:6px;">
            <span style="font-size:0.78rem;color:var(--muted);">진행률</span>
            <span id="st-pct" class="prog-pct mono">0.0%</span>
          </div>
          <div class="prog-track"><div id="st-bar" class="prog-fill"></div></div>
        </div>

        <div class="stats-grid">
          <div class="stat-cell">
            <div class="stat-k">경과 시간</div>
            <div id="st-elapsed" class="stat-v mono">00:00:00</div>
          </div>
          <div class="stat-cell">
            <div class="stat-k">예상 남은 시간</div>
            <div id="st-remain" class="stat-v mono">--:--:--</div>
          </div>
          <div class="stat-cell">
            <div class="stat-k">전송 라인</div>
            <div id="st-lines" class="stat-v mono">0</div>
          </div>
        </div>

        <div class="ctrl-btns">
          <button id="btn-pause" class="amber" onclick="pausePrint()" disabled>일시정지</button>
          <button id="btn-resume" class="green" onclick="resumePrint()" disabled>재개</button>
          <button id="btn-cancel" class="red" onclick="confirmCancelPrint()" disabled>출력 취소</button>
        </div>
      </div>
    </div>

    <!-- 2. 카메라 모니터링 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">카메라 모니터링</span>
        <div class="row">
          <button id="btn-cam-toggle" class="sec sm" onclick="toggleCamera()">재생</button>
          <button class="sec sm" onclick="refreshCamera()">새로고침</button>
          <button class="sec sm" onclick="openSnapshot()">스냅샷</button>
        </div>
      </div>
      <div class="card-bd">
        <div class="cam-stage" id="cam-stage">
          <span id="cam-msg">스트림 일시정지됨 — 상단 [재생]을 누르세요</span>
          <img id="cam-img" alt="MJPEG Camera Stream">
        </div>
      </div>
    </div>
  </section>

  <!-- 중앙 컬럼: 온도 제어 & 기구부 세부 제어 -->
  <section class="col">
    <!-- 1. 온도 상태 및 제어 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">온도 상태 및 제어</span>
        <span class="mono" style="font-size:0.73rem;color:var(--muted);">M105 / M155</span>
      </div>
      <div class="card-bd">
        <div class="temp-table">
          <!-- Hotend -->
          <div class="temp-row">
            <div>
              <div class="temp-name">노즐 (Hotend)</div>
              <div class="temp-reading mono">
                <span id="t-noz">0.0</span>°C
                <span class="temp-slash">/</span>
                <span id="t-noz-tar" class="temp-target">0</span><span class="temp-target">°C</span>
              </div>
            </div>
            <div class="row">
              <input type="number" id="in-noz" min="0" max="300" placeholder="200" style="width:74px;" onkeydown="if(event.key==='Enter')applyTemp('M104','in-noz','노즐')">
              <button class="sec sm" onclick="applyTemp('M104','in-noz','노즐')">적용</button>
            </div>
            <div class="temp-heat-bar"><div id="bar-noz" class="temp-heat-fill"></div></div>
          </div>

          <!-- Bed -->
          <div class="temp-row">
            <div>
              <div class="temp-name">베드 (Heated Bed)</div>
              <div class="temp-reading mono">
                <span id="t-bed">0.0</span>°C
                <span class="temp-slash">/</span>
                <span id="t-bed-tar" class="temp-target">0</span><span class="temp-target">°C</span>
              </div>
            </div>
            <div class="row">
              <input type="number" id="in-bed" min="0" max="110" placeholder="60" style="width:74px;" onkeydown="if(event.key==='Enter')applyTemp('M140','in-bed','베드')">
              <button class="sec sm" onclick="applyTemp('M140','in-bed','베드')">적용</button>
            </div>
            <div class="temp-heat-bar"><div id="bar-bed" class="temp-heat-fill"></div></div>
          </div>
        </div>

        <div class="preset-grid">
          <button class="sec sm" onclick="preheat(200, 60, 'PLA')">PLA 예열 (200/60)</button>
          <button class="sec sm" onclick="preheat(240, 80, 'PETG')">PETG 예열 (240/80)</button>
          <button class="sec sm" onclick="preheat(0, 0, '냉각')">냉각 (0°C)</button>
        </div>
      </div>
    </div>

    <!-- 2. 프린터 세부 제어 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">축 이동 및 익스트루더</span>
        <span id="motion-lock-hint" style="font-size:0.73rem;color:var(--muted);">대기/일시정지 시 활성</span>
      </div>
      <div class="card-bd">
        <div class="sub-hd">
          <span>이동 단위 (mm)</span>
          <div class="seg-group" id="step-group">
            <button class="seg-btn mono" onclick="setStep(0.1)">0.1</button>
            <button class="seg-btn mono" onclick="setStep(1)">1</button>
            <button class="seg-btn mono active" onclick="setStep(10)">10</button>
            <button class="seg-btn mono" onclick="setStep(50)">50</button>
          </div>
        </div>

        <div class="motion-wrap">
          <div class="xy-pad">
            <div></div>
            <button class="sec motion-btn" onclick="jogAxis('Y', 1)">Y+</button>
            <div></div>
            <button class="sec motion-btn" onclick="jogAxis('X', -1)">X-</button>
            <button class="motion-btn" onclick="sendGcode('G28')" title="Auto Home (G28)">Home</button>
            <button class="sec motion-btn" onclick="jogAxis('X', 1)">X+</button>
            <div></div>
            <button class="sec motion-btn" onclick="jogAxis('Y', -1)">Y-</button>
            <div></div>
          </div>

          <div class="z-pad">
            <button class="sec motion-btn" onclick="jogAxis('Z', 1)">Z +</button>
            <button class="sec motion-btn" onclick="jogAxis('Z', -1)">Z −</button>
          </div>
        </div>

        <div class="quick-motion">
          <button class="sec sm motion-btn" onclick="sendGcode('G28 X Y')">XY 홈</button>
          <button class="sec sm motion-btn" onclick="sendGcode('G28 Z')">Z 홈</button>
          <button class="sec sm motion-btn" onclick="sendGcode('M84')">모터 해제 (M84)</button>
        </div>

        <div class="divider"></div>

        <div class="sub-hd">
          <span>필라멘트 압출 / 후퇴</span>
          <span id="ext-guard" class="guard-note">저온 보호 (170°C↑ 필요)</span>
        </div>
        <div class="row" style="justify-content:space-between;">
          <div class="seg-group" id="ext-group">
            <button class="seg-btn mono" onclick="setExtLen(5)">5mm</button>
            <button class="seg-btn mono active" onclick="setExtLen(10)">10mm</button>
            <button class="seg-btn mono" onclick="setExtLen(25)">25mm</button>
          </div>
          <div class="row">
            <button id="btn-extrude" class="sec sm" onclick="extrudeFilament(1)">압출 (+)</button>
            <button id="btn-retract" class="sec sm" onclick="extrudeFilament(-1)">후퇴 (−)</button>
          </div>
        </div>
      </div>
    </div>
  </section>

  <!-- 우측 컬럼: MicroSD 파일 관리 & G-code 터미널 -->
  <section class="col">
    <!-- 1. G-code 파일 관리 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">G-code 파일 관리</span>
        <div class="row">
          <span id="storage-info" class="mono" style="font-size:0.73rem;color:var(--muted);">MicroSD</span>
          <button class="sec sm" onclick="loadFiles()">새로고침</button>
        </div>
      </div>
      <div class="card-bd">
        <div class="dropzone" id="dropzone" onclick="document.getElementById('file-input').click()">
          <div><b>.gcode</b> 파일을 여기에 드래그하거나 클릭하여 업로드</div>
          <div style="font-size:0.73rem;margin-top:3px;">ESP32 MicroSD 카드로 직접 저장됩니다</div>
          <input type="file" id="file-input" accept=".gcode,.gco,.gc" style="display:none" onchange="uploadFile(this.files[0]); this.value='';">
        </div>

        <div id="upload-box" style="display:none;">
          <div class="row" style="justify-content:space-between;font-size:0.78rem;margin-bottom:4px;">
            <span id="upload-name" style="overflow:hidden;text-overflow:ellipsis;white-space:nowrap;max-width:75%;">업로드 중...</span>
            <span id="upload-pct" class="mono">0%</span>
          </div>
          <div class="prog-track" style="height:8px;"><div id="upload-bar" class="prog-fill"></div></div>
        </div>

        <div class="file-list" id="file-list">
          <div style="color:var(--muted);font-size:0.82rem;padding:8px 2px;">파일 목록을 불러오는 중...</div>
        </div>
      </div>
    </div>

    <!-- 2. 터미널 (콘솔) 카드 -->
    <div class="card">
      <div class="card-hd">
        <span class="card-title">G-code 터미널</span>
        <button class="sec sm" onclick="clearConsoleView()">화면 지우기</button>
      </div>
      <div class="card-bd">
        <div class="terminal" id="terminal"></div>
        <div class="row">
          <input type="text" id="cmd-input" class="mono" placeholder="G-code 입력 (예: G28, M105, M114)" style="flex:1;" onkeydown="handleCmdKey(event)">
          <button onclick="sendManualCmd()">전송</button>
        </div>
      </div>
    </div>
  </section>

</main>

<!-- 실수 방지 확인 모달 팝업 -->
<div class="modal-backdrop" id="confirm-modal">
  <div class="modal-card">
    <div class="modal-title" id="modal-title">확인</div>
    <div class="modal-desc" id="modal-desc">작업을 진행하시겠습니까?</div>
    <div class="modal-actions">
      <button class="sec" onclick="closeModal()">취소</button>
      <button id="modal-ok-btn" onclick="runModalAction()">확인</button>
    </div>
  </div>
</div>

<!-- 인증 모달 (WEB_AUTH_PASSWORD 설정 시에만 표시) -->
<div class="modal-backdrop" id="auth-modal">
  <div class="modal-card">
    <div class="modal-title">서버 비밀번호 입력</div>
    <div class="modal-desc">설정에 지정된 접근 비밀번호를 입력해 주세요.</div>
    <input type="password" id="auth-pass" placeholder="비밀번호" onkeydown="if(event.key==='Enter')saveAuth()">
    <div class="modal-actions">
      <button onclick="saveAuth()">로그인</button>
    </div>
  </div>
</div>

<!-- 하단 알림 토스트 -->
<div class="toast" id="toast"></div>

<script>
let authToken = localStorage.getItem('ender_auth') || '';
let moveStep = 10;
let extLen = 10;
let camPlaying = false;
let camPort = 81;
let currentNozzleTemp = 0;
let currentPrintState = 'IDLE';
let lastActionNotified = '';
let modalCallback = null;
let consoleOffset = 0;
let cmdHistory = [];
let cmdHistIdx = -1;
let toastTimer = null;

function showToast(msg) {
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.classList.add('show');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('show'), 2800);
}

function openModal(title, desc, btnLabel, btnClass, onConfirm) {
  document.getElementById('modal-title').textContent = title;
  document.getElementById('modal-desc').textContent = desc;
  const okBtn = document.getElementById('modal-ok-btn');
  okBtn.textContent = btnLabel;
  okBtn.className = btnClass || '';
  modalCallback = onConfirm;
  document.getElementById('confirm-modal').classList.add('open');
}
function closeModal() {
  document.getElementById('confirm-modal').classList.remove('open');
  modalCallback = null;
}
function runModalAction() {
  const cb = modalCallback;
  closeModal();
  if (cb) cb();
}

function authHeaders(extra = {}) {
  const h = Object.assign({}, extra);
  if (authToken) h['X-Auth-Token'] = authToken;
  return h;
}
function showAuthModal() {
  document.getElementById('auth-modal').classList.add('open');
}
function saveAuth() {
  authToken = document.getElementById('auth-pass').value;
  localStorage.setItem('ender_auth', authToken);
  document.getElementById('auth-modal').classList.remove('open');
  pollStatus();
  loadFiles();
}

async function apiGet(url) {
  const r = await fetch(url, { headers: authHeaders(), cache: 'no-store' });
  if (r.status === 401) { showAuthModal(); throw new Error('Unauthorized'); }
  if (!r.ok) throw new Error('HTTP ' + r.status);
  return r.json();
}
async function apiPost(url, body = null) {
  const opts = { method: 'POST', headers: authHeaders() };
  if (body !== null) {
    opts.headers['Content-Type'] = 'text/plain; charset=utf-8';
    opts.body = body;
  }
  const r = await fetch(url, opts);
  if (r.status === 401) { showAuthModal(); throw new Error('Unauthorized'); }
  return r.json();
}

function fmtBytes(b) {
  if (!b || b <= 0) return '0 B';
  if (b < 1024) return b + ' B';
  if (b < 1048576) return (b / 1024).toFixed(1) + ' KB';
  if (b < 1073741824) return (b / 1048576).toFixed(2) + ' MB';
  return (b / 1073741824).toFixed(2) + ' GB';
}
function fmtClock(sec) {
  if (sec === null || sec === undefined || sec < 0) return '--:--:--';
  const s = Math.floor(sec);
  const h = String(Math.floor(s / 3600)).padStart(2, '0');
  const m = String(Math.floor((s % 3600) / 60)).padStart(2, '0');
  const r = String(s % 60).padStart(2, '0');
  return `${h}:${m}:${r}`;
}

function setServerOnline(online, ipText) {
  const pill = document.getElementById('pill-server');
  const txt = document.getElementById('txt-server');
  if (online) {
    pill.className = 'pill ok';
    txt.textContent = ipText ? `서버: ${ipText}` : '서버: 연결됨';
  } else {
    pill.className = 'pill err';
    txt.textContent = '서버: 통신 끊김';
  }
}

function updateMotionGuards() {
  const isPrinting = (currentPrintState === 'PRINTING' || currentPrintState === 'CANCELLING');
  document.querySelectorAll('.motion-btn').forEach(btn => {
    btn.disabled = isPrinting;
  });
  document.getElementById('motion-lock-hint').textContent =
    isPrinting ? '출력 중 잠금됨' : '대기/일시정지 시 활성';

  const hotEnough = currentNozzleTemp >= 170.0;
  const guardEl = document.getElementById('ext-guard');
  if (hotEnough) {
    guardEl.textContent = '예열 확인됨 (압출 가능)';
    guardEl.style.color = 'var(--green)';
  } else {
    guardEl.textContent = '저온 보호 (170°C↑ 필요)';
    guardEl.style.color = 'var(--amber)';
  }
  document.getElementById('btn-extrude').disabled = isPrinting || !hotEnough;
  document.getElementById('btn-retract').disabled = isPrinting || !hotEnough;
}

async function pollStatus() {
  try {
    const d = await apiGet('/api/status');
    setServerOnline(true, d.ip || '');
    camPort = d.camPort || 81;

    // USB status badge
    const pillUsb = document.getElementById('pill-usb');
    const txtUsb = document.getElementById('txt-usb');
    if (d.usbConnected) {
      pillUsb.className = 'pill ok';
      txtUsb.textContent = 'USB: ' + (d.usbDevice || '연결됨');
    } else {
      pillUsb.className = 'pill err';
      txtUsb.textContent = 'USB: 미연결';
    }

    // Print state & //action: sync feedback
    currentPrintState = d.state || 'IDLE';
    const stEl = document.getElementById('st-text');
    stEl.textContent = currentPrintState;
    stEl.className = 'state-val mono ' + currentPrintState;

    if (d.lastAction && d.lastAction !== lastActionNotified) {
      lastActionNotified = d.lastAction;
      document.getElementById('action-sync-tag').textContent = '본체 연동: ' + d.lastAction;
      showToast('프린터 본체 신호 수신: ' + d.lastAction);
    }

    document.getElementById('st-file').textContent =
      d.currentFile ? d.currentFile : '대기 중 (선택된 파일 없음)';

    const pct = d.fileBytesTotal > 0
      ? Math.min(100, (d.fileBytesSent * 100) / d.fileBytesTotal)
      : (d.progress || 0);
    document.getElementById('st-pct').textContent = pct.toFixed(1) + '%';
    document.getElementById('st-bar').style.width = pct.toFixed(1) + '%';

    document.getElementById('st-elapsed').textContent = fmtClock(d.elapsedSec || 0);
    let rem = d.remainingSec;
    if ((rem === undefined || rem < 0) && currentPrintState === 'PRINTING' && pct > 1 && d.elapsedSec > 10) {
      rem = Math.round((d.elapsedSec * (100 - pct)) / pct);
    }
    document.getElementById('st-remain').textContent =
      (currentPrintState === 'PRINTING' || currentPrintState === 'PAUSED') && rem > 0
        ? fmtClock(rem)
        : '--:--:--';
    document.getElementById('st-lines').textContent = (d.linesSent || 0).toLocaleString();

    document.getElementById('btn-pause').disabled  = (currentPrintState !== 'PRINTING');
    document.getElementById('btn-resume').disabled = (currentPrintState !== 'PAUSED');
    document.getElementById('btn-cancel').disabled = !(currentPrintState === 'PRINTING' || currentPrintState === 'PAUSED');

    // Temperatures
    currentNozzleTemp = Number(d.nozzleTemp || 0);
    const nozTar = Number(d.nozzleTarget || 0);
    const bedCur = Number(d.bedTemp || 0);
    const bedTar = Number(d.bedTarget || 0);

    document.getElementById('t-noz').textContent = currentNozzleTemp.toFixed(1);
    document.getElementById('t-noz-tar').textContent = nozTar.toFixed(0);
    document.getElementById('t-bed').textContent = bedCur.toFixed(1);
    document.getElementById('t-bed-tar').textContent = bedTar.toFixed(0);

    document.getElementById('bar-noz').style.width =
      nozTar > 0 ? Math.min(100, (currentNozzleTemp / nozTar) * 100).toFixed(0) + '%' : '0%';
    document.getElementById('bar-bed').style.width =
      bedTar > 0 ? Math.min(100, (bedCur / bedTar) * 100).toFixed(0) + '%' : '0%';

    // Storage badge
    if (d.storageTotal) {
      document.getElementById('storage-info').textContent =
        `${d.storageType || 'SD'} (${fmtBytes(d.storageUsed)} / ${fmtBytes(d.storageTotal)})`;
    }

    updateMotionGuards();
  } catch (e) {
    setServerOnline(false);
  }
}

function renderConsoleLines(lines) {
  const term = document.getElementById('terminal');
  const nearBottom = term.scrollHeight - term.scrollTop - term.clientHeight < 32;
  term.innerHTML = '';
  for (let i = consoleOffset; i < lines.length; i++) {
    const line = lines[i];
    const div = document.createElement('div');
    div.className = 'log-line ' + (
      line.indexOf('//action:') >= 0 ? 'log-act' :
      line.startsWith('!') || line.indexOf('Error:') >= 0 ? 'log-err' :
      line.startsWith('>') ? 'log-tx' : 'log-rx'
    );
    div.textContent = line;
    term.appendChild(div);
  }
  if (nearBottom) term.scrollTop = term.scrollHeight;
}

let lastCachedLogs = [];
async function pollConsole() {
  try {
    const d = await apiGet('/api/console');
    lastCachedLogs = d.lines || [];
    if (consoleOffset > lastCachedLogs.length) consoleOffset = 0;
    renderConsoleLines(lastCachedLogs);
  } catch (e) {}
}
function clearConsoleView() {
  consoleOffset = lastCachedLogs.length;
  document.getElementById('terminal').innerHTML = '';
}

async function loadFiles() {
  try {
    const d = await apiGet('/api/files');
    const box = document.getElementById('file-list');
    const files = d.files || [];
    if (files.length === 0) {
      box.innerHTML = '<div style="color:var(--muted);font-size:0.82rem;padding:8px 2px;">저장된 G-code 파일이 없습니다.</div>';
      return;
    }
    box.innerHTML = '';
    files.forEach(f => {
      const row = document.createElement('div');
      row.className = 'file-item';

      const meta = document.createElement('div');
      meta.className = 'file-meta';
      const nm = document.createElement('div');
      nm.className = 'file-name';
      nm.title = f.name;
      nm.textContent = f.name;
      const sz = document.createElement('div');
      sz.className = 'file-size mono';
      sz.textContent = fmtBytes(f.size);
      meta.appendChild(nm);
      meta.appendChild(sz);

      const acts = document.createElement('div');
      acts.className = 'file-actions';

      const btnStart = document.createElement('button');
      btnStart.className = 'green sm';
      btnStart.textContent = '출력 시작';
      btnStart.onclick = () => confirmStartPrint(f.name);

      const btnDel = document.createElement('button');
      btnDel.className = 'red sm';
      btnDel.textContent = '삭제';
      btnDel.onclick = () => confirmDeleteFile(f.name);

      acts.appendChild(btnStart);
      acts.appendChild(btnDel);
      row.appendChild(meta);
      row.appendChild(acts);
      box.appendChild(row);
    });
  } catch (e) {}
}

function uploadFile(file) {
  if (!file) return;
  const box = document.getElementById('upload-box');
  const bar = document.getElementById('upload-bar');
  const pctEl = document.getElementById('upload-pct');
  document.getElementById('upload-name').textContent = file.name;
  box.style.display = 'block';
  bar.style.width = '0%';
  pctEl.textContent = '0%';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/upload?name=' + encodeURIComponent(file.name), true);
  if (authToken) xhr.setRequestHeader('X-Auth-Token', authToken);

  xhr.upload.onprogress = e => {
    if (e.lengthComputable) {
      const p = Math.round((e.loaded * 100) / e.total);
      bar.style.width = p + '%';
      pctEl.textContent = p + '%';
    }
  };
  xhr.onload = () => {
    if (xhr.status === 401) { showAuthModal(); box.style.display = 'none'; return; }
    if (xhr.status === 200) {
      bar.style.width = '100%';
      pctEl.textContent = '완료';
      showToast('업로드 완료: ' + file.name);
      loadFiles();
      setTimeout(() => { box.style.display = 'none'; }, 1400);
    } else {
      showToast('업로드 실패 (' + xhr.status + ')');
      box.style.display = 'none';
    }
  };
  xhr.onerror = () => {
    showToast('업로드 중 네트워크 오류 발생');
    box.style.display = 'none';
  };
  xhr.send(file);
}

// Print Controls with Confirmation Modals
function confirmStartPrint(filename) {
  openModal(
    '출력 시작 확인',
    `"${filename}" 출력을 시작하시겠습니까? 베드 위에 이전 출력물이 없는지 확인해 주세요.`,
    '출력 시작',
    'green',
    async () => {
      const r = await apiPost('/api/print/start?name=' + encodeURIComponent(filename));
      if (!r.ok) showToast(r.error || '출력을 시작할 수 없습니다 (USB 및 상태 확인)');
      else showToast('출력을 시작합니다: ' + filename);
      pollStatus();
      pollConsole();
    }
  );
}

async function pausePrint() {
  const r = await apiPost('/api/print/pause');
  if (r.ok) showToast('일시정지 요청됨');
  pollStatus();
}
async function resumePrint() {
  const r = await apiPost('/api/print/resume');
  if (r.ok) showToast('출력 재개됨');
  pollStatus();
}
function confirmCancelPrint() {
  openModal(
    '출력 취소 확인',
    '현재 진행 중인 출력을 중단하시겠습니까? 노즐과 베드 가열이 꺼집니다.',
    '출력 취소',
    'red',
    async () => {
      await apiPost('/api/print/cancel');
      showToast('출력이 취소되었습니다');
      pollStatus();
    }
  );
}

function confirmDeleteFile(filename) {
  openModal(
    '파일 삭제 확인',
    `"${filename}" 파일을 MicroSD에서 삭제하시겠습니까?`,
    '삭제',
    'red',
    async () => {
      const r = await fetch('/api/files?name=' + encodeURIComponent(filename), {
        method: 'DELETE',
        headers: authHeaders()
      });
      if (r.status === 401) { showAuthModal(); return; }
      showToast('삭제됨: ' + filename);
      loadFiles();
    }
  );
}

async function triggerEstop() {
  try {
    await apiPost('/api/print/estop');
    showToast('비상 정지(M112) 전송 완료 — 프린터를 재부팅하세요');
    pollStatus();
    pollConsole();
  } catch (e) {
    showToast('비상 정지 전송 실패 (서버 연결 확인)');
  }
}

// Temperature, Motion, Extruder & G-code
async function sendGcode(cmds) {
  try {
    const r = await apiPost('/api/command', cmds);
    if (!r.ok) showToast(r.error || '명령 전송 실패');
    pollConsole();
  } catch (e) {
    showToast('명령 전송 중 통신 오류');
  }
}

function applyTemp(gcode, inputId, label) {
  const val = document.getElementById(inputId).value.trim();
  if (val === '') return;
  const num = Math.max(0, Number(val));
  sendGcode(`${gcode} S${num}`);
  showToast(`${label} 목표 온도 ${num}°C 설정`);
}
function preheat(noz, bed, label) {
  sendGcode(`M104 S${noz}\nM140 S${bed}`);
  showToast(noz === 0 ? '노즐·베드 냉각 (0°C)' : `${label} 예열 설정 (${noz}/${bed}°C)`);
}

function setStep(val) {
  moveStep = val;
  document.querySelectorAll('#step-group .seg-btn').forEach(b => {
    b.classList.toggle('active', Number(b.textContent) === val);
  });
}
function setExtLen(val) {
  extLen = val;
  document.querySelectorAll('#ext-group .seg-btn').forEach(b => {
    b.classList.toggle('active', parseInt(b.textContent, 10) === val);
  });
}

function jogAxis(axis, dir) {
  const dist = Number((moveStep * dir).toFixed(2));
  const feed = axis === 'Z' ? 600 : 3000;
  sendGcode(`G91\nG1 ${axis}${dist} F${feed}\nG90`);
}
function extrudeFilament(dir) {
  if (currentNozzleTemp < 170) {
    showToast('노즐 온도가 170°C 이상일 때만 압출할 수 있습니다');
    return;
  }
  const dist = Number((extLen * dir).toFixed(1));
  sendGcode(`M83\nG1 E${dist} F300\nM82`);
}

function handleCmdKey(e) {
  const input = e.target;
  if (e.key === 'Enter') {
    sendManualCmd();
  } else if (e.key === 'ArrowUp') {
    if (cmdHistory.length > 0 && cmdHistIdx < cmdHistory.length - 1) {
      cmdHistIdx++;
      input.value = cmdHistory[cmdHistory.length - 1 - cmdHistIdx];
    }
    e.preventDefault();
  } else if (e.key === 'ArrowDown') {
    if (cmdHistIdx > 0) {
      cmdHistIdx--;
      input.value = cmdHistory[cmdHistory.length - 1 - cmdHistIdx];
    } else {
      cmdHistIdx = -1;
      input.value = '';
    }
    e.preventDefault();
  }
}
function sendManualCmd() {
  const input = document.getElementById('cmd-input');
  const cmd = input.value.trim();
  if (!cmd) return;
  cmdHistory.push(cmd);
  if (cmdHistory.length > 40) cmdHistory.shift();
  cmdHistIdx = -1;
  input.value = '';
  sendGcode(cmd);
}

// Camera Controls
function camBaseUrl() {
  const host = window.location.hostname || 'ender.local';
  return `http://${host}:${camPort}`;
}
function toggleCamera() {
  const img = document.getElementById('cam-img');
  const msg = document.getElementById('cam-msg');
  const btn = document.getElementById('btn-cam-toggle');
  if (!camPlaying) {
    img.src = `${camBaseUrl()}/stream?t=${Date.now()}`;
    img.style.display = 'block';
    msg.style.display = 'none';
    btn.textContent = '일시정지';
    camPlaying = true;
  } else {
    img.src = '';
    img.style.display = 'none';
    msg.style.display = 'block';
    btn.textContent = '재생';
    camPlaying = false;
  }
}
function refreshCamera() {
  if (!camPlaying) {
    toggleCamera();
    return;
  }
  const img = document.getElementById('cam-img');
  img.src = `${camBaseUrl()}/stream?t=${Date.now()}`;
  showToast('카메라 스트림 새로고침');
}
function openSnapshot() {
  window.open(`${camBaseUrl()}/capture?t=${Date.now()}`, '_blank');
}

// Drag & Drop File Upload
const dz = document.getElementById('dropzone');
dz.addEventListener('dragover', e => { e.preventDefault(); dz.classList.add('drag'); });
dz.addEventListener('dragleave', () => dz.classList.remove('drag'));
dz.addEventListener('drop', e => {
  e.preventDefault();
  dz.classList.remove('drag');
  if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
    uploadFile(e.dataTransfer.files[0]);
  }
});

// Init Polling (1.5s lightweight HTTP polling)
pollStatus();
loadFiles();
pollConsole();
setInterval(pollStatus, 1500);
setInterval(pollConsole, 1500);
</script>
</body>
</html>

)rawliteral";
