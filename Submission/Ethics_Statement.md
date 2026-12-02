# ZNERV — Ethics and Responsible-Use Statement

**File:** `Ethics_Statement.md` · **Version:** 0.1 (team-review draft) · **Date:** November 11, 2026  
**Team:** Vishesh Parwani (CS; UI/UX and integration), Aarohi Shah (CS; backend and firmware), Akshit Gupte (BME; stimulation electronics)  
**Scope:** Engineering prototype; non-invasive transcutaneous spinal stimulation concept; **bench/phantom testing only**, not a clinical treatment or authorization for human testing.

**Evidence and review status.** This statement is grounded in `Requirements_Document.md` v0.1, `Technical_Specification.md` v0.2, `Test_Plan.md`, `Tasklist.md`, the October 28 planning package and the supplied `esp32_code.ino`. The original repository, lockfiles, complete D0–D2 diagram files, Week 3 constraints essay, and team AI-use attestations were **not available**. Proposed safeguards are distinguished from implemented safeguards. Review required by Aarohi (C2–C6), Vishesh (C1), and Akshit (C7). The unrelated VerteTrain DHF is not ZNERV evidence.

## 1. Privacy summary

**Data minimization and scope.** The planned local system uses C1 UI → C2 coordination/API → C3 device gateway → C6 ESP32/C7 phantom hardware; C2 → C4 records → C5 SQLite; and C5 → C2 → C1 for history. Only an authorized **bench operator** is in scope. No patient recruitment, medical records, diagnosis, identifiers, photographs, audio, clinical mood assessment, or human-connected sensor data are needed. **No cloud telemetry or analytics upload is planned.** The following enumerates fields in the *proposed* Week 9 schemas, plus device/log evidence crossing these boundaries. It is a data-flow inventory for review, not proof those fields have been deployed.

| Data item(s) and source → boundary | Purpose; consent | Storage; access | Retention / end-of-project handling |
|---|---|---|---|
| `command_id`, `command_type`, requested action, result (`PENDING/CONFIRMED/REJECTED/UNKNOWN`), `created_at_utc`, `resolved_at_utc`, `error_code`; C1→C2→C3/C6 | Idempotent command processing, fault investigation. Operator shown bench-use notice before first run; essential for operation. | Proposed SQLite `command_events`, local service logs; authorized test team only | Proposed maximum 30 days after project close, then secure deletion; sanitize exports |
| `session_id`, `started_at_utc`, `ended_at_utc`, `actual_duration_ms`, `outcome`, `interruption_reason`, `controller_last_state`; C6/C2→C4/C5→C1 | Timed session history and accurate stop/fault record; necessary bench data | Proposed SQLite `sessions`; authorized operator/reviewer with controlled read access | Same 30-day post-close deletion; assessment evidence may remain only in de-identified aggregate form if approved |
| State/phase, `phase_elapsed_ms`, `connected`, `as_of_utc`, status freshness and command correlation; C6→C3→C2→C1 | Show physical-controller-reported status and uncertainty; not measured current | Transient UI/API; selected state transitions in `command_events`/bench log | UI cache cleared on session exit; persisted transitions follow 30-day post-close rule |
| `entry_id`, `session_id`, `timepoint` (`pre/post`), optional `score`, `recorded_at_utc`; C1→C2→C4/C5 | **Could**, not essential: voluntary self-report for interface demonstration; never infer diagnosis or clinical improvement | Proposed `mood_entries`; restricted local SQLite; disabled by default until agreed | Consent-specific deletion on request; all records deleted 30 days after project close |
| DAC setpoint/code, commanded reference volts, measured reference volts, phantom current, load impedance, instrument/time/run ID, fault/off-state measurements; C6/C7→bench logger | Separate programmed voltage from independently measured phantom current; technical verification (REQ-13/14, CON-06) | Local test CSV/logs, calibration records; engineering team and advisor | Strip operator names/serials from shared results; 30-day post-close source deletion unless university retention rule requires longer |
| ESP32 serial console messages, reset/ESTOP events, firmware version/configuration, API error/timeout logs; C6→C3/C2→local log | Troubleshooting and reproducibility, not patient monitoring | Local restricted diagnostic files; no secrets, credentials or personal names in logs | Rotate and cap logs; 30-day post-close deletion; keep approved anonymized evidence only |
| Access/session token or operator identifier **if authentication is implemented**; browser→C2 | Restrict Start/Stop and records to approved bench operators (NFR-02) | Memory/secure local configuration; token **never** written to event log or SQLite | Token expires after proposed ≤8 h; invalidate on shutdown/revocation; no historical token storage |
| Source code, schematics, UI screenshots, test screenshots, reports submitted to university/repository | Course evidence and reproducible design review; no personal/health content intentionally collected | Authorized repository/course submission; public release only after review | Course/institution records follow institutional policy; remove secrets and accidental identifiers before sharing |

