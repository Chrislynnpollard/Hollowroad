#!/usr/bin/env python3
"""Run the Hollow Road Cardputer firmware loop on the host."""

import argparse
from array import array
import hashlib
import json
import os
import secrets
from pathlib import Path
import subprocess
import sys
import tempfile

from PySide6.QtCore import QProcess, QSize, QStandardPaths, Qt, QTimer
from PySide6.QtGui import QColor, QFont, QImage, QKeySequence, QPainter, QPen, QPixmap, QShortcut
from PySide6.QtWidgets import (
    QApplication,
    QComboBox,
    QFileDialog,
    QGridLayout,
    QHBoxLayout,
    QLabel,
    QMainWindow,
    QMessageBox,
    QPushButton,
    QPlainTextEdit,
    QSlider,
    QSplitter,
    QVBoxLayout,
    QWidget,
)
from serial.tools import list_ports

ROOT = Path(__file__).resolve().parents[1]
SIM_DIR = ROOT / "tools" / "simulator"
SCREEN_W = 135
SCREEN_H = 240

sys.path.insert(0, str(SIM_DIR))
from save_transfer import validate_package, write_simulator_nvs


def build_binary():
    cache = Path(QStandardPaths.writableLocation(QStandardPaths.StandardLocation.CacheLocation))
    cache.mkdir(parents=True, exist_ok=True)
    inputs = [
        SIM_DIR / "device.cpp",
        SIM_DIR / "platform.h",
        ROOT / "src" / "main.cpp",
        ROOT / "src" / "woodland_assets.h",
        ROOT / "src" / "cave_map.h",
        ROOT / "src" / "world.h",
        ROOT / "src" / "chunk_world.h",
        ROOT / "src" / "challenge.h",
        ROOT / "src" / "rare_weapons.h",
        ROOT / "src" / "rune_enemy.h",
        ROOT / "src" / "shop.h",
        ROOT / "src" / "activity.h",
        ROOT / "src" / "bank.h",
        ROOT / "src" / "telemetry.h",
    ]
    digest = hashlib.sha256()
    for path in inputs:
        digest.update(path.name.encode("utf-8"))
        digest.update(path.read_bytes())
    binary = cache / ("sim_device-" + digest.hexdigest()[:16])
    if binary.exists():
        return binary
    temporary = binary.with_suffix(".building")
    result = subprocess.run(
        ["g++", "-std=c++17", "-O2", str(SIM_DIR / "device.cpp"), "-o", str(temporary)],
        cwd=ROOT,
        text=True,
        capture_output=True,
    )
    if result.returncode:
        temporary.unlink(missing_ok=True)
        raise RuntimeError(result.stdout + result.stderr)
    temporary.replace(binary)
    return binary


def rgb565_to_color(value):
    red = ((value >> 11) & 31) * 255 // 31
    green = ((value >> 5) & 63) * 255 // 63
    blue = (value & 31) * 255 // 31
    return QColor(red, green, blue)


