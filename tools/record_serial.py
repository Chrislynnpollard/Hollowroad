#!/usr/bin/env python3
"""Append timestamped Cardputer serial lines to logs/, reconnecting across resets."""
import datetime
import pathlib
import sys
import time

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else None
LOG_DIR = pathlib.Path(__file__).resolve().parents[1] / "logs"
LOG_DIR.mkdir(exist_ok=True)
path = LOG_DIR / f"cardputer-{datetime.datetime.now():%Y%m%d-%H%M%S}.log"
(LOG_DIR / "latest.log").unlink(missing_ok=True)
(LOG_DIR / "latest.log").symlink_to(path.name)


def find_port():
    if PORT:
        return PORT
    matches = sorted(pathlib.Path("/dev/serial/by-id").glob("*Espressif*"))
    return str(matches[0]) if matches else "/dev/ttyACM0"


with path.open("a", buffering=1) as log:
    log.write(f"# recorder start {datetime.datetime.now().isoformat()}\n")
    while True:
        try:
            with serial.Serial(find_port(), 115200, timeout=1) as port:
                log.write(f"# connected {datetime.datetime.now().isoformat()} {port.port}\n")
                while True:
                    raw = port.readline()
                    if raw:
                        text = raw.decode("utf-8", "replace").rstrip()
                        log.write(f"{datetime.datetime.now():%H:%M:%S.%f}"[:-3] + f" {text}\n")
        except (serial.SerialException, OSError) as error:
            log.write(f"# disconnected {datetime.datetime.now().isoformat()} {error}\n")
            time.sleep(5)
