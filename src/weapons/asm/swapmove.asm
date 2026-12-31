; fix 25: 0x871795 in 0x871790 (ecx = who, rdx = a message to him). After the taunt at the partner has begun (foc[5], for 10 s) the game
; tells the partner 'do move 2 at the player character', the answer strangers give. The partner has no line for that and only stands there; so the
; message becomes move 76 with the reason 0xEF270AC1, what the game itself sends when the partner says something to the player character.
; Data: count, foc, partner. Slots: ped, now, vt = 0x621D5C0 (kind of message), look = 0x4FDF400, back = 0x87179D.
bits 64
    test rdx, rdx
    jz .orig
    mov rax, [rel foc]
    test rax, rax
    jz .orig
    mov r8d, [rax + 20]
    test r8d, r8d
    jz .orig
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    sub eax, r8d
    cmp eax, 10000
    ja .orig
    mov rax, [rel vt]
    cmp rax, [rdx]
    jne .orig
    cmp dword [rdx + 0xC0], 2
    jne .orig
    mov r9, [rel partner]
    cmp r9, 1
    jbe .orig
    cmp ecx, [r9 + 0x9C]
    jne .orig
    mov rax, [rel ped]
    mov rax, [rax]
    test rax, rax
    jz .orig
    mov eax, [rax + 0x9C]
    cmp eax, [rdx + 0xB8]
    jne .orig
    mov dword [rdx + 0xC0], 76
    mov dword [rdx + 0xC4], 0xEF270AC1
    lock inc qword [rel count]
.orig:
    mov rsi, rdx
    call [rel look]
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
vt:      dq 0
look:    dq 0
back:    dq 0
