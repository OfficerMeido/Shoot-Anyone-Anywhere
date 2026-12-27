; 2.3-test21 (reads only): the same function at 0x50AA0E1: al = answer of the change's own condition. Code 14: 1 = no, 2 = yes.
; Slots: ring, ped, back = 0x50A9FEA.
bits 64
%macro NOTE 0
    ; note (code in r8d, value in eax, ped in r9)
    push rdx
    push rcx
    mov rdx, [rel ring]
    test rdx, rdx
    jz %%skip
    test r9, r9
    jz %%skip
    mov rcx, [rel ped]
    cmp r9, [rcx]
    je %%skip
    mov ecx, 1
    lock xadd [rdx], ecx
    and ecx, 8191
    shl ecx, 5
    lea rdx, [rdx + rcx + 64]
    mov [rdx], r8d
    mov [rdx + 4], eax
    mov eax, [r9 + 0x9C]
    mov [rdx + 8], eax
%%skip:
    pop rcx
    pop rdx
%endmacro
    test r14, r14
    jz .out
    cmp dword [r14 + 4], 7
    jne .out
    push rax
    push r8
    push r9
    movzx eax, al
    and eax, 1
    inc eax
    lea r9, [rdi - 0x9C]
    mov r8d, 14
    NOTE
    pop r9
    pop r8
    pop rax
.out:
    jmp [rel back]
align 8
ring:  dq 0
ped:   dq 0
back:  dq 0
