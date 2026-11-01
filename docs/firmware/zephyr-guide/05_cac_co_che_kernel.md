# Chương 5: Các cơ chế Kernel thường dùng

> **Mục tiêu học tập:**
> - Nắm vững bản chất, cơ chế hoạt động và chi phí bộ nhớ của 5 công cụ kernel cốt lõi: **Thread**, **Timer**, **Workqueue**, **Semaphore** và **Message Queue**.
> - Hiểu rõ sự khác biệt giữa ngữ cảnh ngắt (ISR context) và ngữ cảnh luồng (Thread context) khi sử dụng các dịch vụ này.
> - Xây dựng được tư duy lựa chọn đúng cơ chế cho từng tác vụ cụ thể trong một ứng dụng IoT nhúng (Ma trận quyết định).
> - Phân tích kiến trúc luồng dữ liệu hướng sự kiện (Event-driven) cho hệ thống cảm biến báo cháy truyền thông LoRaWAN.
>
> **Kiến thức cần có:**
> - Khái niệm luồng (Thread) và ngắt (ISR) đã học ở [Chương 2](02_khoi_dong_va_thuc_thi.md).
> - Cấu trúc dữ liệu hàng đợi (Queue FIFO) và cơ chế bộ đệm vòng (Ring Buffer).

---

## 1. Tổng quan các cơ chế Kernel trong Zephyr

Trong một ứng dụng nhúng bare-metal đơn giản, lập trình viên thường dùng các biến cờ toàn cục kiểu `volatile int flag = 0;` để truyền tín hiệu giữa hàm ngắt và vòng lặp chính. Cách làm này ẩn chứa rủi ro tranh chấp dữ liệu (Race Condition) và buộc CPU phải liên tục thăm dò (Busy-waiting/Polling), làm tiêu hao năng lượng pin.

Zephyr Kernel cung cấp một bộ công cụ đồng bộ hóa và truyền thông tin liên luồng (Inter-Process Communication - IPC) được tối ưu hóa ở mức mã máy, cho phép CPU ngủ yên cho đến khi có sự kiện thực sự cần xử lý.

```mermaid
graph TD
    classDef sync fill:#e3f2fd,stroke:#1565c0,stroke-width:2px;
    classDef comm fill:#e8f8f5,stroke:#117a65,stroke-width:2px;
    classDef sched fill:#fef9e7,stroke:#b7950b,stroke-width:2px;

    KernelObjects["CÁC CƠ CHẾ KERNEL THƯỜNG DÙNG"]

    subgraph Scheduling ["Thực thi tác vụ"]
        Th["Thread (Luồng độc lập)"]:::sched
        Wq["Workqueue (Hàng đợi công việc)"]:::sched
    end

    subgraph Timing ["Quản lý thời gian"]
        Tm["Timer (Bộ định thời gian)"]:::sched
    end

    subgraph Synchronization ["Báo hiệu & Đồng bộ"]
        Sem["Semaphore (Báo tín hiệu / Đếm tài nguyên)"]:::sync
    end

    subgraph DataPassing ["Truyền nhận dữ liệu"]
        MsgQ["Message Queue (Hàng đợi tin nhắn cố định)"]:::comm
    end

    KernelObjects --> Scheduling
    KernelObjects --> Timing
    KernelObjects --> Synchronization
    KernelObjects --> DataPassing
```

---

## 2. Chi tiết 5 cơ chế Kernel cốt lõi

### 2.1. Thread (Luồng thực thi độc lập)

- **Bản chất:** Là một đơn vị thực thi mã nguồn có ngăn xếp (stack) riêng và độ ưu tiên riêng, được bộ lập lịch phân bổ thời gian CPU.
- **Khai báo tĩnh:**
  ```c
  #define SENSOR_STACK_SIZE 1024
  #define SENSOR_PRIORITY    7

  void sensor_thread_entry(void *p1, void *p2, void *p3) {
      while (1) {
          /* Đọc cảm biến mỗi 5 giây */
          k_msleep(5000);
      }
  }

  K_THREAD_DEFINE(sensor_tid, SENSOR_STACK_SIZE,
                  sensor_thread_entry, NULL, NULL, NULL,
                  SENSOR_PRIORITY, 0, 0);
  ```
