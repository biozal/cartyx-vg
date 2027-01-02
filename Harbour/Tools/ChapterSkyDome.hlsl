// 360-degree 3D spherical sky dome matching the Title Screen aesthetic:
// real 3D atmospheric Rayleigh/Mie gradients, 3D spherical pinpoint astronomical
// starfield & diagonal Milky Way, directional solar/lunar halos aligned to the
// real 3D Sun & 3D Moon spheres, and seamless 3D sky-hemisphere clouds.
struct DomeOps {
    float hash21(float2 p) {
        float3 p3 = frac(float3(p.xyx) * 0.1031);
        p3 += dot(p3, p3.yzx + 33.33);
        return frac((p3.x + p3.y) * p3.z);
    }
    float noise(float2 uv) {
        float2 cell = floor(uv), f = frac(uv);
        f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float a = hash21(cell);
        float b = hash21(cell + float2(1.0, 0.0));
        float c = hash21(cell + float2(0.0, 1.0));
        float d = hash21(cell + float2(1.0, 1.0));
        return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
    }
    float fbm(float2 uv) {
        float sum = 0.0, w = 0.50;
        [unroll] for (int k = 0; k < 5; k++) {
            sum += w * noise(uv);
            uv = mul(float2x2(1.62, -1.24, 1.24, 1.62), uv) + float2(7.31, 3.17);
            w *= 0.50;
        }
        return sum;
    }
    float cumulusField(float2 uv) {
        float sum = 0.0, w = 0.52;
        [unroll] for (int k = 0; k < 5; k++) {
            float n = noise(uv);
            float billow = 1.0 - abs(n * 2.0 - 1.0);
            sum += w * lerp(n, billow, 0.38);
            uv = mul(float2x2(1.64, -1.20, 1.20, 1.64), uv) + float2(5.19, 9.43);
            w *= 0.49;
        }
        return saturate((sum - 0.27) / 0.49);
    }
    float cloudDensity(float2 p, float cover, float t, float wind) {
        float2 drift = float2(-0.022, 0.008) * t * (0.45 + wind);
        float2 q = p + drift;
        float2 warp = float2(
            fbm(q * 0.48 + float2(1.7, 9.2) + drift * 0.22),
            fbm(q * 0.48 + float2(8.3, 2.8) - drift * 0.16)
        ) - 0.5;
        float2 warped = q + warp * 0.80;
        float macro = cumulusField(warped * 0.78 + float2(3.4, 11.2));
        float detail = fbm(warped * 2.55 + drift * 0.55 + float2(14.1, 5.7));
        float shape = saturate(macro * 0.78 + (detail - 0.15) * 0.30);
        float thresh = lerp(0.99, 0.22, saturate(cover));
        float soft = lerp(0.14, 0.24, saturate(cover));
        return smoothstep(thresh, thresh + soft, shape);
    }
};
DomeOps S;

// True 3D spherical view direction from camera
float3 d = normalize(Pos - Viewer);

// Gentle horizon dip (-0.068) aligns the sea/skyline horizon seamlessly with elevated
// HD-2D views while preserving full zenith progression all the way to d.z = +1.0.
float elev = d.z + 0.068;
float h = saturate(elev / 0.34);
float upFull = saturate(elev / 0.95);

// True 3D unit directions to the moving 3D Sun & 3D Moon spheres
float3 sDir = normalize(SunDir.xyz + float3(0.0001, 0.0, 0.0));
float3 mDir = normalize(MoonDir.xyz + float3(0.0001, 0.0, 0.0));
float sunCos = clamp(dot(d, sDir), -1.0, 1.0);
float moonCos = clamp(dot(d, mDir), -1.0, 1.0);
float sunAng = acos(sunCos);
float moonAng = acos(moonCos);

// 1. Atmospheric gradient (Rayleigh horizon -> mid -> zenith)
float3 sky = lerp(HorizonCol.rgb, MidCol.rgb, smoothstep(0.0, 0.22, h));
sky = lerp(sky, ZenithCol.rgb, smoothstep(0.16, 0.72, upFull));

// Directional solar / twilight Mie atmospheric scatter around the real 3D Sun
float horizonBand = exp(-pow(max(h, 0.0) * 2.75, 1.55));
float weatherHaze = saturate(RainAmt * 0.65 + SnowAmt * 0.72 + CloudDark * 0.32);
float sunScatter = (exp(-sunAng * 3.2) * 0.38 + exp(-sunAng * 11.0) * 0.55 + exp(-sunAng * 32.0) * 0.65 * SunVis);
float azBias = exp(-abs(atan2(d.y, d.x) - atan2(sDir.y, sDir.x)) * 2.0);
sky += SunGlowCol.rgb * (sunScatter + horizonBand * 0.28 * (0.35 + 0.65 * azBias)) * SunGlowCol.a * (1.0 - weatherHaze * 0.55);

// Soft Title-Screen atmospheric lunar scatter around the real 3D Moon
if (MoonVis > 0.005) {
    float lunarScatter = (exp(-moonAng * 5.2) * 0.50 + exp(-moonAng * 1.9) * 0.14) * MoonVis * (1.0 - weatherHaze * 0.55);
    sky += float3(0.088, 0.128, 0.210) * lunarScatter;
}

// Horizon atmospheric mist blended smoothly into weather fog
sky = lerp(sky, FogTint.rgb * 1.08, horizonBand * (0.14 + 0.48 * weatherHaze));

