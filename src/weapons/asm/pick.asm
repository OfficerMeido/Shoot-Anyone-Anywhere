; fix 25: 0xEA1AF5, the end of 0xEA1A70 'may this one be picked as target': rsi = the question ([rsi] = who looks, [rsi + 8] = the
; candidate), edi = the answer. When the player character looks and the partner stands close (time at foc + 8, up to 300 ms old) the answer is yes.
; Data: reach, inside (set by the thread), count, foc, partner. Slots: ped, hurt = 0x7C331D8 (injuries), now, back = 0xEA1AFC.
bits 64
    mov rcx, [rel partner]
    cmp [rsi + 8], rcx
    jne .other
    mov rax, [rel ped]
    mov rax, [rax]
    test rax, rax
    jz .end
    cmp [rsi], rax
    jne .end
    test dil, dil
    jnz .end
    mov rax, [rel foc]
    test rax, rax
    jz .end
    mov r10d, [rax + 8]
    test r10d, r10d
    jz .end
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, r10d
    cmp eax, 300
    ja .end
    lock inc qword [rel count]
    mov edi, 1
    jmp .end
.other:                             ; inside a building: the player character may pick everybody within 2 m who is on his feet (people who sit,
    test dil, dil                   ; dance or watch in a club are left out otherwise, and the blow goes to a table or nowhere)
    jnz .end
    cmp dword [rel inside], 0
    je .end
    mov rcx, [rel ped]
    mov rcx, [rcx]
    test rcx, rcx
    jz .end
    cmp [rsi], rcx
    jne .end
    mov rdx, [rsi + 8]
    test rdx, rdx
    jz .end
    cmp rdx, rcx
    je .end
    cmp byte [rdx + 0x30], 3
    jne .end
    movss xmm0, [rdx + 0x70]
    subss xmm0, [rcx + 0x70]
    mulss xmm0, xmm0
    movss xmm1, [rdx + 0x74]
    subss xmm1, [rcx + 0x74]
    mulss xmm1, xmm1
    addss xmm0, xmm1
    movss xmm1, [rdx + 0x78]
    subss xmm1, [rcx + 0x78]
    mulss xmm1, xmm1
    addss xmm0, xmm1
    ucomiss xmm0, [rel reach]
    jae .end
    jp .end
    mov rax, [rel hurt]
    mov rax, [rax]
    test rax, rax
    jz .end
    mov ecx, [rdx + 0x9C]
    and ecx, 0x1FFFF
    cmp ecx, 0x1FFFF
    je .end
    cmp byte [rax + rcx], 3
    jae .end
    mov edi, 1
.end:
    mov eax, edi
    add rsp, 0x28
    pop rdi
    jmp [rel back]
align 8
reach:   dd 4.0, 0
inside:  dq 0
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
hurt:    dq 0
now:     dq 0
back:    dq 0
