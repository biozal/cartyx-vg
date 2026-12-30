// A plume leaves each lit chimney as a shifting trail of soft, dissipating puffs.
float2 uv=Tile*256./max(Dimensions*256.,.1);
float seed=Finish.y;
float plume=0.;
for(int i=0;i<11;++i) {
    float f=frac(.090909*i+Clock*.088+seed);
    float2 loc=float2(.24+.54*f+.037*sin(12.*f+seed*23.+i*1.2),f);
    float2 d=(uv-loc)/float2(.029+.12*f,.079+.119*f);
    plume+=exp(-dot(d,d)*1.7)*(1.-f)*(1.-f)*smoothstep(0.,.09,f);
}
Veil=saturate(.24*plume);
return lerp(FogTint.rgb*1.25,HorizonCol.rgb*.95,.45)+float3(.04,.042,.048);
