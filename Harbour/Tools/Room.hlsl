// This mesh uses one interior lighting pass for all the rooms. The candle's
// position is the same as the flame mesh in Rooms.candle.
float id=round(Finish.x),room=floor(Finish.y*.5f),seed=Finish.y-room*2.f;
bool upper=room>=4.f;
float base=upper?283.f:68.f;
float side=room<(upper?7.f:2.f)?-1.f:1.f;
float index=abs(room-(upper?6.5f:1.5f));
float win=side*(upper?(index<1.f?56.f:index<2.f?174.f:289.f):(index<1.f?174.f:289.f));
float x=Pos.x-194.f;
float y=Pos.y-(824.f+win)*(1.f+x/3134.f);
float z=Pos.z-base;
float3 P=float3(x,y,z);
float3 source=float3(38.f,23.f*(2.f*fmod(room,2.f)-1.f),upper?70.f:74.f);
float3 d=P-source;
float flicker=.97f+.049f*sin(Clock*5.3f+room)+.026f*sin(Clock*9.1f+room*3.f);
bool dark=room==3.f || room==4.f || room==8.f;
float fire=dark?0.f:room==6.f?.4f:room==5.f?.62f:room==9.f?.58f:1.f;
float intensity=fire*flicker;
float3 warm=float3(1.f,.422f,.128f);
float3 N=Surface;
float3 view=normalize(float3(-2940.f,0.f,1230.f)-Pos);
N=dot(N,view)<0.f?-N:N;
float3 L=-d*rsqrt(max(.1f,dot(d,d)));
float diffuse=saturate(dot(N,L));
float spec=pow(saturate(dot(N,normalize(L+view))),18.f);
float3 lamp=warm*(.045f+1.94f/(1.f+dot(d,d)/683.f))*(.22f+.88f*diffuse)*intensity;

float2 t=Tile/max(.0001f,Dimensions);
float3 c=float3(.81f,.622f,.379f);
if(id==1.f) c=float3(.119f,.05f,.017f)*(.82f+.18f*sin(67.f*t.y+seed*56.f));
if(id==2.f) c=lerp(float3(.037f,.063f,.055f),float3(.37f,.081f,.024f),seed);
if(id==3.f) c=float3(.86f,.72f,.47f);
if(id==4.f) c=float3(.016f,.012f,.012f);
if(id==5.f) c=float3(.65f,.327f,.034f);
if(id==0.f) c*=.79f+.041f*sin(.71f*y)*sin(z*.49f);
if(id==6.f || id==7.f) {
    float a=Tile.x*25.1327f+Tile.y*.56f;
    float fold=.55f+.28f*sin(a-.8f)+.141f*sin(a*2.f)+.047f*cos(4.f*a);
    float weave=.92f+.08f*sin(Tile.x*210.f);
    float hem=smoothstep(.944f,.965f,Tile.x)*(1.f-smoothstep(.986f,.998f,Tile.x));
    c=(id==6.f?float3(.89f,.73f,.57f):(room==7.f?float3(.049f,.161f,.148f):float3(.284f,.044f,.014f)))*fold*weave;
    c=lerp(c,float3(.82f,.463f,.13f)*fold,hem);
    lamp+=warm*intensity*(.14f+.079f*sin(a));
}
if(id==8.f) c=float3(.97f,.82f,.48f);
if(id==9.f) return float3(6.8f,2.94f,.469f)*intensity;
if(id==10.f) {
    float coast=t.x+.069f*sin(15.f*t.y+room)+.043f*cos(28.f*t.y+t.x*7.f)+.031f*sin(52.f*t.y+6.f*cos(t.x*19.f))+.02f*sin(77.f*t.y+room);
    float lines=step(.924f,max(frac(t.y*8.f),frac(t.x*10.f)));
    c=lerp(float3(.95f,.724f,.395f),float3(.335f,.274f,.156f),step(.49f,coast))*(1.f-.35f*lines);
    c*=.4f+.55f*smoothstep(.003f,.017f,abs(.49f-coast));
}
if(id==11.f) c=float3(.025f,.085f,.055f)+float3(.16f,.152f,.031f)*smoothstep(.83f,1.f,cos(t.y*6.283f+1.7f));
float sky=.37f+.52f*saturate(z/125.f);
float occlusion=.45f+.55f*smoothstep(0.f,13.f,min(abs(y-56.f),abs(y+56.f)));
float under=1.f-.64f*step(x,69.f)*step(63.f,x)*smoothstep(.48f,1.f,frac((z-42.f)/42.f));
float polish=(id==5.f || id==11.f)?.49f:.022f;
return c*(float3(.012f,.026f,.053f)*sky+lamp*occlusion*under)+warm*polish*spec*intensity;
