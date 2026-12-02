"""SQLite persistence for local simulation only; timestamps are host observations."""
import sqlite3, json, threading
from diagnostics import CATALOG
from contextlib import contextmanager
from datetime import datetime, timezone
from pathlib import Path

def now(): return datetime.now(timezone.utc).isoformat()

class Store:
    def __init__(self, path):
        self.lock = threading.RLock()
        if path != ':memory:': Path(path).parent.mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(path, check_same_thread=False)
        self.db.row_factory = sqlite3.Row
        with self.tx() as db:
            db.executescript('''
            CREATE TABLE IF NOT EXISTS sessions(id TEXT PRIMARY KEY, startedAt TEXT NOT NULL, endedAt TEXT, observedDurationSeconds INTEGER NOT NULL DEFAULT 0, outcome TEXT NOT NULL, reason TEXT, beforeMood TEXT, afterMood TEXT, provenance TEXT NOT NULL DEFAULT 'simulated', requestedCurrentMa REAL);
            CREATE TABLE IF NOT EXISTS settings(key TEXT PRIMARY KEY, value TEXT);
            CREATE TABLE IF NOT EXISTS commands(id TEXT PRIMARY KEY, fingerprint TEXT NOT NULL, createdAt TEXT NOT NULL, result TEXT);
            CREATE TABLE IF NOT EXISTS diagnostics(id INTEGER PRIMARY KEY, observedAt TEXT NOT NULL, code TEXT NOT NULL, severity TEXT NOT NULL, source TEXT NOT NULL, sessionId TEXT, details TEXT NOT NULL);
            CREATE TABLE IF NOT EXISTS events(id INTEGER PRIMARY KEY, observedAt TEXT NOT NULL, kind TEXT NOT NULL, sessionId TEXT, payload TEXT NOT NULL);
            ''')
            db.execute("UPDATE sessions SET outcome='unknown', reason='Backend restarted before terminal event' WHERE outcome='in-progress'")
        self.previous = None
        self.previous_fault = None
        self.connection_state = None
    @contextmanager
    def tx(self):
        with self.lock, self.db: yield self.db
    def close(self):
        with self.lock: self.db.close()
    def event(self, db, kind, data):
        db.execute('INSERT INTO events(observedAt,kind,sessionId,payload) VALUES(?,?,?,?)',(now(),kind,data.get('sessionId'),json.dumps(data)))
    def _diagnostic(self, db, code, details):
        severity, source = CATALOG[code]
        db.execute('INSERT INTO diagnostics(observedAt,code,severity,source,sessionId,details) VALUES(?,?,?,?,?,?)', (now(),code,severity,source,details.get('sessionId'),json.dumps(details)))
    def diagnostic(self, code, details=None):
        with self.tx() as db: self._diagnostic(db,code,details or {})
    def connection(self, fresh, sid=None):
        with self.tx() as db:
            if fresh != self.connection_state:
                if not fresh: self._diagnostic(db,'STATUS_STALE',{'sessionId':sid})
                elif self.connection_state is False: self._diagnostic(db,'STATUS_RECOVERED',{'sessionId':sid})
                self.connection_state = fresh
            if not fresh: db.execute("UPDATE sessions SET outcome='unknown',reason='Device reporting unavailable' WHERE outcome='in-progress'")
    def diagnostic_records(self, limit=100, severity=None, before=None):
        clauses=[]; params=[]
        if severity: clauses.append('severity=?'); params.append(severity)
        if before is not None: clauses.append('id<?'); params.append(before)
        where=' WHERE '+' AND '.join(clauses) if clauses else ''
        with self.tx() as db:
            rows=[dict(r) for r in db.execute('SELECT * FROM diagnostics'+where+' ORDER BY id DESC LIMIT ?',(*params,limit+1))]
        more=len(rows)>limit; rows=rows[:limit]
        for row in rows: row['details']=json.loads(row['details'])
        return {'items':rows,'nextBefore':rows[-1]['id'] if more else None}
    def observe(self, data):
        if data.get('simulation') is not True: return
        kind=data.get('type'); sid=data.get('sessionId')
        with self.tx() as db:
            if kind=='STATUS':
                phase=data.get('state'); fault=data.get('fault'); key=(sid,phase,fault)
                if fault != self.previous_fault:
                    if fault: self._diagnostic(db, fault if fault in ('HEARTBEAT_TIMEOUT','USER_ESTOP') else 'DEVICE_FAULT_REPORTED', {'sessionId':sid,'reportedFault':fault,'simulation':True})
                    elif self.previous_fault: self._diagnostic(db,'DEVICE_FAULT_CLEARED',{'sessionId':sid,'previousFault':self.previous_fault,'simulation':True})
                    self.previous_fault=fault
                if key!=self.previous:
                    self.event(db,'STATUS_TRANSITION',data); self.previous=key
                if sid and phase in ('RAMP_UP','RUNNING','RAMP_DOWN'):
                    elapsed=max(0,min(1260,int(data.get('elapsedSeconds') or 0)))
                    if not db.execute('SELECT 1 FROM sessions WHERE id=?',(sid,)).fetchone():
                        mood=db.execute("SELECT value FROM settings WHERE key='beforeMood'").fetchone()
                        db.execute('INSERT INTO sessions(id,startedAt,outcome,observedDurationSeconds,beforeMood,requestedCurrentMa) VALUES(?,?,?,?,?,?)',(sid,now(),'in-progress',elapsed,mood[0] if mood else None,data.get('targetCurrentMa')))
                        db.execute("DELETE FROM settings WHERE key='beforeMood'")
                    db.execute("UPDATE sessions SET observedDurationSeconds=max(observedDurationSeconds,?), outcome='in-progress',reason=NULL WHERE id=? AND outcome IN ('in-progress','unknown')",(elapsed,sid))
            elif kind=='SESSION_ENDED' and sid:
                self.event(db,kind,data)
                outcome={'COMPLETED':'completed','STOPPED':'stopped-by-user','INTERRUPTED':'fault'}.get(data.get('outcome'),'unknown')
                elapsed=max(0,min(1260,int(data.get('elapsedMs',0)//1000)))
                db.execute('INSERT OR IGNORE INTO sessions(id,startedAt,outcome) VALUES(?,?,?)',(sid,now(),'unknown'))
                db.execute("UPDATE sessions SET endedAt=?,outcome=?,reason=?,observedDurationSeconds=? WHERE id=? AND outcome IN ('in-progress','unknown')",(now(),outcome,data.get('reason'),elapsed,sid))
    def mark_unknown(self, reason):
        with self.tx() as db:
            db.execute("UPDATE sessions SET outcome='unknown',reason=? WHERE outcome='in-progress'",(reason,))
    def records(self):
        with self.tx() as db:
            mood=db.execute("SELECT value FROM settings WHERE key='beforeMood'").fetchone()
            return {'version':1,'sessions':[dict(r) for r in db.execute('SELECT * FROM sessions ORDER BY startedAt DESC LIMIT 500')], 'pendingBeforeMood':mood[0] if mood else None}
    def mood(self, value, sid=None):
        with self.tx() as db:
            if sid is None: db.execute("INSERT INTO settings VALUES('beforeMood',?) ON CONFLICT(key) DO UPDATE SET value=excluded.value",(value,))
            elif not db.execute("UPDATE sessions SET afterMood=? WHERE id=? AND outcome NOT IN ('in-progress','unknown')",(value,sid)).rowcount: return False
            return True
    def reserve(self, cid, fingerprint):
        fp=json.dumps(fingerprint)
        with self.tx() as db:
            r=db.execute('SELECT fingerprint,result FROM commands WHERE id=?',(cid,)).fetchone()
            if r: return ('conflict',None) if r[0]!=fp else ('existing',json.loads(r[1]) if r[1] else None)
            db.execute('INSERT INTO commands VALUES(?,?,?,NULL)',(cid,fp,now())); return ('new',None)
    def finish_command(self,cid,result):
        with self.tx() as db:
            db.execute('UPDATE commands SET result=? WHERE id=?',(json.dumps(result),cid))
            code={'unknown':'COMMAND_OUTCOME_UNKNOWN','rejected':'COMMAND_REJECTED'}.get(result.get('outcome'))
            if code: self._diagnostic(db,code,{'commandId':cid,'command':result.get('command'),'error':result.get('error')})
    def audit(self, table):
        if table not in ('events','commands'): raise ValueError('Invalid table')
        with self.tx() as db: return [dict(r) for r in db.execute(f'SELECT * FROM {table} ORDER BY rowid DESC LIMIT 500')]

    def export_diagnostics(self):
        with self.tx() as db:
            rows=[dict(r) for r in db.execute('SELECT * FROM diagnostics ORDER BY id DESC')]
        for row in rows: row['details']=json.loads(row['details'])
        return {'exportedAt':now(),'simulation':True,'items':rows}
