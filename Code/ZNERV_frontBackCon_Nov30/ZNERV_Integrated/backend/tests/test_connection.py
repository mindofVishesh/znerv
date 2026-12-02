import unittest
from fastapi.testclient import TestClient
from main import create_app
class ConnectionTests(unittest.TestCase):
    def test_disconnect_reconnect(self):
        with TestClient(create_app()) as c:
            self.assertEqual(c.post('/api/device/disconnect').status_code,200)
            self.assertFalse(c.get('/api/device/status').json()['connected'])
            self.assertEqual(c.post('/api/device/reconnect').status_code,200)
            self.assertTrue(c.get('/api/device/status').json()['connected'])
            self.assertTrue(c.get('/api/diagnostics/export').json()['simulation'])
    def test_active_disconnect_rejected(self):
        with TestClient(create_app()) as c:
            self.assertEqual(c.post('/api/sessions/start',json={'commandId':'start','targetCurrentMa':2.5}).json()['outcome'],'accepted')
            self.assertEqual(c.post('/api/device/disconnect').status_code,409)
