# BÁO CÁO PHẦN FIRMWARE — THIẾT BỊ BÁO CHÁY LoRaWAN

**Phạm vi tài liệu:** phần firmware của thiết bị báo cháy (cảm biến khói,
cảnh báo tại chỗ, truyền tin LoRaWAN). Phần web/server được mô tả tại
`docs/web/` — tài liệu này chỉ tham chiếu hợp đồng payload giữa hai phía.
**Ngày cập nhật:** 15/11/2026. **Trạng thái firmware:** hoàn chỉnh chức
năng, đã kiểm chứng trên hardware; calibration bằng khói thật còn chờ.

## MỤC LỤC

1. Tổng quan phần firmware
2. Cơ sở lý luận
   - 2.1 LoRa PHY · 2.2 LoRaWAN · 2.3 Zephyr RTOS · 2.4 Nguyên lý dò khói quang học
3. Cơ sở kỹ thuật — thiết kế firmware
4. Kết quả kiểm chứng trên hardware
5. Khó khăn kỹ thuật và bài học
6. Hướng phát triển
7. Tài liệu tham khảo
- Phụ lục A — Lệnh thao tác chuẩn

---

## 1. TỔNG QUAN PHẦN FIRMWARE

### 1.1 Vai trò của firmware trong hệ thống

```mermaid
flowchart LR
    S[Khói trong không khí] --> V[Sensor MAX30105<br/>quang học particle]
    V -->|I2C| F["MCU RAK11720<br/>(Apollo3 + SX1262)<br/>FIRMWARE — phạm vi tài liệu này"]
    F -->|GPIO| B[Còi báo cháy<br/>GP42, active-low]
    F -->|GPIO| L[LED báo động<br/>GP43]
    F -->|SPI + LoRa PHY| G[Gateway LoRaWAN]
    G --> NS[Network Server TTN<br/>AS923-2, FPort 2]
    NS -.->|payload B7| W[Web dashboard<br/>ngoài phạm vi tài liệu này]
```

Firmware là khối quyết định của thiết bị: thu mẫu quang học từ cảm biến,
chạy thuật toán phân biệt khói, kích còi/LED **ngay lập tức tại chỗ**, và
đồng thời đẩy cảnh báo lên mạng LoRaWAN. Thiết bị vận hành theo hai nhánh
độc lập — kể cả khi mạng hoàn toàn chết, cảnh báo tại chỗ vẫn hoạt động.

### 1.2 Mục tiêu và yêu cầu kỹ thuật

| # | Yêu cầu | Kết quả đạt được |
|---|---|---|
| 1 | Phát hiện khói bằng cảm biến quang học MAX30105, giao tiếp I2C | ✅ sampling 25 Hz, dữ liệu thật trên hardware |
| 2 | Cảnh báo tại chỗ: còi theo nhịp chuông báo cháy, LED sáng đứng | ✅ pattern EN 54-3 nghe rõ, LED xác nhận bằng mắt |
| 3 | Cảnh báo tại chỗ **không phụ thuộc trạng thái mạng** | ✅ `app_alarm.c` không tham chiếu module LoRaWAN |
| 4 | Uplink cảnh báo qua LoRaWAN (AS923-2, OTAA, Class A) | ✅ join + uplink confirmed trên TTN |
| 5 | Heartbeat sinh tồn định kỳ | ✅ 30 s/lần, 4-byte bộ đếm |
| 6 | Session LoRaWAN bền vững qua mất điện | ✅ persistence NVS, xác nhận qua TTN |
| 7 | Payload hợp đồng với phía web | ✅ schema B7 đã chốt (`docs/web/PAYLOAD_B7.md`) |

### 1.3 Invariant thiết kế quan trọng nhất

> **Còi và LED là thiết bị an toàn tại chỗ — không được phép phụ thuộc
> trạng thái mạng.**

Invariant này được bảo đảm ở cấp cấu trúc code: thread render báo động
(`app_alarm.c`) chỉ đọc một cờ atomic; module này không include và không
gọi bất kỳ hàm nào của `app_lorawan.c`. Luồng LoRaWAN chỉ *báo cáo* trạng
thái báo động, không có quyền điều khiển còi.

---

## 2. CƠ SỞ LÝ LUẬN

### 2.1 LoRa PHY

**Chirp Spread Spectrum.** LoRa điều chế dữ liệu bằng chirp — sóng tần
số quét tuyến tính lên/xuống trên toàn dải băng thông. Một symbol LoRa
được mã hóa bằng `N_chirp = 2^SF` chirp khác biệt, trong đó SF (Spreading
Factor) từ SF7 đến SF12. Thuận lợi cốt lõi: bộ thu có thể giải điều chế
ở **SNR âm** nhờ processing gain của spread spectrum — tín hiệu yếu hơn
nền nhiễu vẫn giải mã được, yếu tố quyết định cho liên kết trong nhà
nhiều vật cản.

**Ba tham số chính và đánh đổi:**

