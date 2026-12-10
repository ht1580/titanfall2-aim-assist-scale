# Ion · R2Ion v1.31.15 Patch 1

**候选包 / NOT_TESTED** · Candidate build, verified offline.

## 中文

1. 确认使用 [Ion v1.31.15 Patch 1](https://github.com/r2ion/Ion/releases/tag/v1.31.15_1)。关闭游戏。将候选 ZIP 解压为 <code>&lt;游戏目录&gt;/R2Northstar/packages/ht1580-AimAssistScale-0.2.0/</code>，该目录内应直接看到 <code>plugins/</code> 和 <code>mods/</code>。在 Mods 中启用 AimAssistScale。Ion 仍扫描旧的 profile <code>plugins/</code> 和 <code>mods/</code>，已有拆开放置的 0.1.0 时先移走旧副本。
2. Steam/EA 两种服务器都可使用同一组参数 <code>-northstar -profile=R2Northstar</code>。官服在主菜单选择原版多人匹配，北服从 Ion 的 Server Browser 进入。Ion 的连接路径会切换兼容模式，无需追加 <code>-vanilla</code>。

安装包自带的 Northstar.Client 提供 Mod Settings。日志在 <code>R2Northstar/packages/ht1580-AimAssistScale-0.2.0/plugins/</code>。卸载时退出游戏，移走整个 AimAssistScale 包目录。 通过 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** 设置，或在控制台输入 <code>aimassist_strength_pct 50</code>。只输入变量名可查询。范围 0–100，默认 50，运行时可调。

以低于 100% 的值检查 DLL 同目录的 <code>AimAssistScale.log</code>。应先见 <code>initialized</code>，再见 <code>validated client SHA-256 and installed all three gun aim-assist detours</code>。若看到 <code>SHA-256 check failed</code>、<code>live instruction bytes did not match</code> 或 <code>VEngineCvar007 unavailable</code>，插件保持原版强度。首次选择低于 100% 会做一次磁盘校验。切回 100% 恢复原版计算，当前进程内的跳转保留到退出。卸载时关闭游戏并移走 AimAssistScale 的 DLL 和 mod 目录。

## English

1. Confirm your [Ion v1.31.15 Patch 1 installation](https://github.com/r2ion/Ion/releases/tag/v1.31.15_1). Close the game. Unpack the candidate ZIP into <code>&lt;game&gt;/R2Northstar/packages/ht1580-AimAssistScale-0.2.0/</code> with <code>plugins/</code> and <code>mods/</code> directly inside it. Enable AimAssistScale in Mods. Ion can also scan loose <code>plugins/</code> and <code>mods/</code> directories. Remove any previous loose copy of 0.1.0 when upgrading.
2. Both modes can use Steam/EA launch options <code>-northstar -profile=R2Northstar</code>. Select original multiplayer matchmaking for official servers or use Ion's Server Browser for community servers. Ion switches compatibility modes as you connect, so omit <code>-vanilla</code>.

The bundled Northstar.Client supplies Mod Settings. The log is under <code>R2Northstar/packages/ht1580-AimAssistScale-0.2.0/plugins/</code>. Close the game and remove the whole AimAssistScale package directory to uninstall. Set **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**, or enter <code>aimassist_strength_pct 50</code> in the console. Query with the variable name alone. The live setting ranges from 0 to 100 and defaults to 50.

With a value below 100%, check <code>AimAssistScale.log</code> beside the DLL. Look for <code>initialized</code> followed by <code>validated client SHA-256 and installed all three gun aim-assist detours</code>. If you see <code>SHA-256 check failed</code>, <code>live instruction bytes did not match</code> or <code>VEngineCvar007 unavailable</code>, stock strength is retained. The first setting below 100% triggers a one-time disk check. Returning to 100% restores stock calculations, and installed jumps remain until exit. To uninstall, close the game and remove the AimAssistScale DLL and mod directory.

[使用与排错 / Usage and troubleshooting](../USAGE.md) · [加载器总览 / Loader overview](../LOADERS.md)
