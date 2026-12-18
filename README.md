# 具身智能底盘（可载人四轮 · 视觉跟随）— 控制板固件改造与调试套件

物联网工程学生项目：基于 DaliangAuto 教育底盘硬件，改造控制板固件使其
适配 DlaSteer-100K 转向与 FOC_Double_C 双路驱动，并配合 RDK X5 上位机做视觉跟随。

本仓库**只包含我们自己的改造与调试内容**，以及按 MIT 许可可再分发的控制板公开固件源码。
原厂闭源 0.1.17 固件、DlaAiStudio 软件与文档、上位机视觉跟随程序源码、模型权重和数据集
均**不在此仓库中**，详见 `NOTICE.md`。

## 硬件组成

| 部件 | 型号 / 说明 |
| --- | --- |
| 控制板 | DaliangAuto DlaBoard_B（STM32F407VETX），USB1=ASCII CLI，USB2=UART5 二进制上位机帧 |
| 转向 | DlaSteer-100K，CAN `0x230` 指令 / `0x231` 状态 |
| 后驱 | FOC_Double_C 双路 FOC 驱动板，CAN `0x210` 驱动请求 / `0x211`、`0x212` 状态 |
| 上位机 | RDK X5（Ubuntu 22.04），USB 相机（32e6:9211），运行视觉跟随服务 `follow.service` |
| 控制桥 | ESP32-S3，UART 接控制板 CN35，模拟屏幕 DGUS 帧切 FOLLOW / MANUAL |
| 总线 | CAN 1 Mbps；控制板与驱动板 CAN 互联；上位机串口直连控制板 USB2 |

## 仓库结构

```text
embodied-chassis-public/
├─ README.md
├─ LICENSE                      # MIT（本项目原创部分，luofuyu236）
├─ NOTICE.md                    # 上游署名、许可证与未包含内容说明
├─ THIRD_PARTY_LICENSES/        # 上游 MIT / ST HAL / CMSIS 许可证副本
├─ firmware/
│  └─ vision-follow-car-mcu-main/   # 控制板固件 0.1.1（MIT 上游 + 我们的修改，含原始 LICENSE）
├─ patches/
│  ├─ firmware_changes.diff     # 对固件源码的完整 diff
│  └─ x5_changes.md             # RDK X5 侧逻辑与参数改动说明（不复制无许可证源码）
├─ esp32_control_bridge/        # ESP32-S3 控制桥（ESP-IDF 5.5，NimBLE/Wi-Fi 关闭的最小版本）
├─ scripts/                     # PC → X5 调试串口脚本（已脱敏）
└─ docs/                        # 项目总结、问题解决手册、错误总表、全过程记录
```

## 控制板固件改动（基于 `vision-follow-car-mcu` 0.1.1）

完整 diff 见 `patches/firmware_changes.diff`，摘要：

1. **FOLLOW 固定 D 挡**：进入 FOLLOW 后忽略实体档位开关/屏幕解码，`current_gear = SCREEN_KEY_GEAR_D`
   （0.1.17 官方固件会按油门符号生成 0x210 挡位字节，静止时发 N 挡，无法起步）。
2. **驱动板换挡互锁处理**：FOLLOW 下强制 `foc_gear_proto = 1`；挡位变化时先补发一帧
   零油门的新挡位帧，再发正常油门帧，避免驱动板 `gearblk=1`。
3. **DlaSteer 协议适配**：重写 `servo_can.c` 为 DlaSteer-100K 的 `0x230/0x231` 协议
   （0.1.1 原始代码是旧 `0x64` 节点伺服协议，前轮无反应）。
4. **转向单位换算**：FOLLOW/AUTO 下 `steer_01`（0.1°）换算为千分比
   `steer_01 * 1000 / MAX_STEER_01`，限幅 ±1000；AUTO 转向反馈从 `0x231` 位置千分比换算。
5. **链接帧周期**：伺服链接/`0x230` 周期从 50 ms 缩短到 20 ms。

已验证结果（空载架空）：控制板 `mode=3 gear=1 (D)`、`0x210` 帧 `01 01`；
驱动板 `drive=1 armed=1 gear=3 gearblk=0 armwhy=0`；后轮转动；前轮 ±20° 转向正常；
固件 Release 构建 57,836 字节、读回校验 0 差异。

## 构建与烧录（固件）

