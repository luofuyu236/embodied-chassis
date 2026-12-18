import time

import serial

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()
s.write(b"\r\n")
time.sleep(0.5)
s.read(65536)

cmds = [
    "ls -l /dev/ttyDLA /dev/ttyUSB* /dev/video0 2>&1",
    "systemctl is-active follow.service",
    "echo <X5_PASSWORD> | sudo -S systemctl start follow.service",
    "sleep 13; systemctl is-active follow.service",
    "systemctl status follow.service --no-pager -n 6 2>&1 | tail -n 8",
    "echo START2_DONE",
]
for c in cmds:
    s.write((c + "\r\n").encode())
    s.flush()
    time.sleep(1.0)

time.sleep(20.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
