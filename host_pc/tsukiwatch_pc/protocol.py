from __future__ import annotations

from dataclasses import dataclass
from enum import IntEnum
import struct

MAGIC = b"TW"
VERSION = 1
MAX_PAYLOAD = 220


class PacketType(IntEnum):
    STATUS = 0x01
    SENSOR = 0x02
    CACHE = 0x03
    OLED = 0x04
    AUTH = 0x05
    POWER = 0x06
    DIAG = 0x07
    UI = 0x08
    COMMAND = 0x10
    CONFIG = 0x11
    HELLO = 0x12
    ERROR = 0x7F


class Command(IntEnum):
    START_SAMPLE = 1
    STOP_SAMPLE = 2
    STATUS = 3
    SYNC_CACHE = 4
    CLEAR_CACHE = 5
    AUTH = 6
    OLED_TEXT = 7
    LOW_POWER_DEMO = 8
    NEXT_SCREEN = 9
    SET_SCREEN = 10
    SET_BRIGHTNESS = 11
    RUN_DIAG = 12
    SAVE_SETTINGS = 13
    SHIP_MODE = 14
    FAST_SAMPLE = 15


@dataclass
class Frame:
    packet_type: PacketType
    seq: int
    payload: bytes


@dataclass
class DeviceStatus:
    uptime_ms: int
    mode: int
    battery_percent: int
    battery_mv: int
    ble_connected: bool
    cache_has_pending: bool
    stsafe_ready: bool
    nfc_ready: bool
    error_flags: int


@dataclass
class PowerInfo:
    battery_mv: int
    vbus_mv: int
    battery_percent: int
    charging: bool
    vbus_present: bool
    power_good: bool


@dataclass
class UiState:
    screen: int
    brightness: int
    warning_level: int


@dataclass
class DiagReport:
    mcu_ok: bool
    lis_ok: bool
    max_ok: bool
    stsafe_ok: bool
    nfc_ok: bool
    power_ok: bool
    eeprom_ok: bool
    display_ok: bool
    touch_ok: bool
    ble_ok: bool
    error_flags: int


@dataclass
class SensorSample:
    timestamp_ms: int
    heart_rate: float
    spo2: float
    acc_x_mg: int
    acc_y_mg: int
    acc_z_mg: int
    motion_state: int
    quality: int
    flags: int
    cached: bool = False


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def encode(packet_type: PacketType, seq: int, payload: bytes = b"") -> bytes:
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("payload too long")
    header = MAGIC + bytes([VERSION, int(packet_type)]) + struct.pack("<HH", seq & 0xFFFF, len(payload))
    body = header + payload
    return body + struct.pack("<H", crc16_ccitt(body))


def decode_one(buffer: bytearray) -> Frame | None:
    while len(buffer) >= 10:
        if buffer[0:2] != MAGIC:
            del buffer[0]
            continue
        if buffer[2] != VERSION:
            del buffer[0]
            continue
        payload_len = struct.unpack_from("<H", buffer, 6)[0]
        total = 8 + payload_len + 2
        if payload_len > MAX_PAYLOAD:
            del buffer[0]
            continue
        if len(buffer) < total:
            return None
        got = struct.unpack_from("<H", buffer, 8 + payload_len)[0]
        want = crc16_ccitt(bytes(buffer[: 8 + payload_len]))
        if got != want:
            del buffer[0]
            continue
        try:
            packet_type = PacketType(buffer[3])
        except ValueError:
            # The CRC covers the entire frame. Never parse nested payload bytes.
            del buffer[:total]
            continue
        seq = struct.unpack_from("<H", buffer, 4)[0]
        payload = bytes(buffer[8 : 8 + payload_len])
        del buffer[:total]
        return Frame(packet_type, seq, payload)
    return None


def parse_status(payload: bytes) -> DeviceStatus:
    if len(payload) < 14:
        raise ValueError("short status payload")
    uptime, mode, pct, mv, ble, cache, safe, nfc, err = struct.unpack_from("<IBBhBBBBH", payload, 0)
    return DeviceStatus(uptime, mode, pct, mv, bool(ble), bool(cache), bool(safe), bool(nfc), err)


def parse_sensor(payload: bytes, cached: bool = False) -> SensorSample:
    if len(payload) < 18:
        raise ValueError("short sensor payload")
    ts, hr_x10, spo2_x10, ax, ay, az, motion, quality, flags, _reserved = struct.unpack_from("<IhhhhhBBHH", payload, 0)
    return SensorSample(ts, hr_x10 / 10.0, spo2_x10 / 10.0, ax, ay, az, motion, quality, flags, cached)


def command_payload(command: Command, value: int = 0, arg: int = 0) -> bytes:
    return struct.pack("<BBH", int(command), value & 0xFF, arg & 0xFFFF)



def parse_power(payload: bytes) -> PowerInfo:
    if len(payload) < 9:
        raise ValueError("short power payload")
    bat_mv, vbus_mv, pct, charging, vbus, good, _reserved = struct.unpack_from("<hhBBBBB", payload, 0)
    return PowerInfo(bat_mv, vbus_mv, pct, bool(charging), bool(vbus), bool(good))


def parse_ui(payload: bytes) -> UiState:
    if len(payload) < 4:
        raise ValueError("short ui payload")
    return UiState(payload[0], payload[1], payload[2])


def parse_diag(payload: bytes) -> DiagReport:
    if len(payload) < 12:
        raise ValueError("short diag payload")
    flags = payload[10] | (payload[11] << 8)
    return DiagReport(*(bool(x) for x in payload[:10]), flags)