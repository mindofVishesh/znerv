# ZNERV — Technical Specification Document

**Document ID:** ZNERV-TSD  
**Version:** 0.2 — team-review draft (not approved)  
**Prepared:** November 11, 2026  
**Team:** Vishesh Parwani (CS); Aarohi Shah (CS); Akshit Gupte (BME)  
**Test plan cross-reference:** [`Test_Plan.md`](Test_Plan.md), ZNERV-TP v0.1 (53 planned cases).  
**Requirement baseline:** [`Requirements_Document.md`](Requirements_Document.md), **ZNERV-RD v0.1 (2026-11-11)**.  
**Evidence classification:** Architecture/stack below are *planned unless otherwise explicitly noted*. The attached ESP32 `.ino` is a test sketch, not an independently validated stimulation controller.

## 1. Version and change log

| Version | Date | Change | Author |
|---|---|---|---|
| 0.2 | 2026-11-11 | Preserved TC-001–029 and expanded Must requirement matrix cells with TC-030–053 for Assignment 10 plan; no design or requirement changes. | Draft for team review |
| 0.1 | 2026-11-11 | Consolidated the seven-component architecture, proposed contracts, bench safety boundaries, technology justifications and complete traceability to RD v0.1. | Draft prepared for team review |

**Version rule:** Any changed API field, requirement threshold or electrical acceptance criterion requires a reviewed edit to both documents and regression-test mapping.

## 2. Architecture summary and deployment model

ZNERV is a **local engineering prototype** with seven responsibility-separated components. **C1 Accessible Application** (planned React + TypeScript) provides Start/Stop, a controller-correlated timer/phase, clear readiness/fault states, optional mood check-in and session history. **C2 Session Coordination** (planned FastAPI service logic) validates allowed transitions and correlates requests to device events. **C3 Device Communication Gateway** adapts backend commands/status to an ESP32 transport; the final physical link/protocol is not yet frozen. **C4 Session/Mood Records** validates records and captures outcomes; **C5 Persistent Store** (planned SQLite) retains records and audit events. **C6 ESP32 Embedded Controller** owns physical session timing and hardware command sequencing. **C7 Stimulation/Monitoring Assembly** includes planned external AD5693R DAC/I²C reference, analog filtering, current-control circuitry and separate phantom-load instrumentation.

**Nominal flow:** Operator → C1 HTTPS/localhost HTTP UI → C2 API → C3 transport → C6 controller → C7 reference/current-regulation hardware → *phantom only*. Controller events/telemetry return through C3/C2 to C1 and C4/C5. Historical results flow from C5 to C1 through C2. A browser countdown or a command acknowledgement cannot prove physical cessation; actual current and output-off are verified on test equipment. This separation addresses REQ-02, REQ-04–06, REQ-11 and CON-04. 

**Deployment:** proposed browser on a local laptop, local Python service, local SQLite file, bench-connected ESP32, and isolated phantom test fixture. Network remote access is out of scope (CON-02). Component names and edges trace to [`Design_Diagrams/`](Design_Diagrams/) **D0**. Refer there for actual diagrams rather than duplicating drawings. D1/D2 source files were not available for direct comparison during drafting; interface details below are **proposed integration contracts**, not representations of an approved prior D1 specification.

## 3. Component interfaces and data formats

**Cross-boundary conventions.** UTF-8 JSON over HTTP for C1/C2; ISO 8601 UTC timestamps (`...Z`) for persistence; `session_id` is a stable UUID; `command_id` is a unique UUID for idempotent handling and log correlation; elapsed times use integer milliseconds from the controller's monotonic clock. All commands follow `REQUESTED → PENDING → CONFIRMED | REJECTED | UNKNOWN`. `CONFIRMED` means the specified controller event was seen, **not physical current verification** (REQ-11; CON-04). Unknown field values must not be silently defaulted to “safe.”

### 3.1 Boundary inventory

