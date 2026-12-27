; 2.3-test9: the position lookup behind area rules, one level lower: 0x52893E0(&pos, rule, ..) = area that has the
; rule, or 0. Some code asks it directly (rules 54, 68, 86), past the two hooks above it. Hook at its entry: while
; inside != 0 a rule in 'mask' returns none without looking. Every ask goes to the ring for the log.
; Data as in rulewatch.asm. Slots: base (module base), via = 0x5289386.
bits 64
    push rcx
    push rdx
    push r8
    mov rcx, [rsp + 0x18]           ; return address
    mov rax, [rel base]
    add rax, 0x52893C9              ; from 0x52893A0?
    cmp rcx, rax
    jne .have
    mov rcx, [rsp + 0x18 + 0x50]
    cmp rcx, [rel via]              ; from the yes/no wrapper 0x5289370?
    jne .have
    mov rcx, [rsp + 0x18 + 0x90]
.have:
    sub rcx, [rel base]
    shl rcx, 8
    movzx edx, byte [rsp + 8]       ; the rule
    or rcx, rdx
    bts rcx, 63
    xor r8d, r8d
    cmp dword [rel inside], 0
    je .log
    cmp edx, 96
    jae .log
    bt dword [rel mask], edx
    jnc .log
    mov r8d, 1
    lock inc qword [rel count]
    bts rcx, 62
.log:
    mov eax, 1
    lock xadd [rel widx], eax
    and eax, 63
    lea rdx, [rel ring]
    mov [rdx + rax * 8], rcx
    test r8d, r8d
    pop r8
    pop rdx
    pop rcx
    jz .go
    xor eax, eax
    ret
.go:
    push rsi
    push rbx
    sub rsp, 0x248
    mov rax, [rel base]
    add rax, 0x52893E9
    jmp rax
align 8
ring:  times 64 dq 0
widx:  dd 0
inside: dd 0
mask:  dd 0, 0, 0, 0
count: dq 0
base:  dq 0
via:   dq 0
