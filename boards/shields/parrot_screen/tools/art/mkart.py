# Writes src/parrot_art.c from the hand-edited ASCII art (s1..s4.txt, bolt.txt).
import sys
def load(p):
    L=[l.rstrip('\n') for l in open(p)]
    L=[l for l in L]
    while L and '#' not in L[0]: L.pop(0)
    while L and '#' not in L[-1]: L.pop()
    w=max(len(l) for l in L); L=[l.ljust(w,'.') for l in L]
    xs=[x for l in L for x,c in enumerate(l) if c=='#']
    x0,x1=min(xs),max(xs)
    return [l[x0:x1+1] for l in L]
# name, file, anchor: (x, y) top-left, or ('bottom', x, ybottom)
spec=eval(open(sys.argv[1]).read())
out=['/* Hand-drawn pixel art for the parrot screen. \'#\' = ink, \'.\' = none.',
     ' * Edit the pictures right here; every row of one picture must be the same length.',
     ' * Conure poses: 1 sitting, 2 hanging upside down, 3 wings up, 4 two snuggled. */',
     '#include "parrot_assets.h"','']
items=[]
for name,f,(ax,ay,mode) in spec:
    rows=load(f); w=len(rows[0]); h=len(rows)
    x=ax if mode in('tl','bl') else ax-w//2
    y=ay if mode in ('tl','tc') else ay-h+1
    out.append(f'static const char *const {name}_rows[] = {{')
    out += [f'    "{r}",' for r in rows]
    out.append('};'); out.append('')
    items.append((name,x,y,w,h))
    print(name,'x',x,'..',x+w-1,'y',y,'..',y+h-1,file=sys.stderr)
conures=[i for i in items if i[0].startswith('conure')]
out.append('const struct art conure_art[4] = {')
for n,x,y,w,h in conures: out.append(f'    {{{x}, {y}, {w}, {h}, {n}_rows}},')
out.append('};'); out.append('')
for n,x,y,w,h in items:
    if n=='bolt': out.append(f'const struct art bolt_art = {{{x}, {y}, {w}, {h}, bolt_rows}};')
open('src/parrot_art.c','w').write('\n'.join(out)+'\n')
