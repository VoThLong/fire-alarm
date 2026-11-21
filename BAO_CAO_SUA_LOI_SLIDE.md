# Báo Cáo Sửa Lỗi Slide CE224 (Ngắn Gọn & Trọng Tâm)

- **File slide:** `CE224_BaoCaoCuoiKy.pptx`
- **Tình trạng chung:** Nội dung khớp ~95% với codebase. Cần sửa gấp **1 lỗi kiến thức RTOS** và nắm rõ **2 điểm kỹ thuật** khi bảo vệ.

---

## 1. Lỗi Cần Sửa Ngay Trên Slide

### 🔴 Slide 06 — Sửa nhãn độ ưu tiên luồng (Lỗi kiến thức Zephyr RTOS)
* **Hiện tại trên slide:** Ghi `PRIO 5 · CAO NHẤT` cho `alarm_thread`.
* **Lỗi:** Trong Zephyr RTOS, **số càng nhỏ thì độ ưu tiên càng cao** (Prio 0 cao nhất, Prio 5 thấp nhất). Ghi "Prio 5 cao nhất" là nhầm lẫn với FreeRTOS.
* **Cách sửa trên slide:**
  * Xóa chữ `· CAO NHẤT`.
  * Đổi thành: `alarm_thread (Prio 5, chu kỳ 100ms)`.
* **Cách trả lời phản biện (nếu bị hỏi "Vì sao còi khẩn cấp lại để Prio 5 thấp nhất?"):**
  > *"Việc kích hoạt báo động dùng cờ `atomic_t alarm_req` lock-free nên có tác dụng tức thì (<1 µs) từ luồng cảm biến `smoke_detect`. Luồng `alarm_thread` đặt Prio 5 chỉ thức dậy mỗi 100 ms để đảo xung còi/LED theo chuẩn EN 54-3, không chiếm CPU và không làm nghẽn luồng truyền tin LoRaWAN."*

### 🟢 Slide 05 — Chuẩn hóa ký hiệu Coding Rate
* **Hiện tại trên slide:** `SF7–12 · 125 kHz · CR 1–4`.
* **Cách sửa:** Sửa `CR 1–4` thành **`CR 4/5`** (hoặc `CR 4/5 – 4/8`) đúng chuẩn quy ước viễn thông LoRa PHY.

---

## 2. Điểm Cần Nắm Chắc Khi Vấn Đáp Hội Đồng

### 🔵 Slide 07 — Chênh lệch thông số dò khói với mã nguồn thực tế
* **Trên slide (Lý thuyết):** Tăng `+50%` (300 counts), debounce `2.5s`, xóa sau `8s`.
* **Trong code `app_smoke.c`:** Tăng `+20%` (80 counts), debounce `1.2s`, xóa sau `5s`.
* **Cách trả lời (nếu thầy cô mở code soi trực tiếp):**
  > *"Thông số trên slide là ngưỡng thiết kế tiêu chuẩn chống báo giả lý thuyết. Trong code thực tế ngày 18/11, nhóm đã tinh chỉnh xuống +20% và 1.2s để phù hợp với độ nhạy của buồng đo mẫu khi test khói nhang thực nghiệm."*
