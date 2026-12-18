# 调试脚本（PC → X5 调试串口）

这些脚本在 **Windows PC** 上运行（需要 `pip install pyserial`），通过 USB-TTL 模块
连接 RDK X5 的调试串口（脚本里写死为 `COM4`，按实际修改），向 X5 的 shell 发送命令。
它们用于不改动上位机程序的前提下查看状态、启动/重启服务、直接发 0x10 测试帧。

## 使用前

1. 把脚本里的 `COM4` 改成 PC 上 X5 调试串口对应的端口号；
2. 把 `<X5_USER>`、`<X5_PASSWORD>` 替换为 X5 的登录用户名/密码（RDK X5 默认 `sunrise` / `sunrise`）；
3. 脚本内硬编码的 `/dev/ttyUSB0`、`/dev/ttyUSB1` 是当时控制板 USB2 / 驱动板 CH340 的端口号，
   不同插拔顺序可能变化，先运行 `x5_port_state.py` 确认。

> 注意：这些脚本是调试过程的快照，部分脚本会用 `Ctrl-C` 终止 X5 上前台运行的测试脚本。
> 正式行驶请用 `systemctl` 管理 `follow.service`，不要在服务运行时再发 0x10 测试帧。

## 脚本列表

| 脚本 | 作用 |
| --- | --- |
| `x5_state_1703.py` | 查看 X5 状态：tty 设备、`/dev/video*`、lsusb、follow.service 状态 |
| `x5_start_now.py` | 启动 `follow.service` 并等待、输出状态 |
| `x5_restart_now.py` | 重启 `follow.service` 并输出状态与日志 |
| `x5_now_check.py` | 检查服务状态与该 PID 的最近日志 |
| `x5_port_state.py` | 检查 `/dev/ttyDLA`、ttyUSB udev 路径与配置里的串口号 |
| `x5_ctrl_read.py` | 在 X5 上读控制板 ASCII 口：`ver` / `tlm` / `WHY?` / `ST?` |
| `x5_drv_help.py` | 在 X5 上读驱动板 CLI：`help` / `drive` / `why` / `stat` |
| `x5_probe_dla.py` | 探测控制板串口空闲输出与 `tlm` 响应 |
| `x5_steer_thr2.py` | 不启动服务，从 X5 直接发 0x10 测试帧：转向 +200/-200、油门 120‰ 交替 |
| `x5_only_thr.py` | 不启动服务，从 X5 直接发 0x10 测试帧：仅油门 200‰ |

## 0x10 帧格式（参考）

来自 `firmware/vision-follow-car-mcu-main/Core/Src/` 中的串口协议实现：

```text
AA 55 | ver(1) | type(2) | seq(2) | ts(4) | speed(4) | steer(2) | throttle(2) | brake(1) | gear(1) | flags(1) | res(1) | crc16(2)
```

多字节小端；`steer` 单位 0.1°，`throttle` 单位 ‰（0–1000）；`type=0x10` 为跟随控制帧；
`crc16` 为 CRC16-MODBUS（覆盖 `ver` 到 `res`）。
