# 已知问题与限制（Known Issues）

> **本项目由 AI（DeepSeek）编写**：全部代码、构建产物与文档均由 AI 生成。

> 本文件汇总 Endfield Free Movement 各版本遗留的问题、已废弃方案和不适用于所有场景的限制；逐版本细节见 [VERSIONS.md](VERSIONS.md)。
>
> 当前版本（newdbg60）的缺陷摘要与后续改进计划见 [NEXT_PLAN.md](NEXT_PLAN.md)。

## 1. 通用限制

| 项目 | 说明 |
|---|---|
| 游戏版本绑定 | 只对 `CN_WIN_REL_1.7.2_C11793826_E11611325` 验证。游戏更新后 `MovementComponent` 的字段偏移（`m_logicPos 0x1a8`、`fallingSpeed 0x1f8`、`coyote 0x40c`、`teleportedThisFrame 0x3bd`、`softTeleportedThisFrame 0x3be` 等）或 `CharacterCollisionSweep` 的签名/调用约定可能变化，需要重新确认。 |
| 启动方式 | 必须经**官方启动器**启动。直接启动 `Endfield.exe` 会被拦截（ACE）。 |
| 模块载体 | 以 `dbghelp.dll` 代理形式放在游戏安装目录；加载器会回退到 `%SystemRoot%\System32\dbghelp.dll`。 |
| 平台 | 仅 Windows x64（MinGW-w64 `g++` 构建，静态链接）。 |
| 完整性校验 | 游戏校验完整性后可能清掉 `%TEMP%\endfield_noclip.mode` 甚至恢复 `dbghelp.dll`。newdbg42f 起 `read_mode()` 恒返回 `dir`，不依赖该文件；若 dbghelp.dll 被还原，重新复制即可，无需其他步骤。 |
| 只对当前操控角色生效 | 模块按 `isPlayerControlled` + 距摄像机最近来选 `MovementComponent`。切换干员（Q / 数字键 1–4）后需要在 1 秒内（每 1 s repick）重新锁定新角色；若瞬间按 `0` 开飞可能先落在旧角色上，等 1 s 或再按一次 `0`。newdbg42 起每次 pick/repick 前清空 `isPlayerControlled` 缓存（否则会继续锁定旧角色）。 |
| `0` 键检测 | newdbg54 起用 `GetAsyncKeyState('0'|NUMPAD0) & 0x8000`（当前按下）+ 自己的边沿锁存；旧版本用低位 `& 1`，会被同进程其它调用者吃掉。 |

## 2. 行为特征与限制

| 项目 | 说明 |
|---|---|
| 角色姿态 | 自由移动时角色呈张臂（下落）姿态。v26–v29 曾用 `get_isMovingOnGround→1` / `get_isInAir→0` 的 getter 补丁得到站姿，但会破坏地面移动，已放弃（见 VERSIONS.md §6、§10）。 |
| 相机同步 | v42 线每圈把 `teleportedThisFrame` + `softTeleportedThisFrame` 置 1，让游戏把根节点/镜头重新同步到 `logicPos`；镜头会紧钉在角色上方（`camMinusFly ≈ 1.4–2.1`，无缓动）。仅写 `softTeleportedThisFrame`（v43）或不写（v33/v34 线）在某些位置（例如传送后、建筑密集区）会出现“相机停在原地、角色已升/降”的现象 — 在 v42f/v52/v55/v60 线已用持续写 tele 标志解决；若游戏改动这些字段可能复发。 |
| 速度 | 常规 6 m/s，按住 `Shift` 30 m/s。v30–v57 因游戏自身空中水平位移与模块位移叠加，空中实际水平速度会偏快（日志 `FLY move` 相邻两行的水平位移/时间比 hs 可达 6–9）；v58 起逐步收回位移控制权，v60 起 X/Y/Z 全部由模块维护，速度精确（6 / 30 m/s）。 |
| 空中水平移动 | 由模块自行实现（沿镜头前向投影到 XZ 平面），与游戏原生空中移动无关。 |
| 悬停 | 松开方向键即悬停。v42–v52 悬停时 `dev=0.000 flk=0/0`（GRAV_COMP 抵消重力冲量）。在 v60 中三轴都有轻微“每圈步进差”（上升 `dev≈−0.051`、下降 `dev≈+0.051`），属正常计步现象，不是抖动。 |
| 关闭后 | 按 `0` 关闭立即恢复重力下落。若在障碍物内部关闭，可能卡在障碍物里；重新按 `0` 开启后移出再关闭即可。 |
| 站立/落地 | 关闭后角色按游戏自身重力落地（自由落体）。不支持“原地不动悬浮但保留站立姿态”。 |
| 地面移动 | 地面行走不受影响（getter 补丁未启用；newdbg47 的 getter 方案落地后走路变慢，已回退）。 |

