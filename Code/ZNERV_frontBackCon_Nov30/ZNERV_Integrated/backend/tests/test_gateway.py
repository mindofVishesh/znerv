import unittest,time
from gateway import Gateway
from mock_device import MockTransport
class Tests(unittest.TestCase):
    def setUp(self): self.g=Gateway(MockTransport()); self.g.open()
    def tearDown(self): self.g.close()
    def test_ping(self): self.assertEqual(self.g.command('PING')['message'],'PONG')
    def test_start(self):
        self.assertEqual(self.g.command('START',targetCurrentMa=2.5)['state'],'RAMP_UP')
        s=self.g.command('STATUS'); self.assertIsNone(s['measuredCurrentMa']); self.assertFalse(s['physicalOutputEnabled'])
    def test_invalid(self): self.assertEqual(self.g.command('START',targetCurrentMa=2.7)['error'],'INVALID_TARGET')
    def test_busy(self):
        self.g.command('START',targetCurrentMa=2.5); self.assertEqual(self.g.command('START',targetCurrentMa=3)['error'],'DEVICE_NOT_IDLE')
    def test_stop(self):
        self.g.command('START',targetCurrentMa=2.5); self.assertEqual(self.g.command('STOP')['state'],'RAMP_DOWN')
    def test_estop_reset(self):
        self.g.command('START',targetCurrentMa=2.5); self.g.command('ESTOP'); self.assertEqual(self.g.events.get(timeout=1)['reason'],'USER_ESTOP'); self.assertEqual(self.g.command('RESET')['state'],'IDLE')
    def test_heartbeat(self):
        self.g.command('START',targetCurrentMa=2.5); time.sleep(5.2); self.assertEqual(self.g.command('STATUS')['state'],'RAMP_UP')
    def test_unknown(self): self.assertEqual(self.g.command('BOGUS')['error'],'UNKNOWN_COMMAND')
if __name__=='__main__': unittest.main()
