# GIỚI THIỆU VÀ CHUẨN BỊ ĐỀ TÀI

## Hệ thống cảnh báo cháy từ xa sử dụng LoRaWAN

> **Trạng thái tài liệu:** Đề xuất ban đầu – chưa triển khai và chưa có kết quả kiểm thử thực tế.

## 1. Bối cảnh đề tài

Trong các khu vực như phòng học, phòng thí nghiệm, kho nhỏ hoặc khu vực kỹ thuật, việc phát hiện sớm dấu hiệu cháy và truyền cảnh báo kịp thời có vai trò quan trọng. Một hệ thống cảnh báo tại chỗ bằng còi hoặc đèn có thể giúp người ở gần nhận biết sự cố, nhưng khả năng thông báo ra bên ngoài khu vực giám sát còn hạn chế.

Đề tài đề xuất xây dựng một mô hình cảnh báo cháy từ xa ở quy mô môn học. Thiết bị đầu cuối tiếp nhận dữ liệu từ cảm biến, xác định trạng thái cần cảnh báo và truyền một bản tin ngắn qua mạng LoRaWAN. Bản tin được gateway chuyển tiếp đến nền tảng mạng để người dùng hoặc ứng dụng giám sát có thể tiếp nhận thông tin.

LoRaWAN được lựa chọn vì phù hợp với các thiết bị IoT chỉ cần gửi lượng dữ liệu nhỏ, không liên tục nhưng cần vùng phủ rộng và mức tiêu thụ năng lượng thấp. Đây không phải là đường truyền dành cho hình ảnh, âm thanh hay dữ liệu thời gian thực có băng thông lớn.

Đề tài có tính chất **mô hình học tập và minh chứng ý tưởng**, không được xem là hệ thống báo cháy thương mại hoặc thiết bị an toàn đã qua chứng nhận.

## 2. Ý tưởng tổng quát

Hệ thống dự kiến gồm bốn khối chính:

1. **Khối cảm biến:** thu nhận một hoặc nhiều đại lượng liên quan đến nguy cơ cháy, chẳng hạn khói, nhiệt độ hoặc ngọn lửa. Loại cảm biến cụ thể sẽ được xác định trong giai đoạn thiết kế.
2. **Thiết bị đầu cuối:** sử dụng module RAK3172 trên breakout board để đọc dữ liệu, xử lý trạng thái và tạo bản tin cảnh báo.
3. **Hạ tầng LoRaWAN:** tiếp nhận tín hiệu vô tuyến từ thiết bị đầu cuối tại gateway và chuyển dữ liệu đến máy chủ mạng.
4. **Khối giám sát:** hiển thị trạng thái hoặc chuyển tiếp cảnh báo đến người dùng. Hình thức hiển thị cụ thể chưa được chốt ở giai đoạn giới thiệu.

Luồng hoạt động ở mức khái niệm:

```text
Cảm biến → RAK3172 → LoRaWAN Gateway → Máy chủ mạng → Giao diện/người dùng
```

Khi các điều kiện cảnh báo được thỏa mãn, thiết bị tạo một bản tin chứa tối thiểu trạng thái cảnh báo và thông tin nhận dạng nút. Ngoài tình huống khẩn cấp, thiết bị có thể gửi bản tin trạng thái định kỳ để cho biết nó vẫn đang hoạt động. Chu kỳ gửi, cấu trúc dữ liệu và cơ chế xác nhận sẽ được quyết định sau khi khảo sát yêu cầu và thử nghiệm đường truyền.

## 3. Mục tiêu đề tài

### 3.1. Mục tiêu tổng quát

Xây dựng mô hình thiết bị có khả năng nhận biết dấu hiệu cháy từ cảm biến và truyền cảnh báo từ xa qua LoRaWAN, qua đó tìm hiểu quy trình phát triển một nút IoT công suất thấp từ phần cứng nhúng đến kết nối mạng.

### 3.2. Mục tiêu cụ thể

