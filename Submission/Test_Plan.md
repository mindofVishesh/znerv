# ZNERV — Test and Validation Plan Draft

**File:** `Test_Plan.md`  
**Document ID:** ZNERV-TP | **Version:** 0.1 (team-review draft) | **Prepared:** November 11, 2026  
**Team:** Vishesh Parwani (CS, frontend/QA integration); Aarohi Shah (CS, backend/firmware); Akshit Gupte (BME, circuit/bench safety)  
**Baseline:** [`Requirements_Document.md`](Requirements_Document.md) **ZNERV-RD v0.1** and [`Technical_Specification.md`](Technical_Specification.md) **ZNERV-TSD v0.2** (test-reference update).  
**Execution status:** **ALL CASES NOT RUN**. These are candidate acceptance tests for team/advisor review, not evidence of completed verification. The original D1/D2 source files and exact user-story IDs were not available for reconciliation; do not sign off the plan until mappings and circuit limits are approved.

| Version | Date | Change | Author |
|---|---|---|---|
| 0.1 | 2026-11-11 | Drafted 53 planned tests against all 29 Week 9 IDs; preserved TC-001–029 and added TC-030–053; proposed thresholds and review gates. | Draft for full team approval |

## 1. Scope of this test cycle

**Included:** REQ-01–16; NFR-01–07; CON-01–06 across **C1 Accessible Application**, **C2 Session Coordination**, **C3 Device Communication Gateway**, **C4 Session/Mood Records**, **C5 Persistent Store**, **C6 ESP32 Embedded Controller**, **C7 Stimulation/Monitoring Assembly**. REQ-10 (optional mood) is **Could**, covered by one exploratory check but not an MVP release gate. 

**Excluded this cycle:** human-connected stimulation, MDD therapeutic effect and clinical outcomes (**CON-02**); selectable intensity and multiple programs (**CON-03**, Won't); cloud/remote control, diagnostic AI and production regulatory validation (Won't); longitudinal mood/analytics beyond optional REQ-10 (Could); full third-party OS/browser/SQLite/ESP32 silicon vendor qualification (test our integration, not supplier certification); PCB/environmental durability and enclosure wear testing beyond planned bench gates (T16/T17); unapproved physical fault-time/current tolerances (**REQ-05/14** remain *Blocked for acceptance* until Akshit and advisor approve them). The present `esp32_code.ino` uses a 20 s **test** run and placeholder safety logic; it cannot pass REQ-02 production timing or physical fault verification without changes.

**Risk order:** physical no-output/fault gating (R01/R09), uncertain commands (R08), DAC-current distinction (R02/R03), session integrity, then UI/history and optional mood. All electrical tests use isolated **phantom only**; a control acknowledgement is not current-off evidence.

## 2. Verification and validation strategy

**Verification** compares design against RD v0.1: code/UI unit and integration checks (C1–C6), command/error paths and persistence; controller monotonic timing; and independently instrumented DAC/reference/current/zero-output tests on a reviewed phantom (C7). **Validation** checks whether the one-preset interface, status wording, history and evidence presentation satisfy stakeholder tasks: advisor observes scripted bench-only walkthrough and 2–3 non-patient teammate/reviewer usability walkthroughs. Participants never connect to stimulation hardware. Validation feedback is documented separately; it does not establish clinical usability or treatment efficacy. Owners peer-review one another's scripts before CS 5002 execution.

| Pyramid layer | Approx. cases/checks | Coverage emphasis / owner |
|---|---:|---|
| Unit and static | 15 | Timer/state guards, JSON validation, SQLite constraints, UI controls; Aarohi/Vishesh |
| API + mock integration | 19 | ACK/rejection/timeout, stale links, persistence, status rendering; Aarohi/Vishesh |
| Hardware bench/phantom | 10 | Reference, startup zero, load current, ESTOP and evidence gate; Akshit/Aarohi |
| System + validation/reviews | 9 | Full 21-min lifecycle, accessibility, operator tasks, risk gates; full team/advisor |

