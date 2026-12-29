"""Greystone's sea gate. Coordinates in cm, -X looks out to the quay."""
from math import sin, cos, pi, hypot, sqrt
from timber_mesh import Joinery, cross, sub, dot, unit, offset, X, Y, Z

# Gate.hlsl indexes. Keep each set of surfaces in one mesh section.
ASHLAR, DRESS, MORTAR, COPPER, BRONZE, IRON, LIGHT, SILK, GLASS, PAVER, WOOD = range(11)
FRONT=(-1,0,0)
CENTER=715

class Masonry(Joinery):
    def panel(self,ps,kind,out,seed=None,uv=None,dims=None):
        if uv is None:
            along=unit(sub(ps[1],ps[0]))
            up=unit(cross(out,along))
            uv=[(dot(sub(p,ps[0]),along),dot(sub(p,ps[0]),up)) for p in ps]
            a,b=map(min,zip(*uv))
            uv=[(x-a,y-b) for x,y in uv]
            dims=tuple(map(max,zip(*uv)))
        self.face(ps,uv,dims,kind,self.rand.random() if seed is None else seed,out)

    def prism(self,points,h,d,kind,axis=FRONT,bevel=0):
        # Extrude an arbitrary convex face with an inset rim. h is the face centre.
        seed=self.rand.random()
        def ring(t,s):
            return [offset(offset(h,p,s),axis,t) for p in points]
        size=min(max(abs(v) for v in c) for c in zip(*points) if max(map(abs,c))>.001)
        near=ring(0,1-min(.24,bevel/size))
        back=ring(-d,1)
        self.panel(near,kind,axis,seed)
        self.panel(back,kind,tuple(-v for v in axis),seed)
        bands=[near,ring(-bevel,1),back] if bevel else [near,back]
        for i,p in enumerate(points):
            j=(i+1)%len(points)
            out=unit(tuple(a+b for a,b in zip(p,points[j])))
            for a,b in zip(bands,bands[1:]):
                self.panel([a[i],a[j],b[j],b[i]],kind,out,seed)

    def block(self,x,y,z,depth,width,height,kind,lip=0,normal=FRONT,along=Y):
        # Bevel a rectangular front without scaling the long edges disproportionately.
        up=cross(along,normal)
        a,b=width/2,height/2
        lip=min(lip,a*.42,b*.42,depth*.38)
        def corners(h,l):
            return [offset(offset(offset((x,y,z),normal,h),along,i*(a-l)),up,j*(b-l))
                    for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        seed=self.rand.random()
        front=corners(depth/2,lip)
        back=corners(-depth/2,0)
        self.panel(front,kind,normal,seed)
        self.panel(back,kind,tuple(-v for v in normal),seed)
        bands=[front,corners(depth/2-lip,0),back] if lip else [front,back]
        for i,out in enumerate([tuple(-v for v in up),along,up,tuple(-v for v in along)]):
            j=(i+1)%4
            for c,d in zip(bands,bands[1:]):
                self.panel([c[i],c[j],d[j],d[i]],kind,out,seed)

    def bar(self,x,y,z,yy,zz,w,d,kind,lip=.55):
        span=hypot(yy-y,zz-z)
        self.block(x,(y+yy)/2,(z+zz)/2,d,span,w,kind,lip,FRONT,(0,(yy-y)/span,(zz-z)/span))

    def arch(self,x,y,z,r,outer,d,count,kind,gap=0,key=0):
        # Individual radial voussoirs and a projecting keystone.
        for i in range(count):
            k=key if i==count//2 else 0
            a=i*pi/count+gap/(2*r)
            b=(i+1)*pi/count-gap/(2*r)
            ps=[(0,R*cos(t),R*sin(t)) for R,t in
                [(r-k*.26,a),(r-k*.26,b),(outer+k,b),(outer+k,a)]]
            c=tuple(sum(v)/4 for v in zip(*ps))
            self.prism([sub(p,c) for p in ps],(x-k*.5,y+c[1],z+c[2]),d+k*.5,
                       kind,bevel=min(1.3,.075*(outer-r)))

    def stud(self,x,y,z,r,kind=BRONZE):
        self.cylinder((x,y,z),r,r*.84,kind,axis=FRONT,n=8,lip=r*.25)

def fort():
    m=Masonry(928)
    r=m.rand
    # The tower shafts share a continuous bond with the bridge over the arch.
    m.block(259,CENTER,394,270,714,92,MORTAR)
    for y in [475,955]:
        m.block(259,y,180,270,232,520,MORTAR)
        # Two return walls, visible from the oblique exploration camera.
        for side in [-1,1]:
            for row in range(15):
                for col in range(4):
                    m.block(145+col*69,y+side*115,15+row*30,11,68,29,ASHLAR,1.1,
                            (0,side,0),X)
        # Pier foot and projecting plinth, with a second string course at waist height.
        for z,h,w in [(3,17,29),(17,11,22),(27,8,15),(95,9,18),(105,11,25),(114,7,15)]:
            m.block(242,y,z,280+w*2,238+w,h,DRESS,1.75)
        for side in [-1,1]:
            cy=y+side*91
            for row in range(14):
                steps=3 if row<3 else 0
                d=22+steps*5
                m.block(102-d*.5,cy,16+30*row,d,42+steps*3+(row%2)*6,29.1,DRESS,1.75)
            for z,h,w in [(9,18,67),(22,9,60),(99,9,58),(109,10,66),(119,9,57),(212,10,58),(221,8,51),(405,13,63)]:
                m.block(86,cy,z,53,w,h,DRESS,1.5)
    # Fill the spandrels to the arc, concealing block ends behind the outer moulding.
    spring=216
    for row in range(15):
        z=15+30*row
        limit=sqrt(max(0,164**2-max(0,z+15-spring)**2))
        if z<spring:
            limit=120
        spans=[(-358,-limit),(limit,358)] if limit else [(-358,358)]
        for a,b in spans:
            cuts=[a]
            while b-cuts[-1]>88:
                cuts.append(cuts[-1]+(r.uniform(32,49) if len(cuts)==1 and row%2 else r.uniform(52,79)))
            cuts.append(b)
            for j,k in zip(cuts,cuts[1:]):
                m.block(r.uniform(112,115),CENTER+(j+k)*.5,z,26,k-j-1.1,28.9,ASHLAR,r.uniform(1,1.95))
    for i in range(22):
        a,b=pi*i/22,pi*(i+1)/22
        y0,y1=[CENTER+122*cos(t) for t in (a,b)]
        z0,z1=[spring+122*sin(t) for t in (a,b)]
        m.panel([(120,y0,z0),(120,y1,z1),(120,y1,360),(120,y0,360)],MORTAR,FRONT)
    for s in (-1,1):
        cy=CENTER+s*142
        for i in range(7):
            m.block(117,cy,15+30*i,72,43,29,DRESS,1.35)
        for z,h,w in [(9,18,57),(24,11,52),(201,8,49),(213,14,60),(222,5,52)]:
            m.block(111,cy,z,87,w,h,DRESS,1.4)
    m.arch(92,CENTER,spring,120,169,320,17,MORTAR)
    m.arch(71,CENTER,spring,120,163,42,17,DRESS,1.28,13)
    m.arch(65,CENTER,spring,162,172,47,23,ASHLAR,.56)
    m.arch(84,CENTER,spring,113,120,45,19,DRESS,.75)
    m.stud(60,CENTER,361,11)
    # Corbel table under the eaves.
    for z,h,d,kind in [(405,8,21,DRESS),(414,9,16,MORTAR),(433,8,31,DRESS),(444,14,40,ASHLAR),(454,6,45,BRONZE)]:
        m.block(239,CENTER,z,281+2*d,715+2*d,h,kind,1.7)
    for i in range(23):
        m.block(81,363+32*i,422,40,18,22,DRESS,1.8)
    return m

def passage():
    m=Masonry(421)
    # Threshold, paved floor and second arch inside the guardroom.
    m.block(315,CENTER,-13,590,257,27,MORTAR)
    for i in range(9):
        for j in range(5):
            m.block(73+i*64,CENTER+(j-2)*50,1,4,49,63,PAVER,1.1,Z,Y)
    for s in [-1,1]:
        m.block(387,CENTER+s*134,160,462,26,330,MORTAR)
        for i in range(9):
            for j in range(8):
                m.block(176+51*i,CENTER+s*122,16+j*32,16,50,31,ASHLAR,1.2,(0,-s,0),X)
    m.arch(358,CENTER,210,99,145,246,13,ASHLAR,.7)
    for s in [-1,1]:
        for i in range(7):
            m.block(458,CENTER+s*110,15+i*30,205,25,29,DRESS,1.3)
            for j in range(4):
                m.block(380+51*j,CENTER+s*98,15+i*30,9,50,29,ASHLAR,1,(0,-s,0),X)
        for z in [11,198]:
            m.block(458,CENTER+s*106,z,210,32,15,DRESS,1.3)
    # Far pair of studded doors with a warm leaded transom.
    m.block(609,CENTER,156,18,255,313,MORTAR)
    for i in range(12):
        m.block(594,CENTER+(i-5.5)*17,102,15,16,202,WOOD,.8)
    for side in [-1,1]:
        for z in [29,101,178]:
            m.block(584,CENTER+side*53,z,9,88,10,IRON,1.)
            for j in range(4):
                m.stud(578,CENTER+side*(22+19*j),z,2.8)
        m.stud(580,CENTER+side*16,91,6)
        # Two inspection grilles in the rear doors admit the guardroom light.
        cy=CENTER+side*49
        m.block(584,cy,139,8,54,55,IRON,1)
        m.block(578,cy,139,5,45,46,GLASS)
        for j in [-1,0,1]:
            m.block(574,cy+11*j,139,6,3,47,IRON,.5)
        m.block(573,cy,139,5,45,4,IRON,.55)
    for i in range(11):
        y=(i-5)*17
        h=sqrt(96**2-y*y)
        m.block(593,CENTER+y,210+h/2,6,13,h,GLASS)
    # Raised lattice. Each bar terminates in a four-sided forged point.
    for i in range(9):
        y=CENTER+(i-4)*26
        m.block(154,y,308,13,11,136,IRON,1.1)
        m.block(154,y,242,15,14,7,BRONZE,1.)
        for j in range(4):
            ends=[(154+8*cos(t),y+8*sin(t),240) for t in (j*pi/2,(j+1)*pi/2)]
            m.panel(ends+[(154,y,216)],IRON,(cos((j+.5)*pi/2),sin((j+.5)*pi/2),-.25))
    for z in range(255,339,27):
        m.block(148,CENTER,z,12,241,10,IRON,.85)
        for i in range(9):
            m.stud(142,CENTER+(i-4)*26,z,3.15)
    return m

def roof():
    m=Masonry(1337)
    # Lead rolls follow the hips and continue down the flared copper skirts.
    def slope(origin,normal,across,levels,n):
        def point(k,t,rise=0):
            z,depth,w=levels[k]
            return offset(offset(offset(origin,normal,depth+rise),across,w*t),Z,z)
        for k in range(len(levels)-1):
            outward=offset(normal,Z,.48)
            for j in range(n):
                a,b=j*2/n-1,(j+1)*2/n-1
                m.panel([point(k,a),point(k,b),point(k+1,b),point(k+1,a)],COPPER,outward)
            for j in range(n+1):
                t=j*2/n-1
                kind=BRONZE if j in (0,n) else IRON
                w=2.4 if kind==BRONZE else 1.38
                ridge=[point(l,t,w*1.4) for l in [k,k+1]]
                for s in [-1,1]:
                    feet=[offset(point(l,t),across,s*w) for l in [k,k+1]]
                    m.panel([feet[0],feet[1],ridge[1],ridge[0]],kind,offset(outward,across,s))
    for y in [475,955]:
        for z,d,w,h,kind in [(458,326,287,11,IRON),(465,339,307,5,BRONZE),(471,350,313,7,COPPER)]:
            m.block(221,y,z,d,w,h,kind,1.5)
        rings=[(474,171,155),(491,145,129),(536,106,90),(612,46,30),(637,21,5)]
        for sign in [-1,1]:
            slope((221,y,0),(sign,0,0),Y,rings,10)
            slope((221,y,0),(0,sign,0),X,[(z,b,a) for z,a,b in rings],10)
        m.block(221,y,637,49,17,9,BRONZE,1)
        for z,h,rad in [(657,39,3),(644,7,10),(654,7,6),(672,7,5)]:
            m.cylinder((221,y,z),rad,h,BRONZE,n=8)
        for d in [-1,1]:
            m.bar(221,y-7,682,y,682+12*d,4,5,BRONZE)
            m.bar(221,y+7,682,y,682+12*d,4,5,BRONZE)
    slope((221,CENTER,0),FRONT,Y,[(457,170,146),(468,149,153),(528,88,167)],11)
    slope((221,CENTER,0),(1,0,0),Y,[(457,155,146),(468,125,153),(528,-88,167)],11)
    m.block(134,CENTER,528,17,323,6,BRONZE,1)
    # Stepped copper gable over the royal seal.
    for s in [-1,1]:
        ps=[(45,CENTER,457),(45,CENTER+75*s,457),(45,CENTER,514)]
        m.panel(ps,IRON,FRONT)
        m.bar(44,CENTER+75*s,457,CENTER,514,6,8,BRONZE)
        m.panel([ps[1],ps[2],(134,CENTER,531),(134,CENTER+75*s,528)],COPPER,(0,s,1))
    m.stud(42,CENTER,476,15,BRONZE)
    m.stud(32,CENTER,476,10,IRON)
    for j in range(4):
        a=pi*j/4
        b=12 if j%2==0 else 8
        m.bar(26,CENTER-b*cos(a),476-b*sin(a),CENTER+b*cos(a),476+b*sin(a),2.3,3,BRONZE)
    return m

def window(m,x,y,z,r,h):
    # Tall, recessed lancet with stone surround, mullions and a radial fanlight.
    m.block(x+7,y,z+h/2,15,2*r+16,h+7,MORTAR)
    m.arch(x-8,y,z+h,r,r+12,26,9,DRESS,.75,4)
    for side in [-1,1]:
        for i in range(4):
            m.block(x+4,y+side*(r+6),z+(i+.5)*h/4,23,12,h/4-.8,DRESS,1)
    m.block(x-1,y,z-6,35,2*r+38,11,DRESS,1.7)
    for i in range(7):
        a=(i-3)*r/3.5
        top=h+sqrt(r*r-a*a)*.95
        m.block(x-2,y+a,z+top/2,4,r/3.5+.2,top,GLASS)
    for i in [-1,0,1]:
        a=i*r*.52
        top=h+sqrt(r*r-a*a)
        m.block(x-7,y+a,z+top/2,6,5,top,IRON,.45)
    for i in [0,.5,1]:
        m.block(x-7,y,z+i*h,7,r*2,5,IRON,.5)
    for s in [-1,1]:
        m.bar(x-9,y,z+h,y+s*r*.69,z+h+r*.69,4,4,IRON)
    m.stud(x-12,y,z+h,5)

def fittings():
    m=Masonry(713)
    window(m,88,956,252,38,89)
    window(m,91,956,139,16,44)
    # Pair of hanging hexagonal lanterns on scrolled wrought brackets.
    for y in (564,866):
        m.block(42,y,263,63,6,7,IRON,.7)
        m.block(75,y,246,9,17,61,IRON,1)
        for z in [228,266]:
            m.stud(69,y,z,4)
        for j in range(8):
            def curl(i):
                t=i*pi/16
                return (37+35*sin(t),225+35*cos(t))
            x1,z1=curl(j)
            x2,z2=curl(j+1)
            m.block((x1+x2)/2,y,(z1+z2)/2,5,hypot(x2-x1,z2-z1)+.5,5,IRON,.4,
                    (0,1,0),unit((x2-x1,0,z2-z1)))
        for z,rad,h,mat in [(254,2.7,24,IRON),(239,7,7,BRONZE),(234,13,6,IRON),
                            (229,19,5,IRON),(225,18,3,BRONZE),(204,14,39,LIGHT),
                            (185,17,4,BRONZE),(181,18,5,IRON),(177,11,5,IRON),(171,4,9,BRONZE)]:
            m.cylinder((12,y,z),rad,h,mat,n=8,lip=1.15)
        for j in range(8):
            a=j*pi/4
            m.cylinder((12+15*cos(a),y+15*sin(a),204),1.55,41,IRON,n=6)
        m.cylinder((12,y,212),15.9,2.5,IRON,n=8)
    return m

def standard():
    m=Masonry(991)
    y0=463
    m.bar(47,y0-87,419,y0+87,419,6,7,BRONZE)
    for s in [-1,1]:
        y=y0+80*s
        m.block(78,y,419,65,10,11,IRON,.8)
        m.stud(44,y,419,6)
        m.stud(46,y0+92*s,419,5)
    for a in [-54,-26,0,26,54]:
        m.block(43,y0+a,415,5,11,14,BRONZE,.65)
    def fold(i,j):
        u=i/36
        v=j/32
        w=abs(2*u-1)
        x=43+sin(6*pi*u+.9*v)*(4.7+2*v)+2.6*cos(14*pi*u+2*v)-9*v
        z=413-v*248-(1-w)*50*v**5+1.6*sin(6*pi*u)*v
        return (x,y0+126*(u-.5),z),(126*u,413-z)
    for i in range(36):
        for j in range(32):
            ps,uv=zip(*(fold(a,b) for a,b in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]))
            m.panel(ps,SILK,FRONT,.5,uv,(126,298))
        # Gilt fringe is part of the same moving fabric, with the same UVs at the hem.
        a,ua=fold(i,32)
        b,ub=fold(i+.74,32)
        fringe=7.+3.*cos(i*pi)
        m.panel([a,b,offset(b,Z,-fringe),offset(a,Z,-fringe)],SILK,FRONT,.5,
                [ua,ub,(ub[0],ub[1]+fringe),(ua[0],ua[1]+fringe)],(126,298))
    return m
