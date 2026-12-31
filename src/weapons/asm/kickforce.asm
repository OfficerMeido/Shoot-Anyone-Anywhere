; Fix 27: 0x574E32F in 0x574E320 (rdx = door, rcx = the kick): how strong the 'Break Open' kick is. Zero at a door that a script hides from the player
; (second marks +0x38, bit 0); not any more when 'always' is set. Data: always. Slots: go = 0x574E338, zero = 0x574E33D.
bits 64
    cmp dword [rel always], 0
    jne .go
    test byte [rdx + 0x38], 1
    jne .zero
.go:
    mov cl, [rcx + 9]
    jmp [rel go]
.zero:
    jmp [rel zero]
align 8
always: dq 0
go:     dq 0
zero:   dq 0
