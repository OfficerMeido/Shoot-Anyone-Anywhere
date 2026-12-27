; Fix 6, second half: 'may this ped lose a limb' 0x33A9680 (rcx = ped) -> al. The game says no when 0x4E52750 says 'protected', and that
; includes every mission character who is friendly with the player, every buddy, the partner and everyone in the player's group.
; Here only the character the player controls right now stays protected.
; Entered at 0x33A9685 with rsp aligned and 32 bytes of shadow space. Data from the end: 3 slots, in front of them the
; address of the mod's three counters (cut allowed, refused by the game, protected). This memory is read-only once patched.
bits 64
    mov rsi, rcx
    call [rel can]            ; the game's general test: gore on, model allows it (tag NoGoreDamage), time since death
    mov r11, [rel cnt]
    test al, al
    jz refused
    mov rax, [rel ped]
    cmp rsi, [rax]
    je keep
    lock inc dword [r11]
    mov al, 1
    jmp [rel back]
refused:
    lock inc dword [r11 + 4]
    xor eax, eax
    jmp [rel back]
keep:
    lock inc dword [r11 + 8]
    xor eax, eax
    jmp [rel back]
align 8
cnt:    dq 0
can:    dq 0
ped:    dq 0
back:   dq 0
