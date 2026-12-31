; Fix 27: 0x12C7315 and 0x12C733E in 0x12C7180 (r12 = who, rcx = door): 'can he force this door' (0x12C73F0), asked when somebody comes to a door.
; Running into a locked door used the same strength as the 'Break Open' kick, so it broke the lock. For the player character a locked door gives way
; only within 4 s after 'Break Open' was pressed at it (foc[13] when, foc[14] at which door, from asm/breakstamp). Others are left as the game has it.
; Data: foc, always. Slots: ped, now, ask = 0x12C73F0, back = 0x12C731A or 0x12C7343.
bits 64
    cmp dword [rel always], 0
    je .ask
    mov rax, [rel ped]
    cmp r12, [rax]
    jne .ask
    mov eax, [rcx + 0x34]
    test al, 1
    jz .ask
    and eax, 0x280000
    cmp eax, 0x80000
    je .ask
    mov r10, [rel foc]
    test r10, r10
    jz .ask
    mov eax, [r10 + 52]             ; foc[13]: when 'Break Open' was pressed last
    test eax, eax
    jz .no
    mov r11, [rel now]
    mov r11d, [r11]
    sub r11d, eax
    cmp r11d, 4000
    jg .no
    cmp qword [rcx + 0x18], 0    ; one half of a double door: the other half may be the one that was pressed
    jne .ask
    mov eax, [r10 + 56]             ; foc[14]: at which door
    xor eax, [rcx + 0x2C]
    test eax, 0x1FFFF
    jz .ask
.no:
    xor eax, eax
    jmp [rel back]
.ask:
    call [rel ask]
    jmp [rel back]
align 8
foc:    dq 0
always: dq 0
ped:    dq 0
now:    dq 0
ask:    dq 0
back:   dq 0
