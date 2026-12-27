; 2.3-test26, fix 24: the three checks in 0x172B5C0 that can throw a hit away before any damage (0x172B7C7, 0x172B815, 0x172B889).
; rbx = hit. The answer al goes through gate(hit, address after the call, answer), which logs it (and may change it, kill_protected = 1).
; Slots: gate (set by the mod, 0 = off), target, back.
bits 64
    call [rel target]
    mov r10, [rel gate]
    test r10, r10
    jz .out
    movzx r8d, al
    mov rdx, [rel back]
    mov rcx, rbx
    call r10
.out:
    jmp [rel back]
align 8
gate:   dq 0
target: dq 0
back:   dq 0