- **Chi phí bộ nhớ:** **Rất đắt đỏ về RAM!** Mỗi thread buộc phải có một vùng nhớ RAM dành riêng làm Stack (thường từ 1024 đến 4096 byte tùy thuộc vào độ phức tạp của các biến cục bộ và hàm gọi lồng nhau).
- **Khi nào nên dùng:** Chỉ tạo thread riêng cho các tác vụ:
  1. Có vòng đời kéo dài liên tục suốt quá trình chạy máy.
  2. Cần thực hiện các thao tác bị nghẽn (blocking) trong thời gian dài (như chờ nhận gói tin từ mạng).
  3. Đòi hỏi độ ưu tiên đặc biệt cao hoặc độc lập hoàn toàn với các phần còn lại.

---

### 2.2. Kernel Timer (`k_timer`)

- **Bản chất:** Là bộ đếm thời gian của kernel, kích hoạt một hàm callback khi hết một khoảng thời gian định trước (chạy một lần hoặc lặp lại theo chu kỳ).
- **Khai báo tĩnh:**
  ```c
  void heartbeat_timer_handler(struct k_timer *timer_id)
  {
      /* CẢNH BÁO: Hàm này chạy trong ngữ cảnh NGẮT (ISR)! */
  }

  K_TIMER_DEFINE(heartbeat_timer, heartbeat_timer_handler, NULL);

  /* Bắt đầu đếm: hết hạn sau 10 giây, sau đó lặp lại mỗi 60 giây */
  k_timer_start(&heartbeat_timer, K_SECONDS(10), K_SECONDS(60));
  ```
- **Lưu ý sống còn:** Hàm xử lý hết hạn (`heartbeat_timer_handler`) được thực thi trong **ngữ cảnh ngắt hệ thống (System Timer ISR)**. Do đó:
  > [!CAUTION]
  > Tuyệt đối không được gọi `k_msleep()`, không được gọi API mã hóa nặng hoặc các hàm gửi tin mạng `lorawan_send()` bên trong hàm callback của Timer!
- **Mẫu thiết kế chuẩn:** Trong hàm callback của timer, chỉ thực hiện báo hiệu (signal) thông qua Semaphore hoặc gửi một công việc vào Workqueue.

---

### 2.3. Workqueue (Hàng đợi công việc)

- **Bản chất:** Workqueue là một giải pháp cực kỳ thông minh của Zephyr nhằm **tiết kiệm RAM**. Thay vì mỗi ngoại vi phải tạo một thread riêng tốn hàng nghìn byte RAM cho stack, Zephyr tạo ra một thread dùng chung gọi là **System Workqueue**. Các driver hoặc ứng dụng chỉ cần định nghĩa các phần việc nhỏ (`struct k_work`), sau đó nộp (submit) vào hàng đợi để thread này lần lượt xử lý.
- **Khai báo và sử dụng:**
  ```c
  struct k_work sensor_work;

  void sensor_work_handler(struct k_work *work)
  {
      /* Hàm này chạy trong ngữ cảnh THREAD của System Workqueue! */
      /* Có thể gọi các hàm đọc cảm biến I2C, tính toán số học */
  }

  /* Khởi tạo work item */
  k_work_init(&sensor_work, sensor_work_handler);

  /* Nộp công việc vào hàng đợi (an toàn khi gọi từ ISR hoặc Timer) */
  k_work_submit(&sensor_work);
  ```
