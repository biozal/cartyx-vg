// Clear antique glass. The reflected sky is faint and slightly uneven from
// pane to pane. Only these ten openings use a translucent surface.
float2 uv=Tile/Dimensions;
float2 cell=uv*float2(3.,4.);
float n=frac(dot(floor(cell),float2(.513,.313))+.317*Finish.y);
float2 f=frac(cell);
float bevel=1.-smoothstep(0.,.094,min(min(f.x,f.y),min(1.-f.x,1.-f.y)));
float reflected=smoothstep(.59,.94,uv.y+.22*uv.x+.041*sin(cell.x*4.71));
float glint=exp(-pow(abs((uv.y-.27*uv.x-.584)*18.),2.));
Veil=.038+.088*reflected+.016*n+.095*bevel+.042*glint;
float i=Finish.y;
bool dark=i==2. || i==3. || i==4. || i==6. || i==8.;
float2 rel=(uv-float2(.5+.296*(fmod(i,2.)*2.-1.),.61))*float2(1.,1.8);
float glow=dark?0.:exp(-dot(rel,rel)*66.)*(.96+.08*sin(Clock*5.3+i))*lerp(.10,1.,LampAmt);
Veil+=.082*glow;
float3 skyLow=lerp(float3(.026,.061,.109),FogTint.rgb*.85,.6);
float3 skyHi=lerp(float3(.176,.231,.318),HorizonCol.rgb*1.12,.65);
return glow*float3(1.44,.502,.078)+lerp(skyLow,skyHi,reflected)+.069*glint+.052*bevel;
