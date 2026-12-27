; Fix 23 part 2: the melee check 0x369EF90 refuses (code 0x1B1) when area rule 50 is on for its ped (r14).
; Hook after the question (0x369EFF0: mov ecx, eax; mov eax, 0x1B1): for the player the answer becomes no.
; rdx is free here. Slots: ped, back = 0x369EFF7.
bits 64
    mov ecx, eax
    mov eax, 0x1B1
    test cl, cl
    jz .out
    mov rdx, [rel ped]
    cmp r14, [rdx]
    jne .npc
    lock inc qword [rel c_pl]
    xor ecx, ecx
    jmp .out
.npc:
    lock inc qword [rel c_npc]
.out:
    jmp [rel back]
align 8
c_npc: dq 0
c_pl:  dq 0
ped:   dq 0
back:  dq 0
