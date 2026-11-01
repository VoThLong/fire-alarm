# fire-alarm_lorawan

Hệ thống chuông báo cháy dùng LoRaWAN: node phần cứng RAK3172 / RAK11720,
mạng LoRaWAN (TTN, AS923-2, Class A, OTAA) và phần web hiển thị/cảnh báo.

## Cấu trúc repo

Repo chung của team, chia theo mảng; mỗi mảng tự quản README, tài liệu và
công cụ của mình — không ai sửa file của mảng khác.

| Thư mục | Nội dung | Ghi chú |
|---|---|---|
| [firmware/](firmware/README.md) | Firmware Zephyr: `rak3172/` (LoRaMac-node) và `rak11720/` (LoRa Basics Modem) | West workspace; tổng quan và lệnh build trong README riêng |
| `web/` | Web server (HTML/CSS/JS, Docker) | Chưa có trong repo |
| `pcb/` | Thiết kế mạch (KiCad) | Chưa có trong repo |
| [docs/](docs/) | Tài liệu dùng chung | Hiện mới có tài liệu firmware tại `docs/firmware/` |

## Bắt đầu nhanh

- Dựng firmware từ bản clone mới: [docs/firmware/GETTING_STARTED.md](docs/firmware/GETTING_STARTED.md)
- Tổng quan firmware (hai app, build một lệnh mỗi app): [firmware/README.md](firmware/README.md)
- Nhật ký và các mốc kiểm chứng: [docs/firmware/WORKLOG.md](docs/firmware/WORKLOG.md)

## Quy ước chung

- Mỗi mảng một thư mục; build output, venv, IDE config và credential
  (`local/`) luôn gitignored — xem `.gitignore`.
- Không commit key/credential; firmware đọc credential từ `local/` của
  từng app, không có trong Git.
