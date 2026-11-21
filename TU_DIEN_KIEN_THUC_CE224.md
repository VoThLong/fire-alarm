# Từ Điển Kiến Thức & Thuật Ngữ Đồ Án CE224 (Quick Lookup)

Tài liệu tra cứu nhanh toàn bộ các thuật ngữ, công nghệ, giao thức và kiến thức kỹ thuật được đề cập trong slide báo cáo cuối kỳ đồ án **Smoke Detector using LoRaWAN**.

---

## 1. Phần Cứng & Vi Điều Khiển (Hardware & MCU)

* **RAK11720**:
  * *Định nghĩa:* Module SoC tích hợp lõi vi điều khiển Ambiq Apollo3 Blue (ARM Cortex-M4F) và chip thu phát vô tuyến LoRa Semtech SX1262.
  * *Ý nghĩa trong đồ án:* Đóng vai trò Edge MCU xử lý toàn bộ cảm biến, thuật toán dò khói và truyền thông LoRaWAN.
* **Ambiq Apollo3 Blue (SPOT Technology)**:
  * *Định nghĩa:* MCU lõi ARM Cortex-M4F với công nghệ bán dẫn điện áp dưới ngưỡng (Subthreshold Power Reduction), tiêu thụ năng lượng cực thấp (< 6 µA/MHz).
  * *Ý nghĩa trong đồ án:* Nền tảng phần cứng cho phép thiết bị hoạt động bằng nguồn pin trong nhiều năm.
* **Semtech SX1262**:
  * *Định nghĩa:* Chip thu phát vô tuyến LoRa Sub-GHz thế hệ mới của Semtech, tiết kiệm 50% điện năng nhận (RX) so với thế hệ cũ SX1276/78.
  * *Ý nghĩa trong đồ án:* Khối vô tuyến thực hiện điều chế và giải điều chế gói tin LoRaWAN AS923-2.
* **MAX30105**:
  * *Định nghĩa:* Cảm biến quang học đo hạt khói/bụi dựa trên phát quang LED (Red/IR/Green) và cảm biến quang photodiode tích hợp bộ chuyển đổi ADC 18-bit.
  * *Ý nghĩa trong đồ án:* Cảm biến phát hiện hạt khói qua nguyên lý tán xạ quang phổ hồng ngoại (IR), kết nối MCU qua bus I2C (địa chỉ `0x57`).
* **Độ phân giải ADC 18-bit**:
  * *Định nghĩa:* Bộ biến đổi tương tự - số với $2^{18} = 262,144$ mức lượng tử hóa.
  * *Ý nghĩa trong đồ án:* Độ nhạy cực cao, phân biệt được sự thay đổi rất nhỏ của tán xạ ánh sáng trong không khí sạch so với khi bắt đầu có khói loãng.
* **Active-Low (Buzzer GP42)**:
  * *Định nghĩa:* Mức logic tích cực thấp (khi chân GPIO ở mức `0V/LOW` thì còi kêu, `3.3V/HIGH` thì còi tắt).
  * *Ý nghĩa trong đồ án:* Khi MCU đang khởi động hoặc chân lơ lửng (float), trở kéo giữ mức cao giúp còi không bị hú bậy lúc vừa cấp nguồn.
* **Active-High (LED GP43)**:
  * *Định nghĩa:* Mức logic tích cực cao (chân GPIO lên `3.3V` thì đèn LED sáng, `0V` thì đèn tắt).
  * *Ý nghĩa trong đồ án:* Điều khiển trực tiếp đèn LED đỏ cảnh báo cháy sáng đứng độc lập với mạng.
* **SWD (Serial Wire Debug)**:
  * *Định nghĩa:* Chuẩn giao tiếp nạp và gỡ lỗi 2 dây của vi xử lý ARM Cortex (`SWDIO` trên GP20 và `SWCLK` trên GP21).
  * *Ý nghĩa trong đồ án:* Dùng ST-LINK/V2 để nạp firmware và can thiệp bộ nhớ (forensics) kiểm tra các thanh ghi, cờ báo động thực tế trên RAM.
