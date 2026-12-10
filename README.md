# AimAssistScale 0.2.3

**候选包 / NOT_TESTED · Candidate build, verified offline**

AimAssistScale 为 PC 版《泰坦陨落 2》增加枪械手柄辅瞄强度滑条，范围 0–100%，默认 50%。它缩放开镜拉枪、持续减速和独立旋转跟踪，近战辅助保持原样。

同一个 x64 DLL 适用于具有 v3 插件接口的 **NSEN v1.31.16、VanillaPlus 2.5.1（由 NSEN 加载）、Ion v1.31.15 Patch 1 和 NSCN v1.18.0**。先按 [加载器总览](docs/LOADERS.md) 选择对应说明，再看 [使用与排错](docs/USAGE.md)。

在 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** 或控制台设置，例如 <code>aimassist_strength_pct 50</code>。启动时首次使用低于 100% 的设定会核对游戏 DLL 和四处指令。确认结果请看插件旁的 <code>AimAssistScale.log</code>。

## English

AimAssistScale adds a 0–100% gun-controller aim-assist slider to Titanfall 2 on PC, defaulting to 50%. It scales ADS pull, target slowdown and independent rotational tracking. Melee assist is unchanged.

One x64 DLL targets the v3 plugin interfaces on **NSEN v1.31.16, VanillaPlus 2.5.1 (hosted by NSEN), Ion v1.31.15 Patch 1 and NSCN v1.18.0**. Pick a configuration in the [loader overview](docs/LOADERS.md), then see the [usage and troubleshooting guide](docs/USAGE.md).

Set **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** or enter a console command such as <code>aimassist_strength_pct 50</code>. The first setting below 100% checks the game DLL and four instruction ranges. See <code>AimAssistScale.log</code> beside the installed DLL.

## 构建与测试 / Build and test

Windows x64, MSVC with MASM and Python 3 for the simulated loader tests. <code>build.bat</code> and <code>test.bat</code> respect <code>VCVARS64</code> or discover the toolchain via vswhere. <code>test/offline.py</code> additionally requires capstone and pefile. [辅瞄变量手册 / Aim-assist variables](docs/AIM_ASSIST_VARIABLES.md) · [辅瞄系数研究 / Aim-assist coefficients](docs/AIM_ASSIST_COEFFICIENTS.md)
