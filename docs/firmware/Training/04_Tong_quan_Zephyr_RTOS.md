# TỔNG QUAN VỀ ZEPHYR RTOS

> **Phạm vi tài liệu:** Giới thiệu kiến trúc và các khái niệm kỹ thuật của Zephyr cần cho một ứng dụng cảm biến kết nối không dây. Phần cấu hình riêng cho RAK3172 được để lại cho tài liệu sau.

## 1. RTOS là gì?

RTOS là hệ điều hành dành cho hệ thống cần phản ứng với sự kiện trong những giới hạn thời gian xác định. “Real-time” không đồng nghĩa với “chạy thật nhanh”; điểm cốt lõi là khả năng tổ chức tác vụ và dự đoán thời điểm hệ thống phản hồi.

Trong chương trình bare-metal đơn giản, ứng dụng thường chạy một vòng lặp vô hạn:

```text
Khởi tạo
   ↓
Đọc cảm biến
   ↓
Xử lý trạng thái
   ↓
Gửi dữ liệu
   ↓
Delay
   └──────── quay lại
```

Cách này phù hợp với chương trình nhỏ nhưng trở nên khó quản lý khi hệ thống đồng thời phải:

- Đọc nhiều cảm biến theo chu kỳ khác nhau.
- Phản ứng với interrupt.
- Điều khiển còi và đèn.
- Gửi dữ liệu không dây.
- Lưu trạng thái.
- Theo dõi lỗi và watchdog.
- Tiết kiệm năng lượng.

RTOS cung cấp scheduler và các kernel object để chia hệ thống thành những phần có trách nhiệm rõ ràng.

## 2. Zephyr là gì?

Zephyr là hệ điều hành mã nguồn mở dành cho thiết bị nhúng và IoT có tài nguyên giới hạn. Nó gồm kernel nhỏ, driver model, build system và nhiều subsystem như logging, settings, power management, networking và các giao thức kết nối.

Zephyr không phải Linux thu nhỏ:

- Ứng dụng và kernel thường được build thành một firmware image.
- Phần cứng được mô tả chủ yếu tại compile time.
- Tính năng không cần thiết có thể bị loại khỏi image.
- Hệ thống có thể chạy trên MCU không có MMU.

Zephyr sử dụng giấy phép Apache 2.0 và hỗ trợ nhiều kiến trúc như Arm, RISC-V, x86 và các họ khác.

## 3. Kiến trúc tổng quát

```text
Application
    │
    ├── Business logic
    ├── Sensor processing
    └── Communication logic
             │
Zephyr subsystems and APIs
    ├── Kernel services
    ├── Device drivers
    ├── Logging / Settings
    ├── Power management
    └── Connectivity stacks
             │
Board / SoC / Hardware
```

Application nên sử dụng API chung thay vì thao tác trực tiếp thanh ghi ở mọi nơi. Driver và mô tả board giúp tách logic ứng dụng khỏi chi tiết phần cứng.

## 4. Kernel và scheduler

Kernel Zephyr quản lý CPU giữa các thread và xử lý các trạng thái chờ. Mỗi thread có:

- Entry function.
- Stack riêng.
- Thread control block.
- Priority.
- Trạng thái thực thi.

Scheduler chọn thread sẵn sàng có priority phù hợp để chạy. Zephyr hỗ trợ cooperative và preemptive thread:

- **Cooperative:** tiếp tục chạy cho đến khi tự nhường CPU, block hoặc kết thúc.
- **Preemptive:** có thể bị thread ưu tiên cao hơn giành CPU.

Priority thấp hơn về giá trị số có mức ưu tiên cao hơn trong Zephyr. Quy tắc này dễ bị hiểu ngược nên cần ghi chú rõ khi thiết kế.

## 5. Thread

Thread phù hợp với công việc độc lập, kéo dài hoặc cần block chờ sự kiện. Ví dụ:

- Thread quản lý truyền thông.
- Thread xử lý dữ liệu cảm biến.
- Thread giao diện hoặc shell.

