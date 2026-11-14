# Báo cáo firmware thiết bị báo cháy LoRaWAN — phiên 2026-11-14

Trạng thái: **firmware chức năng hoàn chỉnh, đã kiểm chứng trên hardware**
(còn hiệu chỉnh thông số calibration bằng khói thật). Toàn bộ code nằm
trong working tree, **chưa commit** — commit do chủ repo tự làm.

## 1. Mục tiêu và điểm xuất phát

Thiết bị mục tiêu: **báo cháy phát hiện khói, còi + LED tại chỗ chạy song
song với uplink cảnh báo qua LoRaWAN**. Invariant kiến trúc (ARCHITECTURE.md):
còi/LED **không phụ thuộc trạng thái mạng** — mạng chết thì còi vẫn kêu.

Điểm xuất phát phiên: working tree có refactor chưa commit tách
`main.c` → module `app_lorawan.c/.h` (msgq + worker thread, API
`app_lorawan_init/is_joined/send_uplink`) và loop heartbeat 30 s. Quyết
định phạm vi trong phiên: **bỏ app rak3172** (rak11720/LBM là app duy
nhất; thư mục `rak3172/` còn trong repo, chưa dọn docs).

## 2. Phần cứng chốt trong ngày

| Thiết bị | Model | Chân (pad module) | Ghi chú |
|---|---|---|---|
| Cảm biến khói | MAX30105 (icdayroi, ~190k₫) | I2C2: SDA=GP25, SCL=GP27, **addr 0x57** | INT không dùng (polling) |
| Còi | "Module Buzzer 5V" (~12k₫), **kích mức thấp** | **GP42** (pad 2, TX header "UART2 Interface") | nguồn 3.3V rail |
| LED báo động | LED + trở nối tiếp | **GP43** (pad 1, RX cùng header) | active-high |

Board ra chân tự hàn của người dùng: header UART0, UART1/2, SPI, SWD,
I2C (hai connector song song cùng cặp dây). Ánh xạ theo datasheet
RAK11720; sau khi **đổi module** (module cũ hư pad), đường I2C qua
breakout hoạt động chuẩn.

## 3. Kiến trúc firmware

Bốn thread, phân vai rõ ràng (all trong `rak11720/src/`):

| Thread | Độ ưu tiên | Chu kỳ | Vai trò |
|---|---|---|---|
| main | 0 | 30 s | heartbeat 4-byte FPort 2 khi joined |
| `lorawan_worker` | 2 | event-driven | chạy `smtc_modem_run_engine()`, rút msgq → `smtc_modem_request_uplink` |
| `smoke_detect` | 3 | 40 ms (25 Hz) | đọc FIFO 2 kênh qua sensor API, baseline EMA, state machine dò khói |
| `alarm_thread` | 5 | 100 ms | render trạng thái báo động: còi pattern EN 54-3, LED sáng đứng |

Luồng dữ liệu: `smoke_detect` → `app_alarm_set()` (cờ atomic) **trước**,
`app_lorawan_send_uplink()` (confirmed) **sau** — còi không chờ mạng.

**Payload v0 (tạm thời, chờ B7 với team web):** FPort 2, 1 byte —
`0x01` báo động bắt đầu, `0x02` xóa báo động. Heartbeat giữ nguyên
4-byte bộ đếm.

### 3.1 Thuật toán dò khói (`app_smoke.c`)

- Baseline EMA: `baseline += (ir - baseline)/256` (τ≈10 s), **đóng băng
  khi đang báo động** để đám cháy dài không làm trôi ngưỡng; re-seed khi
  xóa báo động.
- Báo động: `ir > baseline + max(baseline/2, 300)` giữ liên tục 2.5 s;
  hoặc trip nhanh `ir > baseline×4 + 20000`.
- Xóa: `ir ≤ baseline + baseline/8` giữ 8 s.
- Log `smoke: ch=<primary> <ch1>/<ch2> base=<baseline> <trạng thái>`
  mỗi ~1 s để calibrate.
- Mọi ngưỡng là **placeholder** — calibration bằng khói thật còn pending.

