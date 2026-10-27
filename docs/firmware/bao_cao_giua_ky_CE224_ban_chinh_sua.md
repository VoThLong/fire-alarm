# BÁO CÁO GIỮA KÌ: THIẾT KẾ HỆ THỐNG NHÚNG
# ĐỀ TÀI: HỆ THỐNG BÁO CHÁY TỰ ĐỘNG

---

## THÔNG TIN CHUNG

* **Trường:** Trường đại học công nghệ thông tin 
* **Khoa:** Kỹ thuật máy tính
* **Môn học:** CE224 - Thiết kế hệ thống nhúng
* **Giảng viên hướng dẫn (GVHD):** Phạm Quốc Hùng
* **Nhóm:** 4 
* **Thời gian thực hiện:** Học kì I, năm học 2026-2027
* **Ngày báo cáo:** 29/10/2026

### Danh sách thành viên nhóm

| STT | Họ và tên | MSSV | Vai trò / Nhiệm vụ chính |
|:---:|:---|:---:|:---|
| 1 | Võ Thành Long | 24521025 | Trưởng nhóm - Lập trình nhúng |
| 2 | Trần Thái Khang   | 24520770 | Thiết kế phần cứng và mạch điện tử |
| 3 | Nguyễn Văn Phát     | 24521313 | Lập trình web |

---

## MỤC LỤC

