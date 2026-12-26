"""Hollow Road desktop development companion: monitor, previews and build tools."""

import argparse
import csv
import json
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
from collections import deque
from pathlib import Path

from PIL.ImageQt import ImageQt
from PySide6.QtCore import QProcess, QRectF, Qt, QThread, QTimer, Signal
from PySide6.QtGui import QAction, QColor, QFont, QIcon, QPainter, QPalette, QPen, QPixmap
from PySide6.QtWidgets import (
    QApplication, QCheckBox, QComboBox, QDockWidget, QFileDialog, QFormLayout,
    QGraphicsScene, QGraphicsView, QGridLayout, QHBoxLayout, QLabel, QLineEdit,
    QMainWindow, QMessageBox, QPushButton, QSpinBox, QSplitter, QStyle,
    QTabWidget, QTextEdit, QToolBar, QTreeWidget, QTreeWidgetItem, QVBoxLayout, QWidget,
)

from companion_data import ARMOR_PREVIEW_PRESETS, ROOT, WoodlandProject
from world_editor import WorldBuilderWidget
from game_data_editor import GameDataWidget
from cave_editor import CaveBuilderWidget
from log_hero_serial import DEFAULT_RETENTION_MIB, DEVICE_COMMANDS, run, select_port
from serial.tools import list_ports

PIO_PYTHON = Path.home() / ".platformio" / "penv" / "bin" / "python"
ICON = ROOT / "tools" / "hero_logger.png"


def pixmap(image):
    return QPixmap.fromImage(ImageQt(image))


class SerialWorker(QThread):
    record = Signal(object, str)
    failed = Signal(str)

    def __init__(self, args, parent=None):
        super().__init__(parent)
        self.args = args
        self.stop = threading.Event()
        self.commands = queue.Queue(maxsize=16)

    def run(self):
        try:
            run(self.args, self.stop, self.commands, lambda entry, path: self.record.emit(entry, str(path)))
        except Exception as error:
            self.failed.emit(str(error))


class MapView(QGraphicsView):
    def __init__(self):
        super().__init__()
        self.setDragMode(QGraphicsView.DragMode.ScrollHandDrag)
        self.setTransformationAnchor(QGraphicsView.ViewportAnchor.AnchorUnderMouse)
        self.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform, False)
        self.setBackgroundBrush(QColor("#e2e8e3"))

    def wheelEvent(self, event):
        factor = 1.2 if event.angleDelta().y() > 0 else 1 / 1.2
        scale = self.transform().m11() * factor
        if 0.2 <= scale <= 8:
            self.scale(factor, factor)
        event.accept()


