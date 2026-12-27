; 2.3-test20 (reads only): weapon state change 0x50AA210 at 0x50AA2CD, when the wanted state is 'fire' (7). Code 12:
; bit 0 r15b ready, 1 bpl, 2 r13b pressed (+0x2D), 3 bl (+0x2C), 4 trigger (+0x2F), 5 +0x29, 6 dl, 7 al; from bit 8: the state he is in.
; rsi = handler, rcx = wanted state. Slots: ring, ped, yes = 0x50AA37F, back = 0x50AA2D7.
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
    cmp dword [rcx + 4], 7
    je .fire
    jmp [rel back]
.fire:
    push rax
    push r8
    push r9
    push r10
    and eax, 1
    shl eax, 7
    movzx r8d, r15b
    and r8d, 1
    shl r8d, 0
    or eax, r8d
    movzx r8d, bpl
    and r8d, 1
    shl r8d, 1
    or eax, r8d
    movzx r8d, r13b
    and r8d, 1
    shl r8d, 2
    or eax, r8d
    movzx r8d, bl
    and r8d, 1
    shl r8d, 3
    or eax, r8d
    movzx r8d, byte [rsp + 0x20 + 0x27]
    and r8d, 1
    shl r8d, 4
    or eax, r8d
    movzx r8d, byte [rsi + 0x29]
    and r8d, 1
    shl r8d, 5
    or eax, r8d
    movzx r8d, dl
    and r8d, 1
    shl r8d, 6
    or eax, r8d
    mov r10, [rsp + 0x20 + 0x30]
    movzx r8d, byte [r10 + 4]
    shl r8d, 8
    or eax, r8d
    mov r9, [rsi + 8]
    mov r8d, 12
    NOTE
    pop r10
    pop r9
    pop r8
    pop rax
    jmp [rel yes]
align 8
ring:  dq 0
ped:   dq 0
yes:   dq 0
back:  dq 0