### 3.2 Cảm biến MAX30105 — dùng driver `max30101` trong Zephyr

Devicetree (`boards/rak11720.overlay`) nhân bản **chính xác session
HydraBus đã verify trên hardware** (FIFO_CFG 0x4F, SPO2 0x27, slots
0x11=0x21, LED PA 0x0C/0x0D=0x24, 0x0E/0x0F=0): `smp-ave=4`,
`adc-rge=4096`, `smp-sr=100`, `led-pw=411` (18-bit), `led-pa=[24 24 00]`,
`led-slot=<1 2 0 0>` → 25 Hz, 2 kênh FIFO (slot1=SENSOR_CHAN_RED là kênh
chính, slot2=SENSOR_CHAN_IR log kèm).

Còi/LED khai báo bằng binding app riêng
`dts/bindings/fire-alarm,gpio-output.yaml` — **node không có compatible
thì Zephyr không sinh macro thuộc tính** (bài học build thực tế).

## 4. Kiến thức phần cứng rút ra (bằng chứng thực nghiệm)

1. **Địa chỉ I2C của MAX30105 là 0x57** — "0x15" trên trang bán là
   PART_ID tại reg 0xFF (probe HydraBus: `[0xae 0xff [0xaf r:1] → 0x15`).
2. **Bản đồ thanh ghi của module này**: LED PA tại 0x0C/0x0D/0x0E, slot
   config 0x11/0x12 — **trùng driver `max30101` trong Zephyr**, KHÔNG
   trùng datasheet SparkFun (0x0B/0x0C/0x0D). Probe 3 kênh đọc được dữ
   liệu thật (1151/720/37 → 1159/717/26) đã khép vụ việc.
3. **Module cũ hư pad** (ít nhất GP25/27): SWD cho thấy trên module cũ
   `max30101` init = EIO (NACK) dù bus i2c2 init_res=0; đổi module →
   init_res=0, `total_channels=2`, sampling chạy.
4. **Console chip phát thật**: SWD đọc UART0 FR (0x4001c018) = 0x196/0x1c6
   → **BUSY=1** trên cả hai module — mọi sự cố console nằm ở đường ngoài.
5. **Persistence LBM PASS**: người dùng xác nhận TTN uplink đều đặn ~1 giờ
   xuyên qua các lần nạp/reset — NVS session restore hoạt động (không
   join lại).

## 5. Kết quả kiểm chứng trên hardware (chuỗi thời gian)

1. Flash firmware chính qua pyocd (172,032 B / 21 sectors) — FLASH
   170,288 B (17.04%), RAM 37,820 B (11.54%).
2. Boot ladder đầy đủ qua console: `Alarm thread started` → `LBM reset`
   → `RAK11720 LBM modem initialized` → `LoRaWAN worker thread started`
   → `Smoke thread started` → `smoke:` 1 Hz.
3. Dữ liệu sạch: kênh chính 1697–1797 (baseline 1741), kênh phụ
   2440–2485.
4. Join: lần đầu `LBM join failed` (DevNonce replay-guard, module mới
   NVS còn state cũ) → LBM tự retry → **JOINED** → `queuing heartbeat
   #2/#3` → `LBM uplink queued: port=2 len=4` → **`LBM uplink finished`
   ×2**.
5. **Còi**: SWD ghi cờ `alarm_req` (0x10012270) = 1 → người dùng nghe rõ
   **pattern EN 54-3** (3 nhịp 1 s + nghỉ 3 s, lặp) → ghi 0 → tắt. Chuỗi
   GP42 → app_alarm → còi active-low end-to-end.
6. **LED**: cùng phương pháp — LED sáng **đứng** suốt chu kỳ còi (đúng
   thiết kế). Một lần test câm chỉ là dây lỏng.

Phương pháp test SWD-forced (halt → `write32 alarm_req` → go) là công cụ
chuẩn để test phần render còi/LED **không gây uplink giả** — chỉ
`smoke_detect` mới có quyền phát uplink báo động.

