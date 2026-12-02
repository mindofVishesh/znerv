import { ConnectionControls } from "../components/ConnectionControls";
import { ConfirmDialog } from '../components/ConfirmDialog';
import { useState } from 'react';
import { CURRENT_TARGETS_MA, DEFAULT_CURRENT_TARGET_MA, formatCurrentTarget, isCurrentTargetMa, type CurrentTargetMa } from '../domain/currentTargets';
import { formatDuration, SESSION_SECONDS } from '../domain/session';
import { canRequestStart, canRequestStop, phaseLabel } from '../domain/sessionLogic';
import { useDeviceStatus } from '../hooks/useDeviceStatus';
import { apiGateway } from '../services/apiGateway';
import { StopDialog } from '../components/StopDialog';
import { MoodCheckIn } from '../components/MoodCheckIn';
import { useSessionRecords } from '../hooks/useSessionRecords';

const activePhases = new Set(['ramp-up','active','ramp-down','stop-pending']);
export function SessionPage() {
  const status = useDeviceStatus();
  const records = useSessionRecords();
  const latest = records.sessions[0];
  const [selectedCurrentMa, setSelectedCurrentMa] = useState<CurrentTargetMa>(DEFAULT_CURRENT_TARGET_MA);
  const [confirm, setConfirm] = useState<CurrentTargetMa | "start" | null>(null);
  const [showStopDialog, setShowStopDialog] = useState(false);
  const [announcement, setAnnouncement] = useState('');
  const [commandMessage, setCommandMessage] = useState('');
  const connected = status.connection === 'connected';
  const startEnabled = status.ready === true && canRequestStart(status.phase, connected);
  const stopEnabled = canRequestStop(status.phase, connected);
  const isActive = activePhases.has(status.phase);
  const selectionLocked = !['idle','completed','interrupted'].includes(status.phase) || showStopDialog || confirm !== null;
  const reportedTarget = status.requestedCurrentMa;
  const seconds = status.remainingSeconds;
  const hasTime = seconds !== null;
  const elapsed = status.elapsedSeconds ?? 0;
  const percent = hasTime ? Math.max(0, Math.min(100, elapsed / SESSION_SECONDS.total * 100)) : 0;
  const humanPhase = phaseLabel(status.phase);
  const isPending = status.phase === 'start-pending' || status.phase === 'stop-pending';
  const isUnknown = status.phase === 'unknown' || status.connection !== 'connected';

  async function startDemo() {
    setCommandMessage('Start request pending.');
    const result = await apiGateway.requestStart(selectedCurrentMa);
    setCommandMessage(result === 'accepted' ? 'ESP32 reported ramp-up after START. Actual current is unmeasured.' : result === 'rejected' ? 'Start rejected.' : 'Start outcome unknown; do not retry blindly.');
    setAnnouncement(`Start ${result}.`);
  }
  async function stopDemo() {
    setShowStopDialog(false);
    setCommandMessage('Stop request pending.');
    const result = await apiGateway.requestStop();
    setCommandMessage(result === 'accepted' ? 'ESP32 reported a 30-second graceful ramp-down after STOP. Physical current is unmeasured.' : result === 'rejected' ? 'STOP not accepted.' : 'Stop outcome unknown.');
    setAnnouncement(`Stop ${result}.`);
  }
  async function reset() { setCommandMessage(`Reset ${await apiGateway.reset()}. Await readiness.`); }
  async function emergency() { setShowStopDialog(false); setCommandMessage(`Software ESTOP command ${await apiGateway.emergencyStop()}. No physical shutdown verified.`); }
  return <main id="main-content" className="page-shell" tabIndex={-1}>
    <div className="page-heading"><p className="eyebrow">SESSION CARE</p><h1>Your session</h1><p>Bluetooth-connected ESP32 bench control with six nominal current settings.</p></div>
    <div className="demo-banner" role="note"><strong>ESP32 BLE BENCH TEST</strong><span>Connected directly to ZNERV-BENCH. Commanded modes are not measured current. Keep electrodes and stimulation circuit disconnected. DAC writes are disabled by default.</span></div>
    <div className="content-grid">
      <section className="session-card" aria-labelledby="session-overview">
        <div className="card-topline"><span className="phase-pill" data-phase={status.phase}>{humanPhase}</span><span className="mode-pill">ESP32 Bluetooth</span></div>
        <h2 className="section-title" id="session-overview">Session overview</h2>
        <fieldset className="current-control" disabled={selectionLocked}>
          <legend>Requested current target</legend>
          <p id="current-control-help">Select a nominal test target from 1.5 to 4.0 mA in 0.5 mA steps. This is not a measured or delivered current. Changes are disabled once a start is requested.</p>
          <div className="current-options" role="group" aria-describedby="current-control-help">
            {CURRENT_TARGETS_MA.map(value => <label className={`current-option ${selectedCurrentMa === value ? 'current-option-selected' : ''}`} key={value}>
              <input type="radio" name="requested-current" value={value} checked={selectedCurrentMa === value} onChange={() => setConfirm(value)} />
              <span>{formatCurrentTarget(value)}</span>
            </label>)}
          </div>
        </fieldset>
        <div className="target-feedback" role="status">{reportedTarget !== null && status.phase !== 'idle' && status.phase !== 'unknown'
          ? `Reported nominal session target: ${formatCurrentTarget(reportedTarget)}. Actual output: not measured.`
          : `Next nominal session target: ${formatCurrentTarget(selectedCurrentMa)}. No measured current is available.`}</div>
        <div className="timer" role="timer" aria-label={hasTime ? `ESP32-reported time remaining ${formatDuration(seconds)}` : 'Time unavailable'}>{hasTime ? formatDuration(seconds) : '--:--'}</div>
        <p className="timer-caption">{hasTime ? (isActive || isPending ? 'ESP32-reported time remaining' : 'Preset duration / last device value') : 'Device-backed time unavailable'}</p>
        <div className="phase-track" role="progressbar" aria-label="Reported session progress" aria-valuenow={hasTime ? Math.round(percent) : undefined} aria-valuemin={0} aria-valuemax={100} aria-valuetext={hasTime ? `${formatDuration(seconds)} remaining (device reported)` : 'Unavailable'}>
          <span className="phase-track-up" /><span className="phase-track-active" /><span className="phase-track-down" />
          {hasTime && <span className="progress-mask" style={{ left: `${percent}%` }} aria-hidden="true" />}
        </div>
        <div className="phase-labels"><span>30s ramp up</span><span>20m active</span><span>30s ramp down</span></div>
        <div className="session-actions">
          {startEnabled && <button type="button" className="button button-start" onClick={() => setConfirm("start")}>Start session</button>}
          {stopEnabled && <button type="button" className="button button-stop" onClick={() => setShowStopDialog(true)}>Stop session</button>}
          {isPending && <button type="button" className="button button-secondary" disabled>{status.phase === 'start-pending' ? 'Start pending…' : 'Stop pending…'}</button>}
          {status.phase === 'completed' && <p className="result-message" role="status">Device reports idle after ramp-down. This does not confirm physical device output.</p>}
          {status.phase === 'interrupted' && <p className="result-message" role="status">The reported session was interrupted. See History for the saved simulated record.</p>}
          {isUnknown && <p className="result-message">Controls unavailable while reporting is unknown or disconnected.</p>}
        </div>
        <p className="control-helper">{isActive ? 'STOP ramps the commanded value to zero over 30 seconds; ESTOP commands zero immediately. Physical output remains unverified.' : 'One 21-minute program. Select the nominal target before starting.'}</p>
        {commandMessage && <div className="command-feedback" role="status">{commandMessage}</div>}
        <div className="sr-only" aria-live="polite" aria-atomic="true">{announcement}</div>
      </section>
      <aside className="side-card" aria-labelledby="device-heading">
        <div className="side-icon" aria-hidden="true">⌁</div>
        <h2 id="device-heading">Connection &amp; safety</h2>
        <div className="status-line"><span className="status-dot" data-connection={status.connection} aria-hidden="true"/><strong>{connected ? 'ESP32 connected' : status.connection === 'fault' ? 'ESP32 reports fault' : 'Not connected'}</strong></div>
        <p>{connected ? 'ESP32 Bluetooth telemetry only. Electrical output cannot be inferred.' : 'ESP32 not connected; physical output status is unknown.'}</p>
        <div className="status-detail"><span>Adapter</span><strong>Bluetooth LE</strong></div>
        <div className="status-detail"><span>Reported phase</span><strong>{humanPhase}</strong></div>
        <div className="status-detail"><span>Data source</span><strong>{status.provenance}</strong></div>
        <div className="status-detail"><span>Requested target</span><strong>{reportedTarget !== null && isCurrentTargetMa(reportedTarget) ? formatCurrentTarget(reportedTarget) : 'Not requested'}</strong></div>
        <div className="status-detail"><span>Measured current</span><strong>Unavailable</strong></div>
        <div className="status-detail"><span>Physical output</span><strong>Unknown</strong></div>
        {status.faultMessage && <div className="fault-notice" role="alert">{status.faultMessage}</div>}
        <div className="demo-controls"><h3>Bench controls</h3><p>Commands are sent to the ESP32. This is not an independent hardware safety system.</p>
          <button className="button button-secondary" type="button" onClick={() => void apiGateway.refresh()}>Refresh status</button>
          {status.connection === 'fault' && <button className="button button-secondary" type="button" onClick={reset}>Reset controller</button>}
          {connected && (isActive || isPending) && <button className="button button-stop" type="button" disabled={isPending} onClick={emergency}>Send software ESTOP</button>}
        </div>
        <ConnectionControls />
      </aside>
    </div>
    <div className="session-checkin">
      {connected && (status.phase === 'idle' || status.phase === 'completed' || status.phase === 'interrupted') && <MoodCheckIn kind="before" key={`before-${latest?.id ?? 'new'}`}/>}
      {latest && latest.outcome !== 'in-progress' && latest.outcome !== 'unknown' && status.phase !== 'idle' && <MoodCheckIn kind="after" sessionId={latest.id} key={`after-${latest.id}`}/>}
    </div>
    <p className="disclaimer">ZNERV is an unvalidated engineering prototype, not a clinically approved treatment. Do not connect experimental stimulation hardware to a person.</p>
    {confirm !== null && <ConfirmDialog title={confirm === "start" ? "Start ESP32 bench session?" : "Change nominal target?"} description={confirm === "start" ? `Start ESP32 bench test at ${formatCurrentTarget(selectedCurrentMa)}? Physical current is not measured.` : `Select ${formatCurrentTarget(confirm)} for the next bench session?`} onCancel={()=>setConfirm(null)} onConfirm={()=>{const choice=confirm;setConfirm(null);if(choice === "start"){if(startEnabled)void startDemo();}else if(["idle","completed","interrupted"].includes(status.phase))setSelectedCurrentMa(choice);}}/>}
    {showStopDialog && <StopDialog onCancel={() => setShowStopDialog(false)} onConfirm={stopDemo}/>}
  </main>;
}
