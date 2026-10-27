# CƠ SỞ KỸ THUẬT CỦA LoRa

> **Phạm vi tài liệu:** Trình bày các khái niệm kỹ thuật cần thiết để hiểu và đánh giá một liên kết LoRa. Tài liệu không đi sâu vào thiết kế RF, xử lý tín hiệu số hay thanh ghi của một chip vô tuyến cụ thể.

## 1. LoRa nằm ở đâu trong hệ thống?

LoRa là công nghệ điều chế ở lớp vật lý. Nhiệm vụ của lớp này là biến dữ liệu số thành tín hiệu vô tuyến để truyền qua không khí và khôi phục lại dữ liệu ở phía thu.

LoRa không tự định nghĩa toàn bộ mạng IoT. Hai thiết bị có thể dùng LoRa để truyền trực tiếp theo giao thức riêng, thường được gọi là LoRa P2P. Khi cần một mạng gồm end device, gateway, network server và application server, LoRa thường được sử dụng làm lớp vật lý cho LoRaWAN.

```text
Dữ liệu ứng dụng
      ↓
Giao thức mạng hoặc giao thức tự thiết kế
      ↓
LoRa – lớp truyền dẫn vô tuyến
      ↓
Kênh truyền không dây
```

Do đó, cần phân biệt:

- **LoRa:** quyết định tín hiệu được truyền qua môi trường vô tuyến như thế nào.
- **LoRaWAN:** quyết định thiết bị tham gia mạng, gửi dữ liệu và được quản lý như thế nào.

## 2. Băng tần Sub-GHz

Nhiều hệ thống LoRa hoạt động trong các băng tần ISM dưới 1 GHz. So với các hệ thống ở tần số cao hơn, tín hiệu Sub-GHz thường có lợi thế về suy hao đường truyền và khả năng phủ xa trong cùng điều kiện triển khai. Tuy nhiên, hiệu quả thực tế còn phụ thuộc vào antenna, công suất phát, độ nhạy thu, vật cản, nhiễu và quy định khu vực.

Các băng tần ISM là băng tần dùng chung, không đồng nghĩa với việc thiết bị được phát tùy ý. Mỗi khu vực quy định frequency plan, công suất phát, thời gian chiếm kênh và các điều kiện sử dụng khác. Vì vậy không nên chọn tần số chỉ dựa vào khả năng phần cứng.

## 3. Chirp Spread Spectrum

LoRa được phát triển dựa trên kỹ thuật Chirp Spread Spectrum (CSS). Một chirp là tín hiệu có tần số thay đổi theo thời gian. LoRa mã hóa thông tin vào các chirp thay vì truyền từng bit theo một tần số cố định đơn giản.

Trực giác của CSS là phân bố năng lượng tín hiệu trên một khoảng tần số và sử dụng đặc tính của chirp để nhận biết dữ liệu. Nhờ đó, liên kết có khả năng hoạt động trong môi trường nhiễu và đa đường tốt hơn nhiều phương thức truyền hẹp băng thông thường. LoRa còn có thể giải điều chế tín hiệu trong một số trường hợp tín hiệu nằm thấp hơn nền nhiễu, tùy cấu hình và chất lượng bộ thu.

CSS không làm tín hiệu miễn nhiễm với nhiễu. Khi nhiễu quá mạnh, antenna không phù hợp, thiết bị bị che chắn hoặc cùng kênh có quá nhiều bản tin, gói dữ liệu vẫn có thể bị mất.

## 4. Các tham số chính

### 4.1. Spreading Factor

Spreading Factor, viết tắt là **SF**, biểu thị số bit dùng để xác định một symbol LoRa theo quan hệ:

$$
N_{\text{chirp}} = 2^{SF}
$$

Trong các cấu hình LoRa Sub-GHz thông dụng, SF thường nằm trong khoảng SF7 đến SF12.

- SF thấp: symbol ngắn hơn, tốc độ cao hơn, airtime thấp hơn nhưng yêu cầu liên kết tốt hơn.
- SF cao: symbol dài hơn, tốc độ thấp hơn, airtime lớn hơn nhưng bộ thu có thể nhận tín hiệu yếu hơn.

Tăng SF không phải lúc nào cũng là cách tốt nhất để “tăng khoảng cách”. SF cao làm radio phát lâu hơn, tăng năng lượng tiêu thụ và tăng khả năng va chạm với bản tin khác.

### 4.2. Bandwidth

Bandwidth, viết tắt là **BW**, là độ rộng dải tần được tín hiệu sử dụng. Các giá trị thường gặp trong LoRaWAN phụ thuộc region, trong đó 125 kHz là một cấu hình phổ biến.

- BW lớn giúp truyền nhanh hơn và giảm thời gian phát.
- BW nhỏ giúp tăng khả năng thu tín hiệu yếu nhưng làm thời gian truyền dài hơn.

BW luôn phải được xem xét cùng SF. Chỉ nói “SF10” mà không nêu BW thì chưa mô tả đầy đủ tốc độ symbol.

