#include "touch_panel.h"
#include "hal_port.h"
#include "tsuki_config.h"
#include <string.h>

static uint8_t s_touch_addr = TSUKI_TOUCH_ADDR_FT6236;
static bool s_ready;

TsukiStatus TouchPanel_Init(void)
{
    uint8_t probe = 0;
    if (TsukiHal_I2cReadReg(TSUKI_I2C_TOUCH, TSUKI_TOUCH_ADDR_FT6236, 0xA8u, &probe, 1u) == TSUKI_OK) {
        s_touch_addr = TSUKI_TOUCH_ADDR_FT6236;
        s_ready = true;
        return TSUKI_OK;
    }
    if (TsukiHal_I2cReadReg(TSUKI_I2C_TOUCH, TSUKI_TOUCH_ADDR_CST816, 0xA7u, &probe, 1u) == TSUKI_OK) {
        s_touch_addr = TSUKI_TOUCH_ADDR_CST816;
        s_ready = true;
        return TSUKI_OK;
    }
    s_ready = false;
    return TSUKI_E_BAD_ID;
}

bool TouchPanel_IsPressed(void)
{
    return s_ready && !TsukiHal_GpioRead(TSUKI_PIN_TOUCH_INT);
}

TsukiStatus TouchPanel_Read(TsukiTouchPoint *point)
{
    if (!point) return TSUKI_E_BAD_ARG;
    memset(point, 0, sizeof(*point));
    if (!s_ready) return TSUKI_E_NOT_READY;
    uint8_t buf[6] = {0};
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_TOUCH, s_touch_addr, 0x02u, buf, sizeof(buf));
    if (st != TSUKI_OK) return st;
    uint8_t count = buf[0] & 0x0Fu;
    if (count == 0u) {
        point->pressed = false;
        point->valid = true;
        return TSUKI_OK;
    }
    point->id = 0;
    point->x = (uint16_t)(((uint16_t)(buf[1] & 0x0Fu) << 8) | buf[2]);
    point->y = (uint16_t)(((uint16_t)(buf[3] & 0x0Fu) << 8) | buf[4]);
    point->pressed = true;
    point->valid = true;
    if (point->x >= TSUKI_LCD_WIDTH) point->x = TSUKI_LCD_WIDTH - 1u;
    if (point->y >= TSUKI_LCD_HEIGHT) point->y = TSUKI_LCD_HEIGHT - 1u;
    return TSUKI_OK;
}