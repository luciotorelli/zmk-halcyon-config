from gen import C
from bird import bird
W,H=42,68
c=C(W,H)
s=0.68
oy=10
r=bird(c,18,oy,s)            # right bird faces left
l=bird(c,18,oy,s,flip=True)  # left bird faces right (mirror)
# silhouettes
def sil(b):
    m=[[0]*W for _ in range(H)]
    for y in range(H):
        xs=[x for x in range(W) if b.g[y][x]]
        if xs:
            for x in range(min(xs),max(xs)+1): m[y][x]=1
    return m
# draw left bird, then right bird on top with a 1px black outline to separate them
for y in range(H):
    for x in range(W): c.g[y][x]=l.g[y][x]
rs=sil(r)
for y in range(H):
    for x in range(W):
        if rs[y][x]: c.g[y][x]=r.g[y][x]
        elif any(0<=y+b<H and 0<=x+a<W and rs[y+b][x+a] for a,b in((1,0),(-1,0),(0,1),(0,-1))) and c.g[y][x]: c.g[y][x]=0
P=int(oy+43*s)+1
for x in range(W):
    c.set(x,P,0)
    for y in (P+1,P+2,P+3): c.set(x,y,1)
c.dump('s4.txt')
