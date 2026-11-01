# Chương 2: Quá trình khởi động và thực thi một ứng dụng

> **Mục tiêu học tập:**
> - Nắm rõ chuỗi khởi động (boot sequence) của một ứng dụng Zephyr từ chân Reset phần cứng đến khi vào hàm `main()`.
> - Hiểu cơ chế khởi tạo trình điều khiển tự động thông qua các cấp độ `SYS_INIT()`.
> - Nắm vững mô hình phân luồng (threading model), các trạng thái của thread và thuật toán lập lịch (scheduler) của Zephyr.
> - Hiểu rõ sự khác biệt giữa Cooperative thread và Preemptive thread, cùng quy ước độ ưu tiên (priority).
> - Nắm vững cơ chế xử lý ngắt (ISR) và các quy tắc sống còn khi viết mã trong ngữ cảnh ngắt.
>
> **Kiến thức cần có:**
> - Hiểu kiến trúc cơ bản của vi điều khiển Arm Cortex-M (con trỏ ngăn xếp Stack Pointer - SP, con trỏ chương trình Program Counter - PC, bảng vector ngắt Vector Table).
> - Khái niệm biến toàn cục chưa khởi tạo (vùng `.bss`) và biến có giá trị khởi tạo (vùng `.data`).

---

## 1. Chuỗi khởi động (Boot Sequence) từ Reset đến `main()`

Trong lập trình C cho máy tính thông thường, hàm `main()` là nơi bắt đầu của toàn bộ chương trình. Tuy nhiên, trên vi điều khiển chạy Zephyr RTOS, trước khi CPU thực thi dòng lệnh đầu tiên trong `main()`, một chuỗi các bước khởi tạo phần cứng và hạt nhân hệ điều hành đã được âm thầm thực hiện.

### 1.1. Các thuật ngữ cơ bản

- **Reset Vector:** Địa chỉ bộ nhớ cố định mà phần cứng CPU sẽ tự động nạp vào thanh ghi con trỏ lệnh (PC) ngay khi chân Reset được nhả ra hoặc khi thiết bị được cấp nguồn.
- **Bảng Vector ngắt (Vector Table):** Bảng chứa các địa chỉ hàm xử lý (handler) cho tất cả các loại ngắt và ngoại lệ của vi điều khiển (như Reset, NMI, HardFault, SysTick, GPIO Interrupt).
- **Khởi tạo C Runtime (CRT Init):** Quá trình sao chép các giá trị khởi tạo của biến toàn cục từ Flash sang RAM (vùng `.data`) và lấp đầy các byte 0 vào vùng nhớ của các biến chưa gán giá trị (vùng `.bss`).
- **Ngữ cảnh (Context):** Tập hợp trạng thái các thanh ghi CPU của một luồng thực thi tại một thời điểm, cho phép tạm dừng luồng đó và phục hồi lại sau này mà không làm mất trạng thái tính toán.

### 1.2. Sơ đồ các giai đoạn khởi động trong Zephyr

```mermaid
sequenceDiagram
    autonumber
    actor HW as Phần cứng MCU
    participant CRT as Khởi tạo C Runtime
    participant Kern as Lõi Kernel (z_cstart)
    participant Drivers as Trình điều khiển (SYS_INIT)
    participant MainTh as Main Thread (main.c)

    HW->>CRT: Cấp nguồn / Nhả Reset Vector
    Note over CRT: Nạp Stack Pointer tạm<br/>Sao chép .data từ Flash sang RAM<br/>Xóa vùng .bss về 0
    CRT->>Kern: Nhảy tới hàm z_cstart()
    
    rect rgb(240, 248, 255)
        Note over Kern,Drivers: CẤP ĐỘ KHỞI TẠO HỆ THỐNG
        Kern->>Drivers: Chạy cấp độ EARLY
        Kern->>Drivers: Chạy cấp độ PRE_KERNEL_1 (Chưa có đa luồng, chưa có ngắt)
        Kern->>Drivers: Chạy cấp độ PRE_KERNEL_2
        Note over Kern: Khởi tạo Kernel Objects, Bộ lập lịch Scheduler
        Kern->>Drivers: Chạy cấp độ POST_KERNEL (Kernel đã sẵn sàng, driver được dùng kernel API)
        Kern->>Drivers: Chạy cấp độ APPLICATION
    end

    Kern->>MainTh: Kernel tạo Main Thread và đưa vào hàng đợi Ready
    Note over Kern: Kích hoạt Scheduler & Bật ngắt phần cứng (IRQ)
    MainTh->>MainTh: Thực thi hàm int main(void)
```

