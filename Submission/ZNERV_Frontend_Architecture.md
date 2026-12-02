# ZNERV Frontend System Architecture

Frontend design for a single predetermined treatment setting. Core functions are Start, Stop, device/session status, and a countdown. History and mood check-ins are supporting features.

A full session lasts **21 minutes: 30 seconds ramp-up + 20 minutes treatment + 30 seconds ramp-down**. No mode, intensity, or treatment-level controls are exposed.

These diagrams capture the agreed design. The DHF itself was not provided for this file, so exact requirement traceability and accessibility acceptance criteria remain to be verified against it.

## 1. Frontend system architecture

```mermaid
flowchart TB
    subgraph UI[Presentation layer]
        Home[Home and active session]
        History[Session history]
        Mood[Mood check-in]
        Design[Accessible design system]
        Design --> Home
        Design --> History
        Design --> Mood
    end
    subgraph App[Frontend application layer]
        Session[Session controller and state store]
        Timer[Timer display model]
        Records[History service]
        CheckIns[Mood and notification services]
    end
    Home --> Session
    Session --> Timer
    Timer --> Home
    History --> Records
    Mood --> CheckIns
    Session --> Adapter[Device interface adapter]
    Records --> Data[Record storage interface]
    CheckIns --> Data
    CheckIns --> OS[Platform notification interface]
    Adapter <--> Controller[External backend or device controller]
    Controller --> Data
```

The device/controller owns treatment execution, safety decisions, and authoritative session outcomes. The frontend sends commands and displays reported state. The transport (API, BLE, or another interface) remains an implementation decision.

The design system provides large interaction targets, scalable text, semantic labels, visible focus, readable contrast, accessible forms, and status conveyed through text and icons as well as color. Accessibility applies across every screen.

## 2. Core session state machine

```mermaid
stateDiagram-v2
    [*] --> NotReady
    NotReady --> Ready: Controller confirms readiness
    Ready --> NotReady: Readiness lost
    Ready --> Starting: User selects Start
    Starting --> RampingUp: Controller confirms start
    Starting --> Ready: Start rejected and readiness confirmed
    Starting --> Unknown: Confirmation unavailable
    RampingUp --> Active: Controller reports active phase
    Active --> RampingDown: Controller reports ramp-down
    RampingDown --> Completed: Controller confirms completion
    RampingUp --> Stopping: User selects Stop
    Active --> Stopping: User selects Stop
    RampingDown --> Stopping: User selects Stop
    Stopping --> Interrupted: Controller confirms stopped outcome
    RampingUp --> Interrupted: Controller reports interruption
    Active --> Interrupted: Controller reports interruption
    RampingDown --> Interrupted: Controller reports interruption
    RampingUp --> Unknown: Connection or status lost
    Active --> Unknown: Connection or status lost
    RampingDown --> Unknown: Connection or status lost
    Stopping --> Unknown: Confirmation unavailable
    Unknown --> Reconciling: Connection restored
    Reconciling --> RampingUp: Current phase confirmed
    Reconciling --> Active: Current phase confirmed
    Reconciling --> RampingDown: Current phase confirmed
    Reconciling --> Stopping: Stop pending confirmed
    Reconciling --> Completed: Completion confirmed
    Reconciling --> Interrupted: Interruption confirmed
    Completed --> NotReady: User dismisses result
    Interrupted --> NotReady: User dismisses result
```

Nominal phase durations are 00:30, 20:00, and 00:30. Countdown reaching zero does not independently mark a session complete. Start and Stop commands remain pending until confirmed; communication loss means status is unknown, not proof that treatment stopped. Stop handling and any ramp-down after an early stop are controlled by the device/controller.

## 3. Main user flow

```mermaid
flowchart TB
    Open[Open app] --> Sync[Retrieve device and session status]
    Sync --> Existing{Existing session?}
    Existing -->|Yes| Session[Show current phase and remaining time]
    Existing -->|No| Ready{Device ready?}
    Ready -->|No| Problem[Explain readiness issue and disable Start]
    Problem --> Sync
    Ready -->|Yes| Home[Show ready status, 21:00, and Start]
    Home --> Start[Send Start and show pending status]
    Start --> Confirm{Start confirmed?}
    Confirm -->|Yes| Session
    Confirm -->|Rejected| Problem
    Confirm -->|Unavailable| Unknown[Show status unknown and reconnect]
    Session --> Event{Next event}
    Event -->|User selects Stop| Stop[Send Stop and show stopping status]
    Event -->|Completion or interruption reported| Result[Show confirmed outcome]
    Event -->|Connection lost| Unknown
    Stop --> Outcome{Stop outcome confirmed?}
    Outcome -->|Yes| Result
    Outcome -->|Unavailable| Unknown
    Unknown --> Sync
    Result --> Done[User selects Done]
    Done --> Sync
```

