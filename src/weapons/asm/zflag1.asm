; Fix 20 part 1: native 0x4BC9CC0 (ped, flag) (call of 0x2145C70 at 0x4BC9D09) from the weapon zone script (hash in 'want', the
; script running now is read from the native-call hook, 'curp') is left out for the player. The value passed
; (rdx) is kept in a ring of 16 for the log. Slots: ped, f, res = 0x526E340, back.
bits 64
    push rcx
    push rdx
    push r8
    push r9
    sub rsp, 0x20
    mov rax, [rel curp]
    test rax, rax
    jz .orig
    mov eax, [rax]
    cmp eax, [rel want]
    jne .orig
    mov rax, [rsp + 0x38]
    mov rcx, [rel ped]
    cmp rax, [rcx]
    jne .orig
    test rax, rax
    jz .orig
    lock inc qword [rel c_pl]
    mov eax, 1
    lock xadd [rel widx], eax
    and eax, 15
    lea rcx, [rel ring]
    mov rdx, [rsp + 0x30]
    mov [rcx + rax * 8], rdx
    cmp byte [rel on], 0
    je .orig
    cmp byte [rel on], 2
    je .zero
    add rsp, 0x20
    pop r9
    pop r8
    pop rdx
    pop rcx
    jmp [rel back]
.zero:                   ; test34: the call goes ahead with its frame value 0 (it only holds for that frame)
    add rsp, 0x20
    pop r9
    pop r8
    pop rdx
    pop rcx
    xor edx, edx
    call [rel f]
    jmp [rel back]
.orig:
    add rsp, 0x20
    pop r9
    pop r8
    pop rdx
    pop rcx
    call [rel f]
    jmp [rel back]
align 8
ring:  times 16 dq 0
widx:  dd 0
want:  dd 0
curp:  dq 0
c_pl:  dq 0
pad:   dq 0
on:    dq 0
ped:   dq 0
f:     dq 0
res:   dq 0
back:  dq 0
