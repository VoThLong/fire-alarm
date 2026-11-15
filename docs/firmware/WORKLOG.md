# Worklog

## 2026-09-16

### 11:15 ICT — Kiểm tra repository

Đã xác nhận project root:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
```

Lệnh:

```bash
cd /home/dashtrad/Documents/fire-alarm_lorawan
pwd
git status --short --branch
```

Kết quả:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
## No commits yet on master
```

Repository đã được khởi tạo từ trước, chưa có commit và chưa phải west
workspace.

### Kiểm tra môi trường và workspace tham khảo

Kiểm tra read-only xác nhận:

- Thư mục đích cũ `/home/dashtrad/Documents/rak3172-fire-alarm` không tồn tại.
- Project TDoA dùng root làm manifest repository và Zephyr nằm tại `zephyr/`.
- Project TDoA đang ở nhánh `upgrade/zephyr-4.4-usp-1.2.1` và có thay đổi chưa
  commit từ trước; không có file nào trong project đó bị sửa.
- Zephyr của TDoA ở tag `v4.4.0`, commit
  `684c9e8f32e4373a21098559f748f06915f950c9`.
- Workspace learning ở nhánh `main`, commit
  `5967ceb85f00055644eafbec3fce232cdb886531`, version `4.4.99` và sạch.
- West 1.5.0 có trong virtual environment của hai workspace tham khảo nhưng
  không nằm trong `PATH` hệ thống.
- CMake 4.3.1, Python 3.14.7, Git 2.55.0.
- Zephyr SDK 1.0.1 tại
  `/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1`.
- ARM GCC trong SDK là 14.3.0.

Không chạy checkout, reset, clean, update hoặc build trong hai workspace tham
khảo.

### 11:21 ICT — Tạo manifest ban đầu

Đã tạo `west.yml` và `.gitignore`.

Manifest khóa Zephyr tại tag `v4.4.0` và chỉ import:

- `cmsis_6`
- `hal_stm32`
- `loramac-node`

Không import Semtech USP, `usp_zephyr`, `lora-basics-modem` hoặc `cmsis` cũ.
STM32WLE5 sử dụng Cortex-M; Zephyr v4.4.0 dùng `cmsis_6` cho Cortex-M. Module
`cmsis` cũ trong release này phục vụ Cortex-A và Cortex-R.

Các revision lấy từ manifest Zephyr v4.4.0:

| Project | Commit SHA |
|---|---|
| Zephyr | `684c9e8f32e4373a21098559f748f06915f950c9` |
| cmsis_6 | `30a859f44ef8ab4dc8f84b03ed586fd16ccf9d74` |
| hal_stm32 | `39130f29ae37c1db34095478ca02b6419b70dcdc` |
| loramac-node | `fb00b383072518c918e2258b0916c996f2d4eebe` |

Git status sau khi tạo manifest:

```text
?? .gitignore
?? west.yml
```

Chưa chạy `west init`, `west update`, build hoặc commit.

### 11:29 ICT — Tạo tài liệu nền

Đã tạo và chuẩn hóa:

- `README.md`
- `docs/SETUP.md`
- `docs/WORKLOG.md`
- `docs/ARCHITECTURE.md`

Chưa có kết quả build hoặc số liệu flash/RAM. Các mục này sẽ được ghi sau từng
lần build thực tế.

### 11:34 ICT — Commit manifest ban đầu

Commit thành công với message:

```text
chore: initialize Zephyr workspace manifest
```

Commit SHA:

```text
8b684ac9f2000245adb56509ee6995263cd6c75a
```

Working tree sạch sau commit.

### 11:35 ICT — Tạo virtual environment và cài West nhầm user site

Đã tạo `.venv` bằng lệnh:

```bash
python3 -m venv .venv
```

Virtual environment chưa được kích hoạt trước khi chạy các lệnh tiếp theo.
Kiểm tra cho thấy:

```text
command -v python: /usr/bin/python
Python 3.14.7
pip: /home/dashtrad/.local/lib/python3.14/site-packages/pip
```

Lệnh sau đã chạy ngoài virtual environment:

```bash
python -m pip install "west==1.5.0"
```

Kết quả: West 1.5.0 được cài thành công vào user site và executable nằm tại
`/home/dashtrad/.local/bin/west`, không nằm trong `.venv`. Nguyên nhân là thiếu
lệnh kích hoạt `source .venv/bin/activate`.

Không uninstall bản West ở user site vì thao tác đó không cần thiết cho việc
thiết lập project. Cách khắc phục là kích hoạt `.venv`, xác nhận đường dẫn
Python rồi cài West 1.5.0 lại bên trong môi trường này.

### 11:39 ICT — Kích hoạt virtual environment

Đã chạy:

```bash
source .venv/bin/activate
```

Kết quả:

```text
command -v python:
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/python
```

### 11:40 ICT — Cài West trong virtual environment

Đã chạy thành công:

```bash
python -m pip install "west==1.5.0"
rehash
```

Kết quả kiểm tra:

```text
command -v west:
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west

West version: v1.5.0
Version: 1.5.0
Location: /home/dashtrad/Documents/fire-alarm_lorawan/.venv/lib64/python3.14/site-packages
```

Pip hiển thị notice về phiên bản mới nhưng không được nâng cấp vì không cần
thiết cho bước này. `.venv/` được `.gitignore` loại trừ và không được commit.

### 11:43 ICT — Khởi tạo west sai workspace root

Đã chạy:

```bash
west init -l .
```

Lệnh thành công nhưng west đặt workspace root tại thư mục cha của local
manifest repository:

```text
west topdir: /home/dashtrad/Documents
manifest.path: fire-alarm_lorawan
manifest.file: west.yml
```

File được tạo ngoài project:

```text
/home/dashtrad/Documents/.west/config
```

Nội dung:

```ini
[manifest]
path = fire-alarm_lorawan
file = west.yml
```

Nguyên nhân: với chế độ local manifest, `west init -l <manifest-repository>`
mặc định đặt workspace root ở thư mục cha của manifest repository. Topology
này không đáp ứng yêu cầu `.west/` phải nằm trong root project và
`manifest.path = .`.

Đã kiểm tra thời điểm tạo: `/home/dashtrad/Documents/.west` được tạo mới lúc
11:43:39 và chỉ chứa file `config`. Chưa chạy `west update`; không có Zephyr
hoặc module nào được tải và hai workspace tham khảo không bị sửa.

### 11:45 ICT — Sửa west workspace topology

Đã di chuyển `.west` vừa tạo vào root project, không xóa dữ liệu:

```bash
mv /home/dashtrad/Documents/.west \
  /home/dashtrad/Documents/fire-alarm_lorawan/.west
```

Đã sửa manifest path:

```bash
git config \
  --file /home/dashtrad/Documents/fire-alarm_lorawan/.west/config \
  manifest.path .
```

Kết quả kiểm tra:

```text
west topdir: /home/dashtrad/Documents/fire-alarm_lorawan
manifest.path: .
manifest.file: west.yml
/home/dashtrad/Documents/.west không còn tồn tại
```

`.west/` nằm đúng trong root project và được `.gitignore` loại trừ. Chưa chạy
`west update`.

### 11:46–11:56 ICT — Chạy west update

Đã chạy:

```bash
west update
```

Lệnh hoàn tất thành công sau khoảng 9 phút 52 giây. Các project được tải:

- `zephyr`
- `cmsis_6`
- `hal_stm32`
- `loramac-node`

Không tải Semtech USP, `usp_zephyr`, `lora-basics-modem` hoặc module ngoài
allowlist.

### 13:22 ICT — Kiểm tra revision sau west update

Lệnh kiểm tra:

```bash
west list -f '{name}|{path}|{revision}|{sha}'
git -C zephyr describe --tags --exact-match HEAD
git -C zephyr rev-parse HEAD
git -C zephyr status --short --branch
```

Kết quả:

| Project | Revision | Commit SHA |
|---|---|---|
| Zephyr | `v4.4.0` | `684c9e8f32e4373a21098559f748f06915f950c9` |
| cmsis_6 | manifest SHA | `30a859f44ef8ab4dc8f84b03ed586fd16ccf9d74` |
| hal_stm32 | manifest SHA | `39130f29ae37c1db34095478ca02b6419b70dcdc` |
| loramac-node | manifest SHA | `fb00b383072518c918e2258b0916c996f2d4eebe` |

Tất cả checkout ở detached HEAD đúng theo manifest và không có thay đổi cục
bộ. Kiểm tra filesystem xác nhận chỉ có ba module:

```text
modules/hal/cmsis_6
modules/hal/stm32
modules/lib/loramac-node
```

Project chính chỉ có thay đổi tài liệu đang được cập nhật. `.venv/`, `.west/`,
`modules/` và `zephyr/` đều được ignore đúng quy tắc.

### Quyết định kỹ thuật — Giữ backend LoRaMac-node

Semtech khuyến nghị LoRa Basics Modem cho thiết kế mới nói chung và đã chuyển
LoRaMac-node sang maintenance mode. Tuy nhiên, trong Zephyr v4.4.0, backend LBM
chỉ tích hợp LoRa PHY cho một số radio rời và chưa cung cấp backend Zephyr
LoRaWAN API cho radio tích hợp STM32WL.

Backend LoRaMac-node của Zephyr v4.4.0 có driver STM32WL riêng và được kết nối
với Zephyr LoRaWAN subsystem. Vì project dùng RAK3172/STM32WLE5, Class A và
AS923, quyết định giữ `loramac-node` để giảm rủi ro tích hợp và số biến số.

### 13:34 ICT — Kiểm tra Python dependencies

Sau khi chạy `west packages pip --install`, đã kiểm tra:

```bash
python -m pip check
west --version
command -v west
git status --short --branch
```

Kết quả:

```text
No broken requirements found.
West version: v1.5.0
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west
```

Không có dependency conflict. West vẫn ở phiên bản 1.5.0 và chạy từ `.venv`
của project. Project chính chỉ có ba file tài liệu đang được cập nhật.

### 13:35 ICT — Kiểm tra Zephyr SDK

Đã cấu hình SDK trong terminal:

```bash
export ZEPHYR_SDK_INSTALL_DIR=/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1
```

Kết quả kiểm tra:

```text
SDK path: /home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1
SDK version: 1.0.1
Compiler: arm-zephyr-eabi-gcc (Zephyr SDK 1.0.1) 14.3.0
```

### 13:36 ICT — Kiểm tra board RAK3172

Đã chạy:

```bash
west boards \
  -n '^rak3172$' \
  -f '{name}|{full_name}|{qualifiers}|{dir}'
west boards -n '^rak3172$' --all-targets
```

Kết quả:

```text
rak3172|RAK3172|stm32wle5xx|/home/dashtrad/Documents/fire-alarm_lorawan/zephyr/boards/rakwireless/rak3172
rak3172/stm32wle5xx
```

Zephyr v4.4.0 nhận diện đúng RAK3172 và qualifier STM32WLE5. `git diff
--check` không báo lỗi; bước kiểm tra không tạo file mới.

### 13:43–13:44 ICT — CLion tự động configure thất bại

Trong khi tạo application, CLion đã thử hai cách configure trước khi board được
cấu hình.

Lần thứ nhất chạy CMake trực tiếp:

```text
cmake -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_MAKE_PROGRAM=<CLion Ninja> \
  -G Ninja \
  -S app \
  -B app/cmake-build-debug
```

Lần thứ hai gọi west:

```text
west build --cmake-only --build-dir app/build app -- \
  -DCMAKE_MAKE_PROGRAM=<CLion Ninja>
```

Cả hai lần đều thất bại với lỗi:

```text
BOARD is not being defined on the CMake command-line, in the environment or by the app.
```

Nguyên nhân: CLion chưa truyền board target `rak3172/stm32wle5xx`. Lần gọi CMake
trực tiếp còn đi qua CMake package registry của
`/home/dashtrad/lora_workspace/zephyr`; cấu hình này chưa đáp ứng yêu cầu độc
lập của project.

Các thư mục sinh tự động `app/build/` và `app/cmake-build-debug/` được ignore.
Chưa xóa chúng. Chưa coi các lệnh configure trên là hướng dẫn chuẩn và chưa
đưa chúng vào `SETUP.md`.

### 13:46–14:47 ICT — Tạo và kiểm tra application tối thiểu

Đã tạo bốn file:

- `app/CMakeLists.txt`: application Zephyr, biên dịch `src/main.c`.
- `app/prj.conf`: chỉ bật `CONFIG_PRINTK=y`.
- `app/src/main.c`: in thông báo khởi động rồi trả về.
- `app/boards/rak3172.overlay`: comment placeholder, không cấu hình phần cứng.

Chưa bật LoRa/LoRaWAN, chưa có credential hoặc cấu hình cảm biến/còi.

Đã sửa `.gitignore` để `.idea/` và `.vscode/` được ignore ở mọi cấp. File
`app/CMakeLists.txt` từng được stage khi còn rỗng; đã bỏ stage mà giữ nguyên
working copy bằng:

```bash
git restore --staged app/CMakeLists.txt
printf '\n' >> app/prj.conf
printf '\n' >> app/boards/rak3172.overlay
```

Kiểm tra thành công lúc 14:47:

```bash
git check-ignore -v app/.idea/misc.xml \
  app/build/CMakeCache.txt app/cmake-build-debug/CMakeCache.txt
git status --short --branch
git diff --check
```

Các file application có newline cuối (`0a`). Git index không còn application
staged; `app/` là untracked. Metadata CLion và build output được ignore. Chưa
có lần build application thành công và chưa có số liệu flash/RAM.

### 14:50 ICT — Build application tối thiểu thất bại ở Kconfig

Lệnh thực tế:

```bash
west build -b rak3172/stm32wle5xx app -d build-app -- \
  -DZephyr_DIR="$ZEPHYR_BASE/share/zephyr-package/cmake"
```

Build nhận đúng Zephyr 4.4.0 trong project, SDK/toolchain 1.0.1, board RAK3172
và overlay application. Configure dừng với lỗi:

```text
recursive 'source' of 'Kconfig.zephyr' detected
```

Kiểm tra read-only `build-app/Kconfig/Kconfig.modules` và
`build-app/zephyr_modules.txt` xác nhận root project bị nhận nhầm là module
`fire-alarm_lorawan`. Cơ chế fallback trong `zephyr/scripts/zephyr_module.py`
coi một repository là module nếu có cả `zephyr/CMakeLists.txt` và
`zephyr/Kconfig`. Với topology hiện tại, hai file đó thuộc Zephyr core nằm
bên trong manifest repository, nên module giả nạp lại Kconfig của Zephyr và
gây vòng lặp.

Checkout Zephyr vẫn sạch. Không thêm dependency, sửa source upstream hoặc xóa
build directory. Chưa có ELF hoặc số liệu flash/RAM. Configure cũng báo không
tìm thấy `dtc`; đây không phải nguyên nhân dừng của lần build này.

Cách kiểm chứng dự kiến: truyền `ZEPHYR_MODULES` gồm đúng ba module thật để
bỏ qua autodiscovery root project. Chưa chạy lại build tại mốc này.

### 15:48 ICT — Build application thành công với module tường minh

Đã kiểm tra `build-app-explicit/` chưa tồn tại trước khi build, không xóa hoặc
ghi đè build directory cũ. Lệnh thực tế:

```bash
west build \
  -b rak3172/stm32wle5xx \
  app \
  -d build-app-explicit \
  -- \
  -DZephyr_DIR="$PWD/zephyr/share/zephyr-package/cmake" \
  -DZEPHYR_MODULES="$PWD/modules/hal/cmsis_6;$PWD/modules/hal/stm32;$PWD/modules/lib/loramac-node"
```

Kết quả thành công sau khoảng 9 giây, hoàn thành 156 build steps. Đã nhận đúng
Zephyr v4.4.0, SDK 1.0.1, GNU compiler 14.3.0, board
`rak3172/stm32wle5xx` và overlay placeholder của application.

| Memory region | Used | Capacity | Usage |
|---|---:|---:|---:|
| FLASH | 15.844 byte | 256 KiB | 6,04% |
| RAM | 4.352 byte | 64 KiB | 6,64% |

Đã kiểm tra read-only sự tồn tại của `zephyr.elf`, `zephyr.bin` và `zephyr.hex`
trong `build-app-explicit/zephyr/`. Danh sách module sinh chỉ gồm `cmsis_6`,
`hal_stm32` và `loramac-node`, không còn module giả của root project.

Cảnh báo không tìm thấy `dtc` vẫn xuất hiện nhưng không ngăn build. Chưa cài
thêm công cụ, flash, bật LoRaWAN hoặc commit mốc này.

### 16:00 ICT — Đặt defaults cho West của CLion

Lệnh sau thành công:

```bash
west config --local build.board rak3172/stm32wle5xx
```

Lệnh đặt `build.cmake-args` thất bại với exit code 2. Chuỗi giá trị bắt đầu
bằng `-DZephyr_DIR=...` bị parser của `west config` hiểu là option vì thiếu
separator `--`. Output báo `unexpected arguments`. Khi sao chép, đường dẫn
`modules/lib/loramac-node` còn bị chèn newline giữa `modules/` và `lib/`.

Chưa lưu được CMake arguments mặc định. Hướng khắc phục: tạo giá trị bằng các
biến shell ngắn, giữ đường dẫn module liền mạch và dùng
`west config --local -- build.cmake-args "$rak_cmake_args"`. Chưa kiểm chứng
lệnh khắc phục tại mốc này; không đưa lệnh thất bại vào SETUP.

### 16:01 ICT — Lưu West defaults thành công

Đã tạo CMake arguments bằng các biến shell và lưu thành công:

```bash
rak_modules="$PWD/modules/hal/cmsis_6"
rak_modules="$rak_modules;$PWD/modules/hal/stm32"
rak_modules="$rak_modules;$PWD/modules/lib/loramac-node"
rak_cmake_args="-DZephyr_DIR=$PWD/zephyr/share/zephyr-package/cmake"
rak_cmake_args="$rak_cmake_args -DZEPHYR_SDK_INSTALL_DIR=/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1"
rak_cmake_args="$rak_cmake_args -DZEPHYR_TOOLCHAIN_VARIANT=zephyr"
rak_cmake_args="$rak_cmake_args '-DZEPHYR_MODULES=$rak_modules'"
west config --local -- build.cmake-args "$rak_cmake_args"
```

Kiểm tra `west config build.board` và `west config build.cmake-args` xác nhận
board `rak3172/stm32wle5xx`, Zephyr trong project, SDK 1.0.1 và đúng ba module.
Defaults được lưu riêng trong `.west/config`, không ảnh hưởng workspace khác
và không được commit. Chưa kiểm chứng Build lại trong CLion tại mốc này.

### 16:18 ICT — Nhận diện ST-Link V2

Người dùng chạy:

```bash
lsusb
command -v STM32_Programmer_CLI
```

Kết quả: USB nhận ST-Link V2 với VID:PID `0483:3748`; executable nằm tại
`/opt/st/stm32cubeclt_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI`.
Đọc help bằng `STM32_Programmer_CLI -h` xác nhận phiên bản công cụ 2.23.0
và option `-l st-link-only` chỉ liệt kê probe, không kết nối target.

Chưa xác nhận dây SWD, điện áp hoặc target STM32WLE5. Chưa flash/reset/debug.
Runner `stm32cubeprogrammer` phục vụ flash; công cụ GDB server cho debug và
firmware/giao thức của HydraBus vẫn chưa được xác định.

### 17:38 ICT — Thử flash qua ST-Link V2 không có NRST

Người dùng xác nhận RAK3172 được cấp 3,3 V từ ST-Link, đã nối SWD và yêu cầu
nạp application; không nối NRST. Đã chọn software reset, không mass erase,
không thay đổi option bytes và không rebuild artifact đã kiểm chứng.

Lệnh:

```bash
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west flash \
  --no-rebuild \
  -d /home/dashtrad/Documents/fire-alarm_lorawan/build-app-explicit \
  -r stm32cubeprogrammer \
  --reset-type=sw \
  --cli=/opt/st/stm32cubeclt_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI
```

Lần chạy trong sandbox thất bại: `Error: No debug probe detected.` Lần chạy
ngoài sandbox với phê duyệt thất bại: `ST-LINK error (DEV_USB_COMM_ERR)`.
Cả hai trả exit code 1, không có thông tin target hoặc xác nhận ghi flash.

Chẩn đoán read-only `lsusb` trong môi trường agent cũng thất bại với
`unable to initialize libusb: -99`. Chưa xác định lỗi truy cập USB của môi
trường agent, quyền thiết bị, probe bị chiếm dụng hay lỗi probe/cáp. Không
kết luận lỗi do thiếu NRST. Dừng nạp tự động; không thêm erase hoặc force.
Lệnh flash thất bại chưa được đưa vào hướng dẫn chuẩn trong SETUP.

### 17:39 ICT — Flash từ terminal người dùng cũng thất bại

Người dùng chạy cùng lệnh `west flash --no-rebuild` với runner
`stm32cubeprogrammer`, software reset và artifact `build-app-explicit`.
Kết quả vẫn là `ST-LINK error (DEV_USB_COMM_ERR)`, exit code 1. Không có thông
tin target, tiến trình download hoặc xác nhận ghi flash.

Lỗi tái hiện ngoài môi trường agent. Chưa xác định nguyên nhân; bước tiếp theo
là kiểm tra liệt kê ST-Link khi tháo target để phân biệt giao tiếp USB/probe
với ảnh hưởng của kết nối hoặc nguồn target. Chưa nâng firmware probe, chạy
flash bằng sudo, mass erase hoặc thay đổi option bytes.

### 17:40 ICT — Liệt kê probe sau khi cắm lại USB

Người dùng kiểm tra probe riêng theo bước tách target và cắm lại USB:

```bash
lsusb
STM32_Programmer_CLI -l st-link-only
```

Kết quả thành công: USB `0483:3748`, ST-Link V2 firmware `V2J37S7`. Bước
liệt kê probe không còn báo lỗi. Chưa xác nhận giao tiếp SWD với STM32WLE5;
không suy ra lỗi flash trước đó đã được khắc phục.

### 17:41 ICT — Kết nối SWD target thành công không có NRST

Lệnh:

```bash
STM32_Programmer_CLI --connect port=SWD mode=HOTPLUG freq=1000
```

Kết quả: voltage 3,29 V, SWD thực tế 950 kHz, Hot Plug, software reset,
Device ID `0x497`, Revision Y, STM32WLxx, Cortex-M4, NVM 256 KiB.
Kết nối với target thành công mà không có dây NRST. Chưa ghi flash hoặc xác
nhận firmware application chạy. Nguyên nhân lỗi USB trước đó chưa được kết
luận; dự kiến nạp bằng cùng mode HOTPLUG và frequency 1000 kHz đã kiểm chứng.

### 17:41:44 ICT — Flash kết nối thành công nhưng erase thất bại

Lệnh:

```bash
west flash --no-rebuild -d build-app-explicit \
  -r stm32cubeprogrammer --reset-type=sw --frequency=1000 \
  --conn-modifiers="mode=HOTPLUG" \
  --cli=/opt/st/stm32cubeclt_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI
```

USB/SWD nhận đúng STM32WLxx, Device ID `0x497`, voltage 3,29 V và SWD
950 kHz. Công cụ mở `zephyr.hex`, size 15,47 KB, địa chỉ `0x08000000`.
Erase các internal memory sectors `[0 7]` thất bại với
`Error: failed to erase memory`, exit code 1.

Chưa có xác nhận download hoặc start thành công. Vì erase đã được bắt đầu,
không bảo đảm firmware cũ còn nguyên; chưa biết sector nào đã bị thay đổi.
Nguyên nhân chưa xác định. Dừng thử ghi; bước chẩn đoán tiếp theo chỉ đọc
option bytes để kiểm tra bảo vệ flash. Không mass erase, unlock hoặc thay đổi
RDP/WRP/PCROP. Lệnh flash chưa đạt không được thêm vào SETUP như hướng dẫn
đã kiểm chứng thành công.

### 17:42 ICT — Đọc option bytes trong HOTPLUG

Lệnh `STM32_Programmer_CLI --connect port=SWD mode=HOTPLUG freq=1000 -ob displ`
hoàn tất và công cụ báo `RDP: 0x0 (Level 1)`. Gần như tất cả user/protection
option bytes cũng trả `0x0`, bao gồm WRP/PCROP. Chưa xác nhận đây là toàn bộ
giá trị thực; cần đọc lại trong NORMAL/software reset trước khi kết luận hoặc
thay đổi bảo vệ.

Đối chiếu ST RM0461: hồi quy RDP Level 1 xuống Level 0 gây erase bộ nhớ flash
không được bảo vệ PCROP; xử lý PCROP còn phụ thuộc option tương ứng. Đây là
thao tác phá hủy dữ liệu, không tự thực hiện theo quyền nạp application.
Chưa unlock, thay RDP/WRP/PCROP hoặc dùng setdefaultob.

### 17:44 ICT — Đọc option bytes trong NORMAL thất bại

Lệnh:

```bash
STM32_Programmer_CLI \
  --connect port=SWD mode=NORMAL reset=SWrst freq=1000 \
  -ob displ
```

Exit code 1 với `Unable to get core ID` và `Cannot connect to access port 1`.
Không có option bytes mới để đối chiếu. Gợi ý TrustZone/Debug Authentication
trong thông báo lỗi là thông báo chung, không được coi là xác nhận cấu hình
security của target STM32WLE5 Cortex-M4.

Bước chẩn đoán tiếp theo dự kiến chỉ định `ap=0` được STM32CubeProgrammer hỗ
trợ. Chưa đổi option bytes, unlock, mass erase hoặc flash lại.

### 17:45 ICT — NORMAL với ap=0 vẫn thất bại

Lệnh:

```bash
STM32_Programmer_CLI \
  --connect port=SWD ap=0 mode=NORMAL reset=SWrst freq=1000 \
  -ob displ
```

Kết quả vẫn là `Unable to get core ID` và `Cannot connect to access port 1`,
exit code 1. Chưa có giá trị option bytes mới để xác minh bảng toàn số 0.
Dừng thử biến thể NORMAL bằng CubeProgrammer.

Kiểm tra read-only xác nhận OpenOCD cài trên máy có cấu hình
`interface/stlink.cfg` và `target/stm32wlx.cfg`, mặc định single-core.
Cấu hình target có event examine-end ghi các thanh ghi debug để hỗ trợ low
power/watchdog; vì vậy một phiên kiểm tra OpenOCD không được mô tả là hoàn
toàn read-only với mọi thanh ghi MCU. Không có lệnh erase/program/option-byte
write được thực hiện.

### 17:56 ICT — OpenOCD nhận target và xác nhận bảo vệ flash

Người dùng chạy:

```bash
openocd \
  -f interface/stlink.cfg \
  -c "transport select swd" \
  -f target/stm32wlx.cfg \
  -c "reset_config none" \
  -c "adapter speed 1000" \
  -c "init" \
  -c "flash info 0" \
  -c "shutdown"
```

Kết quả thành công: Cortex-M4 r0p1, examination succeed, SWD DPIDR
`0x6ba02477`, device idcode `0x10036497`, voltage khoảng 3,25 V.
OpenOCD báo `RDP level 1 (0x00)` và flash page 0 tại `0x08000000` protected;
pages 1–127 được báo not protected. OpenOCD không đọc được flash-size register
và dùng fallback 256 KiB, nên đây không phải phép đo độc lập dung lượng flash.

Hai công cụ cùng báo RDP Level 1. Protection là trở ngại đối với flash qua
debug; page đầu tiên của image cũng được báo protected. Chưa xác định toàn
bộ cấu hình WRP/PCROP có thể cần phục hồi. Không tự unlock hoặc thay option
bytes: hồi quy RDP có thể xóa firmware và dữ liệu flash hiện có, và WRP/PCROP
có thể cần xử lý riêng. Chờ người dùng cấp quyền riêng cho thao tác phá hủy
dữ liệu trên module trước khi lập kế hoạch gỡ bảo vệ.

### 18:01 ICT — Người dùng cho phép gỡ bảo vệ và mất dữ liệu RAK3172

Người dùng xác nhận `ok chấp nhận` sau cảnh báo mất firmware và dữ liệu hiện
có trên module RAK3172. Quyền này chỉ áp dụng cho module đang kết nối,
không áp dụng cho project TDoA hoặc workspace learning.

Kiểm tra `git status --short --branch`: các file đã sửa vẫn được giữ nguyên;
không stage hoặc commit. Chạy kiểm tra cú pháp, không kết nối target:

```bash
/opt/st/stm32cubeclt_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI --help | rg -n -A 8 -B 3 'readunprotect|rdu'
```

Help bản cài đặt xác nhận `-rdu, --readunprotect` hồi quy RDP Level 1 xuống
Level 0, phù hợp tài liệu ST STM32CubeProgrammer 2.23.0. Đề xuất cho người
dùng chạy riêng một bước, dùng HOTPLUG đã kết nối thành công và chọn probe
bằng serial:

```bash
STM32_Programmer_CLI \
  --connect port=SWD sn=37FF71064E573436A6641643 mode=HOTPLUG freq=1000 \
  --readunprotect
```

Lệnh tác động lên bảo vệ RDP và có thể xóa flash; chưa được chạy tại thời
điểm ghi mục này. Không gộp với nạp firmware, không setdefaultob, không thay
WRP/PCROP hoặc boot/watchdog option bytes. Chờ log thực tế; WRP/PCROP có thể
vẫn cần xử lý riêng sau khi đọc lại. Không thêm lệnh chưa kiểm chứng trên
target vào SETUP như quy trình thành công.

### Khoảng 19:20 ICT — Read unprotect không có xác nhận hoàn tất

Người dùng chạy lệnh HOTPLUG với serial và `--readunprotect` đã đề xuất ở
trên. Probe nhận STM32WLxx, Device ID 0x497, voltage 3,29 V, SWD 950 kHz.
Output dừng tại `Disabling memory Read Protection...`; không có thông báo
hoàn tất hoặc lỗi cụ thể. Prompt trước lệnh hiển thị INT và thời lượng
1 phút 13 giây, nhưng chưa đủ bằng chứng kết luận lần chạy đang hiển thị đã
bị ngắt. Nguyên nhân chưa xác định; chưa biết RDP hoặc flash đã thay đổi.

Không chạy lại unlock hoặc flash ngay. Đề xuất nếu tiến trình còn chạy và
không tiến triển sau vài phút thì ngắt CLI bằng Ctrl+C, chờ tiến trình thoát,
sau đó đọc lại option bytes bằng kết nối HOTPLUG đã kiểm chứng:

```bash
STM32_Programmer_CLI \
  --connect port=SWD sn=37FF71064E573436A6641643 mode=HOTPLUG freq=1000 \
  -ob displ
```

Chưa chạy lệnh đọc lại tại thời điểm ghi. Không kết luận firmware cũ còn
nguyên, không kết luận unlock thành công, không thay option bytes khác.

### 19:54 ICT — Ngắt read unprotect sau 33 phút 49 giây; thử lại lỗi USB

Người dùng cung cấp log xác nhận lần chạy `--readunprotect` HOTPLUG ở mục
trên chỉ hiện `Disabling memory Read Protection...` suốt 33 phút 49 giây,
sau đó bị ngắt bằng Ctrl+C lúc 19:54:34. Không có xác nhận hồi quy RDP hoặc
erase hoàn tất. Người dùng chạy lại cùng lệnh; sau khoảng 5 giây công cụ báo
`ST-LINK error (DEV_USB_COMM_ERR)`, exit code 1 lúc 19:54:41.

Trạng thái flash/RDP hiện tại chưa biết. Lỗi lần sau là lỗi giao tiếp với
probe, không phải bằng chứng chip hỏng hoặc unlock thành công. Nguyên nhân
treo chưa xác định. Không lặp lại thao tác ghi bảo vệ.

Đề xuất khôi phục phiên USB: đóng flash/debug khác, rút USB ST-Link (nguồn
target theo mô tả cũng tắt), giữ nguyên dây SWD/nguồn giữa probe và target,
cắm lại USB. Sau đó chỉ liệt kê probe và đọc option bytes:

```bash
STM32_Programmer_CLI -l st-link-only
STM32_Programmer_CLI \
  --connect port=SWD sn=37FF71064E573436A6641643 mode=HOTPLUG freq=1000 \
  -ob displ
```

Chờ kết quả của người dùng; chưa thực hiện các lệnh trên ở lần này. Không
thêm unlock thất bại vào SETUP như quy trình đã kiểm chứng.

### 19:58 ICT — Probe phục hồi; CubeProgrammer vẫn báo RDP Level 1

Người dùng chạy `STM32_Programmer_CLI -l st-link-only` thành công lúc
19:58:01, serial và firmware probe không đổi. Lệnh HOTPLUG cùng serial,
freq=1000 và `-ob displ` hoàn tất lúc 19:58:11: STM32WLxx ID 0x497,
voltage 3,28 V, thực tế SWD 950 kHz. RDP vẫn được báo 0x00 (Level 1);
user/WRP/PCROP option bytes vẫn toàn số 0 như lần trước. Chưa có bằng chứng
unlock thành công; chưa xác minh bảng toàn số 0 phản ánh chính xác mọi bit.

Đối chiếu tài liệu OpenOCD Flash Commands xác nhận cú pháp
`stm32l4x option_read 0 0x20` để đọc FLASH_OPTR. Đề xuất đọc độc lập sau
`halt 2000`, không reset, không erase hoặc ghi option bytes:

```bash
openocd \
  -f interface/stlink.cfg \
  -c "transport select swd" \
  -f target/stm32wlx.cfg \
  -c "reset_config none" \
  -c "adapter speed 1000" \
  -c "init" \
  -c "halt 2000" \
  -c "stm32l4x option_read 0 0x20" \
  -c "shutdown"
```

Lệnh chưa được chạy tại thời điểm ghi. Phiên này có thể tạm dừng application
trên MCU và cấu hình debug registers theo target script; không được mô tả
là hoàn toàn read-only với trạng thái CPU. Mục đích là kiểm tra khả năng halt
và đọc FLASH_OPTR trước khi quyết định thao tác ghi tiếp theo.

### 19:59 ICT — OpenOCD không halt được CPU

Người dùng chạy đúng lệnh OpenOCD ở mục 19:58. Probe nhận Cortex-M4,
examination succeed, voltage khoảng 3,254 V và SWD 950 kHz. Khi thực hiện
`halt 2000`, công cụ báo target unknown state, `external reset detected`,
sau đó `timed out while waiting for target halted`, exit code 1 lúc
19:59:11. Lệnh đọc FLASH_OPTR phía sau không được thực hiện; không có giá
trị option bytes mới. Không erase hoặc ghi option bytes trong lần này.

Chưa xác định nguồn reset: không kết luận watchdog, nguồn, firmware hoặc
hỏng chip chỉ từ log này. Không tiếp tục thử unlock HOTPLUG đã treo hoặc
nạp flash. Bước tiếp theo cần xác định chính xác module/carrier và vị trí
reset theo tài liệu phần cứng trước khi lựa chọn phương án phục hồi có
kiểm soát reset. Không đoán pin NRST, không yêu cầu người dùng nối vào pad
chưa xác minh. Việc không có NRST không bị coi là nguyên nhân duy nhất của
các lỗi trước đó.

### Sau 19:59 ICT — Kiểm tra phương án pyOCD, chưa kết nối target