## 6. Sự cố đã xử lý trong phiên

| Sự cố | Nguyên nhân | Giải pháp |
|---|---|---|
| Địa chỉ I2C sai (0x15) | trang bán nhầm PART_ID với địa chỉ | probe HydraBus xác nhận 0x57 |
| Driver `max30101` nghi "map sai" | datasheet MAX30105 ≠ map module | probe chứng minh map module = map driver → dùng driver in-tree |
| Build fail: `gpios` không sinh macro | node devicetree thiếu compatible | binding app riêng `fire-alarm,gpio-output.yaml` |
| Build fail: byte-array dts | `[0x24 24]` sai cú pháp | `[ 24 24 00 ]` |
| Cảm biến NACK trên module cũ | module cũ hư pad | đổi module — SWD xác nhận init OK |
| UART console câm nhiều giờ | HydraBus CDC là CLI (không phải bridge); mode `uart` mặc định **9600**; bridge không forward USB→TX; dây nhầm PA9/PA10 vs PC6/PC7 | app `rak11720-uart-test` (tick 2 Hz) cho người dùng tự dò ra tổ hợp đúng; phương thức: `uart` → `speed 115200` → `bridge`; ttyACM0 chmod 666 sau mỗi replug |
| Join fail lần đầu trên module mới | DevNonce replay-guard của TTN | LBM tự retry với DevNonce tăng — tự giải quyết |

## 7. Hạn chế và việc còn lại (trung thực)

1. **Calibration ngưỡng khói chưa làm** — hiện tượng đã quan sát: tay
   che mặt kính → kêu (phản xạ IR vật thể, không phải khói); khói giấy
   lượn lơ lửng → không kêu (khói chưa trôi qua vùng quang học cách kính
   vài mm). Cần test khói phủ kín mặt kính và điều chỉnh ngưỡng theo số
   liệu thật nếu cần. Tay che kêu có thể được giữ chủ đích như tamper alarm.
2. **Tình huống nguồn xấu nhất chưa test**: còi kêu + uplink confirmed
   phát burst đồng thời (~150 mA đỉnh trên rail 3V3) — sẽ xảy ra tự
   nhiên trong màn nhang; nếu rail yếu sẽ thấy reset/log trên console.
3. **B7 — payload schema** chưa chốt với team web (payload v0 tạm).
4. **Console recipe** cần ghi vào SETUP.md: tổ hợp chân/mode HydraBus
   người dùng tìm được (đang chờ người dùng xác nhận lại).
5. **Docs đồng bộ**: bảng trạng thái README firmware còn nhắc rak3172;
   ARCHITECTURE.md cần bổ sung luồng báo cháy; WORKLOG đã ghi đủ chuỗi
   phiên (entries 18:56 → 22:59).
6. **Code chưa commit** — chủ repo review `git diff` và commit.

## 8. Phụ lục — lệnh thao tác chuẩn

```bash
# Build + flash firmware chính
west build -d build/rak11720 rak11720
pyocd flash -t ama3b1kk-kbr build/rak11720/zephyr/zephyr.hex
pyocd reset -t ama3b1kk-kbr -v

# Build + flash app test UART
west build -p always -d build/uart-test rak11720-uart-test
pyocd flash -t ama3b1kk-kbr build/uart-test/zephyr/zephyr.hex

# Test báo động không cần khói (SWD; không gây uplink giả)
pyocd cmd -t ama3b1kk-kbr -c "halt" -c "write32 0x10012270 1" -c "go"
#  ... nghe còi / nhìn LED ...
pyocd cmd -t ama3b1kk-kbr -c "halt" -c "write32 0x10012270 0" -c "go"

# Console qua HydraBus: uart → speed 115200 → bridge (thoát = nút USER)
# chmod 666 /dev/ttyACM0 sau mỗi lần replug USB (hoặc udev rule)
```

Báo cáo chi tiết bring-up LBM (ngày 02/11): `bao_cao_bringup_rak11720.md`.
WORKLOG đầy đủ của phiên: `WORKLOG.md`, các entry 18:56 → 22:59.
