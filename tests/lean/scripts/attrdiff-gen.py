import re,os
t=open(os.path.expanduser('~/.cache/zune68k-real/mui38dev/x/MUI/Developer/C/Include/libraries/mui.h'),encoding='latin-1').read()
A=re.findall(r'#define (MUIA_\w+)\s+(0x8042\w+)\s*/\*\s*V(\d+)\s+(\S+)\s+(.*?)\s*\*/',t)
K={'BOOL':'B','LONG':'N','ULONG':'N','WORD':'N','STRPTR':'S','char *':'S','char':'C','UBYTE':'N'}
print('static const struct Attr { const char *cls, *name; ULONG id; char kind, i, s, g; } attrs[] = {')
for n,v,ver,acc,ty in A:
    p=n.split('_'); c=p[1] if len(p)>2 else 'Area'
    if n in('MUIA_HelpLine','MUIA_HelpNode','MUIA_NoNotify','MUIA_ObjectID','MUIA_Parent','MUIA_Revision','MUIA_UserData','MUIA_Version','MUIA_ApplicationObject'): c='Notify'
    print('{"%s","%s",%s,\'%s\',%d,%d,%d},'%(c,n[5:],v,K.get(ty,'P'),acc[0]!='.',acc[1]!='.',acc[2]!='.'))
print('};')
