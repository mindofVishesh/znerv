# ZNERV — D1 Detailed Design

## 1. Header, scope, and conventions

Project title: ZNERV. Goal: Support accessible operation and review of one predetermined spinal-stimulation prototype session.

Team members: Akshit Gupte (Biomedical Engineering), Vishesh Parwani (Computer Science), Aarohi Shah (Computer Science). Date: October 6, 2026. Document: D1_Detailed_Design. Status: proposed design for team review, not a claim of implemented or validated behavior.

This document details D0 C2 Session coordination service, C4 Session and mood record service, and C5 Persistent record store; C1 Accessible application, C3 Device communication gateway, C6 Embedded session controller, and C7 Stimulation and monitoring assembly are deferred to D2 except for their integration contracts and provisional stack choices.

The D0 wording and component/interface IDs are retained. D1 selects SQLite, Python/FastAPI, and a local backend as proposed refinements; it does not overwrite D0. The controller remains authoritative for the 30-second ramp-up, 1,200-second active interval, and 30-second ramp-down (1,260 seconds total). C2 is a software coordinator, not the stimulation or safety controller.

Figure 1 conventions: blue boxes are relational entities; connecting lines are foreign-key relationships, not control flow; PK marks primary keys, FK marks foreign keys, and ? means nullable. Numeric minimum/maximum cardinalities are written at both endpoints: 1, 0..1, and 0..*. Time attributes use UTC epoch milliseconds and durations use seconds. The same conventions, title, and goal are printed on the figure. It is the only figure in this D1 packet.

| Requirement / acceptance criterion | D1 evidence | D0 boundary |
| --- | --- | --- |
| US-01; AC-01.1 | Readiness-gated, correlated Start; pending until controller confirmation | C2; I2/I3 |
| US-02; AC-01.3 | Stop is independently dispatchable; confirmation distinguishes stopped from unknown | C2; I2/I3 |
| AC-01.2 | Fresh device state and unresolved outcomes on communication loss | C2/C4; I3/I5 |
| US-03; AC-02.1–02.2 | Confirmed history, reasons, explicit unavailable response | C4/C5; I5/I6/I7 |
| US-04; AC-01.4 | Textual state/error contract supports keyboard/screen-reader UI; UI details in D2 | C2; I2; C1 consumer |
| US-05 | Optional independent mood records; skip has no write | C4/C5; I6/I7 |

Ownership follows the team contract: Vishesh owns frontend and system design; Aarohi owns backend development; Akshit owns BME/hardware requirements and document control. C2/C4/C5 assignments to Aarohi remain proposed component-level assignments. No unverified FastAPI, SQLite, BLE, or firmware experience is attributed to Aarohi or Akshit. Scope, deployment access, retention, mood wording, and hardware timing limits need team review.

## 2. Data model, the D1 diagram

Choose a relational SQLite store for C5: session identity, immutable confirmed outcomes, repeatable history order, and optional mood/session linkage benefit from primary keys, foreign keys, indexes, and atomic transactions. A JSON file or browser-only store would require custom cross-record validation and write coordination. SQLite supports this proposed single-host prototype; it is not chosen for many concurrent writers. [S1–S4]

![Figure 1 — D1 data model](D1_Data_Model.png)

### Structural decisions and invariants

