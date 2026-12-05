from gen import C
c=C(34,68)
tail=[(14,40),(23,40),(22,58),(19,67),(16,58)]
c.poly(tail); tm=c.mask(); c.hollow(tm,lambda x,y:y>44)
c.ell(17,29,10.5,14)
c.ell(15,11,9,9.5)
c.poly([(8,16),(24,14),(26,22),(8,24)])
hm=c.mask()
c.hollow(hm,lambda x,y: y<=9 and x>=6 and y<11)
# eye
c.ell(11.5,9.5,3.7,3.7,0); c.ell(11.5,9.5,2.9,2.9,1)
for x,y in ((11,9),(12,9),(11,10),(12,10)): c.set(x,y,0)
# beak
c.poly([(7.5,9.5),(4,9.5),(1.5,12),(1.5,16),(3,17),(3.5,14.5),(5,15.5),(7.5,15)],1)
c.line(7,9,7,15,0); c.line(3.5,14.5,6,14,0)
# folded wing: line along its front edge + feather lines
pts=[(19,18),(18,22),(17.5,27),(18,32),(20,37),(23,41)]
for a,b in zip(pts,pts[1:]): c.line(*a,*b,0)
for y0 in (30,34,38):
    c.line(19+(y0-30)*0.2,y0,26,y0-3,0)
# chest scallops (small u's)
for row,y in enumerate(range(22,36,3)):
    off = 0 if row%2==0 else 2
    for x in range(8+off,16,4):
        if all(c.get(x+d,y) for d in (-1,0,1,2,3)) and c.get(x,y+2):
            c.set(x,y,0); c.set(x+1,y+1,0); c.set(x+2,y,0)
for x in range(34):
    c.set(x,43,0)
    for y in (44,45,46): c.set(x,y,1)
for x in (10,12,14,20,22,24): c.set(x,43,1); c.set(x,42,1)
for x in (11,13,21,23): c.set(x,42,0)
c.dump('s1.txt')
