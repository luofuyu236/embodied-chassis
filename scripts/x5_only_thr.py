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

def frame(seq,thr):
    ts=int(time.time()*1000)&0xFFFFFFFF
    p=struct.pack('<BBHIHhHBBBB',0x01,0x10,seq&0xFFFF,ts,0,0,thr,0,3,0,0)
    return b'\xAA\x55'+p+struct.pack('<H',crc16(p))

c=serial.Serial('/dev/ttyUSB0',115200,timeout=0,write_timeout=0.5)
time.sleep(0.6)
c.reset_input_buffer()
t0=time.time()
seq=0
while True:
    t=time.time()-t0
    if t>10: break
    if t<1.5: thr=0
    elif t<9: thr=200
    else: thr=0
    seq+=1
    c.write(frame(seq,thr))
    time.sleep(0.05)
c.close()
print('SENT_DONE',flush=True)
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
s.write(("echo %s | base64 -d > /tmp/only.py\r\n" % b64).encode())
s.flush()
time.sleep(0.8)
s.write(b"python3 -u /tmp/only.py\r\n")
s.flush()
time.sleep(14.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
