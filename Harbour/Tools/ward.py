"""Street furniture, full-scale Boston frontages and public buildings. +Y leads inland."""
from math import sin,cos,pi
from boston_mesh import (Wharf,BRICK,STONE,SLATE,WOOD,IVORY,OAK,GREEN,GLASS,IRON,GOLD,FIRE,FRONT,
                         D_CIVIC,D_GLAZED,D_GEORGIAN,D_TAVERN,D_BRACED,D_ARCHED,
                         D_CIVIC_W,D_GLAZED_W,D_GEORGIAN_W,D_TAVERN_W,D_BRACED_W,D_ARCHED_W,
                         D_HERO_OAK,D_HERO_WALNUT,D_HERO_OCHRE,D_HERO_SLATE,
                         C_NATIVE,C_OAK,C_WALNUT,C_OXBLOOD,C_NAVY,C_BLACK,C_GREEN,C_OCHRE,C_SLATE)
from timber_mesh import Z,X
from boston_mesh import SKY
from contextlib import contextmanager

PAVING,LINEN,RED,BLUE,SAGE,LEAF,BRASS,PAPER,BARK,FISH=range(12,22)
lamps=[]
leaves=Wharf(1811)
smoke=Wharf(1895)
# Five by seven brass shop lettering. Segments combine adjacent strokes.
letters=dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ',[
'0e11111f111111','1e11111e11111e','0f10101010100f','1e11111111111e','1f10101e10101f',
'1f10101e101010','0f10101711110f','1111111f111111','0e04040404040e','0702020212120c',
'11121418141211','1010101010101f','111b1515111111','11191915131311','0e11111111110e',
'1e11111e101010','0e11111115120d','1e11111e141211','0f10100e01011e','1f040404040404',
'1111111111110e','11111111110a04','11111115151b11','11110a040a1111','11110a04040404','1f01020408101f']))
class Ward(Wharf):
    def sign(self,x,y,z,name,k=3,paint=GREEN):
        w=(len(name)*6+6)*k
        self.box((x,y,z),(7,w,13*k),OAK)
        self.panel(x-4,y,z-6*k,w-6,12*k,paint)
        for s in (-1,1):
            self.panel(x-5,y,z+s*5.3*k,w-10,1.4,GOLD)
            self.spar((x-5,y+s*(w*.5-3*k),z),(x-7,y+s*(w*.5-3*k),z),k,GOLD,n=6)
        for i,c in enumerate(name):
            if c==' ': continue
            for row,bits in enumerate(bytes.fromhex(letters[c])):
                col=0
                while col<5:
                    if not bits&(16>>col):
                        col+=1
                        continue
                    start=col
                    while col<5 and bits&(16>>col): col+=1
                    self.panel(x-5.5,y+(6*(i-(len(name)-1)*.5)+(start+col-5)*.5)*k,
                               z+(2.5-row)*k,(col-start)*k,k*1.009,BRASS)

    def fixture(self,x,y,z=0,power=58):
        if z==0:
            for lo,hi,a,b,k in [(0,14,20,18,STONE),(14,42,12,9,IRON),(42,210,7,5,IRON),(205,213,8,9,GOLD)]:
                self.spar((x,y,lo),(x,y,hi),a,k,b,n=8)
            z=213
        else:
            self.spar((x,y,z-9),(x+51,y,z-9),4,IRON,n=4)
            self.spar((x,y,z-8),(x+44,y,z-48),2,IRON,n=4)
        self.lamp(x,y,z,1.05)
        lamps.append((x-16,y,z+17,power,387))
    def cask(self,x,y,z=0,r=33):
        for a,b,t,u in [(0,1.3,.84,1),(1.3,2.6,1,.84)]:
            self.spar((x,y,z+a*r),(x,y,z+b*r),r*t,OAK,r*u,12)
        for a in [.19,.74,1.89,2.39]:
            self.spar((x,y,z+a*r),(x,y,z+(a+.13)*r),r*(1.035-.119*abs(1.3-a)),IRON,n=12)
        self.spar((x,y,z+2.59*r),(x,y,z+2.63*r),r*.77,BARK,n=12)

    def crate(self,x,y,z=0,s=78):
        self.box((x,y,z+s*.5),(s,s,s),OAK)
        for j in [-1,1]:
            self.box((x-s*.51,y+s*.438*j,z+s*.5),(6,9,s),BARK)
            self.box((x-s*.51,y,z+s*(.5+.44*j)),(6,s,8),BARK)
            self.box((x,y+s*.408*j,z+s*.52),(s+4,6,s+3),OAK)
        self.spar((x-s*.537,y-s*.39,z+s*.092),(x-s*.537,y+s*.39,z+s*.91),5,BARK,n=4)
    def cart(self,x,y,covered=True):
        for dx in [-67,67]:
            self.box((x+dx,y+78,55),(9,410,10),OAK)
            for z in [81,102,123]:
                self.box((x+dx,y,z),(8,247,19),GREEN if z==123 else OAK)
            for dy in [-115,0,115]:
                self.box((x+dx,y+dy,96),(12,9,81),BARK)
            for dy in [-79,79]:
                cx,cy=x+dx*1.18,y+dy
                def rim(i): return (cx,cy+47*cos(pi*i/8),49+47*sin(pi*i/8))
                for i in range(16):
                    self.spar(rim(i),rim(i+1),5,IRON,n=4)
                    if i%2==0: self.spar((cx,cy,49),rim(i),3.7,OAK,n=4)
                self.spar((cx-10,cy,49),(cx+10,cy,49),11,GOLD)
        self.box((x,y,66),(145,239,13),OAK)
        if covered:
            def arch(i,dy): return (x+75*cos(i*pi/10),y+dy,130+88*sin(i*pi/10))
            for j in range(10):
                self.sheet([arch(j,-124),arch(j,124),arch(j+1,124),arch(j+1,-124)],(cos((j+.5)*pi/10),0,sin((j+.5)*pi/10)),LINEN)
            for dy in (-124,0,124):
                for i in range(10): self.spar(arch(i,dy),arch(i+1,dy),2,OAK,n=4)
        else:
            self.cask(x,y-52,74)
            self.crate(x,y+42,74,85)
    def stall(self,x,y,hue,goods=True):
        for i in (-1,1):
            for j in (-1,1):
                self.box((x+i*84,y+j*135,115),(9,9,230+i*46),OAK)
        for j in range(10):
            a=y-160+j*32
            color=hue if j%2 else LINEN
            self.sheet([(x-114,a,203),(x-114,a+32,203),(x+101,a+32,269),(x+101,a,269)],Z,color)
            self.panel(x-114,a+16,180,32,24,color)
            self.face([(x-114,a,180),(x-114,a+32,180),(x-114,a+16,169)],[(0,11),(32,11),(16,0)],(32,11),color,.51,FRONT)
        self.box((x-51,y,78),(104,293,12),OAK)
        for j in range(10): self.box((x-91,y-126+j*28,36),(9,26,72),OAK)
        self.box((x-98,y,20),(6,291,8),BARK)
        self.lamp(x-66,y-112,84,.72)
        lamps.append((x-99,y-101,136,18,255))
        if not goods: return
        for i in range(3):
            cy=y+(i-1)*77+21
            self.box((x-58,cy,91),(78,68,13),OAK)
            for j in range(5):
                if hue==BLUE:
                    self.spar((x-96,cy+12*j-24,99),(x-36,cy+12*j-24,101),6,FISH,2,6)
                else:
                    for k in range(3):
                        px,py=x-85+k*24,cy+j*12-22
                        self.spar((px,py,96),(px,py,111),8,[RED,BRASS,SAGE][i],5,5)

    def home(self,x,y,w,floors,color,name='',trim=GREEN,roof=True,door=None):
        h=303
        top=h*floors
        depth=min(w,630)
        self.box((x+depth/2,y,top/2),(depth,w,top),color)
        self.box((x+depth/2,y,19),(depth+26,w+9,38),STONE)
        self.box((x-5,y,top),(33,w+27,14),IVORY)
        if roof: self.gable(x,y,top,w,depth,w*.354,color,.4)
        else:
            for edge in [x-30,x+depth+20]:
                self.sheet([(edge,y-w/2-8,top),(edge,y+w/2+8,top),(x+depth/2,y+w/2+8,top+227),
                            (x+depth/2,y-w/2-8,top+227)],Z,SLATE,self.rand.random())
            for j in [-1,1]:
                edge=y+j*w/2
                self.face([(x,edge,top),(x+depth,edge,top),(x+depth/2,edge,top+227)],
                          [(0,0),(depth,0),(depth/2,227)],(depth,227),color,.3,(0,j,0))
                self.box((x+58,y+j*w*.284,top+54),(122,133,112),WOOD)
                self.gable(x-12,y+j*w*.284,top+109,141,132,57,WOOD,.22)
                self.window(x-12,y+j*w*.284,top+25,63,71)
        self.chimney(x+depth*.66,y-w*.232,top,70,w*.32+112)
        smoke.panel(x+depth*.66,y-w*.232+126,top+w*.32+106,489,512,SKY)
        for s in (-1,1):
            self.box((x-5,y+s*(w/2-12),top/2),(15,20,top),IVORY)
            self.spar((x-17,y+s*(w/2-33),27),(x-17,y+s*(w/2-33),top),4,IRON,n=5)
        for i in range(floors):
            self.box((x-3,y,h*(i+1)-8),(17,w+4,9),IVORY if i else trim)
            count=2 if w>890 else 1
            for j in range(-count,count+1):
                cy=y+j*w/(count*2+1)*.94
                if not j and not i:
                    self.entrance(x-18,cy,5,w,282,True,door=door)
                    continue
                win=90 if count==1 else 83
                self.window(x-2,cy,h*i+67,win,148,i<=1,lit=self.rand.uniform(.10,.91))
                self.box((x-12,cy,h*i+141),(10,win+4,5),IVORY)
                self.box((x-18,cy,h*i+60),(24,win+14,7),STONE)
        if name and floors>=2 and len(name)%2:
            # Painted bracket, a gilded trade token and the chain below it.
            dy=y+w*.30
            self.spar((x-2,dy,301),(x-148,dy,301),4,IRON)
            self.spar((x-6,dy,347),(x-110,dy,301),3,IRON)
            self.spar((x-133,dy,300),(x-133,dy,270),2,IRON)
            self.spar((x-129,dy,229),(x-138,dy,229),44,GOLD,n=14)
            self.spar((x-138,dy,229),(x-139,dy,229),39,trim,n=14)
            if name=='SAILMAKER':
                self.face([(x-140,dy-21,217),(x-140,dy+16,217),(x-140,dy-16,255)],[(0,0),(37,0),(5,38)],(37,38),PAPER,.66,FRONT)
                self.panel(x-141,dy,210,48,4,BRASS)
            elif name=='FISH MARKET':
                self.spar((x-141,dy-17,229),(x-141,dy+18,231),12,PAPER,3,n=7)
                self.spar((x-141,dy+17,231),(x-141,dy+26,230),2,PAPER,10,n=7)
            else:
                self.panel(x-141,dy,216,23,26,PAPER if name=='PRINTING OFFICE' else BRASS)
                self.panel(x-142,dy,244,13,5,BRASS)
                for dz in [221,228,235]: self.panel(x-143,dy,dz,17,2,trim)
        if name:
            self.sign(x-55,y,264,name,3.42,trim)
            self.fixture(x-50,y-128,173,17)
        else:
            self.lamp(x-28,y+82,164,.72)
        if roof: self.window(x-2,y,top+36,58,89)

    def tree(self,x,y,s=1):
        def p(a,b,c): return (x+a*s,y+b*s,c*s)
        self.spar(p(0,0,0),p(3,0,329),27*s,BARK,15*s,n=8)
        for i in range(11):
            t=i*2.38
            r=self.rand.uniform(68,177)
            a,b,c=r*cos(t),r*sin(t),self.rand.uniform(330,492)
            mid=(a*.68,b*.56,c-91)
            self.spar(p(2,0,c-192),p(*mid),9*s,BARK,6*s,n=6)
            self.spar(p(*mid),p(a,b,c),6*s,BARK,2*s,n=5)
            for j in range(10):
                ox=a+self.rand.uniform(-76,76)
                oy=b+self.rand.uniform(-68,68)
                z=c+self.rand.uniform(-60,92)
                w=self.rand.uniform(113,210)
                if j%3==0: self.spar(p(a,b,c),p(ox,oy,z),3*s,BARK,1*s,n=4)
                t=self.rand.uniform(-.85,.85)
                tips=[p(ox+u*sin(t)+.21*v,oy+u*cos(t),z+v) for u,v in
                     [(-w*.5,-w*.39),(w*.5,-w*.39),(w*.5,w*.39),(-w*.5,w*.39)]]
                leaves.sheet(tips,FRONT,LEAF,self.rand.uniform(.16,1.))
        for i in range(53):
            t=self.rand.random()*pi*2
            r=self.rand.uniform(27,218)*s
            px,py=x+r*cos(t),y+r*sin(t)
            k=self.rand.choice([SAGE,BARK,LEAF,BRASS])
            self.sheet([(px-5,py,1),(px,py-3,1),(px+6,py+1,1),(px+1,py+4,1)],Z,k)

    def press(self,x,y):
        self.box((x,y,72),(99,210,20),OAK)
        for dy in (-80,80):
            self.box((x,y+dy,121),(22,22,242),OAK)
        self.box((x,y,221),(31,201,30),OAK)
        self.spar((x,y,115),(x,y,272),15,IRON,n=10)
        self.box((x,y,120),(85,121,30),OAK)
        self.box((x,y,86),(83,115,5),PAPER)
        self.spar((x,y,166),(x-41,y+118,167),6,BARK)


    def tower(self,x,y,door=(D_ARCHED,C_BLACK)):
        for z,hi,w,finish in [(0,675,319,BRICK),(668,31,368,STONE),(699,246,282,BRICK),(945,17,311,IVORY),
                              (962,198,236,IVORY),(1160,16,254,GOLD),(1176,95,173,GREEN)]:
            self.box((x,y,z+hi*.5),(w,w,hi),finish)
        for i in [-1,0,1]:
            self.panel(x-143,y+i*73,729,47,163,IRON)
            for j in range(11):
                self.box((x-148,y+i*73,738+j*14),(12,49,8),OAK)
            self.window(x-120,y+i*64,986,36,129,lit=.31)
        self.spar((x,y,1271),(x,y,1688),106,IVORY,4,8)
        self.spar((x,y,1688),(x,y,1760),4,GOLD,2)
        self.box((x,y+24,1732),(9,52,19),GOLD)
        self.entrance(x-173,y,5,620,292,False,door=door)
        self.window(x-161,y,355,81,192,True,.91)

    def board(self,x,y):
        for dy in [-99,99]:
            self.box((x,y+dy,104),(15,15,208),OAK)
            self.box((x,y+dy,16),(24,24,32),IRON)
        self.box((x,y,131),(17,217,118),GREEN)
        self.box((x,y,184),(41,229,10),OAK)
        self.sign(x-9,y,209,'NOTICES',3.1)
        for i in range(4):
            cy=y-76+i*51
            z=88+self.rand.random()*20
            self.panel(x-11,cy,z,43,68,PAPER)
            for j in range(6):
                self.panel(x-12,cy,z+59-j*6,self.rand.uniform(21,37),3 if not j else 1.5,IRON)
            self.spar((x-13,cy,z+11),(x-16,cy,z+11),6,BRICK)
        self.lamp(x,y-98,190,.69)
        lamps.append((x-64,y-42,187,8,249))