* **HydraBus**:
  * *Định nghĩa:* Thiết bị phần cứng mã nguồn mở chuyên dụng dùng để kiểm tra, probe, sniff và giao tiếp trực tiếp với các bus phần cứng (I2C, SPI, UART).
  * *Ý nghĩa trong đồ án:* Dùng để dò quét địa chỉ I2C thực tế (`0x57`) và kiểm chứng thanh ghi LED-PA của cảm biến MAX30105 trước khi viết driver Zephyr.
* **Tụ Thoát / Bù Nguồn (Decoupling Capacitor & Brown-out Reset)**:
  * *Định nghĩa:* Tụ gốm 100 nF đặt sát chân IC và tụ hóa lớn (10–100 µF) đệm trên đường nguồn 3.3V.
  * *Ý nghĩa trong đồ án:* Dòng phát LoRa TX vọt lên 90–120 mA tức thời; tụ bù ngăn sụt áp nguồn khiến MCU bị sập nguồn reset (Brown-out Reset — BOD).
* **Điện Trở Kéo Bus I2C (Pull-up Resistors 4.7 kΩ)**:
  * *Định nghĩa:* Hai điện trở kéo đường tín hiệu SDA (GP25) và SCL (GP27) lên 3.3V trong cấu hình Open-Drain.
  * *Ý nghĩa trong đồ án:* Đảm bảo sườn lên (rise time) của xung I2C đạt chuẩn 100 kHz, chống treo bus do đường dây trôi nổi.

---

## 2. Hệ Điều Hành Thời Gian Thực (Zephyr RTOS & Firmware)

* **Zephyr RTOS (v4.4.0)**:
  * *Định nghĩa:* Hệ điều hành thời gian thực (RTOS) mã nguồn mở phát triển bởi Linux Foundation, thiết kế riêng cho các hệ thống nhúng tài nguyên hạn chế và IoT.
  * *Ý nghĩa trong đồ án:* Điều phối 4 luồng chạy song song, quản lý driver chuẩn hóa qua Devicetree và Kconfig.
* **Devicetree (.dts / .overlay)**:
  * *Định nghĩa:* Ngôn ngữ mô tả cấu trúc phần cứng (chân GPIO, địa chỉ I2C, xung nhịp, ngoại vi) tách biệt hoàn toàn với mã nguồn C của driver.
  * *Ý nghĩa trong đồ án:* Cấu hình chân nối cảm biến, còi, LED trong file `rak11720.overlay` mà không cần sửa code C driver.
* **Kconfig**:
  * *Định nghĩa:* Hệ thống lựa chọn và cấu hình tính năng tĩnh tại thời điểm biên dịch (compile-time) của Zephyr thông qua file `prj.conf`.
  * *Ý nghĩa trong đồ án:* Bật/tắt driver sensor, stack mạng, quản lý bộ nhớ, logging mà không làm phình dung lượng Flash/RAM của firmware.
* **Preemptive Priority (Độ ưu tiên trong Zephyr)**:
  * *Định nghĩa:* Cơ chế phân chia quyền ưu tiên CPU theo số nguyên: **Số càng nhỏ thì độ ưu tiên càng cao** (ngược lại với FreeRTOS).
  * *Ý nghĩa trong đồ án:* 
    * `main` (Prio 0): Khởi tạo hệ thống và phát heartbeat 30s sau khi OTAA join.
    * `lorawan_worker` (Prio 2): Xử lý RF khẩn, tránh trễ cửa sổ RX/TX vô tuyến.
    * `smoke_detect` (Prio 3): Thu thập dữ liệu cảm biến định kỳ 40 ms (25 Hz).
    * `alarm_thread` (Prio 5): Render xung còi/LED 100 ms, không chiếm dụng CPU.
* **`atomic_t` (Atomic Variable)**:
  * *Định nghĩa:* Biến nguyên tử cho phép thao tác đọc/ghi dữ liệu an toàn đa luồng (thread-safe), lock-free (không cần khóa mutex), tức thời ở mức phần cứng.
  * *Ý nghĩa trong đồ án:* Luồng `smoke_detect` bật cờ `alarm_req` ngay lập tức để `alarm_thread` hú còi tại chỗ (< 100 ms) mà không bao giờ bị deadlock hay chờ scheduler.
