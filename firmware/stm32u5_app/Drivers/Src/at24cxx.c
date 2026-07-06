#include "at24cxx.h"
#include "hal_port.h"
#include "tsuki_config.h"
#include <string.h>

#define SETTINGS_ADDR 0x0000u
#define SETTINGS_MAGIC 0x544Bu
#define PAGE_SIZE 16u

typedef struct {
    uint16_t magic;
    uint8_t brightness;
    uint16_t sample_period_ms;
    uint8_t flags;
    uint16_t crc;
} SettingsBlob;

static uint16_t crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t b = 0; b < 8; ++b) crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
    return crc;
}

TsukiStatus At24cxx_Init(void)
{
    uint8_t v = 0;
    return TsukiHal_I2cRead(TSUKI_I2C_SYSTEM, TSUKI_ADDR_AT24CXX, &v, 1u);
}

TsukiStatus At24cxx_Read(uint16_t addr, uint8_t *data, size_t len)
{
    if (!data) return TSUKI_E_BAD_ARG;
    uint8_t reg = (uint8_t)addr;
    return TsukiHal_I2cReadReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_AT24CXX, reg, data, len);
}

TsukiStatus At24cxx_Write(uint16_t addr, const uint8_t *data, size_t len)
{
    if (!data) return TSUKI_E_BAD_ARG;
    size_t off = 0;
    while (off < len) {
        size_t chunk = len - off;
        if (chunk > PAGE_SIZE) chunk = PAGE_SIZE;
        TsukiStatus st = TsukiHal_I2cWriteReg(TSUKI_I2C_SYSTEM, TSUKI_ADDR_AT24CXX, (uint8_t)(addr + off), &data[off], chunk);
        if (st != TSUKI_OK) return st;
        TsukiHal_Delay(5u);
        off += chunk;
    }
    return TSUKI_OK;
}

TsukiStatus At24cxx_SaveSettings(uint8_t brightness, uint16_t sample_period_ms, uint8_t flags)
{
    SettingsBlob b;
    b.magic = SETTINGS_MAGIC;
    b.brightness = brightness;
    b.sample_period_ms = sample_period_ms;
    b.flags = flags;
    b.crc = crc16((const uint8_t *)&b, sizeof(b) - sizeof(b.crc));
    return At24cxx_Write(SETTINGS_ADDR, (const uint8_t *)&b, sizeof(b));
}

TsukiStatus At24cxx_LoadSettings(uint8_t *brightness, uint16_t *sample_period_ms, uint8_t *flags)
{
    if (!brightness || !sample_period_ms || !flags) return TSUKI_E_BAD_ARG;
    SettingsBlob b;
    TsukiStatus st = At24cxx_Read(SETTINGS_ADDR, (uint8_t *)&b, sizeof(b));
    if (st != TSUKI_OK) return st;
    uint16_t crc = crc16((const uint8_t *)&b, sizeof(b) - sizeof(b.crc));
    if (b.magic != SETTINGS_MAGIC || crc != b.crc) return TSUKI_E_BAD_ID;
    *brightness = b.brightness;
    *sample_period_ms = b.sample_period_ms;
    *flags = b.flags;
    return TSUKI_OK;
}