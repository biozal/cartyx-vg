// Dynamic Boston celestial dome: continuous day/night phases, isotropic circular
// sun & moon, twinkling stars & Milky Way, volumetric-lit multi-layer clouds (0..100%),
// weather haze, and world-anchored distant Boston rooftops.
struct SkyOps {
    float hash21(float2 p) {
        float3 p3 = frac(float3(p.xyx) * 0.1031);
        p3 += dot(p3, p3.yzx + 33.33);
        return frac((p3.x + p3.y) * p3.z);
    }
    float2 hash22(float2 p) {
        float3 p3 = frac(float3(p.xyx) * float3(0.1031, 0.1030, 0.0973));
        p3 += dot(p3, p3.yzx + 33.33);
        return frac((p3.xx + p3.yz) * p3.zy);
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
        // Normalize cleanly into [0, 1] so threshold maps predictably with CloudCover.
        return saturate((sum - 0.27) / 0.49);
    }
    float cloudDensity(float2 p, float cover, float t, float wind) {
        float2 drift = float2(-0.028, 0.006) * t * (0.45 + wind);
        float2 q = p + drift;
        float2 warp = float2(
            fbm(q * 0.48 + float2(1.7, 9.2) + drift * 0.22),
            fbm(q * 0.48 + float2(8.3, 2.8) - drift * 0.16)
        ) - 0.5;
        float2 warped = q + warp * 0.85;
        float macro = cumulusField(warped * 0.82 + float2(3.4, 11.2));
        float detail = fbm(warped * 2.65 + drift * 0.55 + float2(14.1, 5.7));
        float shape = saturate(macro * 0.78 + (detail - 0.15) * 0.30);
        float thresh = lerp(0.99, 0.20, saturate(cover));
        float soft = lerp(0.14, 0.24, saturate(cover));
        return smoothstep(thresh, thresh + soft, shape);
    }
    float starLayer(float2 uv, float scale, float density, float clock, out float3 tint) {
        float2 gv = uv * scale;
        float2 id = floor(gv);
        float2 f = frac(gv) - 0.5;
        float2 rnd = hash22(id + scale * 17.3);
        float seed = hash21(id * 1.37 + scale * 31.1);
        tint = float3(1.0, 1.0, 1.0);
        if (seed > density) return 0.0;
        float2 offset = (rnd - 0.5) * 0.72;
        float d = length(f - offset);
        float mag = pow(saturate(1.0 - seed / density), 1.75);
        float core = exp(-d * d * lerp(190.0, 58.0, mag));
        float twinkle = 0.76 + 0.24 * sin(clock * (1.8 + 4.4 * rnd.x) + seed * 62.83);
        float temp = frac(seed * 29.7);
        tint = temp < 0.35 ? float3(0.74, 0.86, 1.12) : (temp < 0.78 ? float3(1.0, 0.98, 0.94) : float3(1.12, 0.84, 0.62));
        return core * (0.30 + 1.45 * mag) * twinkle;
    }
};
SkyOps S;

// True isotropic view-ray angles anchored at infinity so celestial objects never distort or slide.
float3 toSky = Pos - Viewer;
float3 rawDir = normalize(toSky);
float azim = atan2(rawDir.y, rawDir.x);
float rawPitch = asin(clamp(rawDir.z, -1.0, 1.0));
// Skyline sits at Z ~= 380 on the sky plane; visible sky band spans ~0.088 rad above skyline.
float horizonPitch = atan2(380.0 - Viewer.z, max(Pos.x - Viewer.x, 1000.0));
float pitchAbove = rawPitch - horizonPitch;
float h = saturate(pitchAbove / 0.088);

// SunDir / MoonDir pack (targetAzim, targetH, 0) in screen-sky dome coordinates.
float2 sunPos = float2(SunDir.x, horizonPitch + SunDir.y * 0.088);
float2 moonPos = float2(MoonDir.x, horizonPitch + MoonDir.y * 0.088);
float2 skyAngle = float2(azim, rawPitch);
float2 sunDelta = skyAngle - sunPos;
float2 moonDelta = skyAngle - moonPos;
float sunAng = length(sunDelta);
float moonAng = length(moonDelta);

// 1. Atmospheric gradient (Rayleigh horizon -> mid -> zenith + solar/twilight Mie scatter).
float3 sky = lerp(HorizonCol.rgb, MidCol.rgb, smoothstep(0.02, 0.48, h));
sky = lerp(sky, ZenithCol.rgb, smoothstep(0.30, 1.02, h));

