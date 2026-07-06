#ifndef HAL_PORT_H
#define HAL_PORT_H

#include "tsuki_config.h"
#include "tsuki_types.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t TsukiHal_Millis(void);
void TsukiHal_Delay(uint32_t ms);

TsukiStatus TsukiHal_I2cReadReg(TsukiI2cBus bus, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len);
TsukiStatus TsukiHal_I2cWriteReg(TsukiI2cBus bus, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len);
TsukiStatus TsukiHal_I2cWrite(TsukiI2cBus bus, uint8_t addr7, const uint8_t *data, size_t len);
TsukiStatus TsukiHal_I2cRead(TsukiI2cBus bus, uint8_t addr7, uint8_t *data, size_t len);

TsukiStatus TsukiHal_SpiWrite(TsukiSpiBus bus, const uint8_t *data, size_t len);
TsukiStatus TsukiHal_SpiReadWrite(TsukiSpiBus bus, const uint8_t *tx, uint8_t *rx, size_t len);

TsukiStatus TsukiHal_UartWrite(TsukiUartBus bus, const uint8_t *data, size_t len);
size_t TsukiHal_UartRead(TsukiUartBus bus, uint8_t *data, size_t max_len);

void TsukiHal_GpioWrite(TsukiPin pin, bool level);
bool TsukiHal_GpioRead(TsukiPin pin);
void TsukiHal_BacklightSet(uint8_t percent);
void TsukiHal_EnterStop2(uint32_t wake_after_ms);
void TsukiHal_Log(const char *msg);

#ifdef __cplusplus
}
#endif

#endif