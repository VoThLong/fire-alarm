# Chương 7: Áp dụng vào project (RAK3172 & RAK11720)

> **Mục tiêu học tập:**
> - Hiểu cặn kẽ và tự đọc được toàn bộ mã nguồn của hai ứng dụng trong repository: `rak3172/` (RAK3172 & Nucleo) và `rak11720/` (RAK11720).
> - Phân tích sự khác biệt về mặt kiến trúc giữa hai cách tiếp cận ngăn xếp LoRaWAN: sử dụng subsystem của Zephyr (`LoRaMac-node`) so với gọi trực tiếp thư viện Semtech (`LoRa Basics Modem - LBM`).
> - Nắm rõ cơ chế lưu trữ bền vững (NVS & Settings) để bảo vệ số thứ tự gói tin (DevNonce) qua các lần ngắt nguồn.
> - Hiểu rõ cơ chế khởi tạo số ngẫu nhiên an toàn (Entropy & PRNG ChaCha20) từ chip vô tuyến SX1262.
> - Nắm bắt chính xác trạng thái kiểm chứng thực tế của dự án và danh mục các chủ đề nâng cao cần tiếp tục nghiên cứu.
>
> **Kiến thức cần có:**
> - Toàn bộ kiến thức nền tảng từ [Chương 1](01_zephyr_la_gi.md) đến [Chương 6](06_quan_sat_va_tim_loi.md).
> - Khái niệm cơ bản về kích hoạt mạng LoRaWAN (OTAA: DevEUI, JoinEUI, AppKey, DevNonce).

---

## 1. Bức tranh toàn cảnh: So sánh hai ứng dụng trong Repository

Repository này được thiết kế để đánh giá hai hướng giải pháp phần cứng và ngăn xếp LoRaWAN khác nhau cho bài toán báo cháy:

```mermaid
graph TD
    subgraph App1 ["Ứng dụng 1: rak3172/ (RAK3172 & NUCLEO-WL55JC1)"]
        A_Code["rak3172/src/main.c<br/>(Gọi API zephyr/lorawan/lorawan.h)"]
        A_Subsys["Zephyr LoRaWAN Subsystem<br/>(CONFIG_LORAWAN=y)"]
        A_Backend["Semtech LoRaMac-node Backend<br/>(CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y)"]
        A_Driver["STM32WL Sub-GHz Radio Driver"]
        A_HW["SoC STM32WLE5CC / STM32WL55JC<br/>(MCU Arm Cortex-M4 + Radio tích hợp trong 1 chip)"]

        A_Code --> A_Subsys
        A_Subsys --> A_Backend
        A_Backend --> A_Driver
        A_Driver --> A_HW
    end

    subgraph App2 ["Ứng dụng 2: rak11720/ (RAK11720)"]
        B_Code["rak11720/src/main.c<br/>(Gọi trực tiếp smtc_modem_api.h)"]
        B_LBM["Semtech LoRa Basics Modem (LBM v4.9.0 Core)<br/>(add_subdirectory modules/lib/lora-basics-modem)"]
        B_Port["Porting Layer tự xây dựng:<br/>• storage_port.c (NVS context)<br/>• random_port.c (SX1262 RNG + ChaCha20)<br/>• main.c (__wrap_smtc_modem_hal_user_lbm_irq)"]
        B_Driver["SX1262 SPI Driver"]
        B_HW["Ambiq Apollo3 Blue MCU + Semtech SX1262 Ngoài<br/>(Kết nối qua bus SPI và các chân GPIO Reset/DIO1)"]

        B_Code --> B_LBM
        B_LBM --> B_Port
        B_Port --> B_Driver
        B_Driver --> B_HW
    end
```

### Bảng so sánh chi tiết giữa hai ứng dụng

