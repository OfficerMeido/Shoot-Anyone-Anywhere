; Fix 10: no-weapon-area hit check in the hit validator. Hook 0x26CFF0C (test al, al; jne 0x26D069F) after
; 0x4F68BD0(&pos, victim id, 2). r14 = victim. The 'guns do no damage here' answer is ignored for every victim
; except the player. Slots: ped, nodmg = 0x26D069F, back = 0x26CFF14.
bits 64
    test al, al
    je pass
    push rax
    mov rax, [rel ped]
    mov rax, [rax]
    cmp r14, rax
    pop rax
    jne pass
    jmp [rel nodmg]
pass:
    jmp [rel back]
align 8
ped:   dq 0
nodmg: dq 0
back:  dq 0
