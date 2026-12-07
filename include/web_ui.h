#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Ender-3 V3 SE Server</title>
<style>
  :root {
    --bg: #0f172a; --card: #1e293b; --border: #334155;
    --text: #f1f5f9; --muted: #94a3b8;
    --primary: #3b82f6; --primary-h: #2563eb;
    --green: #22c55e; --yellow: #eab308; --red: #ef4444;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; background: var(--bg); color: var(--text); line-height: 1.5; padding: 16px; }
  .container { max-width: 1180px; margin: 0 auto; }
  header { display: flex; flex-wrap: wrap; justify-content: space-between; align-items: center; gap: 12px; margin-bottom: 16px; padding-bottom: 12px; border-bottom: 1px solid var(--border); }
  h1 { font-size: 1.35rem; font-weight: 700; display: flex; align-items: center; gap: 8px; }
  .badges { display: flex; flex-wrap: wrap; gap: 8px; }
  .badge { font-size: 0.78rem; padding: 4px 10px; border-radius: 999px; background: var(--card); border: 1px solid var(--border); color: var(--muted); }
  .badge.ok { border-color: var(--green); color: var(--green); }
  .badge.err { border-color: var(--red); color: var(--red); }
  .badge.warn { border-color: var(--yellow); color: var(--yellow); }

  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(330px, 1fr)); gap: 16px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 16px; display: flex; flex-direction: column; gap: 12px; }
  .card h2 { font-size: 1rem; color: #e2e8f0; display: flex; justify-content: space-between; align-items: center; }

  .cam-box { width: 100%; aspect-ratio: 4/3; background: #020617; border-radius: 8px; overflow: hidden; display: flex; align-items: center; justify-content: center; color: var(--muted); position: relative; }
  .cam-box img { width: 100%; height: 100%; object-fit: contain; display: none; }

  .row { display: flex; gap: 8px; flex-wrap: wrap; align-items: center; }
  .temp-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .temp-box { background: #0f172a; border: 1px solid var(--border); border-radius: 8px; padding: 10px; }
  .temp-label { font-size: 0.75rem; color: var(--muted); }
  .temp-val { font-size: 1.35rem; font-weight: 700; margin: 2px 0; }
  .temp-target { font-size: 0.8rem; color: var(--muted); }

  button { cursor: pointer; border: none; border-radius: 8px; padding: 8px 12px; font-size: 0.85rem; font-weight: 600; color: #fff; background: var(--primary); transition: 0.15s; }
  button:hover { background: var(--primary-h); }
  button:disabled { opacity: 0.45; cursor: not-allowed; }
  button.sec { background: #334155; }
  button.sec:hover { background: #475569; }
  button.green { background: #16a34a; }
  button.green:hover { background: #15803d; }
  button.yellow { background: #ca8a04; }
  button.yellow:hover { background: #a16207; }
  button.red { background: #dc2626; }
  button.red:hover { background: #b91c1c; }

  input[type="text"], input[type="number"], input[type="password"] {
    background: #0f172a; border: 1px solid var(--border); color: var(--text);
    border-radius: 8px; padding: 7px 10px; font-size: 0.85rem; outline: none;
  }
  input:focus { border-color: var(--primary); }

  .progress-wrap { background: #0f172a; border-radius: 999px; height: 14px; overflow: hidden; border: 1px solid var(--border); }
  .progress-bar { height: 100%; background: linear-gradient(90deg, #3b82f6, #22c55e); width: 0%; transition: width 0.3s; }

  .dropzone { border: 2px dashed var(--border); border-radius: 10px; padding: 18px; text-align: center; color: var(--muted); cursor: pointer; transition: 0.15s; }
  .dropzone.drag { border-color: var(--primary); background: rgba(59,130,246,0.1); color: var(--text); }

  .file-list { max-height: 240px; overflow-y: auto; display: flex; flex-direction: column; gap: 6px; }
  .file-item { display: flex; justify-content: space-between; align-items: center; gap: 8px; background: #0f172a; border: 1px solid var(--border); border-radius: 8px; padding: 8px 10px; font-size: 0.85rem; }
  .file-name { overflow: hidden; text-overflow: ellipsis; white-space: nowrap; flex: 1; }
  .file-size { color: var(--muted); font-size: 0.75rem; white-space: nowrap; }

  .jog-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; max-width: 210px; }
  .console { background: #020617; border: 1px solid var(--border); border-radius: 8px; padding: 10px; height: 180px; overflow-y: auto; font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-size: 0.78rem; color: #cbd5e1; white-space: pre-wrap; }

  .modal { position: fixed; inset: 0; background: rgba(0,0,0,0.75); display: none; align-items: center; justify-content: center; z-index: 99; }
  .modal-box { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 20px; width: 320px; display: flex; flex-direction: column; gap: 12px; }
</style>
</head>
<body>
<div class="container">
  <header>
    <h1>Ender-3 V3 SE Server</h1>
    <div class="badges">
      <span id="b-usb" class="badge err">USB: 미연결</span>
      <span id="b-state" class="badge">상태: IDLE</span>
      <span id="b-storage" class="badge">저장소: -</span>
      <span id="b-wifi" class="badge">Wi-Fi: -</span>
    </div>
  </header>

  <div class="grid">
    <!-- 1. 카메라 모니터링 -->
    <div class="card">
      <h2>
        <span>카메라 모니터링</span>
        <div class="row">
          <button class="sec" onclick="toggleStream()" id="btn-stream">스트림 시작</button>
          <button class="sec" onclick="takeSnapshot()">스냅샷</button>
        </div>
      </h2>
      <div class="cam-box">
        <span id="cam-placeholder">카메라 대기 중 (스트림 시작 클릭)</span>
        <img id="cam-img" alt="Camera Stream">
      </div>
    </div>

    <!-- 2. 온도 & 출력 상태 -->
    <div class="card">
      <h2>
        <span>온도 & 출력 상태</span>
        <button class="red" onclick="emergencyStop()">비상정지 (M112)</button>
      </h2>
      <div class="temp-grid">
        <div class="temp-box">
          <div class="temp-label">노즐 (Nozzle)</div>
          <div class="temp-val"><span id="t-noz">0.0</span>°C</div>
          <div class="temp-target">목표: <span id="t-noz-tar">0</span>°C</div>
          <div class="row" style="margin-top:6px;">
            <input type="number" id="in-noz" placeholder="200" style="width:72px;">
            <button class="sec" onclick="setTemp('M104', 'in-noz')">설정</button>
          </div>
        </div>
        <div class="temp-box">
          <div class="temp-label">베드 (Bed)</div>
          <div class="temp-val"><span id="t-bed">0.0</span>°C</div>
          <div class="temp-target">목표: <span id="t-bed-tar">0</span>°C</div>
          <div class="row" style="margin-top:6px;">
            <input type="number" id="in-bed" placeholder="60" style="width:72px;">
            <button class="sec" onclick="setTemp('M140', 'in-bed')">설정</button>
          </div>
        </div>
      </div>
      <div class="row">
        <button class="sec" onclick="preheat(200,60)">PLA 예열 (200/60)</button>
        <button class="sec" onclick="preheat(240,80)">PETG 예열 (240/80)</button>
        <button class="sec" onclick="preheat(0,0)">냉각 (0/0)</button>
      </div>

      <div style="border-top:1px solid var(--border); padding-top:10px;">
        <div class="row" style="justify-content:space-between; font-size:0.85rem; margin-bottom:6px;">
          <span id="p-file">출력 중인 파일 없음</span>
          <span id="p-pct">0%</span>
        </div>
        <div class="progress-wrap"><div class="progress-bar" id="p-bar"></div></div>
        <div class="row" style="justify-content:space-between; font-size:0.78rem; color:var(--muted); margin-top:4px;">
          <span id="p-time">경과: 00:00:00</span>
          <span id="p-lines">라인: 0</span>
        </div>
        <div class="row" style="margin-top:10px;">
          <button class="yellow" id="btn-pause" onclick="apiPost('/api/print/pause')" disabled>일시정지</button>
          <button class="green" id="btn-resume" onclick="apiPost('/api/print/resume')" disabled>재개</button>
          <button class="red" id="btn-cancel" onclick="cancelPrint()" disabled>출력 취소</button>
        </div>
      </div>
    </div>

    <!-- 3. G-code 업로드 & 파일 관리 -->
    <div class="card">
      <h2>
        <span>G-code 파일</span>
        <button class="sec" onclick="loadFiles()">새로고침</button>
      </h2>
      <div class="dropzone" id="dropzone" onclick="document.getElementById('file-input').click()">
        여기로 <b>.gcode</b> 파일을 드래그하거나 클릭하여 업로드
        <input type="file" id="file-input" accept=".gcode,.gco,.gc" style="display:none" onchange="uploadFile(this.files[0])">
      </div>
      <div id="upload-wrap" style="display:none;">
        <div class="row" style="justify-content:space-between; font-size:0.8rem; margin-bottom:4px;">
          <span id="upload-name">업로드 중...</span>
          <span id="upload-pct">0%</span>
        </div>
        <div class="progress-wrap"><div class="progress-bar" id="upload-bar"></div></div>
      </div>
      <div class="file-list" id="file-list">
        <div style="color:var(--muted); font-size:0.85rem;">파일 목록 불러오는 중...</div>
      </div>
    </div>

    <!-- 4. 프린터 제어 & G-code 터미널 -->
    <div class="card">
      <h2><span>수동 제어 & 터미널</span></h2>
      <div class="row" style="justify-content:space-between; align-items:flex-start;">
        <div>
          <div style="font-size:0.78rem; color:var(--muted); margin-bottom:6px;">XY 이동 (10mm)</div>
          <div class="jog-grid">
            <div></div><button class="sec" onclick="jog('Y',10)">Y+</button><div></div>
            <button class="sec" onclick="jog('X',-10)">X-</button>
            <button onclick="sendCmd('G28')">Home</button>
            <button class="sec" onclick="jog('X',10)">X+</button>
            <div></div><button class="sec" onclick="jog('Y',-10)">Y-</button><div></div>
          </div>
        </div>
        <div style="display:flex; flex-direction:column; gap:6px;">
          <div style="font-size:0.78rem; color:var(--muted);">Z 이동 / 기타</div>
          <div class="row">
            <button class="sec" onclick="jog('Z',10)">Z +10</button>
            <button class="sec" onclick="jog('Z',-10)">Z -10</button>
          </div>
          <div class="row">
            <button class="sec" onclick="sendCmd('M106 S255')">팬 ON</button>
            <button class="sec" onclick="sendCmd('M107')">팬 OFF</button>
          </div>
          <button class="sec" onclick="sendCmd('M84')">모터 해제 (M84)</button>
        </div>
      </div>

      <div class="console" id="console"></div>
      <div class="row">
        <input type="text" id="cmd-input" placeholder="G-code 입력 (예: G28, M105, G29)" style="flex:1;" onkeydown="if(event.key==='Enter')sendManual()">
        <button onclick="sendManual()">전송</button>
      </div>
    </div>
  </div>
</div>

<!-- 로그인 모달 (비밀번호 설정 시 자동 표시) -->
<div class="modal" id="auth-modal">
  <div class="modal-box">
    <h3>서버 비밀번호 입력</h3>
    <input type="password" id="auth-pass" placeholder="비밀번호" onkeydown="if(event.key==='Enter')saveAuth()">
    <button onclick="saveAuth()">로그인</button>
  </div>
</div>

<script>
let authToken = localStorage.getItem('ender_auth') || '';
let streaming = false;
let camPort = 81;

function authHeaders(extra = {}) {
  const h = Object.assign({}, extra);
  if (authToken) h['X-Auth-Token'] = authToken;
  return h;
}

function showAuth() {
  document.getElementById('auth-modal').style.display = 'flex';
}
function saveAuth() {
  authToken = document.getElementById('auth-pass').value;
  localStorage.setItem('ender_auth', authToken);
  document.getElementById('auth-modal').style.display = 'none';
  pollStatus();
  loadFiles();
}

async function apiGet(url) {
  const r = await fetch(url, { headers: authHeaders() });
  if (r.status === 401) { showAuth(); throw new Error('Unauthorized'); }
  return r.json();
}
async function apiPost(url, body = null) {
  const opts = { method: 'POST', headers: authHeaders() };
  if (body !== null) {
    opts.headers['Content-Type'] = 'text/plain';
    opts.body = body;
  }
  const r = await fetch(url, { ...opts });
  if (r.status === 401) { showAuth(); throw new Error('Unauthorized'); }
  return r.json();
}

function fmtSize(b) {
  if (b < 1024) return b + ' B';
  if (b < 1048576) return (b / 1024).toFixed(1) + ' KB';
  return (b / 1048576).toFixed(2) + ' MB';
}
function fmtTime(sec) {
  const h = String(Math.floor(sec / 3600)).padStart(2, '0');
  const m = String(Math.floor((sec % 3600) / 60)).padStart(2, '0');
  const s = String(sec % 60).padStart(2, '0');
  return `${h}:${m}:${s}`;
}

async function pollStatus() {
  try {
    const d = await apiGet('/api/status');
    camPort = d.camPort || 81;

    const bUsb = document.getElementById('b-usb');
    bUsb.textContent = d.usbConnected ? ('USB: ' + d.usbDevice) : 'USB: 미연결';
    bUsb.className = 'badge ' + (d.usbConnected ? 'ok' : 'err');

    const bState = document.getElementById('b-state');
    bState.textContent = '상태: ' + d.state;
    bState.className = 'badge ' + (d.state === 'PRINTING' ? 'ok' : d.state === 'PAUSED' ? 'warn' : d.state === 'ERROR' ? 'err' : '');

    document.getElementById('b-storage').textContent =
      `저장소: ${d.storageType} (${fmtSize(d.storageUsed)} / ${fmtSize(d.storageTotal)})`;
    document.getElementById('b-wifi').textContent = `Wi-Fi: ${d.ip} (${d.rssi}dBm)`;

    document.getElementById('t-noz').textContent = d.nozzleTemp.toFixed(1);
    document.getElementById('t-noz-tar').textContent = d.nozzleTarget.toFixed(0);
    document.getElementById('t-bed').textContent = d.bedTemp.toFixed(1);
    document.getElementById('t-bed-tar').textContent = d.bedTarget.toFixed(0);

    const pct = d.fileBytesTotal > 0 ? Math.min(100, (d.fileBytesSent * 100 / d.fileBytesTotal)) : 0;
    document.getElementById('p-file').textContent = d.currentFile ? ('출력 중: ' + d.currentFile) : '출력 중인 파일 없음';
    document.getElementById('p-pct').textContent = pct.toFixed(1) + '%';
    document.getElementById('p-bar').style.width = pct.toFixed(1) + '%';
    document.getElementById('p-time').textContent = '경과: ' + fmtTime(d.elapsedSec || 0);
    document.getElementById('p-lines').textContent = '라인: ' + (d.linesSent || 0);

    document.getElementById('btn-pause').disabled  = (d.state !== 'PRINTING');
    document.getElementById('btn-resume').disabled = (d.state !== 'PAUSED');
    document.getElementById('btn-cancel').disabled = !(d.state === 'PRINTING' || d.state === 'PAUSED');
  } catch (e) {}
}

async function pollConsole() {
  try {
    const d = await apiGet('/api/console');
    const el = document.getElementById('console');
    const atBottom = el.scrollHeight - el.scrollTop - el.clientHeight < 25;
    el.textContent = (d.lines || []).join('\n');
    if (atBottom) el.scrollTop = el.scrollHeight;
  } catch (e) {}
}

async function loadFiles() {
  try {
    const d = await apiGet('/api/files');
    const list = document.getElementById('file-list');
    if (!d.files || d.files.length === 0) {
      list.innerHTML = '<div style="color:var(--muted); font-size:0.85rem;">업로드된 G-code 파일이 없습니다.</div>';
      return;
    }
    list.innerHTML = d.files.map(f => `
      <div class="file-item">
        <span class="file-name" title="${f.name}">${f.name}</span>
        <span class="file-size">${fmtSize(f.size)}</span>
        <button class="green" onclick="startPrint('${encodeURIComponent(f.name)}')">출력</button>
        <button class="red" onclick="deleteFile('${encodeURIComponent(f.name)}')">삭제</button>
      </div>
    `).join('');
  } catch (e) {}
}

function uploadFile(file) {
  if (!file) return;
  const wrap = document.getElementById('upload-wrap');
  const bar = document.getElementById('upload-bar');
  const pctEl = document.getElementById('upload-pct');
  document.getElementById('upload-name').textContent = '업로드 중: ' + file.name;
  wrap.style.display = 'block';
  bar.style.width = '0%';
  pctEl.textContent = '0%';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/upload?name=' + encodeURIComponent(file.name), true);
  if (authToken) xhr.setRequestHeader('X-Auth-Token', authToken);

  xhr.upload.onprogress = (e) => {
    if (e.lengthComputable) {
      const p = Math.round(e.loaded * 100 / e.total);
      bar.style.width = p + '%';
      pctEl.textContent = p + '%';
    }
  };
  xhr.onload = () => {
    if (xhr.status === 401) { showAuth(); return; }
    if (xhr.status === 200) {
      pctEl.textContent = '완료!';
      loadFiles();
      setTimeout(() => { wrap.style.display = 'none'; }, 1500);
    } else {
      alert('업로드 실패: ' + xhr.responseText);
      wrap.style.display = 'none';
    }
  };
  xhr.onerror = () => {
    alert('업로드 중 네트워크 오류 발생');
    wrap.style.display = 'none';
  };
  xhr.send(file);
}

async function startPrint(encName) {
  if (!confirm(decodeURIComponent(encName) + ' 출력을 시작할까요?')) return;
  const r = await apiPost('/api/print/start?name=' + encName);
  if (!r.ok) alert('출력 시작 실패: ' + (r.error || 'USB 연결 및 상태를 확인하세요'));
  pollStatus();
}

async function deleteFile(encName) {
  if (!confirm(decodeURIComponent(encName) + ' 파일을 삭제할까요?')) return;
  const r = await fetch('/api/files?name=' + encName, { method: 'DELETE', headers: authHeaders() });
  if (r.status === 401) { showAuth(); return; }
  loadFiles();
}

async function cancelPrint() {
  if (!confirm('현재 출력을 취소할까요?')) return;
  await apiPost('/api/print/cancel');
  pollStatus();
}

async function emergencyStop() {
  if (!confirm('비상정지(M112)를 전송할까요? 프린터를 재부팅해야 복구됩니다.')) return;
  await apiPost('/api/print/estop');
}

async function sendCmd(cmd) {
  await apiPost('/api/command', cmd);
}
async function sendManual() {
  const el = document.getElementById('cmd-input');
  const v = el.value.trim();
  if (!v) return;
  el.value = '';
  await sendCmd(v);
  pollConsole();
}
async function setTemp(code, inputId) {
  const v = document.getElementById(inputId).value;
  if (v === '') return;
  await sendCmd(`${code} S${v}`);
}
async function preheat(noz, bed) {
  await sendCmd(`M104 S${noz}`);
  await sendCmd(`M140 S${bed}`);
}
async function jog(axis, dist) {
  await sendCmd('G91');
  await sendCmd(`G1 ${axis}${dist} F${axis === 'Z' ? 600 : 3000}`);
  await sendCmd('G90');
}

function toggleStream() {
  const img = document.getElementById('cam-img');
  const ph = document.getElementById('cam-placeholder');
  const btn = document.getElementById('btn-stream');
  if (!streaming) {
    img.src = `http://${window.location.hostname}:${camPort}/stream`;
    img.style.display = 'block';
    ph.style.display = 'none';
    btn.textContent = '스트림 중지';
    streaming = true;
  } else {
    img.src = '';
    img.style.display = 'none';
    ph.style.display = 'block';
    btn.textContent = '스트림 시작';
    streaming = false;
  }
}
function takeSnapshot() {
  window.open(`http://${window.location.hostname}:${camPort}/capture`, '_blank');
}

// Drag & drop upload
const dz = document.getElementById('dropzone');
dz.addEventListener('dragover', e => { e.preventDefault(); dz.classList.add('drag'); });
dz.addEventListener('dragleave', () => dz.classList.remove('drag'));
dz.addEventListener('drop', e => {
  e.preventDefault();
  dz.classList.remove('drag');
  if (e.dataTransfer.files.length > 0) uploadFile(e.dataTransfer.files[0]);
});

pollStatus();
loadFiles();
pollConsole();
setInterval(pollStatus, 2000);
setInterval(pollConsole, 2000);
</script>
</body>
</html>
)rawliteral";