### 1.3. Chi tiết từng giai đoạn

1. **Giai đoạn phần cứng & C Runtime:**
   Khi bật nguồn, CPU Arm Cortex-M (như STM32WLE5CC trên bo [RAK3172](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/rak3172.overlay) hoặc Apollo3 Blue trên [RAK11720](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/boards/rak11720.overlay)) đọc địa chỉ đỉnh ngăn xếp và địa chỉ của vector Reset từ bảng Vector Table trong Flash. Mã hợp ngữ khởi động sẽ thiết lập con trỏ ngăn xếp (MSP), khởi tạo xung nhịp ban đầu, copy vùng `.data` và clear vùng `.bss`.
2. **Giai đoạn `z_cstart()`:**
   Đây là điểm vào của nhân Zephyr viết bằng C. Hàm này chịu trách nhiệm:
   - Cấu hình kiến trúc CPU (bật FPU nếu có, cấu hình MPU nếu bật `CONFIG_ARM_MPU=y`).
   - Khởi tạo bộ đếm thời gian hệ thống (System Clock/Timer).
   - Duyệt danh sách khởi tạo trình điều khiển tự động.
3. **Cơ chế khởi tạo Driver tự động (`SYS_INIT`):**
   Thay vì lập trình viên phải tự tay gọi `uart_init()`, `gpio_init()`, `spi_init()` trong `main()`, Zephyr sử dụng cơ chế liên kết bảng tĩnh tại compile-time. Các driver tự khai báo cấp độ khởi động thông qua macro `SYS_INIT()` hoặc `DEVICE_DT_DEFINE()`:
   - `EARLY`: Dành cho các thiết lập rất sớm, phụ thuộc vào phần cứng tối thiểu.
   - `PRE_KERNEL_1`: Khởi tạo ngoại vi không phụ thuộc vào các dịch vụ kernel (chưa được dùng semaphore, mutex). Ví dụ: Clock controller, chân pin mux.
   - `PRE_KERNEL_2`: Khởi tạo thiết bị phụ thuộc vào các thiết bị ở bước `PRE_KERNEL_1`.
   - `POST_KERNEL`: Khởi tạo các driver cần đến dịch vụ kernel (đã có thể tạo timer, dùng ngắt hoặc cấp phát bộ nhớ). Ví dụ: Radio driver, Flash memory driver.
   - `APPLICATION`: Dành cho các dịch vụ cấp cao của ứng dụng trước khi vào `main()`.
4. **Sự ra đời của `main()`:**
   Sau khi hoàn tất khởi tạo driver, hàm `z_cstart()` sẽ chuẩn bị sẵn một thread hệ thống đặc biệt gọi là **Main Thread** (sử dụng stack kích thước `CONFIG_MAIN_STACK_SIZE`), gán hàm mục tiêu là hàm `main()` của bạn. Cuối cùng, hàm gọi bộ lập lịch `z_swap()` để chuyển quyền điều khiển sang thread này. Do đó, **trong Zephyr, hàm `main()` thực chất đang chạy bên trong một thread của kernel!**

---

## 2. Mô hình phân luồng (Threading Model) và Scheduler

