"""Boston at dusk. Foreground in cm, diminishing scale across the channel for the fixed camera."""
from math import sin,cos,pi
from contextlib import contextmanager
from shipyard import Vessel
from timber_mesh import X,Z
BRICK,STONE,SLATE,WOOD,IVORY,OAK,GREEN,GLASS,IRON,GOLD,FIRE,SKY=range(12)
DOOR=24
# Door atlas slots: 0..5 Crisp Style A, 6..11 Weathered Style A, 12..15 Native Hero Georgian
D_CIVIC,D_GLAZED,D_GEORGIAN,D_TAVERN,D_BRACED,D_ARCHED=range(6)
D_CIVIC_W,D_GLAZED_W,D_GEORGIAN_W,D_TAVERN_W,D_BRACED_W,D_ARCHED_W=range(6,12)
D_HERO_OAK,D_HERO_WALNUT,D_HERO_OCHRE,D_HERO_SLATE=range(12,16)
# Door color finishes: 0=native atlas finish, 1..8=8 authentic colonial finishes
C_NATIVE,C_OAK,C_WALNUT,C_OXBLOOD,C_NAVY,C_BLACK,C_GREEN,C_OCHRE,C_SLATE=range(9)
DOUBLE_DOORS={D_CIVIC,D_CIVIC_W,D_ARCHED,D_ARCHED_W}
GLAZED_DOORS={D_GLAZED,D_GLAZED_W}

def door_code(slot,color=C_NATIVE):
    return float(int(slot)+int(color)*16)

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

    @contextmanager
    def fittings(self):
        # Added joinery must not move the rest of the seeded street.
        state=self.rand.getstate()
        try:
            yield
        finally:
            self.rand.setstate(state)

    def pick_door(self,x,y,shop):
        # Deterministic variety across all 6 door styles (crisp + weathered) and all 8 finishes,
        # without touching self.rand so existing building geometry stays untouched.
        h=abs(int(round(x*13.7+y*7.3)))
        if shop:
            choices=[
                (D_BRACED_W,C_NATIVE),(D_GLAZED_W,C_OXBLOOD),(D_GEORGIAN_W,C_NAVY),
                (D_BRACED,C_SLATE),(D_GLAZED,C_GREEN),(D_HERO_OAK,C_NATIVE),
                (D_GEORGIAN_W,C_WALNUT),(D_GLAZED_W,C_NAVY),(D_BRACED_W,C_OXBLOOD),
                (D_HERO_OCHRE,C_NATIVE),(D_TAVERN_W,C_NATIVE),(D_HERO_SLATE,C_NATIVE),
                (D_ARCHED_W,C_GREEN),(D_GEORGIAN,C_BLACK),
            ]
        else:
            choices=[
                (D_HERO_WALNUT,C_NATIVE),(D_GEORGIAN,C_OXBLOOD),(D_GEORGIAN_W,C_NAVY),
                (D_HERO_OCHRE,C_NATIVE),(D_HERO_SLATE,C_NATIVE),(D_HERO_OAK,C_NATIVE),
                (D_GEORGIAN,C_GREEN),(D_GEORGIAN_W,C_BLACK),(D_GLAZED,C_OXBLOOD),
                (D_BRACED,C_WALNUT),(D_GEORGIAN,C_NAVY),(D_GEORGIAN_W,C_OCHRE),
            ]
        return choices[h%len(choices)]

    def entrance(self,x,y,z,w,h,shop,door=None):
        slot,color=self.pick_door(x,y,shop) if door is None else door
        is_double=slot in DOUBLE_DOORS
        is_glazed=slot in GLAZED_DOORS
        if is_double:
            width=min(w*.245,h*(.64 if shop else .58))
        else:
            width=min(w*.195,h*(.48 if shop else .44))
        ht=h*.82
        casing_w=width+20
        self.panel(x-1,y,z,casing_w,ht+10,IVORY)
        self.panel(x-2,y,z,width+6,ht+4,IRON)
        has_transom=not is_glazed and not (slot in (D_ARCHED,D_ARCHED_W))
        if has_transom:
            leaf_h=ht*.78
            self.panel(x-3.5,y,z+2,width,leaf_h-2,DOOR,door_code(slot,color))
            self.panel(x-3.5,y,z+leaf_h+2,width*.96,ht*.19,GLASS)
            with self.fittings():
                self.box((x-4.5,y,z+leaf_h+1.5),(9,width+8,4.5),IVORY)
        else:
            self.panel(x-3.5,y,z+2,width,ht-2,DOOR,door_code(slot,color))
        with self.fittings():
            # Moulded ivory jamb pilasters, pediment lintel and stone threshold step.
            for side in (-1,1):
                self.box((x-4.5,y+side*(width*.5+5.5),z+ht*.5+3),(10,9,ht+10),IVORY)
            self.box((x-7,y,z+ht+8),(21,casing_w+10,7),IVORY)
            self.box((x-10,y,z+2),(24,casing_w+4,5),STONE)
            if shop:
                # Small shingled pentice and its timber brackets.
                aw=max(width*.84,h*.36)
                for side in (-1,1):
                    sy=y+side*(width*.5+6)
                    self.spar((x,sy,z+ht-18),(x-29,sy,z+ht+2),3,OAK,n=4)
                self.sheet([(x-38,y-aw,z+ht+1),(x-38,y+aw,z+ht+1),
                            (x,y+aw,z+ht+20),(x,y-aw,z+ht+20)],Z,SLATE)
                self.box((x-38,y,z+ht+1),(5,aw*2,5),IVORY)

    def loading_bay(self,x,y,z,w,h):
        # Only the gable-end warehouses have upper hoist doors.
        wd=w*.235
        self.panel(x-2,y,z,wd+12,h*.84,IVORY)
        self.panel(x-3,y,z,wd,h*.80,IRON)
        hoist_colors=[C_NATIVE,C_SLATE,C_NAVY,C_OXBLOOD,C_WALNUT,C_GREEN]
        hc=hoist_colors[abs(int(round(y*.37+z*.19)))%len(hoist_colors)]
        for side in (-1,1):
            self.panel(x-4,y+side*wd*.74,z+3,wd*.42,h*.76,DOOR,door_code(D_BRACED_W,hc))
        self.box((x-14,y,z),(34,wd+16,7),OAK)
        with self.fittings():
            for side in (-1,1):
                self.spar((x,y+side*wd*.44,z-26),(x-26,y+side*wd*.44,z),3,OAK,n=4)
            for dy,dz in [(-.2,0),(.18,0),(.1,1)]:
                cy=y+wd*dy
                cz=z+wd*(.24+dz*.32)
                self.box((x-11,cy,cz),(18,wd*.33,wd*.31),OAK)
                self.spar((x-21,cy-wd*.15,cz-wd*.13),(x-21,cy+wd*.15,cz+wd*.13),1.8,IVORY,n=4)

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
                if not a and not i:
                    self.entrance(x,y,z,w,h,loft)
                elif not a and loft and not longside:
                    self.loading_bay(x,y,z+h*i,w,h)
                else:
                    self.window(x,y+a*w*.31,z+h*(i+.24),w*.125,h*.55)
                    if not a and loft:
                        self.panel(x-2,y,z+h*(i+.79),w*.156,6,IVORY)
        if longside:
            return
        if loft:
            self.box((x-49,y,top+16),(121,10,10),OAK)
            self.spar((x-96,y,top+14),(x-96,y,top-51),2.3,IRON,n=4)
            with self.fittings():
                self.spar((x-96,y,top+16),(x,y,top+67),2.7,IRON,n=4)
                self.spar((x-105,y,top+10),(x-86,y,top+10),10,GOLD,n=10)
                self.spar((x-102,y,top-56),(x-90,y,top-56),7,OAK,n=8)
                self.spar((x-96,y,top-58),(x-96,y+5,top-69),2,IRON,n=4)
        else:
            self.window(x,y,top+11,w*.093,w*.13)

