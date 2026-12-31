; fix 25: 0x2D60737 in 0x2D60720, 'may this line be used' (r8 = who says it, rcx = the voice lines, rdx = the line). The game refuses a line
; when all its recordings were said by this one before, and never forgets that; so the partner answers a few taunts and then none. For the partner the
; three 'already said' checks are left out for 10 s after a taunt at the partner has begun (foc[5]); the check of the line itself (0x2D60810) stays.
; Data: count, foc, partner. Slots: now, skip = 0x2D60792, back = 0x2D6073E.
bits 64
    mov r15, rcx
    mov [rsp + 0x2C], ebx
    cmp r14, [rel partner]
    jne .orig
    mov rax, [rel foc]
    test rax, rax
    jz .orig
    mov r10d, [rax + 20]
    test r10d, r10d
    jz .orig
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    sub eax, r10d
    cmp eax, 10000
    ja .orig
    lock inc qword [rel count]
    jmp [rel skip]
.orig:
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
now:     dq 0
skip:    dq 0
back:    dq 0
