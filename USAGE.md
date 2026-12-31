# endfield-free-movement — newdbg60 使用说明

> 当前版本：**newdbg60.dll**（2026-12-31 23:07 构建，542635 B，MD5 `41164F49A36F105A1707EE0D440CE43B`），对应源码 `src/il2cpp_freemove.cpp`。
> 相对 newdbg59：回到 v42 线（每圈写 teleportedThisFrame / softTeleportedThisFrame 让游戏重同步 root/相机），自己钉住 X/Y/Z 三轴，保留 GRAV_COMP 抖动修复与 Shift 30 m/s 加速。修掉 v59 的「松开方向键后角色漂移、画面抖动、相机不跟、上升下降失效」。
>
> 热键：`0` 开关自由移动；`空格` 上升、`左/右 Ctrl` 下降（两者同时按住时 Ctrl 优先）；`WASD` 水平移动（沿镜头朝向）；`Shift` 加速 30 m/s，松开恢复 6 m/s；松开方向键悬停；再按 `0` 关闭恢复重力。
>
> 启动：把 DLL 复制为游戏安装目录的 `dbghelp.dll` 即可，不需要 `%TEMP%\endfield_noclip.mode` 文件（默认就是 dir 模式）。

---

## 1. 使用步骤

1. 完全关闭游戏。
2. 从 [releases/](releases/) 取 `newdbg60.dll`，复制到游戏安装目录并改名为 `dbghelp.dll`（已有同名文件则覆盖）。
3. 从官方启动器点「开始游戏」，进入世界后：
   - 先走两步 / 跳一下（让模块「见过」当前操控的角色），再按 `0` 开启自由移动；
   - `空格` 升、`左/右 Ctrl` 降、`WASD` 水平移动、`Shift` 加速；
   - 再按 `0` 关闭，立即恢复重力。
4. 还原：退出游戏后删除游戏安装目录里的 `dbghelp.dll`（或换回原来的文件）即可。

## 2. 热键

| 按键 | 作用 |
|---|---|
| `0`（主键盘或小键盘） | 开 / 关自由移动模式（按一下切换一次） |
| `空格`（按住） | 上升 6 m/s |
| `左 Ctrl` 或 `右 Ctrl`（按住） | 下降 6 m/s；`空格` 与 `Ctrl` 同时按住时 **Ctrl 优先**（下降） |
| `W / A / S / D`（按住） | 水平移动 6 m/s，方向相对当前镜头朝向（W 前、S 后、A 左、D 右，斜向做归一化） |
| `Shift`（按住） | 加速：升降与水平速度都变为 30 m/s；松开回到 6 m/s |
| 松开方向键 | 悬停（停在该高度，不漂移） |
| 再按 `0` | 关闭自由移动，立即恢复重力（高空关闭会下落） |

## 3. 工作方式（newdbg60）

- **碰撞**：安装时把 `CharacterCollisionSweep` 换成跳板 `sweep_tramp`（`sweep_tramp.S`）：
  - `flag=0`（关闭）：全部调用原函数，并把每次成功的向下探测结果（RaycastHit 结构 0x48 字节）保存为模板 `g_hit_tmpl`；
  - `flag=1` 且非向下（`dir.y >= -0.3`）：直接返回 0（未命中 → 忽略墙体/障碍）；
  - `flag=1` 且向下（`dir.y < -0.3`）：探测距离只给 3.0 m；未命中时把调用者 RaycastHit 用模板补齐，`point` 改成 `(logicPos.x, logicPos.y - 0.01, logicPos.z)`、`distance(0x1c)=0`，返回值 `eax` 强制为 1 → 游戏看到「脚下 0 cm 处有地面」。
- **位置维护**：`fly_thread` 按 `Sleep(8)` 循环（约 115–125 次/秒；`timeBeginPeriod(1)` + 线程优先级 TIME_CRITICAL）：
  - 按 `0` 开启时从 `m_logicPos` 读入 `flyX/flyY/flyZ`，之后自己维护这三轴，每圈写回 `m_logicPos`；
  - 每圈把 `fallingSpeed` 写成 `GRAV_COMP = 1.333`（抵消游戏每帧重力冲量 −1.333，消除悬停/升降抖动）、`coyote = 0.5`；
  - 每圈把 `<teleportedThisFrame>`(0x3bd)、`<softTeleportedThisFrame>`(0x3be) 置 1，让游戏把角色根节点/视觉/相机重新对齐到 `m_logicPos`；相机本身不写，由游戏原生跟随；
  - 每圈读按键：`down`（左/右 Ctrl）优先于 `up`（空格），速度 `fspd = Shift ? 30 : 6`；WASD 方向取 `get_cam_fwd` 的 XZ 归一化（每 80 ms 缓存一次），右向 = (fz, −fx)。
- **角色选择**：`isPlayerControlled` + 距摄像机最近，开启时选一次、之后每 1 秒重选一次（选前清空 `isPlayerControlled` 记忆化缓存，切人后最迟 1 秒锁定新角色）。
- **`0` 键检测**：读 `GetAsyncKeyState('0' | VK_NUMPAD0) & 0x8000` 并自己做边沿锁存（不依赖会被其它调用者吃掉的低位）。
- **日志**：异步（64 槽环形队列 + 低优先级 `log_flusher` 线程批量 `WriteFile`），飞行线程不做文件 I/O。

## 4. 日志（`%TEMP%\endfield_noclip.log`）

> 日志没有日期、跨进程共用；看最新一次会话请从最后一个 `fly thread started` 行之后看。

