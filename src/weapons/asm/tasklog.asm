; 2.3-test17 (reads only): every AI task of every character but the player goes through 0x50B1FF0(rcx = task) when
; it updates. +0 vtable, +0x10 ped, +0xD0 = type (bits 0-10) and state (18-24). Codes: vtable - base with +0xD0;
; 1 = task 343 +0x128 (flags); 2 = task 338 +0x100 (1 = only aim, 2.. = fire).
; Slots: ring, ped, base, back = 0x50B1FF5.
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
    pushfq
    push rax
    push r8
    push r9
    push r10
    mov r9, [rcx + 0x10]
    test r9, r9
    jz .orig
    cmp byte [r9 + 0x30], 3
    jne .orig
    mov r8, [rcx]
    sub r8, [rel base]
    mov r10d, r8d
    mov eax, [rcx + 0xD0]
    NOTE
    cmp r10d, 0x665A9A0
    jne .n1
    mov r8d, 1
    mov eax, [rcx + 0x128]
    NOTE
.n1:
    cmp r10d, 0x63445A0
    jne .orig
    mov r8d, 2
    mov eax, [rcx + 0x100]
    NOTE
.orig:
    pop r10
    pop r9
    pop r8
    pop rax
    popfq
    push r15
    push r14
    push rsi
    jmp [rel back]
align 8
ring:  dq 0
ped:   dq 0
base:  dq 0
back:  dq 0
