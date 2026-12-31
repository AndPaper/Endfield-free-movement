# Endfield Free Movement

![latest](https://img.shields.io/badge/latest-newdbg60-brightgreen)
![status](https://img.shields.io/badge/status-stable-blue)
![platform](https://img.shields.io/badge/platform-Windows%20x64-lightgrey)
![game](https://img.shields.io/badge/%E7%BB%88%E6%9C%AB%E5%9C%B0-CN__WIN__REL__1.7.2%20%C2%B7%20IL2CPP-informational)
![lang](https://img.shields.io/badge/lang-C%2B%2B17%20%2F%20GASM-orange)
![ai-written](https://img.shields.io/badge/written%20by-AI%20%28DeepSeek%29-purple)

> **本项目由 AI（DeepSeek）编写**：全部代码、构建脚本与文档均由 AI 生成，并经真机实测验证。

> 《明日方舟：终末地》PC 版的**自由移动**项目 —— 让角色在三维空间里自由移动：水平方向、垂直方向都可以自由移动，垂直方向没有高度限制、可以自由选择任意高度停留；移动过程中可无视障碍物。

---

## 目录

- [1. 这是什么](#1-这是什么)
- [2. 操作方式](#2-操作方式)
- [3. 当前版本](#3-当前版本)
- [4. 成熟版本标记](#4-成熟版本标记)
- [5. 仓库结构](#5-仓库结构)
- [6. 构建](#6-构建)
- [7. 文档索引](#7-文档索引)
- [8. 已知问题（摘要）](#8-已知问题摘要)
- [9. 声明](#9-声明)
- [10. 自行修改](#10-自行修改改速度--改按键--改参数)
- [11. 当前缺陷与改进计划](#11-当前缺陷与改进计划)

---

## 1. 这是什么

**Endfield Free Movement** 是《明日方舟：终末地》PC 版（`Endfield.exe`，Unity IL2CPP）的**自由移动**项目。

- **自由移动**：角色位置可以在三维空间内自由移动；垂直方向可上升、下降、停在任意高度。
- **可无视障碍物**：移动过程中不被场景障碍物阻挡，可以在任意高度、任意位置自由通行。
- 当前版本（newdbg60）的按键：
  - `0` 切换 自由移动 开 / 关
  - `空格` 上升
  - `Ctrl`（左 / 右均可）下降；与空格同时按住时下降优先
  - `W / A / S / D` 水平移动（沿当前镜头朝向）
  - `Shift` 加速（30 m/s），松开回到 6 m/s
  - 松开所有方向键 → 悬停（静止在当前高度）
  - 再按一次 `0` → 关闭，立即恢复重力下落

项目实现了游戏内 `CharacterCollisionSweep` 探测跳板与 `MovementComponent` 位置写入：自由移动开启时，非向下的碰撞探测直接返回 0（可无视障碍），向下的探测用保存的地面命中模板强制返回“命中”（虚拟地面）；角色位置由模块在每圈线程自行维护（三轴钉住），并写入 `teleportedThisFrame` / `softTeleportedThisFrame` 让游戏把根节点/视觉/相机同步到角色位置。

---

## 2. 操作方式

| 按键 | 功能 |
|---|---|
| `0`（或小键盘 `0`） | 开启 / 关闭 自由移动 |
| `空格` | 垂直上升（6 m/s，按住 `Shift` 时 30 m/s） |
| `左 Ctrl` / `右 Ctrl` | 垂直下降（同时按住空格时下降优先） |
| `W / A / S / D` | 水平移动，方向相对当前镜头 |
| `Shift` | 加速（30 m/s） |
| 松开方向键 | 悬停（停在当前高度，不漂移） |

以上为 newdbg60 的按键；早期版本的按键/速度略有不同（例如 newdbg11 上升用 Alt、newdbg59 起才有 Shift 加速），见 `VERSIONS.md`。

### 使用步骤

1. **关闭游戏**：确认游戏进程已完全退出。
2. **放入文件**：从 `releases/` 选一个 DLL（推荐 `newdbg60.dll`），复制到游戏安装目录，并改名为 `dbghelp.dll`。若目录里已有同名文件，先备份或直接覆盖。
3. **启动游戏**：通过官方启动器正常启动，进入世界。
4. **操作**：按 `0` 开启自由移动 → `空格` 上升、`左/右 Ctrl` 下降（同时按住时 Ctrl 优先）、`WASD` 水平移动（沿镜头方向）、`Shift` 加速到 30 m/s → 松开方向键悬停 → 再按 `0` 关闭并恢复重力。
5. **还原**：删除游戏安装目录里的 `dbghelp.dll`（或换回备份的版本），即完全恢复原版。

> 游戏安装目录本来没有 `dbghelp.dll`，删掉后加载器会回退到 `%SystemRoot%\System32\dbghelp.dll`。

---

## 3. 当前版本

**newdbg60.dll** —— `releases/newdbg60.dll`（542,635 B，MD5 `41164F49A36F105A1707EE0D440CE43B`）

- 基于 newdbg42 线 + 三轴自己维护（X / Y / Z 全部由模块钉住，不再依赖游戏自身的空中水平位移）
- 每圈写 `teleportedThisFrame` / `softTeleportedThisFrame`，让镜头/根节点同步到 logicPos
- `GRAV_COMP = 1.333` 抵消游戏每帧重力冲量，悬停 `dev=0.000 flk=0/0`（无抖动）
- `Shift` 加速 30 m/s
- 左 / 右 Ctrl 均可下降，Ctrl 优先于空格

实测（2026-12-31，雪地）：

| 操作 | 结果 |
|---|---|
| `0` 开 + 空格 2 s | flyY 173.56 → 185.16（6 m/s），camMinusFly 1.45–1.81 |
| 悬停 | `dev=0.000 flk=0/0`（无抖动） |
| 左 Ctrl 2 s | 185.16 → 173.15，相机跟随 |
| `W` + 空格 1.5 s | 沿镜头前向 (0.161, 0.987) 水平移动同时上升 |
| `Shift` + 空格 1 s | 182.21 → 212.68（30.5 m/s，boost=1） |
| 低空 175.13 悬停 + `W` 贴地 2.5 s | y 恒 175.128，无 dip / xzdip / lag |
| `0` 关 | 立即落回地面 |

---

## 4. 成熟版本标记

以下版本经完整实测，功能可用、行为稳定，作为“成熟版本”单独标记（对应 git tag `stable-<版本>`，构建产物在 `releases/`）：

| 版本 | 文件 | 大小 (B) | MD5 | 定位 / 说明 |
|---|---|---|---|---|
| ⭐ newdbg33 | `releases/newdbg33.dll` | 536,194 | `A66E4FF85A21D06D7819EF5A2A18C19A` | **首个稳定基线**（v31 线 + 仪表化）。只伪造向下探测命中 + 钉 `m_logicPos.y`，相机交给游戏原生（缓动跟随），无 tele 标志写入。 |
| ⭐ newdbg42 | `releases/newdbg42.dll` | 541,526 | `AF32E4612BB7BCB1F1E610955390FA7B` | **切角色修复稳定版（v42）**：每次 pick / repick 前清空 `isPlayerControlled` 记忆化缓存，切换干员后仍锁定正确角色。（`releases/newdbg42.a1e2.orig.dll`，MD5 `A1E2CB013AA2B7181D7260FFC7541DD5`，是同一份源码的首次构建，仅 PE 时间戳不同。） |
| ⭐ newdbg42f | `releases/newdbg42f.dll` | 541,574 | `8C9C3FAC8265D1A96B62BB511939100D` | **v42 + 默认 dir 模式**：`read_mode()` 恒返回 `dir`，不再依赖 `%TEMP%\endfield_noclip.mode`（防完整性校验重置）。 |
| ⭐ newdbg52 | `releases/newdbg52.dll` | 541,526 | `EDCFF5E7D484BD82606BE2C9FD537B34` | **抖动修复版**：v42f 线 + 只加 `GRAV_COMP=1.333f`（fallingSpeed 写 +1.333 抵消重力冲量），不动相机 → 悬停 `dev=0.000`。 |
| ⭐ newdbg55 | `releases/newdbg55.dll` | 540,944 | `27F6685D8150373AE717DA6E0D4A150C` | **升降修复稳定版**：左右 Ctrl 均可下降；空格+Ctrl 同按时下降优先（不再 ±6·dt 抵消）。 |
| ⭐ newdbg60 | `releases/newdbg60.dll` | 542,635 | `41164F49A36F105A1707EE0D440CE43B` | **最新稳定版**：v42 线 + 三轴钉（X/Y/Z）+ GRAV_COMP + Shift 30 m/s + Ctrl 优先 + `FLY xzdip` 诊断。 |

> 说明：`newdbg42d.dll` 曾误标为 v42，实际是 v43 源码 + 默认 dir 模式；真正的 v42 请用 `newdbg42.dll` 或 `newdbg42f.dll`。

---

## 5. 仓库结构

```
endfield-free-movement/
├─ README.md                 ← 本文件
├─ VERSIONS.md               ← 全版本档案（newdbg → newdbg60，每版改动/实测/踩坑）
├─ USAGE.md                  ← 使用说明与日志关键字
├─ KNOWN_ISSUES.md           ← 已知问题与限制
├─ NEXT_PLAN.md              ← 当前版本缺陷与后续改进计划
├─ src/
│  ├─ il2cpp_freemove.cpp    ← 当前源码（= newdbg60）
│  ├─ sweep_tramp.S          ← CharacterCollisionSweep 跳板汇编
│  ├─ proxy_dbghelp.cpp      ← dbghelp 代理 DLL（导出转发 + 注入起点）
│  └─ history/               ← 历年源码快照 il2cpp_freemove.v*.cpp 等
└─ releases/
   ├─ README.md              ← 全部构建产物一览（大小 / MD5 / 备注）
   ├─ newdbg.dll … newdbg60.dll   ← 全部历史 DLL（共 64 个）
```

**部署**：关闭游戏 → 把选定的 `newdbgNN.dll` 复制到游戏安装目录并重命名为 `dbghelp.dll` → 通过官方启动器正常启动游戏。
**还原**：删除游戏安装目录下的 `dbghelp.dll`（加载器会回退到系统目录的 `dbghelp.dll`）。

> 游戏安装目录本来没有 `dbghelp.dll`；加载器会回退到 `%SystemRoot%\System32\dbghelp.dll`。

---

## 6. 构建

工具链：MinGW-w64（`g++`，C++17）。在 `endfield-free-movement` 目录下：

```powershell
g++ -std=c++17 -O2 -shared -static -o newdbgNN.dll `
    src/il2cpp_freemove.cpp src/sweep_tramp.S src/proxy_dbghelp.cpp `
    -lwinmm -Wl,--kill-at
```

- `-lwinmm`：`timeBeginPeriod(1)`（1 ms 定时器精度）
- `-Wl,--kill-at`：按文件名导出（`dbghelp.dll` 需要无修饰名导出）
- 源码文件名与构建命令需要保持一致：mingw 的 PE 导出/节表会受源文件名与输出文件名影响，重编后 MD5 可能与 `releases/` 中不同属正常。

---

## 7. 文档索引

| 文档 | 内容 |
|---|---|
| [VERSIONS.md](VERSIONS.md) | **全版本档案**：newdbg → newdbg60 每一版的思路、改动、实测数据、日志关键字、踩坑清单。目录见文件开头。 |
| [USAGE.md](USAGE.md) | 使用说明：热键、日志位置 `%TEMP%\endfield_noclip.log`、日志关键字（`FLY toggled` / `FLY mon` / `FLY vis` / `FLY move` / `DOWNCAP` / `FLY xzdip` 等）、常见问题处理。 |
| [KNOWN_ISSUES.md](KNOWN_ISSUES.md) | 已知问题与限制、历史遗留问题、已废弃方案及原因。 |
| [NEXT_PLAN.md](NEXT_PLAN.md) | **当前版本缺陷与以后想改进的东西**：newdbg60 的已知不足、改进方向（姿态 / 镜头平滑 / 平滑度 / 配置化等）与已失败方案清单。 |
| [releases/README.md](releases/README.md) | 全部 64 个 DLL 的大小、MD5、备注，部署与还原步骤。 |

### 版本总览（速查）

所有版本的详细改动见 [VERSIONS.md](VERSIONS.md) 第 5 章「版本编年史」（5.1 速览表 + 5.2–5.21 各阶段小节；newdbg40 → newdbg60 的逐版记录也已并入 §5.11–§5.21）：

| 阶段 | 版本 | 关键节点 |
|---|---|---|
| 注入载体 | newdbg → newdbg5 | 代理 `dbghelp.dll`、打通 IL2CPP 解析与进程内 worker |
| 方向模式 | newdbg6 → newdbg31 | 跳板 hook、热键与速度、选角规则、虚拟地面（向下探测强制命中）、自主实现镜头相对 WASD |
| 仪表与优化 | newdbg32 → newdbg34 | 精确帧率 / lag / dip 仪表、异步日志、记忆化、跳板 SSE 拷贝 |
| 相机同步 | newdbg35 → newdbg44 | `FLY vis` 相机高度仪表、`rootComp` 字段剖析、`teleportedThisFrame` 同步实验 |
| getter 实验 | newdbg45 → newdbg47 | grounded / isInAir 补丁做镜头平滑（后被否） |
| 切角色修复 | newdbg42（重排）→ newdbg55 | 清 `isPlayerControlled` 缓存、震动修复、左右 Ctrl 与下降优先 |
| 自走 / 抖动 / 三轴 | newdbg56 → newdbg60 | v42 线 + 三轴钉 + GRAV_COMP + Shift 30 m/s（当前） |

> 注：版本号与时间线并非严格递增（newdbg42 在 newdbg48 之后才被确认为正确基线），详见 VERSIONS.md。

---

## 8. 已知问题（摘要）

完整列表见 [KNOWN_ISSUES.md](KNOWN_ISSUES.md)。

- **游戏版本绑定**：只对 `CN_WIN_REL_1.7.2_C11793826_E11611325` 验证；游戏更新后字段偏移/方法签名可能变化，需要重新校准确认。
- **必须经官方启动器启动**：直接启动 `Endfield.exe` 会被拦截。
- **角色姿态**：自由移动时角色呈张臂（下落）姿态；v26–v29 曾用 getter 补丁做站姿，但会破坏移动，已放弃。
- **相机同步依赖 teleportedThisFrame 字段**：若后续版本游戏改动该字段，可能出现镜头不跟随。
- **关闭后立即下落**：在障碍物内部关闭可能卡在内部，按 `0` 重新开启后移出再关闭。
- **性能 / 帧率**：fly 线程 112–118 次/秒，实测无 lag / dip / xzdip；个别加载阶段有长停顿（`FLY lag`），属加载卡顿。
- **完整性校验**：可能清掉 `%TEMP%\endfield_noclip.mode`；newdbg42f 起 `read_mode()` 默认 `dir`，不再依赖该文件。
- **风控**：修改在线游戏客户端可能违反用户协议并导致账号受限，风险由使用者自负。

---

## 9. 声明

**本项目由 AI（DeepSeek）编写** —— 包括全部源码（`il2cpp_freemove.cpp`、`sweep_tramp.S`、`proxy_dbghelp.cpp`）、全部历史 DLL 构建、`VERSIONS.md` 等文档，全部由 AI 生成并在游戏内逐版实测。

本项目仅供**本地学习与研究**（逆向工程、IL2CPP hook 技术、性能优化与调试方法）。使用本项目的风险由使用者自行承担。

---

## 10. 自行修改（改速度 / 改按键 / 改参数）

所有可调参数都在 `src/il2cpp_freemove.cpp`（当前 = newdbg60）里；改完后按 [6. 构建](#6-构建) 的命令重新编译，再按上面的使用步骤部署即可。行号仅作参考，编辑时搜代码片段更稳。

| 想改什么 | 位置（`src/il2cpp_freemove.cpp`） | 当前值 | 怎么改 |
|---|---|---|---|
| 普通速度（垂直 + 水平共用） | 第 606 行 `float fspd = boost ? 30.0f : 6.0f;` | 加速 30、普通 6（m/s） | 改 `30.0f` / `6.0f` 两个数字 |
| 水平、垂直分别设速 | 同上 | 共用 `fspd` | 拆成 `hspd`（水平用 `flyX/flyZ` 两行）和 `vspd`（垂直用 `flyY` 两行） |
| 加速键 | 第 605 行 `(GetAsyncKeyState(VK_LSHIFT) \| GetAsyncKeyState(VK_RSHIFT))` | 左/右 Shift | 换成其它 `VK_*`（如 `VK_MENU` = Alt） |
| 上升键 | 第 603 行 `VK_SPACE` | 空格 | 换成其它 `VK_*` |
| 下降键 | 第 604 行 `VK_LCONTROL \| VK_RCONTROL` | 左/右 Ctrl | 换成其它 `VK_*` |
| 开关热键 | 第 455–458 行 `key0_edge()` 里的 `'0'` 与 `VK_NUMPAD0` | 主键盘 0 / 小键盘 0 | 换字符（如 `'X'`）或 `VK_*` |
| 水平移动键 | 第 611–614 行 `'W'` `'S'` `'A'` `'D'` | WASD | 换成别的字符 |
| 重力补偿 | 第 12 行 `#define GRAV_COMP 1.333f` | 1.333f | 一般不用改；改动会影响悬停是否抖动（它抵消游戏每帧重力冲量） |
| 镜头朝向缓存 | 第 621 行 `fwdT - lastFwdT >= 80` | 80 ms | 调小更跟手、调大更省 |
| 自由移动中向下探测距离 | `src/sweep_tramp.S` 第 65–66 行 `0x40400000`（= 3.0f） | 3.0 m | 改成别的 float 十六进制立即数 |
| 「向下」判定阈值 | `src/sweep_tramp.S` 第 154–155 行 `.Lneg03: .float -0.3` | -0.3 | 一般不用改 |

改完后的流程：

```powershell
# 1) 重新编译（输出名按版本号递增）
g++ -std=c++17 -O2 -shared -static -o newdbg61.dll `
    src/il2cpp_freemove.cpp src/sweep_tramp.S src/proxy_dbghelp.cpp `
    -lwinmm -Wl,--kill-at

# 2) 关闭游戏，部署并改名
Copy-Item newdbg61.dll '<游戏安装目录>\dbghelp.dll' -Force
```

替换 `<游戏安装目录>` 为实际路径，然后经官方启动器启动游戏按 `0` 测试。`%TEMP%\endfield_noclip.log` 会记录 `FLY toggled` / `FLY mon` 等日志，便于确认改动生效。

---

## 11. 当前缺陷与改进计划

完整内容见 [NEXT_PLAN.md](NEXT_PLAN.md)，这里给摘要。

**newdbg60 目前已知的不足：**

- 角色固定张臂（下落）姿态，没有站立 / 行走姿态。
- 镜头每圈硬同步（`teleportedThisFrame`），贴身紧但无原生缓动。
- 模块线程约 112–118 次/秒，每圈推进一次位置：普通 6 m/s 有 ±0.05 m 的步进差，Shift 30 m/s 时每圈约 0.26 m，高速下可能有轻微抽帧感。
- 强绑定游戏 1.7.2 的 IL2CPP 字段偏移与方法签名，游戏更新后需重新校准。
- 切角色后靠 1 s 周期重选，最长约 1 s 才锁定新角色。
- 加载 / 传送时主线程停顿数百毫秒，`flyY` 停在旧值后恢复。
- 在障碍物内部关闭会卡在障碍里；参数全部硬编码需重编；日志常开；完整性校验可能还原 DLL。

**以后想改进：**

1. **姿态动画**：从动画状态机入手做正常站 / 走 / 跑姿态（不动 grounded getter）。
2. **镜头平滑**：找相机“是否跟随 y”的原生状态位，走游戏原生缓动，而不是每圈硬写 tele。
3. **高速平滑**：位置推进改为更细粒度 / 插值，或回到“虚拟地面 + 游戏自身积分位移”思路。
4. **偏移自适应**：启动时按字段 / 方法名从 IL2CPP 元数据查偏移，降低对版本的硬编码依赖。
5. **切人即时跟随**：监听操控角色变化，切人瞬间锁定新角色。
6. **加载 / 传送鲁棒性**：`dt` 超大时冻结目标高度或重新同步。
7. **可配置化**：配置文件 / 热键调速度、键位、日志级别，不用重编。
8. **其他**：关闭时可选软着陆、默认减少日志、障碍内部关闭的自动移出提示。
