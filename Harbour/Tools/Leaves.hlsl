// A cluster of windblown leaves. The cluster cards are placed at branch tips.
// All detail stays in local UV space to keep the leaves stable during a pan.
float2 uv=Tile*256./max(Dimensions*256.,1.);
float2 xy=uv*2.-1.;
float seed=Finish.y;
float2 sun=float2(-.5,.866);
float2 st=floor(xy*44.)/44.;
float shade=dot(st,sun);
float3 leaf=float3(.018,.044,.025);
float opacity=0.;
for(int i=0;i<3;i++){
    float2 p=st*(5.+i*2.3)+35.17*seed+13.*i;
    float2 cell=floor(p);
    float rnd=frac(42.925*frac(dot(cell,float2(.06711,.005837))));
    float2 d=frac(p)-.50;
    float tilt=(rnd-.5)*2.;
    d=mul(float2x2(cos(tilt),-sin(tilt),sin(tilt),cos(tilt)),d);
    d.y*=1.16+.91*frac(rnd*18.);
    float leafShape=length(d)+.29*abs(d.x*d.y);
    float rad=length(st)+.099*sin(11.*st.x+seed*30.)*sin(9.*st.y+seed*10.);
    float mask=step(leafShape,.59)*step(rad,.78+.28*rnd);
    opacity=max(opacity,mask);
    float light=saturate(.55+.30*shade+.66*(rnd-.5)+.24*dot(sun,d)+.27*(seed-.55));
    float3 low=float3(.011,.021,.017);
    float3 high=lerp(float3(.177,.235,.05),float3(.47,.247,.048),.3+.63*seed);
    leaf=lerp(leaf,lerp(low,high,pow(light,2.31)),mask);
}
if(SnowAmt>.01) {
    float snowCrown=saturate(smoothstep(-.15,.65,xy.y+.25*shade)*SnowAmt*1.15);
    leaf=lerp(leaf,float3(.76,.83,.92),snowCrown*.78);
}
Cut=opacity;
Glint=leaf*AmbientTint.rgb*3.8;
return leaf;