| Boundary | Inputs → outputs | Data/protocol | Error behavior |
|---|---|---|---|
| Operator ↔ C1 | Start/Stop, optional mood; phase, time, errors | Semantic HTML accessible UI / browser | Disable Start on fault/stale status; use text/live status; no optimistic “stopped” |
| C1 ↔ C2 | Start/Stop, status, history, mood | JSON/HTTP REST | Typed 400/401/403/409/503 errors, request IDs; 3 s stale state |
| C2 ↔ C3 | Validated command / controller event | In-process typed objects (proposed) | Timeout becomes UNKNOWN; never convert missing reply to CONFIRMED |
| C3 ↔ C6 | START, STOP, ESTOP, RESET, STATUS / state events | **Bench serial ASCII currently in attached test sketch**; structured framed transport is planned for integration | CRC/sequence/retry contract TBD; disconnect/incomplete lines are UNKNOWN |
| C6 ↔ C7 | Digital I²C DAC code / analog reference and measured electrical outputs | Planned AD5693R I²C, analog feedback, independent scope/current sensing | Default command zero; faults inhibit enable; physical shutdown must be bench-measured |
| C2 ↔ C4 | Session lifecycle and mood updates / validated records | In-process typed objects | Reject invalid transition/duplicate terminal event; log conflict |
| C4 ↔ C5 | Create/read/update session, history, audit | Local parameterized SQLite transactions | Rollback failed transaction; preserve unique terminal outcome |
| C5 → C2 → C1 | Session list and detailed outcome | SQL rows → JSON objects | Return explicit empty set; do not fabricate missing duration or fault reason |

### 3.2 Proposed API endpoints (C1–C2)

| Method / path | Request JSON | Success JSON / status | Error cases |
|---|---|---|---|
| `POST /api/v1/sessions/start` | `{ "command_id":"uuid" }` | `202 {command_id,session_id,command_status:"PENDING"}` | 401/403 not authorized; 409 not IDLE; 503 offline |
| `POST /api/v1/sessions/{id}/stop` | `{ "command_id":"uuid", "reason":"operator" }` | `202 {command_id,command_status:"PENDING"}` | 404 unknown; 409 terminal; 503 link unavailable |
| `POST /api/v1/device/estop` | `{ "command_id":"uuid" }` | `202 {command_id,command_status:"PENDING"}` | 503 inability to reach device; UI must show UNKNOWN and require bench action |
| `POST /api/v1/device/reset` | `{ "command_id":"uuid" }` | `202 {command_id,command_status:"PENDING"}` | 409 reset not allowed; 503 offline |
| `GET /api/v1/device/status` | none | `200 {state,connected,as_of_utc,age_ms,phase_elapsed_ms,command_id,verification}` | 503 no service; stale response must show UNKNOWN |
| `GET /api/v1/sessions` | `?limit=50` | `200 {items:[SessionSummary],next_cursor:null}` | 400 invalid query; 401/403 denial |
| `POST /api/v1/sessions/{id}/mood` | `{ "timepoint":"pre|post", "score":integer }` | `201 {entry_id,session_id,timepoint}` | 400 range invalid; 404 unknown session |

**Note:** URI names, authentication mechanism, physical gateway link and mood scale are **proposed**, not verified against a complete D1 codebase. The optional mood endpoint remains unimplemented until REQ-10 is prioritized and its 1–5 scale is team-approved. The `estop` endpoint is not a replacement for an independently designed hardware shutdown path.

### 3.3 Representative JSON and relational schemas

```json
{
  "session_id": "<uuid>",
  "state": "RAMP_UP",
  "phase_elapsed_ms": 12800,
  "connected": true,
  "as_of_utc": "2026-11-11T20:00:00Z",
  "command_id": "<uuid-or-null>",
  "command_status": "CONFIRMED",
  "verification": "CONTROLLER_REPORTED"
}
```

