# 泰坦陨落 2 辅助瞄准变量手册（Claude × Codex 合并版 v2）

- 日期：2026-12-09
- 流程：Claude 与 Codex 各自独立反汇编，经两轮互审和 Codex 终审后定稿。
- 样本 SHA-256：

| 文件 | SHA-256 |
|---|---|
| client.dll | `002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc` |
| server.dll | `a5ca3a25c8ae56952a26141b0f6cdcb6c19086c8c39013f7cb345d5d723661af` |
| engine.dll | `58eb1a1b44b30275bdd21368de264d856bc310d37d93a0f76f111f0026913487` |

- **全部为静态分析，没有用手柄实机验证。**
- 地址默认是 client.dll 的 RVA。
- 证据等级：
  - **证实**：反汇编或数据原文，双方都复现过；
  - **推断**：代码完整，语义靠推理；
  - **模型**：由已还原公式算出的理想值；
  - **猜测**：只凭命名或数值规律。
- 距离单位是游戏世界单位（按 Source 系惯例约等于 1 英寸，400 单位 ≈ 10 米，**未核实**）。

---

## 0. 系统结构

枪械手柄吸附在 0x99410 主路径里，由几部分叠加而成。摇杆曲线、基础转速、满杆加速也在同一通道里一起参与计算。

| 部分 | 内容 |
|---|---|
| **候选入口（总闸 0x9FCE0）** | 不通过时，本次候选评估退出 |
| **目标筛选 0x9B8C0** | 目标允许位、队伍、泰坦/非泰坦屏蔽、距离、包围盒 |
| **① 减速** | 输入 × G，G = (1−0.95v)·(B + w·(1−B))；B 最低 0.65（0x998E2–0x999BF） |
| **② 角运动权重 w** | 由 `target_angle_vel_cutoff` 门槛控制（0x9A7B0） |
| **③ 开镜拉枪** | 只在开镜进度推进时发生（0x9AF60–0x9B658） |
| **④ 独立旋转跟踪** | 按双方相对速度追加角差（0x9A2B0 → 0x99BC6），腰射也有 |

近战吸附有自己的路径（0x501025），不受总闸影响。

### 总闸 0x9FCE0：命中任意一条，本次候选评估退出（证实）

| # | 条件 | 说明 |
|---|---|---|
| 1 | `gamepad_custom_enabled != 0` 且 `gamepad_custom_assist_on == 0` | 游戏菜单"高级视角控制"里的吸附开关（`controls_advanced_look.menu`、`menu_controls_advanced_look.nut` 已确认） |
| 2 | 武器当前状态的 `aimassist_disable_hipfire` / `aimassist_disable_ads` 非零 | 当前状态由 `zoom_effects` 和 `m_bZooming` 决定，不是开镜进度 |
| 3 | 处于观战模式 | 0x14F100 = GetObserverMode |
| 4 | 处于相位转移中 | 虚函数 `+0x610` = IsPhaseShifted |
| 5 | `turn_slow` 状态效果的强度 > 0.05 | 只看这一种状态效果，其它减速不算 |
| 6 | 未开启自定义设置，且本次选中的灵敏度档位 == 7 | 开镜时，`gamepad_aim_speed_ads` ≥ 0 就用它，否则用 `gamepad_aim_speed` |
| 7 | 抬头角度超过 50°（pitch < −50） | 硬切 |
| 8 | 俯仰系数 < 1.19e‑7 | 低头超过 L 后，在 5° 内线性衰减到 0。L 默认 60°，SP 规则的部分情况为 55°。例：L=60 时，低头 62.5° 系数 0.5，65° 为 0 |

---

## 1. 开镜拉枪的强度（核心结论，经终审修订）

### 1.1 单帧（证实）

1. 开镜进度权重：
   - z ≤ start 时 u = 0；
   - z > start 且 z ≥ end 时 u = 1；
   - 其余情况 u = (z − start)/(end − start)；
   - w = (1 − cos πu)/2；
   - start / end 默认 0.20 / 1.0（武器键为负值时使用默认值）。
