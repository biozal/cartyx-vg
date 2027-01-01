// 1840s Boston gritty Retina-sharp street, mud, gutter, puddle, soil & grass finishes (cm).
if (id==12.) {
    // Uneven worn granite cobbles with dark muddy mortar joints, carriage ruts, damp gutters & 1840s street grime!
    float2 v=Pos.yx + float2(grain,stone)*2.1;
    float2 u=v/float2(24.,14.5);
    u.x+=floor(u.y)*.5 + sin(floor(u.y)*1.7)*.12;
    float2 g=floor(u);
    float rnd=frac(52.982*frac(dot(g,float2(.06711,.005837))));
    float2 f=frac(u)-.5;
    float2 edgeDist=abs(f)*float2(24.,14.5)-float2(8.8,4.1);
    float gap=2.85-length(max(edgeDist,0.))-min(max(edgeDist.x,edgeDist.y),0.)+grain*2.5;
    float crown=smoothstep(.45,2.25,gap);

    // Multi-scale 1840s dirt, mud patches, horse-wagon silt & damp puddles across all streets
    float dirtBig=Texture2DSample(Stone,StoneSampler,Pos.xy/680.).r;
    float dirtMed=Texture2DSample(Stone,StoneSampler,Pos.xy/210.+float2(.37,.61)).r;
    float silt=saturate(smoothstep(.26,.74,dirtBig*.65+dirtMed*.55+grain*.3));

    // Wheel-track grime & mud ruts weaving organically along streets (both X & Y directions!)
    float rutX=exp(-pow(sin(Pos.y*.0048+sin(Pos.x*.0009)*1.3),2.)*18.);
    float rutY=exp(-pow(sin(Pos.x*.0042+sin(Pos.y*.0008)*1.4),2.)*18.);
    float wheelRut=saturate(max(rutX,rutY)*(.55+.45*dirtMed));

    // Gritty worn granite setts darkened by coal dust, mud & damp harbor air
    float3 granite=lerp(float3(.062,.058,.062),float3(.205,.156,.114),rnd);
    granite*=.50+stone*1.05+grain*.90+stain*.65;
    // Mud & manure-stained joints + smeared mud across worn cobble edges
    float3 mudCol=lerp(float3(.048,.036,.024),float3(.115,.082,.048),dirtMed);
    float mudCover=saturate((1.-crown)*.82 + silt*.42 + wheelRut*.34);
    col=lerp(granite,mudCol,mudCover*.72);

    // Occasional scattered damp straw / harbor grit flecks
    float gritHash=frac(sin(dot(floor(Pos.xy/16.),float2(12.9898,78.233)))*43758.5453);
    if(gritHash>.945 && crown<.85) col=lerp(col,float3(.24,.18,.085),.45);

    // Standing damp puddles & rain-soaked cobbles (amplified during Drizzle/Rain/Downpour!)
    float puddle=smoothstep(.54,.72,dirtBig*.55+stain*.55+wheelRut*.24);
    float wet=saturate(puddle*.78 + wheelRut*.22 + RainAmt*.86);
    col*=lerp(1.,.48,wet*.85);

    // Subtle rain ripple rings in puddles & wet cobbles when raining
    float2 rainRip=0.;
    if(RainAmt>.02) {
        [unroll] for(int ri=0;ri<2;ri++) {
            float2 rp=Pos.xy*(ri==0?.021:.034)+float2(ri*6.1,ri*14.7);
            float2 rc=floor(rp),rf=frac(rp)-.5;
            float rs=frac(sin(dot(rc,float2(127.1,311.7)))*43758.5);
            float rt=frac(Clock*(2.0+.5*ri)+rs);
            float2 dv=rf-(frac(float2(rs*7.3,rs*19.1))-.5)*.45;
            float rd=length(dv);
            float rw=sin((rd-rt*.48)*38.)*exp(-abs(rd-rt*.48)*13.)*(1.-rt)*smoothstep(.03,.18,rd);
            rainRip+=normalize(dv+1e-4)*rw*RainAmt*wet*.72;
        }
    }
    Relief=normalize(float3(((1.-crown)*sign(f)*smoothstep(-1.8,2.,edgeDist)*.62+relief*1.15)*(1.-wet*.72)+rainRip,1.));
    FinishRoughness=lerp(.84,.13,wet);
} else if (id>=13. && id<=16.) {
    // Weathered 1840s striped canvas awnings (soot-kissed hems & rain-streaked cloth)
    float3 paint=id==13.?float3(.66,.47,.24):id==14.?float3(.31,.036,.022):id==15.?float3(.026,.082,.138):float3(.108,.144,.064);
    col=paint*(.70+grain*.85+runoff*.40)*(.50+.50*smoothstep(.25,1.7,lip));
    col*=1.-.18*smoothstep(.4,.95,stain);
    Relief=normalize(float3(relief*.58,1.));
} else if (id==17.) {
    col=lerp(float3(.032,.06,.04),float3(.26,.208,.052),seed)*(.47+runoff+grain);
} else if (id==18.) {
    col=float3(.54,.36,.098)*(.86+grain+stone*.42);
    glow=col*.49;
} else if (id==19.) {
    col=float3(.72,.59,.34)*(.87+grain);
    glow=col*.24;
} else if (id==20.) {
    col=lerp(float3(.083,.033,.013),float3(.35,.16,.033),seed)*(.63+grain);
    col*=.18;
} else if (id==21.) {
    col=float3(.215,.334,.31)*(.92+grain);
    FinishRoughness=.29;
} else if (id==25.) {
    // Rich dark damp earth & root mulch for recessed tree pits & churchyard soil!
    float d1=Texture2DSample(Stone,StoneSampler,Pos.xy/95.).r;
    float d2=Texture2DSample(Stone,StoneSampler,Pos.xy/28.+float2(.19,.47)).r;
    col=lerp(float3(.042,.028,.016),float3(.118,.082,.046),saturate(d1*.65+d2*.55+grain*.3));
    col*=lerp(1.,.55,RainAmt*.8);
    Relief=normalize(float3(relief*1.45,1.));
    FinishRoughness=lerp(.94,.42,RainAmt);
} else if (id==26.) {
    // Natural patchy New England grass & moss turf around tree pits, King's Chapel Burying Ground & Boston Common!
    float g1=Texture2DSample(Stone,StoneSampler,Pos.xy/165.).r;
    float g2=Texture2DSample(Stone,StoneSampler,Pos.xy/34.+float2(.51,.23)).r;
    float3 turf=lerp(float3(.042,.092,.032),float3(.125,.168,.048),saturate(g1*.6+g2*.55));
    float3 earth=float3(.078,.056,.032);
    col=lerp(earth,turf,smoothstep(.24,.68,g1+.22*g2));
    col*=lerp(1.,.68,RainAmt*.6);
    Relief=normalize(float3(relief*1.2,1.));
    FinishRoughness=lerp(.88,.48,RainAmt);
}

if (id==23.) {
    float wave=sin(Clock*5.+seed*18.)*.19+sin(Clock*13.+seed*5.)*.11;
    col=float3(.46,.051,.008);
    glow=lerp(float3(2.4,.94,.14),float3(.71,.08,.003),saturate(t.y+wave))*(.82+wave);
}
