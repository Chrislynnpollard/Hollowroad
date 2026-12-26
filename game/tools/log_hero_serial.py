"""Archive hero telemetry and serial diagnostics on the PC. Requires pyserial."""

import argparse
import json
import math
import os
import queue
import signal
import threading
import time
import uuid
from datetime import datetime, timezone
from pathlib import Path

import serial
from serial.tools import list_ports

ROOT = Path(__file__).resolve().parents[1]
MIB = 1024 * 1024
DEFAULT_RETENTION_MIB = 4096
DEVICE_COMMANDS = {
    "snapshot": b"p", "resume_trace": b"t", "pause_trace": b"x",
    "suggest_skill": b"q", "inspect": b"e",
    "north": b"w", "south": b"s", "west": b"a", "east": b"d",
}


def utc_now():
    return datetime.now(timezone.utc)


class LogArchive:
    def __init__(self, directory, rotate_bytes, max_bytes, clock=utc_now, on_record=None):
        self.directory = Path(directory)
        self.directory.mkdir(parents=True, exist_ok=True)
        self.rotate_bytes = rotate_bytes
        self.max_bytes = max_bytes
        self.clock = clock
        self.session = uuid.uuid4().hex
        self.file = None
        self.path = None
        self.day = None
        self.size = 0
        self.part = 0
        self.on_record = on_record

    def write(self, kind, port=None, **fields):
        now = self.clock()
        record = {"received_at": now.isoformat(timespec="milliseconds"),
                  "session": self.session, "kind": kind, "port": port, **fields}
        line = (json.dumps(record, ensure_ascii=True, allow_nan=False) + "\n").encode("utf-8")
        if self.file is None or now.date() != self.day or self.size + len(line) > self.rotate_bytes:
            self.close()
            self.part += 1
            name = "hero-%s-%s-%04d.jsonl" % (now.strftime("%Y%m%dT%H%M%SZ"), self.session[:8], self.part)
            self.path = self.directory / name
            self.file = self.path.open("xb", buffering=0)
            self.day = now.date()
            self.size = 0
            print("Writing " + str(self.path), flush=True)
        self.file.write(line)
        self.size += len(line)
        self.prune()
        if self.on_record is not None:
            self.on_record(record, self.path)

    def prune(self):
        if not self.max_bytes:
            return
        files = sorted(self.directory.glob("hero-*.jsonl"), key=lambda path: (path.stat().st_mtime_ns, path.name))
        total = sum(path.stat().st_size for path in files)
        for path in files:
            if total <= self.max_bytes:
                break
            if path == self.path:
                continue
            size = path.stat().st_size
            path.unlink()
            total -= size
            print("Retention limit: removed " + path.name, flush=True)

    def close(self):
        if self.file is not None:
            os.fsync(self.file.fileno())
            self.file.close()
            self.file = None


class LineReceiver:
    def __init__(self, archive, port, max_line_bytes=65536):
        self.archive = archive
        self.port = port
        self.max_line_bytes = max_line_bytes
        self.buffer = bytearray()
        self.records = 0

    def emit(self, data, partial=False):
        text = data.decode("utf-8", errors="backslashreplace").rstrip("\r")
        kind = "partial" if partial else "serial"
        fields = {"raw": text}
        if not partial:
            try:
                value = json.loads(text, parse_constant=lambda value: None)
            except (ValueError, RecursionError):
                value = None
            if isinstance(value, dict) and isinstance(value.get("type"), str):
                kind = "telemetry"
                fields["device"] = value
        self.archive.write(kind, self.port, **fields)
        self.records += 1

    def feed(self, data):
        self.buffer.extend(data)
        while True:
            newline = self.buffer.find(b"\n")
            if newline < 0:
                if len(self.buffer) >= self.max_line_bytes:
                    self.emit(bytes(self.buffer[:self.max_line_bytes]), partial=True)
                    del self.buffer[:self.max_line_bytes]
                    continue
                return
            if newline >= self.max_line_bytes:
                self.emit(bytes(self.buffer[:self.max_line_bytes]), partial=True)
                del self.buffer[:self.max_line_bytes]
                continue
            self.emit(bytes(self.buffer[:newline]))
            del self.buffer[:newline + 1]

    def finish(self):
        if self.buffer:
            self.emit(bytes(self.buffer), partial=True)
            self.buffer.clear()


def select_port(requested, identity):
    if requested != "auto":
        return requested, identity
    candidates = [port for port in list_ports.comports()
                  if port.vid == 0x303A and port.pid == 0x1001
                  and (identity is None or port.serial_number == identity)]
    if len(candidates) > 1:
        raise serial.SerialException("Multiple ESP32 devices found; specify --port or --serial-number")
    if not candidates:
        return None, identity
    return candidates[0].device, candidates[0].serial_number or identity