## 3. 历史问题与已废弃方案

| 版本 | 问题 | 结论 / 现状 |
|---|---|---|
| newdbg → newdbg5 | 代理 dbghelp 导出不全 → “无法找到入口” | 逐轮补齐导出表解决 |
| newdbg6 → newdbg22 | 能走穿物体但会掉下去 / 悬停不稳 | 虚拟地面 + 强制向下探测命中解决 |
| newdbg24 | `distance=0` 后悬停 3 s 崩溃 | 去掉内存转储（newdbg25）后稳定，悬停 25 s+ |
| newdbg26 → newdbg29 | grounded / isInAir getter 补丁做站姿 | 站姿出现但 WASD 错乱，全部撤销；改为自行实现镜头相对水平移动（newdbg30） |
| newdbg31 | 向下探测强制成功（模板 + point/distance=0 + eax=1），无地面也能悬停 | 沿用至今 |
| newdbg32/33 | 日志 `dev≈∓0.053` 看似抖动 | 是每圈“先加 6·dt 再读 curY”的计步差，不是真掉 |
| newdbg35 → newdbg38 | 用户报“飞一小段再往上就飞不上去” | 仪表定位：角色 transform 在升，但 `Camera.main` 停在原地 → 镜头/视觉没跟上；v39 起写 tele 标志 |
| newdbg40 / 43 / 44 | 只在相机落后时脉冲 tele（1.2 s）、只写 soft 标志、只 toggle 后 1.5 s 内脉冲 | 相机仍卡住 → 必须持续写两个 tele 标志 |
| newdbg45–47 | 用 getter 补丁换平滑相机 | 上升平滑、但下降失灵 / 落地后地面走路变慢 → 回退 |
| newdbg48 | air getter 补丁 + tele 标志同时启用 | 相机连上升都不跟 → 回退 |
| newdbg49 | 每 8 ms `set_position` 硬钉相机 y | 压掉平滑、固定偏移不准 → 回退 |
| newdbg50 / 51 | 相机软同步 / 接管 y（`set_cam_y`） | 与游戏相机抢 Transform → 角色无法接着上升、相机抽搐 → 回退；提出“相机交给游戏原生，不碰镜头”的结论 |
| newdbg33（重测） | 切角色后失效 | 原因 ① `0` 低位检测被吃 ② isPlayerControlled 缓存过期；newdbg54 修复 |
| newdbg53 / 54 | “无法下降只能上升” | ① 空格与 Ctrl 同按 ±6·dt 抵消 ② 只认左 Ctrl；newdbg55 改为 Ctrl 优先 + 支持右 Ctrl |
| newdbg56 | 上升时角色自动往上走 | 每圈写 xz 导致每圈先按 6 m/s×dt 步进再读 xz 产生自走；v57 改用 `g_xz_move` 累加接近消除，但 v57–v59 都不写 tele → 相机停滞 |
| newdbg58 | 镜头只做 tele 写、不钉 xz：GRAV_COMP 使地面前进方向 `dx/dt` 叠加 | 关闭后不漂移、低空贴地任意高度可用；但高速（Shift）时每圈步进差 0.16 m → 轻微抖动 |
| newdbg59 | 速度快时有计算抖动（步数波动）+ 不写 tele → 相机停滞 | v60 回退 v59，回到 v42 线（持续写 tele），三轴钉 + Shift 加速 |
| newdbg60 | 当前：v42 线 + 三轴钉 + GRAV_COMP + Shift 30 m/s | 实测无 lag / dip / xzdip，上升下降水平同时正常，相机跟随紧贴 |

## 4. 当前版本（newdbg60）的观察项

- 相机以 1.4–2.1 m 的固定距离紧贴角色上方，与 v33 线的“缓动滞后”手感不同（v42 线的设计选择：用 `teleportedThisFrame` 让游戏硬同步到 `logicPos`）。
- `FLY mon` 中 `dev≈±0.051` 为每圈垂直步进差（上升为负、下降为正），并非抖动；悬停时 `dev=0.000 flk=0/0`。
- 开启 `Shift` 30 m/s 时，每圈步进 ≈0.26 m；日志 `FLY xzdip` 阈值 0.30 m，正常加速不会触发。
- 在加载/传送期间，fly 线程可能被游戏主线程长停顿（`FLY lag dt=300–500ms`）；此期间 `flyY` 会停在旧值，恢复后继续。

## 5. 风险与协议

- 本项目的全部内容仅供**本地学习与研究**（逆向工程、IL2CPP hook、性能优化、调试方法）。
- 修改在线游戏客户端可能违反游戏服务条款并导致账号受限或封禁，此风险由使用者自行承担。作者不对任何账号处罚、数据丢失或其它后果负责。
- 本项目不提供任何绕过安全检测、规避封禁或商业用途的支持。
