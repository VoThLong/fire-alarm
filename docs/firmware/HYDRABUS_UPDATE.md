# Cập nhật HydraBus — trạng thái chuẩn bị

## Phạm vi và an toàn

Chỉ cập nhật HydraBus 1.0; không cập nhật RAK3172, Zephyr hoặc hai workspace
TDoA/learning. Tháo tất cả dây target và jumper thử khi đã tắt nguồn trước
khi vào DFU. Không ghi Option Bytes, OTP hoặc dùng mass erase tùy tiện.
Đã đọc backup Internal Flash; chưa kiểm chứng phục hồi bản cũ trên thiết bị.

## Phiên bản

- Hiện tại: HydraFW `v0.11-23-g80e8bb7`, build Mar 31 2024 10:58:06.
- Mục tiêu: release `v0.12`, binary `v0.12-0-g823df85`.
- Host: Fedora 44, dfu-util `0.11` (package `0.11-13.fc44.x86_64`).
- Release: https://github.com/hydrabus/hydrafw/releases/tag/v0.12
- Hướng dẫn Linux: https://github.com/hydrabus/hydrafw/wiki/Getting-Started-with-HydraBus-flash-and-use-hydrafw-on-linux

## Đã thực hiện ngày 2026-09-16

Tạo thư mục tạm mới bằng `mktemp -d /tmp/hydrafw-v0.12.XXXXXX`;
kết quả phiên này là `/tmp/hydrafw-v0.12.ait9fX`. Đường dẫn tạm có thể mất
sau reboot hoặc cleanup của hệ thống. Không commit binary hoặc backup.

Lệnh tải đã chạy thành công:

```bash
curl -fL --connect-timeout 15 --max-time 90 --output /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip https://github.com/hydrabus/hydrafw/releases/download/v0.12/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip
sha256sum /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip
unzip -t /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip
unzip -l /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip
unzip -n /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip build/hydrafw.dfu -d /tmp/hydrafw-v0.12.ait9fX
sha256sum /tmp/hydrafw-v0.12.ait9fX/build/hydrafw.dfu
```

- ZIP: 214648 bytes, SHA-256
  `fe76bdb5fc3b6e453c65580b01d772889e3e6bd14b47c0aa8ed41346f19ede16`,
  khớp digest release API GitHub. ZIP test không lỗi.
- DFU: 190253 bytes, SHA-256
  `79486f382fa19588ebca8b550614223ab5ba885dea7f64c27d28f2c48bacd8c3`.
  Đây là checksum tự tính để nhận diện file, không phải digest publisher
  riêng cho DFU. Header DfuSe: một target alt 0, một element tại 0x08000000.
- Không giải nén/chạy exe, dll hoặc bat của Windows.
- Không có bước ghi firmware nào đã chạy trong quá trình chuẩn bị này.

## Điểm dừng phần cứng — đã xác nhận DFU

Người dùng cần đóng terminal serial, rút toàn bộ USB HydraBus, tháo dây
RAK và các jumper thử. Giữ UBTN HydraBus khi cấp nguồn qua USB1 rồi thả.
USB2 không dùng để vào DFU theo wiki. Không tự đặt jumper BOOT của HydraBus
ở bước đầu. Sau đó phải liệt kê đúng VID:PID 0483:df11, serial và Internal
Flash alt 0 trước khi lập lệnh backup/ghi. Không nạp khi có nhiều DFU target
mà chưa chọn rõ serial.

ModemManager được người dùng xác nhận active; chưa dừng hoặc disable.
Không khẳng định service này gây lỗi UART trước. Cần cân nhắc tác động tới
modem 4G/5G trước khi dừng và khôi phục trạng thái service sau nếu có đổi.

## Backup trước cập nhật — đã thực hiện lúc khoảng 23:03 ICT

Sau khi người dùng báo đã thao tác phần cứng, `dfu-util -l; lsusb` trong
sandbox thất bại libusb -99. Kiểm tra lại ngoài sandbox thành công:
HydraBus VID:PID `0483:df11`, serial `3967377D3034`, USB path `1-1`,
Internal Flash alt 0, bản đồ flash 1 MiB. Webcam `3277:0036` báo access
error khi liệt kê chung, không phải target cập nhật.

Help/man dfu-util cài trên máy xác nhận upload là đọc target, length tính
bằng byte. Lệnh đã chạy ngoài sandbox, không dùng erase/unprotect:

```bash
dfu-util -d 0483:df11 -S 3967377D3034 -i 0 -a 0 -s 0x08000000:1048576 -U /tmp/hydrafw-v0.12.ait9fX/hydrabus-before-update.bin
stat -c '%s %n' /tmp/hydrafw-v0.12.ait9fX/hydrabus-before-update.bin
sha256sum /tmp/hydrafw-v0.12.ait9fX/hydrabus-before-update.bin
```

Upload đủ 1048576 byte, exit 0. Lúc mở target có dfuERROR/status 10;
dfu-util clear status rồi nhận dfuIDLE/status 0 và upload thành công.
Không coi thông báo trạng thái ban đầu là bằng chứng firmware hỏng.
Backup SHA-256:
`f13506f55ea6b12017cba19e6fbc87775ea7e2bd31672fca57bb70f2fccf7dbc`.
Backup chỉ chứa Internal Flash, không bao gồm Option Bytes/OTP; chưa
thử restore nên chưa bảo đảm quy trình khôi phục đã kiểm chứng.

