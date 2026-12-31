; fix 25: 0x36AFB10, the end of 0x36AF790 'can the melee button do its attack now': rdi = the action, eax = 1 yes, else the reason,
; [rdi + 0x9E0] = whom it will hit. When that is the partner the time is kept (foc[1]): for 10 s friendgate and mayhurt then treat the two as no friends,
; both ways round, so that the punch counts when it lands.
bits 64
    mov edx, eax
    cmp edx, 1
    jne .end
    mov rax, [rel partner]
    cmp rax, 1
    jbe .end
    mov eax, [rax + 0x9C]
    cmp eax, [rdi + 0x9E0]
    jne .end
    mov r10, [rel foc]
    test r10, r10
    jz .end
    mov rax, [rel now]
    mov eax, [rax]
    test eax, eax
    jz .end
    mov [r10 + 4], eax
.end:
    mov eax, edx
    lea rcx, [rsp + 0x1C0]
    jmp [rel back]
align 8
foc:     dq 0
partner: dq 1
now:     dq 0
back:    dq 0
