# Chương 3: Workspace và cấu trúc ứng dụng

> **Mục tiêu học tập:**
> - Hiểu rõ vai trò của công cụ **West** và cơ chế quản lý đa kho lưu trữ (multi-repo) qua file manifest `west.yml`.
> - Nắm vững cấu trúc thư mục của một ứng dụng Zephyr out-of-tree (ứng dụng nằm ngoài cây thư mục của Zephyr).
> - Hiểu cú pháp định danh bo mạch và bộ hạn định mục tiêu (Board and Target Qualifiers) theo chuẩn Zephyr 4.x.
> - Giải thích được chức năng của các tệp `CMakeLists.txt`, `prj.conf`, các tệp `.overlay` và mối quan hệ giữa chúng.
> - Phân tích được các tệp thành phẩm sinh ra trong thư mục `build/` (ELF, BIN, HEX, `.config`, `zephyr.dts`).
>
> **Kiến thức cần có:**
> - Sử dụng dòng lệnh cơ bản trong Linux (terminal, biến môi trường, đường dẫn tệp).
> - Khái niệm cơ bản về Git (kho lưu trữ repository, commit, tag, submodule).
> - Khái niệm cơ bản về biên dịch phần mềm với công cụ CMake.

---

## 1. Công cụ West và kiến trúc Workspace

### 1.1. Thuật ngữ cơ bản

- **West:** Công cụ dòng lệnh (viết bằng Python) được dự án Zephyr phát triển riêng. West đóng vai trò điều phối môi trường (meta-tool), quản lý việc tải và đồng bộ hàng chục kho lưu trữ Git liên quan, đồng thời cung cấp các lệnh tiện ích như `west build`, `west flash`, `west boards`.
- **Manifest Repository:** Kho lưu trữ trung tâm chứa tệp `west.yml`. Tệp này hoạt động như một "bản đồ chỉ đường", quy định Zephyr nằm ở phiên bản nào và những thư viện ngoài (modules) nào cần được tải về.
- **Zephyr Module:** Một kho lưu trữ Git độc lập chứa thư viện của bên thứ ba (như CMSIS, vendor HAL của STMicroelectronics hay Ambiq, ngăn xếp mạng LoRaWAN) được tích hợp vào hệ thống build của Zephyr.
- **Ứng dụng ngoài cây (Out-of-tree Application):** Ứng dụng nằm trong kho lưu trữ riêng của lập trình viên, hoàn toàn tách biệt khỏi mã nguồn lõi của Zephyr RTOS. Điều này giúp mã nguồn dự án sạch sẽ, dễ dàng nâng cấp phiên bản Zephyr mà không làm ảnh hưởng đến ứng dụng.

### 1.2. Giải phẫu tệp `west.yml` trong dự án

Hãy mở file [west.yml](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/west.yml) ở gốc workspace `firmware/` (đồng thời là manifest repository):

```yaml
manifest:
  version: "1.2"

  remotes:
    - name: zephyrproject-rtos
      url-base: https://github.com/zephyrproject-rtos

  projects:
    - name: zephyr
      remote: zephyrproject-rtos
      revision: v4.4.0
      import:
        name-allowlist:
          - cmsis_6
          - hal_ambiq
          - hal_stm32
          - lora-basics-modem
          - loramac-node

  self:
    path: .
```

Các thành phần cốt lõi:
1. `remotes`: Định nghĩa máy chủ nguồn tải mã, ở đây là tổ chức `zephyrproject-rtos` trên GitHub.
2. `projects`: Khai báo dự án phụ thuộc chính:
   - `name: zephyr`: Mã nguồn nhân Zephyr RTOS.
   - `revision: v4.4.0`: Khóa chặt (pin) phiên bản ở bản phát hành ổn định `v4.4.0`, đảm bảo tính tái lập (reproducibility) trên mọi máy tính của các thành viên trong nhóm phát triển.
3. `name-allowlist` (Danh sách trắng):
   > [!TIP]
   > Hệ sinh thái Zephyr upstream có hơn 100 modules khác nhau (bao gồm driver của hàng chục hãng chip, các ngăn xếp Bluetooth, CANopen, OpenThread...). Nếu tải hết toàn bộ, dung lượng đĩa có thể vượt quá **15 GB**!  
   > Cơ chế `name-allowlist` chỉ cho phép tải đúng **5 module thực sự cần thiết** cho dự án báo cháy:
   > - `cmsis_6`: Thư viện chuẩn Arm Cortex-M.
   > - `hal_stm32`: Thư viện HAL điều khiển chip STM32WLE5CC (cho RAK3172 và Nucleo-WL55JC1).
   > - `hal_ambiq`: Thư viện HAL điều khiển chip Ambiq Apollo3 Blue (cho RAK11720).
   > - `loramac-node`: Ngăn xếp LoRaWAN truyền thống của Semtech.
   > - `lora-basics-modem`: Ngăn xếp modem LoRa hiện đại của Semtech.
