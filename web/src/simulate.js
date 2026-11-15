// Simulator dev: nhồi heartbeat/alarm GIẢ qua đúng đường ingest của server
// (dùng khi chưa có TTN API key). Bật bằng SIMULATE=1 — TUYỆT ĐỐI KHÔNG bật trên VPS.

function counterBytes(n) {
  return [
    (n >>> 24) & 0xff,
    (n >>> 16) & 0xff,
    (n >>> 8) & 0xff,
    n & 0xff,
  ];
}

export function startSimulator(ingest, log = console) {
  // DevEUI thật để dashboard demo khớp thiết bị thật; deviceId "demo-" để phân biệt trong UI.
  const devEui = process.env.SIM_DEV_EUI || '70B3D57ED0079C23';
  const deviceId = 'demo-rak11720';
  let counter = 0;

  const sendHeartbeat = () => {
    ingest({
      devEui,
      deviceId,
      fPort: 2,
      bytes: counterBytes(counter++),
      rssi: -(70 + Math.random() * 30), // -70..-100 dBm như thật
      snr: 5 + Math.random() * 7,
      receivedAt: Date.now(),
    });
  };

  sendHeartbeat();
  const timer = setInterval(sendHeartbeat, 5_000); // nhanh hơn thật (30 s) để demo/chart sống động

  log.warn(`SIMULATE=1 — nhồi dữ liệu GIẢ cho ${deviceId} (${devEui}), heartbeat mỗi 5 s.`);
  log.warn('Báo động giả: POST /api/sim/alarm/start và /api/sim/alarm/clear.');

  return {
    alarmStart: () =>
      ingest({ devEui, deviceId, fPort: 2, bytes: [0x01], rssi: -80, snr: 9, receivedAt: Date.now() }),
    alarmClear: () =>
      ingest({ devEui, deviceId, fPort: 2, bytes: [0x02], rssi: -80, snr: 9, receivedAt: Date.now() }),
    stop: () => clearInterval(timer),
  };
}
