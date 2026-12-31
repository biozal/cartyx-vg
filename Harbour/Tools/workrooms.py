"""Three cutaway workrooms. Each room owns the light falling on its furnishings."""
from math import sin,cos,pi
from ward import Ward, lamps, OAK, IRON, BRICK, BARK, STONE, PAPER, RED, BLUE, GREEN, GOLD, LINEN, GLASS, FIRE, SAGE, BRASS
from timber_mesh import Z
import signs
# Staged off the waterfront, beyond the edge of the water grid.
# 0 = Sail loft, 1 = Crown and Anchor Inn, 2 = Printing office, 3 = Boston Church sanctuary.
CENTRES=(-15400,-19900,-24400,-28900)

class Room(Ward):
    def candle(self,x,y,z,power=18):
        for bottom,h,r,k in [(0,5,11,GOLD),(5,8,4,GOLD),(13,14,3,LINEN),(27,7,2,FIRE)]:
            self.spar((x,y,z+bottom),(x,y,z+bottom+h),r,k,n=7)
        lamps.append((x-9,y,z+36,power,287))
    def bench(self,x,y,z,w=185,d=85):
        for i in [-1,1]:
            for j in [-1,1]:
                self.box((x+i*(d*.5-9),y+j*(w*.5-10),z*.5),(12,12,z),OAK)
        self.box((x,y,z-12),(d-12,w-13,12),BARK)
        self.box((x,y,z-4),(d,w,8),OAK)
    def chair(self,x,y,face_y=1):
        # Colonial oak tavern/pub chair (seat z=48, backrest on -face_y side).
        for i in (-1,1):
            for j in (-1,1):
                self.box((x+i*18,y+j*18,24),(7,7,48),OAK)
        self.box((x,y,47),(44,44,6),BARK)
        by=y-face_y*20
        for i in (-1,1):
            self.box((x+i*18,by,74),(7,7,54),OAK)
        self.box((x,by,96),(42,6,11),BARK)
        self.box((x,by,76),(36,5,10),OAK)
    def pew_wide(self,x,cy,span_y=540):
        # Horizontal colonial church pew running left-to-right along Y (facing -X toward the nave & camera)
        # so seated characters sit side-by-side in full view with the carved oak backrest behind them at x+26!
        half=span_y*.5
        # Solid seat plank & recessed apron (seat z=48)
        self.box((x,cy,45),(42,span_y-12,6),OAK)
        self.box((x+4,cy,36),(34,span_y-16,12),BARK)
        # Support legs along the pew length
        for ly in (cy-half+12,cy-half*.35,cy+half*.35,cy+half-12):
            self.box((x+2,ly,22),(36,10,44),BARK)
        # Panelled oak backrest behind seated characters (at x+26)
        self.box((x+26,cy,52),(10,span_y-8,100),OAK)
        self.box((x+26,cy,104),(14,span_y+4,7),BARK)
        self.box((x+26,cy,54),(12,span_y-24,72),BARK)
        # Carved pew end cheek panels at the left and right ends (never blocking anyone's view!)
        for side in (-1,1):
            ey=cy+side*half
            self.box((x+6,ey,54),(56,12,108),OAK)
            self.box((x+6,ey,110),(60,15,7),BARK)
        # Low hymnal ledge on the back of the pew
        self.box((x+35,cy,66),(10,span_y-22,5),OAK)
    def hearth(self,y):
        self.box((439,y,314),(136,321,628),BRICK)
        self.box((352,y,99),(43,350,198),STONE)
        self.panel(328,y,14,259,139,IRON)
        for i in [-1,1]:
            self.box((311,y+146*i,103),(61,47,194),STONE)
        self.box((301,y,203),(89,387,26),BARK)
        self.box((272,y,7),(177,339,14),STONE)
        for i in range(13):
            x=282+self.rand.randrange(-25,23)
            cy=y+self.rand.randrange(-87,83)
            self.spar((x,cy,19),(x,cy+7,self.rand.randint(41,84)),12,23,1,5)
        for dx,z in [(246,22),(263,41)]: self.spar((dx,y-81,z),(dx,y+80,z+6),14,BARK,n=8)
        for j in [-1,1]: self.candle(309,y+j*131,217,11)
        signs.mount_interior_wall(self,354,y,316,156,120,'tavern_hearth',backing_w=0.72,backing_h=0.58)
        lamps.append((178,y,92,28,497))

    def rack(self,y,books):
        self.box((454,y,142),(33,278,284),BARK)
        for dy in [-133,133]:
            self.box((402,y+dy,137),(89,13,274),OAK)
        for i in range(5):
            z=19+i*62
            self.box((400,y,z),(95,276,9),OAK)
            if i==4: continue
            if books:
                dy=-123
                while dy<110:
                    w,h=self.rand.randint(7,22),self.rand.randint(29,54)
                    dye=self.rand.choice([RED,GREEN,SAGE,BLUE,BARK])
                    self.box((387,y+dy+w*.5,z+4+h*.5),(46,w-1,h),dye)
                    self.box((363,y+dy+w*.5,z+14),(2,w*.8,3),GOLD)
                    dy+=w
            else:
                for j in range(5):
                    x,cy=393,y-101+j*51
                    if self.rand.random()>.23:
                        k=self.rand.choice([BLUE,GREEN,BARK,IRON,SAGE])
                        self.spar((x,cy,z+5),(x,cy,z+37),12,k,10,8)
                        self.spar((x,cy,z+37),(x,cy,z+53),5,k,n=8)
                        self.spar((x,cy,z+49),(x,cy,z+54),6,GOLD,n=8)

    def shell(self,y,paint):
        # A slatted floor, two side walls and an open roof facing the camera.
        self.box((0,y,-29),(1120,2031,54),BARK)
        for i in range(50):
            cy=y-980+i*40
            joint=self.rand.uniform(-340,310)
            for a,b in [(-541,joint),(joint,514)]:
                self.box(((a+b)/2,cy,-6),(b-a-1,39,12),OAK)
        # A high beam across the cut wall blocks the sky above the interior.
        self.box((507,y,518),(48,2750,1040),BRICK)
        self.box((481,y,812),(27,2770,355),BARK)
        self.box((281,y,669),(435,2650,115),OAK)
        self.box((-250,y,-96),(1774,2750,156),BARK)
        self.box((-610,y,-16),(128,2630,51),OAK)
        lamps.append((-287,y,318,71,725))
        for i in [-1,1]:
            self.box((0,y+i*998,494),(1072,75,987),BRICK)
            self.box((-516,y+i*983,324),(72,99,670),OAK)
            self.box((-3,y+i*940,139),(1026,30,15),OAK)
        self.box((471,y,61),(51,1966,122),BARK)
        for j in range(-30,31):
            self.box((440,y+31*j,63),(11,28,124),OAK)
        for z in [18,127,442,606]:
            self.box((421,y,z),(88,1981,26),OAK)
        for j in [-2,-1,0,1,2]:
            cy=y+j*461
            self.box((417,cy,312),(70,52,624),OAK)
            for i in [-1,1]:
                self.spar((402,cy,344),(402,cy+i*133,443),12,OAK,n=4)
            self.box((113,cy,614),(646,32,47),OAK)
            if abs(j)==1:
                self.spar((106,cy,406),(106,cy,609),3,IRON)
                self.lamp(106,cy,339,1.49)
                lamps.append((77,cy,363,76,506))
        for j in [-1,1]:
            cy=y+j*229
            self.window(437,cy,193,153,202,True,.12)
            self.box((406,cy,297),(22,164,6),OAK)
            self.fixture(374,y+j*874,206,54)
        self.box((-489,y,1),(52,294,5),BARK)
        # Woven runner ending at the open fourth wall.
        for xsize,ysize,z,tint in [(558,981,.43,paint),(539,951,.73,LINEN),(515,932,1.01,paint)]:
            self.box((-135,y,z),(xsize,ysize,.42),tint)
        for j in range(-3,4):
            for i in range(-1,2):
                px=-136+i*133
                py=y+j*118
                for n in range(4):
                    w=(4-n)*10
                    for k in [-1,1]:
                        self.box((px,py+k*n*8,1.56),(w,8,.32),BARK if i else SAGE)
                self.box((px,py,1.83),(14,14,.34),LINEN)
        for j in range(-7,8):
            for dx in [-368,98]:
                self.box((dx,y+j*58,1.5),(18,22,.55),LINEN if j%2 else BARK)
        for j in [-1,1]:
            self.cask(-222,y+j*863)
            self.crate(-99,y+j*872)
            self.cask(-177,y+j*790,0,22)
            self.candle(-96,y+j*867,78,17)

