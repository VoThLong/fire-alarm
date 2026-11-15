# Payload schema B7 — hợp đồng firmware ↔ web (ĐÃ CHỐT)

**Trạng thái: CHỐT ngày 15/11/2026** — kết thúc mục B7 trong
[báo cáo firmware 2026-11-14](../firmware/bao_cao_firmware_bao_chay_2026-11-14.md).
Áp dụng cho firmware `rak11720` (commit `22ab31f`, fire alarm firmware 14/11).
Schema khớp **nguyên văn code firmware hiện có** — không cần đổi firmware.

## 1. Schema

Mọi uplink đi trên **FPort 2**; server phân biệt loại bằng **độ dài** payload:

| FPort | Độ dài | Loại | Nội dung | Loại LoRaWAN |
|---|---|---|---|---|
| 2 | 4 byte | **heartbeat** | bộ đếm **u32 big-endian**, bắt đầu `0`, **reset về 0 khi thiết bị reboot** | unconfirmed |
| 2 | 1 byte | **alarm event** | `0x01` = bắt đầu báo động · `0x02` = xóa báo động | confirmed |
| khác | khác | **decode_error** | không thuộc schema — server lưu raw + lý do, không crash | — |

### Ví dụ

| Bytes trên wire | Giải mã |
|---|---|
| `00 00 00 00` | heartbeat #0 (nhịp đầu sau boot) |
| `00 00 00 2A` | heartbeat #42 |
| `00 00 03 E9` | heartbeat #1001 |
| `FF FF FF FF` | heartbeat #4294967295 (tràn sau ~4 năm heartbeat 30 s — không cần lo) |
| `01` | báo động BẮT ĐẦU |
| `02` | báo động ĐÃ XÓA |

Nguồn chân lý phía firmware:

- heartbeat: `firmware/rak11720/src/main.c` (4 byte `heartbeat_seq >> 24..0`, port 2, unconfirmed)
- alarm: `firmware/rak11720/src/app_smoke.c` (`PAYLOAD_ALARM` 0x01 / `PAYLOAD_CLEAR` 0x02, port 2, confirmed — chỉ state machine khói được gửi, test SWD không gây uplink giả)

## 2. Quy tắc phía web/server

1. **Liveness theo thời gian, KHÔNG theo counter**: thiết bị coi là *offline*
   khi không có uplink nào quá `OFFLINE_AFTER_S` (mặc định 120 s = 4 nhịp
   heartbeat 30 s). Counter không dùng để đo sống/chết vì nó reset khi reboot.
2. **Counter chỉ dùng để phát mất gói trong cùng một phiên boot.** Counter
   giảm so với nhịp trước = thiết bị vừa reboot — hiển thị bình thường,
   KHÔNG coi là lỗi dữ liệu.
3. **Báo động được ghim (latched)**: chỉ uplink `0x02` từ chính thiết bị mới
   xóa trạng thái báo động. Nếu thiết bị chết giữa lúc báo động → dashboard
   vẫn báo đỏ kèm trạng thái offline (đúng bản chất: không ai được phép
   "tắt" báo động cháy từ phía server).
4. **decode_error không ảnh hưởng trạng thái**: lưu `kind = decode_error`
   + `note` (lý do) + `raw_hex` để soi lại; device vẫn cập nhật last_seen
   (thiết bị vẫn sống, chỉ payload lạ — thường là firmware mới chưa đồng bộ
   schema, hoặc nhiễu).

## 3. Decoder JS dán vào TTN Console

Console → Application `fire-alarm-ce224` → (từng device hoặc application-level)
**Payload formatters** → **Custom JavaScript formatter**:

```js
// Payload schema B7 — docs/web/PAYLOAD_B7.md (đồng bộ với web/src/decode.js)
function decodeUplink(input) {
  var bytes = input.bytes;
  var fPort = input.fPort;
  if (fPort !== 2) {
    return { data: {}, errors: ['FPort ' + fPort + ' khong thuoc schema B7'] };
  }
  if (bytes.length === 4) {
    var counter = ((bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3]) >>> 0;
    return { data: { type: 'heartbeat', counter: counter } };
  }
  if (bytes.length === 1) {
    if (bytes[0] === 0x01) return { data: { type: 'alarm_start' } };
    if (bytes[0] === 0x02) return { data: { type: 'alarm_clear' } };
    return { data: {}, errors: ['Ma bao dong 0x' + bytes[0].toString(16) + ' khong ro'] };
  }
  return { data: {}, errors: ['Do dai ' + bytes.length + ' byte khong thuoc schema B7'] };
}
```

> Formatter trên TTN chỉ để **con người xem decoded** trên console. Server
> (`web/src/decode.js`) decode độc lập từ `frm_payload` — nếu sửa schema,
> phải sửa **cả hai nơi** và cập nhật doc này.

## 4. Downlink (ĐỀ XUẤT TƯƠNG LAI — chưa cài trong firmware)

Firmware hiện tại **uplink-only**: không có handler nhận downlink, nên
dashboard v1 **chỉ quan sát**, không có nút "xóa báo động từ xa".

Khi firmware bổ sung RX (LBM event downlink), đề xuất:

- FPort 2, 1 byte: `0x02` = server yêu cầu thiết bị xóa báo động từ xa.
- Gửi qua MQTT topic `v3/fire-alarm-ce224@ttn/devices/{device-id}/down/push`:

  ```json
  {
    "downlinks": [
      { "f_port": 2, "frm_payload": "Ag==", "confirmed": true, "priority": "HIGHEST" }
    ]
  }
  ```

  (`Ag==` = base64 của `0x02`; API key cần thêm quyền
  "Write downlink application traffic" — xem [TTN_INTEGRATION.md](TTN_INTEGRATION.md).)
- Lưu ý Class A: thiết bị chỉ mở cửa sổ RX **ngay sau một uplink** — với
  heartbeat 30 s, lệnh xuống chờ tối đa ~30 s là có cửa sổ.
- Khi cài: cập nhật mục này + firmware docs; schema uplink giữ nguyên.
