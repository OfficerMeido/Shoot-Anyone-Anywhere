; 2.3-test24, fix 24: 0x172BC14, the call of the damage calculator 0x3BA4E60(rcx = &hit->damage, ...). The damage before all
; 2.3-test28: calc(hit, victim rdi, attacker r15, result rsi) may take the 'show it, but no damage' marks off first.
; reductions is kept in a small table (key = address of the hit). Slots: tab (set by the mod, 0 = off), target, back.
bits 64
    mov rax, [rel tab]
    test rax, rax
    jz .go
    lea r10, [rcx - 0x70]
    mov r11, r10
    and r11d, 0x3F0
    mov [rax + r11], r10
    mov r10d, [rcx]
    mov [rax + r11 + 8], r10d
.go:
    mov rax, [rel calc]
    test rax, rax
    jz .run
    sub rsp, 0x40
    mov [rsp + 0x20], rcx
    mov [rsp + 0x28], rdx
    mov [rsp + 0x30], r8
    mov [rsp + 0x38], r9
    sub rcx, 0x70
    mov rdx, rdi
    mov r8, r15
    mov r9, rsi
    call rax
    mov rcx, [rsp + 0x20]
    mov rdx, [rsp + 0x28]
    mov r8, [rsp + 0x30]
    mov r9, [rsp + 0x38]
    add rsp, 0x40
.run:
    call [rel target]
    jmp [rel back]
align 8
calc:   dq 0
tab:    dq 0
target: dq 0
back:   dq 0
