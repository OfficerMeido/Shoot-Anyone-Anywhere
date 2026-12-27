; 2.3-test7 (count only): the gun probe 0x103CD40 (rcx+8 = ped) run for anyone but the player, inside / outside.
; Data: in, out, inside. Slots: ped, back = 0x103CD48.
bits 64
    mov rax, [rcx + 8]
    mov r11, [rel ped]
    cmp rax, [r11]
    je .orig
    cmp dword [rel inside], 0
    je .out
    lock inc qword [rel cin]
    jmp .orig
.out:
    lock inc qword [rel cout]
.orig:
    push r15
    push r14
    push r13
    push r12
    jmp [rel back]
align 8
cin:    dq 0
cout:   dq 0
inside: dd 0, 0
ped:    dq 0
back:   dq 0