**Electrical variables/metrics/trials:** independent commanded-reference measurement (V), phantom-current measurement (mA), load resistance/RC model, compliance/headroom, phase durations (s), off-state residual current and time-to-off. Record instrument model, calibration/ID, sampling rate, wiring and test fixture on each run. **Acceptance tolerances and load range are TBD**; the nominal historical 0.25 V / 2.5 mA values are not validated limits. Minimum planned trials: one complete 1260-s run for initial timing, three repeated reference/phantom captures at each approved load condition, and fault challenges before any bench demo sign-off. Trial counts are *planning choices*, subject to review.

## 3. Measurable success criteria

| Metric | Target threshold | Measurement method | Requirement ID |
|---|---|---|---|
| Preset UI | 1 fixed program; 0 selectors | Inspect Ready screen and UI state (TC-001/030/031) | REQ-01 |
| Program nominal timing | 30/1200/30 s; total 1260 s | Controller monotonic event timestamps; full 21-min trial | REQ-02, CON-03 |
| Stale status cutoff | Age >3000 ms means UNKNOWN/DISCONNECTED | Fake clock and gateway packet suppression | REQ-06 |
| Command latency | p95 <=500 ms at 10 clients | 1000 local HTTP status calls, p95 | NFR-01 |
| Unauthorized command rejections | 100% denied; HTTP 401/403 | Unauthenticated, expired and authorized test requests | NFR-02 |
| UI accessibility | 320 px no overflow; keyboard and WCAG AA pass | Manual audit + automated checks, two main screens | NFR-03 |
| False-confirmation tolerance | 0/50 per timeout scenario | Deterministic timeout injection | NFR-04 |
| Persistence integrity | 0 duplicate terminals per 100 restarts | Service restart replay, SQLite unique session_id | NFR-05 |
| Status render latency | >=95/100 <=1 s | Event receipt-to-paint instrumentation | NFR-06 |
| Audit coverage | 30/30 transitions timestamped | Fixture replay vs event log diff | NFR-07 |
| Bench verification gate | Independent current + output-off trace required | Evidence record inspection and instrument links | REQ-13, CON-06 |
| Physical safety thresholds | TBD: current tolerance, compliance range, output-off threshold/time, 0 V tolerance | Independent calibrated bench instruments, load sweep; hold test until signed limits | REQ-05, REQ-14, CON-02 |

**Measurement rule:** Device current, reference voltage and software-reported state are three distinct observations. A metric with **TBD** acceptance limits cannot pass; label dependent tests **Blocked**, not Pass. The user-facing web application is not a medical device validation study.

## 4. Test cases

**Procedure convention:** Start each test from a clean fixture unless otherwise stated; record firmware commit/build configuration, API revision, browser, test seed, UTC time, owner, log/screenshot/scope evidence and defect link. `MockDevice` means a reproducible C3 fixture; `phantom` means reviewed isolated bench circuit only. Numeric timings are measured with a monotonic reference. The first 29 IDs are unchanged from TSD v0.1; TC-030–053 extend Must-coverage. The **Status** column shows execution, not design readiness. All test cases are **Not Run**.