def harbour():
    m=Ward(1732)
    # The public wharf, the chandlery, an empty lighter's landing and the sail loft.
    m.board(149,-416)
    m.stall(228,1492,RED,False)
    m.stall(238,-1812,BLUE)
    for cy in [-3380,-2310,-1270,1990,3120,4190]: m.fixture(156,cy)
    for cy in [-3900,-2780,-1505,1780,2730,3860]:
        m.cask(145,cy)
        m.crate(131,cy+100)
        m.cask(114,cy+185,0,25)
    for x,y in [(0,-4194),(8,4211)]:
        m.crate(x,y,0,93)
        # Stack the second load to leave a handcart-width route into town.
        m.crate(x,y,93)
        m.cask(x+102,y)
    m.home(251,-3580,1010,2,WOOD,'CHANDLERY',BLUE,door=(D_GEORGIAN_W,C_NAVY))
    m.home(256,3654,1020,2,BRICK,'SAILMAKER',GREEN,door=(D_BRACED_W,C_NATIVE))
    m.box((565,-3580,-81),(684,1113,155),OAK)
    m.box((565,3654,-81),(684,1113,155),OAK)
    for cy in [-4070,-3090,3175,4119]:
        m.spar((234,cy,-167),(234,cy,29),20,OAK,n=9)
    # A working hoist, including hanging block and haul rope.
    m.spar((214,2590,0),(214,2590,489),14,OAK,n=8)
    m.spar((214,2480,367),(214,2198,367),11,OAK,n=5)
    m.spar((214,2590,363),(214,2440,367),13,OAK,n=5)
    m.spar((214,2590,183),(214,2408,367),10,OAK)
    m.line((214,2590,480),(214,2200,372),3,4,IRON)
    for dy in [-7,7]: m.line((214,2220+dy,367),(214,2220+dy,132),2.1,0,BARK)
    m.spar((202,2220,131),(226,2220,131),14,GOLD,n=12)
    m.crate(192,2220,0,104)
    m.spar((202,2220,131),(191,2220,103),3,IRON)
    return m