Mỗi thread cần stack riêng, nên tạo quá nhiều thread sẽ tốn RAM. Trên MCU nhỏ, không nên biến mỗi chức năng thành một thread nếu timer, callback hoặc work item đã đủ.

Một thiết kế tốt xác định rõ:

- Thread nào thực sự cần tồn tại.
- Priority của từng thread.
- Stack size và stack usage.
- Dữ liệu được chia sẻ bằng cách nào.
- Công việc nào có thể block.

## 6. Interrupt Service Routine

ISR chạy khi phần cứng phát interrupt, chẳng hạn GPIO đổi mức hoặc ngoại vi hoàn thành thao tác. ISR nên ngắn:

1. Ghi nhận sự kiện.
2. Xóa cờ interrupt nếu cần.
3. Đánh thức thread hoặc submit work.
4. Kết thúc nhanh.

Không nên xử lý cảm biến phức tạp, format payload dài hoặc thực hiện truyền mạng ngay trong ISR. ISR kéo dài làm tăng latency của các interrupt khác và có nhiều giới hạn về API được phép gọi.

## 7. Workqueue

Workqueue cho phép đưa công việc ra khỏi ISR hoặc callback và thực thi trong ngữ cảnh thread. Một work item chứa handler; khi được submit, handler chạy trên workqueue thread.

Workqueue phù hợp với:

- Debounce nút nhấn hoặc tín hiệu cảm biến.
- Xử lý tiếp sau interrupt.
- Công việc trì hoãn.
- Gom nhiều sự kiện trước khi xử lý.

Zephyr có system workqueue, nhưng ứng dụng có thể tạo workqueue riêng nếu cần priority hoặc stack độc lập. Không nên đưa một handler block rất lâu vào system workqueue vì nó có thể trì hoãn các work item khác.

## 8. Timer

Kernel timer phát sự kiện khi hết thời gian và có thể chạy một lần hoặc định kỳ. Timer phù hợp để đánh dấu thời điểm, nhưng callback timer cũng phải ngắn.

Mẫu thường dùng:

```text
Timer hết hạn
    ↓
Submit work hoặc signal semaphore
    ↓
Thread/work handler đọc cảm biến và xử lý
```

Đối với heartbeat, timer có thể kích hoạt công việc tạo bản tin định kỳ. Tuy nhiên chu kỳ thực tế cần tính đến sleep, thời gian join mạng và trạng thái radio.

## 9. Đồng bộ và truyền dữ liệu

Zephyr cung cấp nhiều kernel object:

- **Semaphore:** báo hiệu tài nguyên hoặc sự kiện.
- **Mutex:** bảo vệ tài nguyên dùng chung giữa các thread.
- **Message queue:** truyền các bản ghi có kích thước cố định.
- **FIFO/queue:** truyền phần tử theo hàng đợi.
- **Event:** biểu diễn nhiều cờ sự kiện.
- **Poll:** chờ một trong nhiều sự kiện.

Ví dụ cho đề tài:

```text
Sensor handler
    │ alarm_event
    ▼
Message queue
    ▼
Communication worker
    ▼
LoRaWAN uplink
```

Message queue giúp tách thời điểm phát hiện cảnh báo khỏi thời điểm radio có thể gửi. Cần xác định xử lý khi queue đầy: bỏ bản tin cũ, gộp trạng thái hay báo lỗi.

## 10. Device driver model

Zephyr dùng device model thống nhất để application làm việc với GPIO, I2C, SPI, ADC, sensor và các ngoại vi khác. Driver được khởi tạo theo cấu hình build và Devicetree.

Application thường nhận một device object và gọi API của subsystem tương ứng. Điều này giúp code ít phụ thuộc hơn vào thanh ghi của một MCU cụ thể.

Không phải mọi phần cứng đều tự động được hỗ trợ. Cần đồng thời có:

- Driver phù hợp.
- Devicetree node đúng.
- Kconfig bật driver/subsystem.
- Pin và clock đúng cho board.

## 11. Devicetree

Devicetree mô tả **phần cứng tồn tại và cách nó được nối**. Nó có thể mô tả:

- CPU và ngoại vi on-chip.
- GPIO controller.
- Bus I2C/SPI/UART.
- Sensor trên bus.
- Pin assignment.
- Interrupt.
- Clock và memory region.
- Alias hoặc chosen node.