| Decision | Reason, cardinality or index | Trace |
| --- | --- | --- |
| Participant is an entity | A pseudonymous identity links repeated sessions/check-ins without copying names or demographics. One Participant has 0..* Sessions and 0..* Responses; each belongs to exactly one Participant. | US-03, US-05; I6 |
| Session is an entity | Each controller-issued UUID identifies a single run, including unresolved runs. It owns start/end, actual duration, confirmation, and reason; sessions are not attributes of a participant. | US-01–US-03; I5 |
| Command is an entity | A stable UUID records request identity and canonical payload for replay/conflict detection. One Command has 0..1 Session before/after Start acceptance; one Session can have 0..* Commands. SessionId is nullable while Start is unconfirmed. | AC-01.1/01.3; I2/I3 |
| MoodQuestion and MoodResponse are entities | Immutable question wording preserves interpretation across prompt changes. One Question has 0..* Responses; each Response has exactly one Question. A response may link to 0..1 Session; one Session has 0..* Responses. No many-to-many run ownership is needed. | US-05; I6 |
| Primary-key indexes | UUID PKs provide indexed command/session/response lookup and duplicate prevention. DeviceId is an attribute because device inventory is outside these components. No duplicate PK index is added. | I2/I5/I7 |
| History index | Partial index (participantId, startedAtMs DESC, sessionId DESC) WHERE confirmed=1 serves newest-first confirmed history with deterministic ties and keyset pagination. Explicit start/end support time-range review. | US-03; AC-02.1 |
| Supporting indexes | Command(sessionId); MoodResponse(sessionId); MoodResponse(questionId); MoodResponse(participantId, recordedAtMs DESC, responseId DESC). They support linked review and FK checks without scanning all records. | I6/I7 |
| Single run guard | A C2 per-device lock serializes state changes. A partial UNIQUE Session(deviceId) WHERE confirmed=0 permits at most one bound unresolved run; it does not replace device-side readiness checks. An unbound pending Start is guarded by Command/device coordination. | US-01; AC-01.1 |
| Optional mood boundary | Proposed text answer length 1–500 characters; no clinical scale is invented. Prompt must be approved/enabled before submission. Skip creates no response and has no API call. A linked response must belong to the same participant as its session. | US-05 |
| Time and final outcome | UTC timestamps are millisecond-aligned RFC 3339 on HTTP, epoch ms in storage. Actual duration comes from controller elapsed time, not wall-clock subtraction. confirmed=0 implies outcome/end/duration are null; confirmed=1 requires all three plus start. reason is nullable; absent means Reason unavailable. | AC-01.2; US-03 |

Enable PRAGMA foreign_keys=ON on every connection. Use parameterized SQL and explicit transactions. Apply a database trigger to reject cross-participant mood/session links, and a trigger to prevent changes to an already confirmed outcome, start/end, duration, participant, or reason. Keep confirmed records immutable; contradictory device evidence is a conflict for review, not an overwrite. Retention/deletion is a separate D2 policy; no automatic cascading deletion is proposed. [S2–S4]

Session also stores reason:string|null, startedAt quality, and lastEventSeq; Command stores its last response and dispatch state. These are behavior fields described here but omitted from the compact sketch where appropriate. Reconnect evidence uses controllerBootId and eventSeq at the gateway boundary. Sequence numbers are compared only within the same boot and session. Across a reboot, unresolved sessions require authoritative archived outcomes; a ready device alone cannot finalize a previous run.

## 3. Core algorithms

### A1 — Correlated command dispatch and authoritative state reconciliation (C2)

1. What it is / problem solved. Gate Start on fresh controller readiness; correlate pending requests and device responses; expose confirmed session phases/outcomes. This prevents duplicate starts, incorrect completion inferred from a timer, and loss of an accessible Stop path. Trace: US-01/US-02, AC-01.1–01.3, I2/I3/I5. Physical stimulation control remains in C6, whose algorithm is deferred to D2.

2. Inputs / outputs with exact types. Input CommandRequest={commandId:UUID, deviceId:string[1..64], action:enum(start,stop), participantId:UUID|null, sessionId:UUID|null}; participantId is required only for Start, sessionId only for Stop. Input DeviceSnapshot={deviceId:string, controllerBootId:UUID, eventSeq:uint64, ready:bool, sessionId:UUID|null, phase:Phase|null, remainingSec:uint16[0..1260]|null, outcome:Outcome|null, startedAt:UTC|null, endedAt:UTC|null, actualDurationSec:uint32|null, reason:string[1..256]|null}; receivedAtMono is local monotonic seconds, with no assumption of clock synchronization. Output CommandResult and StatusResponse are exactly defined in section 5; confirmed evidence is passed to A2.

3. Expected complexity / realistic size. Proposed planning load, not a measured deployment: one device, N=1,000 sessions and C≤5,000 commands, about one status snapshot/second (1,260 per run). In-memory reconciliation is O(1) per bounded snapshot, O(D) state for D devices; durable command lookup/write is O(log C). At 100×, N=100,000 and C≤500,000, log2 C grows from about 12.3 to 18.9. Full history is never scanned in this path. Storage and link latency dominate; no hard real-time claim or benchmark is made. Disk work runs off the async BLE/event loop and Stop does not await history/mood saves.

