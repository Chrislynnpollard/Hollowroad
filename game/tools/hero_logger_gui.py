"""Native desktop interface for the Hollow Road serial logger."""

import argparse
import json
import math
import queue
import subprocess
import threading
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from log_hero_serial import DEFAULT_RETENTION_MIB, DEVICE_COMMANDS, ROOT, run
from serial.tools import list_ports

ICON = Path(__file__).with_name("hero_logger.png")


def application_icon():
    image = tk.PhotoImage(width=64, height=64)
    image.put("#152b25", to=(0, 0, 64, 64))
    image.put("#496d4b", to=(4, 4, 60, 60))
    image.put("#243f31", to=(8, 8, 56, 56))
    image.put("#c69c51", to=(13, 16, 51, 25))
    image.put("#82643b", to=(13, 25, 51, 49))
    image.put("#d9b570", to=(13, 25, 51, 29))
    image.put("#d9b570", to=(18, 16, 22, 49))
    image.put("#d9b570", to=(42, 16, 46, 49))
    image.put("#152b25", to=(28, 24, 36, 36))
    image.put("#f3d593", to=(30, 27, 34, 33))
    image.put("#8ecab7", to=(19, 52, 27, 56))
    image.put("#8ecab7", to=(30, 52, 38, 56))
    image.put("#8ecab7", to=(41, 52, 49, 56))
    if not ICON.exists():
        image.write(str(ICON), format="png")
    return image