| ID | Description | Steps | Expected Result | Status |
|---|---|---|---|---|
| TC-001 | REQ-01 — C1 (Vishesh) | 1. Reset test environment. 2. Open Ready session UI at 320 px and desktop width; inspect visible controls and program label. 3. Save event/output evidence. | One Start, one Stop, fixed 21:00 program; zero mode/intensity controls. | Not Run |
| TC-002 | REQ-02 — C6 (Aarohi) | 1. Reset instrumented phantom bench. 2. Flash approved production configuration; connect controller event logger; start one complete phantom/mock run; record monotonic phase boundaries. 3. Save event/output evidence. | RAMP_UP 30 s, RUNNING 1200 s, RAMP_DOWN 30 s; total 1260 s; timebase deviation must be separately characterized before approval. | Not Run |
| TC-003 | REQ-03 — C2/C6 (Aarohi) | 1. Reset test environment. 2. Initialize MockDevice IDLE+READY; send one Start with UUID. 3. Save event/output evidence. | One accepted session; transition to RAMP_UP; one correlation ID. | Not Run |
| TC-004 | REQ-04 — C1/C2/C6 (Vishesh/Aarohi) | 1. Reset test environment. 2. Mock RAMP_UP; click Stop; provide deferred device response. 3. Save event/output evidence. | UI shows PENDING until controller event; then RAMP_DOWN, not STOPPED. | Not Run |
| TC-005 | REQ-05 — C6/C7 (Akshit/Aarohi) | 1. Reset instrumented phantom bench. 2. Attach approved isolated phantom and independent current monitor; trigger ESTOP during active run. 3. Save event/output evidence. | Zero command and latched ESTOP recorded; observed physical output-off assessed against advisor-approved cutoff limit (TBD). | Not Run |
| TC-006 | REQ-06 — C1/C3 (Vishesh) | 1. Reset test environment. 2. Feed Ready status at t=0 then suppress all updates; advance deterministic fake clock to 3001 ms. 3. Save event/output evidence. | UI shows UNKNOWN or DISCONNECTED; Start disabled. | Not Run |
| TC-007 | REQ-07 — C1/C6 (Vishesh) | 1. Reset test environment. 2. Inject controller timestamp 83 s, phase RUNNING, Ready=true, fault=null; render display. 3. Save event/output evidence. | Phase RUNNING, remaining in mm:ss, status text Ready; no claim of measured output. | Not Run |
| TC-008 | REQ-08 — C4/C5 (Aarohi) | 1. Reset test environment. 2. Seed one normal and one interrupted session with known UTC times and elapsed values; query DB. 3. Save event/output evidence. | Exactly two records, correct actual durations/outcomes and reason on interrupted row. | Not Run |
| TC-009 | REQ-09 — C1/C4 (Vishesh) | 1. Reset test environment. 2. Seed two dated sessions in reverse insertion order, then clear database; visit history. 3. Save event/output evidence. | Newest first with date/duration/outcome; distinct empty state after clearing. | Not Run |
| TC-010 | REQ-10 — C1/C4 (Vishesh) | 1. Reset test environment. 2. Run once without mood fields and once with pre/post entries; query saved records. 3. Save event/output evidence. | Both runs allowed; only supplied entries stored with respective session IDs. | Not Run |
| TC-011 | REQ-11 — C2/C3 (Aarohi) | 1. Reset test environment. 2. POST valid Start with UUID; simulate acknowledgment and subsequent device confirmation. 3. Save event/output evidence. | Same correlation UUID present in PENDING and CONFIRMED. | Not Run |
| TC-012 | REQ-12 — C4/C6 (Aarohi) | 1. Reset test environment. 2. Replay Start, phase transitions, fault and Stop with known monotonic timestamps; inspect event log. 3. Save event/output evidence. | Each transition, command outcome and explicit fault/stop cause recorded. | Not Run |
| TC-013 | REQ-13 — C7/test records (Akshit) | 1. Reset instrumented phantom bench. 2. Supply complete phantom current trace plus measured zero-output-off trace, instrument IDs and timestamp; request verified marker. 3. Save event/output evidence. | Verified permitted only after evidence links and reviewer checks; physical tolerances remain approval gate. | Not Run |
| TC-014 | REQ-14 — C6/C7 (Aarohi/Akshit) | 1. Reset instrumented phantom bench. 2. With isolated bench load and independent scope, power controller up; capture startup reference. 3. Save event/output evidence. | DAC zero commanded before run enable; measured output matched to reviewed zero tolerance (TBD). | Not Run |
| TC-015 | REQ-15 — C2/C6 (Aarohi) | 1. Reset test environment. 2. Mock active session; latch ESTOP; send Start before reset. 3. Save event/output evidence. | Start rejected; state remains latched. | Not Run |
| TC-016 | REQ-16 — C3 MockDevice (Aarohi) | 1. Reset test environment. 2. Replay fixture cases ready, started, completed, stopped, disconnected and fault. 3. Save event/output evidence. | Exactly six distinguishable deterministic outcomes with documented payloads. | Not Run |
| TC-017 | NFR-01 — C2 (Aarohi) | 1. Reset test environment. 2. Execute 1000 GET /status requests with 10 concurrent local clients after warm-up; compute response p95 excluding hardware. 3. Save event/output evidence. | p95 latency <=500 ms with 10 clients; publish raw timestamps and load script. | Not Run |
| TC-018 | NFR-02 — C2 (Aarohi) | 1. Reset test environment. 2. Without operator credentials POST /sessions/start. 3. Save event/output evidence. | HTTP 401 or 403; zero command forwarded. | Not Run |
| TC-019 | NFR-03 — C1 (Vishesh) | 1. Reset test environment. 2. Open Ready and History at 320 px; inspect horizontal overflow, keyboard traversal, focus, contrast. 3. Save event/output evidence. | Zero horizontal overflow; all actions keyboard operable; WCAG 2.2 AA focus/contrast checks pass. | Not Run |
| TC-020 | NFR-04 — C2/C3 (Aarohi/Vishesh) | 1. Reset test environment. 2. Run deterministic batch of 50 Start timeouts with no device ACK. 3. Save event/output evidence. | 50/50 results PENDING or UNKNOWN; 0 false CONFIRMED. | Not Run |
| TC-021 | NFR-05 — C4/C5 (Aarohi) | 1. Reset test environment. 2. Repeat 100 injected backend restarts during same terminal session replay; query session_id uniqueness. 3. Save event/output evidence. | Zero duplicate terminal records in 100 trials. | Not Run |
| TC-022 | NFR-06 — C1/C3 (Vishesh) | 1. Reset test environment. 2. Emit 100 confirmed phase events with event receipt/render timestamps; calculate success fraction. 3. Save event/output evidence. | At least 95/100 visible status updates within 1.0 s. | Not Run |
| TC-023 | NFR-07 — C4/C6 (Aarohi) | 1. Reset test environment. 2. Replay 30 known Start/Stop/ESTOP/reset/fault transitions; compare expected IDs to audit log. 3. Save event/output evidence. | 30/30 have timestamp and event type; zero missing. | Not Run |
| TC-024 | CON-01 — Procurement (Akshit) | 1. Reset test environment. 2. Sum actual BOM receipts and committed purchase costs by item; compare to approved budget. 3. Save event/output evidence. | Total actual+committed prototype hardware cost <=$750; uncovered items flagged. | Not Run |
| TC-025 | CON-02 — C7/test governance (Akshit) | 1. Reset test environment. 2. Audit bench checklist, load fixture and test artifacts before any current-output test. 3. Save event/output evidence. | All loads are specified isolated phantom fixtures; zero human participants. | Not Run |
| TC-026 | CON-03 — C1/C6 (Vishesh/Aarohi) | 1. Reset test environment. 2. Inspect UI selections and production firmware constants side-by-side. 3. Save event/output evidence. | Only fixed 30/1200/30 s configuration; no intensity/mode controls. | Not Run |
| TC-027 | CON-04 — C2/C3/C6 (Vishesh/Aarohi) | 1. Reset test environment. 2. Hold a Stop controller event while injecting a browser Stop click. 3. Save event/output evidence. | UI stays PENDING/UNKNOWN, never claims physical shutdown from click alone. | Not Run |
| TC-028 | CON-05 — Review log (Full team) | 1. Reset test environment. 2. Open current architecture/API/circuit changes; verify cross-discipline review entries. 3. Save event/output evidence. | Each cross-boundary revision has documented CS and BME review owner/signoff, or flagged pending. | Not Run |
| TC-029 | CON-06 — C6/C7 (Akshit/Aarohi) | 1. Reset instrumented phantom bench. 2. During permitted phantom run, record DAC reference on scope and load current on independent sense instrument. 3. Save event/output evidence. | Two labeled traces with separate units and evidence links; DAC voltage alone not current verification. | Not Run |
| TC-030 | REQ-01 — C1 (Vishesh) | 1. Reset test environment. 2. Tab through every actionable control on Ready screen; inspect settings menus. 3. Save event/output evidence. | Zero reachable intensity, frequency or mode selectors. | Not Run |
| TC-031 | REQ-01 — C1 (Vishesh) | 1. Reset test environment. 2. Load a forged browser query string `?intensity=9&mode=custom`; reload. 3. Save event/output evidence. | Same one fixed program; no new selectors or altered preset. | Not Run |
| TC-032 | REQ-02 — C6 (Aarohi) | 1. Reset test environment. 2. Inspect compiled firmware constants and diagnostic build flag; compare against session log. 3. Save event/output evidence. | Production values 30000/1200000/30000 ms; no 20000-ms demo timing in production image. | Not Run |
| TC-033 | REQ-02 — C6 (Aarohi) | 1. Reset test environment. 2. Run controller with UI browser closed during active phase; reopen and query status. 3. Save event/output evidence. | Controller progresses to correct phase independent of browser clock; 1260 s total nominal. | Not Run |
| TC-034 | REQ-03 — C2/C6 (Aarohi) | 1. Reset test environment. 2. Immediately replay Start in RAMP_UP and RUNNING with fresh IDs. 3. Save event/output evidence. | Both rejected with nonempty reason; no second active session. | Not Run |
| TC-035 | REQ-03 — C2/C6 (Aarohi) | 1. Reset test environment. 2. Inject FAULT then ESTOP latch; send Start in each state. 3. Save event/output evidence. | Both rejected with explicit reason and unchanged output inhibit. | Not Run |
| TC-036 | REQ-04 — C1/C2/C6 (Vishesh/Aarohi) | 1. Reset test environment. 2. Mock RUNNING; send Stop; acknowledge RAMP_DOWN then terminal output-off. 3. Save event/output evidence. | RAMP_DOWN displayed until confirmed terminal event; then STOPPED. | Not Run |
| TC-037 | REQ-04 — C1/C2/C6 (Vishesh/Aarohi) | 1. Reset test environment. 2. Mock RUNNING; send Stop; drop acknowledgment/status. 3. Save event/output evidence. | No false STOPPED; UNKNOWN/disconnected displayed within 3 s. | Not Run |
| TC-038 | REQ-05 — C6/C7 (Akshit/Aarohi) | 1. Reset test environment. 2. Trigger ESTOP during ramp-up on mock controller. 3. Save event/output evidence. | Controller enters ESTOP; Start rejected until explicit reset. | Not Run |
| TC-039 | REQ-05 — C6/C7 (Akshit/Aarohi) | 1. Reset test environment. 2. Inject stop path malfunction/communication loss; capture independent output trace. 3. Save event/output evidence. | Test FAIL/BLOCKED until shutdown is demonstrated; command acknowledgment never treated as current-off proof. | Not Run |
| TC-040 | REQ-06 — C1/C3 (Vishesh) | 1. Reset test environment. 2. Feed normal status at 2.9 s age. 3. Save event/output evidence. | Status not falsely marked stale before 3 s threshold. | Not Run |
| TC-041 | REQ-06 — C1/C3 (Vishesh) | 1. Reset test environment. 2. After stale state, restore valid Ready packet with fresh controller timestamp. 3. Save event/output evidence. | Start only re-enabled after fresh readiness confirmation. | Not Run |
| TC-042 | REQ-11 — C2/C3 (Aarohi) | 1. Reset test environment. 2. POST Stop in rejected state; simulate explicit rejection with reason. 3. Save event/output evidence. | Response REJECTED plus reason and original UUID. | Not Run |
| TC-043 | REQ-11 — C2/C3 (Aarohi) | 1. Reset test environment. 2. Drop response/status after Start; expire configured deadline. 3. Save event/output evidence. | Result UNKNOWN/PENDING with UUID; no fabricated CONFIRMED. | Not Run |
| TC-044 | REQ-13 — C7/test records (Akshit) | 1. Reset test environment. 2. Omit independent current measurement and request verified marker. 3. Save event/output evidence. | Verification denied; missing-measurement reason shown. | Not Run |
| TC-045 | REQ-13 — C7/test records (Akshit) | 1. Reset instrumented phantom bench. 2. Provide only DAC reference voltage or software ACK; request verified marker. 3. Save event/output evidence. | Verification denied; neither proves phantom current or zero-output-off. | Not Run |
| TC-046 | REQ-14 — C6/C7 (Aarohi/Akshit) | 1. Reset test environment. 2. Reset from IDLE on bench; capture measured analog reference and log. 3. Save event/output evidence. | Zero requested and measured value stored with units; no automatic Start. | Not Run |
| TC-047 | REQ-14 — C6/C7 (Aarohi/Akshit) | 1. Reset test environment. 2. Inject reference out-of-tolerance while command is zero. 3. Save event/output evidence. | Recorded failure and run inhibited; not marked verified. | Not Run |
| TC-048 | REQ-15 — C2/C6 (Aarohi) | 1. Reset test environment. 2. Inject FAULT; send reset then fresh Ready with controller acknowledgment; send Start. 3. Save event/output evidence. | Start permitted only after actual reset acknowledgment and Ready. | Not Run |
| TC-049 | REQ-15 — C2/C6 (Aarohi) | 1. Reset test environment. 2. During ESTOP, disconnect gateway; issue reset/Start from UI. 3. Save event/output evidence. | No optimistic reset/STOPPED; Start inhibited while status unknown. | Not Run |
| TC-050 | NFR-02 — C2 (Aarohi) | 1. Reset test environment. 2. Use authenticated configured bench operator and valid Ready state. 3. Save event/output evidence. | Control endpoint authorized; standard state validation still enforced. | Not Run |
| TC-051 | NFR-02 — C2 (Aarohi) | 1. Reset test environment. 2. Use expired/invalid credential for Stop and reset. 3. Save event/output evidence. | HTTP 401/403; unauthorized requests never forwarded. | Not Run |
| TC-052 | NFR-04 — C2/C3 (Aarohi/Vishesh) | 1. Reset test environment. 2. Run 50 Stop timeouts and inspect UI plus API. 3. Save event/output evidence. | 50/50 not falsely CONFIRMED or STOPPED; explicit unknown. | Not Run |
| TC-053 | NFR-04 — C2/C3 (Aarohi/Vishesh) | 1. Reset test environment. 2. Replay delayed stale ACK after client timeout with unmatched command_id. 3. Save event/output evidence. | Zero stale ACKs accepted as confirmation of new command. | Not Run |