4. Why this algorithm / implementation procedure. Serialize commands for each device with an asyncio lock. Validate strict types. For a known commandId, return its last result if the canonical request matches, or 409 ID_REUSE if it differs; never dispatch it again. Before a new Start, request a fresh controller snapshot, require ready=true, no reported active session, and no unresolved command/run. Under the short lock reserve the new commandId and request; release the lock before persisting the pending journal entry. Reacquire briefly to check that the reservation and device state still match, then mark dispatch ownership and release before sending once through C3. A failed journal write cancels the reservation without sending. Neither storage nor BLE waits hold the lock, so a pending acknowledgement cannot block Stop. For Stop, require the current matching session; record best effort and dispatch independently of record-store availability. Mark pending until an action-specific controller acknowledgement arrives. The Start acknowledgement binds participantId and controller sessionId. Accept new phase snapshots only from the configured device and the matching boot/session with increasing eventSeq; reject contradictory final evidence. A2 alone commits outcomes. On disconnect, expiry, or uncertain dispatch, expose unknown; never infer stop/completion. On reconnect, query active state and archived outcome/command evidence; do not automatically replay Start. After process restart, restore pending commands as unknown and reconcile before permitting another Start. Device-side deduplication across reconnections is an explicit C6 dependency; database deduplication alone does not guarantee exactly-once physical execution.

Alternative: optimistic local state plus a countdown is simpler but violates AC-01.2; retrying Start with new IDs risks duplicate physical actions. A table-driven state reducer with stable identifiers is small and testable. A Stop timeout is never presented as a confirmed stop. If the backend crashes after dispatch and the controller has no retained evidence, retain unknown rather than guessing.

5. Edge cases. Empty/no snapshot: Start unavailable; Stop may still be dispatched for the last known bound session if a link exists. Duplicate request: same response, no resend; mismatched duplicate: conflict. Same eventSeq with identical content: ignore; same sequence with conflicting content: protocol error, unknown. Lower sequence: ignore within the same boot/session; boot change: query persisted outcomes, no cross-boot comparison. Missing acknowledgement: unknown after the proposed command window. A controller-completed event wins only when authoritative and valid, even if Stop is pending. A new unexpected session is surfaced for reconciliation, never silently assigned to the selected participant. Storage failure blocks a new Start journal write, but not a bound Stop dispatch; return persistencePending=true and attempt later reconciliation.

### A2 — Atomic confirmed-outcome commit and indexed history retrieval (C4/C5)

1. What it is / problem solved. Store one confirmed outcome per controller session UUID, preserving reason and actual duration; return stable newest-first pages. This prevents duplicate terminal records and fabricated history after a communication or disk failure. Trace: US-03, AC-01.2, AC-02.1/02.2, I5/I6/I7.

2. Inputs / outputs. Internal commitOutcome accepts FinalEvidence={sessionId:UUID, participantId:UUID, deviceId:string[1..64], outcome:Outcome, startedAt:UTC, endedAt:UTC, actualDurationSec:uint32[0..1260], reason:string[1..256]|null, controllerBootId:UUID, eventSeq:uint64}. The registered C3 adapter supplies evidence; this is not a public client endpoint. Output CommitResult={sessionId:UUID, saved:bool, duplicate:bool}; failures have code INVALID_EVIDENCE, OUTCOME_CONFLICT, or STORE_UNAVAILABLE. History input: participantId:UUID; limit:int[1..100], default 25; optional pair beforeStartedAt:UTC and beforeSessionId:UUID. Output: HistoryResponse, defined in section 5.

3. Expected complexity. With N sessions, the fixed number of indexed lookups and writes costs O(log N), aside from disk commit. History returns k≤100 rows using the partial ordered index; conservatively O(log N + k log N) for index lookup plus row fetches, O(k) result memory. At N=1,000 and 100,000, log2 N is about 10 and 16.6; a k=25 page requires bounded work at either size. A scan-and-sort alternative costs O(N log N) and returns needless data. Query-plan and latency verification on the actual machine are required before optimization; these are asymptotic estimates. [S3]

