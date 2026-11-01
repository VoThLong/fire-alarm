# Báo cáo tái cấu trúc firmware

Ngày: 2026-11-02. Người thực hiện: phần firmware. Phạm vi: thư mục
`firmware/` và các tài liệu firmware trong `docs/firmware/`. Không đụng
đến dữ liệu credential, không thay đổi logic ứng dụng.

## 1. Bối cảnh

Repo chuyển sang layout chung của team (`web/`, `firmware/`, `pcb/`) từ
ngày 2026-11-01. Trước đó firmware vận hành theo kiểu "một workspace, một
app chính": default board và module list đặt trong `.west/config` dành
cho một app, app còn lại phải build bằng `cmake` thủ công hoặc gõ biến
build tay. Sau khi dời vào `firmware/`, thêm hai sự cố phát sinh:
`.west/config` trỏ các đường dẫn tuyệt đối về vị trí cũ, và virtual
environment không chạy được sau khi dời (venv không relocatable).

Mục tiêu đợt tái cấu trúc: hai app **tự trị 100%**, mỗi app một thư mục,
một lệnh build, không chia sẻ default nào ngoài source Zephyr/module.

## 2. Đã làm gì

### 2.1 Dọn sót lần dời cấu trúc trước — commit `aab8b66`

- Gỡ `app/west.yml` cũ còn sót trong git index ở root repo.
- Xóa bản copy `app/west.yml` cũ trong `firmware/app/` và artifact IDE
  (`app/.idea/`, `app/.cache/clangd/`).
- Cập nhật `.gitignore` gốc theo layout mới: `firmware/.west/`,
  `firmware/zephyr/`, `firmware/modules/`, `firmware/.venv/`,
  `firmware/tools/`; thêm `.cache/` và pattern `local/` cho mọi cấp
  (credentials luôn bị bỏ qua bất kể app nằm đâu).

### 2.2 Tách hai app độc lập — commit `9dd86e7`

- Đổi tên bằng `git mv` (giữ rename detection):
  `firmware/app/` → `firmware/rak3172/`, `firmware/app-rak11720/` →
  `firmware/rak11720/`.
- Mỗi app tự khai báo trong CMakeLists.txt của mình:
  - `BOARD` mặc định (`rak3172/stm32wle5xx` / `rak11720/apollo3_blue`),
    có điều kiện `if(NOT BOARD)` nên vẫn ghi đè được bằng `-b`.
  - `ZEPHYR_MODULES` tường minh (rak3172: cmsis_6, hal_stm32,
    loramac-node; rak11720: cmsis_6, hal_ambiq, lora-basics-modem,
    loramac-node).
- Xóa section `[build]` khỏi `.west/config` (file máy cục bộ, không
  commit): hết default board chung, hết `Zephyr_DIR`, hết danh sách
  module đường dẫn tuyệt đối. Chỉ còn SDK args của máy.
- `rak3172/src/main.c` thêm guard `__has_include` cho credentials theo
  mẫu của rak11720: clone mới build được ngay, firmware dừng trước khi
  join nếu chưa có file credential.
- README: `firmware/README.md` thành bản đồ ngắn; mỗi app có README riêng
  (build, flash, credentials, trạng thái verify trên hardware).
- Docs: viết lại `docs/firmware/GETTING_STARTED.md` theo luồng mới
  (venv trong `firmware/`, `west zephyr-export`, build một lệnh mỗi app);
  thêm banner cảnh báo cho `SETUP.md` và `ARCHITECTURE.md` vì nội dung
  chi tiết còn ghi đường dẫn cũ.

### 2.3 Đã kiểm chứng build (máy gốc, Zephyr 4.4.0 + SDK 1.0.1)

