import unittest

from tsukiwatch_pc.protocol import MAX_PAYLOAD, Frame, PacketType, decode_one, encode


class StreamTests(unittest.TestCase):
    def test_unrecognized_frame_does_not_block_next_packet(self):
        nested = encode(PacketType.COMMAND, 9)
        unknown = encode(0xFE, 1, nested)
        following = encode(PacketType.HELLO, 2, b"ok")
        for split in range(len(unknown) + len(following)):
            with self.subTest(split=split):
                data = unknown + following
                buf = bytearray(data[:split])
                self.assertIsNone(decode_one(buf))
                buf.extend(data[split:])
                self.assertEqual(decode_one(buf), Frame(PacketType.HELLO, 2, b"ok"))
                self.assertFalse(buf)

    def test_unknown_packet_is_consumed(self):
        buf = bytearray(encode(0xFE, 3))
        self.assertIsNone(decode_one(buf))
        self.assertFalse(buf)

    def test_crc_failure_and_payload_limit(self):
        buf = bytearray(encode(PacketType.HELLO, 4))
        buf[-1] ^= 1
        payload = bytes(range(MAX_PAYLOAD))
        buf.extend(encode(PacketType.SENSOR, 65535, payload))
        self.assertEqual(decode_one(buf), Frame(PacketType.SENSOR, 65535, payload))
        with self.assertRaises(ValueError):
            encode(PacketType.SENSOR, 0, payload + b"x")
