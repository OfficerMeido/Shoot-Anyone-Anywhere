; 2.3-test17 (reads only): the answer of 0x4E9070 'does his firing pattern want a shot' in the gun update 0x4E8B90 (rsi = weapon handler, +8 = ped).
; Replaces the call. Slots: ring, ped, target, back.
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
    call [rel target]
    pushfq
    push rax
    push r8
    push r9
    mov r9, [rsi + 8]
    mov r8d, 3
    movzx eax, al
    NOTE
    pop r9
    pop r8
    pop rax
    popfq
    jmp [rel back]
align 8
ring:  dq 0
ped:   dq 0
target: dq 0
back:  dq 0