* **`k_msgq` (Message Queue)**:
  * *Định nghĩa:* Hàng đợi thông điệp của nhân Zephyr, cho phép các luồng truyền dữ liệu theo thứ tự FIFO một cách an toàn.
  * *Ý nghĩa trong đồ án:* Luồng `main` và `smoke_detect` đẩy gói tin uplink vào hàng đợi, luồng `lorawan_worker` lấy ra gửi đi.
* **LBM (LoRa Basics Modem)**:
  * *Định nghĩa:* Bộ thư viện ngăn xếp giao thức (protocol stack) chính thức của hãng Semtech dành riêng cho dòng chip LoRa SX126x.
  * *Ý nghĩa trong đồ án:* Quản lý toàn bộ phiên truyền thông LoRaWAN, mã hóa AES-128 và lưu trạng thái vào Flash (NVS).
* **Porting Layer / LBM HAL (`smtc_modem_hal_*`)**:
  * *Định nghĩa:* Lớp mã nguồn "cầu nối" chuyển đổi lời gọi từ stack Semtech LBM sang các hàm kernel nguyên bản của Zephyr (Semaphores, Timers, SPI, NVS Flash).
  * *Ý nghĩa trong đồ án:* Cho phép chạy modem LBM hiện đại trên Zephyr v4.4.0 một cách độc lập và ổn định.

---

## 3. Thuật Toán Xử Lý Tín Hiệu & Dò Khói (Signal Processing)

* **Tán Xạ Hồng Ngoại (Optical Scattering / Hiệu Ứng Tyndall)**:
  * *Định nghĩa:* Hiện tượng các hạt khói bay vào buồng quang học làm chệch hướng chùm tia hồng ngoại (IR), khiến ánh sáng tán xạ đập vào cảm biến quang.
  * *Ý nghĩa trong đồ án:* Khói càng dày thì cường độ tán xạ IR đọc về từ ADC càng tăng vọt so với không khí sạch.
* **EMA (Exponential Moving Average — Trung Bình Trượt Hàm Mũ)**:
  * *Định nghĩa:* Bộ lọc số làm mịn tín hiệu theo công thức $Baseline_{new} = Baseline_{old} + \frac{Sample - Baseline_{old}}{N}$. Với hệ số $\alpha = 1/256$, hằng số thời gian $\tau \approx 10\text{ s}$.
  * *Ý nghĩa trong đồ án:* Tự động bám theo sự thay đổi chậm của bụi bám và nhiệt độ môi trường, duy trì "đường nền không khí sạch" chuẩn xác.
* **Baseline Freezing (Đóng Băng Đường Nền)**:
  * *Định nghĩa:* Kỹ thuật tạm dừng cập nhật bộ lọc EMA ngay khi phát hiện nồng độ khói vượt ngưỡng cảnh báo.
  * *Ý nghĩa trong đồ án:* Tránh hiện tượng đường nền tự leo thang theo nồng độ khói của đám cháy, giúp chuông không bị "tự tắt giữa chừng" khi khói vẫn còn.
* **Debounce Thời Gian (Sustain Time)**:
  * *Định nghĩa:* Bộ lọc thời gian yêu cầu mức tín hiệu phải vượt ngưỡng liên tục trong một khoảng thời gian nhất định mới kích hoạt báo động.
  * *Ý nghĩa trong đồ án:* Triệt tiêu các xung nhiễu giả tức thời do bụi bay nhanh, côn trùng, ánh sáng đèn flash hoặc rung động cơ học.
* **Fast Trip (Kích Hoạt Khẩn Tức Thời)**:
  * *Định nghĩa:* Nhánh logic kích hoạt nhanh khi tín hiệu quang vọt lên quá cao ($> 4 \times baseline + 20000\text{ counts}$).
  * *Ý nghĩa trong đồ án:* Bỏ qua chu kỳ debounce 2.5s để hú còi và phát cảnh báo ngay lập tức khi xảy ra cháy bùng nổ dữ dội.
