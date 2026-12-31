; Fix 27: 0x30ABD4B in 0x30ABC00 (r15 = who, r14 = the door's data, +0x40 the door): somebody hits a door while he goes through it.
; Running into a locked door used the same strength as the 'Break Open' kick, so it broke the lock. For the player character a locked door gives way
; only within 4 s after 'Break Open' was pressed at it (foc[13] when, foc[14] at which door, from asm/breakstamp). Others are left as the game has it.
; Data: foc, always. Slots: ped, now, out = 0x30ABE06 (nothing happens to the door), back = 0x30ABD52. Goes back with the answer of the test at its place.
bits 64
    mov rcx, [r14 + 0x40]
    test rcx, rcx
    jz .go
    cmp dword [rel always], 0
    je .go
    mov rax, [rel ped]
    cmp r15, [rax]
    jne .go
    mov eax, [rcx + 0x34]
    test al, 1
    jz .go
    and eax, 0x280000
    cmp eax, 0x80000
    je .go
    mov r10, [rel foc]
    test r10, r10
    jz .go
    mov eax, [r10 + 52]             ; foc[13]: when 'Break Open' was pressed last
    test eax, eax
    jz .no
    mov r11, [rel now]
    mov r11d, [r11]
    sub r11d, eax
    cmp r11d, 4000
    jg .no
    cmp qword [rcx + 0x18], 0    ; one half of a double door: the other half may be the one that was pressed
    jne .go
    mov eax, [r10 + 56]             ; foc[14]: at which door
    xor eax, [rcx + 0x2C]
    test eax, 0x1FFFF
    jz .go
.no:
    jmp [rel out]
.go:
    test byte [rsi + 0x500], 0x40
    jmp [rel back]
align 8
foc:    dq 0
always: dq 0
ped:    dq 0
now:    dq 0
out:    dq 0
back:   dq 0
