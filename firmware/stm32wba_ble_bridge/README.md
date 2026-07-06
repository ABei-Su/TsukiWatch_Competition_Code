# STM32WBA/WB0 BLE Bridge

Use STM32CubeMX to create a BLE Peripheral project for STM32WBA65 or STM32WB0, then add one custom service:

- Service UUID: `7a000001-544b-4957-4154-43482d553500`
- Notify characteristic UUID: `7a000002-544b-4957-4154-43482d553500`
- Write characteristic UUID: `7a000003-544b-4957-4154-43482d553500`
- Device name: `TsukiWatch-U5`

Bridge rule:

1. PC/mobile writes protocol bytes to the Write characteristic.
2. The BLE MCU forwards bytes to STM32U5, normally by UART DMA.
3. STM32U5 returns framed bytes.
4. The BLE MCU sends them through Notify characteristic.

`Src/ble_bridge_profile.c` is platform-neutral callback logic for competition submission and Cube project integration.
