
from __future__ import annotations

import argparse
import asyncio
import queue
import threading
import time
import tkinter as tk
from tkinter import messagebox

from .protocol import (
    Command,
    Frame,
    PacketType,
    command_payload,
    decode_one,
    encode,
    parse_diag,
    parse_power,
    parse_sensor,
    parse_status,
    parse_ui,
)
from .simulator import DemoDevice

SERVICE_UUID = "7a000001-544b-4957-4154-43482d553500"
NOTIFY_UUID = "7a000002-544b-4957-4154-43482d553500"
WRITE_UUID = "7a000003-544b-4957-4154-43482d553500"
DEVICE_NAME_HINT = "TsukiWatch"

BG = "#0f172a"
PANEL = "#111827"
PANEL_2 = "#172033"
TEXT = "#e5e7eb"
MUTED = "#94a3b8"
GRID = "#263247"
RED = "#fb7185"
CYAN = "#22d3ee"
GREEN = "#34d399"
YELLOW = "#facc15"
ORANGE = "#fb923c"
BLUE = "#60a5fa"
PURPLE = "#a78bfa"
PINK = "#f472b6"

MOTION_TEXT = {
    0: "Still",
    1: "Light",
    2: "Walk",
    3: "Sport",
    4: "Wrist",
    5: "Alert",
}

MODE_TEXT = {
    0: "Boot",
    1: "Connected",
    2: "Offline Cache",
    3: "Low Power",
    4: "Error",
}

SCREEN_TEXT = {
    0: "Dashboard",
    1: "Vitals",
    2: "Motion",
    3: "Power",
    4: "Security",
    5: "Settings",
    6: "Diagnostics",
}


class BleWorker(threading.Thread):
    def __init__(self, rx_queue: queue.Queue[bytes], log_queue: queue.Queue[str]) -> None:
        super().__init__(daemon=True)
        self.rx_queue = rx_queue
        self.log_queue = log_queue
        self.tx_queue: queue.Queue[bytes] = queue.Queue()
        self.stop_event = threading.Event()
        self.connected = False

    def send(self, data: bytes) -> None:
        self.tx_queue.put(data)

    def run(self) -> None:
        asyncio.run(self._run())

    async def _run(self) -> None:
        try:
            from bleak import BleakClient, BleakScanner
        except Exception as exc:
            self.log_queue.put(f"BLE unavailable: {exc}")
            return

        while not self.stop_event.is_set():
            self.log_queue.put("Scanning TsukiWatch BLE device...")
            devices = await BleakScanner.discover(timeout=5.0)
            target = None
            for dev in devices:
                if dev.name and DEVICE_NAME_HINT.lower() in dev.name.lower():
                    target = dev
                    break
            if not target:
                self.log_queue.put("Device not found, retrying in 2 seconds")
                await asyncio.sleep(2.0)
                continue

            self.log_queue.put(f"Connecting {target.name or target.address} ...")
            try:
                async with BleakClient(target) as client:
                    self.connected = True
                    self.log_queue.put("BLE connected")

                    def on_notify(_: int, data: bytearray) -> None:
                        self.rx_queue.put(bytes(data))

                    await client.start_notify(NOTIFY_UUID, on_notify)
                    while client.is_connected and not self.stop_event.is_set():
                        try:
                            pkt = self.tx_queue.get_nowait()
                        except queue.Empty:
                            await asyncio.sleep(0.03)
                            continue
                        await client.write_gatt_char(WRITE_UUID, pkt, response=False)
                    self.connected = False
            except Exception as exc:
                self.connected = False
                self.log_queue.put(f"BLE disconnected: {exc}")
                await asyncio.sleep(2.0)