## 5. Test environment

| Environment | Reproducible configuration / evidence | Allowed tests |
|---|---|---|
| Development | Team laptop; React + TypeScript dev server, Python/FastAPI, local SQLite, deterministic MockDevice; browser Chrome/Firefox recent stable releases with exact version captured at execution; OS/version recorded from `uname` or system information. Seed fixtures: `ready`, `running`, `stopped`, `fault`, `disconnect`, 2 dated sessions, 30 audit events and 50 timeout events. | Unit and API mocks; no energized circuit |
| Staging | Version-pinned release candidate (Git commit SHA, `package-lock.json` / Python lockfile); localhost API; local DB reset/migration; Chrome + Firefox on desktop; responsive emulation 320, 375, 768 and 1280 px; physical keyboard-only run. Network profiles: normal LAN/USB transport, 3 s packet silence, dropped ACK and delayed status. | UI, API, regression, 1260-s firmware timing with safe simulation |
| Bench/pilot demonstration | **Pilot means advisor-observed phantom-only bench demonstration**, not a human clinical trial. ESP32 hardware revision, verified external DAC identification (planned AD5693R), power source, approved circuit revision, current monitor, oscilloscope and isolated RC phantom. Record exact component IDs, load tolerances, firmware SHA, instruments/calibration, analog sample rate and approved limits before energizing. | REQ-05/13/14, CON-02/06, system observation **after** BME safety gate |

