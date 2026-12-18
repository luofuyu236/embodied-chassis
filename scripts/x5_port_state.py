import serial
import time

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()

cmds = [
    "ls -l /dev/ttyDLA /dev/ttyUSB* 2>&1",
    "for d in /dev/ttyUSB*; do echo -n \"$d \"; udevadm info -q path -n $d; done",
    "systemctl is-active follow.service",
    "grep -n 'port:' /home/sunrise/vision-follow-car-jetson/config/autodrive.yaml",
    "echo CHK_DONE",
]
for c in cmds:
    s.write((c + "\r\n").encode())
    s.flush()
    time.sleep(0.9)

time.sleep(2.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