**Consent and deletion mechanism (planned, not implemented):** On first launch display “engineering bench demonstration only,” local data categories, purpose, local storage, who can access, and a non-misleading statement that Start is not medical consent. Require an explicit acknowledgment prior to creating a first session; separate unchecked opt-in before any mood entry. Provide a `Delete local records` maintenance operation guarded by operator authorization, using SQLite transactions plus deletion of controlled log/export files; verify backup/media cleanup by a documented project-close checklist (owner: Aarohi, review: Vishesh). Because SQLite deletion alone may not sanitize disk pages, use encrypted storage where supported and securely retire storage media or keys. Proposed project-close deadline: **within 30 days**, subject to university record-retention requirements; identify and obtain any exception before collecting real data.

**Removed/excluded fields:** Patient name, email, DOB, diagnosis, medication, raw biological signal, GPS/IP profiling, and free-text mood notes are excluded: they are unnecessary for phantom verification. `score` is optional and should be left null/absent by default. Do not label demonstration records “patient outcomes.” **Privacy limitation:** no actual deletion control, consent flow, or data-retention job was verifiable in the available source.

## 2. Security summary

**Status:** NFR-02 requires authorized-only commands, but Week 9 explicitly leaves the authentication mechanism open; therefore **none of the following controls is claimed implemented**. The current `esp32_code.ino` accepts local serial commands and is a bench test sketch, not an authenticated production device interface. Risk is meaningful even in a local prototype because software commands can request electrical output; physical shutdown and independent current limits cannot depend on a web login (REQ-05, REQ-13–15).

| Capstone gap / audit question | Evidence-based answer and required mechanism | Owner / verification |
|---|---|---|
| **Default credentials:** Are factory usernames/passwords or shared login literals used? | No credentials appear in supplied sketch; complete backend/repo not inspected. **Plan:** no default accounts; provision a unique operator identity using an OS-protected local secret; fail closed until configured. | Aarohi; inspect deployment + NFR-02 tests TC-018/050/051 |
| **Unauthenticated endpoints:** Can anyone call Start/Stop/ESTOP/history? | Proposed routes exist on paper; no running API inspected. **Plan:** bind API to `127.0.0.1`, deny off-host traffic, require a randomly generated 256-bit bearer secret or OS-backed authenticated session for control and record routes; require auth for all mutating routes, rate-limit Start/Stop to 10/min/operator and refuse replayed IDs. Token TTL **≤8 hours**; revocation on server restart. ESTOP physical path must remain independently reachable. | Aarohi/Vishesh; negative 401/403 tests, loopback/network probe, 429 test |
| **Secrets in source control:** Any token, password, credential or private key committed, including history? | **NOT AUDITED:** no `.git` history or package repo was available. **Required before sign-off:** `git log --all`, `git grep -n -I -E '(password|secret|api[_-]?key|token|PRIVATE KEY)' $(git rev-list --all)` (review and avoid exposing hits), plus Gitleaks/TruffleHog historical scan; record commit SHA, tool version, date, number of findings and remediation. If any secret leaked, rotate/revoke it and purge history under team coordination; `.gitignore` alone does not remediate history. | Aarohi; output evidence must be attached separately |
| Are secrets kept out of logging and source? | **Plan:** local environment or OS keychain with restrictive file permissions; `.env` ignored; `.env.example` contains placeholder keys only; redact authorization headers. | Aarohi; log/repo inspection |
| Is transport protected? | Loopback-only HTTP acceptable for non-networked local test **if** bound solely to loopback; HTTPS/TLS 1.2+ required before any cross-machine access. Earlier BLE concept is **not approved** and must not inherit trust by assumption. | Aarohi; bind check and TLS scan if networked |
| Are inputs and storage protected? | **Plan:** typed JSON validation, strict CORS origin allowlist, parameterized SQLite queries, non-debug errors, encrypted workstation disk, limited file permissions, backups secured or disabled. | Aarohi; injection and backup-access review |
| Can software status be mistaken for output shutdown? | **No:** `CONFIRMED` means controller acknowledged, not a verified current-off measurement; timeout → `UNKNOWN`, UI must not falsely show stopped. Dedicated bench current/off measurement and hardware fault cutoff required. | Akshit/Vishesh; TC-020/052/053 and phantom tests |

