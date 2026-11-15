# BÁO CÁO PHẦN WEB — DASHBOARD GIÁM SÁT THIẾT BỊ BÁO CHÁY LoRaWAN

**Phạm vi tài liệu:** phần web/server của hệ thống báo cháy — kéo dữ liệu
từ The Things Stack (TTN) về VPS, giải mã payload, lưu trữ, dashboard
giám sát thời gian thực và vận hành. Phần firmware được mô tả tại
`docs/firmware/bao_cao_firmware.md` — tài liệu này chỉ tham chiếu hợp đồng
payload B7 giữa hai phía. **Ngày cập nhật:** 15/11/2026. **Trạng thái web:**
đang chạy thật (live) trên VPS tại `http://221.121.5.80`, đã nhận và giải
mã đúng uplink từ thiết bị thật.

## MỤC LỤC

1. Tổng quan phần web
2. Cơ sở lý luận
   - 2.1 MQTT và mô hình pull · 2.2 Server-Sent Events · 2.3 SQLite · 2.4 Mô hình trạng thái phía nhận
3. Cơ sở kỹ thuật — thiết kế web
4. Kết quả kiểm chứng trên VPS
5. Khó khăn kỹ thuật và bài học
6. Hướng phát triển
7. Tài liệu tham khảo
- Phụ lục A — Lệnh thao tác chuẩn

---

## 1. TỔNG QUAN PHẦN WEB

### 1.1 Vai trò của web trong hệ thống

```mermaid
flowchart LR
    F["MCU RAK11720<br/>FIRMWARE — tài liệu riêng"]
    G[Gateway LoRaWAN]
    TTN["The Things Stack cluster eu1<br/>Network Server + Application Server"]
    W["Web server Node.js<br/>VPS 221.121.5.80<br/>PHẠM VI TÀI LIỆU NÀY"]
    DB[(SQLite<br/>web/data/firealarm.db)]
    B[Trình duyệt<br/>dashboard]
    F -->|"uplink LoRaWAN AS923-2<br/>FPort 2, payload B7"| G
    G --> TTN
    TTN -->|"MQTT pull, TLS :8883<br/>topic v3/fire-alarm-ce224@ttn/devices/+/up"| W
    W <--> DB
    W -->|"SSE /api/events + REST"| B
```

Web là khối quan sát và báo cáo của hệ thống: chủ động kéo mọi uplink từ
Application Server của TTN về, giải mã theo hợp đồng B7, lưu lịch sử vào
cơ sở dữ liệu và đẩy trạng thái thời gian thực lên dashboard. Thiết bị báo
cháy **không phụ thuộc** khối này — còi/LED tại chỗ do firmware độc lập
quyết định; web chỉ đọc và hiển thị. Tách biệt này được giữ ở cả hai đầu:
firmware không có handler downlink, web không có endpoint điều khiển.

### 1.2 Mục tiêu và yêu cầu kỹ thuật

| # | Yêu cầu | Kết quả đạt được |
|---|---|---|
| 1 | Kéo dữ liệu TTN realtime về VPS (MQTT pull, không mở thêm cổng inbound) | ✅ subscribed, uplink thật của DevEUI `70B3D57ED0079C23` chảy vào từng giây |
| 2 | Giải mã payload B7 độc lập với TTN console | ✅ heartbeat/alarm/decode_error đúng cả 4 đường thử |
| 3 | Lưu lịch sử uplink + trạng thái thiết bị | ✅ SQLite WAL, tự dọn quá 30 ngày |
| 4 | Dashboard thời gian thực không cần tải lại trang | ✅ SSE đẩy từng uplink; banner + biểu đồ tự cập nhật |
| 5 | Trạng thái báo động trung thực khi thiết bị chết | ✅ báo động latched — chỉ thiết bị mới xóa được |
| 6 | Secret không commit; auth cấu hình được | ✅ `.env` gitignored; basic auth bật/tắt bằng env |
| 7 | Deploy Docker trên VPS, tự khởi động lại | ✅ live `http://221.121.5.80`, `restart: unless-stopped` |
| 8 | Backup dữ liệu định kỳ | ✅ cron 03:30 hằng đêm, đã chạy thử có file backup |

### 1.3 Invariant thiết kế quan trọng nhất

> **Server chỉ quan sát — không bao giờ tự xóa trạng thái báo động.**

Invariant này bảo đảm ở cấp code, không phải ở quy ước vận hành: trường
`alarm_active` chỉ được đặt về 0 trong đúng một nhánh của `db.js` — khi
nhận uplink `kind === 'alarm_clear'` (`0x02`) từ **chính thiết bị đó**.
Không tồn tại endpoint HTTP nào ghi dữ liệu (toàn bộ API là GET; các
endpoint POST chỉ sinh ra khi `SIMULATE=1` — biến dev, không bật trên
VPS). Server restart, chết, thiếu dữ liệu đều không làm "tự tan" báo động;
thiết bị chết giữa lúc báo động sẽ hiển thị **vừa đỏ vừa offline** — đúng
bản chất "không ai được phép tắt chuông cháy từ phía server".

---

