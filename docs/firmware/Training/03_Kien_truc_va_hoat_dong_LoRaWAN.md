# KIẾN TRÚC VÀ HOẠT ĐỘNG CỦA LoRaWAN

> **Phạm vi tài liệu:** Trình bày các thành phần, luồng bản tin, phương thức kích hoạt, device class, bảo mật và giới hạn vận hành cần thiết cho đề tài. Tài liệu chưa đi vào API hoặc code của một RTOS cụ thể.

## 1. Vai trò của LoRaWAN

LoRa cung cấp lớp truyền tín hiệu vô tuyến, còn LoRaWAN tổ chức các liên kết LoRa thành một mạng IoT có thể quản lý nhiều thiết bị. LoRaWAN xác định cách thiết bị tham gia mạng, cách bản tin được chuyển tiếp, cách kiểm tra tính hợp lệ và cách dữ liệu đến ứng dụng.

LoRaWAN không phải mạng mesh giữa các end device thông thường. Kiến trúc cơ bản là **star-of-stars**: end device truyền trực tiếp đến một hoặc nhiều gateway trong vùng phủ, còn các gateway chuyển bản tin đến network server qua kết nối IP.

## 2. Các thành phần của mạng

```text
End Device
    │ LoRa RF
    ▼
Gateway
    │ IP backhaul
    ▼
Network Server
    ├── Join Server
    └── Application Server
             │
             ▼
        Dashboard/API
```

### 2.1. End device

End device là cảm biến, bộ chấp hành hoặc thiết bị kết hợp cả hai. Thiết bị khởi tạo phần lớn uplink và thường được tối ưu để tiết kiệm năng lượng.

Trong đề tài, RAK3172 cùng cảm biến tạo thành end device. Nó đọc trạng thái, tạo payload và gửi uplink cảnh báo.

### 2.2. Gateway

Gateway thu các packet LoRa từ end device và chuyển tiếp chúng đến network server. Gateway không xử lý logic cảnh báo của ứng dụng và end device không cần “ghép cặp” cố định với một gateway duy nhất.

Một uplink có thể được nhiều gateway thu đồng thời. Mỗi gateway chuyển một bản sao lên network server; server nhận biết và loại bỏ bản sao trùng. Tính chất này có thể tăng độ phủ nếu khu vực có nhiều gateway.

Gateway cần một đường backhaul như Ethernet, Wi-Fi hoặc mạng di động. Vì vậy liên kết end device–gateway còn hoạt động chưa đủ để dữ liệu đến ứng dụng nếu gateway mất Internet.

### 2.3. Network Server

Network Server quản lý hoạt động mạng, bao gồm:

- Kiểm tra tính hợp lệ và toàn vẹn của bản tin.
- Loại bỏ các uplink trùng lặp.
- Xử lý MAC command.
- Quản lý data rate và một số tham số vô tuyến.
- Chọn gateway phù hợp để gửi downlink.
- Chuyển payload ứng dụng đến Application Server.

### 2.4. Application Server

Application Server xử lý dữ liệu có ý nghĩa đối với ứng dụng. Tại đây payload có thể được giải mã thành các trường như trạng thái cháy, nhiệt độ, pin và mã thiết bị; sau đó dữ liệu được lưu hoặc đưa lên dashboard.

### 2.5. Join Server

Join Server tham gia quá trình OTAA, lưu thông tin gốc và hỗ trợ tạo khóa phiên. Cách phân chia vai trò và tên khóa có khác biệt giữa LoRaWAN 1.0.x và 1.1, vì vậy khi triển khai phải đối chiếu đúng phiên bản của end device và network server.

## 3. Luồng uplink

Uplink là bản tin từ end device lên mạng:

1. End device tạo payload.
2. LoRaWAN stack tạo frame, thêm địa chỉ, frame counter và MIC.
3. Radio phát packet LoRa.
4. Mọi gateway phù hợp trong vùng phủ có thể thu packet.
5. Gateway chuyển packet cùng metadata như RSSI và SNR đến Network Server.
6. Network Server kiểm tra, loại bản sao và chuyển dữ liệu ứng dụng đến Application Server.
7. Application Server giải mã payload và thực hiện logic ứng dụng.