**Configuration controls:** Because actual OS/browser version numbers, phantom-load parameters and instrument specifications were not supplied, insert exact values in the run log **before execution**; claiming a fixed tested version now would fabricate evidence. For the bench, verify ground/reference points and off-state with a meter independently; never use an ESP32 DAC setting as evidence of regulated current. No use on people.

## 6. Pass and fail criteria

A **test passes** only when every expected result and all relevant quantitative limits in Section 3 are met and objective evidence is attached with matching build ID. A **test fails** for one violated assertion (including false confirmation, missing record, wrong timing or out-of-range measured electrical value); create a severity-ranked defect. A **test is Blocked** where the build/fixture is unavailable, an acceptance limit remains unapproved, or the safe bench precondition has not been verified. **Not Run** means no execution. Never convert Blocked/Not Run into Pass for presentation.

**Plan-level pass / release gate:** (1) **100% of Must-related cases** pass, with no Blocked cases; (2) every quantitative NFR metric marked for the release passes; (3) REQ-13 independent current AND off-state evidence is reviewed; (4) zero open Critical/High hardware or false-state software defects; (5) team and advisor approve applicable bench-demo scope. Lower-priority failures require a documented decision and do not override safety gates. Any failed ESTOP, unresolved output-off threshold, or unverified load current blocks physical acceptance irrespective of software results.

