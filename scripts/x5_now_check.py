import time

import serial

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()
s.write(b"\r\n")
time.sleep(0.5)
d = s.read(65536).decode(errors="replace")
if "login:" in d.lower():
    s.write(b"<X5_USER>\r\n")
    time.sleep(1.2)
    d = s.read(65536).decode(errors="replace")
    if "assword" in d:
        s.write(b"<X5_PASSWORD>\r\n")
        time.sleep(1.5)
        s.read(65536)
    s.write(b"\r\n")
    time.sleep(0.8)

cmds = [
    "ls -l /dev/ttyDLA /dev/ttyUSB* /dev/video0 2>&1",
    "systemctl is-active follow.service",
    "PID=$(pgrep -f main.py); echo PID=$PID",
    "j=$(journalctl _PID=$PID -n 8 --no-pager 2>/dev/null | tail -n 8); echo \"$j\"",
    "echo NOW_DONE",
]
for c in cmds:
    s.write((c + "\r\n").encode())
    s.flush()
    time.sleep(0.9)

time.sleep(2.5)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
