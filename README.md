# AimAssistScale 0.1.0

**候选包 / NOT_TESTED · Candidate build / NOT_TESTED**

👉 用法与注意事项 / Usage & notes: [docs/USAGE.md](docs/USAGE.md)

## 中文

AimAssistScale 给 PC 版泰坦陨落 2 的枪械手柄辅助增加 0–100% 滑条，默认 50%。它调整开镜拉枪、持续减速和独立旋转跟踪。100% 执行原版计算，0% 清除三个已识别的枪械辅助输出。近战辅助保持原样。

需要支持 PluginId001 / PluginCallbacks001 的 NSCN 1.18，以及指定版本的 client.dll。游戏内用 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**。北服使用 Northstar.Client 的 Mod Settings。官服客户端如有兼容 Mod Settings（例如 ModSettings 2.2.1），同样显示滑条。没有该菜单时，打开控制台输入 **aimassist_strength_pct 50**，把 50 换成需要的值。改值即时生效，控制台值可随玩家 profile 保存。

包内有 plugins/AimAssistScale.dll 和 mods/AimAssistScale。手动测试时分别放入所选 NSCN profile 的同级 plugins 和 mods 目录，也可让支持原生插件的 Thunderstore 管理器处理完整包。R2Vanilla 和 R2Northstar 是两个 profile。该包未安装，也未在官服或北服实测。官服还需用支持插件的 NSCN -vanilla 启动方式。

客户端 DLL 校验失败时不会应用 detour。看插件目录的 AimAssistScale.log。退出游戏后移走这两个包组件即可卸载，已应用的补丁不会热卸载。项目目录运行 build.bat 和 test.bat 可用本机 MSVC 重新构建和跑离线测试。

## English

AimAssistScale adds a 0–100% slider for gun controller assist in Titanfall 2 on PC. It defaults to 50% and scales ADS pull, slowdown and rotational tracking. At 100%, the original instructions drive the calculations. At 0%, the three identified gun assist outputs are suppressed. Melee is unchanged.

Requires NSCN 1.18 with PluginId001 and PluginCallbacks001 plus the supported client.dll build. Open **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**. Northstar.Client supplies Mod Settings on Northstar. A compatible Mod Settings provider such as 2.2.1 supplies the slider on a vanilla profile. Without a provider, type **aimassist_strength_pct 50** in the console and substitute the desired percentage. Changes apply while the game is running and are archived to the player profile.

The package contains plugins/AimAssistScale.dll and mods/AimAssistScale. For manual testing, mirror those paths under your selected NSCN profile, or use a Thunderstore manager that supports native plugins. R2Vanilla and R2Northstar use separate profiles. Official play requires an NSCN -vanilla setup that loads plugins. Neither launch mode has been tested in-game.

The plugin logs build and hook checks to AimAssistScale.log beside its DLL. Close the game before removing either component. Run build.bat and test.bat in the source project to build and test with the local MSVC toolchain.

## 文档 / Docs

- **[docs/USAGE.md](docs/USAGE.md)：用法与注意事项（安装、调节、日志、卸载）/ usage & notes.**
- [docs/AIM_ASSIST_VARIABLES.md](docs/AIM_ASSIST_VARIABLES.md)：辅瞄变量手册（Claude × Codex 静态分析合并稿，NOT_TESTED）/ aim-assist variable reference from static analysis.
- 早期调研 / earlier notes: https://github.com/ht1580/titanfall2-aim-assist-notes
- 设计与制作：Codex 主导，Claude 审核 / built by Codex, reviewed by Claude.
