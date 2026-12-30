// Open-sea wind-driven ship & sail motion for the Episode 1 3D Title Screen.
// Resolves the exact ocean surface swell at the waterline pivot while driving
// lively billowing wind ripples across all unfurled square sails, jib, and pennants.
float3 Pos=float3(BaseX,BaseY,-100.);
// SAMPLE_SURFACE
float2 right=float2(cos(Heading),sin(Heading));
float2 forward=float2(-right.y,right.x);
float3 rel=Vertex-Pos;
float kind=round(Finish.x);
float wind=1.42*Clock+BaseY*.013;
if(kind==6.) {
    // Briskly whipping masthead pennants in the night sea breeze
    float free=Tile.x*Tile.x;
    rel.xy+=right*(free*24.*Size*sin(12.*Tile.x-wind*5.2));
    rel.z+=free*Size*(7.5*sin(wind*3.4-9.*Tile.x)+3.2*cos(wind*4.6));
} else if(kind==5. || kind==11.) {
    // Full billowing ocean-wind inflation + traveling gust ripples across every square sail & jib.
    // Top yardarm (Tile.y == 0) remains pinned while belly & lower clews heave and ripple!
    float across=sin(3.14159*Tile.x);
    float belly=sin(3.14159*Tile.y);
    float hem=Tile.y*Tile.y;
    float gust=0.65+0.35*sin(wind*1.15+rel.y*0.0022);
    float wave=sin(6.5*Tile.x+4.8*Tile.y-wind*3.1)+0.45*cos(10.5*Tile.x-3.2*Tile.y-wind*4.3);
    float push=Size*(kind==5. ? (11.5*across*belly*gust + 6.8*across*(belly+0.45*hem)*wave) : (2.2*across*belly*wave));
    rel.xy+=right*push;
    rel.xy+=forward*(push*0.28);
    rel.z+=Size*across*hem*(kind==5.?3.2:0.8)*sin(5.2*Tile.x-wind*2.9);
}
// Attenuate waves shorter than the hull using the mean of a sinusoid over
// the waterplane. Recover the fore/aft slope from the difference at both ends.
float2 reach=float2(dot(K0,forward),dot(K1,forward))*Size*272.;
float2 response=sin(abs(reach)+.0001)/(abs(reach)+.0001);
float2 ampRoll=rollAmp*response;
float2 signal=ampRoll*cos(phaseRoll);
float2 filtered=K0*signal.x+K1*signal.y;
float heave=dot(ampRoll,sin(phaseRoll))+.24*chopHeight+4.2*sin(1.08*Clock+.004*BaseX);
float pitch=clamp(dot(filtered,forward)*.95,-.11,.11)+.014*cos(Clock*.88+BaseY*.02);
float bank=clamp(dot(filtered,right)*.52,-.085,.085)+.018*sin(Clock*.76+BaseX*.027);
float3 normal=normalize(float3(-right*bank-forward*pitch,1.));
float3 tang=normalize(float3(right,bank));
float3 bow=cross(normal,tang);
float3 rotated=tang*dot(rel.xy,right)+bow*dot(rel.xy,forward)+normal*rel.z;
return rotated+float3(0.,0.,heave)-(Vertex-Pos);
