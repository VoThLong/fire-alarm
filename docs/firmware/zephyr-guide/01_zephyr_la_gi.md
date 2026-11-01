# Chương 1: Zephyr là gì và các thành phần chính

> **Mục tiêu học tập:**
> - Hiểu rõ bản chất của một hệ điều hành thời gian thực (RTOS) và phân biệt được sự khác nhau giữa lập trình trần (bare-metal), Linux nhúng và Zephyr RTOS.
> - Nắm vững kiến trúc phân tầng tổng quát của Zephyr RTOS và chức năng của từng tầng.
> - Giải thích được lý do dự án chọn Zephyr 4.4.0 cho hệ thống cảm biến báo cháy truyền thông qua LoRaWAN.
> - Nhận diện được vị trí của mã nguồn ứng dụng và các thư viện hỗ trợ trong cấu trúc tổng thể.
>
> **Kiến thức cần có:**
> - Kiến thức cơ bản về ngôn ngữ C (hàm, con trỏ, cấu trúc `struct`, tiền xử lý `#include`, `#define`).
> - Khái niệm cơ bản về vi điều khiển (MCU, Flash, RAM, chân GPIO, thanh ghi ngoại vi).

---

## 1. RTOS là gì và vì sao cần RTOS?

### 1.1. Thuật ngữ cơ bản

- **Hệ thống nhúng (Embedded System):** Là một hệ thống tính toán chuyên dụng được tích hợp bên trong một thiết bị phần cứng để thực hiện một hoặc một số chức năng định trước (ví dụ: bộ điều khiển máy giặt, nút cảm biến báo cháy).
- **Lập trình trần (Bare-metal):** Là phương thức lập trình mà mã nguồn của bạn chạy trực tiếp trên vi điều khiển mà không thông qua bất kỳ hệ điều hành nào. Ứng dụng điều khiển CPU và thanh ghi ngoại vi một cách tuyệt đối.
- **Hệ điều hành thời gian thực (RTOS - Real-Time Operating System):** Là hệ điều hành được thiết kế để đảm bảo các tác vụ (tasks/threads) phản hồi lại sự kiện phần cứng hoặc dữ liệu trong một khoảng thời gian xác định có thể dự đoán được (deterministic timing). Khái niệm "thời gian thực" ở đây không đồng nghĩa với việc CPU phải chạy với tần số xung nhịp cực cao, mà cốt lõi là **tính có thể đoán trước (predictability)**: một sự kiện khẩn cấp xảy ra thì hệ thống được bảo đảm sẽ xử lý trong vòng $T$ micro-giây hoặc mili-giây.

### 1.2. Hạn chế của mô hình Bare-metal truyền thống

Trong cách lập trình vi điều khiển truyền thống (Super-loop), toàn bộ logic chương trình thường được dồn vào một hàm `main()` với vòng lặp vô hạn `while(1)`:

```c
/* Ví dụ bare-metal siêu vòng lặp truyền thống */
int main(void)
{
    init_hardware();
    while (1) {
        read_smoke_sensor();   /* Đọc cảm biến khói */
        check_temperature();   /* Đo nhiệt độ */
        if (alarm_triggered) {
            turn_on_buzzer();  /* Bật còi báo động */
        }
        send_lora_packet();    /* Gửi bản tin vô tuyến (có thể nghẽn vài giây!) */
        delay_ms(1000);        /* Nghỉ tiết kiệm pin */
    }
}
```

