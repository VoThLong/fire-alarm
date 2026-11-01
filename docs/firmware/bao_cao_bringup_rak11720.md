# Báo cáo: so sánh hai app firmware, nghiên cứu USP và bring-up RAK11720

Ngày: 2026-11-02. Phạm vi: mảng firmware (`firmware/`). Người thực hiện: phần
firmware. Trạng thái khi kết thúc báo cáo: **RAK11720 join TTN và gửi uplink
end-to-end thành công trên hardware thật**; persistence và downlink chưa test.

## 1. Xuất phát điểm — chênh lệch kiến trúc giữa rak3172 và rak11720

Hai app trong `firmware/` chạy hai ngăn xếp LoRaWAN khác nhau trên hai MCU
khác nhau. Điểm chênh lệch được đối chiếu từ source, Kconfig và cây Zephyr
v4.4.0:

| Tiêu chí | `rak3172/` | `rak11720/` |
| :--- | :--- | :--- |
| Phần cứng | RAK3172 — SoC STM32WLE5CC (radio tích hợp) | RAK11720 — Ambiq Apollo3 Blue + SX1262 rời qua SPI |
| Board target | `rak3172/stm32wle5xx` | `rak11720/apollo3_blue` |
| LoRaWAN backend | LoRaMac-node qua subsystem `zephyr/lorawan` | Semtech LBM, gọi trực tiếp API `smtc_modem_*` |
| Kích thước app | 1 file ~96 dòng | 3 file ~330 dòng |

Chênh lệch nằm ở **tầng tích hợp của Zephyr 4.4.0**, xác minh trực tiếp trên
cây source:

- Tầng LoRa PHY driver (`zephyr/drivers/lora/`): **cả hai stack đều native** —
  `choice LORA_MODULE_BACKEND` có ba lựa chọn: `LORAMAC_NODE`,
  `LORA_BASICS_MODEM`, `NATIVE`. Với radio rời SX1268/LLCC68/SX1278, Zephyr
  thậm chí mặc định chọn backend LBM.
- Tầng LoRaWAN API (`zephyr/subsys/lorawan/`): **chỉ có backend
  `loramac-node/`** — không tồn tại backend cho LBM. API cấp cao
  `zephyr/lorawan/lorawan.h` (join/send) vì thế chỉ dùng được với LoRaMac-node.

Hệ quả kiến trúc:

- `rak3172/` đi "thang máy": app chỉ viết luồng ứng dụng (init Settings →
  region → class → join → send). Các dịch vụ bắt buộc của LoRaWAN đã có người
  viết sẵn trong cây Zephyr: NVM qua Settings/NVS
  (`CONFIG_LORAWAN_NVM_SETTINGS`), entropy qua subsystem random, MAC engine
  chạy trên workqueue, driver radio `st,stm32wl-subghz-radio`.
- `rak11720/` phải tự viết tầng mà subsystem đã làm sẵn cho app kia:

| Dịch vụ | `rak3172/` ai làm | `rak11720/` tự viết |
| :--- | :--- | :--- |
| Lưu session/DevNonce qua mất điện | `zephyr/subsys/lorawan/nvm/` | `storage_port.c` — ánh xạ context modem vào NVS, bắt qua linker `--wrap` |
| Nguồn ngẫu nhiên | Zephyr entropy subsystem | `random_port.c` — hạt giống từ nhiễu nhiệt SX1262 + ChaCha20 (Apollo3 không có TRNG mạnh) |
| Cầu ngắt radio ↔ kernel | driver + subsystem | `--wrap smtc_modem_hal_user_lbm_irq` → `k_sem` |
| Vòng chạy MAC | subsystem workqueue | vòng lặp `smtc_modem_run_engine()` trong `main.c` |

Vì vậy so sánh số dòng `src/` hai bên là so sai chiều: phần "mượn" của
rak3172 (hàng chục nghìn dòng trong Zephyr + loramac-node) không nằm trong
app. Bù lại, 330 dòng tự viết của rak11720 chính là bề mặt rủi ro phải kiểm
chứng trên hardware — nhận định này được xác nhận đúng trong phần debug bên
dưới.

