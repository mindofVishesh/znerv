# Local simulation persistence

SQLite (Python standard library) is the authoritative history store. The default application creates `backend/data/znerv.sqlite3`; factory-created applications default to in-memory databases for test isolation. No data is imported from the legacy browser demo. No real personal or health data should be entered; there is no authentication, encryption, or multi-user isolation.

- `sessions`: device session ID, first observation timestamp, terminal event observation timestamp, observed elapsed seconds, outcome, reason, requested target, optional mood, simulation provenance.
- `settings`: pending pre-session mood, consumed on first active observation.
- `commands`: durable request reservation, request fingerprint, result. An unresolved reservation returns unknown and is not replayed.
- `events`: status transitions and terminal events received by the gateway, independent of browser polling.

`GET /api/sessions` returns the most recent 500 rows. `POST /api/mood/before` accepts `{ "mood": "Okay" }` (or null), only while ready. `POST /api/sessions/{id}/mood` accepts the same body for a confirmed ended session. `GET /api/audit/commands` and `/api/audit/events` return up to 500 recent records; audit payloads are stored JSON strings.

Restart/shutdown or observed reporting loss marks unfinished sessions unknown, not stopped. A matching subsequent active observation can restore in-progress status; a terminal event can resolve unknown. A lost event cannot be reconstructed after simulator restart. Timestamps are host observations, not exact device timestamps. No electrical output or measurements are confirmed. The application remains single-user and simulation-only. Run one backend worker. Database failures stop gateway reporting; recovery, retention and backup policy remain pending. Firmware/USB/BLE are unchanged.

Implementation only: no compilation, execution or tests performed in this stage at user request.
