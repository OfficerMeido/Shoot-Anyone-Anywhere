; Fix 15 (test13): native 4A7F670 'may this ped use this weapon' -> 0x4ABBDB0(ped, hash). After finding the item in
; the ped's inventory (0xC59A70) it asks 0x1F89460(ped, item) (item flags, then the equip check 0xA48530 = fix 5).
; Hook that call at 0x4ABBE32 (rcx = ped, rdx = item): for the player the call is counted, its 'no' answers are
; counted and, with 'on' set, turned to yes (the item is in the player's inventory: 0xC59A70 found it).
; Slots: ped, f = 0x1F89460, back = 0x4ABBE37.
bits 64
    push rbx
    sub rsp, 0x28
    mov rbx, rcx
    call [rel f]
    add rsp, 0x28
    mov rcx, [rel ped]
    cmp rbx, [rcx]
    pop rbx
    jne out
    lock inc qword [rel c_pl]
    test al, al
    jnz out
    lock inc qword [rel c_no]
    cmp byte [rel on], 0
    je out
    mov eax, 1
out:
    jmp [rel back]
align 8
c_pl:  dq 0
c_no:  dq 0
on:    dq 0
ped:   dq 0
f:     dq 0
back:  dq 0
