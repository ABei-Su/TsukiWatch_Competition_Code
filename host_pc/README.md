# TsukiWatch PC Upper-Computer

Run demo mode without hardware:

```powershell
python -m tsukiwatch_pc.app --demo
```

Run BLE mode after installing `bleak`:

```powershell
pip install -r requirements.txt
python -m tsukiwatch_pc.app --ble
```

The program shows connection state, battery, security/NFC state, real-time heart rate, SpO2, motion status, a simple trend chart, OLED preview text and command buttons.

## 界面增强

当前版本是彩色仪表盘布局，包含大号体征卡片、实时趋势曲线、设备能量环、电源/屏幕状态、自检矩阵、板载屏预览、快捷控制和通信日志。

