# ZNERV — D0 High-Level Design

## 1. Title, goal statement, and conventions

ZNERV — D0 High-Level Design | Assignment 4 | October 6, 2026

Team members: Akshit Gupte (Biomedical Engineering), Vishesh Parwani (Computer Science), Aarohi Shah (Computer Science)

Goal: Support accessible operation and review of one predetermined spinal-stimulation prototype session.

Basic inputs are participant Start/Stop requests, optional mood responses, and device-reported readiness, timing, and outcomes. Basic outputs are prototype stimulation, accessible session status and countdown, and stored session history with confirmed outcomes and optional mood records.

Scope: engineering prototype, with an initial focus on major depressive disorder; session or mood records do not establish clinical effectiveness. One fixed setting is exposed: 30 seconds ramp-up, 1,200 seconds active stimulation, 30 seconds ramp-down, totaling 1,260 seconds (21 minutes).

Conventions: solid blue boxes are software components the team will build; solid green boxes are team-built embedded/hardware components; dashed gray boxes are external actors or purchased interfaces. Directed arrows indicate information or physical signal flow; two-way arrows indicate request/response or feedback. Every block-diagram link has an interface ID. Each diagram carries its own title, goal, and legend.

Design status: this is a proposed D0 baseline grounded in User_Stories.md and the September 9 team contract. Backend deployment, wire encoding, component-specific owners beyond the contract roles, timeout values, mood scale, retention, access policy, and electrical limits require team confirmation. Proposed contracts below are concrete review targets, not claims of implemented or approved interfaces.

## 2. Block diagram (the D0 diagram)

Seven team-built components separate presentation, software coordination, communication, records, storage, embedded execution, and physical output. Purchased electrodes and the participant are outside the build boundary. Bluetooth/ESP32 is a project candidate; BLE is proposed here and requires compatibility validation for the chosen mobile and desktop application environment.

![D0_Block_Diagram](D0_Block_Diagram.png)

## 3. Component responsibility table

Owners follow the contract’s frontend/backend/BME division; proposed finer assignments must be confirmed before Assignment 8. Shared electrical work and specialist review remain necessary. External participant and purchased electrode interface are not additional team-built components. Every story maps to at least one component; accessibility is owned by C1 across controls, status, history, and check-ins.

| Component | Single responsibility | Interfaces in/out | Primary owner | Story trace |
| --- | --- | --- | --- | --- |
| C1 Accessible application | Presents participant controls and device-confirmed session information. | I1, I2, I6 | Vishesh Parwani | US-01–US-05 |
| C2 Session coordination service | Coordinates session requests against authoritative device state. | I2, I3, I5 | Aarohi Shah (proposed) | US-01, US-02, US-03 |
| C3 Device communication gateway | Translates software exchanges into the device link contract. | I3, I4 | Aarohi Shah (proposed) | US-01, US-02 |
| C4 Session and mood record service | Manages validated session and optional mood records. | I5, I6, I7 | Aarohi Shah | US-03, US-05 |
| C5 Persistent record store | Retains prototype records across application restarts. | I7 | Aarohi Shah (proposed) | US-03, US-05 |
| C6 Embedded session controller | Governs physical session execution and authoritative outcomes. | I4, I8 | Akshit Gupte (proposed; CS support) | US-01, US-02, US-03 |
| C7 Stimulation and monitoring assembly | Delivers the approved electrical output within the hardware protection boundary. | I8, I9 | Akshit Gupte (proposed; shared hardware work) | US-01, US-02 |

## 4. Interface specification table

All listed fields are logical D0 contracts. A question mark means nullable/optional, not undefined. State covers ready, pending, ramp_up, active, ramp_down, stopping, unknown, completed, participant_stopped, interrupted. Outcome is completed, participant_stopped, or interrupted; unknown is not a confirmed final outcome. Each request carries a stable identifier where an action can change state. Physical limits and transport details are explicitly deferred, rather than presented as established requirements.

Example I4 notification (proposed): {"commandId": "cmd-001", "accepted": true, "sessionId": "session-001", "phase": "ramp_up", "remainingSec": 1260, "ready": false, "outcome": null, "reason": null}