## 2. CƠ SỞ LÝ LUẬN

### 2.1 MQTT và lựa chọn mô hình "pull"

**MQTT** là giao thức pub/sub gọn (header tối thiểu 2 byte) chạy trên TCP.
Client không nói chuyện trực tiếp với nhau mà publish/subscribe qua một
broker theo **topic**. TTS (The Things Stack) phát mọi sự kiện ứng dụng
lên MQTT broker nội bộ của nó; một client ngoài có thể đăng ký nhận.

Ba phương án đưa dữ liệu TTN về server của nhóm — quyết định chốt
15/11/2026 (chi tiết: `docs/web/TTN_INTEGRATION.md`):

| Tiêu chí | **MQTT pull (chọn)** | Webhook | Storage integration |
|---|---|---|---|
| Chiều kết nối | **outbound** từ VPS ra TTN :8883 | TTN gọi **vào** VPS qua HTTP công khai | VPS polling API |
| Firewall VPS (chỉ mở 80/443/22) | không mở thêm cổng | phải mở + bảo vệ endpoint | không mở cổng |
| Realtime | có (broker đẩy) | có | không (poll) |
| Downlink sau này | được, cùng connection | được, cần bảo vệ thêm | không |
| Secret | API key trong `.env` | secret URL + auth header | API key |
| Giới hạn dữ liệu | không | không | TTN chỉ giữ giới hạn |

Bối cảnh quyết định: VPS chỉ mở 80/443/22 (firewalld + cloud firewall nhà
cung cấp — `docs/web/Server_port_report.md`), web server không được đối
mặt internet trực tiếp ở cổng riêng. MQTT pull giữ nguyên hiện trạng
firewall: toàn bộ kết nối là **outbound TLS 8883**.

Ghi chú phiên bản: TTS hỗ trợ **MQTT 3.1.1 và QoS 0** trên broker này;
topic namespace của TTS Cloud **bắt buộc chứa tenant** (`{app}@ttn`) —
điểm này gây sự cố thật ở chương 5.

### 2.2 Server-Sent Events (SSE)

Dashboard cần cập nhật tức thời khi uplink về. Ba lựa chọn:

| Tiêu chí | **SSE (chọn)** | WebSocket | AJAX polling |
|---|---|---|---|
| Chiều dữ liệu | server → client (đủ nhu cầu) | 2 chiều | client hỏi – server trả |
| Tự nối lại khi đứt | **có sẵn** trong `EventSource` | tự viết | không cần |
| Qua proxy/nginx | ổn (text/event-stream) | cần nâng cấp Upgrade header | ổn |
| Phụ thuộc phía server | không (response stream thường) | cần thư viện WS | không |
| Độ phức tạp | thấp nhất | cao | thấp nhưng trễ + tốn request |

Nhịp dữ liệu hệ thống là một chiều (server báo, người xem đọc) với tần
suất thấp (~2 tin/phút), nên SSE là lựa chọn tối thiểu mà đủ. Hai chi
tiết thực thi đáng chú ý: nginx/proxy phải **tắt buffering** (`X-Accel-Buffering: no`)
nếu không frame sẽ bị dồn; client gửi ping giữ kết nối mỗi 25 s.

### 2.3 SQLite

Nhịp ghi của hệ thống: heartbeat 30 s/lần + alarm theo sự kiện →
**~2–4 ghi/phút/thiết bị** — cực nhỏ so với khả năng của bất kỳ CSDL nào.
Với quy mô này, một RDBMS mạng (PostgreSQL/MySQL) là chi phí vận hành
thừa; SQLite cho:

- **File duy nhất** `web/data/firealarm.db` — backup = một lệnh, di chuyển
  = copy file (volume Docker mount trực tiếp).
- **WAL (Write-Ahead Logging)**: người đọc không chặn người ghi — SSE đọc
  danh sách thiết bị trong khi uplink đang ghi không gây khóa.
- **Backup an toàn khi đang ghi**: lệnh `.backup` của sqlite3 chụp snapshot
  nhất quán (đúng cách, thay vì `cp` đè lên file đang mở WAL).
- Giới hạn được thừa nhận: phù hợp quy mô đến vài chục thiết bị; vượt ra
  mới cần CSDL mạng (chương 6).

### 2.4 Mô hình trạng thái phía nhận

Thiết bị LoRaWAN Class A chỉ có thể được quan sát qua uplink — server
không ping được thiết bị. Từ đó hai nguyên tắc:

1. **Liveness đo bằng thời gian, không đo bằng bộ đếm.** Heartbeat là
   unconfirmed — mất gói là chuyện bình thường trong LoRa; và bộ đếm
   4-byte **reset về 0 khi thiết bị reboot** (biến RAM trên firmware). Một
   nhịp counter tụt chỉ có nghĩa là "vừa khởi động lại", không phải "đã
   chết". Ngưỡng chốt: không có uplink quá `OFFLINE_AFTER_S` = **120 s**
   (= 4 nhịp heartbeat 30 s) → offline.
2. **Báo động là trạng thái latched.** Trạng thái báo động không thể suy
   ra từ một gói đơn lẻ mà là state machine phía nhận:

```mermaid
stateDiagram-v2
    [*] --> NORMAL: thiết bị xuất hiện lần đầu
    NORMAL --> ALARM: nhận 0x01 (alarm_start)
    ALARM --> ALARM: thiết bị offline / server restart (giữ đỏ)
    NORMAL --> OFFLINE: quá 120 s không uplink
    OFFLINE --> OFFLINE: không có gì xóa trạng thái
    ALARM --> NORMAL: nhận 0x02 từ chính thiết bị
    OFFLINE --> NORMAL: có uplink trở lại
    OFFLINE --> ALARM: có uplink 0x01 (thiết bị kêu dù "mất mạng quan sát")
```

Đối chiếu bất biến firmware: phía gửi chỉ phát 0x01/0x02 khi state machine
khói chuyển trạng thái (không lặp lại trạng thái cũ); phía nhận ghim
trạng thái đến khi có 0x02. Hai bên gặp nhau ở hợp đồng B7.

---

## 3. CƠ SỞ KỸ THUẬT — THIẾT KẾ WEB

### 3.1 Ngăn xếp công nghệ

| Thành phần | Lựa chọn | Lý do |
|---|---|---|
| Runtime | **Node.js 24 LTS** | một ngôn ngữ JS cho cả backend lẫn frontend; README repo định hướng "HTML/CSS/JS, Docker" |
| HTTP framework | **Express 5** | chuẩn tối thiểu: static + route + middleware auth |
| MQTT client | **mqtt.js 5** | hỗ trợ MQTT 3.1.1/5, TLS, reconnect tự động |
| CSDL | **better-sqlite3 12** | SQLite đồng bộ, API đơn giản, prebuilt binary (không cần toolchain compile) |
| Cấu hình | **dotenv** | `.env` ngoài git; compose `env_file` nạp vào container |
| Frontend | **vanilla JS + Chart.js 4 (CDN)** | dashboard một trang; không build step, không framework |
| Đóng gói | **Docker + Compose** | deploy 1 lệnh, restart policy, volume dữ liệu |

### 3.2 Cấu trúc thư mục

```text
web/
├── src/
│   ├── server.js    Express: /api/* + SSE /api/events + static
│   ├── ttn.js       MQTT client (TLS 8883, topic v3/{app}@ttn/devices/+/up)
│   ├── ingest.js    đường ống chung: decode → SQLite → broadcast SSE
│   ├── decode.js    decoder payload B7 (bản sao logic của TTN formatter)
│   ├── db.js        better-sqlite3: schema + prepared statements + prune
│   └── simulate.js  nhồi dữ liệu GIẢ khi dev (SIMULATE=1)
├── public/          index.html + app.js + style.css (dashboard)
├── data/            SQLite (gitignored; volume Docker trỏ vào đây)
├── Dockerfile · docker-compose.yml · .env.example · README.md
└── package.json + package-lock.json
```

### 3.3 Kiến trúc đường dữ liệu — một đường ingest duy nhất

```mermaid
flowchart TB
    subgraph NGUON["Nguồn uplink"]
        TTN["MQTT thật<br/>The Things Stack eu1"]
        SIM["SIMULATE=1<br/>simulator dev"]
    end
    subgraph SERVER["Web server (Node.js)"]
        T["ttn.js<br/>MQTT client TLS"]
        I["ingest.js<br/>decode B7 → record → broadcast"]
        D["db.js<br/>SQLite WAL"]
        S["SSE hub<br/>/api/events"]
    end
    B["Dashboard (browser)<br/>EventSource + fetch + Chart.js"]
    TTN --> T
    SIM -->|"gọi trực tiếp"| I
    T --> I
    I --> D
    I --> S
    S --> B
    D -->|"GET /api/devices, /uplinks"| B
```

Quyết định kiến trúc then chốt: **mọi nguồn dữ liệu đi qua đúng một hàm
`ingest()`** (`web/src/ingest.js`) — decode, lưu, broadcast là một đơn vị.
Simulator khi dev không "đi tắt" vào CSDL mà gọi chính `ingest()`, nhờ đó
hành vi test và hành vi thật tương đồng tuyệt đối; dữ liệu demo và dữ
liệu thật không thể lệch nhau về đường xử lý.

Nguồn MQTT parse envelope TTN (`end_device_ids.dev_eui`, `uplink_message.f_port`,
`frm_payload` base64, `rx_metadata[]` — chọn gateway có **SNR tốt nhất**
trong số các gateway nghe được), rồi chuyển thành `{devEui, deviceId,
fPort, bytes, rssi, snr, receivedAt}` cho ingest.

### 3.4 Decoder payload B7

Hợp đồng B7 đã chốt (canon: `docs/web/PAYLOAD_B7.md`; firmware đối ứng:
`docs/firmware/bao_cao_firmware.md` mục 3.6): toàn bộ uplink trên **FPort 2**,
phân loại bằng **độ dài**.

