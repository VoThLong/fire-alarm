# TÀI LIỆU ĐẠI CƯƠNG ZEPHYR RTOS
### Dự án Hệ thống cảnh báo cháy qua LoRaWAN (RAK3172 & RAK11720)

> **Phiên bản Zephyr mục tiêu:** v4.4.0  
> **Zephyr SDK:** 1.0.1 (ARM GCC 14.3.0)  
> **Ngôn ngữ:** C / C++ (Cấu hình Kconfig & Devicetree)  
> **Đối tượng:** Lập trình viên biết C cơ bản, bắt đầu làm quen với lập trình nhúng trên hệ điều hành thời gian thực Zephyr RTOS.

---

## Giới thiệu bộ tài liệu

Bộ tài liệu này được biên soạn nhằm cung cấp nền tảng lý thuyết và thực hành có hệ thống về **Zephyr RTOS**, giúp người học hiểu được bản chất vận hành của hệ điều hành nhúng hiện đại và có khả năng tự đọc hiểu, bảo trì và phát triển mã nguồn của hai ứng dụng trong repository:

1. **`rak3172/`**: Ứng dụng LoRaWAN Class A sử dụng ngăn xếp **Semtech LoRaMac-node** thông qua subsystem chuẩn của Zephyr, chạy trên SoC STM32WLE5CC (module [RAK3172](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/rak3172.overlay) và bo thử nghiệm [NUCLEO-WL55JC1](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/nucleo_wl55jc.overlay)).
2. **`rak11720/`**: Ứng dụng LoRaWAN Class A sử dụng thư viện **Semtech LoRa Basics Modem (LBM)** trực tiếp, chạy trên MCU Ambiq Apollo3 Blue kết nối chip vô tuyến Semtech SX1262 ngoài (module [RAK11720](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/boards/rak11720.overlay)).

Tài liệu ưu tiên trả lời câu hỏi **"Vì sao hệ thống được thiết kế như vậy?"** và **"Các thành phần liên kết với nhau ra sao?"**, giúp người đọc xây dựng mô hình tư duy đúng đắn trước khi đi sâu vào các bài tập chuyên sâu.

---

## Mục lục 8 chương

| Chương | Tiêu đề | Tóm tắt nội dung chính |
| :---: | :--- | :--- |
| **01** | [Zephyr là gì và các thành phần chính](01_zephyr_la_gi.md) | Khái niệm RTOS, so sánh bare-metal vs Linux nhúng vs Zephyr, cấu trúc phân tầng (Microkernel, Driver model, Subsystems, HAL), lý do chọn Zephyr 4.4.0 cho bài toán báo cháy LoRaWAN. |
| **02** | [Quá trình khởi động và thực thi ứng dụng](02_khoi_dong_va_thuc_thi.md) | Vòng đời từ chân Reset: vector reset, `z_cstart()`, các cấp độ `SYS_INIT`, điểm vào `main()`, scheduler, thread, độ ưu tiên, ISR và nguyên tắc xử lý ngắt. |
| **03** | [Workspace và cấu trúc ứng dụng](03_workspace_va_cau_truc_ung_dung.md) | Công cụ West, manifest repository (`west.yml`), module allowlist, định danh board/qualifier, vai trò của `CMakeLists.txt`, `prj.conf`, overlay DTS và giải phẫu thư mục build. |
| **04** | [Kconfig, Devicetree và Driver Model](04_kconfig_devicetree_driver.md) | Phân biệt rành mạch Kconfig (tính năng phần mềm) và Devicetree (mô tả phần cứng); cơ chế `struct device`, `DEVICE_DT_GET()`, `device_is_ready()` và mối liên kết tay ba lúc build. |
| **05** | [Các cơ chế Kernel thường dùng](05_cac_co_che_kernel.md) | Thread, Timer (`k_timer`), Workqueue (`k_work`), Semaphore (`k_sem`), Message Queue (`k_msgq`); bảng hướng dẫn chọn cơ chế phù hợp và kiến trúc hướng sự kiện cho cảm biến báo cháy. |
| **06** | [Quan sát và tìm lỗi (Debugging & Logging)](06_quan_sat_va_tim_loi.md) | Đọc build output (RAM/Flash), kiểm tra `.config` và `zephyr.dts`, UART console, logging subsystem, tra cứu mã lỗi POSIX errno, chẩn đoán lỗi stack overflow (MPU fault) và quy trình 5 bước gỡ lỗi. |
| **07** | [Áp dụng vào project (RAK3172 & RAK11720)](07_ap_dung_vao_project.md) | Phân tích chi tiết mã nguồn hai ứng dụng `rak3172/` và `rak11720/`, khác biệt về SoC/Radio/LoRaWAN backend, cơ chế NVS context/entropy ChaCha20, bảng trạng thái kiểm chứng thực tế và lộ trình nâng cao. |
| **08** | [Vòng đời Build — Flash — Console](08_build_flash_console.md) | Bản đồ lệnh West (setup/hàng ngày/điều tra), hai pha configure-compile của `west build`, build directory như bộ nhớ đệm (flag `-d/-b/--/-t/--pristine`), `west flash` qua runner, UART console bằng picocom, và bảng sự cố build/nạp của dự án. |

