'use strict';

// Dashboard báo cháy LoRaWAN — vanilla JS, dữ liệu live qua SSE (/api/events).

const $ = (id) => document.getElementById(id);
const esc = (s) =>
  String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

const state = {
  devices: [],
  selected: null, // dev_eui đang xem
  uplinks: [],    // uplink của thiết bị đang chọn (mới nhất trước)
  soundOn: localStorage.getItem('fa_sound') === '1',
  chart: null,
};

const KIND_LABEL = {
  heartbeat: 'heartbeat',
  alarm_start: 'BÁO ĐỘNG',
  alarm_clear: 'xóa báo động',
  decode_error: 'lỗi giải mã',
};

// ---------- định dạng ----------
function fmtTime(ms) {
  return new Date(ms).toLocaleTimeString('vi-VN', { hour12: false });
}
function fmtAgo(ms) {
  const s = Math.max(0, Math.round((Date.now() - ms) / 1000));
  if (s < 60) return `${s} giây trước`;
  if (s < 3600) return `${Math.floor(s / 60)} phút trước`;
  if (s < 86400) return `${Math.floor(s / 3600)} giờ trước`;
  return `${Math.floor(s / 86400)} ngày trước`;
}
function deviceName(eui) {
  const d = state.devices.find((x) => x.dev_eui === eui);
  return d?.device_id ?? eui;
}

// ---------- âm thanh báo động (3 tiếng + nghỉ, kiểu EN 54-3) ----------
let audioCtx = null;
function beepAt(offsetSec, dur = 0.55) {
  const osc = audioCtx.createOscillator();
  const gain = audioCtx.createGain();
  osc.type = 'square';
  osc.frequency.value = 850;
  const t0 = audioCtx.currentTime + offsetSec;
  gain.gain.setValueAtTime(0.12, t0);
  gain.gain.setValueAtTime(0, t0 + dur);
  osc.connect(gain).connect(audioCtx.destination);
  osc.start(t0);
  osc.stop(t0 + dur + 0.02);
}
function anyAlarm() {
  return state.devices.some((d) => d.alarm_active);
}
setInterval(() => {
  if (state.soundOn && anyAlarm() && audioCtx) {
    beepAt(0);
    beepAt(1.1);
    beepAt(2.2);
  }
}, 6000);

function applySoundButton() {
  const btn = $('sound-btn');
  btn.textContent = state.soundOn ? '🔊 Âm thanh: BẬT' : '🔇 Âm thanh: TẮT';
  btn.classList.toggle('on', state.soundOn);
}
$('sound-btn').onclick = () => {
  state.soundOn = !state.soundOn;
  localStorage.setItem('fa_sound', state.soundOn ? '1' : '0');
  // AudioContext chỉ tạo trong cú click (chính sách autoplay của trình duyệt)
  if (state.soundOn && !audioCtx) {
    audioCtx = new (window.AudioContext || window.webkitAudioContext)();
  }
  audioCtx?.resume();
  applySoundButton();
};

// ---------- banner báo động ----------
function updateBanner() {
  const alarms = state.devices.filter((d) => d.alarm_active);
  const banner = $('alarm-banner');
  if (!alarms.length) {
    banner.classList.add('hidden');
    return;
  }
  banner.classList.remove('hidden');
  $('alarm-detail').textContent = alarms
    .map((d) => `${deviceName(d.dev_eui)} — từ ${fmtTime(d.alarm_since)} (${fmtAgo(d.alarm_since)})`)
    .join(' · ');
}

// ---------- thẻ thiết bị ----------
function renderDevices() {
  const wrap = $('devices');
  if (!state.devices.length) {
    wrap.innerHTML =
      '<div class="empty">Chưa có thiết bị nào. Chờ uplink đầu tiên từ TTN — hoặc chạy dev với SIMULATE=1 (xem web/README.md).</div>';
    updateBanner();
    return;
  }
  wrap.innerHTML = state.devices
    .map((d) => {
      const stateLabel = d.state === 'alarm' ? 'BÁO ĐỘNG' : d.state === 'online' ? 'Online' : 'Offline';
      return `
      <div class="device-card state-${d.state} ${d.dev_eui === state.selected ? 'selected' : ''}" data-eui="${esc(d.dev_eui)}">
        <h3>${esc(deviceName(d.dev_eui))} <span class="chip ${d.state}">${stateLabel}</span></h3>
        <div class="device-meta">
          Bộ đếm #${d.last_counter ?? '–'} ·
          RSSI ${d.last_rssi != null ? Math.round(d.last_rssi) + ' dBm' : '–'} ·
          SNR ${d.last_snr != null ? d.last_snr.toFixed(1) + ' dB' : '–'}
        </div>
        <div class="device-meta">Cập nhật ${fmtAgo(d.last_seen)}</div>
        <div class="device-eui">${esc(d.dev_eui)}</div>
        ${d.alarm_active ? `<div class="device-alarm-line">🔥 Báo động từ ${fmtTime(d.alarm_since)}</div>` : ''}
      </div>`;
    })
    .join('');
  wrap.querySelectorAll('.device-card').forEach((el) => {
    el.onclick = () => {
      state.selected = el.dataset.eui;
      onSelectionChanged();
    };
  });
  updateBanner();
}

