"""Local prototype authentication. In-memory sessions; no clinical data."""
import os, secrets, time, threading, hmac
import pyotp
from fastapi import Request, Response, HTTPException
from pydantic import BaseModel, Field

class Login(BaseModel):
    password: str = Field(max_length=256)
    code: str = Field(pattern=r'^\d{6}$')

class Auth:
    def __init__(self):
        self.password = os.environ.get('ZNERV_PASSWORD','')
        self.secret = os.environ.get('ZNERV_TOTP_SECRET','')
        if len(self.password)<12 or not self.secret:
            raise RuntimeError('Set ZNERV_PASSWORD (12+ characters) and ZNERV_TOTP_SECRET')
        self.totp=pyotp.TOTP(self.secret)
        self.totp.now()  # validate configuration
        self.lock=threading.Lock(); self.sessions={}; self.last_step=-1; self.attempts=[]
    def valid(self, request):
        token=request.cookies.get('znerv_session','')
        with self.lock:
            return self.sessions.get(token,0)>time.monotonic()
    def login(self, body, response):
        with self.lock:
            now=time.monotonic(); self.attempts=[t for t in self.attempts if now-t<60]
            if len(self.attempts)>=5: raise HTTPException(429,'Too many attempts')
            self.attempts.append(now)
            step=int(time.time())//30
            if not hmac.compare_digest(body.password.encode(),self.password.encode()) or not self.totp.verify(body.code) or step<=self.last_step:
                raise HTTPException(401,'Invalid credentials or already-used code')
            self.last_step=step; self.sessions={k:v for k,v in self.sessions.items() if v>now}
            token=secrets.token_urlsafe(32); self.sessions[token]=now+28800
        response.set_cookie('znerv_session',token,httponly=True,samesite='strict',secure=os.getenv('ZNERV_SECURE_COOKIE')=='1',max_age=28800)
        return {'authenticated':True}
    def logout(self,request,response):
        with self.lock: self.sessions.pop(request.cookies.get('znerv_session',''),None)
        response.delete_cookie('znerv_session'); return {'authenticated':False}