---

## Bản đồ định hướng học tập

```mermaid
flowchart TD
    C1["Chương 1: Khái niệm & Kiến trúc Zephyr"] --> C2["Chương 2: Luồng Boot, Driver Init & Thread"]
    C2 --> C3["Chương 3: West Workspace, CMake & Cấu trúc File"]
    C3 --> C4["Chương 4: Kconfig, Devicetree & Driver Model"]
    C4 --> C5["Chương 5: Các cơ chế Kernel (Timer, Work, Sem, Queue)"]
    C5 --> C6["Chương 6: Logging, Build Report & Chẩn đoán lỗi"]
    C6 --> C7["Chương 7: Đọc hiểu và phân tích rak3172/ & rak11720/"]
    C7 --> C8["Chương 8: Vòng đời Build — Flash — Console"]

    subgraph CoreFoundations ["Nền tảng lý thuyết hệ điều hành"]
        C1
        C2
    end

    subgraph BuildSystem ["Công cụ và Cấu hình biên dịch"]
        C3
        C4
    end

    subgraph PracticalKernel ["Lập trình ứng dụng & Debug"]
        C5
        C6
    end

    subgraph CaseStudies ["Thực chiến mã nguồn dự án & vận hành"]
        C7
        C8
    end
```

---

## Trạng thái kỹ thuật của repository

Để tránh hiểu nhầm khi đọc mã nguồn và tài liệu, bảng sau đây tóm tắt tình trạng kiểm chứng thực tế của dự án tại thời điểm hiện tại:

| Thành phần / Mục tiêu | Trạng thái kỹ thuật | Ghi chú & Giới hạn |
| :--- | :---: | :--- |
| **NUCLEO-WL55JC1 (`rak3172/`)** | **ĐÃ KIỂM CHỨNG PHẦN CỨNG** | Boot thành công, UART xác nhận, Settings/NVS nạp tốt, OTAA Join thành công vào TTN trên AS923-2, gửi uplink FPort 2 mang payload test (`test`) được TTN tiếp nhận (2026-09-17). |
| **RAK3172 (`rak3172/`)** | **MỚI BUILD THÀNH CÔNG** | `west build -d build/rak3172 rak3172` đạt (FLASH 67.348 byte, RAM 12.224 byte — bản LoRaWAN đầy đủ; mốc scaffold tối thiểu cũ là 15.844/4.352 byte). Chưa nạp thành công lên phần cứng RAK thực tế. |
| **RAK11720 (`rak11720/`)** | **MỚI BUILD THÀNH CÔNG** | `west build -d build/rak11720 rak11720` đạt (FLASH 48.812 byte, RAM 25.224 byte), liên kết LBM core và porting layer. Chưa nạp và chưa kiểm chứng radio SX1262 trên phần cứng thực. |
| **Cảm biến khói/nhiệt & Còi** | **THIẾT KẾ DỰ KIẾN** | Các file overlay hiện tại chỉ chứa chú thích. Chưa có sơ đồ mạch, kiểu tín hiệu và pinout phần cứng nên chưa cấu hình driver cảm biến. |
| **Lưu DevNonce qua mất nguồn** | **CHƯA ĐỐI CHIẾU** | Partition NVS đã được bật và ghi nhận build hợp lệ; việc đối chiếu giá trị DevNonce không bị reset sau chu kỳ ngắt nguồn đột ngột chưa được đo đạc thực nghiệm. |

> Ghi chú 2026-11-02: hai ứng dụng đã đổi tên từ `app/` → `rak3172/` và
> `app-rak11720/` → `rak11720/` trong đợt tái cấu trúc; mỗi app giờ tự khai
> báo BOARD mặc định và `ZEPHYR_MODULES` trong CMakeLists.txt của mình, build
> bằng một lệnh `west build` duy nhất. Mọi đường dẫn trong bộ tài liệu này đã
> được cập nhật theo tên mới.

---

## Hướng dẫn đọc tài liệu hiệu quả

1. **Đọc tuần tự từ Chương 1 đến Chương 8**: Các chương được thiết kế có tính kế thừa; thuật ngữ xuất hiện ở chương sau đã được định nghĩa ở chương trước.
2. **Đối chiếu song song với mã nguồn**: Mỗi chương đều dẫn link trực tiếp tới các file cấu hình và file code trong thư mục [rak3172/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/) và [rak11720/](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/). Hãy mở các file này trong trình soạn thảo để quan sát.
3. **Thực hiện câu hỏi tự kiểm tra**: Cuối mỗi chương có từ 3–5 câu hỏi kèm gợi ý trả lời để củng cố kiến thức trước khi chuyển sang chương mới.
4. **Không copy/paste thông tin nhạy cảm**: Tuyệt đối không lưu các khóa mạng LoRaWAN (AppKey, NwkKey) hay DevEUI của thiết bị thực vào tài liệu hoặc commit lên Git công khai.

---

> Chuyển đến nội dung đầu tiên: **[Chương 1: Zephyr là gì và các thành phần chính →](01_zephyr_la_gi.md)**
