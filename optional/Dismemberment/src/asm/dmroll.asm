; Dismemberment: bullet cut chance. Roll site 0x26D89A9 in the bullet gore handler 0x26D7BA0
; (vxorps xmm1,xmm1,xmm1 ; vucomiss xmm0,xmm1 ; then jbe 0x26D8B89 = no cut). xmm0 = the game's cut chance (0..1),
; [rsp+0x48] = the hit event (+0x78 = weapon hash; 0 for bleeding and fall damage).
; For real weapon hits the chance becomes max(game chance, 'chance' from the ini); others keep the game chance
; (downed peds do not lose the head while bleeding). Data: chance (float, filled by the mod). Slot: back = 0x26D89B1.
bits 64
    push rax
    mov rax, [rsp + 0x50]
    test rax, rax
    jz skip
    cmp dword [rax + 0x78], 0
    je skip
    vmaxss xmm0, xmm0, [rel chance]
skip:
    pop rax
    vxorps xmm1, xmm1, xmm1
    vucomiss xmm0, xmm1
    jmp [rel back]
align 8
chance: dd 0
        dd 0
back:   dq 0
