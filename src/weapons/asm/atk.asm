; Fix 3: 'may A attack B' 0xD1C240 (rcx = A, rdx = B) answers yes when A is the player.
; 2.3-test7: when someone else asks about attacking the player, the game's own answer is kept and counted
; (calls and 'no' answers, inside / outside) for the log.
; Data: foc, partner, calls_in, calls_out, no_in, no_out, inside. Slots: ped, back = 0xD1C246.
bits 64
    mov rax, [rel ped]
    cmp rcx, [rax]
    jne other
    mov eax, 1
    ret
other:
    cmp rdx, [rax]
    jne orig
    mov r10, [rel foc]              ; : the partner fights the player character (foc[7]): yes
    test r10, r10
    jz .ask
    cmp dword [r10 + 28], 0
    je .ask
    cmp rcx, [rel partner]
    jne .ask
    mov eax, 1
    ret
.ask:
    sub rsp, 0x28
    call orig
    add rsp, 0x28
    cmp dword [rel inside], 0
    je .out
    lock inc qword [rel cin]
    test al, al
    jnz .done
    lock inc qword [rel nin]
    ret
.out:
    lock inc qword [rel cout]
    test al, al
    jnz .done
    lock inc qword [rel nout]
.done:
    ret
orig:
    push r15
    push r14
    push r13
    jmp [rel back]
align 8
foc:    dq 0
partner: dq 1
cin:    dq 0
cout:   dq 0
nin:    dq 0
nout:   dq 0
inside: dd 0, 0
ped:    dq 0
back:   dq 0
