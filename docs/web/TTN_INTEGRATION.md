# Kéo dữ liệu TTN về VPS — chốt phương án MQTT pull

**Chốt ngày 15/11/2026:** server trên VPS **đang chủ động kết nối MQTT
outbound tới The Things Stack** và subscribe toàn bộ uplink của application.
Webhook và Storage integration bị loại (so sánh bên dưới).

## 1. So sánh 3 phương án

| Tiêu chí | **MQTT pull (CHỌN)** | Webhook | Storage integration |
|---|---|---|---|
| Chiều kết nối | **outbound** từ VPS ra TTN :8883 | TTN phải gọi **vào** VPS qua HTTP công khai | VPS polling API |
| Firewall VPS | không mở thêm cổng | phải mở + bảo vệ 1 endpoint HTTP | không mở cổng |
| Realtime | có (push qua MQTT) | có | không (poll) |
| Gửi downlink sau này | được, cùng connection | được (cần bảo vệ thêm) | không |
| Secret | API key (đặt trong `.env`) | secret URL + auth header | API key |
| Giới hạn dữ liệu | không | không | TTN chỉ giữ dữ liệu giới hạn |

Bối cảnh chốt: VPS 221.121.5.80 chỉ mở 80/443/22 ([Server_port_report.md](Server_port_report.md));
MQTT pull giữ nguyên hiện trạng firewall, app không đối mặt internet trực tiếp.

## 2. Tham số kết nối (đã chốt)

| Tham số | Giá trị | Ghi vào |
|---|---|---|
| Host | `eu1.cloud.thethings.network` | `TTN_MQTT_HOST` |
| Port | `8883` (TLS) | cố định trong code |
| Username | `fire-alarm-ce224@ttn` | sinh từ `TTN_APP_ID` + `TTN_TENANT` |
| Password | **Application API key** (`NNSXS...`) | `TTN_APP_API_KEY` |
| Topic subscribe | `v3/fire-alarm-ce224@ttn/devices/+/up` | sinh từ `TTN_APP_ID` + `TTN_TENANT` |
| Giao thức | MQTT 3.1.1, QoS 0 | mqtt.js tự lo |

> ⚠️ **Topic BẮT BUỘC chứa tenant** (`@ttn`) trên TTS Cloud — thiếu là broker
> trả SUBACK 128 (từ chối subscribe) dù kết nối và quyền đọc đều đúng. Đã
> đâm trúng và fix 15/11: single-topic `v3/fire-alarm-ce224/devices/+/up` →
> DENIED; `v3/fire-alarm-ce224@ttn/devices/+/up` → GRANTED. Self-host TTS
> không có tenant thì đặt `TTN_TENANT=` (rỗng).

Cluster đọc từ URL console khi đăng nhập (`eu1.cloud.thethings.network` → `eu1`).
App của nhóm dùng **eu1** (đã xác nhận 15/11).

## 3. Tạo API key trên TTN Console (làm 1 lần)

1. Đăng nhập console, mở thẳng:
   <https://eu1.cloud.thethings.network/console/applications/fire-alarm-ce224>
2. Menu trái → **API keys** → nút **+ Add API key**.
3. **Name**: `web-server-mqtt`.
4. Chọn **Grant individual rights**, tick đúng:
   - ✅ **Read application traffic (uplink and downlink)** — bắt buộc để subscribe uplink.
   - (Tùy chọn, cho tương lai) ✅ **Write downlink application traffic** — nếu
     định làm nút "xóa báo động từ xa" (xem [PAYLOAD_B7.md](PAYLOAD_B7.md) mục 4).
   - Không tick bất kỳ quyền Write/Edit/Delete nào khác.
5. **Create key** → copy key `NNSXS...` **NGAY LẬP TỨC** — rời trang là không
   xem lại được; mất thì tạo key mới.
6. Điền vào `web/.env` trên VPS:

   ```ini
   TTN_APP_ID=fire-alarm-ce224
   TTN_MQTT_HOST=eu1.cloud.thethings.network
   TTN_APP_API_KEY=NNSXS.xxxxxxxxxxxxxxxxxxxx
   ```

## 4. Bảo mật key

- Key là **secret** — chỉ nằm trong `web/.env` (đã gitignore, không commit).
- Rò rỉ (paste nhầm vào chat/log): vào console **API keys → delete key** rồi
  tạo key mới, cập nhật `.env`, `docker compose restart`.
- Quyền tối thiểu như trên: key lộ cũng chỉ **đọc được** dữ liệu, không sửa
  được device/application, không gửi được downlink (trừ khi tự tick thêm).

## 5. Bản đồ topic (tham khảo)

Server chỉ subscribe `+/up`. Các topic khác của cùng app (dùng khi mở rộng):

| Topic | Nội dung |
|---|---|
| `v3/fire-alarm-ce224@ttn/devices/{id}/up` | uplink (dữ liệu chính) |
| `.../devices/{id}/join` | sự kiện join OTAA |
| `.../devices/{id}/down/sent`, `/down/ack`, `/down/nack`, `/down/failed` | kết quả downlink |
| `.../devices/{id}/down/push` | (publish) xếp 1 downlink vào hàng đợi |
| `.../devices/{id}/down/replace` | (publish) thay toàn bộ hàng đợi downlink |

## 6. Debug nhanh không cần dashboard

Xem raw uplink ngay trên máy bất kỳ (cần `mosquitto-clients`):

```bash
KEY=$(grep TTN_APP_API_KEY web/.env | cut -d= -f2)
mosquitto_sub -h eu1.cloud.thethings.network -p 8883 \
  -u 'fire-alarm-ce224@ttn' -P "$KEY" \
  -t 'v3/fire-alarm-ce224@ttn/devices/+/up' -v | head -5
```

JSON envelope quan trọng nhất cho server: `end_device_ids.dev_eui`,
`end_device_ids.device_id`, `uplink_message.f_port`,
`uplink_message.frm_payload` (base64), `uplink_message.rx_metadata[].rssi/snr`,
`uplink_message.received_at`.

## 7. Troubleshooting

| Hiện tượng | Nguyên nhân thường gặp | Xử lý |
|---|---|---|
| Log server: `TTN MQTT error ... not authorized` | key sai / thiếu quyền / key đã bị xóa | tạo lại key theo mục 3, restart container |
| Log `subscribe fail (... Unspecified error)` lặp | topic thiếu tenant `@ttn`, hoặc key thiếu quyền đọc traffic | check topic có `@ttn` chưa; check quyền key trên console |
| Connected nhưng không có uplink | thiết bị hết nguồn / chưa join / heartbeat không tới | xem Live data của device trên TTN console trước, rồi mới nghi web |
| Server log `uplink ... decode_error` liên tục | firmware mới phát schema khác B7 | đồng bộ `web/src/decode.js` + [PAYLOAD_B7.md](PAYLOAD_B7.md) |
| Đổi cluster TTN | account chuyển vùng | sửa `TTN_MQTT_HOST` (và `TTN_TENANT` nếu khác) trong `.env` |
