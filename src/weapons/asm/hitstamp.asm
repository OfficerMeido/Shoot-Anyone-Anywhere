; Fix 25: 0x1743130 (rdx = target): a blow or taunt is made ready. When the target is the partner and the player character's action code asks
; (return address from lo to hi) the time is kept (foc[1]: the two are not friends for 10 s). Data: foc, partner.
; Slots: lo = 0x3600000, hi = 0x3800000, now, back = 0x1743135.
bits 64
    test rdx, rdx
    jz .end
    cmp rdx, [rel partner]
    jne .end
    mov rax, [rsp]
    cmp rax, [rel lo]
    jbe .end
    cmp rax, [rel hi]
    jae .end
    mov r10, [rel foc]
    test r10, r10
    jz .end
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    mov [r10 + 4], eax
.end:
    push r14
    push rsi
    push rdi
    push rbx
    jmp [rel back]
align 8
foc:     dq 0
partner: dq 1
lo:      dq 0
hi:      dq 0
now:     dq 0
back:    dq 0
