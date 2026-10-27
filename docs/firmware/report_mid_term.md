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
- [BÁO CÁO GIỮA KÌ: THIẾT KẾ HỆ THỐNG NHÚNG](#báo-cáo-giữa-kì-thiết-kế-hệ-thống-nhúng)
- [ĐỀ TÀI: HỆ THỐNG BÁO CHÁY TỰ ĐỘNG](#đề-tài-hệ-thống-báo-cháy-tự-động)
  - [THÔNG TIN CHUNG](#thông-tin-chung)
    - [Danh sách thành viên nhóm](#danh-sách-thành-viên-nhóm)
  - [MỤC LỤC](#mục-lục)
  - [1. TỔNG QUAN ĐỀ TÀI](#1-tổng-quan-đề-tài)
    - [1.1. Đặt vấn đề và tính cấp thiết](#11-đặt-vấn-đề-và-tính-cấp-thiết)
    - [1.2. Mục tiêu của đề tài](#12-mục-tiêu-của-đề-tài)
    - [1.3. Phạm vi nghiên cứu \& Yêu cầu kỹ thuật](#13-phạm-vi-nghiên-cứu--yêu-cầu-kỹ-thuật)
  - [2. CƠ SỞ LÝ THUYẾT \& CÔNG NGHỆ ÁP DỤNG](#2-cơ-sở-lý-thuyết--công-nghệ-áp-dụng)
    - [2.1. Công nghệ mạng diện rộng không dây LoRa / LoRaWAN](#21-công-nghệ-mạng-diện-rộng-không-dây-lora--lorawan)
    - [2.2. Hệ điều hành thời gian thực Zephyr RTOS](#22-hệ-điều-hành-thời-gian-thực-zephyr-rtos)
    - [2.3. Khảo sát và lựa chọn phần cứng](#23-khảo-sát-và-lựa-chọn-phần-cứng)
  - [3. THIẾT KẾ HỆ THỐNG](#3-thiết-kế-hệ-thống)
    - [3.1. Sơ đồ khối tổng thể hệ thống](#31-sơ-đồ-khối-tổng-thể-hệ-thống)
    - [3.2. Thiết kế phần cứng \& Sơ đồ kết nối](#32-thiết-kế-phần-cứng--sơ-đồ-kết-nối)
      - [Sơ đồ chân kết nối (Pinout Mapping)](#sơ-đồ-chân-kết-nối-pinout-mapping)
    - [3.3. Thiết kế phần mềm \& Luồng xử lý](#33-thiết-kế-phần-mềm--luồng-xử-lý)
      - [Kiến trúc phân tầng phần mềm trên Zephyr RTOS](#kiến-trúc-phân-tầng-phần-mềm-trên-zephyr-rtos)
      - [Sơ đồ máy trạng thái (FSM) báo động](#sơ-đồ-máy-trạng-thái-fsm-báo-động)
    - [3.4. Định dạng bản tin truyền thông (Payload Format)](#34-định-dạng-bản-tin-truyền-thông-payload-format)
  - [4. KẾT QUẢ THỰC HIỆN GIỮA KÌ](#4-kết-quả-thực-hiện-giữa-kì)
    - [4.1. Môi trường phát triển và toolchain đã thiết lập](#41-môi-trường-phát-triển-và-toolchain-đã-thiết-lập)
    - [4.2. Các module / tính năng đã hoàn thành](#42-các-module--tính-năng-đã-hoàn-thành)
    - [4.3. Kết quả đo đạc \& Thử nghiệm thực tế](#43-kết-quả-đo-đạc--thử-nghiệm-thực-tế)
      - [Nhật ký Log UART khi thiết bị khởi động và Join mạng:](#nhật-ký-log-uart-khi-thiết-bị-khởi-động-và-join-mạng)
      - [Hình ảnh minh chứng kết quả (Hardware \& Dashboard):](#hình-ảnh-minh-chứng-kết-quả-hardware--dashboard)
    - [4.4. Đánh giá tiến độ so với kế hoạch ban đầu](#44-đánh-giá-tiến-độ-so-với-kế-hoạch-ban-đầu)
  - [5. KHÓ KHĂN, TỒN TẠI \& KẾ HOẠCH GIAI ĐOẠN CUỐI KÌ](#5-khó-khăn-tồn-tại--kế-hoạch-giai-đoạn-cuối-kì)
    - [5.1. Khó khăn gặp phải và giải pháp xử lý](#51-khó-khăn-gặp-phải-và-giải-pháp-xử-lý)
    - [5.2. Các vấn đề còn tồn đọng](#52-các-vấn-đề-còn-tồn-đọng)
    - [5.3. Kế hoạch và phân công công việc giai đoạn cuối kỳ](#53-kế-hoạch-và-phân-công-công-việc-giai-đoạn-cuối-kỳ)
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
* **Đặc tính vật lý LoRa:** [Spreading Factor (SF), Bandwidth (BW), Coding Rate (CR), công suất phát và khoảng cách truyền.]
* **Giao thức LoRaWAN:**
  - Kiến trúc mạng hình sao (Star-of-Stars): Node -> Gateway -> Network Server (NS) -> Application Server.
  - Chế độ hoạt động **Class A**: Node chủ động gửi uplink, chỉ mở 2 cửa sổ nhận RX1, RX2 giúp tiết kiệm năng lượng tối đa.
  - Phương thức kích hoạt **OTAA**: Cơ chế bảo mật qua DevEUI, AppEUI (JoinEUI), AppKey.

### 2.2. Hệ điều hành thời gian thực Zephyr RTOS
* **Lý do lựa chọn Zephyr RTOS:**
  - Hệ sinh thái nguồn mở tiêu chuẩn cho các thiết bị nhúng và IoT.
  - Quản lý cấu hình linh hoạt thông qua **Devicetree** (`.dts`) và **Kconfig** (`prj.conf`).
  - Hỗ trợ sẵn kiến trúc đa luồng (preemptive scheduling), cơ chế đồng bộ (Mutex, Semaphore, Message Queue).
  - Tích hợp sẵn subsystem LoRaWAN thông qua backend Semtech LoRaMac-node.
* **Cấu trúc quản lý mã nguồn:** Sử dụng công cụ `west` để quản lý manifest repository và các submodule phụ thuộc.

### 2.3. Khảo sát và lựa chọn phần cứng

| Thành phần | Linh kiện / Thiết bị chọn | Thông số kỹ thuật chính | Lý do lựa chọn |
|:---|:---|:---|:---|
| **MCU & LoRa RF** | RAK3172 (STM32WLE5CC) | ARM Cortex-M4 @ 48MHz, 256KB Flash, 64KB RAM, LoRa Tx 22dBm | Tích hợp sẵn MCU + RF, kích thước nhỏ gọn, Zephyr hỗ trợ tốt |
| **Cảm biến khói / gas** | [Ví dụ: MQ-2 / MQ-135 / Cảm biến quang] | [Analog / Digital threshold, 5V / 3.3V] | [Độ nhạy cao với khói và khí dễ cháy] |
| **Cảm biến nhiệt độ** | [Ví dụ: SHT30 / DHT22 / DS18B20] | [Giao tiếp I2C / 1-Wire, dải đo -40°C đến 125°C] | [Độ chính xác cao, dòng tĩnh thấp] |
| **Cảm biến lửa (Flame)** | [Ví dụ: Cảm biến quang hồng ngoại IR] | [Bước sóng 760nm - 1100nm, Digital out] | [Phát hiện tia lửa/lửa hở nhanh] |
| **Còi báo động (Buzzer)** | [Ví dụ: Active Buzzer 5V / 12V + Transistor lái] | [Âm lượng >= 85dB tại khoảng cách 1m] | [Đảm bảo báo động rõ ràng cho người xung quanh] |
| **Nguồn cấp** | [Ví dụ: Pin Li-ion 18650 / 3.7V qua LDO 3.3V] | [Dung lượng 2500mAh, mạch sạc TP4056] | [Duy trì hoạt động khi mất điện lưới] |

---

## 3. THIẾT KẾ HỆ THỐNG

### 3.1. Sơ đồ khối tổng thể hệ thống

```mermaid
flowchart TD
    subgraph "Khối Cảm Biến"
        S1["Cảm biến nhiệt độ/độ ẩm"]
        S2["Cảm biến khói / gas"]
        S3["Cảm biến tia lửa (Flame)"]
    end

    subgraph "Khối Xử Lý Trung Tâm (RAK3172 - Zephyr RTOS)"
        MCU["STM32WLE5CC (ARM Cortex-M4)"]
        FSM["Logic Kiểm Soát Báo Cháy & Phân Luồng"]
    end

    subgraph "Khối Cảnh Báo Tại Chỗ"
        BZ["Còi hú (Buzzer)"]
        LED["Đèn báo trạng thái / LED sự cố"]
    end

    subgraph "Hạ Tầng Mạng LoRaWAN & Giám Sát"
        GW["LoRaWAN Gateway"]
        TTS["The Things Stack / ChirpStack"]
        DASH["Giao diện Giám sát / Telegram Alert"]
    end

    S1 -->|I2C / ADC| MCU
    S2 -->|ADC / GPIO| MCU
    S3 -->|GPIO Ngắt ngoài| MCU
    MCU --> FSM
    FSM -->|Kích hoạt tức thì| BZ
    FSM -->|Chỉ thị trực quan| LED
    FSM -->|Uplink Packet qua LoRa RF| GW
    GW -->|Internet / MQTT| TTS
    TTS --> DASH
```

### 3.2. Thiết kế phần cứng & Sơ đồ kết nối

#### Sơ đồ chân kết nối (Pinout Mapping)

| Tên linh kiện | Chân trên linh kiện | Chân RAK3172 (STM32WL) | Chuẩn giao tiếp / Chức năng | Ghi chú cấu hình Zephyr |
|:---|:---|:---|:---|:---|
| **Còi Buzzer** | Control Pin (Base/Gate) | `PA0` (Ví dụ) | GPIO Output | `zephyr,user { alarm-gpios = ... }` |
| **Đèn LED báo** | Anode qua trở | `PA1` (Ví dụ) | GPIO Output | Config qua `aliases { led0 = ... }` |
| **Cảm biến lửa** | DO (Digital Out) | `PB2` (Ví dụ) | GPIO Input (Interrupt) | Ngắt sườn lên/xuống (Edge interrupt) |
| **Cảm biến khói** | AO (Analog Out) | `PB3` (ADC Ch2) | ADC 12-bit | Zephyr ADC API |
| **Cảm biến nhiệt độ** | SDA / SCL | `PA10` / `PA9` (Ví dụ) | I2C1 | `&i2c1 { status = "okay"; ... }` |
| **Debug UART** | TX / RX | `PA2` / `PA3` | USART2 (Console/Log) | 115200 8N1 |

> *Ghi chú: Đính kèm hình ảnh Schematic mạch nguyên lý hoặc sơ đồ breadboard thực tế tại đây:*
> 
> `![Sơ đồ nguyên lý mạch](path/to/schematic.png)`

### 3.3. Thiết kế phần mềm & Luồng xử lý

#### Kiến trúc phân tầng phần mềm trên Zephyr RTOS
* **Tầng Ứng dụng (Application):**
  - Luồng đọc cảm biến (`sensor_thread`): Định kỳ lấy mẫu hoặc kích hoạt bởi ngắt.
  - Luồng logic cảnh báo (`alarm_thread`): Xử lý thuật toán phát hiện cháy, bật/tắt còi tức thời.
  - Luồng truyền thông (`lorawan_thread`): Xử lý kết nối mạng, chuẩn bị payload và gửi uplink.
* **Tầng Hệ điều hành (Zephyr Kernel):** Quản lý threads, message queue trao đổi dữ liệu giữa các luồng.
* **Tầng Trình điều khiển (Drivers & Hardware Abstraction):** STM32 HAL, ADC driver, I2C driver, Semtech LoRaMac-node stack.

#### Sơ đồ máy trạng thái (FSM) báo động
```mermaid
stateDiagram-v2
    [*] --> KhoiTao : Khởi động nguồn
    KhoiTao --> KetNoiLoRa : Khởi tạo Devicetree & Cảm biến
    KetNoiLoRa --> TrangThaiBinhThuong : Gửi yêu cầu Join OTAA
    
    state TrangThaiBinhThuong {
        [*] --> DocCamBien
        DocCamBien --> KiemTraNguong : Chu kỳ (vd: mỗi 10s)
        KiemTraNguong --> DocCamBien : Dưới ngưỡng an toàn
    }

    TrangThaiBinhThuong --> TrangThaiCanhBao : Vượt ngưỡng nhiệt độ / khói / phát hiện lửa
    
    state TrangThaiCanhBao {
        [*] --> BatCoiTaiCho : Kích hoạt ngay lập tức
        BatCoiTaiCho --> GuiUplinkKhanCap : Gửi bản tin khẩn cấp (Alarm Payload)
        GuiUplinkKhanCap --> TheoDoi : Lặp lại còi & gửi định kỳ
    }

    TrangThaiCanhBao --> TrangThaiBinhThuong : Nút bấm tắt còi / Cảm biến hạ dưới ngưỡng
```

### 3.4. Định dạng bản tin truyền thông (Payload Format)

> *Thiết kế gói tin nhị phân (Binary payload) để tối ưu kích thước truyền qua LoRa (ví dụ: 6 - 8 bytes):*

| Byte Offset | Trường dữ liệu | Kiểu dữ liệu | Đơn vị / Ý nghĩa | Ví dụ giá trị |
|:---:|:---|:---:|:---|:---|
| **Byte 0** | Message Type / Status | `uint8_t` | `0x01`: Định kỳ, `0xFF`: Báo cháy khẩn cấp | `0xFF` |
| **Byte 1 - 2** | Nhiệt độ (Temperature) | `int16_t` | Giá trị x 100 (°C) (ví dụ: 3250 = 32.5°C) | `0x0CB2` |
| **Byte 3** | Độ ẩm (Humidity) | `uint8_t` | Phần trăm % (0 - 100%) | `65` (`0x41`) |
| **Byte 4 - 5** | Nồng độ khí gas / khói | `uint16_t` | Giá trị ADC thô hoặc ppm | `0x01A4` |
| **Byte 6** | Mức pin (Battery Level) | `uint8_t` | Tỉ lệ % pin hoặc điện áp (x 10 V) | `37` (3.7V) |

---

## 4. KẾT QUẢ THỰC HIỆN GIỮA KÌ

### 4.1. Môi trường phát triển và toolchain đã thiết lập
* [x] Cài đặt **Zephyr RTOS v4.4.0** và **Zephyr SDK 1.0.1** trên nền tảng Linux/Ubuntu.
* [x] Quản lý mã nguồn theo cấu trúc `west workspace` manifest repo chuẩn.
* [x] Cấu hình nạp và gỡ lỗi (Flash/Debug) thông qua [ST-Link v2 / J-Link / Hydrabus / PyOCD].
* [x] Build thành công ứng dụng mẫu cho board mục tiêu `rak3172/stm32wle5xx`.

### 4.2. Các module / tính năng đã hoàn thành

| STT | Hạng mục công việc | Trạng thái | Chi tiết kết quả đạt được |
|:---:|:---|:---:|:---|
| 1 | Dựng khung phần mềm (Skeleton Project) | Hoàn thành | Đã tách riêng app, file cấu hình Kconfig (`prj.conf`), overlay Devicetree (`app.overlay`). |
| 2 | Điều khiển ngoại vi cơ bản (GPIO, ADC) | Hoàn thành | Bật tắt còi buzzer, đọc được tín hiệu ADC từ cảm biến. |
| 3 | Driver cảm biến nhiệt độ & khói | Đang hoàn thiện | Đọc được giá trị thô, đang hiệu chuẩn sang giá trị vật lý. |
| 4 | Ngăn xếp LoRaWAN (LoRaMac-node) | Hoàn thành | Đăng ký thành công thiết bị lên The Things Network (TTN) bằng phương thức OTAA. |
| 5 | Gửi bản tin Uplink định kỳ | Hoàn thành | Truyền thành công frame dữ liệu mẫu lên TTN theo chu kỳ. |
| 6 | Cơ chế ngắt cảnh báo khẩn cấp | Đang thử nghiệm | Đã viết logic kích hoạt còi, đang ghép nối với payload gửi tin khẩn cấp. |

### 4.3. Kết quả đo đạc & Thử nghiệm thực tế

#### Nhật ký Log UART khi thiết bị khởi động và Join mạng:
```text
*** Booting Zephyr OS build v4.4.0 ***
[00:00:00.100] <inf> fire_alarm: Khoi dong he thong chuong bao chay RAK3172
[00:00:00.150] <inf> fire_alarm: Khoi tao cam bien GPIO & ADC: OK
[00:00:00.500] <inf> lora_module: Bat dau qua trinh Join OTAA LoRaWAN...
[00:00:04.200] <inf> lora_module: Join Network thanh cong! DevAddr: 0x260Bxxxx
[00:00:04.250] <inf> fire_alarm: Gui ban tin khoi dong len TTN... OK (SF: 9, RSSI: -68 dBm, SNR: 8.5 dB)
```

#### Hình ảnh minh chứng kết quả (Hardware & Dashboard):
> *Chèn hình ảnh mạch thực tế trên bàn thí nghiệm và ảnh chụp màn hình dữ liệu nhận trên The Things Network:*
> 
> `![Hình ảnh phần cứng thử nghiệm](path/to/hardware_demo.jpg)`  
> *Hình 4.1: Bo mạch RAK3172 kết nối cảm biến và còi báo trên breadboard.*
> 
> `![Dữ liệu Uplink trên The Things Network](path/to/ttn_console.png)`  
> *Hình 4.2: Dữ liệu bản tin LoRaWAN nhận được tại giao diện TTN Console.*

### 4.4. Đánh giá tiến độ so với kế hoạch ban đầu
* **Mức độ hoàn thành tổng thể:** Đạt khoảng **[60% - 70%]** khối lượng công việc của toàn bộ đề tài.
* **Đánh giá chung:** Đã giải quyết được các khâu khó nhất về phần cứng lõi (giao tiếp vi điều khiển, tích hợp hệ điều hành Zephyr RTOS, ngăn xếp RF LoRaWAN). Đủ điều kiện để bước vào giai đoạn hoàn thiện sản phẩm cuối kỳ.

---

## 5. KHÓ KHĂN, TỒN TẠI & KẾ HOẠCH GIAI ĐOẠN CUỐI KÌ

### 5.1. Khó khăn gặp phải và giải pháp xử lý

1. **Khó khăn về tương thích Driver Zephyr với STM32WLE5:**
   - *Vấn đề:* Ban đầu gặp khó khăn khi cấu hình chân RF Switch và module LoRa tích hợp trên chip STM32WLE5 của RAK3172.
   - *Giải pháp:* Sử dụng backend `LoRaMac-node` được Zephyr hỗ trợ chính thức cho `st,stm32wl-subghz-radio`, tinh chỉnh devicetree overlay cho board `rak3172`.

2. **Vấn đề kích hoạt còi độc lập khi mạng LoRaWAN mất kết nối:**
   - *Vấn đề:* Tránh tình trạng hàm gửi tin LoRa bị block (chờ ACK hoặc đợi duty cycle) làm trễ việc hú còi báo động.
   - *Giải pháp:* Tách việc cảnh báo còi thành một thread riêng có độ ưu tiên cao (`alarm_thread`) hoặc xử lý trực tiếp ngay trong ISR ngắt cảm biến.

3. **[Khó khăn khác - Điền nếu có]:**
   - *Vấn đề:* [...]
   - *Giải pháp:* [...]

### 5.2. Các vấn đề còn tồn đọng
- [ ] Mạch phần cứng vẫn đang cắm trên breadboard / module rời, chưa hàn lên mạch in (PCB) hoàn chỉnh.
- [ ] Chưa tối ưu hóa chế độ ngủ sâu (Low-power / Deep sleep) của MCU để tiết kiệm pin.
- [ ] Chưa có vỏ hộp bảo vệ đạt tiêu chuẩn chống bụi/nhiệt độ cho cảm biến báo cháy.
- [ ] Chưa tích hợp Gateway riêng độc lập nếu khu vực thử nghiệm ngoài vùng phủ sóng TTN công cộng.

### 5.3. Kế hoạch và phân công công việc giai đoạn cuối kỳ

```mermaid
gantt
    title Kế hoạch triển khai giai đoạn 2 (Cuối kỳ)
    dateFormat  YYYY-MM-DD
    section Phần cứng & Cơ khí
    Thiết kế Schematic & PCB hoàn chỉnh :a1, 2026-10-26, 10d
    Gia công, hàn linh kiện & test mạch  :a2, after a1, 7d
    Thiết kế & in 3D vỏ hộp thiết bị   :a3, after a2, 5d
    section Phần mềm & Ứng dụng
    Hoàn thiện thuật toán lọc nhiễu cảm biến :b1, 2026-10-26, 8d
    Tối ưu hóa năng lượng (Low-power mode)   :b2, after b1, 7d
    Xây dựng Dashboard / Cảnh báo Telegram   :b3, 2026-11-05, 10d
    section Tích hợp & Báo cáo
    Thử nghiệm thực địa & đo đạc khoảng cách :c1, after a3, 7d
    Viết báo cáo tổng kết & chuẩn bị Slide   :c2, after c1, 6d
```

| Tuần | Nội dung công việc | Người phụ trách | Sản phẩm bàn giao dự kiến |
|:---:|:---|:---:|:---|
| **Tuần 1 - 2** | Hoàn thiện thiết kế bo mạch PCB, xuất file Gerber đặt mạch | [Thành viên B] | File Schematic & PCB Altium/KiCad |
| **Tuần 2 - 3** | Viết code Low Power (Stop mode), xử lý lọc nhiễu cảm biến | [Thành viên A] | Source code Zephyr tối ưu pin |
| **Tuần 3 - 4** | Xây dựng Web Dashboard (ThingsBoard/Node-RED) & bot Telegram | [Thành viên C] | Dashboard hiển thị trạng thái theo thời gian thực |
| **Tuần 4 - 5** | Hàn mạch, lắp ráp vào vỏ hộp, đo đạc khoảng cách truyền thực tế | Cả nhóm | Thiết bị demo hoàn chỉnh |
| **Tuần 6** | Viết báo cáo tổng kết cuối kỳ, làm slide và video demo | Cả nhóm | Báo cáo hoàn chỉnh, Slide thuyết trình |

---

## 6. TÀI LIỆU THAM KHẢO

1. **Zephyr Project Documentation (v4.4.0):** [https://docs.zephyrproject.org/latest/](https://docs.zephyrproject.org/latest/)
2. **STMicroelectronics:** *STM32WLE5xx Advanced Arm-based 32-bit MCU with Sub-GHz radio solution Datasheet & Reference Manual.*
3. **RAKwireless Documentation Center:** *RAK3172 WisDuo LPWAN Module Datasheet & Hardware Guide.*
4. **LoRa Alliance:** *LoRaWAN 1.0.4 Regional Parameters (AS923 / EU868).*
5. **The Things Network:** *LoRaWAN Architecture and Security Documentation.*
