# Dựng project từ bản clone mới (Linux)

Đọc toàn bộ trước khi chạy. Hướng dẫn dùng workspace độc lập; không sử
dụng source, module hoặc virtual environment của project khác. Thực hiện
trong thư mục mới, không nằm bên trong một west workspace đã có.

Cấu trúc sau tái cấu trúc 2026-11-02: workspace west nằm ở `firmware/`;
hai app `firmware/rak3172/` và `firmware/rak11720/` độc lập hoàn toàn,
mỗi app tự mang default board và module list trong CMakeLists.txt của
mình. Không còn `Zephyr_DIR`, `ZEPHYR_MODULES` hay default board nào cần
gõ tay hoặc cấu hình trong `.west/config`.

## 1. Chuẩn bị công cụ

Cần Git, Python có venv/pip, CMake, Ninja, device-tree-compiler (dtc).
Máy đã kiểm chứng dùng Python 3.14.7, CMake 4.3.1, west 1.5.0 và
Zephyr SDK 1.0.1 (ARM GCC 14.3.0). Zephyr 4.4.0 yêu cầu Python >=3.12.
SDK không đi kèm repository; cài SDK 1.0.1 có ARM GNU toolchain và host
tools theo [hướng dẫn SDK chính thức](https://docs.zephyrproject.org/latest/develop/toolchains/zephyr_sdk.html).

Flash Nucleo cần STM32CubeProgrammer CLI có trong PATH, quyền truy cập
USB ST-LINK và cáp USB truyền dữ liệu. Không chạy build/pip bằng sudo.
Nếu dùng SSH clone cần quyền truy cập repo.

## 2. Clone và tạo môi trường Python

Chạy tại thư mục cha mong muốn; thư mục fire-alarm phải chưa tồn tại.
Virtual environment nằm trong `firmware/.venv`:

```bash
git clone git@github.com:VoThLong/fire-alarm.git
cd fire-alarm/firmware
git status --short --branch
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "west==1.5.0"
west --version
```

## 3. Khởi tạo west metadata và tải source

Trong `firmware/`, với bản clone mới chưa có `.west`:

```bash
mkdir .west
west config --local manifest.path .
west config --local manifest.file west.yml
west update
python -m pip install -r zephyr/scripts/requirements.txt
west zephyr-export
```

`west update` tải Zephyr v4.4.0 và năm module theo allowlist trong
`firmware/west.yml`: cmsis_6, hal_stm32, hal_ambiq, loramac-node,
lora-basics-modem. `west zephyr-export` đăng ký Zephyr CMake package vào
`~/.cmake/packages` — chạy một lần mỗi máy; sau đó không cần
`-DZephyr_DIR` ở bất cứ đâu. Không dùng `west init -l .` vì nó tạo
`.west` ở thư mục cha.

## 4. SDK

Đặt biến theo nơi SDK 1.0.1 đã được cài, ví dụ:

```bash
export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdks/zephyr-sdk-1.0.1"
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
cat "$ZEPHYR_SDK_INSTALL_DIR/sdk_version"
"$ZEPHYR_SDK_INSTALL_DIR/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc" --version
```

Dừng nếu SDK không đúng 1.0.1. Hai biến này là cấu hình từng máy; có thể
export trong shell profile, hoặc lưu cục bộ bằng
`west config --local build.cmake-args "-DZEPHYR_SDK_INSTALL_DIR=... -DZEPHYR_TOOLCHAIN_VARIANT=zephyr"`
(`.west/config` bị ignore, không commit).

## 5. Credential OTAA

Firmware đọc credential từ `local/lorawan_credentials.h` trong từng app
(`firmware/rak3172/local/`, `firmware/rak11720/local/`); thư mục `local/`
không có trong Git. **Build không cần credential** (main.c có guard
`__has_include`): thiếu file thì firmware init xong sẽ dừng trước khi
join. Muốn join TTN thì tạo file với template sau, điền giá trị của
device riêng:

```c
#ifndef LORAWAN_CREDENTIALS_H
#define LORAWAN_CREDENTIALS_H

/* Điền mỗi macro bằng mảng byte thực từ device riêng trên TTN. */
#define LORAWAN_DEV_EUI  { /* 8 byte dạng 0xNN, cách bằng dấu phẩy */ }
#define LORAWAN_JOIN_EUI { /* 8 byte */ }
#define LORAWAN_APP_KEY  { /* 16 byte */ }

#endif
```

Tạo device TTN riêng: OTAA, LoRaWAN 1.0.4, RP002-1.0.4, AS923 Group 2
with only default channels; gateway cũng phải tương ứng. Giữ thứ tự byte
hex TTN hiển thị, không tự đảo. Không dùng credential của người khác,
không dùng chung DevEUI giữa hai app.

```bash
git check-ignore -v rak3172/local/lorawan_credentials.h
git ls-files rak3172/local
```

Lệnh đầu phải báo rule `local/` trong .gitignore, lệnh sau không in file.
Không `git add -f` credential. Compiler errors có thể in secret: che giá
trị trước khi chia sẻ log. ELF/HEX/BIN và dump flash có thể chứa key,
không chia sẻ/commit.

## 6. Build và flash

Mỗi app một lệnh, chạy từ `firmware/` với venv đã activate:

```bash
west build -d build/rak3172  rak3172    # RAK3172, LoRaMac-node
west build -d build/rak11720 rak11720   # RAK11720, LoRa Basics Modem
```

Default board nằm trong CMakeLists.txt của từng app; lần build sau chạy
lại y hệt lệnh (west tự incremental). Ghi đè board khi cần, ví dụ demo
Nucleo:

```bash
west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172
```

Trạng thái flash/verify từng app xem README trong thư mục app
(`firmware/rak3172/README.md`, `firmware/rak11720/README.md`). Tóm tắt
hiện tại: Nucleo đã join TTN + uplink OK; RAK3172 chưa flash thành công;
RAK11720 chỉ mới build. Mỗi lần boot app sẽ join OTAA rồi gửi một uplink
unconfirmed FPort 2, payload test (hex 74657374). Gắn anten đúng băng
trước khi chạy. Không reset liên tục để thử; tuân thủ airtime/network
policy. Không mass erase MCU: storage chứa trạng thái LoRaWAN/DevNonce.

Xem UART 115200 8N1; dùng `/dev/serial/by-id` để chọn đúng cổng. Mở
console trước rồi reset một lần nếu cần lấy boot log. TTN Live data phải
có FPort 2/payload test; log send thành công trên board không tự chứng
minh TTN nhận gói.

## 7. Làm việc trong terminal mới

```bash
cd firmware
source .venv/bin/activate
export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdks/zephyr-sdk-1.0.1"
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
west build -d build/rak3172 rak3172
```

Không cần IDE để build hoặc flash; debug chưa kiểm chứng.

## 8. Xử lý sự cố thường gặp

Các lỗi đã gặp thật trong dự án, kèm cách xử lý đã kiểm chứng:

- **`bad interpreter: .../firmware/.venv/bin/python` khi chạy west**
  Virtual environment đã bị dời thư mục — venv không relocatable (script
  trong `.venv/bin` nhúng đường dẫn tuyệt đối lúc tạo). Dựng lại: `rm -rf
  .venv`, lặp bước 2 và 3; `west update` không cần chạy lại nếu
  `modules/` còn nguyên, nhưng `west zephyr-export` phải chạy lại.

- **`recursive 'source' of 'Kconfig.zephyr' detected` khi build**
  App thiếu danh sách `ZEPHYR_MODULES` tường minh — cơ chế dò module tự
  động của west nhận nhầm manifest repository (`self: path: .`) thành một
  module và đệ quy Kconfig. Mỗi app trong repo đã khai báo sẵn
  `set(ZEPHYR_MODULES ...)` trong CMakeLists; lỗi này xuất hiện nếu bạn
  build một app mới ngoài repo hoặc đã vô tình xóa đoạn đó. Lưu ý:
  `ZEPHYR_EXTRA_MODULES` KHÔNG tắt được auto-discovery — phải dùng
  `ZEPHYR_MODULES`.

- **Không tìm thấy board khi build**
  Board mặc định nằm trong CMakeLists của từng app. Kiểm tra tên board
  trước khi ghi đè: `west boards -n '^rak3172$' --all-targets`. Đừng đổi
  board trong một build directory đã cache board khác — tạo `-d` mới.

- **`west: command not found`**
  Quên activate venv (`source .venv/bin/activate`) hoặc đang đứng ngoài
  `firmware/`.

- **MPU fault / sập sau khi join trên board thật**
  Stack 1024 byte không đủ cho AES trong `lorawan_join()`. Cả hai app đã
  đặt `CONFIG_MAIN_STACK_SIZE`/`CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048`
  (rak11720 main 4096). Không giảm xuống; nếu thêm code, tăng chứ không
  hy sinh stack.

- **TTN báo "Unknown fPort or Payload length"**
  Payload test `test` (hex 74657374) không có decoder phía server — đây
  không phải lỗi truyền tin. Xem mốc 2026-09-17 trong SETUP.md.

- **Device bị server từ chối sau khi nạp lại firmware / mất nguồn kéo dài**
  DevNonce hoặc context đã bị reset — thường do mass erase hoặc xóa vùng
  `storage_partition`. Không mass erase device đã join; nếu đã lỡ, đăng ký
  lại device hoặc xử lý theo chính sách nonce của network server.

## Giới hạn kiểm chứng

Sau tái cấu trúc 2026-11-02, các lệnh trong tài liệu này đã build đạt cho
cả hai app trên máy gốc (kèm biến thể: không credential, override Nucleo).
Các mốc verify hardware giữ nguyên giá trị: Nucleo Settings init, OTAA và
một uplink TTN đã đạt (2026-09-17); RAK3172 chưa flash; RAK11720 chưa
thử trên board. Chưa kiểm chứng downlink, nonce persistence qua mất
nguồn, cảm biến/còi. Không có lockfile cho host dependencies nên không
tuyên bố build bit-for-bit. Chi tiết phiên bản/SHA, lỗi và quyết định:
SETUP.md và WORKLOG.md.
