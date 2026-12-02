# ZNERV — Requirements Document

**Document ID:** ZNERV-RD  
**Version:** 0.1 — team-review draft (not approved)  
**Prepared:** November 11, 2026  
**Team:** Vishesh Parwani (Computer Science); Aarohi Shah (Computer Science); Akshit Gupte (Biomedical Engineering)  
**Project:** University of Cincinnati Senior Design, ZNERV  
**Source baseline:** October 28, 2026 planning package; prior design discussions.  
**Approval status:** Pending team and advisor review. Numerical software acceptance targets below are proposed engineering criteria, not experimentally verified results or approved biomedical limits.

## 1. Version and change log

| Version | Date | Change | Author |
|---|---|---|---|
| 0.1 | 2026-11-11 | Consolidated available ZNERV architecture, task list, firmware review, scope, proposed verification targets and trace IDs; original Week 4 and D1/D2 files require reconciliation. | Draft prepared for team review |

**ID governance.** Never reuse a requirement ID. Withdrawn requirements remain in the revision history with their IDs. Changes to thresholds, priorities and source-story mappings require review and a version increment. This version is a draft because original story IDs and advisor approvals have not been independently confirmed.

## 2. Purpose and scope

ZNERV is a university **engineering prototype** for non-invasive transcutaneous spinal electrical stimulation, motivated by exploratory neuromodulation research concerning Major Depressive Disorder (MDD). It is **not** a clinically validated treatment, and this release is **bench/phantom testing only**. The prototype combines a user interface, session coordination, a communication gateway, an embedded controller, a proposed external DAC, a current-regulation circuit, and test/load instrumentation. Electrical current, reference voltage and a software-reported state are distinct quantities and cannot substitute for one another.

The prescribed program is **21 minutes**: 30 seconds ramp-up, 20 minutes active, 30 seconds ramp-down. The interface exposes one fixed, predetermined program with **Start** and **Stop**; it does not expose user-selectable intensity, waveform modes or treatment claims. The embedded controller owns physical timing and output shutdown. The frontend displays confirmed status, duration, outcome and optional mood records. Planned features and thresholds in this document are not claims that hardware has passed testing.

**Scope boundary:** software prototype, bench-only electronics, phantom-load verification, engineering logs, responsive interface and technical documentation. Excluded: human-connected trials, clinical efficacy assessment, automated diagnosis, production medical-device release, and remote treatment.

## 3. Stakeholders and user goals

| Stakeholder / role | User goal | Source / status |
|---|---|---|
| Operator (authorized bench demonstrator) | Begin or stop the one predetermined run; see accurate phase, remaining time, readiness and fault state. | Earlier frontend scope; story ID **to reconcile** with `User_Stories.md` |
| Test engineer (Akshit/Aarohi/Vishesh according to task) | Measure commanded voltage separately from phantom current; capture faults, time profile and test evidence. | Planning tasks T09, T12, T15 |
| Reviewer/advisor | Trace each design decision, requirement and test to evidence and identify unverified safety claims. | Course assignment and T18 |
| Project maintainer (team member) | Diagnose communication failures and inspect dated session outcome and interruption reasons. | Planned T03–T06 and T08–T12 |
| Research stakeholder | Understand project feasibility without interpreting a bench demonstration as clinical validation. | ZNERV engineering scope |

**Story mapping convention:** `US-START`, `US-STOP`, `US-STATUS`, `US-HISTORY`, `US-MOOD`, `US-BENCH`, `US-AUDIT` below are **provisional thematic labels**, **not claimed IDs from the original Week 4 file**. Replace with exact published story IDs after repository comparison.

## 4. Glossary

| Term | Definition |
|---|---|
| Operator | Authorized person operating the bench demonstrator interface; not a patient. |
| Test engineer | Team member executing and documenting controlled bench/phantom testing. |
| Advisor/reviewer | University project reviewer; approval is never implied by inclusion here. |
| Phantom load | Electrical test circuit standing in for the load; **not** a person. |
| Session | One fixed programmed sequence, including ramp-up, active interval and ramp-down or early termination. |
| Ramp-up / active / ramp-down | Respectively the first 30 s, next 20 min and final 30 s of the specified program. |
| Emergency stop (ESTOP) | Immediate request to disable output, distinct from orderly Stop/ramp-down. |
| Fault | Detected or suspected unsafe/unavailable condition requiring output inhibition and explicit reporting. |
| DAC / external DAC | Digital-to-analog converter; planned external AD5693R over I²C. DAC voltage is **not** delivered current. |
| Reference voltage | Commanded analog control level (historically 0–0.25 V concept), not verified electrode voltage/current. |
| Current regulation | Closed-loop electronics intended to maintain a specified load current; not supplied by DAC smoothing alone. |
| Backend / gateway | Application service and device boundary relaying commands and confirmed device events. |
| Acknowledgment | Receipt or acceptance of a command; not proof of physical output without independent measurement. |
| Source of truth | Authoritative embedded-controller event/status for physical session phase, subject to communications and measurement limitations. |
| MoSCoW | Must, Should, Could, Won't for this release. |
| D0 / D1 / D2 | Prior high-level architecture, detailed component design and edge-case/traceability design artifacts. |