| Tiêu chí | Ứng dụng `rak3172/` | Ứng dụng `rak11720/` |
| :--- | :--- | :--- |
| **Bo mạch mục tiêu** | `rak3172/stm32wle5xx` (chính) & `nucleo_wl55jc/stm32wl55xx` (demo) | `rak11720/apollo3_blue` |
| **Kiến trúc phần cứng** | SoC tích hợp (Single-die SoC STM32WL). | Vi điều khiển Ambiq Apollo3 Blue + chip RF SX1262 rời qua SPI. |
| **Ngăn xếp LoRaWAN** | **Semtech LoRaMac-node** qua Zephyr LoRaWAN API. | **Semtech LoRa Basics Modem (LBM v4.9.0)** trực tiếp. |
| **Giao diện lập trình** | Chuẩn Zephyr: `#include <zephyr/lorawan/lorawan.h>`. | Chuẩn Semtech: `#include <smtc_modem_api.h>`. |
| **Hệ thống con Zephyr LoRaWAN** | **BẬT** (`CONFIG_LORAWAN=y`). | **TẮT** (vì Zephyr 4.4.0 chưa có backend LBM cho subsystem này). |
| **Phân vùng lưu trữ (NVS)** | Quản lý bởi subsystem **Settings** (`CONFIG_SETTINGS_NVS=y`). | Quản lý trực tiếp bằng **NVS API** qua hàm wrap HAL (`storage_port.c`). |
| **Khởi tạo số ngẫu nhiên** | Tận dụng driver RNG của phần cứng STM32WL. | Lấy entropy ban đầu từ RF noise của SX1262, mở rộng qua ChaCha20 (`random_port.c`). |
| **Trạng thái kiểm chứng** | **Nucleo đã xác nhận phần cứng và TTN**; RAK3172 đã build thành công. | **Mới chỉ kiểm chứng biên dịch thành công (Build passes)**. |

---

## 2. Giải phẫu ứng dụng `rak3172/` (RAK3172 & Nucleo-WL55JC1)

Ứng dụng [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c) là một ví dụ mẫu mực về cách xây dựng ứng dụng LoRaWAN chuẩn Zephyr.