// ---------- bảng uplink + chart ----------
function renderUplinks() {
  $('uplink-sub').textContent = state.selected ? `— ${deviceName(state.selected)}` : '';
  $('uplinks-body').innerHTML = state.uplinks
    .map(
      (u) => `
      <tr class="kind-${esc(u.kind)}" title="${esc(u.note || '')}">
        <td class="muted">${fmtTime(u.received_at)}</td>
        <td>${esc(deviceName(u.dev_eui))}</td>
        <td><span class="chip kind-${esc(u.kind)}">${KIND_LABEL[u.kind] ?? esc(u.kind)}</span></td>
        <td class="hex">${esc(u.raw_hex || '')}</td>
        <td>${u.counter != null ? '#' + u.counter : '–'}</td>
        <td>${u.rssi != null ? Math.round(u.rssi) + ' dBm' : '–'}</td>
        <td>${u.snr != null ? u.snr.toFixed(1) + ' dB' : '–'}</td>
      </tr>`
    )
    .join('');
}

function renderChart() {
  const d = state.devices.find((x) => x.dev_eui === state.selected);
  let title = d ? `Nhịp heartbeat — ${d.device_id ?? d.dev_eui}` : 'Nhịp heartbeat';
  const pts = state.uplinks.filter((u) => u.kind === 'heartbeat').slice(0, 100).reverse();
  const labels = pts.map((u) => fmtTime(u.received_at));
  const data = pts.map((u) => u.counter);

  if (!window.Chart) {
    $('chart-title').textContent = title + ' (Chart.js CDN không tải được)';
    return;
  }
  $('chart-title').textContent = title;
  if (!state.chart) {
    state.chart = new Chart($('hb-chart'), {
      type: 'line',
      data: {
        labels,
        datasets: [
          {
            label: 'Bộ đếm heartbeat',
            data,
            borderColor: '#3e63dd',
            backgroundColor: 'rgba(62,99,221,.15)',
            fill: true,
            pointRadius: 2,
            tension: 0.25,
          },
        ],
      },
      options: {
        animation: false,
        scales: {
          x: { ticks: { color: '#8b94a3', maxTicksLimit: 8 }, grid: { color: '#262d37' } },
          y: { ticks: { color: '#8b94a3' }, grid: { color: '#262d37' } },
        },
        plugins: { legend: { display: false } },
      },
    });
  } else {
    state.chart.data.labels = labels;
    state.chart.data.datasets[0].data = data;
    state.chart.update();
  }
}

// ---------- nạp dữ liệu ----------
async function refreshDevices() {
  try {
    const r = await fetch('/api/devices');
    if (!r.ok) return;
    state.devices = await r.json();
    if (!state.selected && state.devices.length) state.selected = state.devices[0].dev_eui;
    renderDevices();
  } catch {
    /* server tạm mất — SSE status sẽ báo */
  }
}

async function refreshUplinks() {
  if (!state.selected) {
    state.uplinks = [];
    renderUplinks();
    renderChart();
    return;
  }
  try {
    const r = await fetch(`/api/devices/${encodeURIComponent(state.selected)}/uplinks?limit=150`);
    if (!r.ok) return;
    state.uplinks = await r.json();
    renderUplinks();
    renderChart();
  } catch {
    /* như trên */
  }
}

function onSelectionChanged() {
  renderDevices();
  refreshUplinks();
}

// ---------- SSE ----------
function connectSSE() {
  const es = new EventSource('/api/events');
  const st = $('conn-status');
  es.onopen = () => {
    st.textContent = '● Live (SSE)';
    st.className = 'conn-status live';
  };
  es.onerror = () => {
    st.textContent = '● Mất kết nối — đang thử lại…';
    st.className = 'conn-status down';
  };
  es.onmessage = (e) => {
    let ev;
    try {
      ev = JSON.parse(e.data);
    } catch {
      return;
    }
    if (ev.type !== 'uplink') return;
    refreshDevices();
    if (state.selected && ev.devEui === state.selected) {
      state.uplinks.unshift({
        dev_eui: ev.devEui,
        received_at: ev.at,
        kind: ev.kind,
        counter: ev.counter,
        note: ev.note,
        raw_hex: ev.rawHex,
        rssi: ev.rssi,
        snr: ev.snr,
      });
      if (state.uplinks.length > 150) state.uplinks.pop();
      renderUplinks();
      renderChart();
    }
  };
}

// ---------- khởi động ----------
applySoundButton();
refreshDevices().then(refreshUplinks);
connectSSE();
setInterval(refreshDevices, 10_000); // cập nhật "x giây trước" + chuyển online/offline theo thời gian
