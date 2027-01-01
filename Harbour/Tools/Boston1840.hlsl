// Centimetres on each panel. Use the stone and oak from the naval gate and pier.
float id=round(Finish.x),seed=Finish.y;
float2 p=Tile*256., size=max(Dimensions*256.,.001);
float2 t=p/size;
float2 edge=min(p,size-p);
float lip=min(edge.x,edge.y);
float grain=Texture2DSample(Stone,StoneSampler,p/138.+seed).r-.30;
float3 oak=Texture2DSample(Oak,OakSampler,p/float2(210.,142.)+seed).rgb;
// Pitted faces, rain streaks and chipped edges keep separate scales.
float2 coord=p+seed*97.;
float stone=Texture2DSample(Stone,StoneSampler,coord/58.).r;
float runoff=Texture2DSample(Stone,StoneSampler,coord/float2(90.,394.)).r;
float stain=Texture2DSample(Stone,StoneSampler,coord/346.).r;
float2 relief=stone-float2(Texture2DSample(Stone,StoneSampler,(coord+float2(1.,0.))/58.).r,
                            Texture2DSample(Stone,StoneSampler,(coord+float2(0.,1.))/58.).r);
Relief=normalize(float3(relief*.35,1.));
float3 col=float3(.33,.12,.052);
float3 glow=0.;
FinishRoughness=.73;
float distanceFade=0.0;
float trim=.68+.32*smoothstep(.1,1.6,lip);
if(id==0. || id==1. || id==2.) {
    // Flemish bond, ashlar foundations and overlapping cedar shingles.
    float2 scale=id==0.?float2(34.,8.5):id==1.?float2(54.,24.):float2(21.,16.);
    float2 cell=(p+(id==0.?float2(1.2*grain,.86*grain+.3*sin(.048*p.x+seed)):0.))/scale;
    cell.x+=.5*fmod(floor(cell.y),2.);
    float2 f=frac(cell);
    float2 block=floor(cell);
    if(id==0.) {
        float split=.657+.035*sin(17.3*block.y+seed);
        float header=step(split,f.x);
        block.x=2.*block.x+header;
        f.x=(f.x-header*split)/lerp(split,1.-split,header);
        scale.x*=lerp(split,1.-split,header);
    }
    float2 d=min(f,1.-f)*scale;
    float joint=min(d.x,d.y);
    float n=frac(52.982*frac(dot(block,float2(.06711,.005837))+seed));
    float weather=.69+.52*n+grain*1.3;
    if(id==0.) {
        float fired=frac(n*4.45+seed*1.61);
        float3 clay=lerp(float3(.104,.033,.026),float3(.448,.119,.048),lerp(n,.395,.51*step(1500.,Pos.x)));
        clay=lerp(clay,float3(.31,.177,.109),smoothstep(.71,1.,fired)*.74);
        float chip=1.62*(stone-.31)+grain*.68;
        float face=smoothstep(.19,1.14,joint+chip+(n-.5)*.62);
        float2 bevel=(2.*step(.5,f)-1.)*(1.-smoothstep(.12,2.15,d+chip));
        Relief=normalize(float3(.73*bevel+relief*1.17,1.));
        float3 mortar=float3(.152,.127,.094)*(.49+stone+grain*1.12);
        col=lerp(mortar,clay*(.42+stone*1.7+grain*.83),face);
        float salt=smoothstep(.34,.55,stain+grain*.85)*(.32+.68*(1.-smoothstep(16.,135.,Pos.z)));
        col=lerp(col,float3(.26,.228,.182),salt*.52);
        // 1840s carriage mud-splash & damp grime along lower 135 cm of every brick wall + coal soot!
        float splash=1.-smoothstep(18.,135.,Pos.z+grain*55.+(runoff-.3)*125.);
        float streak=1.-smoothstep(.12,.36,runoff+grain*.55);
        float soot=(1.-smoothstep(0.,62.,size.y-p.y))*(.38+.62*streak);
        col=lerp(col,float3(.085,.068,.048),splash*.48);
        col*=max(.14,1.-.54*streak-.76*soot-.30*(1.-smoothstep(.18,.36,stain)));
    } else if(id==1.) {
        Relief=normalize(float3(relief*1.4,1.));
        col=float3(.24,.224,.207)*weather*(.42+.58*smoothstep(.3,1.95,joint));
        col*=.45+.55*smoothstep(-78.,22.,Pos.z+grain*38.);
    } else {
        Relief=normalize(float3(relief*.46+float2(0.,.42*smoothstep(.8,1.,f.y)),1.));
        col=lerp(float3(.029,.054,.082),float3(.104,.155,.169),seed)*weather;
        col*=.52+.48*smoothstep(.1,1.72,joint);
        col+=float3(.042,.061,.076)*smoothstep(.82,.985,f.y);
    }
    col*=.42+.58*smoothstep(0.,min(48.,size.y*.28),edge.y);
    if(id==2.) col*=.76+.65*runoff;
} else if(id==3.) {
    // Weathered 1840s painted clapboard with lower mud-splash, rain streaks & coal soot.
    float lap=frac(p.y/14.);
    col=lerp(float3(.062,.074,.079),float3(.36,.285,.182),seed);
    col*=(.64+.36*smoothstep(0.,.24,lap)+.16*lap+grain*.56);
    float cSplash=1.-smoothstep(15.,120.,Pos.z+grain*45.+(runoff-.3)*110.);
    float cGrime=1.-smoothstep(.14,.38,runoff+grain*.5);
    col=lerp(col,float3(.078,.062,.044),cSplash*.44);
    col*=max(.24,1.-.38*cGrime-.24*(1.-smoothstep(.20,.38,stain)));
} else if(id==4.) {
    col=float3(.56,.461,.31)*(.48+stain+grain*.83+runoff*.48)*trim;
} else if(id==5.) {
    col=(oak*.61+.008)*trim;
} else if(id==6.) {
    col=float3(.014,.049,.049)*(.76+oak.r)*trim;
} else if(id==7.) {
    // A tiny room for the distant windows. Hold light and curtain placement
    // continuous across all twelve panes, with a separate glint on each pane.
    float2 q=t*2.-1.;
    float2 panes=float2(3.,4.);
    if(size.x>size.y*1.25) panes=float2(4.,1.);
    float2 uv=t*panes;
    float2 bars=abs(frac(uv+.5)-.5);
    float2 aa=max(fwidth(uv)*.59,.015);
    float2 openPane=smoothstep(.022-aa,.036+aa,bars);
    float openGlass=openPane.x*openPane.y;
    if(panes.y>1.) openGlass*=smoothstep(.008,.046,abs(q.y));
    float room=frac(seed*43.09);
    float signedX=q.x*sign(.45-room);
    float curtainWidth=lerp(.82,.14,frac(13.7*seed));
    float drape=signedX-.24*cos(3.0*q.y+.94);
    float linen=smoothstep(curtainWidth-.058,curtainWidth+.014,drape);
    float fold=.63+.19*sin(drape*23.)+.085*cos(drape*40.);
    float shelf=step(.29,q.y)*step(.55,-signedX);
    float sill=1.-smoothstep(-.72,-.66,q.y);
    float row=frac(seed*24.72);
    float book=step(signedX,-.06)*step(q.y,-.42+.11*floor(row*2.3))*step(-.65,q.y);
    float upright=step(abs(signedX+.24),.117)*step(q.y,.37)*step(-.65,q.y);
    float bottle=(1.-smoothstep(.107,.165,abs(signedX-.36)))*step(q.y,-.24);
    float wick=.33*sin(42.*seed)-.29;
    float detail=lerp(book,bottle,step(.5,row))+upright*step(.72,row);
    if(panes.y==1.) detail=0.;
    float2 delta=float2(signedX-wick,q.y+.28);
    float fire=saturate(1.15*seed+.04)*smoothstep(.14,.43,seed);
    float flicker=1.+.026*sin(Clock*3.1+seed*22.)+.014*cos(Clock*7.21+seed*24.);
    float falloff=.068+.93*exp(-dot(delta,delta)*2.6);
    float scene=falloff*(1.-.88*saturate(max(shelf,sill)+detail));
    float through=lerp(scene,(.24+falloff*.66)*fold,linen);
    float tip=exp(-dot(delta*float2(12.,7.),delta*float2(12.,7.)));
    float3 lamp=float3(1.,.405,.106)*(through+tip*(1.-linen)*1.25)*fire*flicker;
    float paneSeed=frac(dot(floor(uv),float2(.371,.162))+seed);
    float3 skyRefl=lerp(float3(.013,.027,.066),HorizonCol.rgb*.22,.65);
    float3 reflection=skyRefl*(.28+.63*t.y+.5*paneSeed);
    float aperture=smoothstep(.0,.95,lip)*openGlass;
    col=lerp(float3(.29,.245,.184),float3(.006,.011,.019),aperture);
    glow=(lamp*lerp(.06,1.,LampAmt)+reflection)*aperture;
    Relief=float3(0.,0.,1.);
} else if(id==8.) {
    col=float3(.009,.009,.013);
} else if(id==9.) {
    col=float3(.74,.381,.083)*(.84+grain);
    glow=col*.28;
} else if(id==10.) {
    col=float3(.54,.17,.027);
    glow=float3(3.3,1.12,.18)*(.7+.42*sin(t.y*3.14))*lerp(.08,1.,LampAmt);
} else if(id==24.) {
    // High-definition 4x4 illustrated Boston door atlas (6 crisp + 6 weathered + 4 native hero finishes).
    // Seed encodes slot (0..15) + colorId * 16 (0=native, 1..8=8 authentic colonial finishes).
    float code=round(seed);
    float colorId=floor(code/16.);
    float slot=clamp(code-colorId*16.,0.,15.);
    float sCol=fmod(slot,4.);
    float sRow=floor(slot/4.);
    float2 doorT=saturate(t);
    float2 cellUV=lerp(float2(4.5/512.,4.5/512.),float2(507.5/512.,507.5/512.),float2(doorT.x,1.-doorT.y));
    float2 atlasUV=(float2(sCol,sRow)+cellUV)*.25;
    float4 doorTex=Texture2DSample(Doors,DoorsSampler,atlasUV);
    float2 dStep=float2(1.4/2048.,1.4/2048.);
    float3 dRx=Texture2DSample(Doors,DoorsSampler,atlasUV+float2(dStep.x,0.)).rgb;
    float3 dRy=Texture2DSample(Doors,DoorsSampler,atlasUV+float2(0.,dStep.y)).rgb;
    float dL0=dot(doorTex.rgb,float3(.299,.587,.114));
    float dLx=dot(dRx,float3(.299,.587,.114));
    float dLy=dot(dRy,float3(.299,.587,.114));
    Relief=normalize(float3((dL0-dLx)*2.2,(dLy-dL0)*2.2,1.));
    float mask=doorTex.a;
    bool isGlass=mask>.90;
    bool isBrass=!isGlass && mask>.76;
    bool isIron=!isGlass && !isBrass && mask>.55;
    bool isChip=!isGlass && !isBrass && !isIron && mask>.30;
    col=doorTex.rgb;
    if(!isGlass && !isBrass && !isIron && !isChip && colorId>=1.) {
        float baseLums[16]={.0198,.0458,.0475,.0515,.0853,.0455,.0223,.0499,.0527,.0556,.1068,.0484,.1107,.0490,.2149,.1833};
        float baseLum=baseLums[int(slot)];
        float bodyL=dot(doorTex.rgb,float3(.2126,.7152,.0722));
        float shade=pow(clamp(bodyL/max(baseLum,.012),.08,2.55),.92);
        float3 target=float3(.145,.082,.042);
        if(colorId==2.) target=float3(.084,.033,.014);
        else if(colorId==3.) target=float3(.148,.022,.016);
        else if(colorId==4.) target=float3(.022,.054,.098);
        else if(colorId==5.) target=float3(.018,.019,.021);
        else if(colorId==6.) target=float3(.017,.064,.033);
        else if(colorId==7.) target=float3(.245,.136,.034);
        else if(colorId==8.) target=float3(.102,.126,.142);
        // Blend subtle salt-oak micro grain so recolored finishes breathe like hand-painted wood.
        col=target*shade*(.88+.24*oak.r);
    }
    // Recessed doorway AO along jambs and sill.
    float doorAO=.74+.26*smoothstep(.0,3.2,lip);
    if(isGlass) {
        // Real parallax room interior, pleated curtains and dusk reflections matching the adjacent shop windows.
        bool isTavern=(slot==3. || slot==9.);
        float vImg=1.-doorT.y;
        float2 gUV=isTavern
            ? saturate(float2((doorT.x-.339)/(.661-.339),(.425-vImg)/(.425-.296)))
            : saturate(float2((doorT.x-.225)/(.781-.225),(.575-vImg)/(.575-.139)));
        float dSeed=frac(sin(floor(Pos.y/180.)*12.9898+floor(Pos.x/200.)*78.233)*43758.5453);
        float2 gq=gUV*2.-1.;
        float gRev=sign(dSeed-.5);
        gq.x*=gRev;
        float2 gRoom=gq+clamp((Pos.yz-Viewer.yz)/max(Pos.x-Viewer.x,300.),-1.,1.)*float2(.40,.25);
        // Deep dim shop interior: back wall, timber framing, shelves, wares and soft ambient warmth (no candle blob on glass).
        float gCeiling=step(.82,gRoom.y);
        float gTimber=1.-.42*step(.68,abs(gRoom.x))-.32*gCeiling;
        float gDepth=.24+.28*(1.-abs(gRoom.x)*.45)+.18*gRoom.y;
        float gWarmth=isTavern ? .62 : lerp(.18,.52,frac(dSeed*7.31));
        float3 gInside=lerp(float3(.018,.020,.024),float3(.52,.25,.095),gDepth*gWarmth)*gTimber;
        // Parallax interior furnishings: counter, shelf, books/bottles silhouettes.
        float gCounter=1.-smoothstep(-.58,-.51,gRoom.y);
        float gShelf=step(.28,gRoom.x)*step(.22,gRoom.y)*step(gRoom.y,.29);
        float gRow=floor((gRoom.x-.30)*8.);
        float gWares=step(.31,gRoom.x)*step(.29,gRoom.y)*step(gRoom.y,.46+.20*frac(gRow*13.7+dSeed))*step(.14,frac(gRoom.x*8.));
        float gBottle=step(abs(gRoom.x+.42),.065)*step(-.54,gRoom.y)*step(gRoom.y,-.16);
        float gObjects=saturate(gCounter*.88+gShelf*.85+gWares*.82+gBottle*.85);
        gInside*=1.-gObjects;
        // Pleated linen curtains: some shops have side-tied drapes or lower cafe curtains, others open clear glass.
        float gCurtainType=frac(dSeed*3.91);
        float gLinen=0.;
        float gFolds=.68+.19*cos(gRoom.x*28.)+.11*cos(gRoom.x*53.);
        if(isTavern) {
            // Subtle dark tie-back curtain at outer edges of the tavern peep window.
            gLinen=smoothstep(.62,.68,abs(gRoom.x))*.75;
        } else if(gCurtainType<.42) {
            // Cafe curtain across the lower half/two-thirds of the door glass with pleated folds.
            float hem=-.05+.12*sin(gRoom.x*4.5+dSeed*6.);
            gLinen=1.-smoothstep(hem-.03,hem+.03,gUV.y*2.-1.);
        } else if(gCurtainType<.74) {
            // Side-drawn pleated drape (matching the neighboring shop windows).
            float sw=.34+.22*smoothstep(-1.,.5,gRoom.y)-.30*pow(gRoom.y+.12,2.);
            float edgeC=.26+.28*sin(dSeed*41.)+sw*.35;
            gLinen=smoothstep(edgeC,edgeC+.03,gRoom.x);
            gLinen=max(gLinen,smoothstep(.96-sw*.22,.99-sw*.22,-gRoom.x));
        }
        float3 gDrape=lerp(float3(.14,.12,.10),float3(.48,.31,.18),gWarmth)*gFolds;
        gInside=lerp(gInside,gDrape,gLinen);
        // Subtle dusk sky reflection varying pane-by-pane across the 3x3 or 5x3 glass grid.
        float2 gPanes=isTavern ? float2(5.,3.) : float2(3.,3.);
        float gPaneSeed=frac(dot(floor(gUV*gPanes),float2(.371,.162))+dSeed);
        float3 gRefl=lerp(float3(.042,.068,.134),HorizonCol.rgb*.48,.58)*(.22+.62*gUV.y+.32*gPaneSeed);
        gRefl*=.58+.40*smoothstep(-.25,.28,gq.y+sin(gUV.x*4.+dSeed)*.2);
        col=float3(.006,.010,.016);
        glow=gInside*lerp(.12,1.,LampAmt)+gRefl;
        Relief=float3(0.,0.,1.);
        FinishRoughness=.14;
    } else if(isBrass) {
        col=doorTex.rgb*1.16*doorAO;
        glow=col*.085;
        FinishRoughness=.24;
    } else if(isIron) {
        col=doorTex.rgb*.96*doorAO;
        FinishRoughness=.36;
    } else if(isChip) {
        col=doorTex.rgb*doorAO;
        FinishRoughness=.74;
    } else {
        col*=doorAO;
        FinishRoughness=(slot>=6. && slot<=11.) ? .66 : .48;
    }
}
// The sky has a dedicated unlit material and does not enter the shadow passes.
float outdoorMask=1.0;
float outRain=RainAmt*outdoorMask;
float outSnow=SnowAmt*outdoorMask;
if(outRain>.01 && id!=7. && id!=10. && id!=23. && id!=24.) {
    float rainWet=outRain*(id==2. ? .82 : (id==12. ? .55 : .42));
    col*=lerp(1.,.74,rainWet*.62);
    FinishRoughness=lerp(FinishRoughness,.18,rainWet);
}
if(outSnow>.01 && id!=7. && id!=10. && id!=23. && id!=24.) {
    float upMask=smoothstep(.26,.76,SurfNorm.z);
    float drift=smoothstep(.16,.68,stain+grain*.75+.28*upMask);
    float snowCov=saturate(upMask*(.42+.58*drift)*outSnow*(id==2. ? 1.22 : (id==12. ? .68 : 1.02)));
    if(id==12.) {
        // Keep wheel ruts and dark stone crowns peeking through snow on King Street.
        float rutKeep=smoothstep(.20,.64,stain+grain*.28+.18*stone);
        snowCov*=lerp(.32,1.,rutKeep);
    }
    col=lerp(col,float3(.76,.82,.91),snowCov);
    FinishRoughness=lerp(FinishRoughness,.62,snowCov);
}
float farBank=smoothstep(1600.,3100.,Pos.x);
if(id==4. && Pos.z<530.) col*=lerp(1.,.42,farBank);
if(id==7.) glow*=lerp(1.,.72,farBank);
// Keep a little skylight in shadow, with deeper occlusion at the eaves.
float cavity=id<=3. ? .34+.66*smoothstep(0.,min(83.,size.y*.33),size.y-p.y) : 1.;
glow+=col*AmbientTint.rgb*cavity;
if(id==0.) glow+=float3(.012,.005,.003)*cavity*farBank*lerp(.4,1.,LampAmt);
glow=lerp(glow,FogTint.rgb,.81*distanceFade);
col*=1.-.88*distanceFade;
Light=glow;
// Occlusion-gated HD-2D Foreground Cutaway (PlayerPos.w = smooth 0..1 cutaway alpha when Adam is occluded!):
// Dissolves ONLY foreground geometry strictly between Camera and Player; never touches open streets or floors!
float cutMask=1.0;
if(PlayerPos.w>.01 && Pos.x<PlayerPos.x-115. && Pos.z>PlayerPos.z+45.) {
    float3 camA=Viewer;
    float3 heroB=PlayerPos.xyz+float3(0.,0.,110.);
    float3 segAB=heroB-camA;
    float abLen2=max(dot(segAB,segAB),1.);
    float segT=saturate(dot(Pos-camA,segAB)/abLen2);
    if(segT>.04 && segT<.96) {
        float3 closest=camA+segAB*segT;
        float2 radial=float2((Pos.y-closest.y)/560.,(Pos.z-closest.z)/460.);
        float keep=lerp(1.0,smoothstep(.48,1.0,length(radial)),saturate(PlayerPos.w));
        int2 pix=int2(floor(Parameters.SvPosition.xy))&3;
        float bayer=(float(((pix.x^pix.y)&1)*8+(pix.y&1)*4+(((pix.x^pix.y)>>1)&1)*2+((pix.y>>1)&1))+.5)/16.;
        cutMask=(keep>bayer)?1.0:0.0;
    }
}
CutMask=cutMask;
return col;