def narrow_house(m,x,y,w,height):
    # Tall, plain brick front, deeply inset paired sashes and high party walls.
    m.box((x+188,y,8+height*.5),(376,w,height),BRICK)
    m.box((x+180,y,25),(404,w+10,37),STONE)
    for sign in [-1,1]:
        m.sheet([(x-17,y+sign*(w*.5+9),height+9),(x+400,y+sign*(w*.5+9),height+9),
                 (x+400,y,height+89),(x-17,y,height+89)],Z,SLATE,.35)
        m.spar((x-18,y+sign*(w*.5+9),height+9),(x-18,y,height+89),6,OAK,n=4)
        m.box((x-3,y+sign*(w*.5-6),height*.5+8),(9,10,height),OAK)
    m.face([(x,y-w*.5,height+8),(x,y+w*.5,height+8),(x,y,height+89)],
           [(0,0),(w,0),(w*.5,81)],(w,81),BRICK,.26,FRONT)
    m.chimney(x+204,y+w*.24,height,37,162)
    m.entrance(x-16,y-w*.22,22,w,139,False,door=(D_GEORGIAN_W,C_OXBLOOD))
    m.box((x-42,y-w*.22,12),(53,92,9),STONE)
    m.window(x,y+w*.22,54,w*.25,75)
    for row in (1,2):
        for sign in (-1,1):
            m.window(x,y+sign*w*.224,21+row*height*.318,w*.227,height*.21)
    m.box((x-5,y,height+6),(26,w+27,10),OAK)