### 4.3. Coding Rate

Coding Rate, viết tắt là **CR**, bổ sung dữ liệu sửa lỗi vào bản tin. Trong cách biểu diễn phổ biến của LoRa, tỷ lệ mã hóa có dạng:

$$
CR_{\text{effective}} = \frac{4}{4+CR},\quad CR \in \{1,2,3,4\}
$$

tương ứng với các mức 4/5, 4/6, 4/7 và 4/8.

Mức bảo vệ cao hơn giúp tăng khả năng khôi phục dữ liệu khi một phần tín hiệu bị ảnh hưởng, nhưng phải truyền thêm bit nên làm airtime tăng. Coding Rate không thể sửa mọi lỗi và không thay thế một liên kết RF được thiết kế tốt.

### 4.4. Công suất phát

Công suất phát thường được biểu diễn bằng dBm. Tăng công suất có thể cải thiện tín hiệu tại phía thu nhưng kéo theo tiêu thụ năng lượng lớn hơn và phải tuân thủ giới hạn pháp lý.

Không nên mặc định dùng công suất lớn nhất. Nếu liên kết đã tốt, công suất dư thừa chỉ làm hao năng lượng và tăng nhiễu cho mạng.

## 5. Tốc độ symbol và thời gian symbol

Với LoRa, tốc độ symbol có thể biểu diễn gần đúng bằng:

$$
R_s = \frac{BW}{2^{SF}}
$$

Thời gian của một symbol là nghịch đảo của tốc độ symbol:

$$
T_s = \frac{2^{SF}}{BW}
$$

Ví dụ với cùng BW, tăng SF thêm một mức sẽ làm thời gian symbol xấp xỉ gấp đôi. Đây là nguồn gốc của sự đánh đổi:

```text
SF tăng
  ├─ khả năng nhận tín hiệu yếu tăng
  ├─ tốc độ dữ liệu giảm
  ├─ airtime tăng
  └─ năng lượng cho mỗi lần gửi thường tăng
```

Tốc độ bit hữu ích còn chịu ảnh hưởng của Coding Rate và phần overhead của packet. Vì vậy không thể suy ra thời gian gửi chỉ từ kích thước payload.

## 6. Airtime

**Airtime** hoặc Time-on-Air là khoảng thời gian một packet chiếm kênh vô tuyến. Airtime phụ thuộc vào:

- Spreading Factor.
- Bandwidth.
- Coding Rate.
- Độ dài payload.
- Preamble.
- Header và CRC.
- Một số tùy chọn tối ưu hóa ở data rate thấp.

Airtime là thông số rất quan trọng vì nó ảnh hưởng đồng thời đến:

- Năng lượng tiêu thụ.
- Khả năng va chạm với packet khác.
- Số lượng thiết bị có thể cùng dùng mạng.
- Quy định thời gian phát hoặc duty cycle.
- Độ trễ khi cần gửi lặp.

Một payload ngắn chưa chắc có airtime ngắn nếu được truyền ở SF cao. Ngược lại, giảm SF khi chất lượng liên kết cho phép thường giúp giảm đáng kể airtime.

## 7. Cấu trúc packet LoRa ở mức khái quát

Một packet LoRa thường gồm các phần chính:

```text
Preamble | Header | Payload | Payload CRC
```

- **Preamble:** giúp bộ thu phát hiện và đồng bộ với tín hiệu.
- **Header:** chứa thông tin cần thiết để xử lý packet khi chế độ explicit header được sử dụng.
- **Payload:** dữ liệu cần truyền.
- **CRC:** hỗ trợ phát hiện lỗi của payload khi được bật.

Cấu trúc packet LoRa không giống LoRaWAN frame. LoRa packet thuộc lớp vật lý; LoRaWAN frame được đóng trong payload của lớp LoRa và có thêm địa chỉ, bộ đếm, cổng ứng dụng, MIC và các trường quản lý mạng.

## 8. RSSI và SNR

### 8.1. RSSI

RSSI là chỉ báo cường độ tín hiệu nhận được, thường biểu diễn bằng dBm. Giá trị RSSI thường âm; giá trị càng gần 0 thì tín hiệu nhận càng mạnh.

RSSI bị ảnh hưởng bởi:

- Công suất phát.
- Khoảng cách và vật cản.
- Gain và hướng đặt antenna.
- Suy hao cáp, connector và mạch RF.
- Môi trường truyền và nhiễu.

RSSI mạnh không tự động đồng nghĩa packet tốt nếu nền nhiễu cũng mạnh.

### 8.2. SNR

SNR là tỷ số giữa công suất tín hiệu và công suất nhiễu:

$$
SNR_{dB} = P_{signal,dBm} - P_{noise,dBm}
$$

- SNR dương: tín hiệu cao hơn nền nhiễu.
- SNR âm: tín hiệu thấp hơn nền nhiễu.