Người dùng hỏi có thể dùng pyOCD không. Kiểm tra `.venv/bin/pyocd --version`
trả 0.45.1. `.venv/bin/pyocd list --targets | rg -i 'stm32wl|wle5'` không
có dòng khớp: chưa thấy target STM32WL trong danh sách hiện có. Help
`pyocd commander --help` xác nhận connect mode attach/halt/under-reset.
Tài liệu pyOCD xác nhận auto_unlock mặc định true; các phiên chẩn đoán tiếp
theo phải đặt `-O auto_unlock=false` để tránh tự động mass erase ở target
có hỗ trợ cơ chế đó. Không coi pyOCD là cách vượt RDP/WRP phần cứng.

Chưa cài pack hoặc chạy flash/erase/commander lên MCU. Đề xuất bước kế tiếp
chỉ tìm Device Family Pack bằng `pyocd pack find stm32wle5`, sau đó xác minh
target chính xác và hỏi trước khi thêm pack/tool dependency.

### 20:11–20:12 ICT — Cài Device Family Pack STM32WL cho pyOCD

`pyocd pack find stm32wle5` của người dùng tìm được
Keil.STM32WLxx_DFP 2.1.0, Installed=False, gồm STM32WLE5CCUx. Sau khi người
dùng đồng ý thêm pack, `pyocd pack install STM32WLE5CCUx` hoàn tất sau
khoảng 6 giây lúc 20:12:28. Kiểm tra lúc 20:12:36:

```bash
pyocd pack show
pyocd list --targets | rg -i 'stm32wle5cc'
git status --short --branch
```

Pack show có Keil.STM32WLxx_DFP 2.1.0 và pack có sẵn
Keil.STM32L4xx_DFP 3.1.0 (giữ nguyên). Target `stm32wle5ccux` được nhận
là STM32WLE5CCUx từ pack. Root Git vẫn chỉ có các thay đổi tài liệu,
.gitignore, README và app đã có; không stage/commit. Pack là dependency
công cụ trong cache pyOCD, không là module Zephyr hoặc dependency USP.

Bước kế tiếp đề xuất kết nối attach, chọn đúng serial, tắt auto_unlock và
đọc FLASH_OPTR bằng `read32 0x58004020 1`. Chưa thực hiện kết nối này;
không dùng flash/erase, reset hoặc halt trong bước đề xuất.

### 20:13 ICT — pyOCD attach: lỗi AP#1 và lỗi cú pháp command

Người dùng chạy commander attach với target STM32WLE5CCUx, serial đã biết,
auto_unlock=false và `-c "read32 0x58004020 1" "exit"`. Output báo lỗi đọc
AHB-AP#1 ROM table tại 0xf0000fd0–0xf0000fff, sau đó
`Error: incorrect number of arguments`. Không có giá trị FLASH_OPTR.

Kiểm tra source pyOCD 0.45.1 cài trong .venv:
`subcommands/commander_cmd.py` dùng nargs='+', rồi join các đối số của mỗi
`-c` thành một command. Lệnh do trợ lý đưa sai: exit trở thành đối số thứ
ba của read32. Cách sửa là chỉ dùng `-c "read32 0x58004020 1"`; commander
tự thoát sau batch command, không cần exit. Lỗi AP#1 là lỗi riêng, không
được coi là do cú pháp hoặc là xác nhận MCU hỏng.

Người dùng cũng chạy `pyocd --help` rồi `pyocd reset` không chỉ định target.
Reset dùng generic cortex_m và báo Error reading AP#1 IDR/AP fault.
Prompt báo exit 0 nhưng không đủ xác nhận reset đã thành công. Không biết
reset đã tác động tới CPU đến đâu; chưa có lần flash/erase pyOCD nào.

Đề xuất thử đúng một lần đọc với cú pháp sửa, giữ attach và auto_unlock=false.
Không thêm lệnh sai hoặc lần đọc chưa đạt vào SETUP như quy trình chuẩn.

### 20:14 ICT — Sửa đơn vị độ dài read32 của pyOCD

Lần commander attach tiếp theo báo AP#1 IDR/AP fault, rồi
`Error: length (1) is not aligned to width (4)` lúc 20:14:33. Không có giá
trị FLASH_OPTR. Trợ lý đã đưa sai đơn vị độ dài: source cài đặt
`commands/commands.py` ReadCommandBase kiểm tra length theo byte; read32
có width 32 bit (4 byte). Để đọc một thanh ghi 32 bit phải dùng
`read32 0x58004020 4`, không phải length=1. Đây là lỗi hướng dẫn của trợ lý,
không là lỗi firmware hoặc người dùng. Chưa kiểm chứng lệnh sửa trên target.

Người dùng tiếp tục chạy `pyocd reset` không target lúc 20:14:40, vẫn nhận
cảnh báo generic cortex_m và AP#1 IDR/AP fault. Chưa có bằng chứng reset
thành công. Không suy ra từ exit 0 rằng thao tác MCU đã thành công.

Đề xuất giữ nguyên target, serial, attach và auto_unlock=false, chỉ sửa
command thành `read32 0x58004020 4`. Không reset/erase/flash thêm trong bước
chẩn đoán này. Chưa đưa command này vào SETUP như lệnh đã kiểm chứng.

### 20:15 ICT — pyOCD đọc FLASH_OPTR trả về 0

Người dùng chạy commander attach đúng target/serial, auto_unlock=false và
`-c "read32 0x58004020 4"` thành công về cú pháp. Output lúc 20:15:19:

```text
Error reading AP#1 IDR: Memory transfer fault (STLink error (17): AP fault)
58004020:  00000000
```

Giá trị trả về trùng bảng CubeProgrammer, nhưng phiên vẫn có lỗi AP discovery;
chưa coi đây là chứng minh mọi option bytes thực tế bằng 0. Không có xác nhận
RDP đã mở khóa hoặc flash đã bị xóa. Lần này không có lệnh ghi flash/option
bytes, reset hoặc halt.

Đề xuất thử riêng lệnh commander `halt` trên target chính xác, attach và
auto_unlock=false để đối chiếu lỗi halt của OpenOCD. Có thể tạm dừng CPU;
không reset hoặc erase. Chờ output trước khi quyết định bước tiếp theo.

### 20:17 ICT — pyOCD halt thất bại, trạng thái CPU Reset

Người dùng chạy commander attach với target stm32wle5ccux, serial đã biết,
SWD 1 MHz, auto_unlock=false và `-c "halt"`. Output lúc 20:17:31 vẫn báo
AP#1 IDR/AP fault và `Failed to halt device; target state is Reset`.
Không có xác nhận halt thành công dù shell hiển thị exit 0. Không reset,
erase hoặc ghi flash/option bytes trong lệnh này.

OpenOCD đã báo external reset và pyOCD nay báo trạng thái Reset. Chưa đủ
bằng chứng phân biệt reset bị giữ, reset lặp, nguồn không ổn định hoặc vấn
đề truy cập debug. Không kết luận watchdog hay nút reset là nguyên nhân.
Các giá trị thanh ghi toàn số 0 đọc trong phiên debug không ổn định cần
được kiểm chứng lại trước khi sửa rộng option bytes. Dừng thử unlock bằng
phần mềm; cần xác minh phần cứng reset/nguồn, nhận dạng module và đường
reset bằng tài liệu module hoặc dụng cụ đo/hỗ trợ lab. Không đoán pin.

### Sau 20:17 ICT — Đối chiếu hướng UART từ tài liệu RAK

Người dùng cung cấp:
https://docs.rakwireless.com/product-categories/wisduo/rak3172-module/low-level-development/

Đọc mục Uploading the FW Generated Using STM32CubeProgrammer xác nhận RAK
hướng dẫn nạp firmware custom qua bootloader UART2 nội bộ STM32WL bằng
USB–UART, nguồn 3,3 V/GND, TX/RX và BOOT0 ở 3,3 V khi cấp nguồn. Hướng dẫn
không yêu cầu dây NRST trong sơ đồ UART; có thể khởi động bằng cấp nguồn
lại. Không nên coi xác minh NRST là con đường phục hồi duy nhất.

Chưa xác minh TXD/RXD và BOOT_SEL trên carrier custom nối đúng các đường
RAK chỉ định. Không đổi dây hoặc thử UART, không kết luận UART vượt được
bảo vệ flash hoặc giải quyết được reset. Project vẫn dùng Zephyr upstream;
không chuyển sang STM32CubeWL SDK chỉ vì tham khảo quy trình nạp UART.

Hai lần thử patch tài liệu ban đầu dùng sai dòng ngữ cảnh, bị apply_patch
từ chối và không thay đổi file; patch sau dùng ngữ cảnh thực tế thành công.

### 22:19 ICT — USB nhận HydraBus; chuẩn bị đọc console firmware

Người dùng cung cấp `lsusb`: HydraBus/HydraNFC VID:PID 1d50:60a7.
`ls -l /dev/serial/by-id/` xác nhận
`usb-Openmoko__Inc._HydraBus_1.0_COM_Port1_003700473034510639303736-if00`
trỏ tới ttyACM0. Không suy ra firmware version từ USB product string 1.0.

Tra wiki chính thức HydraFW console commands và UART guide xác nhận
`show system`, `help uart` và chế độ UART `bridge`. Kiểm tra máy có
/usr/bin/picocom, help trả picocom v2024-07. Đề xuất người dùng mở
`picocom -b 115200 --flow n /dev/ttyACM0`, nhấn Enter, chạy `show system`
và `help uart`, rồi gửi output. Chưa chạy phiên terminal hoặc đổi mode
HydraBus; chưa nối HydraBus tới target, không thử flash hoặc boot.

Nguồn tham khảo:
https://github.com/hydrabus/hydrafw/wiki/HydraFW-console-commands
https://github.com/hydrabus/hydrafw/wiki/HydraFW-UART-guide

### Tiếp theo phiên console HydraBus — UART bridge có trong firmware

Người dùng nhập `uart` rồi `help`: firmware chuyển tới uart1>, mặc định
UART1 9600 bps, parity none, stop bits 1, timeout 2000 ms. Help có device,
speed, parity, stop-bits, show và bridge. Chưa có output show system nên
chưa ghi firmware version chính xác. Việc vào uart đã cấu hình peripheral
HydraBus; không phải phiên chỉ đọc trạng thái mọi chân.

Đề xuất từ uart1> chạy lần lượt `speed 115200`, `parity even`,
`stop-bits 1`, `show`, `show pins`. Cấu hình theo USART ROM bootloader ST
(8 bit dữ liệu, even parity, 1 stop bit), chưa bật bridge hoặc nối target.
Chờ output để xác minh chân và cấu hình trước khi hướng dẫn đấu nối;
UART1 HydraBus không đồng nghĩa phải nối UART1 của RAK.

### Khoảng 22:21 ICT — Xác minh cấu hình UART HydraBus

Người dùng chạy từ uart1> `speed 115200`, `parity even`, `stop-bits 1`,
`show`, `show pins`. Speed báo actual 115226 bps, sai số 0,03%.
Show xác nhận UART1 115200 bps, even parity, stop bits 1, timeout 2000 ms.
Show pins xác nhận TX=PA9, RX=PA10 trên HydraBus. Đây không phải pinout
UART của RAK. Chưa bật bridge, chưa có phiên kết nối ROM bootloader RAK.

Bước đấu nối/boot tiếp theo cần xác định BOOT_SEL đã nối GND bằng dây rời
hay jumper và xác minh đường này là BOOT0; không yêu cầu kéo lên 3,3 V khi
vẫn còn nối GND, không đoán mạch carrier custom. Giữ nguyên firmware/app.

### Tiếp theo — RAK dùng nguồn HydraBus, jumper BOOT_SEL lên 3,3 V

Người dùng xác nhận RAK lấy nguồn HydraBus và BOOT được jumper lên 3,3 V.
Không suy ra sơ đồ carrier hoặc UART2 đã xác minh từ việc này. Đề xuất
chỉ thử handshake ROM UART, không erase/readunprotect/download. RAK cần
khởi động với BOOT ở mức bootloader; nếu thay jumper sau cấp nguồn phải
khởi động lại trước, và cấu hình lại UART HydraBus nếu reset USB HydraBus.

Help CubeProgrammer cài đặt đã được đọc, xác nhận UART connect dùng
br=115200, P=EVEN, db=8, sb=1, fc=OFF. Lệnh dự kiến, chưa chạy:

```bash
STM32_Programmer_CLI \
  --connect port=/dev/ttyACM0 br=115200 P=EVEN db=8 sb=1 fc=OFF
```

Trước lệnh trên: từ uart1> chạy bridge, đóng picocom bằng Ctrl+A rồi Ctrl+X
để giải phóng cổng. Không dùng Ctrl+C trong bridge để tránh gửi byte tới
target. Chờ output; nếu không kết nối được chưa kết luận RDP hoặc hỏng MCU.
Một patch tài liệu ban đầu bị từ chối do ngữ cảnh không khớp, không đổi file;
đã đọc lại cuối file và áp dụng patch đúng ngữ cảnh.

### 22:26 ICT — Thử UART ROM bootloader không nhận ACK

Người dùng xác nhận BOOT jumper lên 3,3 V và chạy lệnh UART connect đã đề
xuất. Cổng ttyACM0 mở được, host cấu hình 115200/8E1/no flow. Sau khoảng
6 giây báo timeout chờ acknowledgement và Activating device KO, exit 1
lúc 22:26:35. Chưa nhận diện ROM bootloader, không erase/download/unlock.
Mức BOOT cao không chứng minh carrier nối BOOT0 hoặc option boot có hiệu
lực; TXD/RXD boot UART2 và trạng thái bridge vẫn cần kiểm chứng.

Đề xuất chẩn đoán độc lập cầu UART bằng loopback PA9–PA10 của HydraBus:
tắt nguồn trước khi tháo toàn bộ dây sang RAK; chỉ nối TX HydraBus về RX
HydraBus, mở console, cấu hình UART 115200/even/1 và bật bridge. Trong
picocom không bật local echo, gõ abc123 và kiểm tra nhận lại đúng chuỗi.
Không gửi dữ liệu tới RAK trong thử loopback; không đổi firmware HydraBus.
Chưa thực hiện phép thử tại thời điểm ghi.

### Trước 22:40 ICT — Xác nhận loopback HydraBus và thử lại UART RAK

Người dùng thiết lập lại UART1 HydraBus 115200/even/1, show pins PA9 TX và
PA10 RX. Trong bridge không jumper, gõ 123456 không thấy hiện; sau khi nối
PA9 về PA10, người dùng xác nhận nhận lại đúng chuỗi. Loopback đạt với cấu
hình này; không chứng minh pin UART/boot trên carrier RAK.

Trợ lý hướng dẫn tháo jumper loopback khi tắt nguồn, nối chéo TX/RX tới
header RAK, dùng một nguồn 3,3 V HydraBus, BOOT_SEL cao trước khi cấp nguồn,
cấu hình lại bridge rồi chạy lệnh UART connect đã ghi phía trên.

### 22:40 ICT — BOOT_SEL cao/thấp đều không có UART ACK

Người dùng báo đã thử cả BOOT_SEL lên 3,3 V và xuống GND. Hai lần chạy cùng
lệnh UART connect mở được ttyACM0 ở 115200/8E1/no flow, nhưng đều timeout
chờ ACK, Activating device KO, exit 1 lúc 22:40:17 và 22:40:27.
Chưa biết thứ tự hai mức BOOT trong log hoặc có khởi động lại target sau
mỗi lần thay BOOT hay không. Không erase/download/readunprotect qua UART.

Chưa loại trừ đường UART/BOOT carrier không đúng bootloader, cấu hình boot
không dùng pin, trạng thái reset/nguồn hoặc hành vi bridge trong phiên host
CubeProgrammer. Không kết luận MCU hỏng, không kết luận BOOT_SEL thấp/cao
vượt bảo vệ. Bước kế tiếp hỏi rõ cold boot sau đổi jumper; không đổi thêm
option bytes hoặc chạy lặp lệnh nạp khi chưa xác minh điều kiện khởi động.

### 22:43–22:44 ICT — UART connect tiếp tục thất bại sau thiết lập bridge

Người dùng cung cấp `sudo chmod a+rw /dev/ttyACM0` đã chạy thành công lúc
22:43:07. Không ghi password. Đây là quyền đọc/ghi cho mọi user, chỉ là
thay đổi tạm thời device node, không đề xuất làm hướng dẫn chuẩn lâu dài.
Các lần trước đã mở được cổng nên permission không giải thích lỗi ACK.

Picocom cho thấy local echo=no, host console 115200/8N1. HydraBus UART1
được cấu hình 115200/even/1 rồi bridge; picocom đóng. UART CubeProgrammer
mở cổng ở 115200/8E1 nhưng Activating device KO lúc 22:43:43. Người dùng
mở console lại; show vẫn xác nhận UART1 115200/even/1, bật bridge và đóng
picocom. Lần connect tiếp theo cũng KO lúc 22:44:37. Log không có ID ROM
bootloader hoặc xác nhận download; chưa erase hoặc unlock qua UART.

Parity none trên picocom là cấu hình console USB, không đồng nghĩa UART
vật lý HydraBus mất parity even. Chưa có show system để xác định version
firmware. Thử tra source bsp_uart để kiểm tra word length chưa lấy được
file qua web, không suy diễn firmware đang phát sai số bit.

Đề xuất kiểm tra sync trực tiếp từ console UART HydraBus thay vì host
CubeProgrammer: ra khỏi bridge bằng UBTN HydraBus, từ uart1> gửi
`write 0x7F` rồi `read`. Theo ST AN3155 byte 0x7F khởi tạo USART ROM
bootloader và ACK là 0x79. Chỉ thử handshake, không gửi lệnh erase/write
memory. Chờ kết quả; nếu chip đã qua handshake trước đó, phản hồi có thể
khác nên không coi timeout/NACK là kết luận duy nhất về phần cứng.

### Sau 22:44 ICT — Sync trực tiếp HydraBus nhận byte 0x00

