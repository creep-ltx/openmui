# where MUI 3.8 and MUI 5 agree and OpenMUI does not, step by step. cmp3.py M38DIRS(,) M5 OMUI
import re,sys,os,glob
def rd(dirs,c):
    d={}
    for D in dirs.split(','):
        f=f'{D}/{c}.txt'
        if os.path.exists(f):
            for l in open(f,encoding='latin-1'):
                m=re.match(r'@(\w+) (\d+) (\w+)(.*)',l)
                if m and 'STOPPED' not in m[4] and 'no object no object' not in m[4]: d[m[3]]=m[4].rstrip()
    return d
def steps(s):
    out={}; first0=None
    for seg in s.split(' | '):
        seg=seg.strip(); h,_,rest=seg.partition(':'); last=None; first=None
        for i,t in enumerate(rest.split('; ')):
            m=re.search(r' ?#(\w+)',t); t2=re.sub(r' ?#\w+','',t).strip()
            t2=re.sub(r'n(\S+?)(,\1)+',r'n\1',t2)          # one for each child: one
            if m:
                if first is None: first=m[1]
                elif h=='new': t2+=' pic='+('same' if m[1]==first0 else 'other')
                else: t2+=' redrawn'
            out[h,i]=t2
            if h=='open' and i==0: 
                first0=m[1] if m else None
    return out
seen={}
for f in sorted(glob.glob(sys.argv[3]+'/*.txt')):
    c=os.path.basename(f)[:-4]; A,B,C=[rd(x,c) for x in sys.argv[1:4]]
    if not A or not B: continue
    print('##',c)
    for k in A:
        if k not in B or k not in C or k in('Version','Revision'): continue
        a,b,o=steps(A[k]),steps(B[k]),steps(C[k]); r=[]
        for s in a:
            if s in b and a[s]==b[s] and a[s]!=o.get(s): r.append('%s%d[%s <> %s]'%(s[0][0],s[1],a[s],o.get(s)))
        if r:
            t=' '.join(r)
            if t in seen.get(k,{}): print('  ',k,'= as',seen[k][t]); continue
            seen.setdefault(k,{})[t]=c; print('  ',k,t[:460])