| Độ dài | Loại | Nội dung | Loại LoRaWAN |
|---|---|---|---|
| 4 byte | heartbeat | bộ đếm u32 big-endian, bắt đầu 0, reset khi reboot | unconfirmed |
| 1 byte | alarm event | `0x01` bắt đầu · `0x02` xóa báo động | **confirmed** |
| khác | decode_error | lưu raw + lý do, không crash | — |

Decoder phía server (`web/src/decode.js`, nguyên văn):

```js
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
```

Bốn quy tắc phía nhận (mục 2.4 + hợp đồng): (1) liveness theo `last_seen`;
(2) counter chỉ dùng phát mất gói trong cùng một phiên boot; (3) báo động
latched, chỉ 0x02 xóa được; (4) decode_error không ảnh hưởng trạng thái
thiết bị — vẫn cập nhật `last_seen` (thiết bị còn sống, chỉ payload lạ).

Decoder tồn tại **hai bản sao cố ý**: `web/src/decode.js` (cho server) và
hàm `decodeUplink` dán vào TTN Console payload formatter (PAYLOAD_B7.md §3,
cho người xem decoded trên console). Sửa schema phải sửa đồng thời cả hai —
quy ước này được ghi rõ ở cả hai file.

### 3.5 Cơ sở dữ liệu

Schema (`web/src/db.js`, SQLite + WAL):

```sql
CREATE TABLE IF NOT EXISTS devices (
  dev_eui      TEXT PRIMARY KEY,
  device_id    TEXT,
  first_seen   INTEGER NOT NULL,     -- ms epoch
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
  kind        TEXT NOT NULL,        -- heartbeat | alarm_start | alarm_clear | decode_error
  counter     INTEGER,
  note        TEXT,                 -- lý do decode_error
  raw_hex     TEXT,
  rssi        REAL,
  snr         REAL
);
CREATE INDEX IF NOT EXISTS idx_uplinks_eui_time ON uplinks (dev_eui, received_at DESC);
```

Điểm thiết kế:

- **Ghi là transaction**: một uplink = insert `uplinks` + upsert `devices`
  (+ bẫy/xóa báo động) trong cùng một transaction — không tồn tại trạng
  thái nửa chừng nếu lỗi giữa chừng.
- **`raw_hex` lưu nguyên văn** mọi uplink, kể cả decode_error — dữ liệu lạ
  luôn soi lại được sau này mà không cần đến TTN.
- **Retention**: uplink cũ hơn `RETENTION_DAYS` (30 ngày) bị xóa định kỳ
  (chạy lúc khởi động + mỗi 6 giờ); bảng `devices` giữ nguyên vĩnh viễn.
- Trạng thái `devices.alarm_active` là **duy nhất nguồn thật** cho banner
  dashboard — server restart chỉ cần đọc lại DB là phục hồi đúng trạng
  thái (không giữ state trong RAM).

### 3.6 API và SSE

| Endpoint | Phương thức | Mô tả |
|---|---|---|
| `/api/health` | GET | trạng thái server: `ttn: connected/disabled/reconnecting`, uptime, số thiết bị |
| `/api/devices` | GET | danh sách thiết bị + trạng thái suy diễn `online/offline/alarm` |
| `/api/devices/{eui}/uplinks?limit=N` | GET | N uplink gần nhất (mặc định 100, tối đa 500) |
| `/api/events` | GET | **SSE**: đẩy `{type:"uplink"\|"alarm"\|"hello"}` realtime |
| `/api/sim/alarm/start\|clear` | POST | chỉ tồn tại khi `SIMULATE=1` (dev) |

Ví dụ frame SSE ghi nhận thật khi chạy thử (simulator, capture bằng curl):

```text
data: {"type":"uplink","devEui":"70B3D57ED0079C23","deviceId":"demo-rak11720",
"kind":"heartbeat","counter":4,"note":null,"rawHex":"00 00 00 04",
"rssi":-76.63442240347004,"snr":8.304801735234442,"at":1794683045055}
```

Client (browser) dùng `EventSource('/api/events')`: nhận sự kiện → cập nhật
thẻ thiết bị, chèn dòng mới vào bảng, thêm điểm vào biểu đồ — không fetch
lại toàn trang. Trạng thái kết nối hiển thị góc màn hình (`● Live (SSE)` /
`● Mất kết nối — đang thử lại…`) nhờ hai event `onopen`/`onerror`.

### 3.7 Frontend dashboard

Một trang tĩnh (`public/`), không build step:

| Vùng UI | Hành vi |
|---|---|
| Banner báo động (sticky, trên cùng) | xuất hiện khi ≥1 thiết bị `alarm_active`: nền đỏ nhấp nháy, tên thiết bị + thời điểm bắt đầu; biến mất khi nhận 0x02 |
| Âm thanh cảnh báo | WebAudio: 3 tiếng 850 Hz × 0,55 s cách 1,1 s, lặp chu kỳ 6 s — mô phỏng nhịp 3 tiếng gợi nhớ EN 54-3 (chỉ gợi ý nghe, không phải thiết bị chuẩn hóa); mặc định TẮT (chính sách autoplay), nút bật lưu localStorage |
| Thẻ thiết bị | 3 trạng thái: **Online** (viền xanh), **Offline** (xám), **BÁO ĐỘNG** (viền đỏ nhấp nháy); hiển thị bộ đếm, RSSI, SNR, "Cập nhật x giây trước", DevEUI |
| Biểu đồ heartbeat | Chart.js line: bộ đếm theo thời gian (100 điểm gần nhất) — đứt nhịp/reboot nhìn thấy ngay |
| Bảng uplink | 150 dòng gần nhất: thời gian, loại (chip màu), payload hex nguyên văn, counter, RSSI/SNR; hover thấy lý do decode_error |