4. Why this algorithm / implementation procedure. Strictly validate terminal evidence, including known participant binding, allowed outcome, duration bound, and timestamp order. Use one short BEGIN IMMEDIATE transaction. Select by sessionId: if an already confirmed row matches all immutable outcome fields, commit no changes and return duplicate=true; if it differs, roll back with OUTCOME_CONFLICT. Otherwise insert/update the bound unresolved session, setting final timestamps, duration, outcome, reason, and confirmed=true atomically. Commit before saved=true. On disk/busy failure, roll back and report unsaved; retain unresolved state and retry only the idempotent record commit after evidence reconciliation. Read history WHERE participantId=? AND confirmed=1; for continuation add (startedAtMs,sessionId)<(cursorTime,cursorId), ORDER BY startedAtMs DESC, sessionId DESC, LIMIT limit+1. Return at most limit and next cursor only if the extra row exists. Reuse SQL ordering; do not write a custom sorting algorithm. [S2–S3]

5. Edge cases. No rows is 200 with items=[]; a failed query is 503 and never empty history. Duplicate terminal evidence returns saved=true, duplicate=true without another row. Conflicting evidence is 409 internally and leaves the original intact. Equal timestamps are ordered by canonical lowercase UUID text as the second key. Null reason is displayed as unavailable. Invalid duration/end-before-start is INVALID_EVIDENCE; clock discontinuity is flagged rather than silently rewritten. Unknown controller state creates no confirmed outcome. Concurrent commits are serialized by SQLite; lock failure returns STORE_UNAVAILABLE. A new row inserted during pagination may appear on refresh, but existing equal-time rows are not duplicated by the keyset boundary. Orphan IDs and cross-participant mood links are rejected.

## 4. Build-versus-reuse decisions

All reused packages are candidates for the proposed implementation. Official project documentation/licenses were checked on October 6, 2026; no exact deployment version or measured latency is claimed. Pin tested versions in lockfiles, preserve required notices, and inspect transitive dependency licenses before distribution. Team-written code uses the repository license, which is not established here.

| Significant piece | Build / reuse; library | License | Maturity, performance, and fit / reason |
| --- | --- | --- | --- |
| State reducer, correlation, reconnect policy | Build in C2 | Team repository license TBD | Project-specific behavior; constant bounded state processing; simulators must verify unknown/final rules. |
| Outcome reconciliation and schema rules | Build in C4/C5 | Team repository license TBD | Custom controller evidence binding and invariants; reuse database atomicity rather than emulate it. |
| HTTP routing / generated API schema | Reuse FastAPI + Uvicorn | MIT / BSD-3-Clause | Documented ASGI stack; async request handling fits BLE gateway integration; benchmark locally, not as a hard-real-time runtime. [S5,S8] |
| Strict types / ISO date parsing | Reuse Pydantic; Python datetime | MIT / PSF License Agreement | Documented validators and standard timezone/date facilities avoid bespoke parsers; bounded payloads. Reject numeric strings for numeric fields. [S6,S9] |
| Transactions, indexes, sorting | Reuse SQLite through Python sqlite3 | SQLite public domain; Python PSF | Established transactional embedded engine and standard driver; one writer is sufficient, writes kept short; no separate paid service. [S1–S4,S9] |
| Locks, monotonic time, UUID IDs | Reuse Python asyncio, time, uuid | PSF License Agreement | Standard runtime primitives; reuse synchronization and clocks instead of writing scheduling/date logic; device deadlines remain separate. [S9] |
| Frontend rendering / toolchain (C1 integration) | Reuse React, TypeScript, Vite | MIT / Apache-2.0 / MIT | Documented ecosystems; matches Vishesh’s React work, adds typed contracts; responsive status views with no stimulation timer authority. [S10–S12] |
| BLE OS integration (C3 integration) | Reuse Bleak | MIT | Documented desktop backends and GATT notifications; suitable for native laptop gateway. macOS/Windows/Linux permissions and reconnect behavior need hardware tests. [S13] |
| Embedded SDK (C6 dependency) | Reuse ESP-IDF candidate | Apache-2.0; bundled component notices vary | Vendor documentation and BLE stack avoid custom radio implementation; SDK alone does not establish safety. Exact ESP32 variant and output circuitry deferred. [S14–S15] |
| Authentication / remote access | Deferred; reuse established provider or auth middleware in D2 | Selected provider/package license TBD | Local single-operator loopback baseline has no user accounts; no custom credential or token system. LAN/mobile access requires a defined HTTPS/auth/access plan before exposure. |

Rejected candidates: cloud database and PostgreSQL add deployment/admin overhead for this one-host workload; browser Web Bluetooth would make browser/device support a dependency of the UI; microservices add unnecessary network boundaries. These are design tradeoffs, not claims that those technologies are immature. Proposed libraries fit the workload, but none has been tested against the project’s unconfirmed electrical reaction-time requirements.

