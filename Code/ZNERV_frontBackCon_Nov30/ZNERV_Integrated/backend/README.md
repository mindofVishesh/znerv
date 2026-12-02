# ZNERV device gateway (simulation only)
Python 3.10+; no dependencies for mock tests. From this backend directory:

    python3 -m unittest discover -s tests -v
    python3 demo.py

Optional future USB test with stimulation assembly disconnected, using the v2 simulation firmware only:

    python3 -m venv .venv
    source .venv/bin/activate
    python -m pip install -r requirements.txt
    python demo.py --port /dev/cu.YOUR_DEVICE

Gateway.open verifies simulation capability, starts a reader and heartbeat thread; command returns correlated ACK/NACK/STATUS/INFO; snapshot indicates status freshness; events contains session-end notifications. A timeout means unknown outcome, not permission to replay. Close stops threads and closes transport. Gateway instances are single-use. No FastAPI or database yet.

Mock is a partial protocol simulator: it does not implement firmware command deduplication or calculate simulated current. It does not validate physical output. Serial transport and actual firmware are untested. The demo exercises simulated start, stop, emergency stop and reset, not a full 21-minute session. Authentication, reconnect/reconciliation, durable logs and physical safety remain pending.

## FastAPI local simulation API (added in Step 5)
Run from backend/:

    python3 -m venv .venv
    source .venv/bin/activate
    python -m pip install -r requirements.txt
    python -m unittest discover -s tests -v
    python -m uvicorn main:app --host 127.0.0.1 --port 8000

Open http://127.0.0.1:8000/docs. GET /api/device/status returns a fresh status or null and separate lastKnownStatus. POST /api/sessions/start accepts {"commandId":"demo-1","targetCurrentMa":2.5}; stop, estop, reset accept {"commandId":"unique-id"}. HTTP 200 command responses contain outcome accepted/rejected/unknown; validation errors use 422 and conflicting IDs 409. Accepted means protocol acknowledgement, never electrical confirmation. Use unique IDs for new requests; repeated identical IDs return the original outcome (not live status). Cache is process-local and capped at 10000; never replay uncertain commands across restarts. Poll status to reconcile. Only one server worker; no reload during sessions. CORS permits local Vite port 5173. API is intentionally mock-only and unauthenticated; do not expose on a network or use participant data. No persistent history, authentication, WebSocket, physical output, or serial API wiring yet. Earlier README text describing no FastAPI refers to the original gateway stage.

## SQLite persistence
The default app now stores local simulation records in `data/znerv.sqlite3` (relative to this backend directory). See `../docs/PERSISTENCE.md` for the new session, mood and audit endpoints. Run one backend worker. Do not enter real health data.
