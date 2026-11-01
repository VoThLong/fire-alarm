# Kiến trúc hệ thống

> Cập nhật 2026-11-02 sau đợt tái cấu trúc. Tài liệu mô tả thư mục
> `firmware/` (west workspace Zephyr v4.4.0). Bản trước đây mô tả một app
> duy nhất `app/` với default build chung — đã lỗi thời.

## Tổng quan

Repo dùng chung của team có ba mảng `web/`, `firmware/`, `pcb/`; tài liệu
này mô tả mảng firmware. Firmware gồm **hai application độc lập 100%**,
mỗi MCU một thư mục, mỗi app tự mang default board, danh sách module và
credential riêng trong thư mục của mình. Workspace không giữ default build
riêng cho app nào.

```text
firmware/
├── west.yml                  # manifest duy nhất: zephyr v4.4.0 + 5 module
├── rak3172/                  # app 1 — tự chứa mọi cấu hình của nó
├── rak11720/                 # app 2 — tự chứa mọi cấu hình của nó
├── zephyr/, modules/         # source dùng chung, west update tải về, gitignored
└── build/rak3172, build/rak11720   # build output theo app
```

Chi tiết từng app: `firmware/rak3172/README.md`, `firmware/rak11720/README.md`.

## Hai application

| Tiêu chí | `rak3172/` | `rak11720/` |
| :--- | :--- | :--- |
| Phần cứng | RAK3172 — SoC STM32WLE5CC (radio STM32WL tích hợp) | RAK11720 — Ambiq Apollo3 Blue + SX1262 rời qua SPI |
| Board target mặc định | `rak3172/stm32wle5xx` | `rak11720/apollo3_blue` |
| LoRaWAN backend | Semtech **LoRaMac-node** qua subsystem `zephyr/lorawan` | Semtech **LoRa Basics Modem (LBM)** gọi trực tiếp |
| Region / Class | AS923-2, Class A, OTAA | AS923-2 (AS_923_GRP2), Class A, OTAA |
| NVM | Settings + NVS (`CONFIG_LORAWAN_NVM_SETTINGS`) | Context modem qua NVS bằng porting layer tự viết |
| Trạng thái | OTAA + uplink TTN đã kiểm chứng trên Nucleo-WL55JC1; RAK3172 chưa flash | Build đạt; chưa verify trên board |

## Kiến trúc phần mềm — `rak3172/`

```text
Application (src/main.c, zephyr/lorawan/lorawan.h)
    ↓
Zephyr kernel, Kconfig, Devicetree
    ├── hal_stm32 (STM32 HAL)
    │       ↓
    │   STM32WLE5CC
    └── Zephyr LoRaWAN subsystem
            ↓
        Semtech LoRaMac-node backend
            ↓
        st,stm32wl-subghz-radio driver
            ↓
        Radio tích hợp trong RAK3172
```

- Backend chọn bằng `CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y`.
- Subregion AS923-2 ép qua `zephyr_compile_definitions(
  REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2)` trong
  CMakeLists — definition phải chạm vào thư viện LoRaMac-node, không chỉ
  target app; không sửa source module tải về.
- Trạng thái LoRaWAN (DevNonce, session) persist qua Settings/NVS trên
  `storage_partition` với `CONFIG_LORAWAN_NVM_SETTINGS=y`.

## Kiến trúc phần mềm — `rak11720/`

```text
Application (src/main.c, smtc_modem_api.h trực tiếp)
    ↓
Semtech LoRa Basics Modem core (lbm_lib)
    │   porting layer tự viết:
    │   ├── storage_port.c  (--wrap context restore/store → NVS)
    │   ├── random_port.c   (SX1262 RNG → seed ChaCha20)
    │   └── main.c          (--wrap user_lbm_irq → k_sem)
    ↓
SX1262 SPI driver
    ↓
SX1262 rời trên board RAK11720
```

- Zephyr 4.4.0 chưa nối LBM vào `zephyr/lorawan/lorawan.h`, nên app gọi
  thẳng API `smtc_modem_*` và tự chạy event loop
  (`smtc_modem_run_engine()` + semaphore đánh thức từ ngắt radio).
- `CONFIG_LORAWAN` phải giữ tắt — subsystem LoRaWAN của Zephyr không có
  backend LBM trong phiên bản này.
- Context modem lưu NVS trong `storage_partition`; ngắt radio dùng
  semaphore nhị phân thay vì xử lý trong ISR.
- Entropy: khởi tạo một lần từ RNG của SX1262 rồi phục vụ qua ChaCha20,
  không chiếm radio cho các lần sau.
- `loramac-node` có trong `ZEPHYR_MODULES` của app này chỉ để lấy Kconfig
  symbol cho SX1262 — không được liên kết vào firmware.

## Hệ thống build

Mỗi app là một lệnh duy nhất, chạy từ `firmware/`:

```bash
west build -d build/rak3172  rak3172
west build -d build/rak11720 rak11720
```

- **BOARD mặc định** nằm trong CMakeLists của từng app, có điều kiện
  `if(NOT BOARD)` — ghi đè được bằng `west build -b ...` (ví dụ demo
  Nucleo) mà không ảnh hưởng app kia.
