import base64
import time

import serial

script = r'''
import serial,time
c=serial.Serial('/dev/ttyUSB1',115200,timeout=0.5)
c.dtr=True
c.rts=False
time.sleep(0.8)
c.reset_input_buffer()
for cmd in ['ver','tlm','WHY?','ST?']:
    c.write((cmd+'\r\n').encode())
    c.flush()
    time.sleep(0.9)
    print('===',cmd,'===',flush=True)
    print(c.read(65536).decode(errors='replace'),flush=True)
c.close()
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
s.write(("echo %s | base64 -d > /tmp/cr.py\r\n" % b64).encode())
s.flush()
time.sleep(0.8)
s.write(b"python3 -u /tmp/cr.py\r\n")
s.flush()
time.sleep(8.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
