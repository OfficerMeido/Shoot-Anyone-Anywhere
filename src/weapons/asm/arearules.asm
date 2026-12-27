; Fix 12 (Xbox): area rules for the player. Every frame 0x40F2E00 rebuilds a ped's area-rule bits (component
; +0x18, 96 bits) from the areas it stands in; at 0x40F2FD7 the new bits are final (r15 = &bits) and are compared
; with last frame's. Hook there: for the player's component only, the rules in 'clr' are cleared and those in 'set'
; are set, so a building's 'no weapons' rules never reach the player. rax and rcx are free (the original code loads
; both next). Data (filled by the mod): clr[3], set[3] (dwords), pcomp = the player's &bits (kept up to date by the
; mod). Slot: back = 0x40F2FE0.
bits 64
    mov rax, [rel pcomp]
    cmp r15, rax
    je me
    ; 2.3 (npc_rules): every other ped in such a building gets the same rules cleared (not set), so bystanders
    ; react to shooting and cops can shoot back.
    cmp dword [rel allp], 0
    je orig
    ; 2.3-test8: any rule in the npc list (before: only rules in the player's list, which never matched); allp is
    ; set by the mod only while the player is inside. The rules seen are collected for the log.
    mov eax, [r15]
    lock or [rel seen0], eax
    mov ecx, [r15 + 4]
    lock or [rel seen1], ecx
    mov ecx, [r15 + 8]
    lock or [rel seen2], ecx
    and eax, [rel nclr0]
    mov ecx, [r15 + 4]
    and ecx, [rel nclr1]
    or eax, ecx
    mov ecx, [r15 + 8]
    and ecx, [rel nclr2]
    or eax, ecx
    jz orig
    mov eax, [rel nclr0]
    not eax
    and [r15], eax
    mov eax, [rel nclr1]
    not eax
    and [r15 + 4], eax
    mov eax, [rel nclr2]
    not eax
    and [r15 + 8], eax
    lock inc qword [rel ncount]
    jmp orig
me:
    mov eax, [r15]
    mov [rel raw0], eax
    mov eax, [r15 + 4]
    mov [rel raw1], eax
    mov eax, [r15 + 8]
    mov [rel raw2], eax
    ; test44: only where a 'no weapons' rule is on (inside such a building); elsewhere the rules are left as the
    ; game built them (forcing rules outdoors made setting a map destination buggy)
    mov eax, [r15]
    and eax, [rel clr0]
    mov ecx, [r15 + 4]
    and ecx, [rel clr1]
    or eax, ecx
    mov ecx, [r15 + 8]
    and ecx, [rel clr2]
    or eax, ecx
    jz orig
    mov eax, [rel clr0]
    not eax
    and [r15], eax
    mov eax, [rel clr1]
    not eax
    and [r15 + 4], eax
    mov eax, [rel clr2]
    not eax
    and [r15 + 8], eax
    ; 2.3-test9: with npc_rules, every rule in the npc list is cleared for the player too while inside
    cmp dword [rel allp], 0
    je .set
    mov eax, [rel nclr0]
    not eax
    and [r15], eax
    mov eax, [rel nclr1]
    not eax
    and [r15 + 4], eax
    mov eax, [rel nclr2]
    not eax
    and [r15 + 8], eax
.set:
    mov eax, [rel set0]
    or [r15], eax
    mov eax, [rel set1]
    or [r15 + 4], eax
    mov eax, [rel set2]
    or [r15 + 8], eax
    lock inc qword [rel count]
orig:
    mov ecx, [rsp + 0x38]
    mov rax, [rsp + 0x30]
    jmp [rel back]
align 8
seen0: dd 0
seen1: dd 0
seen2: dd 0
seen3: dd 0
nclr0: dd 0
nclr1: dd 0
nclr2: dd 0
allp:  dd 0
ncount: dq 0
raw0:  dd 0
raw1:  dd 0
raw2:  dd 0
rawp:  dd 0
count: dq 0
clr0:  dd 0
clr1:  dd 0
clr2:  dd 0
set0:  dd 0
set1:  dd 0
set2:  dd 0
pcomp: dq 0
back:  dq 0
