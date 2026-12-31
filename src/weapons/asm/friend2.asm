; fix 25: 0xD2DED0 (behind the actions 0x64E6030 and 0x64A19B0) asks 0x4FE0120 the other way round (target, who, 1, 1, 1, 1).
; When 'who' (rdx) is the player the answer is no. Data: count. Slots: ped, fn, back.
bits 64
    mov rax, [rel ped]
    cmp rdx, [rax]
    jne .orig
    lock inc qword [rel count]
    xor eax, eax
    jmp [rel back]
.orig:
    call [rel fn]
    jmp [rel back]
align 8
count:  dq 0
ped:    dq 0
fn:     dq 0
back:   dq 0