| ID and endpoints | Named and typed inputs/outputs | Data format and protocol | Error behavior and handler |
| --- | --- | --- | --- |
| I1 Participant ↔ C1 | In: action enum(start,stop,history,mood,skip); mood answer string?; out: status text, remainingSec integer, history record[] | Semantic controls and text; keyboard/touch/assistive-technology interaction | C1 rejects invalid input, gives text feedback, prevents duplicate pending actions; skip never blocks controls. |
| I2 C1 ↔ C2 | In: commandId string, action enum(start,stop,status), sessionId string?; out: accepted boolean, state enum, ready boolean, remainingSec integer, reason string? | JSON; proposed local HTTP request/response and server-sent status events | C2 rejects invalid/out-of-state commands; C1 shows pending until confirmation and unknown on unavailable/stale status. No automatic Start retry. |
| I3 C2 ↔ C3 | In: commandId string, action enum, sessionId string?; out: ack boolean, deviceStatus object, linkState enum | Typed in-process request/event messages in one backend deployment | C3 reports link/decoding failures to C2; C2 preserves unresolved status and reconciles by sessionId after reconnection. |
| I4 C3 ↔ C6 | In: commandId string, action enum(start,stop,status), sessionId string?; out: commandId string, accepted boolean, sessionId string?, phase enum, remainingSec integer, ready boolean, outcome enum?, reason string? | Proposed versioned UTF-8 JSON messages over BLE GATT writes/notifications; framing and characteristics settled in D1 | C6 validates readiness and deduplicates commandId; C3 detects missing/stale responses; C6 owns device behavior on link loss. Timeout and fail-safe behavior require hardware risk review. |
| I5 C2 ↔ C4 | In: sessionId string, startedAt/endAt UTC string?, actualDurationSec integer?, outcome enum?, reason string?, confirmed boolean; out: saved boolean, sessionId string, error string? | Typed in-process record messages and save acknowledgement | C4 validates and deduplicates sessionId; confirmed outcomes require C6 evidence. C2 reports save failure separately; unresolved records cannot be shown as completed. |
| I6 C1 ↔ C4 | In: participantId pseudonymous string, operation enum(history,mood), sessionId string?, questionId string?, answer string?, recordedAt UTC string?; out: records object[], saved boolean?, error string? | JSON; proposed local HTTP request/response | C4 checks authorized scope and validates records; C1 distinguishes empty history from unavailable history and retains unsaved mood feedback. Neither failure blocks Stop. |
| I7 C4 ↔ C5 | In: operation enum(read,upsert), recordKey string, participantId string, record object?; out: rows object[], committed boolean, error string? | Structured rows; transactional local storage driver protocol, storage engine deferred to D1 | C5 returns read/write/commit failures; C4 acknowledges only committed saves, preserves stable keys, and reports unavailable rather than fabricating empty results. |
| I8 C6 ↔ C7 | In: outputEnable boolean, approvedSetpoint numeric, phase enum; out: measuredCurrent numeric, outputVoltage numeric, faultFlags bitset | Electrical control/measurement signals; digital enable and analog/digital feedback, units mA/V; bus and ranges deferred to electrical design | C7 provides hardware protection independent of the app; C6 evaluates fault feedback, requests safe output transition, and reports confirmed interruption. Exact cutoffs and fault timing require approved hardware requirements. |
| I9 C7 ↔ Purchased electrode interface | In to electrodes: stimulation current numeric mA and voltage numeric V; return to C7: contact/load measurement numeric with agreed units | Physical conductive electrode/load connection; electrical signal, no software serialization | C7 detects supported open/load faults and enforces hardware protection; C6 reports interruption. Approved limits and detection method are electrical design decisions. |

## 5. Data-flow diagram

Flow A — session operation: participant action → accessible control request → validated command → device message → controller-authorized output → electrode/load signal. Device feedback returns through the gateway as authoritative status; confirmed outcomes enter the record service and become committed rows before appearing as saved history.

Flow B — optional records: mood answer or skip → application → validated record service → stored optional mood row → history display. History requests return stored rows through the record service. Skip produces no mood write and never prevents a session request.

Timing budget: nominal execution is 30 s ramp-up + 1,200 s active + 30 s ramp-down = 1,260 s. C6 governs this timing; C1 displays device-derived remaining time. No required command latency, fault reaction time, heartbeat period, or status freshness threshold was established in the available sources; the team must define those from DHF and risk requirements in D1. A zero countdown never creates a completed record.

