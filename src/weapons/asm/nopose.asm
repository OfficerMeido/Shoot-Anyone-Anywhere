; Fix 25: 0x1120AE1 in 0x1120AA0 (rsi = somebody's part in a scene a script plays, +0x160 = the next animation, rdi = who): the next animation
; is given, to a dead body too (with a new 'dying' task, so it moves again). Inside a building nothing is given to people the player character has
; hit who are down or dead, and for 5 minutes to somebody who stopped his animation because of shots or a fight (fled, from asm/animstop; the
; animation would put him back to his place): the game's own way
; for 'could not be given' (0x1120D18 with rbx = the animation) throws it away.
; Data: hit (ht_ped in hits.h), inside, count, fled (256 * who, when). Slots: ped, hurt = 0x7C331D8, now, drop = 0x1120D18, back = 0x1120AE8.
bits 64
    cmp byte [rdi + 0x30], 3
    jne .orig
    cmp dword [rel inside], 0
    je .orig
    mov rcx, [rel ped]
    cmp rdi, [rcx]
    je .orig
    mov r8d, [rdi + 0x9C]
    mov rcx, [rel hit]
    test rcx, rcx
    jz .foc
    movzx edx, r8b
    lea edx, [rdx + rdx*2]
    cmp [rcx + rdx*8], r8d
    jne .foc
    mov rcx, [rel hurt]
    mov rcx, [rcx]
    test rcx, rcx
    jz .foc
    mov edx, r8d
    and edx, 0x1FFFF
    cmp edx, 0x1FFFF
    je .foc
    cmp byte [rcx + rdx], 3
    jae .drop
.foc:
    mov rcx, [rel fled]
    test rcx, rcx
    jz .orig
    movzx edx, r8b
    cmp [rcx + rdx*8], r8d
    jne .orig
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, [rcx + rdx*8 + 4]
    cmp eax, 300000
    jae .orig
.drop:
    lock inc qword [rel count]
    mov rbx, [rsi + 0x160]
    jmp [rel drop]
.orig:
    cmp byte [rdi + 0x30], 3
    setne al
    jmp [rel back]
align 8
hit:     dq 0
inside:  dq 0
count:   dq 0
fled:    dq 0
ped:     dq 0
hurt:    dq 0
now:     dq 0
drop:    dq 0
back:    dq 0