- **`ZEPHYR_MODULES` tường minh là bắt buộc** (không dùng
  `ZEPHYR_EXTRA_MODULES`): vì manifest khai báo `self: path: .`, cơ chế
  dò module tự động của west nhận nhầm workspace root thành một module và
  gây đệ quy Kconfig. Danh sách tường minh cũng tắt auto-discovery.
- `west zephyr-export` chạy một lần mỗi máy, thay thế hoàn toàn cho
  `-DZephyr_DIR` kiểu cũ.
- `.west/config` (gitignored, máy cục bộ) chỉ còn `[manifest]`,
  `[zephyr]` và SDK args — không còn board hay module chung.

## Luồng báo cháy dự kiến

```text
Cảm biến
    ↓
Ứng dụng chuông báo cháy
    ├── Bật còi tại chỗ
    └── Gửi cảnh báo LoRaWAN
              ↓
       Backend LoRaWAN của app (LoRaMac-node hoặc LBM)
              ↓
       Radio (STM32WL tích hợp hoặc SX1262 rời)
```

Luồng này như nhau ở tầng ứng dụng cho cả hai app; chỉ tầng backend và
driver khác nhau.

## LoRaWAN Class A

Class A phù hợp với thiết bị đầu cuối cần tiết kiệm năng lượng. Thiết bị chủ
động gửi uplink và chỉ mở hai cửa sổ nhận sau mỗi uplink.

Giới hạn quan trọng: network server không thể gửi downlink tùy ý vào mọi thời
điểm. Downlink phải chờ cửa sổ nhận sau uplink của thiết bị.

## Báo động tại chỗ

Việc kích hoạt còi tại chỗ phải độc lập với:

- Trạng thái join LoRaWAN
- Chất lượng sóng
- Gateway
- Network server
- Kết nối Internet
- Thành công hoặc thất bại của uplink

Lỗi mạng không được ngăn cản cảnh báo tại chỗ. Nguyên tắc này áp dụng cho
cả hai app.

## Không sử dụng Semtech USP

Project không dùng Semtech USP hay `usp_zephyr` cho cả hai app. App
`rak3172/` đi qua Zephyr upstream + LoRaMac-node; app `rak11720/` gọi thẳng
LBM. USP chỉ làm tăng dependency và độ phức tạp tích hợp cho phạm vi bài tập.

## Vì sao hai app dùng hai backend khác nhau

Lựa chọn backend gắn với **từng phần cứng**, không phải sở thích:

- `rak3172/` dùng LoRaMac-node vì trong Zephyr v4.4.0 backend này:
  - Có hỗ trợ trực tiếp `st,stm32wl-subghz-radio` (radio tích hợp STM32WL)
  - Được kết nối sẵn với Zephyr LoRaWAN subsystem
  - Đáp ứng Class A và region AS923 với khối lượng porting tối thiểu.
- `rak11720/` dùng LBM trực tiếp vì:
  - Apollo3 Blue + SX1262 rời không có backend LoRaWAN sẵn trong Zephyr
  - LBM là hướng Semtech khuyến nghị, đóng gói sẵn MAC engine + state
  - Subsystem LoRaWAN của Zephyr chưa có backend LBM ở v4.4.0, nên dùng
    subsystem là không thể; gọi thẳng API là con đường duy nhất.

Nếu phần cứng hoặc phiên bản Zephyr thay đổi, lựa chọn backend phải được
đánh giá lại cho từng app.

## Phần cứng chưa xác định

Chưa cấu hình cảm biến hoặc còi. Devicetree overlay chỉ được hoàn thiện sau khi
xác định:

- Loại cảm biến
- Loại còi
- Pinout
- Mạch kết nối
- Điện áp
- Kiểu tín hiệu

## Target demo NUCLEO-WL55JC1

Nucleo-WL55JC1 là **target thứ hai của app `rak3172/`** (overlay
`boards/nucleo_wl55jc.overlay`, build bằng `west build -b
nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172`) — dùng để kiểm
chứng phần mềm khi RAK chờ phần cứng. Từ 2026-11-02 Nucleo không còn là
default của workspace; default board của mỗi app nằm trong CMakeLists của
app đó. Kết quả trên Nucleo không thay thế kiểm tra pinout/clock/RF/nguồn
của RAK3172, và không dùng được cho `rak11720/` (SoC khác hoàn toàn).

## Trạng thái kiểm chứng

| Mốc | Thời điểm | Phạm vi |
| :--- | :--- | :--- |
| Nucleo-WL55JC1: Settings, OTAA join TTN, uplink FPort 2 | 2026-09-17 | App `rak3172/` trên board demo; không phải RAK |
| Build cả hai app + biến thể (no-credential, override Nucleo) | 2026-11-02 | Chỉ compile/link sau tái cấu trúc, không phải verify hardware mới |
| RAK3172 thật | — | Chưa flash thành công |
| RAK11720 trên board | — | Chưa thử |
| Downlink, persistence DevNonce qua mất nguồn, cảm biến/còi | — | Chưa kiểm chứng ở cả hai app |