4. `self: path: .`: Báo cho West biết thư mục hiện tại chính là gốc của kho lưu trữ manifest.

### 1.3. Cấu trúc thư mục Workspace thực tế

Sau khi chạy lệnh `west update` theo hướng dẫn [docs/firmware/GETTING_STARTED.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/GETTING_STARTED.md), workspace firmware được tổ chức như sau (gốc repo chỉ thêm `docs/` và `README.md` dùng chung của team):

```text
fire-alarm_lorawan/               <-- Gốc Git repo dùng chung của team
└── firmware/                     <-- West Workspace & Manifest Repository của firmware
    ├── .west/                    <-- Cấu hình cục bộ của West (bị gitignore)
    │   └── config                <-- manifest.path = . ; chỉ còn tham số SDK của máy
    ├── rak3172/                  <-- Ứng dụng 1: RAK3172 & Nucleo (LoRaMac-node)
    │   ├── CMakeLists.txt        <-- Tự khai báo BOARD mặc định + ZEPHYR_MODULES
    │   ├── prj.conf
    │   ├── README.md
    │   ├── boards/
    │   │   ├── rak3172.overlay
    │   │   └── nucleo_wl55jc.overlay
    │   ├── local/                <-- Chứa file khóa cá nhân (bị gitignore)
    │   │   └── lorawan_credentials.h
    │   └── src/
    │       └── main.c
    ├── rak11720/                 <-- Ứng dụng 2: RAK11720 (LoRa Basics Modem)
    │   ├── CMakeLists.txt
    │   ├── prj.conf
    │   ├── README.md
    │   ├── boards/
    │   │   └── rak11720.overlay
    │   ├── local/
    │   │   └── lorawan_credentials.h
    │   └── src/
    │       ├── main.c
    │       ├── random_port.c
    │       └── storage_port.c
    ├── build/                    <-- Build output (bị gitignore): rak3172/, rak11720/
    ├── modules/                  <-- Tự động tải bởi West (bị gitignore)
    │   ├── hal/ (cmsis_6, stm32, ambiq)
    │   └── lib/ (loramac-node, lora-basics-modem)
    ├── zephyr/                   <-- Mã nguồn lõi Zephyr 4.4.0 (bị gitignore)
    └── west.yml                  <-- Tệp Manifest
```

> [!IMPORTANT]
> **Lưu ý kỹ thuật về cấu trúc Workspace (Kconfig loop):**  
> Do gốc dự án đồng thời là manifest repository (`self: path: .`), cơ chế tự động dò tìm module mặc định của Zephyr có thể nhận nhầm thư mục gốc thành một module Zephyr và gây lỗi vòng lặp lồng Kconfig khi build. Để khắc phục triệt để, hệ thống sử dụng tham số `-DZEPHYR_MODULES` tường minh khi cấu hình CMake, chỉ truyền đúng danh sách các module cần thiết (chi tiết tại [comment ZEPHYR_MODULES trong CMakeLists.txt của app](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/CMakeLists.txt)).

---

## 2. Định danh Bo mạch và Bộ hạn định mục tiêu (Board & Target Qualifiers)

Kể từ phiên bản Zephyr 3.7 và hoàn thiện trong Zephyr 4.x, quy tắc định danh bo mạch đã chuyển sang cấu trúc phân tầng hiện đại:
$$\text{<board\_name>}/\text{<qualifiers>}$$
Trong đó:
- `<board_name>`: Tên của bo mạch phần cứng.
- `<qualifiers>`: Thể hiện cụm vi điều khiển (SoC), lõi xử lý (CPU core), hoặc biến thể cấu hình (variant).

Trong repository này, chúng ta làm việc với 3 target cụ thể:

| Target đầy đủ trong Zephyr 4.4.0 | Bo mạch | Vi điều khiển (SoC) | Lõi CPU | Ứng dụng áp dụng |
| :--- | :--- | :--- | :--- | :--- |
| `rak3172/stm32wle5xx` | RAK3172 Module | STMicroelectronics STM32WLE5CC | Arm Cortex-M4 | [rak3172/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/) |
| `nucleo_wl55jc/stm32wl55xx` | NUCLEO-WL55JC1 | STMicroelectronics STM32WL55JC | Arm Cortex-M4 | [rak3172/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/) (Demo kiểm chứng) |
| `rak11720/apollo3_blue` | RAK11720 Module | Ambiq Micro Apollo3 Blue | Arm Cortex-M4F | [rak11720/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/) |