**Security self-audit outcome:** Design risks identified; implementation/secret-scan results **pending**. Sign-off gate: documented all-history secret scan, fixed issues, replay/auth tests, and independent phantom shutdown verification. No clinical/human use regardless of software test outcome.

## 3. Licensing summary

**Inventory scope:** Actual repository manifests (`package.json`, lockfile, `requirements.txt`, `platformio.ini`, assets folder) were **not supplied**; the rows below are the known **proposed** software stack or a tool confirmed in the attached sketch. Versions are intentionally not invented. SPDX values describe the identified upstream project's typical license and must be rechecked against exact pinned versions and transitive dependencies before release. **The ZNERV project license is not confirmed; retain `UNLICENSED` (all rights reserved) until all three team members/university approve a `LICENSE` file.** `UNLICENSED` is a project status, not an SPDX license identifier. Internal academic evaluation does not automatically authorize redistribution of third-party code.

| Dependency / asset (status) | Version | License / kind | Duty, compatibility decision |
|---|---|---|---|
| React (planned C1) | Not pinned | MIT; permissive | Preserve copyright/license text on distribution; compatible with a future MIT/BSD project license |
| TypeScript (planned C1) | Not pinned | Apache-2.0; permissive | Preserve license/NOTICE where applicable; compatible with proposed permissive licenses |
| FastAPI (planned C2) | Not pinned | MIT; permissive | Include license on redistribution; inspect Pydantic/Starlette and other installed transitive packages |
| Python runtime (planned C2) | Not pinned | PSF-2.0; permissive | Retain notices and comply with runtime distribution conditions |
| SQLite (planned C5) | Not pinned | `LicenseRef-Public-Domain`; public-domain dedication, **not an SPDX license ID** | Attribute project for transparency; check packaging/distribution of wrappers |
| Arduino-ESP32 core / Arduino framework (sketch references `dacWrite`, C6) | Not pinned; exact core unknown | **Unverified: inspect installed core/component licenses** | May contain LGPL components: flag **potential copyleft**, require source/notice/relinkability review if binaries are distributed |
| AD5693R/LT6015 manufacturer datasheets (design reference, not embedded software) | Product revision varies | Proprietary documentation; **NOASSERTION** (not SPDX-licensed code) | Link to manufacturer pages, do not redistribute proprietary drawings/images without permission |
| Figma design/brand fonts/icons and frontend creative assets (planned) | Inventory absent | **NOASSERTION** | No asset may be included until author, license, usage scope and attribution are recorded |
| External datasets | None evidenced/required | Not applicable | Do not add clinical datasets without collection, ethics, license, de-identification and usage review |
| Adapted tutorial/repository snippets | None evidenced in supplied sketch; other repo unavailable | **NOASSERTION** | If found, record exact URL, commit, author, license and modified lines before distribution |

**Compatibility and copyleft decision:** A final project-wide compatibility declaration **cannot be made** until a project license is selected and transitive dependencies/Arduino components are enumerated. Pending decision: prefer an OSI permissive project license **only if approved by team and university**; retain required MIT/Apache notices; examine any LGPL/GPL dependency before distribution. Do not misrepresent third-party manufacturer documents as open source.

## 4. Attribution list

**Project sources (maintained in repository):** `Requirements_Document.md` v0.1; `Technical_Specification.md` v0.2 (C1–C7, JSON and SQLite model); `Test_Plan.md` (TC-001–053); `Tasklist.md`; ZNERV planning package; original team-authored `esp32_code.ino`. The D0/D1/D2 diagram file paths and ownership must be checked against the actual repository. **No external research data or licensed image asset is established by these files.**

