"""Export Cardputer save bytes and install them into the host simulator."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import struct
import sys
import time

SAVE_FORMAT = "idleatom-save-v1"
PREFERENCE_KEYS = ("save", "bank", "packed", "bankcredit", "activity", "generation")
OPTIONAL_PREFERENCE_KEYS = ("account",)


def package_from_event(event):
    if event.get("type") != "save_export" or event.get("format") != SAVE_FORMAT:
        raise ValueError("Not a supported Cardputer save export")
    entries = {}
    for key in PREFERENCE_KEYS + tuple(key for key in OPTIONAL_PREFERENCE_KEYS if key in event):
        value = event.get(key)
        if not isinstance(value, str) or len(value) % 2:
            raise ValueError("Save export is missing valid bytes for " + key)
        try:
            bytes.fromhex(value)
        except ValueError as error:
            raise ValueError("Save export contains invalid hex for " + key) from error
        entries[key] = value.lower()
    if not entries["save"] or not entries["bank"] or not entries["packed"]:
        raise ValueError("Save export is missing a required game blob")
    digest = checksum(entries)
    return {
        "format": SAVE_FORMAT,
        "exported_at": datetime.now(timezone.utc).isoformat(),
        "checksum_sha256": digest,
        "entries": entries,
    }


def checksum(entries):
    keys = PREFERENCE_KEYS + tuple(key for key in OPTIONAL_PREFERENCE_KEYS if key in entries)
    payload = "\n".join(key + ":" + entries[key].lower() for key in keys)
    return hashlib.sha256(payload.encode("ascii")).hexdigest()


def validate_package(package):
    if package.get("format") != SAVE_FORMAT or not isinstance(package.get("entries"), dict):
        raise ValueError("Unsupported save package format")
    entries = package["entries"]
    for key in PREFERENCE_KEYS + tuple(key for key in OPTIONAL_PREFERENCE_KEYS if key in entries):
        value = entries.get(key)
        if not isinstance(value, str) or len(value) % 2:
            raise ValueError("Save package is missing valid bytes for " + key)
        try:
            bytes.fromhex(value)
        except ValueError as error:
            raise ValueError("Save package contains invalid hex for " + key) from error
    if checksum(entries) != package.get("checksum_sha256"):
        raise ValueError("Save package checksum does not match")
    return entries


def package_from_jsonl(path):
    for line in Path(path).read_text(errors="replace").splitlines():
        try:
            record = json.loads(line)
        except json.JSONDecodeError:
            continue
        event = record.get("device", record)
        if isinstance(event, dict) and event.get("type") == "save_export":
            return package_from_event(event)
    raise ValueError("No save_export event found in the selected log")


def export_from_device(port, baud=115200, timeout=20):
    try:
        import serial
    except ImportError as error:
        raise RuntimeError("Install pyserial in the companion environment to export from USB") from error
    with serial.Serial(port, baudrate=baud, timeout=0.25, write_timeout=2) as connection:
        connection.reset_input_buffer()
        connection.write(b"v")
        connection.flush()
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = connection.readline()
            if not line:
                continue
            try:
                event = json.loads(line.decode("utf-8", errors="replace"))
            except json.JSONDecodeError:
                continue
            if event.get("type") == "save_export_error":
                raise RuntimeError("Device could not export its saved Preferences")
            if event.get("type") == "save_export":
                return package_from_event(event)
    raise TimeoutError("Timed out waiting for the Cardputer save export")


def write_simulator_nvs(package, path):
    entries = validate_package(package)
    keys = PREFERENCE_KEYS + tuple(key for key in OPTIONAL_PREFERENCE_KEYS if key in entries)
    values = {"idleatom:" + key: bytes.fromhex(entries[key]) for key in keys}
    output = bytearray(struct.pack("<I", len(values)))
    for key, value in values.items():
        encoded_key = key.encode("utf-8")
        output.extend(struct.pack("<HI", len(encoded_key), len(value)))
        output.extend(encoded_key)
        output.extend(value)
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_bytes(output)
    temporary.replace(path)


def write_package(package, path):
    validate_package(package)
    Path(path).write_text(json.dumps(package, indent=2) + "\n")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    export = commands.add_parser("export", help="request a read-only save export over USB")
    export.add_argument("--port", required=True)
    export.add_argument("--output", type=Path, default=Path("idleatom-device-save.json"))
    export.add_argument("--timeout", type=float, default=20)
    from_log = commands.add_parser("from-log", help="extract a save export from an archived JSONL log")
    from_log.add_argument("log", type=Path)
    from_log.add_argument("--output", type=Path, default=Path("idleatom-device-save.json"))
    install = commands.add_parser("install", help="load a save package into simulator Preferences")
    install.add_argument("package", type=Path)
    install.add_argument("--nvs", type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        if args.command == "export":
            package = export_from_device(args.port, timeout=args.timeout)
            write_package(package, args.output)
            print("Saved Cardputer progress to %s" % args.output)
        elif args.command == "from-log":
            write_package(package_from_jsonl(args.log), args.output)
            print("Extracted Cardputer progress to %s" % args.output)
        else:
            package = json.loads(args.package.read_text())
            write_simulator_nvs(package, args.nvs)
            print("Installed verified Cardputer progress into simulator Preferences")
    except (OSError, ValueError, RuntimeError, TimeoutError) as error:
        print("Save transfer failed: %s" % error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
