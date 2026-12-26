import argparse
import contextlib
import importlib.util
import io
import json
import queue
import tempfile
import threading
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

MODULE = Path(__file__).resolve().parents[1] / "tools" / "log_hero_serial.py"
SPEC = importlib.util.spec_from_file_location("hero_logger", MODULE)
logger = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(logger)


def read_records(directory):
    return [json.loads(line) for path in sorted(Path(directory).glob("hero-*.jsonl"))
            for line in path.read_text().splitlines()]


class LoggerTests(unittest.TestCase):
    def setUp(self):
        self.quiet = contextlib.redirect_stdout(io.StringIO())
        self.quiet.__enter__()
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.quiet.__exit__, None, None, None)
        self.addCleanup(self.directory.cleanup)

    def test_fragmented_json_and_raw_diagnostics(self):
        archive = logger.LogArchive(self.directory.name, 8192, 0)
        receiver = logger.LineReceiver(archive, "fake")
        receiver.feed(b'{"type":"sta')
        self.assertEqual(receiver.records, 0)
        receiver.feed(b'te","hp":14}\r\nGuru Meditation Error\n{"type":oops}\npartial')
        receiver.finish()
        archive.close()
        rows = read_records(self.directory.name)
        self.assertEqual([row["kind"] for row in rows], ["telemetry", "serial", "serial", "partial"])
        self.assertEqual(rows[0]["device"]["hp"], 14)
        self.assertEqual(rows[-1]["raw"], "partial")
        self.assertIn("+00:00", rows[0]["received_at"])

    def test_line_limit_preserves_input(self):
        archive = logger.LogArchive(self.directory.name, 8192, 0)
        receiver = logger.LineReceiver(archive, "fake", max_line_bytes=8)
        receiver.feed(b"abcdefghijklmnopq\n")
        archive.close()
        rows = read_records(self.directory.name)
        self.assertEqual("".join(row["raw"] for row in rows), "abcdefghijklmnopq")
        self.assertLessEqual(len(receiver.buffer), 8)

    def test_rotation_by_size_and_date(self):
        now = datetime(2026, 10, 14, tzinfo=timezone.utc)
        archive = logger.LogArchive(self.directory.name, 350, 0, clock=lambda: now)
        archive.write("test", raw="a" * 100)
        archive.write("test", raw="b" * 100)
        self.assertEqual(len(list(Path(self.directory.name).glob("hero-*.jsonl"))), 2)
        now += timedelta(days=1)
        archive.write("test", raw="third")
        archive.close()
        self.assertEqual(len(list(Path(self.directory.name).glob("hero-*.jsonl"))), 3)
        self.assertEqual(len(read_records(self.directory.name)), 3)

    def test_retention_preserves_unrelated_files(self):
        unrelated = Path(self.directory.name) / "notes.jsonl"
        unrelated.write_text("do not delete")
        archive = logger.LogArchive(self.directory.name, 300, 600)
        for index in range(10):
            archive.write("test", raw=str(index) * 100)
        current = archive.path
        archive.close()
        files = list(Path(self.directory.name).glob("hero-*.jsonl"))
        self.assertLessEqual(sum(path.stat().st_size for path in files), 600)
        self.assertIn(current, files)
        self.assertEqual(unrelated.read_text(), "do not delete")

    def test_auto_port_preserves_identity_and_rejects_ambiguity(self):
        devices = [SimpleNamespace(vid=0x303A, pid=0x1001, device="/dev/ttyACM1", serial_number="hero"),
                   SimpleNamespace(vid=0x303A, pid=0x1001, device="/dev/ttyACM2", serial_number="other")]
        with patch.object(logger.list_ports, "comports", return_value=devices):
            self.assertEqual(logger.select_port("auto", "hero"), ("/dev/ttyACM1", "hero"))
            with self.assertRaises(logger.serial.SerialException):
                logger.select_port("auto", None)
            self.assertEqual(logger.select_port("auto", "absent"), (None, "absent"))

    def test_reconnect_and_close_without_device_commands(self):
        stop = threading.Event()

        class FakePort:
            def __init__(self, fail):
                self.fail = fail
                self.is_open = False
                self.in_waiting = 100

            def open(self):
                self.is_open = True

            def read(self, count):
                if self.fail:
                    raise logger.serial.SerialException("device unplugged")
                stop.set()
                return b'{"type":"state","hp":10}\n'

            def close(self):
                self.is_open = False

        ports = [FakePort(True), FakePort(False)]
        args = argparse.Namespace(output=Path(self.directory.name), rotate_mib=8, max_mib=512,
                                  continuous=True, duration=60, port="fake", baud=115200, serial_number=None)
        with patch.object(logger.serial, "Serial", side_effect=ports), patch.object(stop, "wait", return_value=False):
            self.assertEqual(logger.run(args, stop), 0)
        self.assertTrue(all(not port.is_open for port in ports))
        rows = read_records(self.directory.name)
        self.assertEqual(sum(row["kind"] == "connected" for row in rows), 2)
        self.assertEqual(sum(row["kind"] == "telemetry" for row in rows), 1)
        self.assertEqual(rows[-1]["kind"], "logger_stop")

    def test_duration_stops_while_waiting_for_device(self):
        args = argparse.Namespace(output=Path(self.directory.name), rotate_mib=8, max_mib=512,
                                  continuous=False, duration=0.01, port="auto", baud=115200, serial_number=None)
        with patch.object(logger.list_ports, "comports", return_value=[]):
            self.assertEqual(logger.run(args, threading.Event()), 2)
        rows = read_records(self.directory.name)
        self.assertEqual(rows[-1]["kind"], "logger_stop")
        self.assertEqual(rows[-1]["reason"], "duration_elapsed")

    def test_storage_failure_closes_serial(self):
        stop = threading.Event()
        port = SimpleNamespace(is_open=False, in_waiting=100)

        def open_port():
            port.is_open = True

        def close_port():
            port.is_open = False

        port.open = open_port
        port.close = close_port
        port.read = lambda count: b'{"type":"state"}\n'
        args = argparse.Namespace(output=Path(self.directory.name), rotate_mib=8, max_mib=512,
                                  continuous=True, duration=60, port="fake", baud=115200, serial_number=None)
        with patch.object(logger.serial, "Serial", return_value=port), \
                patch.object(logger.LineReceiver, "feed", side_effect=OSError("disk full")):
            with self.assertRaises(OSError):
                logger.run(args, stop)
        self.assertFalse(port.is_open)

    def test_commands_and_gui_callback_are_audited(self):
        events = []
        archive = logger.LogArchive(self.directory.name, 8192, 0,
                                    on_record=lambda record, path: events.append(record))
        commands = queue.Queue()
        commands.put("snapshot")
        commands.put("suggest_skill")
        commands.put("erase_flash")
        sent = []

        def write(payload):
            sent.append(payload)
            return len(payload)

        logger.send_pending_commands(SimpleNamespace(write=write), commands, archive, "fake")
        commands.put("north")
        logger.send_pending_commands(None, commands, archive, "fake")
        archive.close()
        self.assertEqual(sent, [b"p", b"q"])
        self.assertEqual([record["kind"] for record in events],
                         ["command_sent", "command_sent", "command_rejected", "command_rejected"])
        self.assertEqual(events[-1]["reason"], "disconnected")
        self.assertEqual(len(read_records(self.directory.name)), 4)


if __name__ == "__main__":
    unittest.main()