| 关键字 | 含义 |
|---|---|
| `worker started (v2), mode=dir` / `PATCH-JMP CharacterCollisionSweep` / `fly thread started` | 模块加载与 patch 成功 |
| `FLY toggled -> 1/0` | 按 `0` 开了 / 关了自由移动 |
| `FLY pick self=… dist=… at toggle` / `FLY repick self=… (old=…)` | 开启时选中的角色 / 每秒重选换了角色 |
| `FLY player self=…` | 飞行线程从当前 sweep 调用者中确认了玩家实例 |
| `FLY start y=` / `FLY start xz=` | 本次开启自由移动时的起始高度 / 水平坐标 |
| `FLY mon …` | 每 500 ms：`curY/flyY`、`fs`、`up/down`、`og`（向下探测调用次数）、`zr`（非向下返回 0 次数）、`dy`（最近探测方向 y）、`dev`（`curY − flyY`）、`flk`（|dev|>0.05 的次数）、`px/pz`、`boost`、`spd` |
| `FLY vis ok=… cam=… camMinusFly=…` | 每 500 ms 相机位置与 `camY − flyY` |
| `FLY move mf=… mr=… fwdXZ=… dir=… pos=… spd=…` | 每 300 ms 的水平移动方向与坐标 |
| `FLY rate N/s` | fly 线程每秒循环次数（正常约 112–120） |
| `FLY lag dt=…ms` | fly 线程自身卡顿（>35 ms），通常出现在加载/传送时 |
| `FLY dip …` / `FLY xzdip …` | 两次写入之间游戏把 Y / XZ 拉走超过阈值（>0.15 m / >0.30 m） |
| `FLY pickms=…` | 一次 repick 耗时超过 0.5 ms |
| `FLY resync trigger …` | 相机 y 落后超过 6 m 的提示日志（仅记录） |
| `[LOGDROP] N` | 异步日志队列满丢弃的行数（正常不出现） |
| `DOWNCAP self=… isMe=… ret=… dist=… flag=… tmpl=…` | 向下探测（每秒最多一条） |
| `DIAG cam=… me=… pos=… flag=…` | 非飞行时每秒一次的状态汇总 |

## 5. 常见问题

- **按 `0` 没反应 / 按了没飞起来**：确认 `dbghelp.dll` 是 `newdbg60.dll`；必须从官方启动器启动；进世界后先走两步或跳一下再按 `0`；确认前台是游戏窗口。
- **切换干员后失效**：v42 起每次 pick/repick 前清 `isPlayerControlled` 缓存，v54 起 `0` 键改用当前按下状态 + 边沿锁存（旧版低位状态会被同进程其它调用者吃掉）。切换后最多 1 秒自动 repick 到新角色；若刚切完立刻按 `0` 仍落在旧角色上，等 1 秒或再按一次 `0`。
- **只能上升不能下降**：v55 起左、右 Ctrl 都能降；`空格` 没松开时按 Ctrl 也降（Ctrl 优先），松开 Ctrl 若空格仍按着则继续升。
- **上升下降一卡一卡 / 画面抖动 / 松开键后自己漂**：
  - 竖直抖动来自 `fallingSpeed` 写 0 与游戏每帧重力冲量互相拉扯（`dev≈−0.051`）→ v52 起写 `GRAV_COMP = 1.333`，悬停 `dev=0.000 flk=0/0`；
  - 水平漂移来自游戏自带的空中水平移动仍叠加上来（`FLY move` 可见 `hs` 比设定值快）→ v60 起自己钉住 X/Z（`pos[0]/pos[2]` 每圈写回），松开方向键即停住；
  - v56–v59 曾改成只让游戏自己积分 y、或只开关 getter 补丁，导致空中不跟 / 抖动 / 相机不跟 → v60 回到 v42 线 + 三轴钉。
- **在墙里关闭后被卡住**：按 `0` 重新开启，用 `S / A / D` 退出墙体，再按 `0` 关闭。
- **某些建筑密集位置下降时相机滞后（`camMinusFly` 瞬时到 10+ 再回落）**：这是游戏自身相机的行为，`flyY` 数值照常按 6 m/s 下降；v60 让游戏按 `teleportedThisFrame` 重同步，实测 `camMinusFly` 约 1–3。如仍遇到，记录当时位置可反馈。

## 6. 构建（从源码重新编译）

```bash
g++ -std=c++17 -O2 -shared -static -o newdbg60.dll \
  src/il2cpp_freemove.cpp sweep_tramp.S proxy_dbghelp.cpp \
  -lwinmm -Wl,--kill-at
```

- 需要 MinGW-w64 的 `g++`；PowerShell 里 `'-Wl,--kill-at'` 要用单引号。
- 构建产物 MD5 与 releases 中的 `newdbg60.dll`（`41164F49A36F105A1707EE0D440CE43B`）不同属正常（PE 时间戳 / 编译环境差异）。
- 修改速度、按键等参数的位置见 [README.md](README.md) 第 10 节。

## 7. 其它文档 / 历史版本

- 逐版本改动、原因与实测数据：[VERSIONS.md](VERSIONS.md)（全版本 newdbg → newdbg60 的编年史 §5，含已失败方案与踩坑）。
- 已知限制：[KNOWN_ISSUES.md](KNOWN_ISSUES.md)。
- 后续改进计划：[NEXT_PLAN.md](NEXT_PLAN.md)。
- 所有历史构建：[releases/README.md](releases/README.md)。