Mô hình này gặp phải ba bế tắc nghiêm trọng khi hệ thống mở rộng:
1. **Hiện tượng nghẽn dòng (Blocking):** Hàm `send_lora_packet()` phải chờ chip vô tuyến phát sóng và mở hai cửa sổ thu (Receive Windows - RX1, RX2 trong LoRaWAN). Quá trình này có thể kéo dài từ 1 đến 5 giây. Trong suốt thời gian đó, CPU bị "kẹt", không thể quay lại đầu vòng lặp để phát hiện xem khói có đang bùng lên dữ dội hay không!
2. **Khó kiểm soát độ ưu tiên:** Việc kích hoạt còi cảnh báo tại chỗ là nhiệm vụ cứu mạng khẩn cấp, đòi hỏi phản ứng trong vài mili-giây. Ngược lại, việc gửi gói tin giám sát định kỳ (heartbeat) có thể trễ vài giây mà không gây nguy hiểm. Trong vòng lặp tuần tự, tác vụ khẩn cấp buộc phải chờ các tác vụ ít quan trọng chạy xong.
3. **Phụ thuộc chặt vào phần cứng:** Mã nguồn thao tác trực tiếp với thanh ghi của một dòng vi điều khiển cụ thể (như STM32 hay Ambiq). Khi muốn chuyển sang một dòng vi điều khiển khác hoặc đổi chip vô tuyến, kỹ sư phải viết lại gần như toàn bộ ứng dụng.

### 1.3. So sánh: Bare-metal vs RTOS (Zephyr) vs Linux nhúng

| Tiêu chí | Bare-metal (Super-loop) | Zephyr RTOS | Linux nhúng (Embedded Linux) |
| :--- | :--- | :--- | :--- |
| **Yêu cầu phần cứng** | Rất thấp (Flash vài KB, RAM < 1 KB). | Thấp đến trung bình (Flash từ 32–64 KB, RAM từ 8–16 KB trở lên). | Rất cao (Cần MCU/MPU có MMU, RAM tối thiểu 32–64 MB, Flash hàng trăm MB). |
| **Đơn vị quản lý bộ nhớ (MMU)** | Không cần. | Không cần (chỉ cần MPU tùy chọn để bảo vệ vùng nhớ). | Bắt buộc phải có MMU (để tạo không gian địa chỉ ảo). |
| **Không gian chạy mã** | Không gian nhớ phẳng (Flat address space). | Không gian nhớ phẳng; tất cả thread và kernel chia sẻ chung một không gian nhớ. | Không gian địa chỉ ảo tách biệt giữa Kernel Space và User Space. |
| **Cơ chế lập lịch** | Tuần tự hoặc ngắt đơn giản. | Scheduler đa luồng ưu tiên, có thể chiếm quyền (Preemptive Multithreading). | Đa nhiệm hoàn chỉnh (Time-sharing CFS Scheduler). |
| **Tính thời gian thực** | Dự đoán được nếu code đơn giản; mất kiểm soát khi hệ thống lớn. | **Rất cao (Hard/Soft Real-time)**, độ trễ chuyển ngữ cảnh (context switch) rất thấp và xác định. | Thời gian thực mềm (Soft Real-time), khó đảm bảo thời gian chính xác ở mức vi-giây trừ khi dùng patch PREEMPT_RT. |
| **Đóng gói phần mềm** | 1 file nhị phân nạp trực tiếp vào Flash. | **1 file nhị phân duy nhất (`zephyr.bin`/`zephyr.hex`)** tích hợp cả Kernel và Ứng dụng. | Bootloader (U-Boot) + Linux Kernel + Root File System với nhiều file thực thi ELF độc lập. |

> [!NOTE]
> **Zephyr không phải là Linux thu nhỏ.** Zephyr không có lệnh `fork()`, không chạy file thực thi động độc lập trên bộ nhớ ngoài, và không có không gian người dùng phân mảnh. Toàn bộ mã nguồn kernel, driver ngoại vi và ứng dụng của bạn được biên dịch và liên kết (link) tĩnh thành **một tệp ảnh thực thi duy nhất (monolithic image)** nạp thẳng vào bộ nhớ Flash của vi điều khiển.

---

## 2. Zephyr RTOS là gì?

**Zephyr** là một hệ điều hành thời gian thực mã nguồn mở, hoạt động dưới sự bảo trợ của The Linux Foundation và tuân theo giấy phép tự do Apache 2.0. Zephyr được thiết kế chuyên biệt cho các thiết bị IoT và các hệ thống nhúng có tài nguyên bộ nhớ hạn chế (từ vi điều khiển 8-bit, 16-bit, 32-bit cho đến các DSP phức tạp).

