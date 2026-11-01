# rak3172 — RAK3172 (STM32WLE5CC) với LoRaMac-node

- Board mặc định: `rak3172/stm32wle5xx` (ghi trong CMakeLists.txt; ghi đè
  bằng `west build -b ...` khi cần).
- Backend LoRaWAN: Semtech LoRaMac-node qua subsystem `zephyr/lorawan`.
  AS923-2 (`REGION_AS923_DEFAULT_CHANNEL_PLAN=CHANNEL_PLAN_GROUP_AS923_2`),
  Class A, OTAA.
- NVM: Settings + NVS trên storage partition (`CONFIG_LORAWAN_NVM_SETTINGS`).
- Demo Nucleo-WL55JC1 là target thứ hai của cùng app, dùng overlay
  `boards/nucleo_wl55jc.overlay` và `-b` khi build.

## Build

Từ `firmware/`:

```bash
west build -d build/rak3172 rak3172
# demo Nucleo:
west build -b nucleo_wl55jc/stm32wl55xx -d build/rak3172-nucleo rak3172
```

Module list (cmsis_6, hal_stm32, loramac-node) nằm trong CMakeLists.txt.
Mốc 2026-11-02: FLASH 67.348 B / RAM 12.224 B (có credential);
build khi chưa có credential: FLASH 60.372 B.

## Credentials

`local/lorawan_credentials.h` (gitignored) chứa ba macro `LORAWAN_DEV_EUI`,
`LORAWAN_JOIN_EUI`, `LORAWAN_APP_KEY`; template và quy tắc an toàn xem
[docs/firmware/GETTING_STARTED.md](../../docs/firmware/GETTING_STARTED.md).
main.c có guard `__has_include`: thiếu file thì build vẫn đạt, firmware
init Settings xong rồi dừng trước khi join.

## Flash & trạng thái

- Nucleo-WL55JC1: `west flash -d build/rak3172-nucleo` (ST-LINK tích hợp,
  cần STM32CubeProgrammer CLI trong PATH). OTAA join và uplink unconfirmed
  FPort 2 đã được TTN xác nhận trên AS923-2 ngày 2026-09-17.
- RAK3172 thật: **chưa flash thành công**. Kết quả Nucleo không coi là
  xác nhận RAK. Chưa kiểm chứng downlink và persistence qua mất nguồn.
- Không mass erase storage partition của device đã join (mất DevNonce/
  context, network server sẽ từ chối).