Trong hệ thống cảnh báo cháy, uplink là hướng truyền chính.

## 4. Luồng downlink

Downlink là bản tin từ mạng về end device. Network Server chọn gateway để phát và phải tuân theo cửa sổ nhận của device class.

Downlink có thể dùng để:

- Xác nhận một confirmed uplink.
- Gửi lệnh điều khiển.
- Thay đổi cấu hình ứng dụng.
- Chuyển MAC command.

Khả năng downlink bị hạn chế hơn uplink do gateway phải phát vô tuyến, chịu quy định phổ tần và không thể thu trong thời gian đang phát trên cùng chuỗi RF. Vì vậy không nên thiết kế hệ thống phụ thuộc vào quá nhiều downlink.

## 5. Device Class

### 5.1. Class A

Class A là lớp cơ bản mà mọi LoRaWAN end device phải hỗ trợ. Sau mỗi uplink, thiết bị mở hai cửa sổ nhận ngắn để chờ downlink.

Ưu điểm:

- Tiết kiệm năng lượng nhất.
- Phù hợp với thiết bị dùng pin.
- Cấu trúc hoạt động đơn giản.

Hạn chế:

- Mạng chỉ có thể gửi downlink sau khi thiết bị vừa gửi uplink.
- Không phù hợp khi server phải chủ động điều khiển ngay tại thời điểm bất kỳ.

Đối với node báo cháy chủ yếu gửi cảnh báo lên server, Class A là điểm bắt đầu hợp lý cho mô hình.

### 5.2. Class B

Class B bổ sung các thời điểm nhận được lập lịch. Thiết bị đồng bộ với mạng và mở thêm các cửa sổ nhận định kỳ.

Nó cho phép downlink có độ trễ dự đoán tốt hơn Class A nhưng tăng độ phức tạp và năng lượng tiêu thụ.

### 5.3. Class C

Class C giữ bộ thu mở gần như liên tục, trừ lúc đang phát. Downlink có thể được gửi với độ trễ thấp hơn nhưng thiết bị tiêu thụ năng lượng lớn hơn đáng kể.

Class C phù hợp hơn với thiết bị có nguồn cấp ổn định. Không nên chọn Class C chỉ vì nghe “nhanh hơn” nếu node chạy pin và không thật sự cần downlink tức thời.

## 6. Kích hoạt thiết bị: OTAA và ABP

End device phải được kích hoạt trước khi trao đổi data message.

### 6.1. OTAA

Over-the-Air Activation thực hiện thủ tục join:

```text
End Device ── Join-request ──► Network/Join Server
End Device ◄── Join-accept ─── Network/Join Server
```

Sau khi join thành công, thiết bị nhận địa chỉ và tạo các khóa phiên. Khóa gốc không được gửi trực tiếp qua vô tuyến.

Ưu điểm:

- Được khuyến nghị và an toàn hơn ABP.
- Tạo khóa phiên khi tham gia mạng.
- Dễ quản lý thay đổi mạng hơn.

Thiết bị phải quản lý DevNonce đúng quy tắc và lưu trạng thái cần thiết qua reset; nếu tái sử dụng giá trị không hợp lệ, network server có thể từ chối join để chống replay attack.

### 6.2. ABP

Activation By Personalization cấu hình sẵn địa chỉ và session key trong thiết bị. Thiết bị không cần trao đổi join-request/join-accept trước khi gửi dữ liệu.

ABP có thể tiện khi thử nghiệm nhưng kém linh hoạt và thường không được ưu tiên cho hệ thống mới. Reset frame counter hoặc dùng sai trạng thái phiên có thể khiến network server từ chối bản tin hoặc làm suy yếu bảo mật nếu cấu hình không đúng.

### 6.3. Lựa chọn cho đề tài

Nên ưu tiên OTAA. Việc join là một phần cần kiểm thử và thể hiện đầy đủ hơn quy trình của một LoRaWAN end device.

## 7. Data message

LoRaWAN có uplink và downlink, mỗi hướng có loại confirmed và unconfirmed.

### 7.1. Unconfirmed message

