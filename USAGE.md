# endfield-free-movement — newdbg60 使用说明

> 当前版本：**newdbg60.dll**（2026-12-31 23:07 构建，542635 B，MD5 `41164F49A36F105A1707EE0D440CE43B`），已部署为游戏安装目录的 `dbghelp.dll`。
> 相对 newdbg59：回到 v42 线（每圈写 teleportedThisFrame / softTeleportedThisFrame 让游戏重同步 root/相机），自钉 Y + X/Z 三轴，保留 GRAV_COMP 抖动修复与 Shift 30 m/s 加速。修掉 v59 的「自由移动后画面抖动、相机不跟、上升下降失效」。
>
> 热键：`0` 开关自由移动；`空格` 上升、`左/右 Ctrl` 下降（同时按住时 Ctrl 优先）；`WASD` 水平移动（沿镜头朝向）；`Shift` 加速 30 m/s，松开恢复 6 m/s；松开方向键悬停；再按 `0` 关闭恢复重力。
>
> 启动：游戏目录 dbghelp.dll 替换即可，不需要 `%TEMP%\endfield_noclip.mode` 文件（默认 dir 模式）。

---

> **newdbg52（当前）= v42 + 只加重力补偿**：热键不变（0 开关、空格升、左Ctrl降、WASD水平、松开悬停）。
> - 每圈把 fallingSpeed 写 +1.333（GRAV_COMP）而不是 0 → 悬停 dev=0.000 flk=0/0，竖直抖动消失。
> - 相机完全不碰（无 set_cam_y / camtake），由游戏原生控制；实测上升 camMinusFly 1.40–1.45、下降 2.66–2.72 都跟随。
> - v51 的相机接管已废弃（118 次/秒 runtime_invoke → 抽搐）。DLL MD5 EDCFF5E7D484BD82606BE2C9FD537B34。


> **newdbg51（当前，基于真 v42）**：热键不变（0 开关、空格升、左Ctrl降、WASD水平、松开悬停）。
> - 抖动修复：每圈把 fallingSpeed 写 +1.333（抵消游戏每帧重力冲量 -1.333）而不是 0 → 悬停时 dev=0.000、flk=0/0。
> - 相机：|want-camY|<=0.6m 交给游戏原生相机；游戏相机停跟（>0.6m）时自动接管 y，8 m/s 速率追 flyY+off（日志 FLY camtake）。
> - 实测：上升原生跟随；下降触发 camtake 后 gap 0.00；W+空格同时正常；0 关落地正常。DLL MD5 66F0D725E4B3907E282C71272A76D078。


> **newdbg47（当前，基于 newdbg42 的方案）**：去掉“每圈写 teleportedThisFrame/softTeleportedThisFrame”的硬同步，改用“自由移动时把角色标记为在空中”的方式，让游戏自己的镜头跟随逻辑生效（平滑、带缓动）。
> - 根因（v42 镜头生硬）：每 8ms 把 `teleportedThisFrame=1` 写进 MovementComponent，游戏把它当成“每帧都被传送”，镜头被强制硬跟（无缓动），而且游戏自身的重力/跳跃还在与钉住的 y 对抗（`flk` 抖动）。
> - 改动：删掉 tele/softtele 写入；在 do_install 和按 `0` 开启时把 `get_isMovingOnGround` 打成 `ret 0`、`get_isInAir` 打成 `ret 1`（`patch_ret_const`），让镜头/动画走“空中”跟随；按 `0` 关闭时把两个 getter 的原始 11 字节代码恢复（`restore_code`），地面走路速度不受影响。
> - 实测（00:05–00:06，待修缮区）：第一次自由移动 camMinusFly 1.40 → 1.79 → 1.98 → 2.05 → 2.08 平滑收敛（v42 是 1.38~1.45 硬跟）；mon `dev=0.000 flk=0/0`；关闭后落地正常，地面 W 1.0s 走 5.9 m（正常速度）；再按 0 开启第二次自由移动，镜头同样 1.40 → 2.08 平滑跟随。
> - 手柄键不变：`0` 开关、`空格` 升、`左Ctrl` 降、`WASD` 水平、松开悬停；`0` 关闭立刻恢复重力。
> - 包含 v42 的切角色修复（pick/repick 前清 isPlayerControlled 缓存）与 v34 的性能优化。
> - DLL：`newdbg47.dll` 542229 B，MD5 A9CF6136493146B4DF3607CB8D3D500E。
> - 中间试验：v43（只写 softtele）镜头不跟；v44（toggle 后脉冲 1.5 s）脉冲结束即卡住；v45（启动时永久 patch getter）镜头平滑但落地后走路变慢；v46（仅 toggle 时 patch）镜头不跟 → v47（安装时即 patch，关闭时恢复、再开再 patch）。


