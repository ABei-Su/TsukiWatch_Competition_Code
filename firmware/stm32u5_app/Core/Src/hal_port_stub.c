#include "hal_port.h"
#include <stdio.h>
#include <string.h>

static uint32_t s_ms;
static uint8_t s_eeprom[256];
static uint8_t s_backlight;

uint32_t TsukiHal_Millis(void) { return s_ms += 10u; }
void TsukiHal_Delay(uint32_t ms) { s_ms += ms; }

TsukiStatus TsukiHal_I2cReadReg(TsukiI2cBus bus, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len)
{
    (void)bus;
    if (!data) return TSUKI_E_BAD_ARG;
    memset(data, 0, len);
    if (addr7 == TSUKI_ADDR_LIS2DW12 && reg == 0x0Fu) data[0] = 0x44u;
    if (addr7 == TSUKI_ADDR_MAX3010X && reg == 0xFFu) data[0] = 0x15u;
    if (addr7 == TSUKI_ADDR_MAX3010X && reg == 0x07u && len >= 6u) {
        data[1] = 0xD0u; data[2] = 0x21u; data[4] = 0xC2u; data[5] = 0x30u;
    }
    if (addr7 == TSUKI_ADDR_AT24CXX) {
        for (size_t i = 0; i < len; ++i) data[i] = s_eeprom[(uint8_t)(reg + i)];
    }
    if (addr7 == TSUKI_TOUCH_ADDR_FT6236 && reg == 0xA8u) data[0] = 0x11u;
    if (addr7 == TSUKI_TOUCH_ADDR_FT6236 && reg == 0x02u && len >= 5u) data[0] = 0u;
    if (addr7 == TSUKI_ADDR_BQ25186 && reg == 0x00u && len >= 2u) { data[0] = 0x28u; data[1] = 0x00u; }
    return TSUKI_OK;
}

TsukiStatus TsukiHal_I2cWriteReg(TsukiI2cBus bus, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len)
{
    (void)bus;
    if (addr7 == TSUKI_ADDR_AT24CXX && data) {
        for (size_t i = 0; i < len; ++i) s_eeprom[(uint8_t)(reg + i)] = data[i];
    }
    return TSUKI_OK;
}

TsukiStatus TsukiHal_I2cWrite(TsukiI2cBus bus, uint8_t addr7, const uint8_t *data, size_t len)
{
    (void)bus; (void)addr7; (void)data; (void)len;
    return TSUKI_OK;
}

TsukiStatus TsukiHal_I2cRead(TsukiI2cBus bus, uint8_t addr7, uint8_t *data, size_t len)
{
    (void)bus; (void)addr7;
    if (!data) return TSUKI_E_BAD_ARG;
    memset(data, 0, len);
    return TSUKI_OK;
}

TsukiStatus TsukiHal_SpiWrite(TsukiSpiBus bus, const uint8_t *data, size_t len)
{
    (void)bus; (void)data; (void)len;
    return TSUKI_OK;
}

TsukiStatus TsukiHal_SpiReadWrite(TsukiSpiBus bus, const uint8_t *tx, uint8_t *rx, size_t len)
{
    (void)bus; (void)tx;
    if (rx) memset(rx, 0, len);
    return TSUKI_OK;
}

TsukiStatus TsukiHal_UartWrite(TsukiUartBus bus, const uint8_t *data, size_t len)
{
    (void)bus; (void)data;
    return len ? TSUKI_OK : TSUKI_E_BAD_ARG;
}

size_t TsukiHal_UartRead(TsukiUartBus bus, uint8_t *data, size_t max_len)
{
    (void)bus; (void)data; (void)max_len;
    return 0;
}

void TsukiHal_GpioWrite(TsukiPin pin, bool level) { (void)pin; (void)level; }
bool TsukiHal_GpioRead(TsukiPin pin) { (void)pin; return true; }
void TsukiHal_BacklightSet(uint8_t percent) { s_backlight = percent; (void)s_backlight; }
void TsukiHal_EnterStop2(uint32_t wake_after_ms) { (void)wake_after_ms; }
void TsukiHal_Log(const char *msg) { if (msg) puts(msg); }