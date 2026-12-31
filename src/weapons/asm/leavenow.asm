; Fix 25: the start of 0x33C09C0(rcx = task, edx = how urgent, r8 = event, r9 = out), 'may this person stop his scripted activity (task 0x72: at a
; table, dancing, watching) for this event'. The game keeps the event (task + 0x678) and lets him leave with a nice animation, but in clubs some
; never do and then ignore everything, gunfire too. Inside a building, not for mission characters (only the last one for them): somebody who has an event waiting for more
; than 1.5 s, who is refused for more than 3 s because of a fight or shots (event 0xA), or who is told to fight by the mod (foc[11]), leaves at once, with the game's own step for urgent events (0x2019AC0(task, 0)).
; Data: tab (256 places of 16 bytes), inside, count, foc. Slots: ped, now, leave = 0x2019AC0, back = 0x33C09C7.
bits 64
    push rbx
    push rsi
    push rdi
    sub rsp, 0x20
    mov rsi, rcx
    mov rdi, r8
    mov ebx, edx
    call .orig
    cmp ebx, 1
    je .out
    test rdi, rdi
    jz .out
    cmp dword [rel inside], 0
    je .out
    mov r8, [rsi + 0x10]
    test r8, r8
    jz .out
    cmp byte [r8 + 0x30], 3
    jne .out
    mov r9, [rel ped]
    cmp r8, [r9]
    je .out
    mov r9d, [r8 + 0xE8]
    shr r9d, 18
    and r9d, 15
    movzx ebx, al
    mov r8d, [r8 + 0x9C]
    test ebx, ebx
    jnz .answer
    cmp r9d, 6                      ; a script put him there: only the order of the mod counts
    jb .may
    cmp dword [rdi + 0x10], 0x2D
    jne .answer
.may:
    cmp dword [rdi + 0x10], 0x2D
    jne .wait
    mov rcx, [rel foc]
    test rcx, rcx
    jz .not
    cmp r8d, [rcx + 44]
    jne .not
    mov dword [rcx + 44], 0
    jmp .leave
.not:
    cmp r9d, 6
    jae .answer
.wait:
    mov rcx, [rel tab]
    test rcx, rcx
    jz .answer
    mov edx, r8d
    and edx, 255
    shl edx, 4
    add rcx, rdx                    ; his place: +0 who, +4 since when he is refused, +8 the last time, +12 an event is waiting
    mov rax, [rel now]
    mov eax, [rax]
    xor r9d, r9d
    cmp qword [rsi + 0x678], 0
    setne r9b
    jne .has
    cmp dword [rdi + 0x10], 0xA     ; a fight or shots close by: not kept as waiting, and it hides everything after it
    jne .answer
    mov edx, eax
    sub edx, [rcx + 8]
    cmp edx, 10000                  ; a long time ago: start again
    ja .first
.has:
    cmp [rcx], r8d
    jne .first
    cmp [rcx + 12], r9d
    jne .first
    mov [rcx + 8], eax
    sub eax, [rcx + 4]
    mov edx, 3000                   ; the others are allowed to go within 2.6 s
    mov r10d, 1500
    test r9d, r9d
    cmovnz edx, r10d
    cmp eax, edx
    jbe .answer
    mov dword [rcx], 0
    jmp .leave
.first:
    mov [rcx], r8d
    mov [rcx + 4], eax
    mov [rcx + 8], eax
    mov [rcx + 12], r9d
    jmp .answer
.leave:
    lock inc qword [rel count]
    mov rcx, rsi
    xor edx, edx
    call [rel leave_]
    mov ebx, 3
.answer:
    test ebx, ebx
    setnz al
.out:
    add rsp, 0x20
    pop rdi
    pop rsi
    pop rbx
    ret
.orig:
    push r15
    push r14
    push rsi
    push rdi
    push rbx
    jmp [rel back]
align 8
tab:     dq 0
inside:  dq 0
count:   dq 0
foc:     dq 0
ped:     dq 0
now:     dq 0
leave_:  dq 0
back:    dq 0
