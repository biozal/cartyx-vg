// Unreal units are centimetres. Use the same phases in both shader stages.
// Cross-wind waves follow the deep water relation omega = sqrt(g*k).
float2 p = Pos.xy;
float t = Clock * Speed;
float4 a = p.x * float4(.0198,.032,-.048,.010) + p.y * float4(.008,-.014,.012,.027)
           - t * float4(4.576,5.854,6.966,5.314);
float4 amp = Height * float4(2.25,1.12,.59,1.04);
float4 slope = amp * cos(a);
float h = dot(amp,sin(a));
float2 grad = float2(dot(slope,float4(.0198,.032,-.048,.010)),dot(slope,float4(.008,-.014,.012,.027)));
// Independent long-period swell. Roll is the peak displacement in cm.
// 12 m and 8 m waves with different headings and matching analytical slopes.
float chopHeight=h;
float2 K0=float2(.00507,.00129), K1=float2(.00623,-.00478);
float2 phaseRoll=float2(dot(K0,p),dot(K1,p))-t*float2(2.266,2.776);
// The bottom of the pier is only 46 cm above mean water. Limit the
// inshore amplitude and smoothly restore the full swell in the channel.
float outer=clamp(Roll,0.,70.);
float inner=min(outer,28.);
float shelter=saturate((abs(p.x)-360.)/760.);
float release=shelter*shelter*(3.-2.*shelter);
float envelopeSlope=sign(p.x)*(outer-inner)*6.*shelter*(1.-shelter)/760.;
float2 rollAmp=lerp(inner,outer,release)*float2(.73,.27);
grad.x+=envelopeSlope*dot(float2(.73,.27),sin(phaseRoll));
h+=dot(rollAmp,sin(phaseRoll));
float2 rollSlope=rollAmp*cos(phaseRoll);
grad+=K0*rollSlope.x+K1*rollSlope.y;
