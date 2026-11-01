# Thiết lập môi trường

## Môi trường hiện hành (sau tái cấu trúc 2026-11-02)

Workspace west nằm ở `firmware/` (không còn ở root repo). Người dựng từ
bản clone mới: làm theo [GETTING_STARTED.md](GETTING_STARTED.md). Trạng
thái môi trường máy gốc hiện tại:

- Hai app: `firmware/rak3172/` (LoRaMac-node) và `firmware/rak11720/`
  (LoRa Basics Modem); build output ở `firmware/build/<app>/`.
- `.venv` nằm trong `firmware/.venv`, đã dựng lại ngày 2026-11-02 sau khi
  dời thư mục (venv không relocatable — script trong `.venv/bin` trỏ
  shebang đường dẫn tuyệt đối cũ): `west==1.5.0` +
  `zephyr/scripts/requirements.txt`.
- `.west/config` chỉ còn `[manifest]`, `[zephyr]` và SDK args của máy —
  không còn board mặc định, `Zephyr_DIR` hay `ZEPHYR_MODULES` chung:

```ini
[manifest]
path = .
file = west.yml

[zephyr]
base = zephyr

[build]
cmake-args = -DZEPHYR_SDK_INSTALL_DIR=/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1 -DZEPHYR_TOOLCHAIN_VARIANT=zephyr
```

- `west zephyr-export` đã chạy một lần trên máy này; thay thế hoàn toàn
  cho `-DZephyr_DIR` mà các mốc lịch sử bên dưới phải dùng.
- Build hiện hành (từ `firmware/`, venv đã activate):

```bash
west build -d build/rak3172  rak3172    # FLASH 67348 / RAM 12224
west build -d build/rak11720 rak11720   # FLASH 48812 / RAM 25224
```

Mọi section bên dưới là **lịch sử các mốc kiểm chứng theo cấu trúc cũ**
(root workspace, thư mục `app/`, west defaults dùng chung) — giữ nguyên
làm tham chiếu, không chạy tuần tự. Các bài học kỹ thuật trong đó (MPU
fault, AS923 Group 2, NVS, pyOCD, HydraBus) vẫn giữ nguyên giá trị.

---

## Lịch sử — các mốc kiểm chứng theo cấu trúc cũ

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

Cấu hình SDK trong terminal hiện tại:

```bash
export ZEPHYR_SDK_INSTALL_DIR=/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1
```

Kiểm tra phiên bản SDK và compiler:

```bash
cat "$ZEPHYR_SDK_INSTALL_DIR/sdk_version"
"$ZEPHYR_SDK_INSTALL_DIR/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc" \
  --version | sed -n '1p'
```

Kết quả đã xác nhận:

```text
1.0.1
arm-zephyr-eabi-gcc (Zephyr SDK 1.0.1) 14.3.0
```

## Python virtual environment

Project sử dụng `.venv` riêng. Không sử dụng virtual environment của project
TDoA hoặc workspace learning.

Các lệnh sau đã được kiểm chứng trong workspace này:

```bash
cd /home/dashtrad/Documents/fire-alarm_lorawan
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "west==1.5.0"
```

Kiểm tra môi trường đang hoạt động:

```bash
command -v python
command -v west
west --version
python -m pip show west | sed -n '/^Version:/p;/^Location:/p'
```

Kết quả đã xác nhận:

```text
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/python
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west
West version: v1.5.0
Version: 1.5.0
Location: /home/dashtrad/Documents/fire-alarm_lorawan/.venv/lib64/python3.14/site-packages
```

Mỗi terminal mới phải kích hoạt lại `.venv` trước khi chạy lệnh west.

## West workspace

Manifest nằm tại `west.yml` và khóa Zephyr ở tag `v4.4.0`.

Topology đã kiểm chứng:

```text
/home/dashtrad/Documents/fire-alarm_lorawan/
├── .west/
│   └── config
└── west.yml
```

