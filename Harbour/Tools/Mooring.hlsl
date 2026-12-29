// Resolve the surface once at the waterline pivot. Every vertex of the hull,
// rig and deck follows the same rigid transform, including the glass lights.
float3 Pos=float3(BaseX,BaseY,-100.);
// SAMPLE_SURFACE
float2 right=float2(cos(Heading),sin(Heading));
float2 forward=float2(-right.y,right.x);
float3 rel=Vertex-Pos;
float kind=round(Finish.x);
float wind=.94*Clock+BaseY*.013;
if(kind==6.) {
    float free=Tile.x*Tile.x;
    rel.xy+=right*(free*16.*Size*sin(11.*Tile.x-wind*4.));
    rel.z+=free*Size*(5.*sin(wind*2.7-9.*Tile.x)+2.4*cos(wind*3.7));
} else if(kind==5. || kind==11.) {
    float inflate=sin(3.14159*Tile.x)*sin(3.14159*Tile.y);
    rel.xy+=right*Size*inflate*(kind==5.?4.4:1.4)*sin(6.*Tile.x+4.*Tile.y-wind*2.2);
}
// Attenuate waves shorter than the hull using the mean of a sinusoid over
// the waterplane. Recover the fore/aft slope from the difference at both ends.
float2 reach=float2(dot(K0,forward),dot(K1,forward))*Size*272.;
float2 response=sin(abs(reach)+.0001)/(abs(reach)+.0001);
float2 ampRoll=rollAmp*response;
float2 signal=ampRoll*cos(phaseRoll);
float2 filtered=K0*signal.x+K1*signal.y;
float heave=dot(ampRoll,sin(phaseRoll))+.19*chopHeight+1.45*sin(1.14*Clock+.004*BaseX);
float pitch=clamp(dot(filtered,forward)*.84,-.135,.135)+.006*cos(Clock*.98+BaseY*.02);
float bank=clamp(dot(filtered,right)*.43,-.095,.095)+.012*sin(Clock*.82+BaseX*.027);
float3 normal=normalize(float3(-right*bank-forward*pitch,1.));
float3 tang=normalize(float3(right,bank));
float3 bow=cross(normal,tang);
float3 rotated=tang*dot(rel.xy,right)+bow*dot(rel.xy,forward)+normal*rel.z;
return rotated+float3(0.,0.,heave)-(Vertex-Pos);
