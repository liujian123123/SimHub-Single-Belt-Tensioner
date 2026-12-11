# 第三方来源与许可边界

## SimHub DIY Belt tensioner

`firmware/BeltTensionner/BeltTensionner.ino`、`AxisDriver.h` 以 [SimHub 官方 DIY Belt tensioner 固件](https://www.simhubdash.com/diy-belt-tensionner/)为基础修改为单轴，并针对本装置调整霍尔寻峰、行程、速度和空闲逻辑。`hardware/original-style-v09` 基于同一官方页面提供的机械结构修改。官方页面明确鼓励改进与分享代码和 3D 零件，但原压缩包没有随附明确的标准许可证文件。请保留来源、修改说明，不要把这些派生文件误标为本仓库独有、可任意重新许可的原创作品。

`firmware/LegacyBeltTensionner` 以同一页面提供的 **Legacy plugin firmware** 为基础改造为单轴，保留其 19200 baud 文本串口协议；其 FastAccelStepper 副本沿用原 Legacy 压缩包版本，并在库目录附上上游 MIT 许可证。该固件在本装置上仍是试验版。

## FastAccelStepper

`firmware/BeltTensionner/src/FastAccelStepper` 是随 SimHub 固件打包的 FastAccelStepper 源码副本。其上游项目是 [gin66/FastAccelStepper](https://github.com/gin66/FastAccelStepper)，上游以 MIT 许可证发布；[许可证文本](firmware/BeltTensionner/src/FastAccelStepper/LICENSE)已附于库目录。具体版本/提交尚未从原压缩包确认，升级该库时应重新编译和空载测试；不要直接假定当前副本与上游最新版一致。

## 本仓库新增文件

`docs/`、根目录说明、`hardware/integrated-base-v03`、`hardware/upper-roller-prototype-v01`、`hardware/seat-clamp-prototype-v01`、`hardware/enclosure-v07` 为本项目整理或新作的资料。本项目的原创部分按根目录 [MIT LICENSE](LICENSE) 分享。对基于 SimHub 资料的修改，该许可证只覆盖本项目自己的改动，原作者权利仍按其公开授权和来源说明保留。

SimHub 软件、Motion 插件、商标及其授权不随本仓库分发。各 PDF 中的厂商规格链接仅用于核对尺寸，厂商资料本身未复制进仓库。
