# ZNERV — Individual Engineering Notebook

**Aarohi Shah | Computer Science | University of Cincinnati**  
**Email:** shah3ao@mail.uc.edu  
**Course:** CS5001 Senior Design · Fall 2026  
**Team:** Aarohi Shah, Vishesh Parwani, Akshit Gupte  
**Advisor:** Aaron Burdette  
**Period:** August 31 – December 1, 2026

This notebook documents my individual work on ZNERV, primarily ESP32 firmware, DAC reference generation, filter and oscilloscope testing, embedded communication and integration. 

## Weekly index

| Week | Date range | Focus | Hours |
|---|---|---|---|
| 01 | Aug 31 – Sep 6, 2026 | Project formation and embedded-control scope | 4 |
| 02 | Sep 7 – Sep 13, 2026 | Team responsibilities and session requirements | 4 |
| 03 | Sep 14 – Sep 20, 2026 | Electrical interface and embedded architecture planning | 6 |
| 04 | Sep 21 – Sep 27, 2026 | Controller development preparation | 5 |
| 05 | Sep 28 – Oct 4, 2026 | Initial ESP32 firmware and design integration | 9 |
| 06 | Oct 5 – Oct 11, 2026 | Internal DAC calibration and low-pass filter construction | 12 |
| 07 | Oct 12 – Oct 18, 2026 | TDR1, oscilloscope evidence and external DAC decision | 11 |
| 08 | Oct 19 – Oct 25, 2026 | External DAC programming and bench setup | 8 |
| 09 | Oct 26 – Nov 1, 2026 | Implementation tasks and test responsibilities | 6 |
| 10 | Nov 2 – Nov 8, 2026 | Device test plan and safety verification design | 5 |
| 11 | Nov 9 – Nov 15, 2026 | Integration coordination and firmware readiness | 6 |
| 12 | Nov 16 – Nov 22, 2026 | Sense-resistor testing and multi-current requirements | 9 |
| 13 | Nov 23 – Nov 29, 2026 | Six-mode firmware and direct-device communication | 10 |
| 14 | Nov 30 – Dec 1, 2026 | Final direct-BLE integration package and firmware upload debugging | 10 |

**Total individual hours:** 105 hours (subject to review against personal records).  
**Course minimum:** 45 hours.

---

## Week 01 — Project formation and embedded-control scope

**Period:** Aug 31 – Sep 6, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 4

### Work completed and technical observations
Participated in defining ZNERV as a non-invasive spinal-stimulation engineering prototype and dividing responsibilities among the application, ESP32 controller and analog stimulation circuit. My planned focus was embedded control, device testing and backend-facing integration. The early engineering challenge was to distinguish a requested stimulation profile from electrical output that still required independent measurement.

### Design decisions and rationale
- Keep the controller responsible for timing and analog commands rather than depending on a browser timer.
- Treat the device as an engineering research prototype, not a verified clinical treatment.

### Deliverables and progress
Initial embedded-control scope and team planning; no individually dated implementation artifact was located for this week.

### Blockers and next actions
Confirm role boundaries and system requirements before programming hardware.

### Repository evidence
- Project description
- Team contract

---

## Week 02 — Team responsibilities and session requirements

**Period:** Sep 7 – Sep 13, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 4

### Work completed and technical observations
The September 9 team contract assigned me the backend and device-testing lead role. I began translating the proposed 2.5 mA stimulation goal into embedded requirements: controller-driven timing, an analog reference for the current-control circuit, communication with the application, and fault or emergency-stop handling. The published stimulation profile used a 30-second ramp-up, 20-minute hold, and 30-second ramp-down.

### Design decisions and rationale
- Separate firmware command generation from analog current regulation.
- Require independent bench evidence before claiming the output current or safety behavior is verified.

### Deliverables and progress
Team contract and initial device-side requirements framework.

### Blockers and next actions
Identify actual controller pins, reference voltage range and hardware testing tools.

### Repository evidence
- Signed team contract
- Requirements planning

---

## Week 03 — Electrical interface and embedded architecture planning

**Period:** Sep 14 – Sep 20, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 6

### Work completed and technical observations
Reviewed how the ESP32 would interface with the stimulation electronics and how a low-voltage analog command would determine a current target through the sense-resistor feedback loop. The baseline design used a nominal 0.25 V reference across 100 ohms to request 2.5 mA. Considered firmware phases and readable states needed for safe coordination with software.