### 2.1. Thread là gì?
Thread (luồng thực thi) là một chuỗi các chỉ lệnh mã máy được bộ xử lý thực thi độc lập. Trong Zephyr, mỗi thread sở hữu:
- Một vùng nhớ ngăn xếp riêng biệt (**Stack memory**): Dùng để lưu trữ biến cục bộ, tham số hàm và ngữ cảnh thanh ghi CPU khi bị tạm dừng.
- Một cấu trúc điều khiển (**Thread Control Block - `struct k_thread`**): Chứa thông tin định danh, độ ưu tiên, trạng thái và con trỏ liên kết danh sách lập lịch.
- Một hàm nhập cuộc (**Entry Function**): Hàm C mà thread bắt đầu thực thi khi ra đời.

### 2.2. Vòng đời và trạng thái của Thread

Một thread trong Zephyr luôn nằm ở một trong 4 trạng thái sau:

```mermaid
stateDiagram-v2
    [*] --> Ready: k_thread_create()
    Ready --> Running: Scheduler chọn chạy (CPU nhàn rỗi hoặc tước quyền)
    Running --> Ready: Bị Preempt bởi thread ưu tiên cao hơn / k_yield()
    Running --> Waiting: Chờ tài nguyên (k_sem_take, k_msleep, k_msgq_get)
    Waiting --> Ready: Sự kiện kích hoạt (hết giờ, k_sem_give, có tin nhắn)
    Running --> Suspended: k_thread_suspend()
    Suspended --> Ready: k_thread_resume()
    Running --> [*]: Thread kết thúc hàm entry / k_thread_abort()
```

- **Ready (Sẵn sàng):** Thread đã sẵn sàng thực thi nhưng CPU đang bận phục vụ một thread khác có độ ưu tiên cao hơn.
- **Running (Đang chạy):** Thread hiện đang trực tiếp sở hữu CPU để tính toán.
- **Waiting (Đang chờ / Blocked):** Thread đang dừng lại chờ một sự kiện (ví dụ: ngủ qua `k_msleep()`, chờ tín hiệu từ semaphore qua `k_sem_take()`). Khi ở trạng thái này, thread **không tiêu tốn chu kỳ CPU nào**.
- **Suspended (Bị đình chỉ):** Thread bị tạm khóa hoàn toàn bởi lệnh `k_thread_suspend()` cho đến khi một thread khác mở khóa bằng `k_thread_resume()`.

### 2.3. Quy tắc độ ưu tiên (Priority) trong Zephyr

Độ ưu tiên trong Zephyr được biểu diễn bằng một số nguyên có dấu (`int`):
> [!IMPORTANT]
> **Quy tắc số học:** Giá trị số càng nhỏ (càng âm) thì mức độ ưu tiên càng cao!  
> Ví dụ: Priority `-5` có quyền ưu tiên cao hơn `0`, và `0` có quyền ưu tiên cao hơn `5`.

Zephyr chia toàn bộ dải ưu tiên thành hai nhóm:

1. **Cooperative Threads (Luồng cộng tác - Mức ưu tiên âm, từ `-CONFIG_NUM_COOP_PRIORITIES` đến `-1`):**
   - Một khi thread cộng tác đã chiếm được CPU, **không có thread nào khác (kể cả thread có độ ưu tiên cao hơn nó) có thể giật quyền CPU**!
   - Nó chỉ nhường CPU khi chính nó tự nguyện: gọi `k_yield()`, chuyển sang trạng thái ngủ `k_msleep()`, hoặc block chờ tài nguyên kernel.
   - Thường dùng cho các tác vụ quan trọng, nhạy cảm về mặt thời gian, hoặc các driver cần thao tác chuỗi lệnh liên tục không bị gián đoạn bởi các thread khác.
