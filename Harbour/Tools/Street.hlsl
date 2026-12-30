// Additional finishes for the playable district. All dimensions in centimetres.
if (id==12.) {
    // Rounded fieldstone setts, dark joints, wheel wear and rain in the gutters.
    float2 v=Pos.yx + float2(grain,stone)*1.76;
    float2 u=v/float2(25.,15.);
    u.x+=floor(u.y)*.5;
    float2 g=floor(u);
    float rnd=frac(52.982*frac(dot(g,float2(.06711,.005837))));
    float2 f=frac(u)-.5;
    float2 edgeDist=abs(f)*float2(25.,15.)-float2(9.3,4.35);
    float gap=2.98-length(max(edgeDist,0.))-min(max(edgeDist.x,edgeDist.y),0.)+grain*2.3;
    float crown=smoothstep(.62,2.4,gap);
    float3 granite=lerp(float3(.078,.076,.086),float3(.242,.186,.137),rnd);
    granite*=.56+stone+grain*.85+stain*.7;
    float rut=abs(abs(Pos.x+112.+sin(Pos.y*.0019)*29.)-85.);
    float wet=smoothstep(.29,.39,stain+grain*.08+.06*exp(-.0021*rut*rut));
    float stRain=RainAmt*step(-10000.,Pos.y);
    wet=saturate(wet+stRain*.74);
    col=lerp(float3(.03,.026,.021),granite,.35+.65*crown)*lerp(1.,.53,wet);
    col*=.79+.21*smoothstep(0.,110.,abs(Pos.x+445.));
    float2 rainRip=0.;
    if(stRain>.02) {
        [unroll] for(int ri=0;ri<2;ri++) {
            float2 rp=Pos.xy*(ri==0?.021:.034)+float2(ri*6.1,ri*14.7);
            float2 rc=floor(rp),rf=frac(rp)-.5;
            float rs=frac(sin(dot(rc,float2(127.1,311.7)))*43758.5);
            float rt=frac(Clock*(2.0+.5*ri)+rs);
            float2 dv=rf-(frac(float2(rs*7.3,rs*19.1))-.5)*.45;
            float rd=length(dv);
            float rw=sin((rd-rt*.48)*38.)*exp(-abs(rd-rt*.48)*13.)*(1.-rt)*smoothstep(.03,.18,rd);
            rainRip+=normalize(dv+1e-4)*rw*stRain*wet*.64;
        }
    }
    Relief=normalize(float3(((1.-crown)*sign(f)*smoothstep(-1.8,2.,edgeDist)*.51+relief*.9)*(1.-wet*.71)+rainRip,1));
    FinishRoughness=lerp(.76,.17,wet);
} else if (id>=13. && id<=16.) {
    // Canvas, russet, blue and buff. Darken the stitched hems.
    float3 paint=id==13.?float3(.70,.50,.258):id==14.?float3(.328,.038,.022):id==15.?float3(.027,.087,.147):float3(.115,.154,.069);
    col=paint*(.76+grain*.85+runoff*.35)*(.53+.47*smoothstep(.25,1.7,lip));
    Relief=normalize(float3(relief*.54,1.));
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
    glow=col*.18;
} else if (id==21.) {
    col=float3(.215,.334,.31)*(.92+grain);
    FinishRoughness=.29;
}


if (id==23.) {
    float wave=sin(Clock*5.+seed*18.)*.19+sin(Clock*13.+seed*5.)*.11;
    col=float3(.46,.051,.008);
    glow=lerp(float3(2.4,.94,.14),float3(.71,.08,.003),saturate(t.y+wave))*(.82+wave);
}
