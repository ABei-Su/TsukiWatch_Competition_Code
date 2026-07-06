from __future__ import annotations

import math
import random
import struct
import time
from .protocol import PacketType, encode


class DemoDevice:
    def __init__(self) -> None:
        self.seq = 1
        self.start = time.monotonic()
        self.connected = True
        self.cached_toggle = False

    def _next_seq(self) -> int:
        self.seq = (self.seq + 1) & 0xFFFF
        return self.seq

    def status_frame(self) -> bytes:
        uptime = int((time.monotonic() - self.start) * 1000)
        payload = struct.pack("<IBBhBBBBH", uptime, 1, 86, 4010, 1, int(self.cached_toggle), 1, 1, 0)
        return encode(PacketType.STATUS, self._next_seq(), payload)

    def sensor_frame(self, cached: bool = False) -> bytes:
        t = time.monotonic() - self.start
        hr = 72.0 + 6.0 * math.sin(t / 5.0) + random.uniform(-1.2, 1.2)
        spo2 = 98.0 + 0.4 * math.sin(t / 8.0) + random.uniform(-0.1, 0.1)
        ax = int(120 * math.sin(t * 1.8) + random.uniform(-30, 30))
        ay = int(80 * math.cos(t * 1.4) + random.uniform(-25, 25))
        az = int(1000 + 80 * math.sin(t * 0.9))
        motion = 2 if abs(ax) + abs(ay) > 130 else 1
        if abs(ax) + abs(ay) > 240:
            motion = 3
        quality = max(60, min(99, int(92 - abs(ax) / 20 + random.uniform(-2, 2))))
        payload = struct.pack("<IhhhhhBBHH", int(t * 1000), int(hr * 10), int(spo2 * 10), ax, ay, az, motion, quality, 0, 0)
        return encode(PacketType.CACHE if cached else PacketType.SENSOR, self._next_seq(), payload)

    def oled_frame(self) -> bytes:
        msg = "HR/SpO2 monitoring | secure BLE | NFC pair".encode("utf-8")
        return encode(PacketType.OLED, self._next_seq(), msg)

    def auth_frame(self) -> bytes:
        digest = bytes(random.randrange(0, 256) for _ in range(16))
        return encode(PacketType.AUTH, self._next_seq(), digest)


    def power_frame(self) -> bytes:
        payload = struct.pack("<hhBBBBB", 4010, 5000, 86, 1, 1, 1, 0)
        return encode(PacketType.POWER, self._next_seq(), payload)

    def ui_frame(self) -> bytes:
        screen = int(time.monotonic() - self.start) % 7
        payload = bytes([screen, 70, random.choice([0, 0, 1]), 0])
        return encode(PacketType.UI, self._next_seq(), payload)

    def diag_frame(self) -> bytes:
        payload = bytes([1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0])
        return encode(PacketType.DIAG, self._next_seq(), payload)