def street():
    m=Ward(1649)
    m.box((2320,11450,-124),(7160,14140,245),STONE)
    for j in range(14):
        y=4380+1030*j
        m.sheet([(-1200,y,0),(-1200,y+1030,0),(2410,y+1030,0),(2410,y,0)],Z,PAVING,.16)
        for xx in [-631,311]:
            m.box((xx,y+515,1),(29,1030,4),STONE)
    # Retaining stones, pedestrian rail and intermittent fruit trees along the near side.
    for j in range(50):
        y=4390+249*j
        m.box((-640,y,28),(37,37,56),STONE)
        m.spar((-640,y,45),(-640,y+249,45),4,IRON,n=5)
    for j in range(12):
        m.spar((435+j*195,4374,-179),(435+j*195,4374,29),17,OAK)
    return m

def market():
    m=Ward(1721)
    m.home(545,4850,797,3,BRICK,'FISH MARKET',BLUE,False,door=(D_BRACED_W,C_SLATE))
    m.home(480,5615,645,2,WOOD,'BAKER',RED,door=(D_GLAZED,C_OXBLOOD))
    m.home(891,6584,1171,2,BRICK,'THE CROWN AND ANCHOR',GREEN,False,door=(D_TAVERN_W,C_NATIVE))
    m.home(546,7656,817,3,BRICK,'DRY GOODS',BLUE,door=(D_GLAZED,C_NAVY))
    m.home(1019,8599,832,2,WOOD,'SILVER',SAGE,door=(D_HERO_WALNUT,C_NATIVE))
    m.stall(156,4702,BLUE)
    m.stall(267,5376,RED)
    m.stall(448,6109,SAGE)
    m.stall(499,7028,BLUE)
    m.cart(-465,5847,False)
    m.fixture(257,5002)
    m.fixture(624,6423)
    m.fixture(298,7324)
    m.fixture(-490,4650)
    m.fixture(-503,7085)
    for i in range(5):
        m.cask(682,6759+i*78,0,33)
    for i in range(4):
        m.crate(340,7817+i*83)
    m.tree(735,8094,.92)
    m.tree(702,5987,.77)
    return m