RSSI/SNR hiển thị Dashboard lấy trực tiếp từ `rx_metadata` của TTN (gateway
SNR tốt nhất) — đây chính là các đại lượng lý thuyết ở chương liên kết
của báo cáo firmware (mục 2.1), cho phép đánh giá chất lượng liên kết từ
phía server.

### 3.8 Bảo mật và cấu hình

Toàn bộ cấu hình qua biến môi trường (`.env`, gitignored; `.env.example`
là bản mẫu):

| Biến | Mặc định | Ý nghĩa |
|---|---|---|
| `PORT` | `3000` | cổng HTTP nội bộ |
| `TTN_MQTT_HOST` | `eu1.cloud.thethings.network` | cluster TTN |
| `TTN_APP_ID` | `fire-alarm-ce224` | application id |
| `TTN_TENANT` | `ttn` | tenant — **có trong username lẫn topic**; self-host để rỗng |
| `TTN_APP_API_KEY` | — | Application API key `NNSXS...` — **secret** |
| `ADMIN_USER` / `ADMIN_PASS` | — | basic auth; chỉ bật khi **cả hai** được đặt |
| `OFFLINE_AFTER_S` | `120` | ngưỡng offline |
| `RETENTION_DAYS` | `30` | giữ uplink bao nhiêu ngày |
| `SIMULATE` | `0` | nhồi dữ liệu giả — chỉ dev |

Nguyên tắc đã áp dụng: API key TTN và mật khẩu dashboard **không bao giờ
commit** (`.gitignore` chặn `/web/.env`); key dán vào chat bị coi là lộ và
được ghi nhận cần xoay (chương 6). Basic auth dùng so sánh
`crypto.timingSafeEqual` (chống timing attack). **Hiện trạng vận hành:**
theo yêu cầu nhóm (demo công khai cho giảng viên/điểm), dashboard đang chạy
**không mật khẩu** — chấp nhận được vì toàn bộ API là chỉ đọc (không có
endpoint ghi nào khi `SIMULATE` tắt); bật lại auth là điền 1 biến + `docker compose up -d`.

### 3.9 Đóng gói Docker và deployment

`Dockerfile` (nguyên văn):

```dockerfile
FROM node:24-slim
# Node 24 LTS — better-sqlite3 ^12 không phát hành prebuilt binary cho Node 20 (EOL 4/2026),
# mà image slim không có python/make/g++ để compile từ nguồn.
WORKDIR /app
ENV NODE_ENV=production

COPY package.json package-lock.json ./
RUN npm ci --omit=dev

COPY src ./src
COPY public ./public

EXPOSE 3000
CMD ["node", "src/server.js"]
```

`docker-compose.yml`: publish **80 → 3000**, volume `./data:/app/data`
(dữ liệu sống qua các lần build lại), `restart: unless-stopped`,
`env_file: .env` (`required: false` — thiếu `.env` container vẫn boot được
và log cảnh báo thay vì crash), log rotation `json-file` 10 MB × 3 file.

Cấu trúc deployment trên VPS 221.121.5.80: code tại `/opt/fire-alarm/web`,
container `firealarm-web`, backup cron `/root/backup-firealarm.sh` (03:30
hằng đêm, giữ 14 ngày). Quy trình từng bước: `docs/web/DEPLOY.md`.

---

## 4. KẾT QUẢ KIỂM CHỨC TRÊN VPS

### 4.1 Môi trường

| Thành phần | Giá trị |
|---|---|
| VPS | AlmaLinux 10.2 (Lavender Lion), 1 core, 2 GB RAM, 20 GB NVMe — `Smoke-Detector-Server` 221.121.5.80 |
| Truy cập | SSH key, root (theo `Server_port_report.md`) |
| Container runtime | Docker 29.9.3 + Compose v5.7.1 (dnf5: `config-manager addrepo`) |
| Image | `node:24-slim` + 136 packages npm (`npm ci` 8 s, 0 vulnerabilities) |
| Dev (máy nhà) | Fedora, Node v24.18.0, podman 6.1.3 (máy không có quyền docker socket) |
| Dashboard | `http://221.121.5.80` (public, không mật khẩu — mục 3.8) |

### 4.2 Chuỗi mốc kiểm chứng (14–15/11/2026)

