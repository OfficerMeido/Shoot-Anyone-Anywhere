; Fix 27: 0x69AF92 in 0x69AF30 (rdi = who or what, rsi = the door's data, +0x40 the door): something runs into a door, xmm6 = how hard, xmm0 = what the
; lock can take, r14b = 'it gives way'.
; Running into a locked door used the same strength as the 'Break Open' kick, so it broke the lock. For the player character a locked door gives way
; only within 4 s after 'Break Open' was pressed at it (foc[13] when, foc[14] at which door, from asm/breakstamp). Others are left as the game has it.
; Data: foc, always. Slots: ped, now, back = 0x69AF9A.
bits 64
    vucomiss xmm6, xmm0
    seta r14b
    mov rcx, [rsi + 0x40]
    test rcx, rcx
    jz .end
    cmp dword [rel always], 0
    je .end
    mov rax, [rel ped]
    cmp rdi, [rax]
    jne .end
    mov eax, [rcx + 0x34]
    test al, 1
    jz .end
    and eax, 0x280000
    cmp eax, 0x80000
    je .end
    mov r10, [rel foc]
    test r10, r10
    jz .end
    mov eax, [r10 + 52]             ; foc[13]: when 'Break Open' was pressed last
    test eax, eax
    jz .no
    mov r11, [rel now]
    mov r11d, [r11]
    sub r11d, eax
    cmp r11d, 4000
    jg .no
    cmp qword [rcx + 0x18], 0    ; one half of a double door: the other half may be the one that was pressed
    jne .end
    mov eax, [r10 + 56]             ; foc[14]: at which door
    xor eax, [rcx + 0x2C]
    test eax, 0x1FFFF
    jz .end
.no:
    xor r14d, r14d
.end:
    jmp [rel back]
align 8
foc:    dq 0
always: dq 0
ped:    dq 0
now:    dq 0
back:   dq 0
