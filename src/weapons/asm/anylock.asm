; Fix 27: 0xE7D085, the end of 0xE7CFC0 ('can this door be picked?'): the last question is whether the model has a 'lockpick_bone' (rcx = the
; door, edx = the name). When 'always' is set the answer is yes: the bone is only used to find out if a shot hit the lock.
; Data: always. Slot: ask = 0x10EA5C0.
bits 64
    cmp dword [rel always], 0
    je .ask
    mov al, 1
    ret
.ask:
    jmp [rel ask]
align 8
always: dq 0
ask:    dq 0
