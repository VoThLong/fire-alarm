# Kiến trúc hệ thống

> **Lưu ý 2026-11-02:** tài liệu này viết trước khi tái cấu trúc. Hiện
> hai app nằm ở `firmware/rak3172/` và `firmware/rak11720/`, độc lập hoàn
> toàn (mỗi app tự mang default board + module list); tổng quan hiện hành
> xem `firmware/README.md`.

## Cấu trúc project

Application nằm trong `app/`. Zephyr core và các module upstream nằm trong cùng
west workspace nhưng không được commit vào Git.

```text
fire-alarm_lorawan/
├── app/
├── docs/
├── modules/
├── zephyr/
└── west.yml
```

Root project là manifest repository. `west.yml` khóa Zephyr ở release stable
v4.4.0 và chỉ import các module cần thiết.

## Quan hệ phần mềm

```text
Application
    ↓
Zephyr API, kernel, Kconfig và Devicetree
    ├── STM32 HAL
    │       ↓
    │   STM32WLE5CC
    └── Zephyr LoRaWAN API
            ↓
        Semtech LoRaMac-node
            ↓
        STM32WL radio driver
            ↓
        Radio tích hợp RAK3172
```

`hal_stm32` cung cấp phần hỗ trợ phần cứng STM32 được Zephyr sử dụng.
`cmsis_6` cung cấp phần CMSIS dành cho ARM Cortex-M. API LoRaWAN của Zephyr sử
dụng module Semtech LoRaMac-node làm backend khi
`CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y`.

## Luồng báo cháy dự kiến

```text
Cảm biến
    ↓
Ứng dụng chuông báo cháy
    ├── Bật còi tại chỗ
    └── Gửi cảnh báo LoRaWAN
              ↓
       Zephyr LoRaWAN API
              ↓
       Semtech LoRaMac-node
              ↓
       STM32WL radio driver
              ↓
       Radio tích hợp RAK3172
```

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

Lỗi mạng không được ngăn cản cảnh báo tại chỗ.

## Không sử dụng Semtech USP

Project sử dụng Zephyr upstream và LoRaMac-node thông qua Zephyr LoRaWAN API.
Semtech USP và `usp_zephyr` không cần thiết cho phạm vi bài tập, đồng thời sẽ
làm tăng dependency và độ phức tạp tích hợp.

## LoRaMac-node và LoRa Basics Modem

LoRa Basics Modem là hướng phát triển mới được Semtech khuyến nghị nói chung.
Tuy nhiên, tích hợp LBM trong Zephyr v4.4.0 chỉ cung cấp backend LoRa PHY cho
một số radio rời và không cung cấp backend Zephyr LoRaWAN API cho radio tích
hợp STM32WL.

Project sử dụng LoRaMac-node vì backend này trong Zephyr v4.4.0:

- Có hỗ trợ trực tiếp `st,stm32wl-subghz-radio`
- Có driver dành riêng cho STM32WL
- Được kết nối với Zephyr LoRaWAN subsystem
- Đáp ứng Class A và region AS923
- Giảm khối lượng porting ngoài phạm vi bài tập

Quyết định này gắn với Zephyr v4.4.0 và RAK3172. Nếu phần cứng hoặc phiên bản
Zephyr thay đổi, lựa chọn backend phải được đánh giá lại.

## Phần cứng chưa xác định

Chưa cấu hình cảm biến hoặc còi. Devicetree overlay chỉ được hoàn thiện sau khi
xác định:

- Loại cảm biến
- Loại còi
- Pinout
- Mạch kết nối
- Điện áp
- Kiểu tín hiệu

## Target demo STM32WL tương đồng

Người dùng chọn NUCLEO-WL55JC1 để kiểm chứng scaffold/phần mềm khi RAK chờ
kiểm tra phần cứng. Zephyr board target nucleo_wl55jc/stm32wl55xx dùng
radio STM32WL tích hợp; giữ Zephyr 4.4.0, SDK 1.0.1 và LoRaMac-node,
không thêm USP hoặc module. Mặc định West và build app/build đã đổi sang
Nucleo, nhưng RAK vẫn là phần cứng mục tiêu cuối và build riêng được giữ.
Board overlay RAK không dùng cho Nucleo. Chưa triển khai peripheral sensor/
còi; đã thêm LoRaWAN config, chưa xác nhận radio runtime trên Nucleo.
Kết quả Nucleo không thay thế kiểm tra pinout/clock/RF/nguồn của RAK.

Tên CMake hiện là fire_alarm_lorawan, không gắn với target RAK/Nucleo.
App dùng hai overlay theo board, đều comment-only; board upstream cung
cấp peripheral mặc định. Chưa triển khai sensor/còi; đã bật LoRaWAN
Kconfig ngày 2026-09-17, main vẫn là scaffold. Build tên chung đã đạt trên cả hai
board; lựa chọn target vẫn qua West/CMake BOARD, không qua tên project.

LoRaWAN build ban đầu dùng LoRaMac-node, secure element software với
workqueue stack 2048 byte, region AS923 mặc định AS923-1. Chưa xác nhận
subregion/server; chưa gọi start/set_class/join/send. Class A là mặc định
của MAC khi khởi tạo, sẽ chọn rõ bằng API ở bước triển khai tiếp theo.
Không thêm module, credential hoặc peripheral. Flash/UART scaffold đã
được người dùng kiểm chứng nhưng không chứng minh LoRaWAN runtime.

Trạng thái mới nhất 2026-09-17: AS923-2, TTN, OTAA/Class A; application
khởi động Settings/LoRaWAN, join và gửi một uplink unconfirmed FPort 2.
Main và workqueue stack 2048 byte. UART và TTN xác nhận payload test
nhận end-to-end trên Nucleo. Chưa có cảm biến/còi, downlink hoặc kiểm
chứng persistence nonce qua mất nguồn; RAK vẫn chờ kiểm tra phần cứng.