2. 半径：
   - 内 I = centerRadius × InnerScale；
   - 外 O = centerRadius × OuterScale；
   - O ≤ 0 时直接退出（0x9B0F3 只检查这一点）。
3. **入圈靠角度判断，不是距离**（0x9B1C3–0x9B334）：
   - d 为射手到目标中心的距离；
   - **有效外半径 O_eff = min(O, d·tan A)**；
   - A 是角度上限：普通 MP 为 **7°**，SP 分支为 9° 或 25°；
   - 准星与目标中心的夹角 α > atan(O_eff/d) 时，不拉。
4. **初次进入时的排除**（0x9B353–0x9B526）：
   - α < atan(I/d)，也就是准星**本来就在内圈里**，不拉；
   - 准星落在头部区域内（α_head < atan(H/d_head)），**也不拉**。
5. 每帧插值：
   - t = 1 − R(当前)/R(上帧)，其中 R(w) = O_eff + (I − O_eff)·w；
   - 0x630040 用最短弧四元数 **SLERP**，从当前朝向向目标中心朝向转动 t 的比例；
   - 结果只取 pitch 和 yaw 两轴（Codex 终审证实）。

### 1.2 整次开镜的累计（模型）

- 前提：目标静止、O_eff 不变、每一帧都推进成功。
- 剩余偏差 = I / O_eff，**拉走比例 ≈ 1 − I/O_eff**。
- 下表为普通 MP、铁驭胸口 centerRadius = 11 的模型值：

| 距离 d | precise 原值（1.0/4.0） | broad 原值（1.5/3.0） | precise 同比 ×0.5 | precise 提高 Inner 到 2.0 |
|---|---|---|---|---|
| 100 | 角带 6.3–7.0°，拉 **10%** | 内角 9.4° > 7°，**不拉** | 3.2–7.0°，拉 55% | **不拉** |
| 200 | 3.2–7.0°，拉 **55%** | 4.7–7.0°，拉 **33%** | 1.6–6.3°，拉 75% | 6.3–7.0°，拉 10% |
| 300 | 2.1–7.0°，拉 70% | 3.2–6.3°，拉 50% | 1.1–4.2°，拉 75% | 4.2–7.0°，拉 40% |
| ≥ 400 | 1.6–6.3°，拉 **75%** | 2.4–4.7°，拉 **50%** | 0.8–3.2°，拉 75% | 3.2–6.3°，拉 **50%** |
| 1000 | 0.6–2.5°，拉 75% | 0.9–1.9°，拉 50% | 0.3–1.3°，拉 75% | 1.3–2.5°，拉 50% |

- 角带表示"准星离目标中心多少度时会被拉"。
- precise 要到 d ≥ 约 358、broad 要到 d ≥ 约 269，外半径才不再被 7° 上限截小。
- 推论：
  - **近距离拉枪本来就弱**，被 7° 上限截掉；**中远距离最强**（precise 75%、broad 50%）。距离越远，角带越窄。
  - **同比缩小 Inner 和 Outer 不是好的削弱方式**：远距离只是角带变窄、比例不变；近距离拉枪比例反而**升高**（200 单位：55% → 75%）。
  - **提高 InnerScale、让它靠近 OuterScale，是更干净的削弱方式**：各距离的拉枪比例都下降，角带也变窄，近距离直接没有。
    - precise 1.0 → 2.0：远距离 75% → 50%；
    - Inner = Outer 时，普通中心拉枪为 0。
  - broad 改 precise：远距离 50% → 75%（**更强**）；近距离 broad 本来就弱或不拉。
- 偏离理想模型的因素：
  - O_eff 每帧按当前距离重算；
  - 没通过门槛的帧，其进度推进会丢失；
  - 只应用两轴；
  - 还叠加了旋转跟踪和目标移动；
  - 浮点误差和近同向时的线性退化。

---

## 2. 逐个变量

格式：**效果｜意义｜作用方法｜影响因素｜推测强度｜证据**

### A. 武器 keyvalues（描述符表 0x943160–0x943280）

