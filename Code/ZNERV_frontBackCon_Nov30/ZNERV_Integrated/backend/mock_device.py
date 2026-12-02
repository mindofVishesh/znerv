"""Host-side protocol simulator, not a firmware emulator or electrical model."""
import json, queue, time, threading
class MockTransport:
    def __init__(self):
        self.q=queue.Queue(); self.lock=threading.Lock(); self.closed=False
        self.state='IDLE'; self.target=2.5; self.session=None; self.fault=None
        self.started=0.; self.heartbeat=0.; self.down=None; self.final=0.; self.last=0.
    def emit(self, **d): self.q.put(json.dumps(d).encode()+b'\n')
    def active(self): return self.state in ('RAMP_UP','RUNNING','RAMP_DOWN')
    def status(self, cid=None):
        now=time.monotonic(); e=now-self.started if self.active() else self.final
        remaining=max(0,30-(now-self.down)) if self.down is not None else max(0,1260-e)
        d=dict(type='STATUS',protocolVersion=1,state=self.state,simulation=True,physicalOutputEnabled=False,targetCurrentMa=self.target,commandedCurrentMa=None,simulatedCurrentMa=None,measuredCurrentMa=None,measuredVoltageMv=None,monitoringAvailable=False,sessionId=self.session,fault=self.fault,elapsedSeconds=int(e),remainingSeconds=int(remaining) if self.active() else 0,heartbeatFresh=now-self.heartbeat<5)
        if cid: d['commandId']=cid
        self.emit(**d); self.last=now
    def finish(self,state,outcome,reason):
        if self.active():
            self.final=time.monotonic()-self.started
            self.emit(type='SESSION_ENDED',sessionId=self.session,outcome=outcome,reason=reason,elapsedMs=int(self.final*1000),simulation=True)
        self.state=state; self.status()
    def tick(self):
        now=time.monotonic(); old=self.state
        if self.active():
            e=now-self.started
            if now-self.heartbeat>=5: self.fault='HEARTBEAT_TIMEOUT'; self.finish('FAULT','INTERRUPTED',self.fault)
            elif self.down is not None:
                if now-self.down>=30: self.finish('IDLE','STOPPED','USER_STOP')
            elif e>=1260: self.finish('IDLE','COMPLETED','PROGRAM_COMPLETE')
            elif e>=1230: self.state='RAMP_DOWN'
            elif e>=30: self.state='RUNNING'
        if now-self.last>=1 or old!=self.state: self.status()
    def write(self,raw):
        with self.lock:
            if self.closed: raise ConnectionError('closed')
            self.tick(); d=json.loads(raw); c=d['command']; i=d['commandId']; err=None; msg='OK'
            if c=='GET_INFO': self.emit(type='INFO',commandId=i,protocolVersion=1,firmwareVersion='2.0.0-mock',simulation=True,physicalOutputEnabled=False,monitoringAvailable=False,totalDurationSeconds=1260,targetCurrentModesMa=[1.5,2,2.5,3,3.5,4]); return
            if c=='STATUS': self.status(i); return
            if c=='PING': msg='PONG'
            elif c=='HEARTBEAT': self.heartbeat=time.monotonic(); msg='HEARTBEAT_OK'
            elif c=='START':
                if self.state!='IDLE': err='DEVICE_NOT_IDLE'
                elif time.monotonic()-self.heartbeat>=5: err='HEARTBEAT_REQUIRED'
                elif d.get('targetCurrentMa') not in [1.5,2,2.5,3,3.5,4]: err='INVALID_TARGET'
                else: self.target=d['targetCurrentMa']; self.session=i; self.started=time.monotonic(); self.down=None; self.state='RAMP_UP'; msg='SIMULATION_STARTED'
            elif c=='STOP':
                if not self.active(): err='NO_ACTIVE_SESSION'
                else:
                    if self.state!='RAMP_DOWN': self.down=time.monotonic(); self.state='RAMP_DOWN'
                    msg='STOP_ACCEPTED'
            elif c=='ESTOP': self.fault='USER_ESTOP'; self.finish('EMERGENCY_STOP','INTERRUPTED',self.fault); msg='SIMULATION_STOPPED'
            elif c=='RESET':
                if self.state not in ('FAULT','EMERGENCY_STOP'): err='RESET_NOT_ALLOWED'
                else: self.state='IDLE'; self.fault=None; self.session=None; self.final=0; self.heartbeat=0; msg='RESET_OK'
            else: err='UNKNOWN_COMMAND'
            self.emit(type='NACK' if err else 'ACK',commandId=i,command=c,state=self.state,simulation=True,**({'error':err} if err else {'message':msg}))
            if c in ('START','STOP','RESET') and not err: self.status()
    def readline(self):
        with self.lock:
            if self.closed: raise ConnectionError('closed')
            self.tick()
        try: return self.q.get(timeout=.1)
        except queue.Empty: return b''
    def close(self): self.closed=True