### 2.1. Cấu hình biên dịch và Tần số khu vực (`CMakeLists.txt` & `prj.conf`)
- Trong [rak3172/CMakeLists.txt](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/CMakeLists.txt#L22-L24), ứng dụng áp dụng định nghĩa tiền xử lý cho toàn bộ thư viện LoRaMac-node:
  ```cmake
  zephyr_compile_definitions(
      REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2
  )
  ```
  *Ý nghĩa kỹ thuật:* Khu vực châu Á dùng băng tần AS923. Mặc định upstream cấu hình Nhóm 1 (AS923-1: 923.2 & 923.4 MHz). Trạm Gateway thực tế của dự án được cấu hình Nhóm 2 (**AS923-2: 921.4 & 921.6 MHz**). Định nghĩa này buộc LoRaMac-node chọn đúng kênh mặc định của nhóm 2.
- Trong [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf), cấu hình kích hoạt:
  ```ini
  CONFIG_LORA=y
  CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y
  CONFIG_LORAWAN=y
  CONFIG_LORAWAN_REGION_AS923=y
  CONFIG_MAIN_STACK_SIZE=2048
  CONFIG_SETTINGS=y
  CONFIG_SETTINGS_NVS=y
  CONFIG_LORAWAN_NVM_SETTINGS=y
  ```

### 2.2. Phân tích từng dòng mã nguồn trong `rak3172/src/main.c`

1. **Khóa bảo mật cá nhân (dòng 6–17):**
   ```c
   #include "../local/lorawan_credentials.h"
   static uint8_t dev_eui[] = LORAWAN_DEV_EUI;
   static uint8_t join_eui[] = LORAWAN_JOIN_EUI;
   static uint8_t app_key[] = LORAWAN_APP_KEY;

   BUILD_ASSERT(sizeof(dev_eui) == 8, "DevEUI requires 8 bytes");
   BUILD_ASSERT(sizeof(join_eui) == 8, "JoinEUI requires 8 bytes");
   BUILD_ASSERT(sizeof(app_key) == 16, "AppKey requires 16 bytes");
   BUILD_ASSERT(IS_ENABLED(CONFIG_LORAWAN_NVM_SETTINGS), "Persistent LoRaWAN NVM required");
   ```
   *Điểm sáng kiến trúc:* Macro `BUILD_ASSERT` kiểm tra ngay tại thời điểm biên dịch (compile-time). Nếu người lập trình nhập thiếu byte trong file khóa, trình biên dịch sẽ từ chối build ngay lập tức, tránh lỗi chạy sai khó phát hiện.
2. **Kiểm tra phần cứng radio (dòng 25–33):**
   ```c
   const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));
   if (!device_is_ready(radio)) {
       printk("ERROR: radio not ready\n");
       return 0;
   }
   ```
3. **Khởi tạo phân vùng lưu trữ NVS (dòng 35–40):**
   ```c
   ret = settings_subsys_init();
   ```
   Hàm này nạp các giá trị đã lưu trong bộ nhớ Flash (như DevNonce của lần chạy trước).
4. **Khởi động ngăn xếp LoRaWAN và kích hoạt OTAA (dòng 43–80):**
   ```c
   ret = lorawan_set_region(LORAWAN_REGION_AS923);
   ret = lorawan_start();
   ret = lorawan_set_class(LORAWAN_CLASS_A);

   struct lorawan_join_config join_cfg = {
       .mode = LORAWAN_ACT_OTAA,
       .dev_eui = dev_eui,
       .otaa = {
           .join_eui = join_eui,
           .app_key = app_key,
           .nwk_key = app_key, /* Theo chuẩn LoRaWAN 1.0.4 */
       },
   };
   ret = lorawan_join(&join_cfg);
   ```
   Hàm `lorawan_join()` sẽ phát gói tin `Join-Request` lên không trung, sau đó mở cửa sổ nhận tín hiệu để chờ gói tin `Join-Accept` từ The Things Network (TTN).
5. **Gửi bản tin thử nghiệm (dòng 82–91):**
   ```c
   uint8_t payload[] = { 't', 'e', 's', 't' };
   ret = lorawan_send(2, payload, sizeof(payload), LORAWAN_MSG_UNCONFIRMED);
   ```
   Gửi 4 byte mã ASCII của chữ `test` (dạng hex: `74657374`) lên cổng ứng dụng FPort 2 ở chế độ Unconfirmed (không yêu cầu Gateway phản hồi xác nhận, giúp tiết kiệm tối đa thời gian phát sóng).

---

## 3. Giải phẫu ứng dụng `rak11720/` (RAK11720 & LoRa Basics Modem)

Ứng dụng `rak11720/` thể hiện kỹ thuật tích hợp nâng cao: đưa một thư viện độc lập của Semtech vào hệ sinh thái Zephyr và tự viết các tầng giao tiếp (porting layers).

### 3.1. Kỹ thuật Function Wrapping trong Linker (`CMakeLists.txt`)
Trong [rak11720/CMakeLists.txt](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/CMakeLists.txt#L33-L37), ta thấy cú pháp:
```cmake
zephyr_link_libraries(
  -Wl,--wrap=smtc_modem_hal_context_restore
  -Wl,--wrap=smtc_modem_hal_context_store
  -Wl,--wrap=smtc_modem_hal_user_lbm_irq
)
```
*Nguyên lý hoạt động:* Tùy chọn `--wrap` của trình liên kết GNU GCC cho phép ta thay thế hàm gốc của thư viện Semtech bằng hàm của riêng mình (có tiền tố `__wrap_`). Nhờ đó, ta chuyển hướng toàn bộ việc lưu trữ dữ liệu của modem sang driver NVS của Zephyr mà không cần sửa một dòng mã nguồn nào trong thư viện gốc của hãng!

### 3.2. Tầng lưu trữ bối cảnh Modem: `storage_port.c`
Trong [rak11720/src/storage_port.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/storage_port.c):
- Hàm `storage_port_init()` truy xuất trực tiếp phân vùng Flash `storage_partition` định nghĩa trong Devicetree của bo mạch:
  ```c
  fs.flash_device = PARTITION_DEVICE(storage_partition);
  fs.offset = PARTITION_OFFSET(storage_partition);
  fs.sector_size = page.size;
  fs.sector_count = PARTITION_SIZE(storage_partition) / page.size;
  rc = nvs_mount(&fs);
  ```
- Hai hàm bọc `__wrap_smtc_modem_hal_context_store()` và `__wrap_smtc_modem_hal_context_restore()` sử dụng `nvs_write()` và `nvs_read()` để ghi/đọc trạng thái phiên mạng của modem.

### 3.3. Tầng tạo số ngẫu nhiên an toàn: `random_port.c`
Mạng LoRaWAN bắt buộc phải có nguồn sinh số ngẫu nhiên thực sự (True Random Number Generator - TRNG) để tạo giá trị `DevNonce` không bao giờ trùng lặp khi gửi yêu cầu join.  
Tuy nhiên, vi điều khiển Apollo3 Blue không có sẵn bộ TRNG mạnh mẽ. Giải pháp được lập trình viên triển khai trong [rak11720/src/random_port.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/random_port.c):
1. **Lấy hạt giống (Seed) từ chip SX1262:** Trước khi khởi động modem, hàm `random_port_init()` bật bộ thu của chip SX1262 để đo nhiễu nhiệt vô tuyến tự nhiên từ không gian xung quanh (`sx126x_get_random_numbers()`).
2. **Khuếch đại qua thuật toán mật mã ChaCha20:** Toàn bộ nhiễu ngẫu nhiên này được dùng làm hạt giống (seed) cho thuật toán sinh số giả ngẫu nhiên dòng (stream cipher PRNG) ChaCha20.
3. **Tránh nghẽn radio:** Các lần xin số ngẫu nhiên tiếp theo của hệ thống được tính toán thuần túy bằng toán học thông qua hàm `z_impl_sys_rand_get()` mà không cần làm phiền chip radio nữa.

---

## 4. Minh chứng thực nghiệm và Trạng thái kiểm chứng dự án

Để bảo đảm tính trung thực khoa học, dự án phân định rạch ròi 3 mức độ xác nhận kỹ thuật:

```mermaid
graph TD
    classDef verified fill:#d4edda,stroke:#28a745,stroke-width:2px;
    classDef buildOnly fill:#fff3cd,stroke:#ffc107,stroke-width:2px;
    classDef inDesign fill:#f8d7da,stroke:#dc3545,stroke-width:2px;

    V1["NUCLEO-WL55JC1 (rak3172/)<br/>• Flash & UART boot: ĐẠT<br/>• Settings/NVS init: ĐẠT<br/>• OTAA Join TTN: ĐẠT<br/>• Uplink FPort 2 ('test'): ĐẠT TRÊN TTN LIVE DATA"]:::verified

    B1["RAK3172 (rak3172/)<br/>• Build target rak3172/stm32wle5xx: ĐẠT<br/>• Flash: 15.844 B / RAM: 4.352 B<br/>• Flash thực tế qua SWD/HydraBus: CHƯA NẠP ĐƯỢC"]:::buildOnly

    B2["RAK11720 (rak11720/)<br/>• Build CMake + Ninja: ĐẠT<br/>• Liên kết LBM + porting layer: ĐẠT<br/>• Nạp & kiểm chứng sóng SX1262 trên mạch: CHƯA KIỂM CHỨNG"]:::buildOnly

    D1["Mạch cảm biến & Còi báo cháy<br/>• Overlay DTS khai báo chân: MỚI CÓ GHI CHÚ CHỜ PHẦN CỨNG<br/>• Logic ngắt cảm biến / bật còi: THIẾT KẾ DỰ KIẾN"]:::inDesign

    D2["Bảo toàn DevNonce qua ngắt nguồn đột ngột<br/>• NVS partition: Đã bật<br/>• Thử nghiệm đo đạc thực tế sau mất điện: CHƯA ĐỐI CHIẾU"]:::inDesign
```

### Chi tiết bản ghi kiểm chứng thành công trên NUCLEO-WL55JC1 (2026-09-17)
- **Tần số phát:** 921.600.000 Hz (Kênh mặc định AS923 Group 2).
- **Hệ số trải phổ & Băng thông:** Spreading Factor 10 (SF10) / Bandwidth 125 kHz.
- **Chỉ số sóng đo tại Gateway:** RSSI -24 dBm, SNR 9 dB.
- **Bản tin ghi nhận trên TTN Live Data:** Frame Counter FCnt = 1, FPort = 2, Payload base64 = `dGVzdA==` (giải mã ASCII: `test`).

---

## 5. Tóm tắt chương

- **Ứng dụng `rak3172/`** sử dụng kiến trúc chuẩn của Zephyr: kết hợp subsystem `lorawan` với backend `LoRaMac-node`, cấu hình kênh tần số AS923-2 thông qua `zephyr_compile_definitions` trong `CMakeLists.txt`.
- **Ứng dụng `rak11720/`** gọi trực tiếp thư viện Semtech LoRa Basics Modem (LBM), tận dụng tính năng linker wrapping (`--wrap`) để nối tầng lưu trữ với Zephyr NVS và thuật toán ChaCha20 để tạo số ngẫu nhiên an toàn.
- Cả hai ứng dụng đều bảo mật khóa qua tệp bị gitignore `lorawan_credentials.h` và sử dụng `BUILD_ASSERT` để khóa cứng lỗi thiếu byte ngay từ lúc biên dịch.
- **Trạng thái thực tế:** Chỉ có bo demo NUCLEO-WL55JC1 là đã được kiểm chứng end-to-end trên phần cứng và gửi thành công dữ liệu tới TTN; hai cấu hình còn lại trên module RAK đang dừng ở mức biên dịch thành công; phần cứng cảm biến và còi báo cháy đang ở giai đoạn thiết kế chờ sơ đồ mạch.

---

## 6. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Tại sao trong ứng dụng `rak11720/prj.conf`, cấu hình `CONFIG_LORAWAN` của Zephyr lại bắt buộc phải TẮT?</b></summary>

**Đáp án:**  
Bởi vì trong phiên bản Zephyr 4.4.0, hệ thống con LoRaWAN cấp cao (`CONFIG_LORAWAN`) chỉ hỗ trợ backend là thư viện LoRaMac-node truyền thống, chưa có backend tích hợp cho thư viện LoRa Basics Modem (LBM). Do đó, ứng dụng `rak11720` phải tắt subsystem này để tránh xung đột mã nguồn và gọi trực tiếp các API của Semtech LBM (`smtc_modem_*`).
</details>

<details>
<summary><b>Câu 2: Cơ chế Linker Wrap (`-Wl,--wrap=...`) trong `rak11720/CMakeLists.txt` giải quyết vấn đề kỹ thuật nào?</b></summary>

**Đáp án:**  
Cơ chế này cho phép thay thế các lời gọi hàm HAL gốc của thư viện Semtech LBM (vốn là các hàm rỗng hoặc chưa hoàn thiện trong Zephyr 4.4.0) bằng các hàm bọc do dự án tự viết (`__wrap_smtc_modem_hal_context_store`, `restore`, `user_lbm_irq`). Nhờ vậy, modem có thể lưu trữ trạng thái vào NVS Flash và đồng bộ ngắt qua Semaphore của Zephyr mà không cần can thiệp chỉnh sửa mã nguồn gốc của thư viện Semtech.
</details>

<details>
<summary><b>Câu 3: Mục đích của việc khởi tạo thuật toán PRNG ChaCha20 trong `rak11720/src/random_port.c` là gì? Tại sao không gọi trực tiếp chip SX1262 mỗi khi cần số ngẫu nhiên?</b></summary>

**Đáp án:**  
Việc đọc số ngẫu nhiên từ chip SX1262 đòi hỏi phải chuyển chip sang chế độ thu LoRa để đo nhiễu nhiệt RF qua lệnh SPI. Khi modem đang vận hành, việc chiếm quyền điều khiển radio liên tục sẽ gây gián đoạn chu trình truyền nhận sóng vô tuyến. Giải pháp ở đây là chỉ đọc chip radio đúng một lần lúc khởi động để lấy hạt giống (seed) ngẫu nhiên thực sự, sau đó dùng thuật toán mật mã ChaCha20 để sinh ra dòng số ngẫu nhiên tiếp theo trên CPU mà không làm ảnh hưởng đến chip radio.
</details>

<details>
<summary><b>Câu 4: Khi kiểm tra kết quả gửi gói tin lên The Things Network (TTN), console hiển thị cảnh báo từ Payload Decoder: "Unknown fPort or Payload length". Đây có phải là lỗi truyền sóng vô tuyến không?</b></summary>

**Đáp án:**  
**Không phải lỗi truyền sóng.** Cảnh báo này chỉ xuất phát từ bộ giải mã (Payload Formatter/Decoder Javascript) trên máy chủ TTN không nhận diện được chuỗi 4 byte ASCII `test`. Việc bản tin xuất hiện trên TTN Live Data với đúng tần số 921.6 MHz, SF10 và thông số RSSI/SNR tốt đã chứng minh liên kết vô tuyến và giao thức LoRaWAN từ vi điều khiển lên Gateway hoàn toàn thành công.
</details>

---

## 7. Các chủ đề học tập chuyên sâu tiếp theo (Advanced Topics)

Sau khi đã nắm vững toàn bộ kiến thức đại cương trong 7 chương, người học được khuyến nghị tiếp tục nghiên cứu các chuyên đề chuyên sâu sau để hoàn thiện dự án:

1. **Chuyên đề 1: Đấu nối phần cứng Cảm biến Khói/Nhiệt và Còi báo cháy**
   - Lựa chọn cảm biến nồng độ khí/khói (giao tiếp Analog ADC hoặc I2C/SPI).
   - Thiết kế mạch điều khiển MOSFET kích hoạt còi chip công suất lớn (Buzzer 5V/12V) có cách ly quang.
   - Viết tệp hoàn chỉnh cho `rak3172/boards/rak3172.overlay` khai báo các node `sensors` và `buzzer_gpio`.
2. **Chuyên đề 2: Viết Trình điều khiển Thiết bị tùy biến (Custom Out-of-tree Driver)**
   - Tạo driver tuân thủ chuẩn `sensor_driver_api` của Zephyr cho cảm biến chuyên dụng.
   - Viết tệp Devicetree Binding dạng YAML (`dts/bindings/sensor/...yaml`) để hợp thức hóa thuộc tính node.
3. **Chuyên đề 3: Kiểm thử Đơn vị tự động với Zephyr Ztest**
   - Viết các ca kiểm thử đơn vị (Unit Tests) sử dụng bộ khung **Ztest** của Zephyr.
   - Chạy mô phỏng kiểm thử logic xử lý báo cháy trên máy tính x86 (chạy target `qemu_cortex_m3` hoặc `native_sim`) mà không cần nạp vào bo mạch thật.
4. **Chuyên đề 4: Tối ưu hóa Năng lượng Tiêu thụ (Low-Power & Sleep Modes)**
   - Cấu hình subsystem `CONFIG_PM=y` (Power Management).
   - Đo dòng điện thực tế ở chế độ ngủ (Standby/Stop Mode) của vi điều khiển, đảm bảo tuổi thọ pin thiết bị đạt từ 3 đến 5 năm.
5. **Chuyên đề 5: Chẩn đoán mạch nạp SWD cho RAK3172 bằng HydraBus và pyOCD**
   - Giải quyết triệt để vấn đề kết nối nạp phần cứng cho RAK3172 thông qua giao tiếp SWD (SWDIO, SWCLK, NRST).

---

## 8. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [Zephyr LoRaWAN API Documentation](https://docs.zephyrproject.org/4.4.0/connectivity/networking/api/lorawan.html)
- [Non-Volatile Storage (NVS) Subsystem](https://docs.zephyrproject.org/4.4.0/services/storage/nvs/nvs.html)
- [Settings Subsystem](https://docs.zephyrproject.org/4.4.0/services/settings/index.html)
- [Semtech LoRa Basics Modem Repository & Documentation](https://github.com/Lora-net/SWL2001)

---

| [← Chương 6: Quan sát và tìm lỗi](06_quan_sat_va_tim_loi.md) | [Mục lục tổng quan](README.md) | [Chương 8: Vòng đời Build — Flash — Console →](08_build_flash_console.md) |
| :--- | :---: | ---: |
