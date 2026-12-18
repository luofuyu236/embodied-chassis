# ESP32-S3 控制板屏幕桥

最小版本：ESP32-S3 通过 UART1 接控制板 **CN35（USART2，DGUS/VGUS，9600 8N1）**，用来切
FOLLOW / MANUAL；TFT 和 BLE 暂不参与。

## 功能

- 上电 1 秒后默认发 **FOLLOW**；
- 外接按钮（GPIO12 ↔ GND，内部上拉）：短按 FOLLOW / MANUAL 切换；
- 长按 **> 1.2 秒**：发 **D 挡 + 高速档**（为后续行驶准备）；
- 串口日志会打印 `sent FOLLOW` / `sent MANUAL` / `sent GEAR D + SPEED HIGH`。
- ESP32 自带的 BOOT（GPIO0）只用于烧录，不参与运行，避免上电按住进下载模式。

## 按钮

```text
ESP32 GPIO12  ---- 按钮 ----  GND
```

内部上拉，按下为低。按钮不需要外部电阻；软件已做 40 ms 消抖。


## 接线

```text
ESP32-S3 GPIO17 (TX)  -> 控制板 CN35 RX
ESP32-S3 GPIO18 (RX)  <- 控制板 CN35 TX
ESP32-S3 GND          -> 控制板 CN35 GND
不要接 CN35 的 5V；ESP32 用 USB 供电
```

CN35：5V / GND / TX / RX，**9600 8N1**，3.3V 电平。TX/RX 必须交叉。

## 编译/烧录

本机 ESP-IDF：`<ESP-IDF v5.5.x 安装路径>`，目标 `esp32s3`。

在 ESP-IDF 终端里：

```bash
cd /d esp32_control_bridge
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

或直接运行：

```text
flash.bat COMx
```

`COMx` 是 ESP32-S3 开发板的 USB 串口（不是控制板的 COM4）。

## 验证

1. 控制板 USB1 接电脑，COM4 发：
   ```text
   tlm
   ```
   看 `veh mode=` 是否变成 FOLLOW；
2. 按 BOOT 短按，再 `tlm`，模式应在 FOLLOW/MANUAL 间切换；
3. 切到 FOLLOW 后，控制板 `steer` 行应 `en=1` 左右，`tgt` 跟 0x10 走；
4. 再用 `steer_host.py` 从控制板 USB2 发 0x10，先 ±10°。

## 实测注意（2026-12-12）

- 屏幕帧必须带 DGUS 的“字数”字节：
  `A5 5A 06 83 <ADDR_HI> <ADDR_LO> 01 <DATA_HI> <DATA_LO>`。
  少这个 `01`（LEN=5）控制板解析器会直接丢弃，模式不会变。
- **FOLLOW 必须在 `0x10` 跟随帧已经持续发送时进入。** 若先切 FOLLOW、没有 `0x10`，
  控制板会置 `link_latch`，`steer en=0`，表现为转向不动或只动一点点。
  清锁存：控制板断电重启，或按手册重新拨一次档（U7）。
- 整车使能闭合（`ven=1`）时，屏幕 D 挡会被固件忽略。需要挂 D 时先断开 CN22 使能，
  用屏幕/ESP32 发 D 挡，再闭合使能；或直接用 U7 实体档位开关。
- USB1 与 USB2 物理间距小，普通 USB-C 线可能不能同时插。调试时一次只插一个，
  或用细头/弯头线。

## 后续 BLE 控制小车（建议路线）

Phase 1 为了编译快，`sdkconfig.defaults` 里关了 Wi-Fi/BT。加 BLE 时把：

```text
CONFIG_BT_ENABLED=n
```

改成 `y`，使用 NimBLE。

**不要**让 ESP32 直接发 0x210——控制板是唯一 0x210 发送方。推荐：

- ESP32 输出 50 Hz RC PWM 到控制板 H2 的 **RC1（转向）/ RC2（油门）/ RC4（刹车/急停）**；
- 控制板 `param set rc_source 0`（PWM 模式），模式切 **REMOTE**；
- BLE 手机命令 → ESP32 PWM → 控制板 REMOTE → 0x210/0x230。

这样蓝牙控制不跟 CAN 抢发送权，也不用 USB host/CH340。
