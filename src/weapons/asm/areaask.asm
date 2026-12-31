; 0x577830 (ped, rule, weapon): 'is this area rule on for him with this weapon', read straight from his area data
; or from the map, past 0x4F68BD0. While the player is in a 'no weapons' building the answer is no for everyone else.
; Data: inside. Slots: ped, back = 0x577837.
bits 64
    cmp dword [rel inside], 0
    je orig
    mov rax, [rel ped]
    cmp rcx, [rax]
    je orig
    xor eax, eax
    ret
orig:
    push rsi
    push rdi
    push rbx
    sub rsp, 0x40
    jmp [rel back]
align 8
inside: dd 0, 0
ped:    dq 0
back:   dq 0
