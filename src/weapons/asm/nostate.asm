; 2.3-test20: combat AI 0xA42280 (task, state): state 8 = melee
; Asks the mod (function pointer at ring+16, kind 3): 0 = let the game go on, 1 = refuse.
; Slots: ring, back, far2.
bits 64
    mov rax, [rel ring]
    test rax, rax
    jz .orig
    mov rax, [rax + 16]
    test rax, rax
    jz .orig
    push rbx
    mov rbx, rsp
    push rcx
    push rdx
    push r8
    push r9
    and rsp, -16
    sub rsp, 0x60
    movups [rsp + 0x20], xmm0
    movups [rsp + 0x30], xmm1
    movups [rsp + 0x40], xmm2
    movups [rsp + 0x50], xmm3
    mov r8, rdx
    mov rdx, rcx
    mov ecx, 3
    lea r9, [rbx + 8]
    call rax
    movups xmm0, [rsp + 0x20]
    movups xmm1, [rsp + 0x30]
    movups xmm2, [rsp + 0x40]
    movups xmm3, [rsp + 0x50]
    lea rsp, [rbx - 0x20]
    pop r9
    pop r8
    pop rdx
    pop rcx
    pop rbx
    test eax, eax
    jz .orig
    cmp eax, 2
    je .aim
    xor eax, eax
    ret
.aim:
    mov edx, 4
.orig:
    cmp edx, 0x22
    ja .far
    jmp [rel back]
.far:
    jmp [rel far2]
align 8
ring:  dq 0
back: dq 0
far2: dq 0
