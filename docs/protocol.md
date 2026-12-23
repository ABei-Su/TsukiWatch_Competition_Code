# TsukiWatch BLE/串口通信协议

协议用于 STM32U5 主控、BLE 协处理器与上位机之间传递状态、传感数据、OLED预览和控制命令。为了便于比赛调试，帧格式固定、字段小端序，并带 CRC16。

## 帧格式

| 字段 | 长度 | 说明 |
|---|---:|---|
| magic | 2 | 固定 `0x54 0x57`，即 `TW` |
| version | 1 | 当前为 `0x01` |
| type | 1 | 数据类型 |
| seq | 2 | 递增序号，小端 |
| length | 2 | payload 长度，小端 |
| payload | N | 载荷 |
| crc16 | 2 | 对 magic 到 payload 的 CRC-16/CCITT-FALSE |

上位机仅在收到完整且 CRC 正确的帧后判断类型。未知类型整帧跳过，继续解析下一帧。载荷中的 TW 标记不会被当成独立命令。上位机载荷上限为 220 字节。

## 类型

| type | 名称 | 方向 |
|---:|---|---|
| `0x01` | 设备状态包 | 设备到上位机 |
| `0x02` | 实时传感数据包 | 设备到上位机 |
| `0x03` | 历史缓存数据包 | 设备到上位机 |
| `0x04` | OLED预览包 | 设备到上位机 |
| `0x05` | 安全认证结果 | 设备到上位机 |
| `0x10` | 控制命令 | 上位机到设备 |
| `0x11` | 参数配置 | 上位机到设备 |
| `0x12` | Hello/测试包 | 双向 |
| `0x7F` | 错误包 | 双向 |

## 实时传感数据 payload

```text
uint32 timestamp_ms
int16  heart_rate_bpm_x10
int16  spo2_x10
int16  acc_x_mg
int16  acc_y_mg
int16  acc_z_mg
uint8  motion_state
uint8  quality
uint16 flags
```

`heart_rate_bpm_x10=723` 表示 72.3 bpm，`spo2_x10=982` 表示 98.2%。`motion_state`：0静止、1轻微活动、2步行、3运动、4抬腕、5跌落/异常。

## 控制命令 payload

```text
uint8 command
uint8 value
uint16 arg
```

| command | 说明 |
|---:|---|
| 1 | 开始采样 |
| 2 | 停止采样 |
| 3 | 请求设备状态 |
| 4 | 请求缓存同步 |
| 5 | 清空缓存 |
| 6 | 请求STSAFE认证 |
| 7 | 更新OLED预览文本 |
| 8 | 进入低功耗演示模式 |

