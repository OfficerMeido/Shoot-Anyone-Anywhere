; 2.3-test17: task 343 (shoot at target) tells the gun task 'only aim' (1) or 'fire' (2 / 4) by bit 1 of its flags
; +0x128, at 0x1415826 (rsi = task, rdi = ped). force != 0 (set by the mod while the player is inside): always 'fire'.
; Notes code 6: 0 = aim, 1 = fire by itself, 2 = forced. Slots: ring, ped, fire = 0x14158D6, aim = 0x141582C.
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
    push rax
    push r8
    push r9
    mov eax, 1
    test byte [rsi + 0x128], 2
    jnz .have
    xor eax, eax
    cmp dword [rel force], 0
    je .have
    mov r9, [rel ped]
    cmp rdi, [r9]
    je .have
    mov eax, 2
.have:
    push rax
    mov r9, rdi
    mov r8d, 6
    NOTE
    pop rax
    test eax, eax
    pop r9
    pop r8
    pop rax
    jz .aim
    jmp [rel fire]
.aim:
    jmp [rel aim]
align 8
force: dd 0, 0
ring:  dq 0
ped:   dq 0
fire:  dq 0
aim:   dq 0