* **Hysteresis (Ngưỡng Trễ)**:
  * *Định nghĩa:* Cơ chế thiết lập ngưỡng xóa báo động thấp hơn đáng kể so với ngưỡng kích hoạt báo động.
  * *Ý nghĩa trong đồ án:* Tránh hiện tượng còi báo động bật/tắt liên tục (chập chờn) khi tín hiệu dao động quanh ngưỡng kích hoạt.
* **Chuẩn EN 54-3 (Temporal Three Pattern — T3)**:
  * *Định nghĩa:* Tiêu chuẩn quốc tế về âm học cho thiết bị cảnh báo cháy: phát chu kỳ 3 xung (1s BẬT, 1s TẮT, 1s BẬT, 1s TẮT, 1s BẬT, 3s TẮT), tần số âm thanh ~850 Hz.
  * *Ý nghĩa trong đồ án:* Định hình chu kỳ kích hoạt còi tại chỗ của MCU và tạo âm thanh còi trên WebAudio của Dashboard.

---

## 4. Truyền Thông Vô Tuyến LoRa & LoRaWAN

* **LoRa PHY (Chirp Spread Spectrum — CSS)**:
  * *Định nghĩa:* Công nghệ điều chế vô tuyến trải phổ quét tần tuyến tính (chirp), biến đổi tín hiệu số thành các xung tần số tăng/giảm theo thời gian.
  * *Ý nghĩa trong đồ án:* Mang lại khả năng kháng nhiễu cực mạnh, truyền xuyên qua nhiều tầng tường bê tông với công suất phát rất thấp.
* **SNR Âm (Negative Signal-to-Noise Ratio)**:
  * *Định nghĩa:* Tỉ số tín hiệu trên nhiễu nhỏ hơn 0 dB (cường độ tín hiệu nhận được yếu hơn cả mức nhiễu nền của môi trường).
  * *Ý nghĩa trong đồ án:* Nhờ giải điều chế CSS, LoRa vẫn giải mã chính xác gói tin ở mức SNR tới -15 dB đến -20 dB.
* **Spreading Factor (SF — Hệ Số Trải Phổ)**:
  * *Định nghĩa:* Số lượng chirp biểu diễn một bit dữ liệu ($2^{SF}$ chips/symbol, từ SF7 đến SF12).
  * *Ý nghĩa trong đồ án:* SF càng cao (SF12) thì sóng đi càng xa nhưng tốc độ truyền chậm và thời gian chiếm sóng (Time-on-Air) càng lớn.
* **Coding Rate (CR 4/5)**:
  * *Định nghĩa:* Tỉ lệ sửa lỗi thuận (Forward Error Correction — FEC), cứ 4 bit dữ liệu thì thêm 1 bit bảo vệ lỗi.
  * *Ý nghĩa trong đồ án:* Giúp khôi phục gói tin bị méo mó do nhiễu môi trường mà không cần truyền lại.
* **LoRaWAN Class A**:
  * *Định nghĩa:* Chế độ tiết kiệm pin nhất của LoRaWAN: Node hoàn toàn ngủ sâu (Sleep), chỉ mở 2 cửa sổ nhận ngắn (RX1, RX2) ngay sau khi vừa phát một gói uplink.
  * *Ý nghĩa trong đồ án:* Tối ưu hóa thời lượng pin cho nút báo cháy hoạt động độc lập nhiều năm.
* **Cửa Sổ Nhận (RX1 / RX2 Receive Windows)**:
  * *Định nghĩa:* Hai khe thời gian cực ngắn được node mở ra (thường sau 1s và 2s) để đón gói tin Downlink hoặc ACK từ Gateway.
  * *Ý nghĩa trong đồ án:* Là cơ chế duy nhất để node nhận ACK gói báo cháy confirmed mà không cần bật máy thu liên tục.
* **OTAA (Over-The-Air Activation)**:
  * *Định nghĩa:* Thủ tục kết nối mạng động: Thiết bị dùng `DevEUI`, `JoinEUI` và `AppKey` để trao đổi gói Join Request/Join Accept, sau đó tự sinh khóa phiên `NwkSKey` và `AppSKey` mã hóa AES-128.
  * *Ý nghĩa trong đồ án:* An toàn bảo mật cao hơn ABP, không bị lỗi đếm số thứ tự gói (frame counter) khi thiết bị cúp điện khởi động lại.
