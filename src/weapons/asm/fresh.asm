; fix 25: 0x20DEDF4 in 0x20DED90, a talk rule: 'did something of this kind happen between these two in the last minute' (rdi = who
; speaks, rbx = to whom, rsi = the question, [rsi + 0x18] = the kind, eax = when, 0 = never). For the partner about the player character the kinds
; 0x13, 0x8 and 0x38 never happened for 10 s after a taunt at the partner has begun (foc[5]); without this only the first two taunts are answered
; and then none for a minute. Data: count, foc, partner. Slots: ped, now, back = 0x20DEDFA (goes on with the flags of the cmp).
bits 64
    cmp rdi, [rel partner]
    jne .orig
    mov rcx, [rel ped]
    cmp rbx, [rcx]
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
    mov ecx, [rsi + 0x18]
    cmp ecx, 0x13
    je .never
    cmp ecx, 0x8
    je .never
    cmp ecx, 0x38
    jne .orig
.never:
    xor eax, eax
    lock inc qword [rel count]
.orig:
    cmp byte [rsi + 0x1C], 0
    mov ecx, eax
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
back:    dq 0
