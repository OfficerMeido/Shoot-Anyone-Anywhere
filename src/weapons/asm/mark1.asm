; fix 25: 0x13EAD70, part of the close combat check 0x13EAAC0: refuses with 0x2F when the target carries the mark 'not to be hit
; up close' (+0x4F bit 5, +0xDB bit 5; the partner has it). [rsi] = who, rcx = the target's flags. The player goes past it.
; Slots: ped, skip = 0x13EADB3, back = 0x13EAD9C.
bits 64
    mov rax, [rel ped]
    mov rax, [rax]
    cmp rax, [rsi]
    jne .orig
    jmp [rel skip]
.orig:
    mov eax, 0x2f
    jmp [rel back]
align 8
ped:    dq 0
skip:   dq 0
back:   dq 0