| Tham số | Công thức/vai trò | Tăng lên thì |
|---|---|---|
| Spreading Factor SF | `N_chirp = 2^SF`; SF7–SF12 | symbol dài ≈ gấp đôi mỗi mức, airtime tăng, độ nhạy tăng, tốc độ giảm |
| Bandwidth BW | độ rộng dải tần (125 kHz phổ biến) | truyền nhanh hơn, độ nhạy giảm |
| Coding Rate CR | `CR_eff = 4/(4+CR)`, CR ∈ {1..4} | sửa lỗi mạnh hơn, airtime tăng |

**Tốc độ symbol và thời gian symbol:**

$$R_s = \frac{BW}{2^{SF}}, \qquad T_s = \frac{2^{SF}}{BW}$$

Airtime của một bản tin phụ thuộc SF, BW, CR, độ dài payload, header và
CRC. Một payload ngắn chưa chắc có airtime ngắn nếu phát ở SF cao — vì
vậy payload của thiết bị báo cháy được thiết kế cực ngắn (1–4 byte, mục
3.6) và chỉ yêu cầu ACK (confirmed) khi thực sự cần.

**RSSI, SNR và link budget.** RSSI (dBm, càng gần 0 càng mạnh) và SNR
(có thể âm) phải đánh giá cùng nhau. Cân đối liên kết:

$$P_{RX} = P_{TX} + G_{TX} + G_{RX} - L_{path} - L_{other}$$

Liên kết hoạt động khi $P_{RX}$ cao hơn độ nhạy của bộ thu một mức dự
phòng. Trong bring-up thực tế của project, gateway đo được **RSSI −17 dBm
/ SNR 8.5** trên uplink trong nhà — dư địa liên kết rất tốt.

### 2.2 LoRaWAN

**Kiến trúc star-of-stars.** Mạng gồm end device ↔ gateway (RF) ↔
Network Server / Application Server / Join Server (backbone IP). Gateway
chỉ chuyển tiếp giữa PHY và IP; toàn bộ logic (xóa duplicate, giải mã,
quản lý session) nằm ở server — end device giữ đơn giản tối đa.

**Device Class — chọn Class A:**

| Class | Cửa sổ nhận | Ưu | Nhược | Phù hợp |
|---|---|---|---|---|
| **A** | ngay sau mỗi uplink (2 cửa sổ ngắn) | tiết kiệm năng lượng nhất, bắt buộc hỗ trợ | downlink chỉ chờ đến sau uplink kế | thiết bị uplink-centric ✅ |
| B | cửa sổ định kỳ đồng bộ beacon | downlink dự đoán được | phức tạp, tốn năng lượng | cần downlink lịch |
| C | thu gần như liên tục | downlink gần như tức thời | tốn năng lượng lớn | nguồn ổn định + cần downlink tức thời |

Thiết bị báo cháy chủ yếu **gửi cảnh báo lên**, nên Class A là lựa chọn
đúng. Hệ quả đã tính đến: lệnh downlink (tương lai — xóa báo động từ xa)
chỉ có thể xuống trong cửa sổ RX sau một uplink — với heartbeat 30 s,
độ trễ tối đa ~30 s (đã ghi trong PAYLOAD_B7.md §4).

**Kích hoạt OTAA và bảo mật.** OTAA (Over-The-Air Activation) trao đổi
Join Request/Accept để sinh phiên khóa mới mỗi lần join — chống lại việc
tái dùng DevNonce, và session keys luôn mới sau mỗi lần kích hoạt. Bảo
mật dùng AES-128 với hai khóa phiên: NwkSKey (tính MIC, mã hóa tầng
mạng) và AppSKey (mã hóa tầng ứng dụng). ABP bị loại vì khóa tĩnh gắn
cứng + counter không reset an toàn khi thiết bị bị mất điện.

**Region AS923-2, duty cycle và TTN Fair Use Policy.** Thiết bị cấu hình
biến thể AS923-2; uplink thực tế đo được trên kênh mặc định tại
**921.6 MHz**. Băng AS923 áp **duty cycle 1%** — thiết bị không được phát
quá 1% thời gian, buộc payload ngắn và nhịp gửi vừa phải. Riêng mạng cộng
đồng TTN có chính sách Fair Use gắt hơn: **~30 giây airtime/ngày/thiết bị**.
Nhịp heartbeat hiện tại 30 s (= 2,880 tin/ngày) phù hợp giai đoạn demo;
khi chạy dài hạn cần hạ về cấp phút hoặc tự host network server (đã liệt
kê ở chương 6).

**ADR.** Với node cố định trong phòng (trường hợp của thiết bị), ADR cho
phép mạng tối ưu data rate theo lịch sử liên kết — giảm airtime khi liên
kết tốt. Được bật mặc định phía LBM; không giả định tối ưu ngay từ gói đầu.

### 2.3 Zephyr RTOS

