# sweep_tramp.S -- v25 : minimal call-through trampoline (no diagnostic memory dumps)
#
#  flag == 0 : dir.y < -0.3 -> original untouched (tail jmp), EXCEPT when g_dbg_armed != 0 (capture one downward probe)
#  flag == 1 : dir.y < -0.3 -> call original with probe distance extended to 99999 m; if it hit something,
#                              spoof RaycastHit.distance (+0x1c) to 0  => "virtual ground right under the feet"
#              otherwise     -> return 0 (no hit)
.intel_syntax noprefix
.text
.globl sweep_tramp
.p2align 4
.extern g_orig_char_sweep
.extern g_player_self
.extern g_fly_flag
.extern g_dbg_orig
.extern g_dbg_zero
.extern g_dbg_dy
.extern g_dbg_armed
.extern g_dbg_ret
.extern g_dbg_dist
.extern g_dbg_a5
.extern g_dbg_saved_ret
.extern g_dbg_self
.extern g_dbg_seq
.extern g_dbg_slotsave
.extern g_mc_self
.extern g_hit_tmpl
.extern g_hit_tmpl_ok
.extern g_dbg_origeax

sweep_tramp:
    mov     qword ptr [rip + g_player_self], rcx
    movss   xmm2, dword ptr [r9 + 4]
    movss   dword ptr [rip + g_dbg_dy], xmm2
    movss   xmm3, dword ptr [rip + .Lneg03]
    comiss  xmm2, xmm3
    jb      .Ldown

    # ---- not a downward probe ----
    cmp     dword ptr [rip + g_fly_flag], 0
    je      .Ltail
    inc     qword ptr [rip + g_dbg_zero]
    xor     eax, eax
    ret

.Ltail:
    jmp     qword ptr [rip + g_orig_char_sweep]

.Ldown:
    cmp     dword ptr [rip + g_fly_flag], 0
    jne     .Ldown_capture
    cmp     dword ptr [rip + g_dbg_armed], 0
    je      .Ltail

.Ldown_capture:
    inc     qword ptr [rip + g_dbg_orig]
    mov     dword ptr [rip + g_dbg_armed], 0
    mov     qword ptr [rip + g_dbg_self], rcx
    mov     qword ptr [rip + g_mc_self], rcx
    movss   dword ptr [rip + g_dbg_dist], xmm0
    mov     rax, qword ptr [rsp + 0x28]      # float dist copy in caller frame (also a5 slot as seen by us)
    mov     qword ptr [rip + g_dbg_a5], rax
    mov     qword ptr [rip + g_dbg_slotsave], rax
    cmp     dword ptr [rip + g_fly_flag], 0
    je      .Lnoext
    mov     dword ptr [rsp + 0x28], 0x40400000   # 3.0f (v31 test: make far probes miss -> force-fabricate hit)
    mov     eax, 0x40400000
    movd    xmm0, eax
.Lnoext:
    mov     rax, qword ptr [rsp]             # caller's return address
    mov     qword ptr [rip + g_dbg_saved_ret], rax
    lea     rax, [rip + .Ldown_after]
    mov     qword ptr [rsp], rax
    jmp     qword ptr [rip + g_orig_char_sweep]

.Ldown_after:
    # back from original; rsp = S + 8 (return address was popped)
    mov     dword ptr [rip + g_dbg_ret], eax
    mov     dword ptr [rip + g_dbg_origeax], eax   # v38: what the original really returned (before we force 1)
    mov     r10, qword ptr [rip + g_dbg_slotsave]
    mov     qword ptr [rsp + 0x20], r10       # restore [S+0x28]
    mov     r10, qword ptr [rsp + 0x30]       # RaycastHit* ([S+0x38])
    cmp     r10, 0x10000
    jb      .Lno_hitptr
    cmp     dword ptr [rip + g_fly_flag], 0
    jne     .Lfly_patch

    # ---- not flying: remember a real successful downward hit as template ----
    cmp     dword ptr [rip + g_dbg_ret], 0
    je      .Lpatch_end
    lea     r11, [rip + g_hit_tmpl]
    # 72-byte (0x48) RaycastHit copy via 4x SSE + 1 qword (was a 9-iteration qword loop)
    movdqu  xmm2, xmmword ptr [r10]
    movdqu  xmm3, xmmword ptr [r10 + 0x10]
    movdqu  xmm4, xmmword ptr [r10 + 0x20]
    movdqu  xmm5, xmmword ptr [r10 + 0x30]
    mov     rdx, qword ptr [r10 + 0x40]
    movdqu  xmmword ptr [r11], xmm2
    movdqu  xmmword ptr [r11 + 0x10], xmm3
    movdqu  xmmword ptr [r11 + 0x20], xmm4
    movdqu  xmmword ptr [r11 + 0x30], xmm5
    mov     qword ptr [r11 + 0x40], rdx
    mov     dword ptr [rip + g_hit_tmpl_ok], 1
    jmp     .Lpatch_end

.Lfly_patch:
    # dynamic flight state: always report a hit right under the feet
    cmp     dword ptr [rip + g_dbg_ret], 0
    jne     .Lfly_have_hit
    cmp     dword ptr [rip + g_hit_tmpl_ok], 0
    je      .Lfly_no_tmpl
    lea     r11, [rip + g_hit_tmpl]
    movdqu  xmm2, xmmword ptr [r11]
    movdqu  xmm3, xmmword ptr [r11 + 0x10]
    movdqu  xmm4, xmmword ptr [r11 + 0x20]
    movdqu  xmm5, xmmword ptr [r11 + 0x30]
    mov     rdx, qword ptr [r11 + 0x40]
    movdqu  xmmword ptr [r10], xmm2
    movdqu  xmmword ptr [r10 + 0x10], xmm3
    movdqu  xmmword ptr [r10 + 0x20], xmm4
    movdqu  xmmword ptr [r10 + 0x30], xmm5
    mov     qword ptr [r10 + 0x40], rdx
.Lfly_no_tmpl:
.Lfly_have_hit:
    # point = (self.logicPos.x, self.logicPos.y - 0.01, self.logicPos.z), distance = 0
    mov     rdx, qword ptr [rip + g_mc_self]
    test    rdx, rdx
    jz      .Lfly_setret
    movss   xmm2, dword ptr [rdx + 0x1a8]
    movss   dword ptr [r10], xmm2
    movss   xmm2, dword ptr [rdx + 0x1ac]
    subss   xmm2, dword ptr [rip + .Leps]
    movss   dword ptr [r10 + 4], xmm2
    movss   xmm2, dword ptr [rdx + 0x1b0]
    movss   dword ptr [r10 + 8], xmm2
.Lfly_setret:
    mov     dword ptr [r10 + 0x1c], 0
    mov     dword ptr [rip + g_dbg_ret], 1
    jmp     .Lpatch_end

.Lno_hitptr:
    cmp     dword ptr [rip + g_fly_flag], 0
    je      .Lpatch_end
    mov     dword ptr [rip + g_dbg_ret], 1
.Lpatch_end:
    inc     qword ptr [rip + g_dbg_seq]
    mov     eax, dword ptr [rip + g_dbg_ret]
    mov     rdx, qword ptr [rip + g_dbg_saved_ret]
    mov     qword ptr [rsp - 8], rdx
    sub     rsp, 8
    ret

.section .rdata
.align 4
.Lneg03:
    .float -0.3
.Leps:
    .float 0.01
