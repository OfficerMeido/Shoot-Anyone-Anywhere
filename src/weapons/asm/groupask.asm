; fix 25: 0x20EAF56 in 0x20EAF30, a talk rule: 'is the first one in the group of the second one' (rsi = first, rax = second).
; No for the player character and the partner, both ways round, for 10 s after a taunt at the partner has begun (foc[5]): the talk rules end a taunt
; at somebody of the own group without a word. Data: count, foc, partner. Slots: ped, now, no = 0x20EAF96, back = 0x20EAF5E.
bits 64
    mov rdi, rax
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
    mov rcx, [rel ped]
    mov rcx, [rcx]
    mov rdx, [rel partner]
    cmp rdx, 1
    jbe .orig
    cmp rsi, rcx
    jne .rev
    cmp rdi, rdx
    je .no
    jmp .orig
.rev:
    cmp rsi, rdx
    jne .orig
    cmp rdi, rcx
    jne .orig
.no:
    lock inc qword [rel count]
    jmp [rel no]
.orig:
    xor eax, eax
    test rsi, rsi
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
no:      dq 0
back:    dq 0