| # | Mốc | Bằng chứng |
|---|---|---|
| 1 | Verify logic local bằng simulator | heartbeat/alarm/decode_error đúng cả 4 đường; browser thật: banner đỏ realtime qua SSE, tắt đúng khi 0x02 |
| 2 | Build image trên máy dev | podman build OK — phát hiện + sửa lỗi prebuilt Node 20 (chương 5) |
| 3 | Cài Docker CE trên VPS (AlmaLinux 10 / dnf5) | Docker 29.9.3 + Compose v5.7.1 |
| 4 | Build image TRÊN VPS | `npm ci` 8 s, 136 packages, 0 vulnerabilities |
| 5 | Nhường port 80 | `static-web` (nginx hello-world của kilanhat, chạy từ ~9/11) → `docker stop`, giữ nguyên container |
| 6 | Container dashboard chạy | `docker ps`: `0.0.0.0:80->3000/tcp`, `Up`, `restart: unless-stopped` |
| 7 | MQTT connect + auth key thật | log `TTN MQTT connected: eu1.cloud.thethings.network as fire-alarm-ce224@ttn` |
| 8 | Chẩn đoán + sửa SUBACK 128 | single-topic probe: topic có tenant → GRANTED, không tenant → DENIED (chương 5) |
| 9 | **Subscribe thành công** | log `TTN MQTT subscribed: v3/fire-alarm-ce224@ttn/devices/+/up` |
| 10 | **Uplink THẬT decode đúng** | log `uplink rak11720: heartbeat #15 [00 00 00 0F]`, `alarm_start [01]`, `alarm_clear [02]` — §4.3 |
| 11 | API phản ánh trạng thái thật | `/api/devices` → `state:"alarm"`, `alarm_active:1` đúng lúc thiết bị đang kêu — §4.4 |
| 12 | Backup tự động | `/root/backup-firealarm.sh` chạy thử → file `firealarm-2026-11-13.db`; cron 03:30/giây đêm, giữ 14 ngày |
| 13 | Đồng hồ VPS sửa xong | chrony: `System clock synchronized: yes` (trước: chậm 2 ngày) |
| 14 | Commit + push | `44e6491` (web), `c47ab6e` (docs web), `02cf67f` (shared) — rebase trên `b6981bd` của kilanhat |

### 4.3 Log VPS thật (trích nguyên văn — nguồn: WORKLOG entry 02:46–03:00, 15/11)

```text
TTN MQTT connected: eu1.cloud.thethings.network as fire-alarm-ce224@ttn
TTN MQTT subscribed: v3/fire-alarm-ce224@ttn/devices/+/up
uplink rak11720: alarm_start [01] RSSI -23 dBm SNR 8.5 dB
uplink rak11720: alarm_clear [02] RSSI -27 dBm SNR 10.5 dB
uplink rak11720: heartbeat #15 [00 00 00 0F] RSSI -19 dBm SNR 10 dB
uplink rak11720: alarm_clear [02] RSSI -23 dBm SNR 10.25 dB
uplink rak11720: alarm_start [01] RSSI -20 dBm SNR 8.5 dB
```

Ghi chú trung thực: log là trích nguyên văn `docker compose logs` trên VPS
(thời điểm 03:00 ICT 15/11). Chuỗi alarm_start/alarm_clear dày đặc trong
log là **người dùng đang che tay mặt kính thử** (hành vi tamper đã phân
tích ở báo cáo firmware mục 2.4) — server phản ánh đúng sự thật vật lý.
RSSI −19…−27 dBm = liên kết trong nhà rất mạnh. Heartbeat `00 00 00 0F` =
15 đúng big-endian — cross-check với `f_cnt` phía TTN console.

### 4.4 Bằng chứng API (curl thật)

```text
$ curl http://221.121.5.80/api/health
{"ok":true,"uptime_s":5,"ttn":"connected","simulate":false,"devices":1}

$ curl http://221.121.5.80/api/devices
[{"dev_eui":"70B3D57ED0079C23","device_id":"rak11720",
  "first_seen":1794686272993,"last_seen":1794686332854,
  "last_counter":15,"last_rssi":-20,"last_snr":8.5,
  "alarm_active":1,"alarm_since":1794686332854,
  "online":true,"state":"alarm","last_seen_s_ago":3}]
```

Kiểm thử decoder trên đường ingest thật (đơn vị thời gian ms epoch; ghi chú:
lần lượt 4 payload):

| Payload gửi vào | Kết quả ghi nhận |
|---|---|
| `00 00 03 E9` | `heartbeat`, `counter=1001` — big-endian đúng |
| `01 02 03 04 05` | `decode_error` — "độ dài 5 byte không thuộc schema B7 (chỉ nhận 4 hoặc 1)" |
| FPort 7, byte `[01]` | `decode_error` — "FPort 7 không thuộc schema B7" |
| `FF` | `decode_error` — "mã báo động 0xff không rõ" |

Các giai đoạn bảo mật đã qua lần lượt: basic auth bật (401 không có
thông tin đăng nhập / 200 với thông tin đúng, so sánh timing-safe) → tắt
theo yêu cầu demo công khai (log xác nhận `basic auth TẮT`, curl không
auth trả 200) — cả hai cấu hình đều kiểm chứng được, bật lại là 1 biến môi trường.

### 4.5 Đánh giá trung thực

