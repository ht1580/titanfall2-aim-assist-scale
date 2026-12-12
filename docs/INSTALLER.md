# Windows 自动安装 / Windows installer

AimAssistScale 0.3.4 是正式版。安装器和 ZIP 使用同一发布版本。菜单和游戏内手柄效果待实测。

## 中文

### 准备

- 找到 **Titanfall 2 的游戏根目录**。从 Steam 库右键游戏 → 管理 → 浏览本地文件。正确目录里有 Titanfall2.exe。
- 从发布页下载 **AimAssistScale-Installer.exe** 和 **AimAssistScale-0.3.4.zip**，把两份文件放到游戏根目录。ZIP 保持完整。 [下载](https://github.com/ht1580/titanfall2-aim-assist-scale/releases/tag/v0.3.4)
- 先配置好 Northstar 加载器并退出游戏。各加载器的版本、启动方式和菜单依赖见 [加载器总览](LOADERS.md)。

### 自动安装

1. 双击安装器并确认 Windows UAC。此 EXE 为未签名候选工具。可在下载前查看发布页的 SHA-256 和仓库源码。
2. 工具读取当前 Windows 用户的 Steam 本地配置。它优先使用活跃或最近登录的 Steam 账号，并读取 Titanfall 2（应用 ID 1237970）的启动项。发现 -northstar 时，优先使用 -profile 指定的目录，省略 -profile 时使用 R2Northstar。
3. 确认或选择实际启动用的 profile。EA 启动、其他账号、外部脚本覆盖启动项等情况下，以实际加载器的 profile 为准。UAC 若使用另一名 Windows 管理员的账号，Steam 读取结果可能属于该管理员，需手动选择。
4. 核对屏幕显示的核心路径、文件版本、指令接口标识及两处安装路径。工具优先检查 profile 顶层的 Northstar.dll，其次检查游戏根目录。已收录的 NSEN、Ion、NSCN 发布核心可按哈希显示明确版本，VanillaPlus 使用 NSEN 宿主。文件资源版本为 DEV 或空白时，哈希和接口标识更有参考价值。接口匹配说明 DLL 具备所需接口标识，游戏内能否加载仍要以日志确认。
5. 确认目标后输入 **Y**。工具核对该版本 ZIP 和游戏 client.dll 的 SHA-256，将 DLL 放入对应 profile 的 plugins 目录，并将伴随 Mod 放入同一 profile 的 mods 目录。旧的同名安装会先保存在该 profile 的 AimAssistScale-backups 中。Steam 启动项、加载器、现有 Mod 启用清单和 CFG 保持原样。

### 安装后验证

- 如果原来禁用了 AimAssistScale，启动游戏后在 Mods 里启用它。强度可在 `aimassist_menu` 调，或者在控制台输入 <code>aimassist_strength_pct 0</code>。范围 0–100，默认 50。
- 检查 DLL 旁的 AimAssistScale.log。0.3.4 成功安装五处修改后会打印 <code>installed all five gun aim-assist detours</code>。DLL 实际应用 0% 会打印 <code>applied 0% gun aim-assist strength</code>。Northstar 主日志出现滑条注册，只确认脚本 Mod 已加载。
- 0% 会去掉开镜拉枪、目标减速和旋转跟踪，同时保留扫过目标时的正常满杆转向加速。建议用手柄、同一把枪和同一目标对比 0 / 50 / 100%，并分别观察开镜和满杆扫过目标。近战辅助独立于本滑条。

### 排错、卸载与回退

- **ZIP 校验失败**：从同一发布页重新下载两份附件。安装器与 ZIP 的哈希绑定。
- **核心没有插件接口标记**：确认选中了正确的 profile，参考加载器指南。使用旧 initializePlugin 接口的 NSCN 1.12.6 / 1.16.10 无法加载此 DLL。
- **检测到 packages 里的旧副本**：退出游戏，将该 AimAssistScale 包目录移到 packages 外，再运行安装器。也可以继续采用旧的整包安装方式，按相应加载器指南手动更新。
- **设置显示 0 仍有辅瞄**：把 AimAssistScale.log、加载器版本、profile 和复测动作一起发回。优先核对是否出现实际应用 0% 的日志。
- **卸载**：退出游戏后移走对应 profile 的 plugins/AimAssistScale.dll 与 mods/AimAssistScale。**回退**：从安装器打印的备份目录恢复原 DLL 和 Mod 到各自的位置。

## English

1. From the same release, download **AimAssistScale-Installer.exe** and **AimAssistScale-0.3.4.zip**. Put both files next to Titanfall2.exe and leave the ZIP intact. Close the game and NorthstarLauncher. [Download](https://github.com/ht1580/titanfall2-aim-assist-scale/releases/tag/v0.3.4)
2. Open the unsigned installer and accept the Windows UAC prompt. It reads Steam's local Titanfall 2 launch options and suggests the profile indicated by -profile or the R2Northstar default. If you use EA, launch through a wrapper, switch Windows users at the UAC prompt, or use a different profile from the suggestion, choose the profile that actually launches.
3. Review the selected Northstar.dll, its file version and SHA-256, and the two destination paths. The tool checks for the v3 interface markers, verifies the shipped ZIP and game client hash, then installs both components after you type **Y**. Previous loose copies are backed up under the selected profile's AimAssistScale-backups. If an existing packaged copy is found, move it outside packages or update it manually using the loader guide.
4. Enable the companion mod in the Mods menu if it was previously disabled. Query or set the value with <code>aimassist_strength_pct</code>, for example <code>aimassist_strength_pct 0</code>. In AimAssistScale.log beside the DLL, look for <code>installed all five gun aim-assist detours</code> and <code>applied 0% gun aim-assist strength</code>.
5. Compare 0 / 50 / 100% with a controller. At 0%, a target no longer suppresses normal full-stick acceleration. For troubleshooting, provide AimAssistScale.log, launcher version, profile and reproduction steps. Close the game before uninstalling or restoring the prior files from the backup path shown by the installer.

For manual installation, supported versions and launch flags, see the [usage guide](USAGE.md) and the [four loader guides](LOADERS.md). Installer and native plugin verification is offline.

### Build the installer

Run <code>installer/build.ps1 -Archive PATH_TO_RELEASE_ZIP -Output PATH_TO_INSTALLER_EXE</code> from PowerShell on Windows with .NET Framework 4.5 or newer. The build embeds the archive SHA-256 and runs the installer tests against an isolated fixture. The optional <code>-TestDirectory</code> parameter selects the parent directory for that fixture.
