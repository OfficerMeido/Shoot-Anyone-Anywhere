; fix 25: 0x12F5B50, asked when the button is pressed: refuses with 0x35 for the mark +0x31 bit 4 (+0xBD bit 4).
; [rsi] = who, rcx = the target's flags. The player goes past the marks. Slots: ped, skip = 0x12F5B8C, back = 0x12F5B7D.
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