// Directional solar & twilight Mie glow radiating naturally from the sun's true azimuth/elevation.
float horizonBand = exp(-pow(h * 2.85, 1.6));
float sunProxWide = exp(-sunAng * 3.1);
float sunProxTight = exp(-sunAng * 10.5);
float westGlow = exp(-abs(azim - SunDir.x) * 2.4);
sky += SunGlowCol.rgb * (sunProxWide * 0.34 + sunProxTight * 0.42 + horizonBand * 0.30 * (0.35 + 0.65 * westGlow)) * SunGlowCol.a;

// Subtle horizon atmospheric mist, strengthened smoothly in rain, snow, and overcast.
float weatherHaze = saturate(RainAmt * 0.65 + SnowAmt * 0.72 + CloudDark * 0.32);
sky = lerp(sky, FogTint.rgb * 1.12, horizonBand * (0.14 + 0.46 * weatherHaze));

// 2. Isotropic circular Stars & painterly Milky Way (visible at night/dusk).
if (StarVis > 0.005) {
    float starMask = StarVis * smoothstep(0.08, 0.34, h) * (1.0 - weatherHaze * 0.76);
    float2 celUV = float2(azim + TimeOfDay * 0.032, rawPitch);
    // Diagonal galactic Milky Way dust band across the night sky
    float2 galUV = float2(celUV.x * 0.86 + (celUV.y - horizonPitch) * 2.4, -celUV.x * 0.42 + (celUV.y - horizonPitch) * 4.2);
    float galCore = exp(-pow((galUV.y - 0.22) * 5.2, 2.0));
    float galDust = S.fbm(galUV * float2(7.0, 10.0) + float2(3.1, 1.7));
    float galRift = S.fbm(galUV * float2(12.0, 17.0) + float2(9.4, 5.2));
    float milky = galCore * smoothstep(0.30, 0.76, galDust) * (1.0 - 0.50 * smoothstep(0.45, 0.74, galRift));
    float moonWash = 1.0 - 0.82 * exp(-moonAng * 18.0) * MoonVis;
    sky += float3(0.052, 0.072, 0.128) * milky * starMask * moonWash;

    float3 tintA, tintB, tintC;
    float s1 = S.starLayer(celUV, 52.0, 0.12, Clock, tintA);
    float s2 = S.starLayer(celUV + float2(1.73, 0.61), 108.0, 0.16, Clock * 1.15, tintB);
    float s3 = S.starLayer(celUV + float2(3.41, 2.19), 185.0, 0.14, Clock * 0.85, tintC);
    sky += (tintA * s1 * 1.15 + tintB * s2 * 0.62 + tintC * s3 * 0.30) * starMask * moonWash;
}

// 3. Perfectly Circular Sun & Moon Discs (occluded naturally by clouds drawn next).
if (SunVis > 0.005) {
    float sunR = 0.0115;
    float sunDisc = 1.0 - smoothstep(sunR * 0.78, sunR * 1.18, sunAng);
    float sunHalo = exp(-sunAng * 24.0) * 0.72 + exp(-sunAng * 7.5) * 0.28;
    float sunMask = SunVis * smoothstep(-0.04, 0.08, h) * (1.0 - weatherHaze * 0.70);
    sky += SunGlowCol.rgb * sunHalo * sunMask;
    sky += lerp(SunGlowCol.rgb, float3(1.0, 0.98, 0.92), 0.78) * sunDisc * 3.8 * sunMask;
}