### Design decisions and rationale
- Use IDLE, SAFETY_CHECK, RAMP_UP, RUNNING, RAMP_DOWN, EMERGENCY_STOP and FAULT as explicit controller states.
- Keep the required 21-minute protocol distinct from accelerated bench-test timings.

### Deliverables and progress
Initial controller architecture and timing concept; specific implementation date not independently established.

### Blockers and next actions
Implement and verify an initial ESP32 sketch, then measure the reference voltage.

### Repository evidence
- Requirements document
- TDR1 embedded-system design

---

## Week 04 — Controller development preparation

**Period:** Sep 21 – Sep 27, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 5

### Work completed and technical observations
Prepared the embedded workstream for ESP32 programming and physical reference-voltage testing. The practical questions included the Arduino board and serial connection, appropriate DAC output pin, common electrical ground, and how to verify the controller output before attaching the full current-control circuit. These were preparatory activities; the available record does not establish a separately dated hardware test in this interval.

### Design decisions and rationale
- Start with a multimeter check of the reference signal before circuit integration.
- Avoid interpreting a DAC voltage as proof of delivered current.

### Deliverables and progress
Embedded bring-up plan; no separately dated test artifact available.

### Blockers and next actions
Complete first firmware trial and begin actual internal-DAC calibration.

### Repository evidence
- ESP32 controller planning
- Initial technical review materials

---

## Week 05 — Initial ESP32 firmware and design integration

**Period:** Sep 28 – Oct 4, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 9

### Work completed and technical observations
Worked toward an Arduino-based state machine for the ESP32 and discussed how firmware states would map to the operator controls and circuit requirements. The first code path used GPIO25, the ESP32 internal DAC-capable pin, with an intended 0–0.25 V control reference. The project needed a predictable ramp, steady hold, controlled ramp-down and a distinct emergency state.

### Design decisions and rationale
- Implement explicit state transitions and session timing in firmware.
- Keep circuit output checks separate from serial status text.

### Deliverables and progress
Initial embedded-source iterations and preparation for the detailed-design review.

### Blockers and next actions
Bench-test internal DAC accuracy, noise and zero output.

### Repository evidence
- ESP32 Arduino sketch
- D0/D1 planning materials

---

## Week 06 — Internal DAC calibration and low-pass filter construction

**Period:** Oct 5 – Oct 11, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 12

### Work completed and technical observations
On October 8 I worked through firmware configuration and measurement of the ESP32 internal DAC. A nominal 3.3 V, 8-bit mapping suggested DAC code about 19 for 0.25 V, but the measured near-target output occurred around code 13. Recorded test observations included approximately 0.245 V near code 13 and an unexpected nonzero output around 0.091 V at code 0. I also worked with a breadboard RC low-pass filter using a 1 kohm resistor and 10 microfarad and 0.1 microfarad capacitors. Filtered behavior was more stable than the unfiltered output but did not establish the required precise, reliable reference.

### Design decisions and rationale
- Do not rely on theoretical DAC code alone; use measured values.
- Investigate a higher-resolution external DAC because offset and ripple persisted.

### Deliverables and progress
Firmware experiments, multimeter measurements and low-pass filter prototype.

### Blockers and next actions
Measure ripple with the oscilloscope and select an external reference device.

### Repository evidence
- TDR1 slides 20–23
- Internal DAC sweep and oscilloscope captures
- Breadboard filter image

---

## Week 07 — TDR1, oscilloscope evidence and external DAC decision

**Period:** Oct 12 – Oct 18, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 11

### Work completed and technical observations
Contributed ESP32 code, filter construction, internal-DAC results and design-decision material to the October 16 Technical Design Review 1. The review described substantial offset and measurable ripple in the internal DAC. With the 20 MHz oscilloscope bandwidth limit on, the reported ripple was approximately 36–40 mV peak-to-peak around a 240 mV mean; other captures showed larger variation at faster timebases. The team selected an external 16-bit AD5693R breakout as the analog-control direction; the October 13 DigiKey order included this breakout, MOSFETs and adapters.

### Design decisions and rationale
- Document measured shortcomings instead of presenting the initial approach as successful.
- Adopt I2C communication to an external 16-bit DAC and remeasure the reference.

### Deliverables and progress
TDR1 presentation, annotated DAC measurements and external DAC component selection.

