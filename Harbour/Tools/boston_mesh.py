"""Boston at dusk. Foreground in cm, diminishing scale across the channel for the fixed camera."""
from math import sin,cos,pi
from shipyard import Vessel
from timber_mesh import X,Z
BRICK,STONE,SLATE,WOOD,IVORY,OAK,GREEN,GLASS,IRON,GOLD,FIRE,SKY=range(12)
FRONT=(-1,0,0)
lights=[]

class Wharf(Vessel):
    def panel(self,x,y,z,w,h,k,s=None):
        self.sheet([(x,y+i*w*.5,z+h*j) for i,j in [(-1,0),(1,0),(1,1),(-1,1)]],FRONT,k,s)

    def window(self,x,y,z,w,h,detail=False,lit=None):
        seed=self.rand.random() if lit is None else lit
        self.panel(x-1,y,z-3,w+8,h+7,IRON)
        self.panel(x-2,y,z-1,w+4,h+3,IVORY)
        self.panel(x-3,y,z,w,h,GLASS,seed)
        self.box((x-7,y,z-3),(18,w+13,6),IVORY)
        if detail:
            self.box((x-10,y,z+h+5),(24,w+16,10),STONE)
            for s in [-1,1]:
                self.box((x-4,y+s*(w/2+2),z+h/2),(5,4,h+4),IVORY)
                shutter=y+s*(w*.73+6)
                self.box((x-6,shutter,z+h/2),(10,w*.44,h+2),GREEN)
                for dz in (.25,.75):
                    self.panel(x-12,shutter,z+h*dz-h*.2,w*.34,h*.4,IRON)
                    self.panel(x-13,shutter,z+h*dz-h*.17,w*.28,h*.34,GREEN)

    def lamp(self,x,y,z,k=1):
        for h,w,d,finish in [(0,22,5,IRON),(4,18,29,FIRE),(33,25,4,IRON),(37,19,4,GOLD),(41,12,4,IRON)]:
            self.box((x,y,z+(h+d*.5)*k),(w*k,w*k,d*k),finish)
        for side in (-1,1):
            self.box((x-9*k,y+side*8*k,z+19*k),(2*k,2*k,31*k),IRON)
        lights.append((x-15*k,y,z+15*k,15*k*k,290*k))

    def chimney(self,x,y,z,w,h):
        self.box((x,y,z+h*.5),(w,w*1.36,h),BRICK)
        for a,b,k in [(0,1.23,STONE),(-w*.21,1.1,BRICK)]:
            self.box((x,y,z+h+a),(w*b,w*1.36*b,w*.16),k)

    def gable(self,x,y,z,w,depth,rise,finish,tint):
        for a in [0,depth]:
            self.face([(x+a,y-w*.5,z),(x+a,y+w*.5,z),(x+a,y,z+rise)],
                      [(0,0),(w,0),(w*.5,rise)],(w,rise),finish,tint,FRONT if not a else X)
        for side in [-1,1]:
            end=y+side*(w/2+6)
            low=z-rise*12/w
            self.sheet([(a,b,c) for a,b,c in [(x-23,end,low),(x+depth+9,end,low),
                        (x+depth+9,y,z+rise),(x-23,y,z+rise)]],Z,SLATE,.5*tint)
            self.spar((x-24,end,low),(x-24,y,z+rise),5,IVORY,n=4)
        self.box((x-3,y,z),(9,w+5,8),IVORY)

    def store(self,x,y,z,w,h,stories,finish,loft=False):
        tint=self.rand.random()
        depth=w*.92
        top=z+h*stories
        self.box((x+depth*.5,y,(z+top)/2),(depth,w,h*stories),finish)
        self.panel(x-.4,y,z,w,h*stories,finish,tint)
        longside=w>375 or (not loft and tint<.38)
        if longside:
            height=depth*(.28+.14*tint)
            for a in (x-35,x+depth+12):
                self.sheet([(a,y-w*.5-9,top),(a,y+w*.5+9,top),
                            (x+depth*.5,y+w*.5+9,top+height),(x+depth*.5,y-w*.5-9,top+height)],Z,SLATE,tint*.68)
            for j in (-1,1):
                self.face([(x,y+j*w/2,top),(x+depth,y+j*w/2,top),(x+depth*.5,y+j*w/2,top+height)],
                          [(0,0),(depth,0),(depth*.5,height)],(depth,height),finish,tint,(0,j,0))
                if loft:
                    cy=y+j*w*.29
                    self.box((x+49,cy,top+38),(74,64,66),WOOD)
                    self.gable(x+12,cy,top+71,67,96,29,WOOD,.52)
                    self.window(x+12,cy,top+14,34,48)
            self.box((x-14,y,top),(34,w+20,11),IVORY)
        else:
            self.gable(x,y,top,w,depth,w*(.26+.22*tint),finish,tint)
        if self.rand.random()<.8:
            self.chimney(x+depth*.57,y+w*.21,top,w*.103,w*.48)
        for i in range(stories):
            for a in (-1,0,1):
                if not a and (loft or not i):
                    yy=z+h*i
                    wd=w*.235
                    self.panel(x-2,y,yy,wd+6,h*.84,IVORY)
                    self.panel(x-3,y,yy,wd,h*.81,GREEN)
                    for sign in (-1,1):
                        self.panel(x-4,y+sign*wd*.24,yy+6,wd*.43,h*.71,OAK)
                    if i:
                        self.box((x-11,y,yy),(29,wd+13,6),OAK)
                else:
                    self.window(x,y+a*w*.31,z+h*(i+.24),w*.125,h*.55)
        if longside:
            return
        if loft:
            self.box((x-32,y,top+16),(87,8,9),OAK)
            self.spar((x-68,y,top+14),(x-68,y,top-62),1.5,IRON,n=4)
        else:
            self.window(x,y,top+11,w*.093,w*.13)

