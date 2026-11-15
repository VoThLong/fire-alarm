// MQTT pull từ The Things Stack (chi tiết + cách tạo API key: docs/web/TTN_INTEGRATION.md).
// Chỉ kết nối outbound 8883/TLS -> không đụng firewall VPS. Reconnect tự động.

import mqtt from 'mqtt';

export function createTtnClient({ host, appId, tenant = 'ttn', apiKey, onUplink, log = console }) {
  if (!apiKey) {
    log.warn('TTN_APP_API_KEY trống — KHÔNG kết nối TTN. Dashboard sẽ chỉ sống với dữ liệu SIMULATE.');
    return null;
  }

  // TTS Cloud: username và TOPIC đều phải chứa tenant (v3/{app}@ttn/devices/+/up).
  // Self-host không có tenant: đặt TTN_TENANT= (rỗng).
  const who = tenant ? `${appId}@${tenant}` : appId;
  const topic = `v3/${who}/devices/+/up`;
  const client = mqtt.connect(`mqtts://${host}:8883`, {
    username: who,
    password: apiKey,
    reconnectPeriod: 5_000,
    connectTimeout: 15_000,
    clean: true,
  });

  // TTS đôi khi trả SUBACK 128 ngay sau khi key mới tạo / link chưa ổn định —
  // phải retry, không được bỏ vì mất luôn subscription đến lần reconnect sau.
  function trySubscribe() {
    client.subscribe(topic, { qos: 0 }, (err) => {
      if (err) {
        log.error(`TTN MQTT subscribe fail (${err.message}) — thử lại sau 10 s`);
        setTimeout(() => {
          if (client.connected) trySubscribe();
        }, 10_000);
      } else {
        log.info(`TTN MQTT subscribed: ${topic}`);
      }
    });
  }

  client.on('connect', () => {
    log.info(`TTN MQTT connected: ${host} as ${appId}@ttn`);
    trySubscribe();
  });
  client.on('reconnect', () => log.info('TTN MQTT reconnecting...'));
  client.on('close', () => log.info('TTN MQTT closed'));
  client.on('error', (err) => log.error(`TTN MQTT error: ${err.message}`));

  client.on('message', (topic, payload) => {
    let msg;
    try {
      msg = JSON.parse(payload.toString());
    } catch {
      log.error(`TTN MQTT: JSON hỏng trên ${topic}`);
      return;
    }
    const ids = msg.end_device_ids ?? {};
    const up = msg.uplink_message ?? {};
    const bytes = up.frm_payload ? Buffer.from(up.frm_payload, 'base64') : [];
    // Chọn gateway có SNR tốt nhất trong rx_metadata
    const rx = (up.rx_metadata ?? [])
      .filter((r) => Number.isFinite(r.rssi))
      .sort((a, b) => (b.snr ?? -999) - (a.snr ?? -999))[0];

    onUplink({
      devEui: ids.dev_eui ?? ids.device_id,
      deviceId: ids.device_id,
      fPort: up.f_port,
      bytes,
      rssi: rx?.rssi,
      snr: rx?.snr,
      receivedAt: up.received_at ? Date.parse(up.received_at) : Date.now(),
    });
  });

  return client;
}

export function ttnState(client) {
  if (!client) return 'disabled';
  if (client.connected) return 'connected';
  if (client.reconnecting) return 'reconnecting';
  return 'connecting';
}