## 5. API contract

Boundary: C1→C2 over D0 I2, C1→C4 over I6, C2→C4 over I5, and C4→C5 over I7. All HTTP bodies are UTF-8 JSON with application/json, except the SSE stream (text/event-stream). URLs start /api/v1. Reject unknown request fields. IDs are canonical lowercase UUID strings; deviceId is a configured opaque string of 1–64 characters. Required fields must be present; nullable fields are always emitted explicitly. UTC means RFC 3339 YYYY-MM-DDTHH:mm:ss.sssZ, millisecond aligned, from 1970-01-01T00:00:00.000Z through 9999-12-31T23:59:59.999Z. Reject impossible dates and require end >= start for final evidence. uint64 values crossing JSON are decimal strings (0..18446744073709551615), avoiding JavaScript precision loss.

Enum definitions: Phase=ramp_up|active|ramp_down; Outcome=completed|participant_stopped|interrupted; ViewState=not_ready|ready|pending|ramp_up|active|ramp_down|stopping|unknown|completed|participant_stopped|interrupted; CommandState=pending|accepted|rejected|unknown. pending/stopping/unknown are software view states, not physical stimulation phases. A device action acknowledgement is not a terminal outcome.

### Exact reusable response shapes

```text
CommandResult = {
  "commandId": UUID, "commandState": CommandState,
  "sessionId": UUID | null, "persistencePending": boolean,
  "error": {"code": string, "message": string} | null
}
StatusResponse = {
  "deviceId": string, "linkState": "connected" | "disconnected" | "stale",
  "viewState": ViewState, "ready": boolean, "sessionId": UUID | null,
  "phase": Phase | null, "remainingSec": integer[0..1260] | null,
  "outcome": Outcome | null, "reason": string[1..256] | null,
  "receivedAt": UTC | null, "fresh": boolean, "persistencePending": boolean
}
SessionSummary = {
  "sessionId": UUID, "participantId": UUID, "deviceId": string,
  "startedAt": UTC, "endedAt": UTC, "actualDurationSec": integer[0..1260],
  "outcome": Outcome, "reason": string[1..256] | null, "confirmed": true
}
HistoryResponse = {
  "items": SessionSummary[],
  "next": {"beforeStartedAt": UTC, "beforeSessionId": UUID} | null
}
MoodResponseResult = {
  "responseId": UUID, "participantId": UUID, "sessionId": UUID | null,
  "questionId": UUID, "answer": string[1..500], "recordedAt": UTC,
  "saved": true, "duplicate": boolean
}
ErrorResponse = {
  "error": {"code": string, "message": string,
            "fields": {"field": string, "issue": string}[]}
}
```

FastAPI validation errors are normalized to ErrorResponse; do not expose stack traces or participant answers. Unknown live status is a 200 StatusResponse with ready=false, phase/remainingSec/outcome=null and fresh=false, not a fabricated final result. A known historical outcome is available separately through SessionSummary.

### Endpoints: inputs, outputs, and errors

