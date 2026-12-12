# AimAssistScale 0.3.5

**正式版 · 游戏内效果待验证 / Official release · In-game verification pending**

AimAssistScale 为 PC 版《泰坦陨落 2》提供手柄枪械辅瞄设置。输入 `aimassist_menu` 打开独立菜单。General 使用一个总体倍率，Detail 可分别调整减速、旋转跟踪、开镜拉动和满杆转向抑制。正式版强度上限为 100%，默认总体倍率为 50%。[用法与排错](docs/USAGE.md)

同一个 x64 DLL 面向 v3 插件接口。安装前请按 [加载器总览](docs/LOADERS.md) 核对 NSEN、VanillaPlus、Ion 或 NSCN 的目录与启动方式。[Windows 自动安装](docs/INSTALLER.md)

升级 0.3.5 时请同步更新伴随 mod。启动时若在 aimassist_scale_settings.nut 看到参数数量错误，请确认当前 profile 加载了新版脚本，并检查有无旧版副本。

## English

AimAssistScale provides live gun-controller aim-assist settings for Titanfall 2 on PC. Open the standalone menu with `aimassist_menu`. General uses one overall percentage. Detail exposes slowdown, rotational tracking, ADS pull, and full-stick turn suppression separately. The official release accepts 0–100%, with General set to 50% by default. [Usage and troubleshooting](docs/USAGE.md)

The x64 plugin uses the Northstar v3 ABI. Follow the [loader overview](docs/LOADERS.md) to pick installation instructions for NSEN, VanillaPlus, Ion, or NSCN. [Windows installer](docs/INSTALLER.md)

## Build and research

Use `build.bat` with Windows x64 MSVC and MASM. Set `VCVARS64` or allow the script to discover Visual Studio. [Aim-assist variables](docs/AIM_ASSIST_VARIABLES.md) · [Coefficient analysis](docs/AIM_ASSIST_COEFFICIENTS.md)
