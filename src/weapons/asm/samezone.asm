; Fix 10: 0x8EC688 in 0x8EC540 'may this one attack that one' (rsi = who): the answer is no, reason 0x2A, when of the player character and the
; target only one stands inside the player's own marked area (dance floor, bar and so on in clubs). For the player character that does not count,
; so punches reach everyone there. Slots: ped, yes = 0x8EC650, no = 0x8EC65D.
bits 64
    mov rax, [rel ped]
    cmp rsi, [rax]
    je .yes
    mov eax, 0x2A
    jmp [rel no]
.yes:
    jmp [rel yes]
align 8
ped:  dq 0
yes:  dq 0
no:   dq 0
