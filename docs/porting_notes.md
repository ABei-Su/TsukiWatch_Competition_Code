# 固件移植说明

## 原理图识别到的主要信号

| 模块 | 器件 | 接口 | 典型信号 |
|---|---|---|---|
| 主控 | STM32U575CIU6Q/STM32U595 | I2C/SPI/GPIO | SWDIO、SWCLK、NRST、BOOT0、PA0按键 |
| 体征 | MAX30102/MAX30101 | I2C + INT | MAX_SCL、MAX_SDA、MAX_INT |
| 姿态 | LIS2DW12 | I2C + INT | MPU_SCL、MPU_SDA、INT1、INT2 |
| 安全 | STSAFE-A110S8 | I2C + RST | STS_SCL、STS_SDA、STS_RST |
| NFC | ST25DV64KC | I2C + GPO/EH | NFC_SCL、NFC_SDA |
| 电源 | BQ25186 | I2C + INT | PW_SCL、PW_SDA、PW_INT、TS/MR |
| BLE | STM32WBA65/STM32WB0 | UART/SPI/GPIO | BL_TX、BL_RX、BL_INT、BL_EN、BL_RST |
| 显示/软排线 | 外接OLED/屏幕 | SPI/I2C/GPIO | DS_CS、DS_DC、DS_RST、DS_MOSI、DS_SCK |

## CubeMX 建议

- I2C1：传感器总线，400 kHz。
- I2C2：电源/安全/NFC低速总线，100 kHz 或 400 kHz。
- USART1/USART2：BLE协处理器桥接，115200 或 921600。
- SPI1：显示屏或外部存储。
- EXTI：MAX_INT、MPU_INT1、按键PA0、BLE_INT。
- RTC/LPTIM：低功耗周期唤醒。
- 低功耗：Stop 2 作为主睡眠模式，Standby 作为长时间待机扩展。

## 说明

代码中的 `TsukiHal_*` 是薄封装，移植时只需要在 `hal_port.h` 中把 I2C/UART/GPIO 调用映射到 Cube 生成的 `HAL_I2C_Mem_Read`、`HAL_UART_Transmit` 等函数即可。

