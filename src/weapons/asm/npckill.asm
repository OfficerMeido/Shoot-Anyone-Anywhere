; Fix 9: injury-level cap in 0x18F7170. Hook 0x18F72E1 (cmp ebp, ebx; je 0x18F73F1).
; rsi = ped that was hit, ebx = level the hit would reach, ebp = level the game allows.
; Every ped except the player skips the cap (full damage stays).
; Slots: ped, skip = 0x18F73F1, back = 0x18F72E9.
bits 64
    push rax
    mov rax, [rel ped]
    mov rax, [rax]
    cmp rsi, rax
    pop rax
    jne nocap
    cmp ebp, ebx
    jne capped
nocap:
    jmp [rel skip]
capped:
    jmp [rel back]
align 8
ped:  dq 0
skip: dq 0
back: dq 0
