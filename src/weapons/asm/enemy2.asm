; fix 25: the start of 0x625430 (rcx = who's part, +8 = who; rdx = target) 'may I fight that one'.
; For the partner about the player character the answer is yes while the partner fights (foc[7] = when it began, 0 = no fight; partner.h ends it
; after 60 s). Without this the fight has no enemy (both are in one group) and ends at once.
bits 64
    mov r10, [rel foc]
    test r10, r10
    jz .orig
    cmp dword [r10 + 28], 0
    je .orig
    test rcx, rcx
    jz .orig
    mov rax, [rel ped]
    mov rax, [rax]
    test rax, rax
    jz .orig
    cmp rdx, rax
    jne .orig
    mov rax, [rcx + 8]
    and rax, -16
    cmp rax, [rel partner]
    jne .orig
    lock inc qword [rel count]
    mov eax, 1
    ret
.orig:
    push r14
    push rsi
    push rdi
    push rbp
    push rbx
    db 0x48, 0x83, 0xEC, 0x20
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
back:    dq 0
