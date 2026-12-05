import math,sys
class C:
    def __init__(s,w,h): s.w,s.h=w,h; s.g=[[0]*w for _ in range(h)]
    def set(s,x,y,v=1):
        x,y=int(round(x)),int(round(y))
        if 0<=x<s.w and 0<=y<s.h: s.g[y][x]=v
    def get(s,x,y): return s.g[y][x] if 0<=x<s.w and 0<=y<s.h else 0
    def ell(s,cx,cy,rx,ry,v=1,clip=None):
        for y in range(s.h):
            for x in range(s.w):
                if ((x-cx)/rx)**2+((y-cy)/ry)**2<=1 and (clip is None or clip(x,y)): s.g[y][x]=v
    def poly(s,pts,v=1):
        for y in range(s.h):
            for x in range(s.w):
                px,py=x+.5,y+.5; ins=False
                for i in range(len(pts)):
                    (x1,y1),(x2,y2)=pts[i],pts[i-1]
                    if (y1>py)!=(y2>py) and px< (x2-x1)*(py-y1)/(y2-y1)+x1: ins=not ins
                if ins: s.g[y][x]=v
    def line(s,x0,y0,x1,y1,v=0):
        n=int(max(abs(x1-x0),abs(y1-y0)))+1
        for i in range(n+1):
            t=i/max(n,1); s.set(x0+(x1-x0)*t,y0+(y1-y0)*t,v)
    def mask(s): return [r[:] for r in s.g]
    def hollow(s,m,clip):  # black-fill interior of mask m where clip, keep 1px outline
        for y in range(s.h):
            for x in range(s.w):
                if m[y][x] and clip(x,y) and all(0<=x+dx<s.w and 0<=y+dy<s.h and m[y+dy][x+dx] for dx,dy in((1,0),(-1,0),(0,1),(0,-1))):
                    s.g[y][x]=0
    def dump(s,f): open(f,'w').write('\n'.join(''.join('#' if v else '.' for v in r) for r in s.g)+'\n')
