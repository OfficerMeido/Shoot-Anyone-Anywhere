; fix 25: 0x20EC677 in 0x20EC660, a talk rule: 'is this one a story character' (rax = the one, never 0 here).
; No for the partner for 10 s after a taunt at the partner has begun (foc[5]): a story character does not answer a taunt.
; Data: count, foc, partner. Slots: now, no = 0x20EC690, back = 0x20EC67C.
bits 64
    cmp rax, [rel partner]
    jne .orig
    mov rcx, [rel foc]
    test rcx, rcx
    jz .orig
    mov edx, [rcx + 20]
    test edx, edx
    jz .orig
    mov rcx, [rel now]
    mov ecx, [rcx]
    or ecx, 1
    sub ecx, edx
    cmp ecx, 10000
    ja .orig
    lock inc qword [rel count]
    jmp [rel no]
.orig:
    mov ecx, 0x380000
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
now:     dq 0
no:      dq 0
back:    dq 0