Nội dung `.west/config`:

```ini
[manifest]
path = .
file = west.yml
```

Kiểm tra workspace:

```bash
west topdir
west config manifest.path
west config manifest.file
```

Kết quả:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
.
west.yml
```

Không dùng `west init -l .` trực tiếp trong root project cho topology này vì
chế độ local manifest sẽ đặt `.west/` ở thư mục cha. Quy trình root metadata
và cấu hình portable nằm trong GETTING_STARTED.md.

Tải Zephyr và các module theo manifest:

```bash
west update
```

Lệnh đã được kiểm chứng thành công. Kiểm tra các project và revision:

```bash
west list -f '{name}|{path}|{revision}|{sha}'
```

Workspace chỉ chứa Zephyr và ba module được phép: `cmsis_6`, `hal_stm32` và
`loramac-node`.

## Python dependencies của Zephyr

Zephyr v4.4.0 cung cấp lệnh tổng hợp requirements của Zephyr và các module:

```bash
west packages pip --install
```

Lệnh đã được kiểm chứng thành công trong `.venv` của project. Kiểm tra tính
nhất quán của các package:

```bash
python -m pip check
```

Kết quả đã xác nhận:

```text
No broken requirements found.
```

## Board

Zephyr v4.4.0 có board `rak3172`, sử dụng SoC STM32WLE5CC. Canonical board
target là `rak3172/stm32wle5xx`.

Kiểm tra board và target:

```bash
west boards \
  -n '^rak3172$' \
  -f '{name}|{full_name}|{qualifiers}|{dir}'
west boards -n '^rak3172$' --all-targets
```

Kết quả đã xác nhận:

```text
rak3172|RAK3172|stm32wle5xx|/home/dashtrad/Documents/fire-alarm_lorawan/zephyr/boards/rakwireless/rak3172
rak3172/stm32wle5xx
```

## Build application tối thiểu

Từ root project, kích hoạt `.venv` và cấu hình SDK như các mục phía trên.
Lệnh sau đã được kiểm chứng thành công trong thư mục output mới:

```bash
west build \
  -b rak3172/stm32wle5xx \
  app \
  -d build-app-explicit \
  -- \
  -DZephyr_DIR="$PWD/zephyr/share/zephyr-package/cmake" \
  -DZEPHYR_MODULES="$PWD/modules/hal/cmsis_6;$PWD/modules/hal/stm32;$PWD/modules/lib/loramac-node"