Project dùng **Zephyr v4.4.0** dưới dạng west workspace: manifest repository
khai báo Zephyr + các module (cmsis_6, hal_ambiq, lora-basics-modem,
loramac-node), mỗi application là thư mục tự trị mang board mặc định và
`ZEPHYR_MODULES` tường minh của mình. Ba khái niệm Zephyr sử dụng trọng
tâm trong firmware này:

| Khái niệm | Vai trò trong project |
|---|---|
| **Devicetree + overlay** | mô tả cảm biến MAX30105 trên bus I2C2, node còi/LED, phân vùng NVS — không sửa driver khi đổi chân |
| **Kconfig (`prj.conf`)** | bật subsystem (I2C, GPIO, SENSOR, MAX30101), chọn cấu hình build |
| **Threads + kernel objects** | 4 thread ưu tiên khác nhau, msgq truyền lệnh, semaphore đánh thức worker, atomic flag |

Chi tiết từng bước học Zephyr nằm tại `docs/firmware/zephyr-guide/`.

### 2.4 Nguyên lý dò khói quang học MAX30105

**Cấu trúc chip.** MAX30105 tích hợp 3 LED (đỏ 660 nm, lục ~537 nm, hồng
ngoại 880 nm), một photodiode và ADC 18-bit phía sau, dữ liệu đổ vào FIFO.
Mỗi "kênh" trong FIFO tương ứng một slot LED được cấu hình; giá trị đọc ra
là số đếm quang (counts) tỉ lệ với ánh sáng phản xạ về photodiode.

**Particle sensing bằng tán xạ ngược.** Khói là tập hợp hạt lơ lửng
kích thước micromet. Khi LED phát xung, ánh sáng đi ra cửa kính; các hạt
khói nằm **trong vùng quang học phía trên cửa kính** tán xạ (scatter) một
phần ánh sáng trở lại — lượng photons về tới photodiode tăng theo mật độ
và kích thước hạt. Số đếm tăng đột biến so với nền = có hạt khói.

**Vùng quang học hiệu dụng — bài học thực nghiệm quan trọng.** Vùng mà
ánh sáng LED tương tác được chỉ cách cửa kính **vài mm đến ~1 cm**. Điều
này giải thích chính xác hai kết quả thử nghiệm của nhóm:

| Thử nghiệm | Kết quả | Giải thích |
|---|---|---|
| Đút tay che gần mặt kính | **kêu báo động** | bàn tay phản xạ IR trực tiếp về photodiode → counts tăng gấp nhiều lần nền (phản xạ vật thể, không phải khói) |
| Khói giấy lượn lơ lửng gần cảm biến | **không kêu** | luồng khói mỏng không trôi qua vùng quang học → tăng không đủ ngưỡng |

Hệ quả thiết kế: khi lắp vào vỏ, cửa kính phải nằm nơi khói tích tụ trôi
qua (khe hở hướng lên/ngang dưới trần). Ngược lại, hành vi "bị che là kêu"
có thể được giữ chủ đích như **tamper alarm** (cảm biến bị che/khóa là
hành vi đáng nghi trong phòng cháy).

**Xử lý tín hiệu — bốn lớp chống báo động giả:**

1. **Baseline động (EMA):** môi trường thay đổi liên tục (bụi tích tụ dần,
   ánh sáng, nhiệt) — ngưỡng cố định tuyệt đối sẽ sai theo thời gian.
   Baseline trượt exponential moving average tự bám giá trị "sạch".
2. **Ngưỡng tương đối:** so sánh với baseline (không phải 0) để bất biến
   giữa các unit LED/ADC khác nhau.
3. **Hysteresis:** ngưỡng bật cao hơn ngưỡng tắt → tránh dao động bật/tắt
   quanh một ngưỡng đơn.
4. **Debounce thời gian:** tín hiệu phải giữ vượt ngưỡng liên tục N giây —
   nhiễu đơn lẻ hoặc bóng người đi ngang không đủ thời gian.

**Nhịp chuông báo cháy EN 54-3.** Chuông báo cháy thương mại theo chuẩn
EN 54-3 phát theo pattern temporal đặc trưng: ba nhịp kêu ngắn cách nhau,
nghỉ dài, lặp — giúp tai người phân biệt với các loại chuông khác. Firmware
tái hiện pattern này (mục 3.4).

---

## 3. CƠ SỞ KỸ THUẬT — THIẾT KẾ FIRMWARE

### 3.1 Phần cứng và đấu nối

MCU: **RAK11720** (Ambiq Apollo3 Blue AMA3B1KK + SX1262), board ra chân tự
hàn của nhóm. Tổng số đấu nối liên quan firmware:

| Ngoại vi | Chân module | Giao tiếp | Ghi chú |
|---|---|---|---|
| MAX30105 | GP25 (SDA) / GP27 (SCL) | I2C2, **addr 0x57** | 100 kHz; INT không dùng (polling) |
| Còi module 5V (kích mức thấp) | GP42 | GPIO output, **active-low** | module có tầng transistor; nguồn 3.3V rail |
| LED báo động + trở | GP43 | GPIO output, active-high | dòng ~1–2 mA |
| SX1262 (nội bộ module) | GP8–GP11, GP15–GP18 | SPI1 | do board dts khai báo sẵn |
| Console | GP39 (TX) / GP40 (RX) | UART0, 115200 | debug |
| SWD | GP20 / GP21 | — | nạp/forensics |

**Bản đồ thanh ghi MAX30105 — bằng chứng thực nghiệm quyết định việc dùng
driver.** Datasheet và thư viện SparkFun mô tả LED PA tại 0x0B/0x0C/0x0D;
nhưng probe I2C trực tiếp bằng HydraBus trên chính module mua về cho thấy
module chấp nhận LED PA tại **0x0C/0x0D/0x0E** và slot config tại
0x11/0x12, đọc FIFO được 3 kênh dữ liệu thật (1151/720/37 → 1159/717/26
giữa hai lần đọc). Bản đồ này **trùng khớp driver `max30101` sẵn có của
Zephyr** — nhờ đó firmware dùng driver upstream thay vì viết reader riêng.
Địa chỉ I2C cũng được probe xác nhận là **0x57** (0xAE ghi / 0xAF đọc);
con số "0x15" trên trang bán hàng là PART_ID tại reg 0xFF, không phải địa chỉ.

**Ngân sách rail 3V3:** MCU ~3–5 mA + SX1262 burst TX ~90–120 mA + cảm biến
~1–3 mA trung bình + còi kêu ~20–30 mA + LED ~2 mA. Đỉnh lý thuyết khi
"kêu + phát đồng thời" ~150 mA — chưa đo đạc kiểm chứng dưới tải (mục 4.5).

### 3.2 Kiến trúc bốn thread

```mermaid
flowchart TB
    subgraph HW["Hardware"]
        SEN[MAX30105 @0x57]
        BUZ[Còi GP42]
        LED[LED GP43]
        RAD[SX1262]
    end
    subgraph FW["Firmware — 4 thread"]
        M["main (prio 0)<br/>heartbeat mỗi 30 s"]
        SD["smoke_detect (prio 3)<br/>poll 40 ms"]
        AT["alarm_thread (prio 5)<br/>tick 100 ms"]
        LW["lorawan_worker (prio 2)<br/>smtc_modem_run_engine"]
    end
    SEN -->|sensor API, FIFO 2 kênh| SD
    SD -->|app_alarm_set — cờ atomic| AT
    AT -->|gpio_pin_set_dt| BUZ
    AT -->|gpio_pin_set_dt| LED
    SD -->|send_uplink FPort 2 confirmed| LW
    M -->|send_uplink FPort 2 heartbeat| LW
    LW -->|SPI + LBM| RAD
```

| Thread | Độ ưu tiên | Stack | Chu kỳ | Vai trò |
|---|---|---|---|---|
| `main` | 0 | mặc định | 30 s | heartbeat 4-byte FPort 2 khi joined; init các module |
| `lorawan_worker` | 2 | 2048 B | event-driven | chạy `smtc_modem_run_engine()`; rút msgq → `smtc_modem_request_uplink()` |
| `smoke_detect` | 3 | 2048 B | 40 ms | đọc FIFO qua sensor API, thuật toán dò khói (mục 3.4), phát sự kiện |
| `alarm_thread` | 5 | 1024 B | 100 ms | render trạng thái báo động: còi EN 54-3, LED sáng đứng |

Giao tiếp giữa các thread: `K_MSGQ_DEFINE(lorawan_msgq, ..., 4)` (hàng đợi
uplink depth 4, payload ≤64 B), `K_SEM_DEFINE(lbm_wake)` (đánh thức worker
khi có IRQ hoặc uplink mới), `atomic_t alarm_req` (cờ báo động — thread
an toàn, callable từ bất kỳ ngữ cảnh nào).

**Phân tách ưu tiên:** `smoke_detect` (3) chạy trước `lorawan_worker` (2)?
— ngược — worker (2) được ưu tiên hơn sensor (3) vì time-on-air không được
trễ; `alarm_thread` (5) thấp nhất vì chỉ render GPIO 100 ms một lần,
không bao giờ block đường dữ liệu.

### 3.3 Tích hợp LoRa Basics Modem (LBM) vào Zephyr

Zephyr v4.4.0 có hai tầng tích hợp LoRa: tầng driver PHY (cả loramac-node
lẫn LBM đều có backend) và tầng protocol `zephyr/lorawan` (**chỉ có**
backend loramac-node). RAK11720 dùng **LBM gọi trực tiếp** (`smtc_modem_*`)
vì LBM là stack Semtech hiện đại cho SX126x, có persistence xử lý sẵn.
Cái giá: phần "glue" giữa LBM và Zephyr phải tự viết — **porting layer 3
file**:

