#ifndef TSUKI_PROTOCOL_H
#define TSUKI_PROTOCOL_H

#include "tsuki_types.h"
#include <stddef.h>
#include <stdint.h>

#define TSUKI_FRAME_MAGIC0 0x54u
#define TSUKI_FRAME_MAGIC1 0x57u
#define TSUKI_FRAME_VERSION 0x01u
#define TSUKI_FRAME_HEADER_LEN 8u
#define TSUKI_FRAME_CRC_LEN 2u
#define TSUKI_FRAME_MAX_PAYLOAD 220u
#define TSUKI_FRAME_MAX_LEN (TSUKI_FRAME_HEADER_LEN + TSUKI_FRAME_MAX_PAYLOAD + TSUKI_FRAME_CRC_LEN)

typedef enum {
    TSUKI_PKT_STATUS = 0x01,
    TSUKI_PKT_SENSOR = 0x02,
    TSUKI_PKT_CACHE = 0x03,
    TSUKI_PKT_OLED = 0x04,
    TSUKI_PKT_AUTH = 0x05,
    TSUKI_PKT_POWER = 0x06,
    TSUKI_PKT_DIAG = 0x07,
    TSUKI_PKT_UI = 0x08,
    TSUKI_PKT_COMMAND = 0x10,
    TSUKI_PKT_CONFIG = 0x11,
    TSUKI_PKT_HELLO = 0x12,
    TSUKI_PKT_ERROR = 0x7F
} TsukiPacketType;

typedef enum {
    TSUKI_CMD_START_SAMPLE = 1,
    TSUKI_CMD_STOP_SAMPLE = 2,
    TSUKI_CMD_STATUS = 3,
    TSUKI_CMD_SYNC_CACHE = 4,
    TSUKI_CMD_CLEAR_CACHE = 5,
    TSUKI_CMD_AUTH = 6,
    TSUKI_CMD_OLED_TEXT = 7,
    TSUKI_CMD_LOW_POWER_DEMO = 8,
    TSUKI_CMD_NEXT_SCREEN = 9,
    TSUKI_CMD_SET_SCREEN = 10,
    TSUKI_CMD_SET_BRIGHTNESS = 11,
    TSUKI_CMD_RUN_DIAG = 12,
    TSUKI_CMD_SAVE_SETTINGS = 13,
    TSUKI_CMD_SHIP_MODE = 14,
    TSUKI_CMD_FAST_SAMPLE = 15
} TsukiCommand;

typedef struct {
    TsukiPacketType type;
    uint16_t seq;
    uint16_t len;
    uint8_t payload[TSUKI_FRAME_MAX_PAYLOAD];
} TsukiFrame;

uint16_t TsukiProtocol_Crc16(const uint8_t *data, size_t len);
size_t TsukiProtocol_Encode(TsukiPacketType type, uint16_t seq, const uint8_t *payload, uint16_t len, uint8_t *out, size_t out_len);
TsukiStatus TsukiProtocol_Decode(const uint8_t *data, size_t len, TsukiFrame *frame);
uint16_t TsukiProtocol_PackStatus(const TsukiDeviceStatus *status, uint8_t *out, size_t out_len);
uint16_t TsukiProtocol_PackSensor(const TsukiSensorFrame *sample, uint8_t *out, size_t out_len);
uint16_t TsukiProtocol_PackPower(const TsukiPowerInfo *power, uint8_t *out, size_t out_len);
uint16_t TsukiProtocol_PackUi(TsukiScreen screen, uint8_t brightness, uint8_t warning_level, uint8_t *out, size_t out_len);

#endif