> **newdbg42（当前）**：修复“换一个操控的角色后自由移动失效”。
> - 原因：v34 的 `cached_is_player()` 把 `isPlayerControlled` 按实例指针永久记忆；切换角色后旧角色的值仍是 1、新角色可能早被记成 0 → pick/repick 抓不到新的操控角色，还继续拉旧角色。
> - 修复：每次 toggle pick 之前、以及每秒一次的 repick 之前清空缓存（`g_ip_n = 0`），强制重新 invoke 一遍 `get_isPlayerControlled`。
> - 其余同 v41（tele 标志每圈写、轻量 vis 日志）。DLL MD5 A1E2CB013AA2B7181D7260FFC7541DD5（541526 B）。


> **newdbg41（当前）**：v35–v40 的实验之后回到 v34 方案重做：每圈照旧写 `<teleportedThisFrame>`(0x3bd)=1 / `<softTeleportedThisFrame>`(0x3be)=1（相机才会跟 logicPos），但删掉了 v37/v38 的根节点/刚体/碰撞体诊断转储（每 0.5 s 一堆 runtime_invoke）。
> - v40 试过「只在相机落后 >6 m 时脉冲写 1.2 s」，实测相机仍卡在 271.2（camMinusFly −13.2）→ 脉冲无效，必须持续写。
> - 实测（22:42，待修缮区）：0 → Space 4 s：flyY 266.28→290.38，camMinusFly 1.38~1.45；悬停 curY==flyY；W 1 s 沿镜头前向；左 Ctrl 1.2 s 下降相机跟随；0 关落地。自由移动窗口内无 FLY lag。
> - DLL MD5 1C44622CEEB73FDBB4B5DD1462F80CD1（541526 B）。


> **newdbg39（修复：飞一小段后再往上飞就“飞不上去”）**：
> - 根因：自由移动时我们每 8 ms 只改 `m_logicPos.y`；游戏在传送/重载后有时不会把根节点、视觉模型和相机重新同步到 logicPos
>   ——角色变换确实在升（`FLY obj0 pos.y == flyY`），但 `Camera.main` 停在原地（`camMinusFly` 到 −28），看起来就是“飞不上去了”。
> - 修复：自由移动中每圈把 `MovementComponent` 的两个标志位置 1：`<teleportedThisFrame>k__BackingField`（0x3bd）、
>   `<softTeleportedThisFrame>k__BackingField`（0x3be）→ 游戏把根节点/视觉/相机重新对齐到 logicPos。
> - 实测（22:22–22:24，待修缮区传送点旁）：Space 3 s → flyY 265.67→283.73、cam 285.8；再 Space 3 s → 301.84、cam 303.9；
>   W 1 s Δ=(5.36,−2.8) ≈ 镜头前向；Ctrl 1.5 s → 292.78、cam 294.6；0 关落地 265.7；再开再飞同样跟随。
> - 按键/速度/无视障碍/悬停/强制命中逻辑全部未动。DLL MD5 E6AF9CD8CD9BDCD40FC7E04963A020D5（542600 B）。

> **newdbg34（效率优化，功能不变）**：在 v33 仪表版基础上只做性能优化，按键/速度/无视障碍/悬停/强制命中逻辑一律未动。
> - **日志改为异步**：`logf` 只把格式化后的一行拷进 64 槽环形缓冲区（SRWLOCK 仅保护 memcpy），由专门的「低于正常优先级」`log_flusher` 线程批量 WriteFile；125 Hz 的自由移动线程不再做任何文件 I/O。缓冲区满则丢弃并计数（`LOGDROP`，实测无）。
> - **isPlayerControlled 记忆化**：`cached_is_player()` 按实例指针缓存（g_ip_cache/g_ip_val），每秒 repick 与每圈 g_player_self 比对不再反复 `il2cpp_runtime_invoke`。
> - **isMainCharacter 记忆化**：DIAG 里每个候选只算一次 `call_is_main_character`（g_seen_isMain/g_seen_isMainKnown），不再每秒对全部候选重新 `find_named` + invoke。
> - **sweep_tramp.S**：入口去掉多余的 `g_mc_self` 写（移入 `.Ldown_capture`）；RaycastHit 72 字节模板拷贝由 9 次 qword 循环改为 4×SSE movdqu + 1 qword；函数 16 字节对齐（.p2align 4）。分支/返回值/伪造逻辑与 v31 完全一致。
> - **proxy_dbghelp.cpp**：每个导出函数首次调用后缓存真实函数指针（静态 `_fn`），不再每次 `GetProcAddress`；`g_real` 用 InterlockedCompareExchangePointer 单例加载。
> - **v32/v33 已有**：持久日志句柄、`timeBeginPeriod(1)` + TIME_CRITICAL、DIAG 仅非自由移动时打、DOWNCAP ≤1/s、repick 1 s、相机朝向缓存 80 ms。
> - 实测（22:08，v34）：循环速率 113–116/s；无 `FLY lag`（>35 ms 停顿 0 次）、无 `FLY dip`、无 `pickms>0.5ms`、无 LOGDROP；
>   空格 3 s：220.00 → 238.05（6.0 m/s），左Ctrl 3 s：238.05 → 220.00；空中 W 1 s 后 D 1 s：方向与镜头前向/右向一致；松手悬停 curY==flyY。
> - 说明：v33 引入的 `flk` 计数是「本圈 flyY 已先加 6·dt 后再读 curY」产生的计步差（dev≈∓0.053 正好等于 6 m/s × 8.8 ms），不是游戏拉低坐标；`curYBefore == 上一圈 flyY` 说明游戏没有插手 y。
> - DLL MD5 2BD86BADDADF145A1C34DEFE57AB7AB9（540360 B）。

