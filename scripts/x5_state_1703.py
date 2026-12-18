import time

import serial

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()

s.write(b"\r\n")
time.sleep(0.6)
d = s.read(65536).decode(errors="replace")
print("--- console ---", flush=True)
print(d[-500:], flush=True)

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
    print(s.read(65536).decode(errors="replace")[-300:], flush=True)

cmds = [
    "whoami; uptime",
    "ls -l /dev/ttyDLA /dev/ttyUSB* 2>&1",
    "ls -l /dev/video* 2>&1",
    "lsusb",
    "systemctl is-active follow.service; systemctl is-enabled follow.service",
    "echo STATE_DONE",
]
for c in cmds:
    s.write((c + "\r\n").encode())
    s.flush()
    time.sleep(0.9)

time.sleep(2.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