## 2. Nghiên cứu USP-for-Zephyr (repo chính chủ Semtech)

### 2.1. Repo là gì

Workspace cục bộ `/home/dashtrad/lora_workspace` chứa **`Lora-net/usp_zephyr`
v1.2.1** (release 2026-09-14) — module out-of-tree chính chủ của Semtech,
"USP for Zephyr". USP (Unified Software Platform) là thế hệ kế nhiệm của LBM,
chứa LBM bên trong (`modules/lora_basics_modem/`) cộng thêm FLRC, RAC,
multi-protocol. Workspace pin đúng Zephyr v4.4.0 như dự án, kéo nguồn
`Lora-net/usp` v1.2.1 qua west.

### 2.2. Đã upstream chưa — chưa, và đó là mô hình chủ đích

- Cây Zephyr v4.4.0 (cả hai workspace đều dùng) chỉ có hai module LoRa:
  `lora-basics-modem` và `loramac-node`. Không có vết tích của `usp`.
- README của chính nó định vị là "out-of-tree Zephyr module" tiêu thụ qua
  west (standalone / nhúng vào manifest / distribution) — phân phối ngoài
  cây là chủ đích.
- Cái ĐÃ upstream là tích hợp LBM cấp PHY (module + glue HAL của BayLibre,
  © 2025) — chính là tầng dự án đang dùng.

### 2.3. Đánh giá: không merge, nhưng kế thừa bốn món

Quyết định loại trừ USP đã ghi trong README dự án từ 2026-09-16/17. Đánh giá
lại bằng dữ liệu, kết luận vẫn là **không merge**, bốn lý do:

1. `boards/shields/` của USP chỉ hỗ trợ eval board Semtech (SX126xMB2xXS,
   LR11xxMB1xxS, WIO trên host DK) — **không có Apollo3/RAK11720**; lợi ích
   "chính chủ lo hết" không áp dụng cho phần cứng của dự án.
2. Entropy của HAL chính chủ dùng `sys_rand32_get()` (PRNG Zephyr); trên
   apollo3_blue không có entropy driver → hạt giống yếu — **thụt lùi** so với
   `random_port.c` (nhiễu nhiệt SX1262 + ChaCha20).
3. Scope dư thừa (FLRC/RAC/multi-protocol) cho một node Class A báo cháy.
4. Chi phí: đổi stack TRƯỚC khi verify hardware lần đầu = nhân đôi bề mặt
   chưa test.

Đáng kế thừa (không cần merge): sample `porting_tests` (bộ test chính chủ
cho một bản porting), `smtc_modem_hal_dbg_trace.c` (trace modem có cấu trúc,
Clear BSD), thiết kế lưu context trong `smtc_modem_hal_storage.c` (direct
flash + `chosen/lora-basics-modem-context-partition`, đối chiếu với NVS của
app), và pattern app-side trong `periodical_uplink` (event ALARM/JOINED,
`prj_lowpower.conf`). Trigger đánh giá lại USP: upstream merge backend
LoRaWAN cho LBM/USP; Semtech hỗ trợ board họ Apollo3/RAK; porting tự viết
vấp lỗi mà repo họ đã xử lý.

Ghi chú xác nhận sau bring-up: phần `smtc_modem_hal_storage.c` của họ chứng
tỏ quan điểm "tự lo porting" là đường Semtech chọn cho USP — và chính phần
tương ứng (`storage_port.c`) của dự án đã hoạt động đúng trên hardware.

## 3. Bring-up phần cứng

### 3.1. Chuẩn bị

- Devkit: breakout RAK11720 và RAK3172, anten gắn đầy đủ trước khi có nguồn.
- Probe: **ST-LINK/V2** (USB `0483:3748`) nối SWD vào RAK11720; nạp bằng
  **pyocd 0.45.1** (venv tại `~/Documents/hydrabus_cfg/.venv` — tên thư mục
  là legacy, công cụ thực tế là pyocd + ST-LINK).