Sau khi kiểm tra tools không là symlink và thư mục đích chưa có, đã chạy:

```bash
mkdir -p tools/hydrabus-update-20260916
cp -n /tmp/hydrafw-v0.12.ait9fX/hydrabus-before-update.bin /tmp/hydrafw-v0.12.ait9fX/build/hydrafw.dfu /tmp/hydrafw-v0.12.ait9fX/build_HydraFW_v0.12-0-g823df85_HydraBus_HydraNFC.zip tools/hydrabus-update-20260916/
sha256sum tools/hydrabus-update-20260916/hydrabus-before-update.bin tools/hydrabus-update-20260916/hydrafw.dfu
```

Các checksum bản sao khớp. Thư mục tools bị ignore bởi quy tắc `/tools/`
trong .gitignore. Không commit backup
hoặc binary. Còn bản tạm /tmp, không xóa file nào.

## Ghi và xác minh v0.12 — đã thực hiện khoảng 23:04–23:05 ICT

Sau khi người dùng xác nhận mốc backup, kiểm lại serial DFU và checksum
binary/backup. Chỉ ghi image alt 0 Internal Flash:

```bash
dfu-util -d 0483:df11 -S 3967377D3034 -i 0 -a 0 -D /home/dashtrad/Documents/fire-alarm_lorawan/tools/hydrabus-update-20260916/hydrafw.dfu
```

Erase các sector cần cho image và download 189944 byte tại 0x08000000
hoàn tất, `Download done`, exit 0. Không dùng raw-address với file DfuSe,
không ghi alt 1/2/3 và không mass erase/unprotect. Thông báo Multiple
alternate interfaces không phải lỗi: công cụ parse image alt 0 duy nhất.

Kiểm đích readback chưa có trước khi chạy:

```bash
dfu-util -d 0483:df11 -S 3967377D3034 -i 0 -a 0 -s 0x08000000:189944 -U /home/dashtrad/Documents/fire-alarm_lorawan/tools/hydrabus-update-20260916/hydrabus-v0.12-readback.bin
stat -c '%s %n' tools/hydrabus-update-20260916/hydrabus-v0.12-readback.bin
cmp -n 189944 -i 293:0 tools/hydrabus-update-20260916/hydrafw.dfu tools/hydrabus-update-20260916/hydrabus-v0.12-readback.bin
sha256sum tools/hydrabus-update-20260916/hydrabus-v0.12-readback.bin
```

Readback 189944 byte, upload exit 0. Dữ liệu image bắt đầu offset 293 của
file DfuSe (prefix 11 + target header 274 + element header 8). cmp exit 0:
toàn bộ vùng firmware khớp từng byte. Readback SHA-256:
`8a4c4666c4a9b11d1b4ac87773aaaaf357a253ce45c15de2b186bd36b8cece77`.
Readback cũng nằm trong tools được ignore; không commit binary/backup.

## Console sau khởi động — khoảng 23:08 ICT

Người dùng cung cấp output `help` có `continuity Test continuity`: firmware
mới đã thực thi console và tính năng xuất hiện. Sau khoảng 1 phút 37 giây,
picocom báo `FATAL: read zero bytes from port` và reset failed/I/O error.
Không có bằng chứng lỗi ghi firmware; chưa xác định nguyên nhân mất phiên
serial. Kiểm tra lại USB ngoài sandbox nhận HydraBus 1d50:60a7 và by-id
cũ trỏ ttyACM0. Không nạp lại, không đổi service tự động.

Chờ output `show system` để xác nhận version/build chính xác từ runtime;
chưa thử hoạt động continuity. Không kết luận USB/console ổn định chỉ từ
việc help đã chạy. Không gán nguyên nhân cho ModemManager nếu chưa xác minh.

## Xác nhận runtime và lệnh continuity — đã thực hiện

Người dùng chạy `show system`:

- HydraFW v0.12-0-g823df85, ngày 2026-01-30.
- Build Jan 30 2026 16:29:51, HydraBus 1.0/STM32F405.
- ChibiOS 18.2.2 (RT 5.1.0), GCC 4.9.3 20150529.

`help continuity` xác nhận PB8/PB9. Người dùng chạy `continuity` và nhận
`Interrupt by pressing user button.`: chế độ đã khởi động. Mốc cập nhật
firmware gồm backup, ghi, readback so sánh và runtime version đã đạt.
Lỗi phiên serial trước đó vẫn chưa xác định; không coi là đã khắc phục.

Trước phép đo board, đề xuất kiểm tra chính dụng cụ: RAK vẫn tháo rời,
hai dây ở PB8/PB9; khi hai đầu tự do tách rời LED không báo thông, chạm
hai đầu với nhau thì LED báo thông (terminal có thể phát bell). Dừng bằng
UBTN HydraBus. Nếu lắp dây cần tắt HydraBus trước rồi bật lại và chạy
continuity lại. Chưa có kết quả self-test hoặc đo board tại thời điểm ghi.
Đây là detector digital dùng pull-up/down, không phải ohmmeter; chưa quy
LED báo thành bằng chứng đường nối trực tiếp trên mạch nhiều linh kiện.

## Chưa kiểm chứng

Self-test continuity, đo board RAK và phục hồi firmware cũ chưa thực hiện.
Không thử continuity lên mạch có nguồn; xác minh pinout module trước chạm
đầu đo. Không tự flash RAK khi mới chỉ cập nhật công cụ HydraBus.