def interior(index):
    y=CENTRES[index]
    m=Room(1713+index)
    m.shell(y,[BLUE,RED,GREEN,RED][index])
    if index==0:
        signs.mount_interior_rope(m,376,y,320,164,104,'sail_loft_interior',beam_z=430)
        for side in [-1,1]:
            for k in range(3):
                cy=y+side*(71+93*k)
                m.line((390,cy,437),(390,cy+side*71,437),3.3,98+27*k,BARK)
        m.bench(287,y,84,492,139)
        m.box((272,y,85),(129,289,3),PAPER)
        for i in range(3): m.spar((269+i*14,y-122,88),(269+i*14,y+126,88),2,BLUE)
        for dy in [-206,206]: m.candle(261,y+dy,84)
        for dy in [-760,601,746]:
            m.crate(157,y+dy,0,108)
            m.cask(263,y+dy)
        for dy in [-731,735]:
            m.spar((333,y+dy-155,423),(333,y+dy+155,423),10,OAK)
            for i in range(18):
                t=i*.7
                a=y+dy-146+i*16
                m.sheet([(333+16*sin(t),a,75),(333+16*sin(t+.7),a+16,75),
                         (333+11*sin(t+.7),a+16,422),(333+11*sin(t),a,422)],(-1,0,0),LINEN if i%6 else BLUE)
            m.line((310,y+dy-143,410),(310,y+dy+142,410),4,97,BARK)
        for i in range(4):
            z=19+39*i
            m.spar((180,y-593,z),(303,y-593,z),21,LINEN,n=11)
            m.spar((175,y-593,z),(181,y-593,z),7,OAK,n=9)
    elif index==1:
        m.hearth(y)
        for side in (-1,1):
            for k in range(4):
                m.cask(223,y+side*(670+k*71),0,29)
            for k in range(3):
                m.cask(217,y+side*(700+k*71),78,25)
        for i in (-1,1):
            m.bench(-264,y+594*i,49,102,67)
            m.candle(-244,y+608*i,51,9)
            m.spar((-270,y+572*i,50),(-270,y+572*i,71),8,OAK,n=8)
        m.rack(y-696,False)
        m.rack(y+695,False)
        for side in (-1,1):
            cy=y+side*579
            m.bench(141,cy,88,312,129)
            m.bench(11,cy,51,271,53)
            # Add wooden pub chairs beside each inn table so characters can sit at tables
            m.chair(-72,cy-72,face_y=1)
            m.chair(-72,cy+72,face_y=-1)
            m.candle(118,cy,88)
            for dy in (-101,96):
                m.spar((137,cy+dy,89),(137,cy+dy,95),22,PAPER,25,10)
                m.spar((104,cy+dy,89),(104,cy+dy,116),9,BARK,n=8)
            m.cask(329,y+side*322)
    elif index==2:
        m.rack(y-701,True)
        m.rack(y+706,True)
        m.press(246,y+506)
        m.press(229,y-532)
        signs.mount_interior_wall(m,376,y,316,162,108,'printer_interior',backing_w=0.78,backing_h=0.58,cord=True)
        m.bench(245,y,89,411,152)
        for j in range(-3,4):
            h=m.rand.randrange(4,37)
            m.box((233,y+49*j,89+h*.5),(65,42,h),PAPER)
            for k in range(7):
                m.box((253-k*6,y+49*j,89.5+h),(2,31,1),IRON)
        for dy in [-191,191]: m.candle(199,y+dy,89,33)
        m.crate(161,y-319,0,85)
    else:
        # Boston Church sanctuary (Room 4, Y = -28900):
        # Quiet colonial timber-and-brick nave with warm candlelight, raised chancel dais
        # and oak pulpit on the right (+Y), wide center aisle on the camera side (-X),
        # and four rows of dark oak pews facing +Y so seated characters face 3/4 toward the camera.
        # Raised oak chancel dais on the right (+Y)
        m.box((45,y+745,11),(680,420,22),OAK)
        m.box((45,y+528,6),(680,32,12),BARK)
        # Carved colonial oak pulpit & reading lectern
        m.box((125,y+675,72),(112,118,108),OAK)
        m.box((125,y+675,129),(126,132,10),BARK)
        m.box((96,y+675,137),(62,84,6),OAK)
        m.box((96,y+675,142),(44,62,4),PAPER)
        # Flanking brass sanctuary candelabras
        for dx,dy in [(240,595),(240,755),(35,610),(35,740)]:
            m.spar((dx,y+dy,22),(dx,y+dy,138),5,GOLD,3,8)
            m.spar((dx,y+dy,22),(dx,y+dy,30),16,GOLD,12,8)
            m.candle(dx,y+dy,138,24)
        # Warm stone & oak altar rail at chancel edge
        m.box((155,y+515,44),(240,12,88),OAK)
        m.box((155,y+515,90),(252,18,7),BARK)
        # Two long rows of horizontal wooden church pews running left-to-right along Y
        # so the player, Adam, Sandra and Joey sit side-by-side in full unobstructed camera view!
        # Front hero pew at X=+36 (Y = -280..+280), back pew at X=+230 (Y = -310..+310).
        m.pew_wide(36,y,560)
        m.pew_wide(230,y,620)
        # Warm sanctuary wall sconces along the back nave wall
        for sy in (-560,-280,0,280,560):
            m.candle(395,y+sy,176,22)
        # Quiet red-and-linen nave runner down the wide front aisle (X = -175)
        m.box((-175,y-30,1.2),(140,1420,.5),RED)
        m.box((-175,y-30,1.6),(116,1390,.4),LINEN)
        m.box((-175,y-30,1.9),(102,1376,.4),RED)
    return m

