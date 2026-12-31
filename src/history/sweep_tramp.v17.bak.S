# sweep_tramp.S — CharacterCollisionSweep 的原生入口跳板（MS x64 ABI）
#
# 入口被改写为 14 字节的绝对跳转（48 B8 <imm64> FF E0 90 90），覆盖了原函数前 5 条指令：
#   40 55                      push rbp
#   53                         push rbx
#   57                         push rdi
#   41 56                      push r14
#   48 8D AC 24 68 FE FF FF    lea rbp,[rsp-0x198]
#   -> 之后从 entry+14 继续（48 81 EC 98 02 00 00  sub rsp,0x298 ...）
#
# 跳板逻辑：
#  1) 记录调用者 this(rcx) 到 g_player_self
#  2) g_fly_flag != 0（飞行/穿墙模式，F6 切换）-> 直接 return 0（无视所有碰撞）
#  3) g_fly_flag == 0 -> 原样重放被覆盖的 5 条指令，再跳到 entry+14 继续执行原函数

.intel_syntax noprefix
.text
.globl sweep_tramp
.extern g_orig_char_sweep
.extern g_player_self
.extern g_fly_flag

sweep_tramp:
    mov     qword ptr [rip + g_player_self], rcx
    cmp     dword ptr [rip + g_fly_flag], 0
    jne     .Lpass
    push    rbp
    push    rbx
    push    rdi
    push    r14
    lea     rbp, [rsp - 0x198]
    mov     rax, qword ptr [rip + g_orig_char_sweep]
    jmp     rax
.Lpass:
    xor     eax, eax
    ret
