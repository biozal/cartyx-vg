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
import signs

PAVING,LINEN,RED,BLUE,SAGE,LEAF,BRASS,PAPER,BARK,FISH=range(12,22)
lamps=[]
leaves=Wharf(1811)
smoke=Wharf(1895)

class Ward(Wharf):
    def shop_sign(self,x,y,w,name):
        # Bespoke 1600s-1700s Colonial Boston signage: varied silhouettes, mountings,
        # painted trade emblems, and period typography instead of uniform fascia boards.
        if name=='CHANDLERY':
            signs.mount_hanging_iron(self,x,y+285,310,x-86,242,134,116,'chandlery',yaw_deg=4.0)
        elif name=='SAILMAKER':
            signs.mount_hanging_yardarm(self,x,y+285,312,x-86,242,136,118,'sailmaker',yaw_deg=-4.0)
        elif name=='FISH MARKET':
            signs.mount_hanging_iron(self,x,y+245,312,x-88,244,138,120,'fish_market',yaw_deg=5.0)
        elif name=='BAKER':
            signs.mount_lintel(self,x-40,y,280,136,102,'baker',core_h_frac=0.52,core_w_frac=0.72)
        elif name=='THE CROWN AND ANCHOR':
            signs.mount_hanging_iron(self,x,y+280,324,x-94,248,156,136,'crown_anchor_hang',yaw_deg=-5.0,ornate=True,core_w=0.52,core_h=0.56)
            signs.mount_lintel(self,x-44,y,274,166,94,'crown_anchor_lintel',core_h_frac=0.38,core_w_frac=0.80,corbels=False)
        elif name=='DRY GOODS':
            signs.mount_lintel(self,x-44,y,274,164,98,'dry_goods_lintel',core_h_frac=0.46,core_w_frac=0.78)
            signs.mount_hanging_iron(self,x,y+240,292,x-86,238,98,86,'dry_goods_medallion',yaw_deg=6.0,core_w=0.40,core_h=0.50,chain_span=0.18)
        elif name=='SILVER':
            signs.mount_hanging_iron(self,x,y-170,302,x-82,238,124,108,'silver',yaw_deg=5.0,ornate=True,core_w=0.40,core_h=0.50,chain_span=0.18)
        elif name=='PRINTING OFFICE':
            signs.mount_hanging_iron(self,x,y+220,340,x-86,270,144,124,'printing_hang',yaw_deg=-4.0,ornate=True,core_w=0.56,core_h=0.54)
        elif name=='BINDERY':
            signs.mount_wall_plaque(self,x-20,y+156,258,122,106,'bindery')
        elif name=='APOTHECARY':
            signs.mount_hanging_iron(self,x,y-225,308,x-88,242,130,116,'apothecary',yaw_deg=5.0,ornate=True,core_w=0.44,core_h=0.46,chain_span=0.22)
        elif name=='COACH OFFICE':
            signs.mount_lintel(self,x-42,y,282,190,106,'coach_office',core_h_frac=0.48,core_w_frac=0.80)
        elif name=='LIVERY':
            signs.mount_hanging_iron(self,x,y-215,312,x-90,244,138,118,'livery',yaw_deg=4.0,core_w=0.58,core_h=0.50)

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

    def side_window(self,x,y,z,w,h,side,detail=False,lit=None):
        """Authentic 1840s sash window on a Left (side=-1) or Right (side=+1) building side wall."""
        seed=self.rand.random() if lit is None else lit
        ny=float(side)
        def spanel(dy,pw,ph,k,s=None):
            py=y+ny*dy
            pts=[(x+i*pw*.5,py,z+ph*j) for i,j in [(-1,0),(1,0),(1,1),(-1,1)]]
            if side<0: pts=[pts[1],pts[0],pts[3],pts[2]]
            self.sheet(pts,(0.0,ny,0.0),k,s)
        spanel(1.0,w+8,h+7,IRON)
        spanel(2.0,w+4,h+3,IVORY)
        spanel(3.0,w,h,GLASS,seed)
        self.box((x,y+ny*6.0,z+h*.5),(w+4,8,5),IVORY)
        self.box((x,y+ny*7.0,z-3.0),(w+14,18,7),STONE)
        if detail:
            self.box((x,y+ny*8.0,z+h+5.0),(w+16,20,10),STONE)
            for s in (-1,1):
                self.box((x+s*(w*.5+2),y+ny*4.0,z+h*.5),(4,5,h+4),IVORY)
                sx=x+s*(w*.73+6)
                self.box((sx,y+ny*6.0,z+h*.5),(w*.44,10,h+2),GREEN)

    def home(self,x,y,w,floors,color,name='',trim=GREEN,roof=True,door=None,side_windows=(True,True)):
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
        # Exposed Left (-Y) & Right (+Y) street/alley-facing side walls get real sash windows (zero blank brick gables!)
        for side_i, side_dir in ((0, -1), (1, 1)):
            if not side_windows[side_i]:
                continue
            sy = y + side_dir * (w * 0.5)
            for i in range(floors):
                for frac in (0.28, 0.72):
                    self.side_window(x + depth * frac, sy, h * i + 67, 86, 148, side_dir, i <= 1,
                                     lit=self.rand.uniform(.10, .91))
            if not roof:
                self.side_window(x + depth * 0.5, sy, top + 52, 66, 86, side_dir, False,
                                 lit=self.rand.uniform(.10, .91))
        if name:
            self.shop_sign(x,y,w,name)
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
    def shrub(self,x,y,r=52,h=68):
        # Colonial boxwood shrub / low churchyard hedge cluster matching Ward.tree foliage.
        self.spar((x,y,0),(x,y,h*.42),r*.22,BARK,r*.14,n=6)
        for i in range(14):
            a=i*2.399
            dist=r*self.rand.uniform(.18,.78)
            ox=x+dist*cos(a)
            oy=y+dist*sin(a)
            oz=h*self.rand.uniform(.35,.88)
            w=r*self.rand.uniform(.95,1.55)
            t=self.rand.uniform(-.8,.8)
            tips=[(ox+u*sin(t)+.18*v,oy+u*cos(t),oz+v) for u,v in
                  [(-w*.5,-w*.36),(w*.5,-w*.36),(w*.5,w*.36),(-w*.5,w*.36)]]
            leaves.sheet(tips,FRONT,LEAF,self.rand.uniform(.18,.88))
        # Dark woody/leafy core so shrubs read solidly from every angle
        self.spar((x,y,6),(x,y,h*.62),r*.58,GREEN,r*.42,n=8)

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
        signs.mount_notice_header(self,x-16,y,207,156,80,'notices')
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
    for p in hall.pts:
        p.x=p.x*2.38+1330
        p.y=p.y*2.38+9610
        p.z=(p.z-8)*2.38
    for p in hall.uv+hall.dims: p.x*=2.38; p.y*=2.38
    for a in ('pts','normals','uv','dims','info','tri'): setattr(m,a,getattr(hall,a))
    signs.mount_stone_tablet(m,1172,9610,430,224,80,'town_house')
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
    # Spacious Boston Churchyard surrounding the Klosters Church (Y = 12960..14534, X = 560..3220):
    # Lush lawn, flagstone path, low stone & wrought-iron perimeter fence with open gate,
    # boxwood shrubs/hedges, trees on left/right/back, and warm churchyard lanterns.
    # 1. Raised churchyard turf & stone sidewalk curb
    m.box((1890,13747,3),(2660,1580,8),GREEN)
    for dy in range(-720,721,180):
        for dx in range(680,3100,260):
            if abs(dy)<140 and dx<940: continue
            m.box((dx+m.rand.uniform(-35,35),13747+dy+m.rand.uniform(-35,35),7.2),(140,110,1.5),SAGE if (dx+dy)%3==0 else GREEN)
    # 2. Flagstone walkway from the street through the open gate right up to the church portal
    for ix in range(7):
        px=540+ix*64
        for jy in (-72,0,72):
            m.box((px+m.rand.uniform(-3,3),13747+jy+m.rand.uniform(-3,3),8.5),(58,66,4),STONE)
    # 3. Low stone plinth & wrought-iron perimeter fence along the street (open gate at Y = 13610..13884)
    for seg_y,seg_w in [(13290,640),(14204,640)]:
        m.box((570,seg_y,22),(30,seg_w,44),STONE)
        m.box((570,seg_y,47),(36,seg_w+6,7),STONE)
        m.spar((570,seg_y-seg_w*.5,98),(570,seg_y+seg_w*.5,98),4,IRON,n=6)
        m.spar((570,seg_y-seg_w*.5,56),(570,seg_y+seg_w*.5,56),3,IRON,n=6)
        n_bars=int(seg_w//26)
        for b in range(n_bars+1):
            by=seg_y-seg_w*.5+b*(seg_w/n_bars)
            m.spar((570,by,48),(570,by,108),2.5,IRON,1.2,n=4)
    # Stone gate piers & churchyard side/rear garden walls
    for gy in (12970,13608,13886,14524):
        m.box((570,gy,62),(46,46,124),STONE)
        m.box((570,gy,128),(54,54,10),STONE)
    for side_y in (12965,14529):
        m.box((1895,side_y,46),(2650,28,92),STONE)
        m.box((1895,side_y,95),(2658,36,8),STONE)
    # Recessed back stone churchyard wall well behind the apse (X = 3210)
    m.box((3210,13747,68),(38,1580,136),STONE)
    m.box((3210,13747,140),(46,1590,10),STONE)
    # 4. Churchyard shrubs & boxwood hedges framing the lawn, entry path, and church walls
    for sx,sy,sr in [
        (640,13515,48),(640,13979,48),(790,13530,44),(790,13964,44),
        (650,13180,56),(650,14314,56),(1040,13095,58),(1040,14399,58),
        (1460,13110,54),(1460,14384,54),(2050,13110,58),(2050,14384,58),
        (2680,13160,60),(2680,14334,60),(3020,13380,62),(3020,13747,58),(3020,14114,62),
    ]:
        m.shrub(sx,sy,sr,sr*1.25)
    # 5. Mature churchyard trees with generous breathing room around the Klosters Church
    for tx,ty,ts in [
        (760,13085,0.92),(760,14409,0.96),
        (1580,13055,1.08),(1580,14439,1.05),
        (2480,13085,1.12),(2480,14409,1.10),
        (3040,13340,1.18),(3040,14154,1.15),
    ]:
        m.tree(tx,ty,ts)
    # 6. Warm churchyard lanterns flanking the gate & church portal
    m.fixture(535,13565)
    m.fixture(535,13929)
    m.fixture(880,13585,0,48)
    m.fixture(880,13909,0,48)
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
            cy=y+w/2
            ox=m.rand.randrange(144)
            dh=m.rand.randint(171,221)
            fl=m.rand.choice([2,3,3,4])
            mat_k=m.rand.choice([WOOD,BRICK,BRICK])
            # Keep the entire Boston Churchyard (Y = 12720..14780) completely clear of buildings
            # on the first two hillside tiers so ZERO buildings ever touch or clip the church!
            if not (x<3500 and (y+w)>12720 and y<14780):
                m.store(x+ox,cy,z,w,dh,fl,mat_k)
            y+=w+m.rand.randint(43,127)
        if z:
            if x<3500:
                # Split the mid-hillside retaining terrace cleanly around the churchyard green!
                m.box((x+474,8486,z/2-8),(1081,8466,z+12),STONE)
                m.box((x+474,16816,z/2-8),(1081,4074,z+12),STONE)
            else:
                m.box((x+474,11553,z/2-8),(1081,14600,z+12),STONE)
    m.tower(3020,6550,door=(D_ARCHED_W,C_GREEN))
    m.tower(3717,12340,door=(D_ARCHED_W,C_WALNUT))
    return m