class LoggerWindow:
    def __init__(self, root):
        self.root = root
        self.root.title("Hollow Road Logger")
        self.root.geometry("920x650")
        self.root.minsize(820, 600)
        self.icon = application_icon()
        self.root.iconphoto(True, self.icon)
        self.worker = None
        self.stop = threading.Event()
        self.events = queue.Queue(maxsize=2000)
        self.commands = queue.Queue(maxsize=16)
        self.connected = False
        self.closing = False
        self.records = 0
        self.started_at = None
        self.last_received = None
        self.displayed_events = 0
        self.port = tk.StringVar(value="auto")
        self.identity = tk.StringVar()
        self.duration = tk.StringVar(value="60")
        self.continuous = tk.BooleanVar(value=False)
        self.output = tk.StringVar(value=str(ROOT / "logs" / "hero"))
        self.rotation = tk.StringVar(value="8")
        self.retention = tk.StringVar(value=str(DEFAULT_RETENTION_MIB))
        self.status = tk.StringVar(value="Idle")
        self.file_status = tk.StringVar(value="No recording")
        self.activity = tk.StringVar(value="No telemetry")
        self.health = tk.StringVar(value="HP -- / --")
        self.position = tk.StringVar(value="Position --")
        self.resources = tk.StringVar(value="Gold --   Inventory --")
        self.stats = tk.StringVar(value="0 records")
        self.make_layout()
        self.refresh_ports()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(100, self.poll)

    def make_layout(self):
        style = ttk.Style()
        style.theme_use("clam")
        style.configure(".", font=("DejaVu Sans", 10), background="#f1f4f1", foreground="#223b31")
        style.configure("TButton", padding=(10, 6))
        style.configure("Title.TLabel", font=("DejaVu Sans", 19, "bold"))
        style.configure("State.TLabel", font=("DejaVu Sans", 12, "bold"))
        style.configure("Treeview", rowheight=25, background="#ffffff", fieldbackground="#ffffff")
        self.root.configure(background="#f1f4f1")
        body = ttk.Frame(self.root, padding=16)
        body.pack(fill="both", expand=True)
        header = ttk.Frame(body)
        header.pack(fill="x")
        ttk.Label(header, image=self.icon).pack(side="left", padx=(0, 12))
        titles = ttk.Frame(header)
        titles.pack(side="left")
        ttk.Label(titles, text="Hollow Road Logger", style="Title.TLabel").pack(anchor="w")
        ttk.Label(titles, textvariable=self.status).pack(anchor="w", pady=(4, 0))
        self.start_button = ttk.Button(header, text="Start Recording", command=self.start_recording)
        self.start_button.pack(side="right", padx=(8, 0))
        self.stop_button = ttk.Button(header, text="Stop", command=self.stop_recording, state="disabled")
        self.stop_button.pack(side="right")

        overview = ttk.Frame(body, padding=(0, 15))
        overview.pack(fill="x")
        ttk.Label(overview, textvariable=self.activity, style="State.TLabel", wraplength=750).pack(anchor="w")
        metrics = ttk.Frame(overview)
        metrics.pack(fill="x", pady=(8, 0))
        for variable in (self.health, self.position, self.resources):
            ttk.Label(metrics, textvariable=variable).pack(side="left", padx=(0, 24))

        tabs = ttk.Notebook(body)
        tabs.pack(fill="both", expand=True)
        live = ttk.Frame(tabs, padding=8)
        control = ttk.Frame(tabs, padding=16)
        settings = ttk.Frame(tabs, padding=16)
        tabs.add(live, text="Live Events")
        tabs.add(control, text="Commands")
        tabs.add(settings, text="Recording Settings")

        self.table = ttk.Treeview(live, columns=("time", "event", "detail"), show="headings")
        for name, title, width in (("time", "Time", 95), ("event", "Event", 145), ("detail", "Details", 550)):
            self.table.heading(name, text=title)
            self.table.column(name, width=width, minwidth=width if name != "detail" else 280, stretch=name == "detail")
        scrollbar = ttk.Scrollbar(live, orient="vertical", command=self.table.yview)
        self.table.configure(yscrollcommand=scrollbar.set)
        scrollbar.pack(side="right", fill="y")
        self.table.pack(fill="both", expand=True)
        live_toolbar = ttk.Frame(live)
        live_toolbar.pack(fill="x", pady=(8, 0))
        ttk.Label(live_toolbar, textvariable=self.stats).pack(side="left")
        ttk.Button(live_toolbar, text="Clear View", command=self.clear_view).pack(side="right")
        ttk.Button(live_toolbar, text="Open Log Folder", command=self.open_folder).pack(side="right", padx=8)

        self.command_buttons = []
        for row, (label, command) in enumerate((("Snapshot", "snapshot"), ("Suggest Next Skill", "suggest_skill"),
                ("Inspect", "inspect"), ("Resume Device Trace", "resume_trace"), ("Pause Device Trace", "pause_trace"))):
            button = ttk.Button(control, text=label, command=lambda value=command: self.send_command(value), state="disabled")
            button.grid(row=row, column=0, sticky="ew", pady=5)
            self.command_buttons.append(button)
        movement = ttk.LabelFrame(control, text="Movement", padding=12)
        movement.grid(row=0, column=1, rowspan=5, padx=40, sticky="n")
        for label, command, row, column in (("North", "north", 0, 1), ("West", "west", 1, 0),
                                            ("East", "east", 1, 2), ("South", "south", 2, 1)):
            button = ttk.Button(movement, text=label, width=7, state="disabled",
                                command=lambda value=command: self.send_command(value))
            button.grid(row=row, column=column, padx=3, pady=3)
            self.command_buttons.append(button)

        settings.columnconfigure(1, weight=1)
        ttk.Label(settings, text="Serial Port").grid(row=0, column=0, sticky="w", pady=7)
        self.port_picker = ttk.Combobox(settings, textvariable=self.port, width=24)
        self.port_picker.grid(row=0, column=1, sticky="w")
        ttk.Button(settings, text="Refresh Ports", command=self.refresh_ports).grid(row=0, column=2, padx=8)
        for row, label, variable in ((1, "USB Serial Number", self.identity), (2, "Duration (seconds)", self.duration),
                                    (4, "Log Folder", self.output), (5, "Rotate at (MiB)", self.rotation),
                                    (6, "Retention Limit (MiB; 0 = unlimited)", self.retention)):
            ttk.Label(settings, text=label).grid(row=row, column=0, sticky="w", pady=7)
            ttk.Entry(settings, textvariable=variable).grid(row=row, column=1, sticky="ew", padx=(12, 0))
        ttk.Checkbutton(settings, text="Continuous Recording", variable=self.continuous).grid(row=3, column=1, sticky="w", pady=7, padx=12)
        ttk.Button(settings, text="Browse", command=self.browse_folder).grid(row=4, column=2, padx=8)
        ttk.Separator(body).pack(fill="x", pady=(12, 6))
        ttk.Label(body, textvariable=self.file_status, wraplength=850).pack(anchor="w")

    def refresh_ports(self):
        self.port_picker["values"] = ["auto"] + [port.device for port in list_ports.comports()]

    def browse_folder(self):
        selected = filedialog.askdirectory(parent=self.root, initialdir=ROOT)
        if selected:
            self.output.set(selected)

    def open_folder(self):
        path = Path(self.output.get()).expanduser()
        path.mkdir(parents=True, exist_ok=True)
        subprocess.Popen(["xdg-open", str(path)])

    def clear_view(self):
        self.table.delete(*self.table.get_children())

    def callback(self, record, path):
        try:
            self.events.put_nowait((record, str(path)))
        except queue.Full:
            pass

    def worker_run(self, args):
        try:
            result = run(args, self.stop, self.commands, self.callback)
            message = "Stopped" if result == 0 else "Stopped without a device connection"
        except Exception as error:
            message = "Logger error: " + str(error)
        self.events.put(({"kind": "worker_finished", "message": message}, ""))

    def start_recording(self):
        if self.worker is not None and self.worker.is_alive():
            return
        try:
            duration = float(self.duration.get())
            rotation = int(self.rotation.get())
            retention = int(self.retention.get())
            if not math.isfinite(duration) or duration <= 0 or rotation <= 0 or retention < 0:
                raise ValueError("Use a positive duration and rotation, and a nonnegative retention limit.")
            if retention and retention < rotation:
                raise ValueError("Retention must be at least the rotation size.")
            if not self.output.get().strip():
                raise ValueError("Choose a log folder.")
        except ValueError as error:
            messagebox.showerror("Recording Settings", str(error), parent=self.root)
            return
        if self.continuous.get() and not messagebox.askyesno("Continuous Recording",
                "Record until you click Stop or close this window?", parent=self.root):
            return
        args = argparse.Namespace(output=Path(self.output.get()).expanduser(), rotate_mib=rotation,
            max_mib=retention, continuous=self.continuous.get(), duration=duration,
            port=self.port.get().strip() or "auto", baud=115200, serial_number=self.identity.get().strip() or None)
        self.stop = threading.Event()
        self.commands = queue.Queue(maxsize=16)
        self.records = 0
        self.started_at = time.monotonic()
        self.last_received = None
        self.status.set("Connecting")
        self.start_button.configure(state="disabled")
        self.stop_button.configure(state="normal")
        self.worker = threading.Thread(target=self.worker_run, args=(args,), daemon=False)
        self.worker.start()

    def stop_recording(self):
        self.stop.set()
        self.stop_button.configure(state="disabled")
        self.status.set("Stopping")

    def send_command(self, command):
        if not self.connected or command not in DEVICE_COMMANDS or self.stop.is_set():
            return
        try:
            self.commands.put_nowait(command)
        except queue.Full:
            self.status.set("Command queue full")

    def add_event(self, record):
        kind = record.get("kind", "unknown")
        data = record.get("device", {})
        event = data.get("type", kind)
        if event in {"state", "skill", "item", "enemy", "equipment", "timers", "snapshot_end", "ground_item"}:
            return
        details = {key: value for key, value in (data or record).items()
                   if key not in {"received_at", "session", "kind", "port", "v", "seq", "ms", "type", "dropped"}}
        stamp = record.get("received_at", "")[11:19]
        self.table.insert("", "end", values=(stamp, event, json.dumps(details, ensure_ascii=True)))
        children = self.table.get_children()
        if len(children) > 400:
            self.table.delete(*children[:-400])
        self.table.yview_moveto(1)

    def poll(self):
        for _ in range(200):
            try:
                record, path = self.events.get_nowait()
            except queue.Empty:
                break
            kind = record["kind"]
            if path:
                self.file_status.set(path)
            if kind == "connected":
                self.connected = True
                self.status.set("Connected: " + record["port"])
            elif kind in {"disconnected", "connection_error", "worker_finished"}:
                self.connected = False
                self.status.set(record.get("message", record.get("error", "Reconnecting")))
            if kind == "worker_finished":
                self.start_button.configure(state="normal")
                self.stop_button.configure(state="disabled")
            if kind in {"telemetry", "serial", "partial"}:
                self.records += 1
                self.last_received = time.monotonic()
            data = record.get("device", {})
            if data.get("type") == "state":
                self.activity.set("%s  |  %s: %s" % (data.get("skill", "--"), data.get("goal", "--"), data.get("reason", "--")))
                self.health.set("HP %s / %s" % (data.get("hp", "--"), data.get("max_hp", "--")))
                self.position.set("Position %s, %s" % (data.get("x", "--"), data.get("y", "--")))
                self.resources.set("Gold %s   Inventory %s/28" % (data.get("gold", "--"), data.get("inventory_slots", "--")))
            self.add_event(record)
        enabled = self.connected and self.worker is not None and self.worker.is_alive() and not self.stop.is_set()
        for button in self.command_buttons:
            button.configure(state="normal" if enabled else "disabled")
        stale = "" if self.last_received is None else "  |  Last data %.0fs ago" % (time.monotonic()-self.last_received)
        elapsed = "" if self.started_at is None else "  |  Elapsed %.0fs" % (time.monotonic()-self.started_at)
        self.stats.set("%u records%s%s" % (self.records, elapsed, stale))
        if self.closing and (self.worker is None or not self.worker.is_alive()):
            self.root.destroy()
            return
        self.root.after(100, self.poll)

    def close(self):
        self.closing = True
        self.stop_recording()
        if self.worker is None or not self.worker.is_alive():
            self.root.destroy()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="Render and check the idle window without opening serial")
    args = parser.parse_args()
    root = tk.Tk()
    window = LoggerWindow(root)
    if args.self_test:
        root.update()
        assert window.worker is None and not window.connected
        assert str(window.command_buttons[0]["state"]) == "disabled"
        assert window.duration.get() == "60" and not window.continuous.get()
        assert window.retention.get() == "4096"
        assert root.winfo_width() >= 820 and root.winfo_height() >= 600
        root.destroy()
        print("PASS: GUI renders idle; no serial connection or recording; commands disabled.")
    else:
        root.mainloop()


if __name__ == "__main__":
    main()