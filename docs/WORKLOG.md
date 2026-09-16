# Worklog

## 2026-09-16

### 11:15 ICT — Kiểm tra repository

Đã xác nhận project root:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
```

Lệnh:

```bash
cd /home/dashtrad/Documents/fire-alarm_lorawan
pwd
git status --short --branch
```

Kết quả:

```text
/home/dashtrad/Documents/fire-alarm_lorawan
## No commits yet on master
```

Repository đã được khởi tạo từ trước, chưa có commit và chưa phải west
workspace.

### Kiểm tra môi trường và workspace tham khảo

Kiểm tra read-only xác nhận:

- Thư mục đích cũ `/home/dashtrad/Documents/rak3172-fire-alarm` không tồn tại.
- Project TDoA dùng root làm manifest repository và Zephyr nằm tại `zephyr/`.
- Project TDoA đang ở nhánh `upgrade/zephyr-4.4-usp-1.2.1` và có thay đổi chưa
  commit từ trước; không có file nào trong project đó bị sửa.
- Zephyr của TDoA ở tag `v4.4.0`, commit
  `684c9e8f32e4373a21098559f748f06915f950c9`.
- Workspace learning ở nhánh `main`, commit
  `5967ceb85f00055644eafbec3fce232cdb886531`, version `4.4.99` và sạch.
- West 1.5.0 có trong virtual environment của hai workspace tham khảo nhưng
  không nằm trong `PATH` hệ thống.
- CMake 4.3.1, Python 3.14.7, Git 2.55.0.
- Zephyr SDK 1.0.1 tại
  `/home/dashtrad/zephyr-sdks/zephyr-sdk-1.0.1`.
- ARM GCC trong SDK là 14.3.0.

Không chạy checkout, reset, clean, update hoặc build trong hai workspace tham
khảo.

### 11:21 ICT — Tạo manifest ban đầu

Đã tạo `west.yml` và `.gitignore`.

Manifest khóa Zephyr tại tag `v4.4.0` và chỉ import:

- `cmsis_6`
- `hal_stm32`
- `loramac-node`

Không import Semtech USP, `usp_zephyr`, `lora-basics-modem` hoặc `cmsis` cũ.
STM32WLE5 sử dụng Cortex-M; Zephyr v4.4.0 dùng `cmsis_6` cho Cortex-M. Module
`cmsis` cũ trong release này phục vụ Cortex-A và Cortex-R.

Các revision lấy từ manifest Zephyr v4.4.0:

| Project | Commit SHA |
|---|---|
| Zephyr | `684c9e8f32e4373a21098559f748f06915f950c9` |
| cmsis_6 | `30a859f44ef8ab4dc8f84b03ed586fd16ccf9d74` |
| hal_stm32 | `39130f29ae37c1db34095478ca02b6419b70dcdc` |
| loramac-node | `fb00b383072518c918e2258b0916c996f2d4eebe` |

Git status sau khi tạo manifest:

```text
?? .gitignore
?? west.yml
```

Chưa chạy `west init`, `west update`, build hoặc commit.

### 11:29 ICT — Tạo tài liệu nền

Đã tạo và chuẩn hóa:

- `README.md`
- `docs/SETUP.md`
- `docs/WORKLOG.md`
- `docs/ARCHITECTURE.md`

Chưa có kết quả build hoặc số liệu flash/RAM. Các mục này sẽ được ghi sau từng
lần build thực tế.
