// The 136px cells store an opaque colour and two 4-bit normal components.
// Zero is the cutout. A sprite uses the world Y/Z plane with +Y to screen right.
float packed=floor(Code*255.+.5);
Cut=step(.5,packed);
float2 n=(float2(floor(packed/16.),fmod(packed,16.))-8.)/7.;
n*=float2(sign(SpanY),1.)*.79;
float toward=sqrt(max(.12,1.-dot(n,n)));
Surface=normalize(float3(-toward,n.x,n.y+.28));
float3 neutral=dot(Paint,float3(.28,.61,.11)).xxx;
float z=saturate((W.z-Centre.z)/SpanZ+.338);
float occlusion=lerp(.60,1.,smoothstep(.00,.19,z));
float3 cloth=lerp(Paint,neutral,.10)*occlusion;
Bounce=cloth*float3(.085,.105,.154);
return cloth;