def square():
    from boston_mesh import state_house
    m=Ward(1775)
    # Reuse the silhouette visible from the water, at the scale of the player.
    hall=Ward(1774)
    state_house(hall,0,0)
    hall.sign(-23,0,158,'TOWN HOUSE',2.42)
    for p in hall.pts:
        p.x=p.x*2.38+1330
        p.y=p.y*2.38+9610
        p.z=(p.z-8)*2.38
    for p in hall.uv+hall.dims: p.x*=2.38; p.y*=2.38
    for a in ('pts','normals','uv','dims','info','tri'): setattr(m,a,getattr(hall,a))
    for side in [-1,1]:
        m.fixture(1150,9610+side*177,0,35)
        m.fixture(309,9610+side*686)
        m.tree(748,9610+side*646,.84)
        for k in range(9):
            m.box((1110-k*57,9610+side*(210+k*22),2),(62,42,7),STONE)
        for k in range(4):
            y=9610+side*(367+k*66)
            m.spar((383,y,0),(383,y,66),8,IRON,n=8)
            if k: m.line((383,y,65),(383,y-side*66,65),2,14,IRON)
        for k in range(3):
            m.box((1084,9610+side*(312+74*k),28),(57,63,56),STONE)
    # A drinking well in the square, with windlass, trough and bucket.
    x,y=28,9620
    for z,r,k in [(6,128,STONE),(18,112,STONE),(39,87,STONE),(58,91,IVORY),(60,72,IRON)]:
        m.spar((x,y,z-14),(x,y,z+5),r,k,n=15)
    for side in (-1,1):
        m.box((x,y+side*79,122),(12,12,150),OAK)
        m.sheet([(x-74,y+side*113,173),(x+74,y+side*113,173),(x+74,y,233),(x-74,y,233)],Z,SLATE)
    m.spar((x,y-103,142),(x,y+118,142),11,OAK,n=9)
    m.spar((x,y,66),(x,y,142),2,BARK)
    m.cask(x-62,y-105,0,19)
    m.fixture(-475,8490)
    m.fixture(-475,10891)
    m.board(773,10577)
    m.home(935,10772,892,3,BRICK,'PRINTING OFFICE',RED,False,door=(D_GLAZED_W,C_OXBLOOD))
    m.press(665,11031)
    m.cask(579,11301)
    m.crate(590,11459)
    m.cask(481,11770)
    m.home(617,11634,666,2,WOOD,'BINDERY',GREEN,door=(D_HERO_OCHRE,C_NATIVE))
    m.cart(-429,11543)
    return m

