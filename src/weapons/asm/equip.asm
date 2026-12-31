; Fix 5 (Xbox): 'may this ped equip this weapon' 0xA48530 (rcx = ped, rdx = weapon info, r8 = options).
; For the player the game's own check still runs. When it says no, the answer becomes yes only for an item the
; player has: inventory 0x50E1520(ped id) + 0x58, slot lookup 0xA1BB10(inv, info+0x20, info+0x28, 1) -> [slot] != 0
; (the same ownership test 0xA48530 itself uses). Gadgets / mission items the player does not hold stay no
; (2.0 forced those too, and the game crashed equipping them: explosives on the safe, the snap tool).
; Forced answers record their caller in a 16-entry ring for the log. Other peds run the original unchanged.
; npcfn is at the end of the cave - 344. Slots: ped, finv = 0x50E1520, ffind = 0xA1BB10, back = 0xA48538.
bits 64
    mov rax, [rel ped]
    cmp rcx, [rax]
    jne other
    push rbx
    push rsi
    push rdi
    sub rsp, 0x20
    mov rbx, rcx
    mov rsi, rdx
    mov rdi, r8
    call orig
    test al, al
    jnz done
    test rsi, rsi
    jz no
    mov ecx, [rbx + 0x9c]
    call [rel finv]
    test rax, rax
    jz no
    lea rcx, [rax + 0x58]
    mov rdx, [rsi + 0x20]
    mov r8, [rsi + 0x28]
    mov r9d, 1
    call [rel ffind]
    mov rax, [rax]
    test rax, rax
    jz no
    lock inc qword [rel forced]
    mov eax, 1
    lock xadd [rel widx], eax
    and eax, 15
    lea rcx, [rel ring]
    mov rdx, [rsp + 0x38]
    mov [rcx + rax * 8], rdx
    mov eax, 1
    jmp done
no:
    lock inc qword [rel denied]
    ; test23: callers of 'no' answers for the player go to ring2
    mov eax, 1
    lock xadd [rel widx2], eax
    and eax, 15
    lea rcx, [rel ring2]
    mov rdx, [rsp + 0x38]
    mov [rcx + rax * 8], rdx
    ; test9: is the item in the inventory of the earlier player ped (alt_id, set by the mod when the player ped changes)?
    test rsi, rsi
    jz no2
    mov ecx, [rel alt_id]
    test ecx, ecx
    jz no2
    cmp ecx, [rbx + 0x9c]
    je no2
    call [rel finv]
    test rax, rax
    jz no2
    lea rcx, [rax + 0x58]
    mov rdx, [rsi + 0x20]
    mov r8, [rsi + 0x28]
    mov r9d, 1
    call [rel ffind]
    mov rax, [rax]
    test rax, rax
    jz no2
    lock inc qword [rel in_old]
no2:
    xor eax, eax
done:
    add rsp, 0x20
    pop rdi
    pop rsi
    pop rbx
    ret
; another character: the mod's function answers (same arguments, r9 = the game's own check), see tl_equip in tasklog.h
other:
    mov rax, [rel npcfn]
    test rax, rax
    jz orig
    lea r9, [rel orig]
    jmp rax
orig:
    push r15
    push r14
    push r13
    push r12
    jmp [rel back]
align 8
npcfn:  dq 0
ring2:  times 16 dq 0
widx2:  dd 0
pad2:   dd 0
alt_id: dd 0
apad:   dd 0
in_old: dq 0
ring:   times 16 dq 0
widx:   dd 0
pad:    dd 0
denied: dq 0
forced: dq 0
ped:    dq 0
finv:   dq 0
ffind:  dq 0
back:   dq 0
