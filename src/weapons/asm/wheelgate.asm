; Fix 11 (v1.4): weapon wheel greyed out in missions. Shared conditional-branch tail of the script VM, hook 0x3DE7E32
; (lea r15,[rsi+rcx+2]; lea rax,[rsi+rcx]; vmovsd xmm0,[r15]; mov rsi,rax; jmp 0x3DE264B).
; rsi = op + 2, rcx = jump distance (1 or 4 = falls through), [rsp+0x30] = this op's decoded operands,
; [rsp+0x50] = running script program (+0xE8 = code, +0x114 = script name hash). rax and rbx are free here.
; Only in the weapon wheel script (hash 0xA660EB63), the 'may this gun be picked' helper greys a gun out on two
; fall-throughs; each becomes its jump (the branch's own distance), as when the gun is free:
;   A  JNZ at 0x66D2E after the 'may use weapon' native (Xbox: this is what greys the guns in missions).
;      Found by sigA (op-2..op+6) and sigB (op-0xE..op-6), which leave out the native's platform index.
;   B  JZ at 0x66B65 on bit 4 of the gun's flags (PS5). Found by the same import call at op-6, -0x29, -0x75, +0x1B.
; Trace: while 'capture' is set (F11 in the mod), every wheel-script branch is written to the ring as
; (op offset << 16 | rcx). Slots: ring = 8192 qwords (filled by the mod), disp = 0x3DE264B.
bits 64
    inc qword [rel c_all]
    mov rax, [rsp + 0x50]
    mov [rel last_prog], rax
    cmp dword [rax + 0x114], 0xA660EB63
    jne go
    cmp byte [rel capture], 0
    je chk
    mov rbx, rsi
    sub rbx, [rax + 0xE8]
    sub rbx, 2
    shl rbx, 16
    or bx, cx
    mov rax, 1
    lock xadd [rel ring_w], rax
    and eax, 8191
    push rcx
    mov rcx, [rel ring]
    mov [rcx + rax * 8], rbx
    pop rcx
chk:
    ; test4: mission-only branches of the wheel script are turned back to their free-roam way (table 'tbl':
    ; op offset, jump distance, 1 = take the jump when it falls through, 2 = fall through when it jumps)
    mov rax, [rsp + 0x50]
    mov rbx, rsi
    sub rbx, [rax + 0xE8]
    sub rbx, 2
    lea rax, [rel tbl]
t_loop:
    cmp dword [rax], 0
    je t_end
    cmp [rax], ebx
    je t_hit
    add rax, 8
    jmp t_loop
t_hit:
    movzx ebx, byte [rax + 4]
    cmp bl, byte [rsp + 0x30]
    jne t_end
    cmp byte [rax + 5], 2
    je t_fall
    cmp rcx, 1
    jne t_end
    inc qword [rel spare1]
    jmp force
t_fall:
    cmp rcx, rbx
    jne t_end
    mov ecx, 1
    inc qword [rel spare1]
    jmp go
t_end:
    cmp rcx, 1
    jne go
    mov rax, [rsp + 0x50]
    mov rax, [rax + 0xE8]
    mov rbx, rsi
    sub rbx, rax
    cmp rbx, 0x100
    jb go
    mov rbx, [rel sigA]
    cmp [rsi - 4], rbx
    jne gate_b
    mov rbx, [rel sigB]
    cmp [rsi - 0x10], rbx
    jne gate_b
    inc qword [rel c_a]
    jmp force
gate_b:
    mov rbx, [rel sig1]
    cmp [rsi - 8], rbx
    jne go
    cmp [rsi - 8 - 0x23], rbx
    jne go
    cmp [rsi - 8 - 0x6F], rbx
    jne go
    cmp [rsi - 8 + 0x21], rbx
    jne go
    inc qword [rel c_b]
force:
    movsx rcx, byte [rsp + 0x30]
    inc qword [rel c_forced]
go:
    lea r15, [rsi + rcx + 2]
    lea rax, [rsi + rcx]
    vmovsd xmm0, [r15]
    mov rsi, rax
    jmp [rel disp]
align 8
tbl:
    dd 0, 0   ; 2.2: the test21/22 branch turns are left out (they did not change the wheel)
c_all:     dq 0
c_b:       dq 0
c_a:       dq 0
c_forced:  dq 0
spare1:    dq 0
spare2:    dq 0
last_prog: dq 0
capture:   dq 0
ring_w:    dq 0
sig1:      dq 0xa620b6e2d94f4068
sigA:      dq 0x8d0bdd7c32d7b5ee
sigB:      dq 0xcd1f61937d087a1a
ring:      dq 0
disp:      dq 0
