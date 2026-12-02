"""Simulation-only ZNERV protocol gateway. No automatic command retries."""
import json
import queue
import threading
import time
import uuid

class Gateway:
    def __init__(self, transport, observer=None, diagnostic=None):
        self.transport = transport
        self.observer = observer
        self.diagnostic = diagnostic
        self.invalid_reported = 0.0
        self.pending = {}
        self.lock = threading.Lock()
        self.write_lock = threading.Lock()
        self.stop_event = threading.Event()
        self.status = None
        self.last_status = 0.0
        self.events = queue.Queue(maxsize=100)
        self.last_session_end = None
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.heartbeat = threading.Thread(target=self._heartbeat, daemon=True)

    def open(self):
        self.reader.start()
        try:
            info = self.command('GET_INFO')
            if info.get('type') != 'INFO' or info.get('protocolVersion') != 1 or info.get('simulation') is not True or info.get('physicalOutputEnabled') is not False:
                raise RuntimeError('Only protocol v1 simulation firmware is supported')
            if self.command('HEARTBEAT').get('type') != 'ACK':
                raise RuntimeError('Heartbeat rejected')
            status = self.command('STATUS')
            if status.get("type") != "STATUS" or status.get("physicalOutputEnabled") is not False:
                raise RuntimeError("Simulation status required")
            self.heartbeat.start()
            return info
        except Exception:
            self.close()
            raise

    def _read(self):
        while not self.stop_event.is_set():
            try:
                raw = self.transport.readline()
                if not raw: continue
                d = json.loads(raw)
                if not isinstance(d, dict): raise ValueError("Expected object")
            except (ValueError, UnicodeError):
                if time.monotonic()-self.invalid_reported >= 5:
                    self.invalid_reported=time.monotonic()
                    if self.diagnostic: self.diagnostic('INVALID_MESSAGE',{})
                continue
            except Exception:
                self.stop_event.set()
                if self.diagnostic: self.diagnostic("TRANSPORT_READ_ERROR",{})
                break
            if self.observer:
                try: self.observer(d)
                except Exception:
                    self.stop_event.set(); break
            with self.lock:
                if d.get('type') == 'STATUS':
                    self.status = d; self.last_status = time.monotonic()
                if d.get('type') == 'SESSION_ENDED':
                    if self.events.full():
                        try: self.events.get_nowait()
                        except queue.Empty: pass
                    self.events.put_nowait(d); self.last_session_end = d
                q = self.pending.get(d.get('commandId'))
                if q is not None: q.put(d)

    def command(self, command, timeout=2, command_id=None, **fields):
        if self.stop_event.is_set(): raise ConnectionError('Gateway closed')
        cid = command_id or uuid.uuid4().hex
        payload = {**fields, 'command': command, 'commandId': cid}
        if command == 'START' and (not self.snapshot()['connected'] or not self.status or self.status.get('simulation') is not True or self.status.get('physicalOutputEnabled') is not False):
            raise RuntimeError('Simulation status required')
        q = queue.Queue()
        with self.lock:
            if cid in self.pending: raise RuntimeError("Command already pending")
            self.pending[cid] = q
        try:
            with self.write_lock: self.transport.write((json.dumps(payload)+'\n').encode())
            try:
                reply = q.get(timeout=timeout)
                expected = {"STATUS": "STATUS", "GET_INFO": "INFO"}.get(command, "ACK")
                if reply.get("simulation") is not True or reply.get("type") not in (expected, "NACK"):
                    raise RuntimeError("Unexpected protocol reply")
                if expected == "ACK" and reply.get("command") != command:
                    raise RuntimeError("Mismatched command reply")
                return reply
            except queue.Empty: raise TimeoutError(f'{command} {cid}: outcome unknown; do not replay') from None
        finally:
            with self.lock: self.pending.pop(cid, None)

    def _heartbeat(self):
        while not self.stop_event.wait(1):
            try: self.command('HEARTBEAT', timeout=1)
            except Exception: pass  # freshness is derived from received status, not sent messages

    def snapshot(self):
        with self.lock:
            return {'connected': not self.stop_event.is_set() and time.monotonic()-self.last_status < 3,
                    'status': dict(self.status) if self.status else None,
                    'lastSessionEnd': dict(self.last_session_end) if self.last_session_end else None}

    def close(self):
        self.stop_event.set()
        try: self.transport.close()
        finally:
            for thread in (self.reader,self.heartbeat):
                if thread.is_alive() and thread is not threading.current_thread(): thread.join(timeout=3)

class SerialTransport:
    def __init__(self, port):
        import serial
        self.serial = serial.Serial(port, 115200, timeout=.2, write_timeout=1)
        time.sleep(2) # board may reset when opening USB
        self.buffer = bytearray()
    def write(self, data): self.serial.write(data)
    def readline(self):
        self.buffer.extend(self.serial.read_until(b'\n', 4096))
        if len(self.buffer)>8192: self.buffer.clear(); return b''
        if b'\n' not in self.buffer: return b''
        line, _, rest = self.buffer.partition(b'\n'); self.buffer = bytearray(rest)
        return bytes(line)
    def close(self): self.serial.close()