- [1. TỔNG QUAN ĐỀ TÀI](#1-tổng-quan-đề-tài)
- [2. CƠ SỞ LÝ THUYẾT & CÔNG NGHỆ ÁP DỤNG](#2-cơ-sở-lý-thuyết--công-nghệ-áp-dụng)
- [3. THIẾT KẾ HỆ THỐNG](#3-thiết-kế-hệ-thống)
- [4. KẾT QUẢ THỰC HIỆN GIỮA KÌ](#4-kết-quả-thực-hiện-giữa-kì)
- [5. KHÓ KHĂN, TỒN TẠI & KẾ HOẠCH GIAI ĐOẠN CUỐI KÌ](#5-khó-khăn-tồn-tại--kế-hoạch-giai-đoạn-cuối-kì)
- [6. TÀI LIỆU THAM KHẢO](#6-tài-liệu-tham-khảo)

---

## 1. TỔNG QUAN ĐỀ TÀI

### 1.1. Đặt vấn đề và tính cấp thiết

* Hiện nay vấn đề về an toàn phòng cháy chữa cháy đang được chú ý và đề cao
* Các cảm biến báo khói hiện tại sử dụng chủ yêu qua wifi (MQTT) phụ thuộc vào hệ thống năng luợng của toà nhà.

### 1.2. Mục tiêu của đề tài
* **Mục tiêu tổng quát:** Xây dựng một hệ thống báo cháy sử dụng LoRa và LoRaWAN 
* **Mục tiêu cụ thể:**
  1. [ ] Thu thập dữ liệu cảm biến (nhiệt độ, khói, lửa, nồng độ khí gas) theo chu kỳ hoặc ngưỡng ngắt.
  2. [ ] Báo động tại chỗ tức thì (Còi hú / Đèn chớp) độc lập hoàn toàn với trạng thái mạng viễn thông.
  3. [ ] Đóng gói và gửi bản tin cảnh báo qua mạng LoRaWAN (băng tần AS923) lên Network Server (TTN / ChirpStack).
  4. [ ] Quản lý năng lượng và tối ưu hóa thời lượng pin cho nút cảm biến.

### 1.3. Phạm vi nghiên cứu & Yêu cầu kỹ thuật
* **Phạm vi nghiên cứu:** [Nghiên cứu trên module vi điều khiển tích hợp LoRa RAK3172 (STM32WLE5CC) hoặc rak11720 (apollo3), hệ điều hành Zephyr RTOS v4.4.0, Gateway The Things Network...]
* **Yêu cầu kỹ thuật cơ bản:**
  - **Thời gian phản hồi:** Kích hoạt cảnh báo còi tại chỗ < [100ms] kể từ khi phát hiện ngưỡng nguy hiểm.
  - **Độ độc lập:** Cơ chế báo động tại chỗ không bị treo hoặc phụ thuộc vào việc kết nối mạng LoRaWAN thành công hay thất bại.
  - **Truyền thông:** Hoạt động ở chế độ LoRaWAN Class A, cơ chế kích hoạt OTAA (Over-The-Air Activation), khu vực tần số AS923
---

## 2. CƠ SỞ LÝ THUYẾT & CÔNG NGHỆ ÁP DỤNG

### 2.1. Công nghệ mạng diện rộng không dây LoRa / LoRaWAN

**LoRa** là kỹ thuật điều chế vô tuyến hướng đến truyền dữ liệu tốc độ thấp ở khoảng cách tương đối xa với mức tiêu thụ năng lượng phù hợp cho các nút IoT. Những tham số ảnh hưởng đến liên kết gồm Spreading Factor (SF), Bandwidth (BW), Coding Rate (CR), công suất phát và điều kiện lan truyền sóng. Tăng SF thường cải thiện khả năng thu tín hiệu yếu nhưng kéo dài thời gian phát (*time-on-air*); vì vậy cấu hình phải cân đối tầm phủ, tiêu thụ năng lượng và tải mạng.

**LoRaWAN** là giao thức mạng chạy trên liên kết vô tuyến LoRa, với kiến trúc *star-of-stars*. End device truyền uplink bằng sóng vô tuyến; một hoặc nhiều gateway tiếp nhận bản tin và chuyển đến Network Server qua kết nối IP. Network Server đảm nhiệm các chức năng xử lý mạng, còn dữ liệu ứng dụng được chuyển đến Application Server để tích hợp với hệ thống người dùng. Gateway không trực tiếp đánh giá cảm biến có cháy hay không; logic phát hiện cần được xử lý tại node.

Nhóm định hướng sử dụng **LoRaWAN Class A** để nút chủ động phát uplink, mở hai cửa sổ nhận RX1/RX2 sau lần phát và có thể ngủ giữa các hoạt động. **OTAA** là phương pháp kích hoạt dự kiến; các thông tin định danh/khóa phải được lưu và quản lý an toàn. Nhóm đang sử dụng **The Things Network (TTN)** làm hạ tầng tiếp nhận dữ liệu, thông qua một trong hai gateway có sẵn: **Browan Mini** do nhóm đang có hoặc gateway của phòng LAB. Các cấu hình region/channel plan phải được xác nhận theo vị trí triển khai, gateway và quy định phổ tần áp dụng; không mặc định mọi cấu hình AS923 là tương đương nhau.

**Hai kiểu truyền dự kiến:** (i) bản tin sự kiện khi phát hiện khói hoặc lỗi thiết bị; (ii) bản tin *heartbeat* định kỳ khoảng **30–60 phút** để backend nhận biết trạng thái gần nhất. Uplink đến TTN không đồng nghĩa người trực hệ thống đã nhận hay xử lý báo động. Giám sát qua TTN/VPS được thiết kế như một chức năng bổ sung, không thay thế báo động cục bộ.

### 2.2. Hệ điều hành thời gian thực Zephyr RTOS

Nhóm **định hướng phát triển firmware chính bằng Zephyr RTOS** nhằm quản lý ngoại vi, các tác vụ giám sát và kết nối LoRaWAN. Zephyr cung cấp những thành phần hữu ích như kernel, work queue/thread, timer, GPIO, ADC, Devicetree và Kconfig; công cụ `west` được sử dụng trong quy trình quản lý workspace và build. Cấu hình board, driver cảm biến và phương án tích hợp LoRaWAN cần được khảo sát cho module cuối cùng.

**Phân biệt kết quả và kế hoạch:** Hiện nhóm đã gửi **uplink LoRaWAN thành công bằng firmware RUI3** trên cả RAK3172 và RAK11720. Kết quả này xác nhận khả năng truyền thông ở giai đoạn khảo sát module, **không đồng nghĩa** ứng dụng Zephyr đã được build, nạp, join mạng hoặc truyền thành công trên hai module. Việc xác minh board support, sơ đồ chân và driver trên Zephyr là một công việc thuộc giai đoạn tiếp theo.

### 2.3. Khảo sát và lựa chọn phần cứng

**Định hướng tái sử dụng:** Nhóm được cung cấp một đầu báo khói thương mại. Phương án ưu tiên là giữ lại tối đa các thành phần còn phù hợp, đặc biệt là buồng quang, phần tử phát/thu quang, các phần tử thuộc mạch cảm biến, nguồn và kết cấu cơ khí. PCB mới dự kiến có kích thước và các điểm lắp ghép tương thích PCB gốc, đồng thời bổ sung khối MCU–LoRaWAN. Chỉ thiết kế lại khối analog/cấp nguồn khi việc tái sử dụng không khả thi sau khảo sát.

| Khối                | Phương án dự kiến                                                          | Trạng thái tại giữa kỳ                                                         |
| :------------------ | :------------------------------------------------------------------------- | :----------------------------------------------------------------------------- |
| Cụm phát hiện khói  | Tái sử dụng buồng quang và các linh kiện liên quan của đầu báo gốc         | Chưa xác nhận sơ đồ và khả năng tái sử dụng từng linh kiện                     |
| Vi điều khiển và RF | RAK3172 **hoặc** RAK11720                                                  | Chưa chốt module cuối cùng; cả hai đã thử uplink LoRaWAN qua RUI3              |
| Firmware            | Zephyr RTOS                                                                | Lựa chọn cho dự án; đã hoạt động với STM32WL55 (core của rak3172)              |
| PCB                 | Thiết kế mới, kích thước/điểm lắp tương thích phần cơ khí của thiết bị gốc | Đang tiến thành thiết kế (phụ thuộc vào cảm biến khói)                         |
| Nguồn               | Ưu tiên kế thừa dạng nguồn/đóng gói pin của sản phẩm gốc                   | Cần đo điện áp, dòng tải và kiểm tra sự phù hợp với module RF                  |
| Cảnh báo cục bộ     | Tái sử dụng còi/đèn của sản phẩm gốc nếu tương thích                       | Dự kiến, chưa được tích hợp và thử nghiệm                                      |
| Gateway             | Browan Mini hoặc gateway LoRaWAN ở toà E                                   | Hai lựa chọn hạ tầng có sẵn, kết nối TTN                                       |
| Backend / Web       | VPS thuê riêng, nhận dữ liệu từ TTN, lưu trữ và hiển thị                   | Kế hoạch triển khai, đang trong quá trình nghiên cứu VPS, đã uplink thành công |

Về nguyên lý, buồng khói quang học có thể gồm LED phát và photodiode/phototransistor thu, thường tạo tín hiệu analog cần khối điều hòa tín hiệu (AFE). Tuy nhiên, **không được mặc định** hai linh kiện quan sát được thuộc loại nào hay tín hiệu thu đi thẳng vào GPIO; phải truy vết mạch và xác định mã IC/linh kiện trước khi hoàn thiện schematic.

---

## 3. THIẾT KẾ HỆ THỐNG

*Nội dung chương này mô tả phương án thiết kế đã thống nhất về ý tưởng, chưa phải cấu hình đã được hiện thực và kiểm chứng đầy đủ.*

### 3.1. Sơ đồ khối tổng thể hệ thống

```mermaid
flowchart TD
    S["Cụm cảm biến khói quang học tái sử dụng"] --> A["Mạch đọc/xử lý tín hiệu: ưu tiên kế thừa"]
    A --> M["MCU + LoRaWAN: RAK3172 hoặc RAK11720"]
    P["Nguồn/pin theo thiết bị gốc: cần kiểm chứng"] --> M
    M --> L["Còi/đèn cục bộ: độc lập với mạng"]
    M -->|"Uplink LoRaWAN"| G["Browan Mini hoặc Gateway LAB"]
    G -->|"Kết nối IP"| T["TTN / The Things Stack"]
    T -->|"MQTT Integration / API"| V["VPS: backend + cơ sở dữ liệu"]
    V --> W["Web Dashboard + lịch sử sự kiện"]
```

Luồng hoạt động dự kiến: cảm biến khói tạo tín hiệu; MCU đánh giá trạng thái, ưu tiên kích hoạt cảnh báo tại chỗ khi có điều kiện báo động, đồng thời gửi sự kiện LoRaWAN. Gateway chuyển tiếp gói đến TTN; backend trên VPS đăng ký nhận dữ liệu qua integration thích hợp và cung cấp cho giao diện web. Heartbeat định kỳ được sử dụng để theo dõi node còn liên lạc; backend không được coi im lặng của node là bằng chứng môi trường không có khói.

### 3.2. Thiết kế phần cứng & sơ đồ kết nối

**Quy trình dự kiến để kế thừa phần cứng:**

1. Quan sát, chụp ảnh và đo kích thước PCB/vỏ gốc; xác định vị trí vít, pin, buzzer, buồng quang và các điểm cơ khí cần giữ.
2. Khảo sát đường mạch, nhận diện IC, điện áp hoạt động, tín hiệu phát/thu và khả năng tái sử dụng khối analog của đầu báo.
3. Đánh giá nguồn gốc khi kết hợp với module LoRaWAN: điện áp vận hành, dòng đỉnh khi phát RF, dòng ngủ, mức logic và các yêu cầu bảo vệ.
4. Lựa chọn RAK3172 hoặc RAK11720, lập schematic và PCB tương thích vỏ cũ, đồng thời bố trí anten với khoảng hở RF phù hợp theo hướng dẫn module.
5. Kiểm tra độc lập khối nguồn, cảm biến, còi và truyền thông trước khi tích hợp toàn hệ thống.

**Bảng giao tiếp dự kiến (chưa phải pinout đã chốt):**

| Tín hiệu/chức năng         | Phương án giao tiếp                                | Điều kiện cần xác minh                |
| :------------------------- | :------------------------------------------------- | :------------------------------------ |
| Tín hiệu từ mạch thu quang | ADC, comparator/GPIO hoặc giao tiếp IC chuyên dụng | Phụ thuộc mạch gốc và AFE             |
| Điều khiển LED phát quang  | GPIO qua driver hoặc IC cảm biến gốc               | Cần xác định mạch điều khiển hiện hữu |
| Còi/đèn tại chỗ            | GPIO qua tầng công suất tương ứng                  | Kiểm tra tải và điện áp               |
| Theo dõi pin/nguồn         | ADC, detector nguồn hoặc fuel gauge                | Dựa vào loại nguồn thực tế            |
| Radio LoRaWAN              | RF tích hợp theo module được lựa chọn              | Kiểm tra hỗ trợ board/driver Zephyr   |
| Nạp/debug                  | SWD/UART hoặc giao diện hỗ trợ của board           | Chốt khi chọn module và thiết kế PCB  |

Không gán trước các chân `PAx/PBx` như một sơ đồ đã xác nhận. Bản pin mapping cuối cùng cần dựa trên module được chọn, datasheet, schematic và Devicetree thực tế.

### 3.3. Thiết kế phần mềm & luồng xử lý

#### Kiến trúc phần mềm Zephyr RTOS (dự kiến)

- **Sensor service:** điều khiển việc lấy mẫu tín hiệu quang, lọc nhiễu, phát hiện lỗi phần cứng và xác định sự kiện khói theo thuật toán sẽ được hiệu chuẩn.
- **Alarm service:** tiếp nhận sự kiện, điều khiển còi/đèn trực tiếp tại node. Chức năng này không chờ join mạng, ACK hoặc phản hồi từ server.
- **LoRaWAN service:** thực hiện join OTAA, đóng gói và truyền uplink; quản lý sự kiện gửi thất bại và điều kiện truyền lại theo giới hạn mạng.
- **Health service:** giám sát nguồn, watchdog/reset flags và khả năng tự kiểm tra của mạch cảm biến; gửi heartbeat khoảng 30–60 phút/lần.

Việc phân tách có thể dùng thread, work queue, message queue hoặc một vòng lặp sự kiện không chặn tùy tài nguyên module. Không bắt buộc mỗi chức năng là một thread. Logic phát hiện không được phụ thuộc vào việc radio đang gửi hoặc mạng có sẵn.

#### Máy trạng thái đề xuất

```mermaid
stateDiagram-v2
    [*] --> INIT

    state "Khởi tạo" as INIT
    state "Giám sát bình thường" as NORMAL
    state "Cảnh báo tại chỗ" as ALARM
    state "Lỗi hệ thống" as FAULT

    INIT --> NORMAL: Khởi tạo thành công
    INIT --> FAULT: Lỗi khởi tạo

    NORMAL --> NORMAL: Lấy mẫu cảm biến định kỳ
    NORMAL --> NORMAL: Gửi heartbeat 30-60 phút/lần
    NORMAL --> ALARM: Phát hiện khói
    NORMAL --> FAULT: Phát hiện lỗi cảm biến hoặc nguồn

    ALARM --> ALARM: Bật còi/đèn cục bộ
    ALARM --> ALARM: Gửi uplink cảnh báo nếu đã có kết nối mạng
    ALARM --> NORMAL: Hết điều kiện báo động hoặc reset
    ALARM --> FAULT: Phát sinh lỗi phần cứng

    FAULT --> FAULT: Báo lỗi cục bộ / chờ xử lý
    FAULT --> NORMAL: Khắc phục xong và tự kiểm tra lại
```

Mạng LoRaWAN là một trạng thái/tác vụ hoạt động song song với máy trạng thái phát hiện khói. `ALARM_CLEAR` là sự kiện hết điều kiện phát hiện, không phải khẳng định khu vực đã an toàn; điều kiện reset cụ thể sẽ được xây dựng và kiểm thử.

### 3.4. Định dạng bản tin truyền thông (Payload Format)

Để giảm airtime, nhóm định hướng dùng **payload nhị phân**, quy định định dạng byte và giải mã ở phía TTN/backend. Bảng dưới đây là **đề xuất** chưa phải protocol firmware đang sử dụng:

| Offset | Trường | Kích thước | Diễn giải |
|:--:|:--|:--:|:--|
| 0 | `msg_type` | 1 byte | `0x01` heartbeat; `0x02` smoke alarm; `0x03` fault; `0x04` alarm clear |
| 1 | `flags` | 1 byte | Bitmask tình trạng cảm biến/nguồn/cảnh báo |
| 2–3 | `battery_mv` | 2 byte | Điện áp pin mV, unsigned, little-endian; giá trị đặc biệt nếu không có số đo |
| 4–5 | `uptime_min` | 2 byte | Phút từ lần khởi động gần nhất, tràn theo uint16 |
| 6 | `reset_reason` | 1 byte | Mã nguyên nhân reset do firmware quy định |
| 7 | `sequence` | 1 byte | Bộ đếm bản tin, quay vòng sau 255 |

Định dạng này dài **8 byte**; không chứa tên thiết bị vì TTN đã có thông tin định danh của end device. Trường đo quang hoặc mã lỗi chi tiết có thể bổ sung sau khi xác định được phần cứng. Đối với tình huống nhiều node cùng phát cảnh báo, phải thử nghiệm va chạm gói, tỉ lệ đến TTN và cách xử lý uplink trùng lặp. Heartbeat dự kiến 30–60 phút; sự kiện cảnh báo/lỗi gửi theo sự kiện và không chờ chu kỳ heartbeat.

---

## 4. KẾT QUẢ THỰC HIỆN GIỮA KÌ

### 4.1. Môi trường phát triển và hạ tầng đã khảo sát

Tại thời điểm lập báo cáo, nhóm đã khảo sát **hai phương án module LoRaWAN RAK3172 và RAK11720** và xác nhận có thể **gửi uplink thành công bằng RUI3**. Hạ tầng gateway dự kiến gồm Browan Mini đang có và gateway của LAB; cả hai được mô tả là kết nối đến TTN. Kế hoạch ứng dụng cuối sử dụng Zephyr RTOS; tuy nhiên chưa có thông tin xác nhận kết quả build/nạp/chạy LoRaWAN bằng Zephyr cho sản phẩm của đề tài.

Không đưa các phiên bản Zephyr SDK, target build, công cụ flash hay log UART trong template cũ thành kết quả thực nghiệm do chưa có bằng chứng tương ứng.

### 4.2. Các module / tính năng đã hoàn thành

| Hạng mục | Trạng thái tại giữa kỳ | Ghi chú |
|:--|:--|:--|
| Xác định ý tưởng, chức năng và luồng dữ liệu của hệ thống | **Đã chốt phương án** | Cảm biến khói tái sử dụng → LoRaWAN → TTN → VPS/Web |
| Khảo sát LoRaWAN trên RAK3172 | **Uplink thành công với RUI3** | Chưa phải firmware Zephyr của đề tài |
| Khảo sát LoRaWAN trên RAK11720 | **Uplink thành công với RUI3** | Chưa chốt chọn module nào |
| Lựa chọn gateway và TTN | **Đã xác định hạ tầng sử dụng** | Browan Mini hoặc gateway LAB; chưa có số liệu kiểm thử hệ thống đầu-cuối |
| Phân tích/tái sử dụng mạch báo khói gốc | **Chưa có kết quả triển khai được xác nhận** | Ưu tiên kế thừa tối đa trước khi custom |
| PCB mới cùng kích thước/lắp ghép tương thích | **Chưa triển khai hoặc chưa có kết quả xác nhận** | Phụ thuộc khảo sát board gốc |
| Tích hợp cảm biến khói, còi/đèn | **Chưa triển khai** | Hiện chưa tích hợp báo cháy |
| Firmware Zephyr cho toàn hệ thống | **Chưa có kết quả xác nhận** | Thuộc giai đoạn tiếp theo |
| Health monitoring và heartbeat | **Đã chốt định hướng tính năng, chưa triển khai** | Giám sát sống, pin, lỗi cảm biến |
| VPS, backend và dashboard | **Dự kiến** | Cần thuê VPS và phát triển ứng dụng |

### 4.3. Kết quả đo đạc & thử nghiệm thực tế

**Kết quả đã xác nhận:** nhóm đã gửi thành công bản tin uplink LoRaWAN khi khảo sát cả RAK3172 và RAK11720 với RUI3. Kết quả này là cơ sở lựa chọn thiết bị truyền thông cho giai đoạn tiếp theo.

**Các kết quả chưa có và không được suy diễn:** chưa có log hoặc số liệu đo thời gian phát hiện khói, ngưỡng quang, độ nhạy, công suất/năng lượng của sản phẩm, tỉ lệ nhận gói trong công trình, độ trễ đầu-cuối từ cảm biến đến web, cũng như hoạt động của còi/đèn khi mất mạng. Chưa có ảnh minh chứng PCB hoặc dashboard hoàn thiện được cung cấp cho báo cáo.

*Vị trí bổ sung bằng chứng thực tế khi nhóm có dữ liệu:*

- **Hình 4.1:** ảnh màn hình TTN Console thể hiện uplink của RAK3172 (RUI3).
- **Hình 4.2:** ảnh màn hình TTN Console thể hiện uplink của RAK11720 (RUI3).
- **Phụ lục log:** trích thời điểm, DevEUI đã ẩn một phần, frame counter và thông tin sự kiện từ kết quả đo thật (nếu có).

### 4.4. Đánh giá tiến độ so với kế hoạch ban đầu

Giai đoạn giữa kỳ đạt được kết quả **khảo sát và chứng minh khả năng uplink LoRaWAN trên hai ứng viên MCU/RF**, đồng thời xác định kiến trúc TTN–VPS–Web và chiến lược tái sử dụng thiết bị báo khói. **Các khối cốt lõi của sản phẩm báo khói (phần cứng cảm biến, firmware cảnh báo, PCB, dashboard) chưa được xác nhận hoàn thành.** Do chưa có bản phân rã công việc và tiêu chí nghiệm thu định lượng, nhóm không gán tỉ lệ hoàn thành 60–70% như template ban đầu.

---

## 5. KHÓ KHĂN, TỒN TẠI & KẾ HOẠCH GIAI ĐOẠN CUỐI KÌ

### 5.1. Khó khăn kỹ thuật dự kiến và hướng giải quyết

**(1) Kế thừa mạch quang của đầu báo thương mại.** Chưa chắc có thể tái sử dụng toàn bộ khối analog/IC gốc nếu thiếu sơ đồ hoặc linh kiện bị tích hợp chuyên dụng. Hướng xử lý: khảo sát linh kiện và tín hiệu một cách có kiểm soát; ưu tiên giữ nguyên các khối đã xác minh, chỉ tự thiết kế AFE/driver mới nếu bắt buộc.

**(2) Giữ kích thước PCB nhưng bổ sung RF và nguồn.** Việc giữ hình dáng nguyên bản có thể giới hạn diện tích, vị trí anten, đường cấp nguồn và khoảng cách đến các phần kim loại. Hướng xử lý: đo cơ khí, chốt module, kiểm tra antenna keep-out và dòng phát đỉnh trước khi hoàn thiện layout.

**(3) Chuyển từ thử nghiệm RUI3 sang ứng dụng Zephyr.** Hai module có kiến trúc MCU khác nhau; cần xác thực hỗ trợ board/radio, Devicetree, phương án nạp và LoRaWAN stack trên module được chọn. Hướng xử lý: thực hiện một bản thử tối thiểu Zephyr + uplink trước khi ghép cảm biến.

**(4) Đảm bảo tính độc lập của cảnh báo tại chỗ.** Kết nối TTN, Internet và VPS có thể gián đoạn. Hướng xử lý: ưu tiên logic đọc cảm biến và còi/đèn tại node; việc gửi uplink được thiết kế không chặn phần phát hiện/cảnh báo.

**(5) Đo tình trạng sống của node.** Uplink định kỳ chỉ xác minh thiết bị còn liên lạc gần đây, không chứng minh cảm biến đo đúng. Hướng xử lý: theo dõi nguồn, reset flags/watchdog và khả năng self-test của cảm biến nếu phần cứng cho phép; server đánh giá `last_seen` theo heartbeat 30–60 phút.

### 5.2. Các vấn đề còn tồn đọng

- [ ] Khảo sát và truy vết sơ đồ nguyên lý của PCB đầu báo gốc, xác minh khả năng tái sử dụng cụm quang/mạch xử lý.
- [ ] Chốt RAK3172 hoặc RAK11720; xác minh toolchain, board support và uplink bằng Zephyr.
- [ ] Khảo sát mức tiêu thụ, điện áp nguồn và điều kiện dùng lại cụm pin/nguồn gốc.
- [ ] Thiết kế schematic, PCB tương thích vỏ và cụm cảm biến ban đầu.
- [ ] Tích hợp firmware phát hiện khói, còi/đèn tại chỗ và uplink sự kiện.
- [ ] Triển khai heartbeat, health flags và cơ chế giám sát mất liên lạc.
- [ ] Thuê VPS, xây dựng backend nhận uplink qua TTN, lưu trữ và web dashboard.
- [ ] Kiểm thử thực địa, mất mạng/mất nguồn, năng lượng và chất lượng truyền thông.

### 5.3. Kế hoạch và phân công công việc giai đoạn cuối kỳ

*Các mốc sau là đề xuất lập kế hoạch kể từ sau báo cáo ngày 29/10/2026, cần điều chỉnh theo lịch học và khả năng đặt PCB/linh kiện thực tế.*

```mermaid
gantt
    title Ke hoach du kien sau giua ky
    dateFormat YYYY-MM-DD
    section Khao sat phan cung
    Phan tich PCB va cam bien goc :a1, 2026-10-30, 9d
    Chot module va so do nguyen ly :a2, after a1, 7d
    Layout PCB va kiem tra nguon RF :a3, after a2, 12d
    section Firmware
    Xac minh uplink tren Zephyr :b1, 2026-10-30, 12d
    Doc cam bien va canh bao cuc bo :b2, after b1, 12d
    Health monitoring va uplink event :b3, after b2, 8d
    section Backend va tich hop
    Xay dung TTN integration VPS Web :c1, 2026-11-06, 18d
    Tich hop va thu nghiem :c2, 2026-12-01, 12d
```

| Nhóm công việc | Người phụ trách chính (dự kiến theo vai trò) | Kết quả bàn giao |
|:--|:--|:--|
| Khảo sát board gốc, schematic, PCB, nguồn, cơ khí | Trần Thái Khang | Sơ đồ nguyên lý, PCB và tài liệu đối chiếu với thiết bị gốc |
| Firmware Zephyr, LoRaWAN, thuật toán báo khói, health monitoring | Võ Thành Long | Mã nguồn, cấu hình build, log và kết quả thử nghiệm |
| TTN integration, VPS, cơ sở dữ liệu, Web dashboard | Nguyễn Văn Phát | Backend và web hiển thị thiết bị/sự kiện |
| Tích hợp, đo đạc, kiểm thử và báo cáo | Cả nhóm | Prototype, bảng đo, ảnh minh chứng và báo cáo cuối kỳ |

**Đề xuất nghiệm thu nội bộ:**

1. Node nhận biết trạng thái cảm biến và báo tại chỗ dù gateway hoặc Internet không hoạt động.
2. Node có thể uplink sự kiện khói và heartbeat lên TTN trong điều kiện thử nghiệm xác định.
3. Backend VPS nhận, lưu và hiển thị dữ liệu tương ứng trên web; thông báo rõ trạng thái mất liên lạc.
4. Có kết quả đo thực nghiệm về độ trễ, độ ổn định truyền, tiêu thụ nguồn và các lỗi đã phát hiện.
5. Thể hiện rõ đây là **nguyên mẫu học thuật**, không sử dụng để thay thế hệ thống báo cháy được chứng nhận tại công trình.

---

## 6. TÀI LIỆU THAM KHẢO

Các nguồn kỹ thuật cần đối chiếu trong quá trình hiện thực và bổ sung phiên bản/ngày truy cập trong báo cáo cuối kỳ:

1. **LoRa Alliance.** *LoRaWAN Specification* và *Regional Parameters* — https://lora-alliance.org/resource_hub/
2. **The Things Industries.** *The Things Stack Documentation* — https://www.thethingsindustries.com/docs/
3. **Zephyr Project.** *Zephyr Project Documentation* (Devicetree, Kconfig, LoRaWAN subsystem) — https://docs.zephyrproject.org/
4. **RAKwireless.** *RAK3172 Documentation* và *RAK11720 Documentation* — https://docs.rakwireless.com/
5. **STMicroelectronics.** *STM32WLE5xx Datasheet / Reference Manual* — https://www.st.com/
6. **Nhà sản xuất đầu báo khói gốc.** Datasheet, hướng dẫn sử dụng và tài liệu cụm quang/nguồn *(chưa xác định model; bổ sung sau khi khảo sát thiết bị)*.

> **Ghi chú về nguồn và độ xác thực:** Nội dung lý thuyết/thiết kế ở chương 2–3, 5 là cơ sở và phương án kỹ thuật; chương 4 chỉ ghi nhận những kết quả nhóm đã xác nhận. Các bảng payload, sơ đồ và mốc thời gian là đề xuất, không phải dữ liệu đo thật.
