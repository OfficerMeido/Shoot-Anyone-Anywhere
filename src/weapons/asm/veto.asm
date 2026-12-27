; 2.3-test21 (reads only): weapon state machine 0x50A9F50 at 0x50A9FE4: al = answer of one veto function ([r12+8]) for the
; change to state r14; rdi = owner (+0 = ped id). For 'fire' (type 7) a no is written down: code 14, the function's address.
; Slots: ring, ped, base = 0, yes = 0x50A9FFE, no = 0x50A9FEA.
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
    test al, al
    jnz .yes
    test r14, r14
    jz .no
    cmp dword [r14 + 4], 7
    jne .no
    push r8
    push r9
    mov rax, [r12 + 8]
    sub rax, [rel base]
    lea r9, [rdi - 0x9C]
    mov r8d, 14
    NOTE
    pop r9
    pop r8
.no:
    xor eax, eax
    jmp [rel no]
.yes:
    jmp [rel yes]
align 8
ring:  dq 0
ped:   dq 0
base:  dq 0
yes:   dq 0
no:    dq 0
