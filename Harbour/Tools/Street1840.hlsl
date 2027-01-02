// 1840s Boston authentic uneven rounded glacial river-cobblestones (Acorn St. / Beacon Hill reference),
// worn red-brick sidewalks, muddy carriage gutters, puddles, soil & grass finishes (cm).
if (id==12.) {
    // True organic uneven rounded river-stone cobbles via 2-pass jittered Voronoi (NOT a uniform brick grid!).
    // Scale ~22 cm x 17 cm oval New England glacial cobbles with deep sandy-mud crevices & gleaming domed crowns.
    float2 warp=float2(grain,stone)*4.2 + float2(sin(Pos.y*.018),cos(Pos.x*.018))*2.4;
    float2 sp=(Pos.yx + warp)/float2(22.5,17.0);
    float2 ip=floor(sp), fp=frac(sp);
    float f1=8.0, f2=8.0;
    float2 bestCell=0., bestVec=0.;
    [unroll] for(int oy=-1; oy<=1; oy++) {
        [unroll] for(int ox=-1; ox<=1; ox++) {
            float2 nb=float2(ox,oy);
            float2 cid=ip+nb;
            float2 rnd2=frac(sin(float2(dot(cid,float2(127.1,311.7)),dot(cid,float2(269.5,183.3))))*43758.5453);
            // Irregular organic offset + slight stone size jitter
            float2 pt=nb + 0.14 + 0.72*rnd2 - fp;
            float d=dot(pt,pt);
            if(d<f1) { f2=f1; f1=d; bestCell=cid; bestVec=pt; }
            else if(d<f2) { f2=d; }
        }
    }
    float d1=sqrt(f1), d2=sqrt(f2);
    float edgeGap=d2-d1; // 0 right in the dirt crevice between stones, ~0.45 at stone crown!
    float stoneMask=smoothstep(0.055,0.23,edgeGap + (stone-.32)*0.12);
    float dome=saturate(1.0 - d1*1.45);

    // Rich geological color diversity per individual river cobble (matching boston-city-street.jpg!):
    // cool blue-grey granite, dark charcoal wet basalt, warm rust-tan quartz, pale grey-buff granite.
    float sRnd=frac(sin(dot(bestCell,float2(41.7,289.3)))*43758.5453);
    float sVar=frac(sRnd*17.31+0.23);
    float3 cobCol;
    if(sRnd<0.28)      cobCol=lerp(float3(.085,.098,.118),float3(.155,.168,.188),sVar); // blue-grey granite
    else if(sRnd<0.52) cobCol=lerp(float3(.042,.045,.052),float3(.088,.086,.084),sVar); // dark charcoal basalt
    else if(sRnd<0.78) cobCol=lerp(float3(.185,.122,.078),float3(.275,.198,.132),sVar); // warm rust/ochre river stone
    else               cobCol=lerp(float3(.215,.205,.188),float3(.315,.295,.262),sVar); // pale weathered granite
    // Subtle mineral speckling & dome shading on each rounded stone
    cobCol*=(0.68 + 0.58*stone + 0.42*grain)*(0.74 + 0.34*dome);

    // Multi-scale packed sandy-gravel, mud & carriage wheel-track grime between stones
    float dirtBig=Texture2DSample(Stone,StoneSampler,Pos.xy/680.).r;
    float dirtMed=Texture2DSample(Stone,StoneSampler,Pos.xy/190.+float2(.37,.61)).r;
    float silt=saturate(smoothstep(.28,.76,dirtBig*.62+dirtMed*.55+grain*.28));
    float rutX=exp(-pow(sin(Pos.y*.0048+sin(Pos.x*.0009)*1.3),2.)*16.);
    float rutY=exp(-pow(sin(Pos.x*.0042+sin(Pos.y*.0008)*1.4),2.)*16.);
    float wheelRut=saturate(max(rutX,rutY)*(.50+.50*dirtMed));

    float3 creviceCol=lerp(float3(.046,.038,.028),float3(.125,.102,.072),dirtMed*.75+grain*.4);
    col=lerp(creviceCol,cobCol,stoneMask);
    // Subtle mud wash & damp silt in ruts (preserving rounded stone crowns poking cleanly through!)
    col=lerp(col,creviceCol*.85,saturate(silt*.22 + wheelRut*.24)*(1.-dome*.65));

    // Occasional damp harbor grit / autumn leaf flecks tucked in the crevices
    float gritHash=frac(sin(dot(floor(Pos.xy/14.),float2(12.9898,78.233)))*43758.5453);
    if(gritHash>.955 && stoneMask<.45) col=lerp(col,float3(.26,.16,.065),.50);

    // Standing damp puddles & rain-soaked sheen (amplified in Drizzle/Rain/Downpour)
    float puddle=smoothstep(.56,.74,dirtBig*.55+stain*.55+wheelRut*.24);
    float wet=saturate(puddle*.75 + wheelRut*.18 + RainAmt*.86);
    col*=lerp(1.,.52,wet*.82);

    // Concentric rain ripples in wet puddles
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
    // True 3D domed cobblestone normal so sunlight & streetlamps glint off rounded stone tops!
    float2 domeNorm=-bestVec*1.45*stoneMask;
    Relief=normalize(float3((domeNorm+relief*1.15)*(1.-wet*.55)+rainRip,1.));
    // Worn polished stone crowns gleam gently; dirt crevices stay matte; puddles turn mirror-wet!
    float crownRough=lerp(.88,lerp(.44,.26,dome),stoneMask);
    FinishRoughness=lerp(crownRough,.11,wet);
} else if (id==27.) {
    // Authentic aged Boston red-brick sidewalk (running bond along building fronts, uneven & mossy like Acorn St.!)
    float2 bv=(Pos.yx + float2(grain,stone)*1.6)/float2(20.5,10.2);
    bv.x+=0.5*floor(bv.y);
    float2 bg=floor(bv), bf=frac(bv);
    float bRnd=frac(sin(dot(bg,float2(127.1,311.7)))*43758.5453);
    float bVar=frac(bRnd*23.17+0.41);
    float2 bd=min(bf,1.-bf)*float2(20.5,10.2);
    float bJoint=smoothstep(.45,1.45,min(bd.x,bd.y)+grain*.9);
    float3 bCol=lerp(float3(.145,.058,.044),float3(.315,.128,.082),bRnd);
    bCol=lerp(bCol,float3(.092,.062,.052),smoothstep(.76,1.0,bVar)*.65); // dark clinker pavers
    bCol*=(.68 + .72*stone + .45*grain);
    float3 bMortar=lerp(float3(.115,.102,.085),float3(.052,.072,.038),smoothstep(.45,.82,stain+grain*.4)); // mossy worn joints
    col=lerp(bMortar,bCol,bJoint);
    float wetW=saturate(smoothstep(.58,.78,stain)*.45 + RainAmt*.82);
    col*=lerp(1.,.56,wetW);
    float2 bBevel=(2.*step(.5,bf)-1.)*(1.-smoothstep(.2,1.9,bd));
    Relief=normalize(float3(bBevel*.45+relief*1.1,1.));
    FinishRoughness=lerp(.76,.18,wetW);
} else if (id==28.) {
    // Architectural Building Footprint Pad (revealed whenever a building or landmark is cut away!):
    // Dark charcoal-slate interior flagstones with subtle diagonal blueprint cross-hatching and a crisp
    // warm parchment/limestone perimeter border so the player immediately sees the exact building boundary!
    float2 edgeDist=min(p,size-p);
    float border=min(edgeDist.x,edgeDist.y);
    float outerRim=1.-smoothstep(10.,18.,border);
    float innerRule=smoothstep(22.,26.,border)*(1.-smoothstep(28.,33.,border));
    // Subtle diagonal architectural hatch lines (45 deg, spaced every 44 cm) + soft flagstone grain
    float diag=abs(frac((Pos.x+Pos.y)/44.)-0.5);
    float hatch=1.-smoothstep(0.03,0.085,diag);
    float2 fg=floor(Pos.xy/65.);
    float fRnd=frac(sin(dot(fg,float2(127.1,311.7)))*43758.5453);
    float3 interior=lerp(float3(.042,.048,.058),float3(.068,.076,.090),fRnd)*(.82+.35*stone);
    interior=lerp(interior,float3(.115,.130,.155),hatch*.55);
    float3 rimCol=float3(.34,.31,.25)*(.82+.35*grain);
    col=lerp(interior,rimCol,saturate(outerRim+innerRule*.75));
    glow+=col*float3(.10,.11,.13)+rimCol*(outerRim*.16+innerRule*.12);
    Relief=normalize(float3(relief*.35,1.));
    FinishRoughness=.72;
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
    // Rich multi-scale organic New England meadow turf (underneath 3D Meshy grass tufts, zero flat carpet tiling!):
    // Blends sunlit olive-emerald fescue, shaded deep clover, mossy earth patches, and subtle blade-tuft micro-relief!
    float gMacro=Texture2DSample(Stone,StoneSampler,Pos.xy/1180.).r;
    float gMid=Texture2DSample(Stone,StoneSampler,Pos.xy/310.+float2(.37,.61)).r;
    float gFine=Texture2DSample(Stone,StoneSampler,Pos.xy/58.+float2(.19,.73)).r;
    float gBlade=Texture2DSample(Stone,StoneSampler,Pos.xy/14.+float2(.43,.17)).r;
    float3 deepMoss=float3(.026,.064,.022);
    float3 meadowGreen=float3(.068,.122,.034);
    float3 sunFescue=float3(.138,.165,.046);
    float3 warmSoil=float3(.076,.056,.034);
    float3 turf=lerp(deepMoss,meadowGreen,smoothstep(.18,.78,gMacro*.62+gMid*.58));
    turf=lerp(turf,sunFescue,smoothstep(.42,.88,gMid*.55+gFine*.55)*.68);
    // Subtle dappled earth & worn meadow flecks so 3D grass roots blend seamlessly into the ground!
    float bareSpot=1.-smoothstep(.16,.44,gMacro*.50+gFine*.65);
    col=lerp(turf,warmSoil,bareSpot*.42)*(.76+.46*gBlade+.18*gFine);
    col*=lerp(1.,.64,RainAmt*.65);
    Relief=normalize(float3(relief*1.55+float2(gBlade-.5,gFine-.5)*.45,1.));
    FinishRoughness=lerp(.90,.48,RainAmt);
} else if (id==32.) {
    // Authentic 1840s Boston Common & Public Garden rustic hard-packed earth, ochre sand & crushed river-gravel path!
    // Organic compacted New England loam/dirt with multi-scale embedded Voronoi pebbles, worn foot tracks & damp soil!
    float pMacro=Texture2DSample(Stone,StoneSampler,Pos.xy/680.+float2(.27,.41)).r;
    float pMed=Texture2DSample(Stone,StoneSampler,Pos.xy/145.+float2(.63,.19)).r;
    float pFine=Texture2DSample(Stone,StoneSampler,Pos.xy/26.+float2(.11,.83)).r;
    // Two organic Voronoi stone/pebble layers (coarse river gravel ~12 cm + fine crushed stone grit ~4.5 cm)
    float2 v1p=Pos.xy/12.5, v1i=floor(v1p), v1f=frac(v1p);
    float d1=9., id1=0.;
    for(int oy=-1;oy<=1;oy++) for(int ox=-1;ox<=1;ox++) {
        float2 cid=v1i+float2(ox,oy);
        float2 r2=frac(sin(float2(dot(cid,float2(127.1,311.7)),dot(cid,float2(269.5,183.3))))*43758.5453);
        float dd=length(float2(ox,oy)+(.18+.64*r2)-v1f);
        if(dd<d1) { d1=dd; id1=r2.x; }
    }
    float2 v2p=Pos.xy/4.6, v2i=floor(v2p), v2f=frac(v2p);
    float d2=9., id2=0.;
    for(int oy2=-1;oy2<=1;oy2++) for(int ox2=-1;ox2<=1;ox2++) {
        float2 cid2=v2i+float2(ox2,oy2);
        float2 r2b=frac(sin(float2(dot(cid2,float2(113.5,271.9)),dot(cid2,float2(246.1,157.3))))*43758.5453);
        float dd2=length(float2(ox2,oy2)+(.20+.60*r2b)-v2f);
        if(dd2<d2) { d2=dd2; id2=r2b.x; }
    }
    // Warm compacted 1840s ochre-brown New England dirt & sandy loam base (NEVER smooth modern concrete!)
    float3 darkLoam=float3(.088,.064,.042);
    float3 packedDirt=float3(.168,.128,.082);
    float3 sandyTrack=float3(.238,.192,.132);
    float trackPatch=saturate(pMacro*.58+pMed*.52);
    float3 baseDirt=lerp(darkLoam,packedDirt,smoothstep(.18,.72,trackPatch));
    baseDirt=lerp(baseDirt,sandyTrack,smoothstep(.48,.92,pMacro*.55+pFine*.55)*.62);
    // Scattered embedded natural river pebbles & crushed granite stones (~35% coverage, varied hues!)
    float bigPebble=smoothstep(.44,.26,d1)*step(.54,id1);
    float gritPebble=smoothstep(.46,.24,d2)*step(.38,id2);
    float3 pebbleCol=lerp(float3(.145,.132,.118),float3(.285,.252,.202),frac(id1*7.31));
    pebbleCol=lerp(pebbleCol,float3(.195,.142,.098),step(.72,frac(id1*3.7))); // rusty New England ironstone pebbles
    float3 gritCol=lerp(float3(.115,.096,.076),float3(.265,.238,.192),id2);
    col=lerp(baseDirt,gritCol,gritPebble*.58);
    col=lerp(col,pebbleCol,bigPebble*.78);
    // Subtle damp earth mottling & mossy edge flecks near grass margins
    float edgeDist=min(min(p.x,size.x-p.x),min(p.y,size.y-p.y));
    float mossEdge=(1.-smoothstep(6.,42.,edgeDist))*smoothstep(.35,.78,pMed+pFine*.35);
    col=lerp(col,float3(.065,.092,.038),mossEdge*.52);
    float dampP=saturate(smoothstep(.64,.86,1.-pMacro)*.42+RainAmt*.85);
    col*=lerp(1.,.54,dampP)*(.78+.38*pFine);
    // Crisp tactile dirt & pebble bump relief!
    float bump=(bigPebble*.55+gritPebble*.30+(pFine-.5)*.45);
    Relief=normalize(float3(relief*1.55+float2(id2-.5,bump-.3)*.68,1.));
    FinishRoughness=lerp(.92,.28,dampP);
}

if (id==23.) {
    float wave=sin(Clock*5.+seed*18.)*.19+sin(Clock*13.+seed*5.)*.11;
    col=float3(.46,.051,.008);
    glow=lerp(float3(2.4,.94,.14),float3(.71,.08,.003),saturate(t.y+wave))*(.82+wave);
}