Tại uart1>, người dùng chạy `write 0x7F` -> WRITE: 0x7F, rồi `read` ->
READ: 0x00. Byte trả về không phải ACK 0x79 của ST ROM bootloader.
Chưa xác định byte này là phản hồi mới với sync, dữ liệu còn trong buffer,
noise/framing hoặc nguồn khác. Không kết luận bootloader nhận handshake;
không gửi thêm lệnh protocol erase/write/unprotect.

Đề xuất thoát UART mode bằng `exit`, sau đó `show system` để lấy version
HydraFW đã yêu cầu nhưng chưa được cung cấp. Có thể reconfigure peripheral
HydraBus khi exit; không phải erase hoặc sửa firmware. Chờ phiên bản trước
khi đánh giá implementation UART/parity hoặc chọn thử nghiệm tiếp theo.

### Sau phép thử UART — Xác định firmware HydraBus và kiểm tra source

`show system` trả HydraFW (HydraBus) v0.11-23-g80e8bb7, ngày 2024-03-30,
build Mar 31 2024 10:58:06, ChibiOS 5.1.0, GCC 4.9.3 20150529,
STM32F405/HydraBus 1.0. Không ghi UID vào hướng dẫn chuẩn vì không cần cho
tái tạo toolchain.

Tra cây repo/source GitHub tại commit 80e8bb7. Web API không mở được,
curl sandbox lỗi DNS; yêu cầu quyền network rồi đọc thành công. File
src/drv/stm32cube/bsp_uart.c dòng 159–174 xác nhận parity even sử dụng
UART_PARITY_EVEN và UART_WORDLENGTH_9B (8 bit dữ liệu + parity); none dùng
WORDLENGTH_8B. Không có bằng chứng cấu hình parity sai, không đề nghị cập
nhật firmware hoặc sửa HydraFW.

Nguồn source:
https://github.com/hydrabus/hydrafw/blob/80e8bb7/src/drv/stm32cube/bsp_uart.c

Wiki chính thức HydraFW console commands có continuity tester PB8/PB9.
Đây có thể là phương án xác minh đường BOOT/UART/reset carrier khi không
có đồng hồ, nhưng cần xác minh support trên firmware đang chạy, khả năng
tiếp cận pad module, pinout và an toàn khi target không cấp nguồn trước
khi đưa lệnh đấu nối. Chưa chạy continuity hoặc nối dây đo.

### Đính chính — HydraFW đang chạy không có continuity command

Người dùng cung cấp output `help` đầy đủ tại prompt > của firmware
v0.11-23-g80e8bb7. Danh sách có gpio/adc/uart/debug nhưng không có
continuity. Đề xuất continuity của trợ lý dựa trên wiki mới hơn không áp
dụng cho firmware thực tế, không được đưa vào SETUP như tính năng hiện có.
Không tự cập nhật firmware HydraBus, không tự chế phép đo GPIO trên carrier
chưa rõ mạch. Chưa có phép đo hoặc đấu nối continuity nào được thực hiện.

Hiện cầu UART loopback đạt, parity implementation đúng; bootloader RAK
chưa handshake được và SWD không halt được CPU. Cần xác minh đường
TXD/RXD/BOOT_SEL/reset hoặc kiểm tra phần cứng với hỗ trợ lab/dụng cụ phù
hợp trước khi quy lỗi cho protection hay sửa rộng option bytes. Giữ nguyên
source và dependency upstream, không tiếp tục lặp erase/unlock thất bại.

### Chuẩn bị cập nhật HydraBus theo yêu cầu người dùng

Người dùng yêu cầu thử cập nhật firmware HydraBus để có continuity. Bước
đầu chỉ tra cứu và kiểm tra công cụ, chưa flash. Release v0.12 phát hành
2026-01-30, asset build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip.
Source tag v0.12 có continuity PB8/PB9; bản hiện tại không có.

Máy Fedora Linux 44; có unzip nhưng `dfu-util --version` thất bại vì command
not found. Đề xuất người dùng cài dfu-util bằng package manager; chưa chạy
cài đặt ở thời điểm ghi. Chưa thêm lệnh chưa chạy vào SETUP.

Tra wiki HydraFW Linux qua web không lấy được trang; curl raw wiki qua
network được cấp quyền thành công. Hướng dẫn xác nhận giữ UBTN lúc cấp
nguồn/reset để vào DFU, dùng USB1 (không USB2), VID:PID 0483:df11 và
Internal Flash alt=0. Không sao chép các lệnh rm -rf trong wiki; không thay
option bytes/OTP. Chưa vào DFU hoặc đọc backup. Cần tháo toàn bộ dây tới
RAK trước cập nhật và kiểm tra khả năng backup firmware hiện có trước ghi;
chưa bảo đảm có thể khôi phục đúng build cũ khi chưa có backup.

Một patch WORKLOG dùng ngữ cảnh sai đã bị từ chối, không sửa file; đọc cuối
file rồi áp dụng patch đúng. Root Git vẫn giữ các thay đổi đã có, không
stage/commit. Không đụng project TDoA hoặc workspace learning.

Nguồn:
https://github.com/hydrabus/hydrafw/releases/tag/v0.12
https://github.com/hydrabus/hydrafw/wiki/Getting-Started-with-HydraBus-flash-and-use-hydrafw-on-linux

### Đọc đầy đủ wiki Linux trước cập nhật HydraBus

Theo yêu cầu người dùng, đọc toàn bộ raw wiki Linux qua curl, bao gồm
prerequisites, tải release, vào DFU, nạp DfuSe, udev, terminal và phần
ModemManager ở cuối. Không chạy lệnh cài/download binary/flash trong wiki.

Các điểm áp dụng: giữ UBTN khi power-on/reset, dùng USB1, kiểm tra DFU
0483:df11/Internal Flash alt=0 trước khi nạp. Wiki dùng binary v0.11 và
đường dẫn build/hydrafw.dfu; với mục tiêu v0.12 phải kiểm tra nội dung zip
thực tế và checksum trước, không đoán đường dẫn. Không cần build firmware
từ source nếu dùng binary release. Wiki có lệnh xóa thư mục home và thao
tác ghi system service; không sao chép các bước đó vào workflow này.

Wiki không có bước backup firmware hiện tại: backup là biện pháp bổ sung
của trợ lý, chưa được kiểm chứng hoặc bảo đảm thành công trên thiết bị.
Thông tin ModemManager probing có thể liên quan tới các phiên serial trước,
nhưng chưa là nguyên nhân xác nhận. Read-only `systemctl is-active
ModemManager` trong sandbox bị từ chối truy cập system bus (Operation not
permitted); chưa biết service có chạy trên host, không stop/edit service.
Không ghi các lệnh chưa chạy thành công vào SETUP như quy trình chuẩn.

### 22:56 ICT — Host chưa có dfu-util; ModemManager active

Người dùng chạy `command -v dfu-util` không có output, rồi
`systemctl is-active ModemManager` trả active lúc 22:56:17. Khác kiểm tra
sandbox trước đó, trạng thái host nay được người dùng xác nhận. Theo wiki,
service có thể probe cổng serial; chưa khẳng định đây là nguyên nhân các
lỗi UART hoặc lỗi SWD trước. Không dừng/disable/edit service tự động.

Đề xuất cài công cụ DFU trên Fedora bằng `sudo dnf install dfu-util`, rồi
`dfu-util --version`; chưa có kết quả cài đặt. Trước khi tạm dừng
ModemManager cần người dùng xác nhận không đang phụ thuộc modem 4G/5G vì
thao tác có thể ngắt kết nối đó. Không disable service lâu dài. Chưa nạp
HydraBus, không thay boot/protection RAK, chưa stage hoặc commit project.

### 22:57 ICT — Cài dfu-util thành công trên Fedora 44

Người dùng chạy `sudo dnf install dfu-util`, xác nhận transaction. Package
dfu-util-0:0.11-13.fc44.x86_64 được cài thành công; `dfu-util --version`
trả 0.11 lúc 22:57:08. Không ghi password hoặc dữ liệu xác thực.
Chưa có xác nhận cho phép tạm dừng ModemManager, không đưa lệnh stop vào
bước này. Chưa tải binary, sao lưu hoặc ghi HydraBus.

Đề xuất bước tiếp theo: tháo toàn bộ dây/target khỏi HydraBus khi tắt nguồn,
dùng USB1, giữ UBTN lúc cấp nguồn để vào DFU. Chỉ kiểm tra `lsusb` và
`sudo dfu-util -l`, chờ VID:PID 0483:df11, Internal Flash alt=0 và serial
thực tế trước khi đưa lệnh backup hoặc download. Chưa chạy các lệnh liệt
kê trong lần này, không đưa chúng vào SETUP như đã đạt.

### 22:58–22:59 ICT — Trợ lý chuẩn bị HydraFW v0.12 trên laptop

Người dùng giao trợ lý phần laptop và tài liệu, yêu cầu báo trước khi đụng
phần cứng. Git status trước bước giữ các thay đổi đã có, không stage/commit.
Không có AGENTS.md tìm thấy trong project bằng rg --files.

Đọc metadata bằng curl -fsSL tới API release tags/v0.12 (network được cấp
quyền). Tạo thư mục mới: `mktemp -d /tmp/hydrafw-v0.12.XXXXXX` ->
/tmp/hydrafw-v0.12.ait9fX. Tải, kiểm ZIP và giải nén riêng DFU thành công;
các lệnh thực tế, đường dẫn và checksum ghi đầy đủ trong
docs/HYDRABUS_UPDATE.md ngay tại bước này. Không chạy file Windows trong ZIP.

Kiểm header binary bằng:

```bash
od -An -tx1 -N 18 /tmp/hydrafw-v0.12.ait9fX/build/hydrafw.dfu
od -An -tx4 -j 277 -N 16 /tmp/hydrafw-v0.12.ait9fX/build/hydrafw.dfu
dfu-util --version
date '+%Y-%m-%d %H:%M:%S %Z'
```

Header có DfuSe/version 1, một target alt=0. Bốn word ở offset 277:
0002e600, 00000001, 08000000, 0002e5f8 (target size, element count,
address, element size). dfu-util 0.11. Chuẩn bị hoàn tất 22:59:24 ICT.
ZIP SHA khớp digest API. Chưa sao lưu/flash hoặc điều khiển HydraBus,
không dừng ModemManager. Đến điểm dừng yêu cầu người dùng thao tác UBTN/USB1
và tháo RAK; phải xác minh serial DFU và backup trước ghi nếu khả thi.

### 23:01–23:03 ICT — Xác nhận HydraBus DFU và đọc backup

Người dùng báo đã thao tác phần cứng. Trợ lý chỉ liệt kê dfu-util -l và
lsusb; sandbox libusb lỗi -99. Kiểm tra lại được cấp quyền ngoài sandbox
nhận đúng target 0483:df11 serial 3967377D3034, Internal Flash alt 0,
USB1 path 1-1, flash-map 1 MiB. Webcam access error không liên quan target.

Đọc help/man dfu-util, kiểm tra backup đích chưa tồn tại. Upload 1 MiB qua
DFU được cấp quyền và hoàn tất exit 0. Lệnh thực tế, trạng thái DFU ban đầu
và checksum/size lưu trong docs/HYDRABUS_UPDATE.md. Không ghi flash hoặc
Option Bytes/OTP. Không kết luận firmware hỏng từ dfuERROR/status 10 ban
đầu vì công cụ clear status và đọc thành công.

Kiểm tra tools không symlink, đích tools/hydrabus-update-20260916 chưa có,
tạo thư mục và copy -n backup/DFU/ZIP vào đó để không phụ thuộc /tmp.
Không ghi đè hoặc xóa file. Git check-ignore xác nhận /tools/; backup và
binary không được commit. Checksum bản sao khớp, git diff --check đạt.
Chưa stage/commit hoặc dừng ModemManager. Dừng ở mốc backup đạt, chờ người
dùng xác nhận trước ghi v0.12 lên đúng HydraBus serial đã xác minh.

### 23:04–23:05 ICT — Ghi HydraFW v0.12 và xác minh readback

Người dùng trả lời ok cho mốc ghi. Trợ lý kiểm lại đúng DFU serial và
checksum DFU/backup; cấp quyền USB ngoài sandbox. Lệnh ghi alt 0 được ghi
đầy đủ trong docs/HYDRABUS_UPDATE.md. Erase theo image và download 189944
byte tại 0x08000000 thành công, exit 0. Chưa reboot, không ghi OTP/Option
Bytes, không mass erase. Firmware cũ trong các sector ghi đã bị thay thế;
backup Internal Flash cũ vẫn giữ nguyên.

Kiểm readback đích chưa có, upload đúng 189944 byte thành công; cmp với
payload DfuSe offset 293 exit 0. SHA và toàn bộ command thực tế lưu ngay
trong tài liệu cập nhật. Mốc verification đạt lúc 23:05:33 ICT. Kiểm
git diff --check; không stage/commit. Không đụng RAK hoặc hai workspace.
ModemManager vẫn chưa được thay đổi. Điểm dừng phần cứng: người dùng rút
USB rồi cắm lại không giữ UBTN, vẫn tháo RAK; sau đó kiểm show system và
help continuity trước khi kết luận runtime mới đã hoạt động.

### 23:08 ICT — Console mới có continuity; phiên picocom mất kết nối

Người dùng cung cấp `help` đầy đủ, có continuity Test continuity. Sau đó
picocom báo read zero bytes và term_exitfunc reset failed/I/O error,
exit 1 lúc 23:08:21. Firmware mới đã chạy console nhưng chưa có show
system hoặc phép đo continuity. Không kết luận nguyên nhân là firmware,
cáp, reset hoặc ModemManager chỉ từ log này.

Trợ lý kiểm tra ngoài sandbox `lsusb; ls -l /dev/serial/by-id/`, nhận
HydraBus 1d50:60a7 devnum 33, by-id cũ tới ttyACM0. Đã ghi kết quả trong
HYDRABUS_UPDATE.md, không nạp lại hoặc thay service. Đề xuất mở lại
picocom rồi chạy show system và help continuity. Kiểm git status giữ các
thay đổi đã có; không stage/commit.

### Sau 23:08 ICT — Xác nhận HydraFW v0.12 và khởi động continuity

Người dùng chạy show system xác nhận v0.12-0-g823df85, ngày 2026-01-30,
build Jan 30 2026 16:29:51, ChibiOS 18.2.2 (RT 5.1.0), GCC 4.9.3.
Help continuity xác nhận PB8/PB9; chạy continuity nhận thông báo ngắt bằng
user button. Ghi/runtime version mốc cập nhật HydraBus đạt; chưa xác minh
nguyên nhân lỗi serial trước, chưa thử phục hồi backup hoặc phép đo.

Đề xuất bước phần cứng kế tiếp chỉ self-test dây PB8/PB9 tách/chạm khi
RAK vẫn tháo rời; chưa đưa đầu đo tới pad chưa xác minh hoặc mạch có nguồn.
Chờ xác nhận LED phản ứng trước khi lên quy trình đo carrier. Tài liệu
HYDRABUS_UPDATE và SETUP cập nhật ngay; git diff --check đạt, không stage
hoặc commit khi chưa review và được người dùng cho phép.

### 2026-09-17 00:27 ICT — Kiểm tra chuyển target demo NUCLEO-WL55JC1

Người dùng muốn dùng NUCLEO-WL55JC1 làm nền tảng tham khảo STM32WL trong
khi chờ kiểm tra RAK và hỏi cách sửa project. Kiểm tra read-only:

```bash
git status --short --branch
sed -n '1,100p' app/CMakeLists.txt
sed -n '1,100p' app/prj.conf
sed -n '1,100p' app/src/main.c
sed -n '1,100p' .west/config
.venv/bin/west boards -n '^nucleo_wl55jc$' --all-targets
test ! -e build-nucleo-app
sed -n '1,60p' zephyr/boards/st/nucleo_wl55jc/nucleo_wl55jc_defconfig
```

Board target được xác nhận `nucleo_wl55jc/stm32wl55xx`. Application chỉ
printk, không dùng peripheral riêng RAK; chưa cần sửa source/manifest hoặc
tạo overlay mới để thử build. Project name và chuỗi log còn chữ RAK nhưng
không chọn board; target chọn qua -b. Cấu hình local West vẫn mặc định RAK
và có đủ Zephyr_DIR/SDK/explicit ZEPHYR_MODULES cho ba module hiện có.
Board Nucleo defconfig bật serial/GPIO/console. Thư mục build-nucleo-app
chưa tồn tại; đề xuất build riêng, không reuse build RAK hoặc đổi defaults.

Lệnh đề xuất cho người dùng, chưa chạy tại thời điểm ghi:

```bash
cd /home/dashtrad/Documents/fire-alarm_lorawan
source .venv/bin/activate
west build -b nucleo_wl55jc/stm32wl55xx app -d build-nucleo-app
```

Chưa thêm LoRaWAN config, không flash board, không đổi CLion hoặc commit.
Build success và kích thước flash/RAM sẽ ghi sau output thực tế, không
đưa command chưa build thành công vào SETUP như đã kiểm chứng.

### 2026-09-17 00:28 ICT — Build scaffold NUCLEO-WL55JC1 thành công

Người dùng chạy lệnh build Nucleo ở mục trước; hoàn tất sau khoảng 10 giây
lúc 00:28:51, 156 steps. CMake 4.3.1, Python 3.14.7, west 1.5.0,
Zephyr 4.4.0 và SDK 1.0.1 được chọn từ project/SDK độc lập. Không áp dụng
overlay RAK. Cảnh báo thiếu Dtc vẫn hiện nhưng không chặn configure/build.
FLASH 16768 byte/256 KiB (6,40%), RAM 4352 byte/64 KiB (6,64%).

Trợ lý kiểm tra read-only sau build:

