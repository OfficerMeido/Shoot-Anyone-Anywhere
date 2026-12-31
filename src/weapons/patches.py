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
 (10, "no-weapon-area hit check (0x4F68BD0(&pos, victim, 2)) ignored for every victim except the player; the player character's punches reach people in another part of a club (0x8EC540)", [
   ('h', 0x26CFF0C, H('84c00f858b070000'), 'clubdmg', [PED, 0x26D069F, 0x26CFF14]),
   ('h', 0x8EC688, H('b82a000000ebce'), 'samezone', [PED, 0x8EC650, 0x8EC65D])]),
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
   ('h', 0xA42280, H('83fa22771e'), 'nostate', [0xA42285, 0xA422A3]),
   ('h', 0xA46D60, H('4157415641545657'), 'redraw', [0xA46D68]),
   ('h', 0x577830, H('5657534883ec40'), 'areaask', [PED, 0x577837])]),
 (23, "experimental, off by default: melee in 'no fighting' places (clubs, house): the melee checks 0x13EAAC0 (area rule 49 on either ped) and 0x369EF90 (rule 50) do not refuse the player", [
   ('h', 0x13EAB6C, H('89c1b8b1010000'), 'melee1', [PED, 0x13EAB73]),
   ('h', 0x369EFF0, H('89c1b8b1010000'), 'melee2', [PED, 0x369EFF7])]),
 (25, "the player character may hit friends: the 'they are friends' refusal (reason 0x139) of the game's action checks is off for the player, and so is the mark 'not to be hit up close' that the partner has (0x13EAD70, 0x369EF90, 0x36C72C0, 0x12F5B50, 0x36C70B0); taunts reach the partner (0x369F1E0), the partner answers and, when provoked, fights the player character; people in clubs who are busy sitting, dancing or watching can be hit, taunted and provoked and react to shots", [
   ('h', 0x369F0CD, H('e84e109401'), 'friend', [PED, 0x4FE0120, 0x369F0D2]),
   ('h', 0x36B421D, H('e8febe9201'), 'friend', [PED, 0x4FE0120, 0x36B4222]),
   ('h', 0x36BCBB6, H('e865359201'), 'friend', [PED, 0x4FE0120, 0x36BCBBB]),
   ('h', 0x36EDCF4, H('e827248f01'), 'friend', [PED, 0x4FE0120, 0x36EDCF9]),
   ('h', 0xD2E314, H('e8071e2b04'), 'friend2', [PED, 0x4FE0120, 0xD2E319]),
   ('h', 0x13EAD97, H('b82f000000'), 'mark1', [PED, 0x13EADB3, 0x13EAD9C]),
   ('h', 0x369F06D, H('f6413110b80b010000'), 'mark2', [PED, 0x369F0A0, 0x369F076]),
   ('h', 0x36C7315, H('b82e000000'), 'mark3', [PED, 0x36C7331, 0x36C731A]),
   ('h', 0x12F5B78, H('b835000000'), 'mark4', [PED, 0x12F5B8C, 0x12F5B7D]),
   ('h', 0x36C70D6, H('b835000000'), 'mark5', [PED, 0x36C70F2, 0x36C70DB]),
   ('h', 0x369F2F0, H('84c00f84fc000000'), 'taunt1', [0x369F3F4, 0x369F2F8]),
   ('h', 0x369F36C, H('84c0743c8b8e9c000000'), 'taunt2', [0x369F392, 0x369F3AC, 0x369F376]),
   ('h', 0x4FE0120, H('4157415641554154'), 'friendgate', [PED, 0xABBEF40, 0x4FE0128]),
   ('h', 0x5E4A60, H('41565657555348' '83ec30'), 'mayhurt', [PED, 0xABBEF40, 0x5E4A6A]),
   ('h', 0xEA1AF5, H('89f84883c4285f'), 'pick', [PED, 0x7C331D8, 0xABBEF40, 0xEA1AFC]),
   ('h', 0x37B9196, H('83b8bc000000000f880d010000'), 'strike', [PED, 0xABBEF40, 0x37B92B0, 0x37B91A3]),
   ('h', 0x2CBEF6D, H('e86e0b4e02'), 'pickline', [0x4E6EA00, 0x519FAE0, 0xABBEF40, 0x2CBEF72]),
   ('h', 0x20EC677, H('b900003800'), 'storyask', [0xABBEF40, 0x20EC690, 0x20EC67C]),
   ('h', 0x871795, H('4889d6e863dc7604'), 'swapmove', [PED, 0xABBEF40, 0x621D5C0, 0x4FDF400, 0x87179D]),
   ('h', 0x20DEDF4, H('807e1c0089c1'), 'fresh', [PED, 0xABBEF40, 0x20DEDFA]),
   ('h', 0x2D60737, H('4989cf895c242c'), 'saidlist', [0xABBEF40, 0x2D60792, 0x2D6073E]),
   ('h', 0x87F9E7, H('4805a0000000'), 'partnerfight', [0xABBEF40, 0x7C331D8, 0x4F200A0, 0xAB56668, 0x4C030, 0x16FD120, 0x871A00, 0x5CA3AF0, 0x16FC2C0, 0x871790, 0x87F9ED]),
   ('h', 0x2D604FF, H('84c00f8443010000'), 'linerule', [0xABBEF40, 0x2D6064A, 0x2D60507]),
   ('h', 0xC44620, H('4157415641554154'), 'enemy1', [PED, 0xC44628]),
   ('h', 0x625430, H('41565657555348' '83ec20'), 'enemy2', [PED, 0x62543A]),
   ('h', 0x12896A8, H('498b8c2478060000'), 'letreact', [PED, 0xABBEF40, 0x128956A, 0x12896B0]),
   ('h', 0x33C09C0, H('41574156565753'), 'leavenow', [PED, 0xABBEF40, 0x2019AC0, 0x33C09C7]),
   ('h', 0x4A38160, H('415741564155'), 'animstop', [PED, 0x7C331D8, 0xABBEF40, 0x4A38166]),
   ('h', 0x17DE0F0, H('f6863201000040'), 'deadpose', [PED, 0x17DE0FD, 0x17DE33B]),
   ('h', 0x17DEDF0, H('80a1c40000007f'), 'dyingstate', [PED, 0x17DEDF7]),
   ('h', 0x1120AE1, H('807f30030f95c0'), 'nopose', [PED, 0x7C331D8, 0xABBEF40, 0x1120D18, 0x1120AE8]),
   ('h', 0x53242E0, H('564883ec20'), 'notdeaf', [PED, 0xABBEF40, 0x283F5A0, 0x369F0F9, 0x36C69A8, 0x53242E5]),
   ('h', 0x36D9E5A, H('83f8010f8544020000'), 'lookstamp', [PED, 0xABBEF40, 0x36DA0A7, 0x36D9E63]),
   ('h', 0x36C1AE0, H('4157415641554154'), 'tauntstamp', [PED, 0x6496760, 0xABBEF40, 0x36C1AE8]),
   ('h', 0x1743130, H('4156565753'), 'hitstamp', [0x3600000, 0x3800000, 0xABBEF40, 0x1743135]),
   ('h', 0x20EAF56, H('4889c731c04885f6'), 'groupask', [PED, 0xABBEF40, 0x20EAF96, 0x20EAF5E]),
   ('h', 0x20E5047, H('8b889c000000'), 'lineask', [0xABBEF40, 0x20E5056, 0x20E504D]),
   ('h', 0x36AFB10, H('488d8c24c0010000'), 'freehit', [0xABBEF40, 0x36AFB18]),
   ('h', 0x37B5747, H('4883c4285f'), 'mayhit', [PED, 0xABBEF40, 0x37B574C])]),
 (27, "doors do not lock because of trouble: an unlocked door stays unlocked while the player is wanted or has just used a gun (0x5504C00); locked doors can be broken open or picked with the snap gun", [
   ('h', 0x5504C00, H('4157415641554154'), 'doorlock', [0x5504C08]),
   # 'Break Open' (the door action as a button: bit 10) also where a script hides it
   ('h', 0xE7CD20, H('8b4e3831c0f6c101'), 'opencan', [0xE7CD28]),
   ('h', 0xE7D12F, H('418b46380fbae018'), 'openpress', [0xE7D137]),
   ('h', 0x574E32F, H('f642380175088a4909'), 'kickforce', [0x574E338, 0x574E33D]),
   ('h', 0x36C1AF3, H('418b8088000000'), 'breakstamp', [PED, 0x64A4F80, 0xABBEF40, 0x36C1AFA]),
   ('h', 0x12C7315, H('e8d6000000'), 'runask', [PED, 0xABBEF40, 0x12C73F0, 0x12C731A]),
   ('h', 0x12C733E, H('e8ad000000'), 'runask', [PED, 0xABBEF40, 0x12C73F0, 0x12C7343]),
   ('h', 0x30ABD4B, H('f6860005000040'), 'runhit', [PED, 0xABBEF40, 0x30ABE06, 0x30ABD52]),
   ('h', 0x69AF92, H('c5f82ef0410f97c6'), 'runforce', [PED, 0xABBEF40, 0x69AF9A]),
   ('h', 0x1207A4A, H('80b93401000000'), 'roombehind', [0x4FBBE70, 0x1207A51]),
   ('h', 0xE7D085, H('e936d52600'), 'anylock', [0x10EA5C0]),
   ('h', 0x1D60F66, H('e8e56ed80184c0'), 'kickdoor', [0x3AE7E50, 0x1D60F6D])]),
 (13, "script hook 0x3DE74B5: tells fixes 18-20 which script is running", [
   ('h', 0x3DE74B5, H('488b45484c8920'), 'natives', [0x3DE74BC])]),
]
CAVE_STEP = 0x400
def cave_layout():
    off = 0; out = {}
    for n, _, parts in FIX:
        for p in parts:
            if p[0] == 'h':
                b = blob(p[3]); assert len(b) % 8 == 0
                assert b[len(b) - 8 * len(p[4]):] == bytes(8 * len(p[4])), p[3]
                out[(n, p[1])] = off; off += (len(b) + CAVE_STEP - 1) // CAVE_STEP * CAVE_STEP
    return out, off
def header():
    lay, total = cave_layout()
    o = ['/* generated by patches.py: do not edit */', '#define PED_RVA 0x%XULL' % PED, '#define CAVE_BYTES 0x%X' % total]
    for name in sorted({p[3] for _, _, ps in FIX for p in ps if p[0] == 'h'}):
        b = blob(name)
        o.append('static const unsigned char cave_%s[%d] = {%s};' % (name, len(b), ','.join('0x%02x' % c for c in b)))
    o.append('struct patch { int fix; char kind; unsigned rva; unsigned n; const unsigned char *orig; const unsigned char *new_;'
             ' const unsigned char *cave; unsigned cave_len; unsigned cave_off; unsigned nslots; unsigned long long slots[12]; };')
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
    o.append('static const char *const FIX_NAME[28] = {' + ','.join('"%s"' % next((d for f, d, _ in FIX if f == k), '') for k in range(28)) + '};')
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