class Companion(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Hollow Road Development Companion")
        self.setWindowIcon(QIcon(str(ICON)))
        self.resize(1280, 850)
        self.setMinimumSize(1000, 700)
        self.project = WoodlandProject()
        self.worker = None
        self.connected = False
        self.usb_identity = None
        self.archive_path = None
        self.session_id = None
        self.history = deque(maxlen=2000)
        self.latest = {}
        self.count = 0
        self.pending_flash = False
        self.closing = False
        self.jobs = deque()
        self.job_busy = False
        self.job_kind = ""
        self.job_output = ""
        self.metrics = self.load_metrics()
        self.inspector_dirty = False
        self.process = QProcess(self)
        self.process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.process.readyReadStandardOutput.connect(self.process_output)
        self.process.finished.connect(self.process_finished)
        self.process.errorOccurred.connect(self.process_error)
        self.setup_ui()
        self.reload_map()
        self.refresh_preview()
        self.refresh_ports()
        self.inspector_timer = QTimer(self)
        self.inspector_timer.timeout.connect(self.refresh_live_view)
        self.inspector_timer.start(200)

    def icon_button(self, text, symbol, callback):
        button = QPushButton(self.style().standardIcon(symbol), text)
        button.clicked.connect(callback)
        return button

    def setup_ui(self):
        toolbar = QToolBar("Recording")
        toolbar.setMovable(False)
        self.addToolBar(toolbar)
        self.port = QComboBox()
        self.port.setEditable(True)
        self.port.setMinimumWidth(130)
        toolbar.addWidget(QLabel(" Port "))
        toolbar.addWidget(self.port)
        refresh = QAction(self.style().standardIcon(QStyle.StandardPixmap.SP_BrowserReload), "Refresh ports", self)
        refresh.triggered.connect(self.refresh_ports)
        toolbar.addAction(refresh)
        toolbar.addSeparator()
        self.duration = QSpinBox()
        self.duration.setRange(1, 86400)
        self.duration.setValue(60)
        self.duration.setSuffix(" s")
        toolbar.addWidget(self.duration)
        self.continuous = QCheckBox("Continuous")
        toolbar.addWidget(self.continuous)
        self.start_button = self.icon_button("Record", QStyle.StandardPixmap.SP_MediaPlay, self.start_recording)
        self.stop_button = self.icon_button("Stop", QStyle.StandardPixmap.SP_MediaStop, self.stop_recording)
        self.stop_button.setEnabled(False)
        toolbar.addWidget(self.start_button)
        toolbar.addWidget(self.stop_button)
        toolbar.addSeparator()
        toolbar.addWidget(self.icon_button("Open Session", QStyle.StandardPixmap.SP_DialogOpenButton, self.open_session))
        toolbar.addWidget(self.icon_button("Export", QStyle.StandardPixmap.SP_DialogSaveButton, self.export_session))
        self.connection_label = QLabel(" Idle ")
        toolbar.addWidget(self.connection_label)

        self.tabs = QTabWidget()
        self.setCentralWidget(self.tabs)
        map_page = QWidget()
        map_layout = QVBoxLayout(map_page)
        map_controls = QHBoxLayout()
        self.map_area = QComboBox()
        self.map_area.addItem("Woodland", "world")
        self.map_area.addItem("Gloam Tunnels", "cave")
        self.map_area.currentIndexChanged.connect(self.reload_map)
        map_controls.addWidget(QLabel("Area"))
        map_controls.addWidget(self.map_area)
        self.overlay_checks = {}
        for name in ("Collisions", "Encounters", "Quiet Zones", "Banks", "Foraging", "Transitions", "Reachability"):
            check = QCheckBox(name)
            check.setChecked(name in ("Encounters", "Banks", "Foraging", "Transitions"))
            check.toggled.connect(self.update_overlays)
            self.overlay_checks[name] = check
            map_controls.addWidget(check)
        map_controls.addStretch()
        map_controls.addWidget(self.icon_button("Fit", QStyle.StandardPixmap.SP_TitleBarMaxButton, self.fit_map))
        map_controls.addWidget(self.icon_button("Reload", QStyle.StandardPixmap.SP_BrowserReload, self.reload_project))
        map_layout.addLayout(map_controls)
        self.scene = QGraphicsScene(self)
        self.map_view = MapView()
        self.map_view.setScene(self.scene)
        map_layout.addWidget(self.map_view)
        self.map_label = QLabel()
        map_layout.addWidget(self.map_label)
        self.tabs.addTab(map_page, "World Map")

        self.world_builder = WorldBuilderWidget(self.project, self)
        self.world_builder.rebuildRequested.connect(self.rebuild_world_maps)
        self.tabs.addTab(self.world_builder, "World Builder")

        self.game_data = GameDataWidget(self.project.root, self)
        self.game_data.rebuildRequested.connect(self.rebuild_world_maps)
        self.tabs.addTab(self.game_data, "Game Data")

        self.cave_builder = CaveBuilderWidget(self.project, self)
        self.cave_builder.rebuildRequested.connect(self.rebuild_world_maps)
        self.tabs.addTab(self.cave_builder, "Cave Builder")

        preview_page = QWidget()
        preview_layout = QVBoxLayout(preview_page)
        controls = QHBoxLayout()
        self.weapon = QComboBox()
        self.shield = QComboBox()
        self.armor = QComboBox()
        self.armor.addItems(ARMOR_PREVIEW_PRESETS)
        self.pose = QComboBox()
        self.pose.addItems(["idle", "action"])
        self.preview_scale = QComboBox()
        self.preview_scale.addItems(["1x", "4x", "Device scale"])
        self.preview_scale.setCurrentIndex(1)
        self.pivots = QCheckBox("Pivots")
        self.pivots.setChecked(True)
        for label, widget in (("Weapon", self.weapon), ("Shield", self.shield), ("Armor", self.armor), ("Pose", self.pose), ("View", self.preview_scale)):
            controls.addWidget(QLabel(label))
            controls.addWidget(widget)
            widget.currentIndexChanged.connect(self.refresh_preview)
        self.pivots.toggled.connect(self.refresh_preview)
        controls.addWidget(self.pivots)
        preview_layout.addLayout(controls)
        self.preview_scene = QGraphicsScene(self)
        self.preview_view = MapView()
        self.preview_view.setScene(self.preview_scene)
        preview_layout.addWidget(self.preview_view)
        self.preview_metadata = QLabel()
        preview_layout.addWidget(self.preview_metadata)
        self.tabs.addTab(preview_page, "Equipment Preview")
        self.populate_equipment()

        inspector_dock = QDockWidget("Hero Inspector", self)
        inspector = QWidget()
        inspector_layout = QVBoxLayout(inspector)
        self.summary = QLabel("No telemetry loaded")
        self.summary.setWordWrap(True)
        inspector_layout.addWidget(self.summary)
        self.inspector = QTreeWidget()
        self.inspector.setHeaderLabels(["Field", "Value"])
        inspector_layout.addWidget(self.inspector)
        self.commands = QComboBox()
        for command in DEVICE_COMMANDS:
            self.commands.addItem(command.replace("_", " ").title(), command)
        self.command_button = QPushButton("Send Command")
        self.command_button.setEnabled(False)
        self.command_button.clicked.connect(self.send_command)
        inspector_layout.addWidget(self.commands)
        inspector_layout.addWidget(self.command_button)
        inspector_dock.setWidget(inspector)
        self.addDockWidget(Qt.DockWidgetArea.RightDockWidgetArea, inspector_dock)

        events_dock = QDockWidget("Serial Events", self)
        events_panel = QWidget()
        events_layout = QVBoxLayout(events_panel)
        event_controls = QHBoxLayout()
        self.event_filter = QComboBox()
        self.event_filter.addItems(["All", "Decisions", "Combat", "Banking", "Errors", "Messages"])
        self.event_filter.currentTextChanged.connect(self.refresh_events)
        self.search = QLineEdit()
        self.search.setPlaceholderText("Filter events")
        self.search.textChanged.connect(self.refresh_events)
        self.pause_view = QCheckBox("Pause View")
        self.pause_view.toggled.connect(self.refresh_events)
        event_controls.addWidget(self.event_filter)
        event_controls.addWidget(self.search)
        event_controls.addWidget(self.pause_view)
        clear = QPushButton("Clear View")
        clear.clicked.connect(self.clear_events)
        event_controls.addWidget(clear)
        export_events = QPushButton("Export Events CSV")
        export_events.clicked.connect(self.export_events)
        event_controls.addWidget(export_events)
        events_layout.addLayout(event_controls)
        self.events = QTreeWidget()
        self.events.setHeaderLabels(["Received (UTC)", "Type", "Details"])
        self.events.setColumnWidth(0, 160)
        self.events.setColumnWidth(1, 150)
        events_layout.addWidget(self.events)
        events_dock.setWidget(events_panel)
        self.addDockWidget(Qt.DockWidgetArea.BottomDockWidgetArea, events_dock)

        build_dock = QDockWidget("Pipeline & Firmware", self)
        build_panel = QWidget()
        build_layout = QVBoxLayout(build_panel)
        build_controls = QHBoxLayout()
        self.build_buttons = []
        for label, icon, callback in (("Regenerate Header", QStyle.StandardPixmap.SP_BrowserReload, self.regenerate),
                                     ("Validate", QStyle.StandardPixmap.SP_DialogApplyButton, self.validate),
                                     ("Build", QStyle.StandardPixmap.SP_ComputerIcon, self.build),
                                     ("Flash", QStyle.StandardPixmap.SP_ArrowUp, self.flash)):
            button = self.icon_button(label, icon, callback)
            self.build_buttons.append(button)
            build_controls.addWidget(button)
        build_layout.addLayout(build_controls)
        preparation = QHBoxLayout()
        self.preparation = QComboBox()
        for script in sorted((ROOT / "tools").glob("prepare_*.py")):
            self.preparation.addItem(script.name, script)
        preparation.addWidget(self.preparation)
        self.prepare_button = QPushButton("Run Preparation")
        self.prepare_button.clicked.connect(self.prepare)
        preparation.addWidget(self.prepare_button)
        build_layout.addLayout(preparation)
        self.build_metrics = QLabel("RAM / flash: no build measured")
        if "ram" in self.metrics and "flash" in self.metrics:
            self.build_metrics.setText("Last build: RAM %.1f KiB   |   FLASH %.1f KiB" %
                                      (self.metrics["ram"] / 1024, self.metrics["flash"] / 1024))
        self.build_output = QTextEdit()
        self.build_output.setReadOnly(True)
        self.build_output.document().setMaximumBlockCount(3000)
        build_layout.addWidget(self.build_metrics)
        build_layout.addWidget(self.build_output)
        build_dock.setWidget(build_panel)
        self.addDockWidget(Qt.DockWidgetArea.BottomDockWidgetArea, build_dock)
        self.tabifyDockWidget(events_dock, build_dock)
        events_dock.raise_()
        self.resizeDocks([inspector_dock], [300], Qt.Orientation.Horizontal)
        self.resizeDocks([events_dock], [230], Qt.Orientation.Vertical)

        settings_dock = QDockWidget("Archive Settings", self)
        settings = QWidget()
        form = QFormLayout(settings)
        self.folder = QLineEdit(str(ROOT / "logs" / "hero"))
        self.rotation = QSpinBox()
        self.rotation.setRange(1, 4096)
        self.rotation.setValue(8)
        self.retention = QSpinBox()
        self.retention.setRange(0, 1000000)
        self.retention.setValue(DEFAULT_RETENTION_MIB)
        form.addRow("Folder", self.folder)
        form.addRow("Rotate (MiB)", self.rotation)
        form.addRow("Retention (MiB; 0 unlimited)", self.retention)
        settings_dock.setWidget(settings)
        self.addDockWidget(Qt.DockWidgetArea.RightDockWidgetArea, settings_dock)
        self.statusBar().showMessage("Idle — recording is not started")

    def refresh_ports(self):
        current = self.port.currentText() or "auto"
        self.port.clear()
        self.port.addItems(["auto"] + [item.device for item in list_ports.comports()])
        self.port.setCurrentText(current)

    def reload_project(self):
        try:
            self.project.reload()
            self.populate_equipment()
            self.reload_map()
            if hasattr(self, "world_builder"):
                self.world_builder.reload()
            if hasattr(self, "game_data"):
                self.game_data.reload()
            if hasattr(self, "cave_builder"):
                self.cave_builder.reload()
            self.refresh_preview()
        except Exception as error:
            QMessageBox.critical(self, "Asset reload", str(error))

    def reload_map(self):
        area = self.map_area.currentData()
        self.scene.clear()
        self.scene.addPixmap(pixmap(self.project.map_image(area)))
        width, height = self.project.map_dimensions(area)
        self.scene.setSceneRect(0, 0, width, height)
        self.overlay_items = {}
        self.navigation_overlay = None
        for name in self.overlay_checks:
            self.overlay_items[name] = []
        if area == "world":
            for shape in self.project.collisions:
                pen = QPen(QColor("#e45c66"), 1)
                if shape["shape"] == "rect":
                    item = self.scene.addRect(*shape["rect"], pen)
                else:
                    x, y = shape["center"]
                    rx, ry = shape["radii"]
                    item = self.scene.addEllipse(x-rx, y-ry, 2*rx, 2*ry, pen)
                self.overlay_items["Collisions"].append(item)
            for encounter in self.project.world["encounter_markers"]:
                x, y, radius = encounter["x"], encounter["y"], encounter["activation_radius"]
                self.overlay_items["Encounters"].append(self.scene.addEllipse(x-radius, y-radius, radius*2, radius*2,
                                                                              QPen(QColor("#eeb544"), 1)))
            for zone in self.project.world["quiet_zones"]:
                x, y, radius = zone["x"], zone["y"], zone["radius"]
                self.overlay_items["Quiet Zones"].append(self.scene.addEllipse(x-radius, y-radius, radius*2, radius*2,
                                                                              QPen(QColor("#6fa7e7"), 1)))
            for x, y in self.project.bank_positions():
                if "bank_chest_closed" in self.project.images:
                    meta = self.project.manifest["bank_chest_closed"]
                    chest = self.scene.addPixmap(pixmap(self.project.images["bank_chest_closed"]))
                    chest.setPos(x-meta["pivot"][0], y-meta["pivot"][1])
                    self.overlay_items["Banks"].append(chest)
                self.overlay_items["Banks"].append(self.scene.addRect(x-16, y-12, 32, 20, QPen(QColor("#fff4b2"), 1)))
        else:
            collision = self.scene.addPixmap(pixmap(self.project.cave_collision_image()))
            self.overlay_items["Collisions"].append(collision)
            for x, y in (self.project.cave["entrance"], self.project.cave["ladder"]):
                self.overlay_items["Transitions"].append(self.scene.addEllipse(x-12, y-12, 24, 24,
                    QPen(QColor("#fff4b2"), 2)))
            for encounter in self.project.cave.get("rare_encounters", []):
                x, y, radius = encounter["x"], encounter["y"], encounter["activation_radius"]
                self.overlay_items["Encounters"].append(self.scene.addEllipse(
                    x-radius, y-radius, radius*2, radius*2, QPen(QColor("#b384c4"), 2)))
        resource_colors = {"mushroom": "#f08a5d", "herb": "#79c989", "flint": "#69b9d4"}
        for kind, x, y in self.project.foraging_positions(area):
            self.overlay_items["Foraging"].append(self.scene.addEllipse(x-9, y-9, 18, 18,
                QPen(QColor(resource_colors[kind]), 2)))
        self.hero_marker = self.scene.addEllipse(-5, -5, 10, 10, QPen(QColor("white"), 2), QColor("#00c9d5"))
        self.target_marker = self.scene.addRect(-5, -5, 10, 10, QPen(QColor("#ff5b72"), 2))
        self.goal_line = self.scene.addLine(0, 0, 0, 0, QPen(QColor("#ff5b72"), 1, Qt.PenStyle.DashLine))
        for item in (self.hero_marker, self.target_marker, self.goal_line):
            item.setZValue(100)
            item.setVisible(False)
        self.update_overlays()
        if area == "world":
            description = "%s props   |   %s Foraging nodes   |   %s bank chests" % (
                len(self.project.world["objects"]), len(self.project.foraging_positions(area)),
                len(self.project.bank_positions()))
        else:
            description = "%s cave props   |   %s Foraging nodes   |   %s rare encounter   |   entrance + ladder" % (
                len(self.project.cave["props"]), len(self.project.foraging_positions(area)),
                len(self.project.cave.get("rare_encounters", [])))
        self.map_label.setText("%s x %s px   |   %s   |   %s sprites" %
            (width, height, description, len(self.project.images)))
        self.update_markers()
        QTimer.singleShot(0, self.fit_map)

    def update_overlays(self):
        if not hasattr(self, "overlay_items"):
            return
        if self.overlay_checks["Reachability"].isChecked() and self.navigation_overlay is None:
            image, reached, total = self.project.reachability_image(self.map_area.currentData())
            self.navigation_overlay = self.scene.addPixmap(pixmap(image))
            self.navigation_overlay.setZValue(10)
            self.overlay_items["Reachability"].append(self.navigation_overlay)
            self.statusBar().showMessage("Reachability: %s / %s open grid cells from spawn" % (reached, total))
        for name, items in self.overlay_items.items():
            for item in items:
                item.setVisible(self.overlay_checks[name].isChecked())

    def fit_map(self):
        self.map_view.fitInView(self.scene.sceneRect(), Qt.AspectRatioMode.KeepAspectRatio)

    def populate_equipment(self):
        for widget, categories in ((self.weapon, {"sword", "bow", "staff", "axe"}), (self.shield, {"shield"})):
            previous = widget.currentData()
            widget.blockSignals(True)
            widget.clear()
            widget.addItem("Bare hands" if widget is self.weapon else "None", None)
            for name, meta in self.project.manifest.items():
                if meta.get("kind") == "equipment" and meta.get("category") in categories:
                    widget.addItem(name.replace("equip_", "").replace("_", " ").title(), name)
            index = widget.findData(previous)
            widget.setCurrentIndex(max(0, index))
            widget.blockSignals(False)

    def refresh_preview(self):
        if not hasattr(self, "preview_scene"):
            return
        self.preview_scene.clear()
        scale = {"1x": 1, "4x": 4, "Device scale": 2}[self.preview_scale.currentText()]
        for column, direction in enumerate(("north", "east", "south", "west")):
            image = self.project.equipment_preview(
                direction, self.pose.currentText(), self.weapon.currentData(), self.shield.currentData(),
                **ARMOR_PREVIEW_PRESETS[self.armor.currentText()]).crop((8, 16, 56, 64))
            left = column * (48*scale + 12)
            for row in range(6):
                for cell in range(6):
                    color = QColor("#e2e6e3") if (row+cell)%2 else QColor("#ffffff")
                    self.preview_scene.addRect(left+cell*8*scale, row*8*scale, 8*scale, 8*scale,
                                               QPen(Qt.PenStyle.NoPen), color)
            item = self.preview_scene.addPixmap(pixmap(image))
            item.setScale(scale)
            item.setPos(left, 0)
            text = self.preview_scene.addText(direction.title())
            text.setPos(left, 48*scale+4)
            if self.pivots.isChecked():
                x, y = left+24*scale, 38*scale
                self.preview_scene.addLine(x-5, y, x+5, y, QPen(QColor("#cc324e"), 1))
                self.preview_scene.addLine(x, y-5, x, y+5, QPen(QColor("#cc324e"), 1))
        self.preview_scene.setSceneRect(self.preview_scene.itemsBoundingRect().adjusted(-10, -10, 10, 10))
        self.preview_view.resetTransform()
        self.preview_metadata.setText("Base: 32 x 32   |   Attachments: 16 x 16   |   64-color RGB565 palette   |   Firmware hand anchors")

    def start_recording(self):
        if self.worker and self.worker.isRunning():
            return
        if self.job_busy or self.pending_flash:
            return
        if self.continuous.isChecked() and QMessageBox.question(self, "Continuous recording",
                "Record until Stop is clicked or this window closes?") != QMessageBox.StandardButton.Yes:
            return
        if self.retention.value() and self.retention.value() < self.rotation.value():
            QMessageBox.warning(self, "Archive settings", "Retention must be at least the rotation size.")
            return
        if not self.folder.text().strip():
            return
        args = argparse.Namespace(output=Path(self.folder.text()).expanduser(), rotate_mib=self.rotation.value(),
            max_mib=self.retention.value(), continuous=self.continuous.isChecked(), duration=self.duration.value(),
            port=self.port.currentText() or "auto", baud=115200, serial_number=self.usb_identity)
        self.worker = SerialWorker(args, self)
        self.worker.record.connect(self.receive_record)
        self.worker.failed.connect(lambda error: self.statusBar().showMessage("Logger error: " + error))
        self.worker.finished.connect(self.recording_finished)
        self.start_button.setEnabled(False)
        self.stop_button.setEnabled(True)
        self.connection_label.setText(" Connecting ")
        self.worker.start()

    def stop_recording(self):
        if self.worker and self.worker.isRunning():
            self.worker.stop.set()
            self.stop_button.setEnabled(False)
            self.connection_label.setText(" Stopping ")

    def recording_finished(self):
        self.connected = False
        self.command_button.setEnabled(False)
        self.start_button.setEnabled(not self.job_busy)
        self.stop_button.setEnabled(False)
        self.connection_label.setText(" Stopped ")
        if self.pending_flash:
            self.pending_flash = False
            self.execute_flash()
        if self.closing:
            self.close()

    def send_command(self):
        if not self.connected or not self.worker or self.worker.stop.is_set():
            return
        try:
            self.worker.commands.put_nowait(self.commands.currentData())
        except queue.Full:
            self.statusBar().showMessage("Command queue is full")

    def receive_record(self, record, path=""):
        if path:
            self.archive_path = Path(path)
            self.session_id = record.get("session")
        kind = record.get("kind")
        if kind == "connected":
            self.connected = True
            self.usb_identity = record.get("serial_number")
            self.connection_label.setText(" Connected ")
            self.command_button.setEnabled(True)
        elif kind in {"disconnected", "connection_error"}:
            self.connected = False
            self.command_button.setEnabled(False)
            self.connection_label.setText(" " + ("Reconnecting" if kind == "connection_error" else "Disconnected") + " ")
        self.count += 1
        data = record.get("device", {})
        event = data.get("type", kind)
        if event in {"state", "equipment", "timers", "transport", "inventory_policy"}:
            self.latest[event] = data
        elif event in {"skill", "item", "enemy"}:
            self.latest.setdefault(event, {})[data.get("name", data.get("id"))] = data
        if data:
            self.inspector_dirty = True
        if event not in {"state", "skill", "item", "enemy", "equipment", "timers", "snapshot_end", "ground_item", "transport", "inventory_policy"}:
            self.history.append(record)
            if not self.pause_view.isChecked() and self.matches_filter(record):
                self.append_event(record)
        self.statusBar().showMessage("%s records   |   %s" % (self.count, self.archive_path or "Replay"))

    def refresh_live_view(self):
        if self.inspector_dirty and not self.pause_view.isChecked():
            self.refresh_inspector()
            self.update_markers()
            self.inspector_dirty = False

    def refresh_inspector(self):
        self.inspector.clear()
        state = self.latest.get("state", {})
        self.summary.setText("%s  |  HP %s/%s\n%s: %s" % (state.get("skill", "--"), state.get("hp", "--"),
            state.get("max_hp", "--"), state.get("goal", "--"), state.get("reason", "--")))
        for section, values in self.latest.items():
            root = QTreeWidgetItem([section.title(), ""])
            self.inspector.addTopLevelItem(root)
            if section == "item":
                for name, item in values.items():
                    root.addChild(QTreeWidgetItem([name, "Carry %s / Bank %s" % (item.get("carried"), item.get("banked"))]))
            elif section in {"skill", "enemy"}:
                for key, value in values.items():
                    child = QTreeWidgetItem([str(key), ""])
                    root.addChild(child)
                    for field, content in value.items():
                        if field not in {"v", "seq", "ms", "type", "dropped"}:
                            child.addChild(QTreeWidgetItem([field, str(content)]))
            else:
                for field, content in values.items():
                    if field not in {"v", "seq", "ms", "type", "dropped"}:
                        root.addChild(QTreeWidgetItem([field, str(content)]))
            root.setExpanded(section in {"state", "equipment"})

    def update_markers(self):
        state = self.latest.get("state")
        if not state or not hasattr(self, "hero_marker"):
            return
        view_cave = self.map_area.currentData() == "cave"
        world_location = state.get("mode") != "shop" and bool(state.get("inside_cave")) == view_cave
        for item in (self.hero_marker, self.target_marker, self.goal_line):
            item.setVisible(world_location)
        if world_location:
            x, y = state.get("x", 0), state.get("y", 0)
            tx, ty = state.get("goal_x", x), state.get("goal_y", y)
            self.hero_marker.setPos(x, y)
            self.target_marker.setPos(tx, ty)
            self.goal_line.setLine(x, y, tx, ty)

    def event_values(self, record):
        data = record.get("device", {})
        event = data.get("type", record.get("kind", "unknown"))
        detail = {key: value for key, value in (data or record).items()
                  if key not in {"v", "seq", "ms", "type", "dropped", "kind", "received_at", "session", "port"}}
        return record.get("received_at", "")[11:23], event, json.dumps(detail, ensure_ascii=True)

    def matches_filter(self, record):
        values = self.event_values(record)
        event = values[1]
        groups = {"Decisions": {"decision", "skill_change", "review_deferred"},
                  "Combat": {"player_attack", "enemy_attack", "death", "xp", "drop"},
                  "Banking": {"bank_deposit", "bank_withdraw", "bank_close", "trade", "surplus_sale"},
                  "Errors": {"stuck", "path_failure", "connection_error", "partial"}, "Messages": {"message", "serial"}}
        group = self.event_filter.currentText()
        return (group == "All" or event in groups[group]) and self.search.text().lower() in " ".join(values).lower()

    def append_event(self, record):
        self.events.addTopLevelItem(QTreeWidgetItem(self.event_values(record)))
        while self.events.topLevelItemCount() > 1000:
            self.events.takeTopLevelItem(0)
        self.events.scrollToBottom()

    def refresh_events(self):
        if self.pause_view.isChecked():
            return
        self.events.clear()
        for record in self.history:
            if self.matches_filter(record):
                self.append_event(record)

    def clear_events(self):
        self.history.clear()
        self.events.clear()

    def open_session(self):
        if self.worker and self.worker.isRunning():
            QMessageBox.information(self, "Session replay", "Stop recording before opening a saved session.")
            return
        filename, _ = QFileDialog.getOpenFileName(self, "Open session", str(ROOT / "logs" / "hero"), "JSONL (*.jsonl)")
        if not filename:
            return
        try:
            self.clear_events()
            self.latest.clear()
            self.count = 0
            with Path(filename).open() as source:
                for line in source:
                    try:
                        record = json.loads(line)
                    except ValueError:
                        continue
                    self.receive_record(record, filename)
            self.connected = False
            self.command_button.setEnabled(False)
            self.connection_label.setText(" Replay ")
        except OSError as error:
            QMessageBox.critical(self, "Session replay", str(error))

    def session_files(self):
        if not self.archive_path or not self.session_id:
            return []
        return sorted(self.archive_path.parent.glob("hero-*-%s-*.jsonl" % self.session_id[:8]))

    def export_session(self):
        sources = self.session_files()
        if not sources:
            QMessageBox.information(self, "Export", "No recorded session selected.")
            return
        filename, _ = QFileDialog.getSaveFileName(self, "Export session", "hero-session.jsonl", "JSONL (*.jsonl)")
        if not filename:
            return
        target = Path(filename)
        if target.resolve() in {source.resolve() for source in sources}:
            QMessageBox.warning(self, "Export", "Choose a destination outside the source session files.")
            return
        try:
            with target.open("wb") as output:
                for source in sources:
                    with source.open("rb") as input_file:
                        for line in input_file:
                            if line.endswith(b"\n"):
                                output.write(line)
            self.statusBar().showMessage("Exported " + filename)
        except OSError as error:
            QMessageBox.critical(self, "Export", str(error))

    def export_events(self):
        filename, _ = QFileDialog.getSaveFileName(self, "Export event view", "hero-events.csv", "CSV (*.csv)")
        if filename:
            try:
                with Path(filename).open("w", newline="") as output:
                    writer = csv.writer(output)
                    writer.writerow(["UTC time", "Type", "Details"])
                    writer.writerows(self.event_values(record) for record in self.history if self.matches_filter(record))
            except OSError as error:
                QMessageBox.critical(self, "Export", str(error))

    def run_jobs(self, jobs, kind):
        if self.job_busy:
            return
        self.jobs = deque(jobs)
        self.job_kind = kind
        self.job_busy = True
        self.job_output = ""
        self.build_output.clear()
        self.set_job_controls(False)
        self.next_job()

    def set_job_controls(self, enabled):
        self.world_builder.setEnabled(enabled)
        self.game_data.setEnabled(enabled)
        self.cave_builder.setEnabled(enabled)
        for button in self.build_buttons:
            button.setEnabled(enabled)
        self.prepare_button.setEnabled(enabled)
        self.start_button.setEnabled(enabled and not (self.worker and self.worker.isRunning()))

    def next_job(self):
        if not self.jobs:
            self.job_busy = False
            self.set_job_controls(True)
            self.build_output.append("COMPLETE: " + self.job_kind)
            self.reload_project()
            return
        program, arguments = self.jobs.popleft()
        self.job_output = ""
        self.build_output.append("$ " + " ".join([program] + arguments) + "\n")
        self.process.setWorkingDirectory(str(ROOT))
        self.process.start(program, arguments)

    def process_output(self):
        text = bytes(self.process.readAllStandardOutput()).decode("utf-8", errors="replace")
        self.job_output += text
        cursor = self.build_output.textCursor()
        cursor.movePosition(cursor.MoveOperation.End)
        cursor.insertText(text)
        self.build_output.setTextCursor(cursor)

    def process_finished(self, code, status):
        self.process_output()
        if code != 0 or status != QProcess.ExitStatus.NormalExit:
            self.fail_jobs("Command failed with exit code %s" % code)
            return
        if self.job_kind in {"build", "flash"}:
            self.update_build_metrics()
        self.next_job()

    def process_error(self, error):
        if error == QProcess.ProcessError.FailedToStart:
            self.fail_jobs("Could not start command: " + self.process.errorString())

    def fail_jobs(self, message):
        self.jobs.clear()
        self.job_busy = False
        self.build_output.append(message)
        self.set_job_controls(True)

    def regenerate(self):
        self.run_jobs([(sys.executable, [str(ROOT / "tools" / "generate_woodland_header.py")])], "regenerate")

    def rebuild_world_maps(self):
        scripts = (
            "tidy_world_layout.py",
            "build_zone1_maps.py",
            "build_tier2_maps.py",
            "build_gloamwood_region.py",
            "build_frontier_maps.py",
            "build_graveyard_map.py",
            "build_cave_map.py",
            "generate_woodland_header.py",
        )
        jobs = [(sys.executable, [str(ROOT / "tools" / script)]) for script in scripts]
        self.run_jobs(jobs, "world maps")

    def prepare(self):
        script = self.preparation.currentData()
        if script and QMessageBox.question(self, "Prepare assets", "Regenerate runtime art from %s?" % script.name) == QMessageBox.StandardButton.Yes:
            jobs = [(sys.executable, [str(script)])]
            if script.name == "prepare_cave_assets.py":
                jobs.append((sys.executable, [str(ROOT / "tools" / "prepare_cave_terrain_assets.py")]))
            jobs.append((sys.executable, [str(ROOT / "tools" / "generate_woodland_header.py")]))
            self.run_jobs(jobs, "prepare")

    def validate(self):
        jobs = [(sys.executable, [str(script)]) for script in sorted((ROOT / "tools").glob("validate_*.py"))]
        for source in sorted((ROOT / "tests").glob("test_*.cpp")):
            binary = str(Path(tempfile.gettempdir()) / ("hollow-companion-" + source.stem))
            jobs.extend([("c++", ["-std=c++17", "-O2", "-Wall", str(source), "-o", binary]), (binary, [])])
        jobs.append((sys.executable, ["-m", "unittest", "discover", "-s", "tests", "-p", "test_serial_logger.py"]))
        jobs.append((sys.executable, ["-m", "unittest", "discover", "-s", "tests", "-p", "test_companion.py"]))
        jobs.append((sys.executable, [str(ROOT / "tests" / "test_world_builder.py")]))
        jobs.append((sys.executable, [str(ROOT / "tests" / "test_game_data.py")]))
        jobs.append((sys.executable, [str(ROOT / "tests" / "test_economy_analysis.py")]))
        jobs.append((sys.executable, [str(ROOT / "tests" / "test_save_migration.py")]))
        self.run_jobs(jobs, "validate")

    def build(self):
        self.run_jobs([(str(PIO_PYTHON), ["-m", "platformio", "run", "-d", str(CARDPUTER_ROOT),
                                          "-e", "cardputer-hollowroad"])], "build")

    def flash(self):
        if QMessageBox.question(self, "Flash Cardputer", "Build and replace the Cardputer firmware? Recording will stop first. "
                "Saved NVS is not erased.") != QMessageBox.StandardButton.Yes:
            return
        if self.worker and self.worker.isRunning():
            self.pending_flash = True
            self.stop_recording()
        else:
            self.execute_flash()

    def execute_flash(self):
        try:
            device, _ = select_port(self.port.currentText() or "auto", self.usb_identity)
            if not device:
                raise ValueError("Cardputer is not connected")
        except Exception as error:
            QMessageBox.warning(self, "Flash", str(error))
            return
        self.run_jobs([(str(PIO_PYTHON), ["-m", "platformio", "run", "-d", str(CARDPUTER_ROOT),
                                          "-e", "cardputer-hollowroad", "-t", "upload",
                                          "--upload-port", device])], "flash")

    def load_metrics(self):
        path = ROOT / "logs" / "companion-build-metrics.json"
        try:
            return json.loads(path.read_text())
        except (OSError, ValueError):
            return {}

    def update_build_metrics(self):
        values = {}
        for key, pattern in (("ram", r"RAM:.*used (\d+) bytes"), ("flash", r"Flash:.*used (\d+) bytes")):
            found = re.search(pattern, self.job_output)
            if found:
                values[key] = int(found[1])
        if len(values) != 2:
            return
        labels = []
        for key, value in values.items():
            previous = self.metrics.get(key)
            delta = "" if previous is None else " (%+d B)" % (value - previous)
            labels.append("%s %.1f KiB%s" % (key.upper(), value / 1024, delta))
        self.build_metrics.setText("   |   ".join(labels))
        self.metrics = values
        path = ROOT / "logs" / "companion-build-metrics.json"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(values) + "\n")

    def closeEvent(self, event):
        if self.job_busy:
            QMessageBox.information(self, "Build running", "Wait for the build or flash command to finish before closing.")
            event.ignore()
            return
        if self.worker and self.worker.isRunning():
            self.closing = True
            self.stop_recording()
            event.ignore()
            return
        if self.isVisible() and (self.game_data.store.dirty or self.cave_builder.store.dirty or self.world_builder.data.dirty
                                 or self.world_builder.placement_data.dirty):
            answer = QMessageBox.question(self, "Unsaved game data", "Discard unsaved editor changes and close?",
                QMessageBox.StandardButton.Discard | QMessageBox.StandardButton.Cancel)
            if answer != QMessageBox.StandardButton.Discard:
                event.ignore()
                return
        event.accept()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    app = QApplication(sys.argv[:1])
    app.setFont(QFont("DejaVu Sans", 10))
    app.setStyle("Fusion")
    palette = QPalette()
    for role, color in ((QPalette.ColorRole.Window, "#f2f5f2"), (QPalette.ColorRole.WindowText, "#253b31"),
                        (QPalette.ColorRole.Base, "#ffffff"), (QPalette.ColorRole.AlternateBase, "#edf2ee"),
                        (QPalette.ColorRole.Text, "#253b31"), (QPalette.ColorRole.Button, "#e6ede8"),
                        (QPalette.ColorRole.ButtonText, "#253b31"), (QPalette.ColorRole.Highlight, "#26795c"),
                        (QPalette.ColorRole.HighlightedText, "#ffffff"), (QPalette.ColorRole.ToolTipBase, "#ffffff"),
                        (QPalette.ColorRole.ToolTipText, "#253b31")):
        palette.setColor(role, QColor(color))
    palette.setColor(QPalette.ColorGroup.Disabled, QPalette.ColorRole.Text, QColor("#7d8e83"))
    palette.setColor(QPalette.ColorGroup.Disabled, QPalette.ColorRole.ButtonText, QColor("#7d8e83"))
    app.setPalette(palette)
    app.setStyleSheet("QMainWindow, QDockWidget {background:#f2f5f2;} "
                     "QToolBar {spacing:5px;padding:6px;border-bottom:1px solid #c9d5ce;} "
                     "QPushButton {padding:5px 9px;} QTabWidget::pane {border:1px solid #c9d5ce;} "
                     "QTreeWidget, QTextEdit {background:#ffffff;} QDockWidget::title {padding:6px;background:#dde8e0;}")
    window = Companion()
    window.show()
    if args.self_test:
        app.processEvents()
        assert window.worker is None and not window.connected and not window.job_busy
        assert not window.command_button.isEnabled()
        window.overlay_checks["Reachability"].setChecked(True)
        window.weapon.setCurrentIndex(min(2, window.weapon.count()-1))
        window.shield.setCurrentIndex(min(2, window.shield.count()-1))
        window.receive_record({"kind": "telemetry", "received_at": "2026-10-14T00:00:00+00:00",
            "device": {"type": "state", "x": 264, "y": 296, "goal_x": 420, "goal_y": 368,
                       "hp": 10, "max_hp": 10, "goal": "bank", "reason": "test", "skill": "Attack"}})
        assert window.refresh_live_view() is None
        assert window.hero_marker.isVisible() and window.hero_marker.pos().x() == 264
        app.processEvents()
        window.grab().save("/tmp/hollow-road-companion.png")
        window.tabs.setCurrentIndex(1)
        app.processEvents()
        window.grab().save("/tmp/hollow-road-companion-equipment.png")
        window.close()
        print("PASS: Qt map, navigation overlay, equipment preview, and telemetry markers; no recording or build started.")
        return
    app.exec()


if __name__ == "__main__":
    main()