- Console: UART breakout qua `/dev/ttyACM0`, 115200 8N1 (picocom ở phía
  người dùng).

### 3.2. Sự cố build đã xử lý trước khi nạp

1. **Apollo3 mặc định không xuất `.hex`** (post-build chỉ sinh `.bin`).
   Thêm `CONFIG_BUILD_OUTPUT_HEX=y` vào `rak11720/prj.conf` — commit
   `7ad2935`.
2. **Bẫy CMake với `__has_include`**: sau khi tạo file credential mới, build
   incremental báo `ninja: no work to do` — vì lần build trước `__has_include`
   là false nên dependency tracking không ghi nhận file mới. Bắt buộc dùng
   `--pristine`. Phát hiện này đã cứu một lần nạp firmware rỗng credential
   (pyocd xác nhận `identical 49152 bytes` trước khi pristine).
3. **Không tái sử dụng credential của RAK3172** cho RAK11720: server định
   danh device theo DevEUI; TTN chặn đăng ký trùng DevEUI trong cùng
   application, và DevNonce phải tăng đơn điệu theo DevEUI — board 11720 khởi
   DevNonce từ 0 sẽ bị từ chối Join-Request liên tục. Cách làm đúng: tạo
   device TTN mới, để TTN sinh DevEUI/AppKey mới; JoinEUI là định danh
   application nên TTN tự gán `0000000000000000` và firmware điền khớp.
4. pyocd 0.45 không có subcommand `target` (grep vào `pyocd target list`
   thực chất grep vào thông báo lỗi); cách liệt kê target đúng là
   `pyocd json -t` — kết quả: **509 target builtin, có sẵn `ama3b1kk-kbr`**
   đúng như board.cmake tham chiếu. Không cần CMSIS pack Ambiq.
5. Flash thành công: 49.152 byte (6 sector) ghi qua pyocd/ST-LINK — firmware
   Zephyr đầu tiên chạy trên RAK11720. Chạy không-credential qua UART xác
   nhận: boot → NVS init OK → entropy từ SX1262 OK → dừng đúng guard
   ("No RAK11720 credentials; modem not started") — bring-up 3/4 đường.

## 4. Chặng debug — Usage Fault và hai root cause

### 4.1. Triệu chứng lần 1

Sau khi nạp bản có credential, UART in:

```text
***** USAGE FAULT *****
  Illegal use of the EPSR
r0: 0xe12fff1e  r1: 0x00000000  r2: 0x000390b9  r3: 0x00000000
r12: 0x00034fc9  lr: 0x00000000  xpsr: 0x00000000
Faulting instruction address (r15/pc): 0x00000000
```

`Illegal use of the EPSR` + `pc = 0` = CPU nhảy qua con trỏ NULL (địa chỉ
chẵn → T-bit bị xóa).

### 4.2. Forensic qua SWD (vòng 1)

Chip kẹt trong `arch_system_halt` (cuối đường `k_panic`) nên SWD còn cắm
được. Quy trình:

1. `pyocd cmd --elf <elf> -t ama3b1kk-kbr -c "halt" -c "where"` — xác nhận
   đang ở `arch_system_halt+14`; fault context gốc vẫn nằm trên stack.
2. `read32 0x100162f0 600` — dump 600 word từ SP; tìm signature
   `r0 = 0xe12fff1e` (giá trị lệnh `bx lr` của ARM — chính là r0 trong dump
   UART) để định vị exception frame tại `0x10016310`.
3. Map các word phía trên frame về symbol (qua `nm`): frame exception nằm
   **ngay dưới `bg_thread_main`** — tức chính `main()` gọi vào NULL.

Đối chiếu mã nguồn LBM:

```c
// lbm_lib/smtc_modem_core/smtc_modem.c:195 (nhánh SX126X)
ralf_t modem_radio = RALF_SX126X_INSTANTIATE( NULL );
```

