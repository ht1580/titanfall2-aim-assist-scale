# AimAssistScale 0.3.7

**正式版 · 游戏内效果待验证 / Official release · In-game verification pending**

AimAssistScale 为 PC 版《泰坦陨落 2》提供手柄枪械辅瞄设置。输入 `aimassist_menu` 打开独立菜单。General 使用一个总体倍率，Detail 可分别调整减速、旋转跟踪、开镜拉动和满杆转向抑制。正式版强度上限为 100%，默认总体倍率为 50%。[用法与排错](docs/USAGE.md)

同一个 x64 DLL 面向 v3 插件接口。安装前请按 [加载器总览](docs/LOADERS.md) 核对 NSEN、VanillaPlus、Ion 或 NSCN 的目录与启动方式。[Windows 自动安装](docs/INSTALLER.md)

0.3.7 分帧关闭控制台和打开菜单，切换前检查当前界面。升级时同步替换 DLL、脚本和菜单资源。启动时已经生效的非默认值优先于旧 JSON。用 DLL 旁的 AimAssistScale.log 核对保存结果和生效倍率。点右上角 **ZH / 中文** 切换语言。蓝色下划线标记当前模式。只保存当前显示的强度，**两组清零** 会清除两个模式的强度。

[AA Meter 手柄辅瞄测量工具与用法](https://github.com/ht1580/titanfall2-aim-assist-meter#readme) 可单独下载，用于对照测量。

## English

AimAssistScale provides live gun-controller aim-assist settings for Titanfall 2 on PC. Open the standalone menu with `aimassist_menu`. General uses one overall percentage. Detail exposes slowdown, rotational tracking, ADS pull, and full-stick turn suppression separately. The official release accepts 0–100%, with General set to 50% by default. [Usage and troubleshooting](docs/USAGE.md)

At startup, non-default live values take precedence over saved JSON for each field. Check AimAssistScale.log next to the DLL for effective multipliers and save events. Update the DLL, menu and script together.

Use **ZH / 中文** or **English** to change the menu language. The cyan underline marks the active mode. Apply saves only the visible strengths. **Zero both modes** clears both sets. Update the script and the menu resource together.

The x64 plugin uses the Northstar v3 ABI. Follow the [loader overview](docs/LOADERS.md) to pick installation instructions for NSEN, VanillaPlus, Ion, or NSCN. [Windows installer](docs/INSTALLER.md)

## Build and research

Use `build.bat` with Windows x64 MSVC and MASM. Set `VCVARS64` or allow the script to discover Visual Studio. [Aim-assist variables](docs/AIM_ASSIST_VARIABLES.md) · [Coefficient analysis](docs/AIM_ASSIST_COEFFICIENTS.md)
