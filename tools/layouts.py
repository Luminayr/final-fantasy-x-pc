# lay.py FILTER : compare record layouts host vs 32-bit pointers for sources whose path contains FILTER
import json,subprocess,re,sys,shlex
cc=json.load(open('build/clean/compile_commands.json'))
def dump(e,extra):
    a=shlex.split(e['command']); 
    out=[];i=0
    while i<len(a):
        if a[i] in('-o','-arch','-isysroot'): i+=2; continue
        if a[i]=='-c' or a[i].startswith('-mmacosx'): i+=1; continue
        out.append(a[i]); i+=1
    r=subprocess.run(out+['-w','-fsyntax-only','-Xclang','-fdump-record-layouts-complete','-ferror-limit=0']+extra,cwd=e['directory'],capture_output=True,text=True)
    recs={}
    for b in r.stdout.split('*** Dumping AST Record Layout')[1:]:
        L=b.strip('\n').split('\n'); m=re.match(r'\s*0 \| (.*)',L[0])
        if not m: continue
        f=[]; 
        for l in L[1:]:
            x=re.match(r'\s*([\d:\-]+) \|   (\S.*)',l)
            if x: f.append((x[1].split(':')[0],x[2]))
            s=re.search(r'\[sizeof=(\d+)',l)
            if s: size=int(s[1])
        recs[m[1]]=(size,f)
    return recs,r.stderr
seen=set()
for e in cc:
    if sys.argv[1] not in e['file']: continue
    h,_=dump(e,[]); w,er=dump(e,['-target','arm64_32-apple-watchos10'])
    if not w: print('FAIL',e['file'],er[:500]); continue
    for k in h:
        if k in w and h[k]!=w[k]:
            key=(re.sub(r':\d+:\d+','',k),h[k][0]) 
            if key in seen: continue
            seen.add(key)
            mv=[f"{a[1].split()[-1]}" for a,b in zip(h[k][1],w[k][1]) if '*' in a[1] or 'uptr' in a[1] or 'sptr' in a[1]]
            print(f"{k.split('/')[-1]}: ee {w[k][0]:#x} host {h[k][0]:#x} ptrs {' '.join(mv)[:150]}")
