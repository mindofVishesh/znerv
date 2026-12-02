import argparse,json,time
from gateway import Gateway,SerialTransport
from mock_device import MockTransport
p=argparse.ArgumentParser(); p.add_argument('--port'); a=p.parse_args()
g=Gateway(SerialTransport(a.port) if a.port else MockTransport())
try:
    print('INFO',json.dumps(g.open()))
    for command,fields in [('PING',{}),('START',{'targetCurrentMa':2.5}),('STATUS',{}),('STOP',{}),('ESTOP',{}),('RESET',{})]:
        print(command,json.dumps(g.command(command,**fields))); time.sleep(.15)
finally: g.close()