def customs():
    lights.clear()
    m=Wharf(320)
    # Brick counting house, gambrel roof and a deep green panelled entry.
    x,y=194,824
    m.box((409,y,-64),(456,764,128),STONE)
    m.box((412,y,140),(436,744,280),BRICK)
    m.box((410,y,14),(451,751,28),STONE)
    for dz,width,h,k in [(255,751,9,IVORY),(266,769,15,IVORY),(279,778,11,OAK)]:
        m.box((412,y,dz),(465,width,h),k)
    for j,seed in [(-1,.86),(1,.47)]:
        m.window(x,y+j*224,74,87,136,True,seed)
        m.spar((x,y+j*104,191),(x-38,y+j*104,191),4,IRON)
        m.lamp(x-38,y+j*104,141)
    m.box((185,y,113),(23,152,220),IVORY)
    m.box((171,y,116),(6,123,208),IRON)
    m.box((166,y,113),(6,111,199),GREEN)
    for side in [-1,1]:
        for dz,h in [(59,60),(139,76),(194,22)]:
            m.box((162,y+side*25,dz),(5,43,h),IRON)
            m.box((158,y+side*25,dz),(5,37,h-6),GREEN)
        m.box((164,y+side*69,111),(17,16,222),IVORY)
        for a in (16,209):
            m.box((161,y+side*69,a),(25,24,18),IVORY)
    m.box((149,y+39,101),(12,8,11),GOLD)
    m.box((133,y,6),(91,178,12),STONE)
    m.box((156,y,221),(59,186,12),IVORY)
    m.box((168,y,239),(17,181,30),GREEN)
    # The sun over the sea from Echor's standard, on a painted customs board.
    for i in range(8):
        a=pi*i/4
        m.spar((155,y,240),(155,y+12*cos(a),240+12*sin(a)),2.7,GOLD,.55,n=4)
    for s in [-1,1]:
        for z in (235,242):
            m.box((156,y+s*48,z),(3,53,2),GOLD)
    for a,b,c,d in [(165,283,240,420),(240,420,412,490),(645,283,584,420),(584,420,412,490)]:
        m.sheet([(a,y-396,b),(a,y+396,b),(c,y+396,d),(c,y-396,d)],Z,SLATE,.29)
        m.box((a,y,b),(13,799,10),OAK)
        for j in [-1,1]:
            m.spar((a,y+j*396,b),(c,y+j*396,d),7,IVORY,n=4)
            m.sheet([(a,y+j*374,275),(c,y+j*374,275),(c,y+j*374,d),(a,y+j*374,b)],
                    (0,j,0),BRICK)
    for j in [-1,0,1]:
        cy=y+j*223
        m.box((237,cy,361),(121,99,97),WOOD)
        m.gable(176,cy,409,104,131,39,WOOD,.75)
        m.window(176,cy,320,61,77,lit=[.76,.07,.51][j+1])
    m.chimney(392,y-296,385,62,219)
    # The office stands on the back of the pier with its own foundation piles.
    for cy in (y-356,y+356):
        for xx in (238,590):
            m.spar((xx,cy,-211),(xx,cy,-65),21,OAK)
    return m

