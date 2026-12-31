; Fix 25: 0x53242E0(rcx = somebody's AI, +8 = who) 'does he ignore all events' (a script can ask for that). Such people cannot be taunted or robbed
; (reason 0x5D) and do not hear shots. Inside a building the answer is no when the player character wants something from him (the three places that
; give reason 0x5D ask), and for 10 s after the player character has aimed or fired (foc[12]). Not for the partner.
; Data: inside, count, foc, partner. Slots: ped, now, w1 = 0x283F5A0, w2 = 0x369F0F9, w3 = 0x36C69A8, back = 0x53242E5.
bits 64
    push rbx
    sub rsp, 0x20
    mov rbx, rcx
    call .orig
    test al, al
    jz .out
    cmp dword [rel inside], 0
    je .yes
    mov rdx, [rbx + 8]
    and rdx, -16
    jz .yes
    cmp byte [rdx + 0x30], 3
    jne .yes
    mov rcx, [rel ped]
    cmp rdx, [rcx]
    je .yes
    cmp rdx, [rel partner]
    je .yes
    mov rcx, [rsp + 0x28]
    cmp rcx, [rel w1]
    je .no
    cmp rcx, [rel w2]
    je .no
    cmp rcx, [rel w3]
    je .no
    mov r8, [rel foc]
    test r8, r8
    jz .yes
    mov r8d, [r8 + 48]
    test r8d, r8d
    jz .yes
    mov r9, [rel now]
    mov r9d, [r9]
    sub r9d, r8d
    cmp r9d, 10000
    jg .yes
.no:
    lock inc qword [rel count]
    xor eax, eax
    jmp .out
.yes:
    mov al, 1
.out:
    add rsp, 0x20
    pop rbx
    ret
.orig:
    push rsi
    sub rsp, 0x20
    jmp [rel back]
align 8
inside:  dq 0
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
w1:      dq 0
w2:      dq 0
w3:      dq 0
back:    dq 0
