// Decoder payload schema B7 (docs/web/PAYLOAD_B7.md) — khớp code firmware rak11720:
//   - FPort 2, 4 byte: heartbeat, bộ đếm u32 big-endian, bắt đầu 0, reset khi reboot (unconfirmed).
//   - FPort 2, 1 byte : 0x01 bắt đầu báo động, 0x02 xóa báo động (confirmed, chỉ smoke thread gửi).
// Payload khác -> decode_error với lý do, KHÔNG ném exception để server vẫn lưu raw phục vụ soi.

export const ALARM_START = 0x01;
export const ALARM_CLEAR = 0x02;

export function decodePayload(fPort, bytes) {
  if (fPort !== 2) {
    return { kind: 'decode_error', reason: `FPort ${fPort} không thuộc schema B7` };
  }
  if (bytes.length === 4) {
    const counter =
      ((bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3]) >>> 0;
    return { kind: 'heartbeat', counter };
  }
  if (bytes.length === 1) {
    if (bytes[0] === ALARM_START) return { kind: 'alarm_start' };
    if (bytes[0] === ALARM_CLEAR) return { kind: 'alarm_clear' };
    return {
      kind: 'decode_error',
      reason: `mã báo động 0x${bytes[0].toString(16).padStart(2, '0')} không rõ`,
    };
  }
  return {
    kind: 'decode_error',
    reason: `độ dài ${bytes.length} byte không thuộc schema B7 (chỉ nhận 4 hoặc 1)`,
  };
}
