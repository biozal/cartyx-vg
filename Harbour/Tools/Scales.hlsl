// Pearl flanks, an interrupted dark lateral line, warm fin tips and a small eye.
float along=UV.x, flank=UV.y;
float2 cell=floor(UV*float2(41.,12.));
float fleck=frac(sin(dot(cell,float2(47.13,17.71)))*5871.);
float3 flankTint=lerp(float3(.19,.46,.49),float3(.78,.37,.092),Copper);
float3 back=lerp(float3(.009,.056,.087),float3(.167,.046,.019),Copper);
float3 shade=lerp(flankTint,back,smoothstep(.51,.89,flank));
float bar = abs(flank-.56-.06*sin(along*6.));
shade *= (.78+.32*fleck) * (1.-.54*(1.-smoothstep(.012,.068,bar)));
shade += float3(.22,.19,.115)*step(.82,fleck)*smoothstep(.6,.92,flank);
shade *= 1.-.45*step(.86,frac(10.*along+.2*flank))*smoothstep(.65,.96,flank);
if (flank>1.05)
    shade = lerp(back,flankTint,.37+.21*sin(flank*32.));
else {
    float eye=length((UV-float2(.118,.684))*float2(49.,9.5));
    shade=eye<.72 ? float3(.002,.004,.005) : (eye<1.12 ? float3(.92,.58,.24) : shade);
}
return shade*Brightness;
