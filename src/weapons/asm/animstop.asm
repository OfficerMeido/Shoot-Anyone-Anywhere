; Fix 25: the start of 0x4A38160(rcx = task, edx = how urgent, r8 = event, r9 = out), 'may this event stop the animation he plays (task 0x1)'.
; People a script has put in a club play one with the mark 'nothing stops this', not even death: shot dead they keep dancing.
; Inside a building the answer is yes for somebody the player character has hit (hit = ht_ped in hits.h, 24 bytes each, the first is who) who is
; down or dead (injury 3 and up), and for the order to fight the mod gives somebody who was provoked (event 0x2D, foc[11] who, foc[9] when).
; Also for somebody a script put there (origin 6 and 7) when it is about gunfire (events 0xA5, 0x103, 0x104, 0x146) or a threat (0xA, 0xE5, 0xE9) and the player character has
; aimed or fired in the last 10 s (foc[12]).
; Data: fled (256 * who, when), hit, inside, count, foc. Slots: ped, hurt = 0x7C331D8, now, back = 0x4A38166.
bits 64
    push rbx
    push rsi
    push rdi
    sub rsp, 0x20
    mov rsi, rcx
    mov rdi, r8
    call .orig
    movzx ebx, al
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
    mov r8d, [r8 + 0x9C]
    test bl, bl
    jnz .may
    mov rcx, [rel hit]
    test rcx, rcx
    jz .order
    movzx edx, r8b
    lea edx, [rdx + rdx*2]
    cmp [rcx + rdx*8], r8d
    jne .order
    mov rcx, [rel hurt]
    mov rcx, [rcx]
    test rcx, rcx
    jz .order
    mov edx, r8d
    and edx, 0x1FFFF
    cmp edx, 0x1FFFF
    je .order
    cmp byte [rcx + rdx], 3
    jae .yes
.order:
    test rdi, rdi
    jz .out
    mov rcx, [rel foc]
    test rcx, rcx
    jz .out
    mov rdx, [rel now]
    mov edx, [rdx]
    mov eax, [rdi + 0x10]
    cmp eax, 0x2D
    jne .gun
    cmp r8d, [rcx + 44]
    jne .out
    sub edx, [rcx + 36]
    cmp edx, 8000
    ja .out
    jmp .yes
.gun:                               ; shots, a wounded or dead person, people in panic close by
    mov r9, [rsi + 0x10]
    mov r9d, [r9 + 0xE8]
    shr r9d, 18
    and r9d, 15
    cmp r9d, 6
    jb .out
    cmp dword [rcx + 48], 0
    je .out
    sub edx, [rcx + 48]
    cmp edx, 10000
    jg .out
    cmp eax, 0xA                    ; threatened: a gun pointed at him, a robbery. Refused, it stays first and he never gets to hear the shots
    je .yes
    cmp eax, 0xE5                   ; the same seen close by
    je .yes
    cmp eax, 0xE9
    je .yes
    cmp eax, 0xA5
    je .yes
    cmp eax, 0x103
    je .yes
    cmp eax, 0x104
    je .yes
    cmp eax, 0x146
    jne .out
.may:                               ; the game lets him stop by itself: when it is about shots or a fight he may not be put back to his place either
    test rdi, rdi
    jz .out
    mov rax, [rsi + 0x10]
    mov eax, [rax + 0xE8]
    shr eax, 18
    and eax, 15
    cmp eax, 6
    jb .out
    mov rcx, [rel foc]
    test rcx, rcx
    jz .out
    mov r9, [rel now]
    mov r9d, [r9]
    mov eax, [rdi + 0x10]
    cmp eax, 0x2D
    jne .event
    cmp r8d, [rcx + 44]
    jne .aimed
    mov edx, r9d
    sub edx, [rcx + 36]
    cmp edx, 8000
    jbe .left
    jmp .aimed
.event:
    cmp eax, 0xA
    je .aimed
    cmp eax, 0xE5
    je .aimed
    cmp eax, 0xE9
    je .aimed
    cmp eax, 0xA3
    je .aimed
    cmp eax, 0xA5
    je .aimed
    cmp eax, 0xE2
    je .aimed
    cmp eax, 0x103
    je .aimed
    cmp eax, 0x104
    je .aimed
    cmp eax, 0x146
    jne .out
.aimed:
    mov edx, [rcx + 48]
    test edx, edx
    jz .out
    sub r9d, edx
    cmp r9d, 10000
    jg .out
.left:
    mov ebx, 2
    jmp .fled
.yes:
    lock inc qword [rel count]
    mov ebx, 3
.fled:
    mov rcx, [rel fled]
    test rcx, rcx
    jz .out
    movzx edx, r8b
    mov rax, [rel now]
    mov eax, [rax]
    mov [rcx + rdx*8], r8d          ; he left it: who, when (nopose: nothing new for 5 minutes, or he is put back to his place)
    mov [rcx + rdx*8 + 4], eax
.out:
    test ebx, ebx
    setnz al
    add rsp, 0x20
    pop rdi
    pop rsi
    pop rbx
    ret
.orig:
    push r15
    push r14
    push r13
    jmp [rel back]
align 8
fled:    dq 0
hit:     dq 0
inside:  dq 0
count:   dq 0
foc:     dq 0
ped:     dq 0
hurt:    dq 0
now:     dq 0
back:    dq 0
