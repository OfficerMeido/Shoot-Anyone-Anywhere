; Fix 27: 0x1D60F66 in 0x1D60E80 (a door is hit or kicked; rsi = the door, xmm1 = how hard): 'hard enough?'. A locked door that can be broken
; open (bits 0 and 8, not bit 21) always gives way when 'always' is set. Data: always. Slots: hard = 0x3AE7E50, back = 0x1D60F6D.
bits 64
    call [rel hard]
    test al, al
    jnz .out
    cmp dword [rel always], 0
    je .no
    mov rcx, [rsi + 0x40]
    mov ecx, [rcx + 0x34]
    and ecx, 0x200101
    cmp ecx, 0x101
    jne .no
    mov al, 1
    jmp .out
.no:
    xor eax, eax
.out:
    test al, al
    jmp [rel back]
align 8
always: dq 0
hard:   dq 0
back:   dq 0
