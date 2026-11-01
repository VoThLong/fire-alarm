# Firmware — chuông báo cháy LoRaWAN (Zephyr)

West workspace của Zephyr v4.4.0 chứa hai application độc lập. Mỗi app là
một thư mục tự trị 100%: tự mang default board, module list và credential
của mình trong CMakeLists — workspace không giữ default riêng cho app nào.

| Thư mục | MCU | Board mặc định | LoRaWAN backend | Trạng thái |
|---|---|---|---|---|
| [rak3172/](rak3172/README.md) | RAK3172 (STM32WLE5CC) | `rak3172/stm32wle5xx` | LoRaMac-node qua `zephyr/lorawan` | OTAA + uplink TTN đã xác nhận trên Nucleo-WL55JC1 (2026-09-17); RAK3172 chưa flash |
| [rak11720/](rak11720/README.md) | RAK11720 (Apollo3 Blue + SX1262) | `rak11720/apollo3_blue` | Semtech LoRa Basics Modem, gọi trực tiếp | Build đạt; chưa verify trên board |

## Setup một lần mỗi máy

```bash
cd firmware
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "west==1.5.0"

mkdir .west                          # chỉ khi clone mới chưa có .west
west config --local manifest.path .
west config --local manifest.file west.yml
west update                          # tải zephyr 4.4.0 + 5 module
python -m pip install -r zephyr/scripts/requirements.txt
west zephyr-export                   # đăng ký Zephyr CMake package, 1 lần

export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdks/zephyr-sdk-1.0.1"  # theo máy
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
```

Hướng dẫn từng bước cho bản clone mới:
[docs/firmware/GETTING_STARTED.md](../docs/firmware/GETTING_STARTED.md).
`west zephyr-export` thay thế hoàn toàn cho `-DZephyr_DIR=...` cũ.

## Build — mỗi app một lệnh

Từ `firmware/` với venv đã activate:

```bash
west build -d build/rak3172  rak3172
west build -d build/rak11720 rak11720
```

Default board và danh sách module nằm trong CMakeLists.txt của từng app.
Ghi đè board khi cần, ví dụ demo Nucleo:

```bash
west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172
```

Lần build sau chạy lại y hệt lệnh (west tự incremental). Flash bằng
`west flash -d <build-dir>`; trạng thái flash từng app xem README của app.

## Lưu ý kỹ thuật

- `modules/` không commit — do `west update` tải về: cmsis_6, hal_stm32,
  hal_ambiq, loramac-node, lora-basics-modem.
- Mỗi app phải khai báo `ZEPHYR_MODULES` tường minh trong CMakeLists
  (không dùng `ZEPHYR_EXTRA_MODULES`): danh sách tường minh tắt cơ chế dò
  module tự động của west, vốn nhận nhầm manifest repository (self path
  `.`) thành một module và làm đệ quy Kconfig.
- Credentials OTAA nằm ở `rak3172/local/` và `rak11720/local/`
  (gitignored). Clone mới build được ngay mà không cần credential; khi đó
  firmware init xong sẽ dừng trước khi join.
