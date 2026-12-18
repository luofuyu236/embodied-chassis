import time

import serial

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()
s.write(b"\r\n")
time.sleep(0.4)
s.read(65536)

lines = [
    "cat > /tmp/drv_help.py <<'PY'",
    "import serial,time",
    "s=serial.Serial('/dev/ttyUSB1',115200,timeout=0.5)",
    "s.dtr=False",
    "s.rts=False",
    "time.sleep(0.8)",
    "s.reset_input_buffer()",
    "for c in ['help','drive','why','stat']:",
    "    s.write((c+'\\r\\n').encode())",
    "    s.flush()",
    "    time.sleep(0.9)",
    "    print('===',c,'===',flush=True)",
    "    print(s.read(65536).decode(errors='replace'),flush=True)",
    "s.close()",
    "PY",
    "python3 -u /tmp/drv_help.py",
]
for line in lines:
    s.write(line.encode() + b"\r\n")
    s.flush()
    time.sleep(0.12)

time.sleep(9.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
