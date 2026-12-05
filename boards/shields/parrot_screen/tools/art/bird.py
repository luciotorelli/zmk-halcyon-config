from gen import C
def bird(c, ox, oy, s, flip=False, W=None):
    """small sitting conure facing left at origin ox,oy scale s; flip mirrors to face right (within width W)."""
    t=C(c.w,c.h)
    def P(pts): return [(ox+x*s,oy+y*s) for x,y in pts]
    t.poly(P([(14,40),(23,40),(22,58),(19,66),(16,58)]))
    tm=t.mask(); t.hollow(tm,lambda x,y:y>oy+44*s)
    t.ell(ox+17*s,oy+29*s,10.5*s,14*s); t.ell(ox+15*s,oy+11*s,9*s,9.5*s)
    t.poly(P([(8,16),(24,14),(26,22),(8,24)]))
    hm=t.mask()
    t.hollow(hm,lambda x,y: y<=oy+9.5*s and x>=ox+6*s)
    ex,ey=int(ox+11.5*s),int(oy+9.5*s)
    for y in range(ey-2,ey+4):
        for x in range(ex-2,ex+4): t.set(x,y,0)
    for y in range(ey-1,ey+3):
        for x in range(ex-1,ex+3): t.set(x,y,1)
    t.set(ex,ey,0);t.set(ex+1,ey,0);t.set(ex,ey+1,0);t.set(ex+1,ey+1,0)
    t.poly(P([(7.5,9.5),(4,9.5),(1.5,12),(1.5,16),(3,17),(3.5,14.5),(5,15.5),(7.5,15)]),1)
    t.line(ox+7*s,oy+9*s,ox+7*s,oy+15*s,0)
    pts=[(19,18),(18,22),(17.5,27),(18,32),(20,37),(23,41)]
    for a,b in zip(pts,pts[1:]): t.line(ox+a[0]*s,oy+a[1]*s,ox+b[0]*s,oy+b[1]*s,0)
    for y0 in (31,36): t.line(ox+(19+(y0-30)*0.2)*s,oy+y0*s,ox+26*s,oy+(y0-3)*s,0)
    for row,y in enumerate(range(int(oy+22*s),int(oy+36*s),3)):
        off=0 if row%2==0 else 2
        for x in range(int(ox+8*s)+off,int(ox+16*s),4):
            if all(t.get(x+d,y) for d in (-1,0,1,2,3)) and t.get(x,y+2):
                t.set(x,y,0);t.set(x+1,y+1,0);t.set(x+2,y,0)
    if flip:
        t.g=[r[::-1] for r in t.g]
    # composite: bird's own black interior must cut whatever is behind: use mask of filled silhouette
    sil=C(c.w,c.h); 
    return t
