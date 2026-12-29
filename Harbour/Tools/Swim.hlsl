// Swim at nearly constant speed around a closed course. Both turns and
// the deeper return leg fall outside the fixed camera's field of view.
float beat = Clock * (9.5 + .43*Seed) + Seed*3.;
float cruise = Clock*.77+Seed;
float travel = abs(Pace)*Clock + 7.*sin(cruise) + 1.5*sin(1.83*cruise);
float straight = 2780., radius = 417., arc = 3.14159265*radius;
float halfLap = straight+arc;
float way = sign(Pace);
float s = frac((Start+travel+straight*.5)/(2.*halfLap))*(2.*halfLap);
float turn = s >= halfLap ? -1. : 1.;
s = s >= halfLap ? s-halfLap : s;
float bend=max(s-straight,0.)/radius;
float2 route = float2(-radius+turn*radius*cos(bend),
                     way*turn*(min(s,straight)-straight*.5+radius*sin(bend)));
float drift = 11.*sin(.46*Clock+Seed)+5.*sin(.73*Clock+2.*Seed);
float driftRate = 5.06*cos(.46*Clock+Seed)+3.65*cos(.73*Clock+2.*Seed);
route.x+=drift;
float2 fwd=normalize(turn*float2(-sin(bend),way*cos(bend))+float2(driftRate/abs(Pace),0.));
float2 side=float2(fwd.y,-fwd.x);
float divePhase=.33*Clock+Seed*1.51;
float dive=saturate(.5-.5*cos(divePhase));
float depth=RestDepth+95.*dive*dive;
float tilt=clamp(-95.*.33*dive*sin(divePhase)/abs(Pace),-.34,.34);
float3 localFish=Vertex-Centre;
float3 Pos=Centre+float3(route,0.);
// SAMPLE_SURFACE
// Lateral body flex increases toward the fork of the tail.
float flex = saturate((.6-UV.x)*.5)+UV.x*UV.x;
float flick=sin(beat-5.5*UV.x)*flex*4.15*Size;
float2 offset=fwd*localFish.y*sqrt(1.-tilt*tilt)+side*(localFish.x+flick);
float3 dest=Pos+float3(offset,localFish.z+tilt*localFish.y+FollowSwell*(h+dot(grad,offset))-depth);
return dest-Vertex;
