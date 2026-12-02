import unittest
from unittest.mock import patch
from fastapi.testclient import TestClient
import pyotp
from main import create_app

class AuthTests(unittest.TestCase):
    def test_protection_login_replay_logout(self):
        secret=pyotp.random_base32()
        with patch.dict('os.environ',{'ZNERV_PASSWORD':'synthetic-password','ZNERV_TOTP_SECRET':secret,'ZNERV_SECURE_COOKIE':'0'}):
            with TestClient(create_app(require_auth=True)) as c:
                self.assertEqual(c.get('/api/sessions').status_code,401)
                body={'password':'synthetic-password','code':pyotp.TOTP(secret).now()}
                self.assertEqual(c.post('/api/auth/login',json=body).status_code,200)
                self.assertEqual(c.get('/api/sessions').status_code,200)
                self.assertEqual(c.post('/api/auth/login',json=body).status_code,401)
                self.assertEqual(c.post('/api/auth/logout').status_code,200)
                self.assertEqual(c.get('/api/sessions').status_code,401)