def send_pending_commands(port, commands, archive, device):
    if commands is None:
        return
    for _ in range(16):
        try:
            command = commands.get_nowait()
        except queue.Empty:
            return
        payload = DEVICE_COMMANDS.get(command)
        if payload is None or port is None:
            archive.write("command_rejected", device, command=command,
                          reason="unsupported" if payload is None else "disconnected")
            continue
        written = port.write(payload)
        if written != len(payload):
            raise serial.SerialException("Incomplete command write: " + command)
        archive.write("command_sent", device, command=command, raw=payload.decode("ascii"))


def run(args, stop, commands=None, on_record=None):
    archive = LogArchive(args.output, args.rotate_mib * MIB, args.max_mib * MIB, on_record=on_record)
    deadline = None if args.continuous else time.monotonic() + args.duration
    identity = args.serial_number
    records = 0
    connections = 0
    last_error = None

    def remaining():
        return float("inf") if deadline is None else max(0, deadline - time.monotonic())

    try:
        archive.write("logger_start", requested_port=args.port, continuous=args.continuous,
                      duration_s=None if args.continuous else args.duration,
                      rotate_bytes=args.rotate_mib * MIB, retention_bytes=args.max_mib * MIB)
        while not stop.is_set() and remaining() > 0:
            port = None
            receiver = None
            device = None
            try:
                device, identity = select_port(args.port, identity)
                if device is None:
                    raise serial.SerialException("Waiting for the selected ESP32 USB device")
                port = serial.Serial()
                port.port = device
                port.baudrate = args.baud
                port.timeout = min(0.25, remaining())
                port.write_timeout = 1
                port.dtr = True
                port.rts = False
                if os.name == "posix":
                    port.exclusive = True
                port.open()
                connections += 1
                last_error = None
                archive.write("connected", device, serial_number=identity, connection=connections)
                print("Connected to " + device, flush=True)
                receiver = LineReceiver(archive, device)
                while not stop.is_set() and remaining() > 0:
                    send_pending_commands(port, commands, archive, device)
                    port.timeout = min(0.25, remaining())
                    data = port.read(min(max(port.in_waiting, 1), 4096))
                    if data:
                        receiver.feed(data)
            except serial.SerialException as error:
                text = str(error)
                if text != last_error:
                    archive.write("connection_error", device, error=text)
                    print(text, flush=True)
                    last_error = text
            finally:
                try:
                    if receiver is not None:
                        receiver.finish()
                        records += receiver.records
                finally:
                    if port is not None and port.is_open:
                        port.close()
                        archive.write("disconnected", device)
                    send_pending_commands(None, commands, archive, device)
            if not stop.is_set() and remaining() > 0:
                stop.wait(min(1.0, remaining()))
        archive.write("logger_stop", reason="signal" if stop.is_set() else "duration_elapsed",
                      serial_records=records, connections=connections)
    finally:
        archive.close()
        print("Recorder stopped; serial port closed. Firmware logging unchanged.", flush=True)
    return 0 if connections else 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="auto", help="Serial port, or auto to follow the same ESP32 USB device")
    parser.add_argument("--serial-number", help="USB serial number to select when using --port auto")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--output", type=Path, default=ROOT / "logs" / "hero")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--duration", type=float, default=60, help="Maximum recording duration in seconds (default: 60)")
    mode.add_argument("--continuous", action="store_true", help="Explicitly record until Ctrl+C; overrides the default duration")
    parser.add_argument("--rotate-mib", type=int, default=8, help="Rotate daily or at this many MiB (default: 8)")
    parser.add_argument("--max-mib", type=int, default=DEFAULT_RETENTION_MIB,
                        help="Delete oldest hero logs above this limit; 0 keeps all (default: 4096)")
    args = parser.parse_args()
    if not math.isfinite(args.duration) or args.duration <= 0 or args.baud <= 0 or args.rotate_mib <= 0 or args.max_mib < 0:
        parser.error("duration, baud and rotation must be positive; retention must be nonnegative")
    if args.max_mib and args.max_mib < args.rotate_mib:
        parser.error("retention must be at least the rotation size")
    stop = threading.Event()
    signal.signal(signal.SIGINT, lambda *_: stop.set())
    signal.signal(signal.SIGTERM, lambda *_: stop.set())
    try:
        return run(args, stop)
    except OSError as error:
        print("Logger stopped due to file/device error: " + str(error), flush=True)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())