| 变量（默认值） | 效果 | 意义 | 作用方法 | 影响因素 | 推测强度 | 证据 |
|---|---|---|---|---|---|---|
| `aimassist_disable_hipfire`（0） | 非零 = 腰射时候选评估退出 | 武器级开关 | weapon+0x175B → 总闸 2 | 配件可改写；状态由 zoom_effects / m_bZooming 判定 | 匹配状态下候选辅助 100% → 0；**最可靠** | 证实 |
| `aimassist_disable_ads`（0） | 非零 = 开镜时候选评估退出 | 同上 | weapon+0x175C | 原版 Double Take 的 4 倍镜和威胁镜、天图 Smart_Core 有用到 | 同上 | 证实 |
| `*_titansonly`（0） | 不吸泰坦目标 | 按目标类型屏蔽 | +0x175D / +0x175E；0x9B997，依据 IsTitan 为真 | 目标类型 | 对泰坦 100% → 0 | 证实 |
| `*_humansonly`（0） | 不吸**所有非泰坦目标**（铁驭和 NPC） | 同上 | +0x175F / +0x1760；0x9B9B2，依据 IsTitan 为假 | 同上 | 对非泰坦 100% → 0 | 证实 |
| `aimassist_adspull_weaponclass` | 选拉枪档位 | 查 adspull 表的行 | weapon+0x1764 → 0x3CBBB0 → 0x9C849 | 配件、playlist、SP/MP | 见 1.2：broad → precise 远距离更强；none 时 O = 0，直接退出 | 证实 / 模型 |
| `aimassist_adspull_zoomStart`（负值 → 0.20） | 拉枪开始的进度 | 窗口起点 | 0x9AF60 | 开镜动画速度、门槛和时机 | 主要改变节奏。窗口变窄，权重更集中；start = end 时一帧跳变。**不是削弱手段** | 证实 |
| `aimassist_adspull_zoomEnd`（负值 → 1.0） | 拉枪饱和的进度 | 窗口终点 | 0x9AF83 | 同上 | 同上 | 证实 |
| `gamepad_use_yaw_speed_for_pitch_ads`（0） | 开镜俯仰改用 yaw 转速 | 输入通道 | weapon+0x1770 | 狙击类武器 | 不直接改吸附 | 证实 |

### A'. 目标侧设置（被瞄者身上：`scripts/players/mp/pilot_base.set`、`scripts/aisettings/*.txt`）

| 变量 | 铁驭玩家原值 | 效果与作用方法 | 推测强度 | 证据 |
|---|---|---|---|---|
| `aimassist_adspull_centerAttachmentName` | CHESTFOCUS | 拉枪的目标中心；0x9C861 查挂点，查不到时走几何回退 | 决定拉向哪里 | 证实 |
| `aimassist_adspull_centerRadius` | **11** | I、O 的基数（0x9C950–0x9C964） | 原始两半径同比缩放；实际效果受 7° 上限影响（见 1.2） | 证实 |
| `aimassist_adspull_headshotAttachmentName` / `headshotRadius` | HEADSHOT / **13** | 不乘档位倍率；准星在头部区域内时**不触发中心拉枪**（0x9B40E–0x9B526） | 头部是"免拉区"，不是吸附点 | 证实 |
| `aimassist_adspull_noPitchUp` | 0 | 1 = 符合条件的向上拉分量清零（0x9B643–0x9B658） | Stalker 为 1；NPC 标志可以解除 | 证实 |
| `aimassist_bounds_override` | −1 | 候选包围尺度；负值回退到实体 +0x430 | 无人机 40、蜘蛛 25 | 证实 |
| `aimassist_use_short_inner_bounds` | 0 | 内框垂直段 × 0.60 | 无人机为 1 | 证实 |

- 本机公共 VPK 里直接列出的 35 个 `titan*.set` 都没有这些键（不排除继承）。
- 不建议改 `pilot_base.set`：它是共享的角色设定。

### B. cfg 文件

**`adspull_classes.txt`**：

| 档位 | InnerMP | OuterMP | InnerSP | OuterSP |
|---|---|---|---|---|
| none | 0 | 0 | 0 | 0 |
| precise | 1.0 | 4.0 | 0.73 | 10 |
| broad | 1.5 | 3.0 | 1.5 | 10 |