| Đã kiểm chứng | Chưa kiểm chứng (chờ) |
|---|---|
| Build + deploy + chạy liên tục trên VPS | HTTPS (chờ domain — DEPLOY.md Stage 2 đã viết sẵn) |
| MQTT pull thật, decode đúng payload thật | Xoay API key (key hiện tại đã từng xuất hiện trong chat) |
| Dashboard realtime với thiết bị thật (SSE) | Cập nhật code bằng `git pull` trên VPS (repo private — đang rsync; cần deploy key) |
| Trạng thái báo động latched đúng thực tế (thiết bị kêu → đỏ → 0x02 → hết) | Load test nhiều thiết bị (hiện 1 thiết bị) |
| Backup cron chạy thử có file | Chart.js vẫn dùng CDN — chưa vendoring cho mạng offline |
| Đồng hồ VPS chuẩn (chrony) | Giám sát server (uptime alert) chưa có |

---

## 5. KHÓ KHĂN KỸ THUẬT VÀ BÀI HỌC

| # | Sự cố | Nguyên nhân | Giải pháp | Bài học |
|---|---|---|---|---|
| 1 | `/` trả "Cannot GET /"; SQLite tạo nhầm thư mục | `import.meta.dirname` trỏ vào `src/` — static/db path tính sai gốc | tính `webRoot = resolve(rootDir, '..')` một nơi duy nhất | đường dẫn tuyệt đối từ `import.meta.url`, không tin cwd |
| 2 | Build container fail: better-sqlite3 không prebuilt Node 20, `node-gyp` thiếu Python/make trong image slim | Node 20 EOL 4/2026 — v12 ngừng phát hành prebuilt | chuyển `node:24-slim` (khớp máy dev) | native addon phụ thuộc ABI Node — chốt Node LTS còn hỗ trợ |
| 3 | **SUBACK 128 — subscribe bị từ chối** dù MQTT connected + key đúng quyền | TTS Cloud **bắt buộc tenant trong topic**: `v3/{app}@ttn/...`; form không tenant bị DENIED | sinh topic `v3/{app}@{tenant}` từ env `TTN_TENANT` | auth và authorization là hai bước riêng; docs đọc kỹ từng chữ ("tenant if applicable") |
| 4 | Subscribe fail 1 lần là mất vĩnh viễn | app không retry subscribe; reconnect mới thử lại | thêm retry 10 s trong `ttn.js` | mọi thao tác đăng ký/đồng bộ phải tự phục hồi, không dựa vào reconnect |
| 5 | Đồng hồ VPS chậm đúng 2 ngày ("synchronized: no", không NTP) | chưa cài chrony sau khi dựng server | cài + bật chronyd, `chronyc makestep` | đồng hồ sai làm sai mọi chứng cứ thời gian (cron, log, TLS sau này) — NTP là điều kiện tiên quyết |
| 6 | Port 80 đã bị chiếm khi deploy | container `static-web` (hello-world test của kilanhat từ ~9/11) không có trong port report | `docker stop` — giữ nguyên, không xóa; bàn giao lại trong nhóm | kiểm tra `ss -tlnp` + `docker ps` TRƯỚC khi bind; port report phải sống động |
| 7 | Dashboard public bị đòi bỏ mật khẩu | yêu cầu demo của nhóm | tắt bằng env (đã thiết kế auth tùy chọn từ đầu); ghi nhận trade-off: API chỉ đọc nên rủi ro thấp | thiết kế security dạng cấu hình, không cài cứng |
| 8 | Push bị reject ("fetch first") | kilanhat push `b6981bd` trước | `git pull --rebase` rồi push — không force | main là tài sản chung: rebase, không đè |

**Năm bài học tổng kết:** (1) khi chứng minh một quyền/định tuyến, probe
**một biến một lần thử** — gói SUBSCRIBE nhiều topic cùng lúc trả
"granted" cho tất cả và gây hiểu nhầm; chỉ single-topic probe mới trung
thực; (2) hợp đồng schema tồn tại **hai bản sao cố ý** (decode.js ↔ TTN
formatter) — sync phải là quy ước được ghi ở cả hai nơi; (3) secret đã ra
khỏi tay (dán vào chat) là secret đã lộ — xoay, không xin lỗi; (4) NTP
không phải tùy chọn: mọi chứng cứ thời gian (log, cron, backup, cert sau
này) dựa trên nó; (5) một đường ingest cho mọi nguồn dữ liệu giúp "dữ liệu
giả khi dev" và "dữ liệu thật khi chạy" không bao giờ lệch hành vi.

---

## 6. HƯỚNG PHÁT TRIỂN

1. **HTTPS khi có domain**: nginx reverse proxy + certbot (DEPLOY.md
   Stage 2 đã viết sẵn từng lệnh); bật lại basic auth song song — TLS
   bảo vệ channel, auth bảo vệ nội dung.
2. **Downlink "xóa báo động từ xa"**: khi firmware bổ sung RX handler
   (theo spec PAYLOAD_B7.md §4 — FPort 2, `0x02`, confirmed, HIGHEST),
   dashboard thêm nút xác nhận hai bước; server publish vào
   `.../down/push`; API key cần thêm quyền "Write downlink application
   traffic".