def state_house(m,x,y):
    # Echor's civic hall, with the stepped gable and balcony of the Old State House.
    m.box((x+240,y,189),(480,368,362),BRICK)
    m.box((x+229,y,35),(476,378,54),STONE)
    m.box((x+160,y,411),(320,232,82),BRICK)
    for j in (-1,1):
        m.box((x+241,y+j*148,371),(488,75,7),SLATE)
    m.face([(x,y-116,452),(x,y+116,452),(x,y,501)],[(0,0),(232,0),(116,49)],
           (232,49),BRICK,.38,FRONT)
    for side in (-1,1):
        m.sheet([(x-7,y+side*118,452),(x+470,y+side*118,452),
                 (x+470,y,501),(x-7,y,501)],Z,SLATE)
        m.spar((x-12,y+side*118,452),(x-12,y,501),5,IVORY,n=4)
        m.box((x-3,y+side*152,370),(18,78,9),IVORY)
        # The stepped gable carries gilded scrolls around the clock.
        for i in range(12):
            def scroll(a):
                return (x-13,y+side*(114+2.9*a),400-22*sin(a*.129))
            m.spar(scroll(i),scroll(i+1),3,GOLD,n=4)
        m.spar((x-12,y+side*149,377),(x-12,y+side*149,398),5,GOLD,n=6)
        m.spar((x-12,y+side*149,398),(x-12,y+side*149,420),8,GOLD,1,n=8)
        for off,r,k in [(6,23,STONE),(11,19,IVORY),(16,15,IRON)]:
            m.spar((x-off,y+side*103,338),(x-off-5,y+side*103,338),r,k,n=20)
        m.window(x,y+side*113,72,53,92)
        m.window(x,y+side*113,207,53,90)
    for z,w in [(63,382),(181,387),(310,382),(451,245)]:
        m.box((x-6,y,z),(21,w,8),STONE if z<200 else IVORY)
    # The plinth sits forward of the wall, with steps up to the landing.
    m.entrance(x-16,y,46,376,147,False,door=(D_CIVIC,C_BLACK))
    for i in range(5):
        m.box((x-39-i*15,y,41-i*7),(36 if not i else 15,119+i*4,8),STONE)
    for side in (-1,1):
        sy=y+side*65
        m.spar((x-47,sy,40),(x-47,sy,107),3,IRON)
        m.spar((x-98,sy,11),(x-98,sy,68),3,IRON)
        m.spar((x-98,sy,68),(x-47,sy,94),3,IRON)
        m.lamp(x-47,sy,104,.55)
        # The side streets climb to the second line of houses.
        for j in range(10):
            m.box((x+35+68*j,y+side*232,10+4.7*j),(69,92,10),STONE)
    m.window(x,y,204,66,100,lit=.86)
    m.window(x,y,335,41,72,lit=.13)
    m.box((x-17,y,305),(36,88,8),IVORY)
    m.box((x-30,y,188),(69,129,11),IVORY)
    for i in range(-6,7):
        m.spar((x-61,y+i*10,187),(x-61,y+i*10,221),2.4,IRON,n=4)
    m.box((x-61,y,220),(8,132,5),GOLD)
    for dx,r,k in [(5,49,STONE),(11,45,GOLD),(17,39,IRON)]:
        m.spar((x-dx,y,438),(x-dx-6,y,438),r,k,n=32)
    for i in range(12):
        t=pi*i/6
        m.spar((x-25,y+29*sin(t),438+29*cos(t)),(x-25,y+36*sin(t),438+36*cos(t)),2,GOLD,n=4)
    for dy,dz in [(19,17),(-16,10)]:
        m.spar((x-26,y,438),(x-26,y+dy,438+dz),2.8,IVORY,n=5)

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
    # Fixed lots keep sight lines between the bows independent of detailing.
    for i,(x,y,w,h,n) in enumerate([
        (2992,-3362,377,141,3),(3022,-2854,427,108,2),(3029,-2380,459,110,3),
        (2939,-1926,318,125,2),(2959,-1519,410,111,1),(2898,-1002,438,129,2),
        (2910,378,317,138,2),(2893,836,388,139,2),(2946,1295,326,109,3),
        (2919,1715,329,111,1),(2904,2200,418,125,1),(3014,2671,379,121,3),
        (3001,3080,384,128,2),(2998,3447,290,132,2)]):
        m.store(x,y,8,w,h,n,WOOD if i in (0,4,6,10) else BRICK,True)
        for j in range(m.rand.randint(1,3)):
            m.box((x-85-m.rand.randrange(0,48),y-w*.5+38+j*45,34),(53,42,50),OAK)
    narrow_house(m,2916,-498,253,379)
    state_house(m,2935,-85)
    # Coopers' casks awaiting loading. Keep the quay lamps clear.
    for xx,yy in ((2790,-242),(2760,-205),(2818,-205),(2790,362),(2828,332)):
        m.spar((xx,yy,10),(xx,yy,68),19,OAK,19,n=10)
        for z in [16,55]:
            m.spar((xx,yy,z),(xx,yy,z+5),20,IRON,n=10)
    return m

def sky():
    m=Wharf(105)
    m.panel(7400,0,-210,15300,4220,SKY)
    return m

def town():
    m=Wharf(1768)
    m.rand.random()  # Preserve the original town sequence after detaching the sky.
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
        # Belfry behind the civic clock.
        for j in (-1,0,1):
            m.panel(x-91*k,y+j*41*k,z+185*k,28*k,110*k,IRON)
            for dz in range(194,295,16):
                m.box((x-94*k,y+j*41*k,z+dz*k),(6*k,29*k,5*k),OAK)
    return m
