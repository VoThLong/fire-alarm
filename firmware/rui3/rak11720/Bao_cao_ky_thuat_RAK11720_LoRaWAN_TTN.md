# BÁO CÁO KỸ THUẬT  
## THỬ NGHIỆM UPLINK LoRaWAN VỚI RAK11720 TRÊN THE THINGS STACK

**Thiết bị đầu cuối:** RAKwireless RAK11720  
**Firmware:** RUI_4.2.4_RAK11720  
**Chế độ mạng:** LoRaWAN OTAA – Class A  
**Frequency plan:** AS923-2 (AS923 Group 2)  
**Nền tảng mạng:** The Things Stack Sandbox (EU1)  
**Gateway:** Browan MiniHub Pro Indoor LoRaWAN Gateway  
**Ngày thực hiện:** 29/09/2026  

---

## 1. Mục tiêu thử nghiệm

- Cấu hình module RAK11720 hoạt động ở chế độ LoRaWAN với cơ chế kích hoạt OTAA.
- Thiết lập đúng vùng tần số AS923-2 và chế độ thiết bị Class A.
- Thực hiện quá trình join vào The Things Stack thông qua gateway LoRaWAN.
- Gửi một uplink thử nghiệm từ RAK11720 và xác nhận dữ liệu được nhận, xử lý và hiển thị trên The Things Stack.
- Phân tích các lỗi/cảnh báo xuất hiện trong quá trình thử nghiệm và xác định phạm vi ảnh hưởng của chúng.

---

## 2. Cấu hình hệ thống

### 2.1. Thiết bị đầu cuối

Thiết bị sử dụng là **RAKwireless RAK11720** chạy firmware **RUI3 phiên bản RUI_4.2.4_RAK11720**. Module được điều khiển thông qua giao diện AT command.

| Tham số | Giá trị | AT command |
|---|---|---|
| Network working mode | LoRaWAN | `AT+NWM=1` |
| Join mode | OTAA | `AT+NJM=1` |
| Region | AS923-2 | `AT+BAND=9` |
| Device class | Class A | `AT+CLASS=A` |
| ADR | Bật | `AT+ADR=1` |
| Confirmed uplink | Tắt | `AT+CFM=0` |
| Data rate quan sát | DR5 | `AT+DR=5` |

### 2.2. Thông tin OTAA

| Tham số | Giá trị |
|---|---|
| JoinEUI / AppEUI | `0000000000000000` |
| DevEUI | `70B3D57ED00791D6` |
| AppKey | Đã cấu hình trên thiết bị và Network Server; không ghi đầy đủ trong báo cáo để tránh lộ khóa. |

### 2.3. Gateway và Network Server

Gateway sử dụng là **Browan MiniHub Pro Indoor LoRaWAN Gateway**.

Trên The Things Stack, gateway được cấu hình:

- **Frequency plan:** Asia 920–923 MHz (AS923 Group 2)
- **Default channels:** bật
- **Kết nối LNS:** hoạt động
- **Network Server:** The Things Stack Sandbox

Frequency plan này phù hợp với cấu hình:

```text
AT+BAND=9
```

trên RAK11720.

---

## 3. Quy trình cấu hình và kiểm thử

### 3.1. Cấu hình LoRaWAN

Các lệnh AT chính được sử dụng:

```text
AT+NWM=1
AT+NJM=1
AT+BAND=9
AT+CLASS=A
AT+DEVEUI=70B3D57ED00791D6
AT+APPEUI=0000000000000000
AT+APPKEY=<AppKey>
AT+ADR=1
AT+CFM=0
```

Ý nghĩa:

- `AT+NWM=1`: chọn chế độ LoRaWAN.
- `AT+NJM=1`: chọn OTAA.
- `AT+BAND=9`: chọn AS923-2.
- `AT+CLASS=A`: sử dụng LoRaWAN Class A.
- `AT+ADR=1`: bật Adaptive Data Rate.
- `AT+CFM=0`: dùng unconfirmed uplink trong quá trình thử nghiệm.

---

### 3.2. Thực hiện OTAA Join

Quá trình join được khởi tạo bằng:

```text
AT+JOIN=1:0:10:8
```

Sau khi cấu hình đúng, module trả về:

```text
+EVT:JOINED
```

Trạng thái mạng được kiểm tra bằng:

```text
AT+NJS=?
```

Kết quả:

```text
AT+NJS=1
OK
```

Điều này xác nhận thiết bị đã join thành công vào mạng LoRaWAN.

Các tham số kiểm tra sau khi join:

```text
AT+BAND=9
AT+DR=5
AT+ADR=1
AT+CFM=0
AT+CLASS=A
```

---

### 3.3. Gửi uplink thử nghiệm

Payload thử nghiệm được chọn là 4 byte:

```text
DE AD BE EF
```

Gửi trên **FPort 10** bằng lệnh:

```text
AT+SEND=10:DEADBEEF
```

RAK11720 phản hồi:

```text
OK
+EVT:TX_DONE
```

`TX_DONE` chỉ xác nhận radio đã hoàn thành quá trình phát. Nó không tự đảm bảo rằng gateway hoặc Network Server đã nhận được gói.

Do đó, kết quả cần tiếp tục được xác minh trên The Things Stack.

---

## 4. Kết quả thử nghiệm

### 4.1. Kết quả OTAA Join

The Things Stack ghi nhận các sự kiện:

```text
Accept join-request
Successfully processed join-request
Forward join-accept message
```

Điều này xác nhận:

1. RAK11720 phát Join Request.
2. Gateway nhận được Join Request.
3. The Things Stack xử lý Join Request thành công.
4. Join Accept được tạo và gửi về phía gateway.
5. RAK11720 nhận Join Accept và chuyển sang trạng thái joined.

Luồng dữ liệu có thể biểu diễn như sau:

```text
RAK11720
    |
    | Join Request
    v
LoRaWAN Gateway
    |
    v
The Things Stack
    |
    | Join Accept
    v
LoRaWAN Gateway
    |
    v
RAK11720
```

---

### 4.2. Kết quả uplink

Sau khi gửi:

```text
AT+SEND=10:DEADBEEF
```

The Things Stack ghi nhận:

```text
Forward uplink data message
Payload: DE AD BE EF
FPort: 10
```

Ngoài ra còn có:

```text
Successfully processed data message
```

Thông tin trong Event Details cho thấy:

```json
{
  "f_port": 10,
  "frm_payload": "3q2+7w=="
}
```

Trong đó `3q2+7w==` là dạng Base64 của payload:

```text
DE AD BE EF
```

Như vậy uplink đã đi qua đầy đủ chuỗi:

```text
RAK11720
    |
    v
LoRaWAN Gateway
    |
    v
The Things Stack Network Server
    |
    v
Application Layer
```

### 4.3. Một số thông số RF quan sát được

| Thông số | Giá trị quan sát |
|---|---|
| FPort | 10 |
| Payload | `DE AD BE EF` |
| Trạng thái RAK11720 | `+EVT:TX_DONE` |
| Trạng thái TTN | Successfully processed data message |
| RSSI | khoảng `-36 dBm` đến `-41 dBm` |
| SNR | khoảng `7.75 dB` đến `9.25 dB` |
| Data rate | quan sát thấy `SF10BW125` và `SF7BW125` |

RSSI khoảng `-36 dBm` đến `-41 dBm` cho thấy tín hiệu thu tại gateway rất mạnh trong điều kiện thử nghiệm.

Việc data rate thay đổi giữa các uplink là phù hợp với việc ADR đang được bật:

```text
AT+ADR=1
```

---

## 5. Phân tích lỗi và cảnh báo

### 5.1. `JOIN_FAILED_RX_TIMEOUT`

Trong giai đoạn đầu, thiết bị từng báo:

```text
+EVT:JOIN_FAILED_RX_TIMEOUT
```

Sự kiện này cho biết thiết bị không nhận được phản hồi join trong cửa sổ nhận RX tương ứng.

Sau khi cấu hình lại OTAA và thực hiện join bằng:

```text
AT+JOIN=1:0:10:8
```

thiết bị đã nhận:

```text
+EVT:JOINED
```

Do không có đầy đủ log RF tại đúng thời điểm lỗi ban đầu, chưa thể kết luận một nguyên nhân gốc duy nhất. Lỗi có thể liên quan tới:

- cấu hình OTAA chưa hoàn chỉnh,
- thời điểm hoặc số lần retry,
- trạng thái gateway,
- đường truyền RF,
- hoặc quá trình downlink Join Accept.

---

### 5.2. `Console: Network error`

Trong trang Live Data từng xuất hiện:

