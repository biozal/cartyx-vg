// Centimetres on each panel. Use the stone and oak from the naval gate and pier.
float id=round(Finish.x),seed=Finish.y;
float2 p=Tile*256., size=max(Dimensions*256.,.001);
float2 t=p/size;
float2 edge=min(p,size-p);
float lip=min(edge.x,edge.y);
float grain=Texture2DSample(Stone,StoneSampler,p/138.+seed).r-.30;
float3 oak=Texture2DSample(Oak,OakSampler,p/float2(210.,142.)+seed).rgb;
float3 col=float3(.33,.12,.052);
float3 glow=0.;
float distanceFade=saturate((Pos.x-2450.)/4100.);
float trim=.68+.32*smoothstep(.1,1.6,lip);
if(id==0. || id==1. || id==2.) {
    // Flemish bond, ashlar foundations and overlapping cedar shingles.
    float2 scale=id==0.?float2(34.,8.5):id==1.?float2(54.,24.):float2(21.,16.);
    float2 cell=p/scale;
    cell.x+=.5*fmod(floor(cell.y),2.);
    float2 f=frac(cell);
    if(id==0.) cell.x=f.x<.658?floor(cell.x)+f.x/.658:floor(cell.x)+1.+(f.x-.658)/.342;
    f=frac(cell);
    float2 d=min(f,1.-f)*scale;
    float joint=min(d.x,d.y);
    float n=frac(52.982*frac(dot(floor(cell),float2(.06711,.005837))+seed));
    float weather=.69+.52*n+grain*1.3;
    if(id==0.) {
        col=lerp(float3(.195,.044,.025),float3(.377,.128,.068),seed)*weather;
        col=lerp(float3(.278,.236,.195)*(.83+grain),col,smoothstep(.19,.96,joint+grain));
    } else if(id==1.) {
        col=float3(.24,.224,.207)*weather*(.42+.58*smoothstep(.3,1.95,joint));
        col*=.45+.55*smoothstep(-78.,22.,Pos.z+grain*38.);
    } else {
        col=lerp(float3(.029,.054,.082),float3(.104,.155,.169),seed)*weather;
        col*=.52+.48*smoothstep(.1,1.72,joint);
        col+=float3(.042,.061,.076)*smoothstep(.82,.985,f.y);
    }
    col*=.63+.37*smoothstep(0.,min(48.,size.y*.28),edge.y);
} else if(id==3.) {
    // Painted clapboard.
    float lap=frac(p.y/14.);
    col=lerp(float3(.068,.081,.087),float3(.39,.31,.196),seed);
    col*=(.66+.34*smoothstep(0.,.24,lap)+.16*lap+grain*.53);
} else if(id==4.) {
    col=float3(.68,.555,.377)*(.95+grain*.72)*trim;
} else if(id==5.) {
    col=(oak*.61+.008)*trim;
} else if(id==6.) {
    col=float3(.014,.049,.049)*(.76+oak.r)*trim;
} else if(id==7.) {
    // Sash windows with a meeting rail, small divided lights and worn putty.
    float2 q=t*2.-1.;
    float2 v=abs(q);
    float2 mullion=abs(frac(t*float2(3.,4.)+.5)-.5);
    float grille=min(mullion.x,mullion.y);
    float sash=min(smoothstep(.025,.065,grille),smoothstep(.027,.068,v.y));
    float inset=smoothstep(.6,2.1,lip);
    float2 lamp=q-float2(.43*sin(seed*53.),-.35);
    float fire=smoothstep(.19,.45,seed)*(.16+seed*.84)*exp(-1.52*dot(lamp,lamp));
    fire*=(1.-.72*smoothstep(.39,.87,q.x*sign(seed-.56)+.4*q.y))*(1.-.74*smoothstep(.51,.98,v.x));
    float3 warm=lerp(float3(.91,.226,.036),float3(1.,.56,.157),seed);
    col=lerp(float3(.24,.191,.127),float3(.008,.012,.03),sash*inset);
    glow=warm*fire*(.14+1.15*sash)*inset+float3(.009,.028,.066)*(.35+.65*t.y)*sash;
} else if(id==8.) {
    col=float3(.009,.009,.013);
} else if(id==9.) {
    col=float3(.74,.381,.083)*(.84+grain);
    glow=col*.28;
} else if(id==10.) {
    col=float3(.54,.17,.027);
    glow=float3(3.3,1.12,.18)*(.7+.42*sin(t.y*3.14));
} else if(id==11.) {
    // Twilight behind the higher streets.
    float mist=saturate((Pos.z-410.)/970.);
    float clouds=Texture2DSample(Stone,StoneSampler,Pos.yz/float2(5500.,750.)).r;
    float2 wisp=Pos.yz/float2(1840.,116.);
    float veil=sin(wisp.x*3.8+sin(wisp.y*1.4))+cos(wisp.y*3.1-wisp.x)+cos(wisp.y*1.24+wisp.x*2.7)+clouds;
    float dusk=exp(-abs(Pos.y+470.)*.00053);
    glow=lerp(float3(.386,.161,.101),float3(.016,.038,.119),saturate(mist+.10*(clouds-.26)));
    glow*=.65+.45*dusk;
    glow+=float3(.149,.055,.021)*dusk*smoothstep(1.1,2.8,veil)*(.93-.58*mist);
    col=0.;
}
if(id!=11.) {
    float3 ambient=lerp(float3(.16,.134,.135),float3(.225,.213,.28),distanceFade);
    float farBank=smoothstep(1600.,3100.,Pos.x);
    col*=lerp(1.,.52,farBank);
    if(id==4. && Pos.z<530.) col*=lerp(1.,.42,farBank);
    if(id==7.) glow*=lerp(1.,.68,farBank);
    glow+=col*ambient;
    if(id==0. || id==3.) {
        float height=1.-smoothstep(.0,.46,abs(t.y-.48));
        glow+=float3(.039,.015,.004)*height*farBank*(1.-distanceFade);
    }
    glow=lerp(glow,float3(.043,.057,.135),.81*distanceFade);
    col*=1.-.88*distanceFade;
}
Light=glow;
return col;
