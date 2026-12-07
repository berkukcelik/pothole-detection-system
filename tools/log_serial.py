#!/usr/bin/env python3
"""Save the CSV lines the ESP32 prints over USB into a file.

Usage:
    python3 tools/log_serial.py            (uses /dev/ttyUSB0)
    python3 tools/log_serial.py /dev/ttyUSB1

Stop with Ctrl+C. Files go to data/drive_YYYYMMDD_HHMMSS.csv
"""
import os
import sys
import time
from datetime import datetime

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
BAUD = 115200
HEADER = "time_ms,ax,ay,az,lat,lon,fix"

# data/ folder next to tools/, in the repo root
data_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
os.makedirs(data_dir, exist_ok=True)
file_name = datetime.now().strftime("drive_%Y%m%d_%H%M%S.csv")
file_path = os.path.normpath(os.path.join(data_dir, file_name))

# Keep DTR/RTS low so opening the port does not reset the board
ser = serial.Serial()
ser.port = PORT
ser.baudrate = BAUD
ser.timeout = 1
ser.dtr = False
ser.rts = False
ser.open()

print(f"Logging {PORT} to {file_path}")
print("Press Ctrl+C to stop.")

count = 0
last_report = time.time()

with open(file_path, "w") as f:
    f.write(HEADER + "\n")
    try:
        while True:
            line = ser.readline().decode(errors="replace").strip()

            # Only keep sample lines (they start with a number).
            # Boot messages and the header from the board are skipped.
            if line and line[0].isdigit() and line.count(",") == 6:
                f.write(line + "\n")
                count += 1

            if time.time() - last_report >= 5:
                f.flush()
                print(f"{count} lines saved")
                last_report = time.time()
    except KeyboardInterrupt:
        pass

ser.close()
print(f"\nStopped. {count} lines saved to {file_path}")
