; fix 25: 0x20E5047 in 0x20E5030, a rule for what is said: 'is this one a main character who is not played' (rax = who).
; No for the partner while this thread chooses the line of a taunt at the partner (foc[4], see pickline), and for 10 s after
; such a taunt has begun (foc[5]): the talk rules skip 'say the line' when the other main character is spoken to.
; Data: count, foc, partner. Slots: now, no = 0x20E5056, back = 0x20E504D.
bits 64
    cmp rax, [rel partner]
    jne .orig
    mov rcx, [rel foc]
    test rcx, rcx
    jz .orig
    mov edx, [rcx + 16]
    test edx, edx
    jz .time
    cmp edx, [gs:0x48]
    je .no
.time:
    mov edx, [rcx + 20]
    test edx, edx
    jz .orig
    mov rcx, [rel now]
    mov ecx, [rcx]
    or ecx, 1
    sub ecx, edx
    cmp ecx, 10000
    ja .orig
.no:
    lock inc qword [rel count]
    jmp [rel no]
.orig:
    mov ecx, [rax + 0x9C]
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
now:     dq 0
no:      dq 0
back:    dq 0
