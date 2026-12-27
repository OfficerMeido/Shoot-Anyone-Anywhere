; Fix 23 part 1: the melee check 0x13EAAC0 refuses (code 0x1B1) when area rule 49 ('no fighting here') is on for
; either ped ([rsi] and rdi). Hook after the second rule question (0x13EAB6C: mov ecx, eax; mov eax, 0x1B1):
; when one of the two peds is the player, both answers become no. rdx is free here. Slots: ped, back = 0x13EAB73.
bits 64
    mov ecx, eax
    mov eax, 0x1B1
    mov rdx, [rel ped]
    mov rdx, [rdx]
    test rdx, rdx
    jz .out
    cmp rdi, rdx
    je .free
    push rax
    mov rax, [rsi]
    cmp rax, rdx
    pop rax
    jne .out
.free:
    test bl, bl
    jnz .cnt
    test cl, cl
    jz .out
.cnt:
    lock inc qword [rel c_pl]
    xor ebx, ebx
    xor ecx, ecx
.out:
    jmp [rel back]
align 8
c_pl:  dq 0
pad:   dq 0
ped:   dq 0
back:  dq 0
