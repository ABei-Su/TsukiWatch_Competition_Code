#include "tsuki_protocol.h"
#include <string.h>

static void put_u16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put_i16(uint8_t *p, int16_t v) { put_u16(p, (uint16_t)v); }
static void put_u32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint16_t get_u16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }

uint16_t TsukiProtocol_Crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

size_t TsukiProtocol_Encode(TsukiPacketType type, uint16_t seq, const uint8_t *payload, uint16_t len, uint8_t *out, size_t out_len)
{
    size_t total = TSUKI_FRAME_HEADER_LEN + (size_t)len + TSUKI_FRAME_CRC_LEN;
    if (!out || total > out_len || len > TSUKI_FRAME_MAX_PAYLOAD) {
        return 0;
    }
    out[0] = TSUKI_FRAME_MAGIC0;
    out[1] = TSUKI_FRAME_MAGIC1;
    out[2] = TSUKI_FRAME_VERSION;
    out[3] = (uint8_t)type;
    put_u16(&out[4], seq);
    put_u16(&out[6], len);
    if (len && payload) {
        memcpy(&out[8], payload, len);
    }
    uint16_t crc = TsukiProtocol_Crc16(out, TSUKI_FRAME_HEADER_LEN + len);
    put_u16(&out[TSUKI_FRAME_HEADER_LEN + len], crc);
    return total;
}

TsukiStatus TsukiProtocol_Decode(const uint8_t *data, size_t len, TsukiFrame *frame)
{
    if (!data || !frame || len < TSUKI_FRAME_HEADER_LEN + TSUKI_FRAME_CRC_LEN) {
        return TSUKI_E_BAD_ARG;
    }
    if (data[0] != TSUKI_FRAME_MAGIC0 || data[1] != TSUKI_FRAME_MAGIC1 || data[2] != TSUKI_FRAME_VERSION) {
        return TSUKI_E_BAD_ID;
    }
    uint16_t payload_len = get_u16(&data[6]);
    size_t total = TSUKI_FRAME_HEADER_LEN + payload_len + TSUKI_FRAME_CRC_LEN;
    if (payload_len > TSUKI_FRAME_MAX_PAYLOAD || len < total) {
        return TSUKI_E_BAD_ARG;
    }
    uint16_t got = get_u16(&data[TSUKI_FRAME_HEADER_LEN + payload_len]);
    uint16_t want = TsukiProtocol_Crc16(data, TSUKI_FRAME_HEADER_LEN + payload_len);
    if (got != want) {
        return TSUKI_E_CRC;
    }
    frame->type = (TsukiPacketType)data[3];
    frame->seq = get_u16(&data[4]);
    frame->len = payload_len;
    if (payload_len) {
        memcpy(frame->payload, &data[8], payload_len);
    }
    return TSUKI_OK;
}

uint16_t TsukiProtocol_PackStatus(const TsukiDeviceStatus *status, uint8_t *out, size_t out_len)
{
    if (!status || !out || out_len < 14u) return 0;
    put_u32(&out[0], status->uptime_ms);
    out[4] = (uint8_t)status->mode;
    out[5] = status->battery_percent;
    put_i16(&out[6], status->battery_mv);
    out[8] = status->ble_connected ? 1u : 0u;
    out[9] = status->cache_has_pending ? 1u : 0u;
    out[10] = status->stsafe_ready ? 1u : 0u;
    out[11] = status->nfc_ready ? 1u : 0u;
    put_u16(&out[12], status->error_flags);
    return 14u;
}

uint16_t TsukiProtocol_PackSensor(const TsukiSensorFrame *sample, uint8_t *out, size_t out_len)
{
    if (!sample || !out || out_len < 20u) return 0;
    put_u32(&out[0], sample->timestamp_ms);
    put_i16(&out[4], sample->ppg.heart_rate_x10);
    put_i16(&out[6], sample->ppg.spo2_x10);
    put_i16(&out[8], sample->accel.x_mg);
    put_i16(&out[10], sample->accel.y_mg);
    put_i16(&out[12], sample->accel.z_mg);
    out[14] = (uint8_t)sample->motion;
    out[15] = sample->ppg.quality;
    put_u16(&out[16], sample->flags);
    put_u16(&out[18], 0u);
    return 20u;
}


uint16_t TsukiProtocol_PackPower(const TsukiPowerInfo *power, uint8_t *out, size_t out_len)
{
    if (!power || !out || out_len < 9u) return 0;
    put_i16(&out[0], power->battery_mv);
    put_i16(&out[2], power->vbus_mv);
    out[4] = power->battery_percent;
    out[5] = power->charging ? 1u : 0u;
    out[6] = power->vbus_present ? 1u : 0u;
    out[7] = power->power_good ? 1u : 0u;
    out[8] = 0u;
    return 9u;
}

uint16_t TsukiProtocol_PackUi(TsukiScreen screen, uint8_t brightness, uint8_t warning_level, uint8_t *out, size_t out_len)
{
    if (!out || out_len < 4u) return 0;
    out[0] = (uint8_t)screen;
    out[1] = brightness;
    out[2] = warning_level;
    out[3] = 0u;
    return 4u;
}