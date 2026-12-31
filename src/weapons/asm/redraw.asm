; combat AI 0xA46D60 (task, now, ..), every update: chooses and draws a weapon when the task's 'choose again' mark (bit 27 of +0x9F8) is set.
; Tells the mod (function pointer at ring+16, kind 5) first; it sets the mark for a fighter with empty hands.
; Slots: ring, back.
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
    mov ecx, 5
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
.orig:
    push r15
    push r14
    push r12
    push rsi
    push rdi
    jmp [rel back]
align 8
ring:  dq 0
back: dq 0
