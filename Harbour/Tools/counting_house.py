"""Counting house facing the pier. All measurements are in cm."""
from math import sin,cos,pi
from boston_mesh import Wharf,BRICK,STONE,IRON,IVORY,GOLD,GREEN,OAK,FRONT,SLATE,DOOR,D_CIVIC,C_BLACK,door_code,lights
from timber_mesh import Z

X0,Y0=194,824
# From left to right on each floor. Openings line up with the room sets.
openings=[(Y0+j,68,76,142) for j in (-289,-174,174,289)]
openings.extend((Y0+j,283,75,133) for j in (-289,-174,-56,56,174,289))

def shell(m):
    # Cut openings from the brick instead of masking or overpainting the wall.
    # Keep a single UV origin across all the cut edges, including the piers.
    seed=m.rand.random()
    def wall(l,r,b,t):
        uv=[(l,b),(r,b),(r,t),(l,t)]
        m.face([(X0,Y0-372+u,v) for u,v in uv],uv,(744,456),BRICK,seed,FRONT)
    wall(0,744,0,68)
    wall(0,744,210,283)
    wall(0,744,416,456)
    for row in [openings[:4],openings[4:]]:
        start=0
        for cy,z,w,h in row:
            u=cy-Y0+372
            wall(start,u-w/2,z,z+h)
            start=u+w/2
        wall(start,744,z,z+h)
    for side in (-1,1):
        m.box((412,Y0+side*368,228),(436,8,456),BRICK)
    m.box((622,Y0,228),(16,722,456),BRICK)
    m.box((412,Y0,237),(430,730,13),OAK)
    m.box((412,Y0,456),(445,748,15),SLATE)

def sash(m,x,y,z,w,h):
    # The sash stops are proud of the brick, and the inner meeting rail is recessed.
    m.box((x-5,y,z-4),(23,w+15,8),IVORY)
    m.box((x-3,y,z+h+6),(16,w+13,11),STONE)
    m.box((x-8,y,z+h+11),(19,w+19,4),IVORY)
    for s in (-1,1):
        m.box((x-1,y+s*(w/2+1),z+h/2),(15,5,h+5),IVORY)
        m.box((x+3,y+s*w/6,z+h/2),(4,1.85,h),IVORY)
    for i in range(5):
        m.box((x+2,y,z+i*h/4),(6,w,4.5 if i==2 else 2.1),IVORY)

def portico(m,with_pediment=True):
    y=Y0
    m.box((185,y,108),(23,152,194),STONE)
    m.box((171,y,102),(6,120,185),IRON)
    m.panel(165.5,y,16,116,176,DOOR,door_code(D_CIVIC,C_BLACK))
    for side in (-1,1):
        m.box((164,y+side*69,109),(17,16,205),IVORY)
        for a in (22,193):
            m.box((161,y+side*69,a),(25,24,16),IVORY)
        m.spar((X0,y+side*102,186),(156,y+side*102,186),4,IRON)
        m.lamp(156,y+side*102,136)
    m.box((131,y,5),(97,188,10),STONE)
    m.box((145,y,14),(70,173,8),STONE)
    # Fanlight, arch stones and a small Echor sunburst on the keystone.
    m.box((157,y,196),(41,164,8),IVORY)
    def polar(i,r,x):
        t=i*pi/18
        return (x,y+cos(t)*r,200+sin(t)*r*.69)
    for i in range(18):
        m.face([(154,y,200),polar(i,54,154),polar(i+1,54,154)],[(0,0),(30,0),(30,30)],(30,30),IRON,.52,FRONT)
        m.sheet([polar(i,55,151),polar(i+1,55,151),polar(i+1,72,151),polar(i,72,151)],FRONT,IVORY)
    for i in range(0,19,3):
        m.spar((150,y,200),polar(i,55,150),1.65,GOLD,n=5)
    if with_pediment:
        for s in (-1,1):
            m.spar((136,y+s*97,219),(136,y+s*19,261),7,IVORY,n=6)
    m.spar((163,y,528),(151,y,528),21,GREEN,n=16)
    for i in range(8):
        t=i*pi/4
        m.spar((147,y,528),(147,y+17*cos(t),528+17*sin(t)),3,GOLD,.45,n=4)

