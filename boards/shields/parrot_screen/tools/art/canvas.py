"""Tiny 1-bit canvas for drawing the conures: 1 = ink (white on the panel), 0 = none."""
import math
class C:
    def __init__(s,w,h): s.w,s.h=w,h; s.g=[[0]*w for _ in range(h)]
    def _each(s,f,v,within=False):
        for y in range(s.h):
            for x in range(s.w):
                if f(x+.5,y+.5) and (not within or s.ink(x,y)): s.g[y][x]=v
    def ink(s,x,y): return 0<=x<s.w and 0<=y<s.h and s.g[y][x]==1
    def set(s,x,y,v=1,within=False):
        if 0<=x<s.w and 0<=y<s.h and (not within or s.g[y][x]): s.g[y][x]=v
    def ell(s,cx,cy,rx,ry,a=0,v=1,within=False):
        ca,sa=math.cos(math.radians(a)),math.sin(math.radians(a))
        def f(x,y):
            dx,dy=x-cx,y-cy; u=dx*ca+dy*sa; w=-dx*sa+dy*ca
            return (u/rx)**2+(w/ry)**2<=1
        s._each(f,v,within)
    def poly(s,pts,v=1,within=False):
        def f(px,py):
            ins=False
            for i in range(len(pts)):
                (x1,y1),(x2,y2)=pts[i],pts[i-1]
                if (y1>py)!=(y2>py) and px<(x2-x1)*(py-y1)/(y2-y1)+x1: ins=not ins
            return ins
        s._each(f,v,within)
    def line(s,pts,v=0,within=True,wd=0):
        for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
            n=int(max(abs(x1-x0),abs(y1-y0))*2)+1
            for i in range(n+1):
                t=i/n; x=x0+(x1-x0)*t; y=y0+(y1-y0)*t
                for dx in range(-wd,wd+1):
                    for dy in range(-wd,wd+1):
                        s.set(int(math.floor(x))+dx,int(math.floor(y))+dy,v,within)
    def rect(s,x,y,w,h,v=1,within=False):
        for yy in range(y,y+h):
            for xx in range(x,x+w): s.set(xx,yy,v,within)
    def interior(s,shrink):  # mask of ink pixels at least `shrink` px from the edge
        m=[[0]*s.w for _ in range(s.h)]
        for y in range(s.h):
            for x in range(s.w):
                m[y][x]=all(s.ink(x+dx,y+dy) for dx in range(-shrink,shrink+1) for dy in range(-shrink,shrink+1) if abs(dx)+abs(dy)<=shrink)
        return m
    def flipv(s): s.g=s.g[::-1]
    def fliph(s): s.g=[r[::-1] for r in s.g]
    def rows(s): return [''.join('#' if v==1 else '.' for v in r) for r in s.g]
    def ascii(s): return '\n'.join(s.rows())
def scallop(c,x,y):
    for dx,dy in ((0,0),(1,1),(2,1),(3,0)): c.set(x+dx,y+dy,0,True)
