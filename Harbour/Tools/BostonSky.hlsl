// Twilight looking west. The two decks of cloud drift in the same wind,
// with less apparent motion near the horizon. Distant rooftops stay in world space.
struct Vapour {
    float noise(float2 uv) {
        float2 cell=floor(uv),f=frac(uv);
        f=f*f*f*(f*(f*6.-15.)+10.);
        float4 corners=cell.x+cell.y*113.+float4(0.,1.,113.,114.);
        float4 n=frac(sin(corners)*43758.545);
        return lerp(lerp(n.x,n.y,f.x),lerp(n.z,n.w,f.x),f.y);
    }
    float layer(float2 uv) {
        float sum=0.,w=.51;
        [unroll] for(int k=0;k<6;k++) {
            sum+=w*noise(uv);
            uv=mul(float2x2(1.61,-1.26,1.26,1.61),uv)+7.93;
            w*=.5;
        }
        return sum;
    }
};
Vapour c;
float y=Pos.y,z=Pos.z;
float h=saturate((z-375.)/1010.);
float west=exp(-abs(y-390.)*.00039);

// Last light over King Street. Leave a narrow, pale strip under the blue
// hour glow. The source of light has set below the roofs.
float3 horizon=lerp(float3(.116,.174,.281),float3(.242,.262,.292),west);
float3 middle=lerp(float3(.031,.071,.169),float3(.065,.117,.206),west);
float3 sky=lerp(horizon,middle,smoothstep(.036,.59,h));
sky=lerp(sky,float3(.006,.016,.061),smoothstep(.36,1.04,h));
sky+=float3(.061,.042,.012)*exp(-pow(abs((z-560.)*.0044),2.))*west;

// Wind shear aloft is subtle. Upper wisps and the lower bank have their
// own advection and evolve independently. Their clock is in game seconds.
float2 iceUV=float2((y-.63*Clock)/1740.,z/137.);
iceUV.y+=.19*sin(iceUV.x*4.)-.17*iceUV.x;
float ice=c.layer(iceUV+4.84);
sky+=float3(.054,.063,.092)*smoothstep(.445,.85,ice)*(.56+.44*west);

// Perspective compresses the movement and apparent thickness of clouds
// approaching the horizon. Sample along the light to shade the underside.
// Project the layer before translating it. Multiplying elapsed time by
// height-dependent speed would stretch the cloud shapes on long runs.
float perspective=lerp(1.21,.98,smoothstep(.0,1.0,h));
float2 uv=float2((y*perspective-2.17*Clock)/812.,(z-412.)/354.);
uv.y=1.49*log2(max(.5,uv.y+.56))+.38;
float2 eddy=float2(.53,.39)*(c.layer(uv*.69+float2(1.71,9.8)+float2(.00073,-.00022)*Clock)-.44);
uv+=eddy;
float2 base=uv+float2(4.9,27.8);
float vapour=c.layer(base);
float2 lightDir=float2((390.-y)*.000023,-.135);
float edge=saturate((vapour-c.layer(base+lightDir))*3.2+.1);
float cover=smoothstep(.40,.683,vapour)*smoothstep(.04,.47,h);
float3 shadow=lerp(float3(.069,.097,.161),float3(.007,.014,.047),h);
float3 cloud=shadow+float3(.054,.068,.08)*(1.-smoothstep(.45,.77,vapour));
cloud+=edge*float3(.098,.115,.155)*(.32+.68*west)*(1.-.67*h);
sky=lerp(sky,cloud,cover);
sky+=float3(.022,.02,.018)*smoothstep(.36,.49,vapour)*(1.-cover)*(.39+.61*west);

// A westward view from the harbour. The rise behind the Town House is
// carried by the roofs. Do not put a separate ridge behind the steeples.
// These small distant forms stay below the foreground civic landmarks.
// A few distant gables and chimney pots in the gaps between the 3D
// blocks. Keep the slope low enough for the steeples to break clear.
float lot=y/154.+.43;
float parcel=floor(lot);
float4 r=frac(sin(parcel*float4(13.7,9.19,32.75,52.81)+float4(7.,49.,17.,4.))*4527.);
float u=frac(lot);
float peak=1.-abs(2.*u-1.);
float pitch=r.g>.40?peak*61.:min(peak*3.,1.)*36.;
float lift=84.*exp(-pow(abs((y+420.)/1220.),2.));
float eaves=225.+lift+r.r*90.;
float stack=step(abs(u-(.23+.54*r.b)),.043)*72.*step(.31,r.a);
float top=eaves+max(pitch,stack);
float3 fog=lerp(float3(.055,.082,.146),float3(.121,.155,.232),.32+.16*r.g+.18*west);
fog+=.024*(1.-smoothstep(-9.,4.,z-eaves));
fog*=1.-.19*smoothstep(.02,.91,peak);
float2 panes=abs(frac(float2(u*3.,(z-eaves)/55.))-.5);
float windows=(1.-smoothstep(.105,.173,panes.x))*(1.-smoothstep(.155,.231,panes.y));
fog+=float3(.107,.045,.013)*windows*step(z,eaves)*step(.68,frac(parcel*2.73+floor(u*3.)*.385));
return lerp(sky,fog,1.-smoothstep(-2.5,2.5,z-top));