Những đặc tính nổi bật của Zephyr gồm:
- **Tính mô-đun hóa cực cao:** Bạn chỉ biên dịch vào firmware những gì bạn thực sự sử dụng. Nếu không dùng mạng, ngăn xếp mạng sẽ không chiếm một byte Flash nào.
- **Mô hình trình điều khiển thiết bị thống nhất (Unified Device Driver Model):** Cung cấp các API trừu tượng hóa phần cứng (như GPIO, I2C, SPI, UART, Flash, Sensor). Ứng dụng đọc dữ liệu qua API chuẩn `sensor_channel_get()` bất kể bên dưới là cảm biến analog hay cảm biến I2C của hãng nào.
- **Hệ thống xây dựng và cấu hình hiện đại:** Sử dụng **Kconfig** (kế thừa từ Linux Kernel) để cấu hình tính năng phần mềm và **Devicetree** để mô tả cấu trúc phần cứng tại thời điểm biên dịch.
- **Bảo mật và an toàn:** Hỗ trợ bảo vệ bộ nhớ thông qua MPU (Memory Protection Unit), ngăn ngừa lỗi tràn ngăn xếp (Stack Overflow) làm sập hệ thống.

---

## 3. Kiến trúc phân tầng của Zephyr RTOS

Kiến trúc phần mềm của một hệ thống chạy Zephyr được chia làm 5 tầng rõ rệt:

```mermaid
graph TD
    classDef appClass fill:#d4edda,stroke:#28a745,stroke-width:2px;
    classDef subClass fill:#d1ecf1,stroke:#17a2b8,stroke-width:2px;
    classDef kernClass fill:#fff3cd,stroke:#ffc107,stroke-width:2px;
    classDef drvClass fill:#f8d7da,stroke:#dc3545,stroke-width:2px;
    classDef hwClass fill:#e2e3e5,stroke:#383d41,stroke-width:2px;

    App["TẦNG ỨNG DỤNG (Application Layer)<br/>• rak3172/src/main.c (RAK3172 / Nucleo)<br/>• rak11720/src/main.c (RAK11720)"]:::appClass

    Subsys["TẦNG DỊCH VỤ HỆ ĐIỀU HÀNH & SUBSYSTEMS<br/>• Logging Subsystem (LOG_INF, printk)<br/>• Settings & NVS (Non-Volatile Storage)<br/>• LoRaWAN Subsystem (zephyr/lorawan/lorawan.h)<br/>• Semtech LoRa Basics Modem (LBM v4.9.0)"]:::subClass

    Kernel["TẦNG LÕI ZEPHYR KERNEL (Microkernel)<br/>• Scheduler (Bộ lập lịch ưu tiên Preemptive / Cooperative)<br/>• Thread Management & Context Switching<br/>• Synchronization: Semaphore, Mutex<br/>• Inter-thread Comms: Workqueue, Message Queue, Timer"]:::kernClass

    Drivers["TẦNG MÔ HÌNH TRÌNH ĐIỀU KHIỂN (Device Driver Model)<br/>• GPIO Driver, SPI/I2C Bus Drivers<br/>• Flash Memory Controller Drivers<br/>• Sub-GHz Radio Drivers (STM32WL / SX1262)"]:::drvClass

    HAL["TẦNG HỖ TRỢ PHẦN CỨNG & VENDOR HAL<br/>• CMSIS-Core (Arm Cortex-M4)<br/>• STMicroelectronics STM32 HAL / Ambiq Apollo3 HAL<br/>• Phần cứng thực tế: Vi điều khiển, Bộ nhớ Flash, Chân I/O"]:::hwClass

    App --> Subsys
    App --> Kernel
    Subsys --> Kernel
    Subsys --> Drivers
    Kernel --> Drivers
    Drivers --> HAL
```

