// Đường ống chung cho MỌI nguồn uplink (MQTT thật từ TTN lẫn simulator):
// decode B7 -> lưu SQLite -> broadcast SSE cho dashboard.
// Tách riêng để simulator đi đúng đường dữ liệu thật.

import { decodePayload } from './decode.js';

function bytesToHex(bytes) {
  return Array.from(bytes, (b) => b.toString(16).padStart(2, '0'))
    .join(' ')
    .toUpperCase();
}

export function createIngest(db, broadcast, log = console) {
  return function ingest(up) {
    // up: { devEui, deviceId, fPort, bytes (Uint8Array/Buffer), rssi, snr, receivedAt }
    const receivedAt = up.receivedAt ?? Date.now();
    const decoded = decodePayload(up.fPort, up.bytes);
    const rawHex = bytesToHex(up.bytes);

    db.recordUplink({
      devEui: up.devEui,
      deviceId: up.deviceId,
      receivedAt,
      fport: up.fPort,
      kind: decoded.kind,
      counter: decoded.counter ?? null,
      note: decoded.reason ?? null,
      rawHex,
      rssi: up.rssi ?? null,
      snr: up.snr ?? null,
    });

    broadcast({
      type: 'uplink',
      devEui: up.devEui,
      deviceId: up.deviceId,
      kind: decoded.kind,
      counter: decoded.counter ?? null,
      note: decoded.reason ?? null,
      rawHex,
      rssi: up.rssi ?? null,
      snr: up.snr ?? null,
      at: receivedAt,
    });
    if (decoded.kind === 'alarm_start' || decoded.kind === 'alarm_clear') {
      broadcast({ type: 'alarm', devEui: up.devEui, deviceId: up.deviceId, kind: decoded.kind, at: receivedAt });
    }

    const label =
      decoded.kind === 'heartbeat'
        ? `heartbeat #${decoded.counter}`
        : decoded.kind === 'decode_error'
          ? `decode_error (${decoded.reason})`
          : decoded.kind;
    log.info(`uplink ${up.deviceId ?? up.devEui}: ${label} [${rawHex}] RSSI ${up.rssi ?? '?'} dBm SNR ${up.snr ?? '?'} dB`);
    return decoded;
  };
}
