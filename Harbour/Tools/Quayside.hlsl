// A recessed pair of panes at a distance. The starting cubes are centred on
// the window, so local Y/Z are independent of the scaled cube's UV seams.
float2 q=(Pos.yz-Centre.yz)/float2(HalfWidth,HalfHeight);
float2 v=abs(q);
float border=max(v.x,v.y);
float bevel=smoothstep(.67,.94,border);
float mullion=smoothstep(.064,.174,v.x)*smoothstep(.045,.13,abs(q.y-.19));
float opacity=(1.-smoothstep(.72,.92,border))*(1.-.86*smoothstep(.56,.97,q.y));
float2 lamp=float2(.34*sin(Seed*21.),-.27+.12*sin(Seed*33.));
float2 d=(q-lamp)*float2(.93,1.4);
float vig=.22+1.04*exp(-dot(d,d)*1.77);
float curtain=smoothstep(.32,.84,q.x*sign(Seed-.65)+.33*q.y);
float veil=1.-.78*curtain;
float3 amber=lerp(float3(.82,.24,.044),float3(1.,.56,.184),Seed);
float lit=smoothstep(.15,.38,Seed);
float glow=lit*(.43+.96*Seed)*vig*opacity*veil;
float3 sky=float3(.008,.022,.062)*(.42+.58*saturate(q.y+.2));
float3 rim=float3(.024,.024,.033)+float3(.21,.084,.024)*glow*saturate(-q.y);
return lerp(rim,sky+amber*glow,(1.-bevel)*(.11+.89*mullion));
