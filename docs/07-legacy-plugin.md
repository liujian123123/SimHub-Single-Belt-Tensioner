# 免费版 SimHub“紧张电机”插件：单轴试验固件

`firmware/LegacyBeltTensionner` 是根据 [SimHub 官方 Legacy 固件](https://www.simhubdash.com/diy-belt-tensionner/)改造的单电机版本。**2026-12-11 已通过 Arduino Nano 旧引导程序目标编译、上传回读校验、Mac 直连空载寻零、`M1 2048` / `M1 0` 约 9°往返，以及 Windows 上 Legacy 插件连接和自动寻零；尚未确认游戏刹车遥测的 M1 正负号。**已实测正常的 Motion v19 固件保留在 `firmware/BeltTensionner`；两种固件不能互换插件使用。

## 与当前装置匹配的设置

- Nano D9 → DM556 PUL−，D3 → DIR−，A1 → 49E/OH49E 信号；PUL+、DIR+ → Nano 5V。D2 在源码中保留，但本机未接 ENA。
- DM556 设为 800 电机脉冲/转；减速比 15:1，5000 脉冲对应输出轴约 150°。实际拉带距离取决于机械结构。
- 逆时针为本机拉紧方向。霍尔磁铁正对的位置设为 0，启动寻零成功后**保持放松**，不会按原版双电机程序移动到行程中点。
- Legacy 串口为 19200 baud，文本命令 `M1 <有符号整数>`、`M1 speed <脉冲/秒>`；只响应 M1，忽略 M2。默认正数表示拉紧，负数和 0 表示放松。速度上限 24000 pulse/s。
- 上电后先以 200 pulse/s 离开霍尔约 60°，反向找到霍尔磁场峰值，再回到峰值归零。找不到峰值、磁场在初始离开后仍有效或回峰值不稳定时，固件停止发脉冲并报告错误。空闲 65 秒后返回零位。

## 切换与烧录

1. 退出 SimHub；肩带不挂人体，确认摇臂一圈内不会碰到机架、线材；**关闭 DM556 的 24 V**。
2. Nano USB 接烧录电脑，选择 Arduino Nano / ATmega328P (Old Bootloader)。
3. 烧录 `firmware/LegacyBeltTensionner/LegacyBeltTensionner.ino`。CLI 命令：

   ```sh
   arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328old firmware/LegacyBeltTensionner
   arduino-cli upload --fqbn arduino:avr:nano:cpu=atmega328old -p <串口> firmware/LegacyBeltTensionner
   ```

4. **Legacy 固件在 Nano 启动时立即寻零。**烧录完先拔掉 Nano USB；保持无人靠近摇臂，先让驱动器 24 V 上电，再接入 Nano USB 使固件从头启动。驱动器无电时让 Nano 跑寻零，会使内部位置与实轴不一致，且可能进入错误停机。
5. 空载核对它先逆时针离开约 60°、再顺时针回到磁铁正对霍尔，停在放松位。确认无红灯、异响、擦碰后，才打开 SimHub。

## SimHub 设置

1. 在 SimHub `添加/移除插件`（或设置菜单）启用左侧 **紧张电机 / Belt tensioner (Legacy)**，停用 **Motion** 的张紧器输出。两者不要同时占用 Nano 串口。
2. 在“紧张电机”页选择 Nano 的 COM 口、启用设备。版本不同，菜单名称可能略有变化。
3. 首次仅空载、低幅度测试。手动串口测试可发送 `M1 2048`（目标约 312 脉冲，即输出轴约 9°），然后 `M1 0` 回放松位；使用串口助手时先退出 SimHub。正负号和 SimHub 的刹车遥测方向需在实机上核对。
4. 如果 SimHub 刹车时没有拉紧，或加速时反而拉紧，先停止测试；检查 Legacy 插件的方向/效果设置，再依据日志将源码中的 `stepper1_pullCommandSign` 改为 `-1` 并重新空载验证。不要通过连接人体试方向。

原版 Legacy 程序针对两电机、正负双向效果设计；本版将负方向固定为放松，**不提供原版的左右独立转弯效果**。它尚未经过 SimHub 串口连接和游戏遥测实测；Mac 直连空载往返通过也不代表可佩戴使用。
