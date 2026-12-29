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
float distanceFade=saturate((Pos.x-2450.)/4100.);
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
        float salt=smoothstep(.36,.55,stain+grain*.85)*(.24+.76*(1.-smoothstep(16.,103.,Pos.z)));
        col=lerp(col,float3(.28,.249,.198),salt*.49);
        float wet=1.-smoothstep(25.,83.,Pos.z+grain*49.+(runoff-.3)*133.);
        float streak=1.-smoothstep(.126,.338,runoff+grain*.52);
        float soot=(1.-smoothstep(0.,48.,size.y-p.y))*(.3+.7*streak);
        if(Pos.x<900. && Pos.z<280.) {
            float sill=abs(abs(Pos.y-824.)-224.);
            float drip=exp(-abs(sill-43.)*.135)*(1.-smoothstep(54.,76.,Pos.z));
            soot+=.83*drip+.53*smoothstep(209.,253.,Pos.z);
        }
        col*=lerp(float3(1.,1.,1.),float3(.19,.36,.29),wet);
        col*=max(.13,1.-.49*streak-.72*soot-.25*(1.-smoothstep(.18,.32,stain)));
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
    // Painted clapboard.
    float lap=frac(p.y/14.);
    col=lerp(float3(.068,.081,.087),float3(.39,.31,.196),seed);
    col*=(.66+.34*smoothstep(0.,.24,lap)+.16*lap+grain*.53);
} else if(id==4.) {
    col=float3(.56,.461,.31)*(.48+stain+grain*.83+runoff*.48)*trim;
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
    // A vertical strip of the evening sky above the Charles. Large billows
    // and finer cloud edges share the same field, stretched along the horizon.
    struct Clouds {
        float noise(float2 uv) {
            float2 cell=floor(uv), f=frac(uv);
            f=f*f*(3.-2.*f);
            float4 a=dot(cell,float2(1.,113.))+float4(0.,1.,113.,114.);
            float4 n=frac(sin(a)*43758.545);
            return lerp(lerp(n.x,n.y,f.x),lerp(n.z,n.w,f.x),f.y);
        }
        float bank(float2 uv) {
            float sum=0.,w=.51;
            [unroll] for(int k=0;k<5;k++) {
                sum+=w*noise(uv);
                uv=mul(float2x2(1.61,-1.26,1.26,1.61),uv)+7.93;
                w*=.5;
            }
            return sum;
        }
    };
    Clouds c;
    float y=Pos.y,z=Pos.z;
    float altitude=saturate((z-480.)/865.);
    float dusk=exp(-abs(y-730.)*.00057);
    float3 low=lerp(float3(.32,.125,.09),float3(.984,.365,.135),dusk);
    float3 blue=float3(.017,.039,.121);
    glow=lerp(low,blue,smoothstep(.06,.97,altitude));
    float2 v=float2(y*.00131,z*.00367);
    float billow=c.bank(v+float2(8.34,13.71));
    float body=c.bank(v+billow*.82);
    float bank=body+.097*billow;
    float rim=smoothstep(.468,.565,bank)*(1.-smoothstep(.552,.62,bank));
    float3 cloud=lerp(float3(.126,.071,.112),float3(.023,.026,.079),altitude);
    glow=lerp(glow,cloud,smoothstep(.473,.680,bank)*.88);
    glow+=rim*float3(.39,.128,.044)*(.33+.84*dusk)*(1.-.77*altitude);
    // Two wooded ridges in the haze, peaking beyond the ship masts.
    float range=c.bank(float2(y*.00124,27.));
    float ridge=451.+257.*range+54.*c.bank(float2(.0078*y,15.))+17.*c.noise(float2(y*.15,13.));
    float haze=1.-smoothstep(0.,171.,ridge-z);
    float3 granite=lerp(float3(.112,.082,.145),float3(.205,.117,.142),haze);
    granite+=dusk*float3(.162,.069,.024)+.065*(billow-.48);
    glow=lerp(glow,granite,1.-smoothstep(-18.,10.,z-ridge));
    float hill=303.+271.*c.bank(float2(y*.0019,9.))+51.*c.bank(float2(y*.013,2.))+14.*c.noise(float2(y*.115,7.));
    float3 foothill=lerp(float3(.057,.054,.133),float3(.144,.097,.139),smoothstep(0.,156.,hill-z));
    glow=lerp(glow,foothill+.051*(body-.43),1.-smoothstep(-9.,7.,z-hill));
    col=0.;
}
if(id!=11.) {
    float farBank=smoothstep(1600.,3100.,Pos.x);
    if(id==4. && Pos.z<530.) col*=lerp(1.,.42,farBank);
    if(id==7.) glow*=lerp(1.,.72,farBank);
    // Keep a little skylight in shadow, with deeper occlusion at the eaves.
    float cavity=id<=3. ? .34+.66*smoothstep(0.,min(83.,size.y*.33),size.y-p.y) : 1.;
    glow+=col*float3(.038,.052,.082)*cavity;
    if(id==0.) glow+=float3(.012,.005,.003)*cavity*farBank;
    glow=lerp(glow,float3(.043,.057,.135),.81*distanceFade);
    col*=1.-.88*distanceFade;
}
Light=glow;
return col;
