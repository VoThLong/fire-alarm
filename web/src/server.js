// Fire-alarm LoRaWAN dashboard — HTTP API + SSE + static frontend.
// Nguồn dữ liệu: MQTT pull từ TTN (src/ttn.js) hoặc simulator dev (src/simulate.js).
// Chạy: npm start  (env xem web/.env.example)

import 'dotenv/config';
import crypto from 'node:crypto';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import express from 'express';
import { openDb } from './db.js';
import { createIngest } from './ingest.js';
import { createTtnClient, ttnState } from './ttn.js';
import { startSimulator } from './simulate.js';

const rootDir = path.dirname(fileURLToPath(import.meta.url)); // web/src
const webRoot = path.resolve(rootDir, '..'); // web/
const PORT = Number(process.env.PORT || 3000);
const OFFLINE_AFTER_MS = Number(process.env.OFFLINE_AFTER_S || 120) * 1000;
const RETENTION_DAYS = Number(process.env.RETENTION_DAYS || 30);
const SIMULATE = process.env.SIMULATE === '1';

const log = {
  info: (...a) => console.log(new Date().toISOString(), ...a),
  warn: (...a) => console.warn(new Date().toISOString(), ...a),
  error: (...a) => console.error(new Date().toISOString(), ...a),
};

const db = openDb(process.env.DATA_DIR || path.join(webRoot, 'data'));

// ---- SSE: đẩy event realtime cho dashboard ----
const sseClients = new Set();
function broadcast(event) {
  const frame = `data: ${JSON.stringify(event)}\n\n`;
  for (const res of sseClients) res.write(frame);
}

// ---- Đường dữ liệu chung: decode B7 -> SQLite -> SSE ----
const ingest = createIngest(db, broadcast, log);

const ttn = createTtnClient({
  host: process.env.TTN_MQTT_HOST || 'eu1.cloud.thethings.network',
  appId: process.env.TTN_APP_ID || 'fire-alarm-ce224',
  tenant: process.env.TTN_TENANT ?? 'ttn',
  apiKey: process.env.TTN_APP_API_KEY,
  onUplink: ingest,
  log,
});

let sim = null;
if (SIMULATE) sim = startSimulator(ingest, log);

// ---- Dọn uplink quá hạn ----
const prunedAtBoot = db.prune(RETENTION_DAYS);
if (prunedAtBoot) log.info(`prune: đã xóa ${prunedAtBoot} uplink quá ${RETENTION_DAYS} ngày`);
const pruneTimer = setInterval(() => db.prune(RETENTION_DAYS), 6 * 3600 * 1000);

// ---- HTTP ----
const app = express();
app.disable('x-powered-by');

function safeEq(a, b) {
  const ba = Buffer.from(String(a));
  const bb = Buffer.from(String(b));
  return ba.length === bb.length && crypto.timingSafeEqual(ba, bb);
}

// Basic auth tùy chọn: chỉ bật khi cả ADMIN_USER và ADMIN_PASS được đặt.
const adminUser = process.env.ADMIN_USER;
const adminPass = process.env.ADMIN_PASS;
if (adminUser && adminPass) {
  app.use((req, res, next) => {
    const m = /^Basic (.+)$/.exec(req.headers.authorization || '');
    if (m) {
      const [u, p] = Buffer.from(m[1], 'base64').toString().split(':');
      if (safeEq(u, adminUser) && safeEq(p, adminPass)) return next();
    }
    res.setHeader('WWW-Authenticate', 'Basic realm="fire-alarm"');
    res.status(401).send('Unauthorized');
  });
  log.info(`basic auth BẬT (user: ${adminUser})`);
} else {
  log.warn('basic auth TẮT — đặt ADMIN_USER + ADMIN_PASS trong .env trước khi mở ra internet');
}

function deviceView(d) {
  const now = Date.now();
  const online = now - d.last_seen < OFFLINE_AFTER_MS;
  return {
    ...d,
    online,
    // Báo động được "ghim" đến khi thiết bị tự gửi 0x02 — thiết bị chết vẫn phải báo đỏ.
    state: d.alarm_active ? 'alarm' : online ? 'online' : 'offline',
    last_seen_s_ago: Math.round((now - d.last_seen) / 1000),
  };
}

app.get('/api/health', (req, res) => {
  res.json({
    ok: true,
    uptime_s: Math.round(process.uptime()),
    ttn: ttnState(ttn),
    simulate: SIMULATE,
    devices: db.listDevices().length,
  });
});

app.get('/api/devices', (req, res) => {
  res.json(db.listDevices().map(deviceView));
});

app.get('/api/devices/:eui/uplinks', (req, res) => {
  const limit = Number(req.query.limit || 100);
  res.json(db.listUplinks({ devEui: req.params.eui, limit }));
});

app.get('/api/events', (req, res) => {
  res.set({
    'Content-Type': 'text/event-stream',
    'Cache-Control': 'no-cache',
    Connection: 'keep-alive',
    'X-Accel-Buffering': 'no', // không cho proxy đệm SSE
  });
  res.flushHeaders();
  res.write(`data: ${JSON.stringify({ type: 'hello', at: Date.now() })}\n\n`);
  sseClients.add(res);
  const ping = setInterval(() => res.write(': ping\n\n'), 25_000);
  req.on('close', () => {
    clearInterval(ping);
    sseClients.delete(res);
  });
});

if (SIMULATE) {
  app.post('/api/sim/alarm/start', (req, res) => {
    sim.alarmStart();
    res.json({ ok: true });
  });
  app.post('/api/sim/alarm/clear', (req, res) => {
    sim.alarmClear();
    res.json({ ok: true });
  });
}

app.use(express.static(path.join(webRoot, 'public')));
app.use('/api', (req, res) => res.status(404).json({ error: 'not found' }));

const server = app.listen(PORT, '0.0.0.0', () => {
  log.info(`dashboard: http://localhost:${PORT} (SSE /api/events)`);
});

// ---- Tắt gọn: nhả MQTT + SQLite ----
function shutdown() {
  log.info('đang tắt...');
  sim?.stop();
  clearInterval(pruneTimer);
  ttn?.end(true);
  server.close(() => process.exit(0));
  db.close();
  setTimeout(() => process.exit(0), 2000);
}
process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