- **Kích thước ngăn xếp:** Trong [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf#L10), dự án cấu hình:
  `CONFIG_SYSTEM_WORKQUEUE_STACK_SIZE=2048`  
  Điều này đảm bảo System Workqueue có đủ bộ nhớ để chạy các tác vụ nền của ngăn xếp LoRaMac-node.
- **Quy tắc:** Mặc dù chạy trong ngữ cảnh thread, các tác vụ trong Workqueue không nên `k_msleep()` quá lâu, vì nó sẽ khiến các công việc khác đang xếp hàng phía sau bị trễ theo.

---

### 2.4. Semaphore (`k_sem`)

- **Bản chất:** Là một bộ đếm nguyên tử (atomic counter) dùng để báo hiệu (signaling) sự kiện hoặc đếm số lượng tài nguyên khả dụng.
  - `k_sem_give()`: Tăng giá trị biến đếm lên 1 và đánh thức thread đang chờ. **Hàm này an toàn tuyệt đối khi gọi từ trong ngắt (ISR)!**
  - `k_sem_take()`: Giảm giá trị biến đếm đi 1. Nếu biến đếm đang bằng 0, thread gọi hàm sẽ chuyển sang trạng thái ngủ (Waiting) để nhường CPU cho thread khác cho đến khi có tín hiệu hoặc hết thời gian timeout.
- **Minh chứng thực tế trong dự án ([rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c)):**
  Ứng dụng RAK11720 sử dụng semaphore nhị phân (giá trị khởi tạo 0, tối đa 1) để đồng bộ giữa ngắt phần cứng của chip SX1262 và luồng xử lý modem:
  ```c
  /* Dòng 26: Khai báo semaphore tên lbm_wake, ban đầu bằng 0, tối đa 1 */
  K_SEM_DEFINE(lbm_wake, 0, 1);

  /* Dòng 28-31: Khi chip vô tuyến phát ngắt phần cứng, hàm này chạy tức thì trong ISR */
  void __wrap_smtc_modem_hal_user_lbm_irq(void)
  {
      k_sem_give(&lbm_wake); /* Đánh thức luồng chính, thoát ISR ngay lập tức! */
  }

  /* Dòng 129-135 trong hàm main(): */
  while (true) {
      uint32_t delay_ms = smtc_modem_run_engine();

      if (!smtc_modem_is_irq_flag_pending()) {
          /* Ngủ chờ sự kiện ngắt từ radio hoặc chờ timeout từ modem */
          (void)k_sem_take(&lbm_wake, K_MSEC(MIN(delay_ms, 1000U)));
      }
  }
  ```
  Nhờ có `k_sem_take(&lbm_wake, ...)`, CPU của vi điều khiển Apollo3 không phải chạy vòng lặp vô nghĩa mà hoàn toàn rơi vào trạng thái ngủ sâu, giúp tiết kiệm tối đa năng lượng pin!

---

### 2.5. Message Queue (`k_msgq`)

- **Bản chất:** Là một hàng đợi vòng dạng FIFO (First-In, First-Out) an toàn luồng (thread-safe), cho phép truyền các thông điệp có kích thước cố định giữa các luồng hoặc từ ngắt sang luồng.
- **Khai báo và sử dụng:**
  ```c
  /* Định nghĩa cấu trúc bản tin cảnh báo */
  struct alarm_event {
      uint8_t  sensor_type;   /* 1: Khói, 2: Nhiệt độ */
      uint16_t sensor_value;  /* Giá trị đo được */
      uint32_t timestamp;     /* Thời điểm phát hiện */
  };

  /* Khởi tạo hàng đợi chứa tối đa 10 bản tin, mỗi bản tin sizeof(struct alarm_event) */
  K_MSGQ_DEFINE(alarm_msgq, sizeof(struct alarm_event), 10, 4);

  /* Đẩy dữ liệu vào hàng đợi (an toàn trong ISR nếu timeout là K_NO_WAIT) */
  struct alarm_event evt = { .sensor_type = 1, .sensor_value = 450 };
  k_msgq_put(&alarm_msgq, &evt, K_NO_WAIT);

  /* Rút dữ liệu ra trong thread truyền thông LoRa (ngủ chờ nếu hàng đợi rỗng) */
  struct alarm_event rx_evt;
  k_msgq_get(&alarm_msgq, &rx_evt, K_FOREVER);
  ```
- **Khi nào nên dùng:** Khi bạn cần truyền dữ liệu thực tế (dữ liệu đo được, gói tin, trạng thái) chứ không chỉ đơn thuần là một tín hiệu đánh thức rỗng như Semaphore.

---

## 3. Ma trận quyết định: "Khi nào dùng cơ chế nào?"

| Nhu cầu của bài toán | Cơ chế tối ưu | Lý do kỹ thuật |
| :--- | :---: | :--- |
| Muốn báo cho một thread biết một sự kiện phần cứng vừa xảy ra từ ISR | **Semaphore (`k_sem`)** | Cực nhẹ, an toàn trong ISR, không tốn bộ nhớ đệm, đánh thức thread gần như tức thì. |
| Muốn truyền gói tin hoặc cấu trúc dữ liệu từ cảm biến sang luồng gửi LoRa | **Message Queue (`k_msgq`)** | Quản lý bộ đệm tự động, bảo đảm dữ liệu không bị ghi đè (thread-safe), thứ tự FIFO rõ ràng. |
| Muốn thực hiện một tác vụ đọc cảm biến định kỳ mỗi 10 giây | **Timer (`k_timer`) + Workqueue** | Timer kiểm soát thời gian chính xác; khi hết hạn thì submit vào System Workqueue để xử lý mà không cần tạo thêm thread riêng. |
| Cần xử lý ngắt phức tạp kéo dài 50 ms (đọc chuỗi thanh ghi) | **Workqueue (`k_work`)** | Đưa việc ra khỏi ngữ cảnh ngắt để không chặn các ngắt hệ thống khác; tiết kiệm RAM vì dùng chung thread hệ thống. |
| Chạy ngăn xếp mạng LoRaWAN hoặc giao diện điều khiển dòng lệnh Shell | **Thread riêng (`k_thread`)** | Tác vụ phức tạp, chứa nhiều biến cục bộ và các lời gọi hàm block độc lập lâu dài. |

---

## 4. Kiến trúc hướng sự kiện cho hệ thống báo cháy LoRaWAN

Áp dụng các cơ chế trên vào bài toán báo cháy của repository ([docs/firmware/ARCHITECTURE.md](file:///home/dashtrad/Documents/fire-alarm_lorawan/docs/firmware/ARCHITECTURE.md#L43-L59)):

```mermaid
sequenceDiagram
    autonumber
    actor Sensor as Cảm biến Khói / Lửa (Phần cứng)
    participant ISR as GPIO ISR (Ngữ cảnh Ngắt)
    participant Buzzer as Bộ điều khiển Còi tại chỗ
    participant MsgQ as Message Queue (Hàng đợi sự kiện)
    participant LoRaTh as LoRaWAN Worker Thread
    actor Gateway as Trạm thu Gateway / The Things Network

    Sensor->>ISR: Chân tín hiệu chuyển mức HIGH (Có khói!)
    activate ISR
    Note over ISR: ƯU TIÊN SỐ 1: BÁO ĐỘNG TẠI CHỖ
    ISR->>Buzzer: Kích hoạt còi hú ngay lập tức (Bật chân GPIO)
    Note over ISR: ƯU TIÊN SỐ 2: GHI NHẬN SỰ KIỆN MẠNG
    ISR->>MsgQ: k_msgq_put(&alarm_msgq, &evt, K_NO_WAIT)
    ISR->>Sensor: Thoát ngắt trong < 5 micro-giây
    deactivate ISR

    Note over LoRaTh: Luồng LoRa thức dậy vì MsgQ có dữ liệu
    MsgQ->>LoRaTh: k_msgq_get(&alarm_msgq, &evt, K_FOREVER)
    activate LoRaTh
    LoRaTh->>LoRaTh: Đóng gói Payload cảnh báo (FPort 2)
    LoRaTh->>LoRaTh: Gọi lorawan_send() / smtc_modem_request_uplink()
    LoRaTh->>Gateway: Phát sóng vô tuyến LoRa RF
    deactivate LoRaTh
```

### Điểm mấu chốt của thiết kế này:
1. **Tính độc lập tuyệt đối:** Dù mạng LoRaWAN chưa join được, hoặc đang bận phát sóng, còi báo động tại chỗ vẫn hú ngay trong tích tắc nhờ được kích hoạt trực tiếp từ ngắt phần cứng.
2. **Khả năng chịu tải:** Nếu khói liên tục kích hoạt ngắt, các sự kiện cảnh báo được xếp hàng ngăn nắp trong `Message Queue` mà không làm nghẽn CPU hay làm mất mát trạng thái báo động.

---

## 5. Tóm tắt chương

- **Thread** là đơn vị thực thi độc lập nhưng tiêu tốn nhiều RAM cho ngăn xếp (Stack). Cần cân nhắc kỹ trước khi tạo thêm thread mới trên vi điều khiển nhỏ.
- **Timer** cung cấp bộ đếm chu kỳ; callback của timer chạy trong ngữ cảnh ngắt hệ thống, do đó tuyệt đối không được gọi các hàm gây ngủ hay tính toán nặng.
- **Workqueue** (đặc biệt là System Workqueue) là giải pháp chia sẻ luồng thực thi lý tưởng để tiết kiệm RAM cho các công việc không thường xuyên.
- **Semaphore** là công cụ đánh thức đơn giản và an toàn nhất giữa ISR và Thread (đã được chứng minh trong mã nguồn của bo RAK11720).
- **Message Queue** là cầu nối truyền dữ liệu dạng khối (fixed-size) an toàn, loại bỏ hiện tượng tranh chấp dữ liệu mà không cần khóa mutex phức tạp.

---

## 6. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Tại sao trong các dự án vi điều khiển nhúng chạy Zephyr, các kỹ sư thường ưa chuộng sử dụng Workqueue hơn là tạo ra nhiều Thread riêng biệt cho từng cảm biến?</b></summary>

**Đáp án:**  
Bởi vì mỗi Thread bắt buộc phải sở hữu một vùng nhớ Stack riêng trong RAM (thường tối thiểu 1–2 KB). Vi điều khiển nhúng thường chỉ có vài chục KB RAM. Nếu mỗi cảm biến hoặc nút bấm tạo một thread riêng, RAM sẽ cạn kiệt rất nhanh. Workqueue cho phép hàng chục ngoại vi dùng chung **một luồng thực thi duy nhất** (System Workqueue thread), giúp tiết kiệm phần lớn dung lượng RAM cho hệ thống.
</details>

<details>
<summary><b>Câu 2: Bạn viết một hàm callback cho `k_timer` để định kỳ mỗi 30 giây gửi một gói tin lên mạng qua hàm `lorawan_send()`. Thiết kế này có hợp lệ không? Vì sao?</b></summary>

**Đáp án:**  
Thiết kế này **hoàn toàn không hợp lệ và rất nguy hiểm**. Hàm callback của `k_timer` chạy trong ngữ cảnh ngắt của bộ đếm thời gian hệ thống (ISR context). Hàm `lorawan_send()` là một hàm xử lý dài, có thể phải chờ bộ đệm vô tuyến hoặc gọi các cơ chế đồng bộ gây block. Gọi `lorawan_send()` trong ngữ cảnh ngắt sẽ làm sập hệ thống (Kernel Panic) hoặc treo toàn bộ hệ điều hành.  
*Cách sửa:* Trong callback timer, chỉ gọi `k_work_submit()` để đẩy công việc sang Workqueue hoặc cấp Semaphore để đánh thức một thread truyền thông thực hiện việc gửi.
</details>

<details>
<summary><b>Câu 3: Trong mã nguồn `rak11720/src/main.c`, cơ chế nào đã được lập trình viên sử dụng để đưa CPU của MCU vào trạng thái ngủ khi không có gói tin vô tuyến cần xử lý?</b></summary>

**Đáp án:**  
Lập trình viên sử dụng Semaphore `lbm_wake` kết hợp hàm `k_sem_take(&lbm_wake, K_MSEC(MIN(delay_ms, 1000U)))` bên trong vòng lặp `while(true)` của hàm `main()`. Khi không có cờ ngắt phần cứng từ chip vô tuyến SX1262, thread sẽ block và CPU tự động đi vào trạng thái tiết kiệm năng lượng cho đến khi chip radio phát ngắt kích hoạt hàm `__wrap_smtc_modem_hal_user_lbm_irq()` gọi `k_sem_give(&lbm_wake)`.
</details>

<details>
<summary><b>Câu 4: Điểm khác nhau căn bản giữa Semaphore và Message Queue là gì?</b></summary>

**Đáp án:**  
- **Semaphore:** Chỉ dùng để báo hiệu (signaling) sự kiện (có/không) hoặc đếm số lượng tài nguyên khả dụng; Semaphore không mang theo nội dung dữ liệu.
- **Message Queue:** Vừa có chức năng đồng bộ/đánh thức luồng, vừa có khả năng vận chuyển trực tiếp một bản ghi dữ liệu (data payload) có kích thước cố định qua một hàng đợi FIFO an toàn.
</details>

---

## 7. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [Zephyr Threads API](https://docs.zephyrproject.org/4.4.0/kernel/services/threads/index.html)
- [Kernel Timers API](https://docs.zephyrproject.org/4.4.0/kernel/services/timing/timers.html)
- [Workqueue Threads](https://docs.zephyrproject.org/4.4.0/kernel/services/threads/workqueue.html)
- [Semaphores API](https://docs.zephyrproject.org/4.4.0/kernel/services/synchronization/semaphores.html)
- [Message Queues API](https://docs.zephyrproject.org/4.4.0/kernel/services/data_passing/message_queues.html)

---

| [← Chương 4: Kconfig, Devicetree và driver](04_kconfig_devicetree_driver.md) | [Mục lục tổng quan](README.md) | [Chương 6: Quan sát và tìm lỗi →](06_quan_sat_va_tim_loi.md) |
| :--- | :---: | ---: |
