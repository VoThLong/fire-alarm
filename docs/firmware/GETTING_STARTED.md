# Dựng project từ bản clone mới (Linux)

Đọc toàn bộ trước khi chạy. Hướng dẫn dùng workspace độc lập; không sử
dụng source, module hoặc virtual environment của project khác. Thực hiện
trong thư mục mới, không nằm bên trong một west workspace đã có.

## 1. Chuẩn bị công cụ

Cần Git, Python có venv/pip, CMake, Ninja, device-tree-compiler (dtc).
Máy đã kiểm chứng dùng Python 3.14.7, CMake 4.3.1, west 1.5.0 và
Zephyr SDK 1.0.1 (ARM GCC 14.3.0). Zephyr 4.4.0 yêu cầu Python >=3.12.
SDK không đi kèm repository; cài SDK 1.0.1 có ARM GNU toolchain và host
tools theo [hướng dẫn SDK chính thức](https://docs.zephyrproject.org/latest/develop/toolchains/zephyr_sdk.html).

Flash Nucleo cần STM32CubeProgrammer CLI có trong PATH, quyền truy cập
USB ST-LINK và cáp USB truyền dữ liệu. Máy gốc dùng CubeProgrammer 2.23.0.
Không chạy build/pip bằng sudo. Nếu dùng SSH clone cần quyền truy cập repo.

## 2. Clone và tạo môi trường Python

Chạy tại thư mục cha mong muốn; thư mục fire-alarm phải chưa tồn tại:

```bash
git clone git@github.com:VoThLong/fire-alarm.git
cd fire-alarm
git status --short --branch
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "west==1.5.0"
west --version
```

Thay URL nếu fork repository. Các bước clone/cài công cụ trên máy mới
chưa được thực hiện toàn bộ trong phiên ghi tài liệu; các bước West/build
đã kiểm chứng trên máy gốc, initialization root kiểm thêm trong /tmp.

## 3. Khởi tạo west metadata trong root

Với bản clone mới chưa có .west, chạy:

```bash
mkdir .west
west config --local manifest.path .
west config --local manifest.file west.yml
west topdir
west config --local manifest.path
west update
west list -f '{name}|{path}|{revision}|{sha}'
west packages pip --install
python -m pip check
```

Đây là khởi tạo metadata tương đương topology mong muốn, không gọi
west init -l . vì lệnh đó tạo .west ở thư mục cha. mkdir không có -p:
nếu .west đã tồn tại thì dừng kiểm tra workspace hiện có, không ghi đè.
topdir phải là root bản clone, manifest.path phải là dấu chấm.
west update tải Zephyr 4.4.0 và đúng cmsis_6, hal_stm32, loramac-node.
Không cần west zephyr-export: chọn Zephyr_DIR tường minh ở bước tiếp.

## 4. SDK và cấu hình build local

Đặt biến theo nơi SDK 1.0.1 đã được cài. Ví dụ dưới đây giả sử SDK nằm
trong thư mục home của người chạy lệnh; `$HOME` tự lấy từ môi trường,
không phụ thuộc tên tài khoản. Nếu cài ở nơi khác, thay giá trị này:

```bash
export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdk-1.0.1"
cat "$ZEPHYR_SDK_INSTALL_DIR/sdk_version"
"$ZEPHYR_SDK_INSTALL_DIR/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc" --version
```

SDK không được tải tự động bởi biến này: thư mục phải tồn tại sau khi
cài SDK. Dừng nếu SDK không đúng 1.0.1. Từ root bản clone, cấu hình các
đường dẫn tự lấy PWD:

```bash
rak_modules="$PWD/modules/hal/cmsis_6"
rak_modules="$rak_modules;$PWD/modules/hal/stm32"
rak_modules="$rak_modules;$PWD/modules/lib/loramac-node"
rak_cmake_args="'-DZephyr_DIR=$PWD/zephyr/share/zephyr-package/cmake'"
rak_cmake_args="$rak_cmake_args '-DZEPHYR_SDK_INSTALL_DIR=$ZEPHYR_SDK_INSTALL_DIR'"
rak_cmake_args="$rak_cmake_args -DZEPHYR_TOOLCHAIN_VARIANT=zephyr"
rak_cmake_args="$rak_cmake_args '-DZEPHYR_MODULES=$rak_modules'"
west config --local -- build.cmake-args "$rak_cmake_args"
west config --local build.board nucleo_wl55jc/stm32wl55xx
west config --local build.cmake-args
west boards -n '^nucleo_wl55jc$' --all-targets
```

Explicit ZEPHYR_MODULES tránh root manifest repository bị nhận nhầm là
Zephyr module. .west/config bị ignore nên mỗi bản clone phải cấu hình lại.
Không chép .west/config từ máy khác vì có absolute paths. Nếu di chuyển
workspace/SDK phải tạo lại defaults và dùng build directory mới.

## 5. Credential OTAA riêng — bắt buộc trước build application hiện tại

Firmware hiện include app/local/lorawan_credentials.h, file không có
trong Git. Tự tạo thư mục app/local và file đó trong editor. Nội dung:

```c
#ifndef LORAWAN_CREDENTIALS_H
#define LORAWAN_CREDENTIALS_H

/* Điền mỗi macro bằng mảng byte thực từ device riêng trên TTN. */
#define LORAWAN_DEV_EUI  { /* 8 byte dạng 0xNN, cách bằng dấu phẩy */ }
#define LORAWAN_JOIN_EUI { /* 8 byte */ }
#define LORAWAN_APP_KEY  { /* 16 byte */ }

#endif
```

Đây là template chưa điền, không build được cho đến khi nhập đủ byte.
Không dùng credential của tác giả. Tạo device TTN riêng: OTAA, LoRaWAN
1.0.4, RP002-1.0.4, AS923 Group 2 with only default channels; gateway
cũng phải tương ứng. Giữ thứ tự byte hex TTN hiển thị, không tự đảo.
Key đã xuất hiện trong chat/log phải thay trước khi dùng.

```bash
git check-ignore -v app/local/lorawan_credentials.h
git ls-files app/local
```

Lệnh đầu phải báo /app/local/, lệnh sau không in file. Không git add -f
credential. Compiler errors có thể in secret: che giá trị trước khi chia
sẻ log. ELF/HEX/BIN và dump flash có thể chứa key, không chia sẻ/commit.

## 6. Build, flash và UART trên NUCLEO-WL55JC1

```bash
west build -b nucleo_wl55jc/stm32wl55xx app -d app/build
west flash --build-dir app/build
```

Lần đầu app/build phải chưa có; với cache lỗi/board khác chọn directory
mới thay vì xóa tùy tiện. Pristine có thể xóa output cũ: chỉ sử dụng khi
đã kiểm tra chính xác thư mục output và chấp nhận mất nội dung của nó.
Không mass erase MCU: storage chứa trạng thái LoRaWAN/DevNonce.

Flash sẽ chạy firmware: mỗi lần boot join OTAA rồi gửi một uplink
unconfirmed FPort 2, payload test (hex 74657374). Gắn anten đúng băng trước
khi chạy. Không reset liên tục để thử; tuân thủ airtime/network policy.
Nucleo dùng ST-LINK tích hợp, không cần probe ngoài. Xem UART 115200 8N1;
dùng /dev/serial/by-id để chọn đúng cổng, không mặc định ttyACM0 luôn đúng.
Mở console trước rồi reset một lần nếu cần lấy boot log.
TTN Live data phải có FPort 2/payload test; log send thành công trên board
không tự chứng minh TTN nhận gói. Warning decoder không hiểu payload test
không phải lỗi truyền; không sửa formatter chung nếu dùng cho device khác.

RAK3172 là target cuối: chọn rak3172/stm32wle5xx với build directory riêng.
Mốc RAK scaffold đã build, nhưng application OTAA/NVS hiện tại chưa kiểm
chứng end-to-end trên RAK; không coi kết quả Nucleo là xác nhận RAK.

## 7. Làm việc trong terminal mới

Từ root bản clone, kích hoạt lại môi trường trước khi chạy West:

```bash
source .venv/bin/activate
west build app -d app/build
```

Các đường dẫn SDK/core/module và default board đã lưu trong .west/config
ở bước 4. Không cần IDE để build hoặc flash; debug chưa kiểm chứng.

## Giới hạn kiểm chứng

Nucleo: Settings init, OTAA và một uplink TTN đã đạt. Chưa kiểm chứng
downlink, nonce persistence bằng đối chiếu qua mất nguồn, hoặc cảm biến/
còi. Source đã bật main/workqueue stack 2048 byte để tránh lỗi MPU đã gặp.
Python packages được cài theo requirements upstream, chưa có lockfile
cho toàn bộ host dependencies nên không tuyên bố build bit-for-bit.
Chi tiết phiên bản/SHA, lỗi và quyết định: SETUP.md và WORKLOG.md.
