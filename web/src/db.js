// SQLite (better-sqlite3): file duy nhất data/firealarm.db, backup = copy file.
// Thời gian lưu dạng ms epoch (INTEGER) — chuyển sang ISO khi trả API.

import Database from 'better-sqlite3';
import fs from 'node:fs';
import path from 'node:path';

export function openDb(dataDir = './data') {
  fs.mkdirSync(dataDir, { recursive: true });
  const db = new Database(path.join(dataDir, 'firealarm.db'));
  db.pragma('journal_mode = WAL');

  db.exec(`
    CREATE TABLE IF NOT EXISTS devices (
      dev_eui      TEXT PRIMARY KEY,
      device_id    TEXT,
      first_seen   INTEGER NOT NULL,
      last_seen    INTEGER NOT NULL,
      last_counter INTEGER,
      last_rssi    REAL,
      last_snr     REAL,
      alarm_active INTEGER NOT NULL DEFAULT 0,
      alarm_since  INTEGER
    );

    CREATE TABLE IF NOT EXISTS uplinks (
      id          INTEGER PRIMARY KEY AUTOINCREMENT,
      dev_eui     TEXT NOT NULL,
      received_at INTEGER NOT NULL,
      fport       INTEGER,
      kind        TEXT NOT NULL,          -- heartbeat | alarm_start | alarm_clear | decode_error
      counter     INTEGER,                -- chỉ heartbeat
      note        TEXT,                   -- lý do decode_error
      raw_hex     TEXT,
      rssi        REAL,
      snr         REAL
    );

    CREATE INDEX IF NOT EXISTS idx_uplinks_eui_time ON uplinks (dev_eui, received_at DESC);
  `);

  const stmtInsertUplink = db.prepare(`
    INSERT INTO uplinks (dev_eui, received_at, fport, kind, counter, note, raw_hex, rssi, snr)
    VALUES (@devEui, @receivedAt, @fport, @kind, @counter, @note, @rawHex, @rssi, @snr)
  `);

  const stmtGetDevice = db.prepare('SELECT * FROM devices WHERE dev_eui = ?');
  const stmtListDevices = db.prepare('SELECT * FROM devices ORDER BY last_seen DESC');

  const stmtInsertDevice = db.prepare(`
    INSERT INTO devices (dev_eui, device_id, first_seen, last_seen, last_counter, last_rssi, last_snr)
    VALUES (@devEui, @deviceId, @ts, @ts, @counter, @rssi, @snr)
  `);
  const stmtUpdateDeviceSeen = db.prepare(`
    UPDATE devices SET
      device_id    = COALESCE(@deviceId, device_id),
      last_seen    = @ts,
      last_counter = COALESCE(@counter, last_counter),
      last_rssi    = COALESCE(@rssi, last_rssi),
      last_snr     = COALESCE(@snr, last_snr)
    WHERE dev_eui = @devEui
  `);
  const stmtSetAlarm = db.prepare(`
    UPDATE devices SET alarm_active = @active, alarm_since = @since WHERE dev_eui = @devEui
  `);

  const stmtListUplinks = db.prepare(`
    SELECT * FROM uplinks
    WHERE (@devEui IS NULL OR dev_eui = @devEui)
    ORDER BY received_at DESC, id DESC
    LIMIT @limit
  `);

  const stmtPrune = db.prepare('DELETE FROM uplinks WHERE received_at < @cutoff');

  function recordUplink(rec) {
    // Transaction: uplink + cập nhật device + bẫy báo động là một đơn vị.
    return db.transaction(() => {
      const info = stmtInsertUplink.run(rec);
      const dev = stmtGetDevice.get(rec.devEui);
      if (dev) {
        stmtUpdateDeviceSeen.run({
          devEui: rec.devEui,
          deviceId: rec.deviceId,
          ts: rec.receivedAt,
          counter: rec.counter,
          rssi: rec.rssi,
          snr: rec.snr,
        });
      } else {
        stmtInsertDevice.run({
          devEui: rec.devEui,
          deviceId: rec.deviceId,
          ts: rec.receivedAt,
          counter: rec.counter,
          rssi: rec.rssi,
          snr: rec.snr,
        });
      }
      if (rec.kind === 'alarm_start') {
        stmtSetAlarm.run({ devEui: rec.devEui, active: 1, since: rec.receivedAt });
      } else if (rec.kind === 'alarm_clear') {
        stmtSetAlarm.run({ devEui: rec.devEui, active: 0, since: null });
      }
      return info.lastInsertRowid;
    })();
  }

  function prune(retentionDays) {
    if (!retentionDays || retentionDays <= 0) return 0;
    const cutoff = Date.now() - retentionDays * 24 * 3600 * 1000;
    return stmtPrune.run({ cutoff }).changes;
  }

  function close() {
    db.close();
  }

  return {
    recordUplink,
    prune,
    close,
    getDevice: (eui) => stmtGetDevice.get(eui),
    listDevices: () => stmtListDevices.all(),
    listUplinks: ({ devEui = null, limit = 100 }) =>
      stmtListUplinks.all({ devEui, limit: Math.min(Math.max(1, limit), 500) }),
  };
}
