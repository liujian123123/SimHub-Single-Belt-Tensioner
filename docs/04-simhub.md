# SimHub Motion 配置

本项目使用 **Motion** 插件中的 DIY Belt Tensioner 控制器。记录本机试用时的 SimHub 版本为 9.13.3；新版菜单可能有变化。SimHub 的旧版独立“Belt tensioner / 紧张电机”插件若仍启用，请关掉，避免同时占用同一个串口。软件与授权由用户自行安装；[SimHub 官方页面](https://www.simhubdash.com/simhub-motion-addon/)说明 Motion 可在未购买许可时进行限时会话。

## 首次配置

1. 在 SimHub `Motion → Platform Configuration` 选择 **I don't use a primary platform**。
2. 在 `Optional motion add-ons` 开启 **Add belt tensioner → Single belt tensioner**。
3. 添加/保留 **SimHub DIY Belt Tensioner** 控制器，选择 Nano 的串口；只有一个物理电机时，输出 **#1 = Single belt tensioner: Center belt**，**#2 = Unused actuator**。
4. `Edit axis assignments` 中先保持 Normal direction。当前装置实际逆时针拉紧；若你的装配相反，必须空载核对后再更改方向。
5. 回到 `Your rig → Single belt tensioner → Settings`。本装置曾用 **Default center 20%、Maximum pull 90%** 做空载试用。这是本机记录，不是他人可直接套用的佩戴强度。

SimHub `Motion controllers → SimHub DIY Belt Tensioner → Settings` 中确认控制器 `Connected`，仅有 1 motor。速度和加速度滑块可能向固件下发设定：固件限制为 24,000 pulse/s 和 80,000 pulse/s²。第一次装配从低速度、低拉紧量开始，先看方向和寻零是否稳定。

## 空载调试顺序

1. **肩带不要挂人体。**确认摇臂行程无遮挡，霍尔线不会被转轴卷入，24 V 驱动器绿灯且无红灯。
2. 在 `Edit axis assignments` 用 #1 的 `Test belt pull` / `Test belt release` 验证电机本身可响应；#2 应为 Unused。
3. 在 `Motion → Manual control`，点击 `Enable motion`，确认右上角是 Connected。缓慢移动 **Belt tensioner (%)** 滑块，观察拉紧、放松、回零。首次寻零可能先离开霍尔再返回磁场峰值。
4. 若 `Test belt pull` 能动但手动滑块不动，参见[故障排查](05-troubleshooting.md)。不要通过反复加大行程或速度来掩盖问题。
5. 空载往返、稳定停位和回零确认后，再进入游戏做短时间、低幅度试用。停机先 `Disable motion`，再关闭 24 V。

设置完成后可以导出 SimHub 平台配置供分享，但导出文件可能带本机 COM 口与个人路径，上传前先检查并脱敏。本仓库未附带未经检查的本机配置文件。
