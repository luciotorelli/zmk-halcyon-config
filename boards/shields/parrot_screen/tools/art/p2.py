from gen import C
exec(open('p1.py').read().replace("c.dump('s1.txt')",""))
# flip vertically: upside-down, hanging from the perch
g=c.g[::-1]
c2=C(34,68); c2.g=[r[:] for r in g]
c=c2
# perch now at rows 21-24 (was 43-46); extend it full width as the top bar
# open the right wing a little for balance: add a wing flap going out to the right
c.poly([(22,28),(31,24),(33,27),(32,33),(28,38),(23,40)],1)
for y0 in (29,32,35):
    c.line(24,y0+4,32,y0-3+ (y0-29)//2,0)
c.line(22,28,23,41,0)
c.dump('s2.txt')