| Endpoint / interface | Inputs: type, requirement, bounds | Success | Error code / when |
| --- | --- | --- | --- |
| POST /devices/{deviceId}/commands (I2) | deviceId required path string[1..64]. Start body: commandId UUID, action="start", participantId UUID, all required; sessionId omitted. Stop body: commandId UUID, action="stop", sessionId UUID, all required; participantId omitted. No intensity/mode field. | 202 CommandResult pending/unknown. Exact replay returns 200 for resolved result or 202 while unresolved. Accepted means controller acknowledged; it does not mean completed. | 422 INVALID_INPUT; 404 DEVICE_NOT_FOUND/PARTICIPANT_NOT_FOUND/SESSION_NOT_FOUND; 409 ID_REUSE/NOT_READY/SESSION_MISMATCH/UNRESOLVED_SESSION. 503 STORE_UNAVAILABLE before new Start dispatch; 503 DEVICE_UNAVAILABLE if definitely not sent. If dispatch may have occurred, 202 unknown; poll, do not create a new Start ID. |
| GET /commands/{commandId} (I2) | commandId required path UUID; no body. | 200 CommandResult; includes latest correlated acknowledgement. Unknown remains explicit. | 422 INVALID_INPUT; 404 COMMAND_NOT_FOUND; 503 STORE_UNAVAILABLE if no in-memory or persisted result can be read. |
| GET /devices/{deviceId}/status (I2) | deviceId required path string[1..64]; no body. | 200 StatusResponse; snapshot may report unknown. | 422 INVALID_INPUT; 404 DEVICE_NOT_FOUND; 503 SERVICE_UNAVAILABLE if coordinator itself cannot respond. Link loss is represented in 200 status, not completed. |
| GET /devices/{deviceId}/events (I2) | deviceId required path string[1..64]; Last-Event-ID optional UUID stream epoch plus decimal revision, max 64 chars. | 200 SSE: event="status", id="epochUUID:revision", data=StatusResponse JSON. Immediately send full current snapshot; no replay guarantee. Comments heartbeat only; consumers use freshness. | Before headers: 422/404/503 as above. After opening, connection loss closes stream; C1 enters unknown and fetches full status on reconnect. Never replay Start on SSE reconnection. |
| GET /participants/{participantId}/sessions (I6) | participantId required UUID. limit optional int[1..100], default 25. beforeStartedAt optional UTC; beforeSessionId optional UUID; supply both or neither. | 200 HistoryResponse; confirmed rows only, newest first; [] is successful empty history. | 422 INVALID_INPUT/INCOMPLETE_CURSOR; 404 PARTICIPANT_NOT_FOUND; 503 STORE_UNAVAILABLE (never return empty success for failed read). |
| POST /participants/{participantId}/mood-responses (I6) | participantId required UUID. body responseId UUID, questionId UUID, answer string[1..500] after trimming, recordedAt UTC all required; sessionId optional UUID or null. No clinical numeric range. | 201 MoodResponseResult only after commit; exact duplicate 200 duplicate=true. Skip sends no request. | 422 INVALID_INPUT; 404 PARTICIPANT_NOT_FOUND/QUESTION_NOT_FOUND/SESSION_NOT_FOUND; 409 ID_REUSE/QUESTION_DISABLED/PARTICIPANT_MISMATCH; 503 STORE_UNAVAILABLE. Retry same responseId after failure. |

Local scope: participant IDs must already be provisioned by the supervised operator; provisioning UI and remote identity are D2 work. The API serves only the local operator in this baseline. Do not infer authorization from a pseudonymous UUID. A future authenticated deployment adds 401 AUTH_REQUIRED and 403 FORBIDDEN via reused middleware; those are not claimed implemented by this D1.

### Internal methods and timeout semantics

| Method | Inputs / required bounds | Output | Errors / caller behavior |
| --- | --- | --- | --- |
| C4.commitOutcome(evidence) — I5 | All FinalEvidence fields in A2 required; reason nullable. Trusted C3 evidence and existing participant/session binding required. UUID IDs; duration integer 0..1260 seconds. | CommitResult={sessionId:UUID,saved:true,duplicate:bool}. | INVALID_EVIDENCE → reject; OUTCOME_CONFLICT → preserve old row/review; STORE_UNAVAILABLE → saved=false at C2, reconcile/retry commit. No public client may invoke it. |
| C5.upsertSession(record) — I7 | Validated session record; stable sessionId UUID; final field invariant in section 2; parameterized transaction only. | StoreResult={key:UUID,committed:true}. | FK_VIOLATION/IMMUTABLE_OUTCOME/STORE_UNAVAILABLE; C4 maps to domain errors, acknowledges only commit. |
| C5.listConfirmedHistory(query) — I7 | participantId UUID; limit 1..100; nullable matched cursor pair as above. | StoreHistory={rows:SessionSummary[],next:cursor / null}. | INVALID_CURSOR or STORE_UNAVAILABLE; C4 maps 422/503; never substitute []. |

Proposed software defaults for simulator/bench validation: status expected every 1 s; live status stale after 3 s with no validated snapshot; command acknowledgement window 2 s; DB busy wait bounded at 250 ms. These are engineering targets, not DHF or electrical safety limits. Freshness uses a local monotonic clock and is rechecked at Start; a fresh response still requires C6 readiness validation at execution. Stop can target a bound session even while status is stale if C3 still has a usable link. Neither DB busy waits nor acknowledgement waits hold the per-device dispatch lock. If command delivery is uncertain, return unknown; reconnection queries status and command outcome with stable IDs. Missing archived firmware evidence leaves a run unresolved.

### Example request and response

