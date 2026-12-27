; Fix 22 (2.3-test5): 0x4F68BD0(&pos, ped id, rule) = 'is area rule <rule> on for this ped'. Hook at its common
; exit 0x4F68C0A (sil = rule, al = answer). While the player is inside a restricted building (inside != 0) a 'yes'
; for a rule in 'mask' becomes 'no' for everyone. Every 'yes' goes to a ring for the log.
; Data: ring[64], widx, inside, mask[3], count. Slots: base (module base), back = 0x4F68C10.
bits 64
    test al, al
    jz .out
    push rax
    push rcx
    push rdx
    mov rcx, [rsp + 0x68 + 0x18]
    sub rcx, [rel base]
    shl rcx, 8
    movzx edx, sil
    or rcx, rdx
    cmp dword [rel inside], 0
    je .log
    cmp edx, 96
    jae .log
    bt dword [rel mask], edx
    jnc .log
    mov byte [rsp + 0x10], 0        ; saved al = no
    lock inc qword [rel count]
    bts rcx, 62
.log:
    mov eax, 1
    lock xadd [rel widx], eax
    and eax, 63
    lea rdx, [rel ring]
    mov [rdx + rax * 8], rcx
    pop rdx
    pop rcx
    pop rax
.out:
    vmovaps xmm6, [rsp + 0x40]
    jmp [rel back]
align 8
ring:  times 64 dq 0
widx:  dd 0
inside: dd 0
mask:  dd 0, 0, 0, 0
count: dq 0
base:  dq 0
back:  dq 0