Các file thường gặp:

- `.dts`: mô tả board chính.
- `.dtsi`: phần mô tả được include và dùng chung.
- `.overlay`: thay đổi hoặc bổ sung phần cứng cho application.
- `.yaml`: binding mô tả thuộc tính hợp lệ của một loại device.

Devicetree được xử lý lúc build. Nó không phải file cấu hình được firmware tự đọc khi đang chạy.

## 12. Kconfig

Kconfig mô tả **tính năng phần mềm nào được build vào firmware**. Cấu hình application thường đặt trong `prj.conf` và có thể được bổ sung theo board hoặc build variant.

Ví dụ về ý nghĩa, chưa phải cấu hình cuối cùng của đề tài:

```ini
CONFIG_GPIO=y
CONFIG_SENSOR=y
CONFIG_LOG=y
```

Kconfig giải quyết câu hỏi “build tính năng nào”, còn Devicetree giải quyết câu hỏi “phần cứng nào tồn tại và được nối ra sao”.

| Câu hỏi | Công cụ chính |
|---|---|
| Board có sensor nào? | Devicetree |
| Sensor nằm trên bus nào, địa chỉ nào? | Devicetree |
| Có build sensor subsystem không? | Kconfig |
| Có bật logging không? | Kconfig |
| GPIO nào là alarm output? | Devicetree/overlay |

Nhầm hai vai trò này là nguyên nhân phổ biến khiến project build được nhưng thiết bị không hoạt động, hoặc node Devicetree có nhưng driver không được tạo.

## 13. Build system

Zephyr phối hợp nhiều công cụ:

- **West:** quản lý workspace, module và lệnh build/flash.
- **CMake:** tạo cấu hình build.
- **Ninja:** thực thi các bước biên dịch nhanh.
- **Kconfig:** giải quyết cấu hình phần mềm.
- **Devicetree:** tạo mô tả phần cứng đã biên dịch.
- **Toolchain:** compiler, linker và các công cụ nhị phân.

Luồng build khái quát:

```text
Application source + prj.conf + board/overlay
                    ↓
          CMake / Kconfig / Devicetree
                    ↓
              Compiler + Linker
                    ↓
             zephyr.elf / zephyr.bin
```

`west build` không phải compiler; nó điều phối quy trình build và gọi các công cụ bên dưới.

## 14. Cấu trúc application cơ bản

Một application Zephyr nhỏ thường có:

```text
project/
├── CMakeLists.txt
├── prj.conf
├── app.overlay
└── src/
    └── main.c
```

- `CMakeLists.txt`: khai báo project và source.
- `prj.conf`: bật/tắt tính năng Zephyr.
- `app.overlay`: mô tả phần cứng bổ sung hoặc thay đổi board.
- `src/main.c`: entry point và logic ứng dụng.

Khi project lớn hơn nên tách module như sensor manager, alarm manager, communication và storage thay vì dồn toàn bộ vào `main.c`.

## 15. Logging

Logging giúp quan sát trạng thái hệ thống mà không phải tự viết toàn bộ cơ chế debug. Zephyr hỗ trợ nhiều mức log và backend khác nhau.

Các nguyên tắc:

- Dùng module log riêng cho từng thành phần.
- Không log khóa bảo mật.
- Hạn chế log trong đường thời gian nhạy cảm.
- Có thể giảm log level ở bản release.
- Theo dõi lỗi trả về thay vì chỉ in “failed”.

Ví dụ thông tin hữu ích:

- Sensor initialization thành công hay thất bại.
- Trạng thái join mạng.
- Event cảnh báo và sequence number.
- Kết quả gửi uplink.
- Reset reason và lỗi lưu trữ.

Logging quá nhiều có thể tăng kích thước firmware, tốn thời gian CPU và làm thay đổi timing của hệ thống.

## 16. Settings và lưu trữ không mất dữ liệu

Một thiết bị LoRaWAN có trạng thái cần tồn tại qua reset, ví dụ nonce, counter hoặc cấu hình ứng dụng. Zephyr cung cấp Settings và các backend lưu trữ không bay hơi.

