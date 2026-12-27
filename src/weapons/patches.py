#!/usr/bin/env python3
"""Single source of the Xbox (game_scarlett_master.exe 1.0.2.1) Weapons anywhere patches.
   python3 patches.py header  -> patches.h for the mod
   python3 patches.py apply <xb.bin> <out.bin> <cavebase_rva> -> applies everything to a mapped image (test)"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
def blob(n): return open(os.path.join(HERE, 'asm', n + '.bin'), 'rb').read()
H = bytes.fromhex
PED = 0xAB56E38          # player ped pointer (PS5 0xDCDBCB0)
# kind 'b': plain bytes at rva.  kind 'h': 5-byte jmp at rva to cave, rest nop; cave blob with trailing qword slots
# (values are RVAs, the mod adds the image base).
FIX = [
 (1, 'weapon permission 0x1138760 -> yes (wheel + draw)', [
   ('b', 0x1138760, H('415741'), H('b001c3'))]),
 (2, "gun probe 'defensive' flag +0x15F0 (house no-fire volume) 0x103CF3C jne -> nop", [
   ('b', 0x103CF3C, H('0f856b020000'), H('660f1f440000'))]),
 (3, "'may A attack B' 0xD1C240 -> yes when A is the player", [
   ('h', 0xD1C240, H('415741564155'), 'atk', [PED, 0xD1C246])]),
 (4, "lock-on 'protected target' flag +0x15F2 0x103D3D9 -> nop", [
   ('b', 0x103D3D9, H('c686f215000001'), H('0f1f8000000000'))]),
 (5, "'may this ped equip this weapon' 0xA48530 -> yes for the player, for weapons the player has (PS5 weapon-type filter; drawing works in missions and inside)", [
   ('h', 0xA48530, H('4157415641554154'), 'equip', [PED, 0x50E1520, 0xA1BB10, 0xA48538])]),
 (6, "'weapon not ready' flag +0x15F3 0x103B524 -> nop", [
   ('b', 0x103B524, H('c686f315000001'), H('0f1f8000000000'))]),
 (7, 'shot-blocked check 0x4E94B0 -> no for the player', [
   ('h', 0x4E94B0, H('565753' '4883ec30'), 'shot', [PED, 0x4E94B7])]),
 (8, "per-frame 'player firing disabled' bit (+0x10A8 +0xCB1 bit 3) 0x56C5B24 jne -> nop", [
   ('b', 0x56C5B24, H('756f'), H('6690'))]),
 (9, 'injury-level cap in 0x18F7170 skipped for every ped except the player (protected NPCs can be killed)', [
   ('h', 0x18F72E1, H('39dd0f8408010000'), 'npckill', [PED, 0x18F73F1, 0x18F72E9])]),
 (24, "tough mission characters: the player's bullets do at least the weapon's damage and head shots kill, whatever the character's resistance or health; the 'can not die' limit is lifted for that hit (damage 0x161DAD0)", [
   ('h', 0x161DB1B, H('4889f94989c0e87a470b01'), 'hits', [0x26D22A0, 0x161DB26]),
   ('h', 0x172BC14, H('e847924702'), 'hitbase', [0x3BA4E60, 0x172BC19]),
   ('h', 0x172B7C7, H('e8245ee1fe'), 'hitgate', [0x5415F0, 0x172B7CC]),
   ('h', 0x172B815, H('e8c64788ff'), 'hitgate', [0xFAFFE0, 0x172B81A]),
   ('h', 0x172B889, H('e8123cfa00'), 'hitgate', [0x26CF4A0, 0x172B88E])]),
 (10, "no-weapon-area hit check (0x4F68BD0(&pos, victim, 2)) ignored for every victim except the player", [
   ('h', 0x26CFF0C, H('84c00f858b070000'), 'clubdmg', [PED, 0x26D069F, 0x26CFF14])]),
 (12, "area rules for the player: only inside a building with 'no weapons' rules: those are cleared and the outdoor ones set (0x40F2E00 rebuild, hook 0x40F2FD7)", [
   ('h', 0x40F2FD7, H('8b4c2438488b442430'), 'arearules', [0x40F2FE0])]),
 (11, "mission weapon wheel: script VM branch tail 0x3DE7E32; in the wheel script the 'may use weapon' JNZ (0x66D2E) and the bit-4 JZ (0x66B65) never grey a gun out", [
   ('h', 0x3DE7E32, H('4c8d7c0e02488d040ec4c17b10074889c6e903a8ffff'), 'wheelgate', [0x3DE264B])]),
 (15, "mission weapon wheel: 'may the player use this weapon' (native 0x4A7F670 -> 0x4ABBDB0) says yes for a weapon in the player's inventory (the item check 0x1F89460 is not asked)", [
   ('h', 0x4ABBE32, H('e829d64cfd'), 'usewpn', [PED, 0x1F89460, 0x4ABBE37])]),
 (16, "mission weapon wheel: a mission's weapon list ('is this weapon blocked for this ped', native 0x4A8B730 -> 0x4AA66C0) does not block the player", [
   ('h', 0x4A8B761, H('e85aaf0100'), 'wpnlist', [PED, 0x4AA66C0, 0x526E340, 0x4A8B766])]),
 (17, "mission weapon wheel: 'may the player switch to this gun now' (native 0x4A7F600 -> 0x4ABBE40, the mission's weapon block) says yes for a gun she has", [
   ('h', 0x4A7F632, H('e809c80300'), 'canswitch', [PED, 0x4ABBE40, 0x526E340, 0x4ABBDB0, 0x4A7F637])]),
 (18, "mission weapon zone: the zone script's 'block the ped's weapons' native (0x4A80B10 -> 0x4AB6BB0) leaves the player alone", [
   ('h', 0x4A80B49, H('e862600300'), 'zone1', [PED, 0x4AB6BB0, 0x526E340, 0x4A80B4E])]),
 (19, "mission weapon zone: the zone script's 'put the ped's weapon away' native (0x4A885A0 -> 0x5E8BCA0) leaves the player alone", [
   ('h', 0x4A885D5, H('e8c6364001'), 'zone2', [PED, 0x5E8BCA0, 0x526E340, 0x4A885DA])]),
 (20, "mission weapon zone: the zone script's per-frame ped flags (0x4BC9CC0, 0x3C13F90) and player setting (0x3E83B00) leave the player alone (aim and fire inside the zone)", [
   ('h', 0x4BC9D09, H('e862bf57fd'), 'zflag1', [PED, 0x2145C70, 0x526E340, 0x4BC9D0E]),
   ('h', 0x3C13FCA, H('e8b1f246fe'), 'zflag2', [PED, 0x2083280, 0x7BA630, 0x3C13FCF]),
   ('h', 0x3E83B23, H('e83812bdfc'), 'zflag3', [PED, 0xA54D60, 0x526E340, 0x3E83B28])]),
 (22, "inside buildings with 'no weapons' rules: characters and police react, fight and shoot (area rules answered no for everyone, 0x4F68BD0 and 0x52893A0; cops keep their guns out, 0x11390A0)", [
   ('h', 0x4F68C0A, H('c5f828742440'), 'rulewatch', [0, 0x4F68C10]),
   ('h', 0x52893E0, H('56534881ec48020000'), 'areapos', [0, 0x5289386]),
   ('h', 0x103D1A1, H('c686f215000001'), 'noflag15f2', [0x103D1A8]),
   ('h', 0x103D1AD, H('c686f015000001'), 'noflag15f0', [0x103D1B4]),
   ('h', 0x103D514, H('c686f215000001'), 'noflag15f2', [0x103D51B]),
   ('h', 0x103CD40, H('4157415641554154'), 'probecnt', [PED, 0x103CD48]),
   ('h', 0x50B1FF0, H('4157415656'), 'tasklog', [PED, 0, 0x50B1FF5]),
   ('h', 0x4E8D27, H('e844030000'), 'firewant', [PED, 0x4E9070, 0x4E8D2C]),
   ('h', 0x4E8D3C, H('e8ff030000'), 'firemay', [PED, 0x4E9140, 0xABBEF40, 0x4E8D41]),
   ('h', 0x4E8DC8, H('4889f1e8f0020000'), 'firetrig', [PED, 0x4E90C0, 0x4E8DD0]),
   ('h', 0x1415826, H('0f85aa000000'), 'firecmd', [PED, 0x14158D6, 0x141582C]),
   ('h', 0x4E8CAB, H('4c89f9baffffffff'), 'fireinfo', [PED, 0x4E8CB3]),
   ('h', 0x4E8DA4, H('807e33010f844f020000'), 'firegate', [PED, 0x4E8CE1, 0x4E8FFD, 0x4E8DAE]),
   ('h', 0xA368B0, H('5657534883ec40'), 'nomelee', [0xA368B7]),
   ('h', 0x50AA2CD, H('837904070f84a8000000'), 'fireready', [PED, 0x50AA37F, 0x50AA2D7]),
   ('h', 0x50A9FE4, H('84c0751631c0'), 'veto', [PED, 0, 0x50A9FFE, 0x50A9FEA]),
   ('h', 0x50AA0E1, H('e904ffffff'), 'vetotree', [PED, 0x50A9FEA]),
   ('h', 0x11390A0, H('415741564155'), 'commit', [0x11390A6]),
   ('h', 0x1A899A0, H('4883c110e947010000'), 'nostow', [0x1A89AF0]),
   ('h', 0xA42280, H('83fa22771e'), 'nostate', [0xA42285, 0xA422A3])]),
 (23, "experimental, off by default: melee in 'no fighting' places (clubs, house): the melee checks 0x13EAAC0 (area rule 49 on either ped) and 0x369EF90 (rule 50) do not refuse the player", [
   ('h', 0x13EAB6C, H('89c1b8b1010000'), 'melee1', [PED, 0x13EAB73]),
   ('h', 0x369EFF0, H('89c1b8b1010000'), 'melee2', [PED, 0x369EFF7])]),
 (13, "script hook 0x3DE74B5: tells fixes 18-20 which script is running", [
   ('h', 0x3DE74B5, H('488b45484c8920'), 'natives', [0x3DE74BC])]),
]
CAVE_STEP = 0x300
def cave_layout():
    off = 0; out = {}
    for n, _, parts in FIX:
        for p in parts:
            if p[0] == 'h':
                b = blob(p[3]); assert len(b) <= CAVE_STEP and len(b) % 8 == 0
                assert b[len(b) - 8 * len(p[4]):] == bytes(8 * len(p[4])), p[3]
                out[(n, p[1])] = off; off += CAVE_STEP
    return out, off
def header():
    lay, total = cave_layout()
    o = ['/* generated by patches.py: do not edit */', '#define PED_RVA 0x%XULL' % PED, '#define CAVE_BYTES 0x%X' % total]
    for name in sorted({p[3] for _, _, ps in FIX for p in ps if p[0] == 'h'}):
        b = blob(name)
        o.append('static const unsigned char cave_%s[%d] = {%s};' % (name, len(b), ','.join('0x%02x' % c for c in b)))
    o.append('struct patch { int fix; char kind; unsigned rva; unsigned n; const unsigned char *orig; const unsigned char *new_;'
             ' const unsigned char *cave; unsigned cave_len; unsigned cave_off; unsigned nslots; unsigned long long slots[6]; };')
    rows = []; i = 0
    for n, desc, parts in FIX:
        for p in parts:
            if p[0] == 'b':
                o.append('static const unsigned char o%d[] = {%s}, n%d[] = {%s};' % (i, ','.join('0x%02x' % c for c in p[2]), i, ','.join('0x%02x' % c for c in p[3])))
                rows.append('{%d,\'b\',0x%X,%d,o%d,n%d,0,0,0,0,{0}}' % (n, p[1], len(p[2]), i, i))
            else:
                o.append('static const unsigned char o%d[] = {%s};' % (i, ','.join('0x%02x' % c for c in p[2])))
                rows.append('{%d,\'h\',0x%X,%d,o%d,0,cave_%s,%d,0x%X,%d,{%s}}' % (n, p[1], len(p[2]), i, p[3], len(blob(p[3])), lay[(n, p[1])], len(p[4]), ','.join('0x%XULL' % s for s in p[4])))
            i += 1
    o.append('static const struct patch PATCHES[] = {\n  ' + ',\n  '.join(rows) + '\n};')
    o.append('static const char *const FIX_NAME[25] = {' + ','.join('"%s"' % next((d for f, d, _ in FIX if f == k), '') for k in range(25)) + '};')
    return '\n'.join(o) + '\n'
def apply(src, dst, cave_rva):
    img = bytearray(open(src, 'rb').read()); lay, total = cave_layout()
    if len(img) < cave_rva + total: img.extend(bytes(cave_rva + total - len(img)))
    for n, _, parts in FIX:
        for p in parts:
            at, orig = p[1], p[2]
            assert img[at:at + len(orig)] == orig, ('orig mismatch', n, hex(at), img[at:at + len(orig)].hex())
            if p[0] == 'b':
                img[at:at + len(orig)] = p[3]
            else:
                c = cave_rva + lay[(n, at)]; b = bytearray(blob(p[3]))
                for k, s in enumerate(p[4]):
                    pos = len(b) - 8 * len(p[4]) + 8 * k
                    b[pos:pos + 8] = (0x140000000 + s).to_bytes(8, 'little')   # absolute VA at the preferred base
                img[c:c + len(b)] = b
                j = b'\xe9' + ((c - (at + 5)) & 0xffffffff).to_bytes(4, 'little') + b'\x90' * (len(orig) - 5)
                img[at:at + len(orig)] = j
    open(dst, 'wb').write(img)
if __name__ == '__main__':
    if sys.argv[1] == 'header': open(os.path.join(HERE, 'patches.h'), 'w').write(header())
    else: apply(sys.argv[2], sys.argv[3], int(sys.argv[4], 16))