LoRa có thể giải điều chế ở một số mức SNR âm nhờ spread spectrum và processing gain. Giới hạn chấp nhận được phụ thuộc SF và bộ thu. Do đó, khi đánh giá liên kết phải xem cả RSSI lẫn SNR, không chỉ một thông số.

## 9. Link budget

Link budget là bảng cân đối công suất từ phía phát đến phía thu. Dạng đơn giản:

$$
P_{RX} = P_{TX} + G_{TX} + G_{RX} - L_{path} - L_{other}
$$

Trong đó:

- $P_{TX}$: công suất phát.
- $G_{TX}$, $G_{RX}$: gain antenna phát và thu.
- $L_{path}$: suy hao đường truyền.
- $L_{other}$: suy hao cáp, connector, matching, vật cản và các tổn hao khác.

Liên kết có khả năng hoạt động khi công suất đến bộ thu còn cao hơn độ nhạy yêu cầu với một mức dự phòng phù hợp. Dự phòng này cần thiết vì môi trường không cố định: con người di chuyển, cửa đóng mở, độ ẩm thay đổi và nguồn nhiễu có thể xuất hiện.

## 10. Antenna và môi trường

Antenna là một phần của hệ thống RF, không phải phụ kiện tùy chọn. Một radio tốt vẫn có thể hoạt động kém nếu antenna sai dải tần, đặt sát kim loại, connector tổn hao lớn hoặc PCB không bảo đảm đường RF.

Khi thử nghiệm nên ghi lại:

- Loại antenna và dải tần.
- Vị trí, độ cao và hướng đặt.
- Môi trường trong nhà hay ngoài trời.
- Số lớp tường và vật cản.
- RSSI, SNR và tỷ lệ nhận packet.
- Cấu hình SF, BW, CR và công suất phát.

Chỉ ghi “truyền được 500 m” mà thiếu các điều kiện trên thì kết quả khó tái lập và khó so sánh.

## 11. LoRa P2P và LoRaWAN

| Nội dung | LoRa P2P | LoRaWAN |
|---|---|---|
| Tổ chức mạng | Người phát triển tự định nghĩa | Theo tiêu chuẩn LoRaWAN |
| Thành phần | Thường là hai hoặc nhiều radio | End device, gateway và các máy chủ |
| Quản lý thiết bị | Tự xây dựng | Do hạ tầng LoRaWAN đảm nhiệm |
| Bảo mật | Phải tự thiết kế | Có cơ chế khóa, xác thực và mã hóa theo chuẩn |
| Phù hợp | Liên kết riêng, thử nghiệm radio | Hệ thống IoT nhiều thiết bị và ứng dụng |

Đề tài cảnh báo cháy cần đưa dữ liệu từ node lên ứng dụng qua gateway, vì vậy LoRaWAN phù hợp với kiến trúc dự kiến hơn LoRa P2P.

## 12. Các đánh đổi cần nhớ

Không có một cấu hình “mạnh nhất” cho mọi hệ thống:

| Muốn cải thiện | Đánh đổi có thể xảy ra |
|---|---|
| Tăng khả năng nhận tín hiệu yếu | SF cao hơn, airtime dài hơn |
| Giảm airtime | SF thấp hơn hoặc BW lớn hơn, cần liên kết tốt hơn |
| Tăng bảo vệ lỗi | Coding overhead lớn hơn |
| Tăng công suất phát | Tốn năng lượng và chịu giới hạn pháp lý |
| Gửi nhiều dữ liệu hơn | Chiếm kênh lâu hơn và tăng khả năng va chạm |

Mục tiêu thực tế là chọn cấu hình thấp nhất về airtime và năng lượng nhưng vẫn bảo đảm link margin cần thiết trong môi trường triển khai.

## 13. Liên hệ với đề tài

Đối với nút cảnh báo cháy, dữ liệu thường rất ngắn nhưng tính kịp thời quan trọng. Vì vậy:

- Payload nên gọn và có mã trạng thái rõ ràng.
- Không nên mặc định dùng SF cao nhất.
- Cần đo RSSI, SNR và tỷ lệ nhận packet tại vị trí thật.
- Cần đánh giá airtime khi gửi cảnh báo lặp.
- Phải có cảnh báo tại chỗ; LoRa chỉ là một kênh chuyển thông tin từ xa.

Các quyết định cuối cùng phải dựa trên phép đo thực nghiệm thay vì chỉ dựa vào thông số quảng cáo về khoảng cách.

## 14. Tài liệu tham khảo

1. [The Things Network – Spreading Factors](https://www.thethingsnetwork.org/docs/lorawan/spreading-factors/)
2. [The Things Network – Modulation and Data Rate](https://www.thethingsnetwork.org/docs/lorawan/modulation-data-rate/)
3. [The Things Network – RSSI and SNR](https://www.thethingsnetwork.org/docs/lorawan/rssi-and-snr/)
4. [The Things Network – What are LoRa and LoRaWAN?](https://www.thethingsnetwork.org/docs/lorawan/what-is-lorawan/)

