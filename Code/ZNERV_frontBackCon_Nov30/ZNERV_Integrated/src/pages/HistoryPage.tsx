import { downloadSessionCsv } from '../records/sessionCsv';
import { useState } from 'react';
import { MoodCheckIn } from '../components/MoodCheckIn';
import { formatDuration } from '../domain/session';
import { formatCurrentTarget, isCurrentTargetMa } from '../domain/currentTargets';
import { useSessionRecords } from '../hooks/useSessionRecords';
import type { RecordOutcome, SessionRecord } from '../records/sessionRecords';

const outcomeLabels: Record<RecordOutcome,string> = {
  'in-progress':'In progress', completed:'Completed',
  'stopped-by-user':'Stopped by user', fault:'Reported fault', unknown:'Outcome unknown',
};
function displayDate(iso: string) {
  const parsed = new Date(iso);
  return Number.isNaN(parsed.getTime()) ? 'Date unavailable' : new Intl.DateTimeFormat(undefined, { dateStyle:'medium', timeStyle:'short' }).format(parsed);
}
function Detail({record}: {record: SessionRecord}) {
  return <div className="record-details">
    <dl>
      <div><dt>Started</dt><dd>{displayDate(record.startedAt)}</dd></div>
      <div><dt>End time</dt><dd>{record.endedAt ? displayDate(record.endedAt) : 'Not confirmed'}</dd></div>
      <div><dt>Requested current target</dt><dd>{isCurrentTargetMa(record.requestedCurrentMa) ? formatCurrentTarget(record.requestedCurrentMa) : 'Not recorded'}</dd></div>
      <div><dt>Observed duration</dt><dd>{formatDuration(record.observedDurationSeconds)}</dd></div>
      <div><dt>Outcome</dt><dd>{outcomeLabels[record.outcome]}</dd></div>
      <div><dt>Interruption reason</dt><dd>{record.reason ?? 'None recorded'}</dd></div>
      <div><dt>Before mood</dt><dd>{record.beforeMood ?? 'Not recorded'}</dd></div>
      <div><dt>After mood</dt><dd>{record.afterMood ?? 'Not recorded'}</dd></div>
      <div><dt>Source</dt><dd>{record.provenance === "device-reported" ? "ESP32" : "Legacy record"}</dd></div>
    </dl>
    {record.outcome !== 'in-progress' && record.outcome !== 'unknown' && <MoodCheckIn key={record.id} kind="after" sessionId={record.id}/>}
  </div>;
}
export function HistoryPage() {
  const {sessions,error,loading} = useSessionRecords();
  const [expanded, setExpanded] = useState<string | null>(null);
  return <main id="main-content" className="page-shell" tabIndex={-1}>
    <div className="page-heading"><p className="eyebrow">SESSION RECORDS</p><h1>Session history</h1><p>Review recorded sessions, timing, outcomes, and optional check-ins.</p></div>
    <div className="demo-banner" role="note"><strong>BROWSER-LOCAL RECORDS</strong><span>Session history is stored in this browser.</span></div>
    <div className="history-export"><button type="button" className="button button-secondary" disabled={loading || sessions.length === 0 || Boolean(error)} onClick={() => downloadSessionCsv(sessions)}>Export session history to CSV</button><p>Exports all saved sessions, including optional mood check-ins. Keep exported data private.</p></div>
    {error && <p role="alert">{error}</p>}
    {loading ? <p role="status">Loading history…</p> : sessions.length === 0 && error ? <p>History cannot be retrieved.</p> : sessions.length === 0 ? <section className="session-card empty-state" aria-labelledby="history-title"><div className="side-icon" aria-hidden="true">▤</div><h2 id="history-title">No sessions yet</h2><p>Connect the ESP32 and start a session. This page will show saved records once a start is confirmed.</p></section> :
    <section className="session-card history-card" aria-label="Recorded sessions"><p className="history-count">{sessions.length} {sessions.length === 1 ? 'session' : 'sessions'} recorded</p><ul className="record-list">{sessions.map(r => <li className="record-item" key={r.id}>
      <button type="button" aria-expanded={expanded === r.id} aria-controls={`details-${r.id}`} className="record-trigger" onClick={() => setExpanded(expanded === r.id ? null : r.id)}>
        <span><strong>{displayDate(r.startedAt)}</strong><span className="record-outcome" data-outcome={r.outcome}>{outcomeLabels[r.outcome]}</span></span>
        <span className="record-trailing"><span>{formatDuration(r.observedDurationSeconds)} observed</span><span aria-hidden="true">{expanded === r.id ? '−' : '+'}</span></span>
      </button>
      {expanded === r.id && <div id={`details-${r.id}`}><Detail record={r}/></div>}
    </li>)}</ul></section>}
    <p className="disclaimer">Duration is based on recorded session timing.</p>
  </main>;
}
