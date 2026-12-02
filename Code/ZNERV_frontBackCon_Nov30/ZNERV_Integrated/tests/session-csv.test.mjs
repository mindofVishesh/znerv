import test from 'node:test';
import assert from 'node:assert/strict';
import { sessionsToCsv } from '../src/records/sessionCsv.ts';
const record = { id:'ble-123', startedAt:'2026-12-02T12:00:00Z', endedAt:null, observedDurationSeconds:42, requestedCurrentMa:2.5, outcome:'unknown', reason:'Lost, then "unknown"', beforeMood:'Okay', afterMood:null, provenance:'device-reported' };
test('CSV exports fields, quotes and unknown outcome', () => {
  const csv = sessionsToCsv([record]);
  assert.match(csv, /"observed_duration_seconds"/);
  assert.match(csv, /"42","2.5","unknown","Lost, then ""unknown"""/);
  assert.match(csv, /"device-reported","false"\r\n$/);
});
test('CSV escapes spreadsheet formula text', () => {
  assert.ok(sessionsToCsv([{...record, reason:'=1+1'}]).includes(`"'=1+1"`));
});
test('CSV retains header for empty history', () => {
  assert.equal(sessionsToCsv([]).trim().split('\r\n').length, 1);
});