// 2. Exact Title-Screen 3D Astronomical Starfield & Subtle Diagonal Milky Way
if (StarVis > 0.005) {
    float starMask = StarVis * smoothstep(0.02, 0.22, h) * (1.0 - weatherHaze * 0.76);
    float moonSuppress = smoothstep(0.045, 0.18, moonAng * lerp(1.0, 1.0, MoonVis));
    moonSuppress = lerp(1.0, moonSuppress, MoonVis);

    // Subtle diagonal Milky Way band (matches Title_StarDome)
    float mwAxis = dot(d, normalize(float3(0.28, -0.58, 0.76)));
    float mwBand = exp(-mwAxis * mwAxis * 16.0) * smoothstep(0.06, 0.34, h);
    float mwNoise = 0.5 + 0.5 * sin(d.x * 19.0 + d.y * 13.0) * cos(d.y * 23.0 - d.z * 17.0);
    sky += float3(0.014, 0.021, 0.040) * mwBand * (0.45 + 0.55 * mwNoise) * starMask * moonSuppress;

    // Crisp 3D spherical-direction pinpoint stars (1-2px astronomical stars)
    float az = atan2(d.y, d.x) + TimeOfDay * 0.025;
    float el = asin(clamp(d.z, -1.0, 1.0));
    float2 skyUV = float2(az * cos(el * 0.65), el);

    float3 stars = 0.0;
    [unroll] for (int layer = 0; layer < 3; layer++) {
        float density = (layer == 0) ? 130.0 : ((layer == 1) ? 245.0 : 410.0);
        float thresh  = (layer == 0) ? 0.986 : ((layer == 1) ? 0.978 : 0.968);
        float ptRad   = (layer == 0) ? 0.18  : ((layer == 1) ? 0.14  : 0.11);
        float gain    = (layer == 0) ? 2.65  : ((layer == 1) ? 1.55  : 0.85);

        float2 gv = skyUV * density + float2(layer * 31.7, layer * 17.3);
        float2 cid = floor(gv);
        float2 f = frac(gv);

        float h1 = frac(sin(dot(cid, float2(127.1, 311.7))) * 43758.5453);
        float h2 = frac(sin(dot(cid, float2(269.5, 183.3))) * 43758.5453);
        float h3 = frac(sin(dot(cid, float2(419.2, 371.9))) * 43758.5453);

        if (h1 > thresh) {
            float2 starPos = 0.22 + 0.56 * float2(h2, h3);
            float dist = length(f - starPos);
            float mag = saturate((h1 - thresh) / (1.0 - thresh));
            float core = smoothstep(ptRad, 0.0, dist);
            core = core * core * core;
            float twinkle = 0.72 + 0.28 * sin(Clock * (1.8 + h2 * 3.6) + h3 * 42.0);
            float3 tint = lerp(float3(0.76, 0.86, 1.0), float3(1.0, 0.91, 0.76), h3);
            stars += tint * core * (0.35 + 0.65 * mag) * gain * twinkle;
        }
    }
    sky += stars * starMask * moonSuppress;
}

// 3. Seamless 3D Hemisphere Clouds (complements UE5 VolumetricClouds near the horizon)
if (CloudCover > 0.003 && elev > -0.02) {
    float effCover = saturate(CloudCover);
    float persp = max(elev, 0.02) + 0.26;
    float2 cloudP = float2(d.y, d.x) * (1.65 / persp);
    float horizonFade = smoothstep(0.0, 0.16, h);

    bool useMoon = (SunVis < 0.05 && MoonVis > 0.15);
    float3 keyDir = useMoon ? mDir : sDir;
    float keyAng = useMoon ? moonAng : sunAng;
    float2 lightStep = normalize(float2(keyDir.y - d.y, keyDir.x - d.x) + float2(0.001, 0.05)) * 0.20;

    float d0 = S.cloudDensity(cloudP, effCover, Clock, WindAmt);
    if (d0 > 0.003) {
        float occ = 0.0;
        occ += S.cloudDensity(cloudP + lightStep * 0.55, effCover, Clock, WindAmt) * 0.40;
        occ += S.cloudDensity(cloudP + lightStep * 1.35, effCover, Clock, WindAmt) * 0.35;
        occ += S.cloudDensity(cloudP + lightStep * 2.40, effCover, Clock, WindAmt) * 0.25;

        float beer = exp(-occ * lerp(1.65, 2.55, CloudDark));
        float powder = 1.0 - exp(-d0 * 2.5);
        float lit = saturate(beer * (0.50 + 0.65 * powder) + 0.12 * (1.0 - d0));
        float silver = (exp(-keyAng * 8.5) * 0.55 + exp(-keyAng * 22.0) * 0.85) * exp(-occ * 1.2) * (1.0 - 0.48 * CloudDark);

        float3 shadCol = lerp(CloudShad.rgb, CloudShad.rgb * 0.55, CloudDark);
        float3 litCol = lerp(CloudLit.rgb, CloudLit.rgb * 0.72, CloudDark * 0.65);
        float3 cloudCol = lerp(shadCol, litCol, lit);
        float3 rimTint = useMoon ? float3(0.56, 0.72, 1.02) : lerp(CloudLit.rgb, SunGlowCol.rgb * 1.25 + float3(0.18, 0.14, 0.08), 0.68);
        cloudCol += rimTint * silver * (0.35 + 0.65 * (1.0 - d0 * 0.5));

        float distMist = 1.0 - smoothstep(0.02, 0.32, h);
        cloudCol = lerp(cloudCol, lerp(HorizonCol.rgb, FogTint.rgb, 0.42), distMist * 0.55);

        float alpha = saturate(d0 * horizonFade * lerp(0.72, 0.92, effCover));
        sky = lerp(sky, cloudCol, alpha);
    }
}

return sky;