* **MIC (Message Integrity Code) & Frame Counter (FCnt)**:
  * *Định nghĩa:* Mã toàn vẹn thông điệp 4 byte gắn kèm mỗi khung tin và bộ đếm tuần tự tăng dần.
  * *Ý nghĩa trong đồ án:* Chống tấn công giả mạo dữ liệu và chống tấn công phát lại (Replay Attack) trên mạng vô tuyến.
* **AS923-2 (Băng tần 921.4 – 922.0 MHz)**:
  * *Định nghĩa:* Phân nhóm tần số chuẩn LoRaWAN khu vực châu Á (áp dụng cho Việt Nam và khu vực Đông Nam Á).
  * *Ý nghĩa trong đồ án:* Cấu hình đúng dải tần hoạt động hợp chuẩn của Gateway Browan MiniHub và module RAK11720.
* **Duty Cycle ≤ 1%**:
  * *Định nghĩa:* Quy định viễn thông bắt buộc: Mỗi thiết bị chỉ được phép phát sóng tối đa 1% tổng thời gian (36 giây phát trong 1 giờ).
  * *Ý nghĩa trong đồ án:* Buộc đồ án phải tối ưu payload siêu nhẹ (1 đến 4 byte) để Time-on-Air cực ngắn, tuân thủ nghiêm ngặt luật viễn thông.
* **Confirmed vs. Unconfirmed Uplink**:
  * *Định nghĩa:*
    * *Unconfirmed:* Phát đi không cần Gateway trả lời xác nhận (ACK).
    * *Confirmed:* Bắt buộc Gateway gửi lời xác nhận (ACK), nếu mất sẽ phát lại.
  * *Ý nghĩa trong đồ án:* Heartbeat 30s gửi *Unconfirmed* để tiết kiệm băng thông; Sự kiện Báo cháy (`0x01/0x02`) bắt buộc gửi *Confirmed* để chống mất gói tin báo nguy.
* **Time-on-Air (ToA)**:
  * *Định nghĩa:* Khoảng thời gian vật lý mà sóng vô tuyến thực sự chiếm dụng kênh truyền để phát xong một khung tin.
  * *Ý nghĩa trong đồ án:* Payload 1-4 byte giúp ToA chỉ mất ~40-60 ms, giảm thiểu tối đa xác suất va chạm xung đột sóng.
* **Browan MiniHub Pro**:
  * *Định nghĩa:* Thiết bị LoRaWAN Indoor Gateway nhỏ gọn, sử dụng chip xử lý đa kênh SX1302/SX1308, kết nối mạng qua Wi-Fi.
  * *Ý nghĩa trong đồ án:* Cầu nối thu nhận sóng RF từ nút cảm biến và chuyển tiếp qua Internet về The Things Network.

---

## 5. Cloud, Backend & Giao Thức Mạng (Cloud Stack)

* **The Things Network (TTN / The Things Stack EU1)**:
  * *Định nghĩa:* Hệ thống Network Server mã nguồn mở quản lý toàn bộ định tuyến mạng LoRaWAN, giải mã tầng bảo mật AES-128 từ Gateway.
  * *Ý nghĩa trong đồ án:* Tiếp nhận gói tin từ Gateway MiniHub, giải mã `frm_payload` và đóng vai trò MQTT Broker để server kéo dữ liệu về.
* **MQTT Pull qua TLS (Port 8883)**:
  * *Định nghĩa:* Mô hình lấy dữ liệu trong đó Backend chủ động tạo kết nối ra ngoài (Outbound) tới Broker qua giao thức mã hóa TLS bảo mật cổng 8883.
  * *Ý nghĩa trong đồ án:* Giữ an toàn tuyệt đối cho VPS: **Không cần mở cổng Inbound Webhook (80/443)** cho bên ngoài chọc vào tường lửa, chống tấn công DDoS và quét lỗ hổng.