2. **Preemptive Threads (Luồng có thể bị tước quyền - Mức ưu tiên không âm, từ `0` đến `CONFIG_NUM_PREEMPT_PRIORITIES - 1`):**
   - Khi một thread preemptive đang chạy, nếu có một thread khác có độ ưu tiên cao hơn chuyển sang trạng thái Ready (ví dụ được đánh thức từ ngắt), bộ lập lịch sẽ **ngay lập tức tước quyền CPU** của thread hiện tại và chuyển quyền cho thread ưu tiên cao hơn.
   - Hàm `main()` mặc định là một preemptive thread với độ ưu tiên là `0` (`CONFIG_MAIN_THREAD_PRIORITY=0`).

### 2.4. Bài học thực tế từ dự án: Lỗi MPU Fault do Stack Overflow

Trong file cấu hình [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf) và nhật ký kỹ thuật [docs/firmware/SETUP.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/SETUP.md), dự án ghi nhận bài học quan trọng:
Ban đầu, `CONFIG_MAIN_STACK_SIZE` được để mặc định là 1024 byte. Tuy nhiên, khi gọi hàm `lorawan_join()` trong [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L74), ngăn xếp của `main` phải thực hiện các phép mã hóa AES-128 và tính toán toán học phức tạp của thuật toán tạo khóa LoRaWAN. Ngăn xếp bị tràn vượt qua ranh giới 1024 byte, kích hoạt bộ bảo vệ phần cứng **MPU (Memory Protection Unit)** bắn ra lỗi **MPU Fault (UsageFault / MemManage Fault)** làm vi điều khiển bị sập!