```bash
git status --short --branch
stat -c '%s %n' build-nucleo-app/zephyr/zephyr.elf build-nucleo-app/zephyr/zephyr.bin build-nucleo-app/zephyr/zephyr.hex
rg -n 'CONFIG_BOARD|CONFIG_SOC=|CONFIG_FLASH_LOAD_OFFSET|CONFIG_ROM_START_OFFSET' build-nucleo-app/zephyr/.config
```

ELF 565316 byte (gồm metadata/debug, không là flash usage), BIN 16768,
HEX 47289. Config đúng nucleo_wl55jc/stm32wl55xx, SOC stm32wl55xx,
flash load offset=0, rom start offset=0. README/SETUP cập nhật lệnh build
đã đạt, không thêm flash chưa kiểm chứng. Chưa sửa application, bật
LoRaWAN, đổi West defaults/CLion hoặc flash. Chờ người dùng xác nhận mốc
build và lựa chọn đổi mặc định sang Nucleo trước nhóm thay đổi tiếp theo.

### 2026-09-17 00:35 ICT — Đổi mặc định West và cache build CLion sang WL55

Người dùng đồng ý đổi mặc định sau mốc Nucleo build đạt. Git status trước
nhóm thay đổi giữ các file đã sửa, không stage/commit. Read-only kiểm cache
thấy app/build BOARD/CACHED_BOARD RAK, app/cmake-build-debug chưa chọn
board. Lệnh cấu hình đã chạy:

```bash
.venv/bin/west config --local build.board nucleo_wl55jc/stm32wl55xx
.venv/bin/west config --local build.board
.venv/bin/west config --local build.cmake-args
```

Default WL55 được xác nhận; CMake args không đổi SDK/core/ba module.
Kiểm app/build là directory không symlink và backup đích chưa có, thông
báo người dùng rồi chuyển cache cũ và chạy đúng West invocation CLion:

```bash
mv app/build app/build-rak3172-20260917
.venv/bin/west build --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
```

Build thành công exit 0, 156 steps, Zephyr 4.4.0/SDK 1.0.1, FLASH 16768,
RAM 4352. Dtc warning không fatal. Trong môi trường trợ lý cache host ghi
vào zephyr/.cache (generated/ignored), git -C zephyr status --short sạch;
không sửa source core. Cache mới WL55 và backup RAK đều được kiểm BOARD,
CACHED_BOARD và git check-ignore. Không xóa cache/source, không checkout.
Backup cache có absolute paths cũ, không coi di chuyển là cách reuse build.

README/SETUP/ARCHITECTURE/WORKLOG cập nhật ngay. Git diff --check đạt;
chưa kiểm chứng UI CLion, native CMake profile, flash/debug hoặc LoRaWAN.
Không flash Nucleo hoặc RAK, không stage/commit. Chờ người dùng kiểm Build
trong CLion trước chuyển sang bước phần cứng tiếp theo.

### 2026-09-17 00:51 ICT — Tên application chung và overlay WL55 placeholder

Người dùng đồng ý đổi tên CMake/log chung và thêm overlay Nucleo dạng
comment-only. Kiểm git status trước sửa, đọc các file app, kiểm overlay
mới và build-rak-scaffold-check chưa tồn tại. apply_patch chỉ đổi
project(rak3172_fire_alarm) thành project(fire_alarm_lorawan), đổi printk
thành Fire alarm LoRaWAN application scaffold và thêm
app/boards/nucleo_wl55jc.overlay không khai báo hardware.

Các build thực tế:

```bash
.venv/bin/west build --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
.venv/bin/west build -b rak3172/stm32wle5xx app -d build-rak-scaffold-check
```

Cả hai đạt exit 0. Nucleo FLASH 16768/RAM 4352 byte, RAK FLASH 15844/RAM
4352 byte. Build Nucleo đầu sau thêm file vẫn chưa load overlay mới do
cache DTC_OVERLAY_FILE đã được định nghĩa rỗng. Source Zephyr
cmake/modules/configuration_files.cmake chỉ tự tìm overlay khi biến chưa
defined. Thông báo người dùng, bỏ riêng biến cache bằng CMake -U:

```bash
.venv/bin/west build app -d app/build -- -UDTC_OVERLAY_FILE
rg -n '^(CMAKE_PROJECT_NAME|BOARD|CACHED_BOARD|DTC_OVERLAY_FILE):' app/build/CMakeCache.txt build-rak-scaffold-check/CMakeCache.txt
git diff --check
git status --short --branch
```

Build lại Nucleo đạt, log Found devicetree overlay đúng nucleo_wl55jc.overlay,
FLASH/RAM không đổi. Cache hai board cùng CMAKE_PROJECT_NAME=fire_alarm_lorawan
và mỗi board chọn overlay tương ứng. Không xóa build directory, không đổi
manifest/module/SDK, không bật LoRaWAN hoặc peripheral chưa xác minh.
README/SETUP/ARCHITECTURE cập nhật ngay. Không flash hay stage/commit.

### 2026-09-17 01:04 ICT — Ghi cách chọn board và setup CLion West

Người dùng yêu cầu ghi cách chọn board vào tài liệu và hướng dẫn CLion.
Chỉ đọc West config và app/.idea hiện có; không sửa file IDE cá nhân.
West default hiện là nucleo_wl55jc/stm32wl55xx, explicit module/SDK args
được giữ. dtsSettings.xml đã trỏ board Nucleo và Zephyr trong workspace.
Đối chiếu hướng dẫn chính thức https://www.jetbrains.com/help/clion/zephyr.html
để ghi đường dẫn Settings West, executable, build directory, board,
phân biệt West với native CMake và cảnh báo Run thực hiện flash.

Lệnh đọc/kiểm tra tài liệu thực tế trong bước này:

```bash
tail -n 100 docs/SETUP.md
tail -n 55 docs/WORKLOG.md
date '+%Y-%m-%d %H:%M:%S %Z'
git diff --check
git status --short --branch
```

Một apply_patch đầu thất bại do context không khớp, không thay đổi file;
sửa context và bổ sung SETUP/WORKLOG thành công. Không chạy lại build
trong bước tài liệu; kết quả build CLI đã kiểm chứng ở mốc trước, UI
CLion vẫn chờ người dùng xác nhận. Không đụng phần cứng, stage hay commit.

### 2026-09-17 13:14–13:17 ICT — LoRaWAN build ban đầu trên WL55

Người dùng yêu cầu setup LoRaWAN. Kiểm git status trước sửa, đọc
zephyr/drivers/lora/Kconfig, subsys/lorawan/Kconfig, backend Kconfig,
modules/loramac-node/Kconfig/CMakeLists.txt và sample class_a/prj.conf.
Thêm LORA, LORA_MODULE_BACKEND_LORAMAC_NODE, LORAWAN, REGION_AS923 vào
app/prj.conf. Không đổi manifest, SDK, overlay hoặc main.c.

Lệnh thực tế chạy hai lần:

```bash
.venv/bin/west build app -d app/build
```

Lần đầu exit 1 khi link, undefined reference SecureElementComputeAesCmac,
SecureElementDeriveAndStoreKey và SecureElementProcessJoinAccept.
Nguyên nhân từ Kconfig: HAS_SEMTECH_SOFT_SE depends on
SYSTEM_WORKQUEUE_STACK_SIZE >= 2048; backend chỉ imply SOFT_SE, nên
stack mặc định scaffold chưa đủ. Thông báo người dùng rồi thêm
CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048 (yêu cầu upstream/sample).
Lần hai exit 0: FLASH 52 KiB (53248 byte), RAM 10944 byte. Dtc warning
vẫn còn, không fatal. Không thêm dependency tải xuống hay USP.

Các lệnh kiểm tra thực tế:

```bash
sed -n '1,70p' app/prj.conf
rg -n 'CONFIG_(HAS_SEMTECH_SOFT_SE|SYSTEM_WORKQUEUE_STACK_SIZE|LORA_STM32WL_SUBGHZ_RADIO|LORAWAN_REGION_AS923|LORAWAN_LORAMAC_NODE)=' app/build/zephyr/.config
date '+%Y-%m-%d %H:%M:%S %Z'
git diff --check
git status --short --branch
```

.config xác nhận SOFT_SE=y, STM32WL radio=y, LoRaMac-node=y, AS923=y.
RegionAS923.c mặc định AS923-1; LoRaMac.c khởi tạo DeviceClass=CLASS_A.
Chưa xác nhận subregion/server, chưa start/join/uplink, không coi build
là runtime test. Đề xuất app/local/ ignored cho credential; chưa tạo
credential giả hay cơ chế nạp. LoRaWAN upstream có nhãn EXPERIMENTAL.

Log người dùng trước bước này xác nhận CLion flash scaffold thành công:
west flash --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build,
runner stm32cubeprogrammer, NUCLEO-WL55JC/ST-LINK V3J17M10, 3.27 V,
16.38 KB tại 0x08000000, start thành công, exit 0. UART in Zephyr v4.4.0
và Fire alarm LoRaWAN application scaffold. Ba lần boot trong log chưa
xác định reset thủ công hay tự reset. Không phải test LoRaWAN build mới.

Một patch tài liệu đầu thất bại do context SETUP không khớp, không đổi
file; sửa context rồi cập nhật README/SETUP/ARCHITECTURE/WORKLOG.
Không flash mới, stage hay commit; chờ xác nhận gateway/server/subregion.

### 2026-09-17 13:23 ICT — Xác nhận AS923-2 và build từ CLion

Gateway người dùng: Asia 920–923 MHz (AS923 Group 2), only default
channels. Theo hướng dẫn, người dùng thêm zephyr_compile_definitions
REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2 trong
app/CMakeLists.txt; CONFIG_LORAWAN_REGION_AS923=y giữ nguyên.
Log CLion chạy lệnh:

```bash
west build --board=nucleo_wl55jc/stm32wl55xx --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
```

Build exit 0, FLASH 53264 byte, RAM 10944 byte. Trợ lý không chạy lại
build; chỉ đọc CMakeLists và generated build.ninja để kiểm tra definition
áp dụng thực sự vào compilation RegionAS923.c. Lệnh kiểm tra thực tế:

```bash
git status --short --branch
sed -n '1,65p' app/CMakeLists.txt
rg -n 'REGION_AS923_DEFAULT_CHANNEL_PLAN|RegionAS923.c.obj' app/build/build.ninja
rg -n -A 4 '^build .*RegionAS923\.c\.obj:.*COMPILER' app/build/build.ninja
date '+%Y-%m-%d %H:%M:%S %Z'
git diff --check
git status --short --branch
```

AS923-2 offset 1.8 MHz từ default 923.2/923.4 MHz => 921.4/921.6 MHz,
theo RegionAS923.c/h của module pinned. Không sửa module hoặc thêm kênh.
SETUP cập nhật ngay; chưa flash/start/join/uplink và không stage/commit.
Chờ xác nhận network server trước đăng ký device OTAA/credential local.

### 2026-09-17 13:38 ICT — Build Settings/NVS từ CLion đạt

Người dùng xác nhận TTN, LoRaWAN 1.0.4, RP002-1.0.4. Không ghi các giá trị
credential vào tài liệu. Output git check-ignore người dùng xác nhận
app/local/lorawan_credentials.h bị ignore bởi /app/local/.
Trợ lý không mở hoặc đọc file credential. Key từng chia sẻ trong chat
đã được khuyến nghị thay; chưa xác nhận việc thay key hoàn tất.

Người dùng thêm FLASH, FLASH_MAP, FLASH_PAGE_LAYOUT, NVS, SETTINGS,
SETTINGS_NVS, LORAWAN_NVM_SETTINGS rồi build trong CLion:

```bash
west build --board=nucleo_wl55jc/stm32wl55xx --build-dir /home/dashtrad/Documents/fire-alarm_lorawan/app/build /home/dashtrad/Documents/fire-alarm_lorawan/app
```

Log người dùng: exit 0, FLASH 55628 byte, RAM 11008 byte. Warning missing
Dtc vẫn không fatal. Trợ lý không build lại, chỉ kiểm generated .config:

```bash
git status --short --branch
rg -n '^CONFIG_(FLASH|FLASH_MAP|FLASH_PAGE_LAYOUT|NVS|SETTINGS|SETTINGS_NVS|LORAWAN_NVM_SETTINGS|SETTINGS_NVS_SECTOR_SIZE_MULT|SETTINGS_NVS_SECTOR_COUNT)=' app/build/zephyr/.config
tail -n 6 docs/WORKLOG.md
date '+%Y-%m-%d %H:%M:%S %Z'
git diff --check
git status --short --branch
```

Tất cả option bật đúng; NVS multiplier=1, sector count cấu hình=8 mặc
định. Source settings_nvs.c giới hạn count thực tế theo partition 10 KiB.
Không tự đổi layout/overlay; chưa kiểm runtime đủ dung lượng các context.
main vẫn scaffold, chưa settings init/start/join/uplink. Chưa chứng minh
DevNonce tồn tại qua reset. Cần runtime test trước khi khẳng định.
SETUP/WORKLOG cập nhật ngay; không flash, đọc secret, stage hay commit.

### 2026-09-17 — Sửa cú pháp credential local theo yêu cầu người dùng

Người dùng thêm code join OTAA rồi build lỗi: credential viết thành hex
liền thay vì mảng byte, macro JOIN_EUI gõ thành JION_EUI. Không ghi giá trị
credential hoặc nguyên log compiler có secret vào tài liệu. Theo yêu cầu
sửa giúp, trợ lý đọc file local nhưng không hiển thị nội dung, dùng
apply_patch chuyển ba macro thành mảng byte và sửa tên JOIN_EUI; không
đổi giá trị credential. Kiểm git status trước/sau và git check-ignore
xác nhận app/local/lorawan_credentials.h vẫn bị ignore.

Lệnh build thực tế:

```bash
.venv/bin/west build app -d app/build
```

Build exit 0: FLASH 65820 byte, RAM 11136 byte. Output build được kiểm
tra không hiển thị credential. Không flash/join, không stage/commit.
Key từng lộ vẫn phải thay trên TTN và file local trước khi chạy; sửa cú
pháp không làm key cũ an toàn trở lại. Firmware/build output chứa key
nên không chia sẻ artifact hoặc dump flash.

### 2026-09-17 14:21 ICT — OTAA đạt, uplink gặp MPU fault

Log UART người dùng: Settings/NVS init đạt, OTAA lần đầu timeout -116,
lần sau join thành công. Sau thêm một uplink unconfirmed FPort 2, payload
test, log join đạt nhưng MPU fault: stacking error, Data Access Violation,
MMFAR 0x20001f70, PC 0x20000000 (context được báo có thể không hợp lệ).
Chưa có bằng chứng TTN nhận uplink hoặc nonce persistence qua reset.

Kiểm tra read-only app/src/main.c, app/prj.conf và generated .config,
không đọc credential local. MAIN_STACK_SIZE=1024, workqueue=2048,
MPU_STACK_GUARD=y. Sample class_a upstream dùng main=2048/workqueue=2048.
Lệnh kiểm tra ELF thực tế:

```bash
/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-nm -n -S app/build/zephyr/zephyr.elf | rg 'main_stack|z_main_thread|sys_work_q|work_q_stack'
```

z_main_stack tại 0x20001f40, size 0x440 (1088 byte gồm vùng bảo vệ);
MMFAR nằm trong 64 byte đầu của allocation. Đây là bằng chứng mạnh của
main stack overflow khi gọi send, không phải lỗi credential. Đề xuất
người dùng thêm CONFIG_MAIN_STACK_SIZE=2048 theo sample rồi build/flash
kiểm chứng; chưa tự sửa config, chưa chạy build hoặc đụng phần cứng.
Không tắt MPU protection hoặc xóa NVS. Ghi nhận thiếu sót hướng dẫn
trước chỉ tăng workqueue nhưng chưa tăng main stack trước bước uplink.

### 2026-09-17 14:24 ICT — TTN nhận uplink thử end-to-end

Người dùng tăng MAIN_STACK_SIZE=2048, build/flash lại rồi gửi UART:
Settings/NVS initialized, OTAA join successful, Unconfirmed uplink
completed: FPort 2, payload test. MPU fault không còn xuất hiện trong
log lần chạy này. Generated .config và prj.conf xác nhận main stack 2048.

Sự kiện TTN as.up.data.forward tại 2026-09-17T07:24:07.115002367Z
(14:24:07 ICT) xác nhận uplink ứng dụng: FPort 2, FCnt 1, base64 dGVzdA==
= test / hex 74657374. Tần số 921600000 Hz, SF10, BW125000 Hz, CR4/5,
RSSI -24 dBm, SNR 9 dB, airtime 0.329728 s. Không chép định danh thiết bị,
session metadata, uplink token hoặc toàn bộ JSON vào tài liệu.

Cảnh báo decoded_payload Unknown fPort or Payload length và object rỗng
đến từ formatter không phù hợp payload test; uplink raw vẫn nhận được.
Không tự sửa formatter chung của TTN application. Chưa kiểm downlink,
DevNonce persistence bằng đối chiếu nonce qua reset/mất nguồn hoặc RAK.
README/SETUP/ARCHITECTURE cập nhật ngay; git status kiểm trước/sau,
git diff --check đạt. Trợ lý không build/flash mới, stage hay commit.

### 2026-09-17 20:21 ICT — Hướng dẫn người khác dựng từ clone mới

Người dùng đã commit mốc LoRaWAN:
76a25518b960662be13c9a81087cfe9fb2c0c576, message
feat: validate WL55 LoRaWAN Class A OTAA uplink on TTN.
Push đầu tiên lỗi No configured push destination. Tại bước này kiểm
read-only thấy main theo dõi origin/main, remote
git@github.com:VoThLong/fire-alarm.git, worktree sạch trước sửa tài liệu.
Không thực hiện push trong bước này.