Accepted controller states: `IDLE`, `SAFETY_CHECK`, `RAMP_UP`, `RUNNING`, `RAMP_DOWN`, `COMPLETE` (planned), `EMERGENCY_STOP`, `FAULT`; gateway-only presentation states: `DISCONNECTED`, `UNKNOWN`. The sketch presently uses `IDLE`, `SAFETY_CHECK`, `RAMP_UP`, `RUNNING`, `RAMP_DOWN`, `EMERGENCY_STOP`, `FAULT`; do not claim `COMPLETE` is in existing firmware.

```sql
CREATE TABLE sessions (
  session_id TEXT PRIMARY KEY,
  started_at_utc TEXT NOT NULL,
  ended_at_utc TEXT,
  actual_duration_ms INTEGER,
  outcome TEXT NOT NULL,
  interruption_reason TEXT,
  controller_last_state TEXT
);
CREATE TABLE command_events (
  command_id TEXT PRIMARY KEY,
  session_id TEXT,
  command_type TEXT NOT NULL,
  command_status TEXT NOT NULL,
  created_at_utc TEXT NOT NULL,
  resolved_at_utc TEXT,
  error_code TEXT
);
CREATE TABLE mood_entries (
  entry_id TEXT PRIMARY KEY,
  session_id TEXT NOT NULL REFERENCES sessions(session_id),
  timepoint TEXT NOT NULL CHECK(timepoint IN ('pre','post')),
  score INTEGER,
  recorded_at_utc TEXT NOT NULL,
  UNIQUE(session_id,timepoint)
);
```

This SQL is a **proposed D1-consolidation schema**, not a claim of deployed tables. Do not infer a physical session ended from HTTP response alone. Handle replayed events idempotently using `command_id`/`session_id`. Preserve absent measured values as null rather than infer them from program length (REQ-08, NFR-05).

### 3.4 Embedded-controller / hardware contract

The accessible `esp32_code.ino` sketch currently accepts **serial newline-delimited** `START`, `STOP`, `ESTOP`, `RESET`, `STATUS`, and writes the **internal DAC on GPIO 25** (`TARGET_DAC=19`, approximate nominal 0.25 V). `RAMP_TIME=30000` ms but `RUN_TIME=20000` ms is explicitly labeled **TEST VERSION**; the intended production value is `1200000` ms. `runSafetyCheck()` currently sets `bool safetyOK = true` as a **placeholder**. It emits serial status text, not a proven machine-parseable acknowledgment protocol. In the sketch `STOP` requests ramp-down (not immediate zero); `ESTOP` writes zero and latches. These are observed **software code paths**, not verified physical outputs.

The planned redesign replaces the unstable internal-DAC source with AD5693R I²C DAC and verified analog filter, regulated-current feedback electronics and independent bench measurement (T01, T09, T13–T15). Before any energized phantom test: confirm actual schematic, compliant supply voltage and load range, start-up behavior, watchdog, independent output disable and electrical current limits. `0.25 V` is a **control/reference voltage concept**; `2.5 mA` is a **nominal target in planning**, not interchangeable units or a measured result. No human-connected use is permitted.

## 4. Technology stack and justification

| Layer | Choice / maturity | Why (trace ID) |
|---|---|---|
| C1 UI | React + TypeScript — **planned** | Componentized accessible session UI; REQ-01, REQ-07–10, NFR-03 |
| C2 web service | Python FastAPI — **planned** | Typed REST endpoints, input validation and command-result contract; REQ-03–06, REQ-11, NFR-01/02 |
| C3 device gateway | Local serial adapter; BLE under earlier discussion, **not frozen** | Separate transport uncertainty from UI; REQ-06/11, CON-04 |
| C4/C5 records | SQLite — **planned** | Local transactional session history without paid infrastructure; REQ-08/09, NFR-05, CON-01 |
| C6 controller | ESP32 Arduino/C++ — **existing test sketch; rewrite planned** | Dedicated monotonic program timing and fault states; REQ-02/05/15, CON-04 |
| C7 reference | AD5693R external DAC, I²C and analog filter — **planned** | Response to measured instability of internal DAC; REQ-14, CON-06 |
| C7 current circuit | LT6015/MOSFET regulator and phantom fixture — **planned/simulated workstream** | Separate regulated current from commanded DAC voltage; REQ-13, CON-02/06 |
| Verification | MockDevice, oscilloscope, current measurement, bench log — **planned** | Repeatable failure injection and independent physical evidence; REQ-13/16, NFR-04 |

