# RAK3172 Fire Alarm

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
├── docs/
├── modules/
├── zephyr/
├── .gitignore
├── README.md
└── west.yml
```

Root project là manifest repository. Source Zephyr và các module được tải vào
workspace nhưng không được commit vào Git.

## Build và flash

Các lệnh build và flash sẽ được bổ sung sau khi được kiểm chứng trong workspace
độc lập này.

## Tài liệu

- [Thiết lập môi trường](docs/SETUP.md)
- [Nhật ký thực hiện](docs/WORKLOG.md)
- [Kiến trúc hệ thống](docs/ARCHITECTURE.md)
