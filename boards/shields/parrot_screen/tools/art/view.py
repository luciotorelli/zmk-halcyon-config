import sys
from png import *
def load(p):
    L=[l.rstrip('\n') for l in open(p) if l.strip()]
    w=max(map(len,L))
    rows=[]
    for y,l in enumerate(L):
        l=l.ljust(w,'.')
        rows.append([1 if c=='#' or (c==':' and (x+y)%2==0) or (c=='=' and y%2==0) else 0 for x,c in enumerate(l)])
    return rows
if __name__=='__main__':
    out=[]
    sp=[load(p) for p in sys.argv[2:]]
    H=max(len(s) for s in sp)+4
    for y in range(H):
        r=[0,0]
        for s in sp:
            w=len(s[0]); yy=y-2
            r+= (s[yy] if 0<=yy<len(s) else [0]*w)+[0,0,0,0]
        out.append(r)
    write_png(sys.argv[1], scale(out,6))