- **强度见 1.2**：拉枪比例 ≈ 1 − I/O_eff；入圈角带上限 = min(atan(O/d), 7°)。
- SP 的特定分支会写死 0.1 / 160，之后仍受角度上限约束。
- 只在武器数据加载时读入，`ReloadAimAssistSettings` **不会**重读。
- 加载器要求 I ≤ O（0x3CDABA 附近有报错分支）。
- playlist `ads_*` 可以覆盖 MP 列。

**`looksensitivity*.txt`**（4 张表 × 8 档，九列；默认档位 2）：

| 列 | 说明 |
|---|---|
| `number` | 档位 0–7；**档位 7 会让总闸 6 退出**（证实） |
| `yaw/pitch_speed` | 基础转速：铁驭腰射 160/120，开镜 110/75；泰坦 120/90 |
| `accel_*`、`accel_time*` | 摇杆推到约 0.99 以上后的额外加速 |
| `target_angle_vel_cutoff` | **下限门槛**：相对运动角 θ ≥ cutoff 时，权重 w 才参与；−1 = 该分支早退 |

- 这些列不直接写目标半径或允许位，但和减速在同一输入通道里合成，会影响吸附的体感。
- `target_angle_vel_cutoff` 设为 −1 时 w = 0，G = (1−0.95v)·B，减速可能**更明显**，所以**不是削弱旋钮**。
- 自定义模式会把这一列直接写成 20/50/55/60（未转弧度）。θ ≤ π/2，所以自定义模式下 w 分支实际不触发。
- `ReloadAimAssistSettings` 会重读这些表和 `accelcurve`。

**`aimcurve_look_0~4.txt`、`accelcurve.txt`**：
- 摇杆曲线：分段线性 + 幂变换（linear / squared / cubed / quad）。
- 不直接改吸附几何，但会改变最终可感知的角速度。

### C. ConVar

列出的 `gamepad_*` 注册 flags 都是 0x01000000（存档到玩家配置），**不是 REPLICATED**。

| 变量 | 默认值 | 效果 | 推测强度 |
|---|---|---|---|
| `gamepad_aim_speed` | 2 | 选档位；7 = 候选辅助退出 | 开关，但转速也换成第 7 档的行 |
| `gamepad_aim_speed_ads` | −1 | 开镜单独选档；7 = 只关开镜的候选辅助（前提：非自定义模式） | 同上 |
| `gamepad_custom_enabled` | 0 | 启用自定义视角设置（合成一行灵敏度数据） | 本身不削弱 |
| **`gamepad_custom_assist_on`** | 1 | 配合 enabled = 1，设 0 = 枪械候选链退出；**菜单里就能设置** | **最干净的全关**（近战另算） |
| `gamepad_custom_hip_*` / `ads_*` | 160/120/220/0/0/0.33；110/75/30/30/0.25/1.0 | 等于档位 2 的相关列 | 手感 |
| `gamepad_custom_curve`、`deadzone_in/out`、`gamepad_look_curve`、`gamepad_deadzone_index_*` | 10、0.15/0.02、0、1 | 曲线和死区 | 手感 |
| `melee_aim_assist_use_target_velocity` | 0（flags 0x2000） | 近战目标点加速度项 | server / engine 里没找到同名注册，**线上是否同步未证实** |
| `joy_*`（部分 flags 为 0 或 0x2）、`gamepad_toggle_ads` 等 | — | 映射和按键方式 | 不直接改吸附 |

### D. Playlist 变量（服务器可以下发，通路已证实）

| 变量 | 效果 | 推测强度 |
|---|---|---|
| `aimassist_sp_rules` | 1 = 多人模式使用 SP 规则 | **服务器加强吸附的路径**：SP 倍率 0.73/10、角度上限 9°/25°、0.1/160 特判、不同的时间门槛和低头上限 |
| `ads_precise_innerScale` / `outerScale`、`ads_broad_*` | 加载时有条件地覆盖本地 MP 列 | 条件：模式枚举、档位名精确匹配、值 > −1、加载时机、I ≤ O 检查。本机原版 playlist **没有**这些项 |

