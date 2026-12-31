; Fix 25: 0x36C1AE0 (rdx = who, r8 = action, its target's number at +0x58): the game starts this action. When it is the player character's taunt
; (vt1, L2 + the melee button) the time is kept: foc[3] (and foc[6] = at whom), and foc[5] when it is at the partner. Data: foc, partner.
; Slots: ped, vt1 = 0x6496760, now, back = 0x36C1AE8.
bits 64
    mov rax, [rel ped]
    cmp rdx, [rax]
    jne .end
    mov rax, [r8]
    cmp rax, [rel vt1]
    jne .end
    mov r10, [rel foc]
    test r10, r10
    jz .end
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    mov [r10 + 12], eax
    mov r11d, [r8 + 0x58]
    mov [r10 + 24], r11d
    mov r11, [rel partner]
    cmp r11, 1
    jbe .end
    mov r11d, [r11 + 0x9C]
    cmp r11d, [r8 + 0x58]
    jne .end
    mov [r10 + 20], eax
.end:
    push r15
    push r14
    push r13
    push r12
    jmp [rel back]
align 8
foc:     dq 0
partner: dq 1
ped:     dq 0
vt1:     dq 0
now:     dq 0
back:    dq 0
