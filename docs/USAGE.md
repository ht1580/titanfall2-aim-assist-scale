# AimAssistScale 用法与注意事项 / Usage & Notes

> **候选包 / NOT_TESTED**：0.1.0 只在游戏外做过静态分析和离线测试，没有实机验证过。
> Candidate build. Verified offline only, not tested in game.

## 中文

### 1. 它做什么
把**枪械手柄辅助瞄准**的强度变成可调滑条：范围 0–100%，默认 50%。设为 s% 时：

| 分项 | 效果 |
|---|---|
| 开镜拉枪（开镜瞬间把准星拉向目标） | 每个距离上拉走的偏差都是原版的 s%。例：远距离 precise 档，原版拉走约 75% 的偏差，50% 时约 37.5% |
| 腰射和持续减速（准星靠近目标时摇杆变慢） | 减速量 × s%（原版最多减速 35%，50% 时最多 17.5%） |
| 旋转跟踪（目标横移时自动补转向） | 追加的转角 × s% |
| 近战吸附 | **不变** |

- **100%** 走原版计算。
- **0%** 时这三项枪械吸附全部消失。
- 键鼠不受影响：辅助瞄准本来就只对手柄生效。

### 2. 运行要求
- **NSCN 1.18**：需要支持 `PluginId001` / `PluginCallbacks001` 的原生插件系统。
- **指定版本的 client.dll**，SHA-256：`002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc`。
  - 版本不同时插件**不会修改任何东西**，只在日志里记录原因（见第 5 节）。
- 官服：用 NSCN 1.18 加 `-vanilla` 参数启动。北服：用对应的 Northstar profile 启动。

### 3. 安装
1. 关闭游戏。
2. 从 [Releases](https://github.com/ht1580/titanfall2-aim-assist-scale/releases) 下载 `AimAssistScale-0.1.0.zip`。
3. 把压缩包里的两部分放进**你正在用的 profile**，例如 `R2Vanilla` 或 `R2Northstar`：
   - `plugins/AimAssistScale.dll` → `<游戏目录>/<profile>/plugins/`
   - `mods/AimAssistScale/` → `<游戏目录>/<profile>/mods/`
4. 确认 mod 已启用（mod 管理界面或 `enabledmods.json`）。
5. 启动游戏。

官服和北服用的是不同的 profile。两边都想用，就两边都装一份。

### 4. 调节
- **游戏内**：Mod Settings → AimAssistScale → Controller → **Gun aim assist (%)**，范围 0–100，步长 1。
  - 北服由 Northstar.Client 提供 Mod Settings 菜单；官服需要一个兼容的 Mod Settings mod（例如 ModSettings 2.2.1）。
- **控制台**（没有菜单时也能用）：
  ```
  aimassist_strength_pct 30
  ```
  - 只输入 `aimassist_strength_pct` 可以查看当前值。
- 改完**立即生效**，不用重启。数值会保存到玩家配置。
- 换算参考：

| 你想要 | 设为 |
|---|---|
| 原版 | 100 |
| 原版一半 | 50（默认） |
| 原版三成 | 30 |
| 完全关闭 | 0 |

### 5. 日志与排错
- 日志文件：`<profile>/plugins/AimAssistScale.log`。
- 正常的话，日志会写明 client.dll 校验通过，并且三个 hook 都已安装。
- 校验失败（游戏更新或文件被其它工具改过）时，插件不会安装任何 hook，强度保持原版 100%。这时请提 issue 并附上日志。
- 滑条不出现：检查 mod 是否启用，以及是否有 Mod Settings 菜单。可以先用控制台命令改值。

### 6. 注意事项
1. **只在本客户端生效**：`RequiredOnClient: false`，不改任何服务器数据，也不影响别人。
2. **服务器仍可能影响吸附**：服务器可以禁止某个目标被吸、切换射手的吸附规则，或者用 playlist 覆盖开镜倍率。这些情况下，本 mod 的缩放是在服务器给出的结果上再乘以 s%。
3. **首次生效有一次短暂卡顿**：第一次把强度设到 100% 以下时（默认 50% 就会触发），插件要校验一次 client.dll，可能卡一下。
4. **从低档切回 100%**：会改回原版计算，但已经安装的 hook 本身还留在进程里（每帧有极小开销）。想完全回到原版，请关闭游戏并移除插件。
5. **卸载**：先关闭游戏，再删除 `plugins/AimAssistScale.dll` 和 `mods/AimAssistScale/`。游戏运行中不能热卸载。
6. **游戏更新后**需要等新版本适配。旧版本只会拒绝运行，不会乱改。
7. **百分比是模型值**：开镜拉枪的比例来自反汇编还原的理想模型（静止靶、开镜动画完整走完）。实际手感会受移动、距离和网络影响。
8. **近距离开镜拉枪本来就弱**：原版有一个写死的 7° 入圈上限，100 单位左右的近距离原版拉枪就很少。本 mod 是在原版基础上按比例缩小，不会让近距离变强。
9. 原理和变量说明见 [AIM_ASSIST_VARIABLES.md](AIM_ASSIST_VARIABLES.md)。

### 7. 实测建议（欢迎反馈）
- 同一把枪、同一距离、静止靶，准星偏离目标 3–5° 时开镜，对比 100% / 50% / 0% 的拉枪幅度。
- 对着横移的目标，感受 0% 时腰射减速和跟踪是否都消失。
- 反馈时请附上 `AimAssistScale.log` 和你的启动方式（官服 `-vanilla` 还是北服）。

---

## English

### What it does
Turns controller **gun** aim assist into a 0–100% slider (default 50%). At s%:
- **ADS pull**: the share of the aim offset closed while aiming down sights becomes s% of vanilla at every distance. Far-range precise: about 75% → 37.5% at 50%.
- **Slowdown near targets**: the slowdown amount is multiplied by s% (vanilla max 35% → 17.5% at 50%).
- **Rotational tracking**: the added turn is multiplied by s%.
- Melee assist is unchanged.
- 100% runs the original math. 0% removes all three.
- Mouse is unaffected, because aim assist only applies to controllers.

### Requirements
- NSCN 1.18 native plugins (`PluginId001` / `PluginCallbacks001`).
- client.dll SHA-256 `002b3648…f7eebc`. On a mismatch the plugin changes nothing and logs the reason.
- Official servers: launch NSCN 1.18 with `-vanilla`. Northstar servers: use your Northstar profile.

### Install
1. Close the game.
2. Download the release zip.
3. Copy `plugins/AimAssistScale.dll` to `<game>/<profile>/plugins/` and `mods/AimAssistScale/` to `<game>/<profile>/mods/`.
4. Make sure the mod is enabled, then start the game.

Install into each profile you use.

### Adjust
- In game: Mod Settings → AimAssistScale → Controller → **Gun aim assist (%)**.
- Console: `aimassist_strength_pct 30`. Type the name alone to see the current value.
- Changes apply immediately and are saved to your player profile.

### Notes
- Client-only (`RequiredOnClient: false`). Servers can still exclude targets, switch rule sets or override ADS scales through playlists. This mod scales whatever the game computes.
- The first time the strength drops below 100% (the default 50% does this), the plugin hashes client.dll once, which may cause a brief hitch.
- Going back to 100% restores the original math, but the hooks stay installed until restart. Uninstall with the game closed.
- After a game update the plugin refuses to patch until a new version is released.
- Percentages come from an idealized model (static target, full ADS animation). Real feel varies. Vanilla ADS pull is already weak at close range because of a hard-coded 7° entry cap.
- Log file: `<profile>/plugins/AimAssistScale.log`. Please attach it to bug reports.