Để kiểm tra danh sách target được hỗ trợ trên hệ thống, West cung cấp lệnh:
```bash
west boards -n '^rak3172$' --all-targets
west boards -n '^nucleo_wl55jc$' --all-targets
```

---

## 3. Các tệp cấu hình cốt lõi của một ứng dụng Zephyr

Mỗi ứng dụng Zephyr được xác định bởi 4 thành phần không thể tách rời:

```mermaid
graph LR
    classDef fileClass fill:#e1f5fe,stroke:#0288d1,stroke-width:2px;
    classDef outClass fill:#e8f5e9,stroke:#388e3c,stroke-width:2px;

    CMake["CMakeLists.txt<br/>(Khai báo Project, mã nguồn C, liên kết thư viện)"]:::fileClass
    Kconfig["prj.conf<br/>(Bật/tắt tính năng phần mềm, kích thước Stack)"]:::fileClass
    DTS["Board DTS + *.overlay<br/>(Mô tả kết nối chân, địa chỉ ngoại vi I2C/SPI)"]:::fileClass
    Src["Mã nguồn C (*.c, *.h)<br/>(Logic ứng dụng, main.c)"]:::fileClass

    BuildSys["HỆ THỐNG BIÊN DỊCH ZEPHYR<br/>(CMake + Kconfig Tool + Devicetree Compiler + Ninja)"]

    Artifacts["Thư mục build/<br/>• zephyr.elf, zephyr.bin, zephyr.hex<br/>• zephyr/.config<br/>• zephyr/zephyr.dts"]:::outClass

    CMake --> BuildSys
    Kconfig --> BuildSys
    DTS --> BuildSys
    Src --> BuildSys
    BuildSys --> Artifacts
```

### 3.1. `CMakeLists.txt`
Là tệp hướng dẫn cho công cụ CMake biết cách liên kết dự án. Xem tệp [rak3172/CMakeLists.txt](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/CMakeLists.txt) (nguyên văn sau tái cấu trúc 2026-11-02):
```cmake
cmake_minimum_required(VERSION 3.20.0)

# This app is self-contained: it carries its own default board and module
# list, so "west build rak3172" needs no extra variables. Override the board
# explicitly (west build -b ...) when building for the Nucleo demo.
#
# ZEPHYR_MODULES (not _EXTRA_) must be set: an explicit list disables west
# module auto-discovery, which would register this manifest repository
# (self: path: .) as a module and recurse the Kconfig tree.
if(NOT BOARD)
  set(BOARD rak3172/stm32wle5xx)
endif()
set(ZEPHYR_MODULES
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/cmsis_6
  ${CMAKE_CURRENT_LIST_DIR}/../modules/hal/stm32
  ${CMAKE_CURRENT_LIST_DIR}/../modules/lib/loramac-node
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(fire_alarm_rak3172)

zephyr_compile_definitions(
        REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2
)

target_sources(app PRIVATE src/main.c)
```
- Lệnh `find_package(Zephyr ...)` là "chiếc đũa thần" kéo toàn bộ hệ thống macro, quy tắc biên dịch Kconfig, Devicetree và thư viện chuẩn của Zephyr vào phiên build.
- `if(NOT BOARD) set(BOARD ...)` đặt **board mặc định nằm ngay trong app**: build thường không cần gõ `-b`, nhưng vẫn ghi đè được bằng `west build -b ...` khi cần (ví dụ demo Nucleo).
- `set(ZEPHYR_MODULES ...)` khai báo **danh sách module tường minh**: phải dùng biến `ZEPHYR_MODULES` (không phải `ZEPHYR_EXTRA_MODULES`) vì danh sách tường minh đồng thời tắt cơ chế dò module tự động của West — cơ chế này nhận nhầm manifest repository (`self: path: .`) thành một module và gây đệ quy Kconfig (xem [SETUP.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/SETUP.md) phần lịch sử và comment trong chính tệp CMakeLists).
- `project(fire_alarm_rak3172)` đặt tên riêng cho từng app — tên project không liên quan đến việc chọn board.
- `target_sources(app PRIVATE ...)` khai báo các file C của ứng dụng. Mục tiêu biên dịch luôn mang tên quy ước là `app`.