def customs_board(m,with_sign=True):
    if with_sign:
        # Raised brass lettering on a painted sign, legible at the exploration distance.
        y,z=Y0,253
        m.box((132,y,z),(9,219,41),OAK)
        m.box((126,y,z),(6,212,36),GREEN)
        for s in (-1,1):
            m.box((122,y,z+s*17),(3,212,2),GOLD)
            m.box((122,y+s*105,z),(3,2,35),GOLD)
            m.spar((121,y+s*95,z),(118,y+s*95,z),3,GOLD,n=6)
        glyphs={
            'C':[[(8,6),(8,10),(3,12),(-4,12),(-8,8),(-8,-8),(-4,-12),(4,-12),(8,-8)]],
            'U':[[(-8,12),(-8,-8),(-4,-12),(4,-12),(8,-8),(8,12)],[(-11,12),(-5,12)],[(5,12),(11,12)]],
            'S':[[(7,8),(4,12),(-5,12),(-8,8),(-8,4),(-4,1),(5,-2),(8,-6),(8,-9),(4,-12),(-5,-12),(-8,-8)]],
            'T':[[(-8,8),(-8,12),(8,12),(8,8)],[(0,12),(0,-12)],[(-5,-12),(5,-12)]],
            'O':[[(-4,12),(-8,8),(-8,-8),(-4,-12),(4,-12),(8,-8),(8,8),(4,12),(-4,12)]],
            'M':[[(-9,-12),(-9,12),(0,-5),(9,12),(9,-12)],[(-11,-12),(-6,-12)],[(6,-12),(11,-12)]]}
        for i,char in enumerate('CUSTOMS'):
            cy=y+(i-3)*25
            for stroke in glyphs[char]:
                for (a,b),(c,d) in zip(stroke,stroke[1:]):
                    m.spar((120,cy+a,z+b),(120,cy+c,z+d),1.95,GOLD,n=5)
    # Crown seal on a posted order, mounted to the left of the queue.
    cy=523
    for s in (-1,1):
        m.box((110,cy+s*29,57),(7,7,114),OAK)
        m.box((121,cy+s*29,3),(49,12,6),IRON)
    m.box((105,cy,85),(8,76,78),OAK)
    m.box((104,cy,126),(21,85,7),GREEN)
    m.panel(99,cy,54,58,64,IVORY)
    for j,w in enumerate((37,43,0,42,39,44,29)):
        if w:
            m.panel(98,cy,110-j*6,w,2.6 if j==0 else 1.35,IRON)
    m.spar((99,cy,65),(96,cy,65),6,BRICK,n=9)


def office(with_sign=True):
    lights.clear()
    m=Wharf(320)
    shell(m)
    m.box((409,Y0,-64),(456,764,128),STONE)
    m.box((410,Y0,14),(451,751,28),STONE)
    for cy in (Y0-356,Y0+356):
        for xx in (238,590):
            m.spar((xx,cy,-211),(xx,cy,-65),21,OAK)
    for y,z,w,h in openings:
        sash(m,X0,y,z,w,h)
    # Dressed stone pilasters, belt course and roof balustrade.
    for j in [-352,-116,116,352]:
        y=Y0+j
        m.box((186,y,234),(19,23,426),STONE)
        for z,d,w,h in [(32,28,34,20),(49,25,28,9),(428,29,32,12),(441,39,43,10),(504,36,34,62),(536,42,40,9)]:
            m.box((183,y,z),(d,w,h),IVORY)
    for z,d,h,k in [(236,22,10,STONE),(242,26,5,IVORY),(448,37,10,IVORY),
                    (463,32,21,STONE),(477,47,10,IVORY),(484,42,5,OAK),(532,30,10,IVORY)]:
        m.box((184,Y0,z),(d,749,h),k)
    for centre in (-234,0,234):
        for j in range(-4,5):
            y=Y0+centre+22*j
            for z,h,r1,r2 in [(486,9,8,7),(495,10,7,4),(505,14,4,7),(519,9,7,9)]:
                m.spar((185,y,z),(185,y,z+h),r1,IVORY,r2,n=6)
    for side in (-1,1):
        m.box((409,Y0+side*366,468),(455,19,28),STONE)
        m.chimney(426,Y0+side*278,454,54,155 if side<0 else 127)
        for j in [-1,1]:
            m.spar((426,Y0+side*278+17*j,604 if side<0 else 576),
                   (426,Y0+side*278+17*j,638 if side<0 else 610),11,BRICK,9,n=8)
    portico(m,with_pediment=with_sign)
    customs_board(m,with_sign=with_sign)
    return m

