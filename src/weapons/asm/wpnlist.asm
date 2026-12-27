; Fix 16: native 4A8B730 (wheel script 0x66D3F, right after 'may use weapon'): 0x4AA66C0(&ped handle, weapon hash) is
; 'is this weapon blocked for this ped': when the ped's record has flag +0x13 bit 1 (a mission's weapon list is on)
; every weapon the list doesn't allow is blocked and the wheel greys it out and won't equip it. Hook its only call
; 0x4A8B761: for the player the answer is turned to 'not blocked'. rcx = &handle (stack copy), resolved again with
; 0x526E340 to compare with the player ped. Slots: ped, f = 0x4AA66C0, res = 0x526E340, back = 0x4A8B766.
bits 64
    push rbx
    sub rsp, 0x28
    mov rbx, rcx
    call [rel f]
    test al, al
    jz out
    mov [rsp + 0x20], rax
    mov rcx, rbx
    call [rel res]
    mov rcx, [rel ped]
    cmp rax, [rcx]
    mov rax, [rsp + 0x20]
    jne out
    lock inc qword [rel c_pl]
    cmp byte [rel on], 0
    je out
    xor eax, eax
out:
    add rsp, 0x28
    pop rbx
    jmp [rel back]
align 8
c_pl:  dq 0
pad:   dq 0
on:    dq 0
ped:   dq 0
f:     dq 0
res:   dq 0
back:  dq 0