```text
Console: Network error
The stream connection was lost due to a network error
```

Lỗi này xảy ra ở luồng hiển thị Live Data trên trình duyệt và không phải bằng chứng trực tiếp rằng LoRaWAN gateway hoặc Network Server bị lỗi.

Sau khi refresh giao diện, các event vẫn tiếp tục được hiển thị.

---

### 5.3. Payload formatter warning

The Things Stack hiển thị cảnh báo:

```text
Unknown fPort or Payload length
```

Nguyên nhân là Payload Formatter hiện tại không có quy tắc giải mã cho:

```text
FPort   = 10
Payload = DEADBEEF
```

Đây chỉ là cảnh báo ở tầng giải mã dữ liệu ứng dụng.

Raw payload vẫn được nhận và xử lý thành công.

---

### 5.4. Webhook timeout

The Things Stack ghi nhận:

```text
Fail to send webhook
Request: Context deadline exceeded
```

Điều này cho thấy endpoint webhook không phản hồi trong thời gian cho phép.

Lỗi này nằm ở tầng tích hợp ứng dụng:

```text
The Things Stack
       |
       v
    Webhook
       |
       X
   Application
```

Nó không phải lỗi của:

- LoRa RF,
- LoRaWAN MAC,
- gateway,
- hay uplink từ RAK11720.

---

## 6. Đánh giá kết quả

| Hạng mục | Kết quả |
|---|---|
| RAK11720 hoạt động ở LoRaWAN mode | Đạt |
| Region AS923-2 | Đạt |
| Class A | Đạt |
| OTAA Join | Đạt |
| Uplink từ node đến gateway | Đạt |
| Gateway forward dữ liệu lên The Things Stack | Đạt |
| Network Server xử lý uplink | Đạt |
| Payload Formatter | Cần cấu hình thêm |
| Webhook | Cần kiểm tra endpoint / timeout |

---

## 7. Kết luận

Thử nghiệm đã xác nhận RAK11720 có thể hoạt động thành công ở chế độ:

```text
LoRaWAN
OTAA
AS923-2
Class A
ADR enabled
Unconfirmed uplink
```

Thiết bị đã join thành công vào The Things Stack và gửi uplink thử nghiệm:

```text
DE AD BE EF
```

trên:

```text
FPort 10
```

Gateway nhận được gói tin và The Things Stack xử lý uplink thành công.

Như vậy, chuỗi truyền cơ bản:

```text
RAK11720
    |
    v
LoRaWAN Gateway
    |
    v
The Things Stack
```

đã được kiểm chứng hoạt động.

Các vấn đề còn lại hiện nằm chủ yếu ở tầng ứng dụng, gồm:

- Payload Formatter chưa hỗ trợ payload thử nghiệm.
- Webhook đang bị timeout.

Do đó, các bước tiếp theo nên tập trung vào:

1. Xây dựng payload format cho dữ liệu cảm biến thực tế.
2. Viết Payload Formatter tương ứng trên The Things Stack.
3. Kiểm tra endpoint webhook.
4. Forward dữ liệu từ The Things Stack về server/VPS.
5. Lưu dữ liệu vào database.
6. Xây dựng dashboard theo dõi.
7. Thực hiện đo RSSI, SNR và packet delivery ratio ở nhiều khoảng cách khác nhau.

---

# Phụ lục A. Chuỗi AT command tối thiểu

```text
AT+NWM=1
AT+NJM=1
AT+BAND=9
AT+CLASS=A

AT+DEVEUI=70B3D57ED00791D6
AT+APPEUI=0000000000000000
AT+APPKEY=<AppKey>

AT+ADR=1
AT+CFM=0

AT+JOIN=1:0:10:8

AT+NJS=?
AT+BAND=?
AT+DR=?
AT+ADR=?
AT+CFM=?
AT+CLASS=?

AT+SEND=10:DEADBEEF
```

---

# Phụ lục B. Kết quả mong đợi

## Join thành công

```text
+EVT:JOINED
```

Kiểm tra:

```text
AT+NJS=?
```

Kết quả:

```text
AT+NJS=1
OK
```

## Gửi uplink

```text
AT+SEND=10:DEADBEEF
```

Phản hồi trên RAK11720:

```text
OK
+EVT:TX_DONE
```

The Things Stack:

```text
Forward uplink data message
Payload: DE AD BE EF
FPort: 10

Successfully processed data message
```