### Blockers and next actions
Wire the external module and validate its output using isolated bench equipment.

### Repository evidence
- TDR1 presentation slides 20–23
- DigiKey order submitted Oct 13
- D2 design packet

---

## Week 08 — External DAC programming and bench setup

**Period:** Oct 19 – Oct 25, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 8

### Work completed and technical observations
Worked on the external DAC integration path, including Arduino I2C communication through ESP32 GPIO21 (SDA) and GPIO22 (SCL), 3.3 V supply, ground, module output and address selection. Prepared to observe sense-resistor voltage on an oscilloscope with its ground reference connected to circuit ground. Clarified that a scope measures voltage directly; current is inferred as I = V/R only after the resistor value and measurement points are confirmed.

### Design decisions and rationale
- Use the 16-bit DAC as the reference source and keep the ESP32 as its digital controller.
- Check wiring and scope configuration before energizing the bench circuit.

### Deliverables and progress
External-DAC Arduino code and bench connection/test procedure.

### Blockers and next actions
Confirm stable reference behavior, then connect the regulated-current stage for bench-only evaluation.

### Repository evidence
- External DAC sketch
- I2C wiring notes
- Oscilloscope setup discussion

---

## Week 09 — Implementation tasks and test responsibilities

**Period:** Oct 26 – Nov 1, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 6

### Work completed and technical observations
The October 28 implementation plan assigned my T01–T06 workstream to DAC interfacing, firmware, backend, data storage and communication/gateway tests. I worked through the embedded testing sequence: board/serial setup, analog command checks, timing and state-transition behavior, and integration dependencies. Port identifiers were machine-specific (for example, COM3 or COM5) rather than fixed hardware requirements.

### Design decisions and rationale
- Track responsibilities by task ID and record dependencies on circuit readiness.
- Treat a successful firmware upload as a different milestone from verified electrical performance.

### Deliverables and progress
Task list and effort/timeline planning baseline.

### Blockers and next actions
Execute the written test plan and integrate the board with the analog circuit.

### Repository evidence
- Submission/Tasklist.md
- Milestones and timeline
- ESP32 board/port setup notes

---

## Week 10 — Device test plan and safety verification design

**Period:** Nov 2 – Nov 8, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 5

### Work completed and technical observations
Contributed to the device-side verification planning for the capstone test-plan assignment. The planned checks covered DAC output accuracy, timed ramp-up/hold/ramp-down transitions, state reporting, communication handling, emergency stop and fault behavior. These defined future test criteria rather than asserting that the final hardware had passed. Planned to use the sense resistor and an oscilloscope to validate current indirectly under bench conditions.

### Design decisions and rationale
- Separate requirement verification from validation of the intended user need.
- Include startup, shutdown and disconnected-state tests; do not rely on a frontend display as physical proof.

### Deliverables and progress
Hardware/firmware portions of the test-plan framework.

### Blockers and next actions
Collect reproducible bench readings for normal runs and interruption scenarios.

### Repository evidence
- Submission/Test_Plan.md
- Requirements document

---

## Week 11 — Integration coordination and firmware readiness

**Period:** Nov 9 – Nov 15, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 6

### Work completed and technical observations
Continued coordinating the controller protocol with the application and analog-circuit workstreams as the project moved from design to implementation. Reviewed how the firmware should expose phase, readiness, stopping and fault conditions, and how communication failure must be handled without silently assuming a successful session. The available record does not include a distinct dated measurement or completed integration test attributable solely to this week.

### Design decisions and rationale
- Keep reported controller state distinct from measured electrical current.
- Preserve accurate failure and unknown-state descriptions across hardware/software boundaries.

### Deliverables and progress
Integration-readiness review and design coordination; separate dated firmware completion not established.

### Blockers and next actions
Perform coordinated circuit tests and revisit the target-setting requirements.

### Repository evidence
- Requirements and test-plan revisions
- Integration planning notes

---

## Week 12 — Sense-resistor testing and multi-current requirements

**Period:** Nov 16 – Nov 22, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 9

### Work completed and technical observations
Participated in the November 18 bench discussion involving sense-resistor readings of 248, 239 and 241 mV. Assuming a nominal 100-ohm sense resistor, these correspond to about 2.48, 2.39 and 2.41 mA; they are limited observations, not proof of full-range regulation. Discussed the later requirement to support six nominal current choices (1.5, 2.0, 2.5, 3.0, 3.5 and 4.0 mA) while preserving 30/1200/30-second timing. The firmware needed a per-mode reference calculation rather than one hard-coded setpoint.