class TsukiWatchApp:
    def __init__(self, root: tk.Tk, demo: bool, ble: bool) -> None:
        self.root = root
        self.root.title("TsukiWatch Color Dashboard")
        self.root.geometry("1280x820")
        self.root.minsize(1120, 740)
        self.root.configure(bg=BG)
        self.demo = demo
        self.rx_queue: queue.Queue[bytes] = queue.Queue()
        self.log_queue: queue.Queue[str] = queue.Queue()
        self.stream = bytearray()
        self.seq = 1
        self.samples: list[tuple[float, float, float, int, int]] = []
        self.demo_device = DemoDevice()
        self.ble_worker = BleWorker(self.rx_queue, self.log_queue) if ble else None

        self.hr_var = tk.StringVar(value="--")
        self.spo2_var = tk.StringVar(value="--")
        self.motion_var = tk.StringVar(value="--")
        self.quality_var = tk.StringVar(value="--")
        self.conn_var = tk.StringVar(value="DEMO ONLINE" if self.demo else "BLE WAITING")
        self.mode_var = tk.StringVar(value="--")
        self.battery_var = tk.StringVar(value="--")
        self.vbus_var = tk.StringVar(value="--")
        self.screen_var = tk.StringVar(value="--")
        self.brightness_var = tk.StringVar(value="--")
        self.warning_var = tk.StringVar(value="--")
        self.security_var = tk.StringVar(value="STSAFE -- / NFC --")
        self.oled_var = tk.StringVar(value="Waiting for board LCD preview")
        self.last_status = None
        self.last_power = None
        self.last_ui = None
        self.last_diag = None
        self.last_sample = None
        self.last_auth_hex = "--"

        self._build_ui()
        if self.ble_worker:
            self.ble_worker.start()
        self.root.after(180, self._tick)

    def _build_ui(self) -> None:
        self._build_header()
        body = tk.Frame(self.root, bg=BG)
        body.pack(fill="both", expand=True, padx=18, pady=(0, 18))

        left = tk.Frame(body, bg=BG)
        left.pack(side="left", fill="both", expand=True)
        right = tk.Frame(body, bg=BG, width=360)
        right.pack(side="right", fill="y", padx=(16, 0))
        right.pack_propagate(False)

        metric_row = tk.Frame(left, bg=BG)
        metric_row.pack(fill="x")
        self._metric_card(metric_row, "Heart Rate", self.hr_var, "bpm", RED, "PPG")
        self._metric_card(metric_row, "SpO2", self.spo2_var, "%", CYAN, "MAX30102")
        self._metric_card(metric_row, "Motion", self.motion_var, "", GREEN, "LIS2DW12")
        self._metric_card(metric_row, "Quality", self.quality_var, "%", YELLOW, "Signal")

        mid = tk.Frame(left, bg=BG)
        mid.pack(fill="both", expand=True, pady=(14, 0))
        chart_card = self._card(mid, "Realtime Trends", "Heart rate, SpO2, signal quality and activity", BLUE)
        chart_card.pack(side="left", fill="both", expand=True)
        self.chart = tk.Canvas(chart_card, height=360, bg=PANEL, bd=0, highlightthickness=0)
        self.chart.pack(fill="both", expand=True, padx=14, pady=(8, 14))

        gauge_col = tk.Frame(mid, bg=BG, width=250)
        gauge_col.pack(side="right", fill="y", padx=(14, 0))
        gauge_col.pack_propagate(False)
        gauge_card = self._card(gauge_col, "Device Energy", "Battery and board LCD", ORANGE)
        gauge_card.pack(fill="both", expand=True)
        self.gauge = tk.Canvas(gauge_card, bg=PANEL, bd=0, highlightthickness=0, height=360)
        self.gauge.pack(fill="both", expand=True, padx=12, pady=(8, 12))

        lower = tk.Frame(left, bg=BG)
        lower.pack(fill="x", pady=(14, 0))
        self._mini_status(lower, "Connection", self.conn_var, GREEN)
        self._mini_status(lower, "Run Mode", self.mode_var, BLUE)
        self._mini_status(lower, "Board Page", self.screen_var, PURPLE)
        self._mini_status(lower, "Brightness", self.brightness_var, YELLOW)
        self._mini_status(lower, "Warning", self.warning_var, RED)

        status_card = self._card(right, "Hardware Status", "STSAFE / NFC / power / cache", GREEN)
        status_card.pack(fill="x")
        self.status_text = tk.Text(status_card, height=9, wrap="word", relief="flat", bg=PANEL, fg=TEXT, insertbackground=TEXT, bd=0, font=("Microsoft YaHei UI", 10))
        self.status_text.pack(fill="x", padx=14, pady=(8, 14))
        self.status_text.insert("end", "Waiting for device status...\n")
        self.status_text.configure(state="disabled")

        diag_card = self._card(right, "Self-Test Matrix", "Nine hardware nodes", PINK)
        diag_card.pack(fill="x", pady=(14, 0))
        self.diag_canvas = tk.Canvas(diag_card, height=135, bg=PANEL, bd=0, highlightthickness=0)
        self.diag_canvas.pack(fill="x", padx=14, pady=(8, 14))
        self._draw_diag()

        oled_card = self._card(right, "Board LCD Preview", "Summary from on-board display", CYAN)
        oled_card.pack(fill="x", pady=(14, 0))
        tk.Label(oled_card, textvariable=self.oled_var, bg="#07111f", fg=CYAN, font=("Consolas", 12, "bold"), wraplength=300, justify="left", padx=12, pady=10).pack(fill="x", padx=14, pady=(8, 14))

        ctrl_card = self._card(right, "Quick Control", "Demo and debug commands", PURPLE)
        ctrl_card.pack(fill="x", pady=(14, 0))
        btn_grid = tk.Frame(ctrl_card, bg=PANEL)
        btn_grid.pack(fill="x", padx=14, pady=(8, 14))
        buttons = [
            ("Start", Command.START_SAMPLE, 0, GREEN),
            ("Stop", Command.STOP_SAMPLE, 0, RED),
            ("Status", Command.STATUS, 0, BLUE),
            ("Sync", Command.SYNC_CACHE, 0, CYAN),
            ("Auth", Command.AUTH, 0, YELLOW),
            ("Next", Command.NEXT_SCREEN, 0, PURPLE),
            ("Bright80", Command.SET_BRIGHTNESS, 80, ORANGE),
            ("Diag", Command.RUN_DIAG, 0, PINK),
            ("Fast", Command.FAST_SAMPLE, 1, GREEN),
            ("LowPower", Command.LOW_POWER_DEMO, 0, BLUE),
        ]
        for i, (label, cmd, value, color) in enumerate(buttons):
            b = tk.Button(btn_grid, text=label, command=lambda c=cmd, v=value: self._send_command(c, v), bg=color, fg="#06101f", activebackground=color, activeforeground="#06101f", relief="flat", bd=0, font=("Microsoft YaHei UI", 10, "bold"), cursor="hand2")
            b.grid(row=i // 2, column=i % 2, sticky="ew", padx=4, pady=4, ipady=6)
        btn_grid.columnconfigure(0, weight=1)
        btn_grid.columnconfigure(1, weight=1)

        log_card = self._card(right, "Communication Log", "Protocol frames and debug feedback", BLUE)
        log_card.pack(fill="both", expand=True, pady=(14, 0))
        self.log_text = tk.Text(log_card, height=8, wrap="word", relief="flat", bg="#07111f", fg="#cbd5e1", insertbackground=TEXT, bd=0, font=("Consolas", 9))
        self.log_text.pack(fill="both", expand=True, padx=14, pady=(8, 14))

    def _build_header(self) -> None:
        header = tk.Canvas(self.root, height=86, bg=BG, bd=0, highlightthickness=0)
        header.pack(fill="x", padx=18, pady=16)
        header.bind("<Configure>", lambda e: self._draw_header(header))

    def _draw_header(self, canvas: tk.Canvas) -> None:
        canvas.delete("all")
        w = canvas.winfo_width()
        colors = [BLUE, CYAN, GREEN, YELLOW, ORANGE, RED, PURPLE]
        seg = max(1, w // len(colors))
        for i, color in enumerate(colors):
            canvas.create_rectangle(i * seg, 0, (i + 1) * seg + 2, 86, fill=color, outline=color)
        canvas.create_rectangle(0, 0, w, 86, fill="#0b1222", outline="")
        for i, color in enumerate(colors):
            canvas.create_rectangle(i * seg, 78, (i + 1) * seg + 2, 86, fill=color, outline=color)
        canvas.create_text(24, 24, text="TsukiWatch", fill=TEXT, anchor="w", font=("Consolas", 24, "bold"))
        canvas.create_text(24, 56, text="Vitals / Board LCD / Security / BLE Monitor", fill=MUTED, anchor="w", font=("Microsoft YaHei UI", 11))
        canvas.create_text(w - 24, 30, text=self.conn_var.get(), fill=GREEN if self.demo else YELLOW, anchor="e", font=("Consolas", 15, "bold"))
        canvas.create_text(w - 24, 58, text=time.strftime("%H:%M:%S"), fill=MUTED, anchor="e", font=("Consolas", 11))

    def _card(self, parent: tk.Widget, title: str, subtitle: str, accent: str) -> tk.Frame:
        outer = tk.Frame(parent, bg=accent, padx=1, pady=1)
        inner = tk.Frame(outer, bg=PANEL)
        inner.pack(fill="both", expand=True)
        top = tk.Frame(inner, bg=PANEL)
        top.pack(fill="x", padx=14, pady=(12, 0))
        tk.Label(top, text=title, bg=PANEL, fg=TEXT, font=("Microsoft YaHei UI", 12, "bold")).pack(anchor="w")
        tk.Label(top, text=subtitle, bg=PANEL, fg=MUTED, font=("Microsoft YaHei UI", 9)).pack(anchor="w", pady=(2, 0))
        tk.Frame(inner, bg=accent, height=3).pack(fill="x", padx=14, pady=(10, 0))
        return outer

    def _metric_card(self, parent: tk.Widget, title: str, var: tk.StringVar, unit: str, color: str, tag: str) -> None:
        card = tk.Frame(parent, bg=color, padx=1, pady=1)
        card.pack(side="left", fill="x", expand=True, padx=(0, 10))
        inner = tk.Frame(card, bg=PANEL_2, padx=14, pady=12)
        inner.pack(fill="both", expand=True)
        tk.Label(inner, text=tag, bg=PANEL_2, fg=color, font=("Consolas", 9, "bold")).pack(anchor="w")
        tk.Label(inner, text=title, bg=PANEL_2, fg=MUTED, font=("Microsoft YaHei UI", 10)).pack(anchor="w", pady=(4, 0))
        row = tk.Frame(inner, bg=PANEL_2)
        row.pack(anchor="w", pady=(4, 0))
        tk.Label(row, textvariable=var, bg=PANEL_2, fg=TEXT, font=("Consolas", 28, "bold")).pack(side="left")
        tk.Label(row, text=unit, bg=PANEL_2, fg=color, font=("Consolas", 12, "bold")).pack(side="left", padx=(6, 0), pady=(12, 0))

    def _mini_status(self, parent: tk.Widget, title: str, var: tk.StringVar, color: str) -> None:
        frame = tk.Frame(parent, bg=PANEL, padx=12, pady=10)
        frame.pack(side="left", fill="x", expand=True, padx=(0, 10))
        tk.Frame(frame, bg=color, width=5).pack(side="left", fill="y", padx=(0, 10))
        txt = tk.Frame(frame, bg=PANEL)
        txt.pack(side="left", fill="both", expand=True)
        tk.Label(txt, text=title, bg=PANEL, fg=MUTED, font=("Microsoft YaHei UI", 9)).pack(anchor="w")
        tk.Label(txt, textvariable=var, bg=PANEL, fg=TEXT, font=("Microsoft YaHei UI", 11, "bold")).pack(anchor="w", pady=(2, 0))

    def _next_seq(self) -> int:
        self.seq = (self.seq + 1) & 0xFFFF
        return self.seq

    def _send_command(self, cmd: Command, value: int = 0) -> None:
        pkt = encode(PacketType.COMMAND, self._next_seq(), command_payload(cmd, value))
        if self.ble_worker:
            self.ble_worker.send(pkt)
        self._log(f"Send command {cmd.name} value={value}")
        if self.demo and cmd == Command.AUTH:
            self.rx_queue.put(self.demo_device.auth_frame())
        if self.demo and cmd == Command.STATUS:
            self.rx_queue.put(self.demo_device.status_frame())
            self.rx_queue.put(self.demo_device.power_frame())
            self.rx_queue.put(self.demo_device.ui_frame())
        if self.demo and cmd == Command.RUN_DIAG:
            self.rx_queue.put(self.demo_device.diag_frame())
        if self.demo and cmd in (Command.NEXT_SCREEN, Command.SET_BRIGHTNESS):
            self.rx_queue.put(self.demo_device.ui_frame())

    def _tick(self) -> None:
        if self.demo:
            now_ms = int(time.monotonic() * 1000)
            if now_ms % 1000 < 180:
                self.rx_queue.put(self.demo_device.sensor_frame())
            if now_ms % 3000 < 180:
                self.rx_queue.put(self.demo_device.status_frame())
            if now_ms % 5000 < 180:
                self.rx_queue.put(self.demo_device.oled_frame())
                self.rx_queue.put(self.demo_device.power_frame())
                self.rx_queue.put(self.demo_device.ui_frame())
            if now_ms % 9000 < 180:
                self.rx_queue.put(self.demo_device.diag_frame())

        self._drain_log()
        while True:
            try:
                chunk = self.rx_queue.get_nowait()
            except queue.Empty:
                break
            self.stream.extend(chunk)
            while True:
                frame = decode_one(self.stream)
                if not frame:
                    break
                self._handle_frame(frame)
        self._draw_chart()
        self._draw_gauge()
        self._draw_diag()
        self.root.after(250, self._tick)

    def _handle_frame(self, frame: Frame) -> None:
        try:
            if frame.packet_type == PacketType.STATUS:
                self.last_status = parse_status(frame.payload)
                self._show_status(self.last_status)
            elif frame.packet_type in (PacketType.SENSOR, PacketType.CACHE):
                self.last_sample = parse_sensor(frame.payload, cached=frame.packet_type == PacketType.CACHE)
                self._show_sample(self.last_sample)
            elif frame.packet_type == PacketType.OLED:
                self.oled_var.set(frame.payload.decode("utf-8", errors="replace"))
            elif frame.packet_type == PacketType.AUTH:
                self.last_auth_hex = frame.payload.hex(" ")
                self._log("STSAFE auth digest " + self.last_auth_hex)
            elif frame.packet_type == PacketType.POWER:
                self.last_power = parse_power(frame.payload)
                self._show_power(self.last_power)
            elif frame.packet_type == PacketType.UI:
                self.last_ui = parse_ui(frame.payload)
                self._show_ui(self.last_ui)
            elif frame.packet_type == PacketType.DIAG:
                self.last_diag = parse_diag(frame.payload)
                self._log(f"Self-test ERR=0x{self.last_diag.error_flags:04X}")
            elif frame.packet_type == PacketType.ERROR:
                self._log("Device error frame " + frame.payload.hex(" "))
        except Exception as exc:
            self._log(f"Parse failed {exc}")

    def _show_status(self, status) -> None:
        self.conn_var.set("DEMO ONLINE" if self.demo else ("BLE ONLINE" if status.ble_connected else "BLE OFFLINE"))
        self.mode_var.set(MODE_TEXT.get(status.mode, str(status.mode)))
        self.battery_var.set(f"{status.battery_percent}% / {status.battery_mv}mV")
        self.security_var.set(f"STSAFE {'OK' if status.stsafe_ready else 'FAIL'} / NFC {'OK' if status.nfc_ready else 'FAIL'}")
        text = (
            f"Uptime      {status.uptime_ms / 1000:.1f} s\n"
            f"Run Mode    {MODE_TEXT.get(status.mode, status.mode)}\n"
            f"Battery     {status.battery_percent}% / {status.battery_mv} mV\n"
            f"Cache       {'Pending' if status.cache_has_pending else 'Clean'}\n"
            f"Secure      {'STSAFE Ready' if status.stsafe_ready else 'STSAFE Fault'}\n"
            f"NFC         {'ST25DV Ready' if status.nfc_ready else 'ST25DV Fault'}\n"
            f"Error Flags 0x{status.error_flags:04X}\n"
            f"Auth Digest {self.last_auth_hex[:32]}"
        )
        self.status_text.configure(state="normal")
        self.status_text.delete("1.0", "end")
        self.status_text.insert("end", text)
        self.status_text.configure(state="disabled")

    def _show_power(self, power) -> None:
        self.battery_var.set(f"{power.battery_percent}% / {power.battery_mv}mV")
        self.vbus_var.set(f"VBUS {power.vbus_mv}mV" if power.vbus_present else "VBUS OFF")
        self._log(f"Power BAT={power.battery_mv}mV {power.battery_percent}% VBUS={power.vbus_mv}mV CHG={power.charging}")

    def _show_ui(self, ui) -> None:
        self.screen_var.set(SCREEN_TEXT.get(ui.screen, str(ui.screen)))
        self.brightness_var.set(f"{ui.brightness}%")
        self.warning_var.set("Normal" if ui.warning_level == 0 else f"Level {ui.warning_level}")

    def _show_sample(self, sample) -> None:
        self.hr_var.set(f"{sample.heart_rate:.1f}")
        self.spo2_var.set(f"{sample.spo2:.1f}")
        self.motion_var.set(MOTION_TEXT.get(sample.motion_state, str(sample.motion_state)))
        self.quality_var.set(str(sample.quality))
        accel_level = min(100, int((abs(sample.acc_x_mg) + abs(sample.acc_y_mg) + abs(sample.acc_z_mg - 1000)) / 6))
        self.samples.append((sample.timestamp_ms / 1000.0, sample.heart_rate, sample.spo2, sample.quality, accel_level))
        self.samples = self.samples[-90:]
        tag = "Cache" if sample.cached else "Live"
        self._log(f"{tag} HR={sample.heart_rate:.1f} SpO2={sample.spo2:.1f} Q={sample.quality} Motion={MOTION_TEXT.get(sample.motion_state, sample.motion_state)}")

    def _draw_chart(self) -> None:
        c = self.chart
        c.delete("all")
        w = max(c.winfo_width(), 520)
        h = max(c.winfo_height(), 320)
        c.create_rectangle(0, 0, w, h, fill=PANEL, outline="")
        for i, color in enumerate(["#13243a", "#162237", "#191f32"]):
            c.create_rectangle(0, i * h / 3, w, (i + 1) * h / 3, fill=color, outline="")
        left, top, right, bottom = 58, 26, w - 22, h - 44
        for i in range(6):
            y = top + (bottom - top) * i / 5
            c.create_line(left, y, right, y, fill=GRID)
        for i in range(8):
            x = left + (right - left) * i / 7
            c.create_line(x, top, x, bottom, fill="#1f2937")
        c.create_line(left, top, left, bottom, fill="#526078")
        c.create_line(left, bottom, right, bottom, fill="#526078")
        if len(self.samples) < 2:
            c.create_text(w / 2, h / 2, text="Waiting for data stream", fill=MUTED, font=("Microsoft YaHei UI", 16, "bold"))
            return
        xs = [s[0] for s in self.samples]
        x0, x1 = min(xs), max(xs)
        if x1 == x0:
            x1 = x0 + 1

        def points(value_index: int, lo: float, hi: float) -> list[float]:
            out: list[float] = []
            for sample in self.samples:
                x = left + (sample[0] - x0) / (x1 - x0) * (right - left)
                y = top + (hi - sample[value_index]) / (hi - lo) * (bottom - top)
                out.extend([x, y])
            return out

        hr = points(1, 50, 130)
        spo2 = points(2, 90, 100)
        quality = points(3, 0, 100)
        accel = points(4, 0, 100)
        c.create_line(*quality, fill=YELLOW, width=2, smooth=True)
        c.create_line(*accel, fill=PURPLE, width=2, smooth=True)
        c.create_line(*hr, fill=RED, width=3, smooth=True)
        c.create_line(*spo2, fill=CYAN, width=3, smooth=True)
        legend = [("HR", RED), ("SpO2", CYAN), ("Quality", YELLOW), ("Activity", PURPLE)]
        x = left
        for name, color in legend:
            c.create_rectangle(x, 8, x + 16, 18, fill=color, outline="")
            c.create_text(x + 22, 13, text=name, fill=TEXT, anchor="w", font=("Microsoft YaHei UI", 9, "bold"))
            x += 74
        c.create_text(left, bottom + 22, text="Realtime window: 90 samples", fill=MUTED, anchor="w", font=("Microsoft YaHei UI", 9))

    def _draw_gauge(self) -> None:
        c = self.gauge
        c.delete("all")
        w = max(c.winfo_width(), 220)
        h = max(c.winfo_height(), 320)
        c.create_rectangle(0, 0, w, h, fill=PANEL, outline="")
        pct = self.last_power.battery_percent if self.last_power else (self.last_status.battery_percent if self.last_status else 0)
        bright = self.last_ui.brightness if self.last_ui else 0
        warn = self.last_ui.warning_level if self.last_ui else 0
        self._draw_ring(c, w / 2, 92, 62, pct, GREEN, "Battery", f"{pct}%")
        self._draw_bar(c, 28, 176, w - 56, 20, pct, GREEN, "Battery Level")
        self._draw_bar(c, 28, 222, w - 56, 20, bright, YELLOW, "LCD Brightness")
        warn_color = GREEN if warn == 0 else (YELLOW if warn == 1 else RED)
        c.create_text(28, 280, text="Warning Level", fill=MUTED, anchor="w", font=("Microsoft YaHei UI", 10))
        c.create_rectangle(28, 300, w - 28, 332, fill=warn_color, outline="")
        c.create_text(w / 2, 316, text="NORMAL" if warn == 0 else f"LEVEL {warn}", fill="#06101f", font=("Consolas", 14, "bold"))

    def _draw_ring(self, c: tk.Canvas, cx: float, cy: float, r: float, pct: int, color: str, label: str, value: str) -> None:
        c.create_oval(cx - r, cy - r, cx + r, cy + r, outline="#243449", width=13)
        extent = max(0, min(100, pct)) * 3.6
        c.create_arc(cx - r, cy - r, cx + r, cy + r, start=90, extent=-extent, outline=color, width=13, style="arc")
        c.create_text(cx, cy - 8, text=value, fill=TEXT, font=("Consolas", 22, "bold"))
        c.create_text(cx, cy + 22, text=label, fill=MUTED, font=("Microsoft YaHei UI", 10))

    def _draw_bar(self, c: tk.Canvas, x: int, y: int, w: int, h: int, pct: int, color: str, label: str) -> None:
        pct = max(0, min(100, pct))
        c.create_text(x, y - 12, text=label, fill=MUTED, anchor="w", font=("Microsoft YaHei UI", 9))
        c.create_rectangle(x, y, x + w, y + h, fill="#243449", outline="")
        c.create_rectangle(x, y, x + int(w * pct / 100), y + h, fill=color, outline="")
        c.create_text(x + w - 4, y + h / 2, text=f"{pct}%", fill=TEXT, anchor="e", font=("Consolas", 10, "bold"))

    def _draw_diag(self) -> None:
        c = self.diag_canvas
        c.delete("all")
        w = max(c.winfo_width(), 300)
        c.create_rectangle(0, 0, w, 135, fill=PANEL, outline="")
        labels = ["MCU", "LIS", "MAX", "SAFE", "NFC", "PWR", "EEP", "LCD", "TCH", "BLE"]
        if self.last_diag:
            values = [
                self.last_diag.mcu_ok,
                self.last_diag.lis_ok,
                self.last_diag.max_ok,
                self.last_diag.stsafe_ok,
                self.last_diag.nfc_ok,
                self.last_diag.power_ok,
                self.last_diag.eeprom_ok,
                self.last_diag.display_ok,
                self.last_diag.touch_ok,
                self.last_diag.ble_ok,
            ]
        else:
            values = [False] * len(labels)
        cell_w = max(50, (w - 20) // 5)
        for i, label in enumerate(labels):
            row, col = divmod(i, 5)
            x = 10 + col * cell_w
            y = 16 + row * 56
            ok = values[i]
            color = GREEN if ok else "#334155"
            c.create_rectangle(x, y, x + cell_w - 8, y + 38, fill=color, outline="")
            c.create_text(x + (cell_w - 8) / 2, y + 14, text=label, fill="#06101f" if ok else MUTED, font=("Consolas", 10, "bold"))
            c.create_text(x + (cell_w - 8) / 2, y + 29, text="OK" if ok else "WAIT", fill="#06101f" if ok else MUTED, font=("Consolas", 8, "bold"))

    def _log(self, message: str) -> None:
        self.log_text.insert("end", time.strftime("%H:%M:%S ") + message + "\n")
        line_count = int(self.log_text.index("end-1c").split(".")[0])
        if line_count > 80:
            self.log_text.delete("1.0", "20.0")
        self.log_text.see("end")

    def _drain_log(self) -> None:
        while True:
            try:
                msg = self.log_queue.get_nowait()
            except queue.Empty:
                break
            self._log(msg)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--demo", action="store_true", help="run without hardware")
    parser.add_argument("--ble", action="store_true", help="connect to BLE hardware")
    args = parser.parse_args()
    if not args.demo and not args.ble:
        args.demo = True
    root = tk.Tk()
    try:
        TsukiWatchApp(root, demo=args.demo, ble=args.ble)
        root.mainloop()
    except KeyboardInterrupt:
        pass
    except Exception as exc:
        messagebox.showerror("TsukiWatch", str(exc))


if __name__ == "__main__":
    main()