| Lệnh | Board | Kết quả |
|---|---|---|
| `west build -d build/rak3172 rak3172` | rak3172/stm32wle5xx | Đạt — FLASH 67.348 B (25,7%), RAM 12.224 B |
| `west build -d build/rak11720 rak11720` | rak11720/apollo3_blue | Đạt — FLASH 48.812 B (4,9%), RAM 25.224 B |
| Build rak3172 khi chưa có `local/` | rak3172/stm32wle5xx | Đạt — FLASH 60.372 B; firmware sẽ dừng trước khi join |
| `west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172` | nucleo_wl55jc | Đạt — FLASH 67.640 B |

Không build lại được firmware đã verify hardware trước đó (Nucleo/TTN) —
chỉ thay đổi cấu trúc, không đổi logic; các mốc verify cũ giữ nguyên.

## 3. Cấu trúc sau tái cấu trúc

```text
firmware/
├── west.yml            # manifest duy nhất (zephyr v4.4.0 + 5 module)
├── .west/config        # chỉ SDK args của máy; KHÔNG còn board/module chung
├── zephyr/  modules/  .venv/   # dùng chung, gitignored, do west update tải
├── rak3172/            # tự chứa: CMakeLists (BOARD + ZEPHYR_MODULES),
│                       # prj.conf, boards/, src/, local/, README.md
├── rak11720/           # đối xứng y hệt
├── build/rak3172, build/rak11720   # build output theo quy ước mới
├── rui3/  tools/       # tư liệu RUI3 + công cụ HydraBus
└── README.md           # bản đồ trỏ xuống 2 app
```

Lệnh build hàng ngày, chạy từ `firmware/`:

```bash
west build -d build/rak3172  rak3172
west build -d build/rak11720 rak11720
```

## 4. Vấn đề kỹ thuật gặp phải (ghi lại để sau này khỏi gặp lại)

1. **venv không relocatable.** Sau khi dời thư mục, script trong
   `.venv/bin` vẫn trỏ shebang về đường dẫn cũ. Phải dựng lại venv
   (`west==1.5.0` + `zephyr/scripts/requirements.txt`). Nếu sau này dời
   `firmware/` nữa: dựng lại venv, chạy lại `west zephyr-export`.
2. **West dò module tự động nhận nhầm manifest repository.** Vì manifest
   khai báo `self: path: .` (workspace root = manifest repo), cơ chế dò
   tự động của west đăng ký thư mục `firmware/` thành một module và gây
   đệ quy Kconfig ("recursive 'source' of 'Kconfig.zephyr' detected").
   Cách trị: đặt `ZEPHYR_MODULES` **tường minh** trong CMakeLists của app
   (không dùng `ZEPHYR_EXTRA_MODULES` — biến đó không tắt auto-discovery).
   Đây chính là lý do workflow cũ phải truyền danh sách module tay.
3. **`west zephyr-export` thay thế mọi `-DZephyr_DIR`.** Đăng ký CMake
   package một lần mỗi máy; sau đó không cần biến này ở `.west/config`,
   lệnh build hay tài liệu.

## 5. Việc còn lại

- [x] `docs/firmware/VPS_Server.md` — placeholder rỗng đã được chủ sở hữu
  dời sang `docs/web/` (2026-11-02); báo cáo thật của team server/web
  (`Server_port_report.md`, 113 dòng) đã được hợp nhất về `docs/web/`,
  xóa placeholder trùng mục đích.
- [x] Vị trí tài liệu firmware — chốt 2026-11-02: giữ nguyên `docs/<tên mảng>/`
  tại root (`docs/firmware/`, `docs/web/`, sau này `docs/pcb/`); báo cáo
  bring-up RAK11720 đặt tại `docs/firmware/bao_cao_bringup_rak11720.md`.
  Không chuyển về `firmware/docs/`.
- [ ] `SETUP.md`, `ARCHITECTURE.md`: nội dung chi tiết còn mô tả cấu trúc
  cũ (đã có banner cảnh báo ở đầu file); nên cập nhật dần.
- [ ] Phần cứng: flash RAK3172 thật; verify RAK11720 trên board (UART,
  join, uplink, persistence sau mất nguồn).
- [ ] Team web/pcb: tạo `web/`, `pcb/` với README + quy ước gitignore
  riêng theo pattern của `firmware/`.
