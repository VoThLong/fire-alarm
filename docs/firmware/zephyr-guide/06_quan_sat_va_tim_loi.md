# Chương 6: Quan sát và tìm lỗi (Debugging & Diagnostics)

> **Mục tiêu học tập:**
> - Biết cách đọc và phân tích bảng báo cáo tiêu thụ bộ nhớ (RAM/Flash) trong kết quả biên dịch (Build Output).
> - Phân biệt được sự khác nhau giữa việc in trực tiếp qua `printk()` và sử dụng hệ thống ghi nhật ký chuẩn (Zephyr Logging Subsystem).
> - Hiểu quy ước trả về mã lỗi số âm theo chuẩn POSIX errno trong Zephyr và cách tra cứu các mã lỗi phổ biến (`-ENODEV`, `-EINVAL`, `-EIO`, `-ENOSPC`).
> - Nắm vững kinh nghiệm chẩn đoán và khắc phục các lỗi điển hình đã xảy ra trong dự án (MPU Fault do tràn stack, lỗi lồng Kconfig).
> - Áp dụng thành thạo quy trình 5 bước chẩn đoán từ lúc nạp firmware đến khi hệ thống vận hành ổn định.
>
> **Kiến thức cần có:**
> - Sử dụng phần mềm mở cổng nối tiếp Serial Terminal trên máy tính (như `minicom`, `picocom`, `screen` hoặc Monitor tích hợp của VS Code / CLion).
> - Khái niệm mã lỗi số âm trong ngôn ngữ C (`errno.h`).

---

## 1. Phân tích kết quả Build Output và Dung lượng bộ nhớ

Khi kết thúc quá trình biên dịch bằng West, Zephyr sẽ tự động chạy công cụ tính toán dung lượng (`ninja rom_report` / `ram_report`) và in ra bảng tổng kết bộ nhớ:

```text
Memory region         Used Size  Region Size  %age Used
           FLASH:       55628 B       256 KB     21.22%
             RAM:       11008 B        64 KB     16.80%
        IDT_LIST:           0 B         2 KB      0.00%
```

### 1.1. Các chỉ số thực tế được ghi nhận trong dự án

Dựa trên các mốc đo lường kỹ thuật trong [README.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/README.md) và [docs/firmware/SETUP.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/SETUP.md):

1. **Bản scaffold tối thiểu (chưa có LoRaWAN) cho bo RAK3172 (`rak3172/stm32wle5xx`):**
   - **Flash:** 15.844 byte (~6% dung lượng 256 KB của chip STM32WLE5CC).
   - **RAM:** 4.352 byte (~6.6% dung lượng 64 KB).
2. **Bản đầy đủ có LoRaWAN, Settings, NVS trên bo NUCLEO-WL55JC1:**
   - **Flash:** 55.628 byte (~21.2% trên 256 KB).
   - **RAM:** 11.008 byte (~17.2% trên 64 KB).

> [!NOTE]
> Bộ nhớ RAM 11.008 byte bao gồm:
> - Vùng nhớ tĩnh của Kernel và Driver: ~4 KB.
> - Main Thread Stack: 2.048 byte (`CONFIG_MAIN_STACK_SIZE=2048`).
> - System Workqueue Stack: 2.048 byte (`CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048`).
> - Bộ nhớ đệm phân vùng NVS và bộ đệm truyền nhận gói tin LoRaWAN: ~2.5 KB.

### 1.2. Hai tệp chẩn đoán "vàng" trong thư mục Build

Nếu hệ thống biên dịch không như ý muốn, hãy mở ngay hai tệp này trong thư mục build (ví dụ `firmware/build/rak3172/zephyr/`):
1. **`zephyr/.config`:** Liệt kê toàn bộ các biểu tượng Kconfig đã được kích hoạt. Hãy dùng công cụ tìm kiếm xem các tính năng bạn muốn bật có thực sự mang giá trị `=y` hay không.
2. **`zephyr/zephyr.dts`:** Bản đồ phần cứng tổng hợp cuối cùng. Bạn có thể kiểm tra chính xác xem chân GPIO, xung nhịp Clock, hoặc bí danh `lora0` có được gán đúng địa chỉ vật lý không.

