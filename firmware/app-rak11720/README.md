# RAK11720 với LoRa Basics Modem

Ứng dụng này dành cho `rak11720/apollo3_blue` và radio SX1262. `app/` là ứng
dụng RAK3172 riêng, vẫn dùng LoRaMac-node.

`boards/rak11720.overlay` là nơi bổ sung chân cảm biến và báo động của ứng
dụng. Hiện file chỉ có chú thích vì devicetree của bo đã khai báo SX1262, UART
và phân vùng lưu trữ; chưa có sơ đồ đấu nối cảm biến hoặc còi.

Ứng dụng RAK11720 gọi trực tiếp Semtech LBM API vì Zephyr 4.4.0 chưa nối LBM
vào `zephyr/lorawan/lorawan.h`. Khi có credential riêng, firmware cấu hình
AS923-2, Class A, join OTAA rồi gửi `test` một lần trên FPort 2. Nếu chưa có
credential, firmware dừng trước khi khởi động modem.

LBM core được build từ module Semtech. Context modem được lưu trong phân vùng
`storage_partition` của board bằng NVS; mã sẽ dừng khi NVS không khởi tạo hoặc
ghi thất bại. Nguồn ngẫu nhiên của modem được khởi tạo một lần từ RNG của SX1262
rồi dùng ChaCha20 để phục vụ các lần gọi tiếp theo mà không chiếm radio. Phần
radio RNG, NVS sau mất nguồn, join và uplink **chưa được kiểm chứng trên phần
cứng**. Bản build chỉ xác nhận biên dịch và liên kết; không chứng minh radio
hoạt động hoặc bản tin đã đến TTN.

## Credential riêng cho RAK11720

Tạo `app-rak11720/local/lorawan_credentials.h` với ba macro sau, dùng giá trị
của **device RAK11720 riêng** trên network server:

```c
#define LORAWAN_DEV_EUI  { /* 8 byte */ }
#define LORAWAN_JOIN_EUI { /* 8 byte */ }
#define LORAWAN_APP_KEY  { /* 16 byte */ }
```

Thay chú thích bằng các byte `0xNN` cách nhau bằng dấu phẩy. Thư mục `local/`
đã được `.gitignore` bỏ qua. Không dùng lại DevEUI/khóa của RAK3172. Firmware
không in credential ra console. LBM 4.9.0 dùng LoRaWAN 1.0.4.x; ứng dụng dùng
cùng AppKey cho hai trường khóa theo LoRaWAN 1.0.x.

## Build

Từ gốc repo, sau `west update`, chạy với SDK đã cài. Dùng CMake trực tiếp vì
West defaults của workspace đang dành cho ứng dụng kia. Thay đường dẫn SDK:

```sh
lbm_modules="$PWD/modules/hal/cmsis_6;$PWD/modules/hal/ambiq;$PWD/modules/lib/lora-basics-modem;$PWD/modules/lib/loramac-node"
cmake -S app-rak11720 -B build-rak11720-lbm -G Ninja \
  -DBOARD=rak11720/apollo3_blue \
  "-DZephyr_DIR=$PWD/zephyr/share/zephyr-package/cmake" \
  "-DZEPHYR_BASE=$PWD/zephyr" \
  "-DPython3_EXECUTABLE=$PWD/.venv/bin/python" \
  "-DZEPHYR_SDK_INSTALL_DIR=/path/to/zephyr-sdk-1.0.1" \
  -DZEPHYR_TOOLCHAIN_VARIANT=zephyr \
  "-DZEPHYR_MODULES=$lbm_modules"
cmake --build build-rak11720-lbm
```

Zephyr 4.4.0 cần module `loramac-node` trong danh sách trên để khai báo symbol
Kconfig cho SX1262. Backend được chọn vẫn là LBM; LoRaMac-node không được liên
kết vào firmware này.

Khi thử trên board, kiểm tra UART, lần join đầu, uplink trên server, rồi reset
và mất nguồn nhiều lần để xác nhận DevNonce/context vẫn tăng và không bị server
từ chối. Không mass erase vùng `storage_partition` của thiết bị đã join.
