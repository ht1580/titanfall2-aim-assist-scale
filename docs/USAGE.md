# 用法与排错 / Usage and troubleshooting

[自动安装说明 / Windows installer](INSTALLER.md)

**候选包 / NOT_TESTED** · Verified offline only.

## 中文

### 安装与启动

1. 从 [加载器总览](LOADERS.md) 选择 [NSEN](loaders/NSEN.md)、[VanillaPlus](loaders/VanillaPlus.md)、[Ion](loaders/Ion.md) 或 [NSCN](loaders/NSCN.md)。
2. 游戏关闭时将 0.2.3 ZIP 的 DLL 和伴随 mod 放到同一个 profile，按对应指南启用。升级时移走同一 profile 中的旧版本，避免拆开放置与 packages 重复。
3. 需要 SHA-256 为 <code>002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc</code> 的 client.dll。启动时检查插件 DLL 同目录的 <code>AimAssistScale.log</code>。

### 调节

使用 **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)**，或在控制台输入 <code>aimassist_strength_pct 30</code>。只输入变量名可查询。范围 0–100%，默认 50，游戏中可修改。在已验证的原版引擎上，插件初始化后会为控制台变量启用 0–100 原生限幅并纠正已有越界值。<code>AimAssistScale.log</code> 中的 <code>enforced native ConVar range 0-100</code> 确认这一层已启用。伴随 mod 请求将该值写入玩家配置。菜单缺失时检查当前 profile 是否有对应的 UI 提供方。

100% 走原版计算，50% 把开镜拉枪理想累计比例、减速量和旋转跟踪增量减半，0% 去掉这三个枪械辅助输出，并阻止目标检测压掉满杆转向加速。日志中的 <code>applied 0% gun aim-assist strength</code> 确认 DLL 已应用 0%。近战辅助保持原样。开镜比例基于固定距离、静止靶和完整开镜过程。游戏的入圈门槛、目标筛选和 playlist 规则仍适用。 [辅瞄变量手册](AIM_ASSIST_VARIABLES.md)

### 排错与卸载

- 缺少初始化日志时，核对启动 profile、核心 ABI 和插件所在目录，再确认启动参数未禁用插件。
- 控制台提示未知变量时，核对同一 profile 的伴随 mod 是否启用。低于 100% 时应见 <code>validated client SHA-256 and installed all four gun aim-assist detours</code>。
- 校验失败会记录原因并保持 100%。回报问题时附加载器版本、启动参数和日志。
- 首次启用低于 100% 时会校验磁盘文件，可能短暂停顿。切回 100% 恢复原版计算。关闭游戏后移除 DLL 和 mod 即可卸载，Ion 若用整包方式则移除对应包目录。

## English

### Install and launch

1. Pick [NSEN](loaders/NSEN.md), [VanillaPlus](loaders/VanillaPlus.md), [Ion](loaders/Ion.md) or [NSCN](loaders/NSCN.md) from the [loader overview](LOADERS.md).
2. Close the game and place both components of the 0.2.3 ZIP in the same profile. Follow that guide to enable and launch it. When upgrading, remove the previous copy from the same profile, including any loose copy when moving to packages.
3. The supported client.dll SHA-256 is <code>002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc</code>. Check <code>AimAssistScale.log</code> beside the DLL after launch.

### Adjust

Use **Mod Settings → AimAssistScale → Controller → Gun aim assist (%)** or enter <code>aimassist_strength_pct 30</code> in the console. Enter the variable name alone to query the value. Live range is 0–100%, default 50. On the verified retail engine, the native ConVar clamps writes after plugin initialization and the plugin normalizes saved out-of-range values. Look for <code>enforced native ConVar range 0-100</code> in the plugin log. The companion mod marks the value for archival in the player profile. If the menu is missing, check the UI provider for that profile.

100% uses stock calculations. 50% halves ideal cumulative ADS pull, the slowdown amount and the added tracking angle. 0% removes the three gun assist outputs and prevents target detection from suppressing full-stick turn acceleration. The <code>applied 0% gun aim-assist strength</code> log entry confirms the DLL applied 0%. Melee remains unchanged. The ADS ratio assumes a fixed distance, a static target and a full ADS transition. Game entry thresholds, target eligibility and playlist limits still apply. [Aim-assist variables](AIM_ASSIST_VARIABLES.md)

### Troubleshoot and uninstall

- If the initialization log is missing, check the selected profile, core ABI, plugin directory and any arguments that disable plugins.
- If the console reports an unknown variable, check that the companion mod is enabled in the same profile. Below 100%, look for <code>validated client SHA-256 and installed all four gun aim-assist detours</code>.
- A failed build or byte check is logged and retains 100%. Include the loader version, launch options and log in a problem report.
- The first setting below 100% can cause a brief hitch during the disk check. Returning to 100% restores stock calculations. Close the game and remove the DLL and mod to uninstall, or remove the entire AimAssistScale package directory if installed as a package.
