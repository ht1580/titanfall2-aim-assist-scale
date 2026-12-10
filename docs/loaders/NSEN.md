# NSEN · Upstream Northstar v1.31.16

**候选包 / NOT_TESTED** · Candidate build, verified offline.

## 中文

1. 从 [Northstar v1.31.16 发布页](https://github.com/R2Northstar/Northstar/releases/tag/v1.31.16) 确认已装国际版。退出游戏。默认 profile 是 <code>R2Northstar</code>。把候选 ZIP 的 <code>plugins/AimAssistScale.dll</code> 和 <code>mods/AimAssistScale/</code> 复制到该 profile 下的同名目录，在 Mods 菜单启用 AimAssistScale。
2. 北服用 Steam/EA 参数 <code>-northstar -profile=R2Northstar</code>，从 Server Browser 进入。官服用 <code>-northstar -vanilla -profile=R2Northstar</code>，在 Mods 菜单停用被标为与原版模式不兼容的 mod。使用 <code>NorthstarLauncher.exe</code> 时保留相同的 profile 和模式参数。避免使用 <code>-noplugins</code>。
3. 使用自定义 profile 时，先确认它加载 v1.31.16 同版核心。标准发布的核心位于 <code>R2Northstar/Northstar.dll</code>。当前代理找所选 profile 内的核心，找不到才回退游戏根目录。把 AimAssistScale 两个组件放在实际选中的 profile。

北服 Mod Settings 随 Northstar.Client 提供。官服如果当前菜单没有该入口，使用控制台。也可按 [VanillaPlus 指南](VanillaPlus.md) 使用单独的官服 profile。 通过 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** 设置，或在控制台输入 <code>aimassist_strength_pct 50</code>。只输入变量名可查询。范围 0–100，默认 50，运行时可调。

以低于 100% 的值检查 DLL 同目录的 <code>AimAssistScale.log</code>。应先见 <code>initialized</code>，再见 <code>validated client SHA-256 and installed all three gun aim-assist detours</code>。若看到 <code>SHA-256 check failed</code>、<code>live instruction bytes did not match</code> 或 <code>VEngineCvar007 unavailable</code>，插件保持原版强度。首次选择低于 100% 会做一次磁盘校验。切回 100% 恢复原版计算，当前进程内的跳转保留到退出。卸载时关闭游戏并移走 AimAssistScale 的 DLL 和 mod 目录。

## English

1. Confirm your [Northstar v1.31.16 installation](https://github.com/R2Northstar/Northstar/releases/tag/v1.31.16). Close the game. In the default <code>R2Northstar</code> profile, copy <code>plugins/AimAssistScale.dll</code> and <code>mods/AimAssistScale/</code> from the candidate ZIP into the corresponding folders and enable AimAssistScale in Mods.
2. For community servers, launch Steam/EA with <code>-northstar -profile=R2Northstar</code> and use Server Browser. For official matchmaking, use <code>-northstar -vanilla -profile=R2Northstar</code> and disable mods flagged as incompatible with vanilla mode. If launching through <code>NorthstarLauncher.exe</code>, use the same profile and mode arguments. Leave <code>-noplugins</code> out.
3. For a custom profile, confirm it resolves the same core build. The release ships its core in <code>R2Northstar/Northstar.dll</code>. The proxy looks in the selected profile and falls back to the game root. Place both AimAssistScale components under the selected profile.

Northstar.Client supplies Mod Settings on community servers. Use the console if the menu is unavailable in vanilla mode. The [VanillaPlus guide](VanillaPlus.md) covers a separate official-server profile. Set **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**, or enter <code>aimassist_strength_pct 50</code> in the console. Query with the variable name alone. The live setting ranges from 0 to 100 and defaults to 50.

With a value below 100%, check <code>AimAssistScale.log</code> beside the DLL. Look for <code>initialized</code> followed by <code>validated client SHA-256 and installed all three gun aim-assist detours</code>. If you see <code>SHA-256 check failed</code>, <code>live instruction bytes did not match</code> or <code>VEngineCvar007 unavailable</code>, stock strength is retained. The first setting below 100% triggers a one-time disk check. Returning to 100% restores stock calculations, and installed jumps remain until exit. To uninstall, close the game and remove the AimAssistScale DLL and mod directory.

[使用与排错 / Usage and troubleshooting](../USAGE.md) · [加载器总览 / Loader overview](../LOADERS.md)