| Item and location | Source / attribution | Reuse note |
|---|---|---|
| React, TypeScript, FastAPI, Python and SQLite (planned; see Section 3) | https://github.com/facebook/react · https://github.com/microsoft/TypeScript · https://github.com/fastapi/fastapi · https://www.python.org/psf/license/ · https://sqlite.org/copyright.html | Use exact package license files and include required notices after version pinning |
| Arduino ESP32 core (supplied sketch uses ESP32 Arduino API) | https://github.com/espressif/arduino-esp32 | Framework and transitive-license audit pending; do not claim code copied from any tutorial |
| AD5693R DAC / LT6015 reference materials | https://www.analog.com/en/products/ad5693r.html · https://www.analog.com/en/products/lt6015.html | Hardware reference only; no third-party code or graphics licensed by mere citation |
| Figma-created screens, UI fonts/icons or photos | Authorship and asset inventory pending | Record actual authors and license URLs before screenshots/exports or publication |
| Tutorials, public datasets, external snippets | **None evidenced**; repository audit required | Add a row for each discovered source, exact URL and license; don't backfill with guesses |

**Repository obligation:** Copy this Section 4 (with resolved versions/asset sources) into `NOTICE.md` or a README “Attribution and Third-Party Notices” subsection. Link `Ethics_Statement.md` from README **Section 5**. Neither GitHub editing nor NOTICE creation is claimed completed. Attribution is separate from permission and license compliance.

## 5. AI-use disclosure

> “Generative AI tools may be used for drafting and code assistance but not for the design decisions or written analysis that are assessed in this course.”

**Course framework:** **Generally OK** = drafting, formatting, spelling, code scaffolding and brainstorming *with independent human checking*; **Not a substitute for** = choosing architecture, requirements, biomedical acceptance limits, risk priorities, ethical judgments or assessed analytical reasoning. Both columns are disclosed below; recording an item does **not** mean the team has approved or validated its content.

| Tool | Used by | Task | Column | How verified / required verification |
|---|---|---|---|---|
| ChatGPT | Vishesh Parwani (document drafting in this conversation) | Draft structure, language, tables, PDF/Markdown formatting for Assignments 9–11 | Generally OK | Compared to available ZNERV planning files and firmware; **team review of every requirement and ethical conclusion pending** |
| ChatGPT | Vishesh Parwani (document drafting) | Generated suggested quantitative requirements, interface/security defaults, traceability and ethical position options | **Not a substitute for** | **Not yet independently validated**; the team must assess/approve or revise choices, record rationale and advisor comments; no AI-generated threshold is treated as approved |
| ChatGPT / other generative tools | Aarohi Shah | **Unknown; member disclosure required** | Unconfirmed | Aarohi to add any tools, tasks, prompts/artifacts reviewed and how source/code tests verified them, or explicitly attest “none” |
| ChatGPT / other generative tools | Akshit Gupte | **Unknown; member disclosure required** | Unconfirmed | Akshit to add any tools, tasks, analog/circuit analysis verification and rationale review, or explicitly attest “none” |
| GitHub Copilot / other coding assistants | Each member | **No verified usage record supplied** | Unconfirmed | Each member must explicitly confirm whether used, and disclose file/module, scope and code review/test evidence if applicable |

**Accountability and engineering ethics.** The project must avoid unfounded therapeutic benefit claims, protect optional self-report data, give users clear uncertainty/fault information, and withhold human testing until separate institutional authorization and independently justified hardware safety verification exist. Review the ACM/IEEE professional commitments to avoid harm, honestly report limitations, protect privacy, and credit others. Accessibility belongs in the base UI (WCAG 2.2 AA principles), not a separate superficial toggle. The team must personally decide and record how those obligations affect the design; AI-generated text cannot replace that judgment.

**Team confirmation lines — signatures outstanding; do not submit these as signed:**

- **Vishesh Parwani:** Signature __________________ Date __________ — I confirm, *after review*, that the architecture, data model, MoSCoW priorities and design rationale reflect our team's decisions; I have accurately disclosed my AI use. **PENDING SIGNATURE**
- **Aarohi Shah:** Signature __________________ Date __________ — same confirmation and full personal AI-use disclosure. **PENDING SIGNATURE**
- **Akshit Gupte:** Signature __________________ Date __________ — same confirmation and full personal AI-use disclosure. **PENDING SIGNATURE**

**Completion gate:** Compare Week 3 ethics/legal/security/diversity constraints and reconcile any differing position; inspect repository manifests/history and assets; record results of secret scan and third-party license review; settle retention/security implementation details; collect all three disclosures and actual signatures. This draft is **not a claim of a completed audit, advisor review, or signed declaration**.
