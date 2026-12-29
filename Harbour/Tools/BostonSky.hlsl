// Twilight looking west. The two decks of cloud drift in the same wind,
// with less apparent motion near the horizon. Terrain stays in world space.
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
float h=saturate((z-518.)/834.);
float sun=exp(-abs(y-710.)*.00046);
float band=exp(-pow(abs((z-625.)*.0031),2.));
float3 amber=lerp(float3(.28,.099,.082),float3(.84,.327,.107),sun);
float3 rose=lerp(float3(.161,.083,.134),float3(.39,.169,.147),sun);
float3 sky=lerp(amber,rose,smoothstep(.04,.42,h));
sky=lerp(sky,float3(.022,.053,.132),smoothstep(.21,.99,h));
sky+=float3(.32,.109,.028)*band*sun*sun;

// Thin, sheared cirrus picks up the last sunlight above a cooler layer.
float2 high=float2((y-1.54*Clock)/1780.,z/114.);
high.y+=.17*sin(high.x*4.)-.18*high.x;
float ice=c.layer(high+4.84);
sky+=float3(.21,.119,.084)*smoothstep(.48,.83,ice)*(.63+.37*sun);

// Foreshorten the lower cloud bases and sample along the incident
// light direction. Dense banks shade one another and have bright lower rims.
float2 uv=float2((y-4.7*Clock)/932.,(z-510.)/338.);
uv.y=1.47*log2(max(.5,uv.y+.55))+.55;
float warp=c.layer(uv*.67+float2(1.71,9.8));
uv+=float2(warp*.53,warp*.36);
float2 lightDir=float2((710.-y)*.000032,-.115);
float vapour=c.layer(uv+float2(4.9,27.8));
float density=vapour*.82+warp*.18;
float along=c.layer(uv+float2(4.9,27.8)+lightDir);
float edge=saturate((vapour-along)*3.4+.08);
float cover=smoothstep(.37,.647,density)*smoothstep(.03,.54,h);
float3 shadow=lerp(float3(.115,.077,.116),float3(.019,.029,.073),h);
float3 cloud=shadow+float3(.095,.064,.065)*(1.-smoothstep(.47,.78,density));
cloud+=edge*float3(.367,.146,.071)*(.33+.67*sun)*(1.-.67*h);
sky=lerp(sky,cloud,cover);
sky+=float3(.108,.049,.029)*smoothstep(.34,.48,density)*(1.-cover)*(.42+.58*sun);

// Haze over two ridges. Fine silhouette detail is independent of cloud time.
float range=c.layer(float2(y*.00124,27.));
float ridge=451.+257.*range+54.*c.layer(float2(.0078*y,15.))+17.*c.noise(float2(y*.15,13.));
float haze=1.-smoothstep(0.,181.,ridge-z);
float3 granite=lerp(float3(.095,.079,.155),float3(.203,.119,.15),haze);
granite+=sun*float3(.187,.082,.035)+.06*(range-.43);
sky=lerp(sky,granite,1.-smoothstep(-18.,10.,z-ridge));
float hill=303.+271.*c.layer(float2(y*.0019,9.))+51.*c.layer(float2(y*.013,2.))+14.*c.noise(float2(y*.115,7.));
float3 foothill=lerp(float3(.051,.052,.134),float3(.107,.087,.147),smoothstep(0.,169.,hill-z));
return lerp(sky,foothill,1.-smoothstep(-9.,7.,z-hill));