```

Phải truyền danh sách module thật: với topology manifest ở root và Zephyr core
ở `zephyr/`, autodiscovery mặc định nhận nhầm root project thành một module và
gây vòng lặp Kconfig. Không sửa source Zephyr để khắc phục.

Các artifact đã được kiểm tra:

```text
build-app-explicit/zephyr/zephyr.elf
build-app-explicit/zephyr/zephyr.bin
build-app-explicit/zephyr/zephyr.hex
```

Build sử dụng Flash 15.844 byte trên 256 KiB và RAM 4.352 byte trên 64 KiB.
Configure có cảnh báo thiếu `dtc` nhưng build hoàn tất. Chưa kiểm chứng lệnh
pristine trên thư mục output đã tồn tại; không tự xóa build directory.

## Flash, UART và CLion

### West defaults cho CLion

Để cấu hình West của CLion giữ lệnh mặc định và thư mục `app/build/`, đã lưu
thành công các defaults riêng cho workspace bằng các lệnh sau, chạy từ root:

```bash
west config --local build.board rak3172/stm32wle5xx
rak_modules="$PWD/modules/hal/cmsis_6"
rak_modules="$rak_modules;$PWD/modules/hal/stm32"
rak_modules="$rak_modules;$PWD/modules/lib/loramac-node"
rak_cmake_args="-DZephyr_DIR=$PWD/zephyr/share/zephyr-package/cmake"
rak_cmake_args="$rak_cmake_args -DZEPHYR_SDK_INSTALL_DIR=/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1"
rak_cmake_args="$rak_cmake_args -DZEPHYR_TOOLCHAIN_VARIANT=zephyr"
rak_cmake_args="$rak_cmake_args '-DZEPHYR_MODULES=$rak_modules'"
west config --local -- build.cmake-args "$rak_cmake_args"
```

Kiểm tra các giá trị đã lưu:

```bash
west config build.board
west config build.cmake-args
```

Các defaults nằm trong `.west/config` được ignore; phải thiết lập lại sau khi
clone project trên máy mới. Đây là cấu hình West, không phải CMake Profile
thông thường. Việc lưu defaults đã được kiểm chứng, nhưng Build lại qua CLion
chưa được kiểm chứng tại mốc này.

Hướng dẫn build pristine, flash qua SWD, UART console và cấu hình CLion sẽ được
bổ sung sau từng lần kiểm chứng thực tế. Không đưa lệnh chưa kiểm chứng vào tài
liệu hướng dẫn chuẩn.
# Device Family Pack cho pyOCD (đã kiểm chứng cài đặt)

Với pyOCD 0.45.1 trong virtual environment, các lệnh sau đã chạy thành công
ngày 2026-09-16:

```bash
pyocd pack find stm32wle5
pyocd pack install STM32WLE5CCUx
pyocd pack show
pyocd list --targets | rg -i 'stm32wle5cc'
```

Pack được tải tại thời điểm kiểm chứng là **Keil.STM32WLxx_DFP 2.1.0**;
target xuất hiện là `stm32wle5ccux`. Lệnh install chọn pack theo index tại
thời điểm chạy, không pin phiên bản; trên máy khác cần đối chiếu version
thực tế. Pack được cài vào cache pyOCD, không thêm vào west.yml. Cài pack
thành công chưa chứng minh kết nối, flash hoặc debug target thành công.
Các phiên chẩn đoán phải tắt `auto_unlock` để tránh tự động xóa target.

## Công cụ cập nhật HydraBus trên Fedora 44

Cài đặt đã kiểm chứng ngày 2026-09-16:

```bash
sudo dnf install dfu-util
dfu-util --version
```

Package thực tế: `dfu-util-0:0.11-13.fc44.x86_64`, version hiển thị `0.11`.
Đây là công cụ host, không phải module Zephyr. Phần này chỉ hướng dẫn cài
công cụ; quy trình firmware được ghi trong tài liệu riêng bên dưới. Phải tháo
target RAK khỏi HydraBus trước khi cập nhật firmware của probe.

Quy trình cập nhật HydraBus v0.12 đã kiểm chứng gồm đọc backup 1 MiB,
ghi DfuSe, so sánh readback từng byte và xác nhận runtime
`v0.12-0-g823df85`. Lệnh `help continuity` xác nhận PB8/PB9; chế độ
continuity khởi động được, nhưng chưa kiểm chứng phép đo board.
Chi tiết lệnh thực tế/checksum và giới hạn:
[HYDRABUS_UPDATE.md](HYDRABUS_UPDATE.md).

## Build target demo NUCLEO-WL55JC1

Đã kiểm chứng ngày 2026-09-17, giữ nguyên manifest và source scaffold:

```bash
cd /home/dashtrad/Documents/fire-alarm_lorawan
source .venv/bin/activate
west build -b nucleo_wl55jc/stm32wl55xx app -d build-nucleo-app
```

Lệnh dựa vào West local build.cmake-args đã thiết lập ở phần CLion/West
defaults, gồm SDK path, Zephyr_DIR và explicit ZEPHYR_MODULES. Trên máy
mới phải tái tạo các defaults theo đường dẫn máy đó. -b chọn Nucleo dù
build.board local vẫn là RAK. Không dùng build directory RAK để đổi board.
Board overlay rak3172 không được áp dụng. FLASH 16768 byte, RAM 4352;
artifact ELF/BIN/HEX có trong build-nucleo-app/zephyr. Chưa kiểm chứng
flash, UART runtime hoặc LoRaWAN Nucleo. Chưa có lệnh flash chuẩn ở mục này.

### Mặc định West/CLion cho WL55 — đã thiết lập ngày 2026-09-17

Sau khi thiết lập SDK/Zephyr/module CMake defaults như phần trước, override
board default bằng lệnh đã kiểm chứng:

```bash
west config --local build.board nucleo_wl55jc/stm32wl55xx
west config --local build.board
```

`.west/config` là file local bị ignore; phải thiết lập lại khi clone máy
mới. `build.cmake-args` vẫn giữ SDK 1.0.1, core project và ba module.

Cache app/build trước đó là RAK, nên được giữ bằng chuyển thư mục sau khi
kiểm tra app/build không là symlink và đích backup chưa tồn tại:

```bash
mv app/build app/build-rak3172-20260917
```

Đây là thao tác bảo toàn cache, không phải hướng dẫn chạy lại tùy tiện;
không lặp lệnh nếu đích backup đã tồn tại hoặc app/build hiện đã là WL55.
Không reuse cache đã di chuyển như một build tái lập (cache có absolute
paths cũ). Source RAK và build root build-app-explicit vẫn giữ nguyên.

Lệnh giống West invocation mặc định của CLion đã build thành công:

```bash
west build --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
```

Cache app/build hiện có BOARD/CACHED_BOARD nucleo_wl55jc/stm32wl55xx.
FLASH 16768 byte, RAM 4352. Cả build mới và backup cache bị ignore. Giao
diện CLion cần reload/build lại; chưa kiểm chứng UI, flash hoặc debug.
Native CMake profile app/cmake-build-debug không tự đọc West defaults,
không được coi là đã cấu hình chỉ nhờ bước này.

### Overlay theo board và kiểm tra tên application chung

Application dùng project CMake `fire_alarm_lorawan`; tên project không
chọn board. Hai overlay theo board hiện comment-only. Đã kiểm build với
tên/log chung trên cả WL55 và RAK. Lệnh RAK đã chạy thành công:

```bash
west build -b rak3172/stm32wle5xx app -d build-rak-scaffold-check
```

Kết quả RAK FLASH 15844/RAM 4352 byte, không đổi mặc định Nucleo.
Nếu thêm overlay vào build đã cache danh sách overlay rỗng, lệnh đã kiểm
chứng để Zephyr tìm lại overlay mà không xóa build directory:

```bash
west build app -d app/build -- -UDTC_OVERLAY_FILE
```

Log xác nhận app/boards/nucleo_wl55jc.overlay được load; WL55 FLASH
16768/RAM 4352 byte. Chỉ dùng thao tác CMake -U khi muốn bỏ giá trị overlay
cache cũ; đây không phải yêu cầu thêm option vào mọi lần build. Không tự
áp dụng overlay RAK sang Nucleo hoặc đoán sensor/buzzer pins.

### Chọn board và cấu hình giao diện CLion hiện tại

Board được chọn bằng `west build -b <target>` hoặc West local
`build.board`, không phải tên `project()` trong CMakeLists.txt.
Giữ build directory riêng cho từng board; không đổi board trong cache
đã cấu hình cho board khác. Khi không truyền -b, build directory đã có
cache giữ board của nó; build.board là default cho cấu hình mới.

Hiện tại workspace mặc định WL55, app/build đã build thành công cho WL55.
RAK vẫn build được bằng lệnh -b và build-rak-scaffold-check ở mục trên.
Overlay được Zephyr chọn theo board; không phải thao tác chọn board.

CLion sử dụng tích hợp **West**, không phải native CMake profile Debug.
Các bước giao diện dưới đây theo
[tài liệu chính thức JetBrains](https://www.jetbrains.com/help/clion/zephyr.html);
chưa xác nhận thao tác trên UI của máy người dùng:

1. File > Open: mở /home/dashtrad/Documents/fire-alarm_lorawan/app,
   thư mục chứa CMakeLists.txt.
2. Settings > Build, Execution, Deployment > Embedded Development > West.
3. West executable:
   /home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west.
4. Board: nucleo_wl55jc/stm32wl55xx. Nếu giao diện tách board và qualifier,
   chọn nucleo_wl55jc và stm32wl55xx tương ứng.
5. Build directory: /home/dashtrad/Documents/fire-alarm_lorawan/app/build.
6. Giữ toolchain host đang hoạt động. Zephyr CMake chọn ARM toolchain
   từ SDK 1.0.1 qua build.cmake-args local; không cần đổi compiler thủ công.
7. Apply/OK, chạy Build của cấu hình West và xem output West.
   Không chọn Run hoặc Debug ở bước kiểm tra build: Run của cấu hình West
   thực hiện flash, không chỉ compile.

Nếu project chỉ có native CMake và chưa có tích hợp West, tài liệu
JetBrains hướng dẫn nhấp phải CMakeLists.txt > Convert to West Project.
Không cần chuyển nếu project đang chạy lệnh west build như log trước đó.
Không thêm -UDTC_OVERLAY_FILE vào cấu hình build thường xuyên: cache
app/build hiện đã chọn đúng overlay Nucleo.

Kết quả cần thấy: Application nằm trong project này, Zephyr 4.4.0 tại
project/zephyr, SDK 1.0.1, board nucleo_wl55jc/stm32wl55xx và build thành
công. Flash/debug cần cấu hình và kiểm chứng riêng sau bước này.

## LoRaWAN build ban đầu — WL55, 2026-09-17

app/prj.conf hiện bật LORA, LORA_MODULE_BACKEND_LORAMAC_NODE, LORAWAN,
LORAWAN_REGION_AS923 và SYSTEM_WORKQUEUE_STACK_SIZE=2048. Stack này là
dependency Kconfig của HAS_SEMTECH_SOFT_SE (secure element software).
Giữ nguyên ba module manifest; không thêm USP. Upstream đánh dấu
LoRaWAN EXPERIMENTAL.

Lệnh đã kiểm chứng từ root, với West local defaults hiện tại:

```bash
.venv/bin/west build app -d app/build
```

Build đạt: FLASH 52 KiB, RAM 10944 byte, Zephyr 4.4.0/SDK 1.0.1.
Trong CLion bấm Build với cùng cấu hình West và app/build như trước.
main.c chưa start/join/send; build không chứng minh kết nối LoRaWAN.
Class A là mặc định khi MAC khởi tạo; sẽ chọn rõ bằng API khi triển khai
khởi động, không thêm option CONFIG_LORAWAN_CLASS_A không tồn tại.

RegionAS923.c của module mặc định AS923-1. Phải xác nhận subregion với
gateway/server trước bước join, không coi cấu hình mạng là hoàn chỉnh.
Đề xuất credential riêng tại app/local/ (đã ignore); chưa triển khai
cơ chế nạp, không tạo credential giả hoặc ghi secret vào source tracked.

Người dùng đã flash scaffold cũ từ CLion thành công bằng lệnh:

```bash
west flash --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build
```

UART xác nhận Zephyr v4.4.0 và scaffold; chưa flash LoRaWAN build mới,
chưa kiểm chứng debug hoặc radio runtime.

### AS923 Group 2 — gateway chỉ dùng kênh mặc định

Người dùng xác nhận gateway Asia 920–923 MHz, AS923 Group 2,
only default channels. Application đã override mặc định AS923-1 bằng
cấu hình trong app/CMakeLists.txt sau find_package/project:

```cmake
zephyr_compile_definitions(
    REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2
)
```

Giữ CONFIG_LORAWAN_REGION_AS923=y; không có Kconfig AS923_2 riêng trong
bản này. Definition phải áp dụng vào thư viện LoRaMac-node, không chỉ
target app. Không sửa source module tải về. Kênh mặc định Group 2 là
921.4 và 921.6 MHz; chưa thêm kênh tùy chỉnh hoặc cấu hình CFList.

Lệnh CLion người dùng đã chạy thành công:

```bash
west build --board=nucleo_wl55jc/stm32wl55xx --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
```

FLASH 53264 byte, RAM 10944 byte. Build.ninja xác nhận definition Group 2
trên compilation RegionAS923.c. Chưa flash build này, chưa join/uplink.
Gateway region đã xác nhận; network server và phiên bản LoRaWAN của
device vẫn cần xác nhận trước hướng dẫn đăng ký OTAA và credential local.

### Settings + NVS: build đã kiểm chứng trên WL55

Network server đã xác nhận TTN; device được người dùng đặt LoRaWAN
1.0.4 / RP002-1.0.4. Module hiện có LORAMAC_FALLBACK_VERSION=0x01000400,
nhưng chưa chứng minh khả năng tương tác bằng join thực tế.
Credential local đã kiểm git check-ignore; không ghi credential vào docs.

Ngày 2026-09-17, người dùng thêm vào app/prj.conf:

```ini
CONFIG_FLASH=y
CONFIG_FLASH_MAP=y
CONFIG_FLASH_PAGE_LAYOUT=y
CONFIG_NVS=y
CONFIG_SETTINGS=y
CONFIG_SETTINGS_NVS=y
CONFIG_LORAWAN_NVM_SETTINGS=y
```

Build CLion dùng lệnh ở mục AS923-2 đạt exit 0: FLASH 55628 byte,
RAM 11008 byte. Generated .config xác nhận tất cả option trên bằng y.
Không thêm module hoặc đổi overlay; board upstream có storage_partition
offset 0x3d800, size 10 KiB. SETTINGS_NVS_SECTOR_COUNT mặc định là 8;
settings_nvs.c giới hạn số sector thực tế theo kích thước partition,
không có nghĩa tự dành 8 sector vượt ra ngoài vùng storage.

Chưa gọi settings_subsys_init/lorawan_start trong main scaffold. Bước
runtime tiếp theo phải kiểm tra init thành công, sau đó kiểm join và
khôi phục nonce qua reset; build này chưa chứng minh persistence.
Không mass erase hoặc xóa storage khi cần giữ trạng thái LoRaWAN.
NVM có thể chứa khóa/session; không commit hoặc chia sẻ dump flash.

### Mốc runtime OTAA/uplink đã kiểm chứng — 2026-09-17

Application hiện dùng credential local ignored, khởi động Settings rồi
LoRaWAN AS923/Class A, join OTAA và gửi một payload test unconfirmed
trên FPort 2. Group 2 được chọn trong CMake như phần trên.
Main stack phải tăng theo sample Class A upstream:

```ini
CONFIG_MAIN_STACK_SIZE=2048
CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048
```

Main stack 1024 trước đó gây MPU fault sau join; tăng lên 2048 thì người
dùng xác nhận log OTAA join successful và Unconfirmed uplink completed.
TTN Live data xác nhận FPort 2, FCnt 1, payload base64 dGVzdA== (test,
hex 74657374), 921600000 Hz, SF10/BW125 kHz, RSSI -24 dBm, SNR 9 dB.
Đây là kiểm chứng uplink end-to-end trên Nucleo, không phải RAK.
Cảnh báo Unknown fPort or Payload length từ payload decoder không làm
mất uplink; formatter đang dùng không giải mã được payload thử này.
Chưa thay formatter của application, chưa kiểm downlink hoặc persistence
DevNonce qua reset/mất nguồn có đối chiếu giá trị nonce.