依赖：ARM GNU Toolchain（`arm-none-eabi-gcc`，本项目使用 13.3.1）、GNU make、Python 3、
以及固件内 `scripts/build.sh` 需要的 sh。原生成 Makefile 由 STM32CubeIDE 导出，路径已调整为相对路径。

```sh
# 在 firmware/vision-follow-car-mcu-main 下
set DLA_TOOLCHAIN_BIN=<arm-none-eabi-gcc 所在 bin 目录>
set DLA_MAKE_BIN=<make 所在 bin 目录>
DLA_CONFIG=Release sh scripts/build.sh
```

- 若工具链报 `-fcyclomatic-complexity` 不支持：从 `Debug/` 与 `Release/` 的 `subdir.mk`
  中删除该编译选项（我们已删除，见 diff 中未列出的构建文件改动）。
- `scripts/build.sh` 会自动调用 `tools/stamp_image.py` 给 `.bin` 头部写入长度与 CRC。
- 烧录：ST-Link + OpenOCD（烧 `.bin`，不要烧 `.elf`，ELF 头会破坏镜像 CRC 校验）：

```text
# openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
# 连接问题：reset_config srst_only srst_nogate connect_assert_srst
# 烧录脚本：
cortex_m reset_config sysresetreq
init
reset halt
flash write_image erase DlaBoard_B.bin 0x08000000 bin
verify_image DlaBoard_B.bin 0x08000000 bin
reset run
shutdown
```

> 官方 0.1.17 固件（闭源）不在本仓库内，如何恢复请参考 `docs/02_问题与解决手册.md`。

## ESP32-S3 控制桥

最小版本：GPIO17/18 接控制板 CN35（9600 8N1），用 DGUS 帧切 FOLLOW（`05 A1 00 02`）/
MANUAL（`05 A1 00 10`），GPIO12 按钮切换；当前默认上电 1 s 后发 MANUAL，再 2 s 后发 FOLLOW
（`TEST_MANUAL_THEN_FOLLOW=1`）。接线、编译与排错见 `esp32_control_bridge/README.md`。

## RDK X5 侧改动

见 `patches/x5_changes.md`：模型加载期间心跳补发、演示模式（`demo_drive_on_target` /
`demo_min_throttle`）、正式版最小起步油门（`min_drive_throttle`）以及参数调整。

## 已知问题 / 后续计划

- **服务重启死锁**：控制板进入 FOLLOW 后只发一次 `0x02` FOLLOW_READY 帧，服务重启后
  `main.py` 等不到 0x02 会一直阻塞。临时办法：复位 ESP32-S3 桥让控制板重新进入 FOLLOW。
  计划中的固件改动（尚未实现、未包含在本仓库固件里）：
  - `Core/Src/dla_cart_app.c` 的 `g_steering_mode` 默认值从 `MODE_MANUAL` 改为 `MODE_FOLLOW`（上电即 FOLLOW）；
  - `Core/Src/dla_cart_loop.inc` 去掉 `if (!follow_ready_sent && ...)` 中的 `!follow_ready_sent`，
    使 0x02 每 100 ms 周期重发（`FOLLOW_READY_RESEND_MS`）。
- 官方 0.1.17 固件的 `link_latch`、0x210 挡位字节按油门符号生成、U7 档位开关接触不良等问题见 `docs/`。
- 前轮转向 ±20° 为软件限幅范围内的空载验证，实车需复核方向与最大转角。
- 模型原始输出刹车偏置大、油门偏小，后续计划重训数据集；当前用后处理阈值与最小油门兜底。
- 计划：蓝牙手柄手动遥控（X5 BlueZ + evdev/pygame 读手柄 → 0x10 帧），尚未实现。

## 安全提示

- 这是可载人车辆：调试时先架空车轮，确认转向方向、挡位与油门方向正确后再落地。
- 驱动板限速 `speed_limit_rpm 300`、`imax_ma 3000`；`road` 模式会清除台架设置并开启自动使能。
- 演示模式看到目标后会持续给油，务必保持急停（CN22）或服务停止手段可达。
- 不要带电插拔 CAN / USB 信号线；USB1 与 USB2 调试时一次只插一个。

## 许可证

- 本项目原创部分：MIT，Copyright (c) 2026 luofuyu236（见 `LICENSE`）。
- `firmware/vision-follow-car-mcu-main/` 上游为 MIT，Copyright (c) 2026 DaliangAuto，保留原 `LICENSE`。
- 第三方组件与许可证全文见 `NOTICE.md` 与 `THIRD_PARTY_LICENSES/`。
