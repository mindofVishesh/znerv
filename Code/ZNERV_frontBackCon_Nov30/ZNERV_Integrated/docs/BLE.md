# BLE simulation transport

No DAC, GPIO output or electrical assembly is enabled. Retain the USB-only sketch and original Aarohi sketch. The BLE-only sketch uses the classic Arduino ESP32 BLE API (target 3.x core with BLE support; exact installed version must be checked at integration), ArduinoJson 7 and a single central development setup. USB is debug-only in this sketch. No simultaneous serial commands.

Service b7e10001-7c42-4f6a-a7b2-8c4e00000001; RX ends in 0002 in the first group, TX 0003. See source for exact UUIDs. Commands use writes with response, replies/status/events use notifications. Newline-delimited JSON is fragmented into 20-byte chunks; receiver reassembles lines. Notification delivery is not guaranteed; no replay or auto-reconnect. Link failure marks the gateway unavailable. Restart backend explicitly to reconnect. Firmware clears input on link change and latches simulated fault when an active session loses its link; missed terminal events may leave history unknown. Existing timeout remains. BLE notifications use provisional 8ms pacing; throughput and fragmentation must be tested. No pairing/authentication or confidentiality; use synthetic records and isolated bench setup only. No electrical safety claim.

From backend directory (after dependencies installed at integration):

```
python -m ble_transport
ZNERV_TRANSPORT=ble ZNERV_BLE_ADDRESS='<discovered macOS UUID>' python -m uvicorn main:app --host 127.0.0.1 --port 8000
```

Default mock requires no board. USB mode uses the separate v2 sketch:

```
ZNERV_TRANSPORT=serial ZNERV_SERIAL_PORT=/dev/cu.usbserial-XXXX python -m uvicorn main:app --host 127.0.0.1 --port 8000
```

BLE startup fails rather than silently falling back to mock. Bluetooth permissions may be needed on macOS. Backend host must be near board; browser uses unchanged HTTP API. Restart is required after connection loss. Integration checklist (not executed): compilation, discovery, wrong device rejection, handshake, fragmentation, notifications, timeout, disconnect/reconnect, repeated commands, session history and frontend accessibility. Physical assembly disconnected.