| File | Vai trò | Chi tiết |
|---|---|---|
| `storage_port.c` | persistence context LBM | wrap `smtc_modem_hal_context_store/restore` → NVS trên `storage_partition`; k_panic nếu ghi thất bại |
| `random_port.c` | entropy | Apollo3 không có TRNG → seed ChaCha20 từ RNG của SX1262 một lần lúc init, các lần sau không chiếm radio |
| `app_lorawan.c` | vòng đời modem | init, event callback (RESET→join OTAA AS923-2/restore session), msgq, worker thread |

Hai case study debug Usage Fault kinh điển (chi tiết đầy đủ tại
`bao_cao_bringup_rak11720.md`): (1) LBM khởi tạo `modem_radio` với radio
context NULL trên Zephyr glue → fix `smtc_modem_set_radio_context()`;
(2) `lbm_lib` là CMake sub-project không kế thừa cflags ARM Thumb của
Zephyr → engine biên dịch ARM-mode mà Cortex-M4 không chạy được → fix ép
`-mthumb -mcpu=cortex-m4` đệ quy toàn subtree.

### 3.4 Thuật toán dò khói

```mermaid
stateDiagram-v2
    [*] --> IDLE: baseline = mẫu đầu
    IDLE --> IDLE: ir ≤ base + max(base/2, 300)
    IDLE --> COUNTING: ir vượt ngưỡng (hoặc ir > base×4+20000)
    COUNTING --> IDLE: ngắt dưới 2,5 s
    COUNTING --> ALARM: giữ liên tục ≥ 2,5 s
    ALARM --> ALARM: ir > base + base/8 (baseline đóng băng)
    ALARM --> IDLE: ir ≤ base + base/8 giữ ≥ 8 s → re-seed baseline
```

| Hằng số (`app_smoke.c`) | Giá trị | Diễn giải |
|---|---|---|
| `SMOKE_POLL_MS` | 40 | tần số thu mẫu 25 Hz |
| `SMOKE_BASELINE_DIV` | 256 | EMA α≈1/256 → τ ≈ 10 s |
| `SMOKE_RISE_NUM` | 2 | ngưỡng báo động = baseline + baseline/2 (+50%) |
| `SMOKE_DELTA_MIN` | 300 | sàn tuyệt đối khi baseline gần 0 |
| `SMOKE_SUSTAIN_MS` | 2500 | phải vượt ngưỡng liên tục 2,5 s (debounce) |
| `SMOKE_FAST_MULT` + `SMOKE_FAST_ABS` | 4 + 20000 | trip nhanh khi IR vọt ~4×baseline |
| `SMOKE_CLEAR_DIV` | 8 | xóa khi tụt về baseline + 12,5% (hysteresis) |
| `SMOKE_CLEAR_MS` | 8000 | yên tĩnh 8 s mới xóa báo động |
| `SMOKE_LOG_DIV` | 25 | log console ~1 s/lần để calibrate |

Bốn điểm thiết kế đáng chú ý:

1. **Baseline đóng băng khi đang báo động** — nếu không, EMA sẽ bám theo
   chính khói và báo động "tự tan" giữa đám cháy thật.
2. **Ngưỡng tương đối + sàn tuyệt đối** — bất biến giữa các unit, và
   không báo động giả khi baseline bằng 0.
3. **Kênh đo**: slot 1 (driver expose là `SENSOR_CHAN_RED`) là kênh chính
   — chọn theo đo thực nghiệm (kênh mạnh nhất ~1150 counts lúc probe);
   slot 2 (`SENSOR_CHAN_IR`) log kèm để có dữ liệu đổi kênh nếu cần.
4. **Sự kiện báo động phát uplink CONFIRMED** — cảnh báo cháy không chấp
   nhận mất gói; heartbeat ngược lại dùng unconfirmed cho rẻ.

### 3.5 Devicetree và cấu hình

Node cảm biến trong `boards/rak11720.overlay` — **mỗi giá trị nhân bản
chính xác session HydraBus đã verify trên hardware** (FIFO_CFG 0x4F,
SPO2_CFG 0x27, slots 0x11=0x21):

```dts
&i2c2 {
	max30105: max30105@57 {
		compatible = "maxim,max30101";       /* driver in-tree, map khớp module */
		reg = <0x57>;
		acq-mode = "multi-led";
		led-slot = <1 2 0 0>;                /* slot1 + slot2, bỏ slot3 yếu */
		led-pa = [ 24 24 00 ];               /* ~7,2 mA x 2 LED */
		smp-ave = <4>;
		adc-rge = <4096>;
		smp-sr = <100>;
		led-pw = <411>;                      /* 411 µs → ADC 18-bit */
		fifo-rollover-en;
		fifo-watermark = <15>;
	};
};

/ {
	buzzer: buzzer {
		compatible = "fire-alarm,gpio-output";
		gpios = <&gpio32_63 10 GPIO_ACTIVE_LOW>;   /* GP42 */
	};

	alarm_led: alarm-led {
		compatible = "fire-alarm,gpio-output";
		gpios = <&gpio32_63 11 GPIO_ACTIVE_HIGH>;  /* GP43 */
	};
};
```

