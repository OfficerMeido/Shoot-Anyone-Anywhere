; Fix 25: 0x17DEDF0(rcx = task 0x7, edx = next state): the dying task goes to another state. 5 = back to the animation a script had him play.
; Somebody the player character has hit inside a building goes to 1 (lies there) instead, see deadpose. Data: hit, inside, count. Slots: ped, back = 0x17DEDF7.
bits 64
    cmp edx, 5
    jne .end
    cmp dword [rel inside], 0
    je .end
    mov r8, [rel hit]
    test r8, r8
    jz .end
    mov r9, [rcx + 0x10]
    test r9, r9
    jz .end
    mov rax, [rel ped]
    cmp r9, [rax]
    je .end
    mov r9d, [r9 + 0x9C]
    movzx eax, r9b
    lea eax, [rax + rax*2]
    cmp [r8 + rax*8], r9d
    jne .end
    lock inc qword [rel count]
    mov edx, 1
.end:
    and byte [rcx + 0xC4], 0x7F
    jmp [rel back]
align 8
hit:     dq 0
inside:  dq 0
count:   dq 0
ped:     dq 0
back:    dq 0
