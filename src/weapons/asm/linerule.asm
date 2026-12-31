; fix 25: 0x2D604FF, may this entry of a group of voice lines be used (al), rbx = the entry, [rsp + 0x48] = who. An entry without a
; line (+0x28 = 0) means 'say nothing'. For 10 s after a taunt at the partner he does not use those; the game then looks further.
; A line the game refuses because its few recordings were used is allowed for him in that time.
bits 64
    movzx edx, al
    mov r8, [rsp + 0x48]
    xor r9d, r9d                    ; what the answer must be for him: a line yes (also when all its recordings were used), no line no
    cmp dword [rbx + 0x28], 0
    setne r9b
    cmp r8, [rel partner]
    jne .end
    mov rcx, [rel foc]
    test rcx, rcx
    jz .end
    mov ecx, [rcx + 20]
    test ecx, ecx
    jz .end
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, ecx
    cmp eax, 10000
    ja .end
    mov edx, r9d
.end:
    test edx, edx
    jz .no
    mov eax, 1
    jmp [rel back]
.no:
    xor eax, eax
    jmp [rel no]
align 8
foc:   dq 0
partner: dq 1
now:   dq 0
no:    dq 0
back:  dq 0