Sau khi cấu hình tăng lên:
```ini
CONFIG_MAIN_STACK_SIZE=2048
CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048
```
Mã nguồn đã chạy ổn định và thực hiện join OTAA thành công trên bo [NUCLEO-WL55JC1](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/ARCHITECTURE.md#L142-L146).

---

## 3. Ngắt (Interrupt) và cơ chế xử lý Bottom-Half

### 3.1. Interrupt Service Routine (ISR) là gì?
ISR (Trình xử lý ngắt) là một hàm được phần cứng gọi trực tiếp khi có tín hiệu ngắt từ ngoại vi (ví dụ: chân GPIO nối cảm biến khói đổi trạng thái từ LOW lên HIGH, hoặc bộ thu sóng LoRaWAN nhận xong một gói tin).

Khi ngắt xảy ra:
- CPU lập tức dừng thread đang chạy bất kể độ ưu tiên của thread đó.
- Ngữ cảnh của CPU chuyển sang chế độ đặc quyền ngắt (Handler Mode).
- CPU thực thi hàm ISR.

### 3.2. Những điều TUYỆT ĐỐI KHÔNG LÀM trong ISR

Do ISR chạy ngoài tầm kiểm soát của bộ lập lịch thread và chiếm quyền tối thượng của CPU:

> [!CAUTION]
> 1. **KHÔNG BAO GIỜ được gọi hàm gây ngủ (sleep):** Nghiêm cấm `k_msleep()`, `k_sleep()`. Gọi các hàm này trong ISR sẽ làm sập hệ thống ngay lập tức (Kernel Panic).
> 2. **KHÔNG BAO GIỜ được block chờ tài nguyên vô thời hạn:** Không được gọi `k_sem_take()` hay `k_mutex_lock()` với tham số chờ `K_FOREVER`. Nếu tài nguyên đang bị khóa bởi một thread, ISR sẽ chờ mãi mãi và treo toàn bộ vi điều khiển (Deadlock).
> 3. **KHÔNG thực hiện tính toán nặng:** Không giải thuật toán mã hóa, không format chuỗi dài, không in log console hàng loạt bên trong ISR. Thời gian chạy ISR kéo dài sẽ làm tê liệt các ngắt khác (Interrupt Starvation).

### 3.3. Mô hình chuẩn: Chuyển tác vụ ra Thread (Deferred Processing)

Cách mạng hóa trong tư duy lập trình RTOS là tách đôi quá trình xử lý sự kiện:
- **Top-Half (nửa trên - nằm trong ISR):** Phản ứng tức thì với phần cứng, đọc cờ thanh ghi, xóa cờ ngắt, gửi tín hiệu đánh thức (signal) rồi thoát ngay trong vài micro-giây.
- **Bottom-Half (nửa dưới - nằm trong Thread / Workqueue):** Thực hiện tính toán nặng, đọc cảm biến dài, đóng gói dữ liệu và gửi tin LoRa.

```mermaid
flowchart TD
    HW["Phần cứng Cảm biến Khói / Chân GPIO"] -- "Phát tín hiệu ngắt (IRQ)" --> ISR["Top-Half: GPIO ISR<br/>(Chạy tức thì, xóa cờ ngắt)"]
    
    subgraph InterruptContext ["Ngữ cảnh Ngắt (Handler Mode - Cấm Block)"]
        ISR -- "k_sem_give(&sensor_sem)<br/>hoặc k_work_submit(&sensor_work)" --> Wk["Đánh thức Kernel Object"]
    end

    subgraph ThreadContext ["Ngữ cảnh Luồng (Thread Mode - Cho phép Chờ/Block)"]
        Wk --> Th["Bottom-Half: Worker Thread / System Workqueue"]
        Th --> Action1["Đọc giá trị chi tiết từ bus I2C/ADC"]
        Action1 --> Action2["Kiểm tra ngưỡng nồng độ khói"]
        Action2 --> Action3["Bật còi báo động tại chỗ"]
        Action3 --> Action4["Gửi bản tin cảnh báo qua LoRaWAN"]
    end
```

Ví dụ điển hình trong [rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c#L28-L31):
Khi chip vô tuyến phát ngắt báo có sự kiện mới, hàm callback ngắt không hề xử lý logic mạng phức tạp mà chỉ làm một thao tác duy nhất:
```c
void __wrap_smtc_modem_hal_user_lbm_irq(void)
{
    k_sem_give(&lbm_wake); /* Đánh thức thread chính thông qua semaphore */
}
```
Và trong hàm `main()` ([rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c#L129-L135)), luồng ứng dụng chờ semaphore này để chạy bộ máy xử lý modem (`smtc_modem_run_engine()`):
```c
while (true) {
    uint32_t delay_ms = smtc_modem_run_engine();

    if (!smtc_modem_is_irq_flag_pending()) {
        (void)k_sem_take(&lbm_wake, K_MSEC(MIN(delay_ms, 1000U)));
    }
}
```

---

## 4. Tóm tắt chương

- **Khởi động Zephyr:** Bắt đầu từ vector Reset -> Khởi tạo C runtime (`.data`, `.bss`) -> `z_cstart()` -> Khởi tạo driver tự động qua bảng liên kết tĩnh các cấp độ (`EARLY`, `PRE_KERNEL_1`, `PRE_KERNEL_2`, `POST_KERNEL`, `APPLICATION`) -> Tạo và chạy Main Thread (`main()`).
- **Bản chất của `main()`:** Trong Zephyr, hàm `main()` là điểm vào của một thread bình thường do hệ điều hành tạo ra, có stack và độ ưu tiên riêng.
- **Quy tắc độ ưu tiên:** Số càng nhỏ độ ưu tiên càng cao. Mức ưu tiên âm là **Cooperative thread** (chạy độc quyền cho tới khi tự nhường CPU), mức ưu tiên không âm là **Preemptive thread** (có thể bị ngắt quyền bởi thread có độ ưu tiên cao hơn).
- **Nguyên tắc ngắt (ISR):** Luôn giữ ISR ngắn nhất có thể. Tuyệt đối không gọi hàm `k_msleep()` hay chờ tài nguyên bị block trong ISR; luôn dùng mô hình bàn giao tác vụ (Top-Half báo tín hiệu, Bottom-Half xử lý dữ liệu).
- **Lưu ý cấu hình Stack:** Các hàm xử lý giao thức LoRaWAN và mã hóa đòi hỏi ngăn xếp tối thiểu 2048 byte để tránh lỗi sập phần cứng MPU Stack Overflow.

---

## 5. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Hàm `main()` trong ứng dụng Zephyr được gọi từ đâu? Nó có phải là hàm chạy đầu tiên sau khi vi điều khiển được cấp nguồn không?</b></summary>

**Đáp án:**  
Hàm `main()` **không phải** là hàm chạy đầu tiên. Sau khi cấp nguồn, CPU nạp Reset vector, chạy hàm hợp ngữ khởi tạo C runtime, sau đó vào `z_cstart()` của nhân Zephyr để khởi tạo các dịch vụ kernel và hệ thống driver (`SYS_INIT`). Cuối cùng, kernel mới tạo ra một thread có tên là "main thread" và chỉ định hàm `main()` làm hàm thực thi cho thread này.
</details>

<details>
<summary><b>Câu 2: Nếu một thread A có độ ưu tiên (priority) là -2 và một thread B có độ ưu tiên là 0, thread nào có độ ưu tiên cao hơn? Nếu thread A đang chạy vòng lặp tính toán không ngừng, thread B có cơ hội được chạy không?</b></summary>

**Đáp án:**  
Thread A có độ ưu tiên cao hơn vì `-2 < 0`. Hơn thế nữa, vì mang giá trị âm, thread A là một **Cooperative thread**. Nếu thread A không tự nguyện nhường CPU (bằng `k_yield()`, `k_msleep()`, hoặc block chờ sự kiện), nó sẽ độc chiếm CPU mãi mãi. Thread B (vốn là Preemptive thread) sẽ **không bao giờ có cơ hội được chạy**.
</details>

<details>
<summary><b>Câu 3: Tại sao trong hàm ngắt ISR của nút nhấn báo cháy, chúng ta không nên gọi trực tiếp hàm `lorawan_send()`?</b></summary>

**Đáp án:**  
Vì `lorawan_send()` là một hàm xử lý dài, có thể phải chờ bộ đệm vô tuyến, chờ khóa mutex của driver radio hoặc thực thi các phép mã hóa tốn thời gian. Gọi hàm này trong ISR sẽ vi phạm nguyên tắc giữ ISR ngắn gọn, làm nghẽn toàn bộ các ngắt hệ thống khác và có thể gây sập hệ điều hành nếu hàm vô tình gọi các API kernel không an toàn cho ngữ cảnh ngắt (ISR context).
</details>

<details>
<summary><b>Câu 4: Khi gặp lỗi MPU Fault (Memory Protection Unit) ngay sau khi ứng dụng thực hiện xong hàm `lorawan_join()`, nguyên nhân phổ biến nhất là gì và cần sửa cấu hình nào trong `prj.conf`?</b></summary>

**Đáp án:**  
Nguyên nhân phổ biến nhất là **tràn ngăn xếp (Stack Overflow)** của Main Thread. Thuật toán xử lý gói tin tham gia mạng LoRaWAN và mã hóa khóa tiêu tốn nhiều bộ nhớ ngăn xếp hơn kích thước mặc định (1024 byte). Cần sửa trong [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf) bằng cách tăng kích thước stack:
`CONFIG_MAIN_STACK_SIZE=2048` và `CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048`.
</details>

---

## 6. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [System Initialization Levels](https://docs.zephyrproject.org/4.4.0/kernel/services/initialization/index.html)
- [Zephyr Threads & Thread States](https://docs.zephyrproject.org/4.4.0/kernel/services/threads/index.html)
- [Scheduling & Preemption Rules](https://docs.zephyrproject.org/4.4.0/kernel/services/threads/scheduling/index.html)
- [Interrupt Service Routines (ISRs)](https://docs.zephyrproject.org/4.4.0/kernel/services/interrupts/index.html)

---

| [← Chương 1: Zephyr là gì](01_zephyr_la_gi.md) | [Mục lục tổng quan](README.md) | [Chương 3: Workspace và cấu trúc ứng dụng →](03_workspace_va_cau_truc_ung_dung.md) |
| :--- | :---: | ---: |