> **newdbg31（自由移动中向下探测强制成功，不再依赖真实地面）**：
> - 地面正常时（flag=0）每次向下探测成功后，把 RaycastHit 结构（0x48 字节）存为模板 `g_hit_tmpl`（`g_hit_tmpl_ok=1`）。
> - 自由移动中（flag=1）探测距离只给 3.0 m（上方 >3m 时原函数必然 miss、ret=0）；返回后**无论 ret 是否为 0**：
>   ret==0 时先把模板拷进调用者的 RaycastHit；再把 point(0x00..0x08) 改成 `(logicPos.x, logicPos.y-0.01, logicPos.z)`、
>   distance(0x1c)=0，并把返回值 eax 强制写成 1（`g_dbg_ret=1`）→ 游戏看到“脚下命中地面”。
> - 实测（02:14，广场上空 9 m，y=291.575）：curY==flyY 稳定悬停；DOWNCAP ret=1；空中 W 1.0 s 位移 (1.9,-4.3) 方向 (0.404,-0.914)≈fwd (0.392,-0.903)。
> - 姿态仍是下落姿（强制命中成功并不改变动画状态机）。DLL MD5 D6AD69959D8F9294E3F535D016F919E4。
> - 新增 asm 符号：g_mc_self（探测 this）、g_hit_tmpl[9]、g_hit_tmpl_ok（定义在 il2cpp_freemove.cpp）。

> **newdbg30（空中 WASD 控制）**：实测发现 v29 在地面高度按 WASD 方向正确，但升空悬停（y≈285.6 以上）后，游戏自身的空中移动
> 不跟镜头方向（W 只沿 +x 挪、D/S 方向乱）。改为在 fly_thread 里自己做镜头相对的水平位移：
> 每 8ms 若 flag=1 且按着 WASD：`pos.xz += (W-S)*fwdXZ + (D-A)*rightXZ` 各归一化后 × 6 m/s × dt（right=(fz,-fx)）。
> 实测（02:03，悬停 y≈289.6）：按 W 1.0s 位移方向 (0.514,0.857) ≈ 镜头前向 (0.443,0.896)；按 D 1.0s 位移 (7.4,-3.8) 方向
> (0.89,-0.46) ≈ 镜头右向 (0.90,-0.44)（日志 FLY move mf/mr/fwdXZ/dir/pos 可查）。游戏自身的空中位移仍会叠加，速度略快（D 时约 8 m/s）。
> 代价同 v29：无“站立姿态”。DLL MD5 0A49D319ADE03E7F57380ECAA7C477E4。

> **newdbg29（彻底撤掉两个 getter 补丁）**：v28 只撤了 get_isMovingOnGround 仍留 get_isInAir→false，WASD 还是乱；
> v29 把两个都撤掉，回到 v25 的“sweep 跳板 + 每 8ms 钉 m_logicPos.y”纯方案（向下探测距离仍为 99999 m）。
> 实测（01:50–01:51）：W 1.0s 位移 (+3.8, 0, +4.8) 沿 fwd (0.606, 0.776)；S 1.0s 位移 (-2.0, 0, -2.4) 反向；空格 1.2s
> 升高 7.2 m 悬停；Ctrl 0.8s 降；0 关闭落地。DLL MD5 54B7C316DC1A10362273A2FF160C37C7。
> 代价：v26 的“悬停站姿”效果没有了（又回到空中姿态，但此版可正常控制方向）。

> **newdbg28（修 WASD 方向/速度）**：newdbg26 把 `get_isMovingOnGround` 强制成 true 会让游戏走“地面移动”分支，
> 结果 WASD 方向和速度都不对（实测 W 0.8s 只挪 0.5m、D 方向偏）。newdbg28 已 **还原 get_isMovingOnGround**（不再打补丁），
> 只保留 `get_isInAir -> false`。实测：W 0.8s 沿镜头前方 3.0m（fwd=(0.085,-0.981) vs 位移 (0.1,-0.995)），
> D 1.0s 向镜头右侧 2.5m；空格 1.2s 升高 7.25m 后悬停。代价：悬停“站姿”可能变回下落姿态（该效果来自被还原的补丁）。
> DLL MD5 8C4583FE7FDD1AEFEE3F7104EB9402D2。