Phía nhận không bắt buộc gửi ACK. Ưu điểm là giảm downlink và airtime do phát lại. Tuy nhiên bên gửi không biết chắc một packet cụ thể đã đến server.

### 7.2. Confirmed message

Phía nhận phải gửi ACK. Nếu không nhận ACK, thiết bị có thể thử lại theo giới hạn của stack.

Confirmed không tạo ra bảo đảm tuyệt đối:

- Uplink có thể mất.
- ACK có thể mất dù server đã nhận uplink.
- Retransmission làm airtime và năng lượng tăng.
- Nhiều confirmed uplink đồng thời có thể làm mạng quá tải downlink.

Với cảnh báo, không nên đơn giản đặt mọi packet thành confirmed. Một chiến lược hợp lý hơn có thể kết hợp gửi lặp có kiểm soát, sequence number, heartbeat và logic khử trùng lặp ở ứng dụng. Thiết kế cụ thể cần kiểm thử.

## 8. Cấu trúc frame ở mức cần thiết

Một data frame LoRaWAN có thể nhìn ở mức khái quát:

```text
MHDR | FHDR | FPort | FRMPayload | MIC
```

- **MHDR:** loại message và phiên bản chính.
- **FHDR:** địa chỉ thiết bị, frame control, frame counter và tùy chọn MAC.
- **FPort:** xác định cách sử dụng payload.
- **FRMPayload:** dữ liệu ứng dụng hoặc MAC command tùy FPort.
- **MIC:** kiểm tra toàn vẹn và tính xác thực.

Frame counter giúp chống replay attack. Việc reset thiết bị không được làm mất hoặc tái sử dụng trạng thái một cách tùy tiện.

## 9. Payload ứng dụng

Payload nên là dữ liệu nhị phân ngắn, có cấu trúc ổn định. Ví dụ ở mức thiết kế:

```text
version | message_type | alarm_flags | temperature | battery | sequence
```

Các nguyên tắc nên áp dụng:

- Có version để thay đổi định dạng về sau.
- Dùng bit flag cho nhiều trạng thái Boolean.
- Có sequence hoặc event ID để nhận biết bản tin lặp.
- Quy định rõ byte order và hệ số scale.
- Không gửi chuỗi JSON dài trực tiếp nếu không cần thiết.
- Không đưa khóa bảo mật hoặc thông tin nhạy cảm vào payload.

Giới hạn payload phụ thuộc region và data rate. Vì vậy kích thước phải được kiểm tra theo cấu hình mạng thực tế.

## 10. Region và frequency plan

LoRaWAN không sử dụng một kế hoạch tần số duy nhất trên toàn thế giới. Regional Parameters xác định kênh, data rate, công suất và các quy tắc liên quan cho từng vùng.

RAK3172 hỗ trợ nhiều band, nhưng phần cứng hỗ trợ không có nghĩa mọi band đều được phép tại nơi triển khai. Với Việt Nam, nhóm phải xác minh quy định hiện hành và chọn biến thể AS923 phù hợp với gateway/network server đang dùng. Không nên sao chép cấu hình EU868 hoặc US915 từ tutorial nếu chưa kiểm tra.

End device và gateway phải dùng frequency plan tương thích. Sai region có thể khiến join thất bại hoàn toàn dù code vẫn chạy và radio vẫn phát.

## 11. Data Rate và ADR

Trong LoRaWAN, Data Rate thường ánh xạ đến một tổ hợp modulation, SF và BW theo region. Data rate cao hơn thường giúp giảm airtime nhưng cần chất lượng liên kết tốt hơn.

Adaptive Data Rate (ADR) cho phép mạng đề xuất điều chỉnh data rate và công suất dựa trên lịch sử liên kết. ADR phù hợp với node tương đối cố định. Đối với thiết bị di chuyển nhanh hoặc môi trường thay đổi mạnh, việc sử dụng cần được cân nhắc.

Node báo cháy cố định trong phòng có thể hưởng lợi từ ADR sau khi mạng thu đủ dữ liệu, nhưng không nên giả định ADR sẽ lập tức tối ưu ngay từ packet đầu tiên.

## 12. Duty cycle, airtime và dung lượng mạng

