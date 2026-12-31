; Fix 27: 0xE7D12F in 0xE7D0C0 (does the door open by itself when you walk into it, or by a button? r14 = door): the door's second marks (+0x38, bit 0 = not for the player, 7, 11, 12 and 24 also hide or change it). For a locked door
; that can be broken open (first marks: bits 0 and 10, not bit 21) they are left out when 'always' is set, so 'Break Open' is offered.
; Data: always. Slot: back = 0xE7D137.
bits 64
    cmp dword [rel always], 0
    je .read
    mov eax, [r14 + 0x34]
    and eax, 0x200401
    cmp eax, 0x401
    mov eax, [r14 + 0x38]
    jne .done
    and eax, ~0x01001881
    jmp .done
.read:
    mov eax, [r14 + 0x38]
.done:
    bt eax, 0x18
    jmp [rel back]
align 8
always: dq 0
back:   dq 0