## 5. Known constraints and engineering consequences

| Constraint | Forced design decision / exclusion |
|---|---|
| CON-01 — $750 hardware-led budget | Prefer local/free stack; allocate purchase priority to DAC, supply, test fixture, safety components and PCB; no assumption of funded cloud infrastructure. |
| CON-02 — phantom-only use | No human deployment, electrode-connected trials, or medical efficacy claims; use controlled dummy load and review gates. |
| CON-03 — one 21-minute preset | UI has no intensity/mode controls; firmware timing configuration pinned at 30/1200/30 s, excluding explicitly labeled short test builds. |
| CON-04 — controller authority | API and browser display pending/unknown until controller reports; physical output states require separate bench evidence. |
| CON-05 — interdisciplinary academic reviews | CS/BME owners cross-review interface, circuit, risks, versions and test records; preserve deliverable traceability. |
| CON-06 — DAC instability/analog distinction | External DAC and filtering cannot be treated as current regulation; bench-verify reference **and** phantom current independently. |

## 6. Traceability matrix

**Statuses** describe design maturity, not passing tests: `Designed` = specified on paper, `In progress` = existing partial artifact/workstream, `Planned` = not demonstrated. All tests are **proposed Week 10 IDs**, not claims they have been run. D0/D1/D2 pointers are intended repository sections; reconcile against actual files. No blank design components or silently unresolved orphans.

| Req ID | Description | Design Component (D0/D1/D2) | Status | Test Case |
|---|---|---|---|---|
| REQ-01 | Fixed preset UI | D0 C1; D1 C1 controls | Designed | TC-001, TC-030, TC-031 |
| REQ-02 | Controller 30/1200/30 timing | D0 C6; D2 session state machine | In progress | TC-002, TC-032, TC-033 |
| REQ-03 | Start guards | D0 C2/C6; D2 invalid transitions | Designed | TC-003, TC-034, TC-035 |
| REQ-04 | Stop acknowledgment/ramp-down | D0 C1–C3/C6; D2 stop states | Designed | TC-004, TC-036, TC-037 |
| REQ-05 | ESTOP latch | D0 C6/C7; D2 fault path | In progress | TC-005, TC-038, TC-039 |
| REQ-06 | Stale/disconnected handling | D0 C1/C3; D2 disconnect edge case | Designed | TC-006, TC-040, TC-041 |
| REQ-07 | Phase/timer/readiness display | D0 C1/C6; D1 status model | Designed | TC-007 |
| REQ-08 | Dated session records | D0 C4/C5; D1 session schema | Designed | TC-008 |
| REQ-09 | Session history screen | D0 C1/C4; D1 history query | Designed | TC-009 |
| REQ-10 | Optional mood record | D0 C1/C4; D1 mood schema | Planned | TC-010 |
| REQ-11 | Command correlation/explicit results | D0 C2/C3; D1 API; D2 ack failure | Designed | TC-011, TC-042, TC-043 |
| REQ-12 | State transition audit | D0 C4/C6; D1 event model | Designed | TC-012 |
| REQ-13 | Bench verification evidence gate | D0 C7; D2 safety trace | Planned | TC-013, TC-044, TC-045 |
| REQ-14 | Startup zero / reference measurement | D0 C6/C7; D2 startup fault | In progress | TC-014, TC-046, TC-047 |
| REQ-15 | ESTOP/FAULT restart block | D0 C2/C6; D2 reset guards | In progress | TC-015, TC-048, TC-049 |
| REQ-16 | Mock replay for six events | D0 C3; D2 fault scenarios | Planned | TC-016 |
| NFR-01 | API 500 ms p95 at 10 clients | D0 C2; D1 endpoint contract | Planned | TC-017 |
| NFR-02 | Authorized-only commands | D0 C2/C3; D2 auth rejection | Planned | TC-018, TC-050, TC-051 |
| NFR-03 | WCAG, keyboard, 320 px | D0 C1; D2 accessibility cases | Designed | TC-019 |
| NFR-04 | No false confirmation in 50 timeouts | D0 C2/C3; D2 timeout handling | Designed | TC-020, TC-052, TC-053 |
| NFR-05 | No duplicate terminal record in 100 restarts | D0 C4/C5; D1 transaction model | Designed | TC-021 |
| NFR-06 | Display status within 1 s | D0 C1/C3; D2 UI-state sync | Planned | TC-022 |
| NFR-07 | 30-event audit completeness | D0 C4/C6; D1 event model | Planned | TC-023 |
| CON-01 | $750 budget | D0 deployment; D1 technology selection | Designed | TC-024 |
| CON-02 | Phantom-only scope | D0 C7; D2 safety gate | Designed | TC-025 |
| CON-03 | Fixed 21-min preset | D0 C1/C6; D2 timing cases | Designed | TC-026 |
| CON-04 | Device authority | D0 C2/C3/C6; D2 ack policy | Designed | TC-027 |
| CON-05 | CS/BME review obligations | D0 owner mapping; D2 review trace | Planned | TC-028 |
| CON-06 | External DAC vs current validation | D0 C6/C7; D1 reference circuit | In progress | TC-029 |

