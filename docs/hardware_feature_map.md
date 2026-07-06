# 硬件原理图到代码模块对应表

| 原理图页面 | 关键信号/器件 | 代码模块 | 实现功能 |
|---|---|---|---|
| 主控 | STM32U575/STM32U5, I2C, SPI, SWD, FPC显示接口 | `App/Src/tsuki_app.c`, `App/Inc/tsuki_config.h` | 总状态机、采样调度、BLE命令、屏幕UI、低功耗入口 |
| 传感器 | LIS2DW12 `MPU_SCL/SDA/INT1/INT2` | `Drivers/Src/lis2dw12.c` | 三轴加速度、活动强度、抬腕识别基础数据 |
| 传感器 | MAX30102 `MAX_SCL/SDA/MAX_INT`, 1.8V/VCC | `Drivers/Src/max3010x.c`, `Services/Src/health_algorithm.c` | PPG FIFO读取、心率/血氧趋势、质量值、告警 |
| 蓝牙 | STM32WBA/WB0, `BL_TX/RX/INT/EN/RST` | `Services/Src/ble_bridge.c`, `firmware/stm32wba_ble_bridge` | BLE桥接、Notify/Write协议、历史缓存同步 |
| 安全 | STSAFE-A110S8 `STS_SCL/SDA/RST` | `Drivers/Src/secure_nfc_power.c` | 设备认证摘要、序列号接口、安全状态上报 |
| 软排线/NFC | ST25DV64KC `NFC_SCL/SDA/GPO/EH` | `Drivers/Src/secure_nfc_power.c` | NFC NDEF配对文本、Mailbox接口预留 |
| 电源 | BQ25186 `PW_SCL/SDA/INT`, USB-C, LDO | `Drivers/Src/secure_nfc_power.c`, `Services/Src/power_manager.c` | 电池电压、VBUS、充电状态、Ship Mode入口 |
| 按键 | PA0 + RC消抖 | `Drivers/Src/button.c` | 短按切屏、长按低功耗、双击自检 |
| 显示屏 | 1.54寸 ST7789 240x240 SPI, `DS_CS/DC/RST/MOSI/SCK/BL` | `Drivers/Src/st7789_display.c`, `Services/Src/display_ui.c` | LCD初始化、背光、绘图、7页面本地UI |
| 触摸 | 电容触摸 `TC_SCL/SDA/INT` | `Drivers/Src/touch_panel.c`, `Services/Src/display_ui.c` | 触摸读点、切屏、亮度调整 |
| 外部存储 | AT24Cxx `EP_SCL/SDA` | `Drivers/Src/at24cxx.c` | 亮度/采样周期参数保存 |
| 整机诊断 | 各模块在线状态 | `Services/Src/diagnostics.c` | 传感器、蓝牙、安全、NFC、电源、EEPROM、LCD、触摸自检 |

## 板载屏页面

1. Dashboard：心率、血氧、步数、告警状态。
2. Vitals：心率、血氧、PPG质量。
3. Motion：X/Y/Z加速度、运动状态。
4. Power：电池电压、VBUS、充电状态。
5. Security：STSAFE、NFC、缓存、错误标志。
6. Settings：亮度和按键说明。
7. Diagnostics：LIS/MAX/STSAFE/NFC/PWR/EEP/LCD/TCH/BLE自检矩阵。