# TỔNG QUAN VỀ LoRa VÀ LoRaWAN

> **Phạm vi tài liệu:** Giới thiệu công nghệ, bối cảnh hình thành, đặc điểm và ứng dụng. Tài liệu chưa đi vào cấu hình, thông số vô tuyến, cấu trúc gói tin hay cách lập trình.

## 1. Bối cảnh ra đời

Sự phát triển của Internet of Things (IoT) tạo ra nhu cầu kết nối rất nhiều thiết bị nhỏ như cảm biến môi trường, đồng hồ đo điện nước, thiết bị theo dõi tài sản và bộ cảnh báo. Phần lớn các thiết bị này không cần truyền hình ảnh hoặc dữ liệu tốc độ cao. Thay vào đó, chúng thường chỉ gửi những bản tin ngắn, chẳng hạn nhiệt độ hiện tại, trạng thái đóng/mở, vị trí hoặc tín hiệu cảnh báo.

Các công nghệ kết nối phổ biến đều có thế mạnh riêng nhưng không phải lúc nào cũng phù hợp với nhóm ứng dụng trên:

- Wi-Fi cung cấp tốc độ cao nhưng thường cần hạ tầng mạng gần thiết bị và tiêu thụ nhiều năng lượng hơn.
- Bluetooth phù hợp với kết nối ở khoảng cách ngắn giữa các thiết bị cá nhân.
- Mạng di động có vùng phủ rộng nhưng thường đi kèm chi phí thuê bao, hạ tầng của nhà mạng và mức độ phức tạp cao hơn.
- Kết nối có dây ổn định nhưng khó triển khai tại nơi xa, phân tán hoặc không thuận tiện đi dây.

Từ nhu cầu truyền **ít dữ liệu**, ở **khoảng cách xa** và với **mức tiêu thụ năng lượng thấp**, nhóm công nghệ LPWAN (Low-Power Wide-Area Network) được hình thành và phát triển. LoRa và LoRaWAN là một trong những hệ sinh thái nổi bật thuộc nhóm này.

LoRaWAN được LoRa Alliance phát triển và duy trì như một tiêu chuẩn mạng dành cho IoT. Phiên bản đặc tả LoRaWAN đầu tiên được công bố vào năm 2015. Từ đó, công nghệ được sử dụng trong nhiều lĩnh vực như nông nghiệp thông minh, tòa nhà thông minh, đô thị, công nghiệp, logistics và hạ tầng tiện ích.

## 2. LoRa là gì?

LoRa là công nghệ truyền tín hiệu vô tuyến được thiết kế để đưa những lượng dữ liệu nhỏ đi xa trong khi vẫn hướng đến mức tiêu thụ năng lượng thấp. Có thể xem LoRa là **phương tiện giúp hai thiết bị truyền và nhận tín hiệu qua không khí**.

LoRa tập trung vào phần kết nối vô tuyến: làm thế nào một bản tin có thể được phát đi và nhận lại trong điều kiện khoảng cách tương đối xa hoặc tín hiệu không thuận lợi. Nhờ đặc điểm này, LoRa phù hợp với các cảm biến và thiết bị chấp hành không cần giao tiếp liên tục.

Tuy nhiên, chỉ có LoRa chưa tạo thành một hệ thống IoT hoàn chỉnh. LoRa không tự quy định cách quản lý nhiều thiết bị, cách chuyển dữ liệu đến máy chủ, cách xác thực thiết bị hay cách tổ chức một mạng dùng chung. Một hệ thống chỉ sử dụng LoRa có thể được xây dựng theo kiểu liên lạc trực tiếp giữa các thiết bị, nhưng cách tổ chức và quản lý mạng khi đó phụ thuộc vào người thiết kế.

## 3. LoRaWAN là gì?

LoRaWAN là tiêu chuẩn mạng được xây dựng để tổ chức việc sử dụng kết nối LoRa trong một hệ thống IoT diện rộng. Nếu LoRa là phương tiện truyền tín hiệu, LoRaWAN là **bộ quy tắc xác định các thiết bị tham gia mạng và dữ liệu được chuyển từ thiết bị đến ứng dụng như thế nào**.

Một mạng LoRaWAN thường có các nhóm thành phần sau:

- **Thiết bị đầu cuối:** cảm biến hoặc thiết bị được đặt tại khu vực cần giám sát.
- **Gateway:** tiếp nhận bản tin vô tuyến từ các thiết bị trong vùng phủ và chuyển tiếp lên mạng Internet.
- **Máy chủ mạng:** quản lý hoạt động của mạng và xử lý các bản tin được gateway chuyển đến.
- **Ứng dụng:** nơi dữ liệu được hiển thị, lưu trữ hoặc sử dụng để tạo cảnh báo và điều khiển quy trình.

Ở góc nhìn đơn giản, dữ liệu đi theo hướng:

```text
Thiết bị cảm biến → Gateway → Máy chủ mạng → Ứng dụng/người dùng
```

