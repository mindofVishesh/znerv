"""BLE transport for the disconnected-output simulator only."""
import asyncio
import concurrent.futures
import queue
import threading

SERVICE = 'b7e10001-7c42-4f6a-a7b2-8c4e00000001'
RX = 'b7e10002-7c42-4f6a-a7b2-8c4e00000001'
TX = 'b7e10003-7c42-4f6a-a7b2-8c4e00000001'

class BleTransport:
    def __init__(self, address):
        if not address: raise ValueError('Explicit ZNERV_BLE_ADDRESS required')
        self.address = address
        self.loop = asyncio.new_event_loop()
        self.lines = queue.Queue(maxsize=256)
        self.buffer = bytearray()
        self.failed = threading.Event()
        self.client = None
        self.thread = threading.Thread(target=self.loop.run_forever, daemon=True)
        self.thread.start()
        try: self._run(self._connect(), 25)
        except Exception:
            self.close(); raise

    def _run(self, coro, timeout):
        future = asyncio.run_coroutine_threadsafe(coro, self.loop)
        try: return future.result(timeout)
        except concurrent.futures.TimeoutError:
            future.cancel(); self.failed.set(); raise TimeoutError('BLE operation timed out') from None
        except Exception as exc:
            self.failed.set(); raise ConnectionError('BLE operation failed') from exc

    async def _connect(self):
        from bleak import BleakClient, BleakScanner
        device = await BleakScanner.find_device_by_address(self.address, timeout=10, service_uuids=[SERVICE])
        if device is None: raise ConnectionError('Configured BLE device not found')
        self.client = BleakClient(device, disconnected_callback=lambda _: self.failed.set())
        await self.client.connect()
        if self.client.services.get_service(SERVICE) is None: raise ConnectionError('Missing ZNERV service')
        await self.client.start_notify(TX, self._notification)

    def _notification(self, _, data):
        if self.failed.is_set(): return
        self.buffer.extend(data)
        while b'\n' in self.buffer:
            line, _, rest = self.buffer.partition(b'\n'); self.buffer = bytearray(rest)
            if len(line)>4096: self.failed.set(); return
            try: self.lines.put_nowait(bytes(line))
            except queue.Full: self.failed.set(); return
        if len(self.buffer)>4096: self.failed.set()

    async def _write(self, data):
        for i in range(0,len(data),20):
            if self.failed.is_set(): raise ConnectionError('BLE disconnected')
            await self.client.write_gatt_char(RX, data[i:i+20], response=True)

    def write(self, data):
        if self.failed.is_set(): raise ConnectionError('BLE unavailable')
        if len(data)>512 or not data.endswith(b'\n'): raise ValueError('Invalid BLE frame')
        self._run(self._write(data), 4)

    def readline(self):
        if self.failed.is_set(): raise ConnectionError('BLE unavailable')
        try: return self.lines.get(timeout=.2)
        except queue.Empty: return b''

    async def _disconnect(self):
        if self.client and self.client.is_connected: await self.client.disconnect()

    def close(self):
        self.failed.set()
        if self.thread.is_alive():
            try: self._run(self._disconnect(),5)
            except Exception: pass
            self.loop.call_soon_threadsafe(self.loop.stop)
            self.thread.join(6)
            if not self.thread.is_alive(): self.loop.close()

async def discover():
    from bleak import BleakScanner
    devices = await BleakScanner.discover(timeout=8, service_uuids=[SERVICE])
    for d in devices: print(d.address, d.name)

if __name__ == '__main__': asyncio.run(discover())
