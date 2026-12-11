# 加载器总览 / Loader overview

**正式版 / Official release** · The status describes the interfaces and components available for each configuration. No in-game run yet.

| 加载器 / Loader | 原生接口 / Native ABI | ConVars 与滑条 / ConVars and slider | 官服 / Official | 北服 / Community | 路径 / Paths | 结论 / Status |
| --- | --- | --- | --- | --- | --- | --- |
| [NSEN v1.31.16](loaders/NSEN.md) | v3, RunFrame | ConVars，随附 Northstar.Client；原版模式可用控制台 / bundled UI; console in vanilla mode if needed | -northstar -vanilla -profile=R2Northstar | -northstar -profile=R2Northstar | profile/plugins + profile/mods，也支持 packages / also packages | 完整支持 / Full* |
| [VanillaPlus 2.5.1](loaders/VanillaPlus.md) + NSEN | 使用宿主 v3 / host v3 | ConVars，VanillaPlus 自带滑条 API / bundled UI | -northstar -vanilla -profile=R2Titanfall | 使用独立 NSEN profile / use a separate NSEN profile | R2Titanfall/plugins + R2Titanfall/mods | 完整支持其官服用途 / Full for official play* |
| [Ion v1.31.15 Patch 1](loaders/Ion.md) | v3, RunFrame | ConVars，随附 Northstar.Client / bundled UI | -northstar -profile=R2Northstar → 原版匹配 / matchmaking | 同参数 → Server Browser / same args | profile/packages/&lt;package&gt;，也支持拆开放置 / loose folders supported | 完整支持 / Full* |
| [NSCN v1.18.0](loaders/NSCN.md) | v3, RunFrame | ConVars；北服随附，官服可选兼容提供方 / bundled on community, optional provider on official | -northstar -vanilla -profile=R2Vanilla | -northstar -profile=R2Northstar | profile/plugins + profile/mods | 完整支持 / Full* |
| [本机 NSCN 1.16.10、1.12.6](loaders/NSCN.md) | initializePlugin；无 v3 回调 / no v3 callback | ConVars；菜单依 profile 而定 / UI depends on profile | 历史配置 / historical: -norestrictservercommands | 对应 profile，不带官服参数 / regular profile | 旧核心扫描 profile/plugins，mod 在 profile/mods | 不支持本候选 / Unsupported by this candidate |

*完整支持指候选实现和所列核心接口匹配。滑条、联机、存档需实机验证。*  
*Full means the candidate implements the matching core interface. The menu, multiplayer and persistence await in-game checks.*

## 我该用哪个 / Which guide should I use?

- 已经用国际版 / Already on upstream Northstar → [NSEN](loaders/NSEN.md)。
- 官服已经使用 R2Titanfall 和 VanillaPlus / Already on R2Titanfall with VanillaPlus → [VanillaPlus](loaders/VanillaPlus.md)。
- 在同一客户端内切换原版匹配和北服 / Switch between matchmaking and the server browser in Ion → [Ion](loaders/Ion.md)。
- 已经用北极星 CN / Already on the Chinese fork → [NSCN](loaders/NSCN.md)，确认实际核心版本 / check the actual core version。

插件和伴随 mod 必须位于同一个正在运行的 profile，只放一套。Keep both components in the running profile and use one copy per profile.

[NSEN 发布 / release](https://github.com/R2Northstar/Northstar/releases/tag/v1.31.16) · [VanillaPlus 2.5.1](https://thunderstore.io/c/northstar/p/NachosChipeados/VanillaPlus/) · [Ion 发布 / release](https://github.com/r2ion/Ion/releases/tag/v1.31.15_1) · [NorthStarCN](https://northstar.cool/)
