float id=round(Finish.x);
float2 grainCM=Tile*256.;
float2 uv=Tile*float2(.91,1.85)+frac(float2(12.72,26.24)*Finish.y);
float3 wood=Texture2DSample(Oak,OakSampler,uv).rgb;
float2 edge=min(grainCM,Dimensions*256.-grainCM);
float fibre=wood.r-.22;
float3 c=wood*.63+float3(.008,.006,.008);
float3 ember=0.;
Rough=.415+fibre*.32;
Metal=0.;
if(id<.5 || id==10. || id==1. || id==8.) {
    float groove=smoothstep(.1,1.45,edge.y);
    float seam=smoothstep(.0,1.8,abs(frac(grainCM.x/148.+Finish.y)-.5)*148.);
    if(id==10.) c=lerp(c,float3(.013,.046,.086)*(.92+1.6*fibre),.86);
    if(id==1.) c*=.39;
    if(id==8.) c*=1.75;
    c*=lerp(.32,1.,groove*seam)*(.7+.66*Finish.y);
    c+=float3(.052,.032,.014)*(1.-smoothstep(1.,2.5,edge.y))*groove;
    c*=lerp(.31,1.,smoothstep(-124.,-45.,Vertex.z));
} else if(id==2.) {
    c=float3(.43,.21,.046)*(.86+fibre);
    Rough=.29; Metal=.72;
    ember=c*.144;
} else if(id==3. || id==7.) {
    c=id==3.?float3(.016,.013,.021):float3(.135,.078,.039);
    c*=1.+fibre+sin(grainCM.x*1.3)*.15;
    Rough=.72;
} else if(id==9.) {
    float lampHeight=Tile.x/max(.001,Dimensions.x);
    float core=exp(-13.*(lampHeight-.38)*(lampHeight-.38));
    c=float3(.34,.088,.013);
    ember=lerp(float3(.9,.184,.016),float3(7.4,3.2,.52),core);
    Rough=.22;
} else if(id==13.) {
    // Oxidised flange, six fixings and a rolled bead catching light from below.
    float angle=Tile.x*6.2831853;
    float z=sin(angle);
    float band=Tile.y*8.;
    float stud=smoothstep(.78,.99,cos(6.*angle))*(1.-smoothstep(.28,.59,abs(band-2.5)));
    float bevel=smoothstep(1.,1.9,band)*(1.-smoothstep(3.,4.,band));
    float inner=smoothstep(4.86,5.18,band);
    float glint=pow(saturate(.5+.5*cos(angle-2.21)),18.);
    c=lerp(float3(.053,.033,.023),float3(.38,.185,.052),bevel*.85+stud*.72);
    c*=clamp(.78+z*.37+fibre,.29,1.12);
    c=lerp(c,float3(.015,.009,.008),inner);
    ember=float3(.19,.127,.065)*(bevel*(.18+glint)+stud*.64);
    ember+=float3(.44,.166,.035)*Finish.y*inner*saturate(-z);
    Metal=.69; Rough=.38;
} else if(id==4. || id==12.) {
    // The amber light is behind the frame. Unlit panes keep the cool sky glint.
    float2 q=Tile*2.-1.;
    float2 glass=q;
    float shadow, fire, falloff;
    float waviness=sin(29.*q.x+1.7*sin(11.*q.y))*.012;
    float wobble=1.+.028*sin(3.75*Clock)+.018*sin(6.52*Clock+2.6);
    if(id==12.) {
        float r=length(q);
        float fill=Finish.y;
        float2 lamp=float2(.44*sin(fill*12.),-.29-.1*cos(fill*21.));
        float2 d=q-lamp;
        fire=fill*(.135+1.55*exp(-3.05*dot(d,d)));
        falloff=1.-smoothstep(.64,.985,r);
        // The frame casts a deep shadow at the crown and a fine line at the sill.
        shadow=smoothstep(-.94,-.65,q.y)*(1.-smoothstep(.21,.91,q.y)*.93);
        shadow*=1.-.65*smoothstep(.53,.66,abs(q.x+.17*q.y+.18*sin(fill*39.)));
        glass+=q*r*r*.23;
        glass.y+=.14*sin(Finish.y*22.+BaseX*.002)-.14;
    } else {
        // A continuous room behind the five window bays, with two oil lamps,
        // curtain folds near the ends, and small dark silhouettes on the sill.
        float bay=Finish.y;
        float x=q.x*.426+bay-2.;
        float y=q.y;
        float2 left=float2((x+1.09)*1.28,(y+.22)*1.75);
        float2 right=float2((x-1.23)*1.31,(y-.02)*1.72);
        fire=.13+1.85*exp(-dot(left,left))+1.38*exp(-dot(right,right));
        falloff=(1.-smoothstep(.75,1.,abs(q.x)))*(1.-smoothstep(.79,1.,abs(q.y)));
        float curtain=smoothstep(1.78,2.28,abs(x)+.26*y+.075*sin(y*3.));
        shadow=(1.-.91*smoothstep(.15,.99,y))*(1.-curtain*(.76+.19*cos(x*34.)));
        float shelf=-.79+.06*sin(x*21.)+.05*cos(x*16.);
        shadow*=.08+.92*smoothstep(shelf-.018,shelf+.045,y);
        float bottles=1.-smoothstep(.04,.096,min(abs(x-.54),abs(x+.16)));
        shadow*=1.-bottles*(1.-smoothstep(-.46,-.39,y))*.93;
        glass.x=x;
    }
    float energy=fire*shadow*falloff*wobble*clamp(1.+fibre*.42+waviness,.71,1.19);
    float3 colour=lerp(float3(.84,.174,.026),float3(1.,.59,.193),smoothstep(.09,1.34,energy));
    float shine=glass.y+.27*glass.x+.095*sin(7.*glass.x)+waviness;
    float reflected=.062+.22*smoothstep(-.47,.86,glass.y)+.32*(1.-smoothstep(.018,.16,abs(shine-.49)));
    ember=colour*energy+float3(.035,.079,.142)*reflected*falloff;
    c=float3(.009,.017,.031);
    Rough=.17;
} else if(id==6.) {
    float trim=1.-smoothstep(.046,.09,min(Tile.y,1.-Tile.y));
    c=lerp(float3(.385,.027,.009),float3(.98,.51,.064),trim);
    ember=c*.34;
} else {
    float2 q=Tile-float2(.5,.42);
    float2 v=abs(q);
    float bolt=frac(Tile.x*9.);
    float band=min(min(Tile.x,1.-Tile.x),min(Tile.y,1.-Tile.y));
    float seam=.79+.21*smoothstep(.0,.094,min(bolt,1.-bolt));
    float pleat=.78+.08*cos(bolt*6.28)+.13*sin(12.*Tile.x+Tile.y*1.3);
    float3 linen=lerp(float3(.41,.32,.205),float3(.62,.54,.4),Finish.y);
    c=linen*seam*(pleat+fibre*.44)*(.77+.23*sin(Tile.y*2.9));
    if(id==5.) {
        float rays=min(min(v.x+.125*v.y,v.y*.66+.125*v.x),abs(v.x-v.y*.66)+length(q)*.21);
        float motif=1.-smoothstep(.024,.034,rays);
        float shaft=(1.-smoothstep(.009,.017,v.x))*step(.43,Tile.y)*step(Tile.y,.69);
        float wave=abs(Tile.y-.72+.025*sin(Tile.x*44.));
        float sea=(1.-smoothstep(.011,.019,min(wave,abs(Tile.y-.79+.025*sin(Tile.x*44.)))))*step(v.x,.19);
        float border=1.-smoothstep(.028,.041,band);
        c=lerp(c,float3(.024,.048,.085),max(border,Finish.y*max(max(motif,shaft),sea)));
    } else {
        c*=.64+.22*cos(31.416*Tile.x);
    }
    Rough=.84;
    ember=c*float3(.092,.122,.178);
}
// Local baked lantern spill travels with the quarterdeck and bow.
float2 d=(Vertex.xy-float2(BaseX,BaseY))/Size;
float2 local=float2(dot(d,float2(cos(Heading),sin(Heading))),dot(d,float2(-sin(Heading),cos(Heading))));
float3 onHull=float3(abs(local.x),local.y,(Vertex.z+100.)/Size);
float aft=length(onHull-float3(74,-350,193.+216./Size));
float fore=length(onHull-float3(0,367,218));
float cabin=length(float3(abs(onHull.x-72.),max(0.,abs(onHull.y+271.)-64.),onHull.z-(126.+131.76/Size)));
float glow=exp(-min(aft,fore)*.022)*3.8+exp(-cabin*.068)*.86;
Bounce=ember+c*(float3(.064,.062,.095)+float3(1.,.38,.076)*glow);
// Broken edge at the intersection with the moving surface, on the hull only.
if((id<2. || id==10.) && Pos.z<0.) {
    // SAMPLE_SURFACE
    float level=Pos.z+100.-h;
    float crest=sin(a.y+1.82*sin(a.x*3.))+sin(a.z*1.7+sin(a.w*4.2))+sin(a.x*.75+t);
    float flecks=frac(sin(dot(floor(p*.52),float2(38.7,9.14)))*147.12);
    float waterline=1.-smoothstep(0.,3.9,abs(level+.85*crest));
    Bounce+=float3(.037,.082,.097)*waterline*smoothstep(-1.25,1.1,crest+fibre)*(.39+.76*flecks);
    Rough=lerp(.16,Rough,smoothstep(.0,22.,level));
}
return c;
