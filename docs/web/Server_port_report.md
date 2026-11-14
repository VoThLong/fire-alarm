# BÁO CÁO CẤU HÌNH SERVER SỬ DỤNG WISERVICES QUA LINUX FEDORA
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
| 2 | Trần Thái Khang | 24520770 | Thiết kế phần cứng và mạch điện tử |
| 3 | Nguyễn Văn Phát | 24521313 | Lập trình web |

---

## MỤC LỤC

- [THÔNG TIN CHUNG](#thông-tin-chung)
  - [Danh sách thành viên nhóm](#danh-sách-thành-viên-nhóm)
- [MỤC LỤC](#mục-lục)
- [1. CẤU HÌNH SERVER VÀ BẢO MẬT](#1-cấu-hình-server-và-bảo-mật)
  - [1.1. Thiết lập đăng nhập SSH Key](#11-thiết-lập-đăng-nhập-ssh-key)
  - [1.2. Vô hiệu hóa xác thực mật khẩu](#12-vô-hiệu-hóa-xác-thực-mật-khẩu)
  - [1.3. Cấu hình tường lửa (Firewall)](#13-cấu-hình-tường-lửa-firewall)
  - [1.4. Kiểm thử kết nối (Verification)](#14-kiểm-thử-kết-nối-verification)
- [2. TEST WEB TĨNH HELLO WORD](#2-test-web-tĩnh-hello-world)
- [3. KẾT QUẢ HIỆN TẠI](#3-kết-quả-hiện-tại)
---
## 1. CẤU HÌNH SERVER VÀ BẢO MẬT
### 1.1. Thiết lập đăng nhập SSH Key

Để tăng cường bảo mật cho máy chủ AlmaLinux (221.121.5.80), hệ thống được cấu hình sử dụng SSH Key thay cho mật khẩu truyền thống. Các lệnh đã thực hiện trên máy trạm Fedora:

Tạo cặp khóa SSH (nếu chưa có):
```bash
ssh-keygen -t ed25519
```

Chép khóa công khai lên Server:
```bash
ssh-copy-id root@221.121.5.80
```

Đăng nhập vào Server không cần mật khẩu:
```bash
ssh root@221.121.5.80
```

### 1.2. Vô hiệu hóa xác thực mật khẩu

Sau khi thiết lập SSH Key thành công, tính năng đăng nhập bằng mật khẩu trên Server đã được tắt hoàn toàn để ngăn chặn các cuộc tấn công dò mật khẩu (brute-force).

Tạo file cấu hình để ghi đè cài đặt mặc định:
```bash
cat <<EOF> /etc/ssh/sshd_config.d/00-disable-password.conf
PasswordAuthentication no
KbdInteractiveAuthentication no
PermitRootLogin prohibit-password
EOF
```

Khởi động lại dịch vụ SSH để áp dụng cấu hình:
```bash
systemctl restart sshd
```

### 1.3. Cấu hình tường lửa (Firewall)

Hệ thống sử dụng `firewalld` trên AlmaLinux để mở các cổng cần thiết cho Web Server hoạt động.

Kích hoạt tường lửa và thiết lập mở cổng HTTP (80) và HTTPS (443):
```bash
systemctl enable --now firewalld
firewall-cmd --permanent --add-service=http
firewall-cmd --permanent --add-service=https
firewall-cmd --reload
```

*Lưu ý: Trên bảng điều khiển của nhà cung cấp dịch vụ máy ảo (wiservices), một quy tắc tường lửa ngoại vi (Cloud Firewall) cũng đã được thiết lập thông qua Macro Web để cho phép lưu lượng truy cập HTTP và HTTPS từ mọi địa chỉ IP (All).*

### 1.4. Kiểm thử kết nối (Verification)

Sau khi thiết lập tường lửa trên máy chủ và trên trang quản lý wiservices, tiến hành khởi tạo một Web Server thử nghiệm bằng Python trên Server AlmaLinux tại cổng 80:
```bash
python3 -m http.server 80
```

Từ máy trạm Fedora, gửi yêu cầu kiểm tra trạng thái phản hồi của máy chủ:
```bash
curl -I 221.121.5.80
```

Kết quả trả về mã trạng thái `HTTP/1.0 200 OK`, xác nhận cổng 80 đã mở hoàn toàn và kết nối mạng từ Internet vào Server đã thông suốt.

---

## 2. TEST WEB TĨNH HELLO WORLD

* Truy cập được ip server
```bash
python3 -m http.server 80
curl -I 221.121.5.80
```

* Tải xuống 1 số tài nguyên cho docker
```bash
dnf install -y dnf-plugins-core
dnf config-manager --add-repo [https://download.docker.com/linux/centos/docker-ce.repo](https://download.docker.com/linux/centos/docker-ce.repo)
dnf install -y docker-ce docker-ce-cli containerd.io
systemctl enable --now docker
```

* Sử dụng docker và HTML để hiện ra màn hình hello worldworld
```bash
mkdir -p /opt/hello-web
cd /opt/hello-web
echo "<h1>hello world</h1>" > index.html
docker run -d -p 80:80 --name static-web -v /opt/hello-web:/usr/share/nginx/html:ro nginx:alpine
```
## 3. KẾT QUẢ HIỆN TẠI