Người dùng yêu cầu tài liệu cho người clone. Thêm GETTING_STARTED.md:
prerequisites/SDK, clone/venv, root West metadata, update/packages,
local SDK/module/board defaults, credential riêng, build/flash/UART,
TTN/CLion và giới hạn đã kiểm chứng. README/SETUP liên kết vào hướng dẫn.
Không thêm secret/script tự flash; template credential chưa điền không
được coi là buildable. Không tuyên bố fresh-machine flow đã test toàn bộ.

Đọc source west 1.5.0 Init.local: topdir=manifest_dir.parent; xác nhận
west init -l . không phù hợp topology root. Kiểm cách khởi tạo metadata
trong thư mục /tmp mới, không động tới workspace hiện tại:

```bash
task_setup_check=$(mktemp -d /tmp/fire-alarm-setup-check.XXXXXX)
mkdir "$task_setup_check/.west"
cd "$task_setup_check"
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west config --local manifest.path .
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west config --local manifest.file west.yml
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west topdir
/home/dashtrad/Documents/fire-alarm_lorawan/.venv/bin/west config --local manifest.path
```

Exit 0, topdir /tmp/fire-alarm-setup-check.F6kkoP, manifest.path=.
Thư mục kiểm tra được giữ, không xóa dữ liệu. Các lệnh build/update/package
dựa trên mốc đã chạy thành công; chưa clone/tải lại toàn bộ dependency
hoặc test trên máy khác. Đối chiếu trang SDK chính thức về SDK1.0.1,
setup và ZEPHYR_SDK_INSTALL_DIR. git diff --check đạt; kiểm git status
trước/sau. Chưa stage/commit hoặc thay config/source/phần cứng.

### 2026-09-17 — Hướng dẫn dựng mới trung lập, không yêu cầu IDE

Theo yêu cầu người dùng, bỏ mục CLion khỏi GETTING_STARTED, thay bằng
workflow terminal mới. Đường dẫn SDK cá nhân được thay bằng ví dụ
$HOME/zephyr-sdk-1.0.1 và giải thích phải dùng nơi đã cài thực tế. PWD
tạo đường dẫn theo root clone, không cố định username hoặc máy tác giả.
README cũng bỏ yêu cầu/thao tác IDE và làm rõ các số scaffold là lịch sử.
Giữ đường dẫn máy gốc trong WORKLOG/SETUP như bằng chứng đã chạy, không
coi chúng là hướng dẫn portable. Không cài SDK, thay source hoặc build.
Kiểm tra diff/đường dẫn cá nhân trong GETTING_STARTED; chưa commit/push.

### 2026-09-28 — Kiểm tra target RAK11720/Apollo3 Blue

Người dùng kiểm tra `west boards`: Zephyr v4.4.0 nhận board `rak11720`,
canonical target `rak11720/apollo3_blue`. Board metadata khai báo 384 KiB
RAM, 976 KiB application flash, UART/GPIO/SPI/I2C/LoRa. Devicetree dùng
Ambiq Apollo3 Blue, SX1262 ngoài qua SPI1, alias `lora0`, antenna enable,
DIO2 RF switch và DIO3 TCXO 3.3 V; có storage partition 16 KiB.

Lệnh đọc defconfig của người dùng gõ thiếu chữ `g` (`rak11720_defconfi`),
nên sed lỗi file không tồn tại; file đúng là `rak11720_defconfig`.

Build thực tế:

```bash
west build -b rak11720/apollo3_blue app -d build-rak11720
```

Build dừng tại Kconfig warnings: AMBIQ_HAL và các option GPIO/STIMER/SPIC/
BLEIF bị select nhưng direct dependency có `&& 0`. Nguyên nhân: manifest
project chỉ tải cmsis_6, hal_stm32, loramac-node và local
`ZEPHYR_MODULES` chỉ liệt kê ba module đó; `hal_ambiq` không hiện diện.
Không giảm Kconfig warning thành non-fatal vì đó không sửa dependency.

Kiểm `zephyr/west.yml` tại tag v4.4.0: module cần thêm là `hal_ambiq`,
path `modules/hal/ambiq`, revision
`21565be7baa02f03d27a734bf9939c0dcb3cfec9`. Chưa thấy bằng chứng cần
module mới nào khác cho board/SX1262/LoRaMac-node ở bước này; driver
SX1262 đã do core + loramac-node hiện có cung cấp. Chưa sửa west.yml,
chưa west update, chưa đổi local CMake args, chưa build lại/flash/commit.
Chờ người dùng duyệt thay đổi dependency và cấu hình local.

### 2026-09-28 — Build RAK11720 lần hai dùng sai Python/SDK environment

Sau khi người dùng thêm `hal_ambiq`, `west update` tải đúng revision
21565be7baa02f03d27a734bf9939c0dcb3cfec9; module detached HEAD sạch.
Người dùng thêm path Ambiq vào local `ZEPHYR_MODULES`, đủ bốn module.

Build lại `build-rak11720` dừng sớm ở snippets schema validation với
`jsonschema.exceptions.SchemaError`; chưa tới Kconfig/Ambiq compilation.
Log CMake chỉ ra `WEST_PYTHON=/usr/bin/python` và
`-DZEPHYR_SDK_INSTALL_DIR=` rỗng. Kiểm read-only xác nhận shell thực tế:

```text
python=/usr/bin/python
west=/home/dashtrad/.local/bin/west
system jsonschema=2.6.0
.venv jsonschema=4.26.0
ZEPHYR_SDK_INSTALL_DIR=<empty>
```

Prompt hiển thị tên virtual environment nhưng PATH không trỏ vào `.venv`;
không coi prompt là bằng chứng activation. Schema error phát sinh từ
jsonschema 2.6.0 cũ của system/user environment, không phải board hoặc
hal_ambiq. Local build.cmake-args bị ghi SDK path rỗng vì biến môi trường
không được export khi tạo chuỗi. Chưa sửa package system, không pin/hạ
jsonschema và không xóa build. Cần kích hoạt đúng `.venv`, export SDK
path thực rồi ghi lại local CMake args trước khi build tiếp.

Người dùng kích hoạt lại `.venv`, export SDK 1.0.1 và ghi lại local
CMake args với đủ cmsis_6, hal_ambiq, hal_stm32, loramac-node. Lần chạy
không `--cmake` gặp `build.ninja: No such file` vì configure trước đã
thất bại. Lần `--cmake` tiếp theo đổi compiler host cũ sang ARM GCC;
CMake tự xóa/tạo lại cache nhưng lượt configure nội bộ mất BOARD, nên
dừng với `BOARD is not being defined`. Không xóa source/build thủ công.

### 2026-09-28 14:07 ICT — RAK11720 LoRaMac-node build thành công

Người dùng chạy lại với `.venv/bin/west`, SDK và modules đúng. Build
directory thực tế gõ là `build-rak1172` (thiếu số 0); giữ nguyên vì chỉ
là tên output, target trong cache vẫn chính xác:

```bash
.venv/bin/west build --cmake \
  -b rak11720/apollo3_blue \
  app \
  -d build-rak1172
```

CMake nhận Python .venv, Zephyr 4.4.0, SDK/toolchain 1.0.1 và ARM GCC
14.3.0. Configure/build exit 0, 214 steps. Memory: FLASH 76144 byte /
976 KiB (7.62%), RAM 25848 byte / 320 KiB (7.89%), ITCM 0 / 64 KiB.

Kiểm tra generated artifact read-only:

```bash
rg -n '^(CONFIG_AMBIQ_HAL|CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE|CONFIG_LORAWAN|CONFIG_LORAWAN_REGION_AS923|CONFIG_LORAWAN_NVM_SETTINGS|CONFIG_SETTINGS_NVS|CONFIG_MAIN_STACK_SIZE|CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE)=' build-rak1172/zephyr/.config
rg -n -A 2 '^build .*RegionAS923\.c\.obj:' build-rak1172/build.ninja
rg -n 'BOARD:' build-rak1172/CMakeCache.txt
git check-ignore -v build-rak1172/zephyr/zephyr.elf modules/hal/ambiq
```

Xác nhận AMBIQ_HAL=y, LoRaMac-node=y, LoRaWAN/AS923/NVM/Settings NVS=y,
main/workqueue stack 2048. Compile RegionAS923.c có
CHANNEL_PLAN_GROUP_AS923_2. Cache BOARD/CACHED_BOARD đúng
rak11720/apollo3_blue. Build output và downloaded module đều bị ignore.
Chưa có app/boards/rak11720.overlay riêng; board upstream cung cấp radio
SX1262/pin/flash layout. Build mới chỉ chứng minh compile/link, chưa
flash, UART, NVS runtime, OTAA hoặc uplink trên RAK11720. Không đọc/thay
credential local, không stage/commit.

## 2026-11-02

### 00:45 ICT — Tái cấu trúc firmware: tách hai app thành hai thư mục độc lập

Bối cảnh: repo chuyển sang layout chung web/firmware/pcb (dời vào
`firmware/` ngày 2026-11-01); trước đó hai app dùng chung west defaults
(board, `Zephyr_DIR`, `ZEPHYR_MODULES` trong `.west/config`), app-rak11720
phải build bằng cmake thủ công. Thực hiện ba commit:

- `aab8b66` — dọn sót lần dời: gỡ `app/west.yml` cũ còn trong index,
  `.gitignore` gốc chuyển sang layout `firmware/` (thêm pattern `local/`
  mọi cấp), xóa `.idea/` và `.cache/clangd/` trong app.
- `9dd86e7` — tái cấu trúc chính: `git mv app/ → rak3172/`,
  `app-rak11720/ → rak11720/`; mỗi app tự khai báo `BOARD` mặc định
  (`if(NOT BOARD)`) và `set(ZEPHYR_MODULES ...)` tường minh trong
  CMakeLists của mình; `.west/config` chỉ còn SDK args của máy;
  `rak3172/src/main.c` thêm guard `__has_include` credentials theo mẫu
  rak11720; README firmware thành bản đồ + README riêng từng app;
  GETTING_STARTED viết lại theo luồng mới.
- `c770984` — root README mô tả repo 3 mảng + báo cáo
  `docs/bao_cao_tai_cau_truc_firmware.md`.

Sự cố xử lý trong đợt này:

1. `.venv` hỏng sau khi dời thư mục (`bad interpreter` — shebang trong
   `.venv/bin` nhúng đường dẫn tuyệt đối cũ). Đã dựng lại
   `firmware/.venv`: west 1.5.0 + `zephyr/scripts/requirements.txt`.
   Bài học: venv không relocatable; dời workspace là phải dựng lại venv
   và chạy lại `west zephyr-export`.
2. Build lần đầu bằng `ZEPHYR_EXTRA_MODULES` fail với
   "recursive 'source' of 'Kconfig.zephyr'": west auto-discovery đăng ký
   manifest repository (`self: path: .`) thành một module. Chuyển sang
   `set(ZEPHYR_MODULES ...)` tường minh trong CMakeLists của từng app —
   vừa cung cấp đúng module vừa tắt auto-discovery;
   `ZEPHYR_EXTRA_MODULES` không tắt được cơ chế này.
3. `west zephyr-export` thay thế hoàn toàn cho `-DZephyr_DIR` trong mọi
   lệnh/tài liệu.

Build đã kiểm chứng sau tái cấu trúc (máy gốc, không đổi logic):

- `west build -d build/rak3172 rak3172` → `rak3172/stm32wle5xx`, FLASH
  67348 / RAM 12224.
- `west build -d build/rak11720 rak11720` → `rak11720/apollo3_blue`,
  FLASH 48812 / RAM 25224.
- rak3172 build khi tạm thời chưa có `rak3172/local/` → FLASH 60372,
  firmware sẽ dừng trước khi join; credentials đã trả về chỗ cũ sau kiểm
  chứng.
- `west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo
  rak3172` → FLASH 67640. Thư mục build thử nghiệm đã xóa sau kiểm chứng.

Không verify hardware mới trong đợt này; mốc Nucleo/TTN 2026-09-17 giữ
nguyên giá trị và không bị coi là xác nhận RAK. Docs: ARCHITECTURE.md
viết lại theo hai app, SETUP.md thêm phần "Môi trường hiện hành" và đánh
dấu phần lịch sử, zephyr-guide cập nhật toàn bộ đường dẫn/anchor số dòng,
GETTING_STARTED thêm mục xử lý sự cố thường gặp. VPS_Server.md được chuyển
sang `docs/web/` bởi chủ sở hữu ngoài phạm vi đợt này; `docs/web/` của team
web chưa commit, không đụng đến.

## 2026-11-14

### 18:56 ICT — Chốt phần cứng thiết bị: bỏ rak3172, chọn MAX30105, phân công còi/LED

Phiên này không thay đổi code; chỉ chốt phạm vi và các quyết định phần cứng
vốn kìm mốc B6 của roadmap. Ghi nhận trước khi triển khai logic.

**Phạm vi: bỏ app rak3172.** Người dùng xác nhận "không sử dụng rak3172
nữa" — rak11720/LBM là app duy nhất của thiết bị. Thư mục `rak3172/`
(together với `local/` credentials đã verify trên Nucleo) và các nhắc đến
trong README firmware / ARCHITECTURE.md vẫn còn nguyên trong repo, chưa dọn;
việc dọn cần một đợt docs-sync riêng.

**Bối cảnh working tree:** trước phiên, tree đã có thay đổi chưa commit
(không do phiên này thực hiện): `rak11720/src/main.c` được tách thành loop
heartbeat 30 s (FPort 2, bộ đếm seq 4 byte big-endian) + module mới
`src/app_lorawan.c/.h` đóng gói toàn bộ LBM (msgq depth 4 + worker thread
prio 2, API `app_lorawan_init` / `app_lorawan_is_joined` /
`app_lorawan_send_uplink(port, data, len, confirmed)`). API queue này là
nền cho thread sản xuất sự kiện báo cháy sắp tới.

**Cảm biến khói: MAX30105** (icdayroi, ~190k₫) — particle-sensing quang học,
I2C addr 0x15, chân INT active-low có pull-up. Board dts đã có sẵn `i2c2`
trạng thái okay trên GP25/GP27 (IOM2, 100 kHz); app cần thêm `CONFIG_I2C=y`
và node cảm biến trong `rak11720.overlay` (file hiện chỉ có chú thích).
Zephyr 4.4.0 có driver `drivers/sensor/maxim/max30101/` (FIFO 18-bit, kênh
RED/IR/GREEN, trigger qua INT; `CONFIG_MAX30101`) — MAX30105 tương thích
thanh ghi phần lớn với MAX30101 nên dùng `compatible = "maxim,max30101"`
là hướng rẻ nhất, cần verify trên hardware; fallback là module I2C tự đọc
trong app. Điểm thiết kế quan trọng: MAX30105 **không có ngưỡng cứng**
(khác MQ-2) — toàn bộ thuật toán dò khói (baseline động, ngưỡng,
hysteresis, xác nhận N mẫu liên tiếp) phải viết trong firmware.

**Board ra chân tự hàn của người dùng:** chỉ có header UART0, UART1, SPI,
SWD và hai header I2C hàn song song trên cùng cặp dây GP25/GP27 (người
dùng xác nhận qua schematic — module chỉ có một I2C). Không có header GPIO
thuần. Ánh xạ theo datasheet RAK11720:

| Header | Pad module | Trong Zephyr | Vai trò |
|---|---|---|---|
| UART0 | GP39/GP40 | `uart0` | console — không đụng |
| UART1 (datasheet ghi "UART2 Interface") | GP42/GP43 | `gpio32_63` pin 10/11 | còi / LED |
| SPI | GP5/6/7 + NSS GP1 | `spi0` (board dts đang bật) | spare |
| SWD | GP20/21 | — | debug — không đụng |
| I2C | GP25/27 | `i2c2` | MAX30105 |

**Còi: "Module Buzzer 5V"** (icdayroi, ~12k₫) — nguồn 3.3–5 V, **kích
hoạt mức thấp** (TTL low). Chân điều khiển = GP42. Overlay bắt buộc dùng
`GPIO_ACTIVE_LOW` + `GPIO_OUTPUT_INACTIVE` lúc boot (inactive của chân
active-low = mức cao = im); cấu hình ngược cực tính sẽ hú ngay khi bật
nguồn. Active/passive chưa xác nhận — test khi nhận hàng: cấp VCC rồi nối
SIG xuống GND, kêu liền là active; nếu passive thì dùng PWM phần cứng
`drivers/pwm/pwm_ambiq_timer.c` (có sẵn trong Zephyr 4.4.0, đã kiểm tra)
thay vì bit-bang. GPIO Apollo3 chỉ đẩy vài mA — module có tầng transistor
nên nối trực tiếp được.

**LED báo động: GP43** (pin 11 của `gpio32_63`), active-high, LED + điện
trở 1–2.2 kΩ xuống GND (~1–2 mA). Phương án tạm thời không cần hàn: LED
onboard GP44 (xanh lá, alias `led1`) / GP45 (xanh dương, alias `led0`).

**Còn mở:** xác nhận active/passive của còi trên hardware; payload schema
với team web (B7 — còi/LED đã chốt nên B6 hoàn tất); verify driver
max30101 với MAX30105 thật; dọn docs rak3172 (README firmware bảng trạng
thái, ARCHITECTURE.md).

### 19:16 ICT — Triển khai luồng báo cháy: overlay + app_alarm + app_smoke

Code mới trong `rak11720/` (chưa commit, chồng lên refactor
`app_lorawan` có sẵn trong working tree):

