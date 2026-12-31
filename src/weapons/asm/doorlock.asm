; Fix 27: 0x5504C00 (door) works out a door's flags from its reasons; every lock and unlock goes through it.
; With 'hook' set the mod's function gets the call and calls 'orig' itself.
; Data: hook, orig (address of the part below, filled in by the mod: cave + 0x10). Slot: back = 0x5504C08.
bits 64
    mov rax, [rel hook]
    test rax, rax
    jz orig
    jmp rax
    align 16, nop
orig:
    push r15
    push r14
    push r13
    push r12
    jmp [rel back]
align 8
hook:   dq 0
back:   dq 0
