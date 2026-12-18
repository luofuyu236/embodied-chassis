# NOTICE / 第三方组件与来源说明

本仓库中的原创部分（对控制板固件的修改、ESP32-S3 控制桥、调试脚本、文档、补丁说明）
以 MIT 许可证发布，版权归 luofuyu236（见 `LICENSE`）。

## 上游项目

| 组件 | 来源 | 许可证 | 在仓库中的位置 |
| --- | --- | --- | --- |
| vision-follow-car-mcu 0.1.1（控制板固件，已修改） | GitHub `DaliangAuto/vision-follow-car-mcu` | MIT，Copyright (c) 2026 DaliangAuto | `firmware/vision-follow-car-mcu-main/`（保留原始 `LICENSE`） |
| DlaBoard_B（控制板硬件） | GitHub `DaliangAuto/DlaBoard_B` | MIT，Copyright (c) 2026 DaliangAuto | 未复制文件，仅作硬件参考；许可证见 `THIRD_PARTY_LICENSES/` |
| STM32F4xx HAL Driver | STMicroelectronics | BSD-3-Clause | `firmware/.../Drivers/STM32F4xx_HAL_Driver/`（保留原 `LICENSE.txt`） |
| CMSIS / CMSIS Device STM32F4xx | ARM / STMicroelectronics | Apache-2.0 / BSD-3-Clause | `firmware/.../Drivers/CMSIS/`（保留原 `LICENSE.txt`） |

`firmware/vision-follow-car-mcu-main/` 是对上游 0.1.1 公开源码的修改版本，
修改内容与原因见 `firmware/vision-follow-car-mcu-main/` 内源码注释及 `patches/firmware_changes.diff`。
按 MIT 许可要求，上游版权与许可声明保留在该目录的 `LICENSE` 中。

## 未包含在本仓库中的内容

以下内容**没有**随本仓库分发，请勿从本仓库获取：

- DlaAiStudio 官方 0.1.17 固件（`DlaBoard_B.bin/.hex/.elf`，闭源、专有）；
- DlaAiStudio 软件、手册与任何原厂文档/PDF；
- `vision-follow-car-jetson`（RDK X5 上位机视觉跟随程序）、`vision-follow-car-training`
  （训练代码）与 FOC_Double_C 驱动板固件：上游仓库未附带开源许可证，本仓库仅以说明文档
  形式记录我们自己的配置与修改思路（`patches/x5_changes.md`），不复制其源码；
- 训练好的模型权重（`models/*.pth`）、数据集、个人简历等私人文件。

## 说明

`DaliangAuto/DlaBoard_B` 与 `DaliangAuto/vision-follow-car-mcu` 的许可证文本副本在
`THIRD_PARTY_LICENSES/` 下，仅用于满足署名与许可证保留要求；本项目与 DaliangAuto 无隶属关系。