if (MoonVis > 0.005) {
    float moonR = 0.0138;
    float moonMask = MoonVis * smoothstep(0.06, 0.18, h) * (1.0 - weatherHaze * 0.62);
    // Soft cool silver-blue lunar corona
    float lunarHalo = exp(-moonAng * 26.0) * 0.38 + exp(-moonAng * 9.0) * 0.13;
    sky += float3(0.46, 0.62, 0.92) * lunarHalo * moonMask;
    if (moonAng < moonR * 1.25) {
        float2 mp = moonDelta / moonR;
        float r2 = dot(mp, mp);
        float disc = 1.0 - smoothstep(0.84, 1.02, sqrt(r2));
        float mz = sqrt(max(0.0, 1.0 - r2));
        float3 mNorm = normalize(float3(mp.x, mp.y, mz));
        // Sculpted waxing-gibbous phase lighting + realistic lunar maria craters
        float3 phaseLight = normalize(float3(0.58, 0.22, 0.78));
        float litSide = smoothstep(-0.16, 0.26, dot(mNorm, phaseLight));
        float maria = S.fbm(mp * 3.2 + float2(4.2, 7.8));
        float crater = S.fbm(mp * 8.5 + float2(1.9, 6.3));
        float3 moonCol = lerp(float3(0.50, 0.58, 0.72), float3(0.96, 0.97, 1.02), smoothstep(0.30, 0.70, maria * 0.75 + crater * 0.25));
        float earthshine = 0.07 + 0.93 * litSide;
        float limb = 0.74 + 0.26 * mz;
        sky = lerp(sky, moonCol * earthshine * limb * 1.50, disc * saturate(moonMask * 1.35));
    }
}

// 4. Multi-layer volumetric-lit perspective clouds (100% spotless clear when CloudCover == 0).
if (CloudCover > 0.002) {
    float effCover = saturate(CloudCover);
    // Perspective sky-plane projection: large sculpted billows overhead receding cleanly to the horizon.
    float persp = h + 0.32;
    float2 cloudP = float2(azim * 2.15 / persp, 1.38 / persp);
    float horizonFade = smoothstep(0.02, 0.20, h);

    // Key light direction in cloud-plane UV space for volumetric self-shadowing & silver linings.
    bool useMoon = (SunVis < 0.05 && MoonVis > 0.15);
    float2 keyPos = useMoon ? moonPos : sunPos;
    float keyAng = useMoon ? moonAng : sunAng;
    float2 toKey = keyPos - skyAngle;
    float2 lightStep = normalize(float2(toKey.x, toKey.y * 5.0) + float2(0.001, 0.08)) * 0.22;

    // Layer A: High-altitude wispy ice cirrus streaks (absent in Clear, subtle in Overcast)
    float cirrusAmt = saturate(effCover * 1.45) * (1.0 - 0.65 * CloudDark);
    if (cirrusAmt > 0.01) {
        float2 cUV = float2(cloudP.x * 0.44 - Clock * 0.0045 * (0.5 + WindAmt), cloudP.y * 0.85);
        cUV.y += 0.22 * sin(cUV.x * 1.5);
        float cBase = S.fbm(cUV * float2(1.3, 3.0) + float2(6.4, 2.9));
        float cStreak = S.fbm(cUV * float2(3.4, 7.6) + float2(cBase * 1.5, 4.1));
        float cirrus = smoothstep(0.46, 0.82, cBase * 0.64 + cStreak * 0.36) * cirrusAmt * horizonFade * 0.52;
        float3 cirrusCol = lerp(CloudLit.rgb * 0.90, SunGlowCol.rgb * 0.75 + CloudLit.rgb * 0.55, 0.35 * SunGlowCol.a);
        sky = lerp(sky, max(sky, cirrusCol), cirrus);
    }

    // Layer B: Sculpted volumetric cumulus / stratocumulus / storm deck
    float d0 = S.cloudDensity(cloudP, effCover, Clock, WindAmt);
    if (d0 > 0.003) {
        // 4-step optical depth march toward Sun or Moon
        float occ = 0.0;
        occ += S.cloudDensity(cloudP + lightStep * 0.55, effCover, Clock, WindAmt) * 0.38;
        occ += S.cloudDensity(cloudP + lightStep * 1.30, effCover, Clock, WindAmt) * 0.32;
        occ += S.cloudDensity(cloudP + lightStep * 2.35, effCover, Clock, WindAmt) * 0.20;
        occ += S.cloudDensity(cloudP + lightStep * 3.60, effCover, Clock, WindAmt) * 0.10;

        float beer = exp(-occ * lerp(1.75, 2.75, CloudDark));
        float powder = 1.0 - exp(-d0 * 2.6);
        float lit = saturate(beer * (0.50 + 0.68 * powder) + 0.12 * (1.0 - d0));
        float topBias = saturate(smoothstep(0.08, 0.76, h) * 0.38 + (1.0 - occ) * 0.62);
        lit = saturate(lit * (0.62 + 0.48 * topBias));

        // Henyey-Greenstein silver lining / warm sunset rim around Sun or Moon
        float silver = (exp(-keyAng * 9.5) * 0.60 + exp(-keyAng * 26.0) * 0.90) * exp(-occ * 1.25) * (1.0 - 0.48 * CloudDark);

        float3 shadCol = lerp(CloudShad.rgb, CloudShad.rgb * 0.54, CloudDark);
        float3 litCol = lerp(CloudLit.rgb, CloudLit.rgb * 0.70, CloudDark * 0.65);
        float3 cloudCol = lerp(shadCol, litCol, lit);
        float3 rimTint = useMoon ? float3(0.56, 0.72, 1.02) : lerp(CloudLit.rgb, SunGlowCol.rgb * 1.30 + float3(0.18, 0.14, 0.08), 0.68);
        cloudCol += rimTint * silver * (0.35 + 0.65 * (1.0 - d0 * 0.5));

        // Soft aerial perspective blending low distant clouds into horizon haze
        float distMist = 1.0 - smoothstep(0.04, 0.36, h);
        cloudCol = lerp(cloudCol, lerp(HorizonCol.rgb, FogTint.rgb, 0.40), distMist * 0.55);

        float alpha = saturate(d0 * horizonFade * lerp(0.90, 0.98, effCover));
        sky = lerp(sky, cloudCol, alpha);
    }

    // Distant atmospheric rain/snow virga curtains near the horizon
    float precip = saturate(RainAmt + SnowAmt * 0.72);
    if (precip > 0.02) {
        float2 shaftUV = float2(azim * 18.0 - Clock * 0.12 * WindAmt, h * 2.2);
        float shafts = S.fbm(shaftUV + float2(2.3, 7.1));
        float veil = smoothstep(0.35, 0.82, shafts) * (1.0 - smoothstep(0.12, 0.66, h)) * precip * 0.34;
        float3 veilCol = lerp(FogTint.rgb * 1.02, CloudLit.rgb * 0.85, SnowAmt);
        sky = lerp(sky, veilCol, veil);
    }
}