Không nên ghi flash sau mỗi vòng lặp mà không tính tuổi thọ erase/write. Cần xác định:

- Dữ liệu nào bắt buộc phải lưu.
- Khi nào commit.
- Xử lý mất điện giữa lúc ghi.
- Version cấu trúc dữ liệu.
- Khôi phục khi dữ liệu hỏng.

## 17. Power management

Zephyr có cơ chế quản lý nguồn ở mức hệ thống và device. Mục tiêu là cho CPU và ngoại vi vào trạng thái tiết kiệm khi không có công việc.

Để tiết kiệm năng lượng thực sự cần phối hợp:

- Không busy-wait không cần thiết.
- Dùng sleep/block thay vì polling liên tục.
- Tắt hoặc suspend peripheral khi không dùng.
- Thiết kế chu kỳ cảm biến hợp lý.
- Giảm airtime của radio.
- Đo dòng thực tế ở các trạng thái.

RTOS không tự động làm thiết bị tiết kiệm pin nếu application liên tục đánh thức CPU hoặc giữ ngoại vi hoạt động.

## 18. Quản lý bộ nhớ

MCU có RAM và flash giới hạn. Các nguồn tiêu thụ RAM quan trọng gồm:

- Stack của từng thread.
- Buffer truyền thông.
- Queue và object kernel.
- Driver/subsystem được bật.
- Logging buffer.

Stack quá nhỏ gây overflow; stack quá lớn gây lãng phí RAM. Cần dùng build report và stack analysis để điều chỉnh sau khi chương trình chạy ổn định.

Thiết kế module và Kconfig tối giản đặc biệt quan trọng đối với board có ít RAM/flash.

## 19. Gợi ý kiến trúc cho đề tài

Chưa gắn với driver cụ thể, application có thể được tổ chức ở mức logic:

```text
GPIO/Sensor interrupt or periodic timer
                 ↓
          Sensor processing
                 ↓
            Alarm state
          ┌──────┴──────┐
          ↓             ↓
   Local buzzer      Event queue
                            ↓
                 Communication worker
                            ↓
                    LoRaWAN subsystem
```

Các nguyên tắc:

- Cảnh báo tại chỗ không phụ thuộc kết nối mạng.
- ISR chỉ báo hiệu, không thực hiện toàn bộ logic.
- Communication không chặn việc đọc cảm biến.
- Alarm state được duy trì độc lập với một packet đơn lẻ.
- Mọi lỗi khởi tạo và gửi dữ liệu đều được ghi nhận.

## 20. Những nội dung để dành cho tài liệu RAK3172

Tài liệu này chưa kết luận:

- Board target và phiên bản Zephyr cụ thể.
- Driver radio được sử dụng.
- Cấu hình region/Kconfig thực tế.
- Devicetree overlay cho breakout board và sensor.
- Cách nạp/debug RAK3172.
- LoRaWAN stack/backend cụ thể.
- Kết quả flash, join và gửi packet.

Các nội dung trên phải được viết sau khi lỗi hiện tại được xác định và build trên phần cứng được kiểm chứng.

## 21. Tài liệu tham khảo

1. [Zephyr Project – Introduction](https://docs.zephyrproject.org/latest/introduction/index.html)
2. [Zephyr Project – Kernel Services](https://docs.zephyrproject.org/latest/kernel/services/index.html)
3. [Zephyr Project – Threads](https://docs.zephyrproject.org/latest/kernel/services/threads/index.html)
4. [Zephyr Project – Workqueue Threads](https://docs.zephyrproject.org/latest/kernel/services/threads/workqueue.html)
5. [Zephyr Project – Timers](https://docs.zephyrproject.org/latest/kernel/services/timing/timers.html)
6. [Zephyr Project – Kconfig](https://docs.zephyrproject.org/latest/build/kconfig/index.html)
7. [Zephyr Project – Devicetree](https://docs.zephyrproject.org/latest/build/dts/index.html)
8. [Zephyr Project – Logging](https://docs.zephyrproject.org/latest/services/logging/index.html)