### 3.2. `prj.conf` (Tệp cấu hình ứng dụng)
Chứa các tùy chọn Kconfig áp dụng cho ứng dụng. Xem tệp [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf):
```ini
CONFIG_PRINTK=y

# Bật tính năng truyền thông LoRa và LoRaWAN
CONFIG_LORA=y
CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y
CONFIG_LORAWAN=y
CONFIG_LORAWAN_REGION_AS923=y

# Cấp phát ngăn xếp chống tràn bộ nhớ MPU
CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048
CONFIG_MAIN_STACK_SIZE=2048

# Bật lưu trữ trạng thái mạng không mất dữ liệu
CONFIG_FLASH=y
CONFIG_FLASH_MAP=y
CONFIG_FLASH_PAGE_LAYOUT=y
CONFIG_NVS=y
CONFIG_SETTINGS=y
CONFIG_SETTINGS_NVS=y
CONFIG_LORAWAN_NVM_SETTINGS=y
```

### 3.3. Các tệp Overlay (`boards/<board>.overlay`)
Một bo mạch phần cứng chuẩn được định nghĩa sẵn trong thư mục `zephyr/boards/`. Tuy nhiên, trong ứng dụng báo cháy thực tế, chúng ta sẽ gắn thêm cảm biến khói, còi chip vào các chân GPIO cụ thể.  
Thay vì sửa trực tiếp vào file gốc của hệ điều hành, Zephyr cho phép tạo các tệp **Devicetree Overlay** đặt trong thư mục `boards/` của ứng dụng:
- Nếu build cho bo `rak3172`, Zephyr sẽ tự động nạp [rak3172/boards/rak3172.overlay](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/rak3172.overlay).
- Nếu build cho bo `nucleo_wl55jc`, Zephyr sẽ tự động nạp [rak3172/boards/nucleo_wl55jc.overlay](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/nucleo_wl55jc.overlay).
- Nếu build cho bo `rak11720`, Zephyr sẽ tự động nạp [rak11720/boards/rak11720.overlay](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/boards/rak11720.overlay).

*(Hiện tại, các tệp overlay này mới chứa các ghi chú thiết kế, sẵn sàng tiếp nhận cấu hình chân ngay khi xác định được sơ đồ mạch phần cứng thực tế).*

---

## 4. Giải phẫu thư mục Build (`build/`)

Khi bạn thực hiện lệnh biên dịch (chạy từ thư mục `firmware/`):
```bash
west build -d build/rak3172 rak3172
```
Hệ thống build sẽ tạo ra thư mục output `build/rak3172/`. Bên trong thư mục con `build/rak3172/zephyr/` chứa các tệp nhị phân và các tệp báo cáo cực kỳ quan trọng:

1. **Các tệp nhị phân thực thi:**
   - `zephyr.elf`: Tệp nhị phân định dạng ELF (Executable and Linkable Format). Chứa toàn bộ mã máy cùng bảng ký hiệu hàm, biến và thông tin gỡ lỗi (debug symbols). Tệp này được sử dụng bởi GDB hoặc trình nạp ST-Link/J-Link khi debug.
   - `zephyr.bin`: Tệp nhị phân thô (raw binary). Chứa trực tiếp các byte mã máy liên tục để ghi thẳng vào các ô nhớ Flash.
   - `zephyr.hex`: Tệp định dạng Intel HEX, chứa dữ liệu kèm theo địa chỉ Flash tương ứng. Thường dùng với các phần mềm nạp thương mại như STM32CubeProgrammer hay J-Flash.
2. **Các tệp báo cáo cấu hình (Bảo bối để gỡ lỗi):**
   - `zephyr/.config`: Tệp văn bản liệt kê toàn bộ giá trị của **tất cả** các biểu tượng Kconfig trong bản build. Nếu bạn nghi ngờ một tính năng chưa được kích hoạt, hãy mở file này và tìm kiếm `CONFIG_<TÊN_TÍNH_NĂNG>`.
   - `zephyr/zephyr.dts`: Tệp Devicetree tổng thể sau khi đã hợp nhất (merged) toàn bộ file DTS của SoC, DTS của Board và các tệp `.overlay` của bạn. Đây là bức tranh hoàn chỉnh nhất về phần cứng mà firmware nhận biết.

---

## 5. Tóm tắt chương