def common():
    m=Ward(1690)
    m.home(509,12480,891,3,BRICK,'APOTHECARY',SAGE,False,door=(D_GLAZED,C_GREEN))
    m.home(1115,13747,1390,2,BRICK,'',GREEN,False,door=(D_GEORGIAN_W,C_OXBLOOD))
    m.tower(947,13747,door=(D_ARCHED,C_BLACK))
    for y in (12962,13315,14190,14563): m.tree(511,y,.84+m.rand.random()*.24)
    m.fixture(510,13550)
    m.fixture(510,13944)
    m.fixture(284,12051)
    m.fixture(-519,13241)
    m.fixture(-518,15067)
    m.home(583,15109,916,2,WOOD,'COACH OFFICE',RED,door=(D_GEORGIAN,C_OXBLOOD))
    m.cart(115,15420)
    m.home(654,16183,1114,2,BRICK,'LIVERY',GREEN,False,door=(D_ARCHED_W,C_OAK))
    m.fixture(348,14819)
    m.fixture(385,15982)
    for cy in (14681,15799,16256):
        m.cask(412,cy)
        m.crate(427,cy+85)
    m.cart(-418,16496)
    for j in range(9):
        m.box((-505+j*133,16515,37),(14,14,74),OAK)
        m.spar((-505+j*133,16515,56),(-372+j*133,16515,56),6,IRON)
    for y,res_door in [(17182,(D_HERO_SLATE,C_NATIVE)),(17777,(D_HERO_OCHRE,C_NATIVE)),(18376,(D_HERO_OAK,C_NATIVE))]:
        m.home(690,y,565,2,WOOD,door=res_door)
    return m

def hillside():
    m=Ward(1735)
    for x,z in [(1940,0),(2880,125),(3870,258)]:
        y=4321
        while y<18700:
            w=m.rand.randint(481,799)
            m.store(x+m.rand.randrange(144),y+w/2,z,w,m.rand.randint(171,221),
                    m.rand.choice([2,3,3,4]),m.rand.choice([WOOD,BRICK,BRICK]))
            y+=w+m.rand.randint(43,127)
        if z: m.box((x+474,11553,z/2-8),(1081,14600,z+12),STONE)
    m.tower(3020,6550,door=(D_ARCHED_W,C_GREEN))
    m.tower(3717,12340,door=(D_ARCHED_W,C_WALNUT))
    return m