On link loss, C1 displays Status unknown, C2 retains the unresolved session, and C3 requests current state when the link returns. Start is not replayed automatically; only confirmed outcomes are finalized. Hardware execution and its approved fail-safe behavior do not depend on the history/mood path.

![D0_Data_Flow_Diagram](D0_Data_Flow_Diagram.png)

## 6. Architecture pattern and justification

The proposed combination is client-server for application-to-backend exchanges, layered architecture inside a single backend deployment, and embedded sensor-actuator architecture for C6/C7. A sequence of session phases describes behavior; the complete system is not a pure pipeline because it includes bidirectional feedback, Stop requests, and persistent review.

Privacy and accessibility constrain the pattern: use pseudonymous participant identifiers, restrict record access to authorized prototype reviewers, and avoid optional mood data in command messages. Retention, deployment exposure, authentication, and deletion policy require team agreement. C1 provides keyboard operation, announced labels, scalable text, and textual state indicators; exact DHF criteria must be verified.

Rejected alternative: microservices. Separate distributed deployments for gateway, session coordination, and records would add network failure paths and operating work without a demonstrated scaling need. A browser-only controller was also rejected because browser timing and connectivity cannot be authoritative for physical stimulation.

| Criterion | Justification |
| --- | --- |
| Fit to the problem | Client-server separates accessible controls from shared records and device coordination; layered boundaries keep device truth distinct from display state. Embedded sensor-actuator control governs stimulation locally. |
| Team skills | Vishesh owns frontend/system design; Aarohi owns backend records and gateway integration; Akshit leads BME/hardware requirements. The contract also assigns shared hardware work, so electrical design needs coordinated review. |
| Performance and timing | The embedded controller owns the 1,260-second schedule and physical fault response. UI, network, and storage delays cannot determine stimulation duration or final outcome; command/fault budgets remain D1 requirements. |
| Scalability | One backend deployment and one device per prototype session are sufficient. Interfaces permit later device adapters or record growth without distributed services; larger multi-user deployment is outside this baseline. |
| Hardware constraints | The $750 budget primarily funds hardware. Free tooling and a local software deployment avoid recurring hosting costs. Purchased electrodes/controller platform remain external dependencies; BLE compatibility, power, output monitoring, and enclosure constraints require verification. |

## 7. Decision log

The team should review proposed entries before submission and reuse approved decisions in D2 and the Week 9 specification. Source basis: User_Stories.md (September 28, 2026), ZNERV_Technical_Frontend_Flow.md (September 28, 2026), and the September 9 team contract reproduced in ZNERV_Assignment_3.docx. This draft does not claim stakeholder validation or a completed hardware safety design.

| ID | Decision | Alternatives | Reason | Status |
| --- | --- | --- | --- | --- |
| D-01 | One predetermined setting with Start/Stop | Multiple modes or participant intensity selection | Matches US-01/US-02 and reduces configuration complexity. Fixed electrical parameters still require approved hardware requirements. | Established project scope |
| D-02 | Embedded authority for timing and outcomes | Frontend countdown determines completion | Device executes the 21-minute plan; loss of communication cannot be mistaken for a confirmed stop. | Established story requirement |
| D-03 | One layered backend deployment | Microservices or presentation-only control | Clear frontend/backend responsibilities with fewer deployment and failure boundaries. | Proposed D0 choice |
| D-04 | BLE gateway with explicit acknowledgements | USB serial or Wi-Fi direct link | Bluetooth aligns with the wearable candidate architecture; gateway isolates transport details. Desktop/mobile support and reliability must be validated before baseline approval. | Proposed; validate in D1 |
| D-05 | Local persistent records with stable session keys | Memory-only records or paid cloud-first storage | Supports history across restarts, limits recurring cost, and keeps confirmed outcomes distinct from unresolved activity. Privacy and backups still require policy. | Proposed; review hosting/access |
| D-06 | Optional mood path independent of controls | Mandatory check-in before Start/Stop | Fulfills US-05 without delaying operation; scale and access rules remain subject to stakeholder validation. | Established optional scope |
