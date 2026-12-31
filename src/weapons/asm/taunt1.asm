; fix 25: 0x369F1E0, the taunt: al = did the player character say the line. If not the game stops there; with the partner as
; target (rsi) it goes on, so the partner still reacts. Data: said, silent (partner only), partner (filled by the mod).
; Slots: stop = 0x369F3F4, back = 0x369F2F8.
bits 64
    cmp rsi, [rel partner]
    je .p
    test al, al
    jz .stop
    jmp [rel back]
.p: test al, al
    jz .s
    lock inc qword [rel said]
    jmp [rel back]
.s: lock inc qword [rel silent]
    jmp [rel back]
.stop:
    jmp [rel stop]
align 8
said:    dq 0
silent:  dq 0
partner: dq 1
stop:    dq 0
back:    dq 0
