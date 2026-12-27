; Fix 13: which script is running (for fixes 18-20). Every native call of a script passes 0x3DE74B5 (mov rax, [rbp+0x48];
; mov [rax], r12) shortly before the call at 0x3DE750E; [rsp+0x50] = the script's program, +0x114 its hash. Only rax is used:
; the game loads it again next.
; Up to 1.2 this was a hook around the call itself (0x3DE750B) that did not reserve the 32 bytes a Windows function may write
; above its return address; a native replaced by VISE wrote there and the game crashed. VISE also hooks 0x3DE7503-0x3DE7510
; itself, so those bytes stay as the game has them. Do not use 0x3DE74E7 (mov r13, gs:[0x58]): VODKA rewrites all
; those loads when it maps the game. Slot: back = 0x3DE74BC. Data from the end: back -8, cur -16.
bits 64
    mov rax, [rsp + 0x50]
    mov eax, [rax + 0x114]
    mov [rel cur], eax
    mov rax, [rbp + 0x48]
    mov [rax], r12
    jmp [rel back]
align 8
cur:  dd 0
      dd 0
back: dq 0
