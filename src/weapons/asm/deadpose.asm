; Fix 25: 0x17DE0F0 in 0x17DE020, somebody (rdi) who is dying (rsi = task 0x7) lies on the ground: [rsi + 0x132] bit 6 = go back to the animation a
; script had him play (task + 0x170), dead or not. Not for people the player character has hit inside a building: they stay down.
; Data: hit (ht_ped in hits.h, 24 bytes each, the first is who), inside, count. Slots: ped, go = 0x17DE0FD, pose = 0x17DE33B.
bits 64
    test byte [rsi + 0x132], 0x40
    jz .go
    cmp dword [rel inside], 0
    je .pose
    mov rcx, [rel hit]
    test rcx, rcx
    jz .pose
    mov rax, [rel ped]
    cmp rdi, [rax]
    je .pose
    mov r8d, [rdi + 0x9C]
    movzx edx, r8b
    lea edx, [rdx + rdx*2]
    cmp [rcx + rdx*8], r8d
    jne .pose
    lock inc qword [rel count]
.go:
    jmp [rel go]
.pose:
    jmp [rel pose]
align 8
hit:     dq 0
inside:  dq 0
count:   dq 0
ped:     dq 0
go:      dq 0
pose:    dq 0
