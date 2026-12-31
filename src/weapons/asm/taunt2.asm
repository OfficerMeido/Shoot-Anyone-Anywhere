; fix 25: 0x369F1E0, the taunt: al = may the target (rsi) react. For the partner the answer is not used and the mark +0x95 bit 5
; (+0x121 bit 5) is not looked at. Data: may, maynot (partner only), partner (filled by the mod).
; Slots: react = 0x369F392, stop = 0x369F3AC, back = 0x369F376.
bits 64
    cmp rsi, [rel partner]
    je .p
    test al, al
    jz .stop
    mov ecx, [rsi + 0x9c]
    jmp [rel back]
.p: test al, al
    jz .n
    lock inc qword [rel may]
    jmp [rel react]
.n: lock inc qword [rel maynot]
    jmp [rel react]
.stop:
    jmp [rel stop]
align 8
may:     dq 0
maynot:  dq 0
partner: dq 1
react:   dq 0
stop:    dq 0
back:    dq 0