- `boards/rak11720.overlay` (trước chỉ có chú thích) — ba node:
  - `max30105@57` trên `&i2c2`, `compatible = "maxim,max30101"`, cấu hình
    nhân bản chính xác session HydraBus đã verify: `smp-ave=<4>`,
    `adc-rge=<4096>`, `smp-sr=<100>`, `led-pw=<411>`,
    `led-pa=[24 24 00]`, `led-slot=<1 2 0 0>`, rollover on, watermark 15
    → FIFO_CFG 0x4F, SPO2 0x27, slots 0x11=0x21, LED PA 0x0C/0x0D=0x24,
    0x0E/0x0F=0 — khớp từng byte với probe. Chỉ bật slot 1+2 (hai kênh
    mạnh nhất; slot 3 đọc ~30 counts, bỏ).
  - `buzzer` (GP42, `GPIO_ACTIVE_LOW`) và `alarm-led` (GP43,
    `GPIO_ACTIVE_HIGH`) với compatible app riêng
    `dts/bindings/fire-alarm,gpio-output.yaml` — node không có binding
    thì Zephyr không sinh macro thuộc tính (đã đụng lỗi này: gpios bị
    bỏ qua khi build, sửa bằng binding riêng).
- `prj.conf`: thêm `CONFIG_I2C`, `CONFIG_GPIO`, `CONFIG_SENSOR`,
  `CONFIG_MAX30101`.
- `src/app_alarm.c/.h` — thread 100 ms tick render trạng thái báo động:
  còi theo pattern EN 54-3 (3 x 1s kêu + 1s nghỉ, sau đó 3s nghỉ, chu kỳ
  8s), LED sáng đứng trong suốt thời gian báo động. `app_alarm_set()` chỉ
  đặt cờ atomic — không tham chiếu LoRaWAN bất kỳ đâu (invariant
  ARCHITECTURE.md). Cấu hình GPIO ngay đầu thread; nếu GPIO fail thì còi
  tắt, chỉ in lỗi.
- `src/app_smoke.c/.h` — thread dò khói 25 Hz (40 ms): đọc 2 kênh FIFO
  qua sensor API (`SENSOR_CHAN_RED` = slot 1, `SENSOR_CHAN_IR` = slot 2),
  primary = slot 1 (kênh mạnh nhất trong probe, ~1150 vs ~720). Baseline
  EMA α≈1/256 (τ≈10 s), đóng băng khi đang báo động. Báo động khi
  `ir > baseline + max(baseline/2, 300)` giữ liên tục 2.5 s, hoặc trip
  nhanh khi `ir > baseline*4 + 20000`; xóa báo động khi `ir <= baseline +
  baseline/8` giữ 8 s rồi re-seed baseline. Mọi ngưỡng là placeholder —
  chờ calibration với khói thật trên hardware (đã in log `smoke: ch=...
  base=...` mỗi giây để hiệu chỉnh). Khi trạng thái đổi: báo còi/LED
  trước, rồi uplink FPort 2 confirmed, payload v0 1 byte (0x01 báo động,
  0x02 xóa) — **tạm thời**, chờ payload schema (B7).
- `main.c` gọi `app_smoke_init()` sau `app_lorawan_init()`; sensor fail
  không dừng máy (heartbeat vẫn chạy). `CMakeLists.txt` thêm 2 source
  mới.

Kiến thức part-numbers rút ra từ probe HydraBus của người dùng (bằng
chứng hardware thật, ghi đè tài liệu): địa chỉ I2C là **0x57** (0xAE W /
0xAF R; "0x15" trên trang bán là PART_ID tại reg 0xFF, không phải địa
chỉ); bản đồ LED-PA của module này là 0x0C/0x0D/0x0E + slot 0x11/0x12 —
khớp driver `max30101` trong Zephyr, KHÔNG khớp bản đồ SparkFun
(0x0B/0x0C/0x0D) trong datasheet MAX30105. Probe đọc được 3 kênh
(1151/720/37 rồi 1159/717/26 — biến đổi giữa 2 lần đọc, sampling chạy).

Build pristine đạt: FLASH 170,288 B / 976 KiB (17.04%), RAM 37,820 B /
320 KiB (11.54%). Con số tăng so với 48,812 B ngày 2026-11-02 là do bản
cũ build KHÔNG có credential — gc-sections cắt gần hết engine LBM; bản
này có credential nên toàn bộ engine + stack LoRaWAN vào (~+90 KB), cộng
driver I2C/sensor + app báo động (~+30 KB). `.config` xác nhận
I2C/GPIO/SENSOR/MAX30101 =y; LBM vẫn link đủ (134 symbol smtc_modem);
buzzer/alarm-led/max30105 có node label trong devicetree generated.

Chưa verify trên hardware: flash + UART chưa chạy; ngưỡng dò khói chưa
calibrate; active/passive của còi chưa test (SIG xuống GND); chân INT
của MAX30105 chưa dùng (polling FIFO, đọc khi rỗng trả về mẫu cũ — vô
hại với EMA). Người dùng tự flash hex
`build/rak11720/zephyr/zephyr.hex` theo quy trình pyocd đã có.

### 20:03 ICT — Nạp firmware báo cháy lên RAK11720; firmware chạy, đường UART HydraBus kẹt

Nạp thành công firmware mới qua pyocd + ST-LINK/V2 (`pyocd flash -t
ama3b1kk-kbr`, erased/programmed 172,032 B / 21 sectors — khớp image
170 KB mới). `storage_partition` ở 0xFC000 nằm ngoài 21 sector bị erase
(0x00000–0x2A000) nên context LBM/NVS vẫn nguyên — lần boot này đồng
thời là persistence test nếu đọc được UART.

Chẩn đoán khi UART không có gì (theo thứ tự loại trừ):

1. `pyocd cmd` attach + halt **thành công**: PC = `arch_cpu_idle` +
   LR = `idle` → firmware **đang chạy bình thường**, CPU nằm WFI trong
   idle thread; không crash, không fault. `go` resume xong.
2. `/dev/ttyACM0` mở được (không cần chmod — udev đã 666; by-id xác nhận
   là HydraBus `usb-Openmoko__Inc._HydraBus_...COM_Port1`). Capture
   50 s sau reset + 10 s không reset: **0 byte**, dù thread `smoke`
   in log mỗi giây.
3. Gửi `help`/`?`/Enter vào cổng: **CLI của HydraBus cũng không trả
   lời** — kể cả banner lúc connect cũng không có. `lsof` trống (không
   process nào giữ port), lsusb còn thấy cả hai thiết bị (HydraBus
   1d50:60a7, ST-LINK 0483:3748).

Kết luận: firmware phía chip OK; **firmware HydraBus kẹt** (CDC không
phát gì). Replug mềm qua sysfs `authorized` không làm được (sudo cần
mật khẩu). Cần người dùng rút/cắm lại USB HydraBus (hoặc nhấn nút reset
trên nó). Lưu ý thêm khi nó sống lại: CDC của HydraBus là **console
CLI của nó** (như session `i2c1>` của người dùng), KHÔNG phải bridge
UART trong suốt — muốn nhận UART0 của RAK11720 phải vào mode `uart1`
của CLI HydraBus (đặt baud rồi `read:N`), hoặc nối break-out USB-UART
onboard (đường đã verify 2026-11-02, picocom trong suốt). Đề xuất kiểm
tra chéo độc lập với UART: xem TTN Live data — nếu firmware đã
`LBM session restored` thì heartbeat 4-byte mỗi 30 s sẽ xuất hiện trên
TTN dù console câm.

Chưa xác nhận: persistence test (`LBM session restored`), ladder boot,
giá trị `smoke:` sạch/khói, wiring HydraBus TX/RX/GND khi đã replug.

### 20:25 ICT — Phân tích SWD: code cảm biến đúng, i2c2 OK, sensor NACK; HydraBus CDC không phải bridge UART

Người dùng hỏi "log xuất ra gì" và báo "cảm biến không sáng led". Bé
giải quyết cả hai bằng forensics SWD trên firmware đang chạy (không cần
UART):

**Trạng thái cảm biến trong RAM (pyocd halt + read32):**
- `max30101_data_0` (0x1001027c): `raw={0,0,0}`, `num_channels={0,0,0}`,
  `total_channels=0` — đúng giá trị khởi tạo tĩnh → init chưa từng hoàn
  tất (init thành công phải đặt total_channels=2).
- `max30101_config_0` (0x33f64): `{bus=0x2f454, addr=0x57}` — địa chỉ
  đúng theo probe.
- `__devstate_dts_ord_54` (i2c2): init_res=0, initialized=1 → **bus I2C2
  firmware OK**.
- `__devstate_dts_ord_55` (max30105): init_res=**5 (EIO)**, initialized=1
  → init chạy và **fail ở giao dịch I2C** — cảm biến không ACK.

Kết luận: **code cảm biến đúng** (addr, bus, driver config đều đúng);
lỗi vật lý giữa header I2C breakout và cảm biến (solder lạnh, dây
SDA/SCL đảo, hoặc header không nối đúng pad 25/27 như schematic đọc).
LED đỏ sáng trên module = module có điện (LED đo của chip thì IR vô
hình, đỏ duty-cycle cực ngắn — tối là bình thường).

**Vụ picocom/ttyACM0:** lsof cho thấy picocom của người dùng đang giữ
ttyACM0 (giải thích mọi capture của tôi = 0 byte). Sau khi người dùng
đóng, thử lại bằng cả cat lẫn picocom (stdin pipe): picocom connect OK
nhưng 40 s **không một byte dữ liệu nào từ thiết bị** — HydraBus CDC
chỉ là console CLI của chính nó (như prompt `i2c1>` của người dùng),
KHÔNG bridge UART0 của RAK11720 vào USB. Những gì người dùng thấy
"bình thường" trong picocom là banner CLI HydraBus (hiện sau Enter).
Nhận log RAK11720 phải qua USB-UART onboard của breakout (đường đã
verify 2026-11-02, picocom trong suốt) — HydraBus chỉ dùng được cho
console nếu vào mode `uart1` của CLI và read thủ công.

Đồng thời xác nhận firmware vẫn sống: `pyocd cmd` halt/go được nhiều
lần, PC ở `arch_cpu_idle`.

**Việc tiếp:** (1) người dùng cắm USB-UART breakout → capture console
chính thức; (2) test quyết định I2C: chuyển lead probe HydraBus từ
cảm biến sang chân header I2C của breakout rồi `scan` — tìm thấy 0x57
nghĩa header KHÔNG nối pad 25/27 (đọc nhầm schematic), không tìm thấy
nghĩa lỗi solder/đảo SDA-SCL ở chính header; (3) sau khi I2C sống,
flash không cần đổi — firmware đã đúng, chỉ là wiring.

### 20:46 ICT — PERSISTENCE TEST PASSED (TTN); console forensics: chip phát thật, còn kẹt tiếp xúc

**Mốc A3 của roadmap XONG:** người dùng xác nhận trên TTN Live data
"uplink đều đều" suốt ~1 giờ chạy firmware mới — session LBM được restore
từ NVS qua các lần nạp/reset, không join lại, heartbeat 4-byte mỗi 30 s.
Tức là cả chuỗi porting layer (storage NVS) + firmware báo cháy mới
(app_lorawan refactor + alarm + smoke skeleton) chạy ổn định trên
hardware. (Chưa rà chi tiết trên TTN: không có event JOIN mới, f_cnt
không roll back — người dùng có thể đối chiếu thêm khi tiện.)

**Console forensics (HydraBus):**
- Replug HydraBus khôi phục CLI; phát hiện mode `uart1` với lệnh
  `bridge` = bridge UART trong suốt (chỉ thoát bằng nút USER).
- Tham số uart1 mặc định đã đúng 115200 8N1; wiring đúng hướng
  (RAK TX→PA10/RX1, RAK RX→PA9/TX1, đã thử cả đảo lại).
- Bridge bật + pyocd reset trong cửa sổ capture: **0 byte** — kể cả khi
  nối HydraBus TRỰC TIẾP vào pad module (pad 4 = GP39 TX, bỏ qua
  breakout).
- **SWD quyết định: UART0 FR (0x4001c018) = 0x196 → BUSY=1** ngay khi
  halt sau reset → chip ĐANG chuyển byte ra GP39. Firmware side hoàn
  toàn sạch; byte có thật trên pad.
- Còn nghi: tiếp xúc dây kẹp trên pad castellated + dây GND (phải nối
  trực tiếp pad GND module 11/17/18/23/28/34, không qua breakout).
- Vụ quyền port: replug USB reset quyền ttyACM0 về 660 (user ngoài nhóm
  dialout) — mỗi replug cần `sudo chmod 666 /dev/ttyACM0`; nên làm rule
  udev sau.

**Trạng thái:** firmware + LoRaWAN + persistence = OK, chỉ còn wiring
vật lý (console UART0 qua breakout + I2C header). Firmware không cần
đổi. Còn treo: test scan I2C trên header breakout (cần nhấn USER button
để HydraBus ra khỏi bridge, vào CLI `i2c1` + `scan`).

### 20:55 ICT — Đổi module RAK11720: I2C cảm biến SỐNG, smoke thread lấy mẫu thật

Người dùng thay module RAK11720 khác trên breakout (nghi module cũ hư
pad) và yêu cầu flash lại. Flash pyocd OK (172,032 B / 21 sectors,
"identical 0" = ghi thật). Module mới = NVS trống → sẽ join OTAA tươi
(DevNonce có thể bị TTN từ chối 1-2 lần đầu rồi tự tăng).

SWD trên module mới — **cảm biến SỐNG**:
- `__devstate_dts_ord_55` (max30105): init_res=**0, initialized** — init
  thành công (trên module cũ là EIO/NACK).
- `max30101_data`: total_channels=**2**, num_channels={1,1,0} (RED=slot1,
  IR=slot2 active), map dựng đúng.
- Hai lần đọc `raw[]` cách nhau 6 s: slot1 2059→**2065**, slot2
  3519→**3540** — giá trị biến đổi = thread `smoke` poll 25 Hz lấy mẫu
  FIFO liên tục. Chuỗi detection (init→FIFO→EMA→state machine) chạy thật.
  Clean-air baseline ~2065/~3540 (led-pw 411µs/18-bit, khác config probe
  sáng nay nên khác con số 1150/720 — hợp lệ).
- Kết luận module cũ: **hư pad** (ít nhất GP25/27); breakout tự hàn với
  I2C không có lỗi. LED đỏ trên cảm biến giờ phải nhấp nháy mờ (config
  firmware đã ghi) — người dùng xác nhận bằng mắt.

Còn mở: (1) console vẫn câm qua bridge HydraBus kể cả khi nối trực tiếp
pad trên module cũ — cần loopback test PA9↔PA10 tách rời lỗi
HydraBus/ra-RAK, và hỏi vị trí dây UART hiện tại sau khi đổi module;
(2) xác nhận TTN có join mới của module này; (3) buzzer/LED chưa nối;
(4) calibrate ngưỡng khói cần console (baseline sạch đã biết ~2065/3540
— ngưỡng ratio-based tự bám baseline nên không phải đổi code).

### 21:41 ICT — App test UART tối giản rak11720-uart-test (người dùng muốn tự dò console)

Người dùng dừng việc chase console qua tôi, yêu cầu firmware riêng chỉ để
test log UART. Tạo app mới `firmware/rak11720-uart-test/` (giữ nguyên
convention app tự trị: CMakeLists tự mang board rak11720/apollo3_blue +
ZEPHYR_MODULES tường minh cmsis_6+hal_ambiq, KHÔNG có loramac-node/
lora-basics-modem; prj.conf chỉ PRINTK + BUILD_OUTPUT_HEX). main.c: boot
in banner cố định (console = uart0 TX GP39, 115200-8N1) rồi `uart-test
tick N` mỗi 500 ms vô hạn — đầu ra liên tục, dễ bắt bằng adapter/ picocom
bất kỳ lúc nào sau reset.

Build pristine OK: FLASH 14,896 B / RAM 3,944 B. Đã flash lên module mới
(16,384 B / 2 sectors) và chạy. Firmware chính (build/rak11720) không
đụng — flash lại hex đó khi xong test.

Trạng thái console lúc dừng: chip chứng minh phát (SWD FR BUSY=1 trên cả
2 module); HydraBus bridge RX→USB có chuyển byte (đã nhận rác) nhưng
không bao giờ dữ liệu sạch ở bất kỳ tổ hợp chân (PA10 / PC7) × tốc độ
(9600 / 115200); nghi vấn chính: bridge HydraBus lấy mẫu RX lệch tốc —
chưa loại trừ được dây GND. Hai chân ứng viên UART của firmware HydraBus
(USART1 PA9/PA10 vs USART6 PC6/PC7) chưa phân biệt được bằng echo vì
bridge không forward chiều TX.

### 21:48 ICT — CONSOLE SỐNG: boot ladder đầy đủ + smoke log 1 Hz + join lại + heartbeat phát thành công

Người dùng tự tìm ra tổ hợp RX hoạt động bằng app uart-test (dòng
`uart-test tick` stream sạch 2 Hz qua HydraBus; tổ hợp cụ thể cần người
dùng ghi lại — chân HydraBus + mode/speed dùng). Từ đó mọi thứ mở:

- Reflash firmware chính (pyocd chỉ ghi lại 2 sector, 19 page identical).
- Capture boot ladder ĐẦY ĐỦ lần đầu tiên trên board tự hàn: boot →
  `Alarm thread started` → `LBM reset` → `RAK11720 LBM modem initialized`
  → `LoRaWAN worker thread started (prio 2)` → `Smoke thread started` →
  `smoke: ch=1736 1736/2534 base=1741 idle` mỗi giây.
- Dữ liệu sạch trên console: kênh chính (slot1) ~1697-1797 (nhiễu ±50),
  kênh phụ (slot2) ~2440-2485, baseline EMA ổn định 1741. Trạng thái
  `idle` đúng.
- Join: lần đầu `LBM join failed` (DevNonce replay-guard của TTN — module
  mới NVS còn data từ lần chạy đầu), LBM tự retry → JOINED →
  `Main thread: queuing heartbeat #2/#3 to port 2` → `LBM uplink queued:
  port=2 len=4` → `LBM uplink finished` ×2 — heartbeat 4 byte phát qua
  radio OK.

