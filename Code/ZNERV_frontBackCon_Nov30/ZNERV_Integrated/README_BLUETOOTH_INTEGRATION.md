# ZNERV — existing React frontend + working ESP32 BLE firmware

This is your uploaded React/TypeScript frontend adapted to connect **directly** to the already tested `ZNERV-BENCH` firmware from `ZNERV_Final_BLE_Integration.zip`.

## Run on Windows (Node.js 24 already installed)

Open PowerShell in this folder and run:

```powershell
npm.cmd install
npm.cmd run dev
```

Open the Vite address shown in PowerShell (typically http://127.0.0.1:5173). Use Microsoft Edge or Google Chrome. Click **Connect Bluetooth**, select **ZNERV-BENCH**, then test a nominal mode, START, STOP, ESTOP, RESET.

No Python or FastAPI server is required. Keep the board connected through USB for power. **Stimulation circuitry and electrodes must stay disconnected.**

## Exact BLE contract

Service UUID: `a2e50600-7b6f-4d7e-9e00-b34ec3f2c130`

Write UUID: `a2e50601-7b6f-4d7e-9e00-b34ec3f2c130`

Notify/status UUID: `a2e50602-7b6f-4d7e-9e00-b34ec3f2c130`

Commands: `HEARTBEAT` every 1.5 s, `MODE:2.5`, `START`, `STOP`, `ESTOP`, `RESET`.

Status: compact CSV `I,2,1260,0.00,0` (state, mode index, remaining seconds, nominal equivalent mA, **commanded** DAC mV).

The firmware supplies **no per-command ACK**. UI waits for a reported state change but cannot conclusively prove the physical output shut off, or whether a command was processed if BLE fails.

## What changed

- Preserved the uploaded Session and History pages, controls, selection, timer, progress and styling.
- Replaced the HTTP/FastAPI simulation gateway with direct Web Bluetooth in `src/services/apiGateway.ts`.
- Replaced backend connection controls with browser Bluetooth connect/disconnect.
- Kept mood and session-history records browser-local, instead of requiring FastAPI/SQLite.
- Removed the server-side authentication gate **for this local bench version** (there is no server-side login). Do not deploy to a public site or use clinical/personal records.
- Diagnostics are not available in direct BLE mode; device logs remain in Arduino Serial Monitor.
- The project includes its original backend and separate firmware for reference; **do not upload the repo's `firmware/znerv_esp32_ble` sketch** for this direct integration, as it uses a different UUID and JSON framing. Keep your already working `ZNERV_Final_BLE_Integration.ino` uploaded.

## Safety and limitations

The existing tested firmware defaults to `ENABLE_BENCH_DAC 0`. BLE status fields are requested/nominal, not measured output. STOP and ESTOP are software operations; they do not independently disconnect an electrical stimulation circuit. USB and I2C glitches, BLE loss, or stale status can leave physical output unknown. Use only with isolated DAC/meter bench tests after checking hardware protections.

Browser-local session history contains inferred outcomes from BLE telemetry and can become 'unknown' on disconnection; it is not authoritative device storage. Existing backend authentication, audit logs, and SQLite session records are not included in the browser-only mode.

## STOP versus ESTOP (revised firmware)

**Important:** upload `firmware/ZNERV_Final_BLE_Integration/ZNERV_Final_BLE_Integration.ino` from this package to your ESP32. The previously uploaded BLE firmware treated STOP and ESTOP identically.

- `STOP` (Serial `S`): starting from the last simulated/commanded value, enters a **new 30-second ramp-down**; after 30 seconds it commands DAC zero and returns IDLE. If normal ramp-down was already underway, STOP restarts a 30-second downward ramp from the current value.
- `ESTOP` (Serial `E`): attempts DAC zero immediately, enters EMERGENCY_STOP (or FAULT on DAC error), and requires RESET. This is **not** independently verified hardware shutdown.
- Device BLE status `G` means a graceful STOP ramp; `D` means scheduled completion ramp. The frontend uses this to label early-stop sessions `interrupted`.
- For safety, the firmware continues to ship with `ENABLE_BENCH_DAC 0` (simulation). A separately verified isolated DAC measurement setup is required before any DAC bench writes. No electrode/stimulation circuit connection permitted.

This code has not been compiled on your board or electrically validated.