### E. 服务端标志和事件（证实）

| 接口 | 字段 | 效果 | 强度 |
|---|---|---|---|
| `SetAimAssistAllowed(false)` | 目标 m_networkedFlags 0x400 | 该目标不进入候选链 | 对该目标 100% → 0（近战另算） |
| `ForceMPAimassist` | 射手 m_playerFlags 0x20 | 强制该射手用 MP 规则 | 不是单调变弱（precise 内倍率 0.73 → 1.0） |
| `SetAimAssistForcePullPitchEnabled` | NPC m_aiNetworkFlags 0x400 | 解除 noPitchUp | 仅限 NPC |
| `SF_NPC_NO_AIMASSIST`、`Enable/DisableAimAssist` | 最终都调用 SetAimAssistAllowed | 开关 | 开关 |

---

## 3. 服务器到底能不能影响你

- **能影响**：
  - 目标允许位；
  - 射手规则位；
  - NPC 俯仰位；
  - playlist 的 `aimassist_sp_rules` 和 4 个 `ads_*`；
  - 总闸读取的游戏状态：观战、相位、`turn_slow`。
- **这次没有建立起调用链的**：
  - 服务器直接改写你本地的 `gamepad_*` cvar 或武器 `aimassist_disable_*`；
  - 在 usercmd 里重算吸附并补回角度；
  - svc_FixAngle（服务端强制改视角）和吸附之间的关联。
- 结论：用户"server.dll 还是会影响"的直觉**部分正确**。服务器能开关目标、换规则、覆盖开镜倍率；但没找到它能推翻客户端总闸开关的路径。

## 4. 客户端削弱手段（按可靠性排序，均为 NOT_TESTED）

| # | 手段 | 效果 | 会被服务器推翻吗（就已知路径而言） |
|---|---|---|---|
| 1 | 菜单"高级视角控制"里关吸附（`gamepad_custom_enabled 1` + `gamepad_custom_assist_on 0`） | 枪械候选链全关 | 未发现推翻路径 |
| 2 | 武器 `aimassist_disable_hipfire/ads 1`（keyvalues mod） | 按武器、按状态全关 | 未发现 |
| 3 | 武器 `*_humansonly 1` | 不吸所有非泰坦目标 | 未发现 |
| 4 | **提高 InnerScale 靠近 OuterScale**（覆盖 `adspull_classes.txt`） | 开镜拉枪按比例降低：precise 1.0 → 2.0，远距离 75% → 50%，近距离消失 | **会**被 playlist `ads_*` 覆盖 |
| 5 | `gamepad_aim_speed_ads 7` | 只关开镜，但转速换成第 7 档 | 未发现 |

**不建议用来削弱的手段**：
- `target_angle_vel_cutoff`：可能更黏；
- 收窄 zoom 窗口：只会更集中；
- Inner / Outer 同比缩小：近距离反而更强；
- broad 改 precise：远距离更强。

## 5. 实机验证清单

1. **静止靶、纯 yaw、距离约 400 单位以上**（不受 7° 截断）：
   - 准星偏离目标中心 3–5° 时开镜，对比原版 / Inner=Outer / precise Inner 2.0 的剩余偏差；
   - 模型预测：剩余 25% / 不拉 / 50%。
2. 同样的测试在约 200 单位再做一次，验证 7° 上限：
   - precise 原版应剩约 45%；
   - 同比 ×0.5 应剩约 25%。
3. 准星先放在头上再开镜，验证"头部免拉"。
4. 抬头 −50° 两侧、低头 60–65°，验证俯仰门槛。
5. 固定自定义模式和全部转速，只切换 `gamepad_custom_assist_on`，做 A/B 对比。档位 7 会换表，要单独测。
6. 先确认本地 `adspull_classes` 覆盖确实被读到，再分别检查官服和北服当前生效的 playlist 项。不能只凭"覆盖没生效"就推断 playlist 下发了 `ads_*`。
