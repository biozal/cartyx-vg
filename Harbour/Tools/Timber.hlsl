// UV0 is measured along the grain. UV1 stores face size, UV2 finish and board seed.
float2 p=BoardUV*256.0;
float2 size=Dimensions*256.0;
float id=round(Finish.x), seed=Finish.y;
float2 uv=BoardUV*float2(.79+seed*.2,1.63)+frac(seed*float2(17.31,33.84));
float3 oak=Texture2DSample(Grain,GrainSampler,uv).rgb;
float gx=Texture2DSample(Grain,GrainSampler,uv+float2(.005,0)).r;
float gy=Texture2DSample(Grain,GrainSampler,uv+float2(0,.005)).r;
float2 grad=clamp(oak.r-float2(gx,gy),-.23,.23);
float2 weatherUV=(Pos.xy+Pos.z*float2(.31,.71))*.0023;
float pool=sin(weatherUV.x*11.3+sin(weatherUV.y*21.))+sin(weatherUV.y*15.7+weatherUV.x*3.3);
float wet=saturate(smoothstep(-.75,.4,pool+seed*1.22-.1+(.24-oak.r)*7.)+RainAmt*.72);
float2 edge=min(p,size-p);
float closest=min(edge.x,edge.y);
float abrasion=1.-smoothstep(.65,2.7,closest+(.21-oak.r)*4.0);
float contact=smoothstep(.42,2.05,closest);
// Weathering bleaches the ridges, with darker fibres in the splits.
float3 patina=lerp(oak,float3(.199,.094,.046),.255);
float3 colour=patina*lerp(float3(.47,.54,.70),float3(.98,.90,.82),seed);
colour+=float3(.014,.016,.022);
colour+=abrasion*float3(.087,.060,.036);
colour*=lerp(.14,1.,contact)*lerp(1.,.68,wet);
Rough=clamp(lerp(.425,.145,wet)+(.21-oak.r)*.66,.12,.59);
Metal=0;
float2 rainRip=0.;
if(RainAmt>.02 && id==0. && Pos.z>-.5) {
    [unroll] for(int ri=0;ri<2;ri++) {
        float2 rp=Pos.xy*(ri==0?.024:.038)+float2(ri*5.7,ri*11.3);
        float2 rc=floor(rp),rf=frac(rp)-.5;
        float rs=frac(sin(dot(rc,float2(127.1,311.7)))*43758.5);
        float rt=frac(Clock*(2.15+.55*ri)+rs);
        float2 dv=rf-(frac(float2(rs*9.7,rs*23.3))-.5)*.42;
        float rd=length(dv);
        float rw=sin((rd-rt*.46)*40.)*exp(-abs(rd-rt*.46)*13.)*(1.-rt)*smoothstep(.03,.18,rd);
        rainRip+=normalize(dv+1e-4)*rw*RainAmt*wet*.62;
    }
}
Relief=normalize(float3(grad*float2(.85,1.03)*lerp(1.,.81,wet)+rainRip,1.));
if(id==2. || id==1.) {
    float waterline=smoothstep(-88.,-35.,Pos.z+oak.r*26.);
    colour*=lerp(.38,.96,waterline);
    Rough*=lerp(.66,1.,waterline);
} else if(id==3.) {
    float2 delta=p-size*.5;
    float rings=sin(length(delta*float2(1.,1.23))*2.9+oak.r*5.);
    colour*=1.05+.24*rings;
    Rough=.43;
} else if(id==4. || id==6.) {
    float rim=1.-smoothstep(.2,1.25,closest);
    colour=lerp(float3(.039,.035,.042),float3(.34,.225,.115),rim+oak.r*.58);
    Metal=.8;
    Rough=.245+oak.r*.4;
    Relief=float3(0,0,1);
} else if(id==5.) {
    float twist=sin(p.x*2.46+p.y*1.56);
    colour=float3(.42,.274,.135)*(.69+oak.r+twist*.29);
    Rough=.63;
}
if(SnowAmt>.01 && Pos.z>-5. && id!=4. && id!=6.) {
    float upMask=smoothstep(.45,.88,SurfNorm.z);
    float snowPatch=smoothstep(-.35,.55,pool+(oak.r-.22)*3.5+seed*.4);
    float snowCov=saturate(upMask*(.38+.62*snowPatch)*SnowAmt*contact*.92);
    colour=lerp(colour,float3(.76,.82,.91),snowCov);
    Rough=lerp(Rough,.62,snowCov);
}
Bounce=colour*AmbientTint.rgb*1.05;
// Broken sky reflection on the damp, upward-facing fibres.
if(id==0. && Pos.z>-.5) {
    float sky=smoothstep(-.065,.075,Relief.x+.008);
    Bounce+=HorizonCol.rgb*(.065+.10*RainAmt)*sky*wet*contact;
}
return colour;
