; fix 25: 0x36C72C0: the other close hit refuses with 0x2E when the target carries the mark +0x4F bit 4 (+0xDB bit 4).
; [rsi] = who, rcx = the target's flags. The player goes past the marks. Slots: ped, skip = 0x36C7331, back = 0x36C731A.
bits 64
    mov rax, [rel ped]
    mov rax, [rax]
    cmp rax, [rsi]
    jne .orig
    jmp [rel skip]
.orig:
    mov eax, 0x2e
    jmp [rel back]
align 8
ped:    dq 0
skip:   dq 0
back:   dq 0
