# 终末地 · 自由移动（Endfield Free Movement）—— 全版本档案（newdbg → newdbg60）

![最终版本](https://img.shields.io/badge/version-newdbg60-brightgreen)
![状态](https://img.shields.io/badge/status-已实测-blue)
![平台](https://img.shields.io/badge/platform-Windows%20x64-lightgrey)
![游戏](https://img.shields.io/badge/%E7%BB%88%E6%9C%AB%E5%9C%B0-CN__WIN__REL__1.7.2%20%C2%B7%20IL2CPP-informational)
![语言](https://img.shields.io/badge/lang-C%2B%2B17%20%2F%20GASM-orange)

> 《明日方舟：终末地》PC 版（`Endfield.exe`）的自由移动项目：让角色在三维方向自由移动（垂直方向可自由选择高度），移动时可无视障碍物。
> 本档案记录了从 0 到 newdbg60 每一版的思路、改动、实测数据与踩坑。
>
> 游戏版本：`CN_WIN_REL_1.7.2_C11793826_E11611325`
>
> **本项目由 AI（DeepSeek）编写**：全部代码、构建产物与文档均由 AI 生成，并经真机实测验证。
>
> 说明：文中的「自由移动」指角色位置可在三维空间自由移动，垂直方向上可自由选择任意高度；「无视障碍」指移动时不被障碍物阻挡。日志中的 `FLY ...` 是模块内部的技术标识。

---

## 目录

- [1. 项目简介](#1-项目简介)
- [2. 最终效果与操作](#2-最终效果与操作)
- [3. 架构总览](#3-架构总览)
- [4. 核心技术细节](#4-核心技术细节)
  - [4.1 为什么不能从外部改](#41-为什么不能从外部改)
  - [4.2 注入：dbghelp 代理 DLL](#42-注入dbghelp-代理-dll)
  - [4.3 定位目标：IL2CPP 元数据](#43-定位目标il2cpp-元数据)
  - [4.4 碰撞跳板 sweep_tramp.S](#44-碰撞跳板-sweep_tramps)
  - [4.5 fly_thread 状态机](#45-fly_thread-状态机)
  - [4.6 关键字段偏移表](#46-关键字段偏移表)
  - [4.7 日志、构建与部署](#47-日志构建与部署)
- [5. 版本编年史](#5-版本编年史)
  - [5.1 版本速览表](#51-版本速览表)
  - [5.2 准备期：hgover.dll + README.md](#52-准备期hgoverdll--readmemd)
  - [5.3 注入载体阶段（newdbg ~ newdbg5）](#53-注入载体阶段newdbg--newdbg5)
  - [5.4 跳板与方向模式（newdbg6 ~ newdbg10）](#54-跳板与方向模式newdbg6--newdbg10)
  - [5.5 热键、日志与诊断（newdbg11 ~ newdbg17）](#55-热键日志与诊断newdbg11--newdbg17)
  - [5.6 虚拟地面（newdbg18 ~ newdbg25）](#56-虚拟地面newdbg18--newdbg25)
  - [5.7 站姿实验（newdbg26 ~ newdbg29）](#57-站姿实验newdbg26--newdbg29)
  - [5.8 空中 WASD 与强制命中（newdbg30 ~ newdbg31）](#58-空中-wasd-与强制命中newdbg30--newdbg31)
  - [5.9 卡顿排查与整体效率优化（newdbg32 ~ newdbg34）](#59-卡顿排查与整体效率优化newdbg32--newdbg34)
  - [5.10 “飞一小段就飞不上去”排查与修复（newdbg35 ~ newdbg39）](#510-飞一小段就飞不上去排查与修复newdbg35--newdbg39)
  - [5.11 相机同步实验：tele 标志、getter 补丁与备份错位（newdbg40 ~ newdbg48）](#511-相机同步实验tele-标志getter-补丁与备份错位newdbg40--newdbg48)
  - [5.12 newdbg49：基于 v42 的相机纵向锁定](#512-newdbg49基于-v42-的相机纵向锁定)
  - [5.13 newdbg50 / newdbg51：竖直抖动修复与相机软接管](#513-newdbg50--newdbg51竖直抖动修复与相机软接管)
  - [5.14 newdbg52：v42 线 + 只加 GRAV_COMP，不碰相机](#514-newdbg52v42-线--只加-grav_comp不碰相机)
  - [5.15 newdbg53：回到 v33 路线](#515-newdbg53回到-v33-路线)
  - [5.16 newdbg54：修切换角色后失效](#516-newdbg54修切换角色后失效)
  - [5.17 newdbg55：下降失效的真正原因——右 Ctrl 没被识别 + Space/Ctrl 同按抵消](#517-newdbg55下降失效的真正原因右-ctrl-没被识别--spacectrl-同按抵消)
  - [5.18 newdbg56 / newdbg57：浮空自走与升降失灵——游戏自带着地移动在抢角色](#518-newdbg56--newdbg57浮空自走与升降失灵游戏自带着地移动在抢角色)
  - [5.19 newdbg58：撤销 v56/v57，回到 v55 + 自己全权掌控三轴位置](#519-newdbg58撤销-v56v57回到-v55--自己全权掌控三轴位置)
  - [5.20 newdbg59：按住 Shift 自由移动加速到 30 m/s](#520-newdbg59按住-shift-自由移动加速到-30-ms)
  - [5.21 newdbg60：回 v42 线 + 三轴钉 + Shift 加速，修 v59 抖动与升降失效](#521-newdbg60回-v42-线--三轴钉--shift-加速修-v59-抖动与升降失效)
- [6. 踩坑与经验清单](#6-踩坑与经验清单)
- [7. 未解决 / 后续可试方向](#7-未解决--后续可试方向)
- [8. 文件清单](#8-文件清单)
- [9. 还原方法](#9-还原方法)
- [10. 免责声明](#10-免责声明)

---

## 1. 项目简介

目标只有一个：**在《明日方舟：终末地》里让角色无视障碍、自由移动。**

难点在于游戏是 Unity IL2CPP 编译 + ACE 反作弊（内核驱动）。最后走通的路线是：

```
官方启动器 → Endfield.exe → 加载 dbghelp.dll（我们的代理）
                                   ├─ 转发所有导出给 %SystemRoot%\System32\dbghelp.dll
                                   └─ DllMain 起线程：等 GameAssembly.dll 加载 → 解析 IL2CPP 导出
                                        → 找 Beyond.Gameplay.Core::MovementComponent
                                        → 改 CharacterCollisionSweep 入口为跳板 sweep_tramp
                                        → 起 fly_thread：热键 / 钉高度 / 水平位移
```

一句话原理：**把「碰撞扫描 = 无碰撞」写在角色移动的碰撞查询里（向下探测除外），再每 8 ms 把角色 y 坐标钉在自由移动高度上。**

---

## 2. 最终效果与操作

| 按键 | 作用 |
|---|---|
| `0`（主键盘 0 或小键盘 0） | 开 / 关「自由移动（无视障碍）」模式 |
| `空格` | 自由移动中按住：持续上升 **6 m/s**（按住 `Shift` 30 m/s） |
| `左 Ctrl` / `右 Ctrl` | 自由移动中按住：持续下降 **6 m/s**（按住 `Shift` 30 m/s）；与 `空格` 同时按住时 **Ctrl 优先**（下降） |
| `W` `A` `S` `D` | 自由移动中：按**镜头方向**前后左右移动（6 m/s，按住 `Shift` 30 m/s，自己实现的镜头相对位移） |
| `Shift` | 加速：升降与水平都是 30 m/s，松开回到 6 m/s（newdbg59 起） |
| 松开方向键 | 原地悬停，不掉高度、不漂移（newdbg60 起自己钉住 X/Y/Z 三轴） |
| 再按 `0` | 立刻关闭：重力立即恢复，直接往下落 |

操作顺序（推荐）：

1. 官方启动器（鹰角启动器）点「开始游戏」，等进世界。
2. 先走两步 / 跳一下（让模块「见过」当前操控角色），再按 `0` 开启。
3. 按 `空格` 升空，松手悬停。
4. `WASD` 在空中的方向 = 镜头前 / 左 / 后 / 右。
5. `左/右 Ctrl` 下降，落地前再按 `0` 关闭。

特性（newdbg60）：

- **无视障碍**：自由移动中除「向下探测」外的所有碰撞查询直接返回 0 → 墙、栏杆、封锁门都挡不住。
- **悬停不掉不抖**：`fly_thread` 自己维护 `flyX/flyY/flyZ` 三轴并每圈写回 `m_logicPos`；`fallingSpeed` 写 `GRAV_COMP = 1.333` 抵消游戏每帧重力冲量（newdbg52 起），coyote time 写 0.5。
- **强制命中地面（newdbg31）**：向下探测拿不到真实地面时，用模板伪造 `RaycastHit`（`point` 在脚下、`distance=0`）并强制返回成功 1 —— **正下方完全没有地面也能悬停**。
- **相机跟随**：每圈写 `<teleportedThisFrame>`(0x3bd) / `<softTeleportedThisFrame>`(0x3be)=1，让游戏把角色根节点/视觉/相机重同步到 `m_logicPos`（newdbg39 起；v40 脉冲、v43–v47 只写软标志/改 getter 补丁均失败，newdbg60 保持每圈写）。
- **切人后可用**：每次 toggle pick 与每秒 repick 前清空 `isPlayerControlled` 记忆化缓存（newdbg42 起）；`0` 键用当前按下状态 + 边沿锁存（newdbg54 起）。
- **流畅性优化（newdbg32–34）**：日志改为 64 槽环形队列 + 专用低优先级刷盘线程（自由移动线程不做文件 I/O）；`isMainCharacter` 按实例记忆化；相机朝向缓存 80 ms；`timeBeginPeriod(1)` + 高优先级保证 `Sleep(8)` 真到 8 ms 级；日志新增 `FLY rate / FLY lag / FLY dip / FLY pickms` 仪表。
- 已知代价：角色动画是张臂「下落姿」，不是站立「踩在天上」的姿势（相关实验见 newdbg26–29）。

---

## 3. 架构总览

```
Endfield.exe
 ├─ GameAssembly.dll        ← IL2CPP 游戏逻辑（我们改这里的方法入口）
 ├─ global-metadata.dat     ← 明文元数据（找类/字段/方法用得上）
 ├─ dbghelp.dll  [替换]     ← proxy_dbghelp.cpp 编译产物（本模块本体）
 │     ├─ DllMain → start_worker()
 │     └─ 所有导出 → System32\dbghelp.dll
 └─ fly_thread（每 8ms 循环，实测 ~113–125 Hz）
       ├─ 读热键：0（边沿锁存）/ Space / Ctrl（左或右）/ WASD / Shift
       ├─ 选角：g_seen[] 里「isPlayerControlled==1 且离摄像机最近」，每 1 s 重选（选前清缓存）
       ├─ 三轴：自己维护 flyX/flyY/flyZ，速度 fspd = Shift ? 30 : 6；down 优先于 up
       ├─ 回写：m_logicPos.x/y/z = flyX/flyY/flyZ；fallingSpeed=GRAV_COMP(1.333)、coyote=0.5；
       │        teleportedThisFrame / softTeleportedThisFrame = 1
       ├─ 水平：WASD 方向相对 Camera.main（fwdXZ / rightXZ，缓存 80 ms）
       ├─ 日志：logf → 64 槽环形队列 → log_flusher 线程（BELOW_NORMAL）批量写 %TEMP%\endfield_noclip.log
       └─ sweep_tramp.S（进入游戏前已写入 CharacterCollisionSweep 入口）
             ├─ 记录 g_player_self = this
             ├─ dir.y < -0.3（向下探测）
             │     ├─ flag=0：原函数（顺便把成功命中的 RaycastHit 存为模板）
             │     └─ flag=1：距离 3.0m 调原函数 → miss 时套模板 / 一律改 point+distance=0 → eax=1
             └─ 非向下探测
                   ├─ flag=0：原函数
                   └─ flag=1：直接 return 0（无碰撞 → 无视障碍）
```

三个源码文件：

| 文件 | 行数 | 作用 |
|---|---|---|
| `il2cpp_freemove.cpp` | 1016 | 注入线程、IL2CPP 解析、选角、自由移动线程、异步日志（环形队列 + `log_flusher`）、补丁入口 |
| `sweep_tramp.S` | 157 | 被写入 `CharacterCollisionSweep` 入口的汇编跳板（GAS Intel 语法） |
| `proxy_dbghelp.cpp` | 67 | 冒充 `dbghelp.dll`，转发导出（v34：每个导出的目标指针记忆化）并启动上面的 worker |

---

## 4. 核心技术细节

### 4.1 为什么不能从外部改

| 尝试 | 结果 |
|---|---|
| `OpenProcess(0x1F0FFF)`（带 SeDebugPrivilege） | 成功，但权限被削成 `0x1F37C5`（无 VM_READ / VM_WRITE / VM_OPERATION / CREATE_THREAD） |
| `NtReadVirtualMemory`（读 PEB / 读任意地址） | `0xC0000022` STATUS_ACCESS_DENIED |
| `NtAllocateVirtualMemory`（游戏进程内分配） | `0xC0000022` |
| 从启动器 `Games.exe` 复制句柄（access 0x1FFFC5） | 拿到句柄，读取仍 `0xC0000022` |
| 从游戏自身复制带 VM_READ 的句柄 | 读取仍 `0xC0000022` |
| 32 位 `NtWow64ReadVirtualMemory64` | `0xC0000022` |
| `VirtualQueryEx` | 正常（能拿区域信息） |
| `OpenThread(THREAD_SET_CONTEXT)` + `GetThreadContext` | 成功（222 个线程上下文可拿） |
| 保护驱动 | `ACE-CORE106010071.sys`、`ACE-CORE206010071.sys`、`ACE-ADVT` 均 Running，挂在文件系统过滤栈上 |

进程保护级别为 0（不是 Windows PPL），是 ACE 内核驱动回调在拦。结论：**只能进程内改 → 代理 DLL 注入。**

### 4.2 注入：dbghelp 代理 DLL

- 游戏安装目录 **本来没有** `dbghelp.dll`；加载器会回退到 `%SystemRoot%\System32\dbghelp.dll`。
- 依赖 dbghelp 导出的模块（通过 PE 导入表全量扫描得到）：

| 模块 | 需要的 dbghelp 导出 |
|---|---|
| `GameAssembly.dll` | `SymInitialize`、`SymFromAddr` |
| `Qt5WebEngineCore.dll` | `SymGetSearchPathW`、`SymSetOptions`、`SymSetSearchPathW`、`SymFromAddr`、`SymInitialize`、`SymCleanup`、`SymGetLineFromAddr64` |
| `sl.interposer.dll` | `MiniDumpWriteDump` |
| `UnityCrashHandler64.exe` | `SymRegisterFunctionEntryCallback64`、`SymLoadModuleEx` |
| `ACE-Base64.dll` | `ImageDirectoryEntryToData` 等（经 `AntiCheatExpert\ACE-Base64.dll`） |

- `proxy_dbghelp.cpp`（v3）做法：导出里直接用转发器宏 `xx = %SystemRoot%\System32\dbghelp.dll.xx` 的等价实现（`GetProcAddress` + 尾调），`DllMain` → `CreateThread(start_worker)`。
- `dbghelp.dll` **不在**启动器校验清单 `verify_files.json` 的 `move[]` 里 → 不用改清单（早期 README 曾设计过 `verify_patch.py` 改 md5，后来没用上）。
- 启动方式：**必须走官方启动器**；直接 `Start-Process Endfield.exe` 会被 ACE 弹「游戏启动失败，请通过官方启动器打开游戏」。

### 4.3 定位目标：IL2CPP 元数据

- `global-metadata.dat`：magic `AF 1B B1 FA`、version 29、明文可读（63 MB）；类名/方法名/字段名直接能搜。
- 目标类：**`Beyond.Gameplay.Core::MovementComponent`**（程序集 `Gameplay.Beyond.dll`，运行时在内存里扫到）。
- 目标方法（在 `MovementComponent` 的 298 个方法里）：

```
CharacterCollisionSweep(this, Vector3 pos, Quaternion rot, Vector3 dir, float dist, ..., RaycastHit& hit, ...) → int
```

- 其它候选（试过/留着）：`SphereCollisionSweep`、`CharacterCollisionOverlap`、`CharacterCollisionRaycast`、`_CheckIfColliderValidForCollisions`、`_CheckCollisionForPush`、`get_isMovingOnGround`、`get_isInAir`、`get_collidableLayers`、`get_walkableLayers`…  
  另：v1 最初 hook 的是 `get_collidableLayers / get_overlapLayers / get_baseOverlapLayers` 三个图层 getter（都指向 walkableLayers）——那是「图层模式」，见下文 v6。
- 运行时解析方式：
  - `GetModuleHandle("GameAssembly.dll")` → 导出 `il2cpp_domain_get`、`il2cpp_thread_attach`、`il2cpp_class_from_name`、`il2cpp_class_get_methods`、`il2cpp_method_get_name`、`il2cpp_method_get_pointer`、`il2cpp_runtime_invoke` …
  - 遍历所有程序集 `il2cpp_domain_get_assemblies` → 找 `Gameplay.Beyond.dll` 的 image → `il2cpp_image_get_class` 匹配名字。日志里是 `found via scan in Gameplay.Beyond.dll`。
  - 注：`methodPointer` 是运行时的真实入口（区分「按名调用」和「native 代码」）。
- 角色判定：
  - `get_isPlayerControlled`（`il2cpp_runtime_invoke` 调用，返回 boxed bool 读 `+16`）；
  - 摄像机：`Camera.main.transform.position / forward`（同样 runtime_invoke，boxed Vector3 数据从 `+16` 开始）；
  - 最终选角规则（newdbg17 起）：**`isPlayerControlled == 1` 且离摄像机最近**那个；自由移动中每 1 s 重选（newdbg17–31 为 500 ms，v32 起改 1 s；切干员后能自动跟上）。判定结果按实例指针缓存（v34 `cached_is_player`），不再每次 `runtime_invoke`。

### 4.4 碰撞跳板 sweep_tramp.S

写入口的 14 字节固定序言（`push rbp; push rbx; push rdi; push r14; lea rbp,[rsp-0x198]`）被替换为绝对跳转：

```asm
mov rax, <sweep_tramp>     ; 8B  ..  绝对 64 位地址（GameAssembly 与 DLL 相距 >2GB，rel32 够不着）
jmp rax
```

原函数从 `entry + 14` 开始，跳板在返回前「重放」被覆盖的 5 条指令后再跳回 `entry+14`（用 `g_orig_char_sweep` 保存）。

跳板逻辑（newdbg34 起；newdbg60 相同，Intel 语法伪代码）：

```asm
sweep_tramp:
    g_player_self     = rcx            ; 记录调用者 this（MovementComponent*）
    xmm2 = [r9 + 4]                    ; dir.y
    g_dbg_dy          = xmm2
    if (dir.y >= -0.3) {               ; 非向下探测
        if (g_fly_flag != 0) { g_dbg_zero++; eax = 0; ret }   ; 自由移动中 → 无碰撞（无视障碍）
        jmp g_orig_char_sweep                                ; 正常 → 原函数
    }
    ; ---- 向下探测 ----
    ; v34：g_mc_self = rcx 移到这里（入口不再写，每次 sweep 省一次全局写）
    ; 保存调用者帧里的 dist（[rsp+0x28]）与 xmm0，flag=1 时改成 3.0 m（0x40400000）
    ; 替换返回地址为 .Ldown_after，jmp g_orig_char_sweep
.Ldown_after:
    g_dbg_ret = eax                    ; 保存返回
    还原 [rsp+0x20] = 保存的 dist
    hit = [rsp+0x30]                   ; RaycastHit*（[S+0x38]）
    if (flag == 0) {
        if (ret != 0) { 拷贝 hit[0..0x48] → g_hit_tmpl; g_hit_tmpl_ok = 1 }   ; 存模板
        return ret
    }
    ; ---- 自由移动中：强制成功 ----
    if (ret == 0 && g_hit_tmpl_ok) 拷贝 g_hit_tmpl → hit
    hit.point    = (mc->logicPos.x, mc->logicPos.y - 0.01, mc->logicPos.z)
    hit.distance = 0
    ret = 1                            ; 强制「探测成功」
    return 1
```

要点：

- **方向判据**：`CharacterCollisionSweep` 的第 4 个参数 `dir`，`dir.y < -0.3` 即视为向下（走 / 落地 / 贴地）探测。
- **RaycastHit 结构**（从 v23 的 dump 反推）：`+0x00..0x08` = point(x,y,z)；`+0x10`=1.0f；`+0x18`=−1；`+0x1c`=distance；`+0x28`=1；`+0x30/+0x34`=0x6af；`+0x38`=指针；整体约 0x48 字节。
- **模板**：在地面时（flag=0）任何一次成功的向下探测都会把当时的 `RaycastHit` 存成 `g_hit_tmpl`（0x48 字节），自由移动中 miss 时整块拷贝，保证 `normal/collider` 等未知字段也「像真的」。
- **v34 优化**：入口只写 `g_player_self` 与 `g_dbg_dy` 两个全局（`g_mc_self` 移入向下探测分支）；模板拷贝由 9 次 qword 循环改为 4×`movdqu`（xmm2–xmm5，Windows x64 ABI 易失）+ 1 个 qword；函数 `.p2align 4` 16 字节对齐。分支、常量、返回值与 v31 完全等价。

### 4.5 fly_thread 状态机

每 8 ms 循环一次（v32 起 `timeBeginPeriod(1)` + `THREAD_PRIORITY_TIME_CRITICAL`，实测 113–125 次/秒；以下为 newdbg60）：

```
读取按键：0（主键盘或小键盘 0）当前按下 + 自己的边沿锁存（key0_edge）→ 切换标志
  flag 0→1：haveY=false; haveXZ=false；g_ip_n=0 后按「离摄像机最近且 isPlayerControlled==1」预选一次 me
  flag 1→0：只清标志（重力立即恢复）
每圈：累计 iters，每秒打 FLY rate N/s；dt>35ms 记 FLY lag（200ms 限频）；dt 上限 0.25s
候选发现：g_player_self 变化 → 记录进 g_seen[]，cached_is_player 判定 + 打 DIAG cand 日志（每个新指针只一次）
每 1 s（仅 flag==0）：DIAG cam / fwd / t1..tN（isMain 每候选只算一次）
DOWNCAP：g_dbg_seq 变化且距上条 ≥1 s → 一条日志
非自由移动时每 1.2 s：g_dbg_armed=1（让跳板捕获一次向下探测真实命中当模板）
flag==1：
  每 1 s 重选 me（QPC 计时，>0.5 ms 打 FLY pickms；变了 → me=best、haveY=false、haveXZ=false、打 FLY repick）
  g_player_self 变化且 cached_is_player → me = g_player_self
  me 存在：
    if (!haveY)  { flyY = logicPos.y; haveY = true; 打 FLY start y }
    if (!haveXZ) { flyX = logicPos.x; flyZ = logicPos.z; haveXZ = true; 打 FLY start xz }
    up = Space 按住；down = 左Ctrl 或 右Ctrl 按住；boost = 左Shift 或 右Shift 按住
    fspd = boost ? 30.0f : 6.0f
    if (down) flyY -= fspd * dt; else if (up) flyY += fspd * dt      ; Ctrl 优先
    WASD 水平：dir = (W-S)*fwdXZ + (D-A)*rightXZ 归一化 → flyX/flyZ += dir*fspd*dt（fwd 缓存 80 ms）
    读 curXBefore/curYBefore/curZBefore，统计 flk（|curYBefore−flyY|>0.05 上/下偏次数）；
      flyY−curYBefore>0.15 记 FLY dip；XZ 偏差>0.30 记 FLY xzdip
    logicPos.x/y/z = flyX/flyY/flyZ
    fallingSpeed = GRAV_COMP(1.333f);  remainingCoyoteTime = 0.5f
    teleportedThisFrame = 1;  softTeleportedThisFrame = 1
    每 500 ms：FLY mon（含 dev / flk / px / pz / boost / spd）+ FLY vis（相机 y − flyY）
```

- 速度：垂直与水平 6 m/s；按住 `Shift`（左/右）时 30 m/s（v59 起）。
- WASD 水平（v30 新增）：`fwd = Camera.main.transform.forward`；取 XZ 归一化 `fx,fz`；`right = (fz, −fx)`；`dx = mf*fx + mr*rx`，`dz = mf*fz + mr*rz`，归一化后 × fspd。
- v60 三轴钉：`flyX/flyY/flyZ` 全部由 fly_thread 维护并每圈写回 `logicPos`，不让游戏自身积分位置；松开方向键即停住（修掉 v59 松开后自走/漂移、抖动与升降失效）。
- 相机：`teleportedThisFrame/softTeleportedThisFrame` 每圈写 1（v39 起，v41 恢复，v60 沿用），由游戏自己把 root/视觉/相机同步到 `logicPos`；模块不直接写相机 Transform。
- v34 异步日志：`logf` 只把格式化好的一行拷进 **64 槽 × 1024 B 环形队列**（`SRWLOCK` 只包 memcpy），`log_flusher` 线程（`BELOW_NORMAL`）每次最多取 8 行批量 `WriteFile`；队满时丢弃并累计 `g_dropped`，由刷盘线程打印 `[LOGDROP N lines]`。文件句柄 `g_logh` 持久打开（v32 起），不再每行 `fopen/fclose`。
- v33 仪表字段：`FLY rate N/s`（每秒循环次数）、`FLY lag dt=..ms`（本线程 >35 ms 的圈）、`FLY dip`（游戏在两次写之间拉低 y >0.15 m）、`FLY pickms`（repick 的 QPC 耗时 >0.5 ms）、`FLY mon` 里的 `dev=curYBefore−flyY` 与 `flk=上偏/下偏`。正常上升/下降时 `dev≈∓0.053` 正好 = 6 m/s × 8.8 ms，是本圈**先更新 flyY 再读 curY** 的计步差，不是真掉。
- `fly_thread` 与 `DIAG` 都跑在同一个注入线程里（已 `il2cpp_thread_attach`）。

### 4.6 关键字段偏移表

`MovementComponent`（`Gameplay.Beyond.dll`）：

| 偏移 | 字段 | 说明 |
|---|---|---|
| `0x180` | `m_climbTransition` | 攀爬过渡 |
| `0x188` | `m_overrideLandingMode` | 落地模式覆写 |
| `0x194` | `m_lastContinuousPos` | 上一次连续位置 |
| `0x1a0` | `m_moveInput` | 输入 |
| **`0x1a8`** | **`m_logicPos`** | **逻辑位置 Vector3（钉 y / 移动 xz 都改这里）** |
| `0x1c8` | `m_velocityMixer` | 速度混合器 |
| **`0x1f8`** | **`fallingSpeed`** | **下落速度（每圈写 GRAV_COMP = 1.333，抵消重力冲量）** |
| `0x200` | `moveGait` | 步态 |
| `0x218` | `baseCollidableLayers` | 碰撞层 |
| `0x21c` | `terrainLayers` | 地形层 |
| `0x230` | `maxGroundSpeed` | 地面最大速度 |
| `0x254` | `m_inAirMaxHorizontalSpeed` | 空中最大水平速度 |
| `0x2a8` | `m_rootComp` | 根组件（CharacterRootComponent） |
| `0x2e8` | `currentFloor` | 当前地面信息 |
| `0x380` | `lastCollider` | 上个碰撞体 |
| `0x390` | `m_pivotHits` | 支点命中 |
| `0x398` | `blockGroundedMove` | 阻止地面移动 |
| `0x3bd` | `teleportedThisFrame` | 本帧传送 |
| `0x3f0` | `m_enabled` | 启用 |
| **`0x40c`** | **`m_remainingCoyoteTime`** | **土狼时间（每圈写 0.5f）** |

> 注：这些偏移只对 `CN_WIN_REL_1.7.2_C11793826` 这个版本 + 这个 assembly 有效；游戏更新后要重新 `dump_fields` 确认。

### 4.7 日志、构建与部署

**日志**：`%TEMP%\endfield_noclip.log`，常用关键字：

| 关键字 | 含义 |
|---|---|
| `======== worker started (v2), mode=dir ========` | 注入线程启动 |
| `PATCH-JMP CharacterCollisionSweep @ ... -> ... (abs, orig=...)` | 入口改写成功，orig 是 trampoline 拷贝 |
| `FLY toggled -> 1/0 (me=.. g_player_self=.. tmpl=..)` | 0 键切换 |
| `FLY pick / FLY player self / FLY start y=` | 选角、初始高度 |
| `FLY mon curY=.. flyY=.. fs=.. up=.. down=.. og=.. zr=.. dy=..` | 每 500ms 自由移动监控 |
| `FLY move mf=.. mr=.. fwdXZ=.. dir=.. pos=..` | v30 起水平位移日志（每 300ms） |
| `DIAG cam=.. fwd=..` / `DIAG t1..tN` | 每秒诊断（摄像机、候选人距离/朝向点积） |
| `DOWNCAP self=.. isMe=.. ret=.. dist=.. a5=.. flag=..` | 向下探测捕获（ret 是强制后的返回值） |
| `FLY rate N/s` | v33：自由移动线程每秒循环次数（实测 112–116） |
| `FLY lag dt=..ms` | v32：本线程某圈耗时 >35 ms（200 ms 限频） |
| `FLY dip curY=.. flyY=.. diff=.. up=.. down=..` | v32：游戏在我们两次写之间把 y 拉低 >0.15 m（300 ms 限频） |
| `FLY pickms=..` | v33：重选角色（`pick_player_from_seen`）的 QPC 耗时 >0.5 ms |
| `[LOGDROP N lines]` | v34：异步日志队列满时丢弃的行数（实测 0） |

**构建**：

```bash
cd endfield-free-movement
g++ -std=c++17 -O2 -shared -static \
    -o newdbg60.dll src/il2cpp_freemove.cpp src/sweep_tramp.S src/proxy_dbghelp.cpp -lwinmm -Wl,--kill-at
```

**部署 / 重启游戏**：

```powershell
Stop-Process -Name Endfield,UnityCrashHandler64 -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Copy-Item newdbg60.dll '游戏安装目录\dbghelp.dll' -Force
# 用官方启动器启动（鼠标点「开始游戏」，或脚本 SetForegroundWindow 后点击）
# 等约 60~70s 到标题屏 → 点「点击任意位置继续」→ 等约 55s 进世界
```

> 经验：给游戏发按键（`keybd_event`）前先 `SetForegroundWindow(gameHwnd)`；否则键会发给别的窗口（实测曾被其他窗口抢焦点导致整轮测试无效）。

---

## 5. 版本编年史

### 5.1 版本速览表

| 版本 | 时间 (12-27 ~ 12-31) | 一句话改动 | 实测结果 |
|---|---|---|---|
| `hgover.dll` | 12-27 21:46 | 最初编译的 hook 核心（`start_freemove_worker` 导出） | 代码可编译（外部路线被封后改走进程内） |
| `newdbg.dll` | 22:13 | dbghelp 代理第 1 版（仅 2 个导出） | 缺导出 → 「无法找到入口」 |
| `newdbg2–5` | 22:17–22:27 | 逐轮补齐 dbghelp 导出表、打通注入线程与 IL2CPP 解析 | 通过 loader，worker 在游戏进程里跑起来 |
| `newdbg6` | 22:29 | **方向模式 dir**：`CharacterCollisionSweep` 换跳板（绝对跳转），非向下探测返回 0 | 能走穿物体，但会掉下去 |
| `newdbg7–10` | 22:36–23:01 | 热键 0、速度调整（25/12 → 6 m/s）、保留 me 指针、软着陆取消 | 自由移动可稳定悬停 |
| `newdbg11` | 23:10 | 上升改左 Alt、下降左 Ctrl；关自由移动立即恢复重力 | 可用 |
| `newdbg12` | 23:16 | `FLY mon` 每 500ms 监控日志 | 全局诊断 |
| `newdbg13` | 23:24 | 每 8ms 写 `coyote=0.5`（防进入自由落体） | 悬停稳定性提升 |
| `newdbg14–16` | 23:34–23:44 | DIAG 候选枚举 / 每秒采样 / isMainCharacter + cam 偏移 | 能分辨调过 sweep 的各个对象 |
| `newdbg17` | 23:49 | 选角规则：`isPlayerControlled==1` 且离摄像机最近 + 500ms 重选 | 锁定正确角色 |
| `newdbg18` | 00:07 | 上升键 Alt→空格；去掉 `fallingSpeed/coyote` 回写（只留钉 y） | 方向模式 + 空格升 |
| `newdbg19` | 00:13 | 加 og/zr/dy 计数（判定走向分支） | 确认「向下走原版、其余返回 0」 |
| `newdbg20–21` | 00:34–00:39 | DOWNCAP 诊断、栈/缓冲对照转储 | 看清向下探测的返回值/结构 |
| `newdbg22` | 00:42 | 重新每圈写 `fallingSpeed=0`、`coyote=0.5` | 无短期改善 |
| `newdbg23` | 00:52 | 把向下探测的距离改大（改为 20.0m，同时改 `[rsp+0x28]` 与 `xmm0`） | ret 由 0 → 1（命中），hit 结构填好 |
| `newdbg24` | 00:56 | **虚拟地面**：命中后 `RaycastHit.distance=0`（探测距离仍 20 米） | 悬停 3 s 后 **崩溃** |
| `newdbg25` | 01:02 | 去掉所有内存转储（防崩溃）；**虚拟地面验证成功** | 悬停 25s+，20 张连拍稳定 |
| `newdbg26` | 01:16 | 强制 `get_isMovingOnGround→1`、`get_isInAir→0` | **悬停出现站姿**；WASD 被毁 |
| `newdbg27` | 01:30 | 探测距离 20 → **99999 m** | 站姿仍在，移动仍乱 |
| `newdbg28` | 01:41 | 撤 `get_isMovingOnGround` 补丁，只留 `get_isInAir→0` | 空中 WASD 仍乱 |
| `newdbg29` | 01:47 | 两个 getter 补丁全撤 → 回 v25 方案 | 地面高度 WASD 正常；**空中不跟镜头** |
| `newdbg30` | 02:00 | **自己做镜头相对空中 WASD** | 空中 W/D/A/S 方向正确 |
| `newdbg31` | 02:11 | **向下探测强制成功**（模板 + point/distance 伪造 + eax=1），探测距离改 3 m | 无地面也能悬停 ✔ |
| `newdbg32` | 21:53 | 持久日志句柄、`timeBeginPeriod(1)`+TIME_CRITICAL、DIAG 仅非自由移动、DOWNCAP ≤1/s、isPlayer 按指针缓存、相机朝向缓存 80 ms、`FLY rate/lag/dip` 仪表 | 无 >35ms 停顿；Space 0.5s +3.0 m（6 m/s） |
| `newdbg33` | 22:00 | 仪表：`FLY rate N/s`、`FLY pickms`、`dev/flk` 计数 | 干净窗口 112–115/s；lag/pickms/dip 全 0；确认 dev≈−0.053 是计步差 |
| `newdbg34` | 22:05 | **效率优化（功能不变）**：异步日志（64 槽环形队列 + `log_flusher`）、isPlayer/isMain 记忆化、跳板 SSE 拷贝 + 去掉入口多余写、代理导出指针记忆化、`-lwinmm` | 113–116/s；无 lag/dip/pickms/LOGDROP；升降 6.0 m/s、悬停、空中 WASD、0 关闭均正常 |
| `newdbg35` | 21:05 | 加相机高度仪表 `FLY vis camMinusFly`（compare `Camera.main.position.y − flyY`） | 用户复现：角色升 flyY 但相机停在 +2.5 m 左右 |
| `newdbg36` | 21:53 | 用 `p_class_from_namespace/name` 拆 `rootComp` 类全名 + 用 `g_m_getTransform` 探测 root | `rootComp` 是 `CharacterRootComponent` |
| `newdbg37` | 22:05 | 对 `rootComp` 做字段枚举 + 内存 dump（12 qword） | 得全字段：`m_mainCollider 0x1a0`、`m_mainRigidbody 0x1a8`、`m_rootCollidersHidden 0x1d0`、`replicatedCharInfo 0x1e0` 等 |
| `newdbg38` | 22:13 | 读 `m_mainRigidbody/m_mainCollider` 的 `get_transform→get_position` + `DOWNCAP orig` 仪表 | **角色 transform 确实 = flyY（在升）**；但 `Camera.main` 停在 271.4 不动 → 相机/视觉没跟上，即用户看到的“飞不上去” |
| `newdbg39` | 22:19 | **修复**：自由移动时每圈把 `me+0x3bd <teleportedThisFrame>` 和 `me+0x3be <softTeleportedThisFrame>` 置 1，逼游戏把 root/视觉/相机重新同步到 logicPos | 卡点原地开飞：Space 3 s→flyY 283.7 相机 285.8（camMinusFly 2.08）；再 Space 3 s→301.84；W 1 s Δ(5.36,−2.8)；Ctrl 1.5 s→292.78；0 关→落回 265.7；再开再飞同样跟随 ✔ |
| `newdbg40` | 22:35 | v34 轻量诊断 + 仅相机落后时脉冲 tele 标志 1.2 s | 相机仍卡 271.2（−13.2），脉冲无效 |
| `newdbg41` | 22:39 | v39 的 tele 标志每圈写 + 去掉 v37/v38 根节点/刚体转储 | 待修缮区 Space 4 s 升到 290.4，相机跟（cmf 1.4）；W/Ctrl/0 正常，自由移动中无 lag |
| `newdbg42` | 23:32 | 修切角色失效：每次 pick/repick 前清空 isPlayerControlled 记忆化缓存（g_ip_n=0） | 切换后 1 s 内重新扫描，选到新操控角色的 MovementComponent |
| `newdbg43` | 23:47 | 只写 softTeleportedThisFrame，不写 teleportedThisFrame | 相机卡在 271.1/271.7（camMinusFly −12.5）：软标志独木难支 |
| `newdbg44` | 23:51 | 仅在 toggle 后 1.5 s 内脉冲 tele+softtele（其余时间不写） | 脉冲期间镜头跟，脉冲结束立刻卡住（−16）→ 必须持续 |
| `newdbg45` | 23:55 | 去掉全部 tele 写入；启动时把 get_isMovingOnGround→0、get_isInAir→1 | 镜头平滑（camMinusFly 1.45→2.08 缓动），但落地后地面走路仅 1.9 m/s（被 getter 拖慢） |
| `newdbg46` | 23:59 | getter 改为按 `0` 开启时才 patch、关闭时恢复 | 首次自由移动镜头不跟（272.3，−15.9）：patch 需在载入前生效 |
| `newdbg47` | 00:03 | v42 方案 + 去掉 tele 写入 + 安装时即 patch 两个 getter、`0` 关闭时恢复原始字节、再开再 patch | 两次自由移动 camMinusFly 1.40→2.08 平滑收敛；mon dev=0.000 flk=0/0；关后地面 W 1.0 s 走 5.9 m 正常；切角色修复保留 |
| `newdbg48` | 00:16 | v47 + 下降（Ctrl）或快速下落时脉冲写 tele 标志 | 与 air getter 补丁冲突，相机连上升都不跟（−12.67）→ 回滚 v42 |
| `newdbg49` | 12-31 18:26 | v42 线 + 每圈把主相机 y 钉到 flyY+camOffY（`Transform.set_position`） | 上升/水平/下降数值正常，camMinusFly 恒 1.62；压掉相机缓动、固定偏移不准 |
| `newdbg50` | 18:43 | 只改 `fallingSpeed=GRAV_COMP`（修 0.05 m 抖动）+ 相机软同步每 16 ms 一步 | 悬停 dev=0.000 flk=0/0（抖动消失）；相机软同步被游戏每帧写回，无效（gap −9.67） |
| `newdbg51` | 18:47 | v50 + 相机接管（want 与 camY 差 > 0.6 后自持 camY 以 8 m/s 追 want 并 `set_cam_y`） | 数值正常、悬停稳；但与游戏相机抢 Transform → 角色接不上上升、画面抽搐、y 掉点 0.15–0.2 m，用户否掉 |
| `newdbg52` | 20:33 | v42 线 + 只加 GRAV_COMP（默认 dir），不碰相机 | 上升/下降/悬停/水平正常，camMinusFly 1.4–2.7 原生跟随；无相机写入代码 |
| `newdbg53` | 20:40 | 回到 v33 路线：不写 tele、不碰相机，只保留强制命中 + GRAV_COMP + FLY vis 诊断 | 190→294 m、升降与水平正常、相机跟随；「偶尔飞一小段上不去」未复现 |
| `newdbg54` | 20:50 | `0` 改用 `GetAsyncKeyState & 0x8000` 边沿锁存 + pick/repick 前清 isPlayerControlled 缓存 | 切白毛/金发干员后 `0` 可开飞；飞行中按 Q → 1 s 后 repick 新角色继续悬停 |
| `newdbg55` | 22:11 | 右 Ctrl 也算下降；Space 与 Ctrl 同时按住时 Ctrl 优先 | W+左Ctrl 2 s：y 247→236 且 xz 前进 12 m；右 Ctrl / 同时按住均下降 ✓ |
| `newdbg56` | 22:34 | 每圈写 `blockGroundedMove`(0x398)=1 阻断游戏自带着地移动（原值只在开飞时记） | W 速度变 6.02、松开即停；但首次开飞 me 为空没记原值 → 关飞后字段残留 1，落地走不动 |
| `newdbg57` | 22:38 | 按对象跟踪 blockGroundedMove 原值（换对象/关闭时还原）+ mon 加 px/pz/hs | 普通地面速度 6.0、松开即停、升降正常；复杂地形下游戏仍走别的路径自走（hs≈2.0），升降失灵 |
| `newdbg58` | 22:48 | 撤销 v56/v57；自己持有 flyX/flyZ，每圈写三轴 + `FLY xzdip` 诊断 | 室内基地：升 1.05→13.13、D/W 沿镜头方向、松开悬停 px/pz ±0.03、无 xzdip；相机 camMinusFly 1.05–1.72 |
| `newdbg59` | 23:00 | v58 + 按住 Shift（左/右）速度 6→30 m/s | Shift+空格 1 s：173.09→203.45（≈30.4 m/s）；Shift+W 1 s 走 27.6 m；Shift+Ctrl 0.8 s 降 ~30 m/s |
| `newdbg60` | 23:07 | 回 v42 线：每圈写两个 tele 标志 + 三轴钉（flyX/flyZ/flyY）+ GRAV_COMP + key0_edge + 切人清缓存 + Ctrl 优先 + Shift 30 m/s | 上升/下降/悬停/水平/低空/Shift 30 m/s 全部实测正常，camMinusFly 1.28–2.75 跟随，悬停 dev=0.000 flk=0/0，无 dip/xzdip/lag |

### 5.2 准备期：hgover.dll + README.md

- 2026-12-27 21:36 开始：先写了一堆探针脚本（`probe*.py`、`handlescan*.py`、`bypass_test*.py`、`thread_test.py`、`alloc_test.py`、`priv_test.py`）验证「外部能不能读写游戏内存」→ 全被 ACE 拦（数据见 §4.1）。
- 结论写成 `README.md`（可行性报告），主路线定为：**代理 DLL + 进程内 IL2CPP hook**。
- 第一份 hook 核心 `il2cpp_freemove.cpp` 编译成 `hgover.dll`（约 86 KB，导出 `start_freemove_worker`），等日后被代理 DLL 加载。
- 配合的元数据工具：`meta_scan.py / meta_scan2.py / meta_mc.py / pe_imports.py / verify_patch.py`。

### 5.3 注入载体阶段（newdbg ~ newdbg5）

**思路**：先让「我们的 DLL 被 Endfield.exe 加载」这件事跑通。选了 `dbghelp.dll` 这个名字（不在校验清单里、有多个模块依赖它 → 一定会被加载）。

| 版本 | 做的事 | 结果 / 学到的 |
|---|---|---|
| `newdbg` | 代理 dbghelp 第 1 版：只转发最基础导出（SymInitialize / SymFromAddr） | 直起 exe 报「无法找到入口」（Qt 的 WebEngine 要 SymGetSearchPathW 等） |
| `newdbg2` | 扫描全目录 DLL 的 dbghelp 导入表，补齐 Sym* / MiniDumpWriteDump 等 | ACE-Base64.dll 又要 `ImageDirectoryEntryToData` → 继续「无法找到入口」 |
| `newdbg3` | 导出补齐为「通用转发」列表（15 个）+ 处理 ACE 子目录的 DLL | 通过 loader，游戏能启动 |
| `newdbg4` | 启动方式改为**官方启动器**点开始（直接跑 exe 被 ACE 拒绝）；worker 线程跑起来 | 日志 `worker started (v2)` |
| `newdbg5` | IL2CPP 解析调通：找类、枚举方法、拿 methodPointer | 日志 `found via scan in Gameplay.Beyond.dll` |

> 教训：代理 DLL 的导出必须**把所有依赖模块的导入项全列上**（含 `AntiCheatExpert\ACE-Base64.dll`）；少一个就是「无法找到入口」。  
> 教训：直接 `Start-Process Endfield.exe` 会被 ACE 弹「请通过官方启动器打开游戏」→ 必须从启动器走。

### 5.4 跳板与方向模式（newdbg6 ~ newdbg10）

**v6（22:29）—— `dir` 模式确立**

- 之前先试过「图层模式」：hook `get_collidableLayers / get_overlapLayers / get_baseOverlapLayers` 让它们都返回 `get_walkableLayers` 的值（把碰撞层改成和可行走层一致）。结果：不无视障碍（只是把碰撞/地面一起改了）。
- 又试过 `code_sweep` / `code_all` 等「整个方法改成 `ret 0`」的原生补丁：
  - `code_sweep`：`SphereCollisionSweep` 直接返回 false → 无视障碍成功但会往下掉；
  - `code_all`：`CharacterCollisionSweep / CharacterCollisionOverlap / CharacterCollisionRaycast / SphereCollisionSweep / _CheckIfColliderValidForCollisions / _CheckCollisionForPush` 全改 `ret 0` → **直接掉进虚空**（白屏），证明向下/贴地探测必须保留。
- 于是有了 **dir 模式**：
  - `patch_jmp` 用 `rel32` 失败（`4262972715` 越界，GameAssembly 与 DLL 相距 >2GB）→ 改成绝对跳转 `mov rax, imm64; jmp rax`（14 字节，覆盖入口 5 条指令，跳板里重放）。
  - 只把 `CharacterCollisionSweep` 换成跳板：`dir.y < -0.3` 走原函数（真下降/接地保留），其余方向直接返回 0（无视障碍）。
  - 热键 `0` 开 / 关；速度 6 m/s。
- 首次效果：能穿过门/墙，但「上升/下降/悬停」不稳，会往下摔。

**v7–v10（22:36–23:01）—— 稳定性四处补丁**

- v7：修「关自由移动后重力不恢复 / 悬停状态不对」一类问题；`0` 切换时打印 `FLY toggled`。
- v8：用户要「更快」→ 上升 25 m/s、下降 12 m/s（`flyY ± 25*dt / 12*dt`）。测试上升很快成功。
- v9：用户反馈「之前速度够用，是空中按空格会失效」→ 根因：每次 `0` 开飞时把 `me` 清空，而空中 `g_player_self` 已被别的单位刷新 → 重新找不到玩家。修复：**保留 `me` 不清空**（只在首次 pick 或换人时更新），速度退回 6 m/s。→ 空中再次按空格能继续升，彻底稳定。
- v10：给 `fly_thread` 加「软着陆」：`0` 关闭后在下降段逐渐降速，让角色平稳落地（后面 v11 又改为关自由移动立即恢复重力，避免拖沓）。
- 注：这阶段 `me` 的语义从「g_player_self 的最后调用者」逐步改成「记住的玩家 MC」。

### 5.5 热键、日志与诊断（newdbg11 ~ newdbg17）

| 版本 | 改动 | 原因 / 结果 |
|---|---|---|
| `newdbg11` | 上升 左Alt、下降 左Ctrl；`0` 关闭立即恢复重力（去软着陆）；日志写 `fly thread started (0 toggle, LAlt up, LCtrl down)` | 用 Alt/Ctrl 规避与游戏空格键（跳跃）冲突（当时的选择） |
| `newdbg12` | `FLY mon curY/flyY/fs/up/down` 每 500ms 一条 | 能定量看「有没有掉」 |
| `newdbg13` | 每圈把 `m_remainingCoyoteTime`（+0x40c）写 0.5f，继续 `fallingSpeed=0`、`pos.y=flyY` | 减少自由落体状态；但仍偶有 dip |
| `newdbg14` | 新增 DIAG：`g_seen[]` 枚举所有调过 sweep 的 MovementComponent（地址、类名、isPlayerControlled、位置） | 发现「g_player_self 会变」——周围角色也会调 sweep |
| `newdbg15` | DIAG 每秒输出 `cam / fwd / t1..tN`（与摄像机距离、点积） | 能判断哪个候选是画面中央的操控角色 |
| `newdbg16` | 加入 `Camera.main.transform.forward`、`get_isMainCharacter` 尝试 | `isMainCharacter` 在这些类上找不到（-1），但 fwd 可用 |
| `newdbg17` | **选角规则**：`isPlayerControlled==1 && 离摄像机最近`；每 500ms 重选（`FLY repick`） | 修「锁错角色」；锁定正确后 Alt 升 6m/s 实测通过 |

> 期间还保留了 `DIAG cand#N ... isPlayer=0/1 rootclass=... pos=...` 的候选日志——后面 v30/31 选角仍靠它。

### 5.6 虚拟地面（newdbg18 ~ newdbg25）

这一段从「用户的一句话」开始：**“如果没法不掉下去的话…给我个快捷键控制方向，上下前后左右，能让我自由移动。”** 重心从「滑行」转向「完整自由移动」。

**v18（00:07）—— 换键 + 去掉垂直写回**

- 上升键 左Alt → **空格**（用户要求）。
- 删除 `fallingSpeed=0`、`coyote=0.5` 的每圈回写，只留 `pos.y = flyY`。
- 行为测试：悬停 15s 稳定；空中按空格能再升；下降也正常。**问题**：关闭后（0）再开的过程中偶尔不灵（`me` 又被清空的 bug），v19 修。

**v19（00:13）—— 分支计数**

- 在跳板里加 `g_dbg_orig`（走原函数的次数）、`g_dbg_zero`（返回 0 的次数）、`g_dbg_dy`。
- 实测：非向下（`dy=1` / `0`）→ `zr` 增（返回 0，无视障碍）；向下（`dy=-1`）→ `og` 增（走原版）→ 证明方向判据正确。
- 顺手测了无视障碍：按 0 之后 W 走进墙 → 屏幕全黑（在墙体内部）。

**v20–v24 —— 「向下探测」的侦察与虚拟地面**

| 版本 | 改动 | 发现 |
|---|---|---|
| `v20` | 在跳板保存向下探测的结果：`g_dbg_ret`(eax)、`g_dbg_dist`(xmm0)、`g_dbg_a5`([rsp+0x28])、`g_dbg_self`；配 `DOWNCAP` 日志；flag=0 时用 `g_dbg_armed` 武装一次捕获 | 向下探测的返回值 ret 在「没命中」时是 0 |
| `v21` | 抓栈/缓冲内容（`STK`、`BUF A/B/C`） | 反推出 RaycastHit 结构布局 |
| `v22` | 恢复每圈 `fallingSpeed=0`、`coyote=0.5` | 仍然 fs=-80、会掉（游戏每帧覆盖） |
| `v23` | **把向下探测的距离从 20 改成…调大**（调用者栈上的 `[rsp+0x28]` 与 `xmm0` 一起改；最终值 99999 m 是 v27 才定的）| 距离变大后 ret 变 1：**命中**，hit 结构填好（point ≈ 下方 7.9 m 的地面） |
| `v24` | **虚拟地面**：命中后把 `RaycastHit.distance`（+0x1c）写成 0 | 悬停 3 秒成功，随后 **Endfield.exe 崩溃** |

**v24 崩溃复盘**（重要教训）：

- 事件查看器：Application Error 1000，faulting module **dbghelp.dll**，exception **0xc0000005**，offset 0x4ac3（即我们的代码）。
- 判断：asm 里为了诊断对「不确定的栈指针」做了 BUF/STK/HITHEX 内存转储 → 读到非法地址 → 崩。
- 之后所有转储都删掉了，运行版只留必要逻辑。

**v25（01:02）—— 极简版虚拟地面，验证成功**

- 重写 `sweep_tramp.S` 为极简 v25：
  - flag=0：向下探测原函数；成功时把 RaycastHit 存成模板。
  - flag=1：向下探测 → 距离扩到 99999 → 若命中，`distance=0`（看起来「脚下就是地面」）；其它方向返回 0。
  - 没有再转储、没有复杂逻辑。
- 实测：抬到 y=265.888，松手 **curY==flyY 稳定 25 s+**；fs 只在 0 与 −1.333 之间（无 dip）。
- 之后连拍 20 张截图（约 1 秒 1 张）：角色悬空不动；空格升 0.8s → 270.692 停住；Ctrl 降 0.8s → 265.772 停住；`0` 关 → 落地。
- 写 `NEXT_NOTES.md`、`USAGE.md`（v25）。
- MD5：`D593972E9C81FA3A1C539DB9F6DD4167`。

### 5.7 站姿实验（newdbg26 ~ newdbg29）

**v26（01:16）—— 想「踩在天上」**

- 方向：让游戏把角色当成「在地面」。直接改 Boolean getter 的代码返回常量：
  - `get_isMovingOnGround` → **恒 1**
  - `get_isInAir` → **恒 0**
- 效果：**悬停时真的变成站姿了**（`shot_g26_d_hover.png`）——「像踩在天上」。
- 代价：WASD 坏了。实测 W 0.8s 只挪 0.5 m；D 方向偏；`og/zr` 计数几乎不涨（地面移动分支跑歪了）。且移动 / 下降途中又会切回下落姿。
- MD5：`BC65513254364DA6D009288B6FFAC5B1`。

**v27（01:30）—— 探测 99999 米**

- 用户：“自由移动中把向下探测的距离改成 99999 米”。
- `sweep_tramp.S` 里 `[rsp+0x28]` 与 `xmm0` 都设成 `0x47C34F80`（=99999.0f）。
- 实测 Space 1.6s：257.99 → 267.71；站姿仍在；WASD 仍乱。MD5：`9239DAF4DFAAD1117CAB1A7DD4445D66`。

**v28（01:41）—— 只撤一半**

- 判断 `get_isMovingOnGround` 是 WASD 乱的元凶，撤掉它，只留 `get_isInAir→0`。
- 实测：W 0.8s 3.0 m（方向对 fwd）、D 1.0s 2.5 m 向右 → **地面高度 OK**；但空中仍不行（见 v29 分析）。MD5：`8C4583FE7FDD1AEFEE3F7104EB9402D2`。

**v29（01:47）—— 全撤，回到纯 sweep 方案**

- 两个 getter 补丁全撤（日志 `v29: grounded getter patches disabled`）。
- 地面高度实测（flag=1，y≈282.5）：W 1.0s 位移 (3.8, 4.8) = 6.1m 沿 fwd (0.606,0.776)；S 反向；空格 1.2s +7.2m 悬停；Ctrl 0.8s 降 4.6m；`0` 关落地。**站姿没了，但 WASD 正常。**
- 之后用户澄清：是「按完 0 再空格飞到天上以后，WASD 没法控制方向」。→ 空中实测（y≈285.6）：W 1.0s 仅 +x 2.3 m；D −x 2.6 m；S −x 1.9 m；A ≈ −fwd → **游戏自身的空中移动不吃镜头方向**（地面高度才吃）。MD5：`54B7C316DC1A10362273A2FF160C37C7`。

**结论（此阶段）**：`get_isMovingOnGround`/`get_isInAir` 是「站姿」的开关，但也是移动状态机的开关，强行改它会连带毁掉移动；而空中 WASD 的问题其实是游戏自家空中移动方向的 bug/限制。

### 5.8 空中 WASD 与强制命中（newdbg30 ~ newdbg31）

**v30（02:00）—— 自己实现镜头相对水平自由移动**

- 在 `fly_thread` 里加：读 `W/A/S/D`（`GetAsyncKeyState & 0x8000`）→ `mf = W−S`，`mr = D−A`；
  - `fwd = get_cam_fwd()`（Camera.main.transform.forward），取水平 `(fx, fz)` 归一化；
  - `right = (fz, −fx)`；`dir = normalize(mf*fwd + mr*right)`；
  - `pos.x += dir.x * 6 * dt`，`pos.z += dir.z * 6 * dt`；每 300ms 打 `FLY move` 日志。
- 实测（悬停 y≈289.6）：W 1.0s 位移方向 (0.514,0.857) ≈ 镜头前 (0.443,0.896)；D 1.0s 位移 (7.4,−3.8) 方向 (0.89,−0.46) ≈ 镜头右 (0.90,−0.44)。**方向修好。**
- 注意：游戏自身的空中位移还会叠加（D 时实测约 8 m/s），且仍无站姿。MD5：`0A49D319ADE03E7F57380ECAA7C477E4`。

**v31（02:11，v31 线最终版）—— 向下探测强制成功**

- 用户：“游戏中有一些地方没有地面，所以把探测距离改成 99999 米也没用。所以我想要强制为探测成功。”
- 实现（`sweep_tramp.S`）：
  1. **地面时（flag=0）**：任何一次成功的向下探测，把 `RaycastHit`（0x48 字节，9 个 qword）存为模板 `g_hit_tmpl`，置 `g_hit_tmpl_ok=1`。
  2. **自由移动中（flag=1）**：探测距离只给 **3.0 m**（`0x40400000`）→ 升空后原函数必然 miss（ret=0），走的就是「无地面」路径。
  3. 返回后（**无论 ret 是否为 0**）：
     - `ret==0` 时，把模板整块拷进调用者的 `RaycastHit`；
     - 把 `point`(+0x00..0x08) 写成 `(mc->logicPos.x, mc->logicPos.y − 0.01, mc->logicPos.z)`，`distance`(+0x1c)=0；
     - `eax` 强制写 **1**（成功），`g_dbg_ret` 记 1。
- 新增 asm 符号 `g_mc_self`（入口 `rcx` 保存的 this）、`g_hit_tmpl[9]`、`g_hit_tmpl_ok`（定义在 cpp）。
- 实测（02:14，广场上空 ~9 m，y=291.575）：`curY==flyY` 稳定；`DOWNCAP ret=1`；空中 W 1.0s：位移 (1.9,−4.3) 方向 (0.404,−0.914) ≈ fwd (0.392,−0.903) ✔。
- 结论：**即使正下方完全没地面，也能悬停 + 升降 + 空中 WASD**。姿态依旧是下落姿。
- MD5：`D6AD69959D8F9294E3F535D016F919E4`（534293 字节）。

---

### 5.9 卡顿排查与整体效率优化（newdbg32 ~ newdbg34）

**v32（21:54）—— 先削掉自由移动线程上的阻塞点（诊断版）**

- 用户反馈“上升和下降有的时候会卡那么一下”。旧日志统计（448 条 mon）只看到 2 个 stall 区间，且都伴随按键中途变化，无法定位；于是给自由移动线程加仪表再查。
- 改动（`il2cpp_freemove.cpp`）：
  1. `logf` 改为**持久 HANDLE**（`CreateFileA(FILE_APPEND_DATA)` + InterlockedCompareExchange 单例 + `WriteFile`），不再每行 `fopen/fclose`；
  2. `timeBeginPeriod(1)` + `SetThreadPriority(THREAD_PRIORITY_TIME_CRITICAL)`：默认 15.6 ms 定时器粒度会让 `Sleep(8)` 实际睡 ~15.6 ms；
  3. 本线程 `dt > 0.035 s` 记 `FLY lag dt=…ms`（200 ms 限频），`dt` 上限 0.25 s；
  4. 自由移动中不打每秒 DIAG（`&& !g_fly_flag`），DOWNCAP 限 1 条/秒，repick 500→1000 ms；
  5. `g_player_self` 的 isPlayer 结果按指针缓存（checked[128]），不再每 8 ms `runtime_invoke`；
  6. 相机朝向 `get_cam_fwd()` 结果缓存 80 ms（原来是每圈 3 次 runtime_invoke）；
  7. 新增 `FLY dip`：`flyY − curYBefore > 0.15` 时记一行（300 ms 限频）。
- 实测（22:00 一段含人工按键干扰的窗口）：Space 段 flyY 220.0→238.0（+3.0/0.5 s = 6 m/s），LCtrl 段 238.0→220.0；窗口内 0 条 `FLY lag`、0 条 `FLY dip`；lag 只出现在加载期。

**v33（22:00）—— 仪表化量化**

- 加 `FLY rate N/s`（每圈 iters 计数）、`FLY pickms=…`（repick 的 QPC 耗时，>0.5 ms 才打）、`dev=curYBefore−flyY` 与 `flk=上偏/下偏` 计数（阈值 ±0.05）。
- 干净窗口实测（22:04:09–18，选中角色 `…5a80`，start y=220.00）：
  - 速率 **112–115 /s**；`FLY lag` 0 条（从无 >35 ms 的停顿）；`pickms` 0 条（repick <0.5 ms）；`FLY dip` 0 条；
  - 上升 3 s：220.00 → 238.05（6.0 m/s 整）；下降 3 s：238.05 → 220.00；
  - `flk` 显示上升时 ~47 次/0.5 s 的 `dev=−0.053`、下降时 `dev=+0.054`：量值正好 = 6 m/s × 8.8 ms，是**本圈先把 flyY 加了 6·dt 再读 curY** 造成的计步差，不是真的掉。`curYBefore` 恒等于上一圈的 flyY → 游戏没有在两次写之间改动 y。
  - 唯一真实的“多出来”的位移：按空格那一瞬游戏自己的跳跃 impulse 会写 `fs≈+7.6` 并把 y 推高 ~0.2 m，随后被下一圈钉回（单次，25 ms 级）。

**v34（22:05）—— 效率优化，功能不变**

| 位置 | 优化前 | 优化后 |
|---|---|---|
| `logf`（il2cpp_freemove.cpp） | 调用线程自己做 `vsnprintf` + `WriteFile`（自由移动线程是 TIME_CRITICAL，写文件时可能压住游戏线程） | 调用线程只格式化到栈缓冲并拷进 64 槽环形队列（`SRWLOCK` 只包 memcpy）；`log_flusher` 线程（BELOW_NORMAL）`WaitForSingleObject` 唤醒、每次最多取 8 行批量 `WriteFile`；队满丢弃并记 `LOGDROP`（不阻塞调用者） |
| isPlayer 判定 | 每次 `il2cpp_runtime_invoke` | `cached_is_player()` 按指针记忆化（pick / 每圈候选比对共用） |
| DIAG isMain | 每秒对每个候选 `find_named`+`runtime_invoke` | 每候选只算一次（`g_seen_isMain/…Known`） |
| `sweep_tramp.S` 入口 | 每次 sweep 3 个全局写 | 去掉 `g_mc_self` 写（移入 `.Ldown_capture`），只剩 `g_player_self`、`g_dbg_dy` 两写 |
| 模板拷贝 | 9 次 qword 循环 | 4×`movdqu`(xmm2–5，Windows x64 易失) + 1 qword；函数 `.p2align 4` |
| `proxy_dbghelp.cpp` | 每次转发都走 `LoadLibraryW` 判空 + `GetProcAddress` | 每导出静态 `_fn` 记忆化；`g_real` 用 `InterlockedCompareExchangePointer` 单例加载 |
| 构建 | — | 加 `-lwinmm`（`timeBeginPeriod`） |

- 功能等价性核对：`sweep_tramp.S` 的所有分支/常量（−0.3f、3.0f、0x1c、0.01f、强制 eax=1、模板捕获条件）与 v31 逐条一致；`fly_thread` 的按键、速度(6 m/s)、刷新/重选策略、钉 y / 清零 fallingSpeed / 刷新 coyote 均未改。
- 实测（22:08，v34）：速率 113–116/s；无 `FLY lag`/`FLY dip`/`pickms`/`LOGDROP`；上升 3 s 220.00→238.05；下降 3 s →220.00；悬停 2 s curY=238.048 不变；空中 W 1 s → `dir=(−0.26,−0.96)` = 镜头前向 XZ `(−0.262,−0.965)`；D 1 s → `dir=(−0.96,0.26)` = 右向；0 关闭落地正常。
- MD5：`2BD86BADDADF145A1C34DEFE57AB7AB9`（540360 字节）。

### 5.10 “飞一小段就飞不上去”排查与修复（newdbg35 ~ newdbg39）

**现象**（用户 m03063 / m03164）：按 `0` 开自由移动后能升高一段，但继续按 Space 时角色/镜头好像顶住，飞不上去。

**排查过程**

| 版本 | 加的仪表 | 结论 |
|---|---|---|
| `newdbg35` | 每 0.5 s 打 `FLY vis cam=… camMinusFly=…`（`Camera.main.position.y − flyY`） | 复现时 flyY 一路 265.8→316.3 在涨，但 `cam` 从 267.9 涨到 270.4 就**恒定**（camMinusFly 到 −28） |
| `newdbg36` | 拆 `rootComp` 类全名 | `Beyond.Gameplay.Core::CharacterRootComponent`（纯 C# 类，不是 `UnityEngine.Component`，所以 `get_transform` 抛异常） |
| `newdbg37` | 枚举 `CharacterRootComponent` 字段 + dump 12 个 qword | 字段：`m_mainCollider 0x1a0`、`m_mainRigidbody 0x1a8`、`m_overlapMono 0x1b0`、`m_headLabelAttach 0x1b8`、`m_hiddenUINodes 0x1c0`、`m_mainColliderActiveBeforeHide 0x1c8`、`m_rootCollidersHidden 0x1d0`、`isServer 0x1d8`、`replicatedCharInfo 0x1e0` |
| `newdbg38` | 对 `m_mainCollider/m_mainRigidbody` 调 `get_transform→get_position`；`DOWNCAP` 加 `orig=`（原函数真实返回值） | **角色 transform 的位置 = logicPos = flyY**（确实在升），但 `Camera.main` 停在 271.4 不动 → 不是“角色没升”，而是**相机（视觉跟随）没跟着根节点重新同步** |

**修复（newdbg39）**

`MovementComponent` 里有 `get_teleportedThisFrame/set_teleportedThisFrame`（`<teleportedThisFrame>k__BackingField` @ **0x3bd**）和 `softTeleportedThisFrame`（@ **0x3be**）。
`fly_thread` 里 `pos[1] = flyY; fs=0; coyote=0.5` 之后每圈多写两字节：

```cpp
if (g_tele_off != (size_t)-1)     *(unsigned char*)((char*)me + g_tele_off) = 1;
if (g_softtele_off != (size_t)-1) *(unsigned char*)((char*)me + g_softtele_off) = 1;
```

偏移在 `dir` 模式安装时用 `find_field_off(klass, "<teleportedThisFrame>k__BackingField")` 找到并打日志 `v39: tele off=0x3bd softtele off=0x3be`。

**实测（22:22–22:24，待修缮区传送点旁，此前 v38 在此必卡）**

- `0` on → W 点按 → Space 3 s：flyY 265.67→283.73，`cam` 267.9→285.8（camMinusFly 1.44→2.08）✔
- 再按 Space 3 s：→ 301.84，cam 303.9（camMinusFly 2.08）✔ 不再“飞一段就飞不上去”
- 空中 W 1 s：(−807.61,−371.18)→(−802.25,−373.98)，Δ=(5.36,−2.8) ≈ 镜头前向；obj0 dy=0.00 ✔
- 左 Ctrl 1.5 s：301.84→292.78，cam 294.6（camMinusFly 1.86）✔
- `0` off → 落回地面 y=265.7；再 `0` on → Space 2.5 s：→ 280.76，cam 282.6（camMinusFly 1.88）✔
- 再 Space 2 s → 292.84（cam 294.7 跟随），Ctrl 1 s → 286.81（cam 288.7 跟随）；`0` off 落地 265.7 ✔
- DLL MD5：`E6AF9CD8CD9BDCD40FC7E04963A020D5`（542600 字节）。


---

### 5.11 相机同步实验：tele 标志、getter 补丁与备份错位（newdbg40 ~ newdbg48）

v39 写到 `teleportedThisFrame` / `softTeleportedThisFrame` 之后镜头能跟上了；随后几天都在试「能不能不写 tele、或者少写 tele、或者改用 getter 补丁让相机自己走原生逻辑」，同时修掉切角色失效。

| 版本 | 改动 | 实测 / 结论 |
|---|---|---|
| `newdbg40` | v34 轻量诊断；只在相机落后（`flyY − cam.y > 6`）时写 tele + softtele 1.2 s | 相机仍卡在 271.2（camMinusFly −13.2），脉冲无效 |
| `newdbg41` | 回到 v39 的「每圈写两个 tele 标志」+ 轻量 `FLY vis` 日志，删掉 v37/v38 的根节点/刚体转储 | 待修缮区 Space 4 s 升到 290.4，相机跟随（cmf 1.4）；W / Ctrl / 0 正常，飞行中无 lag |
| `newdbg42` | v41 + 每次 pick/repick 前 `g_ip_n = 0` 清空 isPlayerControlled 记忆化缓存 | 修掉「切换干员后飞行失效」：切换后 1 s 内重新扫描，选到新操控角色的 MovementComponent |
| `newdbg43` | 只写 `softTeleportedThisFrame`，不写 `teleportedThisFrame` | 相机卡在 271.1 / 271.7（cmf −12.5）：只写 soft 独木难支 |
| `newdbg44` | `0` 开启后 1.5 s 内脉冲写两个 tele 标志，其余时间不写 | 脉冲期间镜头跟，脉冲结束立刻卡住（−16）→ 必须每圈持续写 |
| `newdbg45` | 删光 tele 写入；启动时把 `get_isMovingOnGround → 0`、`get_isInAir → 1` 常驻补丁 | 镜头平滑缓动（cmf 1.45→2.08），但落地后地面走路被拖慢到 1.9 m/s |
| `newdbg46` | getter 改为只在 `0` 开启时 patch、`0` 关闭时恢复原始 11 字节 | 首次飞行镜头不跟（272.3，−15.9）：patch 需要载入前就生效 |
| `newdbg47` | v42 方案 + 去掉 tele 写入 + 安装时即 patch 两个 getter、`0` 关闭时恢复、再开再 patch | 两次飞行 cmf 1.40→2.08 平滑收敛，mon `dev=0.000 flk=0/0`，关闭后地面 W 1.0 s 走 5.9 m；但用户实测下降失灵、角色下方无真实地面时升降也失灵 |
| `newdbg48` | v47 + 下降（Ctrl）或 `fs < −5` 时脉冲写 tele 标志 | 与 air getter 补丁冲突：相机连上升都不跟（cmf −12.67）→ 失败，回滚 v42 |

#### v48（未采用，已回滚 v42）

- 用户反馈 v47：上升 OK，但下降时相机不跟（camMinusFly 冲到 -16~-32）、角色下方没有真实地面时升降失灵。
- v48 尝试：v47 基础上，下降（LCtrl）或 fs<-5 时临时写 tele/softtele 标志拉相机；实测无效（air getter 补丁 + tele 标志冲突，相机连上升都不跟，camMinusFly -12.67）。
- 已回滚部署 newdbg42.dll（MD5 A1E2CB013AA2B7181D7260FFC7541DD5，541526 B）。v47 的平滑相机方案保留在 newdbg47.dll。

#### v42d → v42f（默认模式固定为 dir + 备份错位修正）

- 现象：游戏校验完整性后 %TEMP%\endfield_noclip.mode 被清掉，DLL 的 read_mode() 默认回退到 "layers"，旧模式不启自由移动线程 → 按 0 无效。
- v42d（17:36）：把一份备份（当时以为是 v42 源码，实为 `il2cpp_freemove.v43.bak.cpp`）的 `read_mode()` 改为固定返回 "dir"，不再依赖临时模式文件。
- 产物：newdbg42d.dll（541574 B，MD5 FC04489DA1FE5D4D85A05647F5B4A77B），已部署为游戏目录 dbghelp.dll。
- 实测：删除 mode 文件后启动，日志 mode=dir、PATCH-JMP、fly thread started；0 + 空格 1.2s：flyY 189.52→196.76、悬停 curY==flyY，0 关闭正常。

- **备份错位修正（18:05）**：17:36 编 `newdbg42d.dll` 时用的是 `il2cpp_freemove.v43.bak.cpp`（23:47:17 存），但该备份是在 `patch_v43.py` 改完之后才拷的：里面是 **v43** 的「只写 softTeleportedThisFrame」，而不是 v42 的「teleportedThisFrame + softTeleportedThisFrame 都写」。
  表现就是用户报的「水平移动 + 上升/下降 同时按之后，后面升/降不灵」，所以 42d 不是 v42。
- 真正的 v42 源码 = `il2cpp_freemove.v41.bak.cpp`（v41 状态，存于 22:39:22，含 v41 两标志都写）+ `patch_v42.py` 的两处 `g_ip_n = 0;`（`make_v42true.py` 生成 `il2cpp_freemove.v42true.cpp`）。
  用它 + 原文件名 `il2cpp_freemove.cpp` + 原构建命令重编 → 541526 B，与原 `newdbg42.dll` 逐字节只差 8 字节（PE 头 TimeDateStamp@0x88），代码完全一致 → **v41.bak + patch_v42 就是 v42 的原始源码**。
- 最终版 `newdbg42f.dll`（541574 B，MD5 `8C9C3FAC8265D1A96B62BB511939100D`）= v42 原始源码 + `read_mode()` 恒返回 "dir"（不再依赖 `%TEMP%\endfield_noclip.mode`）。
- 实测 18:10（进世界 y=173.15）：0 开 → W+空格 同时 1.55 s：flyY 173.15→187.13（camMinusFly 0.5~1.5，相机跟随）→ 松开 W → 再空格 1.2 s：187.13→194.32 → 左Ctrl 1 s：194.32→188.30 悬停稳定；WASD 水平 6 m/s 正常。
- 备份：`newdbg42.a1e2.orig.dll`（原 newdbg42.dll 原件，A1E2CB01…）；`il2cpp_freemove.v43dbad.bak.cpp`（v43 源码）；`il2cpp_freemove.v42true.cpp`（v42 源码，未改 read_mode）；当前 `il2cpp_freemove.cpp` = v42 + read_mode→dir。

---

### 5.12 newdbg49：基于 v42 的相机纵向锁定

- **用户反馈**（m04129）：以第 42 版为基础修「水平移动 + 竖直移动同时用时，之后竖直移动失效」；认为 v42 相机没问题。
- **实测定位**（v42f / 源码 = 真 v42 + read_mode 默认 dir）：自由移动中 `flyY`（m_logicPos.y）以 6 m/s 正常上升、WASD 水平位移也正常，
  但 `Camera.main.transform.position.y` 只跟一小段就停住（例：18:19 测试 flyY 173.15→209.2，相机停在 178.9，camMinusFly 到 −30；
  角色碰撞体 transform 仍跟 flyY）。即「上不去」是**相机不再跟竖直**，角色本身在升。游戏这套相机只在角色「着地」时才跟 y。
- **修法（不动 v41/v42 的双 tele 标志、不动自实现的镜头相对 WASD）**：`fly_thread` 里 flying 时每圈若 `|camY − (flyY+camOffY)| > 0.02`
  就调 `UnityEngine.Transform.set_position`（il2cpp_runtime_invoke，值类型参数传 `float v[3]` 指针）把主相机 y 钉到 `flyY + camOffY`。
  `camOffY` 在每次按 0 开启时实测（camY − flyY，限 0.5–6.0，否则用 2.24 默认）；关闭 0 后不再写相机，恢复游戏自身相机。
  启动日志 `DIAG api: ... setPos=...`；运行日志 `FLY camlock on off=1.62` / `FLY camlock want=.. cam=.. ok=1`。
- **实测**（18:26，蘑菇图，pid 14812）：0 开 → 按住空格 2.6 s + W 2.2 s + Ctrl 1.5 s：flyY 173.01→210.8（+37.8 m），
  `camMinusFly` 全程 1.62 不变（相机紧跟），W 时 pos x/z 沿 fwdXZ 移动同时 y 持续上升；空格+Ctrl 同按互相抵消（6−6=0，原逻辑）；
  按 0 关后角色落回 173.3，相机回到 175.3（正常）。
- **文件**：`newdbg49.dll` 542698 B，MD5 `B3FF53D3AADEFF1A0A74C41A810646E9`，已部署为 `游戏安装目录\dbghelp.dll`；
  源码 `il2cpp_freemove.cpp`（v42true + read_mode→dir + v49 camlock）、`sweep_tramp.S`、`proxy_dbghelp.cpp`。
  备份：`il2cpp_freemove.v42f.bak.cpp`。

---

### 5.13 newdbg50 / newdbg51：竖直抖动修复与相机软接管

- **用户反馈**（m04255 / m04258）：v42 竖直自由移动时角色会上下抖动，要求一并修掉。
- **抖动根因**：`fly_thread`（117 Hz）每圈把 `m_logicPos.y` 钉回 `flyY`，而游戏自己的 movement tick 在间隙里加一次重力（`fallingSpeed` ≈ -1.333 每 tick）并用它积分 y，把 y 拉下约 0.05 m。两个写入者互斗 → y 在 `flyY` 与 `flyY-0.05` 间高频抖（日志 `dev=-0.051 flk=0/59`）。
- **v50 抖动修复**：把 `fallingSpeed` 的写入值从 `0.0f` 改为 `GRAV_COMP = 1.333f`（抵消游戏每帧加的重力冲量）。实测（18:46，雪地，pid 1598）悬停时 `dev=0.000 flk=0/0`（v42 为 -0.051/59）→ 游戏不再把 y 拉下去，抖动消失；上升/下降中 `dev=±0.051` 只是 flyY 每圈步进（8.5 ms × 6 m/s）的滞后，不是抖动。
- **v50 相机**：软同步每 16 ms 只在 `|gap|>0.6` 时 `set_cam_y(camY)` 一步，但游戏相机每帧把 y 写回 → 无效（gap 一直 -9.67）。
- **v51 相机接管**（最终版）：`|want-camY| <= 0.6 m` 时完全交给游戏相机；一旦超过 0.6 m（游戏相机停止跟竖直）就进入 `camTake`：以自身 `camY` 从当前相机 y 出发，每圈最多 8 m/s 追 `want = flyY + camOffY`，`set_cam_y(camY)`。日志 `FLY camsoft on off=..` / `FLY camtake gap=.. cam=.. want=..` / `FLY camtake cam=.. want=.. gap=0.00`。
- **v51 实测**（18:50--18:51，雪地，pid 15928）：0 开 → 空格 3.5 s：flyY 189.9→210.5，cam 原生跟随（camMinusFly 1.38--1.42）→ 悬停 dev 0.000 → Ctrl 3.2 s 下降到 192.9：18:50:59.824 `camsoft gap=-0.61` 触发 `camtake`，此后 cam=want、gap=0.00（camMinusFly 1.57）→ 空格 2.5 s 升到 206.3（同样 gap 0.00）→ W+空格 1.5 s 同时：y 持续 +6 m/s、x/z 沿 fwdXZ (0.443,-0.897) 6 m/s → 0 关：落回地面，角色正常（截图 shot_v51_d_landed.png）。
- **文件**：`newdbg51.dll` 543210 B，MD5 `66F0D725E4B3907E282C71272A76D078`，已部署 `游戏安装目录\dbghelp.dll`；`newdbg50.dll` DC936C0D22B4D1A4F6E292D2097450C2（中间版）。源码 `il2cpp_freemove.cpp` = v42true + read_mode→dir + GRAV_COMP + camtake；`sweep_tramp.S`、`proxy_dbghelp.cpp` 未改。

---

### 5.14 newdbg52：v42 线 + 只加 GRAV_COMP，不碰相机

- **背景**：v51 的相机接管（每圈 get_cam_pos + set_cam_y，118 次/秒的 runtime_invoke）导致画面抽搐、y 出现 0.15–0.21 m 掉点（fs=-5.717），用户反馈「角色没法接着上升、相机抽搐」。19:42 退回 v42f 后用户同意再试最保守方案。
- **做法**：以 `il2cpp_freemove.v42true.cpp` 为底（= v42 源码），只做两处改动：① `read_mode()` 空文件时默认 `"dir"`（不依赖 mode 文件）；② `fallingSpeed` 写入值 `0.0f` → `GRAV_COMP 1.333f`。**没有任何相机代码**（无 set_cam_y / camtake / camlock；源码确认 set_cam_y、camtake 均不存在），sweep_tramp.S / proxy_dbghelp.cpp 未动。源码另存 `il2cpp_freemove.v52.cpp`，v51 源码存 `il2cpp_freemove.v51.bak.cpp`。
- **构建**：`g++ -std=c++17 -O2 -shared -static -o newdbg52.dll il2cpp_freemove.cpp sweep_tramp.S proxy_dbghelp.cpp -lwinmm -Wl,--kill-at` → 541526 B，MD5 `EDCFF5E7D484BD82606BE2C9FD537B34`；部署后无 mode 文件也正常（日志 mode=dir、PATCH-JMP、fly thread started，pid 12692）。
- **实测 20:36**（雪地，toggle 20:36:07.5，start y=190.32）：
  - 空格 3.5 s：flyY 190.32→210.83（+20.5 m，6 m/s），**相机原生跟随** `camMinusFly 1.40–1.45`；
  - 松开悬停：`dev=0.000 flk=0/0`，cam 正常落到 2.03；
  - 左 Ctrl 2.5 s：flyY 210.83→195.73 下降 ✓，相机跟随 `camMinusFly 2.66–2.72`；
  - W+空格 1.5 s 同时：y 195.7→204.7 持续上升，x/z 沿镜头前向 (-0.89,-0.455) 移动，camMinusFly 1.34–1.40；
  - 20:36:29.111 按 0 关闭 → 落回地面 (y=189.6)，进程正常。
- **结论**：抖动（悬停 5 cm@117Hz）已由 GRAV_COMP 消除；相机在本次测试中上升/下降都跟得上（v42 原生行为），没有任何相机写入。v51 的相机接管已废弃。

---

### 5.15 newdbg53：回到 v33 路线

- 用户提出：v33 相机平滑来自「不写 tele 标志、不动状态」；不要在 v42/v47 上继续修补，回 v33 只伪造向下探测命中，再单独查“偶尔一小段就上不去”。
- 源码 = `il2cpp_freemove.v33.bak.cpp` + 三处改动：`read_mode` 默认 `dir`（无需 mode 文件）；`GRAV_COMP 1.333f` 代替 `fallingSpeed=0`（修 0.05m 抖动）；每 500ms 加一行 `FLY vis camMinusFly` 诊断（`get_cam_pos`）。补定义 `g_dbg_origeax`（sweep_tramp.S v38 后引用）。
- 不含：tele/softTele 写、getter 补丁、camera transform 写入。sweep_tramp.S 保持 v31 强制命中。
- 构建 `newdbg53.dll` 540904 B，MD5 `14F5C6FB349975EB121A5E3B1D56486D`，部署到 `游戏安装目录\dbghelp.dll`，删 mode 文件后经启动器进入雪地图。
- 实测（20:43–20:44，pid 23800）：0 开 → 空格 3.5s flyY 190.2→210.8（+20.6m），camMinusFly 1.43–1.61 → 悬停 2.02，`dev=0.000`；再空格 6s 到 246.9；Ctrl 3s 降到 228.8（camMinusFly 2.3→2.8→2.35）；W+空格 2s：flyY 228.8→240.9 沿 fwd (-0.64,-0.77)；再空格 10s 到 ~294（camMinusFly 1.36–1.52）；0 关 → 落回 189.7。测试期间相机一直跟随、无 camtake/camsoft 代码。
- 待观察：用户报告的“偶尔飞一小段再往上飞就飞不上去”本轮未复现；下次复现看 `FLY vis camMinusFly` 是否变大（变大=相机不跟随）。

---

### 5.16 newdbg54：修切换角色后失效

- 现象：v53 里切换干员（Q）之后按 0 无效 / 自由移动失效。
- 日志：20:46:49.525 之后一直没有 `FLY toggled` 行（flag 停在 0，fly 线程 112–115/s 仍在跑）→ ① `0` 的检测用的是 `GetAsyncKeyState & 1`（低位 = 自上次调用以来按过），会被同进程其它调用者吃掉；② v33 旧源里带 v34 的 `cached_is_player()` 记忆化但没有 v42 的清缓存 → 切换后新干员的 MovementComponent 沿用旧判定（非玩家），`pick_player_from_seen` 仍返回旧对象。
- 改动（在 v53 源上）：
  1. `key0_edge()`：用 `GetAsyncKeyState('0'|VK_NUMPAD0) & 0x8000`（当前按下）加自己的边沿锁存；`if (key0_edge())` 替换原低位判断。
  2. toggle 与每秒 repick 里调用 `pick_player_from_seen` 之前 `g_ip_n = 0;` 清空 isPlayerControlled 记忆化（与 v42 相同）。
- 构建 newdbg54.dll 540944 B，MD5 `227AFE12D73825828C95957B863058C7`，部署到 `游戏安装目录\dbghelp.dll`，启动器进雪地图。
- 实测：20:53 按 0 → `FLY toggled -> 1`（me=0），W 点按 → `FLY player self=0fccd55a80`，空格 2s flyY 189.5→201.5 相机 camMinusFly 1.44–1.77；
  20:54:28 按 Q 切到白毛干员 → 20:54:32 按 0 → `FLY pick self=0fccd55540`、`FLY toggled -> 1 (g_player_self=104cc36a80)`，空格 1.5s → flyY 189.67→198.78、相机跟随、截图显示新干员悬空；
  20:55:00 自由移动中按 Q → 1 秒后 `FLY repick self=104cc36a80 dist=4.11 (old=0fccd55540)` → `FLY start y=198.78`，继续悬停（dev=0.000），截图显示金发干员悬空在冰锥下。

---

### 5.17 newdbg55：下降失效的真正原因——右 Ctrl 没被识别 + Space/Ctrl 同按抵消

- **用户现象**：按左/右 Ctrl 下降经常没反应（"只能上升不能下降"）；并回忆上一次"只按 Ctrl 没按空格"时也不行。
- **日志证据**（v54 会话，21:59:54–22:11:00，共 1047 条 `FLY mon` 采样）：
  - `up=0 down=1` 的采样里 flyY 全都以约 6 m/s 下降（例 22:00:04.19→05.69：211.7→204.3；22:09:41.81→44.31：247.5→232.9）。
  - 只有 10 条 `down=1` 采样没有下降，且**前一条采样都是 `up=1`**（即 Space 仍被判为按住），例如 22:09:37.31（prev up=1）flyY 不降；22:09:44.31 出现 `up=1 down=1` 同按；22:10:22.36 `up=1 down=1`。
  - 结论：**左 Ctrl 单按一直有效**；失效发生在 ① Space 未松开时又按 Ctrl（`+6*dt` 与 `-6*dt` 互相抵消）② 按的是右 Ctrl（v54 只检查 `VK_LCONTROL`，右 Ctrl 完全没被读取，于是只有 Space 生效 → 只能上升）。
- **改动**（`il2cpp_freemove.cpp` fly_thread，两处）：
  ```cpp
  bool up   = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
  bool down = ((GetAsyncKeyState(VK_LCONTROL) | GetAsyncKeyState(VK_RCONTROL)) & 0x8000) != 0;
  if (down)      flyY -= 6.0f * dt;   // Ctrl 优先
  else if (up)   flyY += 6.0f * dt;
  ```
- **构建**：`newdbg55.dll` 540944 B，MD5 `27F6685D8150373AE717DA6E0D4A150C`，部署到 游戏安装目录\dbghelp.dll（经启动器重启）。
- **实测（22:14，绿发角色 pos≈(-622,238,653)）**：
  - 0 开 → 空格 1.5 s：238.54→247.2（6 m/s），camMinusFly 1.45–1.57。
  - **W + 左 Ctrl 同按 2 s**：y 247.2→236.0（≈5.6 m/s），x/z 沿镜头前向移动约 12 m，camMinusFly 2.4–3.0。
  - **右 Ctrl** 1.2 s：`down=1`，227.76→221.74。
  - **空格 + 左 Ctrl 同按 1 s**：`up=1 down=1`，218.23→215.22（下降优先）。
- 源码备份：`il2cpp_freemove.v54.cpp`（v55 修改前）。

---

### 5.18 newdbg56 / newdbg57：浮空自走与升降失灵——游戏自带着地移动在抢角色

- **用户现象**：浮空状态下在某些特定位置角色会自己移动；自己移动的时候上升/下降失灵。
- **来源分析**（v55 日志，会话从 22:11:33 起）：
  - 跳板对向下探测的强制命中（point=logicPos.y−0.01、distance=0、ret=1）让游戏始终认为角色“着地”，于是**游戏自己的着地移动（行走/地面的速度与摩擦/斜坡与光滑地面滑动）也在驱动角色**；我们的 WASD 只是额外再加 6 m/s。
  - 证据：按住 W 自由移动时由 `FLY move` 行位置算出的水平速度 —— 22:08:17–19 段 14–18 m/s；22:33:05–08 段 12.8 m/s（单步最大 28 m/s）；而我们的代码每圈只加 ±6·dt → 只有 6 m/s。v57 之前没有任何“像 6 m/s 那样干净”的时段。
  - 松开 W 后游戏自身速度残留（光滑地面/斜坡上更久）→ 角色“自己移动”；游戏自身的移动积分每帧回写位置（含 y），与 fly_thread 每 8 ms 钉 m_logicPos.y 抢写 → 竖直控制时灵时不灵。
  - 同期还有两种噪声也造成失灵假象：Space 按下时游戏跳跃冲量（fs=+11.628，curY 短暂高于 flyY 0.2–0.8 m）、FLY lag（22:18:49 dt=548ms、22:32:17 dt=917ms 等线程停顿）。
- **v56（中间版，已弃）**：在 fly_thread 每圈写 `<blockGroundedMove>k__BackingField`(0x398)=1；dir 分支 `find_field_off` 查找并打 `blockGroundedMove off=0x398`。实测按住 W 水平速度变 6.02 m/s、松开后 hs=0.00、升降正常；但原值只在 toggle-on 时记录，第一次开飞时 me 还是空指针没记录 → 关飞后字段残留 1，落地后走不动。`newdbg56.dll` 542264 B MD5 `A6B80FA6C90A0E72438D42BD8308F28E`。
- **v57**：把原值的保存/还原改成按对象跟踪：
  ```cpp
  static size_t g_blockground_off = (size_t)-1; static unsigned char g_blockground_orig = 0;
  static int g_blockground_saved = 0; static void* g_blockground_me = nullptr;
  // 循环内：
  if (g_blockground_off != (size_t)-1) {
      if (g_blockground_me != me) {           // 新对象（首次或 repick 换人）
          if (g_blockground_me && g_blockground_saved) *(unsigned char*)((char*)g_blockground_me + g_blockground_off) = g_blockground_orig;
          g_blockground_me = me; g_blockground_orig = *(unsigned char*)((char*)me + g_blockground_off); g_blockground_saved = 1;
          logf("v57: blockGroundedMove save me=%p orig=%d off=0x%zx", me, (int)g_blockground_orig, g_blockground_off);
      }
      *(unsigned char*)((char*)me + g_blockground_off) = 1;
  }
  // toggle-off：
  if (g_blockground_off != (size_t)-1 && g_blockground_me && g_blockground_saved) *(unsigned char*)((char*)g_blockground_me + g_blockground_off) = g_blockground_orig;
  g_blockground_me = nullptr; g_blockground_saved = 0;
  ```
  另在 `FLY mon` 末尾加 `px=%.2f pz=%.2f hs=%.2f`（逻辑坐标 x/z 与 0.5 s 间隔的平均水平速度，用于直接量“有没有自己动”）。
- **实测（22:40，pid 13960，位置≈(-1627,205,-1825)）**：
  - `v57: blockGroundedMove save me=106040fa80 orig=0 off=0x398`。
  - 0 开 + 按住 W 2 s：`hs=6.02/6.03 m/s`，`px/pz` 沿镜头前向 (−0.11,−0.99) 走（只有我们自己的 6 m/s）。
  - 松开 W：0.5 s 内 `hs=1.72`（该采样窗前半段还按着）→ `hs=0.00`；之后 22:40:24.99–28.49 共 8 个采样 `px=-1624.51 pz=-1850.14` 完全不动 → 无自走。
  - 悬停中 Space 1.2 s：flyY 205.23→212.47（+7.2，6 m/s），curY==flyY，相机 camMinusFly 1.9–2.0；Ctrl 1.2 s：212.47→205.18（−7.2，6 m/s）。
  - 按 0 关：正常下落着地（高度 205.3），游戏仍可正常操作；再按 0 开飞 W+Space：`hs` 6.0、y 205.3→214.3（水平+上升同时 ✓）。
  - 着地后地面移动（S / D 各 1.5 s）位置正常变化约 2.5 m（该处是台阶/坡面，速度按地形而定）。
- **构建**：`newdbg57.dll` 542304 B，MD5 `6C4D053BD00320ACBD9DCBF0C37781D6`，部署到 游戏安装目录\dbghelp.dll（经启动器重启）。源码备份 `il2cpp_freemove.v55.cpp`（v56 之前）；`sweep_tramp.S` 未改。构建命令不变（g++ -std=c++17 -O2 -shared -static -o newdbgNN.dll il2cpp_freemove.cpp sweep_tramp.S proxy_dbghelp.cpp -lwinmm -Wl,--kill-at）。

---

### 5.19 newdbg58：撤销 v56/v57，回到 v55 + 自己全权掌控三轴位置

- 用户 m05031：「飞到天上之后还是会滑动，飞到天上滑动了之后，上升和下降又失灵了。」；用户 m05036：「上一版的修改是没用的，你可以撤销上一版修改，再重新做。」
- 复查 v57 日志（22:44:46–22:46:03，pos≈(-67→-15, 1.39, -10→0) 的室内/低空区）：
  - 22:45:08 Ctrl 下降到 flyY=-0.093 → -2.436（钻到地面 y=1.39 以下）；22:45:11 起向上，`camMinusFly` 由 +0.26 → -2.67 → -18.6（相机停在 y≈4.5–5.4 不跟）。
  - 22:45:12.3–16 无按键但 `hs` 恒定 ~2.00 m/s（方向 (-0.85,+0.53)），og/zr 各 +15/0.5 s（≈60 sweep/s）、dy=-0.142；期间 down=1 时 flyY 15.1→12.1、up=1 时 16.07→22.03（数值上竖直写入仍生效）。
  - 结论：`blockGroundedMove=1` 只在普通地面有效，该状态游戏仍经别的路径移动角色并让相机停跟；要彻底杜绝自走，必须自己持有水平坐标。
- 撤销：`il2cpp_freemove.cpp` 从 `il2cpp_freemove.v55.cpp` 还原（v57 源存 `il2cpp_freemove.v57.cpp`）。
- v58 改动（在 v55 源上）：
  1. `fly_thread` 顶部加 `float flyX = 0, flyZ = 0; bool haveXZ = false;`；toggle-on 与 repick（best!=me）处 `haveXZ = false;`。
  2. `if (!haveY) { flyY = pos[1]; … }` 之后加 `if (!haveXZ) { flyX = pos[0]; flyZ = pos[2]; haveXZ = true; logf("FLY start xz=%.2f,%.2f", flyX, flyZ); }`。
  3. WASD 块：`pos[0] += dx*6*dt; pos[2] += dz*6*dt;` → `flyX += dx*6*dt; flyZ += dz*6*dt;`；`FLY move` 的 pos 打印改用 `flyX, flyY, flyZ`。
  4. 写回处：`pos[0] = flyX; pos[1] = flyY; pos[2] = flyZ;`（一次写三轴）。
  5. 水平漂移诊断：写前读 `curXBefore/curZBefore`，与 flyX/flyZ 差 >0.30 m 时 300 ms 限频打 `FLY xzdip cur=%.2f,%.2f fly=%.2f,%.2f diff=%.2f up=%d down=%d`。
  6. `FLY mon` 行尾加 `px=%.2f pz=%.2f`（本圈写前读到的逻辑坐标 x/z）。
  7. 其余同 v55：sweep 向下强制命中；每 8 ms 钉 y；`fallingSpeed=GRAV_COMP(+1.333)`；`coyote=0.5`；不写 tele/softtele；不碰相机；不写 blockGroundedMove；key0_edge；`g_ip_n=0` 清缓存；`down = LCtrl|RCtrl` 且 Ctrl 优先于 Space。
- 构建：`newdbg58.dll` 542013 B，MD5 `489F3D3A57CC67DDD00ADD75449073D4`；部署到 游戏安装目录\dbghelp.dll（经启动器重启，pid 4516，fly thread tid 6804）。
- 实测（22:50–22:53，室内基地 y≈1.05–1.86，v57 曾滑动的同一区域）：
  - 0 开 → Space 2 s：flyY 1.05→13.13（6 m/s），`camMinusFly` 1.13–1.72；悬停 2.5 s 不动。
  - D 0.9 s：px/pz (−10.50,6.10)→(−14.72,2.57)（沿镜头右向），松开后悬停 ~14 s，px/pz 仅 ±0.03 m 微抖，无 `FLY xzdip` 行。
  - Ctrl 1.2 s：15.52→8.28；Space 1.2 s：8.29→15.52；Ctrl 1.5 s →1.86（地面）。
  - W+Space 1.5 s：y 8.28→17.29 同时 px/pz (−8.92,5.32)→(−3.14,−1.60)，`FLY move dir=(0.64,−0.77)` 与 fwdXZ 一致；相机 camMinusFly 1.05–1.30。
  - 0 关闭：落地 y=1.1，flag=0，游戏正常。
- 文件：源码 `il2cpp_freemove.cpp`（= v58，备份 `il2cpp_freemove.v58.cpp`、`il2cpp_freemove.v57.cpp`（弃用）、`il2cpp_freemove.v55.cpp`）。
- 备注：多日日志无日期，同 `HH:MM:SS` 的旧会话行会混入当天过滤结果（如 tid 21328/13688 的旧 FLY rate 行），判断当天会话要按最后一个 `fly thread started` 行号之后的 tid 过滤。

---

### 5.20 newdbg59：按住 Shift 自由移动加速到 30 m/s

- 用户需求：自由移动时按住 Shift → 速度提升到 30 m/s；松开恢复之前速度（6 m/s）。
- 改动（在 v58 源上，`il2cpp_freemove.cpp`）：
  - `fly_thread` 每圈读取：`bool boost = ((GetAsyncKeyState(VK_LSHIFT) | GetAsyncKeyState(VK_RSHIFT)) & 0x8000) != 0; float fspd = boost ? 30.0f : 6.0f;`（左/右 Shift 都认）。
  - 竖直：`if (down) flyY -= fspd * dt; else if (up) flyY += fspd * dt;`
  - 水平：`flyX += dx * fspd * dt; flyZ += dz * fspd * dt;`
  - 日志：`FLY mon` 行尾加 `boost=%d spd=%.0f`；`FLY move` 行尾加 `spd=%.0f`。
  - 其余同 v58：sweep 向下强制命中、每 8 ms 钉三轴（flyX/flyY/flyZ）、fallingSpeed=GRAV_COMP(+1.333)、coyote=0.5、不写 tele/不碰相机/不写 blockGroundedMove、key0_edge、切人清缓存、Ctrl 优先于 Space。
- 构建：`newdbg59.dll` 542013 B，MD5 `F39ED1421FCE80333F7C09548EEBB7E9`；部署到 游戏安装目录\dbghelp.dll，经启动器重启（pid 2736）。
- 实测（23:02–23:03，雪地 pos≈(-1535.8,173.1,-1899.1)）：
  - 0 开（pick me=1066c74a80 dist=4.12，start y=173.09）→ Shift+Space 1.0 s：flyY 173.09→203.45（boost=1 spd=30，约 30.4 m/s），camMinusFly 0.62–0.73；松开停 203.45。
  - Space 单独 1.0 s：203.45→209.47（6.0 m/s，boost=0）。
  - Shift+W 1.0 s：px/pz (−1535.7,−1899.4)→(−1521.1,−1923.3)（≈27.6 m），`FLY move ... spd=30` 方向与 fwdXZ (0.519,−0.855) 一致；松开即停。
  - Shift+左Ctrl 0.8 s：209.47→185.26（≈30 m/s）；松开悬停 185.26 不动；按 0 关闭落地正常。
- 文件：`il2cpp_freemove.cpp`（v59），备份 `il2cpp_freemove.v58.cpp`、`il2cpp_freemove.v59.cpp`。

---

### 5.21 newdbg60：回 v42 线 + 三轴钉 + Shift 加速，修 v59 抖动与升降失效

- **用户反馈**（m05130）：「为什么这一版自由移动之后画面会抖动，然后上升和下降直接失效？」
- **v59 日志证据**：
  - 悬停时每 ~0.3 s 出现 `FLY dip curY=200.3xx flyY=200.482 diff=0.15–0.21 up=0 down=0`，`FLY mon` 交替 `fs=-4.6~-5.5 dev=-0.13~-0.16 flk=0/16` → 游戏每帧把 y 拉低 0.15–0.2 m，与我们的写回互抢 → 画面抖动。
  - W 自由移动时 `FLY xzdip ... diff=0.30–0.54` → 游戏自身着地/水平移动也在写 x/z。
  - 23:05:00 起 `FLY vis camMinusFly` 从 2.3 掉到 -21 → -25.4（相机停在 179 不再跟 y）→ 观感上升下降失效。
  - 原因：v58/v59 基于 v33 线「不写 teleportedThisFrame 标志」，游戏在部分位置判角色非着地后相机不跟竖直；且没有让游戏重同步 root。
- **v60 改动**（基于 `il2cpp_freemove.v52.cpp` = v42 线 + GRAV_COMP + read_mode 默认 dir）：
  1. `key0_edge()`：`GetAsyncKeyState('0'|VK_NUMPAD0) & 0x8000` + 自己的边沿锁存（沿用 v54 修法，避免低位被吃）。
  2. 自己钉 X/Z：`flyX/flyZ/haveXZ`，WASD 改 `flyX += dx*fspd*dt; flyZ += dz*fspd*dt;`，每圈写回 `pos[0]=flyX; pos[1]=flyY; pos[2]=flyZ;`。
  3. 保留 v42 线每圈写 `teleportedThisFrame`(0x3bd) 与 `softTeleportedThisFrame`(0x3be) = 1，让游戏把 root/视觉/相机重同步到 logicPos；保留 `GRAV_COMP`（fallingSpeed 写 +1.333）。
  4. 沿用 v55：左/右 Ctrl 都算下降，下降优先于 Space；v59：Shift（L/R）= 30 m/s，否则 6 m/s。
  5. 新增诊断 `FLY xzdip`（cur 与 fly 差 >0.30 m 时限频 300 ms 打）；`FLY mon` 行尾加 `px=%.2f pz=%.2f boost=%d spd=%.0f`；`FLY move` 加 `spd=%.0f`。
- **构建**：`newdbg60.dll` 542635 B，MD5 `41164F49A36F105A1707EE0D440CE43B`（`g++ -std=c++17 -O2 -shared -static -o newdbg60.dll il2cpp_freemove.cpp sweep_tramp.S proxy_dbghelp.cpp -lwinmm -Wl,--kill-at`）；已部署为 `游戏安装目录\dbghelp.dll`（mode 文件已删，默认 dir）。
- **实测**（23:09–23:10，雪地 pos≈(-1526,173,-1886)，pid 13488）：
  - 0 开 → `FLY toggled -> 1`，`FLY start y=173.56`、`FLY start xz=-1526.15,-1886.00`；空格 2 s：flyY 173.56→185.16（6.0 m/s），camMinusFly 1.79→1.45→1.52→1.81 平滑跟随。
  - 悬停 1.5 s：`curY==flyY`、`dev=0.000 flk=0/0`，相机 2.08 稳定。
  - 左 Ctrl 2 s：185.16→173.15（≈6 m/s），camMinusFly 2.75→2.72→2.18。
  - W+空格 1.5 s：y 173.2→182.2 且 xz 沿 fwdXZ (0.161,0.987) 前进，camMinusFly 1.28–1.94。
  - Shift+空格 1 s：182.21→212.68（≈30.5 m/s，boost=1 spd=30），相机跟随（0.69–1.82）；松开后悬停 `dev=0.000 flk=0/0` 稳在 212.678。
  - 低空测试：Ctrl 降到 175.13 悬停 1.5 s `dev=0.000 flk=0/0`，贴地 W 2.5 s xz 前进、y 恒 175.128、camMinusFly 2.00–2.08；全程无 `FLY dip`、无 `FLY xzdip`（除 Shift 加速时每圈 30*dt 的步进差 0.26）、无 FLY lag。
- **热键**：`0` 开关；`空格` 上升、`左/右 Ctrl` 下降（同时按住时 Ctrl 优先）；`WASD` 水平（沿镜头朝向）；`Shift` 加速 30 m/s；松开悬停。
---

## 6. 踩坑与经验清单

1. **ACE 拦截外部内存**：`OpenProcess` 能成功但权限位被削，任何 `NtReadVirtualMemory/NtAllocateVirtualMemory` 都是 `0xC0000022`。→ 只能进程内。
2. **代理 DLL 导出要全**：任何依赖模块的导入缺一个都是「无法找到入口」；ACE 子目录的 `ACE-Base64.dll` 也要照顾。
3. **必须从官方启动器启动**：直接跑 `Endfield.exe` 被 ACE 拒绝。
4. **绝对跳转**：GameAssembly 与我们的 DLL 相距超过 2GB → `rel32` 放不下；必须 `mov rax, imm64; jmp rax`（14 字节，覆盖固定 5 条指令，跳板要重放被覆盖的序言再跳 `orig = entry+14`）。
5. **向下探测必须走原版**：`code_all` 全返回 0 会直接掉进虚空（白屏）。
6. **诊断转储是崩溃源**：对不确定的栈指针做内存拷贝会让进程 `0xc0000005`；运行版必须删光诊断转储（v24→v25 的教训）。
7. **选角不能靠 `g_player_self`**：它会被周边 NPC 的 sweep 刷新。要 `isPlayerControlled==1` + 离摄像机最近，并且保留 `me` 不清空（空中游戏可能不再调用玩家的 sweep）。
8. **不要用 `get_isMovingOnGround` 常量返回**：能出站姿，但把地面移动状态机搞乱 → WASD 乱。
9. **`fallingSpeed`/`coyote` 每帧被游戏覆盖**：每圈写回能压住一部分，但最终靠 `pos.y=flyY` 钉住。
10. **游戏自身的空中移动不跟镜头**：所以 v30 自己做水平位移（fwdXZ / rightXZ）。
11. **测试前要 `SetForegroundWindow(game)`**：用 `keybd_event` 发键，焦点不在游戏等于白发。还要注意用户手也在按键 / 开着地图或菜单时数据会被污染。
12. **`[rsp+0x28]` 的 float 副本要一起改**：只改 `xmm0` 不改栈槽，原函数内部可能会用栈里的旧值。
13. 用 PowerShell `Get-Content | Set-Content` 改 UTF-8 源文件会把中文注释弄成乱码甚至吞换行（曾导致编译报错）→ 改用 edit 工具或 Python 二进制方式改。
14. **Windows 默认定时器粒度 15.6 ms**：`Sleep(8)` 实际会睡 ~15.6 ms → 必须 `timeBeginPeriod(1)`；配合高优先级后循环速率才到 112–125 次/秒（v32）。
15. **高优先级线程里不要做文件 I/O**：TIME_CRITICAL 的自由移动线程自己 `WriteFile` 会压住游戏线程 → v34 改异步环形队列 + 低优先级刷盘线程（队满丢弃、绝不阻塞调用者）。
16. **每圈 `runtime_invoke` 是隐形开销**：`isPlayerControlled` 复核、相机 `forward`、DIAG 的 `isMainCharacter` 若每 8 ms / 每秒对全部候选重算，累积很大 → v32–v34 分别改为指针缓存 / 80 ms 缓存 / 每候选只算一次。
17. **v33 的 `flk` 不是真的抖动**：`dev=curYBefore−flyY≈∓0.053` 正好 = 6 m/s × 8.8 ms，是本圈先更新 flyY 再读 curY 的计步差；真实停顿看 `FLY lag`（本线程）与 `FLY dip`（游戏拉低 y）。
18. **日志要限频**：DIAG 只在 `flag==0` 打、DOWNCAP ≤1/s、repick 500→1000 ms、`FLY move` ≤3.3/s、`FLY mon` 2/s → 自由移动时日志量从几百行/秒降到个位数/秒。

---

## 7. 未解决 / 后续可试方向

- **站姿悬停（「踩在天上」）**：v26 证明强制 grounded getter 能出站姿，但会毁移动。可试：
  - 找动画状态机真正读的状态（如 animator 参数、`get_moveGait`、`actualGait` 等），而不是 grounded getter；
  - 或反过来：只在**静止悬停**时开 grounded getter、一按 WASD 就关（时间窗切换，可能闪）。
- **`currentFloor` / `FindFloorResult`**：向下探测的 `RaycastHit` 可能还会被写进 `currentFloor`（+0x2e8）；伪造整份「地面结果」也许能让游戏真正相信踩在地面。
- **速度**：空中实际速度略快于 6 m/s（游戏自身位移叠加）；要精确可只在 game 不动时用我们的位移。
- **更新兼容**：游戏版本更新后 `MovementComponent` 的字段偏移、方法签名可能变化，需要重跑 `dump_fields` / 签名日志确认。（本文档只对 `CN_WIN_REL_1.7.2_C11793826` 负责。）

---

## 8. 文件清单

本仓库（`endfield-free-movement/`）的结构：

| 类别 | 文件 |
|---|---|
| 源码 | `src/il2cpp_freemove.cpp`（1016 行）、`src/sweep_tramp.S`（157 行）、`src/proxy_dbghelp.cpp`（67 行） |
| 当前 DLL | `releases/newdbg60.dll`（542635 B，MD5 `41164F49A36F105A1707EE0D440CE43B`）→ 复制为 `游戏安装目录\dbghelp.dll` |
| 历史 DLL | `releases/newdbg*.dll` 等共 64 个文件（含最早的 `hgover.dll` 等），逐个说明见 [releases/README.md](releases/README.md) |
| 历史源码备份 | `src/history/`（v17、v33、v41–v60 等各阶段的 `il2cpp_freemove` / `sweep_tramp` / `proxy_dbghelp` 备份，共 27 个文件） |
| 文档 | `README.md`（项目说明与自行修改）、`USAGE.md`（newdbg60 使用说明）、`VERSIONS.md`（本文件）、`KNOWN_ISSUES.md`、`NEXT_PLAN.md`、`releases/README.md` |
| 运行日志 | `%TEMP%\endfield_noclip.log`（不再需要 `%TEMP%\endfield_noclip.mode`，默认就是 dir 模式） |

---

## 9. 还原方法

1. 关闭游戏。
2. 删除（或改名）`游戏安装目录\dbghelp.dll` —— 这是**唯一**被替换的游戏目录文件。
3. 用官方启动器正常启动游戏即可恢复原版（加载器回退到 `%SystemRoot%\System32\dbghelp.dll`）。
4. `verify_files.json`、`GameAssembly.dll` 等其它文件均未改动，无需还原。

---

## 10. 免责声明

- 本项目仅用于个人学习（逆向 / IL2CPP / Windows 注入技术研究），仅面向离线 / 单机环境；不得用于商业牟利、破坏他人游戏体验或绕过付费。
- 修改在线游戏客户端 / 注入代码可能违反游戏用户协议并导致封号；相关风险由使用者自负。
- 游戏更新后偏移与符号可能失效；本文档记录的偏移只对应版本 `CN_WIN_REL_1.7.2_C11793826_E11611325`。