Còi/LED dùng **binding ứng dụng riêng** (`dts/bindings/fire-alarm,gpio-output.yaml`):
node devicetree không khai báo compatible thì Zephyr không sinh macro thuộc
tính — `gpios` sẽ không truy cập được từ code. `prj.conf` bật
`CONFIG_I2C`, `CONFIG_GPIO`, `CONFIG_SENSOR`, `CONFIG_MAX30101` và
`CONFIG_BUILD_OUTPUT_HEX` (Apollo3 mặc định chỉ xuất .bin).

### 3.6 Payload — hợp đồng B7 (đã chốt)

Toàn bộ uplink đi trên **FPort 2**; phía nhận phân loại bằng **độ dài**:

| Độ dài | Loại | Nội dung | Loại LoRaWAN |
|---|---|---|---|
| 4 byte | heartbeat | bộ đếm u32 big-endian, bắt đầu 0, **reset khi reboot** | unconfirmed |
| 1 byte | alarm event | `0x01` = bắt đầu báo động · `0x02` = đã xóa | **confirmed** |

Quy tắc phía nhận (canon: `docs/web/PAYLOAD_B7.md`):

1. Liveness đo bằng thời gian — offline khi không có uplink quá
   `OFFLINE_AFTER_S` (120 s = 4 nhịp heartbeat), **không** đo bằng counter.
2. Counter chỉ để phát mất gói trong cùng một phiên boot.
3. Báo động được **ghim (latched)** — chỉ uplink `0x02` từ chính thiết bị
   mới xóa được; thiết bị chết giữa lúc báo động → dashboard vẫn đỏ + offline.
4. Payload lạ → lưu `decode_error` kèm raw, không ảnh hưởng trạng thái.

Firmware hiện tại **uplink-only** (chưa có handler downlink); phương án
downlink "xóa báo động từ xa" đã thiết kế sẵn trong PAYLOAD_B7.md §4 —
cài đặt khi firmware bổ sung RX (chương 6).

---

## 4. KẾT QUẢ KIỂM CHỨNG TRÊN HARDWARE

### 4.1 Môi trường phát triển và thiết bị đo

| Thành phần | Giá trị |
|---|---|
| Zephyr / SDK | v4.4.0 / Zephyr SDK 1.0.1 (ARM GCC 14.3.0), west 1.5.0 |
| Nạp/debug | pyocd 0.45.1 + ST-LINK/V2 (`pyocd flash -t ama3b1kk-kbr`) |
| Console | HydraBus (CLI UART bridge) + picocom, 115200 |
| Probe I2C | HydraBus mode `i2c` (đọc ghi thanh ghi trực tiếp) |
| Kiến trúc ứng dụng | Zephyr west workspace tại `firmware/`, app `rak11720` |

Kích thước build firmware chính: **FLASH 170,288 B / 976 KiB (17.04%)**,
**RAM 37,820 B / 320 KiB (11.54%)**. App phụ `uart-test` (tick console 2 Hz
— công cụ dò đường console): 14,896 B.

### 4.2 Chuỗi mốc kiểm chứng (14–15/11/2026)

| # | Mốc | Bằng chứng |
|---|---|---|
| 1 | Flash firmware chính (172,032 B / 21 sectors) | pyocd log "programmed 172032 bytes" |
| 2 | Boot ladder đầy đủ 4 thread | log UART §4.3 |
| 3 | Cảm biến sống: init driver OK, sampling 25 Hz | SWD `total_channels=2`, `raw` biến đổi 2059→2065 giữa 2 lần đọc; LED cảm biến nhấp nháy bằng mắt |
| 4 | Dữ liệu sạch trên console | `smoke:` 1 Hz, baseline ổn định 1741 (ch.4.3) |
| 5 | OTAA join (retry thành công) | `LBM join failed` → `LBM joined` → heartbeat #2/#3 |
| 6 | Uplink thật qua radio | `LBM uplink queued: port=2 len=4` → `LBM uplink finished` ×2 |
| 7 | Persistence session qua nạp/reset | TTN uplink đều đặn ~1 giờ, không join lại |
| 8 | Còi EN 54-3 qua test SWD | người dùng nghe "kêu 3 cái, ngưng, lại 3 cái" |
| 9 | LED sáng đứng suốt chu kỳ còi | xác nhận bằng mắt trong cùng test |
| 10 | Console route hoạt động | `uart-test tick` stream sạch 2 Hz qua HydraBus |

### 4.3 Log UART thật (trích capture HydraBus, nguồn: WORKLOG 20:46–21:48)

