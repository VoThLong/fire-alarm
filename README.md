# LoRaWAN Fire Alarm System

![Zephyr RTOS](https://img.shields.io/badge/Zephyr%20RTOS-v4.4.0-blue)
![LoRaWAN](https://img.shields.io/badge/LoRaWAN-AS923--2%20%7C%20Class%20A%20%7C%20OTAA-0A66C2)
![Node.js](https://img.shields.io/badge/Node.js-%3E%3D22-339933)
![SQLite](https://img.shields.io/badge/SQLite-WAL-003B57)
![Docker](https://img.shields.io/badge/Docker-Compose-2496ED)
![KiCad](https://img.shields.io/badge/KiCad-7%2B%20Draft-314CB0)

An end-to-end LoRaWAN fire alarm prototype combining Zephyr RTOS embedded smoke-detector firmware (`RAK11720` / `RAK3172`), The Things Network (TTN) AS923-2 connectivity, a real-time Node.js + SQLite monitoring dashboard (MQTT pull + Server-Sent Events), and a draft KiCad schematic.

## Key Design Principles & Features

- **Fail-safe local alarm**: The buzzer (EN 54-3 temporal pattern: three 1 s pulses with 1 s gaps, followed by a 3 s pause) and solid alarm LED run on an independent Zephyr thread (`firmware/rak11720/src/app_alarm.c`) driven by an atomic flag, with zero dependency on LoRaWAN join status, gateway availability, or internet connectivity.
- **Observe-only server with latched alarms**: Alarm state on the web backend is latched and can only be cleared by an explicit `0x02` uplink from the hardware device itself—never cleared from the UI. If a device goes offline mid-alarm, it remains flagged as both alarmed and offline.
- **Optical smoke detection (MAX30105)**: 25 Hz I2C polling with an exponential moving average (EMA) dynamic baseline, relative thresholds, hysteresis (`+20%` trigger / `+10%` clear), and debounce timing (`1.2 s` sustain / `5 s` clear).
- **Outbound-only TTN ingestion**: The Node.js backend connects outbound via MQTT over TLS (`8883`) to The Things Stack (`v3/{app}@{tenant}/devices/+/up`), stores history in SQLite (WAL mode, 30-day retention), and pushes live updates to clients over Server-Sent Events (`/api/events`). No extra inbound firewall ports are required.
- **Persistent LoRaWAN session**: OTAA Class A on AS923-2 with NVS persistence so `DevNonce` and modem session context survive power cycles.

## System Architecture

```mermaid
flowchart LR
    S["MAX30105 Sensor (I2C2 @ 0x57)"] --> MCU["RAK11720 (Apollo3 Blue + SX1262 / Zephyr RTOS)"]
    MCU --> ALM["Buzzer (GP42, EN 54-3) & LED (GP43)"]
    MCU -->|"LoRaWAN AS923-2, FPort 2"| GW["LoRaWAN Gateway"]
    GW --> TTN["The Things Stack (TTN, AS923-2)"]
    TTN -->|"MQTT TLS :8883"| BE["Node.js Backend (Express)"]
    BE <--> DB[("SQLite (WAL)")]
    BE -->|"REST + SSE"| UI["Web Dashboard (Vanilla JS + Chart.js)"]
```

## Repository Structure

| Path | Description |
|---|---|
| [`firmware/`](firmware/README.md) | Zephyr v4.4.0 west workspace containing independent applications and shared manifest (`west.yml`). |
| [`firmware/rak11720/`](firmware/rak11720/README.md) | Primary hardware target (Ambiq Apollo3 Blue + SX1262, Semtech LoRa Basics Modem, MAX30105 smoke detection, local alarm, OTAA + NVS). |
| [`firmware/rak3172/`](firmware/rak3172/README.md) | STM32WLE5CC target using Semtech LoRaMac-node via the Zephyr LoRaWAN subsystem (OTAA verified on `NUCLEO-WL55JC1`). |
| `firmware/rak11720-uart-test/` | Minimal UART console bring-up application for `RAK11720`. |
| `firmware/rui3/` | Reference RUI3 bring-up binary and technical note for `RAK11720`. |
| [`web/`](web/README.md) | Single Node.js server (Express 5, MQTT client, `better-sqlite3`, SSE live dashboard, Docker Compose). |
| [`pcb/`](pcb/smoke_detector_kicad_v0/README_VI.md) | Draft KiCad 7+ schematic (`smoke_detector_kicad_v0`) featuring an SPX3819M5-L-3-3 LDO and custom symbol/footprint libraries. |
| `docs/` | Detailed engineering reports, bring-up logs, payload contract, and deployment guides (written in Vietnamese). |

## Hardware Overview (RAK11720 Node)

Pin assignments from [`firmware/rak11720/boards/rak11720.overlay`](firmware/rak11720/boards/rak11720.overlay) and [`docs/firmware/bao_cao_firmware.md`](docs/firmware/bao_cao_firmware.md):

| Peripheral | Module Pin(s) | Interface | Notes |
|---|---|---|---|
| MAX30105 Optical Sensor | `GP25` (SDA) / `GP27` (SCL) | I2C2 @ `0x57` | 100 kHz, polling mode (INT unused) |
| Buzzer Module (5 V) | `GP42` | GPIO output | Active-low (idles HIGH at boot) |
| Alarm LED | `GP43` | GPIO output | Active-high, solid while alarm is active |
| SX1262 Radio (internal) | `GP8–GP11`, `GP15–GP18` | SPI1 | Defined in board devicetree |
| Debug UART Console | `GP39` (TX) / `GP40` (RX) | UART0 | 115200 baud |
| SWD Programming / Debug | `GP20` / `GP21` | SWD | Flashing and diagnostics |

## Payload Protocol (Schema B7)

All uplinks use **FPort 2** and are distinguished by payload length:

| FPort | Length | Type | Payload | LoRaWAN Mode |
|---|---|---|---|---|
| `2` | 4 bytes | **Heartbeat** | `uint32` big-endian counter (every 30 s; resets to `0` on reboot) | Unconfirmed |
| `2` | 1 byte | **Alarm started** | `0x01` | Confirmed |
| `2` | 1 byte | **Alarm cleared** | `0x02` | Confirmed |

Malformed or unknown payloads are recorded as `decode_error` with raw hex bytes and reason without crashing the server or altering alarm state. Liveness is tracked by elapsed time (`OFFLINE_AFTER_S`, default `120 s`), not counter continuity.

For the TTN JavaScript payload formatter and the proposed future downlink format, see [`docs/web/PAYLOAD_B7.md`](docs/web/PAYLOAD_B7.md) (Vietnamese).

## Quick Start

### Web Dashboard — Local Simulation (No Hardware or TTN Key)

```bash
cd web
npm install
SIMULATE=1 npm start
```

Open `http://localhost:3000`. Simulated alarm events can be triggered and cleared with:

```bash
curl -X POST http://localhost:3000/api/sim/alarm/start
curl -X POST http://localhost:3000/api/sim/alarm/clear
```

### Web Dashboard — Live TTN / Docker

```bash
cd web
cp .env.example .env
# Fill in TTN_APP_API_KEY (and optional ADMIN_USER / ADMIN_PASS)
docker compose up -d --build
```

> **Port note:** `web/docker-compose.yml` maps host port `80` to container port `3000` (`"80:3000"`). For local testing or reverse-proxy setups (such as Nginx), adjust this mapping to `"3000:3000"` or `"127.0.0.1:3000:3000"`.

### Firmware — Zephyr West Workspace Setup & Build

**Prerequisites:** Python 3, `west==1.5.0`, and Zephyr SDK (`1.0.1` tested).

```bash
cd firmware
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "west==1.5.0"

mkdir -p .west
west config --local manifest.path .
west config --local manifest.file west.yml
west update
python -m pip install -r zephyr/scripts/requirements.txt
west zephyr-export

export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdks/zephyr-sdk-1.0.1"
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr

# Build RAK11720 (primary target) or RAK3172
west build -d build/rak11720 rak11720
west build -d build/rak3172 rak3172

# Optional: build the RAK3172 app for the NUCLEO-WL55JC1 demo board
west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172
```

**OTAA credentials:** Create `lorawan_credentials.h` defining `LORAWAN_DEV_EUI`, `LORAWAN_JOIN_EUI`, and `LORAWAN_APP_KEY` inside `firmware/rak11720/local/` or `firmware/rak3172/local/` (both gitignored). Without credentials, both apps still compile cleanly and halt before joining. See [`docs/firmware/GETTING_STARTED.md`](docs/firmware/GETTING_STARTED.md) for the full template.

## Web Backend API

| Endpoint | Description |
|---|---|
| `GET /api/health` | Server status and TTN MQTT connection state (`connected` / `disabled` / `reconnecting`). |
| `GET /api/devices` | Registered devices with `online` / `offline` / `alarm` state. |
| `GET /api/devices/{eui}/uplinks?limit=150` | Recent uplinks for a device (newest first). |
| `GET /api/events` | Server-Sent Events stream (`hello`, `uplink`, `alarm`). |
| `POST /api/sim/alarm/start\|clear` | Simulated alarm endpoints (only enabled when `SIMULATE=1`). |

## Security & Operational Notes

- **Secrets management:** Never commit `web/.env` or `firmware/*/local/`. Both paths are already excluded in `.gitignore`.
- **Preserve NVS state:** Do **not** mass-erase `storage_partition` on a joined LoRaWAN node; losing the persisted `DevNonce` and session context causes TTN to reject subsequent joins/uplinks.
- **Production safety:** Never enable `SIMULATE=1` in production deployments.

## Project Status

| Component | Status |
|---|---|
| `RAK11720` firmware (MAX30105 I2C, EN 54-3 buzzer/LED, OTAA AS923-2, NVS persistence, Schema B7) | Verified on hardware; real-smoke threshold calibration pending. |
| Web backend & dashboard (TTN MQTT pull, SQLite WAL, SSE, Docker) | Verified live with real uplinks. |
| `RAK3172` firmware (LoRaMac-node) | Verified on `NUCLEO-WL55JC1` demo board; physical RAK3172 flashing pending. |
| Downlink remote control | Not implemented (uplink-only by design in v1; proposal in `docs/web/PAYLOAD_B7.md`). |
| KiCad PCB (`pcb/smoke_detector_kicad_v0`) | Draft v0 schematic; ERC, RF antenna routing, and PCB layout pending. |

## Documentation

Detailed engineering documentation inside this repository is written in **Vietnamese**:

- **Firmware**
  - [`docs/firmware/GETTING_STARTED.md`](docs/firmware/GETTING_STARTED.md) — Step-by-step workspace setup and credential template (Vietnamese)
  - [`docs/firmware/ARCHITECTURE.md`](docs/firmware/ARCHITECTURE.md) — Firmware workspace and dual-target architecture (Vietnamese)
  - [`docs/firmware/bao_cao_firmware.md`](docs/firmware/bao_cao_firmware.md) — Comprehensive firmware report and hardware bring-up results (Vietnamese)
  - [`docs/firmware/WORKLOG.md`](docs/firmware/WORKLOG.md) — Engineering log and verification milestones (Vietnamese)
- **Web**
  - [`docs/web/PAYLOAD_B7.md`](docs/web/PAYLOAD_B7.md) — Payload schema B7 contract, TTN JS formatter, and downlink proposal (Vietnamese)
  - [`docs/web/TTN_INTEGRATION.md`](docs/web/TTN_INTEGRATION.md) — TTN MQTT integration and API key setup (Vietnamese)
  - [`docs/web/DEPLOY.md`](docs/web/DEPLOY.md) — Docker deployment guide for VPS (Vietnamese)
  - [`docs/web/bao_cao_web.md`](docs/web/bao_cao_web.md) — Web dashboard architecture and verification report (Vietnamese)
- **Hardware / PCB**
  - [`pcb/smoke_detector_kicad_v0/README_VI.md`](pcb/smoke_detector_kicad_v0/README_VI.md) — Draft KiCad v0 schematic notes and caveats (Vietnamese)

## Safety Disclaimer

> [!WARNING]
> This project is an experimental/educational prototype and is **not** certified or intended for life-safety, regulatory compliance, or commercial fire detection use. Do not rely on it to protect people or property.