// 5. Distant Boston skyline & Beacon Hill gables anchored in world space behind the 3D town.
float y = Pos.y, z = Pos.z;
float lot = y / 184.0 + 0.43;
float parcel = floor(lot);
float4 r = frac(sin(parcel * float4(13.7, 9.19, 32.75, 52.81) + float4(7.0, 49.0, 17.0, 4.0)) * 4527.0);
float u = frac(lot);
float peak = 1.0 - abs(2.0 * u - 1.0);
float pitch = r.g > 0.40 ? peak * 68.0 : min(peak * 3.0, 1.0) * 40.0;
float lift = 92.0 * exp(-pow(abs((y + 420.0) / 1420.0), 2.0));
float eaves = 215.0 + lift + r.r * 95.0;
float stack = step(abs(u - (0.23 + 0.54 * r.b)), 0.043) * 78.0 * step(0.31, r.a);
float top = eaves + max(pitch, stack);

float3 cityBase = lerp(FogTint.rgb * 0.84, lerp(FogTint.rgb * 1.15, HorizonCol.rgb * 0.80, 0.36), 0.30 + 0.22 * r.g + 0.14 * westGlow);
float roofBand = smoothstep(-4.0, 8.0, z - eaves) * (1.0 - smoothstep(-2.0, 3.0, z - top));
cityBase = lerp(cityBase, lerp(cityBase, float3(0.70, 0.76, 0.86) * max(0.34, dot(HorizonCol.rgb, float3(0.3, 0.6, 0.1)) * 1.6 + 0.25), 0.68), roofBand * SnowAmt);
cityBase += 0.016 * (1.0 - smoothstep(-9.0, 4.0, z - eaves)) * (0.4 + 0.6 * dot(HorizonCol.rgb, float3(0.3, 0.6, 0.1)));
cityBase *= 1.0 - 0.18 * smoothstep(0.02, 0.91, peak);

float2 panes = abs(frac(float2(u * 3.0, (z - eaves) / 58.0)) - 0.5);
float windows = (1.0 - smoothstep(0.105, 0.173, panes.x)) * (1.0 - smoothstep(0.155, 0.231, panes.y));
float litWin = step(z, eaves) * step(0.68, frac(parcel * 2.73 + floor(u * 3.0) * 0.385));
cityBase += float3(0.125, 0.052, 0.015) * windows * litWin * LampAmt;

return lerp(sky, cityBase, 1.0 - smoothstep(-2.5, 2.5, z - top));
