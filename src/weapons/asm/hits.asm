; 2.3-test22, fix 24: damage 0x161DAD0 at 0x161DB1B, all damage to a character goes through here.
; rdi = hit (+0x20 victim, +0x70 damage), rsi = result, rax = attacker, rdx, r9, stack arguments already set.
; pre(hit, victim, attacker, result) may change the damage and the victim's injury limit for this one hit, post puts the limit back.
; Slots: pre, post (set by the mod, 0 = off), target = 0x26D22A0, back = 0x161DB26.
bits 64
    mov r8, rax
    mov rax, [rel pre]
    test rax, rax
    jz .plain
    sub rsp, 0x40
    mov [rsp + 0x20], rdx
    mov [rsp + 0x28], r8
    mov [rsp + 0x30], r9
    mov rcx, rdi
    call rax
    mov rsi, rax
    mov rdx, [rsp + 0x20]
    mov r8, [rsp + 0x28]
    mov r9, [rsp + 0x30]
    add rsp, 0x40
    mov rcx, rdi
    call [rel target]
    mov rcx, rdi
    mov rdx, rsi
    mov rax, [rel post]
    call rax
    jmp [rel back]
.plain:
    mov rcx, rdi
    call [rel target]
    jmp [rel back]
align 8
pre:    dq 0
post:   dq 0
target: dq 0
back:   dq 0