Bảng radio của engine được khởi tạo với **radio context = NULL**, và hàm
`smtc_modem_set_radio_context()` tồn tại đúng để ai tích hợp tự điền. Repo
USP chính chủ gọi nó trong `lorawan_smtc_modem_hal_init()`
(`smtc_modem_set_radio_context(transceiver)` + `smtc_rac_set_radio_context`);
glue Zephyr (`smtc_modem_hal.c` của BayLibre) chỉ lưu device pointer cho HAL
và **không gọi**; app cũng không. Lần đầu engine chạm radio → gọi qua NULL.

**Fix 1**: `rak11720/src/main.c` gọi `smtc_modem_set_radio_context(radio)`
ngay sau `smtc_modem_hal_init(radio)` — commit `3a335e4`.

### 4.3. Triệu chứng lần 2 — và forensic vòng 2

Sau fix, UART vẫn Usage Fault nhưng **chữ ký đổi**: `r3 = 0x0000c372`,
`r1 = 0x1001213c`, `lr = 0x000390c1`, `xpsr = 0x60000000`. Signature đổi =
fix đã thay đổi đường chạy. Map symbol:

- `0xc372` = **giữa `smtc_modem_set_radio_context`** (hàm vừa thêm!),
- `0x1001213c` = `prv_cb_data` (struct work/callback của glue),
- `lr` = `bg_thread_main+0x1`.

Dump stack lần hai + đọc thẳng bộ nhớ target qua gdb (pyocd gdbserver +
`arm-zephyr-eabi-gdb`):

```text
0x10010008 <modem_radio>:  0x00000000  0x00036051  0x0003d1ab ...
0xc36c <smtc_modem_set_radio_context>: 0xe92d4800 0xe28db004 0xe24dd008 0xe50b0008 ...
```

Hai phát hiện:

1. `modem_radio` word đầu tiên (radio context) **vẫn là 0** — dù hàm set đã
   được gọi.
2. gdb disassemble `smtc_modem_set_radio_context` bằng Thumb ra **mã vô lý**
   (`stmdb sp!, {r2, r12, sp, pc}` — lệnh không compiler nào sinh ra). Đọc
   bytes thô: `0xe92d4800, 0xe28db004, 0xe24dd008, 0xe50b0008` — đây là
   **prologue ARM (A32) kinh điển** (`push {fp, lr}`; `add fp, sp, #4`;
   `sub sp, sp, #8`; `str r0, [fp, #-8]`).

### 4.4. Root cause thứ hai — engine LBM biên dịch nhầm sang mã ARM

Cortex-M4 **chỉ thực thi được Thumb**. Mã ARM trong binary → CPU giải mã
tên bừa → hành vi thiên váng → cuối cùng nhảy qua 0. Vì sao có mã ARM? So
sánh `compile_commands.json`:

| Source | Cờ arch thực tế |
| :--- | :--- |
| `smtc_modem_hal.c` (glue, qua `zephyr_library_sources`) | `-mcpu=cortex-m4 -mthumb -mabi=aapcs` ✓ |
| `ralf_sx126x.c` (qua `sx126x.cmake` → `zephyr_library_sources`) | ✓ |
| **`smtc_modem.c` + toàn bộ engine (qua `add_subdirectory(lbm_lib)`)** | **không có cờ arch nào** |

`lbm_lib/CMakeLists.txt` là **một CMake project con gọi `project()` riêng**
(Semtech viết cho build standalone). Các target sinh ra trong subtree đó
không kế thừa cflags toolchain của Zephyr → GCC dịch sang chế độ mặc định
(ARM-mode) → Cortex-M4 không thực thi được. Ví forensics khớp: app gọi hàm
ARM-mode bằng `bl` → CPU giải mã bytes ARM thành Thumb bừa → r3 dừng ở
`+0x6`, context không bao giờ được ghi (modem_radio vẫn 0) → nhảy 0.