# The furnishings occupy two shallow sets behind the openings. Cull unseen
# detail by keeping a set close to each window, with space between the sets.
PLASTER,WALNUT,BINDING,LEAF,INK,BRASS,LINEN,VELVET,WAX,FLAME,CHART,BOTTLE=range(12)
class Rooms(Wharf):
    def face(self,points,coords,dims,kind,seed,out):
        # Local Y=0 is the sightline through the centre of this sash. Keep
        # verticals and desk surfaces level in world space.
        y,z,w,h=openings[self.index]
        points=[(X0+d,y+u+d*y/(2940+X0),z+v) for d,u,v in points]
        super().face(points,coords,dims,kind,2*self.index+seed,out)

    def cloth(self,side,width,kind,tied):
        # Pleated fabric, drawn back to a braided cord part way down.
        n=20
        h=openings[self.index][3]
        def point(u,v):
            tie=1.-.64*(1.-abs(v-.36)/.64)**2 if tied else 1.
            folds=sin(8*pi*u+v*.56)
            hem=2.*cos(8*pi*u)+3.*sin(pi*u)
            return (16+folds*2.6+v*3.,side*(47.-u*width*tie),-12.+(h+6)*v+hem*(1.-v))
        for i in range(n):
            for j in range(8):
                uv=[(a/n,b/8) for a,b in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]]
                self.sheet([point(u,v) for u,v in uv],FRONT,kind,.5,256,256,[(u*256,v*256) for u,v in uv])
        if tied:
            for dz in (0,2):
                self.spar((11,side*44,h*.36-9+dz),(11,side*(45-.36*width),h*.36-8+dz),1,BRASS,n=4)

    def library(self):
        for z in (42,84,126):
            self.box((78,0,z),(25,113,4),WALNUT)
            y=-48
            while y<44:
                w=self.rand.uniform(5,11)
                ht=self.rand.uniform(21,36)
                self.box((78,y+w/2,z+2+ht/2),(20,w-.8,ht),BINDING)
                for top in (z+6,z+ht-4):
                    self.box((67,y+w/2,top),(2,w-.8,1.4),BRASS)
                y+=w

    def candle(self,x,y,z):
        # Turned brass foot, wax and a small flame.
        for base,height,r,t,k in [(0,3,6,4,BRASS),(3,8,1.6,1.2,BRASS),(11,3,1.8,4.5,BRASS),
                                  (14,13,2.5,2.,WAX),(27,3,.7,.6,INK),(29,3,1,2.6,FLAME),
                                  (32,8,2.6,.38,FLAME)]:
            self.spar((x,y,z+base),(x,y,z+base+height),r,k,t,n=8)

    def arrange(self,i):
        self.index=i
        # Plaster, wainscot and the two window reveals.
        self.panel(101,0,-62,119,218,PLASTER)
        self.box((98,0,-14),(4,120,98),WALNUT)
        for side in (-1,1):
            self.box((57,side*58,48),(109,4,220),WALNUT)
        self.box((48,0,25),(49,102,6),WALNUT)
        for side in (-1,1):
            self.box((44,side*39,1),(8,8,47),WALNUT)
        if i in (0,3,5):
            self.library()
        elif i in (1,7,9):
            self.panel(97,2,57,81,62,WALNUT)
            self.panel(96,2,60,75,56,CHART)
            for s in [-1,1]:
                self.box((94,2+s*38,88),(4,2,59),BRASS)
                self.box((94,2,88+s*29),(4,77,2),BRASS)
        else:
            self.box((94,0,94),(10,112,6),WALNUT)
        sign=1 if i%2 else -1
        if i in (0,3,7):
            for j in range(3):
                y=-sign*(3+j*13)
                ht=15+6*j
                self.spar((29,y,28),(29,y,28+ht),6,BOTTLE,5)
                self.spar((29,y,28+ht),(29,y,32+ht),5,BOTTLE,2)
                self.spar((29,y,32+ht),(29,y,40+ht),2,BOTTLE)
        else:
            for j in range(3):
                y=-sign*(14+j*3)
                self.box((39,y,31+7*j),(29,32,7),BINDING)
                self.box((24,y,31+7*j),(1.1,29,4),LEAF)
        if i not in (2,3,4,6,8):
            pad=13 if i<4 else 9
            self.box((38,sign*23,28+pad/2),(16,16,pad),WALNUT)
            self.box((38,sign*23,28+pad),(19,19,1.7),BRASS)
            self.candle(38,sign*23,28+pad)
        # A different balance of open views, tied drapes and closed linen.
        if i in (2,4,6,9):
            self.cloth(-1,57 if i==6 else 42 if i==9 else 28,LINEN,False)
            self.cloth(1,48 if i==6 else 21,LINEN,False)
        elif i==5:
            self.cloth(-1,48,VELVET,True)
        elif i in (0,1,7):
            for side in (-1,1):
                self.cloth(side,33 if side==sign else 41,VELVET if i in (0,7) else LINEN,True)

def rooms():
    m=Rooms(1752)
    for i in range(len(openings)):
        m.arrange(i)
    return m

def panes():
    m=Wharf(325)
    for i,(y,z,w,h) in enumerate(openings):
        m.panel(X0+6,y,z,w,h,0,i)
    return m
