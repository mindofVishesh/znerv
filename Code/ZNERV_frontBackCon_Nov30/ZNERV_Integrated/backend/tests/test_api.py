import unittest
from fastapi.testclient import TestClient
from main import create_app
class ApiTests(unittest.TestCase):
    def setUp(self):
        self.ctx=TestClient(create_app()); self.c=self.ctx.__enter__()
    def tearDown(self): self.ctx.__exit__(None,None,None)
    def post(self,path,id,**kw): return self.c.post('/api/'+path,json={'commandId':id,**kw}).json()
    def start(self,id='a',target=2.5): return self.post('sessions/start',id,targetCurrentMa=target)
    def test_health_status(self):
        self.assertTrue(self.c.get('/api/health').json()['deviceConnected']); s=self.c.get('/api/device/status').json(); self.assertTrue(s['ready']); self.assertIsNone(s['status']['measuredCurrentMa'])
    def test_start_stop(self):
        self.assertEqual(self.start()['outcome'],'accepted'); self.assertEqual(self.post('sessions/stop','b')['deviceReply']['state'],'RAMP_DOWN')
    def test_invalid(self): self.assertEqual(self.start(target=2.7)['error'],'INVALID_TARGET')
    def test_busy(self): self.start(); self.assertEqual(self.start('b')['error'],'DEVICE_NOT_READY')
    def test_duplicate(self):
        a=self.start(); self.assertEqual(a,self.start()); self.assertEqual(self.c.post('/api/sessions/start',json={'commandId':'a','targetCurrentMa':3}).status_code,409)
    def test_estop_reset(self):
        self.start(); self.assertEqual(self.post('device/estop','b')['deviceReply']['state'],'EMERGENCY_STOP'); self.assertEqual(self.post('device/reset','c')['deviceReply']['state'],'IDLE')
    def test_validation(self): self.assertEqual(self.c.post('/api/sessions/start',json={'commandId':'x','targetCurrentMa':'2.5'}).status_code,422)
    def test_disconnected(self):
        self.c.app.state.gateway.close(); self.assertFalse(self.c.get('/api/device/status').json()['connected']); self.assertEqual(self.start()['outcome'],'rejected'); self.assertEqual(self.post('sessions/stop','b')['outcome'],'unknown')
