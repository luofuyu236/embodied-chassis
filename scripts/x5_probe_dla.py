import serial
import time

s = serial.Serial("COM4", 115200, timeout=0.5)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)
s.reset_input_buffer()

lines = [
    "cat > /tmp/probe_dla.py <<'PY'",
    "import serial,time",
    "s=serial.Serial('/dev/ttyUSB0',115200,timeout=0.3)",
    "s.dtr=False",
    "s.rts=False",
    "time.sleep(0.5)",
    "d=s.read(4096)",
    "print('idle bytes',len(d),d[:32].hex(),flush=True)",
    "s.reset_input_buffer()",
    "s.write(b'tlm\\r\\n')",
    "s.flush()",
    "time.sleep(0.8)",
    "d=s.read(4096)",
    "print('after tlm',len(d),d[:64],flush=True)",
    "s.close()",
    "PY",
    "python3 -u /tmp/probe_dla.py",
]
for line in lines:
    s.write(line.encode() + b"\r\n")
    s.flush()
    time.sleep(0.12)

time.sleep(4.0)
print(s.read(65536).decode(errors="replace"), flush=True)
s.close()
