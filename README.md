![TsukiWatch · STM32U5   /   BLE](.github/overview.svg)

# TsukiWatch · 多维体征监测穿戴终端

从腕端采集、低功耗管理到蓝牙传输和上位机显示。没有样机时，可用模拟数据预览心率、血氧和运动状态。

**[上位机演示](host_pc/)　 · 　[通信协议](docs/protocol.md)　 · 　[固件移植](docs/porting_notes.md)**

## 硬件功能覆盖

- 主控：STM32U575 / STM32U5 系列，兼容 STM32U595 低功耗设计思路。
- 体征传感：MAX30102 / MAX30101 光学心率血氧传感器。
- 姿态传感：LIS2DW12 三轴低功耗加速度计，预留运动状态扩展接口。
- 蓝牙通信：STM32WBA / STM32WB0 BLE 协处理器，负责数据转发与无线连接。
- 安全认证：STSAFE-A110 I2C 安全单元。
- NFC 配对：ST25DV64KC 动态 NFC Tag。
- 电源管理：BQ25186 充电管理、电池电压、VBUS、充电状态和低功耗入口。
- 本地交互：PA0 按键、ST7789 1.54 寸 240x240 SPI 显示屏、电容触摸。
- 参数保存：AT24Cxx EEPROM 保存亮度、采样周期等配置。

## 目录结构

```text
firmware/stm32u5_app/          STM32U5 主控固件，包含应用层、服务层和驱动层
firmware/stm32wba_ble_bridge/  BLE 协处理器桥接协议示例
host_pc/                       Python 上位机展示与调试工具
docs/                          通信协议、移植说明、比赛提交说明和硬件映射表
sample_data/                   上位机离线演示样例数据
tools/                         发布压缩包打包脚本
```

## 快速运行上位机

在仓库根目录打开 PowerShell，依次运行以下命令。后续 BLE 命令也在 `host_pc` 下执行。

```powershell
Set-Location .\host_pc
python -m tsukiwatch_pc.app --demo
```

`--demo` 模式不需要真实硬件，会自动生成心率、血氧、运动状态、电源状态、安全认证、缓存同步和屏幕预览数据。

如果后续连接真实 BLE 样机，可安装 `bleak` 后运行：

```powershell
pip install bleak
python -m tsukiwatch_pc.app --ble
```

## 固件移植方式

1. 使用 STM32CubeMX 生成 STM32U575 / STM32U595 HAL 工程。
2. 将 `firmware/stm32u5_app` 下的 `App`、`Drivers`、`Services` 目录复制到 Cube 工程。
3. 在 Cube 工程中启用 I2C、SPI、USART、GPIO EXTI、RTC/TIM 和低功耗相关配置。
4. 根据实物连线修改 `App/Inc/tsuki_config.h` 中的总线句柄、引脚和器件地址。
5. 在 `main.c` 初始化 HAL 后调用 `TsukiApp_Init()`，主循环中周期调用 `TsukiApp_Task()`。

## 上位机功能

上位机采用彩色仪表盘界面，包含：

- 心率、血氧、运动状态和信号质量卡片。
- 实时趋势曲线。
- 电池电量、VBUS、充电状态和低功耗入口。
- STSAFE、NFC、EEPROM、LCD、触摸和 BLE 自检矩阵。
- 板载屏 UI 预览。
- BLE / 串口协议数据解析和日志显示。

## 交付说明

`tools/package_release.ps1` 用于生成比赛提交压缩包。如果电脑安装了 WinRAR 或 7-Zip，会优先生成 `.rar`；否则生成 `.zip` 作为替代。

当前已经生成的 RAR 压缩包位置：

```text
C:\Users\SuYanPei\Desktop\嵌入式芯片设计大赛\release_packages\TsukiWatch_Competition_Code_20260706_152647.rar
```

## GitHub 仓库地址

```text
https://github.com/ABei-Su/TsukiWatch_Competition_Code
```

## 注意事项

本代码包定位为比赛工程源码与样机调试基础。MAX3010x 心率 / 血氧算法为趋势展示级实现，不作为医疗诊断算法。若后续需要医疗级精度，应加入完整 PPG 滤波、峰值检测、运动伪迹抑制和标定流程。
