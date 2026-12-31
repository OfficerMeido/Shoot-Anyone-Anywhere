; Fix 27: 0xE7CD20 in 0xE7CCB0 (is the door action there? rsi = door): the door's second marks (+0x38, bit 0 = not for the player, 7, 11, 12 and 24 also hide or change it). For a locked door
; that can be broken open (first marks: bits 0 and 10, not bit 21) they are left out when 'always' is set, so 'Break Open' is offered.
; Data: always. Slot: back = 0xE7CD28.
bits 64
    cmp dword [rel always], 0
    je .read
    mov eax, [rsi + 0x34]
    and eax, 0x200401
    cmp eax, 0x401
    mov ecx, [rsi + 0x38]
    jne .done
    and ecx, ~0x01001881
    jmp .done
.read:
    mov ecx, [rsi + 0x38]
.done:
    xor eax, eax
    test cl, 1
    jmp [rel back]
align 8
always: dq 0
back:   dq 0
