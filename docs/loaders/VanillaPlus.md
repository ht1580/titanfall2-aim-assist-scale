# VanillaPlus 2.5.1 · Upstream Northstar

**候选包 / NOT_TESTED** · Candidate build, verified offline.

## 中文

1. 按 [VanillaPlus 2.5.1 发布页](https://thunderstore.io/c/northstar/p/NachosChipeados/VanillaPlus/) 准备 <code>R2Titanfall/packages/NachosChipeados-VanillaPlus-2.5.1/mods/NP.VanillaPlus</code>。确认该 profile 能找到同版 NSEN v1.31.16 核心。若标准发行的核心只在 <code>R2Northstar/Northstar.dll</code>，为 VanillaPlus profile 放置同一发行版的 <code>R2Titanfall/Northstar.dll</code>。保留现有核心的备份。
2. 游戏关闭时，把 <code>plugins/AimAssistScale.dll</code> 和 <code>mods/AimAssistScale/</code> 放在 <code>R2Titanfall</code> 下相应的独立目录。确认 Mods 菜单启用了 VanillaPlus 和 AimAssistScale。
3. 官服使用 Steam/EA 参数 <code>-northstar -vanilla -profile=R2Titanfall</code>。北服另选 <code>-northstar -profile=R2Northstar</code>，在这个 profile 单独放一份 AimAssistScale，详见 [NSEN](NSEN.md)。

VanillaPlus 自带适用于此模式的 Mod Settings，可直接使用滑条。若菜单没出现，用控制台并核对 VanillaPlus 的启用状态。 通过 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** 设置，或在控制台输入 <code>aimassist_strength_pct 50</code>。只输入变量名可查询。范围 0–100，默认 50，运行时可调。

以低于 100% 的值检查 DLL 同目录的 <code>AimAssistScale.log</code>。应先见 <code>initialized</code>，再见 <code>validated client SHA-256 and installed all three gun aim-assist detours</code>。若看到 <code>SHA-256 check failed</code>、<code>live instruction bytes did not match</code> 或 <code>VEngineCvar007 unavailable</code>，插件保持原版强度。首次选择低于 100% 会做一次磁盘校验。切回 100% 恢复原版计算，当前进程内的跳转保留到退出。卸载时关闭游戏并移走 AimAssistScale 的 DLL 和 mod 目录。

## English

1. Follow the [VanillaPlus 2.5.1 package instructions](https://thunderstore.io/c/northstar/p/NachosChipeados/VanillaPlus/) for <code>R2Titanfall/packages/NachosChipeados-VanillaPlus-2.5.1/mods/NP.VanillaPlus</code>. Make sure the profile resolves the matching NSEN v1.31.16 core. If that release's core is only in <code>R2Northstar/Northstar.dll</code>, place the same release's core at <code>R2Titanfall/Northstar.dll</code>. Back up any existing profile core first.
2. With the game closed, copy <code>plugins/AimAssistScale.dll</code> and <code>mods/AimAssistScale/</code> into their own directories under <code>R2Titanfall</code>. Enable VanillaPlus and AimAssistScale in Mods.
3. For official matchmaking, set Steam/EA launch options to <code>-northstar -vanilla -profile=R2Titanfall</code>. For community servers, use <code>-northstar -profile=R2Northstar</code> and place a separate copy of AimAssistScale under that profile. See [NSEN](NSEN.md).

VanillaPlus supplies its own Mod Settings for this mode. Use the console if the menu does not appear and check that VanillaPlus is enabled. Set **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**, or enter <code>aimassist_strength_pct 50</code> in the console. Query with the variable name alone. The live setting ranges from 0 to 100 and defaults to 50.

With a value below 100%, check <code>AimAssistScale.log</code> beside the DLL. Look for <code>initialized</code> followed by <code>validated client SHA-256 and installed all three gun aim-assist detours</code>. If you see <code>SHA-256 check failed</code>, <code>live instruction bytes did not match</code> or <code>VEngineCvar007 unavailable</code>, stock strength is retained. The first setting below 100% triggers a one-time disk check. Returning to 100% restores stock calculations, and installed jumps remain until exit. To uninstall, close the game and remove the AimAssistScale DLL and mod directory.

[使用与排错 / Usage and troubleshooting](../USAGE.md) · [加载器总览 / Loader overview](../LOADERS.md)
