; Area-rule query 0x4F68BD0(&pos, edx = entity id, r8d = rule) -> bool.
; For the player character the rules in mask answer no (a building's slow-walk / no-movement rules); everything else
; runs the game's query unchanged.
; Slots: ped, back = 0x4F68BD6. Data from the end: back -8, ped -16, hits -20, mask -32.
bits 64
    mov r11, [rel ped]
    mov r11, [r11]
    test r11, r11
    jz orig
    cmp edx, [r11 + 0x9c]
    jne orig
    cmp r8d, 96
    jae orig
    bt [rel mask], r8d
    jnc orig
    lock inc dword [rel hits]
    xor eax, eax
    ret
orig:
    push rsi
    push rdi
    sub rsp, 0x58
    jmp [rel back]
align 8
mask: dd 0, 0, 0
hits: dd 0
ped:  dq 0
back: dq 0