Keep Stop prominent throughout the active session. Do not place history, mood prompts, or a confirmation dialog in the Stop path. Optional-feature failures must not block session controls. Disable duplicate Start submissions while a command is pending.

## 4. History architecture

```mermaid
flowchart TB
    Controller[External controller] -->|Confirmed session result| Record[Session record]
    Record --> Repository[History repository interface]
    Repository --> Service[History service]
    Service --> State{Load result}
    State -->|Records available| List[History list ordered newest first]
    State -->|No records| Empty[Empty history message]
    State -->|Unavailable| Retry[Explain issue and offer retry]
    List --> Detail[Date, duration, outcome, and reason]
    Pending[Unresolved session outcome] --> Reconcile[Reconcile with controller]
    Reconcile --> Record
```

| Session record field | Purpose |
| --- | --- |
| `sessionId` | Stable identity for reconciliation and duplicate prevention |
| `startTime` | Reported session start timestamp |
| `endTime` | Reported end timestamp, when confirmed |
| `durationSeconds` | Actual duration reported by the authoritative system |
| `finalStatus` | Completed, user stopped, or interrupted |
| `interruptionReason` | Controller-supplied reason, when available |

Display plain-language outcomes such as **Completed**, **Stopped by user**, or **Interrupted — device reported an error**. Preserve unknown outcomes until reconciliation; do not infer a final stop reason from disconnection alone. Storage location and retention rules remain interface decisions for the team.

## 5. Mood check-ins

```mermaid
flowchart TB
    Preferences[Optional check-in preferences] --> Permission{Notifications permitted?}
    Permission -->|Yes| Schedule[Notification scheduler]
    Permission -->|No| Manual[Manual check-in access]
    Schedule --> Notification[Neutral mood reminder]
    Notification --> Prompt[Open mood question]
    Manual --> Prompt
    Prompt --> Action{User action}
    Action -->|Select rating and Submit| Validate[Validate response]
    Action -->|Skip or dismiss| End[Return to app]
    Validate --> Save[Mood repository interface]
    Save --> Result{Save result}
    Result -->|Success| Saved[Confirm saved response]
    Result -->|Failure| Retry[Retain response and offer retry]
    Saved --> End
    Retry --> Save
```

Store the question/scale identifier, reported rating, and timestamp. A proposed simple scale is 1–5, with every option labeled in words; the team should confirm the question and scale before implementation. Notification timing is configurable only for this optional feature and does not change treatment settings. Permission denial or skipped check-ins never block treatment. Mood responses are self-reports; this frontend does not interpret them as proof of treatment effectiveness.

## 6. Recommended frontend modules

```mermaid
flowchart TB
    Root[src]
    Root --> Screens[screens]
    Root --> Components[components]
    Root --> Session[session]
    Root --> Services[services]
    Root --> Accessibility[accessibility]
    Root --> Models[models]
    Screens --> ScreenItems[Home, ActiveSession, SessionResult, History, MoodCheckIn]
    Components --> ComponentItems[ActionButton, SessionTimer, DeviceStatus, StatusMessage, HistoryCard, MoodScale]
    Session --> SessionItems[SessionController, SessionState, TimerModel, Reconciliation]
    Services --> ServiceItems[DeviceService, HistoryService, MoodService, NotificationService]
    Accessibility --> AccessItems[AccessibilityConfig, Announcements, FocusManagement]
    Models --> ModelItems[Session, DeviceState, SessionRecord, MoodEntry]
```

| Module | Responsibility |
| --- | --- |
| `screens` | Compose the primary session flow and supporting screens |
| `components` | Reusable accessible controls and status presentation |
| `session` | Commands, confirmed state transitions, countdown display, and reconnection |
| `services` | Isolate device transport, record persistence, and platform notifications |
| `accessibility` | Shared labels, meaningful state announcements, and focus behavior |
| `models` | Typed contracts for device state, session outcomes, and mood entries |

The timer derives its display from authoritative timing data and resynchronizes after backgrounding or reconnecting. Announce meaningful phase/status changes rather than every countdown tick. Keep history and mood services independent of the session-control path. Framework and platform selection remain open.
