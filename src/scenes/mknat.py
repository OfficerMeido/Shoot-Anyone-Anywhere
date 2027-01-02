# builds src/natives.h: which script commands the recorder writes down
import json,re
d=json.load(open('/home/claude/vise/repo/profiles/natives.1.0.2.1.json'))['natives']
I=set();G=set()
for n in d:
    ns,nm=n['name'].split('::');r=int(n['rva'],16)
    if re.match(r'_?(PLAYER_|PED_|CAM_)?(GET|IS|HAS|DOES|ARE|WAS|CAN|IN|HOW|ABSI)_',nm) or nm in('PLAYER_ID','PLAYER_PED_ID','NETWORK_PLAYER_ID_TO_INT','WAIT') or ns=='BUILTIN': G.add(r)
    elif ns in('CAMERA','CAM','PAD','PLAYER','ANIMSCENE'): I.add(r)
I-=G
def arr(n,s): s=sorted(s); return 'static const u32 %s[%d] = {\n%s };\n'%(n,len(s),'\n'.join(' '+' '.join('0x%X,'%x for x in s[i:i+16]) for i in range(0,len(s),16)))
open('/home/claude/fcs/src/natives.h','w').write('/* made by mknat.py from the VISE command list: NAT_I = always written down, NAT_G = only asks something, never written down */\n'+arr('NAT_I',I)+arr('NAT_G',G))
print(len(I),len(G))