3. **Xoay API key + deploy key**: tạo key mới thay key đã xuất hiện trong
   chat; sinh SSH deploy key trên VPS dán vào GitHub → cập nhật code đổi
   từ rsync sang `git pull` (đúng DEPLOY.md).
4. **Nhiều thiết bị / nhiều địa điểm**: schema đã chuẩn bị sẵn (`devices`
   khóa theo `dev_eui`, dashboard render N thẻ); kế tiếp là nhóm theo vị
   trí lắp đặt và phân quyền người xem.
5. **Cảnh báo ngoài dashboard**: báo động hiện chỉ sống khi ai đó đang mở
   trang; thêm push (Telegram/email webhook) cho sự kiện alarm — tái dùng
   đúng hook broadcast của `ingest.js`.
6. **Đồng bộ nhịp production với firmware**: khi heartbeat hạ từ 30 s về
   cấp phút (TTN Fair Use Policy — báo cáo firmware mục 2.2/6), chỉ cần
   đổi `OFFLINE_AFTER_S` = 4×chu kỳ mới; schema không đổi.

---

## 7. TÀI LIỆU THAM KHẢO

1. OASIS — *MQTT Version 3.1.1* (định nghĩa QoS, topic, SUBACK) — docs.oasis-open.org
2. The Things Industries — *The Things Stack Documentation: MQTT Server, Integrations, API keys* — thethingsstack.org
3. MDN Web Docs — *Server-Sent Events (EventSource), HTTP authentication* — developer.mozilla.org
4. OpenJS Foundation — *Express 5 Documentation* — expressjs.com
5. mcollina — *MQTT.js v5* (client, reconnect, protocolVersion) — github.com/mqttjs/MQTT.js
6. Joshua Wise — *better-sqlite3* (WAL, prepared statements, transactions) — github.com/WiseLibs/better-sqlite3
7. Chart.js — *Chart.js v4 Documentation* — chartjs.org
8. Docker Inc. — *Docker Engine & Compose Documentation* (AlmaLinux/centos install path) — docs.docker.com
9. SQLite — *Write-Ahead Logging, BACKUP API* — sqlite.org
10. Tài liệu nội bộ: `docs/web/PAYLOAD_B7.md` (hợp đồng payload — canon),
    `docs/web/TTN_INTEGRATION.md`, `docs/web/DEPLOY.md`,
    `docs/web/Server_port_report.md`, `docs/firmware/bao_cao_firmware.md`
    (phần đối ứng firmware), `docs/firmware/WORKLOG.md` (entry 02:12–12:35,
    15/11/2026 — nguồn mọi log trích dẫn).

---

## PHỤ LỤC A — LỆNH THAO TÁC CHUẨN

```bash
# ==== Dev local (dữ liệu giả, không cần TTN) ====
cd web && npm install
SIMULATE=1 npm start                       # http://localhost:3000
curl -X POST http://localhost:3000/api/sim/alarm/start   # banner đỏ
curl -X POST http://localhost:3000/api/sim/alarm/clear   # hết banner

# ==== Cập nhật code lên VPS (repo private — rsync; có deploy key thì git pull) ====
rsync -a --exclude node_modules --exclude data --exclude .env \
    web/ root@221.121.5.80:/opt/fire-alarm/web/
ssh root@221.121.5.80 'cd /opt/fire-alarm/web && docker compose up -d --build'

# ==== Vận hành trên VPS ====
ssh root@221.121.5.80
cd /opt/fire-alarm/web
docker compose logs --since 1h web         # soi log
docker compose restart                     # sau khi sửa .env (API key, auth…)
docker compose up -d --build               # sau khi cập nhật code
curl -s http://localhost/api/health        # ttn phải "connected"

# ==== Soi MQTT raw ngay trong container (không cần cài mosquitto) ====
docker exec firealarm-web node -e "
const mqtt=require('mqtt');
const c=mqtt.connect('mqtts://'+process.env.TTN_MQTT_HOST+':8883',{
  username:process.env.TTN_APP_ID+'@'+(process.env.TTN_TENANT||'ttn'),
  password:process.env.TTN_APP_API_KEY,protocolVersion:4,reconnectPeriod:0});
c.on('connect',()=>c.subscribe('v3/'+process.env.TTN_APP_ID+'@'+(process.env.TTN_TENANT||'ttn')+'/devices/+/up'));
c.on('message',(t,m)=>{console.log(t,m.toString().slice(0,200));});
setTimeout(()=>process.exit(0),60000);"

# ==== Backup SQLite (cron 03:30 gọi /root/backup-firealarm.sh) ====
/root/backup-firealarm.sh && ls -la /root/backup/
```

> API key (`NNSXS...`) chỉ tồn tại trong `/opt/fire-alarm/web/.env` trên
> VPS (chmod 600) và trong `.env` máy dev — không commit, không ghi vào
> tài liệu. Mất/bị lộ: tạo key mới trên TTN console → cập nhật `.env` →
> `docker compose up -d` → xóa key cũ.
