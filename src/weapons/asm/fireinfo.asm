; 2.3-test18 (reads only): gun update 0x4E8B90 at 0x4E8CAB (rsi = handler, r12 = pose data or 0, r15 = weapon).
; Codes: 7 = pose type +4 (255 none) | handler +0x88 << 8 | +0x8C << 16; 8 = rounds in the gun; 9 = distance.
; Slots: ring, ped, back = 0x4E8CB3.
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
%macro DIST 0
    ; eax = distance ped r9 - player in 0.1 m (0x7FFFFFFF unknown); keeps everything else
    sub rsp, 0x28
    movups [rsp], xmm0
    movups [rsp + 0x10], xmm1
    push rcx
    mov eax, 0x7FFFFFFF
    test r9, r9
    jz %%d
    mov rcx, [rel ped]
    mov rcx, [rcx]
    test rcx, rcx
    jz %%d
    cmp rcx, r9
    je %%d
    mov rcx, [rcx + 0xF0]
    test rcx, rcx
    jz %%d
    movups xmm0, [rcx]
    mov rcx, [r9 + 0xF0]
    test rcx, rcx
    jz %%d
    movups xmm1, [rcx]
    subps xmm0, xmm1
    mulps xmm0, xmm0
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0x55
    addss xmm1, xmm0
    shufps xmm0, xmm0, 0xAA
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    mulss xmm0, [rel ten]
    cvttss2si eax, xmm0
    test eax, eax
    jns %%d
    mov eax, 0x7FFFFFFF
%%d:
    pop rcx
    movups xmm0, [rsp]
    movups xmm1, [rsp + 0x10]
    add rsp, 0x28
%endmacro
; ZF = 0 when shots are to be forced: ring+4 (set by the mod while the player is inside) and ped r9 within 20 m
%macro NEAR 0
    mov rax, [rel ring]
    test rax, rax
    jz %%n
    cmp dword [rax + 4], 0
    je %%n
    DIST
    cmp eax, 200
    ja %%no
    or eax, 1
    jmp %%n
%%no:
    xor eax, eax
%%n:
%endmacro
    push rax
    push r8
    push r9
    push r10
    mov r9, [rsi + 8]
    mov eax, 255
    test r12, r12
    jz .p
    movzx eax, byte [r12 + 4]
.p:
    movzx r8d, byte [rsi + 0x88]
    shl r8d, 8
    or eax, r8d
    movzx r8d, byte [rsi + 0x8C]
    shl r8d, 16
    or eax, r8d
    mov r8d, 7
    NOTE
    test byte [r15 + 0x11CB], 2
    jz .d
    mov eax, [r15 + 0x338]
    movzx r8d, word [r15 + 0x330]
    cmp eax, r8d
    jae .d
    lea r8, [rax + rax * 4]
    shl r8, 2
    add r8, [r15 + 0x328]
    mov eax, [r8 + 0xC]
    mov r8d, 8
    NOTE
.d:
    DIST
    mov r8d, 9
    NOTE
    pop r10
    pop r9
    pop r8
    pop rax
    mov rcx, r15
    mov edx, 0xFFFFFFFF
    jmp [rel back]
align 8
ten:   dd 10.0, 0
ring:  dq 0
ped:   dq 0
back:  dq 0
