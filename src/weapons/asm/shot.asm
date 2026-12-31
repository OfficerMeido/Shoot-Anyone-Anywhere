; Fix 7: 'shot blocked?' 0x4E94B0 (rcx+8 = ped) answers no for the player. 2.3-test7: for everyone else the game's
; own answer is kept; calls and 'yes' answers are counted (inside / outside) for the log.
; Data: calls_in, calls_out, blocked_in, blocked_out, inside. Slots: ped, back = 0x4E94B7.
bits 64
    mov rax, [rcx + 8]
    mov r11, [rel ped]
    cmp rax, [r11]
    jne other
    lock inc qword [rel mine]
    xor eax, eax
    ret
other:
    sub rsp, 0x28
    call orig
    add rsp, 0x28
    cmp dword [rel inside], 0
    je .out
    lock inc qword [rel cin]
    test al, al
    jz .done
    lock inc qword [rel bin]
    ret
.out:
    lock inc qword [rel cout]
    test al, al
    jz .done
    lock inc qword [rel bout]
.done:
    ret
orig:
    push rsi
    push rdi
    push rbx
    sub rsp, 0x30
    jmp [rel back]
align 8
mine:   dq 0             ; the player's own questions (aiming, firing)
cin:    dq 0
cout:   dq 0
bin:    dq 0
bout:   dq 0
inside: dd 0, 0
ped:    dq 0
back:   dq 0
