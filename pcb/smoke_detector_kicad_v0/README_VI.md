# Smoke Detector — dự án KiCad nháp v0

## Mở dự án

1. Giải nén toàn bộ thư mục, **giữ nguyên cấu trúc thư mục**.
2. Mở `smoke_detector_kicad.kicad_pro` bằng KiCad 7 hoặc mới hơn, hoặc mở trực tiếp `smoke_detector_kicad.kicad_sch` trong Schematic Editor.
3. Nếu KiCad hỏi nâng cấp/ghi lại định dạng dự án, cho phép lưu theo phiên bản KiCad đang dùng.
4. Thư viện symbol và footprint riêng đã được định nghĩa bằng `sym-lib-table` / `fp-lib-table` ở thư mục gốc; không cần cài đường dẫn tuyệt đối.

## Những gì được tạo

- `smoke_detector_kicad.kicad_sch`: schematic KiCad có 35 linh kiện; nguyên bản có 34 linh kiện.
- `smoke_detector_kicad.kicad_pro`: khung dự án KiCad (thiết lập mặc định sẽ được KiCad khởi tạo/cập nhật khi mở).
- `libraries/SmokeDetector_Custom.kicad_sym`: 35 symbol bản địa KiCad, sao chép hình dạng và pin dựa trên schematic Altium, mỗi reference một symbol để bảo toàn vị trí bản gốc.
- `libraries/SmokeDetector_Custom.pretty/*.kicad_mod`: 3 footprint đặc thù được dựng từ pad/vị trí/kích thước gốc trong `.PcbLib` của Altium.
- `reference_altium`: các thư viện Altium nguồn dùng để đối chiếu, cùng file schematic gốc.
- Footprint phổ thông sử dụng **thư viện mặc định của KiCad** (R/C 0805, SOT-23, SOT-323, SOT-23-5, diode MELF, JST, pinheader, v.v.).

## Khối nguồn đã thay đổi theo trao đổi

- U1: **RT9013-33GB → SPX3819M5-L-3-3**, mạch cấp vào qua J_PWR_IN và diode D1 giống bản gốc.
- VIN/IN (chân 1) lấy từ `V_IN` (nguồn sau D1); OUT (chân 5) ra **`V_3V3`** (giữ tên net cũ để tất cả tải vẫn kết nối).
- GND (chân 2) nối GND; EN (chân 3) nối `V_IN` (bật thường trực khi có nguồn).
- BYP (chân 4) thêm **C9 = 10 nF** xuống GND.
- C1 giữ **1 µF** ở đầu vào; C2 đổi từ **1 µF thành 10 µF**, đầu ra.
- Tên `RAK_LDO_EN` từ hình minh họa **không dùng**, vì đã chọn phương án bật nguồn thường trực để tránh MCU tự tắt nguồn mình.

## Thư viện footprint đặc thù

- `Smoke_IR_Sensor_Original_7Pad`: 4 pad điện đánh số 1–4 và 3 lỗ NPTH đường kính 2 mm; dữ liệu lấy từ Altium. **Mã cảm biến thương mại chưa xác định**, không khẳng định khớp với sản phẩm cụ thể trên thị trường.
- `RAK3172_Original_32Pad`: 32 pad SMD trích từ `.PcbLib`, giữ số chân và vị trí tương đối.
- `Tactile_6x6_Original_5Pad`: 5 pad SMD trích từ `.PcbLib`.

## Phạm vi kiểm tra và cảnh báo quan trọng

- **Đã kiểm tra:** các file xuất có cấu trúc S-expression cân bằng; 35 instances/35 symbol; đầy đủ số pin symbol; 123 đoạn dây, 16 junction, 65 label; 3 footprint đúng số pad 32, 7, 5. Đã đối chiếu endpoints và nhãn với bản Altium cho các kết nối gốc.
- **Chưa kiểm tra được:** mở trực tiếp bằng ứng dụng KiCad, chạy KiCad ERC, sự tương thích tuyệt đối của các thư viện footprint phổ thông. Môi trường tạo file không có KiCad CLI.
- **Không xuất PCB:** chưa chuyển `PcbDoc` sang `kicad_pcb`. Các footprint đặc thù chỉ được trích kích thước và vị trí pad chính, còn silkscreen/courtyard/3D cơ khí cần đối chiếu lại trước khi sản xuất.
- Nguồn ngoài 5 V đi qua D1 LL4148; `V_IN` thực tế thấp hơn 5 V vì sụt áp diode. Kiểm tra dòng chịu tải D1, nhiệt của SPX3819, dòng tải buzzer và đặc tính tụ 10 µF trước khi chốt sản xuất.
- Chân RF của RAK3172 vẫn chưa đi tới anten theo schematic gốc; cần hoàn thiện nếu dùng LoRa.
- Thư viện sensor có cơ khí theo thiết kế cũ, **không được coi là xác nhận part number**.

Đây là **bản nháp để tiếp tục chỉnh sửa schematic**; chưa phải thiết kế đã được phê duyệt để sản xuất hoặc dùng cho báo cháy an toàn tính mạng.
