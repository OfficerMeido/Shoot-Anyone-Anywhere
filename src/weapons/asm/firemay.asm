; 2.3-test19: the answer of 0x4E9140 'may he fire now' in the gun update 0x4E8B90 (rsi = weapon handler, +8 = ped,
; +0x2F trigger held, +0x4C time of the last press; ebp = weapon fires on while held). The game's own answer is kept.
; Only for a character near the player while ring+4 is set: a trigger held longer than 400 ms on a gun that needs a new
; press per shot is let go for one update.
; Slots: ring, ped, target, time = 0xABBEF40, back.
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
    call [rel target]
    push r8
    push r9
    mov r9, [rsi + 8]
    movzx eax, al
    push rax
    mov r8d, 4
    NOTE
    test eax, eax
    jz .keep
    test bpl, 1
    jnz .keep
    cmp byte [rsi + 0x2F], 0
    je .keep
    mov rax, [rel time]
    mov eax, [rax]
    sub eax, [rsi + 0x4C]
    cmp eax, 400
    jb .keep
    NEAR
    jz .keep
    pop rax
    xor eax, eax
    jmp .out
.keep:
    pop rax
.out:
    pop r9
    pop r8
    jmp [rel back]
align 8
ten:   dd 10.0, 0
ring:  dq 0
ped:   dq 0
target: dq 0
time:  dq 0
back:  dq 0
