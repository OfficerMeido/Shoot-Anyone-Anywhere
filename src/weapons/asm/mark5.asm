; fix 25: 0x36C70B0, the same question for the other close hit: refuses with 0x35 for the mark +0x3A bit 3 (+0xC6 bit 3).
; [rsi] = who, rcx = the target's flags. The player goes past the marks. Slots: ped, skip = 0x36C70F2, back = 0x36C70DB.
bits 64
    mov rax, [rel ped]
    mov rax, [rax]
    cmp rax, [rsi]
    jne .orig
    jmp [rel skip]
.orig:
    mov eax, 0x35
    jmp [rel back]
align 8
ped:    dq 0
skip:   dq 0
back:   dq 0
