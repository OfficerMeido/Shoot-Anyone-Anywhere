; Fix 25: 0x36D9E5A, where the game gets the answer of an action's check: eax = 1 yes, else the reason. rdi = its input (+0 who, +0x38 target).
; When the player character has the partner as target the time is kept (foc[0]: friendgate, mayhurt). The answer is not changed.
; Data: foc, partner. Slots: ped, now, no = 0x36DA0A7, back = 0x36D9E63.
bits 64
    mov r8, [rel ped]
    mov r8, [r8]
    test r8, r8
    jz .out
    cmp [rdi], r8
    jne .out
    mov rcx, [rdi + 0x38]
    test rcx, rcx
    jz .out
    cmp rcx, [rel partner]
    jne .out
    mov rdx, [rel foc]
    test rdx, rdx
    jz .out
    mov r9, [rel now]
    mov r9d, [r9]
    mov [rdx], r9d
.out:
    cmp eax, 1
    jne .no
    jmp [rel back]
.no:
    jmp [rel no]
align 8
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
no:      dq 0
back:    dq 0
