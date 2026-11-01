# Chương 8: Vòng đời Build — Flash — Console

> **Mục tiêu học tập:**
> - Nắm được bản đồ lệnh West của dự án: nhóm lệnh setup một lần, nhóm lệnh hàng ngày và nhóm lệnh điều tra khi có lỗi.
> - Hiểu `west build` làm gì trong hai pha **configure** và **compile**; ý nghĩa các flag `-d`, `-b`, `--`, `-t`, `--pristine`.
> - Coi thư mục build như một **bộ nhớ đệm**: cái gì được cache, khi nào được phép tái sử dụng, khi nào phải build pristine.
> - Nạp firmware bằng `west flash` qua **runner** của board và quan sát firmware chạy thật qua **UART console**.
> - Nhận diện và xử lý các sự cố build/nạp thường gặp trong chính dự án này.
>
> **Kiến thức cần có:**
> - Chương 3: workspace, `CMakeLists.txt`, board identifier.
> - Chương 6: đọc build output, printk/logging.

---

## 1. Bản đồ lệnh West của dự án

Mọi lệnh đều chạy **từ thư mục `firmware/`** với virtual environment đã activate (`source .venv/bin/activate`). West là meta-tool điều phối (Chương 3), các lệnh của nó chia thành ba nhóm theo nhịp sử dụng:

| Nhịp | Lệnh | Vai trò |
| :--- | :--- | :--- |
| **Một lần mỗi máy** | `west update` | Tải đồng bộ toàn bộ source (Zephyr + 5 module) theo `west.yml` |
| | `west zephyr-export` | Đăng ký Zephyr CMake package vào `~/.cmake/packages` — thay thế cho mọi `-DZephyr_DIR` |
| | `west config --local build.cmake-args ...` | Lưu SDK path của máy vào `.west/config` (gitignored) |
| **Hàng ngày** | `west build -d <dir> <app>` | Configure + compile một app |
| | `west flash -d <dir>` | Nạp firmware của build dir đó xuống board |
| | `west boards -n '<regex>'` | Tra cứu tên board / qualifier trước khi build |
| **Điều tra khi có lỗi** | `west build -d <dir> -t menuconfig` | Mở giao diện chỉnh Kconfig và xem giá trị hiệu lực |
| | `west build -d <dir> -t rom_report` / `-t ram_report` | Phân tích Flash/RAM chi tiết theo thành phần |
| | Đọc `build/<app>/zephyr/.config`, `zephyr.dts` | Hai tệp chẩn đoán "vàng" (Chương 6) |

> [!TIP]
> Nhìn lại hai lệnh build chuẩn của dự án — chúng ngắn vì mọi cấu hình đã nằm trong CMakeLists của từng app (Chương 3):
> ```bash
> west build -d build/rak3172  rak3172
> west build -d build/rak11720 rak11720
> ```

---

## 2. `west build` — hai pha dưới mui xe

### 2.1. Pha Configure (CMake)

West gọi CMake với thư mục nguồn là app. Tệp `CMakeLists.txt` của app chạy theo thứ tự: đặt `BOARD` mặc định nếu chưa có → khai báo `ZEPHYR_MODULES` → `find_package(Zephyr)` kéo toàn bộ hệ thống build vào. Sau đó Zephyr thực hiện ba việc "biên dịch cấu hình":

1. **Devicetree:** hợp nhất DTS của SoC + DTS của board + overlay của app, sinh ra `devicetree_generated.h` và `zephyr.dts`.
2. **Kconfig:** kết xuất `prj.conf` cùng Kconfig của Zephyr và các module thành `.config` cuối cùng.
3. **Sinh `build.ninja`:** bản kế hoạch biên dịch chi tiết đến từng tệp `.c`.

Minh chứng từ log thật của build `rak3172`:

```text
-- Generated devicetree_generated.h: .../build/rak3172/zephyr/include/generated/zephyr/devicetree_generated.h
Parsing /home/dashtrad/Documents/fire-alarm_lorawan/firmware/zephyr/Kconfig
```