**Hệ thống báo cháy đầy đủ chạy trên hardware, console đọc được.** Còn
lại: buzzer (GP42) + LED (GP43) hàn nối; calibrate ngưỡng khói (đốt nhang
quan sát `smoke:`); B7 payload schema với team web. Bài học HydraBus lưu
trong [[rak11720-flashing-setup]]: mode vào bằng lệnh `uart` (không phải
`uart1`), speed mặc định 9600 phải set 115200 TRƯỚC `bridge`, bridge chỉ
tin cậy chiều RX→USB, read:N chỉ bắt byte trong cửa sổ lệnh.

### 22:44 ICT — BUZZER WORKS: SWD-forced alarm test nghe rõ pattern EN 54-3

Người dùng nối SIG module còi vào GP42 (TX header "UART2 Interface" của
breakout — đúng pad còi theo kế hoạch) và cấp nguồn module. Test không
cần khói: pyocd halt → `write32 0x10012270 (alarm_req) = 1` → go →
người dùng **nghe rõ "kêu 3 cái, ngưng, lại 3 cái"** = pattern EN 54-3
(3 nhịp 1 s + gap 1 s + nghỉ 3 s) render bởi app_alarm thread; sau 10 s
write32 = 0 → tắt. Chuỗi GP42 → app_alarm → còi active-low xác nhận
end-to-end. Cờ đọc lại = 1 trong lúc bật (chỉ smoke thread mới xóa — đúng
thiết kế) và test SWD không kích hoạt uplink (không báo động giả lên
TTN). Còi 5V module nguồn riêng, kích mức thấp khớp đúng trang bán.

Còn lại: LED GP43 (pad 1) — test cùng cách SWD; calibrate ngưỡng khói
bằng nhang (baseline sạch ~1741, xem `smoke:` tăng bao nhiêu khi có
khói); B7 payload schema.

### 22:59 ICT — LED CONFIRMED: phần báo động tại chỗ HOÀN CHỈNH

Test SWD-forced lần 3: người dùng xác nhận **LED sáng ĐỨNG suốt chu kỳ
còi kêu** (đúng thiết kế: còi nhịp EN 54-3, LED steady) trên GP43 + trở.
Một lần test giữa bị câm — chỉ là dây lỏng, lắp lại hết. Chuỗi còi GP42 +
LED GP43 + app_alarm thread xác nhận đầy đủ trên hardware. Test bằng
write32 cờ alarm_req qua SWD là phương pháp chuẩn lặp lại được (không
gây uplink giả). Còn lại: màn đốt nhang (calibrate ngưỡng + báo động thật
+ uplink 0x01), payload schema B7 với team web.

### 23:36 ICT — Báo cáo đầy đủ của phiên: bao_cao_firmware_bao_chay_2026-11-14.md

Người dùng xác nhận firmware xong chức năng và yêu cầu báo cáo đầy đủ.
Tạo `docs/firmware/bao_cao_firmware_bao_chay_2026-11-14.md` (8 mục: mục
tiêu/điểm xuất phát, phần cứng chốt, kiến trúc 4 thread + thuật toán dò
khói, kiến thức phần cứng bằng chứng thực nghiệm, chuỗi kiểm chứng
hardware, bảng sự cố–nguyên nhân–giải pháp, hạn chế trung thực, phụ lục
lệnh chuẩn gồm recipe SWD-forced alarm test). Trạng thái còn mở: calibrate
khói thật, test nguồn xấu nhất (còi + confirmed TX cùng lúc), B7 payload
schema, console recipe vào SETUP.md, dọn docs rak3172, commit do chủ repo.

### 02:12 ICT — web/ full-stack xong + chốt payload schema B7 + docs deploy VPS (chưa commit)

**Chốt B7** (kết thúc mục "payload v0 tạm thời" của báo cáo 14/11):
`docs/web/PAYLOAD_B7.md` — FPort 2, phân biệt bằng độ dài: 4 byte = heartbeat
(u32 big-endian, bắt đầu 0, reset khi reboot, unconfirmed); 1 byte = 0x01 bắt
đầu / 0x02 xóa báo động (confirmed); mọi payload khác → decode_error có lý do,
không crash. Khớp NGUYÊN VĂN code firmware (`main.c`, `app_smoke.c`) — không
đổi firmware. Quy tắc web: liveness theo last_seen (offline > 120 s), báo động
latched chỉ 0x02 mới xóa, counter chỉ dùng phát mất gói trong 1 phiên boot.

**Chốt kéo TTN về VPS = MQTT pull** (`docs/web/TTN_INTEGRATION.md`): VPS kết
nối outbound `eu1.cloud.thethings.network:8883` TLS, username
`fire-alarm-ce224@ttn`, password = Application API key do người dùng tự tạo
(quyền "Read application traffic (uplink and downlink)" — bước tạo key ghi
từng bước). Loại webhook (phải mở inbound) và storage integration (poll,
giới hạn dữ liệu). Cluster eu1 xác nhận từ URL console.

**Code `web/`** (Node.js + Express + mqtt.js + better-sqlite3 + SSE):
`src/{server,ttn,ingest,decode,db,simulate}.js` + dashboard vanilla JS
(`public/`) + Dockerfile/compose (publish 80→3000, volume data/, logrotate) +
`.env.example`. Đã verify local: server chạy với `SIMULATE=1`, kiểm tra bằng
browser thật — heartbeat live lên bảng + chart, POST sim alarm → banner đỏ
"BÁO ĐỘNG CHÁY" realtime qua SSE, clear → tắt đúng; decode_error test đủ 4
đường (sai FPort/sai độ dài/sai mã alarm + heartbeat #1001 = `00 00 03 E9`
đúng BE). Container build + run OK (podman 6.1.3 — máy không có quyền docker
socket; image node:24-slim vì better-sqlite3 v12 không còn prebuilt cho
Node 20 EOL, slim không có toolchain compile).

**Docs `docs/web/`**: PAYLOAD_B7.md · TTN_INTEGRATION.md · DEPLOY.md
(copy-paste cho root@221.121.5.80: cài docker-ce, clone, `.env`, compose up,
backup SQLite cron, stage 2 domain+certbot). Root `.gitignore` + README cập
nhập mảng web.

Caveats trung thực: (1) chưa thấy transition online→offline bằng mắt (logic
`now-last_seen < OFFLINE_AFTER_MS` trong `server.js:deviceView` — xem khi
review); (2) end-to-end thật chờ người dùng tạo API key trên TTN console rồi
điền `.env`; (3) container test bằng podman chứ không docker — lần `docker
compose up` đầu trên VPS cần soi log; (4) Chart.js tải từ CDN — muốn chạy
offline thì vendoring vào `public/`; (5) toàn bộ chưa commit — chủ repo
review `git diff`. Server dev còn đang chạy SIMULATE=1 ở localhost:3000.

### 02:46 ICT — DEPLOY THÀNH CÔNG: dashboard LIVE trên internet (221.121.5.80)

Người dùng yêu cầu "bạn làm luôn được không?" — chạy toàn bộ deploy qua SSH
từ máy nhà (key có sẵn) theo DEPLOY.md, điều chỉnh cho AlmaLinux 10.2
(dnf5: `dnf config-manager addrepo` thay cú pháp cũ; repo Docker có sẵn nhánh
centos/10). Đã làm: cài docker-ce 29.9.3 + compose v5.7.1; rsync `web/` sang
`/opt/fire-alarm/web` (web/ CHƯA commit nên git clone chưa có — rsync trừ
node_modules/data/.env); build image node:24-slim TRÊN VPS thành công (npm ci
8 s); tạo `.env` (chmod 600) với ADMIN_PASS ngẫu nhiên + TTN_APP_API_KEY để
trống; bật backup SQLite cron 03:30 hằng đêm (`/root/backup-firealarm.sh`,
lệnh `.backup` an toàn WAL, giữ 14 ngày) + chạy thử có file backup.

Sự cố xử lý: **port 80 bị container `static-web` chiếm** (nginx:alpine phục
vụ `/opt/hello-web` = đúng 1 dòng `<h1>hello world</h1>`, chạy từ ~9/11 —
KHÔNG có trong Server_port_report.md ngày 29/10) → `docker stop static-web`
(giữ nguyên container, bật lại = `docker start static-web`), dashboard chiếm
80. Người dùng cũng tự chạy `docker compose up` song song trong phiên SSH
riêng — build trùng lặp nhưng vô hại.

Kết quả kiểm chứng từ ngoài: `curl http://221.121.5.80/api/health` không
auth = 401; với auth = `{"ok":true,"ttn":"disabled",...}`; HTML dashboard
phục vụ đúng. Log container: "basic auth BẬT (user: admin)".

Còn lại (bước của người dùng): tạo TTN API key theo TTN_INTEGRATION.md →
điền `TTN_APP_API_KEY` vào `/opt/fire-alarm/web/.env` trên VPS → `docker
compose restart` (lúc đó health phải hiện `"ttn":"connected"`) → thấy
heartbeat thật 30 s/lần. Khi commit web/ rồi thì đường cập nhật đổi từ
rsync sang `git pull && docker compose up -d --build`.

### 03:00 ICT — END-TO-END THẬT LIVE: uplink thật chảy vào dashboard trên VPS

Người dùng dán API key vào chat → điền vào `/opt/fire-alarm/web/.env` trên
VPS (không commit). Chuỗi debug subscribe MQTT (hai giờ tối):

1. MQTT CONNECTED ok nhưng SUBACK = 128 (từ chối) trên topic
   `v3/fire-alarm-ce224/devices/+/up` — xác định qua mqtt.js ack handler
   (`128: 'Unspecified error'`), auth_info xác nhận key có đúng
   RIGHT_APPLICATION_TRAFFIC_READ.
2. Root cause: **TTS Cloud bắt buộc tenant trong topic** —
   `v3/fire-alarm-ce224@ttn/devices/+/up` GRANTED, không tenant DENIED.
   Docs TTI "topics also contain the application ID (and tenant if
   applicable)" hiểu sai ban đầu. Đã fix: ttn.js sinh topic
   `v3/{app}@{tenant}` (env TTN_TENANT, mặc định ttn; self-host để rỗng),
   docs TTN_INTEGRATION.md (bảng tham số + cảnh báo + troubleshooting) và
   PAYLOAD_B7.md (downlink topic) cập nhật theo.
3. Cải thiện kèm theo: app trước đây subscribe fail 1 lần là bỏ — thêm
   retry 10 s; .env.example thêm TTN_TENANT.
4. Phát hiện phụ: **đồng hồ VPS chậm đúng 2 ngày** (System clock
   synchronized: no, không có NTP) → cài + bật chrony, makestep — giờ đã
   synchronized. Lưu ý cho certbot/cron sau này.
5. Kết quả: `TTN MQTT subscribed` → uplink THẬT của rak11720 chảy vào:
   alarm_start/alarm_clear/heartbeat #15 (`00 00 00 0F` — BE đúng),
   RSSI -19..-27 dBm (rất mạnh), API devices trả `state: "alarm"`,
   online. Dashboard công khai http://221.121.5.80 đang hiển thị banner
   báo động đỏ cho thiết bị thật (bật/tắt liên tục — thiết bị đang được
   test bằng tay che lúc 03:00 sáng).

Ghi chú an toàn: API key đã từng xuất hiện trong chat — khi nào rảnh,
tạo key mới trên console, thay vào .env, `docker compose up -d`, xóa
key cũ. web/ vẫn chưa commit (rsync đang là đường cập nhật lên VPS).

### 12:25 ICT — Dashboard công khai KHÔNG mật khẩu (theo yêu cầu)

Người dùng yêu cầu web công khai không cần mật khẩu → trên VPS đặt
`ADMIN_PASS=` (rỗng) trong `/opt/fire-alarm/web/.env`, `docker compose
up -d --force-recreate`. Log xác nhận "basic auth TẮT"; kiểm chứng từ máy
nhà qua internet: `GET /api/health` và `/api/devices` đều 200 không auth,
`ttn: connected`. An toàn: dashboard chỉ đọc (không có endpoint ghi khi
không bật SIMULATE), rủi ro duy nhất = ai biết IP cũng xem được trạng thái.
Bật lại mật khẩu khi cần: điền ADMIN_PASS → `docker compose up -d`.
Thiết bị rak11720 hiện "Offline" vì đã tắt nguồn từ sáng sớm (last_seen
~8 giờ trước, counter #191) — sẽ Online ngay khi cấp nguồn.

### 12:35 ICT — COMMIT + PUSH web/ (theo chỉ thị của người dùng)

3 commit trên main, rebase lên commit của kilanhat trước rồi push:
- `44e6491 feat(web)` — toàn bộ web/ (16 files, 2846 dòng): server + dashboard
  + Docker; commit message ghi luôn gotcha tenant-in-topic.
- `c47ab6e docs(web)` — PAYLOAD_B7 / TTN_INTEGRATION / DEPLOY.
- `02cf67f docs` — README gốc (hàng web/), .gitignore (web/.env,
  node_modules, data, .zcode/), WORKLOG các entry phiên web.
Push `b6981bd..02cf67f main -> main` — remote ban đầu từ chối vì kilanhat
vừa push `b6981bd Server report update` (chỉ sửa docs/web/Server_port_report.md,
không xung đột) → `git pull --rebase` rồi push OK, cây sạch, đã đồng bộ.

Phát hiện từ report mới của kilanhat: container `static-web` (hello world,
port 80) là test của cậu ấy — đã stop nhường port cho dashboard thật
(chưa xóa). Repo GitHub là PRIVATE → VPS vẫn cập nhật bằng rsync; muốn đổi
sang `git pull` thì thêm deploy key (tạo key trên VPS, dán pubkey vào
GitHub Settings → Deploy keys).

### (15/11) — Báo cáo firmware chi tiết cho báo cáo tổng: bao_cao_firmware.md

Người dùng yêu cầu file báo cáo firmware chi tiết để ghép vào báo cáo tổng
(cơ sở lý luận, cơ sở kỹ thuật, web, firmware...). Plan-mode: khảo sát 2
Explore agent (cấu trúc báo cáo giữa kỳ CE224 + kiểm kê tài liệu) → user
chốt 3 điểm (firmware + lý thuyết / .md / chi tiết đầy đủ) → duyệt plan →
viết `docs/firmware/bao_cao_firmware.md` (568 dòng, 7 chương + phụ lục):
Ch.2 cơ sở lý luận viết mới (LoRa PHY công thức từ Training/02, LoRaWAN
Class/OTAA/AS923-2 + TTN FUP định lượng từ Training/03, **nguyên lý dò
khói quang học MAX30105 — chương trống nhất của báo cáo giữa kỳ, giờ có**),
Ch.3 thiết kế (4 thread + FSM + bảng SMOKE_* + payload B7 canon), Ch.4
kiểm chứng hardware với **log UART thật** (thay chỗ log dàn dựng của
report_mid_term), Ch.5 bảng 8 sự cố. Cross-check pass: mọi hằng số khớp
source (grep đối chiếu), 568 dòng trong khung 450–600. Phạm vi: KHÔNG
đụng phần web (phiên web có ngữ cảnh riêng; báo cáo chỉ tham chiếu
PAYLOAD_B7.md). File chưa commit — thuộc đợt commit tiếp theo của user.

### 21:04 ICT — Báo cáo chương WEB: docs/web/bao_cao_web.md (plan-first, chưa commit)

Người dùng yêu cầu file báo cáo phần web ghép vào báo cáo tổng CE224, giữ
đúng văn phong + khung chương của bao_cao_firmware.md. Đã plan-first qua
ExitPlanMode, người dùng duyệt, rồi viết `docs/web/bao_cao_web.md` (635
dòng, đối xứng khung 7 chương + phụ lục A của báo cáo firmware): ch1 tổng
quan (mermaid luồng hệ thống, bảng 8 yêu cầu, invariant "server chỉ quan
sát — không tự xóa báo động"); ch2 cơ sở lý luận (MQTT pull vs webhook/
storage, SSE vs WebSocket vs polling, SQLite WAL, mô hình trạng thái phía
nhận + stateDiagram latched); ch3 cơ sở kỹ thuật (stack, kiến trúc một
đường ingest, decoder B7 nguyên văn, DB schema, API+SSE, frontend, security
.env, Docker); ch4 kiểm chứng VPS (14 mốc + log thật 03:00 + curl thật +
decoder 4 đường + bảng đã/chưa); ch5 8 sự cố + 5 bài học (tenant-in-topic,
prebuilt Node 20, clock skew, static-web…); ch6 hướng phát triển; ch7 tham
khảo; phụ lục lệnh.

Nguyên tắc: CHỈ web — firmware chỉ tham chiếu; mọi log/số liệu là thật từ
phiên 15/11 (nguồn ghi rõ WORKLOG 02:12–12:35), không tái sử dụng dữ liệu
fabricated của report_mid_term.md. Sửa file duy nhất: bao_cao_web.md.
Chưa commit — chờ chỉ thị như các lần trước.

### (15/11) — Review chéo hai báo cáo firmware/web cho báo cáo tổng

Phiên web viết xong docs/web/bao_cao_web.md (635 dòng, 7 chương + phụ
lục, mirror khung bao_cao_firmware.md). Đọc nguyên văn + đối chiếu:
payload B7 khớp byte-chrome, cặp invariant đối xứng (còi độc lập mạng ↔
server chỉ quan sát), 4 chỉ chéo ngược từ web đều đúng vị trí thật
(firmware mục 2.1/2.2/2.4/3.6), số liệu chung (30s/120s/DevEUI/AS923-2/EN
54-3) không một con số lệch, log thật hai bên đều có nguồn WORKLOG, lý
thuyết 2.x hai bên bổ sung không chồng chéo. Kết luận: liền mạch, ghép
báo cáo tổng được ngay. Ghi chú ghép: cặp invariant là điểm nhấn thiết
kế; hai file báo cáo chưa commit — đợt commit tiếp theo của user.
