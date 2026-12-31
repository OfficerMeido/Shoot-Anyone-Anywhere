; fix 25: 0x2CBEF6D in 0x2CBEE30, the game chooses what somebody says: here it asks one rule whether it fits.
; r14 = the table for this kind of talk ([r14] = which, 27 = the taunt; +8 the entries, 0x40 each, +0x3C of an entry = the word on the button;
; +0x10 how many), rdi = who (0 speaks, 1 is spoken to), r12, r15 = which rule.
; A taunt at the partner: while the rule is asked, the mark 'is spoken to as the other main character' is off for this thread (foc[4] = thread,
; see lineask). There is no taunt line for the other main character, so without this nothing is said.
; No rule fits for the partner, so the button would always say 'taunt' (the last entry, it has no rule). For somebody else who was taunted
; rule 14 fits (word 0x303CA3B7, 'provoke', build 1.0.2.1). It also fits for the partner for 60 s after a taunt at him (foc[5]).
; Data: foc, partner. Slots: who = 0x4E6EA00, target = 0x519FAE0, now, back = 0x2CBEF72.
bits 64
    mov rcx, rdi
    mov edx, 1
    call [rel who]
    cmp rax, 1
    jbe .plain
    mov r10, [rel foc]
    test r10, r10
    jz .plain
    cmp rax, [rel partner]
    jne .plain
    cmp dword [r14], 27
    jne .ask
    mov eax, [gs:0x48]
    mov [r10 + 16], eax
.ask:
    mov rcx, [r14 + 8]
    mov rcx, [rcx + r12]
    mov rdx, rdi
    call [rel target]
    mov edx, eax
    cmp dword [r14], 27
    jne .log
    mov r10, [rel foc]
    mov dword [r10 + 16], 0
    test dl, dl
    jnz .log
    cmp r15d, 14
    jne .log
    mov ecx, [r10 + 20]
    test ecx, ecx
    jz .log
    mov rax, [rel now]
    mov eax, [rax]
    sub eax, ecx
    cmp eax, 60000
    ja .log
    mov edx, 1
.log:
    mov eax, edx
    jmp [rel back]
.plain:
    mov rcx, [r14 + 8]
    mov rcx, [rcx + r12]
    mov rdx, rdi
    call [rel target]
    jmp [rel back]
align 8
foc:     dq 0
partner: dq 1
who:     dq 0
target:  dq 0
now:     dq 0
back:    dq 0
