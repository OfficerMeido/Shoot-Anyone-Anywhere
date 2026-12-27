; 2.3-test17 (reads only): the result of the gun update 0x4E8B90 at 0x4E8DC8: handler +0x2F (trigger), +0x34, +0x35.
; Slots: ring, ped, target = 0x4E90C0, back = 0x4E8DD0.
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
    mov r9, [rsi + 8]
    mov r8d, 5
    movzx eax, byte [rsi + 0x2F]
    NOTE
    pop r9
    pop r8
    pop rax
    popfq
    mov rcx, rsi
    call [rel target]
    jmp [rel back]
align 8
ring:  dq 0
ped:   dq 0
target: dq 0
back:  dq 0
