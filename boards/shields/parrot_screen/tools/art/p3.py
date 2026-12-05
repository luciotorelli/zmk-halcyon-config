from gen import C
import math
W,H=40,70
c=C(W,H)
dy=18; dx=3
def T(pts): return [(x+dx,y+dy) for x,y in pts]
# wings first (behind): near wing up-right, far wing up-left
def wing(base, tip, width, sign):
    bx,by=base; tx,ty=tip
    # wing polygon: leading edge straight base->tip, trailing edge scalloped feathers
    L=math.hypot(tx-bx,ty-by); ux,uy=(tx-bx)/L,(ty-by)/L; nx,ny=-uy*sign,ux*sign
    pts=[(bx,by),(tx,ty)]
    n=5
    for i in range(n+1):
        t=1-i/n
        w=width*math.sin(math.pi*min(1,t*1.15))**0.6 if t<1 else 0
        px,py=bx+ux*L*t+nx*w, by+uy*L*t+ny*w
        pts.append((px,py))
    c.poly(pts,1)
    # feather separations from trailing edge inward
    for i in range(1,n):
        t=1-i/n+0.08
        w=width*math.sin(math.pi*min(1,t*1.15))**0.6
        x0,y0=bx+ux*L*t+nx*w, by+uy*L*t+ny*w
        x1,y1=bx+ux*L*(t-0.02)+nx*w*0.35, by+uy*L*(t-0.02)+ny*w*0.35
        c.line(x0,y0,x1,y1,0)
wing((22,30),(15,0),7,-1)
wing((25,38),(38,2),11,1)
# tail
c.poly(T([(14,40),(23,40),(22,52),(19,51),(16,52)]))
tm=c.mask(); c.hollow(tm,lambda x,y:y>44+dy)
# separate wings from body with black outline around body+head
body=C(W,H); body.ell(17+dx,29+dy,10.5,14); body.ell(15+dx,11+dy,9,9.5); body.poly(T([(8,16),(24,14),(26,22),(8,24)]))
for y in range(H):
    for x in range(W):
        if not body.g[y][x] and any(body.get(x+a,y+b) for a,b in((1,0),(-1,0),(0,1),(0,-1))) and y<44+dy-4: c.g[y][x]=0
for y in range(H):
    for x in range(W):
        if body.g[y][x]: c.g[y][x]=1
hm=body.g
c.hollow(hm,lambda x,y: y<=9+dy and x>=6+dx)
ex,ey=11.5+dx,9.5+dy
c.ell(ex,ey,3.7,3.7,0); c.ell(ex,ey,2.9,2.9,1)
for x,y in ((11,9),(12,9),(11,10),(12,10)): c.set(x+dx,y+dy,0)
c.poly(T([(7.5,9.5),(4,9.5),(1.5,12),(1.5,16),(3,17),(3.5,14.5),(5,15.5),(7.5,15)]),1)
c.line(7+dx,9+dy,7+dx,15+dy,0); c.line(3.5+dx,14.5+dy,6+dx,14+dy,0)
# open beak a bit? keep. chest scallops
for row,y in enumerate(range(22+dy,38+dy,3)):
    off = 0 if row%2==0 else 2
    for x in range(8+off+dx,16+dx,4):
        if all(c.get(x+d,y) for d in (-1,0,1,2,3)) and c.get(x,y+2):
            c.set(x,y,0); c.set(x+1,y+1,0); c.set(x+2,y,0)
P=43+dy-H+H  # perch row
P=min(43+dy,H-4)
for x in range(W):
    c.set(x,P,0)
    for y in (P+1,P+2,P+3): c.set(x,y,1)
for x in (10,12,14,20,22,24): c.set(x+dx,P,1); c.set(x+dx,P-1,1)
for x in (11,13,21,23): c.set(x+dx,P-1,0)
c.dump('s3.txt')
