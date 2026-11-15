# Deploy dashboard lên VPS — AlmaLinux 221.121.5.80 (Smoke-Detector-Server)

Copy-paste được từ đầu đến cuối cho `root@221.121.5.80`. Quy ước truy cập VPS
theo [Server_port_report.md](Server_port_report.md): SSH bằng key (đã tắt
password auth), firewalld + cloud firewall wiservices chỉ mở **22/80/443**.

Tổng quan: dashboard chạy trong Docker, publish **80 → 3000**, dữ liệu SQLite
nằm ở `web/data/` (volume). Chưa có domain nên **Stage 1 chạy HTTP :80 + basic
auth**; khi có domain làm Stage 2 (nginx + TLS) ở cuối tài liệu.

> **Chưa set basic auth thì đừng mở dashboard ra internet.**
> Bước 3 (`.env`) là bắt buộc trước khi `docker compose up`.

## Bước 0 — SSH vào server

```bash
ssh root@221.121.5.80        # đăng nhập bằng SSH key, không cần mật khẩu
```

## Bước 1 — Cài Docker CE

> Server: AlmaLinux **10** — 1 core, 2 GB RAM, 20 GB NVMe: **đủ** cho stack
> này (app Node nhẹ, better-sqlite3 dùng prebuilt binary nên build image
> không cần compile). Muốn an tâm khi build có thể thêm 1 GB swap:
> `fallocate -l 1G /swapfile && chmod 600 /swapfile && mkswap /swapfile &&
> swapon /swapfile && echo '/swapfile none swap sw 0 0' >> /etc/fstab`.
>
> AlmaLinux 10 dùng **dnf5** — cú pháp `config-manager` khác AlmaLinux 9
> (dnf4). Lệnh dưới đây theo dnf5; nếu báo lỗi subcommand thì thay bằng
> `dnf config-manager --add-repo <URL>` (kiểu cũ).

```bash
dnf -y install dnf-plugins-core git
dnf config-manager addrepo --from-repofile=https://download.docker.com/linux/centos/docker-ce.repo
dnf -y install docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin
systemctl enable --now docker
docker compose version   # kiểm tra
```

## Bước 2 — Lấy code

```bash
cd /opt
git clone https://github.com/VoThLong/fire-alarm.git
cd fire-alarm/web
```

(Repo private thì thêm deploy key cho root, hoặc clone qua HTTPS bằng token.)

## Bước 3 — Tạo `.env` (BẮT BUỘC)

```bash
cp .env.example .env
nano .env
```

Tối thiểu phải điền:

```ini
TTN_APP_API_KEY=NNSXS...      # tạo theo docs/web/TTN_INTEGRATION.md
ADMIN_USER=admin              # đăng nhập dashboard
ADMIN_PASS=<mật khẩu mạnh>    # để trống 1 trong 2 = KHÔNG có đăng nhập
```

Các giá trị khác giữ nguyên mặc định (`PORT=3000`, host `eu1...`, offline 120 s).

## Bước 4 — Chạy

```bash
docker compose up -d --build
docker compose logs -f web    # phải thấy "TTN MQTT connected" và "dashboard: http://..."
# Ctrl+C thoát log
curl -s http://localhost/api/health
```

Kỳ vọng: `{"ok":true,"ttn":"connected",...}`. Nếu `ttn` là `reconnecting`
liên tục → key sai/quyền thiếu, xem [TTN_INTEGRATION.md](TTN_INTEGRATION.md) mục 7.

## Bước 5 — Kiểm tra từ ngoài

```bash
curl -s http://221.121.5.80/api/health     # từ máy mình, không cần trên VPS
```

Rồi mở **http://221.121.5.80/** trong trình duyệt → nhập user/pass của bước 3.

Kiểm chứng end-to-end với thiết bị thật:

1. Cấp nguồn node RAK11720 → sau join, **heartbeat mới xuất hiện mỗi 30 s**
   trên dashboard (DevEUI `70B3D57ED0079C23`).
2. Test báo động thật: **tay che mặt kính cảm biến** (tamper — đã xác nhận
   kích alarm trên firmware) hoặc khói nhang → banner đỏ + thiết bị chuyển
   `BÁO ĐỘNG`; khói tan → thiết bị tự gửi `0x02` → hết banner.

## Vận hành hằng ngày

| Việc | Lệnh |
|---|---|
| Xem log | `docker compose logs --since 1h web` |
| Khởi động lại | `docker compose restart` |
| Cập nhật code mới | `cd /opt/fire-alarm && git pull && docker compose up -d --build` |
| Dọn image cũ | `docker image prune -f` |

### Backup SQLite (cron mỗi đêm)

```bash
dnf -y install sqlite
mkdir -p /root/backup
crontab -e
```

Thêm dòng (backup an toàn với WAL bằng lệnh `.backup` của sqlite):

```cron
30 3 * * * sqlite3 /opt/fire-alarm/web/data/firealarm.db ".backup '/root/backup/firealarm-$(date +\%F).db'" && find /root/backup -name 'firealarm-*.db' -mtime +14 -delete
```

## Stage 2 — Khi có domain (tùy chọn, HTTPS thật)

```bash
# 1. Trỏ DNS A record của domain -> 221.121.5.80

# 2. Đổi compose: ports "80:3000" -> "127.0.0.1:3000:3000", rồi:
cd /opt/fire-alarm/web && docker compose up -d

# 3. nginx + certbot
dnf -y install nginx python3-certbot-nginx
cat > /etc/nginx/conf.d/firealarm.conf <<'EOF'
server {
    listen 80;
    server_name <DOMAIN>;
    location / {
        proxy_pass http://127.0.0.1:3000;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        # SSE: tắt buffering, giữ kết nối lâu
        proxy_buffering off;
        proxy_read_timeout 3600s;
    }
}
EOF
nginx -t && systemctl enable --now nginx
firewall-cmd --permanent --add-service=https --reload

# 4. TLS tự động gia hạn
certbot --nginx -d <DOMAIN>
```

Basic auth trong `.env` vẫn giữ — hai lớp độc lập.

## Troubleshooting

| Hiện tượng | Kiểm tra | Xử lý |
|---|---|---|
| `docker compose up` lỗi bind :80 | `ss -tlnp \| grep :80` | dừng service nào đang chiếm 80 (vd test `python3 -m http.server 80` cũ của report) |
| `ttn` không `connected` | `docker compose logs web \| grep -i mqtt` | key sai/quyền thiếu → tạo lại key (TTN_INTEGRATION.md) |
| Dashboard mở được nhưng trắng trang | CDN Chart.js bị chặn mạng? | xem console trình duyệt; cần offline thật thì vendoring `chart.umd.min.js` vào `public/` |
| Thiết bị không lên dashboard | TTN console có thấy uplink không? | TTN có mà web không → xem log web; TTN không có → nghi firmware/mạng |
| Quên pass dashboard | sửa `.env` | `docker compose up -d` (env_file nạp lại) |
| Data volume lỗi quyền (hiếm) | `ls -lZ /opt/fire-alarm/web/data` | SELinux: `chcon -Rt container_file_t data` |