Gateway chủ yếu đóng vai trò cầu nối. Dữ liệu nhận được có thể được chuyển đến một hạ tầng mạng tập trung để quản lý thiết bị và đưa thông tin đến đúng ứng dụng. Cách tổ chức này giúp một gateway có thể phục vụ nhiều thiết bị trong khu vực thay vì mỗi cảm biến phải có một kết nối Internet riêng.

## 4. Phân biệt LoRa và LoRaWAN

Hai tên gọi thường xuất hiện cùng nhau nhưng không đồng nghĩa.

| Nội dung | LoRa | LoRaWAN |
|---|---|---|
| Vai trò | Công nghệ truyền tín hiệu vô tuyến | Tiêu chuẩn tổ chức và quản lý mạng IoT |
| Câu hỏi chính | Dữ liệu được truyền qua không khí bằng cách nào? | Thiết bị tham gia mạng và dữ liệu đi đến ứng dụng như thế nào? |
| Phạm vi | Liên kết vô tuyến giữa bên phát và bên nhận | Toàn bộ đường đi từ thiết bị, gateway đến máy chủ và ứng dụng |
| Có thể dùng riêng không? | Có thể dùng cho liên lạc trực tiếp theo thiết kế riêng | Sử dụng LoRa làm nền tảng truyền dẫn phổ biến |
| Hình dung đơn giản | Con đường để tín hiệu di chuyển | Luật giao thông và hệ thống quản lý trên con đường đó |

Vì vậy, một thiết bị “có LoRa” chưa chắc đang sử dụng LoRaWAN. Ngược lại, khi nói một thiết bị tham gia mạng LoRaWAN, thiết bị đó đang tuân theo một hệ thống quy tắc chung để giao tiếp với gateway và hạ tầng mạng.

## 5. Các đặc điểm nổi bật

### 5.1. Phạm vi liên lạc rộng

LoRaWAN được thiết kế cho các ứng dụng cần đưa dữ liệu đi xa hơn nhiều công nghệ kết nối tầm ngắn. Phạm vi thực tế phụ thuộc mạnh vào môi trường, vật cản, vị trí đặt antenna, chất lượng thiết bị và cách triển khai gateway. Vì vậy, các con số khoảng cách do nhà sản xuất hoặc tài liệu giới thiệu công bố nên được xem là điều kiện tham khảo, không phải cam kết cho mọi tình huống.

### 5.2. Tiêu thụ năng lượng thấp

Thiết bị đầu cuối có thể dành phần lớn thời gian ở trạng thái tiết kiệm năng lượng và chỉ hoạt động khi cần đo hoặc gửi dữ liệu. Đặc điểm này phù hợp với cảm biến dùng pin và các vị trí khó thay nguồn thường xuyên. Tuổi thọ pin thực tế vẫn phụ thuộc vào phần cứng, cảm biến, tần suất gửi và cách xây dựng phần mềm.

### 5.3. Phù hợp với bản tin nhỏ, không liên tục

LoRaWAN phát huy thế mạnh khi thiết bị gửi một lượng nhỏ thông tin theo chu kỳ hoặc theo sự kiện. Ví dụ điển hình là chỉ số đo, trạng thái thiết bị hoặc tín hiệu cảnh báo. Đây không phải công nghệ hướng đến truyền video, âm thanh liên tục hoặc tệp dữ liệu lớn.

### 5.4. Hỗ trợ số lượng lớn thiết bị

Kiến trúc mạng cho phép nhiều thiết bị đầu cuối cùng sử dụng hạ tầng gateway. Điều này thuận lợi cho các hệ thống cảm biến phân tán trên một khu vực rộng, chẳng hạn khuôn viên, nhà máy, trang trại hoặc đô thị.

### 5.5. Có thể xây dựng nhiều mô hình mạng

LoRaWAN có thể xuất hiện dưới dạng mạng công cộng, mạng riêng, mạng cộng đồng hoặc kết hợp nhiều hình thức. Khả năng này giúp đơn vị triển khai lựa chọn giữa sử dụng hạ tầng sẵn có và tự quản lý gateway của mình.

### 5.6. Hướng đến khả năng tương tác và bảo mật

LoRaWAN là một tiêu chuẩn chung do LoRa Alliance duy trì, nhờ đó thiết bị, gateway và nền tảng từ nhiều nhà cung cấp có cơ sở để hoạt động trong cùng hệ sinh thái. Tiêu chuẩn cũng định nghĩa các cơ chế xác thực và bảo vệ dữ liệu. Tuy nhiên, mức độ an toàn của hệ thống thực tế còn phụ thuộc vào cách quản lý khóa, cấu hình thiết bị, phần mềm ứng dụng và quy trình vận hành.

### 5.7. Hoạt động trong các băng tần dùng chung

LoRaWAN thường sử dụng các băng tần không yêu cầu giấy phép khai thác riêng như mạng di động. Điều này giúp giảm rào cản triển khai nhưng không có nghĩa là được phát tùy ý. Thiết bị vẫn phải tuân thủ quy định tần số, công suất và thời lượng phát của từng quốc gia hoặc khu vực.

