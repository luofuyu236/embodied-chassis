# RDK X5 上位机（视觉跟随）改动说明

上游 `vision-follow-car-jetson` **未附带开源许可证**，本仓库不复制其源码。
这里只记录我们对本机已安装版本所做的逻辑修改与参数配置，供复现与审阅。

## 1. main.py：模型加载期间维持心跳

- 问题：服务启动时加载 PyTorch 模型约 10 s，期间不向控制板发送 `TYPE=0x10` 帧，
  控制板判定上位机心跳超时（`HOST_STALE`），无法进入/保持 FOLLOW。
- 改动：模型加载期间由后台线程以 20 Hz 持续发送 `0x10` 帧
  （`steer=0, throttle=0, brake=1, gear=D`），加载完成后交给主循环。
- 注意：控制板进入 FOLLOW 后只发送一次 `TYPE=0x02`（FOLLOW_READY）帧，
  而 `main.py` 启动时会等待 `MODE_FOLLOW`（由 0x02 置位）。
  因此**只重启服务、而不让控制板重新进入 FOLLOW 时，服务会卡在等待 0x02**。
  临时绕过：复位 ESP32-S3 桥（它会先发 MANUAL 再发 FOLLOW，使控制板重新进入 FOLLOW）。
  计划中的固件改动（上电默认 FOLLOW + 周期重发 0x02）见根目录 README「已知问题」，本仓库固件尚未包含。

## 2. 后处理（inference.py）新增参数

以下参数都加在 `config/autodrive.yaml` 的 `postprocess` 段，由 `inference.py` 读取。

### 2.1 演示模式（地面演示用，忽略刹车概率）

参数：

- `demo_drive_on_target`（bool，默认 false）
- `demo_min_throttle`（float，默认 0.18）

逻辑（当 `demo_drive_on_target` 为真时）：

- 若 `target_valid_prob >= target_valid_threshold`：
  `brake = 0`，清空 `brake_state` / `brake_on_count` / `brake_off_count`，
  `throttle = clamp(max(throttle, demo_min_throttle), 0, max_throttle)`
- 否则：`brake = 1`，`throttle = 0`

风险提示：看到目标后油门会持续输出（至少 `demo_min_throttle`，最多 `max_throttle`），
直到目标丢失、服务停止、ESP32 切 MANUAL 或 CN22 急停。演示时请低速并保持急停可达。
我们的实车静摩擦约在 30% 油门（~900 mA，驱动板 `imax_ma=3000`）时仍无法起步，
最终演示使用 `demo_min_throttle: 0.85`、`max_throttle: 0.85`。

### 2.2 正式版最小起步油门

参数：`min_drive_throttle`（float，默认 0.0）

逻辑：非 demo 模式下，当 `target_valid_prob >= target_valid_threshold` 且 `brake < 0.5` 时：

```text
throttle = clamp(max(throttle, min_drive_throttle), 0, max_throttle)
```

原因：模型原始油门输出只有 0.038–0.075，无法克服静摩擦，车不动。

## 3. 采用的参数（`config/autodrive.yaml` 的 `postprocess` 段）

| 参数 | 演示版（已验证：架空/地面可行走） | 正式版（已准备，待实车验证） |
| --- | --- | --- |
| `demo_drive_on_target` | `true` | `false` |
| `demo_min_throttle` | `0.85` | — |
| `min_drive_throttle` | — | `0.85` |
| `max_throttle` | `0.85` | `0.85` |
| `target_valid_threshold` | `0.45` | `0.40` |
| `brake_on_threshold` | `0.90` | `0.98` |
| `brake_off_threshold` | `0.65` | `0.90` |
| `brake_off_frames` | `3` | `2` |

调整意图：

- `target_valid_threshold` 0.45 → 0.40：模型更容易判定目标有效；
- `brake_on_threshold` 0.90 → 0.98：减少目标可见时的误刹车；
- `brake_off_threshold` 0.65 → 0.90：一旦判定不刹车就尽快松开；
- `brake_off_frames` 3 → 2：缩短松刹车延迟；
- `min_drive_throttle` 0.85：给出能克服静摩擦的起步油门下限。

## 4. 串口 / 设备经验

- `/dev/ttyDLA` 的 udev 规则匹配任意 CH340，插多个 USB 串口时会指向错误设备；
  用 `ls -l /dev/ttyDLA /dev/ttyUSB*` 与控制板 USB2 的实际端口核对。
- 服务运行中不要同时从别处轮询驱动板 ASCII 口（会干扰 0x210 周期发送，导致车抽搐）。
- 相机为 `/dev/video0`（32e6:9211）；不要在 `follow.service` 占用相机时抓图。
- 在本机 OpenCV 上设置 `CAP_PROP_BUFFERSIZE=1` 会导致取流失败，已移除该设置。
