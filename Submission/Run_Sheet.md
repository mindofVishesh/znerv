# ZNERV — Fall Design Presentation Run Sheet

**Team:** Vishesh Parwani (CS), Aarohi Shah (CS), Akshit Gupte (BME)  
**Class presenters:** Vishesh Parwani and Aarohi Shah  
**Presentation:** `ZNERV_Presentation_Final.pptx` / `.pdf`  
**Planned duration:** 9 minutes 40 seconds (580 seconds)  
**Timekeeper:** Aarohi Shah  
**Presentation format:** 10 main slides; questions follow the talk.

## 1. Slide-by-slide running order

| Slide | Title | Speaker | Planned start | Seconds | Content / visual cue | Handoff line |
|---|---|---|---|---:|---|---|
| 1 | Purpose & Goal | Vishesh | 00:00 | 35 | ZNERV objective; prototype research boundary (ZNERV introduction) | Aarohi will introduce our team and responsibilities. |
| 2 | Team & Advising | Aarohi | 00:35 | 35 | Team composition; CS presenters; cross-disciplinary breadboard work (Team roles) | I will outline the technical concept and the CS scope. |
| 3 | Concept & Scope | Aarohi | 01:10 | 50 | 21-minute fixed profile; UI, firmware and records; not clinical treatment (System scope) | Vishesh will show how user needs shaped the requirements. |
| 4 | User Stories & Requirements | Vishesh | 02:00 | 60 | Start, status, Stop, error recovery and history; usability analysis (User workflow) | Those user requirements lead directly to our architecture. |
| 5 | D0 System Architecture | Vishesh | 03:00 | 75 | C1–C7; device-owned timing; acknowledgements not physical proof (D0 diagram) | Aarohi will discuss the constraints that shape this design. |
| 6 | Major Design Constraints | Aarohi | 04:15 | 65 | Accessibility, hardware safety, budget, disconnected/stale states (Constraint blocks) | Next I will show the physical and software evidence collected so far. |
| 7 | Progress & Technical Evidence | Aarohi | 05:20 | 85 | Breadboard image; internal DAC sweep; scope capture; UI concept; limited bench evidence (Breadboard, chart, oscilloscope, UI) | This progress informs our next deliverables and verification priorities. |
| 8 | Expected End-of-Term Deliverables | Aarohi | 06:45 | 55 | Accessibility analysis, controller and circuit verification, traceability, revision records (Milestone list) | Vishesh will connect these deliverables to team ownership. |
| 9 | Division of Work | Vishesh | 07:40 | 55 | CS responsibilities; Vishesh shared breadboard contribution; Akshit BME lead (Role breakdown) | I will close with our forward timeline and intended Expo outcome. |
| 10 | Future Roadmap & Expo | Vishesh | 08:35 | 65 | PCB and safety, TDR2, January prototype, February integration, March verification, April review; Expo (Future roadmap) | Thank you. We welcome your questions. |

**Time allocation:** Vishesh — 290 seconds (4:50); Aarohi — 290 seconds (4:50).  
**End of planned talk:** 09:40. **Buffer before 10:00:** 00:20.

## 2. Speaking roles and timekeeping

Vishesh presents Slides 1, 4, 5, 9, and 10; Aarohi presents Slides 2, 3, 6, 7, and 8. Akshit is credited as a member of the interdisciplinary project team but is not a presenter in the CS class. Aarohi keeps time against the planned start marks. If running over, presenters shorten explanation rather than speed through technical claims or skip safety qualifications.

## 3. Anticipated faculty questions

| Question | Primary owner | Brief response |
|---|---|---|
| How does the frontend know the device really started? | Vishesh | A request or acknowledgement is not proof of electrical output. The design requires device-reported status and separate output measurements; unconfirmed status must remain explicit. |
| Who owns the 21-minute timing? | Aarohi | The ESP32 controller owns physical phase timing: 30 seconds ramp-up, 20 minutes active, 30 seconds ramp-down. The browser displays reported state. |
| What happens if the website disconnects during a session? | Aarohi | The device must remain responsible for its own timing and safety; the UI shows stale or unknown status and must not claim a successful stop. Full disconnect verification is still required. |
| How does Start/Stop satisfy accessibility expectations? | Vishesh | Large labeled controls, focus visibility, keyboard access, status text independent of color, readable timer and clear error recovery. Formal task and accessibility testing is planned. |
| Why switch from the internal ESP32 DAC? | Aarohi | The original bench testing showed offset and ripple relative to the nominal 0.25 V reference. An external DAC was integrated in subsequent breadboard evaluation, but final current stability still needs verification. |
| What do the oscilloscope images prove? | Aarohi | They document measurements under specific bench conditions. They do not independently establish accuracy across all loads, supplies, timing, faults or final hardware. |
| What are the three bench current readings? | Aarohi | Reported sense voltages were 248, 239 and 241 mV at a nominal 100 Ω, equivalent to about 2.48, 2.39 and 2.41 mA. These are trial calculations, not full validation. |
| Why is the circuit on a breadboard rather than a PCB? | Vishesh | Breadboard assembly enabled early integration and measurement; PCB design and power/safety refinement are planned next steps. |
| What will be stored in a session record? | Vishesh | Session date, actual duration, completion or interruption status, and reason, based on confirmed device events rather than only a browser countdown. |
| What is the biggest remaining technical risk? | Aarohi | Establishing repeatable physical current regulation, safe output shutdown and fault handling across defined phantom-load and supply conditions. |
| Is ZNERV a clinically proven treatment for MDD? | Vishesh | No. It is an engineering prototype motivated by preliminary research, not a clinically validated treatment. No human-connected tests of unvalidated hardware are planned. |
| What if the full standalone Expo prototype is not ready? | Vishesh | Demonstrate the accessible web workflow with a simulated controller and clearly labeled pre-recorded phantom-load bench evidence; do not misrepresent simulation as verified hardware output. |

## 4. Rehearsal record

**Recorded rehearsal evidence:** No completed full-group timed rehearsal measurements were supplied with the current materials. The following is the timing record to complete from an actual rehearsal; estimated targets above are not measured rehearsal results.

| Rehearsal field | Recorded result |
|---|---|
| Rehearsal date | Not recorded |
| Presenters present | Not recorded |
| Format / location | Not recorded |
| Total measured time | Not recorded |
| Vishesh measured time | Not recorded |
| Aarohi measured time | Not recorded |
| Overruns / delivery changes | Not recorded |

## 5. Video, links, and backup

The team has a recorded presentation video. The final video URL and Senior Design Team Table entry are not present in the materials provided here. The deck PDF/PPTX and video must use the same presented content. The video should be viewable by the class and instructor through the team's chosen sharing permissions. A copy of the presentation should be available on a USB drive or offline storage and tested on a computer other than the presenters' own.

The expected Expo demonstration is a fully integrated, standalone ZNERV prototype with website-based control, session state monitoring and records, with independently measured bench output evidence. If live hardware or connectivity is unavailable, the fallback is a simulated-device UI walkthrough and clearly identified prerecorded phantom-load measurements. No human-connected testing of unvalidated circuitry is included.

## 6. AI assistance

Generative AI assisted with presentation organization, the run sheet and rehearsal/Q&A drafting. Engineering content, factual claims, and evidence remain the responsibility of the team.
