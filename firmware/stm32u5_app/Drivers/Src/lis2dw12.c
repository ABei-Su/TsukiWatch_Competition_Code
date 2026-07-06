#include "lis2dw12.h"
#include "hal_port.h"
#include "tsuki_config.h"
#include <stdlib.h>

#define LIS2DW12_WHO_AM_I       0x0Fu
#define LIS2DW12_EXPECTED_ID    0x44u
#define LIS2DW12_CTRL1          0x20u
#define LIS2DW12_CTRL2          0x21u
#define LIS2DW12_CTRL3          0x22u
#define LIS2DW12_CTRL4_INT1     0x23u
#define LIS2DW12_CTRL6          0x25u
#define LIS2DW12_OUT_X_L        0x28u

static TsukiStatus lis_write(uint8_t reg, uint8_t value)
{
    return TsukiHal_I2cWriteReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_LIS2DW12, reg, &value, 1u);
}

TsukiStatus Lis2dw12_Init(void)
{
    uint8_t id = 0;
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_LIS2DW12, LIS2DW12_WHO_AM_I, &id, 1u);
    if (st != TSUKI_OK) return st;
    if (id != LIS2DW12_EXPECTED_ID) return TSUKI_E_BAD_ID;

    /* Software reset, low-power 12-bit, 50 Hz, +/-4g. */
    lis_write(LIS2DW12_CTRL2, 0x40u);
    TsukiHal_Delay(5u);
    lis_write(LIS2DW12_CTRL1, 0x50u);
    lis_write(LIS2DW12_CTRL6, 0x10u);
    lis_write(LIS2DW12_CTRL3, 0x20u);
    lis_write(LIS2DW12_CTRL4_INT1, 0x01u);
    return TSUKI_OK;
}

TsukiStatus Lis2dw12_SetLowPower(bool enable)
{
    return lis_write(LIS2DW12_CTRL1, enable ? 0x30u : 0x50u);
}

TsukiStatus Lis2dw12_ReadAccel(TsukiAccelSample *sample)
{
    if (!sample) return TSUKI_E_BAD_ARG;
    uint8_t raw[6] = {0};
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_LIS2DW12, (uint8_t)(LIS2DW12_OUT_X_L | 0x80u), raw, sizeof(raw));
    if (st != TSUKI_OK) {
        sample->valid = false;
        return st;
    }

    int16_t x = (int16_t)((uint16_t)raw[0] | ((uint16_t)raw[1] << 8));
    int16_t y = (int16_t)((uint16_t)raw[2] | ((uint16_t)raw[3] << 8));
    int16_t z = (int16_t)((uint16_t)raw[4] | ((uint16_t)raw[5] << 8));
    sample->x_mg = (int16_t)(x / 16);
    sample->y_mg = (int16_t)(y / 16);
    sample->z_mg = (int16_t)(z / 16);
    int32_t dyn = labs(sample->x_mg) + labs(sample->y_mg) + labs(sample->z_mg - 1000);
    sample->activity = (dyn > 700) ? 3u : (dyn > 250 ? 2u : (dyn > 80 ? 1u : 0u));
    sample->wrist_raise = (sample->z_mg > 650 && sample->x_mg > 120);
    sample->valid = true;
    return TSUKI_OK;
}