## 7. Milestone test schedule

| Milestone / target | Test activity (priority order) | Owner | Required evidence |
|---|---|---|---|
| M02 Oct 9 2026 (past baseline) | Internal DAC evaluation and LTspice; use as historical **non-passing** comparison | Aarohi/Akshit | Historical captures; separate simulation from measurement |
| M04 Oct 28 2026 (review pending) | Trace RD v0.1 ↔ TSD ↔ TC IDs, D2 edge cases | Full team | Signed mapping and reviewed open items |
| M06 Dec 4 2026 | Unit and C1 desktop, T01 DAC-reference bench startup checks, initial mocks | Vishesh/Aarohi/Akshit | CI output, screenshots, scope traces; TC-001/003/014/016 |
| M07 Dec 11 2026 | Freeze configurations, fixtures and unresolved tolerance owners for winter handoff | Full team | Lockfile, handoff log, bench gating checklist |
| M08 Jan 29 2027 | Controller timing/fault paths and phantom-only output-off gate **if approved** | Aarohi/Akshit | TC-002/005/013/015 traces and independently observed current |
| M09 Feb 12 2027 | API/gateway/MockDevice integration, authentication, response time, command timeouts | Aarohi/Vishesh | TC-006/011/017/018/020 and additions; logs |
| M10 Mar 5 2027 | Records, restart/replay, 320 px keyboard and UI-status latency | Vishesh/Aarohi | TC-007–010/019/021/022/023 evidence |
| M11 Mar 26 2027 | Full end-to-end phantom bench integration; advisor-observed stakeholder walkthrough | Full team/advisor | Completed TC matrix, defects, phantom trace, approval disposition |
| M12 Apr 9 2027 | Regression closure, risk-control coverage and documentation freeze | Akshit + team | Signed verification index, updated technical spec and risk log |
| M13 Apr 16 2027 | Report actual passed/failed/blocked numbers, not projected successes | Full team | Week 14 progress report and evidence archive |

