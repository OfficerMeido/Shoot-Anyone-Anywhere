; Fix 27: 0x1207A4A in 0x1207A30 ('is there free room at this door?'; rcx = what the game found out: +8 the door action, +0x134 room or not).
; Without room there is no 'Break Open' and a push stops. A locked door that can be broken open (first marks: bits 0, 8 and 10, not 19 or 21)
; counts as having room when 'always' is set. Goes back with 'not equal' for room.
; Data: always. Slots: info = 0x4FBBE70, back = 0x1207A51.
bits 64
    cmp byte [rcx + 0x134], 0
    jne .done
    cmp dword [rel always], 0
    je .done
    mov rcx, [rcx + 8]
    test rcx, rcx
    jz .done
    mov rax, [rcx]
    call [rax + 8]
    test rax, rax
    jz .done
    mov ecx, [rax + 0x9C]
    call [rel info]
    test rax, rax
    jz .done
    mov rax, [rax + 0x40]
    test rax, rax
    jz .done
    mov eax, [rax + 0x34]
    and eax, 0x280501
    cmp eax, 0x501
    jne .no
    or eax, eax
    jmp .done
.no:
    xor eax, eax
.done:
    jmp [rel back]
align 8
always: dq 0
info:   dq 0
back:   dq 0