> newdbg27 = newdbg26 + 向下探测距离 20 m → **99999 m**（`sweep_tramp.S` 里 `[rsp+0x28]` 与 `xmm0` 都改为 0x47C34F80）。
> 实测（01:33）：按 0 → W 点按 → 空格 1.6 s：flyY 257.99 → 267.71（≈6 m/s），松手后 curY==flyY 稳定；
> 日志 `DOWNCAP ... ret=1` 正常；截图 shot_h27_d_hover2.png 悬停站姿正常。DLL MD5 9239DAF4DFAAD1117CAB1A7DD4445D66。
> 以下正文仍按 newdbg26 写，原理部分“20 m”现为“99999 m”。

启动方式：照常从官方启动器（鹰角启动器）点「开始游戏」；`游戏安装目录\dbghelp.dll`
是模块本体。`%TEMP%\endfield_noclip.mode` 写 `dir`。

## 热键
- `0`（主键盘 0 或小键盘 0）：开/关 自由移动（无视障碍）模式
- `空格`：自由移动模式中 上升（按住持续升，约 6 m/s；同时也会触发一次游戏自身跳跃动作）
- `左Ctrl`：自由移动模式中 下降（按住持续降，约 6 m/s）
- `W / A / S / D`：自由移动模式中 水平移动
- 松开 空格 / Ctrl：悬停
- 再按 `0`：关闭自由移动，立即恢复重力（高空关闭会下落）

## 当前原理（newdbg18→26）
- 碰撞：`CharacterCollisionSweep` 被换成跳板 `sweep_tramp`：
  - 非向下（dir.y >= -0.3）的探测 → flag=1 时直接返回 0（无法命中墙体 → 无视障碍）
  - 向下探测（dir.y < -0.3）→ 调原函数，但把探测距离扩到 99999 m（newdbg27 起）；若命中，把 RaycastHit.distance 改成 0
    （“脚下 0 cm 处有地面” → 虚拟地面）
  - flag=0 时全部走原函数，不做任何改动
- 每 8 ms 的 fly_thread：flag=1 时把 `m_logicPos.y` 钉在 flyY；空格/左Ctrl 改 flyY（6 m/s）。
- newdbg26 新增（代码补丁，静态生效）：
  - `MovementComponent.get_isMovingOnGround` → 恒返回 true
  - `MovementComponent.get_isInAir` → 恒返回 false
  效果：**悬停时角色是站姿（像踩在天上）**；但水平移动/下降途中仍会切回张臂下落姿态。

## 实测（2026-12-28 01:21–01:22，newdbg26）
- 按 0 → W 点按 150ms → 空格 1.3 s：flyY 281.8→288.84（≈6 m/s），松开后 curY==flyY 稳定，日志 fs 在 0 / -2.6 间跳但角色不掉。
- 悬停截图 shot_g26_d_hover.png / shot_g26_e_hover2.png：角色直立站在半空 ✔
- 悬停中按 W 1.2 s：x -1702.5→-1694.4（移动 ≈8 m，高度不变），截图 shot_g26_f_walk.png：移动中又变回下落姿态
- 空格 1.2 s：288.84→296.04；左Ctrl 1.0 s：→290.0（下降中 fs=-80，截图又为下落姿态 shot_g26_g_after_updown.png）
- 按 0 关闭：落回地面（y 280.9），游戏正常，进程存活。

## 注意
- get_isMovingOnGround / get_isInAir 的补丁是常驻的（关闭自由移动时也在）：平时跳跃可能被游戏当成“仍在地面”，行为可能有细微变化。
- 移动/下降时的下落姿态还没改成站姿（由其它状态决定，待查）。
- 无视障碍后若在墙体内部关闭自由移动，会被卡在墙里：按 0 重新开启后按 S 退出来，再关闭。
- 日志：`%TEMP%\endfield_noclip.log`（`pattern: FLY toggled / FLY mon / FLY start / DIAG cam`）。
- 源码：`il2cpp_freemove.cpp`、`sweep_tramp.S`、`proxy_dbghelp.cpp`；构建
  `g++ -std=c++17 -O2 -shared -static -o newdbg26.dll il2cpp_freemove.cpp sweep_tramp.S proxy_dbghelp.cpp -Wl,--kill-at`
  （g++：MinGW-w64 的 g++）；DLL MD5 BC65513254364DA6D009288B6FFAC5B1。

> 备注（v55）：部分建筑密集位置下降时游戏相机可能滞后（camMinusFly 会到 10+ 再回落），但 flyY 数值照常下降。