## 8. Definition of done

**Feature-level checklist**

- [ ] Requirement and story ID confirmed against repository sources; product scope and priority approved.
- [ ] Owner wrote/peer-reviewed positive, edge and fault tests; test data and versions pinned.
- [ ] All associated Must test cases passed with retained evidence; no unacknowledged UNKNOWN state.
- [ ] Relevant accessibility, security, performance and persistence checks passed or recorded as blockers.
- [ ] Interfaces, failure modes, design drawings and regression cases updated in repository.
- [ ] Zero unresolved Critical/High issues for the feature; CS/BME cross-boundary review documented.

**Project-level checklist**

- [ ] RD v0.1 and TSD v0.2 matrix reconciled to real `User_Stories.md` and D0/D1/D2.
- [ ] All 53 planned TC IDs have a recorded Pass/Fail/Blocked/Not Run disposition and corresponding evidence or blocker; **100% Must cases pass** for bench demo release.
- [ ] BME-approved current, voltage, compliance, load and physical shutdown limits signed **before** powered phantom verification.
- [ ] No human-connected tests; zero Critical/High open issues; risks and defect decisions documented.
- [ ] Advisor validates scripted operator tasks and demo scope; actual review date, feedback, owners and sign-off captured.
- [ ] README section 3 and appendix reference [`Test_Plan.md`](Test_Plan.md); committed source SHA and PDF version match.

**README additions (not automatically committed):** `- [Test and Validation Plan](Test_Plan.md) — ZNERV-TP v0.1 (RD v0.1 / TSD v0.2)`.

**Open approval items:** Reconcile actual D1/D2/stories, freeze transport and external DAC part, determine physical tolerance/cutoff thresholds and instrument setup, approve proposed test counts, and enter real advisor review outcomes. These are not presented as completed work.
