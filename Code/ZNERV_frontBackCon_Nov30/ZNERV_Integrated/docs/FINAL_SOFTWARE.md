# Local simulation completion and integration checklist

No execution or tests performed in this stage. Only synthetic records. No human connection. Original electrical firmware is not supported by the simulation gateway.

## Configuration (for later testing)
Install backend requirements in backend/.venv and frontend dependencies with npm ci. Generate a TOTP secret using `python -c 'import pyotp; print(pyotp.random_base32())'` inside the venv; enroll it manually in an authenticator app as a time-based account. Keep it private. Set ZNERV_TOTP_SECRET and ZNERV_PASSWORD (12+ characters) in the backend shell without committing them. Run scripts/start-backend.sh and scripts/start-frontend.sh from separate terminals. Default mock transport. Access http://127.0.0.1:5173. Local HTTP only; do not expose externally. Auth is single-operator, eight-hour in-memory cookie session with password and TOTP, five attempts/minute, no recovery, no user database. Test factory remains unauthenticated for existing tests. No BLE link authentication; app login does not secure the radio. Logout does not terminate simulation. Idle-only disconnect and manual reconnect controls are available. Do not confuse sign-out with disconnect.

## Integration checklist (not executed)
- Install, compile frontend and both simulation sketches; run existing automated tests, including authentication and connection tests.
- Verify correct/incorrect/reused TOTP, rate limits, expired cookies, logout, unauthorized API access, browser origin checks.
- Verify current selection confirmation/cancel, Start confirmation/cancel, Stop and simulated emergency stop, stale telemetry and unknown outcomes.
- Verify full 21-minute simulation, interruption, persistence across restarts, mood saves, duplicate commands, diagnostic export.
- Check keyboard-only navigation, focus restoration, screen reader status, contrast, zoom, responsive layout; no WCAG conformance claim.
- With electrical assembly disconnected, verify USB and BLE independently, fragmentation, link loss, backend restart and no command replay.
- Defer actual ADC, circuit integration, shutdown verification and bench validation until BME review; no human-connected testing.

## Outstanding
BLE pairing/encryption and validated ownership policy, user management, TLS, secret storage, retention/backup, accessibility verification, full test coverage, hardware measurement and independent shutdown.
