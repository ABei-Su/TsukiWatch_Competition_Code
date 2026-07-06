# 比赛提交说明

## 推荐提交内容

- `firmware/stm32u5_app`：主控固件源码。
- `firmware/stm32wba_ble_bridge`：BLE协处理器桥接逻辑。
- `host_pc`：上位机展示程序。
- `docs/protocol.md`：BLE/串口通信协议。
- `docs/porting_notes.md`：硬件接口与移植说明。
- `sample_data`：无硬件演示用样例数据。

## 演示流程

1. 运行上位机 `python -m tsukiwatch_pc.app --demo`，展示界面和数据曲线。
2. 若样机可用，切换到 `--ble`，扫描 `TsukiWatch-U5`。
3. 点击“读取状态”，观察电池、缓存、STSAFE、NFC 状态。
4. 点击“安全认证”，观察 STSAFE 摘要回传。
5. 点击“同步缓存”，展示断连后历史数据回传逻辑。
6. 点击“低功耗演示”，配合功耗仪说明 Stop2/LPBAM 优化方向。

## 与报告对应关系

| 报告功能 | 代码位置 |
|---|---|
| 多维体征采集 | `Drivers/Src/max3010x.c`, `Drivers/Src/lis2dw12.c` |
| 基础算法与状态识别 | `Services/Src/sensor_fusion.c` |
| BLE数据通信 | `Services/Src/ble_bridge.c`, `firmware/stm32wba_ble_bridge` |
| 离线缓存 | `Services/Src/cache_log.c` |
| STSAFE安全认证 | `Drivers/Src/secure_nfc_power.c` |
| NFC便捷配对 | `Drivers/Src/secure_nfc_power.c` |
| 低功耗策略 | `Services/Src/power_manager.c` |
| 上位机展示 | `host_pc/tsukiwatch_pc/app.py` |

## 重要说明

本代码包定位为比赛工程源码与样机调试基础。MAX3010x 心率/血氧算法为趋势展示级实现，不作为医疗诊断算法。若后续需要医疗级精度，应加入完整PPG滤波、峰值检测、运动伪迹抑制和标定流程。

## 新增功能覆盖

- ST7789 1.54寸 240x240 SPI本地显示UI。
- 电容触摸读取与触摸切屏/亮度调节。
- PA0按键短按、长按、双击事件。
- BQ25186电源状态、VBUS、充电状态、Ship Mode。
- AT24Cxx保存亮度与采样周期。
- 整机自检页面和BLE诊断包。
- 上位机支持POWER/UI/DIAG扩展协议包显示。

