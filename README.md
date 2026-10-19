# Fire Alarm: RAK3172 and RAK11720

This repository contains two separate Zephyr applications. `app/` is the
RAK3172 LoRaMac-node application. [app-rak11720](app-rak11720/README.md) is the
RAK11720 LoRa Basics Modem application with direct OTAA/uplink calls. Its build
passes, while operation on RAK11720 hardware is still unverified. Build each
application in its own output directory.

## Clone và dựng trên máy khác

Theo [hướng dẫn dựng mới](docs/GETTING_STARTED.md): clone repository,
tạo .venv, cấu hình west root, west update, cài Python dependencies,
chọn SDK 1.0.1, tạo credential local của device riêng rồi build/flash.
Không copy workspace hay credential của tác giả. Hướng dẫn gồm setup
CLI để build/flash và phân biệt demo Nucleo với target RAK; không yêu cầu IDE.

Bài tập chuông báo cháy sử dụng module RAK3172 và Zephyr RTOS.

Project hiện ở giai đoạn thiết lập workspace, kiểm chứng board và thử nghiệm
LoRa/LoRaWAN. Logic chuông báo cháy chỉ được triển khai sau khi có đầy đủ thông
tin về cảm biến, còi, pinout, mạch kết nối, điện áp và kiểu tín hiệu.

## Nền tảng

- Module: RAK3172
- SoC: STM32WLE5CC
- Zephyr board: `rak3172`
- Canonical board target: `rak3172/stm32wle5xx`
- Zephyr: v4.4.0
- Zephyr SDK: 1.0.1
- LoRaWAN backend dự kiến: Semtech LoRaMac-node qua Zephyr
- LoRaWAN class dự kiến: Class A
- Region dự kiến: AS923

Project không sử dụng Semtech USP hoặc `usp_zephyr` và không phụ thuộc project
TDoA hay workspace Zephyr learning.

## Cấu trúc dự kiến

```text
fire-alarm_lorawan/
├── .west/
├── app/
├── app-rak11720/
├── docs/
├── modules/
├── zephyr/
├── .gitignore
├── README.md
└── west.yml
```

Root project là manifest repository. Source Zephyr và các module được tải vào
workspace nhưng không được commit vào Git.

## Build

Application tối thiểu đã build thành công cho `rak3172/stm32wle5xx` với Zephyr
v4.4.0 và SDK 1.0.1. Sau khi kích hoạt `.venv` và cấu hình SDK theo SETUP:

```bash
west build -b rak3172/stm32wle5xx app -d build-app-explicit -- \
  -DZephyr_DIR="$PWD/zephyr/share/zephyr-package/cmake" \
  -DZEPHYR_MODULES="$PWD/modules/hal/cmsis_6;$PWD/modules/hal/stm32;$PWD/modules/lib/loramac-node"
```

Lệnh được chạy từ root project. Danh sách module tường minh tránh nhận nhầm
manifest repository thành module vì Zephyr core nằm trong thư mục `zephyr/`.

Kết quả application tối thiểu: Flash 15.844 byte, RAM 4.352 byte.

## Flash

RAK3172 chưa nạp thành công. Nucleo đã flash qua West và
ST-LINK tích hợp và xác nhận UART; xem SETUP/WORKLOG.

## Target demo NUCLEO-WL55JC1

Scaffold đã build thành công trên Zephyr v4.4.0 với target
`nucleo_wl55jc/stm32wl55xx`, dùng SDK 1.0.1 và ba module hiện có.
Không thay thế việc kiểm chứng phần cứng RAK3172. Từ root, khi `.venv` đã
activate và West local CMake defaults đã thiết lập theo SETUP:

```bash
west build -b nucleo_wl55jc/stm32wl55xx app -d build-nucleo-app
```

Kết quả: Flash 16768 byte, RAM 4352 byte. Build RAK vẫn giữ riêng;
West mặc định đã đổi sang Nucleo ngày 2026-09-17. `app/build` dùng Nucleo;
cache RAK trước đó giữ trong `app/build-rak3172-20260917`. Các số trên là
mốc scaffold ban đầu; trạng thái mới nhất bên dưới đã có OTAA/uplink TTN.

Application dùng tên CMake chung `fire_alarm_lorawan`. Hai overlay
`app/boards/rak3172.overlay` và `app/boards/nucleo_wl55jc.overlay` hiện
chỉ là chú thích, không cấu hình cảm biến/còi. prj.conf đã bật LoRaWAN
LoRaMac-node/AS923 và build đạt trên Nucleo: FLASH 52 KiB/RAM 10944 byte.
Các số trên là mốc build ban đầu. main.c hiện đã khởi động Settings,
LoRaWAN Class A, join OTAA và gửi một uplink unconfirmed FPort 2.
TTN đã xác nhận nhận payload test trên AS923-2 ngày 2026-09-17.
Main/workqueue stack đều 2048 byte; chưa kiểm chứng downlink hoặc nonce
persistence qua mất nguồn. Không có logic cảm biến/còi.

## Tài liệu chi tiết

- [Thiết lập môi trường](docs/SETUP.md)
- [Dựng từ bản clone mới](docs/GETTING_STARTED.md)
- [Nhật ký thực hiện](docs/WORKLOG.md)
- [Kiến trúc hệ thống](docs/ARCHITECTURE.md)