def wharf():
    m=Wharf(1750)
    m.box((3180,0,-89),(928,7400,195),STONE)
    m.box((2724,0,13),(65,7400,14),OAK)
    # Low timber fingers interrupt the waterfront and lead the eye inland.
    for y in (-2070,-800,510,1950):
        m.box((2454,y,-13),(647,201,41),OAK)
        for i in range(5):
            for s in [-1,1]:
                m.spar((2140+i*134,y+s*96,-165),(2140+i*134,y+s*96,24),12,OAK)
    for i in range(-21,22):
        m.spar((2692,i*146,-171),(2692,i*146,m.rand.randint(29,52)),14,OAK)
        if i in (-12,-3,2,9):
            m.spar((2724,i*146,12),(2724,i*146,117),6,IRON)
            m.lamp(2724,i*146,117,.7)
    # A cargo derrick and slung tackle on the end of T wharf.
    m.spar((2200,540,-32),(2200,540,263),9,OAK)
    m.spar((2200,540,211),(2200,323,211),7,OAK)
    m.spar((2200,540,98),(2200,380,211),6,OAK)
    m.spar((2200,540,261),(2200,323,211),2,IRON)
    m.spar((2200,331,211),(2200,331,144),1.6,IRON)
    m.spar((2197,331,145),(2204,331,145),8,OAK)
    for i in range(3):
        m.box((2300+i*58,496,35),(56,58,55),OAK)
    y=-3550
    for i in range(17):
        w=m.rand.randrange(285,492)
        x=2890+m.rand.randrange(142)
        m.store(x,y+w/2,8,w,m.rand.randint(108,142),m.rand.choice([1,2,2,3]),BRICK if i%4 else WOOD,True)
        for j in range(m.rand.randint(2,6)):
            m.box((x-85-m.rand.randrange(0,48),y+40+j*45,34),(53,42,50),OAK)
        y+=w+m.rand.randint(28,115)
    # Coopers' casks awaiting loading. Keep the quay lamps clear.
    for xx,yy in ((2790,-242),(2760,-205),(2818,-205),(2790,362),(2828,332)):
        m.spar((xx,yy,10),(xx,yy,68),19,OAK,19,n=10)
        for z in [16,55]:
            m.spar((xx,yy,z),(xx,yy,z+5),20,IRON,n=10)
    return m

def town():
    m=Wharf(1768)
    m.panel(7400,0,-210,15300,4220,SKY)
    for x,z,n in [(3650,54,20),(4500,95,25),(5730,138,30)]:
        m.box((x+465,0,z/2-87),(993,9700,z+174),STONE)
        y=-n*181
        for i in range(n):
            w=m.rand.randint(188,462)
            # Rooflines step down to the clock tower and the slip beyond it.
            centre=y+w/2
            gap=abs(centre-550)<430 or abs(centre+260)<272
            floors=m.rand.choice((1,2)) if gap else m.rand.choice((2,2,3,4))
            m.store(x+m.rand.randrange(235),centre,z,w,m.rand.randint(76,119),
                    floors,WOOD if m.rand.random()<.54 else BRICK)
            y+=w+m.rand.randint(32,60)
    for x,y,z,k,clock in [(4320,-218,212,1.,True),(4850,1020,287,.835,False)]:
        for bottom,height,width,kind in [(0,332,173,BRICK),(322,24,194,IVORY),(346,114,132,IVORY),
                                          (459,11,147,IVORY),(470,72,89,IVORY),(542,13,116,IVORY)]:
            m.box((x,y,z+(bottom+height*.5)*k),(width*k,width*k,height*k),kind)
        for i in (-1,0,1):
            m.panel(x-68*k,y+i*33*k,z+365*k,22*k,77*k,IRON)
            m.panel(x-69*k,y+i*33*k,z+368*k,16*k,70*k,GLASS,.84)
        if not clock:
            for dz,h,r1,r2,kind in [(551,21,68,66,GREEN),(572,34,66,36,GREEN),(606,16,36,7,GREEN),
                                     (622,61,4,3,GOLD),(682,12,12,7,GOLD)]:
                m.spar((x,y,z+dz*k),(x,y,z+(dz+h)*k),r1*k,kind,r2*k,n=12)
            continue
        for dz,h,r1,r2,kind in [(550,236,56,3,IVORY),(786,42,3,2,GOLD),(825,10,9,5,GOLD)]:
            m.spar((x,y,z+dz*k),(x,y,z+(dz+h)*k),r1*k,kind,r2*k,n=8)
        m.box((x,y+19*k,z+818*k),(6*k,42*k,14*k),GOLD)
        for dz,w in [(331,209),(459,161),(536,129)]:
            m.box((x,y,z+dz*k),(w*k,w*k,7*k),GOLD)
        for i in [-1,1]:
            m.box((x-49*k,y+i*23*k,z+504*k),(4*k,19*k,46*k),IRON)
        m.spar((x-92*k,y,z+242*k),(x-100*k,y,z+242*k),56*k,IVORY,n=24)
        m.spar((x-101*k,y,z+242*k),(x-104*k,y,z+242*k),49*k,IRON,n=24)
        for i in range(12):
            t=pi*i/6
            m.spar((x-106*k,y+38*k*sin(t),z+(242+38*cos(t))*k),
                   (x-106*k,y+45*k*sin(t),z+(242+45*cos(t))*k),2.2*k,IVORY,n=4)
        for dy,dz in [(29,23),(-22,13)]:
            m.spar((x-106*k,y,z+242*k),(x-106*k,y+dy*k,z+(dz+242)*k),4*k,GOLD)
    return m
