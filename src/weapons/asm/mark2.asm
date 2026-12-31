; fix 25: 0x369EF90, a second close combat check: the same mark and one like it (+0x31 bit 4, +0xBD bit 4) refuse with 0x10B.
; [rsi] = who, rcx = the target's flags. The player goes past both; the tests after them stay.
; Slots: ped, skip = 0x369F0A0, back = 0x369F076.
bits 64
    mov rax, [rel ped]
    mov rax, [rax]
    cmp rax, [rsi]
    jne .orig
    mov eax, 0x10b
    jmp [rel skip]
.orig:
    test byte [rcx + 0x31], 0x10
    mov eax, 0x10b
    jmp [rel back]
align 8
ped:    dq 0
skip:   dq 0
back:   dq 0