### 2.2. Pha Compile (Ninja)

Ninja đọc `build.ninja` và biên dịch từng tệp `.c`, liên kết ra `zephyr.elf`, rồi sinh các thành phẩm `.bin`, `.hex` và in báo cáo bộ nhớ:

```text
[211/211] Linking C executable zephyr/zephyr.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:       67348 B       256 KB     25.69%
             RAM:       12224 B        64 KB     18.65%
```

Cách đọc hai dòng `FLASH`/`RAM` và ba tệp nhị phân thành phẩm đã trình bày ở Chương 3 (mục 4) và Chương 6 (mục 1).

### 2.3. Thư mục build là bộ nhớ đệm — nguyên tắc vàng

- Lần đầu: chạy cả configure lẫn compile. Các lần sau: **chỉ biên dịch lại phần thay đổi** (incremental) — chạy lại y hệt lệnh là đủ.
- Cache quan trọng nhất nằm trong `CMakeCache.txt`: `BOARD`, danh sách module, danh sách overlay. Vì thế:
  > [!IMPORTANT]
  > **Một board = một thư mục `-d`.** Không bao giờ đổi board trong một build directory đã cache board khác. Quy ước dự án:
  > `build/rak3172`, `build/rak11720`, `build/rak3172-nucleo` (demo Nucleo).
- Khi nào phải build **pristine** (xóa sạch cache rồi configure lại):
  - Nghi ngờ cache lỗi hoặc build "kỳ lạ" không giải thích được;
  - Đã đổi `ZEPHYR_MODULES`/CMake cấp độ app một cách đáng kể;
  - Đáng lẽ phải đổi board trong dir cũ (cách đúng là tạo dir mới).
  ```bash
  west build -d build/rak3172 rak3172 --pristine
  ```

### 2.4. Các flag hay dùng

| Flag | Ý nghĩa | Ví dụ trong dự án |
| :--- | :--- | :--- |
| `-d <dir>` | Chọn thư mục build | `west build -d build/rak3172 rak3172` |
| `-b <board>` | Ghi đè board (default nằm trong CMakeLists app) | `west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172` |
| `--` | Mọi thứ sau đây truyền thẳng cho CMake | `west build -d build/rak3172 rak3172 -- -DEXTRA_CONF_FILE=debug.conf` |
| `-t <target>` | Chạy target phụ thay vì build bình thường | `west build -d build/rak3172 -t menuconfig` |
| `--pristine` | Xóa sạch cache trước khi configure | xem mục 2.3 |

---

## 3. `west flash` — nạp firmware xuống board

```bash
west flash -d build/rak3172-nucleo
```

- West đọc board của build dir và chạy **runner** tương ứng — mỗi board định nghĩa sẵn cách nạp của nó (ST-LINK/J-Link/pyOCD/bootloader...). Người dùng không cần biết chi tiết probe; chỉ cần driver USB và công cụ nền đúng (Nucleo cần STM32CubeProgrammer CLI trong PATH).
- **Trạng thái thật của dự án (không tô hồng):**
  | Board | Trạng thái nạp |
  | :--- | :--- |
  | NUCLEO-WL55JC1 | Đã nạp + verify end-to-end qua TTN (2026-09-17) |
  | RAK3172 | **Chưa nạp thành công** qua SWD — kết quả Nucleo không thay thế được |
  | RAK11720 | Chưa thử trên board |
- > [!WARNING]
  > Không mass erase và không xóa vùng `storage_partition` của device đã join: mất DevNonce/session là network server sẽ từ chối (Chương 7). Lệnh nạp thường chỉ ghi đúng các vùng flash cần thiết, nhưng các công cụ nạp thủ công (STM32CubeProgrammer, J-Flash) có tùy chọn full-chip erase — tuyệt đối tránh.
