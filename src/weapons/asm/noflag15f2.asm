; 2.3-test6: the gun probe marks a shot 'blocked' (byte +0x15F2 protected target / +0x15F0 no-fire space) for any
; ped. While the player is inside a restricted building (inside != 0) the mark is not set, for everyone (police).
; %1 = the offset. Data: inside, count. Slot: back.
bits 64
    pushfq
    cmp dword [rel inside], 0
    jne .skip
    popfq
    mov byte [rsi + 0x15f2], 1
    jmp [rel back]
.skip:
    lock inc qword [rel count]
    popfq
    jmp [rel back]
align 8
inside: dd 0, 0
count: dq 0
back:  dq 0
