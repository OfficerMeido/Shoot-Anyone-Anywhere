; fix 25: 0x37B9196 in 0x37B8C40, a close blow has reached somebody. The game drops it when one of the two is the player character and the
; other one the partner (0x4E72580 + 0x4E238F0), unless the blow itself is marked for it ([rax + 0xBC] below 0).
; Here: such a blow counts when the other one is the blow's target ([rsp + 0x560]) or was picked with the melee button up to 3 s ago (foc[1]).
; r13 = who is hit, [rsp + 0x68] = who hits. rax, rcx, rdx, r8-r11 are free here.
; Slots: ped, now, hit = 0x37B92B0, back = 0x37B91A3.
bits 64
    cmp dword [rax + 0xBC], 0
    js .go
    mov r8, [rsp + 0x68]
    mov rcx, [rel ped]
    mov rcx, [rcx]
    mov rdx, [rel partner]
    cmp r8, rcx
    jne .rev
    xor r9d, r9d
    cmp r13, rdx
    jne .log
    jmp .pair
.rev:
    cmp r8, rdx
    jne .orig
    cmp r13, rcx
    jne .orig
.pair:
    mov r9d, 1
    cmp r13, [rsp + 0x560]
    je .count
    mov rcx, [rel foc]
    test rcx, rcx
    jz .no
    mov ecx, [rcx + 4]
    test ecx, ecx
    jz .no
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, ecx
    cmp eax, 3000
    jbe .count
.no:
    xor r9d, r9d
    jmp .log
.count:
    lock inc qword [rel count]
.log:
    test r9d, r9d
    jz .orig
.go:
    jmp [rel hit]
.orig:
    jmp [rel back]
align 8
count:   dq 0
foc:     dq 0
partner: dq 1
ped:     dq 0
now:     dq 0
hit:     dq 0
back:    dq 0