- **West** là công cụ meta-tool quản lý đa kho lưu trữ. Tệp [west.yml](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/west.yml) đóng vai trò manifest, sử dụng `name-allowlist` để chỉ tải đúng 5 module cần thiết, giúp tiết kiệm dung lượng đĩa và tránh xung đột.
- **Topology của dự án:** Manifest repository đồng thời là workspace root tại `firmware/`, mã nguồn ứng dụng nằm độc lập tại [rak3172/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/) và [rak11720/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/) (out-of-tree application).
- **Quy chuẩn định danh Target:** Chuẩn Zephyr 4.x sử dụng cú pháp `<board>/<qualifiers>` (ví dụ: `rak3172/stm32wle5xx`, `nucleo_wl55jc/stm32wl55xx`, `rak11720/apollo3_blue`).
- **Thành phần ứng dụng:** `CMakeLists.txt` (khai báo mã nguồn/thư viện), `prj.conf` (bật tính năng phần mềm), `.overlay` (bổ sung/ghi đè phần cứng).
- **Thành phẩm thư mục build:** Chứa các file thực thi (`zephyr.elf`, `zephyr.bin`, `zephyr.hex`) cùng 2 file chẩn đoán cốt lõi là `.config` (xác nhận Kconfig thực tế) và `zephyr.dts` (xác nhận sơ đồ phần cứng tổng hợp).

---

## 6. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Lợi ích lớn nhất của việc sử dụng `name-allowlist` trong tệp `west.yml` của dự án này là gì?</b></summary>

**Đáp án:**  
Hệ sinh thái Zephyr rất lớn với hàng trăm module bên ngoài. Việc sử dụng `name-allowlist` giúp West chỉ tải về đúng 5 module cần thiết cho dự án (`cmsis_6`, `hal_stm32`, `hal_ambiq`, `loramac-node`, `lora-basics-modem`), giúp giảm dung lượng tải từ hơn 15 GB xuống chỉ còn vài trăm MB, tiết kiệm băng thông và tăng tốc độ thiết lập môi trường.
</details>

<details>
<summary><b>Câu 2: Trong Zephyr 4.4.0, khi muốn biên dịch cho bo mạch RAK3172, chuỗi định danh bo mạch chính xác cần truyền vào tham số `-b` là gì? Giải thích ý nghĩa của chuỗi đó.</b></summary>

**Đáp án:**  
Chuỗi định danh là `rak3172/stm32wle5xx`.  
Ý nghĩa: `rak3172` là tên bo mạch (board name), còn `stm32wle5xx` là bộ hạn định mục tiêu (qualifiers) chỉ định họ vi điều khiển SoC được gắn trên bo mạch đó.
</details>

<details>
<summary><b>Câu 3: Nếu bạn thêm `CONFIG_LOG=y` vào tệp `rak3172/prj.conf` nhưng sau khi build xong ứng dụng vẫn không in log, bạn cần kiểm tra tệp tin nào trong thư mục build để biết chắc chắn cấu hình này có thực sự được bật hay không?</b></summary>

**Đáp án:**  
Cần kiểm tra tệp `firmware/build/rak3172/zephyr/.config`. Đây là tệp cấu hình cuối cùng do hệ thống Kconfig sinh ra sau khi đã xử lý toàn bộ các điều kiện phụ thuộc. Nếu `CONFIG_LOG` không xuất hiện hoặc bị ghi là `# CONFIG_LOG is not set`, điều đó có nghĩa là một tùy chọn phụ thuộc bắt buộc nào đó chưa được đáp ứng.
</details>

<details>
<summary><b>Câu 4: Tệp `.overlay` trong Zephyr có vai trò gì và tại sao chúng ta nên dùng `.overlay` thay vì chỉnh sửa trực tiếp tệp DTS của bo mạch trong thư mục `zephyr/boards/`?</b></summary>

**Đáp án:**  
Tệp `.overlay` dùng để ghi đè hoặc bổ sung các node Devicetree cho ứng dụng cụ thể (như gán chân GPIO cho cảm biến khói hay còi báo động). Dùng `.overlay` giúp giữ nguyên vẹn mã nguồn gốc của hệ điều hành Zephyr, không làm bẩn git workspace của Zephyr core và cho phép ứng dụng dễ dàng nâng cấp khi chuyển sang các phiên bản Zephyr mới hơn.
</details>

---

## 7. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [West Tool Guide & Workspace Topology](https://docs.zephyrproject.org/4.4.0/develop/west/index.html)
- [Application Development Guide](https://docs.zephyrproject.org/4.4.0/develop/application/index.html)
- [Board and Target Qualifiers in Zephyr 4.x](https://docs.zephyrproject.org/4.4.0/hardware/porting/board_porting.html)
- [Build System & Output Artifacts](https://docs.zephyrproject.org/4.4.0/build/cmake/index.html)

---

| [← Chương 2: Quá trình khởi động](02_khoi_dong_va_thuc_thi.md) | [Mục lục tổng quan](README.md) | [Chương 4: Kconfig, Devicetree và driver →](04_kconfig_devicetree_driver.md) |
| :--- | :---: | ---: |