### 3.1. Tầng Ứng dụng (Application Layer)
Đây là nơi lập trình viên triển khai logic nghiệp vụ của đề tài:
- Khởi động các mô-đun.
- Đọc dữ liệu từ cảm biến khói/nhiệt.
- Đưa ra quyết định báo động tại chỗ (bật còi, nhấp nháy đèn).
- Đóng gói dữ liệu và gọi hàm gửi bản tin cảnh báo qua mạng vô tuyến.
Trong repository này, mã nguồn ứng dụng nằm gọn trong thư mục [rak3172/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/) và [rak11720/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/).

### 3.2. Tầng Subsystems (Các hệ thống con)
Zephyr cung cấp sẵn các bộ thư viện tiêu chuẩn cấp cao, bao gồm:
- **Logging Subsystem:** Xuất thông tin gỡ lỗi đa kênh (UART, RTT) với nhiều mức độ (`LOG_ERR`, `LOG_WRN`, `LOG_INF`, `LOG_DBG`), hỗ trợ in bất đồng bộ để không chiếm thời gian CPU.
- **Settings Subsystem & NVS (Non-Volatile Storage):** Cơ chế lưu trữ cấu hình và thông số mạng vào bộ nhớ Flash dưới dạng Key-Value. Trong dự án này, Settings/NVS được sử dụng để bảo toàn số thứ tự bản tin (DevNonce) của giao thức LoRaWAN khi thiết bị bị mất nguồn đột ngột.
- **LoRaWAN Subsystem:** Giao diện lập trình chuẩn của Zephyr giúp ứng dụng kết nối tới mạng LoRaWAN mà không cần quan tâm sâu đến các thanh ghi phần cứng vô tuyến.

### 3.3. Tầng Lõi Kernel (Zephyr Microkernel)
Là trái tim của hệ điều hành, đảm nhận các tác vụ cốt lõi:
- **Scheduler (Bộ lập lịch):** Quyết định thread nào được chạy tại mỗi thời điểm dựa trên độ ưu tiên.
- **Thread Management:** Cung cấp cơ chế tạo luồng, cấp phát ngăn xếp (stack), và chuyển đổi ngữ cảnh (context switch).
- **Đồng bộ hóa & Truyền dữ liệu (IPC):** Cung cấp Semaphore (`k_sem`), Mutex (`k_mutex`), Workqueue (`k_work`), Message Queue (`k_msgq`), và Timer (`k_timer`).

### 3.4. Tầng Mô hình Trình điều khiển (Device Driver Model)
Zephyr tổ chức driver theo một mô hình chuẩn hóa: mỗi thiết bị phần cứng được biểu diễn bằng một cấu trúc `struct device` bất biến trong bộ nhớ Flash. Ứng dụng giao tiếp với driver thông qua con trỏ bảng hàm API tiêu chuẩn. Ví dụ: khi gọi hàm `lorawan_send()`, Zephyr sẽ thông qua API của driver vô tuyến (`st,stm32wl-subghz-radio` hoặc `sx1262`) để truyền dữ liệu xuống thanh ghi mà ứng dụng không cần biết chi tiết lệnh SPI bên dưới.

