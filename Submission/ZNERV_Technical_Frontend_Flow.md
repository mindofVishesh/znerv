# ZNERV technical frontend flow

This is a design reference for implementation. The app exposes one predetermined treatment setting. Nominal timing is ramp-up 30 seconds, active treatment 20 minutes, ramp-down 30 seconds. The controller is authoritative for execution, timing, safety, and final outcome. The frontend never infers completion from a local countdown or treats connection loss as a confirmed stop.

```mermaid
flowchart TD
    Launch[App opens or resumes] --> Sync[DeviceService.getCurrentStatus]
    Sync --> Existing{Controller reports existing session?}
    Existing -->|Yes| Hydrate[Reconcile sessionId, phase, timing, status]
    Existing -->|No| Ready{Controller reports ready?}
    Ready -->|No| NotReady[Show reason and disable Start]
    NotReady --> Sync
    Ready -->|Yes| Idle[Show Ready, 21:00, Start]
    Idle -->|Start pressed| StartPending[Disable duplicate Start; send start command]
    StartPending --> StartAck{Controller response}
    StartAck -->|Accepted| Running[Store sessionId and confirmed phase]
    StartAck -->|Rejected| NotReady
    StartAck -->|Unavailable| Unknown[Show status unknown; do not assume stopped]
    Hydrate --> Running
    Running --> Render[Display confirmed phase and derived remaining time]
    Render --> Event{Next controller or user event}
    Event -->|Phase update| Running
    Event -->|Stop pressed| StopPending[Send Stop; show stopping status]
    StopPending --> StopAck{Stop outcome confirmed?}
    StopAck -->|Yes| Result[Display confirmed final outcome and reason]
    StopAck -->|Unavailable| Unknown
    Event -->|Completed or interrupted| Result
    Event -->|Connection lost| Unknown
    Unknown --> Reconnect[Reconnect and query authoritative status]
    Reconnect --> Sync
    Result --> Record[Load confirmed record from history repository]
    Record --> History[Show date, actual duration, outcome, reason]
    History --> Idle
```

## Module and contract boundaries

```mermaid
flowchart LR
    subgraph UI[Presentation]
        Home[Home / ActiveSession]
        Result[SessionResult]
        History[History]
        Mood[MoodCheckIn]
    end
    subgraph FE[Frontend application]
        SC[SessionController + state store]
        Timer[TimerModel]
        HS[HistoryService]
        MS[MoodService]
        A11y[Accessible components / announcements]
    end
    subgraph Port[Interfaces]
        Device[DeviceService adapter]
        Records[History repository]
        MoodRepo[Mood repository]
        Notify[Notification interface]
    end
    Backend[Backend / device controller]
    Home -->|Start / Stop| SC
    SC -->|pending commands| Device
    Device <-->|ack, phase, readiness, faults, timing| Backend
    SC -->|confirmed state| Home
    SC --> Timer --> Home
    Backend -->|confirmed session record| Records --> HS --> History
    SC -->|final outcome| Result
    Mood --> MS --> MoodRepo
    MS --> Notify
    A11y --> Home
    A11y --> Result
    A11y --> History
    A11y --> Mood
```

### Suggested contracts to settle with Aarohi

- `DeviceStatus`: readiness, connection, current `sessionId`, phase, controller time or phase deadlines, fault/status code.
- `start()` and `stop()` return an acknowledgement or rejection, with a stable command/session identifier so retries do not duplicate actions.
- `SessionRecord`: `sessionId`, start and end timestamps, actual duration, final status, and controller supplied interruption reason.
- On reconnect, query current status and reconcile by `sessionId`. Do not issue another Start automatically.
- The display timer derives from authoritative timing data and resynchronizes after resume or reconnect. A zero display does not finalize the session.
- Optional history and mood failures cannot block Start or Stop. Stop remains directly available during active phases.

The transport, storage location, and exact DHF accessibility acceptance criteria remain to be confirmed with the team.