```text
*** Booting Zephyr OS build v4.4.0 ***
=== RAK11720 Fire Alarm System Starting ===
Alarm thread started (buzzer GP42 active-low, LED GP43)
LBM reset
RAK11720 LBM modem initialized
Main thread: waiting for LoRaWAN join...
LoRaWAN worker thread started (prio 2)
Smoke thread started
smoke: ch=1736 1736/2534 base=1741 idle
smoke: ch=1744 1744/2461 base=1741 idle
... (67 dòng smoke: trong 70 giây)
LBM join failed
Main thread: queuing heartbeat #2 to port 2...
Main thread: queuing heartbeat #3 to port 2...
LBM uplink queued: port=2 len=4
LBM uplink finished
LBM uplink finished
```

Ghi chú trung thực: log trên là trích dẫn nguyên văn từ capture; số
`1736/2534` là kênh slot1/slot2; `LBM join failed` đầu phiên là DevNonce
bị TTN từ chối (replay-guard sau khi đổi module) — LBM tự retry và join
thành công ngay nhịp sau.

### 4.4 Bằng chứng SWD (forensics trên firmware đang chạy)

| Vị trí RAM | Trạng thái module cũ (14/11 trưa) | Trạng thái module mới (14/11 tối) | Kết luận |
|---|---|---|---|
| `__devstate_dts_ord_54` (i2c2) | init_res=0 ✓ | init_res=0 ✓ | bus I2C firmware luôn OK |
| `__devstate_dts_ord_55` (max30105) | **init_res=5 (EIO — NACK)** | **init_res=0** | lỗi module cũ hư pad, không phải code |
| `max30101_data` total_channels | 0 (init chưa xong) | **2** | driver dựng đúng 2 kênh FIFO |
| UART0 FR (0x4001c018) | 0x196 → **BUSY=1** | 0x1c6 → **BUSY=1** | chip luôn phát console ra GP39 |

Phương pháp test báo động **không cần khói và không gây uplink giả**:
ghi cờ `alarm_req` (0x10012270) = 1 qua `pyocd cmd write32` → thread
render phát pattern EN 54-3 → ghi = 0 để tắt. Chỉ thread `smoke_detect`
mới có quyền phát uplink báo động, nên test này sạch đối với TTN.

### 4.5 Đánh giá trung thực

| Đã kiểm chứng | Chưa kiểm chứng (chờ) |
|---|---|
| Build, flash, boot, 4 thread | Calibrate ngưỡng bằng khói thật (ngưỡng +50% hiện là placeholder hợp lý; tay che kêu, khói giấy lượn không kêu — mục 2.4) |
| Cảm biến sống + dữ liệu thật | Worst-case rail 3V3 (còi + confirmed TX đồng thời ~150 mA) |
| OTAA join + heartbeat + confirmed uplink | Downlink RX (firmware uplink-only) |
| Persistence session qua nạp/reset | Nhịp heartbeat production theo TTN FUP (30 s là cấu hình demo) |
| Còi EN 54-3 + LED (bằng tai/mắt + SWD) | recipe console HydraBus cần ghi lại tổ hợp chân chính xác người dùng tìm được |

---

## 5. KHÓ KHĂN KỸ THUẬT VÀ BÀI HỌC

| # | Sự cố | Nguyên nhân | Giải pháp | Bài học |
|---|---|---|---|---|
| 1 | Usage Fault `PC=0` lần 1 (02/11) | LBM khởi tạo `modem_radio` radio context NULL | `smtc_modem_set_radio_context()` sau HAL init | glue giữa stack thứ 3 và RTOS phải tự kiểm chứng |
| 2 | Usage Fault lần 2 (02/11) | `lbm_lib` là CMake sub-project, mất cflags Thumb | ép `-mthumb` đệ quy toàn subtree | sub-project CMake không kế thừa toolchain flags |
| 3 | Sensor không ACK (module cũ) | địa chỉ sai theo trang bán (0x15 = PART_ID) + module cũ hư pad | probe HydraBus xác nhận **0x57**; đổi module | tin probe hardware, không tin mô tả cửa hàng |
| 4 | Driver nghi "map sai datasheet" | module thật nhận LED PA tại 0x0C/0D/0E (≠ SparkFun) | probe chứng minh map trùng driver Zephyr → dùng driver in-tree | bản đồ thanh ghi phải verify từng module |
| 5 | Build fail: `gpios` không sinh macro | node devicetree thiếu compatible | binding app riêng `fire-alarm,gpio-output.yaml` | node không compatible = không có macro |
| 6 | Build fail: byte-array dts | `[0x24 24]` sai cú pháp | `[ 24 24 00 ]` | dts byte = 2 chữ số hex |
| 7 | Console câm nhiều giờ | HydraBus CDC là CLI không phải bridge; mode `uart` mặc định 9600; bridge không forward USB→TX; dây nhầm cặp chân | app `uart-test` (tick 2 Hz) cho người dùng tự dò; thủ tục `uart` → `speed 115200` → `bridge` | tách lỗi bằng test app tối giản; mọi giả định về đường truyền phải đo được |
| 8 | Join fail lần đầu (module mới) | DevNonce replay-guard của TTN | LBM tự retry với DevNonce tăng | OTAA tự phục hồi — không can thiệp |