### 3.5. Tầng HAL và Phần cứng (Hardware Support / Vendor HAL)
Bao gồm các thư viện phần cứng do nhà sản xuất chip cung cấp (như `hal_stm32` của STMicroelectronics hoặc `hal_ambiq` của Ambiq Micro) kết hợp với tiêu chuẩn **CMSIS** (Cortex Microcontroller Software Interface Standard) của hãng Arm. Zephyr đóng gói các thư viện này thành các mô-đun độc lập bên ngoài, được kéo về thông qua công cụ West (xem chi tiết trong [west.yml](file:///home/dashtrad/Documents/fire-alarm_lorawan/west.yml)).

---

## 4. Vì sao dự án chọn Zephyr 4.4.0 cho hệ thống báo cháy LoRaWAN?

Hệ thống báo cháy là một ứng dụng mang tính an toàn cao, đòi hỏi sự kết hợp chặt chẽ giữa tính kịp thời (kích hoạt chuông ngay khi có khói) và tính tiết kiệm năng lượng (chạy pin nhiều năm và gửi tin không dây qua khoảng cách xa).

Theo tài liệu kiến trúc hệ thống của dự án ([docs/firmware/ARCHITECTURE.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/ARCHITECTURE.md)), việc lựa chọn Zephyr 4.4.0 mang lại các lợi thế mang tính quyết định:

### 4.1. Tách rời hoàn toàn cảnh báo tại chỗ và kết nối mạng
Báo động tại chỗ (kích hoạt còi và đèn LED) phải phản ứng ngay lập tức và tuyệt đối không được phụ thuộc vào:
- Thiết bị đã join mạng LoRaWAN thành công hay chưa.
- Sóng vô tuyến mạnh hay yếu.
- Trạm Gateway hoặc Network Server có đang hoạt động hay gặp sự cố.

Với Zephyr RTOS, logic còi báo động có thể được thực thi ngay trong một ngữ cảnh ngắt (ISR) hoặc một thread có độ ưu tiên cao, trong khi tác vụ truyền thông LoRaWAN chạy ở một thread nền có độ ưu tiên thấp hơn. Nếu ngăn xếp mạng bị treo hoặc đang bận chờ cửa sổ nhận tin (RX window), còi báo động vẫn hú bình thường.

### 4.2. Hỗ trợ đa kiến trúc phần cứng với cùng một cấu trúc logic
Dự án cần đánh giá và thử nghiệm trên hai nền tảng phần cứng rất khác nhau:
1. **STM32WLE5CC (RAK3172 & Nucleo-WL55JC1):** Vi điều khiển SoC tích hợp sẵn lõi vô tuyến sub-GHz bên trong chip silicon.
2. **Ambiq Apollo3 Blue (RAK11720):** Vi điều khiển độc lập kết nối với chip vô tuyến Semtech SX1262 gắn ngoài qua giao tiếp bus SPI.

Nhờ có Zephyr, hệ thống quản lý chân cắm (Devicetree), cấu hình tính năng (Kconfig) và các dịch vụ lưu trữ (NVS) có thể được chuẩn hóa. Lập trình viên không phải viết lại từ đầu toàn bộ các driver nền tảng khi chuyển đổi giữa hai bo mạch này.

### 4.3. Quản lý năng lượng tối ưu (Tickless Kernel)
Các thiết bị báo cháy không dây hoạt động bằng pin. Zephyr hỗ trợ chế độ **Tickless Kernel**: khi tất cả các thread đều đang trong trạng thái nghỉ (chờ sự kiện hoặc chờ timer), hệ điều hành sẽ tự động lập trình bộ đếm thời gian năng lượng thấp (Low-Power Timer) và đưa vi điều khiển vào chế độ ngủ sâu (Deep Sleep). CPU chỉ thức dậy khi có ngắt từ cảm biến khói hoặc khi đến chu kỳ phát bản tin định kỳ.

---

## 5. Tóm tắt chương

- **RTOS (Real-Time Operating System)** cung cấp khả năng đa nhiệm với thời gian phản hồi xác định, giải quyết triệt để vấn đề bị nghẽn (blocking) của mô hình siêu vòng lặp bare-metal.
- **Zephyr không phải Linux:** Zephyr biên dịch toàn bộ kernel, driver và ứng dụng thành một file nhị phân duy nhất (`zephyr.bin`/`zephyr.hex`), chạy trên không gian bộ nhớ phẳng không cần MMU.
- **Kiến trúc Zephyr gồm 5 tầng chính:** Ứng dụng (Application), Hệ thống con (Subsystems), Lõi hệ điều hành (Kernel), Mô hình trình điều khiển (Device Drivers), và Tầng hỗ trợ phần cứng (HAL/CMSIS).
- **Lý do dự án chọn Zephyr:** Đảm bảo còi báo động phản ứng độc lập với tình trạng mạng LoRaWAN, hỗ trợ chuyển đổi linh hoạt giữa bo mạch RAK3172 và RAK11720, đồng thời tối ưu hóa năng lượng cho thiết bị chạy pin.

---

## 6. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Điểm khác biệt cốt lõi giữa RTOS và Bare-metal (Super-loop) là gì? Khái niệm "thời gian thực" có đồng nghĩa với việc CPU chạy cực nhanh không?</b></summary>

**Đáp án:**  
Điểm khác biệt cốt lõi là RTOS có bộ lập lịch (Scheduler) cho phép chia ứng dụng thành nhiều thread độc lập với độ ưu tiên khác nhau, có khả năng tước quyền (preempt) để CPU xử lý ngay tác vụ khẩn cấp. Mô hình Super-loop thực thi tuần tự, một tác vụ bị nghẽn (như chờ mạng LoRa) sẽ làm trễ toàn bộ các tác vụ sau đó.  
Khái niệm "thời gian thực" **không đồng nghĩa** với tốc độ tính toán cực nhanh, mà là tính **xác định trước về mặt thời gian (deterministic timing)**: hệ thống bảo đảm luôn phản hồi một sự kiện trong một giới hạn thời gian tối đa cho phép.
</details>

<details>
<summary><b>Câu 2: Tại sao Zephyr RTOS không cần đơn vị quản lý bộ nhớ (MMU) giống như hệ điều hành Linux?</b></summary>

**Đáp án:**  
Vì Zephyr được thiết kế cho các vi điều khiển tài nguyên nhỏ (vài chục KB RAM). Zephyr sử dụng mô hình không gian nhớ phẳng (flat address space), trong đó Kernel và tất cả các thread dùng chung một không gian địa chỉ vật lý và được liên kết tĩnh vào một file nhị phân duy nhất. Linux đòi hỏi MMU để ánh xạ bộ nhớ ảo, cô lập không gian giữa kernel và các tiến trình người dùng (user processes) độc lập.
</details>

<details>
<summary><b>Câu 3: Trong bài toán chuông báo cháy của dự án, nếu chỉ dùng bare-metal thì rủi ro nguy hiểm nhất khi thiết bị đang gửi gói tin LoRaWAN là gì?</b></summary>

**Đáp án:**  
Rủi ro nguy hiểm nhất là chip vô tuyến LoRaWAN cần từ vài trăm mili-giây đến vài giây để hoàn thành chu trình phát sóng và mở các cửa sổ nhận tin (RX1, RX2). Trong khoảng thời gian nghẽn đó, siêu vòng lặp bare-metal không thể quay lại kiểm tra chân tín hiệu cảm biến khói/nhiệt, dẫn tới việc chuông báo động tại chỗ bị chậm trễ nghiêm trọng trong tình huống hỏa hoạn khẩn cấp.
</details>

<details>
<summary><b>Câu 4: Nêu 3 module HAL/thư viện ngoài mà dự án này sử dụng và kiểm tra xem chúng được khai báo ở đâu trong repository.</b></summary>

**Đáp án:**  
Theo file [west.yml](file:///home/dashtrad/Documents/fire-alarm_lorawan/west.yml), dự án khai báo các module bên ngoài bao gồm:
1. `cmsis_6`: Thư viện chuẩn Arm Cortex-M.
2. `hal_stm32`: Thư viện phần cứng cho dòng STM32 (dùng cho RAK3172 và Nucleo-WL55JC1).
3. `hal_ambiq`: Thư viện phần cứng cho dòng Apollo3 Blue (dùng cho RAK11720).
4. `loramac-node`: Ngăn xếp LoRaWAN của Semtech.
5. `lora-basics-modem`: Ngăn xếp modem hiện đại của Semtech.
</details>

---

## 7. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [Zephyr Project Overview & Architecture](https://docs.zephyrproject.org/4.4.0/introduction/index.html)
- [Zephyr Kernel Services Overview](https://docs.zephyrproject.org/4.4.0/kernel/services/index.html)
- [Why Zephyr? Comparison and Features](https://docs.zephyrproject.org/4.4.0/introduction/why_zephyr.html)

---

| [← Mục lục tổng quan](README.md) | [Chương 2: Quá trình khởi động và thực thi ứng dụng →](02_khoi_dong_va_thuc_thi.md) |
| :--- | ---: |
