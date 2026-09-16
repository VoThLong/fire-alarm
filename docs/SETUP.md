# Thiết lập môi trường

## Workspace

Project sử dụng west workspace độc lập tại:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
```

Root project đồng thời là manifest repository. `.west/config` sẽ sử dụng
`manifest.path = .` sau bước khởi tạo west.

## Phiên bản đã kiểm tra

- Git: 2.55.0
- West: 1.5.0
- CMake: 4.3.1
- Python: 3.14.7
- Zephyr: v4.4.0
- Zephyr SDK: 1.0.1
- ARM GCC trong Zephyr SDK: 14.3.0

## Zephyr SDK

Đường dẫn SDK trên máy hiện tại:

```text
/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1
```

Cách cấu hình `ZEPHYR_SDK_INSTALL_DIR` sẽ được thêm sau khi lệnh được kiểm
chứng bằng lần build đầu tiên.

## Python virtual environment

Project sẽ sử dụng `.venv` riêng. Không sử dụng virtual environment của project
TDoA hoặc workspace learning.

Các lệnh tạo môi trường và cài Python dependency sẽ được ghi tại đây sau khi
được chạy và kiểm chứng trong workspace này.

## West workspace

Manifest nằm tại `west.yml` và khóa Zephyr ở tag `v4.4.0`. Các lệnh khởi tạo
west và tải module sẽ được thêm sau khi thực thi thành công.

## Board

Zephyr v4.4.0 có board `rak3172`, sử dụng SoC STM32WLE5CC. Canonical board
target là `rak3172/stm32wle5xx`.

## Build, flash, UART và CLion

Hướng dẫn build pristine, flash qua SWD, UART console và cấu hình CLion sẽ được
bổ sung sau từng lần kiểm chứng thực tế. Không đưa lệnh chưa kiểm chứng vào tài
liệu hướng dẫn chuẩn.