LoRaWAN dùng phổ tần chung nên mỗi thiết bị phải hạn chế thời gian phát theo quy định và chính sách mạng. Một packet SF cao chiếm kênh lâu hơn packet SF thấp.

Khi số node hoặc tần suất gửi tăng:

- Xác suất va chạm tăng.
- Gateway dành nhiều tài nguyên hơn.
- Downlink trở nên khan hiếm.
- Thời gian chờ do duty cycle có thể tăng.

Vì vậy payload cần ngắn, không gửi dồn dập và chỉ yêu cầu ACK khi có lý do rõ ràng.

## 13. Bảo mật

LoRaWAN sử dụng cơ chế mật mã dựa trên AES-128 để bảo vệ tính toàn vẹn của bản tin và tính bí mật của payload ứng dụng. Mạng và ứng dụng sử dụng các vai trò khóa khác nhau; chi tiết thay đổi giữa LoRaWAN 1.0.x và 1.1.

Bảo mật theo chuẩn chỉ có hiệu lực khi hệ thống quản lý khóa đúng:

- Không commit AppKey/NwkKey vào repository công khai.
- Không in khóa ra log hoặc gửi trong payload.
- Mỗi thiết bị cần định danh và khóa phù hợp.
- Bảo vệ file cấu hình và dashboard mạng.
- Duy trì frame counter/nonce đúng quy tắc.
- Có quy trình thu hồi hoặc thay khóa khi thiết bị thất lạc.

LoRaWAN bảo vệ đường truyền không tự động bảo vệ toàn bộ backend, API, database hoặc tài khoản người dùng.

## 14. Giới hạn độ tin cậy

LoRaWAN sử dụng môi trường vô tuyến dùng chung và không cấp riêng một kênh cố định cho mỗi node. Packet có thể mất do nhiễu, va chạm, fading, gateway offline hoặc backhaul lỗi.

Đối với đề tài cảnh báo cháy, cần tách hai mức:

### 14.1. Cảnh báo tại chỗ

Còi, đèn hoặc cơ chế cảnh báo cục bộ phải hoạt động độc lập với LoRaWAN. Nếu gateway hoặc Internet hỏng, người trong khu vực vẫn cần được cảnh báo.

### 14.2. Thông báo từ xa

LoRaWAN là kênh bổ sung để chuyển trạng thái ra ngoài. Có thể tăng khả năng quan sát bằng:

- Heartbeat định kỳ.
- Sequence number.
- Gửi lại sự kiện theo giới hạn.
- Báo node mất liên lạc tại backend.
- Theo dõi gateway và backhaul.
- Lưu thời điểm cảm biến phát hiện sự kiện trong payload.

Không được mô tả mô hình môn học là hệ thống báo cháy an toàn tính mạng đã được chứng nhận.

## 15. Các quyết định cho prototype

| Hạng mục | Định hướng ban đầu | Cần kiểm chứng |
|---|---|---|
| Device class | Class A | Độ trễ và nhu cầu downlink |
| Activation | OTAA | Lưu DevNonce và trạng thái qua reset |
| Uplink | Unconfirmed định kỳ; chiến lược riêng cho alarm | Tỷ lệ nhận và tải mạng |
| Region | AS923 phù hợp triển khai | Quy định tại Việt Nam và gateway |
| Payload | Nhị phân, ngắn, có version và sequence | Kích thước theo data rate |
| Cảnh báo cục bộ | Bắt buộc trong mô hình | Thiết bị chấp hành cụ thể |
| Heartbeat | Có | Chu kỳ và năng lượng |

## 16. Tài liệu tham khảo

1. [The Things Network – LoRaWAN Architecture](https://www.thethingsnetwork.org/docs/lorawan/architecture/)
2. [The Things Network – End Device Activation](https://www.thethingsnetwork.org/docs/lorawan/end-device-activation/)
3. [The Things Network – Message Types](https://www.thethingsnetwork.org/docs/lorawan/message-types/)
4. [The Things Network – Security](https://www.thethingsnetwork.org/docs/lorawan/security/)
5. [The Things Network – Limitations](https://www.thethingsnetwork.org/docs/lorawan/limitations/)
6. [LoRa Alliance – About LoRaWAN](https://lora-alliance.org/about-lorawan/)