- Log "flash success" trên board **chưa chứng minh TTN nhận gói** — phải đối chiếu Live data trên network server.

---

## 4. Console UART — quan sát firmware sống

```bash
ls -l /dev/serial/by-id/                                   # tìm cổng ổn định theo tên thiết bị
picocom -b 115200 /dev/serial/by-id/usb-STMicroelectronics_...    # hoặc: minicom -D /dev/... -b 115200
```

- Thông số chuẩn: **115200 8N1**.
- Thoát picocom: `Ctrl-A` rồi `Ctrl-X`.
- **Mở console trước, reset board sau** nếu muốn bắt trọn boot log — console mở muộn sẽ bỏ sót printk giai đoạn khởi động.
- Phân biệt `printk()` và Logging subsystem: xem Chương 6 (mục 2).

---

## 5. Quy trình chuẩn một vòng làm việc

```mermaid
flowchart LR
    A["Sửa code / prj.conf / overlay"] --> B["west build -d build/&lt;app&gt; &lt;app&gt;"]
    B --> C{"Build OK?"}
    C -- "Lỗi build" --> D["Đọc .config / zephyr.dts / log lỗi<br/>(Chương 6)"]
    D --> A
    C -- "Đạt" --> E["west flash -d build/&lt;app&gt;"]
    E --> F["picocom 115200 8N1 + TTN Live data"]
    F --> G{"Hành vi đúng?"}
    G -- "Lỗi runtime" --> H["Đọc console, errno<br/>(Chương 6 mục 3–4)"]
    H --> A
    G -- "Đúng" --> I["Commit"]
```

Vòng lặp này là nhịp làm việc hàng ngày; mỗi lần lặp chỉ chạm đúng một biến để nguyên nhân dễ truy.

---

## 6. Sự cố build/nạp thường gặp

Bảng tổng hợp từ những lỗi đã gặp thật trong dự án (chi tiết đầy đủ ở [GETTING_STARTED.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/GETTING_STARTED.md) mục 8):

| Triệu chứng | Nguyên nhân | Xử lý |
| :--- | :--- | :--- |
| `bad interpreter: .../.venv/bin/python` | Workspace/venv đã bị dời thư mục (venv không relocatable) | Dựng lại `.venv`, chạy lại `west zephyr-export` |
| `recursive 'source' of 'Kconfig.zephyr'` | West dò module tự động nhận nhầm manifest repository | App phải `set(ZEPHYR_MODULES ...)` tường minh trong CMakeLists (đã có sẵn; đừng xóa) |
| Không tìm thấy board | Sai tên board/qualifier, hoặc đổi board trong build dir cũ | `west boards -n '<regex>'` để tra; tạo `-d` mới cho board mới |
| `west: command not found` | Chưa activate venv hoặc đứng ngoài `firmware/` | `source .venv/bin/activate`; `cd firmware` |
| Sập (MPU fault) sau khi join trên board thật | Stack 1024 quá nhỏ cho AES của `lorawan_join()` | Giữ `CONFIG_MAIN_STACK_SIZE=2048` (rak11720: 4096); thêm code thì tăng, không giảm |
| Server từ chối device sau khi nạp lại | DevNonce/context bị reset do mass erase | Không mass erase; đăng ký lại device nếu đã lỡ |
| TTN báo "Unknown fPort" | Payload test chưa có decoder phía server | Không phải lỗi truyền — xem mốc 2026-09-17 trong SETUP.md |

---

## 7. Tóm tắt chương

