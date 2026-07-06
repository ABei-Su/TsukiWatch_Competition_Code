# STM32U5 Main Firmware

This folder contains the STM32U5 application code for the TsukiWatch wearable monitor.

## Layers

- `Drivers`: LIS2DW12, MAX3010x, STSAFE-A110, ST25DV64KC, BQ25186.
- `Services`: protocol, BLE bridge, offline cache, low-power policy and motion classification.
- `App`: sampling, caching, upload, authentication and command state machine.
- `Core/Src/main.c`: minimal integration sample. In a real CubeMX project, keep the generated `main.c` and call `TsukiApp_Init()` after HAL peripheral init, then call `TsukiApp_Task()` in the loop.

## Porting Checklist

1. Replace `Core/Src/hal_port_stub.c` with an STM32 HAL implementation.
2. Map I2C buses, UART bus and GPIO pins in `App/Inc/tsuki_config.h`.
3. Enable I2C, UART DMA, GPIO EXTI, RTC/LPTIM and Stop 2 in CubeMX.
4. Verify I2C device IDs: LIS2DW12 WHO_AM_I `0x44`, MAX3010x PART_ID, STSAFE, ST25DV and BQ25186.
5. Send Hello/control frames from the PC tool and check CRC frame parsing.
6. Disconnect BLE and confirm records are cached, then reconnect and confirm historical sync.
