"""Seven original 2x pixel landscapes for the 466 px TSCN canvas."""
from math import isqrt
from random import Random
from struct import pack

SIDE = 233
SKIES = [
    (0x4395de, 0xaff3ef, 0xfff1b4), (0x357fd4, 0x60e8f7, 0xffefac),
    (0x296e85, 0x8ce6c6, 0xffee8e), (0x443875, 0xed6579, 0xffbf57),
    (0x4268ae, 0x82cdfa, 0xffe2c8), (0x676ec5, 0xf9b3d3, 0xffeab8),
    (0x282951, 0x8568ad, 0xffbcab)]
FLOORS = [
    (0x6ab856, 0xb8dc4d, 0xe5f575), (0xe4a466, 0xffd78f, 0xffedb0),
    (0x285e53, 0x7fb34b, 0xb7dc68), (0x281b3b, 0x60405a, 0x926074),
    (0x42705d, 0x92b74e, 0xe4d574), (0x96b7ed, 0xd8f4ff, 0xfffafa),
    (0x302845, 0x605680, 0x9983a6)]


def mix(a, b, n, d):
    return sum(((((a >> i) & 255)*(d-n)+((b >> i) & 255)*n)//d) << i for i in (0, 8, 16))


class Landscape:
    def __init__(self, kind):
        self.r = Random(4351+kind).randint
        self.pixels = [[0]*SIDE for _ in range(SIDE)]
        self.kind = kind

    def box(self, x, y, w, h, c):
        lo, hi = max(0, x), min(SIDE, x+w)
        if lo < hi:
            for row in self.pixels[max(0, y):max(0, y+h)]:
                row[lo:hi] = [c]*(hi-lo)

    def oval(self, x, y, w, h, c):
        for k in range(-h, h+1):
            dx = isqrt((h*h-k*k)*w*w)//h
            self.box(x-dx, y+k, 2*dx+1, 1, c)

    def line(self, x, y, u, v, c, width=1):
        n = max(abs(u-x), abs(v-y), 1)
        for i in range(n+1):
            self.box(x+(u-x)*i//n, y+(v-y)*i//n, width, width, c)

    def sky(self):
        a, b, c = SKIES[self.kind]
        for y in range(112):
            col = mix(a, b, y//4, 17) if y<68 else mix(b, c, (y-68)//3, 14)
            self.box(0, y, SIDE, 1, col)
        self.oval(161, 63, 17, 17, mix(b, 0xfff4cc, 1, 3))
        self.oval(161, 63, 14, 14, 0xfffacc)
        if self.kind == 6:
            for _ in range(90):
                self.box(self.r(0,232), self.r(0,61), 1, 1, 0xffdece)
        for x,y,size in [(24,42,17),(78,26,10),(197,54,17),(118,70,6),(73,60,8),(6,71,13),(224,31,20)]:
            for dy, color in [(3,mix(a,0xffd8ed,2,3)),(0,mix(c,0xffffff,2,3))]:
                for t,h in [(-15,6),(-6,13),(5,10),(14,6)]:
                    self.oval(x+t*size//9, y+dy-h*size//20, h*size//10, h*size//12, color)
                self.box(x-2*size, y+dy, size*4, 1, color)
            self.box(x-size, y+6, size*3, 1, 0xfff3d9)

    def ridge(self, y, height, col, rock=False):
        x, start = -4, y
        while x < SIDE:
            span = self.r(13,33)
            end = y-self.r(0,height)
            for t in range(span):
                v = start + (end-start)*t//span + self.r(-1,1)
                self.box(x+t,v,1,135-v,col)
                if rock:
                    self.box(x+t,v,1,self.r(3,10),mix(col,0xffffff,1,5))
            x += span
            start = end

    def peak(self, x, y, width, height, left, right, ice):
        for j in range(height):
            w = width*j//height
            edge = x+(j//8%2)*4-j//3
            l, r = x-w+self.r(-1,1), x+w+self.r(-1,1)
            self.box(l,y+j,edge-l,1,left)
            self.box(edge,y+j,r-edge,1,right)
            if ice and j < height//3:
                self.box(l,y+j,edge-l,1,0xfff2e5)
                self.box(edge,y+j,r-edge,1,0xc8d9fa)
        if ice:
            for i in range(11):
                u = x+self.r(-width//4,width//4)
                self.line(u,y+height//4,u+(u-x)//2,y+height//3+self.r(0,11),
                          0xfff2e5 if u<x-height//10 else 0xc8d9fa, self.r(1,4))

    def pine(self, x, y, h, dark, light, snow=False):
        self.box(x-1,y-h,2,h,dark)
        for k in range(3):
            for t in range(h//2):
                w = t*(4+k)//12
                v = y-h+k*h//5+t
                self.box(x-w,v,2*w+1,1,dark)
                self.box(x-w,v,w,1,light)
                if snow and t < h//4:
                    self.box(x-w,v,2*w+1,1,0xe7ecff)

    def leaves(self, x, y, w, colors):
        self.oval(x,y,w,w*2//3,colors[0])
        for j in range(3):
            for _ in range(45):
                dx = self.r(-w,w)
                v = y-j*w//5+dx*dx//(w*3)+self.r(-w//4,w//5)
                size = self.r(2,max(3,w//3))
                self.oval(x+dx,v,size,max(1,size//2),colors[j])
                self.box(x+dx+1,v-2,2,1,colors[-1])

    def floor(self):
        dark, mid, light = FLOORS[self.kind]
        for x in range(SIDE):
            y = 117 - abs(x-116)//12 + self.r(-1,1)
            self.box(x,y,1,SIDE,dark)
            self.box(x,y+self.r(3,7),1,100,mid)
        for _ in range(560):
            x,y = self.r(0,232),self.r(122,205)
            self.box(x,y,self.r(1,6),1,self.r(0,2) and mix(mid,dark,1,4) or light)
        if self.kind in (0,2,4,6):
            for y in range(117,210):
                w = 4+(y-117)*2
                x = 116-w+(y-145)//3+self.r(-3,3)
                self.box(x,y,w*2,1,mix(mid,0xffd587,1,3))
                for _ in range(3):
                    self.box(self.r(x,x+w*2),y,self.r(1,4),1,mid)
            for _ in range(125):
                x = self.r(0,232)
                y = self.r(119,163)
                if abs(x-116) < 42: continue
                self.line(x,y,x-2,y-3,dark)
                self.line(x,y,x+1,y-4,light)
                if self.kind != 6 and self.r(0,2)==0:
                    self.oval(x,y-4,2,1,[0xff83a1,0xfff8da,0xffda39][self.r(0,2)])
                    self.box(x,y-4,1,1,0xf58e4a)

    def meadow(self):
        for y,c in [(97,0x72b4a8),(111,0x409c7a),(122,0x7fc24a)]:
            self.ridge(y,19,c)
        for x in range(0,240,12):
            self.leaves(x,self.r(103,112),8,(0x397e64,0x549948,0x9acc56))
        x=66
        for y in range(34):
            self.box(x-7-y//10,y+78,14+2*(y//10),1,0xffedba)
            self.box(x+3,y+78,4+y//10,1,0xe1a174)
        self.box(x-3,101,6,11,0x76445b)
        for i in range(12):
            self.box(x-i,67+i,2*i+1,1,0xd04848)
        for u,v in [(11,21),(-11,-21),(21,-11),(-21,11)]:
            self.line(x,79,x+u,79+v,0x733847,2)
            for j in range(1,5):
                self.line(x+u//3+j*v//21,79+v//3-j*u//21,x+u+j*v//21,79+v-j*u//21,0xfff9ce)
        self.oval(x,79,3,3,0x9c4442)
        for x in (3,217):
            self.box(x,77,8,48,0x81574b)
            self.leaves(x,71,30,(0x176858,0x469844,0xafe03b))

    def beach(self):
        self.box(0,84,233,46,0x2b9ed7)
        for x in (5,203):
            self.peak(x,65,48,24,0x439e9e,0x2a7895,False)
        for y in range(90,124):
            self.box(0,y,233,1,mix(0x229bd3,0x74f4d4,(y-90)//4,8))
        for _ in range(170):
            self.box(self.r(0,230),self.r(90,117),self.r(2,10),1,0xbefdf2)
        self.box(156,73,1,25,0x943c49)
        for j in range(19):
            self.box(155-j//2,75+j,j//2,1,0xfff9de)
            self.box(158,75+j,j//3,1,0xff6554)
        self.line(145,96,162,96,0x943c49,3)
        self.floor()
        for x in range(233):
            self.box(x,111+abs(116-x)//18,1,self.r(2,4),0xfffcdb)
        for x,d in [(22,1),(211,-1)]:
            self.line(x,133,x+d*5,90,0x87464b,6)
            self.line(x+d*5,90,x+d*21,59,0xa95e45,5)
            x+=d*21
            for u,v in [(-42,10),(-34,-15),(-14,-28),(24,-22),(40,1),(28,24),(-22,25)]:
                for i in range(31):
                    a,b=x+u*i//30,59+v*i//30-i*(30-i)//20
                    self.line(a,b,a-3,b+(30-i)//3,0x0c7465,3)
                    self.box(a,b,3,2,0x8dd849)
            self.oval(x,61,5,4,0x6a3b46)

    def forest(self):
        for i in range(24):
            x=self.r(0,232)
            self.box(x,0,self.r(2,8),122,0x61ab86)
        self.ridge(120,20,0x337956)
        for x in (12,58,186,211):
            self.box(x,0,14,128,0x493954)
            self.box(x+4,0,6,112,0x815054)
            self.line(x,93,x-18,132,0x493954,6)
            self.line(x+6,68,x+33,32,0x493954,8)
        for y in (23,60,109):
            for x in range(0,262,26):
                if y>24 and 78<x<163: continue
                self.leaves(x,y,21,(0x123f49,0x207659,0x80b944))
        for x in (148,160,189):
            for y in range(50,119):
                for i in range(6):
                    u=x-y//2+i
                    self.pixels[y][u]=mix(self.pixels[y][u],0xffffb5,1,5)
        self.floor()
        for x,y,h in [(40,132,13),(53,138,9),(184,120,9),(193,127,12)]:
            self.box(x-2,y-h,5,h,0xffdfb5)
            self.oval(x,y-h,h-2,h//2,0xd6384b)
            self.oval(x-2,y-h-2,2,1,0xffede0)
            self.box(x+3,y-h,2,2,0xffeed2)

    def volcano(self):
        self.ridge(108,36,0xb34663)
        self.peak(73,51,82,67,0x713652,0x442949,False)
        for j in range(9):
            self.oval(64+j*3,59-j*5,10+j,7+j,0x914361)
        self.oval(73,67,21,3,0xffcf42)
        for x in (59,66,78,89):
            for y in range(68,117,5):
                u=x+self.r(-2,4)+(2 if x>73 else -2)
                self.line(x,y,u,y+5,0xfd4a28,4)
                self.line(x,y,u,y+5,0xffbc38,2)
                x=u
        self.ridge(120,18,0x302044,True)
        self.floor()
        for x in (12,35,182,205,221):
            for y in range(115,166,6):
                u=x+self.r(-14,14)
                self.line(x,y,u,y+6,0xfb432a,3)
                self.line(x,y,u,y+6,0xffc04c)
                x=u
        for _ in range(58):
            self.box(self.r(0,232),self.r(52,135),1,2,0xffd05a)

    def alpine(self):
        snow=self.kind==5
        for x in (25,119,222):
            self.peak(x,59,70,47,0xaaa7db,0x7379b4,True)
        for x,y in [(47,43),(169,55),(196,39)]:
            self.peak(x,y,59,111-y,0x8185ac,0x50588c,True)
        self.ridge(115,18,0x40608a,True)
        for x in range(0,235,6):
            self.pine(x,120,self.r(13,31),0x1c4460,0x426483,snow)
        if snow:
            self.box(54,92,31,25,0x994952)
            self.box(59,97,8,8,0xffd25f)
            self.box(73,97,8,19,0x53384d)
            self.box(76,74,5,12,0x783850)
            for i in range(20):
                self.box(69-i,74+i,i*2+1,3,0x603651)
                self.box(69-i,72+i,i*2+1,1,0xfff6ff)
            for j in range(5):
                self.oval(79+j*2,71-j*5,j+2,3,0xefdced)
        else:
            self.box(58,101,112,20,0x54bacc)
            for _ in range(50):
                self.box(self.r(59,166),self.r(103,118),self.r(2,7),1,0xaff8e8)
        self.floor()
        for x in (6,25,198,221):
            self.pine(x,136,self.r(49,78),0x192f4f,0x306665,snow)

    def cemetery(self):
        self.ridge(113,36,0x605080)
        self.box(62,68,20,47,0x383455)
        self.box(51,95,54,18,0x383455)
        for i in range(30):
            self.box(72-i//2,40+i,i+1,1,0x2b2648)
        self.oval(72,78,4,6,0xffb755)
        self.box(72,71,1,15,0x602d55)
        self.box(67,78,11,1,0x602d55)
        for x in range(0,233,6):
            self.box(x,101,1,16,0x372542)
            self.oval(x,101,1,2,0x372542)
        self.box(0,106,233,2,0x372542)
        for x in (24,209):
            for y in range(116,45,-12):
                u=x+self.r(-6,6)
                self.line(x,y,u,y-12,0x251930,6)
                self.line(x,y,x+24,y-16,0x251930,3)
                self.line(x+14,y-9,x+12,y-18,0x251930,2)
                x=u
        self.floor()
        for x,y in [(38,125),(54,139),(83,118),(175,126),(201,139)]:
            for dx,c in [(2,0x392a54),(0,0x9486a3)]:
                self.box(x+dx-6,y-14,13,14,c)
                self.oval(x+dx,y-14,6,6,c)
            self.box(x-1,y-16,2,10,0x483758)
            self.box(x-4,y-13,8,2,0x483758)

    def encode(self):
        self.sky()
        if self.kind==0:
            self.meadow()
            self.floor()
        else:
            (self.beach,self.forest,self.volcano,self.alpine,self.alpine,self.cemetery)[self.kind-1]()
        out=bytearray(pack('<4sHHH', b'TSCN',466,466,0))
        for row in self.pixels:
            scan=bytearray()
            for c in row:
                value=((c>>8)&0xf800) | ((c>>5)&0x7e0) | ((c>>3)&31)
                scan.extend(pack('<H',value)*2)
            out.extend(scan*2)
        return out
