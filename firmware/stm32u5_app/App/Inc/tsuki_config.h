#ifndef TSUKI_CONFIG_H
#define TSUKI_CONFIG_H

#include <stdint.h>

#define TSUKI_FW_VERSION_MAJOR        1u
#define TSUKI_FW_VERSION_MINOR        1u
#define TSUKI_DEVICE_NAME             "TsukiWatch-U5"

/* I2C 7-bit addresses inferred from the schematic. */
#define TSUKI_ADDR_MAX3010X           0x57u
#define TSUKI_ADDR_LIS2DW12           0x19u
#define TSUKI_ADDR_STSAFE_A110        0x20u
#define TSUKI_ADDR_ST25DV64KC         0x53u
#define TSUKI_ADDR_BQ25186            0x6Bu
#define TSUKI_ADDR_AT24CXX            0x50u
#define TSUKI_TOUCH_ADDR_FT6236       0x38u
#define TSUKI_TOUCH_ADDR_CST816       0x15u

#define TSUKI_SAMPLE_PERIOD_MS        1000u
#define TSUKI_FAST_SAMPLE_PERIOD_MS   200u
#define TSUKI_STATUS_PERIOD_MS        3000u
#define TSUKI_UI_PERIOD_MS            100u
#define TSUKI_CACHE_RECORDS           512u
#define TSUKI_BLE_MTU_PAYLOAD         180u

#define TSUKI_LCD_WIDTH               240u
#define TSUKI_LCD_HEIGHT              240u
#define TSUKI_LCD_DEFAULT_BRIGHTNESS  70u
#define TSUKI_LCD_MAX_BRIGHTNESS      100u

#define TSUKI_HR_MIN_X10              400
#define TSUKI_HR_MAX_X10              1900
#define TSUKI_SPO2_MIN_X10            850
#define TSUKI_SPO2_MAX_X10            1000

typedef enum {
    TSUKI_PIN_KEY_PA0 = 0,
    TSUKI_PIN_MAX_INT,
    TSUKI_PIN_MPU_INT1,
    TSUKI_PIN_MPU_INT2,
    TSUKI_PIN_STSAFE_RST,
    TSUKI_PIN_BLE_EN,
    TSUKI_PIN_BLE_RST,
    TSUKI_PIN_BLE_INT,
    TSUKI_PIN_DISPLAY_CS,
    TSUKI_PIN_DISPLAY_DC,
    TSUKI_PIN_DISPLAY_RST,
    TSUKI_PIN_DISPLAY_BL,
    TSUKI_PIN_TOUCH_INT,
    TSUKI_PIN_TOUCH_RST,
    TSUKI_PIN_FPC_PA1,
    TSUKI_PIN_FPC_PA2
} TsukiPin;

typedef enum {
    TSUKI_I2C_SENSOR = 0,
    TSUKI_I2C_SYSTEM = 1,
    TSUKI_I2C_TOUCH = 2
} TsukiI2cBus;

typedef enum {
    TSUKI_UART_BLE = 0,
    TSUKI_UART_DEBUG = 1
} TsukiUartBus;

typedef enum {
    TSUKI_SPI_DISPLAY = 0,
    TSUKI_SPI_FLASH = 1
} TsukiSpiBus;

#endif