- Ba nhóm lệnh: **setup một lần** (`west update`, `west zephyr-export`), **hàng ngày** (`west build`, `west flash`, `west boards`), **điều tra** (`-t menuconfig/rom_report`, đọc `.config`/`zephyr.dts`).
- `west build` = configure (CMake: Devicetree + Kconfig + `build.ninja`) rồi compile (Ninja → `zephyr.elf/.bin/.hex` + báo cáo bộ nhớ).
- Build directory là bộ nhớ đệm: **một board một thư mục**, tái dùng bằng cách chạy lại đúng lệnh, reset bằng `--pristine` khi có nghi ngờ.
- `west flash` chạy runner của board; trạng thái nạp từng board phải được đọc theo bảng thật của dự án, không suy diễn từ board khác.
- Console UART 115200 8N1 mở bằng `picocom`/`minicom`, cổng lấy từ `/dev/serial/by-id/`.

---

## 8. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Vì sao lệnh build của dự án không cần gõ <code>-b rak3172/stm32wle5xx</code> mỗi lần, và khi nào vẫn cần <code>-b</code>?</b></summary>

**Đáp án:**  
Vì board mặc định được đặt ngay trong `CMakeLists.txt` của app bằng `if(NOT BOARD) set(BOARD rak3172/stm32wle5xx)`. Điều kiện `NOT BOARD` đảm bảo giá trị này chỉ áp dụng khi người dùng không chỉ định. `-b` vẫn cần khi build app đó cho board khác, ví dụ demo `west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172` — và phải dùng thư mục `-d` mới vì cache của build dir gắn chặt board.
</details>

<details>
<summary><b>Câu 2: Bạn vừa thêm một dòng vào <code>prj.conf</code> nhưng build xong không thấy tính năng có hiệu lực. Hãy nêu hai nơi kiểm tra trong thư mục build trước khi sửa code.</b></summary>

**Đáp án:**  
(1) `build/&lt;app&gt;/zephyr/.config` — xem `CONFIG_...` mong muốn có thật sự `=y` hay bị phụ thuộc Kconfig chặn (hiện `# CONFIG_... is not set`). (2) `build/&lt;app&gt;/zephyr/zephyr.dts` — nếu vấn đề liên quan phần cứng, kiểm tra node/bí danh đã được merge đúng chưa. Đây là hai tệp chẩn đoán "vàng" (Chương 6).
</details>

<details>
<summary><b>Câu 3: Vì sao tuyệt đối không mass erase chip RAK3172 đã join TTN?</b></summary>

**Đáp án:**  
Mass erase xóa cả vùng `storage_partition` chứa NVM của LoRaWAN (DevNonce, session keys, context). DevNonce mất và quay về giá trị cũ khiến network server từ chối toàn bộ uplink (chống replay). Xử lý khi lỡ tay: đăng ký lại device hoặc làm theo chính sách nonce của server; cách đúng là chủ động không bao giờ full-chip erase.
</details>

<details>
<summary><b>Câu 4: Sau khi <code>west flash</code> báo thành công, cần làm gì để khẳng định bản tin đã đến network server? Vì sao log trên board chưa đủ?</b></summary>

**Đáp án:**  
Mở TTN Live data và đối chiếu FPort/payload. Log trên board chỉ chứng minh radio đã gửi theo MAC layer thành công (đã nhận ACK nếu confirmed) — không chứng minh gateway nhận, không chứng minh server chấp nhận (payload size, MIC, DevNonce, vùng tần). Đây là bài học từ mốc Nucleo 2026-09-17: log `Unconfirmed uplink completed` phải đi kèm payload `dGVzdA==` trên TTN Live data mới tính là end-to-end.
</details>

---

## 9. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [West commands — build, flash](https://docs.zephyrproject.org/4.4.0/develop/west/build-flash-debug.html)
- [Application development — build system](https://docs.zephyrproject.org/4.4.0/develop/application/index.html)
- [Flashing and debugging — runners](https://docs.zephyrproject.org/4.4.0/develop/flash-debug/index.html)
- [Kconfig — menuconfig / report targets](https://docs.zephyrproject.org/4.4.0/build/kconfig/menuconfig.html)

---

| [← Chương 7: Áp dụng vào project](07_ap_dung_vao_project.md) | [Mục lục tổng quan](README.md) |
| :--- | :---: |
