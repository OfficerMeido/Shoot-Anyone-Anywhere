; fix 25: the start of 0x4FE0120 (rcx = a, rdx = b, ...) 'are they friends'. For the player character and the partner, both ways
; round, the answer is no while the player character has the partner as target (up to 1.5 s after) and for 10 s after a hit on the partner.
; Everything else: the game's own answer.
; Data: count, foc (address of two times: last look at the partner, last hit on the partner), partner. Slots: ped, now, back.
bits 64
    mov rax, [rel ped]
    mov rax, [rax]
    test rax, rax
    jz .orig
    mov r11d, 1
    cmp rcx, rax
    jne .rev
    cmp rdx, [rel partner]
    je .pair
    jmp .orig
.rev:
    cmp rdx, rax
    jne .orig
    cmp rcx, [rel partner]
    jne .orig
    mov r11d, 2
.pair:
    mov rax, [rel foc]
    test rax, rax
    jz .orig
    push r11
    mov r10d, [rax]
    mov r11d, [rax + 4]
    mov rax, [rel now]
    mov eax, [rax]
    test r10d, r10d
    jz .two
    sub r10d, eax
    neg r10d
    cmp r10d, 1500
    jbe .yes
.two:
    cmp dword [rsp], 1              ; : the partner stands close (third time): only when the player character is a
    jne .three
    mov r10, [rel foc]
    mov r10d, [r10 + 8]
    test r10d, r10d
    jz .three
    sub r10d, eax
    neg r10d
    cmp r10d, 300
    jbe .yes
.three:
    test r11d, r11d
    jz .no
    sub eax, r11d
    cmp eax, 10000
    ja .no
.yes:
    lock inc qword [rel count]
    pop r11
    xor eax, eax
    ret
.no:
    pop r11
.orig:
    push r15
    push r14
    push r13
    push r12
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
back:    dq 0
