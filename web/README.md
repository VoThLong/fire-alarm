# web/ — Dashboard + backend cho hệ thống báo cháy LoRaWAN

Server Node.js duy nhất làm cả 3 việc: **kéo dữ liệu TTN về (MQTT pull)**,
**lưu SQLite** và **phục vụ dashboard** (API + SSE realtime + trang HTML/JS).
Chi tiết kiến trúc & deploy: [docs/web/](../docs/web/).

```
web/
├── src/
│   ├── server.js    Express: /api/* + SSE /api/events + static
│   ├── ttn.js       MQTT client (TTN eu1, TLS 8883, topic v3/{app}@ttn/devices/+/up)
│   ├── ingest.js    đường ống chung: decode → SQLite → broadcast SSE
│   ├── decode.js    payload schema B7 (FPort 2: heartbeat 4B / alarm 1B)
│   ├── db.js        better-sqlite3, file data/firealarm.db (WAL)
│   └── simulate.js  nhồi dữ liệu GIẢ khi dev (SIMULATE=1)
├── public/          dashboard: index.html + app.js + style.css (vanilla JS + Chart.js CDN)
├── data/            SQLite (gitignored — volume Docker trỏ vào đây)
└── Dockerfile · docker-compose.yml · .env.example
```

## Chạy dev (không cần TTN, không cần API key)

```bash
cd web
npm install
SIMULATE=1 npm start          # nhồi heartbeat giả mỗi 5 s cho demo-rak11720
# mở http://localhost:3000
# test báo động: POST /api/sim/alarm/start rồi /api/sim/alarm/clear
```

## Chạy thật (kéo dữ liệu TTN)

1. Tạo API key theo [docs/web/TTN_INTEGRATION.md](../docs/web/TTN_INTEGRATION.md).
2. `cp .env.example .env` rồi điền `TTN_APP_API_KEY` (+ `ADMIN_USER`/`ADMIN_PASS`).
3. `npm start` — log phải có `TTN MQTT connected`, sau đó heartbeat thật của
   DevEUI `70B3D57ED0079C23` xuất hiện mỗi 30 s.

## Chạy bằng Docker (cách deploy lên VPS)

Xem từng bước trong [docs/web/DEPLOY.md](../docs/web/DEPLOY.md). Ngắn gọn:

```bash
cp .env.example .env && nano .env
docker compose up -d --build
```

## Biến môi trường (`.env`)

| Biến | Mặc định | Ý nghĩa |
|---|---|---|
| `PORT` | `3000` | cổng HTTP |
| `TTN_MQTT_HOST` | `eu1.cloud.thethings.network` | cluster TTN (đọc từ URL console) |
| `TTN_APP_ID` | `fire-alarm-ce224` | application id |
| `TTN_TENANT` | `ttn` | tenant (username/topic dạng `{app}@{tenant}`); self-host để rỗng |
| `TTN_APP_API_KEY` | — | Application API key (`NNSXS...`), **secret** |
| `ADMIN_USER` / `ADMIN_PASS` | — | basic auth; trống 1 trong 2 = tắt đăng nhập |
| `OFFLINE_AFTER_S` | `120` | không có uplink quá N giây → offline |
| `RETENTION_DAYS` | `30` | xóa uplink cũ hơn N ngày |
| `SIMULATE` | `0` | `1` = nhồi dữ liệu giả — CHỈ dev, không bật trên VPS |
| `DATA_DIR` | `web/data` | nơi đặt SQLite |

## API

| Endpoint | Mô tả |
|---|---|
| `GET /api/health` | trạng thái server, `ttn: connected/disabled/reconnecting` |
| `GET /api/devices` | danh sách thiết bị + trạng thái `online/offline/alarm` |
| `GET /api/devices/{eui}/uplinks?limit=150` | uplink gần nhất (mới nhất trước) |
| `GET /api/events` | SSE realtime: `{type: "uplink"|"alarm"|"hello", ...}` |
| `POST /api/sim/alarm/start\|clear` | chỉ khi `SIMULATE=1` |

Payload schema B7: [docs/web/PAYLOAD_B7.md](../docs/web/PAYLOAD_B7.md).