* **HTTP Webhook vs. MQTT Pull**:
  * *So sánh:* Webhook đòi hỏi server phải có IP tĩnh công khai, mở port Inbound, cấu hình SSL cert cho tên miền; MQTT Pull chỉ là kết nối client thông thường ra cổng 8883 của TTN.
* **Payload B7 (FPort 2)**:
  * *Định nghĩa:* Hợp đồng giao thức truyền dữ liệu do nhóm tự thiết kế:
    * *Độ dài 4 byte (Big-Endian `uint32`):* Bộ đếm Heartbeat định kỳ 30s (VD: `00 00 00 2A` = 42).
    * *Độ dài 1 byte:* Mã sự kiện khẩn (`0x01` = Báo cháy, `0x02` = An toàn/Xóa cháy).
* **Big-Endian (Network Byte Order)**:
  * *Định nghĩa:* Quy ước byte có trọng số cao nhất (MSB) được gửi đi trước tiên qua đường truyền mạng.
  * *Ý nghĩa trong đồ án:* Tránh xung đột thứ tự byte giữa các kiến trúc phần cứng khác nhau khi giải mã counter.
* **Liveness Detection (Đo Sống/Chết Theo Thời Gian)**:
  * *Định nghĩa:* Cơ chế đánh giá thiết bị Online/Offline dựa trên thời gian trôi qua từ lần nhận uplink cuối (`OFFLINE_AFTER_S = 120s`).
  * *Ý nghĩa trong đồ án:* Không dùng Counter để đo sống/chết vì thiết bị reboot sẽ reset counter về 0; đo theo timestamp là khách quan và chính xác nhất.
* **Latched Alarm (Chốt Trạng Thái Báo Cháy)**:
  * *Định nghĩa:* Nguyên lý thiết kế hệ thống an toàn phòng cháy: Khi trạng thái cháy đã kích hoạt, hệ thống sẽ ghim giữ báo động đỏ liên tục.
  * *Ý nghĩa trong đồ án:* Nếu đường truyền mất mạng, cảm biến hỏng hay node chết cháy, giao diện Dashboard **vẫn khóa chặt trạng thái báo động**, tuyệt đối không tự tắt cho đến khi nhận đúng lệnh xóa `0x02`.
* **SQLite WAL (Write-Ahead Logging)**:
  * *Định nghĩa:* Chế độ ghi nhật ký trước của cơ sở dữ liệu SQLite, cho phép luồng đọc (Web) và luồng ghi (Ingest) truy cập đồng thời mà không bị khóa (non-blocking).
  * *Ý nghĩa trong đồ án:* Lưu trữ bền vững, gọn nhẹ trong 1 file duy nhất `firealarm.db`, sao lưu nóng (backup lúc 03:30) không cần dừng ứng dụng.
* **Docker Compose & Volume Mount**:
  * *Định nghĩa:* Công cụ điều phối container; mount thư mục `data/` từ ổ đĩa máy chủ vào container.
  * *Ý nghĩa trong đồ án:* Giữ an toàn toàn bộ dữ liệu SQLite, không bị mất lịch sử khi cập nhật phiên bản web server trên VPS AlmaLinux 10.2.
* **SSE (Server-Sent Events — `/api/events`)**:
  * *Định nghĩa:* Chuẩn truyền thông web cho phép server chủ động đẩy dữ liệu thời gian thực một chiều (one-way push) xuống trình duyệt qua kết nối HTTP chuẩn (`text/event-stream`).
  * *Ý nghĩa trong đồ án:* Nhẹ hơn, dễ cấu hình hơn WebSocket, tự động kết nối lại khi mất mạng, đẩy ngay sự kiện cháy lên màn hình giám sát.
* **WebAudio API (850 Hz)**:
  * *Định nghĩa:* Giao diện lập trình âm thanh gốc tích hợp sẵn trong trình duyệt (HTML5), dùng thuật toán bộ dao động (Oscillator Node) tạo sóng âm trực tiếp.
  * *Ý nghĩa trong đồ án:* Trực tiếp phát tiếng còi báo cháy 850 Hz chuẩn EN 54-3 ngay trên trình duyệt máy tính của người trực mà không cần tải file audio MP3.
