# SimHub 单电机安全带张紧器

Arduino Nano + DM556 + 15:1 减速步进电机的单电机原型，使用线性霍尔传感器寻零，通过 SimHub Motion 的 **Single belt tensioner / Center belt** 控制。

本仓库整理了已在当前装置上恢复正常的 **v19 固件**、打印模型及安装调试记录。空载寻零、SimHub 手动滑块和一次游戏体验已由制作者试用；其他打印结构的实物承载、长时间运行和电气安全验证尚未完成。请按各目录标注的验证状态使用。

## 从哪里开始

1. [硬件、接线与上电顺序](docs/01-hardware-and-wiring.md)
2. [打印件选择与装配](docs/02-printing-and-assembly.md)
3. [Nano 固件烧录](docs/03-firmware.md)
4. [SimHub 设置与首次空载测试](docs/04-simhub.md)
5. [故障排查](docs/05-troubleshooting.md)
6. [验证状态与使用边界](docs/06-validation.md)
7. [第三方来源与授权说明](THIRD_PARTY.md)

若想使用不需额外 Motion 许可的 SimHub 旧版“紧张电机”插件，另见[单轴 Legacy 试验固件与切换说明](docs/07-legacy-plugin.md)。该版本已通过 Mac 直连空载寻零和小角度往返，尚待 SimHub 游戏遥测验证；不替换默认 v19。

## 目录

| 路径 | 内容 |
| --- | --- |
| [`firmware/BeltTensionner`](firmware/BeltTensionner) | 当前可工作的单轴 v19 Arduino 源码；包含其原有 FastAccelStepper 源码副本 |
| [`firmware/LegacyBeltTensionner`](firmware/LegacyBeltTensionner) | 适配旧版“紧张电机”插件的单轴试验固件；与 Motion v19 协议不同 |
| [`hardware/original-style-v09`](hardware/original-style-v09) | 基于 SimHub 原版结构修改的圆管主体、摇臂等；与一体托座二选一 |
| [`hardware/integrated-base-v03`](hardware/integrated-base-v03) | 一体托座和可调霍尔座；另一种下部机构方案 |
| [`hardware/upper-roller-prototype-v01`](hardware/upper-roller-prototype-v01) | 独立上部滚轮空载装配样件 |
| [`hardware/seat-clamp-prototype-v01`](hardware/seat-clamp-prototype-v01) | 座椅夹板加滚轮空载试装样件 |
| [`hardware/enclosure-v07`](hardware/enclosure-v07) | 电源、驱动器、Nano 共盒的照片估算试装模型及参数化脚本 |

## 当前装置的关键参数

- Arduino Nano（ATmega328P，旧引导程序），DM556，24 V 开关电源，15:1 减速步进电机。
- DM556 细分按 **800 电机脉冲/转**；固件工作行程为 5000 脉冲，对应减速箱输出轴约 150°。实际机械行程和拉带量由摇臂几何决定。
- Nano：D9 脉冲、D3 方向、A1 霍尔；D2 是源码中的使能引脚，当前接线未接 DM556 ENA。
- 当前实机从输出轴端看，逆时针为拉紧；霍尔磁铁正对处为放松零点。重新装配后须重新空载核对。
- 固件上限为 24,000 脉冲/秒、80,000 脉冲/秒²；SimHub 下发的速度与加速度也会影响实际动作。

> **机械与用电边界：** 此装置会拉动人体附近的肩带，盒内有 220 V 市电。3D 打印件和面包板均不能替代承力连接、端子防护、接地和急停。首次制作应仅做无人佩戴的空载试验；涉及人体负载的结构与控制需要独立完成强度、失效释放、温升和电气安全验证。

## 来源

项目从 [SimHub 官方 DIY Belt tensioner](https://www.simhubdash.com/diy-belt-tensionner/) 的固件和机械方案改造而来，非 SimHub 官方项目。第三方文件及许可范围见 [THIRD_PARTY.md](THIRD_PARTY.md)。SimHub 软件和 Motion 授权不包含在本仓库。
