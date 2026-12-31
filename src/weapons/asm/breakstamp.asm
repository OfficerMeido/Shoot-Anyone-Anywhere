; Fix 27: 0x36C1AF3 in 0x36C1AE0 (rdx = who, r8 = action, its target's number at +0x58): the game starts this action. When the player character starts
; the door action (vt1, 'Break Open') the time and the door are kept: foc[13], foc[14]. Data: foc, always. Slots: ped, vt1 = 0x64A4F80, now, back = 0x36C1AFA.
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
    mov eax, [r8 + 0x58]
    mov [r10 + 56], eax
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    mov [r10 + 52], eax
.end:
    mov eax, [r8 + 0x88]
    jmp [rel back]
align 8
foc:    dq 0
always: dq 0
ped:    dq 0
vt1:    dq 0
now:    dq 0
back:   dq 0
