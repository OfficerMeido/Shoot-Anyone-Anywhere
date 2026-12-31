; fix 25: 0x37B5747, the end of 0x37B5720 'may this one attack that one': rdi = who, rsi = target or 0, eax = 0 yes, else the reason.
; Player character and partner who stands close: the reasons 5 ('not to be targeted' mark), 0x18 and 0x29 do not count.
bits 64
    test rsi, rsi
    jz .end
    mov r8, [rel ped]
    cmp rdi, [r8]
    jne .end
    cmp byte [rsi + 0x30], 3
    jne .end
    mov edx, eax
    mov eax, edx
    cmp rsi, [rel partner]
    jne .end
    cmp edx, 5
    je .look
    cmp edx, 0x18
    je .look
    cmp edx, 0x29
    jne .end
.look:
    mov rax, [rel foc]
    test rax, rax
    jz .keep
    mov r10d, [rax + 8]
    test r10d, r10d
    jz .keep
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, r10d
    cmp eax, 300
    ja .keep
    lock inc qword [rel count]
    xor edx, edx
.keep:
    mov eax, edx
.end:
    add rsp, 0x28
    pop rdi
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
back:    dq 0
