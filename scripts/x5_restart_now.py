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
    "echo <X5_PASSWORD> | sudo -S systemctl restart follow.service",
    "sleep 14; systemctl is-active follow.service",
    "ps -ef | grep main.py | grep -v grep",
    "systemctl status follow.service --no-pager -n 8 2>&1 | tail -n 10",
    "echo RESTART_DONE",
]
for c in cmds:
    s.write((c + "\r\n").encode())
    s.flush()
    time.sleep(1.0)

time.sleep(22.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
