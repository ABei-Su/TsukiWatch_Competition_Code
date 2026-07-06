# TsukiWatch 澶氱淮浣撳緛鐩戞祴绌挎埓缁堢浠ｇ爜鍖?
鏈唬鐮佸寘渚濇嵁 `璁捐鎶ュ憡.docx` 涓庢墍缁欑‖浠跺師鐞嗗浘/PCB鎴浘鏁寸悊锛岄潰鍚戞瘮璧涙彁浜や笌鍚庣画鏍锋満璋冭瘯銆傚伐绋嬮粯璁ゆ寜瀹為檯鍘熺悊鍥句腑鐨勫櫒浠剁粍缁囷細

- 涓绘帶锛歋TM32U575/STM32U5 绯诲垪锛屽吋瀹规姤鍛婁腑鐨?STM32U595 浣庡姛鑰楄璁℃€濊矾銆?- 浣撳緛浼犳劅锛歁AX30102/MAX30101 I2C 鍏夊蹇冪巼琛€姘т紶鎰熷櫒銆?- 濮挎€佷紶鎰燂細LIS2DW12 I2C 涓夎酱浣庡姛鑰楀姞閫熷害璁★紝淇濈暀 BNO085 鎵╁睍浣嶃€?- 钃濈墮锛歋TM32WBA/STM32WB0 BLE 鍗忓鐞嗗櫒锛岄€氳繃涓插彛鎴栬嚜瀹氫箟鏈嶅姟杞彂鏁版嵁銆?- 瀹夊叏锛歋TSAFE-A110 I2C 瀹夊叏鍗曞厓銆?- NFC锛歋T25DV64KC I2C 鍔ㄦ€?NFC Tag銆?- 鐢垫簮锛欱Q25186 鍏呯數绠＄悊锛孡DO 渚涚數杞ㄧ姸鎬佺鐞嗐€?- 浜や簰锛歅A0 鎸夐敭銆丱LED/鏄剧ず杞帓绾块瑙堟暟鎹崗璁€?
## 鐩綍缁撴瀯

```text
firmware/stm32u5_app/          STM32U5涓绘帶鍥轰欢锛岄┍鍔ㄥ眰/鏈嶅姟灞?搴旂敤灞傚垎灞?firmware/stm32wba_ble_bridge/  BLE鍗忓鐞嗘ˉ鎺ュ崗璁ず渚?host_pc/                       Python涓婁綅鏈哄睍绀轰笌璋冭瘯宸ュ叿
docs/                          鏁版嵁鍗忚銆佺Щ妞嶈鏄庛€佹瘮璧涙彁浜よ鏄?sample_data/                   涓婁綅鏈虹绾挎紨绀烘牱渚嬫暟鎹?tools/                         鎵撳寘鑴氭湰
```

## 蹇€熻繍琛屼笂浣嶆満

```powershell
cd .\host_pc
python -m tsukiwatch_pc.app --demo
```

娌℃湁鐪熷疄纭欢鏃朵娇鐢?`--demo`锛岀晫闈細鑷姩鐢熸垚蹇冪巼銆佽姘с€佽繍鍔ㄧ姸鎬併€佺紦瀛樺悓姝ュ拰瀹夊叏鐘舵€佹暟鎹€傝嫢瀹夎 `bleak` 骞朵娇鐢ㄧ湡瀹?BLE锛屽彲杩愯锛?
```powershell
pip install bleak
python -m tsukiwatch_pc.app --ble
```

## 鍥轰欢浣跨敤鏂瑰紡

1. 鐢?STM32CubeMX 鐢熸垚 STM32U575/STM32U595 HAL 宸ョ▼銆?2. 灏?`firmware/stm32u5_app` 涓嬬殑 `App`銆乣Drivers`銆乣Services` 鐩綍澶嶅埗杩?Cube 宸ョ▼銆?3. 鍦?Cube 宸ョ▼涓惎鐢?I2C銆丼PI銆乁SART銆丟PIO EXTI銆丷TC/TIM銆佷綆鍔熻€楅厤缃€?4. 鏍规嵁瀹炵墿杩炵嚎淇敼 `App/Inc/tsuki_config.h` 涓殑鎬荤嚎鍙ユ焺銆佸紩鑴氬拰鍣ㄤ欢鍦板潃銆?5. 鍦?`main.c` 鍒濆鍖?HAL 鍚庤皟鐢?`TsukiApp_Init()`锛屼富寰幆璋冪敤 `TsukiApp_Task()`銆?
## 浜や粯璇存槑

`tools/package_release.ps1` 浼氱敓鎴愬彲鎻愪氦鍘嬬缉鍖呫€傝嫢鏈哄櫒瀹夎 WinRAR 鎴?7-Zip锛屼細浼樺厛鐢熸垚 `.rar`锛涘惁鍒欑敓鎴?`.zip` 浣滀负鏇夸唬銆?

## 本次增强说明

新版增加 ST7789 240x240 SPI 显示屏、电容触摸、PA0按键事件、AT24Cxx设置保存、电源状态、整机诊断、UI页面和扩展BLE命令。硬件到代码对应关系见 docs/hardware_feature_map.md。

