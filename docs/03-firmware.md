# 固件编译与烧录

默认固件位于 [`firmware/BeltTensionner`](../firmware/BeltTensionner)。它是以 SimHub DIY Belt tensioner 固件为基础的单电机 v19 版本；`FirmwareVersion` 串口报告仍为兼容 SimHub 的 `2.0`，**不表示仓库版本号为 v2.0**。

## 修改过的关键设置

在 `BeltTensionner.ino` 与 `AxisDriver.h` 中：

| 设置 | 当前值 |
| --- | --- |
| 电机数量 | 1；第二轴关闭 |
| 工作范围 | 5000 电机脉冲，约 150° 输出轴角度（800 pulse/rev、15:1） |
| 引脚 | PUL D9、DIR D3、ENA D2（未接）、霍尔 A1 |
| 霍尔触发 | `abs(ADC − 512)`，阈值 100；寻峰值时另有更高门限 |
| 初次寻零 | 前向 2000 脉冲（约 60°），再反向找磁场并回到峰值 |
| 正常运行速度 | 默认 24,000 pulse/s；SimHub 可下发 100–24,000 pulse/s |
| 正常运行加速度 | 默认 40,000 pulse/s²；SimHub 可下发 100–80,000 pulse/s² |
| 空闲返回/关闭 | 65 秒无活动后返回放松位；ENA 未接，不能当作物理断电 |

## Arduino IDE

1. 安装 Arduino IDE 和 **Arduino AVR Boards**。
2. 打开 `firmware/BeltTensionner/BeltTensionner.ino`。
3. 选择 **Arduino Nano**、处理器 **ATmega328P (Old Bootloader)** 和正确串口。克隆板若使用新引导程序，以实际板子为准。
4. 退出 SimHub 和其他串口工具，关闭 DM556 的 24 V；Nano USB 保持连接。
5. 点击“上传”。上传完成后拔下再接回 USB，确认 SimHub 识别到单轴控制器。

## Arduino CLI

```sh
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328old firmware/BeltTensionner
arduino-cli board list
arduino-cli upload --fqbn arduino:avr:nano:cpu=atmega328old -p <串口> firmware/BeltTensionner
```

Windows 串口示例 `COM4`；macOS 可能是 `/dev/cu.usbserial-...`。**只烧录，不会自动让电机动。**烧录前保证驱动器 24 V 已关闭。上电后的首次动作仍应空载做全行程与霍尔寻零核对。

## 改版记录与已知限制

- v19 是本装置中手动滑块及游戏体验正常的回退版本；不附带历史诊断版和 v20。
- v20 加强了霍尔异常拦截，但在该装置上出现“可寻零、手动滑块不动”的回归，因此不作为默认固件。
- v19 的霍尔异常保护没有完成故障注入验证；松线、磁铁偏移或电机失步时仍可能误判位置。需要独立的机械限位、容易触达的断电/释放方式。
