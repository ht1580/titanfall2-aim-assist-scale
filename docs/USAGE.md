# 使用与排错 / Usage and troubleshooting

**正式版 / Official release**。新菜单与对局手感待实机验证。

## 安装

关闭游戏。将 0.3.7 ZIP 中的插件和伴随 mod 安装到同一个 profile。升级时留一份生效版本，避免散装目录和整包目录同时加载。参考 [四种加载器的说明](LOADERS.md) 或使用 [Windows 安装器](INSTALLER.md)。

## 启动、保存与核验

0.3.7 在控制台命令返回后关闭控制台，再等一帧检查菜单。若这期间出现弹窗或切换界面，程序会取消本次跳转。等界面稳定后再执行一次 aimassist_menu。若日志仍显示 0.3.5，请检查实际启动的配置目录。不要只换 DLL。

启动时逐项合并。已经生效的非默认控制台值优先，仍为默认值的字段沿用已有 JSON。引擎无法区分显式输入的默认值和未改动的默认值。要指定默认值（如模式 0 或总体 50），请在插件初始化完成后输入。更新不会自动把之前保存的 50 改成 100。

在主菜单加载完成后逐行输入以下命令，后两行用于回读。正常退出重启后再次查询。

~~~text
aimassist_mode 0
aimassist_strength_pct 100
aimassist_mode
aimassist_strength_pct
~~~

在 DLL 同目录检查 AimAssistScale.log。按时间和进程号找到本次启动的记录。startup live、startup disk 和 startup merged 分别表示启动时的游戏值、保存值和合并后的值。live changed 记录后续变动，JSON saved 表示成功写入。未改变时不会重复写盘。effective 行显示实际使用的四项倍率，1 表示原版强度。安装调整逻辑前可能先出现 original，需看同一进程的最后一行 effective。unavailable 代表安装未成功，原版效果仍生效。倍率不是 AA Meter 的跟随估计。

At startup, each non-default live field wins over the saved value. For a value equal to its default, set it again after initialization. The last effective line for the current process shows the four applied multipliers. A value of 1 keeps stock strength. Look for JSON saved after a change. If the active menu changes during console dismissal, retry once the screen is stable.

## 设置

输入 `aimassist_menu` 打开菜单。默认使用英文，右上角 **ZH / 中文** 和 **English** 切换本次 UI 会话的语言。如果中文缺字，可点击同一位置返回英文。选择 **总体 / General** 或 **分项 / Detail**，蓝色下划线标记当前选择。模式立即切换。填写百分比后点击 **应用并保存 / Apply & Save**，再用游戏底部的返回按钮退出。

保存只提交当前模式可见的输入框。另一组已保存的数值保留。切换前先应用要保留的编辑。**两组清零 / Zero both modes** 会立即清空两组强度并切回总体。游戏也接受下列控制台变量。只输入变量名可读取当前值。

| 设置 | 命令 | 效果 |
|---|---|---|
| 模式 | `aimassist_mode 0` 或 `aimassist_mode 1` | General 使用总体值。Detail 使用其余四个强度值。 |
| 总体 | `aimassist_strength_pct 50` | General 下统一缩放四项。 |
| 减速 | `aimassist_friction_pct 50` | 减少有效目标附近的摇杆转角。 |
| 旋转跟踪 | `aimassist_rotation_pct 50` | 按目标运动给镜头添加转角。 |
| 开镜拉动 | `aimassist_ads_pct 50` | 调整进入 ADS 过程中的镜头拉动。 |
| 满杆抑制 | `aimassist_turn_suppression_pct 50` | 调整有目标时被压掉的额外满杆转向加速。0 保留普通满杆加速，100 采用原版有目标时的抑制。 |
| 清零 | `aimassist_reset` | 所有强度设为 0，模式回到 General。 |

正式版所有强度都在 0–100%。两组数值各自保留。修改后自动写入 DLL 同目录的 `AimAssistScale.settings.json`，下次启动时加载。已有旧版 .settings 时会自动导入；若 JSON 已存在，优先读取 JSON。游戏的目标筛选、距离、角度和空间衰减仍按原版规则。近战辅助走原版路径。

`aimassist_strength_pct 60` 表示以本作原版效果为基准的 60%。如果原版在某一刻的减速增益是 0.65，设 60 后增益为 0.79，实际减速为 21%。0.2.3 在所有非零倍率下保留了完整的满杆抑制。0.3.0 在有效目标出现时按所选比例压低原版加速输出。[辅瞄系数研究](AIM_ASSIST_COEFFICIENTS.md)

## 测量手柄辅瞄

[AA Meter 下载与详细用法](https://github.com/ht1580/titanfall2-aim-assist-meter#readme) 提供独立记录脚本和离线分析程序。将记录器和独立日志插件放入当前配置目录，使用手柄正常完成一局，将新日志拖到 AA-Meter.exe。比较时请使用同样的装备、目标和瞄准状态。

## Troubleshooting

- Choose **General** or **Detail**. The cyan underline shows the current mode. Switch languages in the top right. Save before switching if you want to retain your edits. **Zero both modes** immediately clears both sets. Use the stock back footer to exit.
- If opening the menu crashes on an older installation, update both the UI script and the menu resource in the active profile. Check for duplicate copies.
- For optional controller measurements, see the separate [AA Meter guide](https://github.com/ht1580/titanfall2-aim-assist-meter#readme).

- Use `aimassist_menu` to open settings and **Apply & Save** to write your numeric edits. General sets all four effects together. Detail keeps them independent.
- A value of 100% uses the stock path for that effect. Full-stick suppression at 0% lets the ordinary acceleration ramp run near a selected target. Target selection and falloff follow the stock path.
- Check `AimAssistScale.log` beside the DLL after launch. A working installation with a non-stock setting prints `installed all five gun aim-assist detours`. A failed build hash or instruction validation leaves the stock path in use.
- If the command is unknown, check the companion mod and plugin under the profile you launched. Supported client SHA-256 is `002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc`.
- Close the game before removing the DLL and companion mod. A package install can be removed by moving its package directory out of the profile.