```http
POST /api/v1/devices/znerv-prototype-01/commands
Content-Type: application/json

{
  "commandId": "2bd38b3b-9b9b-4cf9-80b5-20d130e37e28",
  "action": "start",
  "participantId": "8f7e152b-3627-4ec0-961b-4d33e877b853"
}

HTTP/1.1 202 Accepted
Content-Type: application/json

{
  "commandId": "2bd38b3b-9b9b-4cf9-80b5-20d130e37e28",
  "commandState": "pending",
  "sessionId": null,
  "persistencePending": false,
  "error": null
}
```

A 202 response means the software request is pending, not that stimulation started. C1 polls the command or consumes status events until controller acknowledgement supplies a sessionId and phase. A confirmed stop or completion additionally requires a terminal controller event.

Versioning: HTTP routes and their schemas are versioned by /api/v1; internal evidence messages carry protocolVersion=1 and database migrations carry schema_version. Removing/renaming fields, adding required inputs, changing units/types, narrowing allowed values, or changing command/outcome semantics is breaking and requires v2 plus an explicit migration; additive optional fields may remain v1. Unknown enum values are not silently mapped to completed. I4 BLE framing, GATT UUIDs, reassembly, device-side deduplication, and archived outcome retrieval are C3/C6 D2 work; the extra boot/sequence fields here are requirements on that boundary.

## 6. Technology choices with justification

### Database — SQLite via Python sqlite3 (proposed)

Team skill fit: Vishesh has SQL experience, while Aarohi’s backend responsibility is established but her SQLite experience is unconfirmed; the team should learn transactions, constraints, and query plans through a small fixture-backed spike. Licensing: SQLite is public domain and Python’s driver follows the PSF License Agreement. Community support: official long-running documentation covers transactions, indexes, and foreign keys. Performance: short transactions and a confirmed-history index fit one local writer and 1,000 records, with a 100,000-record planning check; actual latency must be measured. Cost and hosting: a local file needs no paid database or server, preserving the $750 hardware-focused budget. PostgreSQL was passed over because multi-host concurrency is not yet required; JSON files were passed over because atomic relationships/idempotence would become custom code. [S1–S4,S9]

### Backend — Python, FastAPI, Pydantic, Uvicorn (proposed)

Team skill fit: Vishesh has Python work experience; Aarohi owns backend development but no prior FastAPI proficiency is assumed, so typed models and a controller simulator are the first learning tasks. Licensing: Python uses the PSF License Agreement, FastAPI/Pydantic MIT, and Uvicorn BSD-3-Clause, with dependency notices reviewed at pinning. Community support: official docs and maintained repositories provide routing, validation, and ASGI examples. Performance: async I/O handles BLE and status streams; database calls run off the event loop, and the backend is not a hard-real-time controller. Cost and hosting: one native laptop process needs no recurring cloud fee. Express/Node was passed over for this draft because Python aligns with known experience and the proposed Bleak gateway; this does not establish Aarohi’s preference and must be reviewed with her. [S5–S9,S13]

### Frontend — React, TypeScript, Vite (proposed C1 integration choice)

Team skill fit: Vishesh’s React/frontend experience directly supports responsive session, history, and optional check-in views; TypeScript adoption is a learning step, not an established team credential. Licensing: React and Vite use MIT; TypeScript uses Apache-2.0. Community support: official React/TypeScript documentation and the Vite project provide examples and tooling. Performance: bounded status events and paginated history avoid rendering every record; semantic HTML and accessible labels remain implementation obligations rather than framework guarantees. Cost and hosting: compile static assets and serve them from the local backend at no service subscription cost. A native SwiftUI-only client was passed over because it would not provide the same desktop/web platform reach; a larger full-stack frontend framework adds no demonstrated benefit for these views. This paragraph selects tools only; detailed C1 design and accessibility verification are D2 work. [S10–S12]

### Messaging / hardware — native Bleak gateway and ESP32/ESP-IDF candidate