---

## 2. Quan sát hệ thống qua UART Console và Logging

### 2.1. In cơ bản qua `printk()`

`printk()` là hàm in định dạng chuỗi đơn giản của Zephyr (tương tự như `printf()` trong C chuẩn nhưng được viết rút gọn để không phụ thuộc vào thư viện `libc` nặng nề).

- **Đặc điểm:** Hoạt động đồng bộ, gửi từng ký tự thẳng ra thanh ghi truyền của UART điều khiển (polling mode).
- **Ưu điểm:** Cực kỳ nhẹ, sử dụng được ngay cả khi kernel chưa khởi tạo xong hoặc khi hệ thống gặp lỗi nghiêm trọng (Panic).
- **Ứng dụng trong dự án:** Cả hai ứng dụng [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L1) và [rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c#L4) đều bật `CONFIG_PRINTK=y` và dùng `printk()` để xuất các thông báo trạng thái khởi động ra màn hình terminal nối tiếp (tốc độ chuẩn: **115200 baud, 8 data bits, no parity, 1 stop bit - 115200 8N1**).

### 2.2. Hệ thống ghi nhật ký chuyên nghiệp: Zephyr Logging Subsystem

Khi dự án bước vào giai đoạn hoàn thiện, việc dùng `printk()` rải rác trong code sẽ làm chậm hệ thống và làm rối màn hình console. Zephyr cung cấp **Logging Subsystem** (`CONFIG_LOG=y`):

```c
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(fire_alarm, LOG_LEVEL_INF);

void process_sensor(void) {
    LOG_DBG("Đọc giá trị cảm biến thô: %d", raw_val);
    LOG_INF("Trạng thái phòng an toàn");
    LOG_WRN("Nồng độ khói tăng nhẹ: %d ppm", raw_val);
    LOG_ERR("HỎA HOẠN! Kích hoạt còi báo động khẩn cấp!");
}
```

**Các ưu điểm vượt trội của Logging Subsystem:**
1. **In bất đồng bộ (Deferred Logging):** Hàm `LOG_INF()` chỉ đóng gói con trỏ chuỗi và tham số vào một bộ đệm vòng trong RAM rồi thoát ngay lập tức trong vài chục chu kỳ máy. Một luồng nền có độ ưu tiên thấp sẽ chịu trách nhiệm đẩy dữ liệu ra UART khi CPU rảnh rỗi. Điều này giúp code không bị méo mó về mặt thời gian thực!
2. **Lọc log theo mô-đun và mức độ:** Bạn có thể bật log chi tiết mức `LOG_LEVEL_DBG` cho riêng driver cảm biến, trong khi giữ mức `LOG_LEVEL_ERR` cho ngăn xếp mạng LoRaWAN để không bị tràn màn hình.

> [!TIP]
> **Kinh nghiệm chọn cổng Serial trên máy tính Linux:**  
> Theo [docs/firmware/GETTING_STARTED.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/GETTING_STARTED.md#L143), không nên mặc định thiết bị nạp luôn xuất hiện ở `/dev/ttyACM0` (nếu cắm nhiều bo mạch, tên cổng sẽ bị hoán đổi ngẫu nhiên). Hãy dùng đường dẫn cố định theo định danh phần cứng:  
> `/dev/serial/by-id/usb-STMicroelectronics_ST-LINK_...`

---

## 3. Hệ thống mã lỗi chuẩn POSIX errno trong Zephyr

Khác với lập trình Windows hay một số RTOS dùng mã lỗi kiểu enum riêng, **Zephyr sử dụng chuẩn mã lỗi số nguyên có dấu của POSIX (POSIX error numbers)** định nghĩa trong `<errno.h>`.

### 3.1. Quy ước trả về hàm

Trong Zephyr, hầu hết các hàm gọi hệ thống hoặc driver đều trả về một số nguyên `int`:
- **Giá trị $\ge 0$:** Thực hiện thành công (hoặc trả về số byte xử lý được).
- **Giá trị $< 0$:** Thực hiện thất bại! Giá trị âm chính là **`-errno`**.

Xem cách xử lý chuẩn mực trong [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L35-L40):
```c
ret = settings_subsys_init();
if (ret < 0) {
    /* In mã lỗi âm ra màn hình để chẩn đoán nguyên nhân */
    printk("ERROR: Settings/NVS init: %d\n", ret);
    return 0;
}
```

### 3.2. Bảng mã lỗi thường gặp nhất trong dự án

| Tên mã lỗi | Giá trị số | Ý nghĩa | Ngữ cảnh xuất hiện thực tế trong dự án |
| :--- | :---: | :--- | :--- |
| **`0`** | `0` | **Thành công (OK)** | Khởi tạo driver hoặc join mạng thành công. |
| **`-ENOENT`** | `-2` | **No such file or directory** | Khi đọc NVS bằng `nvs_read()` nhưng khóa (key) chưa từng được ghi bao giờ ([rak11720/src/storage_port.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/storage_port.c#L62)). |
| **`-EIO`** | `-5` | **Input/Output error** | Lỗi phần cứng vật lý: Chip vô tuyến SX1262 không phản hồi lệnh SPI, hoặc bus I2C bị đứt dây SDA/SCL. |
| **`-EBUSY`** | `-16` | **Device or resource busy** | Chip radio đang bận phát sóng gói tin trước đó, chưa thể nhận gói tin mới. |
| **`-ENODEV`** | `-19` | **No such device** | Gọi hàm `DEVICE_DT_GET()` nhưng thiết bị không có trong Devicetree hoặc driver chưa được khởi tạo. |
| **`-EINVAL`** | `-22` | **Invalid argument** | Tham số truyền vào sai: ví dụ truyền kích thước DevEUI khác 8 byte, hoặc cấu hình phân vùng NVS không chia hết cho kích thước sector. |
| **`-ENOSPC`** | `-28` | **No space left on device** | Bộ nhớ Flash/NVS bị đầy không thể lưu thêm context của modem ([storage_port.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/storage_port.c#L34)). |
| **`-ETIMEDOUT`** | `-116` | **Connection timed out** | Hết thời gian chờ: Phát lệnh OTAA join nhưng trạm Gateway/TTN không trả lời bản tin Join-Accept. |

---

## 4. Các lỗi kinh điển và quy trình chẩn đoán thực tế từ Repository

### 4.1. Lỗi tràn ngăn xếp gây sập phần cứng (MPU Fault / Stack Overflow)
- **Hiện tượng:** Ứng dụng khởi động bình thường, in log qua UART tốt, nhưng ngay khi gọi hàm mã hóa hoặc tham gia mạng LoRaWAN thì vi điều khiển bị treo cứng, in ra màn hình thông báo:
  `***** USAGE FAULT *****` hoặc `***** MPU FAULT: Data Access Violation *****`
- **Nguyên nhân:** Biến cục bộ trong các hàm mã hóa LoRaWAN vượt quá giới hạn 1024 byte của ngăn xếp. Cơ chế phần cứng MPU của chip ARM Cortex-M phát hiện việc ghi lấn sang vùng nhớ khác và ngắt khẩn cấp để bảo vệ hệ thống.
- **Biện pháp xử lý:** Tăng kích thước ngăn xếp trong [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf#L11) lên:
  `CONFIG_MAIN_STACK_SIZE=2048`

### 4.2. Lỗi `device_is_ready()` trả về `false`
- **Hiện tượng:** Ứng dụng in dòng chữ `ERROR: radio not ready` và dừng lại.
- **Nguyên nhân:**
  1. Thiếu nguồn cấp hoặc chân Reset phần cứng của chip vô tuyến bị kéo xuống mức LOW.
  2. Tần số xung nhịp bus SPI/I2C trong Devicetree đặt quá cao vượt quá khả năng của ngoại vi.
  3. Quên bật chân cấp nguồn cho module (một số bo mạch IoT có chân GPIO riêng để cấp nguồn cho chip radio/cảm biến).

### 4.3. Lỗi vòng lặp Kconfig lồng nhau khi manifest đặt ở thư mục gốc
- **Hiện tượng:** Khi gõ lệnh `west build`, hệ thống báo lỗi xung đột Kconfig lặp vô tận liên quan đến tên thư mục project.
- **Nguyên nhân:** Do file `west.yml` đặt tại thư mục gốc, hệ thống dò tìm module tự động của Zephyr nhận nhầm chính project là một module.
- **Biện pháp xử lý:** Truyền danh sách module tường minh qua biến `-DZEPHYR_MODULES` như đã ghi nhận trong [comment ZEPHYR_MODULES trong CMakeLists.txt của app](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/CMakeLists.txt).

---

## 5. Quy trình 5 bước chẩn đoán sự cố cho người mới bắt đầu

Khi gặp sự cố hệ thống không chạy, hãy thực hiện tuần tự theo sơ đồ sau:

```mermaid
flowchart TD
    Step1["BƯỚC 1: Kiểm tra kết quả Biên dịch (Compiler / Linker)<br/>• Có lỗi cú pháp C không?<br/>• Có lỗi thiếu hàm (undefined reference) do thiếu Kconfig không?"]
    Step1 -- "Build thành công" --> Step2["BƯỚC 2: Kiểm tra cấu hình thực tế trong thư mục Build<br/>• Kiểm tra build/zephyr/.config: Tùy chọn Kconfig đã bật chưa?<br/>• Kiểm tra build/zephyr/zephyr.dts: Chân pinout/alias đúng chưa?"]
    Step2 -- "Cấu hình chuẩn xác" --> Step3["BƯỚC 3: Nạp chip và kiểm tra nguồn / Kết nối phần cứng<br/>• Kiểm tra nguồn 3.3V ổn định, cáp USB truyền data tốt.<br/>• Mở UART Console 115200 8N1 trước khi nhả chân Reset."]
    Step3 -- "Có tín hiệu UART" --> Step4["BƯỚC 4: Kiểm tra mã lỗi trả về tại từng bước khởi tạo<br/>• radio device_is_ready() có trả về true không?<br/>• settings_subsys_init() trả về 0 hay số âm?<br/>• Tra cứu bảng POSIX errno để hiểu nguyên nhân."]
    Step4 -- "Khởi tạo thành công" --> Step5["BƯỚC 5: Kiểm tra giao tiếp mạng vô tuyến (LoRaWAN / TTN)<br/>• Đã gắn anten đúng dải tần chưa (tránh hỏng chip PA)?<br/>• Kiểm tra Live Data trên The Things Network Console.<br/>• Đối chiếu DevEUI, JoinEUI, AppKey có khớp chính xác không."]
```

---

## 6. Tóm tắt chương

- **Build Output** cung cấp thông tin sống còn về dung lượng Flash và RAM tiêu thụ; đối chiếu với giới hạn vật lý của chip để tránh cạn kiệt tài nguyên.
- **`build/zephyr/.config`** và **`build/zephyr/zephyr.dts`** là hai công cụ tối thượng để kiểm chứng xem Kconfig và Devicetree đã thực sự áp dụng cấu hình mong muốn hay chưa.
- **`printk()`** phù hợp cho in trực tiếp nhẹ nhàng; **Logging Subsystem** cung cấp cơ chế in bất đồng bộ không làm méo mó thời gian thực của ứng dụng nhúng.
- **Quy ước mã lỗi POSIX:** Hàm thành công trả về $\ge 0$, lỗi trả về số âm (`-errno`). Luôn in và kiểm tra giá trị số âm này khi lập trình.
- **Lỗi MPU Fault:** Luôn là lời cảnh báo đầu tiên về việc ngăn xếp (stack) của Thread hoặc Workqueue bị quá tải.

---

## 7. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Hàm `settings_subsys_init()` trong `rak3172/src/main.c` trả về giá trị `-19`. Dựa vào bảng mã lỗi POSIX errno của Zephyr, đây là lỗi gì và gợi ý cách khắc phục?</b></summary>

**Đáp án:**  
Mã lỗi `-19` là **`-ENODEV` (No such device)**.  
Điều này có nghĩa là hệ thống Settings không tìm thấy thiết bị lưu trữ Flash/NVS được chỉ định trong Devicetree, hoặc driver điều khiển chip nhớ Flash bên dưới chưa được khởi tạo thành công. Cách khắc phục: kiểm tra phân vùng `storage_partition` trong Devicetree và đảm bảo đã bật `CONFIG_FLASH=y`, `CONFIG_NVS=y` trong `prj.conf`.
</details>

<details>
<summary><b>Câu 2: Tại sao khi sử dụng Serial Terminal trên máy tính Linux để xem log của bo mạch Nucleo/RAK, chúng ta nên mở cổng bằng đường dẫn `/dev/serial/by-id/...` thay vì `/dev/ttyACM0`?</b></summary>

**Đáp án:**  
Vì `/dev/ttyACM0` là tên cổng ảo do hệ điều hành Linux tự động gán theo thứ tự cắm dây. Nếu bạn cắm thêm mạch nạp khác, bo mạch đo xung hoặc chuột/bàn phím USB, cổng có thể bị nhảy sang `/dev/ttyACM1` hoặc `/dev/ttyACM2`. Đường dẫn `/dev/serial/by-id/...` gắn liền với số serial phần cứng của chính mạch nạp đó, bảo đảm bạn luôn kết nối chính xác vào bo mạch cần debug.
</details>

<details>
<summary><b>Câu 3: In log bằng hàm `printk()` và bằng macro `LOG_INF()` của Logging Subsystem khác nhau cơ bản ở điểm nào về mặt tác động thời gian thực (real-time impact)?</b></summary>

**Đáp án:**  
- **`printk()`:** In đồng bộ (blocking mode), CPU phải chờ từng ký tự truyền xong qua thanh ghi UART mới chạy tiếp dòng lệnh sau, làm chậm đáng kể chu trình của ứng dụng và có thể làm lỡ thời gian xử lý sự kiện khẩn cấp.
- **`LOG_INF()`:** Mặc định hoạt động ở chế độ bất đồng bộ (deferred logging), chỉ đẩy dữ liệu vào bộ đệm RAM rồi thoát ngay lập tức trong vài chu kỳ CPU. Dữ liệu sẽ được một thread nền in ra UART khi hệ thống nhàn rỗi, không làm ảnh hưởng đến tính thời gian thực của ứng dụng.
</details>

<details>
<summary><b>Câu 4: Nêu hai dấu hiệu rõ ràng nhất để phân biệt một ứng dụng bị sập do Tràn ngăn xếp (Stack Overflow) với một ứng dụng bị treo do Vòng lặp vô hạn (Infinite Loop).</b></summary>

**Đáp án:**  
1. **Tràn ngăn xếp:** Thường kích hoạt ngắt bảo vệ phần cứng MPU, trên màn hình UART console sẽ lập tức bắn ra dòng báo lỗi ngoại lệ của hệ điều hành dạng `***** USAGE FAULT *****` hoặc `***** MPU FAULT *****` kèm theo bảng kết xuất (dump) giá trị các thanh ghi CPU.
2. **Treo do vòng lặp vô hạn:** Màn hình console hoàn toàn im lặng, không có thông báo lỗi ngoại lệ, nhưng hệ thống ngừng phản hồi với các sự kiện tiếp theo (trừ khi có Watchdog Timer can thiệp để reset phần cứng).
</details>

---

## 8. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [Zephyr Logging Subsystem](https://docs.zephyrproject.org/4.4.0/services/logging/index.html)
- [System Error Handling & Panics](https://docs.zephyrproject.org/4.4.0/kernel/services/system_error/index.html)
- [POSIX Error Numbers in Zephyr](https://docs.zephyrproject.org/4.4.0/reference/misc/formatted_output.html)
- [Memory Footprint & Optimization](https://docs.zephyrproject.org/4.4.0/develop/optimizations/footprint.html)

---

| [← Chương 5: Các cơ chế kernel](05_cac_co_che_kernel.md) | [Mục lục tổng quan](README.md) | [Chương 7: Áp dụng vào project →](07_ap_dung_vao_project.md) |
| :--- | :---: | ---: |
