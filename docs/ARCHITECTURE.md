# Kiến trúc hệ thống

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

## Phần cứng chưa xác định

Chưa cấu hình cảm biến hoặc còi. Devicetree overlay chỉ được hoàn thiện sau khi
xác định:

- Loại cảm biến
- Loại còi
- Pinout
- Mạch kết nối
- Điện áp
- Kiểu tín hiệu