Team skill fit: Vishesh has programming and prototype connection-test exposure; no teammate’s BLE or ESP-IDF proficiency is established, so Akshit and the CS team need a bench spike for discovery, permissions, notifications, reconnects, and command correlation. Licensing: Bleak is MIT; ESP-IDF’s main license is Apache-2.0, with bundled component notices checked separately; board purchase terms are separate from software licenses. Community support: Bleak documents supported desktop OS backends and Espressif provides BLE SDK guidance. Performance: the native gateway keeps browser compatibility out of the radio path; the embedded controller owns the 21-minute timing and safety behavior, but neither SDK nor BLE establishes a verified reaction-time guarantee. Cost and hosting: the gateway runs on the existing laptop, while the specific board/BOM must fit the $750 budget; no exact board price is asserted. Browser Web Bluetooth and Wi-Fi/cloud control were passed over because device support and network dependencies add uncertainty. ESP32 remains a candidate, not a confirmed hardware selection; firmware, framing, boot recovery, and electrical limits are D2 decisions. [S13–S15]

### Hosting — one native local gateway/backend plus static frontend (proposed)

Team skill fit: Vishesh has deployment/CI experience, while the team must learn native process startup, database backup, and BLE OS permissions; Aarohi’s hosting experience is not presumed. Licensing: this baseline reuses the already listed Python/ASGI/frontend licenses and the operator’s existing OS; it requires no proprietary hosted service. Community support: Python/SQLite/ASGI documentation supplies local operation guidance, and OS-specific BLE issues use Bleak’s documentation. Performance: frontend and backend use the same laptop, avoiding a cloud round trip; only one backend instance owns the BLE device, and storage calls must not block the command loop. Cost and hosting: loopback-only native deployment uses existing hardware without recurring fees; physical access and operating-system file permissions protect the local prototype records, but this is not a complete multi-user access design. Cloud/serverless hosting was passed over because a remote function cannot directly own this local BLE link and would add complexity. Responsive mobile layouts can be designed now; actual phone access to the laptop needs a D2 HTTPS/authentication/network plan and is not claimed available in this baseline. Docker is optional for simulator tests, not the chosen production BLE runtime because native Bluetooth passthrough varies. [S8–S9,S13]

### Learning evidence and remaining D2 decisions

Planned learning evidence (not completed tests): Aarohi creates a typed endpoint and transaction fixture; Vishesh consumes simulated pending/unknown/final status with keyboard/screen-reader feedback; the team performs a BLE bench reconnect experiment led with Akshit. Record actual versions, elapsed query timings, failure results, and rationale in the repository. Before baseline approval, confirm Aarohi’s preferred backend stack, component ownership, approved mood prompt/retention/access, mobile deployment needs, firmware outcome retention, monotonic clock behavior, and DHF fault/timing requirements. These checks tie proposed technology choices to SO 7 learning without inventing completed work.

### Source notes (official technical references checked October 6, 2026)

[S1] SQLite copyright / public domain — https://www.sqlite.org/copyright.html

[S2] SQLite transactions / one simultaneous writer — https://www.sqlite.org/lang_transaction.html

[S3] SQLite query planning / ordered indexes — https://www.sqlite.org/queryplanner.html

[S4] SQLite foreign key support — https://www.sqlite.org/foreignkeys.html

[S5] FastAPI documentation / MIT — https://fastapi.tiangolo.com/

[S6] Pydantic project / MIT — https://github.com/pydantic/pydantic

[S7] Python sqlite3 / parameterized queries and transactions — https://docs.python.org/3/library/sqlite3.html

[S8] Uvicorn license — https://github.com/Kludex/uvicorn/blob/main/pyproject.toml

[S9] Python history and license — https://docs.python.org/3/license.html

[S10] React project / MIT and TypeScript usage — https://github.com/facebook/react

[S11] TypeScript license — https://github.com/microsoft/TypeScript/blob/main/LICENSE.txt

[S12] Vite license — https://github.com/vitejs/vite/blob/main/LICENSE

[S13] Bleak documentation / OS support / MIT — https://bleak.readthedocs.io/en/latest/

[S14] ESP-IDF license — https://github.com/espressif/esp-idf/blob/master/LICENSE

[S15] ESP-IDF Bluetooth LE overview — https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/overview.html

Project sources: D0_High_Level_Design.md (October 6, 2026), User_Stories.md (September 28, 2026), ZNERV_Technical_Frontend_Flow.md (September 28, 2026), and the September 9 team contract reproduced in ZNERV_Assignment_3.docx. Story/acceptance IDs are existing requirement references, not newly approved DHF numbers. AI assistance disclosure: this is an AI-assisted draft; the team must review, own, and be able to explain the model, algorithm analysis, and technology rationale under the course policy.
