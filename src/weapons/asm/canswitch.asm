; Fix 17: native 4A7F600 (wheel script 0x1A1AA8, when a gun is picked; free roam: yes, mission: no, and the wheel
; then never equips) -> 0x4ABBE40(&ped handle, weapon hash) 'may this ped switch to this weapon now'. In a mission
; it refuses through the ped's mission weapon block (component 0x4F3A1D0(id) +0x1454 bit 0x20, hash set +0x1458).
; Hook its call 0x4A7F632: when the answer is no and the ped is the player, ask 0x4ABBDB0(ped, hash) ('may use
; weapon': inventory check, with fix 15 the item check says yes) and use that answer, so only guns she has pass.
; Slots: ped, f = 0x4ABBE40, res = 0x526E340, mayuse = 0x4ABBDB0, back = 0x4A7F637.
bits 64
    push rbx
    push rbp
    sub rsp, 0x20
    mov rbx, rcx
    mov rbp, rdx
    call [rel f]
    test al, al
    jnz out
    mov rcx, rbx
    call [rel res]
    test rax, rax
    jz zero
    mov rcx, [rel ped]
    cmp rax, [rcx]
    jne zero
    lock inc qword [rel c_no]
    cmp byte [rel on], 0
    je zero
    mov rcx, rax
    mov rdx, rbp
    call [rel mayuse]
    test al, al
    jz zero
    lock inc qword [rel c_yes]
    mov eax, 1
    jmp out
zero:
    xor eax, eax
out:
    add rsp, 0x20
    pop rbp
    pop rbx
    jmp [rel back]
align 8
c_no:   dq 0
c_yes:  dq 0
on:     dq 0
ped:    dq 0
f:      dq 0
res:    dq 0
mayuse: dq 0
back:   dq 0