**Năm bài học tổng kết:** (1) probe hardware trước khi tin bất kỳ tài liệu
nào — cả datasheet lẫn trang bán hàng; (2) devicetree là hợp đồng — node
thiếu compatible là node câm; (3) SWD forensics (halt/read32/reg) biến
mọi nghi vấn "chết hay sống" thành câu trả lời chắc chắn; (4) test bằng
cờ ghi trực tiếp RAM an toàn hơn test bằng chất kích thích thật (khói) và
không gây dữ liệu giả; (5) khi đường truyền nghi ngờ, tách lỗi bằng app
test tối giản có đầu ra liên tục.

---

## 6. HƯỚNG PHÁT TRIỂN

1. **Calibration ngưỡng dò khói bằng khói thật**: đốt nhang, đưa khói trôi
   qua mặt kính, ghi giá trị `smoke:` tăng tới đâu → chỉnh
   `SMOKE_RISE_NUM`/`SMOKE_DELTA_MIN` một lần theo số liệu; quyết định có
   giữ "tay che = kêu" như tamper alarm.
2. **Downlink "xóa báo động từ xa"**: firmware bổ sung RX handler theo spec
   PAYLOAD_B7.md §4 (FPort 2, `0x02`, confirmed, HIGHEST priority; Class A
   chờ tối đa ~30 s sau uplink kế).
3. **Low-power + watchdog**: `prj_lowpower.conf` (tắt serial/log theo mẫu
   USP), `wdt0` fed từ vòng LBM, đo dòng ở chế độ ngủ — thiết bị báo cháy
   là thiết bị an toàn nên watchdog là bắt buộc khi lên production.
4. **Nhịp heartbeat production**: 30 s hiện tại là cấu hình demo; theo
   TTN FUP (~30 s airtime/ngày) cần hạ về cấp phút hoặc tự host network
   server; đồng bộ ngưỡng liveness phía nhận (120 s → 4×chu kỳ mới).
5. **Tài liệu đồng bộ**: ARCHITECTURE.md đang lỗi thời so với hiện trạng
   (ghi trạng thái ngày 02/11) — chương 3 của tài liệu này là nguồn cập nhật.

---

## 7. TÀI LIỆU THAM KHẢO

1. LoRa Alliance — *LoRaWAN 1.0.x / Regional Parameters* — lora-alliance.org
2. The Things Network / The Things Stack — *Fair Use Policy, MQTT Integration, Payload Formatters* — thethingsstack.org
3. Zephyr Project — *Zephyr 4.4.0 Documentation* (west, devicetree, Kconfig, threads) — docs.zephyrproject.org
4. RAKwireless — *RAK11720 WisDuo Module Datasheet* (pin definition, register/pad map) — docs.rakwireless.com
5. Analog Devices (Maxim Integrated) — *MAX30105 Particle-Sensing Datasheet* — analog.com
6. Semtech — *LoRa Basics Modem documentation, lbm_lib PORTING_GUIDE* — semtech.com
7. SparkFun — *MAX3010x Particle Sensor library và hướng dẫn particle/smoke sensing* — github.com/sparkfun
8. EN 54-3 — *Fire detection and fire alarm systems — Part 3: Fire alarm devices — Sounders*
9. Tài liệu nội bộ: `docs/firmware/bao_cao_firmware_bao_chay_2026-11-14.md`, `docs/firmware/bao_cao_bringup_rak11720.md`, `docs/web/PAYLOAD_B7.md`, `docs/firmware/WORKLOG.md`

---

## PHỤ LỤC A — LỆNH THAO TÁC CHUẨN

```bash
# Build + flash firmware chính (từ firmware/, venv đã activate)
west build -d build/rak11720 rak11720
pyocd flash -t ama3b1kk-kbr build/rak11720/zephyr/zephyr.hex
pyocd reset -t ama3b1kk-kbr -v

# App test UART console
west build -p always -d build/uart-test rak11720-uart-test
pyocd flash -t ama3b1kk-kbr build/uart-test/zephyr/zephyr.hex

# Test báo động qua SWD (không gây uplink giả lên TTN)
pyocd cmd -t ama3b1kk-kbr -c "halt" -c "write32 0x10012270 1" -c "go"   # ON
pyocd cmd -t ama3b1kk-kbr -c "halt" -c "write32 0x10012270 0" -c "go"   # OFF

# Forensics SWD khi nghi ngờ
pyocd cmd -t ama3b1kk-kbr --elf build/rak11720/zephyr/zephyr.elf \
    -c "halt" -c "reg pc" -c "read32 0x1001027c 28" -c "go"
```

> Địa chỉ `0x10012270` (`alarm_req`) và `0x1001027c` (`max30101_data`) là
> symbol đã verify bằng `nm` trên ELF build 22ab31f — thay đổi firmware
> phải tra lại bằng `nm`.
