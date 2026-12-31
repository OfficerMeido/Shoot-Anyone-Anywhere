; Fix 25: the game's action checks (0x369EF90, 0x36B4010, 0x36BC8A0, 0x36EDB70) refuse with reason 0x139 when
; 0x4FE0120 (who, target, 1, 1, 1, 1) says that the two are friends. When 'who' is the player the answer is no.
; Reached with a jmp in place of the call, so the call's stack arguments are where it needs them.
; Data: count, friends (how often the player was let through / asked by others). Slots: ped, fn, back.
bits 64
    mov rax, [rel ped]
    cmp rcx, [rax]
    jne .orig
    lock inc qword [rel count]
    xor eax, eax
    jmp [rel back]
.orig:
    lock inc qword [rel others]
    call [rel fn]
    jmp [rel back]
align 8
count:  dq 0
others: dq 0
ped:    dq 0
fn:     dq 0
back:   dq 0
