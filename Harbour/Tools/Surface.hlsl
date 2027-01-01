// Height derivatives drive both the lighting normal and the silhouettes of reflected light.
// Fade capillary detail in the far channel to avoid temporal sparkle behind the characters.
// Keep the lee of the dock more detailed than the distant channel.
float nearWater = 1.0-smoothstep(-120.,1450.,p.x);
float2 q = p + float2(7.5*sin(a.y)+2.1*chopHeight,4.7*sin(a.z)+5*cos(a.w));
// Smoothly interpolated current eddies at two scales. Their drift and the
// intersection of the wave trains determine which crests catch light.
struct Eddies
{
    float sampleField(float2 uv)
    {
        float2 cell = floor(uv);
        float2 f = frac(uv);
        f = f*f*(3.-2.*f);
        float4 corners = dot(cell, float2(1.,113.)) + float4(0.,1.,113.,114.);
        float4 v = frac(sin(corners) * 43758.5453);
        return dot(lerp(v.xz,v.yw,f.x),float2(1.-f.y,f.y))-.5;
    }
};
Eddies current;
float flow = current.sampleField(q*float2(.043,.031) + float2(-t,.46*t));
float drift = current.sampleField(q*float2(.139,.064) + float2(.75*t,-.9*t));
q += float2(15.*flow+4.*drift,8.*flow-6.*drift);
float4 r = q.x*float4(.107,-.151,.21,.052)+q.y*float4(.038,.072,-.042,.105)
           +t*float4(-7.24,-8.63,-9.3,-6.37);
float4 cap = sin(r + cos(r.wxyz)*.54);
float fine = sin(q.x*.42-q.y*.082+cap.x+cap.y*1.63-10.1*t);
float2 chop = float2(.055*drift,-.044*flow) + float2(dot(cap,float4(.035,.028,.028,.016))+fine*.018,
                     dot(cap,float4(.027,-.026,.013,.051)));
float2 broadSlope=grad;
grad += Chop * chop * lerp(.19,1.,nearWater);
// Expanding concentric raindrop rings across the near and mid harbour water.
if(RainAmt>.02) {
    [unroll] for(int ri=0;ri<3;ri++) {
        float sc = ri==0 ? .0135 : (ri==1 ? .0215 : .0310);
        float2 rp = p * sc + float2(ri*7.3, ri*13.1);
        float2 rc = floor(rp), rf = frac(rp) - .5;
        float rs = frac(sin(dot(rc, float2(127.1, 311.7))) * 43758.5453);
        float rt = frac(Clock * (1.75 + .48*ri) + rs);
        float2 ctr = (frac(float2(rs*11.3, rs*27.9)) - .5) * .42;
        float2 dv = rf - ctr;
        float rd = length(dv);
        float wave = sin((rd - rt*.46) * 38.) * exp(-abs(rd - rt*.46) * 12.) * (1. - rt) * smoothstep(.02, .14, rd);
        grad += normalize(dv + 1e-4) * wave * RainAmt * lerp(.22, .48, nearWater);
    }
}

// Each post is a radial wave source. Jitter the crest and let it dissipate as it spreads.
float2 post = float2(p.x-(p.x<0.?FrontPostX:200.),p.y-240.*round(p.y/240.));
float radius = length(post);
float d = max(0.,radius-21.5);
float w = exp(-.046*d);
float seed = round(p.y/240.)*2.39996;
float phase = d*.21-t*4.1 + seed + sin(p.y*.061+t*.72) + cap.x*.51;
float pulse = .55+.45*sin(1.57*t+seed+.013*p.y);
grad += post/max(1.,radius)*(.053*w*sin(phase)*pulse);
float edge = d + 3.6*cap.y + 4.*cap.z + fine*2.25;
float scatter = .5+.25*cap.y+.18*cap.w+.14*fine+.11*cap.x;
float foamBreak = smoothstep(.27,.74,scatter);
// The posts finish at +/-960 cm. Broken arcs peel away from each wet edge.
float atPost = 1.-smoothstep(1010.,1060.,abs(p.y));
float fringe = (1.-smoothstep(1.,11.+pulse*8.,edge))*foamBreak;
float flecks = current.sampleField(p*.39+float2(-1.9*t,1.4*t));
float arc = smoothstep(.61,.98,sin(phase+1.8*flow+.63*drift));
float lace = arc*smoothstep(.35,.75,scatter+.44*flecks)*exp(-.044*d);
float foam = saturate(FoamStrength*atPost*(fringe*(.71+.62*flecks)+(.08+.42*pulse)*lace));
float whitecap = smoothstep(.115,.23,-broadSlope.x) * smoothstep(.31,.83,scatter+.32*flow);
foam = saturate(foam + FoamStrength*.55*whitecap*smoothstep(.1,.45,drift+flecks*.45));
float shade = p.x<0. ? smoothstep(-NearEdgeX-39.,-NearEdgeX+142.,-p.x) : smoothstep(189.,370.,p.x);
float3 N = normalize(float3(-grad,1.));
WaveNormal = N;
// For the dock camera, +Y points right and +X recedes. Limit screen refraction
// to a few pixels so that shallow fish remain legible through small ripples.
float2 lens=lerp(broadSlope,grad,.25);
Bend = clamp(float2(lens.y,-lens.x)*float2(.0045,.0035),-.00055,.00055)*nearWater;
Rough = .162 + .03*cap.x + foam*.32;
// Vary the amount of light returned by the water under the pier and between swells.
float trough = smoothstep(-2.4,2.6,chopHeight + .65*cap.z + .47*cap.y);
float3 skyWater = lerp(float3(.004,.030,.055), MidCol.rgb*.28 + HorizonCol.rgb*.14, .62);
skyWater = lerp(skyWater, skyWater*float3(.76,.84,.96), SnowAmt*.65);
float3 body = lerp(skyWater*.22, skyWater, trough);
float3 light = body * (.12+.88*shade) * (.45+.55*nearWater);

// Broken amber accents along the two near lanterns’ reflection paths.
float across = p.y - (p.y<0. ? LampY.x : LampY.y) * (p.x-Eye.x)/(NearLampX-Eye.x);
float lamp = exp(-abs(across+grad.y*260.)*.019) * smoothstep(-NearEdgeX+2.,-NearEdgeX+372.,-p.x);
float sparkle = smoothstep(.034,.104,-grad.x+.032*cap.z) * smoothstep(.21,.64,scatter);
light += Glints * float3(1.,.46,.135)*lamp*(.034+1.68*sparkle) * lerp(.06,1.,LampAmt);
float ripple = smoothstep(.28,.64,flow+.54*drift+.16*cap.x) * smoothstep(.025,.085,grad.x);
float3 rippleCol = lerp(float3(.058,.129,.166), HorizonCol.rgb*.58 + SunGlowCol.rgb*.25*SunGlowCol.a, .65);
light += rippleCol * ripple * nearWater * shade;
float3 foamLight = lerp(float3(.16,.36,.4), HorizonCol.rgb*1.15 + float3(.08,.10,.12), .55);
Radiance = lerp(light,foamLight,foam);
return lerp(float3(.002,.019,.035),float3(.4,.67,.8),foam);
