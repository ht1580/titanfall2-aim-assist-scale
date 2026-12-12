# 使用与排错 / Usage and troubleshooting

**正式版 / Official release**。新菜单与对局手感待实机验证。

## 安装

关闭游戏。将 0.3.6 ZIP 中的插件和伴随 mod 安装到同一个 profile。升级时留一份生效版本，避免散装目录和整包目录同时加载。参考 [四种加载器的说明](LOADERS.md) 或使用 [Windows 安装器](INSTALLER.md)。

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

[AA Meter 下载与详细用法](https://github.com/ht1580/titanfall2-aim-assist-meter#readme) 提供独立记录脚本和离线分析程序。先把记录脚本装到实际使用的 profile。进入允许测试的多人地图后输入 `aam_start`，关闭控制台，松开右杆并横移。输入 `aam_stop`，等 Saved 后将本局 nslog 拖到 AA-Meter.exe。普通历史日志缺少测量数据。报告给出观测估计，原版记作 0.6 是约定换算。

## Troubleshooting

- Choose **General** or **Detail**. The cyan underline shows the current mode. Switch languages in the top right. Save before switching if you want to retain your edits. **Zero both modes** immediately clears both sets. Use the stock back footer to exit.
- If opening the menu crashes on an older installation, update both the UI script and the menu resource in the active profile. Check for duplicate copies.
- For optional controller measurements, see the separate [AA Meter guide](https://github.com/ht1580/titanfall2-aim-assist-meter#readme).

- Use `aimassist_menu` to open settings and **Apply & Save** to write your numeric edits. General sets all four effects together. Detail keeps them independent.
- A value of 100% uses the stock path for that effect. Full-stick suppression at 0% lets the ordinary acceleration ramp run near a selected target. Target selection and falloff follow the stock path.
- Check `AimAssistScale.log` beside the DLL after launch. A working installation with a non-stock setting prints `installed all five gun aim-assist detours`. A failed build hash or instruction validation leaves the stock path in use.
- If the command is unknown, check the companion mod and plugin under the profile you launched. Supported client SHA-256 is `002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc`.
- Close the game before removing the DLL and companion mod. A package install can be removed by moving its package directory out of the profile.
