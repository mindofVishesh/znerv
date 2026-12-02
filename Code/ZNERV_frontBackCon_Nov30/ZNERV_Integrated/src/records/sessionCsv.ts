import type { SessionRecord } from './sessionRecords.ts';

const columns = ['session_id','started_at','ended_at','observed_duration_seconds','requested_current_ma','outcome','interruption_reason','before_mood','after_mood','provenance','electrical_output_verified'];

function csvCell(value: string | number | null | undefined): string {
  let text = String(value ?? '');
  // Prevent spreadsheet formula evaluation for text fields, including legacy records.
  if (typeof value === 'string' && /^[\s\uFEFF]*[=+\-@\t\r\n]/.test(text)) text = "'" + text;
  return '"' + text.replace(/"/g, '""') + '"';
}

export function sessionsToCsv(sessions: readonly SessionRecord[]): string {
  const rows = sessions.map(r => [r.id, r.startedAt, r.endedAt, r.observedDurationSeconds,
    r.requestedCurrentMa, r.outcome, r.reason, r.beforeMood, r.afterMood, r.provenance, 'false']);
  return [columns, ...rows].map(row => row.map(csvCell).join(',')).join('\r\n') + '\r\n';
}

export function downloadSessionCsv(sessions: readonly SessionRecord[]): void {
  const url = URL.createObjectURL(new Blob(['\uFEFF', sessionsToCsv(sessions)], { type: 'text/csv;charset=utf-8' }));
  const link = document.createElement('a');
  link.href = url;
  link.download = `znerv-session-history-${new Date().toISOString().slice(0, 10)}.csv`;
  document.body.appendChild(link);
  link.click();
  link.remove();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}