**Fix 2**: `rak11720/CMakeLists.txt` thêm hàm đệ quy ép cflags arch
(`-mcpu=cortex-m4 -mthumb -mabi=aapcs -mfp16-format=ieee -mtp=soft`) lên
mọi target trong subtree `lbm_lib` — xử lý hai cạm bẫy CMake: `SUBDIRECTORIES`
trả về đường dẫn tương đối lẫn tuyệt đối (phải normalize có điều kiện
`IS_ABSOLUTE`), và target `INTERFACE_LIBRARY` không nhận `PRIVATE` options.
Hai vòng lỗi CMake configure đã xử lý tuần tự; xác minh cuối:
**46/46 source của lbm_lib có `-mthumb`**, pristine build binary giống hệt
bản incremental (loại trừ nghi ngờ image cũ).

### 4.5. Thành công — end-to-end

Sau flash bản fix (đo bằng pyocd: 28/29 page thay đổi đúng vùng code), chuỗi
UART thu được:

```text
*** Booting Zephyr OS build v4.4.0 ***
LBM reset
RAK11720 LBM modem initialized
LBM joined
LBM uplink finished
```

TTN xác nhận bằng event JSON (application `fire-alarm-ce224`, device
`rak11720`): `f_port: 2`, `f_cnt: 1`, `frm_payload: "dGVzdA=="` (payload
`test`), `frequency: "921600000"` (921.6 MHz — đúng kênh mặc định AS923-2),
DevAddr `260BD83D`, hai gateway thu (một RSSI -17/SNR 8.5). **OTAA join và
uplink end-to-end đạt trên hardware thật.**

## 5. Trạng thái hiện tại và việc còn lại

| Mốc | Trạng thái |
| :--- | :--- |
| Radio SX1262 qua SPI | ✓ (entropy init chạy thật) |
| NVS `storage_partition` | ✓ (init thành công) |
| Entropy SX1262 → ChaCha20 | ✓ |
| OTAA join TTN | ✓ 2026-11-02 |
| Uplink FPort 2 end-to-end | ✓ 2026-11-02 |
| Persistence qua mất nguồn | ⏳ chờ test (reset/rút nguồn 4–5 lần, kỳ vọng `LBM session restored`, FCnt tăng liên tục) |
| Downlink | ⏳ chưa test |
| RAK3172 thật (flash + join) | ⏳ HEX sẵn sàng |

Commits liên quan: `7ad2935` (xuất hex cho apollo3), `3a335e4` (đăng ký radio
context), `4dfafe6` (ép arch flags lên lbm_lib). Kèm cập nhật GETTING_STARTED
mục 8 và bảng trạng thái README từ các commit docs trước đó.

## 6. Bài học ghi lại

1. **Module không có sample = vùng tự tích hợp.** Zephyr upstream có glue LBM
   nhưng không app mẫu gọi `smtc_modem_init`; mọi bước init "ai làm" phải tự
   đối chiếu với repo tham chiếu (USP) và PORTING_GUIDE.
2. **`project()` con trong add_subdirectory là bẫy cflags.** Thư viện
   standalone nhúng vào build Zephyr kiểu này mất `-mthumb`/`-mcpu` — lỗi
   không lộ lúc link, chỉ nổ lúc chạy. Chẩn đoán bằng
   `compile_commands.json` nhanh hơn mọi phỏng đoán.
3. **`__has_include` + file xuất hiện sau lần build đầu** không kích hoạt
   rebuild — luôn `--pristine` khi thêm/xóa file include có điều kiện.
4. **Bộ công cụ forensic tái sử dụng được**: fault dump UART (register) →
   `pyocd cmd --elf ... halt/where/read32` → tìm signature trong dump stack →
   map `nm` → gdb đọc biến/disassemble thô. Cả chuỗi chỉ cần probe SWD, không
   cần UART.
5. **pyocd 0.45**: liệt kê target bằng `pyocd json -t` (subcommand `target`
   không tồn tại); `pyocd flash` mặc định reset+run sau khi ghi; chạy picocom
   nền qua non-TTY sẽ thoát ngay do stdin EOF — dùng `stty` + `cat` để thu
   UART trong script.