## 5. Functional requirements

**Acceptance conditions are proposed for team approval.** Verification on a simulated device is distinguished from physical bench verification. Where current-control acceptance limits remain undefined, the requirement asks for a gated test rather than asserting a biomedical threshold.

| ID | “The system shall” measurable condition | Priority | Source story / evidence | Verification method |
|---|---|---|---|---|
| REQ-01 | The system shall expose **one** preset program with Start/Stop and **zero** operator intensity/mode selectors. | Must | US-START; frontend scope | TC-001 UI inspection |
| REQ-02 | The system shall implement a controller-owned program with nominal phases **30 s / 1200 s / 30 s** (1260 s total) in the production configuration. | Must | US-START; T02 | TC-002 controller timing log |
| REQ-03 | The system shall accept Start only in ready/IDLE state and shall reject duplicate Start, faulted Start and ESTOP-latched Start with a reason code. | Must | US-START, US-STATUS | TC-003 state transitions |
| REQ-04 | The system shall permit an ordinary Stop during ramp-up or active phase and report `RAMP_DOWN` until a confirmed terminal state; it shall not report `STOPPED` on click alone. | Must | US-STOP; R08 | TC-004 command/ack test |
| REQ-05 | The system shall provide an ESTOP path that commands zero output, latches the state and blocks Start until an explicit reset after fault review. | Must | US-STOP; R01 | TC-005 simulated and measured bench fault test |
| REQ-06 | The system shall indicate `UNKNOWN` or `DISCONNECTED` when a device-status update is older than **3 s** and inhibit Start until a fresh readiness confirmation arrives. | Must | US-STATUS; R08 | TC-006 stale-status test |
| REQ-07 | The system shall display phase, remaining time in **mm:ss**, connection/readiness and fault text using controller timestamps/status rather than treating a browser countdown as physical evidence. | Should | US-STATUS; T07, T10 | TC-007 UI integration test |
| REQ-08 | The system shall store one dated record for each initiated session, with actual elapsed time, final outcome and interruption/fault reason, where available. | Should | US-HISTORY; T04, T08 | TC-008 database inspection |
| REQ-09 | The system shall display session-history entries in descending start-time order with date, actual duration and outcome; show a distinct empty state for zero records. | Should | US-HISTORY; T08 | TC-009 UI test |
| REQ-10 | The system shall support optional pre/post mood entries tagged to a session and shall allow the user to omit either entry without blocking Start or Stop. | Could | US-MOOD; T08 | TC-010 optional flow test |
| REQ-11 | The system shall return a correlation ID and an explicit `PENDING`, `CONFIRMED`, `REJECTED` or `UNKNOWN` result for every Start/Stop request. | Must | US-STATUS; T03, R08 | TC-011 API/mock test |
| REQ-12 | The system shall log each controller state transition and command outcome with monotonic elapsed time, and shall retain the cause of each fault/stop in a bench log. | Should | US-AUDIT; T02, T06 | TC-012 log audit |
| REQ-13 | The system shall prevent a bench run from being designated **verified** until independent phantom-current measurements and output-off measurements are associated with its test record. | Must | US-BENCH; T15, R01/R09 | TC-013 evidence gate review |
| REQ-14 | The system shall on startup and reset request a zero DAC/reference output before enabling a run, and record any mismatch between commanded and measured voltage as a test failure. | Must | US-BENCH; T01/T09 | TC-014 oscilloscope bench test |
| REQ-15 | The system shall prohibit restart after an ESTOP/FAULT until a reset is acknowledged; losing communication shall not be represented as a successful shutdown. | Must | US-STOP/STATUS; R08 | TC-015 fault injection |
| REQ-16 | The system shall provide a bench-test mode or mock gateway capable of replaying at least **six** outcomes: ready, started, normal completion, stop, disconnect and fault. | Should | US-BENCH; T05/T12 | TC-016 mock replay |

## 6. Non-functional requirements

