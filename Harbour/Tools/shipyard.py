"""Hull stations and rigging in local cm. +Y points to the bow, Z=0 is the waterline."""
from math import pi, cos, sin, sqrt, dist
from timber_mesh import Joinery, X, Y, Z, unit, cross, sub, offset

OAK, WALE, BRASS, TAR, GLASS, CLOTH, COLOURS, HEMP, TEAK, LAMP, PAINT, BUNDLE, PORTLIGHT, PORT_RIM = range(14)
PORT=(-1,0,0)

def between(a,b,t):
    return offset(a,sub(b,a),t)

class Vessel(Joinery):
    def sheet(self,points,out,kind,seed=None,w=None,h=None,uv=None):
        a,b,c,d=points
        w=w or dist(a,b)
        h=h or dist(a,d)
        self.face(points,uv or [(0,0),(w,0),(w,h),(0,h)],(w,h),kind,
                  self.rand.random() if seed is None else seed,out)

    def spar(self,a,b,r,kind,r2=None,n=6):
        axis=unit(sub(b,a))
        right=unit(cross(axis,X if abs(axis[0])<.9 else Y))
        up=cross(axis,right)
        seed=self.rand.random()
        def radial(i):
            t=i*2*pi/n
            return offset(offset((0,0,0),right,cos(t)),up,sin(t))
        for i in range(n):
            pa,pb=radial(i),radial(i+1)
            self.sheet([offset(a,pa,r),offset(b,pa,r2 or r),offset(b,pb,r2 or r),offset(a,pb,r)],
                       radial(i+.5),kind,seed)
        if r>=4:
            for pt,rad,side in [(a,r,-1),(b,r2 or r,1)]:
                self.face([offset(pt,radial(i),rad) for i in range(n)],
                          [(rad*(1+cos(2*pi*i/n)),rad*(1+sin(2*pi*i/n))) for i in range(n)],
                          (2*rad,2*rad),kind,seed,tuple(c*side for c in axis))

    def line(self,a,b,r=1.36,sag=0,kind=TAR):
        # Small catenary approximation for slack running lines. Stays remain taut.
        count=6 if sag else 1
        last=a
        for j in range(1,count+1):
            t=j/count
            p=offset(between(a,b,t),Z,-4*sag*t*(1-t))
            self.spar(last,p,r,kind,n=4)
            last=p

    def box(self,c,span,kind):
        a,b,d=[i*.5 for i in span]
        for normal,r,along,w,up,h in [(X,a,Y,b,Z,d),(Y,b,X,a,Z,d),(Z,d,Y,b,X,a)]:
            for s in [-1,1]:
                centre=offset(c,normal,r*s)
                self.sheet([offset(offset(centre,along,w*i),up,h*j) for i,j in
                            [(-1,-1),(1,-1),(1,1),(-1,1)]],tuple(v*s for v in normal),kind)

    def lantern(self,x,y,z):
        for h,r,k in [(0,5,TAR),(27,10,BRASS),(31,10,LAMP),(55,12,TAR),(60,6,BRASS)]:
            self.spar((x,y,z+h),(x,y,z+h+(27 if h==0 else 4 if h==27 else 24 if h==31 else 5)),r,k)
        for s in [-1,1]:
            self.line((x-7,y+s*8,z+29),(x-7,y+s*8,z+55),1.55)
        self.spar((x,y,z+55),(x,y,z+64),13,TAR,3)

    def porthole(self,p,normal,light):
        # Profile from tarred outer rebate through turned bronze to a dark inner
        # reveal. The pane is physically behind the lip even at the bow.
        tangent=unit(cross(normal,Z))
        sides=18
        def ring(radius,depth):
            return [offset(offset(offset(p,normal,depth),tangent,radius*cos(i*2*pi/sides)),
                           Z,radius*sin(i*2*pi/sides)) for i in range(sides)]
        def uv(i,r):
            return (128+128*r*cos(i*2*pi/sides),128+128*r*sin(i*2*pi/sides))
        profile=[(13.,-4.),(13.,.7),(11.8,1.8),(10.6,1.8),(9.9,3.),(8.7,3.),(8.6,-.3)]
        rings=[ring(*pair) for pair in profile]
        for k,(outer,inner) in enumerate(zip(rings,rings[1:])):
            for i in range(sides):
                j=(i+1)%sides
                out=normal
                if k in (0,5):
                    sign=1 if k==0 else -1
                    out=unit(sub(outer[i],offset(p,normal,profile[k][1])))
                    out=tuple(sign*v for v in out)
                # A narrow strip of UV space per profile band preserves the
                # local azimuth for the crown, studs and warm lower lip.
                self.sheet([outer[i],outer[j],inner[j],inner[i]],out,PORT_RIM,light,256,256,
                           [(a*256/sides,b*32) for a,b in ((i,k),(i+1,k),(i+1,k+1),(i,k+1))])
        self.face(rings[-1],[uv(i,1) for i in range(sides)],(256,256),PORTLIGHT,light,normal)

    def gallery(self,normal,along,base):
        # Five individual panes share one cabin interior in Ship.hlsl.
        def pos(y,z,d=0):
            return offset(offset(offset(base,normal,d),along,y),Z,z)
        for i in range(-2,3):
            y=i*27
            self.sheet([pos(y+11.5*a,20*b) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],
                       normal,GLASS,i+2,256,256)
            self.line(pos(y,-20,1.7),pos(y,20,1.7),.76)
            for s in [-1,1]:
                self.line(pos(y+s*11,9,1.8),pos(y,19,1.8),.7,kind=WALE)
        for j in range(6):
            y=27*(j-2.5)
            self.spar(pos(y,-23,1),pos(y,23,1),3.6,WALE)
            self.spar(pos(y,-20,4),pos(y,20,4),.86,BRASS,n=4)
            for z in [-20,20]:
                self.spar(pos(y,z-1.3,2),pos(y,z+1.3,2),4,BRASS)
        for z,r,kind in [(-21,2.4,WALE),(-5,1.1,TAR),(9,1.45,WALE),(21,2.35,WALE)]:
            self.spar(pos(-71,z,1.6),pos(71,z,1.6),r,kind)

    def hull(self):
        # The transom rakes back and the bow flares out as each strake rises.
        def station(i,z,s,trim=0):
            t=i/24
            a=z/105
            b=max(0.,min(1.,(z+132)/210))
            breadth=119*(.64+.36*sin(min(t*1.24,1.)*pi*.77))*(1-t**4.05)
            x=s*(max(2.,breadth)*sqrt(max(.015,b*(2.-b)))+trim)
            y=-365+20*(1-a)+(725+54*a)*t
            sheer=48*(1-t)**3+62*t**5
            # Flatten all aft strakes together so the top planks never fold
            # over one another beneath the cabin. The rail is 102 cm above deck.
            if t<.5:
                sheer=min(sheer,19/(.45+.55*107/105))
            deck=107+sheer*(.45+.55*107/105)
            height=z+sheer*(.45+.55*a)
            if z>=107:
                height=deck+(z-107)*102/(45*self.size)
            return (x,y,height)
        for s in [-1,1]:
            for i in range(24):
                gate=self.loading and s==-1 and i in (12,13)
                for j in range(-6,7 if gate else 8):
                    z=j*15
                    a=station(i,z,s)
                    b=station(i+1,z,s)
                    c=station(i+1,z+15,s)
                    d=station(i,z+15,s)
                    kind=WALE if j in [-1,2,6] else PAINT if j in [3,4,5] else OAK
                    self.sheet([a,b,c,d],(s,0,-.12),kind,((j+7)*.717+int(i/5)*.23)%1,
                               760,15,[(i*31,0),((i+1)*31,0),((i+1)*31,15),(i*31,15)])
                for z,rad,k in [(14,3.1,BRASS),(35,4,WALE),(87,3.4,BRASS),
                                (116,6,WALE),(123,2.6,BRASS),(152,3.8,OAK)]:
                    if gate and z>107: continue
                    self.spar(station(i,z,s,2),station(i+1,z,s,2),rad,k,n=5)
                if gate: continue
                self.spar(station(i,111,s),station(i,153,s),3,TAR,n=5)
                if i%2==0:
                    self.spar(station(i,149,s),station(i,159,s),4,BRASS)
                if i in (2,5,9,13,17,21,23):
                    self.spar(station(i,30,s,5),station(i,116,s,5),4.7,WALE,n=5)
                    for level in (39,82,108):
                        self.spar(station(i,level,s,7),station(i,level,s,13),2.6,BRASS)
                if 4<=i<=19 and i%2==0:
                    p=station(i,63,s,3.1)
                    normal=unit(cross(sub(station(i-1,63,s),station(i+1,63,s)),Z))
                    if s==1:
                        normal=tuple(-k for k in normal)
                    lights=(.45,0.,.86,.62,.07,.0,.72,.2)
                    self.porthole(p,normal,lights[(i//2-2+self.style*3)%len(lights)])
        for i in range(24):
            for j in range(9):
                def pl(k,u):
                    return between(station(k,107,-1),station(k,107,1),u/9)
                self.sheet([pl(i,j),pl(i+1,j),pl(i+1,j+1),pl(i,j+1)],Z,TEAK,j/10)
        for j in range(-6,8):
            z=j*15
            self.sheet([station(0,z,-1),station(0,z,1),station(0,z+15,1),station(0,z+15,-1)],
                       (0,-1,0),OAK)
        self.spar(station(24,-88,1),station(24,169,1),10,WALE,8)
        self.spar((0,284,149),(0,553,267),8,OAK,4.2)
        self.line((0,368,29),(0,551,265),2.1)
        for j in range(5):
            self.line((0,390+j*21,61+j*28),(0,390+j*21,196+j*9),1.2)
        self.lantern(0,367,175)
        # A stocked iron anchor secured above the waterline, with a hemp painter.
        p=station(20,125,-1,16)
        def anchor(y,z):
            return offset(offset(p,Y,y),Z,z)
        self.spar(p,anchor(-6,-83),4.5,TAR)
        self.spar(anchor(-30,-19),anchor(22,-14),4.4,TEAK)
        for sign in [-1,1]:
            self.spar(anchor(-6,-83),anchor(-6+sign*27,-70),4.2,TAR)
            self.spar(anchor(-6+sign*27,-70),anchor(-7+sign*34,-51),6,TAR,1)
        self.line(p,station(22,133,-1,4),2.4,10,HEMP)
        self.line(p,station(18,155,-1,1),2.5,6,HEMP)
        for i in ((2,15) if self.loading else (2,9,15)):
            self.line(station(i,153,-1,2),station(i+3,153,-1,2),2.2,28,HEMP)

    def cabin(self):
        # Cabin posts, lintel and threshold have human dimensions independent of LOA.
        floor=126.
        opening=216/self.size
        width=102/self.size
        eave=floor+opening+8
        centre=floor+opening*.5
        window=floor+opening*.61
        self.box((0,-271,(floor+eave)*.5),(145,157,eave-floor),OAK)
        for z,w,d,h,kind in [(window-29,156,171,9,WALE),(window-23,157,171,4,BRASS),
                             (eave-2,157,171,5,BRASS),(eave+6,170,180,11,WALE),(eave+14,163,178,5,TEAK)]:
            self.box((0,-271,z),(w,d,h),kind)
        # Companionway door in the forward bulkhead. Its face is visible from the bow.
        self.box((0,-191,centre),(width,5,opening),WALE)
        for i in range(5):
            self.box(((i-2)*width/5,-188,centre),(width/5-.65,3,opening-2),TEAK)
        for s in [-1,1]:
            self.box((s*(width/2+3),-188,centre),(6,12,opening),WALE)
            self.box((0,-186,centre+s*opening*.33),(width,3,4),TAR)
        self.box((0,-188,floor+opening+3),(width+14,12,6),WALE)
        self.spar((-width*.34,-187,centre),(-width*.34,-181,centre),3.6,BRASS)
        self.spar((0,-187,centre+opening*.18),(0,-184,centre+opening*.18),9,BRASS,n=10)
        self.porthole((0,-182,centre+opening*.16),Y,.28)
        for normal,along,base in [(PORT,Y,(-74,-271,window)),(X,Y,(74,-271,window)),((0,-1,0),X,(0,-351,window))]:
            self.gallery(normal,along,base)
        roof=eave+14
        rail=roof+102/self.size
        for s in [-1,1]:
            for i in range(6):
                self.spar((s*77,-354+32*i,roof),(s*77,-354+32*i,rail),3,TAR)
            self.spar((s*77,-355,rail),(s*77,-194,rail),3.5,BRASS)
            self.lantern(s*74,-350,roof+2)
        self.spar((-77,-354,rail),(77,-354,rail),3.5,BRASS)
        for i in range(-2,3):
            self.spar((26*i,-354,roof),(26*i,-354,rail),3,TAR)
        self.box((0,-29,114),(78,89,24),WALE)
        for i in range(-4,5):
            self.box((i*8,-29,128),(4,84,4),TEAK)
        for y in [-166,154,280]:
            for side in [-1,1]:
                self.box((side*61,y,135),(33,35,47),OAK)
                for z in [120,148]:
                    self.box((side*61,y,z),(35,38,5),TAR)

    def canvas(self,y,z,w,h,direction,furled,heraldry):
        # The foot curves upward in the middle. Reinforced clews take the sheets.
        ax=(direction,sqrt(1-direction**2),0)
        out=(-ax[1],ax[0],0)
        start=(0,y,z)
        self.spar(offset(start,ax,-w*.6),offset(start,ax,w*.6),5.8,OAK,4.6)
        for s in [-1,1]:
            tip=offset(start,ax,w*.58*s)
            self.spar(tip,offset(tip,ax,w*.03*s),6,BRASS)
            self.line(tip,(0,y,z+74),1.58,3)
        def point(u,v):
            d=2*u-1
            if furled:
                p=offset(start,ax,w*.52*d)
                p=offset(p,out,4+12*sin(pi*v)+2*sin(45*u))
                return offset(p,Z,-v*(18+12*sin(pi*5*u)**2))
            p=offset(start,ax,d*w*(.5+.094*v))
            fullness=sin(v*pi)*(.7+.3*cos(d*pi/2))
            p=offset(p,out,6+fullness*(30+2.3*sin(u*57))+3*sin(u*39)*v)
            return offset(p,Z,-h*v+v*v*17*(1-d*d))
        rows=5 if furled else 13
        cols=30 if furled else 22
        for i in range(cols):
            for j in range(rows):
                uv=[(a/cols,b/rows) for a,b in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]]
                self.sheet([point(*p) for p in uv],out,BUNDLE if furled else CLOTH,heraldry,256,256,
                           [(u*256,v*256) for u,v in uv])
        if furled:
            for i in range(6):
                p=point(i/5,.5)
                self.line(offset(p,Z,-11),offset(p,Z,12),2.65)
        else:
            for u in [0,1]:
                self.line(point(u,1),(-54,y+(u-.5)*216,133),1.45,5,HEMP)
                self.line(point(u,1),offset(start,ax,(u-.5)*w*1.17),1.1,2)

    def jib(self):
        # The cutter carries a small triangular headsail, laced along its forestay.
        head=(0,107,584)
        tack=(0,484,304)
        clew=(0,167,261)
        def loft(u,v):
            p=between(between(head,clew,v),between(head,tack,v),u)
            return offset(p,X,-38*sin(pi*v)*sin(pi*u)-13*sin(pi*u)*v)
        for i in range(16):
            for j in range(1,15):
                uv=[(a/16,b/15) for a,b in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]]
                self.sheet([loft(u,v) for u,v in uv],PORT,CLOTH,0.,256,256,[(u*256,v*256) for u,v in uv])
        self.line(clew,(-96,144,132),2.,4)
        self.line(head,tack,1.65)
        self.line(head,clew,1.25)

    def flag(self,y,h,w):
        def cloth(u,v):
            return (3*sin(11*u)+5*u,y-w*u,h-9+u*6-33*v*(1-.41*u))
        for i in range(15):
            uv=[(a/15,b) for a,b in [(i,0),(i+1,0),(i+1,1),(i,1)]]
            self.sheet([cloth(u,v) for u,v in uv],PORT,COLOURS,.5,256,256,[(u*256,v*256) for u,v in uv])

    def mast(self,y,top,peak=True):
        self.spar((0,y,98),(0,y,top+8),11,OAK,4.1,n=10)
        for z in [136,157,top-234,top-168,top-94,top-52,top-6]:
            self.spar((0,y,z),(0,y,z+9),10 if z<top-100 else 7,WALE)
            self.spar((0,y,z+8),(0,y,z+11),10 if z<top-100 else 7,BRASS)
        self.spar((0,y,top+6),(0,y,top+18),6,BRASS,1)
        # Crosstrees, shrouds and ratlines on both sides of the vessel.
        platform=top-219
        self.spar((0,y,platform-17),(0,y,platform),15,WALE,33,n=10)
        self.spar((0,y,platform),(0,y,platform+6),36,BRASS,n=10)
        for s in [-1,1]:
            a=(s*94,y-86,106)
            b=(s*94,y+26,106)
            apex=(s*20,y,platform)
            for i in range(4):
                base=between(a,b,i/3)
                self.line(base,apex,1.95)
                self.spar(base,between(base,apex,.065),4,HEMP)
            for j in range(1,int((platform-106)/17)):
                t=j*17/(platform-106)
                if t<.87:
                    self.line(between(a,apex,t),between(b,apex,t),1.03,kind=HEMP)
            self.line(apex,(0,y,top-8),1.58)
        self.flag(y,top,119 if peak else 77)

def ship(style,size,loading=False):
    m=Vessel(734+style)
    m.size=size
    m.style=style
    m.loading=loading
    m.hull()
    m.cabin()
    roof_stay=148+216/size
    if style==1:
        m.mast(30,655)
        m.jib()
        m.canvas(30,554,284,167,.28,False,0.)
        m.canvas(30,354,320,121,.28,True,0.)
        m.line((0,-341,roof_stay),(0,30,645),2,12)
        m.line((0,30,645),(0,547,266),2,6)
        m.line((0,30,443),(0,420,204),2,11)
    else:
        m.mast(-99,673)
        m.mast(181,562,False)
        m.line((0,-345,roof_stay),(0,-99,662),2.4,6)
        m.line((0,-345,roof_stay),(0,-99,465),1.7,14)
        m.line((0,-99,664),(0,181,557),1.95,22)
        m.line((0,-99,449),(0,181,557),1.7,25)
        m.line((0,181,557),(0,551,265),2,6)
        m.line((0,181,423),(0,450,224),1.7,11)
        for y,z,w,h in [(-99,573,210,127),(-99,377,238,150),(181,475,176,119),(181,280,186,79)]:
            furled=(z not in (280,573)) if style==0 else (z!=475)
            m.canvas(y,z,w,h,-.64 if style==0 else -.54,loading or furled,1. if style==0 else 0.)
    return m


def galleon(size=3.55):
    """Massive 1600s three-masted ocean-going galleon built for the Episode 1 3D Title Screen.
    Full unfurled sails on all three masts, high two-tier lantern-lit stern castle, and open bow."""
    m=Vessel(1642)
    m.size=size
    m.style=2
    m.loading=False
    m.hull()
    m.cabin()
    # Second-tier high poop deck / quarterdeck gallery on the stern to give authentic 1600s galleon height.
    floor1=126.
    opening=216/size
    eave1=floor1+opening+8
    roof1=eave1+14
    tier2_h=opening*.86
    eave2=roof1+tier2_h
    m.box((0,-296,(roof1+eave2)*.5),(126,112,tier2_h),OAK)
    for z,w,d,h,kind in [(roof1+4,136,120,7,WALE),(eave2-2,136,120,4,BRASS),(eave2+6,144,128,9,WALE),(eave2+13,138,124,5,TEAK)]:
        m.box((0,-296,z),(w,d,h),kind)
    win2=roof1+tier2_h*.56
    for normal,along,base in [(PORT,Y,(-64,-296,win2)),(X,Y,(64,-296,win2)),((0,-1,0),X,(0,-353,win2))]:
        m.gallery(normal,along,base)
    roof2=eave2+13
    rail2=roof2+94/size
    for s in [-1,1]:
        for i in range(5):
            m.spar((s*68,-354+28*i,roof2),(s*68,-354+28*i,rail2),2.6,TAR)
        m.spar((s*68,-355,rail2),(s*68,-242,rail2),3.2,BRASS)
        m.lantern(s*64,-351,roof2+2)
    m.lantern(0,-354,roof2+12)
    m.spar((-68,-354,rail2),(68,-354,rail2),3.2,BRASS)

    # Three towering masts (mizzen, grand mainmast, foremast) with full unfurled billowing sails!
    m.mast(-242,578,False)
    m.mast(-18,742,True)
    m.mast(186,625,False)
    m.jib()

    # Running stays connecting all three masts and bowsprit
    m.line((0,-345,roof2),(0,-242,566),2.2,8)
    m.line((0,-242,566),(0,-18,730),2.2,14)
    m.line((0,-242,420),(0,-18,540),1.7,18)
    m.line((0,-18,732),(0,186,618),2.2,16)
    m.line((0,-18,510),(0,186,618),1.8,20)
    m.line((0,186,618),(0,551,265),2.2,6)
    m.line((0,186,448),(0,468,232),1.8,10)

    # Seven unfurled billowing square sails braced gently to catch the ocean beam wind
    # (foremast course starts high enough so the forecastle bow deck & trio stay clear and visible!)
    sail_angle=-0.42
    for y,z,w,h in [
        (-242,506,162,102), (-242,358,188,116),
        (-18, 658,218,128), (-18, 492,262,158), (-18, 304,274,142),
        (186, 548,188,118), (186, 396,216,126),
    ]:
        m.canvas(y,z,w,h,sail_angle,False,0.)
    return m
