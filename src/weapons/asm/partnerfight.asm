; fix 25: 0x87F9E7 in 0x87F9B0, runs once a frame before the player character's own actions are started (rdi = the player character,
; rax = in use). The taunts at the partner (foc[5] = when the last one began) are counted; the second one (the button then says 'provoke') within 60 s makes the partner attack:
; 1.5 s later he gets the task 'answer a threat' with the player character as the threat. Made and sent like the game does it (0x4B01E71).
; foc[7] = when the fight began (partner.h keeps the 'not friends' answers on for 60 s from then).
; The same for somebody in a club who is busy and was provoked (counted by letreact); leavenow then lets him get up.
; Data: count, last (taunt counted), n (how many), foc, partner.
; Slots: now, hurt, ask = 0x4F200A0 (id -> person), pool = 0xAB56668 (tasks), wipe = 0x4C030, task = 0x16FD120, new = 0x871A00, parm = 0x5CA3AF0,
; make = 0x16FC2C0, send = 0x871790, back = 0x87F9ED.
bits 64
    push rax
    push rbp
    sub rsp, 0xA0
    mov rcx, [rel foc]
    test rcx, rcx
    jz .end
    cmp dword [rcx + 40], 2         ; somebody busy (letreact) was provoked: foc[8] who, foc[9] when, foc[10] how often
    jl .mate
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    sub eax, [rcx + 36]
    cmp eax, 1500
    jb .mate
    mov dword [rcx + 40], 0
    cmp eax, 6000
    ja .mate
    mov ecx, [rcx + 32]
    call [rel ask]
    test rax, rax
    jz .end
    cmp byte [rax + 0x30], 3
    jne .end
    cmp rax, rdi
    je .end
    mov rbp, rax
    mov rcx, [rel hurt]
    mov rcx, [rcx]
    test rcx, rcx
    jz .end
    mov eax, [rbp + 0x9C]
    and eax, 0x1FFFF
    cmp byte [rcx + rax], 3
    jae .end
    mov dword [rsp + 0x90], 0
    mov rcx, [rel foc]              ; leavenow: he may stop what he is doing for this
    mov eax, [rbp + 0x9C]
    mov [rcx + 44], eax
    jmp .give
.mate:
    mov edx, [rcx + 20]
    test edx, edx
    jz .nobody
    mov rax, [rel now]
    mov eax, [rax]
    or eax, 1
    cmp edx, [rel last]
    je .counted
    mov r8d, edx
    sub r8d, [rel last]
    cmp r8d, 60000
    jbe .more
    mov dword [rel n], 0
.more:
    mov [rel last], edx
    inc dword [rel n]
.counted:
    cmp dword [rel n], 2
    jl .end
    sub eax, edx
    cmp eax, 1500
    jb .end
    mov dword [rel n], 0
    cmp eax, 6000
    ja .end
    mov rbp, [rel partner]
    cmp rbp, 1
    jbe .end
    mov ecx, [rbp + 0x9C]
    call [rel ask]
    cmp rax, rbp
    jne .end
    mov dword [rsp + 0x90], 1
.give:
    ; a place for the task (lock free list, like 0x4B01E71)
    mov rcx, [rel pool]
    mov rcx, [rcx]
    test rcx, rcx
    jz .end
    mov rax, [rcx + 0x20]
.again:
    cmp eax, 0x1FFFE
    je .end
    mov r11, [rcx + 0x28]
    mov r9d, eax
    mov r10, rax
    mov edx, eax
    mov r8, 0xFFFFFFFF00000000
    and r10, r8
    mov r11d, [r11 + r9*4]
    and r11d, 0x1FFFF
    or r11, r10
    lock cmpxchg [rcx + 0x20], r11
    jne .again
    lock inc dword [rcx + 0x10]
    mov eax, [rcx + 0x30]
    mov r8, [rcx + 0x28]
    or [r8 + r9*4], eax
    mov rbx, [rcx]
    test rbx, rbx
    jz .end
    mov eax, [rcx + 8]
    imul eax, edx
    add rbx, rax
    cmp qword [rcx + 0x18], 0
    je .ctor
    mov rdx, rbx
    call [rel wipe]
.ctor:
    mov rcx, rbx
    mov rdx, rdi
    call [rel task]
    or byte [rbx + 0x34B], 8
    call [rel new]
    test rax, rax
    jz .end
    mov [rsp + 0x98], rax
    lea rcx, [rsp + 0x50]
    call [rel parm]
    mov rcx, [rsp + 0x98]
    mov edx, 2
    mov r8, rbx
    xor r9d, r9d
    lea rax, [rsp + 0x50]
    mov [rsp + 0x28], rax
    mov dword [rsp + 0x20], 0x195
    mov qword [rsp + 0x30], 0
    mov qword [rsp + 0x38], 0
    mov qword [rsp + 0x40], 0
    call [rel make]
    cmp dword [rsp + 0x90], 0
    je .send
    mov rcx, [rel now]              ; before it is sent: the first questions come at once
    mov ecx, [rcx]
    or ecx, 1
    mov rdx, [rel foc]
    mov [rdx + 28], ecx
    mov [rdx + 4], ecx
.send:
    mov rdx, [rsp + 0x98]
    mov ecx, [rbp + 0x9C]
    call [rel send]
    lock inc qword [rel count]
    jmp .end
.nobody:                            ; no taunt, or 'the partner' is another one now: the count begins anew
    mov dword [rel n], 0
.end:
    add rsp, 0xA0
    pop rbp
    pop rax
    add rax, 0xA0
    jmp [rel back]
align 8
count:   dq 0
last:    dq 0
n:       dq 0
foc:     dq 0
partner: dq 1
now:     dq 0
hurt:    dq 0
ask:     dq 0
pool:    dq 0
wipe:    dq 0
task:    dq 0
new:     dq 0
parm:    dq 0
make:    dq 0
send:    dq 0
back:    dq 0
