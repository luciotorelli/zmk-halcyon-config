"""The four conures as solid silhouettes with black details. Run gen_art.py to rebuild parrot_art.c."""
from canvas import C, scallop
import math

class B:
    """conure drawn in base units (head radius 10) scaled by k, facing left."""
    def __init__(s, W, H, k=1.0, ox=0, oy=0):
        s.c = C(W, H); s.k = k; s.ox = ox; s.oy = oy
    def P(s, x, y): return (s.ox + x*s.k, s.oy + y*s.k)
    def ell(s, x, y, rx, ry, a=0, v=1, within=False):
        X, Y = s.P(x, y); s.c.ell(X, Y, rx*s.k, ry*s.k, a, v, within)
    def poly(s, pts, v=1): s.c.poly([s.P(*p) for p in pts], v)
    def line(s, pts, v=0, wd=0): s.c.line([s.P(*p) for p in pts], v, True, wd)

def body(b, hx=18, hy=14, tail_len=45, wing_lines=True, lean=-8):
    r = 10
    b.ell(hx, hy, r, r)
    bx = hx - r + 1
    # hooked beak
    b.poly([(bx+2, hy-4), (bx-3, hy-4), (bx-6, hy-1), (bx-6, hy+5), (bx-4, hy+4), (bx-3, hy+1), (bx+2, hy+3)])
    b.poly([(bx+2, hy+2), (bx-3, hy+2), (bx-2, hy+5), (bx+2, hy+6)])
    b.ell(hx+3, hy+27, 12.5, 23, a=lean)                      # body
    b.poly([(hx-6, hy+8), (hx+8, hy+6), (hx+13, hy+20), (hx-8, hy+22)])  # neck
    b.poly([(hx-2, hy+44), (hx+12, hy+42), (hx+10, hy+44+tail_len*0.45), (hx+7, hy+44+tail_len), (hx+3, hy+44+tail_len*0.45)])
    return (hx, hy, r, bx)

def details(b, hx, hy, r, bx, wing=True, chest=True):
    k = b.k
    b.line([(bx+1.5, hy-4), (bx+1.5, hy+6)])          # beak / face split
    # cap: top-back of the head, 1-2 px white rim kept
    c = b.c; m = c.interior(max(1, round(1.6*k)))
    HX, HY = b.P(hx, hy); R = r*k
    for y in range(c.h):
        for x in range(c.w):
            px, py = x+.5, y+.5
            if m[y][x] and (px-HX)**2+(py-HY)**2 <= R*R and py < HY - 0.5*k + (px-HX)*0.45 and px > b.P(bx+2.5, 0)[0]:
                c.g[y][x] = 0
    # eye just under the cap edge: black patch, white ring, black pupil
    EX, EY = b.P(hx-2.5, hy+0.5)
    er = max(2.6, 2.6*k)
    c.ell(EX, EY, er+1.1, er+1.1, v=0, within=True)
    c.ell(EX, EY, er, er, v=1)
    p = 2 if k > 0.7 else 1
    c.rect(int(EX)-p//2, int(EY)-p//2, p, p, v=0)
    if wing:   # wing split from the body, feather tips
        b.line([(hx+10, hy+12), (hx+6, hy+20), (hx+4, hy+32), (hx+6, hy+44), (hx+9, hy+50)])
        b.line([(hx+6, hy+37), (hx+11, hy+37)]); b.line([(hx+6, hy+42), (hx+12, hy+42)])
    if chest:  # scalloped chest
        for i in range(3):
            off = (i % 2) * 2.5
            for j in range(3 - (i % 2)):
                X, Y = b.P(hx-9+off+j*5, hy+18+i*5)
                scallop(c, int(X), int(Y))

def outline_paste(dst, src, ox=0, oy=0):
    """paste src onto dst with a 1 px black gap around it, keeping src's black details."""
    for y in range(src.h):
        for x in range(src.w):
            if src.g[y][x] == 1:
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        dst.set(x+ox+dx, y+oy+dy, 0)
    for y in range(src.h):
        for x in range(src.w):
            if src.g[y][x] == 1: dst.set(x+ox, y+oy, 1)
            elif src.g[y][x] == 0 and src_mask(src, x, y): dst.set(x+ox, y+oy, 0)

def src_mask(src, x, y):  # interior black detail pixels (inside the silhouette)
    return getattr(src, 'sil', None) is not None and src.sil[y][x]

def snapshot_sil(c): c.sil = [[v == 1 for v in r] for r in c.g]

W, H = 41, 104

def pose1():
    b = B(W, H, 1.0, 0, 0)
    g = body(b, 18, 14)
    snapshot_sil(b.c)
    details(b, *g)
    c = C(W, H)
    c.rect(0, 66, W, 4, 1)
    outline_paste(c, b.c)
    for x in (14, 18): c.rect(x, 62, 2, 5, 1)   # toes over the perch
    return c

def pose2():
    b = B(W, H, 1.0, 0, 0)
    g = body(b, 18, 14, wing_lines=False)
    # one wing flapping out to the right
    b.ell(32, 36, 6.5, 17, a=-35)
    snapshot_sil(b.c)
    details(b, *g, wing=False)
    b.line([(27, 26), (24, 36), (26, 46)])
    for t in range(3):
        b.line([(36+t*1.5, 44-t*4), (41, 47-t*4)])
    bird = b.c; bird.flipv(); bird.sil = bird.sil[::-1]
    c = C(W, H)
    py = H - 66 - 4
    c.rect(0, py, W, 4, 1)
    outline_paste(c, bird)
    for x in (14, 18): c.rect(x, py+3, 2, 5, 1)
    return c

def pose3():
    c = C(W, H)
    b = B(W, H, 1.0, 1, 22)
    g = body(b, 18, 14, tail_len=36)
    # wings raised in a V behind the head
    wl = B(W, H); wl.ell(8, 28, 7, 24, a=-22)
    wr = B(W, H); wr.ell(33, 28, 7, 24, a=22)
    snapshot_sil(wl.c); snapshot_sil(wr.c)
    for t in (-3.5, 0, 3.5):   # notched feather tips
        wl.line([(2+t-0.3*t, 6+t*0.4), (5+t*0.8, 14+t*0.3)])
        wr.line([(39-t+0.3*t, 6+t*0.4), (36-t*0.8, 14+t*0.3)])
    wl.line([(6, 18), (12, 46)]); wr.line([(35, 18), (29, 46)])
    outline_paste(c, wl.c); outline_paste(c, wr.c)
    snapshot_sil(b.c)
    details(b, *g, wing=False)
    c.rect(0, 84, W, 4, 1)
    outline_paste(c, b.c)
    for x in (15, 19): c.rect(x, 80, 2, 5, 1)
    return c

def pose4():
    c = C(W, H)
    k = 0.68
    py = 66
    birds = []
    for side in (0, 1):
        b = B(W, H, k, 0, 0)
        g = body(b, 18, 14, tail_len=50)
        snapshot_sil(b.c); details(b, *g)
        bird = b.c
        feet = round(63*k)
        if side == 0:
            bird.fliph(); bird.sil = [r[::-1] for r in bird.sil]
            ox = -(W - 1) + 24
        else:
            ox = 17
        birds.append((bird, ox, py - feet + 1))
    c.rect(0, py, W, 4, 1)
    for bird, ox, oy in birds: outline_paste(c, bird, ox, oy)
    return c
