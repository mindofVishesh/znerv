# ZNERV — Final Design Report

**University of Cincinnati | CS5001 Senior Design | Fall 2026**  
**Project:** ZNERV · Computer Science / Biomedical Engineering  
**Reporting baseline:** November 30 integrated source; report dated December 1, 2026  

## Table of Contents

1. [Team names including the advisor, and a project abstract](#section-1)
2. [Project Description](#section-2)
3. [User Stories and Design Diagrams](#section-3)
4. [Project Tasks and Timeline](#section-4)
5. [ABET Concerns Essay](#section-5)
6. [PPT Slideshow](#section-6)
7. [Self-Assessment Essays](#section-7)
8. [Professional Biographies](#section-8)
9. [Budget](#section-9)
10. [Appendix](#section-10)

<a id="section-1"></a>
## 1. Team names including the advisor, and a project abstract

| Team member | Discipline | Responsibilities |
|---|---|---|
| Vishesh Parwani | Computer Science | Frontend, system architecture, accessibility, integration, backend and communication development support |
| Aarohi Shah | Computer Science | Backend, embedded firmware, device communication, DAC development and integration |
| Akshit Gupte | Biomedical Engineering | Stimulation circuit, biomedical requirements, electrical validation and design history |
| **Aaron Burdette** | Project advisor | Technical guidance and design review |

### Abstract

ZNERV is an interdisciplinary CS/BME engineering prototype for non-invasive transcutaneous spinal electrical stimulation, motivated by depression-related neuromodulation research. It combines an accessible web interface, ESP32 control, Bluetooth communication, session records and bench evaluation of stimulation electronics.

**Prototype boundary:** Engineering demonstration and isolated bench/phantom evaluation only. Clinical efficacy, human-connected use and production medical-device safety are outside the demonstrated scope.

**Project repository:** [mindofVishesh/znerv](https://github.com/mindofVishesh/znerv).

<a id="section-2"></a>
## 2. Project Description

### Problem and motivation

ZNERV investigates an engineering approach to non-invasive transcutaneous spinal electrical stimulation, motivated by neuromodulation research concerning Major Depressive Disorder (MDD). The project addresses repeatable device operation, clear session monitoring, accessible operator interaction and the coordination of software with embedded and electrical subsystems. It is not a treatment recommendation or a demonstration of therapeutic effectiveness. The original project description emphasizes repeatability, comfort, monitoring and practical use; this semester focuses on the engineering foundations needed to investigate those goals.

### Objectives and deliverables

- Provide an accessible session interface with visible readiness, phase, remaining time, Start, Stop and emergency-stop controls.
- Implement a nominal 21-minute controller-owned sequence: 30 seconds ramp-up, 20 minutes hold and 30 seconds ramp-down.
- Support the revised six nominal requested current targets (1.5, 2.0, 2.5, 3.0, 3.5 and 4.0 mA), with 2.5 mA as the default and target changes restricted to eligible inactive states.
- Establish device communication and state reporting through the ESP32, with explicit uncertainty on link failure.
- Record session outcomes, requested settings and optional mood responses without interpreting them as clinical evidence.
- Develop and evaluate the DAC and current-regulation design using independent bench instruments and suitable isolated test fixtures.
- Maintain requirements, design, implementation and test traceability across the two disciplines.

### Semester outcome

The team progressed from conceptual design and circuit simulation to a React/TypeScript interface, simulated session logic, history and mood storage, intermediate FastAPI/SQLite communication services, and a direct browser-to-ESP32 BLE integration. The final repository includes the matching firmware and legacy software for reference. The physical circuit development and software integration are complementary workstreams; a functioning communication path does not establish current regulation, output shutdown or clinical safety.

| Subsystem | Fall semester status |
|---|---|
| Accessible frontend | Session, history, optional mood, target selection and connection controls present in source |
| Session coordination | Browser command workflow with controller-reported phases; embedded firmware owns timing |
| Communication | Direct Web Bluetooth gateway and matching ESP32 BLE firmware in final package |
| Intermediate backend | FastAPI, SQLite, authentication, diagnostics and transport modules retained; not the active direct-BLE runtime |
| Electrical development | LTspice and breadboard work; internal DAC instability motivated external DAC evaluation; independent output validation remains necessary |
| Battery / physical hardware controls | Battery deferred per Nov 30 notes; physical LED/button integration remains a design direction, not a claim of completed final BLE functionality |
| Clinical evaluation | Outside current prototype scope |

**Supporting documents:** [Project Description](Submission/Project-Description.md) · [Constraints Essay](Submission/Constraints_Essay.md) · [Team Contract](Submission/Team%20Contract.pdf) · [Final BLE integration guide](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/README_BLUETOOTH_INTEGRATION.md).

<a id="section-3"></a>
## 3. User Stories and Design Diagrams

### 3.1 User stories and use cases

The original user stories define prototype participant, supervising reviewer and assistive-technology stakeholder perspectives. For the current release, these are engineering-demonstration roles, not authorization to conduct human testing.

| Story | Need | Design elements | Principal baseline requirements |
|---|---|---|---|
| US-01 | Begin a predictable session and perceive its progress | C1, C2, C3, C6 | REQ-01–03, REQ-06–07 |
| US-02 | Stop a session and distinguish confirmed state from uncertainty | C1, C2, C3, C6, C7 | REQ-04–06, REQ-11, REQ-15, NFR-04 |
| US-03 | Review completed, stopped and interrupted sessions and reasons | C1, C4, C5 | REQ-08–09, REQ-12, NFR-05, NFR-07 |
| US-04 | Operate and understand the interface using keyboard or assistive technology | C1 | REQ-07, NFR-03, NFR-06 |
| US-05 | Record or skip optional mood check-ins without blocking session control | C1, C4, C5 | REQ-10 |

UC-01 describes running a session, requesting Start once, observing controller-reported phases, handling early Stop and retaining uncertainty on communication loss. UC-02 describes reviewing dated outcomes, actual elapsed time where available, and interruption reasons; an empty record set is distinct from unavailable data. The revised release adds nominal target selection and separate STOP/ESTOP behavior while preserving these user goals.

**Source:** [User Stories and Use Cases (PDF)](Submission/User%20Stories.pdf).

### 3.2 Design artifacts and conventions

| Level | Scope | Repository source |
|---|---|---|
| D0 | System decomposition, component responsibilities, interfaces I1–I9, information flow and architecture decisions | [D0 High-Level Design](Submission/D0_High_Level_Design.md) |
| D1 | C2/C4/C5 detailed design, coordination algorithm, API and relational data model, technology selection | [D1 Detailed Design](Submission/D1_Detailed_Design.md) |
| D2 | C1/C3/C6/C7 detailed implementation boundaries, error handling, design rationale and peer review | [Consolidated Assignment 7 design packet (D0–D2 and peer review)](Submission/ZNERV_Assignment_7_Complete_Submission.pdf) |
| Frontend architecture | Operator workflow, state machine, history, mood and frontend module responsibilities | [Frontend Architecture](Submission/ZNERV_Frontend_Architecture.md) |
| Technical flow | Detailed session interaction and status propagation | [Technical Frontend Flow](Submission/ZNERV_Technical_Frontend_Flow.md) |

Original D0 conventions use blue boxes for software, green for embedded/hardware, dashed gray for external actors or purchased interfaces and directed arrows for information or signal flow. The original D0–D2 diagrams are retained in the consolidated design packet. The updated Mermaid diagrams below use labeled nodes and directed arrows, with dashed lines indicating deferred or inactive paths. Component identifiers retain their D0 meanings, even when responsibilities move between runtime modules.

### 3.3 Final logical architecture (November 30)

```mermaid
flowchart TD
    O[Bench operator] --> C1[C1 Accessible React application]
    C1 --> C2[C2 Session coordination in UI and gateway]
    C2 --> C3[C3 TypeScript Web Bluetooth gateway]
    C3 <-->|BLE commands and status| C6[C6 ESP32 session controller]
    C6 -.->|Optional DAC command path| C7[C7 Stimulation and monitoring assembly]
    C1 --> C4[C4 Session and mood records]
    C3 -->|Reported state| C4
    C4 <--> C5[C5 Browser-local storage]
    C6 --> L[Serial debug output]
    B[Legacy FastAPI and SQLite] -.->|Retained reference, inactive| C2
```

| Component | Responsibility in the final design | Source / evidence |
|---|---|---|
| C1 Accessible Application | Present session controls, phase, status, nominal target, history and optional mood | [SessionPage](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/pages/SessionPage.tsx); [HistoryPage](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/pages/HistoryPage.tsx) |
| C2 Session Coordination | Guard requests, track outcomes, coordinate target selection and reported phase transitions | [Session logic](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/domain/sessionLogic.ts); [BLE gateway](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts) |
| C3 Device Communication Gateway | BLE discovery, characteristic reads/writes, notification parsing, heartbeat and stale-status detection | [apiGateway.ts](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts) |
| C4 Session/Mood Records | Ingest device status and maintain local session/mood records, retaining unknown outcomes | [sessionRecords.ts](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/records/sessionRecords.ts) |
| C5 Persistent Store | Browser-local storage in direct BLE mode; SQLite retained for intermediate backend | [backendRecords.ts](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/records/backendRecords.ts); [legacy store.py](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/backend/store.py) |
| C6 ESP32 Embedded Controller | Execute nominal phase timing, command handling, heartbeat/fault state and graceful versus emergency stop | [Final BLE firmware](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/firmware/ZNERV_Final_BLE_Integration/ZNERV_Final_BLE_Integration.ino) |
| C7 Stimulation/Monitoring Assembly | Current-regulation circuitry, DAC/reference and independent measurements; safety boundary separate from browser | [Bench integration limitations](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/README_BLUETOOTH_INTEGRATION.md) |

### 3.4 Session state and interface contract

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> RampUp: START and readiness
    RampUp --> Hold: 30 seconds
    Hold --> ScheduledRampDown: 1200 seconds
    ScheduledRampDown --> Idle: 30 seconds
    RampUp --> GracefulRampDown: STOP
    Hold --> GracefulRampDown: STOP
    ScheduledRampDown --> GracefulRampDown: STOP
    GracefulRampDown --> Idle: 30 seconds
    RampUp --> EmergencyStop: ESTOP
    Hold --> EmergencyStop: ESTOP
    ScheduledRampDown --> EmergencyStop: ESTOP
    GracefulRampDown --> EmergencyStop: ESTOP
    RampUp --> Fault: Link or device fault
    Hold --> Fault: Link or device fault
    ScheduledRampDown --> Fault: Link or device fault
    GracefulRampDown --> Fault: Link or device fault
    EmergencyStop --> Idle: RESET
    Fault --> Idle: RESET if accepted
```

This diagram summarizes controller state transitions, not measured electrical behavior. Repeated STOP during an already graceful ramp is ignored by the current firmware. The software requests zero for ESTOP and requires reset; independent hardware interruption has not been demonstrated. A disconnected UI must show unknown device status rather than infer physical cessation.

| Interface property | Final source behavior |
|---|---|
| Device name | ZNERV-BENCH |
| Transport | Web Bluetooth, GATT command write and notification/status characteristic |
| Commands | `MODE:<target>`, `START`, `STOP`, `ESTOP`, `RESET`, `HEARTBEAT` |
| Status | CSV: state code, mode index, remaining seconds, nominal equivalent mA, commanded DAC mV |
| State codes | I idle, U ramp-up, H hold, D scheduled ramp-down, G graceful STOP ramp, E emergency stop, F fault |
| Browser heartbeat | 1,500 ms interval |
| Stale status | Gateway checks every 1,000 ms; marks stale when last notification age exceeds 3,000 ms |
| Controller heartbeat timeout | 5,000 ms for BLE-owned active session |
| Command confirmation | Gateway waits for matching reported state, nominally up to 4,500 ms; no per-command acknowledgment or authoritative correlation ID in final BLE protocol |
| Output boundary | `ENABLE_BENCH_DAC` defaults to 0; status values are nominal/commanded rather than measured |

**Contract source:** [BLE integration guide](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/README_BLUETOOTH_INTEGRATION.md), [gateway implementation](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts) and [firmware](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/firmware/ZNERV_Final_BLE_Integration/ZNERV_Final_BLE_Integration.ino).

### 3.5 Design evolution and change control

| Baseline design | November 30 disposition | Reason / impact |
|---|---|---|
| One fixed target; no selector | Six nominal targets; fixed 21-minute timing retained | Revised scope; REQ-01 and CON-03 need formal revision; selector tests must change |
| Backend-mediated HTTP/JSON and BLE transport | Direct browser BLE with compact CSV status | Reduced dependencies for local bench integration; C2/C3 placement and wire contracts changed |
| SQLite transactional persistence | Browser-local records in active mode | Local demonstration without server; durability, authoritative history and audit guarantees differ |
| Server authentication / 2FA | Legacy implementation retained, not active in direct BLE flow | Local bench mode only; authentication requirement remains open for broader deployment |
| Unified Stop concept | Confirmed graceful STOP and distinct software ESTOP | Distinguishes controlled ramp-down from immediate zero command |
| Comprehensive diagnostics and faults | Serial debug and limited device status in direct BLE | Battery deferred; independent current sensing, detailed audit and hardware protection remain work items |

Historical design files and their IDs remain intact. The changes above are explicitly tracked rather than silently treating a superseded acceptance criterion as satisfied.

### 3.6 Requirements traceability matrix

**Baselines:** [Requirements Document](Submission/Requirements_Document.md) (REQ-01–16, NFR-01–07, CON-01–06); [Technical Specification v0.2](Submission/Technical_Specification_v0.2.md); [original Technical Specification](Submission/Technical_Specification.md); [Test Plan](Submission/Test_Plan.md) (TC-001–053). IDs below are preserved from those documents. The matrix covers every baseline ID and every existing test ID. All 53 formal cases are marked Not Run in the source test plan. Source inspection and earlier simulation results do not change their execution status.

**Disposition:** Coded = source mechanism present, not a formal pass; Partial = some behavior present but original criterion not fully met; Changed = baseline needs explicit revision; Open = verification or implementation outstanding; Legacy = inactive in direct BLE mode. CON rows represent constraints rather than completed tests.
| ID | Acceptance criterion (summary) | Story / engineering need | Design element | Test IDs | Final-source disposition |
|---|---|---|---|---|---|
| REQ-01 | Fixed program; no selector | US-01 | C1/C6 | TC-001, TC-030, TC-031 | Changed — six nominal targets; revise selector tests. |
| REQ-02 | 30/1200/30 s controller timing | US-01 | C6 | TC-002, TC-032, TC-033 | Coded — firmware constants present; full-duration run pending. |
| REQ-03 | Start readiness, duplicate/fault rejection with reason | US-01/02 | C1/C2/C6 | TC-003, TC-034, TC-035 | Partial — guards present; no per-command reason-code protocol. |
| REQ-04 | Graceful Stop, no stopped claim on click | US-02 | C1/C2/C6 | TC-004, TC-036, TC-037 | Coded — G status and terminal inference; verify disconnect cases. |
| REQ-05 | ESTOP zero command, latch, reset | US-02 | C3/C6/C7 | TC-005, TC-038, TC-039 | Partial — software path present; physical cutoff and behavior during pending commands require validation. |
| REQ-06 | Stale status after 3 s and Start inhibit | US-01/02 | C1/C3 | TC-006, TC-040, TC-041 | Partial — threshold coded; periodic check may add up to roughly 1 s; test exact timing. |
| REQ-07 | Phase, mm:ss, readiness, fault text | US-01/04 | C1/C6 | TC-007 | Coded — reported phase/status; no independent physical readback. |
| REQ-08 | One dated record with duration/outcome/reason | US-03 | C4/C5 | TC-008 | Changed — local inferred records; review unknown duration and deduplication. |
| REQ-09 | Newest-first history and empty state | US-03 | C1/C4 | TC-009 | Coded — history UI present; browser tests pending. |
| REQ-10 | Optional pre/post mood entries | US-05 | C1/C4/C5 | TC-010 | Coded — optional local mood; no clinical interpretation. |
| REQ-11 | Correlated explicit command results | US-01/02 | C2/C3 | TC-011, TC-042, TC-043 | Changed — accepted/rejected/unknown inferred from status; no command correlation ID. |
| REQ-12 | Timestamped state and command audit | US-03 | C4/C6 | TC-012 | Partial — Serial debug and local records, not full audit trail. |
| REQ-13 | Independent current/output-off evidence gate | Engineering safety | C7/test evidence | TC-013, TC-044, TC-045 | Open — no completed independent validation gate. |
| REQ-14 | Startup/reset zero reference and mismatch test | Engineering safety | C6/C7 | TC-014, TC-046, TC-047 | Partial — code requests zero; DAC disabled by default; measurement pending. |
| REQ-15 | Restart block after ESTOP/fault; uncertainty on loss | US-02 | C2/C3/C6 | TC-015, TC-048, TC-049 | Coded — latch/reset and stale status; independent safety test pending. |
| REQ-16 | Mock six outcome replay | Engineering QA | C3 | TC-016 | Coded — mock gateway/backend retained; final regression not established. |
| NFR-01 | Status API p95 ≤500 ms, 10 clients | US-01 | C2 | TC-017 | Legacy — active BLE path has no HTTP API; define revised latency test. |
| NFR-02 | Authenticated control, 401/403 | Engineering security | C2/C3 | TC-018, TC-050, TC-051 | Legacy — auth gate inactive in final direct BLE mode; restrict to local bench. |
| NFR-03 | 320 px, keyboard, WCAG 2.2 AA | US-04 | C1 | TC-019 | Partial — semantic UI/styles; formal accessibility audit pending. |
| NFR-04 | 50/50 timeouts pending/unknown | US-02 | C2/C3 | TC-020, TC-052, TC-053 | Partial — unknown result path coded; 50-case injection not run. |
| NFR-05 | Zero duplicate terminal records over 100 restarts | US-03 | C4/C5 | TC-021 | Changed — transactional SQLite not active; redesign browser recovery test. |
| NFR-06 | 95% status render within 1 s | US-04 | C1/C3 | TC-022 | Open — timing instrumentation and sample run pending. |
| NFR-07 | 30/30 timestamped audit transitions | US-03 | C4/C6 | TC-023 | Partial — full authenticated audit unavailable in direct BLE. |
| CON-01 | $750 hardware-centric ceiling | Budget | Procurement/C7 | TC-024 | Open — reconcile actual expenses and donations in Section 9. |
| CON-02 | Isolated bench/phantom only | Safety | C7/test governance | TC-025 | Retained — no human-connected use; formal gate pending. |
| CON-03 | One fixed program and target | US-01 | C1/C6 | TC-026 | Changed — fixed duration retained, target selection added. |
| CON-04 | Controller owns physical timing/safety | US-01/02 | C2/C3/C6/C7 | TC-027 | Retained — firmware timing, no physical output assurance from UI. |
| CON-05 | Interdisciplinary collaboration and traceability | Team process | C1–C7/review | TC-028 | Retained — documents and meetings; review evidence to complete. |
| CON-06 | External DAC direction; separate current measurement | Engineering safety | C6/C7 | TC-029 | Retained — DAC reference and current must be measured independently. |
### 3.7 Final verification additions

The following supplemental cases are proposed for the revised architecture and are not part of the original TC-001–053 baseline. They supplement rather than erase historical tests; all are planned.

| New case | Trace | Expected evidence |
|---|---|---|
| BLE-01 | REQ-01, REQ-03, CON-03 | Eligible idle target selection; invalid target rejected; active target locked |
| BLE-02 | REQ-02, REQ-07, CON-04 | Controller-reported full 21-minute timeline with timestamped phase transitions |
| BLE-03 | REQ-04, REQ-08 | Ordinary STOP requests a graceful 30-second ramp; interrupted outcome distinguished from scheduled completion |
| BLE-04 | REQ-05, REQ-15, CON-02 | ESTOP software state, reset gate and independent output-off evidence before any physical safety claim |
| BLE-05 | REQ-06, REQ-11, NFR-04 | Link loss, missing/malformed notifications, delayed responses and unresolved outcomes |
| BLE-06 | REQ-08–10, NFR-05 | Browser-local history, optional mood, reload recovery and unknown outcomes |
| BLE-07 | NFR-03, NFR-06 | Keyboard, screen reader, narrow viewport, contrast and status timing assessment |
| BLE-08 | REQ-12, NFR-02, NFR-07 | Document direct-BLE access/audit limitations and validate intended deployment restrictions |
| BLE-09 | REQ-13–14, CON-06 | Independently documented isolated bench measurement and output-off evidence |

### 3.8 Verification evidence and release boundary

Earlier frontend implementation records document 11 passing automated tests at Phase 2 and 20 at Phase 3; the later current-selection simulation had 24 passing tests. These are historical software checks rather than final BLE, accessibility or circuit acceptance. The current source contains frontend and backend test suites. Do not treat the original test plan or the existence of test code as completed verification. The next engineering review must reconcile changed requirements, run relevant revised cases, record the build/firmware version and preserve results and measurement evidence.

<a id="section-4"></a>
## 4. Project Tasks and Timeline

### 4.1 Work breakdown and ownership

The original October 28 task plan allocates 18 tasks across the three disciplines. Ownership below preserves the planning baseline; actual work became collaborative, particularly frontend/backend integration and circuit testing.

| Task IDs | Workstream | Original lead | Fall status |
|---|---|---|---|
| T01–T02 | External DAC interface; firmware state machine | Aarohi | External DAC direction and matching final BLE firmware present; physical measurement remains |
| T03–T06 | Backend API, SQLite, mock contract, bench-log validation | Aarohi | Intermediate backend implemented with Vishesh's expanded contribution; active transport changed to direct BLE; bench-log validation outstanding |
| T07–T08 | Frontend session, history and mood | Vishesh | Implemented in React/TypeScript |
| T09 | External DAC/filter bench evaluation | Vishesh | Participated in circuit and reference measurement discussions/testing; complete characterization outstanding |
| T10 | Device-status integration | Vishesh | Intermediate backend integration and final BLE frontend connection path |
| T11–T12 | Responsive/accessibility and lifecycle validation | Vishesh | Historical software checks completed; final accessibility and integrated acceptance pending |
| T13–T15 | Current regulation, breadboard, phantom validation | Akshit | Circuit simulation and bench development; independent safety/operating-envelope verification outstanding |
| T16–T18 | PCB, enclosure and design history/traceability | Akshit | Design and documentation workstreams; completion and physical evidence to be recorded by team |

**Full task source:** [Tasklist.md](Submission/Tasklist.md).

### 4.2 Milestone timeline

| Date / period | Planned milestone or documented development | Status at report date |
|---|---|---|
| Sep 9 | Architecture research, parts rationale and individual Gantt plans | Meeting recorded |
| Sep 14 | Parts/order decisions and electrical, backend and frontend architecture tasks | Meeting recorded |
| Sep 18 | Progress Report 2; parts list, Gantt chart and LTspice circuit/architecture | Scheduled milestone |
| Sep 25 | Status Review 1; LTspice refinement | Scheduled milestone |
| Sep 28–Oct 6 | User stories, frontend workflow, D0 and D1 design | Artifacts in repository |
| Oct 2 | Progress Report 3; breadboard prototype target | Scheduled milestone |
| Oct 8–9 | Internal ESP32 DAC evaluation and instability discussion | Evaluation prompted external DAC direction |
| Oct 14–16 | D2, peer review and Technical Design Review 1 | Design packet exists; midpoint works-like target |
| Oct 28 | Task list, dependencies, risks and milestone planning | Task list available |
| Nov 9 | Advisor feedback and frontend implementation phases | Feedback and development records available |
| Nov 11–16 | Requirements/specification/test planning; six-target scope change | Documents and source present |
| Nov 18–19 | Breadboard measurement discussions; confirmations, fault logging and usability refinements | Bench observations and meeting actions recorded |
| Nov 23–29 | Backend, records, transport, diagnostics and integration review | Intermediate code and design notes retained |
| Nov 30 | Final direct-BLE integration and STOP/ESTOP wording review | Source package present; final acceptance outstanding |
| Dec 4 | Technical Design Review 2; works-like, feels-like and is-like prototype targets | Upcoming at report date; not claimed complete |
| Spring 2027 | Formal verification, accessibility/task analysis, electrical safety and DHF completion | Planned follow-on work |

**Project timeline/Gantt chart:** [Gantt Chart.xlsx](Submission/Shopping Lists and Gantt Charts.xlsx)

### 4.3 Dependencies and next review gates

The controller/communication contract is a dependency for integrated UI acceptance. Independent DAC and load-current measurements are a dependency for any claim of physical output behavior. PCB and enclosure work depend on electrical design and form-factor decisions. Formal requirements closure depends on revising the fixed-target, backend security, persistence and diagnostics requirements to reflect the intended deployment. The December 4 milestone should demonstrate the engineering prototype only within its established bench scope; unresolved safety, accessibility and device-integration tests remain explicit follow-on tasks.

<a id="section-5"></a>
## 5. ABET Concerns Essay

### ABET Concerns Essay

ZNERV involves both computing and biomedical engineering and therefore has consequences beyond the correctness of software alone. Its purpose is to investigate a repeatable, accessible electrical-stimulation prototype, not to demonstrate an established treatment for depression. The team has a professional obligation to present the device honestly, distinguish simulated or commanded values from independent electrical measurements, and avoid implying therapeutic benefit from a session timer or optional mood entry. Because a software command may not result in physical shutdown, the architecture places timing under the embedded controller and treats independent hardware protection and measurement as separate engineering requirements. The current prototype is restricted to isolated bench and phantom evaluation; neither a successful software test nor a BLE acknowledgment authorizes human-connected use.

Economic considerations also shaped the design. The $750 project budget is primarily intended for the physical prototype, including the embedded controller, DAC, stimulation circuit and mechanical components. Using existing development tools and a local software architecture reduces recurring software expenses, allowing resources to be directed toward measurement, component quality and appropriate hardware safeguards. The internal DAC instability illustrates why a low-cost choice must be reconsidered when performance is inadequate. External DAC evaluation is therefore a technical and economic trade-off; it does not eliminate the need for independent current-regulation validation. Unnecessary enclosure or interface features should not displace essential safety and test work.

Social and accessibility concerns are central to the operator experience. The application is intended to communicate readiness, phase, elapsed time and faults in a manner that does not depend exclusively on color. Semantic controls, readable typography, explicit text states, clear Start and Stop actions, keyboard access and consistent feedback support users with different abilities and technical experience. The advisor specifically requested task analysis, perception/cognition analysis and traceability of design inputs. These are continuing design and evaluation responsibilities, not a claim of completed accessibility certification. Optional mood tracking must remain voluntary and must not be presented as an assessment of medical effectiveness.

Privacy and security concerns arise because session and mood information may be sensitive. The intermediate backend explored authentication, access controls and persistent records; the current direct-BLE bench build instead stores records locally and does not use the server-side authentication gate. This is a meaningful limitation, so real clinical or personal records and public deployment are outside the current scope. Logs should not expose credentials or identifiable health information, and the team must review dependencies, license obligations, retention and access policies before expanding distribution or data collection.

Finally, interdisciplinary accountability requires clear ownership and review across software, firmware and circuitry. The team maintains design history and test traceability so that a change to the user interface, communication protocol or embedded behavior can be evaluated against its safety and usability consequences. Professional judgment requires reporting limitations and unfinished verification alongside accomplishments, seeking faculty or specialist guidance on electrical decisions, and preserving a clear boundary between engineering demonstration and clinical use.

**Supporting sources:** [Constraints Essay](Submission/Constraints_Essay.md); [Ethics Statement](Submission/Ethics_Statement.md); [Advisor Feedback](Submission/Advisor_Feedback.md).

<a id="section-6"></a>
## 6. PPT Slideshow

**Final PPT slideshow:** [Final PPT SlideShow](Submission/Senior Design Presentation.pptx)

Supporting presentation documents: [Recording Plan](Submission/Recording_Plan.md) · [Run Sheet](Submission/Run_Sheet.md) · [Advisor Feedback](Submission/Advisor_Feedback.md).

<a id="section-7"></a>
## 7. Self-Assessment Essays

### Vishesh Parwani — Individual self-assessment

My primary contribution to ZNERV this semester was the design and development of the frontend and its integration with the embedded system. I began by translating the project objectives into an accessible operator workflow, then developed user stories, system diagrams, a session state model and a React/TypeScript application. I focused on making session readiness, timing, outcomes and fault states understandable, and on ensuring that an uncertain device state would not be represented as a successful completion. Building the interface in phases helped me separate presentation, session logic and record management, and the earlier simulation tests gave me a structured way to evaluate changes before connecting the system to hardware.

My responsibilities expanded as the project evolved. Although device communication was originally assigned to Aarohi, changes involving multiple nominal stimulation settings and proposed physical LED/button controls created additional integration work. I took ownership of substantial backend and communication development, working through API design, persistence, authentication, device gateway and transport concerns before the final direct-BLE integration changes supplied by Aarohi. This experience taught me that hardware/software integration requires more than a working user interface: the command contract, device timing, error states, persistence and actual electrical behavior must be considered independently. I am particularly proud of designing the application around controller-reported state and treating communication uncertainty explicitly rather than relying on a browser countdown as proof of successful operation.

I also contributed to team organization by offering to hold weekly meetings at Calhoun Hall, where I work as a Resident Advisor. Since the team members lived nearby, I could reserve a convenient meeting space and regularly document notes, action items and follow-up tasks. If I were to repeat the project, I would establish and jointly review the device protocol, change-control process and integration test criteria earlier, especially before expanding the number of target settings. The design area I am least certain about is the complete relationship between requested software settings and independently measured electrical behavior during normal operation and failures. My goal for the next semester is to help close this gap through structured integration tests, documented accessibility assessment, and collaboration with the biomedical and firmware workstreams on bench verification.

### Aarohi Shah

My primary contribution to ZNERV this semester was the development of the embedded control system and the integration of the ESP32 microcontroller with the stimulation circuit. I focused on creating the firmware responsible for generating a controlled analog reference voltage, managing stimulation timing, and implementing safety-related states. Using the Arduino framework, I developed a state-machine-based program that included idle, safety check, ramp-up, running, ramp-down, emergency stop, and fault states. The goal was to deliver a stimulation profile consisting of a 30-second ramp-up, 20-minute steady stimulation period, and 30-second ramp-down. I also worked on translating the electrical requirements into software parameters, particularly generating the 0.25 V reference needed to achieve the nominal 2.5 mA stimulation current through the current-regulation circuit.

One of the biggest challenges I encountered was achieving an accurate and stable voltage output from the ESP32's internal 8-bit DAC. I initially experimented with different DAC values and developed a low-pass filter using resistors and capacitors to reduce fluctuations. Through multimeter measurements and oscilloscope testing, I found that the actual output differed from theoretical calculations and contained noticeable noise, even after filtering. This led me to research alternative DAC options and transition toward the external 16-bit AD5693R DAC for improved resolution and control. I worked on connecting the external DAC to the ESP32 through I²C communication, adapting the firmware, and setting up oscilloscope measurements to evaluate its output. As the project evolved, I also expanded the firmware to support multiple nominal current settings while maintaining the required stimulation timing. These experiences taught me the importance of testing theoretical designs against actual hardware behavior rather than assuming that correct code automatically produces the expected electrical output.

Beyond embedded programming, I contributed to the backend and hardware-software integration planning, including communication between the controller and frontend, device state reporting, and testing requirements. I collaborated with Vishesh on connecting the software interface to the embedded system and with Akshit on understanding the current-regulation circuit and its electrical requirements. I also contributed to design documentation, technical presentations, and discussions about component selection and system safety. I am particularly proud of identifying the limitations of our initial DAC approach and helping guide the transition to a more precise solution instead of continuing with an unreliable design. If I were to repeat the project, I would begin physical hardware testing earlier and establish clearer integration requirements between the circuit, firmware, and frontend from the beginning. The area I am least confident about is the consistency of the actual output current across different operating conditions, particularly during transitions and unexpected faults. My goal for next semester is to complete the integration of the ESP32, external DAC, stimulation circuit, and frontend, conduct structured oscilloscope and current measurements, and verify the timing, current accuracy, and emergency-stop behavior under controlled bench-testing conditions.

<a id="section-8"></a>
## 8. Professional Biographies

- Vishesh Parwani: [existing biography](Submission/Professional%20Bios/Vishesh%20Parwani.md).
- Aarohi Shah: [existing biography](Submission/Professional%20Bios/Aarohi_Shah_Professional_Biography.md).

<a id="section-9"></a>
## 9. Budget

The approved planning allocation is $750, primarily for hardware. Two DigiKey order records document components, shipping, estimated tariffs, and sales tax totaling $87.82, leaving a provisional unallocated balance of $662.18.

Budget file: [Budget Document](Submission/ZNERV_Final_Budget.md)


<a id="section-10"></a>
## 10. Appendix

### 10.1 Repository and document index

- [ZNERV GitHub repository](https://github.com/mindofVishesh/znerv)
- [Integrated software README](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/README.md)
- [November 30 BLE integration guide](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/README_BLUETOOTH_INTEGRATION.md)
- [Phase 1 review](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PHASE1_REVIEW.md), [Phase 2 implementation](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PHASE2_IMPLEMENTATION.md), [Phase 3 implementation](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PHASE3_IMPLEMENTATION.md)
- [Current-control change](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/CURRENT_CONTROL_CHANGE.md), [Integration review](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/INTEGRATION_REVIEW.md), [Final software baseline](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/FINAL_SOFTWARE.md)
- [Frontend test directory](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/tests), [Intermediate backend test directory](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/backend/tests)
- [Peer reviews](Submission/Peer_Reviews_Individual.md), [Consolidated design packet](Submission/ZNERV_Assignment_7_Complete_Submission.pdf)

### 10.2 Technical references

The references below support the technology and engineering design; they do not establish clinical efficacy of ZNERV. Historical design sources are listed in the D1 specification and ethics statement.

| Reference | Relevance |
|---|---|
| [React documentation](https://react.dev/) | Component-based application architecture |
| [TypeScript documentation](https://www.typescriptlang.org/docs/) | Typed frontend domain and interfaces |
| [Vite documentation](https://vite.dev/) | Frontend development/build tooling |
| [Web Bluetooth API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Bluetooth_API) | Browser BLE access and platform constraints |
| [Arduino ESP32 core](https://github.com/espressif/arduino-esp32) | Embedded development framework |
| [ESP-IDF BLE overview](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/ble/overview.html) | BLE architecture reference |
| [FastAPI documentation](https://fastapi.tiangolo.com/) | Intermediate API implementation |
| [SQLite transactions](https://www.sqlite.org/lang_transaction.html) and [foreign keys](https://www.sqlite.org/foreignkeys.html) | Historical persistence design |
| [Analog Devices AD5693R](https://www.analog.com/en/products/ad5693r.html) | External DAC reference |
| [Analog Devices LT6015](https://www.analog.com/en/products/lt6015.html) | Circuit design reference |
| [WCAG 2.2](https://www.w3.org/TR/WCAG22/) | Accessibility design and evaluation criteria |
| [ACM Code of Ethics](https://www.acm.org/code-of-ethics) | Professional responsibility, privacy and avoiding harm |

### 10.3 Meeting notes and team coordination

The team coordinated through Microsoft Teams, an iMessage group, OneDrive and recurring in-person meetings. Vishesh offered to reserve meeting space in Calhoun Hall and frequently documented notes and action items. The following is a selection of recorded discussions, not an exhaustive communication log. Dates and actions are preserved as planned tasks unless completion is supported elsewhere.

#### September 9, 2026 — Architecture and procurement planning

- Discussed microcontroller requirements from the CS and biomedical/electrical perspectives, power management, PCB compatibility, anode/cathode compatibility and sensors.
- By September 14, each member was to prepare a parts list with research and rationale, and an individual Gantt chart through December 4.
- September 18 Progress Report: parts list, Gantt chart and first LTspice PCB simulation trial.
- September 25 Status Review: final LTspice simulation trial target.
- October 16 Technical Detail Review: midpoint works-like prototype target.
- December 4 Technical Detail Review: works-like, feels-like and is-like prototype target.

#### September 14, 2026 — Immediate design actions

- Order ESP32 and arrange a clinical meeting.
- Seek professor feedback and circuit approval; target completion of LTspice circuit design by September 18.
- Define electrical/PCB architecture, backend and logic, frontend, data storage and logging.
- Discuss possible mood/energy/pain tracking research questions; these were discussion topics, not clinical evaluation results.
- Arrange tote bag; note October 2 breadboard prototype milestone and October 16 TDR1.

The September 14 notes were supplied under that filename and date by the team; the document's internal heading reads September 9. This report uses the team's September 14 designation without altering the source document.

#### November 9, 2026 — Advisor review

The 30-minute in-person review included Aaron Burdette, Vishesh, Aarohi and Akshit. Feedback emphasized accessible UI and user-centered analysis, task and perception/cognition analysis (including the recorded UMCP reference), a verification traceability matrix, physical evidence, clear integration milestones and retention of document versions. The team revised its presentation and identified further usability and engineering verification tasks. See [complete advisor feedback log](Submission/Advisor_Feedback.md).

#### November 19, 2026 — Scope and usability refinements

- Add confirmation dialogs for nominal current changes, Start and ESP32 disconnect; discuss two-factor verification.
- Improve logging, especially faults; consider battery status and color-blind accessibility; include PCA and design history file work.
- Distinguish Emergency Stop without confirmation from ordinary Stop with confirmation.
- Discuss fault categories: battery condition, battery-management reverse flow, electrode connection, ESP32 connection and ESTOP state.
- These were design requests. The final direct-BLE source does not implement all of them; battery and richer diagnostics remain future work.

#### November 30, 2026 — Final integration review

- Correct ZNERV spelling in Google Authenticator in the earlier authentication workflow.
- Update ordinary Stop dialog wording to describe ramp-down rather than ESTOP.
- Request CSV export.
- Move battery functionality to future work.
- Correct hardware connection display that still indicated simulation in the backend workflow.
- The final direct-BLE path removes the active backend authentication gate, retains local records and distinguishes STOP from ESTOP. CSV export and broader diagnostic functionality remain follow-up requests unless demonstrated in a later revision.

### 10.4 Evidence of individual effort — Vishesh Parwani

**Individual engineering notebook:** [parwani_notebook.md](Submission/Notebooks/parwani_notebook.md). The notebook records 14 weekly entries, work, decisions, blockers and supporting artifacts. The evidence index below connects that record to the repository.

| Period / weeks | Individual contribution | Supporting evidence |
|---|---|---|
| Weeks 1–3 | Project formation, team coordination, constraints and initial architecture | [Team Contract](Submission/Team%20Contract.pdf); [Constraints Essay](Submission/Constraints_Essay.md) |
| Weeks 4–5 | Accessible workflow, Figma/UI design and user stories | [User Stories](Submission/User%20Stories.pdf); [Frontend Architecture](Submission/ZNERV_Frontend_Architecture.md) |
| Weeks 6–7 | D0/D1/D2 design, technical flows and review | [D0](Submission/D0_High_Level_Design.md); [D1](Submission/D1_Detailed_Design.md); [Technical Flow](Submission/ZNERV_Technical_Frontend_Flow.md); [D2 packet](Submission/ZNERV_Assignment_7_Complete_Submission.pdf) |
| Weeks 8–10 | Implementation planning, risk/requirements and test planning | [Tasklist](Submission/Tasklist.md); [Requirements](Submission/Requirements_Document.md); [Test Plan](Submission/Test_Plan.md) |
| Week 11 | React/TypeScript frontend phases and local records; advisor review | [Phase 2](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PHASE2_IMPLEMENTATION.md); [Phase 3](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PHASE3_IMPLEMENTATION.md); [Advisor Feedback](Submission/Advisor_Feedback.md) |
| Week 12 | Nominal target selection, circuit testing contribution and presentation support | [Current control](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/CURRENT_CONTROL_CHANGE.md); [Target definitions](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/domain/currentTargets.ts) |
| Week 13 | Backend and communication development, persistence and integration review | [Backend modules](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/backend); [Persistence notes](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/PERSISTENCE.md); [Integration review](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/INTEGRATION_REVIEW.md) |
| Week 14 | Final frontend integration review, records and repository documentation | [BLE gateway](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts); [Session UI](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/pages/SessionPage.tsx); [Browser records](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/records/backendRecords.ts) |

Historical software test evidence includes Phase 2 (11 passing tests), Phase 3 (20 passing tests) and the later current-selection simulation (24 passing tests). These are successive development snapshots, not 55 distinct final acceptance tests. The November 18 bench discussion recorded sense-resistor readings of 248, 239 and 241 mV; with a nominal 100-ohm resistor these correspond to approximately 2.48, 2.39 and 2.41 mA. This limited evidence does not characterize the full target range or establish output shutdown. See the individual notebook for the chronology and context.

### Vishesh Parwani — Individual Effort

- **Total hours contributed:** 106 hours
- **Minimum required effort:** 45 hours
- **Engineering Notebook:** [Vishesh Parwani — Weekly Engineering Notebook](Submission/Notebooks/parwanvh_notebook.pdf)

The engineering notebook documents 14 weeks of individual contributions, including system architecture, frontend development, backend development, device communication, integration testing, technical documentation, and team coordination. It provides a weekly breakdown of hours, completed tasks, engineering decisions, challenges, and supporting project artifacts.

The total contribution of 106 hours exceeds the minimum requirement of 45 hours.

### 10.5 Evidence of individual effort — Aarohi Shah

**Individual engineering notebook:** [shah3ao_notebook.md](Submission/Notebooks/shah3ao_notebook.pdf). The notebook records 14 weekly entries, work, decisions, blockers and supporting artifacts. The evidence index below connects that record to the repository.

| Period / weeks | Individual contribution | Supporting evidence |
|---|---|---|
| Weeks 1–3 | Project formation, team responsibilities, embedded-control requirements and initial ESP32 architecture | [Team Contract](Submission/Team%20Contract.pdf); [Constraints Essay](Submission/Constraints_Essay.md); [Requirements](Submission/Requirements_Document.md) |
| Weeks 4–5 | ESP32 setup, Arduino firmware development, stimulation state machine and initial DAC reference generation | [D0](Submission/D0_High_Level_Design.md); [D1](Submission/D1_Detailed_Design.md); ESP32 Arduino firmware |
| Weeks 6–7 | Internal DAC calibration, low-pass filter construction, oscilloscope testing, external DAC selection and TDR1 presentation | TDR1 presentation; internal DAC measurement records; [D2 packet](Submission/ZNERV_Assignment_7_Complete_Submission.pdf) |
| Weeks 8–10 | External AD5693R DAC programming, I²C communication, oscilloscope setup, implementation planning and safety test development | External DAC firmware; [Tasklist](Submission/Tasklist.md); [Requirements](Submission/Requirements_Document.md); [Test Plan](Submission/Test_Plan.md) |
| Week 11 | Embedded controller integration planning, device-state reporting, fault handling and frontend communication coordination | [Requirements](Submission/Requirements_Document.md); [Test Plan](Submission/Test_Plan.md) |
| Week 12 | Sense-resistor measurements, nominal current regulation testing and development of multiple stimulation current settings | [Current control](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/docs/CURRENT_CONTROL_CHANGE.md); [Target definitions](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/domain/currentTargets.ts) |
| Week 13 | ESP32 firmware modifications for six nominal current settings (1.5–4.0 mA), DAC reference calculations and BLE communication development | ESP32 firmware revisions; [Target definitions](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/domain/currentTargets.ts) |
| Week 14 | Final direct-BLE integration, ESP32 device-status reporting, heartbeat monitoring and firmware upload troubleshooting | [BLE gateway](Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts); ESP32 firmware; November 30 upload log |

Hardware testing identified significant offset and voltage fluctuations in the ESP32's internal DAC, leading to the selection of an external 16-bit AD5693R DAC. The November 18 bench discussion recorded sense-resistor readings of 248, 239 and 241 mV; with a nominal 100-ohm resistor, these correspond to approximately 2.48, 2.39 and 2.41 mA. These measurements provide limited evidence of current-regulation performance but do not establish accuracy across all six nominal settings or verify physical shutdown. The November 30 firmware compilation succeeded, but uploading encountered an ESP32 boot-mode error. See the individual notebook for the detailed chronology, technical decisions and remaining verification requirements.

### Aarohi Shah — Individual Effort

- **Total hours contributed:** 105 hours
- **Minimum required effort:** 45 hours
- **Engineering Notebook:** [Aarohi Shah — Weekly Engineering Notebook](Submission/Notebooks/shah3ao_notebook.pdf)

The engineering notebook documents 14 weeks of individual contributions, including ESP32 firmware development, internal and external DAC integration, low-pass filter construction, oscilloscope and circuit testing, stimulation current control, BLE communication, hardware-software integration, technical documentation, and team collaboration. It provides a weekly breakdown of hours, completed tasks, engineering decisions, challenges, and supporting project artifacts.

The total documented contribution of 105 hours exceeds the minimum requirement of 45 hours.

### 10.6 Fall Advisor Evaluation

**Advisor:** Aaron Burdette

As part of the Fall 2026 senior design evaluation, the project
advisor assessed ZNERV across four categories covering design
quality, presentation, technical complexity, and innovation.

| Evaluation Category | Advisor Rating |
|---|---|
| Fall Design Report Content | Very Good |
| Design Report Presentation | Exemplary |
| Project Complexity | Very Good |
| Creativity and Innovation | Exemplary |

#### Advisor Comments

The advisor expressed appreciation for Vishesh and Aarohi's
contributions, insights, and support throughout the project.
He also expressed enthusiasm about the project's progress
and its continued development during the next semester.

#### Evaluation Summary

ZNERV received Exemplary ratings in presentation and creativity
and innovation, and Very Good ratings in design report content
and project complexity. The evaluation recognizes the team's
technical contributions, computing and engineering practices,
creative design approach, and presentation of project objectives.

**Signed Advisor Evaluation:**
[CS5001 Fall Advisor Feedback Rubric](Submission/CS5001%20Fall%20Advisor%20Judging%20Rubric-signed.pdf)