## 6. Các lĩnh vực ứng dụng

Nhờ ưu tiên vùng phủ, năng lượng và bản tin nhỏ, LoRaWAN thường được sử dụng trong:

- **Nông nghiệp thông minh:** theo dõi độ ẩm đất, nhiệt độ, chất lượng môi trường và trạng thái thiết bị ngoài đồng.
- **Tòa nhà thông minh:** giám sát môi trường, năng lượng, bãi đỗ xe, tình trạng thiết bị và các khu vực khó kéo dây.
- **Đô thị thông minh:** cảm biến ngập, chiếu sáng, thùng rác, chất lượng không khí hoặc hạ tầng công cộng.
- **Công nghiệp:** theo dõi máy móc, điều kiện kho, trạng thái vận hành và các điểm đo phân tán.
- **Logistics:** giám sát tài sản, vị trí hoặc điều kiện bảo quản trong quá trình vận chuyển.
- **Điện, nước và tiện ích:** thu thập số liệu từ các đồng hồ và thiết bị ở nhiều vị trí.

Không phải mọi ứng dụng trong các nhóm trên đều mặc nhiên phù hợp. Việc lựa chọn vẫn cần xem xét lượng dữ liệu, tần suất truyền, yêu cầu độ trễ, độ tin cậy, vùng phủ và quy định địa phương.

## 7. Những giới hạn cần hiểu đúng

LoRaWAN đánh đổi tốc độ truyền để đạt được vùng phủ rộng và tiêu thụ năng lượng thấp. Do đó, công nghệ có một số giới hạn tự nhiên:

- Không phù hợp với dữ liệu lớn hoặc truyền liên tục.
- Không được thiết kế cho phản hồi tức thời với độ trễ cực thấp.
- Khả năng xuyên vật cản và khoảng cách không cố định trong mọi môi trường.
- Việc dùng băng tần chung có thể chịu ảnh hưởng từ nhiễu và các thiết bị khác.
- Mạng cần có gateway trong vùng có thể tiếp nhận tín hiệu.
- Một bản tin vô tuyến vẫn có khả năng bị mất; ứng dụng quan trọng cần có chiến lược phát hiện lỗi, lặp lại và cảnh báo mất kết nối phù hợp.

Vì các giới hạn này, LoRaWAN nên được xem là một kênh kết nối dành cho giám sát và điều khiển IoT có lưu lượng thấp, không phải sự thay thế cho mọi công nghệ không dây.

## 8. Mức độ phù hợp với đề tài cảnh báo cháy

Trong đề tài môn học, thiết bị chỉ cần truyền những thông tin ngắn như trạng thái bình thường, dấu hiệu bất thường, giá trị cảm biến hoặc tín hiệu cảnh báo. Thiết bị cũng có thể được đặt cách xa gateway và không cần duy trì một kết nối tốc độ cao liên tục. Những yêu cầu đó tương đối phù hợp với định hướng sử dụng LoRaWAN.

Tuy nhiên, mô hình cần được giới hạn đúng vai trò: LoRaWAN là phương tiện **chuyển thông tin cảnh báo từ nút cảm biến đến hệ thống giám sát**, không tự tạo nên một hệ thống phòng cháy chữa cháy hoàn chỉnh. Độ trễ, khả năng mất bản tin, vùng phủ và tình trạng gateway phải được kiểm thử. Mô hình môn học không thay thế thiết bị báo cháy đã được chứng nhận hoặc cơ chế cảnh báo tại chỗ.

## 9. Kết luận

LoRa và LoRaWAN giải quyết một nhóm nhu cầu kết nối rất cụ thể của IoT: thiết bị phân tán, gửi ít dữ liệu, cần hoạt động tiết kiệm năng lượng và muốn giao tiếp trên phạm vi rộng. LoRa đảm nhiệm phần truyền tín hiệu vô tuyến, trong khi LoRaWAN tổ chức các thiết bị và hạ tầng thành một mạng có thể đưa dữ liệu đến ứng dụng.

Điểm mạnh của công nghệ không nằm ở tốc độ, mà ở sự cân bằng giữa vùng phủ, năng lượng, quy mô thiết bị và khả năng triển khai. Hiểu đúng sự đánh đổi này là cơ sở để đánh giá LoRaWAN có phù hợp với từng bài toán hay không.

## 10. Tài liệu tham khảo

1. [LoRa Alliance – About LoRaWAN](https://lora-alliance.org/about-lorawan/)
2. [The Things Network – What are LoRa and LoRaWAN?](https://www.thethingsnetwork.org/docs/lorawan/what-is-lorawan/)
3. [RAKwireless – RAK3172 WisDuo LoRaWAN Module](https://docs.rakwireless.com/product-categories/wisduo/rak3172-module/overview/)

---

**Ghi chú:** Các nội dung về kiến trúc chi tiết, thông số vô tuyến, tần số, giới hạn phát, bảo mật, kích hoạt thiết bị và cấu hình mạng sẽ được trình bày trong tài liệu kỹ thuật ở giai đoạn sau.