- Khảo sát nguyên lý của LPWAN, LoRa và LoRaWAN.
- Khảo sát module RAK3172 và khả năng sử dụng trực tiếp làm bộ xử lý trung tâm của nút cảm biến.
- Lựa chọn cảm biến và xây dựng tiêu chí nhận biết trạng thái bình thường/cảnh báo ở mức mô hình.
- Thiết lập quá trình truyền bản tin từ thiết bị đầu cuối qua gateway đến máy chủ mạng LoRaWAN.
- Quan sát và đánh giá khả năng nhận cảnh báo trong một số kịch bản thử nghiệm có kiểm soát.
- Ghi nhận các giới hạn của mô hình và đề xuất hướng phát triển tiếp theo.

## 4. Phạm vi dự kiến

### 4.1. Trong phạm vi

- Một nút cảm biến sử dụng RAK3172 và một hoặc nhiều cảm biến phù hợp.
- Truyền các bản tin ngắn biểu diễn trạng thái bình thường, cảnh báo và có thể có dữ liệu đo.
- Kết nối qua một LoRaWAN gateway và một máy chủ mạng phù hợp.
- Một hình thức quan sát kết quả ở mức cơ bản như console, dashboard hoặc thông báo.
- Thử nghiệm trong phạm vi phòng học, phòng thí nghiệm hoặc khu vực được cho phép.

### 4.2. Ngoài phạm vi

- Chứng nhận thiết bị phòng cháy chữa cháy hoặc đánh giá theo tiêu chuẩn an toàn chuyên ngành.
- Thay thế đầu báo cháy, trung tâm báo cháy hoặc quy trình ứng phó khẩn cấp đang được sử dụng.
- Bảo đảm tuyệt đối vùng phủ sóng, thời gian chuyển phát hay tính sẵn sàng trong mọi điều kiện.
- Triển khai hàng loạt, vận hành thương mại hoặc kết nối trực tiếp đến cơ quan ứng cứu.
- Truyền video, âm thanh hay dữ liệu băng thông lớn qua LoRaWAN.

## 5. Đối tượng và kịch bản sử dụng

Đối tượng hướng đến của mô hình là các khu vực cần giám sát trạng thái từ xa nhưng không thuận tiện kéo thêm đường truyền dữ liệu. Một kịch bản minh họa:

1. Nút cảm biến hoạt động trong khu vực giám sát.
2. Thiết bị theo dõi dữ liệu cảm biến và duy trì trạng thái bình thường.
3. Khi phát hiện điều kiện bất thường, thiết bị phát bản tin cảnh báo qua LoRaWAN.
4. Gateway nhận bản tin và chuyển tiếp lên máy chủ mạng.
5. Người dùng quan sát được trạng thái cảnh báo trên giao diện đã chọn.
6. Sau sự kiện, dữ liệu thu được được dùng để đánh giá độ ổn định và các trường hợp báo sai hoặc bỏ sót.

## 6. Giá trị học tập của đề tài

Đề tài kết hợp ba mảng kiến thức chính:

- **Hệ thống nhúng:** đọc cảm biến, quản lý trạng thái và tổ chức chương trình trên vi điều khiển.
- **Truyền thông không dây công suất thấp:** phân biệt LoRa với LoRaWAN và hiểu vai trò của end device, gateway, network server và application.
- **Hệ thống IoT đầu cuối:** đưa dữ liệu từ thiết bị vật lý đến nơi người dùng có thể quan sát và xử lý.

RAK3172 dựa trên STM32WLE5CC, tích hợp vi điều khiển Arm Cortex-M4 và bộ thu phát vô tuyến Sub-GHz trong cùng một SoC. Vì vậy, module có thể đảm nhiệm cả xử lý ứng dụng và truyền thông LoRa/LoRaWAN mà không bắt buộc phải có thêm một vi điều khiển chủ bên ngoài. Tài liệu Zephyr hiện cũng có board target dành cho RAK3172 và mô tả breakout board với các giao tiếp phục vụ phát triển, tạo điều kiện để khảo sát Zephyr ở giai đoạn triển khai sau này.

## 7. Định hướng phần mềm

Đề tài dự kiến khảo sát **Zephyr RTOS** làm nền tảng phần mềm cho RAK3172. Zephyr là hệ điều hành mã nguồn mở dành cho hệ thống nhúng và các thiết bị bị giới hạn tài nguyên; hệ thống có kiến trúc cấu hình theo module và cung cấp các dịch vụ như lập lịch, driver thiết bị, quản lý nguồn, logging và các subsystem truyền thông.