* **WebAudio Autoplay Policy**:
  * *Định nghĩa:* Chính sách bảo mật của các trình duyệt hiện đại cấm trang web tự động phát âm thanh khi chưa có tương tác của người dùng.
  * *Ý nghĩa trong đồ án:* Người trực web cần nhấn vào màn hình (hoặc nút bật âm thanh) một lần để khởi tạo `AudioContext`, sau đó còi báo cháy mới được phép hú tự do khi có sự cố.
* **Chart.js v4**:
  * *Định nghĩa:* Thư viện JavaScript mã nguồn mở vẽ biểu đồ tương tác trên HTML5 Canvas.
  * *Ý nghĩa trong đồ án:* Hiển thị biểu đồ 100 nhịp Heartbeat gần nhất, cường độ RSSI và SNR theo thời gian thực để người vận hành theo dõi "sức khỏe" sóng của thiết bị.

---

## 6. Top 5 Câu Hỏi Bẫy Hội Đồng Thường Hỏi & Câu Trả Lời Nhanh

* **Câu 1: "Tại sao còi báo động khẩn cấp mà lại để thread ưu tiên Prio 5 thấp nhất trong Zephyr?"**
  * *Trả lời:* Báo động được kích hoạt tức thời (< 1 µs) từ luồng `smoke_detect` qua cờ lock-free `atomic_t alarm_req`. Luồng `alarm_thread` đặt Prio 5 chỉ thức dậy mỗi 100 ms để đảo chân GPIO theo chu kỳ EN 54-3, không tính toán nặng, việc để Prio 5 giúp không cản trở việc gửi nhận sóng vô tuyến khẩn cấp của `lorawan_worker` (Prio 2).
* **Câu 2: "Tại sao dùng LoRaWAN cho báo cháy mà không dùng Wi-Fi hay Zigbee?"**
  * *Trả lời:* Wi-Fi tốn điện (100–300 mA), mất tác dụng ngay khi đám cháy làm chập điện lưới tòa nhà và sóng không xuyên qua nổi nhiều tầng bê tông. Zigbee tầm phát quá ngắn và cấu trúc Mesh dễ sụp đổ khi các nút trung gian bị cháy. LoRaWAN dùng pin chạy độc lập nhiều năm, tầm xa hàng kilomet và sóng xuyên sàn bê tông cực tốt.
* **Câu 3: "Nếu cháy lớn khói ngập phòng suốt 1 tiếng, bộ lọc EMA có tự thích nghi với khói làm còi tự tắt không?"**
  * *Trả lời:* Không thể tắt, vì đồ án có cơ chế **Baseline Freezing (Đóng băng đường nền)**. Ngay khi phát hiện nồng độ vượt ngưỡng cảnh báo, firmware lập tức dừng cập nhật EMA cho tới khi nồng độ tụt hẳn về dưới ngưỡng an toàn và giữ ổn định liên tục mới nạp lại baseline.
* **Câu 4: "Tại sao Backend lại dùng MQTT Pull từ TTN mà không dùng HTTP Webhook cho tiện?"**
  * *Trả lời:* Webhook bắt buộc VPS phải có IP tĩnh công khai, mở port Inbound trên Firewall và duy trì chứng chỉ SSL. Ngược lại, MQTT Pull là kết nối Outbound tới cổng 8883 của TTN, VPS có thể nằm sau tường lửa nghiêm ngặt hay NAT mà vẫn an toàn 100% trước các cuộc quét port tấn công mạng.
* **Câu 5: "Làm sao hệ thống biết một nút cảm biến bị hỏng hoặc hết pin khi đang hoạt động?"**
  * *Trả lời:* Dựa vào nhịp **Heartbeat định kỳ 30s**. Backend có thuật toán giám sát liveness: nếu sau 120s (tương đương mất liên tiếp 4 nhịp heartbeat) mà không có bất kỳ uplink nào, hệ thống tự động đổi trạng thái của node trên Dashboard thành **OFFLINE** và chuyển màu cảnh báo.
