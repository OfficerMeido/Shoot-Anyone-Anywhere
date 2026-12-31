; Fix 25: 0x12896A8 in 0x1289390, somebody (r13) who is busy with a scripted activity (r12 = task 0x72, at a table, dancing and so on) gets a
; message (rdi: +0xB8 about whom, +0xC0 which): the game would keep the message instead of letting him react. When it is about the player
; character (a taunt, a swing) he reacts like people elsewhere. Data: count, foc. Slots: ped, now, react = 0x128956A, back = 0x12896B0.
bits 64
    mov rcx, [rel ped]
    mov rcx, [rcx]
    test rcx, rcx
    jz .orig
    mov ecx, [rcx + 0x9C]
    cmp ecx, [rdi + 0xB8]
    jne .orig
    lock inc qword [rel count]
    cmp dword [rdi + 0xC0], 2       ; the answer to a taunt: busy people have none, so nothing would happen
    jne .go
    mov r8, [rel foc]
    test r8, r8
    jz .go
    mov r9d, [r13 + 0x9C]
    cmp r9d, [r8 + 24]
    jne .go
    mov eax, [r8 + 12]
    test eax, eax
    jz .go
    mov rcx, [rel now]
    mov ecx, [rcx]
    or ecx, 1
    mov edx, ecx
    sub edx, eax
    cmp edx, 4000
    ja .go
    mov dword [rdi + 0xC0], 39      ; 'what do you want' instead (the game's own confrontation), no reason
    mov dword [rdi + 0xC4], 0
    xor edx, edx                    ; count: foc[8] who, foc[9] when, foc[10] how often (partnerfight: the second time he fights)
    cmp r9d, [r8 + 32]
    jne .new
    mov eax, ecx
    sub eax, [r8 + 36]
    cmp eax, 60000
    ja .new
    mov edx, [r8 + 40]
.new:
    inc edx
    mov [r8 + 32], r9d
    mov [r8 + 36], ecx
    mov [r8 + 40], edx
.go:
    jmp [rel react]
.orig:
    mov rcx, [r12 + 0x678]
    jmp [rel back]
align 8
count:  dq 0
foc:    dq 0
ped:    dq 0
now:    dq 0
react:  dq 0
back:   dq 0
