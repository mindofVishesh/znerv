"""Local simulation API. Never enables physical output."""
from contextlib import asynccontextmanager
from threading import Lock, Thread, Event
from typing import Annotated, Literal
from pathlib import Path
import os
from store import Store
from diagnostics import UNAVAILABLE
from fastapi import FastAPI, HTTPException, Request, Query, Response
from fastapi.responses import JSONResponse
from auth import Auth, Login
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field, StrictFloat, StrictInt, ConfigDict
from gateway import Gateway, SerialTransport
from mock_device import MockTransport

TARGETS = (1.5, 2, 2.5, 3, 3.5, 4)
class Command(BaseModel):
    model_config = ConfigDict(extra='forbid')
    commandId: Annotated[str, Field(min_length=1, max_length=64, pattern=r'^[A-Za-z0-9_-]+$')]
class Start(Command):
    targetCurrentMa: StrictFloat | StrictInt

class Mood(BaseModel):
    model_config = ConfigDict(extra="forbid")
    mood: Literal["Calm", "Okay", "Anxious", "Prefer not to say"] | None

def create_app(transport_factory=MockTransport, db_path=":memory:", require_auth=False):
    @asynccontextmanager
    async def lifespan(app):
        app.state.auth = Auth() if require_auth else None
        store = Store(db_path)
        app.state.store = store
        try:
            g = Gateway(transport_factory(), observer=store.observe, diagnostic=store.diagnostic)
            g.open()
        except Exception:
            g=None
            store.diagnostic("RECONNECT_FAILED")
        app.state.gateway = g
        app.state.lock = Lock()
        store.diagnostic('BACKEND_STARTED')
        stop_monitor=Event()
        def monitor():
            while not stop_monitor.wait(0.5):
                with app.state.lock:
                    current=app.state.gateway
                    snap=current.snapshot() if current else {"connected":False,"status":None}
                    store.connection(snap['connected'], (snap['status'] or {}).get('sessionId'))
        watcher=Thread(target=monitor,daemon=True); watcher.start()
        try: yield
        finally:
            stop_monitor.set(); watcher.join()
            if app.state.gateway: app.state.gateway.close()
            store.diagnostic("BACKEND_STOPPED")
            store.mark_unknown("Backend shut down before terminal event")
            store.close()
    app = FastAPI(title='ZNERV Simulation API', version='0.1.0', lifespan=lifespan)
    app.add_middleware(CORSMiddleware, allow_origins=['http://localhost:5173','http://127.0.0.1:5173'], allow_methods=['GET','POST'], allow_headers=['Content-Type'])
    @app.middleware('http')
    async def protect(request, call_next):
        path=request.url.path
        if require_auth and path.startswith('/api/'):
            if request.method not in ('GET','HEAD','OPTIONS'):
                origin=request.headers.get('origin')
                if origin and origin not in ('http://localhost:5173','http://127.0.0.1:5173','http://localhost:8000','http://127.0.0.1:8000'):
                    return JSONResponse({'detail':'Origin rejected'},403)
            if path not in ('/api/auth/login','/api/auth/status') and not request.app.state.auth.valid(request):
                return JSONResponse({'detail':'Authentication required'},401)
        response = await call_next(request)
        if path.startswith("/api/"): response.headers["Cache-Control"] = "no-store"
        return response
    @app.get('/api/auth/status')
    def auth_status(request: Request):
        return {'authenticated':not require_auth or request.app.state.auth.valid(request)}
    @app.post('/api/auth/login')
    def login(body: Login, request: Request, response: Response):
        if not require_auth: return {'authenticated':True}
        return request.app.state.auth.login(body,response)
    @app.post('/api/auth/logout')
    def logout(request: Request,response: Response):
        if not require_auth: return {'authenticated':True}
        return request.app.state.auth.logout(request,response)
    @app.get('/api/health')
    def health(request: Request):
        return {'service':'ZNERV','simulation':True,'deviceConnected':bool(request.app.state.gateway and request.app.state.gateway.snapshot()['connected'])}
    @app.get('/api/device/status')
    def status(request: Request):
        g=request.app.state.gateway
        snap=g.snapshot() if g else {'connected':False,'status':None,'lastSessionEnd':None}; s=snap['status']
        fresh=snap['connected'] and s is not None
        
        return {'connected':fresh,'statusFresh':fresh,'simulation':True,'physicalOutputEnabled':False,'ready':bool(fresh and s.get('state')=='IDLE' and s.get('heartbeatFresh') and not s.get('fault')),'lastSessionEnd':snap['lastSessionEnd'] if fresh else None,'status':s if fresh else None,'lastKnownStatus':s if not fresh else None}
    def execute(request, body, command):
        state=request.app.state
        fingerprint=(command, getattr(body,'targetCurrentMa',None))
        with state.lock:
            g=state.gateway
            base={'commandId':body.commandId,'command':command,'simulation':True,'physicalOutputConfirmed':False}
            kind,cached=state.store.reserve(body.commandId,fingerprint)
            if kind=='conflict': raise HTTPException(409,detail={'error':'COMMAND_ID_CONFLICT'})
            if kind=='existing': return cached or {**base,'outcome':'unknown','error':'PREVIOUS_COMMAND_UNRESOLVED'}
            def record(result):
                state.store.finish_command(body.commandId,result); return result
            if command=='START':
                if body.targetCurrentMa not in TARGETS: return record({**base,'outcome':'rejected','error':'INVALID_TARGET'})
                if not status(request)['ready']: return record({**base,'outcome':'rejected','error':'DEVICE_NOT_READY'})
            if not g or not g.snapshot()['connected']: return record({**base,'outcome':'unknown','error':'DEVICE_DISCONNECTED'})
            try:
                fields={'targetCurrentMa':body.targetCurrentMa} if command=='START' else {}
                reply=g.command(command,command_id=body.commandId,**fields)
            except (TimeoutError,ConnectionError,OSError,RuntimeError):
                # Do not permit another start from a pre-command idle snapshot.
                with g.lock: g.last_status = 0.0
                return record({**base,'outcome':'unknown','error':'COMMAND_OUTCOME_UNKNOWN'})
            if reply.get('type')=='NACK': return record({**base,'outcome':'rejected','error':reply.get('error'),'deviceReply':reply})
            if reply.get('type')!='ACK' or reply.get('command')!=command or reply.get('simulation') is not True: return record({**base,'outcome':'unknown','error':'UNEXPECTED_REPLY'})
            result=record({**base,'outcome':'accepted','deviceReply':reply})
            # Refresh authoritative phase before allowing another request.
            try:
                refreshed = g.command('STATUS')
                if refreshed.get('type') != 'STATUS' or refreshed.get('physicalOutputEnabled') is not False:
                    raise RuntimeError('Invalid status response')
            except Exception:
                with g.lock: g.last_status = 0.0
                state.store.diagnostic('STATUS_STALE', {'commandId':body.commandId})
            return result
    @app.post('/api/sessions/start')
    def start(body: Start,request: Request): return execute(request,body,'START')
    @app.post('/api/sessions/stop')
    def stop(body: Command,request: Request): return execute(request,body,'STOP')
    @app.post('/api/device/estop')
    def estop(body: Command,request: Request): return execute(request,body,'ESTOP')
    @app.post('/api/device/reset')
    def reset(body: Command,request: Request): return execute(request,body,'RESET')
    @app.get('/api/device/connection')
    def connection(request: Request):
        g=request.app.state.gateway
        snap=g.snapshot() if g else {'connected':False,'status':None}
        return {'attached':g is not None,'connected':snap['connected'],
                'canDisconnect':bool(snap['connected'] and (snap['status'] or {}).get('state')=='IDLE'),
                'canReconnect':not snap['connected']}
    @app.post('/api/device/disconnect')
    def disconnect(request: Request):
        state=request.app.state
        with state.lock:
            g=state.gateway
            if not g: return {'attached':False}
            try: reply=g.command('STATUS')
            except Exception: raise HTTPException(409,'Unable to confirm idle state')
            snap=g.snapshot()
            if not snap['connected'] or reply.get('type')!='STATUS' or reply.get('state')!='IDLE' or reply.get('physicalOutputEnabled') is not False or (snap['status'] or {}).get('state')!='IDLE':
                raise HTTPException(409,'Fresh idle status required for intentional disconnect')
            state.gateway=None
            g.close()
            state.store.diagnostic('DEVICE_DISCONNECTED')
            return {'attached':False}
    @app.post('/api/device/reconnect')
    def reconnect(request: Request):
        state=request.app.state
        with state.lock:
            old=state.gateway
            if old and old.snapshot()['connected']: raise HTTPException(409,'Already connected')
            state.gateway=None
            if old: old.close()
            try:
                new=Gateway(transport_factory(),observer=state.store.observe,diagnostic=state.store.diagnostic)
                new.open()
            except Exception:
                state.store.diagnostic('RECONNECT_FAILED')
                raise HTTPException(503,'Unable to establish simulation connection')
            state.gateway=new
            state.store.diagnostic('DEVICE_RECONNECTED')
            return {'attached':True,'connected':new.snapshot()['connected']}
    @app.get('/api/diagnostics/export')
    def export_diagnostics(request: Request):
        return JSONResponse(request.app.state.store.export_diagnostics(),headers={'Content-Disposition':'attachment; filename="znerv-diagnostics.json"','Cache-Control':'no-store'})
    @app.get('/api/sessions')
    def sessions(request: Request):
        status(request)
        return request.app.state.store.records()
    @app.post('/api/mood/before')
    def before(body: Mood, request: Request):
        with request.app.state.lock:
            if not status(request)['ready']: raise HTTPException(409,detail='Device not ready')
            request.app.state.store.mood(body.mood)
        return {'saved':True}
    @app.post('/api/sessions/{session_id}/mood')
    def after(session_id: str, body: Mood, request: Request):
        if not request.app.state.store.mood(body.mood,session_id): raise HTTPException(409,detail='Session not confirmed ended')
        return {'saved':True}
    @app.get('/api/audit/commands')
    def commands(request: Request): return request.app.state.store.audit('commands')
    @app.get('/api/audit/events')
    def events(request: Request): return request.app.state.store.audit('events')
    @app.get('/api/diagnostics')
    def diagnostics(request: Request, limit: int=Query(100,ge=1,le=500), severity: Literal['info','warning','error'] | None=None, before: int | None=Query(None,ge=1)):
        return request.app.state.store.diagnostic_records(limit,severity,before)
    @app.get('/api/diagnostics/capabilities')
    def capabilities(): return {'simulation':True,'electricalMonitoringAvailable':False,'unavailableFaultDetection':UNAVAILABLE}
    return app
def configured_transport():
    mode = os.getenv('ZNERV_TRANSPORT', 'mock').lower()
    if mode == 'mock': return MockTransport()
    if mode == 'serial': return SerialTransport(os.environ['ZNERV_SERIAL_PORT'])
    if mode == 'ble':
        from ble_transport import BleTransport
        return BleTransport(os.environ['ZNERV_BLE_ADDRESS'])
    raise ValueError('Unknown ZNERV_TRANSPORT; expected mock, serial or ble')

app=create_app(transport_factory=configured_transport, db_path=str(Path(__file__).parent / 'data' / 'znerv.sqlite3'), require_auth=True)