**No unresolved ORPHANED rows are deliberately suppressed:** every row has a *proposed design assignment*, but the actual D1/D2 repository contents have not been inspected, so the team must verify those named design elements exist and mark any absent elements `ORPHANED` during repository reconciliation. A document drafted without the original D1/D2 cannot truthfully claim complete source-level traceability.

## 7. Advisor review record

| Field | Current record |
|---|---|
| Date | **Not provided / unconfirmed** |
| Attendees | **Not provided / unconfirmed** |
| Materials for review | RD v0.1; TSD v0.2; traceability matrix; source documents `User_Stories.md`, D0/D1/D2 and planning package |
| Items to discuss | Provisional story mapping; physical stop/fault cutoff; DAC/reference vs current measurement; supply headroom and phantom envelope; software thresholds and authorization mechanism |
| Advisor feedback received | **None recorded in accessible materials** |
| Changes resulting from review | **Pending. No advisor-driven edits claimed.** |
| Follow-up owner | Full ZNERV team; Akshit leads electrical acceptance review, Aarohi API/firmware, Vishesh UI/accessibility/traceability |

**Revision after review:** Enter actual meeting date and feedback, specify each changed REQ/NFR/CON, version both documents and update applicable Week 10 test cases. An earlier Oct 16 TDR1 presentation or Oct 28 pending design review is **not** evidence that an Assignment 9 draft received advisor approval.

## 8. Repository integration checklist

Commit this source as `Technical_Specification.md` beside `Requirements_Document.md` and `User_Stories.md`; retain D0/D1/D2 under `Design_Diagrams/`. Add both new filenames to **README section 3** (suggested snippet below), and submit individual PDFs. Do not claim commits or README edits were performed if the repository was not available.

```md
- [Requirements Document](Requirements_Document.md) — ZNERV-RD v0.1
- [Technical Specification](Technical_Specification.md) — ZNERV-TSD v0.2 (traces to RD v0.1)
```

**Test ID change control:** Added TC-030–053 for extra Must acceptance cases; existing TC-001–029 remain stable. All new cases are Not Run and subject to team review.

**Sources consulted:** local ZNERV `Tasklist.md`, `ZNERV_Assignments_5_6_Submission.pdf` (October 28 baseline), attached `esp32_code.ino`, and project-established design scope. The unrelated VerteTrain DHF was **not** used as a source of ZNERV requirements.