| ID | “The system shall” measurable condition | Priority | Source story / evidence | Verification method |
|---|---|---|---|---|
| NFR-01 | The system shall respond to a status API request within **500 ms at p95** under **10 concurrent bench clients**, excluding a real hardware round trip. | Should | US-STATUS; T03 | TC-017 load test |
| NFR-02 | The system shall reject unauthenticated control requests with **401/403** and restrict command access to a configured authorized operator identity in the prototype deployment. | Must | US-START/STOP; bench access constraint | TC-018 auth negative test |
| NFR-03 | The system shall support a **320 px** viewport without horizontal page overflow, keyboard operation of all actions and WCAG 2.2 AA contrast/focus criteria on the two main screens. | Should | US-STATUS; T11 | TC-019 accessibility audit |
| NFR-04 | The system shall ensure **100%** of 50 injected command timeouts remain `UNKNOWN`/`PENDING` rather than being falsely reported as confirmed. | Must | US-STATUS; R08 | TC-020 fault/timeout regression |
| NFR-05 | The system shall persist a session completion or interruption record transactionally so that **0 of 100** injected service restarts create a duplicate terminal record for the same session ID. | Should | US-HISTORY; T04/T06 | TC-021 restart/replay test |
| NFR-06 | The system shall render a confirmed new phase/status within **1.0 s** of receipt in **95%** of 100 local test events. | Should | US-STATUS; T10 | TC-022 render-timing test |
| NFR-07 | The system shall retain a timestamped audit log for **100%** of 30 simulated Start, Stop, ESTOP, reset and fault transitions tested. | Should | US-AUDIT; T12 | TC-023 audit inspection |

**Hardware caveat:** The 0.25 V concept, nominal 2.5 mA current, RC phantom parameters, compliance voltage and physical fault response times require signed bench acceptance criteria. No “safe for human use” claim follows from software timing or the provisional thresholds above.

## 7. MoSCoW summary

- **Must:** REQ-01–06, REQ-11, REQ-13–15; NFR-02, NFR-04. These form a narrow, observable bench-safe command and state-reporting MVP; electrical output remains gated on verification.
- **Should:** REQ-07–09, REQ-12, REQ-16; NFR-01, NFR-03, NFR-05–07. These strengthen usability, records and testing, but are not permission to bypass the safety gate.
- **Could:** REQ-10 (optional mood check-in; not a clinical assessment).
- **Won't in this release:** multiple intensity levels, selectable stimulation modes, personalization of current, cloud/remote operation, clinician/patient-facing deployment, wearable human testing, MDD diagnosis/treatment claims, and automated closed-loop mood-based adjustment.

## 8. Inherited constraints

These constraints consolidate the available Week 3 scope and planning evidence; cross-check wording against the original essay before sign-off.

| ID | Constraint | Source / consequence |
|---|---|---|
| CON-01 | **Hardware-centric budget ceiling: USD 750** for the team prototype. | Week 3 discussion; prioritize electronics and reuse free/local software. |
| CON-02 | **Bench/phantom only**; no human-connected testing without separately documented institutional and safety authorization. | ZNERV scope; limits demonstration and test plans. |
| CON-03 | **Fixed one-program interface**: 30 s + 20 min + 30 s, no variable intensity or modes. | Confirmed design decision; constrains UI, firmware and test design. |
| CON-04 | **Controller owns physical timing and safety**; software presentation cannot substitute for physical readback. | D0 concept, R08; requires acknowledgment and uncertainty states. |
| CON-05 | **Interdisciplinary CS/BME work** with assignment traceability and a university academic schedule. | Team contract/planning; interface reviews and shared document control. |
| CON-06 | **Internal ESP32 DAC instability prompted planned external DAC**; DAC voltage/filtering alone does not establish regulated current. | T01/T09/T13/T15; requires separate analog and current verification. |

## 9. Assumptions and open questions

| Question / assumption | Owner | Target decision date | Current disposition |
|---|---|---|---|
| Reconcile provisional story labels to exact `User_Stories.md` IDs; review D1 API/schema and D2 edge-case decisions. | Vishesh / Aarohi | 2026-11-18 | **Open; source files not present among accessible attachments.** |
| Approve or revise software performance, 3 s stale timeout, authentication and audit thresholds. | Aarohi / Vishesh | 2026-11-18 | **Proposed, not team-approved.** |
| Confirm finalized external-DAC part/reference range and actual measured 0.25 V control waveform. | Aarohi | 2026-12-04 | **Planned; external DAC specified in task plan, not confirmed tested.** |
| Set phantom-load range, output-current tolerance, absolute fail-safe cutoff and supply/compliance envelope before energized bench testing. | Akshit | 2026-12-04 | **Open safety-critical verification gate; nominal 2.5 mA is not validated.** |
| Confirm if normal Stop ramp-down and ESTOP immediate-off behavior satisfy reviewed risk controls. | Akshit / Aarohi | 2026-11-25 | **Open; design intent versus physical behavior.** |
| Record actual advisor review date, attendees, feedback, and resulting document changes. | Full team | Next scheduled advisor meeting (date unconfirmed) | **Not yet documented; do not backdate.** |

**Related repository materials:** [`User_Stories.md`](User_Stories.md), [`Design_Diagrams/`](Design_Diagrams/), [`Tasklist.md`](Tasklist.md), [`Technical_Specification.md`](Technical_Specification.md). Cross-references are proposed repository-relative paths; original artifact contents must be checked at merge time.
