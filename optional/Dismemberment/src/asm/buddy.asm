; Fix 6, first half: the bullet gore handler 0x26D7BA0 skips all cutting for peds with a player component (0x4E52850; the partner may have
; one too). Here only the character the player controls right now is skipped. The 'buddy' test right after it is patched out separately.
; Entered at 0x26D7FB3, rdi = ped. The game continues at 0x26D7FBA with 'test al, al' (al = skip). ecx is loaded again there.
bits 64
    mov rax, [rel ped]
    cmp rdi, [rax]
    sete al
    jmp [rel back]
align 8
ped:    dq 0
back:   dq 0
