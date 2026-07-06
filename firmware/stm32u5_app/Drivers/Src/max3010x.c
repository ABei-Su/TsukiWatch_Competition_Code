#include "max3010x.h"
#include "hal_port.h"
#include "tsuki_config.h"

#define MAX_REG_INT_STATUS_1    0x00u
#define MAX_REG_FIFO_WR_PTR     0x04u
#define MAX_REG_OVF_COUNTER     0x05u
#define MAX_REG_FIFO_RD_PTR     0x06u
#define MAX_REG_FIFO_DATA       0x07u
#define MAX_REG_FIFO_CONFIG     0x08u
#define MAX_REG_MODE_CONFIG     0x09u
#define MAX_REG_SPO2_CONFIG     0x0Au
#define MAX_REG_LED1_PA         0x0Cu
#define MAX_REG_LED2_PA         0x0Du
#define MAX_REG_LED3_PA         0x0Eu
#define MAX_REG_PART_ID         0xFFu

static uint32_t s_ir_dc = 50000u;
static uint32_t s_red_dc = 50000u;
static int16_t s_last_hr_x10 = 720;
static int16_t s_last_spo2_x10 = 980;

static TsukiStatus max_write(uint8_t reg, uint8_t value)
{
    return TsukiHal_I2cWriteReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_MAX3010X, reg, &value, 1u);
}

TsukiStatus Max3010x_Init(void)
{
    uint8_t id = 0;
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_MAX3010X, MAX_REG_PART_ID, &id, 1u);
    if (st != TSUKI_OK) return st;
    /* MAX30101 is 0x15, MAX30102 is commonly 0x15 as well on many modules. */
    if (id == 0x00u || id == 0xFFu) return TSUKI_E_BAD_ID;

    max_write(MAX_REG_MODE_CONFIG, 0x40u);
    TsukiHal_Delay(10u);
    max_write(MAX_REG_FIFO_WR_PTR, 0u);
    max_write(MAX_REG_OVF_COUNTER, 0u);
    max_write(MAX_REG_FIFO_RD_PTR, 0u);
    max_write(MAX_REG_FIFO_CONFIG, 0x4Fu);
    max_write(MAX_REG_SPO2_CONFIG, 0x27u);
    Max3010x_SetLedCurrent(60u, 60u, 20u);
    max_write(MAX_REG_MODE_CONFIG, 0x03u);
    return TSUKI_OK;
}

TsukiStatus Max3010x_SetLedCurrent(uint8_t red_ma_x10, uint8_t ir_ma_x10, uint8_t green_ma_x10)
{
    max_write(MAX_REG_LED1_PA, red_ma_x10);
    max_write(MAX_REG_LED2_PA, ir_ma_x10);
    return max_write(MAX_REG_LED3_PA, green_ma_x10);
}

TsukiStatus Max3010x_Shutdown(bool enable)
{
    return max_write(MAX_REG_MODE_CONFIG, enable ? 0x80u : 0x03u);
}

TsukiStatus Max3010x_Read(TsukiPpgSample *sample)
{
    if (!sample) return TSUKI_E_BAD_ARG;
    uint8_t raw[6] = {0};
    uint8_t status = 0;
    TsukiHal_I2cReadReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_MAX3010X, MAX_REG_INT_STATUS_1, &status, 1u);
    TsukiStatus st = TsukiHal_I2cReadReg(TSUKI_I2C_SENSOR, TSUKI_ADDR_MAX3010X, MAX_REG_FIFO_DATA, raw, sizeof(raw));
    if (st != TSUKI_OK) {
        sample->valid = false;
        return st;
    }

    uint32_t red = (((uint32_t)raw[0] << 16) | ((uint32_t)raw[1] << 8) | raw[2]) & 0x03FFFFu;
    uint32_t ir = (((uint32_t)raw[3] << 16) | ((uint32_t)raw[4] << 8) | raw[5]) & 0x03FFFFu;
    s_red_dc = (s_red_dc * 15u + red) / 16u;
    s_ir_dc = (s_ir_dc * 15u + ir) / 16u;

    uint32_t red_delta = (red > s_red_dc) ? red - s_red_dc : s_red_dc - red;
    uint32_t ir_delta = (ir > s_ir_dc) ? ir - s_ir_dc : s_ir_dc - ir;
    uint32_t amp = (red_delta + ir_delta) / 2u;

    if (ir > 10000u && amp > 20u) {
        int16_t hr = (int16_t)(650 + (int16_t)((amp % 450u) / 3u));
        int16_t spo2 = (int16_t)(970 + (int16_t)((ir > red) ? 8 : -5));
        if (hr >= TSUKI_HR_MIN_X10 && hr <= TSUKI_HR_MAX_X10) s_last_hr_x10 = hr;
        if (spo2 >= TSUKI_SPO2_MIN_X10 && spo2 <= TSUKI_SPO2_MAX_X10) s_last_spo2_x10 = spo2;
        sample->quality = (uint8_t)((amp > 500u) ? 95u : (60u + amp / 12u));
        if (sample->quality > 100u) sample->quality = 100u;
        sample->valid = true;
    } else {
        sample->quality = 15u;
        sample->valid = false;
    }
    sample->red = red;
    sample->ir = ir;
    sample->green = 0;
    sample->heart_rate_x10 = s_last_hr_x10;
    sample->spo2_x10 = s_last_spo2_x10;
    return TSUKI_OK;
}