Ở giai đoạn hiện tại, việc chọn Zephyr mới là **định hướng**, chưa phải kết luận sau triển khai. Khả năng đáp ứng bộ nhớ, hỗ trợ LoRaWAN, vùng tần số sử dụng, cảm biến và công cụ nạp/debug cần được kiểm chứng bằng bản build và thử nghiệm trên phần cứng thật.

## 8. Kết quả dự kiến

Khi hoàn thành, đề tài hướng đến các sản phẩm sau:

- Một mô hình phần cứng nút cảnh báo sử dụng RAK3172.
- Chương trình nhúng đọc cảm biến và gửi bản tin LoRaWAN.
- Cấu hình mạng để bản tin đi qua gateway đến máy chủ.
- Giao diện hoặc phương thức quan sát trạng thái ở mức cơ bản.
- Bộ kịch bản thử nghiệm và bảng ghi nhận kết quả.
- Báo cáo mô tả kiến trúc, quá trình thực hiện, hạn chế và hướng phát triển.

Các kết quả trên là mục tiêu dự kiến, không phải kết quả đã đạt được tại thời điểm lập tài liệu.

## 9. Các vấn đề cần xác định trước khi triển khai

- Chọn loại cảm biến và ngưỡng/kết hợp điều kiện dùng để tạo cảnh báo.
- Xác định gateway, máy chủ mạng và vùng tần số LoRaWAN được phép sử dụng.
- Xác định cách kích hoạt thiết bị và quản lý thông tin định danh mạng.
- Chọn hình thức hiển thị hoặc gửi thông báo cho người dùng.
- Xây dựng tiêu chí đánh giá: tỷ lệ nhận bản tin, độ trễ quan sát được, vùng thử nghiệm, báo sai và mức tiêu thụ năng lượng.
- Thiết kế kịch bản thử nghiệm an toàn, không tạo nguồn cháy nguy hiểm.

## 10. Cấu trúc nghiên cứu tài liệu tiếp theo

### 10.1. Tổng quan LPWAN

- Nhu cầu kết nối tầm xa, tốc độ thấp và công suất thấp trong IoT.
- Vị trí của LPWAN so với Wi-Fi, Bluetooth và mạng di động truyền thống.

### 10.2. LoRa và LoRaWAN

- Phân biệt lớp vật lý LoRa và giao thức mạng LoRaWAN.
- Thành phần mạng: end device, gateway, network server và application server.
- Các đặc điểm liên quan đến đề tài: bản tin nhỏ, vùng phủ, năng lượng, duty cycle, bảo mật và giới hạn độ trễ.

### 10.3. Phần cứng RAK3172

- Tổng quan STM32WLE5CC và radio Sub-GHz tích hợp.
- Tài nguyên bộ nhớ, giao tiếp ngoại vi, nguồn và kết nối antenna.
- Breakout board, cổng nạp/debug và các chân dành cho cảm biến.

### 10.4. Zephyr RTOS

- Khái niệm RTOS và lý do sử dụng trong hệ thống nhúng.
- Kiến trúc cấu hình, Devicetree, driver và quản lý luồng công việc.
- Mức độ hỗ trợ RAK3172 và LoRaWAN cần được kiểm chứng trong phiên bản sử dụng.

## 11. Tài liệu tham khảo ban đầu

1. [RAKwireless – RAK3172 WisDuo LoRaWAN Module](https://docs.rakwireless.com/product-categories/wisduo/rak3172-module/overview/)
2. [Zephyr Project – RAK3172 board documentation](https://docs.zephyrproject.org/latest/boards/rakwireless/rak3172/doc/index.html)
3. [Zephyr Project – Introduction](https://docs.zephyrproject.org/latest/introduction/index.html)
4. [LoRa Alliance – About LoRaWAN](https://lora-alliance.org/about-lorawan/)

---

**Ghi chú:** Tài liệu này dùng để giới thiệu ý tưởng và xác định phạm vi trước khi thiết kế kỹ thuật. Các lựa chọn cụ thể sẽ được cập nhật sau khi nhóm thống nhất yêu cầu và kiểm chứng trên phần cứng.