### Design decisions and rationale
- Scale requested current by the nominal sense resistance when preparing DAC reference commands.
- Do not claim accurate delivery of all six settings until each is independently measured.

### Deliverables and progress
Bench-reading discussion and multi-current firmware design changes.

### Blockers and next actions
Update code for six targets, then test each mode and all shutdown paths.

### Repository evidence
- Nov 18 bench notes
- Current-control change documentation
- ESP32 firmware revisions

---

## Week 13 — Six-mode firmware and direct-device communication

**Period:** Nov 23 – Nov 29, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 10

### Work completed and technical observations
On November 26, worked on firmware changes supporting six selectable nominal targets from 1.5 to 4.0 mA instead of only 2.5 mA, retaining a 30-second ramp-up, 20-minute hold and 30-second ramp-down. The controller design required consistent conversion of the selected current target into a DAC voltage reference and controller-side timing. I also coordinated with the evolving BLE device-communication contract and the frontend integration requirements.

### Design decisions and rationale
- Keep session timing independent of target selection.
- Distinguish user-selected nominal targets from actual measured current.

### Deliverables and progress
Six-mode ESP32 program revisions and integration discussions.

### Blockers and next actions
Compile and test the matching firmware with its communication interface, verify mode transitions on the bench.

### Repository evidence
- Nov 26 firmware changes
- Current target definitions
- BLE design discussions

---

## Week 14 — Final direct-BLE integration package and firmware upload debugging

**Period:** Nov 30 – Dec 1, 2026  
**Entry type:** Reconstructed weekly entry  
**Hours worked:** 10

### Work completed and technical observations
Provided November 30 integration changes for the browser-to-ESP32 direct Web Bluetooth path, including firmware and an interface for ZNERV-BENCH status reporting. The documented BLE contract uses controller state notifications, an interval of about 1.5 seconds on the browser side and a 5-second firmware heartbeat timeout for BLE sessions. The submitted firmware retains six nominal modes, the 30/1200/30-second session, ordinary Stop leading to a new ramp-down and ESTOP requesting zero output/reset. In the November 30 upload attempt, the ESP32 compilation succeeded, but flashing failed with a wrong boot-mode (0x13) message on COM3; this is an unresolved upload issue rather than a successful final hardware test. The final firmware configuration described in the integration review defaults to digital simulation with physical DAC bench writes disabled.

### Design decisions and rationale
- Keep BLE command acceptance, controller-reported state and measured output as three distinct evidence levels.
- Do not claim physical output-off verification from a software stop or BLE acknowledgement alone.

### Deliverables and progress
Final direct-BLE integration source and firmware revisions; documented upload/debugging issue.

### Blockers and next actions
Resolve download-mode flashing, verify the exact final firmware/build, and measure current, ramp timing and safe shutdown on isolated bench equipment.

### Repository evidence
- Code/ZNERV_frontBackCon_Nov30/ZNERV_Integrated/src/services/apiGateway.ts
- Matching ESP32 firmware
- Nov 30 esptool COM3 log
- Integration review

---

## Semester summary

**Primary contribution.** My primary responsibilities were embedded controller software, DAC reference generation, circuit-facing testing and backend/device integration. I implemented and refined state-based ESP32 session control and supported the shift from the internal DAC to the external AD5693R after recorded offset and noise.

**Engineering evidence.** The available record includes firmware iterations, oscilloscope measurements and TDR1 diagrams, external-DAC hardware purchases, six nominal current-setting changes, and a final direct-BLE integration revision. Bench readings of 248, 239 and 241 mV on a nominal 100-ohm sense resistor are limited observations, not full validation.

**Remaining work.** Confirm current accuracy at each mode on a defined phantom load; measure ramp timing, output-off state, fault handling and emergency stop with isolated test equipment; verify final BLE, flash and firmware behavior. The November 30 upload attempt did not complete. Clinical use has not been established.

**Team collaboration.** I coordinated with Vishesh on the command/status interface and frontend connection and with Akshit on the electrical circuit, component selection and bench measurements.

**Hour-log validation.** Completed 105 hours that exceeds the minimum requirement of 45 hours.
