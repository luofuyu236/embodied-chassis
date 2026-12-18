import base64
import time

import serial

script = r'''
import serial,time,struct,glob

def crc16(d):
    c=0xFFFF
    for b in d:
        c^=b
        for _ in range(8):
            if c&1: c=(c>>1)^0xA001
            else: c>>=1
    return c

def frame(seq,steer_01,thr):
    ts=int(time.time()*1000)&0xFFFFFFFF
    p=struct.pack('<BBHIHhHBBBB',0x01,0x10,seq&0xFFFF,ts,0,steer_01,thr,0,3,0,0)
    return b'\xAA\x55'+p+struct.pack('<H',crc16(p))

ctl=None
drv=None
for p in sorted(glob.glob('/dev/ttyUSB*')):
    try:
        q=serial.Serial(p,115200,timeout=0.3)
        q.dtr=False
        q.rts=False
        time.sleep(0.4)
        q.reset_input_buffer()
        q.write(b'tlm\r\n')
        q.flush()
        time.sleep(0.8)
        d=q.read(4096)
        q.close()
        print('probe',p,len(d),flush=True)
        if (b'FOC_Double_C' in d) or (b'=tlm 2' in d) or (b'canreq' in d):
            drv=p
        elif (b'\xaa\x55' in d) or (len(d)==0):
            ctl=p
    except Exception as e:
        print('probe err',p,e,flush=True)
print('ctl',ctl,'drv',drv,flush=True)
if ctl is None:
    raise SystemExit

c=serial.Serial(ctl,115200,timeout=0)
time.sleep(0.4)
c.reset_input_buffer()
d=None
if drv is not None:
    d=serial.Serial(drv,115200,timeout=0)
    time.sleep(1.2)
    d.reset_input_buffer()
    for _ in range(3):
        d.write(b'drive on\r\n')
        d.flush()
        time.sleep(0.4)

buf=b''
def pump():
    global buf
    if d is not None:
        x=d.read(65536)
        if x: buf+=x

t0=time.time()
seq=0
last=0.0
while True:
    t=time.time()-t0
    if t>14: break
    if t<2: steer,thr=0,0
    elif t<6: steer,thr=200,120
    elif t<10: steer,thr=-200,120
    else: steer,thr=0,0
    seq+=1
    c.write(frame(seq,steer,thr))
    c.flush()
    if d is not None and t-last>0.5:
        d.write(b'tlm\r\n')
        d.flush()
        last=t
    pump()
    time.sleep(0.02)
time.sleep(0.3)
pump()
print('==== log ====',flush=True)
for l in buf.decode(errors='replace').splitlines():
    if 'canreq' in l or ' veh ' in l:
        print(l.strip(),flush=True)
c.close()
if d is not None:
    d.close()
'''

b64 = base64.b64encode(script.encode()).decode()

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()
s.write(b"\x03\r\n")
time.sleep(0.5)
s.read(65536)
s.write(("echo %s | base64 -d > /tmp/st2.py\r\n" % b64).encode())
s.flush()
time.sleep(0.8)
s.write(b"python3 -u /tmp/st2.py\r\n")
s.flush()
time.sleep(18.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
