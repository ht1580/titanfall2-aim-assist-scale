# NSCN · NorthStarCN v1.18.0

**候选包 / NOT_TESTED** · Candidate build, verified offline.

## 中文

1. 对照 [NorthStarCN 官网](https://northstar.cool/) 确认核心为 v1.18.0，且加载的核心支持 <code>PluginId001</code> 和 <code>PluginCallbacks001</code>。退出游戏。在要使用的 profile 下分别复制 <code>plugins/AimAssistScale.dll</code> 和 <code>mods/AimAssistScale/</code> 到同名目录，在 Mods 菜单启用 AimAssistScale。
2. 本机官服 profile 示例 <code>-northstar -vanilla -profile=R2Vanilla</code>。北服示例 <code>-northstar -profile=R2Northstar</code>。如果用 NorthstarLauncher.exe，仍需指定实际 profile 和模式。当前本机代理先找 <code>&lt;profile&gt;/Northstar.dll</code>，再找根目录。使用 R2ProwlerQA 或 R2Replacement 时，先核对它实际选中的核心。
3. 旧 <code>northstar official</code> 1.12.6 及本机 R2Replacement 附带的 1.16.10 都使用 <code>initializePlugin</code>。其历史官服配置使用 <code>-norestrictservercommands</code>，北服保留各自的普通 profile 启动方式。AimAssistScale 0.2.0 在这两份旧核心上不会启动，滑条单独放进去也不会改变枪械辅助。

Northstar.Client 提供北服的 Mod Settings。官服 profile 如已有兼容的 ModSettings 2.2.1，可显示滑条。没有提供方时直接用控制台。 通过 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** 设置，或在控制台输入 <code>aimassist_strength_pct 50</code>。只输入变量名可查询。范围 0–100，默认 50，运行时可调。

以低于 100% 的值检查 DLL 同目录的 <code>AimAssistScale.log</code>。应先见 <code>initialized</code>，再见 <code>validated client SHA-256 and installed all three gun aim-assist detours</code>。若看到 <code>SHA-256 check failed</code>、<code>live instruction bytes did not match</code> 或 <code>VEngineCvar007 unavailable</code>，插件保持原版强度。首次选择低于 100% 会做一次磁盘校验。切回 100% 恢复原版计算，当前进程内的跳转保留到退出。卸载时关闭游戏并移走 AimAssistScale 的 DLL 和 mod 目录。

## English

1. Check the core against [NorthStarCN's site](https://northstar.cool/). Use v1.18.0 with <code>PluginId001</code> and <code>PluginCallbacks001</code>. Close the game. Place <code>plugins/AimAssistScale.dll</code> and <code>mods/AimAssistScale/</code> into the matching directories under the intended profile, then enable AimAssistScale in Mods.
2. For this local official-server setup, use <code>-northstar -vanilla -profile=R2Vanilla</code>. For community servers, use <code>-northstar -profile=R2Northstar</code>. Select the actual profile and mode if using NorthstarLauncher.exe. The checked proxy tries <code>&lt;profile&gt;/Northstar.dll</code> before the root. Check which core that resolves when using R2ProwlerQA or R2Replacement.
3. The local <code>northstar official</code> 1.12.6 and the 1.16.10 binary set stored under R2Replacement use <code>initializePlugin</code>. Their historical official-server configurations use <code>-norestrictservercommands</code>, while standard profiles are used for community servers. These older cores cannot start AimAssistScale 0.2.0. The slider component alone cannot scale gun assist.

Northstar.Client provides Mod Settings for community play. A compatible provider such as ModSettings 2.2.1 can supply the menu on an official-server profile. The console also works without the menu. Set **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**, or enter <code>aimassist_strength_pct 50</code> in the console. Query with the variable name alone. The live setting ranges from 0 to 100 and defaults to 50.

With a value below 100%, check <code>AimAssistScale.log</code> beside the DLL. Look for <code>initialized</code> followed by <code>validated client SHA-256 and installed all three gun aim-assist detours</code>. If you see <code>SHA-256 check failed</code>, <code>live instruction bytes did not match</code> or <code>VEngineCvar007 unavailable</code>, stock strength is retained. The first setting below 100% triggers a one-time disk check. Returning to 100% restores stock calculations, and installed jumps remain until exit. To uninstall, close the game and remove the AimAssistScale DLL and mod directory.

[使用与排错 / Usage and troubleshooting](../USAGE.md) · [加载器总览 / Loader overview](../LOADERS.md)
