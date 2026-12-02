# Static integration review — 28 November 2026

Basis: znerv_refined.zip. No builds, imports, automated tests, server launches, or device tests performed. Changes are unverified.

## Corrections
- Gateway uses the persisted API command ID for mutation commands; this also links START to firmware session ID. Read-only commands use generated IDs. Reject unexpected reply type/command and simulation handshake mismatches.
- After an accepted mutation, request explicit status before releasing the API command lock. On failed status refresh or unknown mutation outcome, invalidate the prior status timestamp; do not replay the mutation.
- Intentional disconnect checks the returned STATUS as well as the snapshot; monitoring updates are serialized with gateway replacement.
- Bound unused terminal-event queue to 100 entries. Ensure thread join on transport-close exception.
- Refresh frontend polling after an invalidated in-flight poll; explicitly check null status.
- API responses receive no-store; development server binds loopback by default. Current README supersedes obsolete frontend-only startup instructions; historical README retained.

## Open issues / validation gates
- BLE link has no pairing, encryption or authenticated identity. Keep BLE disconnected from stimulation hardware and restrict to controlled bench communication. Login does not secure the BLE link. No production deployment.
- Simulated emergency command can be blocked by a pending command or modal; separate independent hardware emergency shutdown is mandatory, and priority/UX require design review. No physical shutdown claim.
- Status freshness thresholds and reply timing need validation. The protocol lacks boot IDs, durable device event replay, and complete schema validation; device restarts can lose terminal events. Persistent command IDs should not be reused after DB reset. Unknown outcomes must remain unknown absent evidence.
- Database failures, concurrency, session/logout cache races, secret lifecycle, history retention, accessibility and mobile layouts require verification. The older browser mock tests are not end-to-end integration coverage.
- Confirm Arduino ESP32 core and ArduinoJson compatibility, BLE fragmentation and link loss. Original DAC sketch preserved; no electrical output integration or measurement hardware added. Current settings and stop policies require BME approval.

## Deferred execution order
1. Mock mode setup and dependency installation; frontend build and automated frontend/backend tests.
2. Browser authentication, confirmations, phase/timer, history, diagnostics, disconnect/reconnect, reload, full 21-minute simulation and failure cases.
3. Compile simulation sketches and test USB then BLE with stimulation assembly disconnected; test communication faults and restart recovery.
4. Separate BME-led dummy-load electrical verification, current sensing, independent shutdown and electrical integration design. No human-connected testing.
