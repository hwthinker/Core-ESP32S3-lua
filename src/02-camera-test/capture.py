#!/usr/bin/env python3
"""Ambil foto dari sketch 02-camera-test lewat serial dan simpan sebagai .jpg.

Pemakaian (tutup dulu Serial Monitor yang lain):
    python3 src/02-camera-test/capture.py                  # -> foto.jpg, port /dev/ttyACM0
    python3 src/02-camera-test/capture.py -p COM5 -o a.jpg # Windows
    python3 src/02-camera-test/capture.py -r 2             # VGA dulu, lalu foto

Butuh pyserial: pip install pyserial
(atau pakai python dari PlatformIO: ~/.platformio/penv/bin/python)
"""
import argparse
import base64
import sys
import time

import serial

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument("-p", "--port", default="/dev/ttyACM0")
p.add_argument("-o", "--out", default="foto.jpg")
p.add_argument("-r", "--res", choices=["1", "2", "3"], help="1=QVGA 2=VGA 3=SVGA")
p.add_argument("-t", "--timeout", type=float, default=10.0)
args = p.parse_args()

# DTR/RTS di-set False sebelum open supaya membuka port tidak me-reset board
ser = serial.Serial()
ser.port, ser.baudrate, ser.timeout = args.port, 115200, 0.5
ser.dtr = ser.rts = False
ser.open()
time.sleep(0.3)
ser.reset_input_buffer()

if args.res:
    ser.write(args.res.encode())
    time.sleep(1.0)  # beri waktu sensor ganti resolusi + auto exposure
    ser.reset_input_buffer()

ser.write(b"c")
lines, inside, header = [], False, ""
deadline = time.time() + args.timeout
while time.time() < deadline:
    line = ser.readline().decode(errors="replace").strip()
    if line.startswith("---JPEG-BEGIN---"):
        inside, header, lines = True, line, []
    elif line.startswith("---JPEG-END---") and inside:
        break
    elif inside and line:
        lines.append(line)
else:
    sys.exit("Timeout: tidak ada foto. Pastikan sketch 02-camera-test jalan dan port benar.")

data = base64.b64decode("".join(lines))
with open(args.out, "wb") as f:
    f.write(data)
print(f"Tersimpan {args.out} ({len(data)} bytes) {header.replace('---JPEG-BEGIN---', '').strip()}")
