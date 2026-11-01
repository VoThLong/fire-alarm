# rak11720 — RAK11720 với LoRa Basics Modem

Ứng dụng dành cho `rak11720/apollo3_blue` và radio SX1262. `rak3172/` là
ứng dụng RAK3172 riêng, vẫn dùng LoRaMac-node. Hai app độc lập hoàn toàn:
mỗi app tự mang default board và module list trong CMakeLists.txt của mình.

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

## Build

Từ `firmware/`, sau khi workspace đã setup (`west update`, `west
zephyr-export` — xem README gốc firmware):

```bash
west build -d build/rak11720 rak11720
```

Board mặc định (`rak11720/apollo3_blue`) và module list nằm trong
CMakeLists.txt. `loramac-node` có trong danh sách chỉ để khai báo symbol
Kconfig cho SX1262; backend được chọn vẫn là LBM và LoRaMac-node không được
liên kết vào firmware. Mốc 2026-11-02: FLASH 48.812 B / RAM 25.224 B.

## Credential riêng cho RAK11720

Tạo `rak11720/local/lorawan_credentials.h` với ba macro sau, dùng giá trị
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

Khi thử trên board, kiểm tra UART, lần join đầu, uplink trên server, rồi reset
và mất nguồn nhiều lần để xác nhận DevNonce/context vẫn tăng và không bị server
từ chối. Không mass erase vùng `storage_partition` của thiết bị đã join.