class ChunkGrid(QWidget):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.chunk_x = 0
        self.chunk_y = 0
        self.setMinimumHeight(210)
        self.setMinimumWidth(230)

    def set_chunk(self, chunk_x, chunk_y):
        if (chunk_x, chunk_y) == (self.chunk_x, self.chunk_y):
            return
        self.chunk_x, self.chunk_y = chunk_x, chunk_y
        self.update()

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.fillRect(self.rect(), QColor("#14201b"))
        tier = max(abs(self.chunk_x), abs(self.chunk_y))
        painter.setPen(QColor("#d5ded7"))
        painter.setFont(QFont("DejaVu Sans Mono", 9))
        painter.drawText(8, 15, "Chunk (%d,%d)  Biome tier %d" % (self.chunk_x, self.chunk_y, tier))
        colors = ("#527a56", "#4c8580", "#8a7650", "#826276", "#6c7489", "#96744f")
        cell = min((self.width() - 20) // 9, (self.height() - 34) // 9)
        left = (self.width() - cell * 9) // 2
        top = 24 + max(0, (self.height() - 24 - cell * 9) // 2)
        for row in range(-4, 5):
            for column in range(-4, 5):
                chunk_x = self.chunk_x + column
                chunk_y = self.chunk_y + row
                ring = max(abs(chunk_x), abs(chunk_y))
                x = left + (column + 4) * cell
                y = top + (row + 4) * cell
                rect = (x, y, cell - 2, cell - 2)
                painter.fillRect(*rect, QColor(colors[ring % len(colors)]))
                painter.setPen(QPen(QColor("#0b100e"), 1))
                painter.drawRect(*rect)
                if ring > 0 and abs(chunk_x) == ring and abs(chunk_y) == ring:
                    painter.setPen(QColor("#fff1bc"))
                    painter.setFont(QFont("DejaVu Sans Mono", max(7, cell // 2), QFont.Weight.Bold))
                    painter.drawText(x, y, cell - 2, cell - 2, Qt.AlignmentFlag.AlignCenter, "*")
        center = (left + 4 * cell, top + 4 * cell, cell - 2, cell - 2)
        painter.setPen(QPen(QColor("#ffffff"), 2))
        painter.drawRect(*center)
        painter.end()


class CardputerSimulator(QMainWindow):
    def __init__(self, binary):
        super().__init__()
        self.binary = str(binary)
        self.setWindowTitle("Hollow Road Cardputer Simulator")
        self.resize(1120, 900)
        self.setMinimumSize(880, 700)

        app_data = Path(QStandardPaths.writableLocation(QStandardPaths.StandardLocation.AppDataLocation))
        self.data_dir = app_data / "simulator"
        self.data_dir.mkdir(parents=True, exist_ok=True)
        self.nvs_path = self.data_dir / "preferences.bin"
        self.output_temp = tempfile.TemporaryDirectory(prefix="idleatom-sim-screen-")
        self.output_dir = Path(self.output_temp.name)
        self.process = QProcess(self)
        self.process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.process.readyReadStandardOutput.connect(self.read_process_output)
        self.process.finished.connect(self.simulator_finished)
        self.process.errorOccurred.connect(self.simulator_error)
        self.process_output_buffer = ""
        self.telemetry_offset = 0
        self.last_frame_stamp = None
        self.paused = False
        self.accel_x = 0
        self.accel_y = 0
        self.transfer_process = None
        self.transfer_output = ""

        self._build_ui()
        self.refresh_ports()
        self.start_simulator()
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.refresh_screen_and_logs)
        self.timer.start(50)

    def _build_ui(self):
        central = QWidget()
        layout = QVBoxLayout(central)
        toolbar = QHBoxLayout()
        self.status = QLabel("Starting simulated device…")
        toolbar.addWidget(self.status, 1)
        self.speed = QComboBox()
        for label, value in (("0.5x", "0.5"), ("1x", "1"), ("2x", "2"),
                             ("4x", "4"), ("8x", "8"), ("32x fast", "32"),
                             ("96x turbo", "96")):
            self.speed.addItem(label, value)
        self.speed.setCurrentIndex(6)
        self.speed.currentIndexChanged.connect(self.set_speed)
        toolbar.addWidget(QLabel("Speed"))
        toolbar.addWidget(self.speed)
        self.pause_button = QPushButton("Pause")
        self.pause_button.clicked.connect(self.toggle_pause)
        toolbar.addWidget(self.pause_button)
        reset_button = QPushButton("Reset Hero to Level 1")
        reset_button.setToolTip("Erase this simulator's hero, inventory, bank, and progression")
        reset_button.clicked.connect(self.reset_hero)
        toolbar.addWidget(reset_button)
        self.reset_shortcut = QShortcut(QKeySequence("Ctrl+Shift+R"), self)
        self.reset_shortcut.activated.connect(self.reset_hero)
        layout.addLayout(toolbar)

        body = QSplitter(Qt.Orientation.Horizontal)
        screen_panel = QWidget()
        screen_layout = QVBoxLayout(screen_panel)
        screen_layout.addWidget(QLabel("Cardputer screen · 240 × 135"))
        self.screen = QLabel("Waiting for firmware frame")
        self.screen.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.screen.setMinimumSize(405, 720)
        self.screen.setStyleSheet("background: #101915; color: #d5ded7; border: 1px solid #435449")
        self.screen.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        screen_layout.addWidget(self.screen, 1)
        body.addWidget(screen_panel)

        controls_panel = QWidget()
        controls = QVBoxLayout(controls_panel)
        controls.addWidget(QLabel("Device buttons"))
        button_row = QHBoxLayout()
        self.button_a = QPushButton("A\nTap: Inspect   Hold: Menu")
        self.button_a.setMinimumHeight(64)
        self.button_a.pressed.connect(lambda: self.send_command("A_DOWN"))
        self.button_a.released.connect(lambda: self.send_command("A_UP"))
        self.button_b = QPushButton("B\nSuggest next skill")
        self.button_b.setMinimumHeight(64)
        self.button_b.clicked.connect(lambda: self.send_command("B_TAP"))
        button_row.addWidget(self.button_a)
        button_row.addWidget(self.button_b)
        controls.addLayout(button_row)
        combat_focus = QPushButton("Combat focus · 1 simulated hour (C)")
        combat_focus.clicked.connect(lambda: self.send_command("FOCUS_COMBAT"))
        controls.addWidget(combat_focus)
        controls.addWidget(QLabel("Movement (WASD or arrows)"))
        movement = QGridLayout()
        for label, command, row, column in (
            ("↑", "MOVE_UP", 0, 1), ("←", "MOVE_LEFT", 1, 0),
            ("↓", "MOVE_DOWN", 1, 1), ("→", "MOVE_RIGHT", 1, 2),
        ):
            button = QPushButton(label)
            button.setMinimumSize(48, 40)
            button.pressed.connect(lambda value=command: self.send_command(value))
            button.released.connect(lambda: self.send_command("MOVE_STOP"))
            movement.addWidget(button, row, column)
        controls.addLayout(movement)

        controls.addWidget(QLabel("Biome tiers · * boss / rare chunk"))
        self.chunk_grid = ChunkGrid()
        controls.addWidget(self.chunk_grid)

        controls.addWidget(QLabel("Simulated accelerometer (g)"))
        self.accel_x_slider = QSlider(Qt.Orientation.Horizontal)
        self.accel_y_slider = QSlider(Qt.Orientation.Horizontal)
        for label, slider in (("X", self.accel_x_slider), ("Y", self.accel_y_slider)):
            slider.setRange(-100, 100)
            slider.setValue(0)
            row = QHBoxLayout()
            row.addWidget(QLabel(label))
            row.addWidget(slider, 1)
            controls.addLayout(row)
        self.accel_x_slider.valueChanged.connect(lambda value: self.set_accelerometer("x", value))
        self.accel_y_slider.valueChanged.connect(lambda value: self.set_accelerometer("y", value))

        controls.addSpacing(12)
        controls.addWidget(QLabel("Device save transfer"))
        ports_row = QHBoxLayout()
        self.port = QComboBox()
        self.port.setEditable(True)
        ports_row.addWidget(self.port, 1)
        refresh = QPushButton("Refresh")
        refresh.clicked.connect(self.refresh_ports)
        ports_row.addWidget(refresh)
        controls.addLayout(ports_row)
        export_button = QPushButton("Export from Cardputer and load")
        export_button.clicked.connect(self.export_device_save)
        controls.addWidget(export_button)
        import_button = QPushButton("Load save package…")
        import_button.clicked.connect(self.import_save_package)
        controls.addWidget(import_button)
        controls.addWidget(QLabel("The device export is read-only. It copies the exact saved Preferences blobs."))

        controls.addSpacing(12)
        controls.addWidget(QLabel("Raw firmware telemetry"))
        self.raw_log = QPlainTextEdit()
        self.raw_log.setReadOnly(True)
        self.raw_log.setMaximumBlockCount(1200)
        self.raw_log.setLineWrapMode(QPlainTextEdit.LineWrapMode.NoWrap)
        self.raw_log.setStyleSheet("font-family: monospace; font-size: 10px")
        controls.addWidget(self.raw_log, 1)
        body.addWidget(controls_panel)
        body.setStretchFactor(0, 2)
        body.setStretchFactor(1, 1)
        layout.addWidget(body, 1)
        self.setCentralWidget(central)

    def start_simulator(self):
        if self.process.state() != QProcess.ProcessState.NotRunning:
            return
        self.process_output_buffer = ""
        self.simulator_seed = secrets.randbits(32) or 1
        self.process.start(self.binary, [str(self.output_dir), str(self.nvs_path),
                                         "--seed", str(self.simulator_seed)])

    def send_command(self, command):
        if self.process.state() == QProcess.ProcessState.Running:
            self.process.write((command + "\n").encode("ascii"))

    def set_speed(self):
        self.send_command("SPEED " + self.speed.currentData())

    def set_accelerometer(self, axis, value):
        if axis == "x": self.accel_x = value / 100.0
        else: self.accel_y = value / 100.0
        self.send_command("ACCEL %.2f %.2f" % (self.accel_x, self.accel_y))

    def toggle_pause(self):
        self.paused = not self.paused
        self.send_command("PAUSE" if self.paused else "RESUME")
        self.pause_button.setText("Resume" if self.paused else "Pause")

    def refresh_ports(self):
        current = self.port.currentText() if hasattr(self, "port") else ""
        ports = [item.device for item in list_ports.comports()]
        if not hasattr(self, "port"):
            return
        self.port.clear()
        self.port.addItems(ports)
        if current:
            self.port.setCurrentText(current)

    def refresh_screen_and_logs(self):
        frame_path = self.output_dir / "screen.rgb565"
        text_path = self.output_dir / "screen-text.json"
        try:
            stamp = (frame_path.stat().st_mtime_ns, text_path.stat().st_mtime_ns)
            if stamp != self.last_frame_stamp:
                raw = frame_path.read_bytes()
                if len(raw) == SCREEN_W * SCREEN_H * 2:
                    pixels = array("H")
                    pixels.frombytes(raw)
                    pixels.byteswap()
                    image = QImage(pixels.tobytes(), SCREEN_W, SCREEN_H, SCREEN_W * 2,
                                   QImage.Format.Format_RGB16).copy()
                    painter = QPainter(image)
                    painter.setRenderHint(QPainter.RenderHint.TextAntialiasing, False)
                    painter.setFont(QFont("DejaVu Sans Mono", 7))
                    for command in json.loads(text_path.read_text()):
                        painter.setPen(rgb565_to_color(command["color"]))
                        for line_number, line in enumerate(command["text"].split("\n")):
                            painter.drawText(command["x"], command["y"] + 8 + line_number * 9, line)
                    painter.end()
                    pixmap = QPixmap.fromImage(image).scaled(
                        QSize(SCREEN_W * 3, SCREEN_H * 3),
                        Qt.AspectRatioMode.IgnoreAspectRatio,
                        Qt.TransformationMode.FastTransformation,
                    )
                    self.screen.setPixmap(pixmap)
                    self.last_frame_stamp = stamp
        except (OSError, ValueError, json.JSONDecodeError):
            pass

        log_path = self.output_dir / "telemetry.jsonl"
        try:
            with log_path.open("rb") as stream:
                stream.seek(self.telemetry_offset)
                content = stream.read()
                self.telemetry_offset = stream.tell()
            if content:
                decoded = content.decode("utf-8", errors="replace")
                lines = decoded.splitlines()
                for line in lines:
                    try:
                        event = json.loads(line)
                    except json.JSONDecodeError:
                        continue
                    if event.get("type") == "state":
                        chunk_x = event.get("chunk_x", 0)
                        chunk_y = event.get("chunk_y", 0)
                        tier = event.get("biome_tier", max(abs(chunk_x), abs(chunk_y)))
                        special = " · BOSS/RARE" if event.get("boss_rare_site") else ""
                        self.status.setText(
                            "HP %(hp)s/%(max_hp)s · %(skill)s · %(goal)s · chunk (%(chunk_x)s,%(chunk_y)s) T%(tier)s%(special)s · bag %(inventory_slots)s/%(inventory_capacity)s"
                            % {**event, "chunk_x": chunk_x, "chunk_y": chunk_y,
                               "tier": tier, "special": special})
                        self.chunk_grid.set_chunk(chunk_x, chunk_y)
                self.raw_log.appendPlainText(decoded.rstrip("\n"))
        except OSError:
            pass

    def read_process_output(self):
        self.process_output_buffer += bytes(self.process.readAllStandardOutput()).decode("utf-8", errors="replace")
        if "SIM_READY" in self.process_output_buffer:
            self.status.setText("Simulated Cardputer running · Preferences saved on this PC")
            self.set_speed()
            self.process_output_buffer = self.process_output_buffer.split("\n")[-1]

    def simulator_finished(self, exit_code, _exit_status):
        if exit_code:
            self.status.setText("Simulator exited with code %s" % exit_code)

    def simulator_error(self, _error):
        QMessageBox.critical(self, "Simulator", self.process.errorString())

    def restart_simulator(self, clear_save=False):
        if self.process.state() == QProcess.ProcessState.Running:
            self.process.write(b"QUIT\n")
            if not self.process.waitForFinished(3000):
                self.process.kill()
                self.process.waitForFinished(1000)
        # The simulated firmware saves during normal shutdown. Resetting must
        # therefore erase Preferences only after the process has exited.
        if clear_save:
            self.nvs_path.unlink(missing_ok=True)
        self.output_temp.cleanup()
        self.output_temp = tempfile.TemporaryDirectory(prefix="idleatom-sim-screen-")
        self.output_dir = Path(self.output_temp.name)
        self.last_frame_stamp = None
        self.telemetry_offset = 0
        self.raw_log.clear()
        self.paused = False
        self.pause_button.setText("Pause")
        self.accel_x = self.accel_y = 0
        self.accel_x_slider.setValue(0)
        self.accel_y_slider.setValue(0)
        self.start_simulator()

    def reset_hero(self):
        answer = QMessageBox.question(
            self, "Reset Simulator Hero",
            "Reset this simulator hero to level 1?\n\n"
            "Skills, inventory, equipment, bank contents, map progress, and soulbound account unlocks will be erased."
        )
        if answer != QMessageBox.StandardButton.Yes:
            return
        self.restart_simulator(clear_save=True)

    def import_save_package(self):
        filename, _ = QFileDialog.getOpenFileName(self, "Load Cardputer save package", "",
                                                  "IdleAtom save package (*.json)")
        if not filename:
            return
        try:
            package = json.loads(Path(filename).read_text())
            validate_package(package)
            write_simulator_nvs(package, self.nvs_path)
            self.restart_simulator()
        except (OSError, ValueError, json.JSONDecodeError) as error:
            QMessageBox.critical(self, "Save import", str(error))

    def export_device_save(self):
        port = self.port.currentText().strip()
        if not port:
            QMessageBox.warning(self, "Device save", "Select the Cardputer serial port first.")
            return
        filename, _ = QFileDialog.getSaveFileName(self, "Save Cardputer progress on this PC",
                                                  str(self.data_dir / "device-save.json"),
                                                  "IdleAtom save package (*.json)")
        if not filename:
            return
        script = str(SIM_DIR / "save_transfer.py")
        self.transfer_process = QProcess(self)
        self.transfer_process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.transfer_process.readyReadStandardOutput.connect(self.read_transfer_output)
        self.transfer_process.finished.connect(lambda code, _status: self.finish_export(code, filename))
        self.transfer_output = ""
        self.status.setText("Requesting read-only save export from %s…" % port)
        self.transfer_process.start(sys.executable, [script, "export", "--port", port, "--output", filename])

    def read_transfer_output(self):
        if self.transfer_process:
            self.transfer_output += bytes(self.transfer_process.readAllStandardOutput()).decode("utf-8", errors="replace")

    def finish_export(self, exit_code, filename):
        if exit_code:
            QMessageBox.warning(self, "Device save export",
                                self.transfer_output or "The Cardputer did not return a save package.")
            self.status.setText("Save export failed; close the serial logger if it owns the port.")
            return
        try:
            package = json.loads(Path(filename).read_text())
            validate_package(package)
            write_simulator_nvs(package, self.nvs_path)
            self.restart_simulator()
            self.status.setText("Device save imported into the simulator; package saved at " + filename)
        except (OSError, ValueError, json.JSONDecodeError) as error:
            QMessageBox.critical(self, "Device save export", str(error))

    def keyPressEvent(self, event):
        mapping = {
            Qt.Key.Key_Up: "MOVE_UP", Qt.Key.Key_W: "MOVE_UP",
            Qt.Key.Key_Down: "MOVE_DOWN", Qt.Key.Key_S: "MOVE_DOWN",
            Qt.Key.Key_Left: "MOVE_LEFT", Qt.Key.Key_A: "MOVE_LEFT",
            Qt.Key.Key_Right: "MOVE_RIGHT", Qt.Key.Key_D: "MOVE_RIGHT",
            Qt.Key.Key_Space: "A_DOWN",
            Qt.Key.Key_C: "FOCUS_COMBAT",
        }
        command = mapping.get(event.key())
        if command and not event.isAutoRepeat():
            self.send_command(command)
            event.accept()
        elif event.key() in (Qt.Key.Key_Return, Qt.Key.Key_Enter, Qt.Key.Key_B):
            if not event.isAutoRepeat(): self.send_command("B_TAP")
            event.accept()
        else:
            super().keyPressEvent(event)

    def keyReleaseEvent(self, event):
        key = event.key()
        if key in (Qt.Key.Key_Up, Qt.Key.Key_W, Qt.Key.Key_Down, Qt.Key.Key_S,
                   Qt.Key.Key_Left, Qt.Key.Key_A, Qt.Key.Key_Right, Qt.Key.Key_D):
            if not event.isAutoRepeat(): self.send_command("MOVE_STOP")
            event.accept()
        elif key == Qt.Key.Key_Space:
            if not event.isAutoRepeat(): self.send_command("A_UP")
            event.accept()
        else:
            super().keyReleaseEvent(event)

    def closeEvent(self, event):
        if self.process.state() == QProcess.ProcessState.Running:
            self.process.write(b"QUIT\n")
            if not self.process.waitForFinished(1500): self.process.kill()
        event.accept()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--headless-frames", type=int, help="run a short native smoke test without the GUI")
    parser.add_argument("--output", type=Path, help=argparse.SUPPRESS)
    parser.add_argument("--nvs", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.headless_frames is not None:
        if args.output is None or args.nvs is None:
            parser.error("--headless-frames requires --output and --nvs")
        binary = build_binary()
        return subprocess.call([str(binary), str(args.output), str(args.nvs),
                                 "--headless-frames", str(args.headless_frames)])
    app = QApplication(sys.argv[:1])
    app.setOrganizationName("IdleAtom")
    app.setApplicationName("CardputerSimulator")
    try:
        binary = build_binary()
    except (OSError, RuntimeError) as error:
        QMessageBox.critical(None, "Simulator build", str(error))
        return 1
    window = CardputerSimulator(binary)
    window.showMinimized()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())
