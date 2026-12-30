// 4-layer realistic weather pixel shader:
//   kind 0: speed-scaled translucent water beads/teardrops (gravity-tapered, lamp-glinting) / snowflakes
//   kind 1: flat 3D horizontal expanding puddle & water ripple rings on pier, cobbles & harbour
//   kind 2: pure organic wind-driven storm mist/spray (no stripe lines!)
//   kind 3: tiny delicate translucent splash droplets on impact
struct WNoise {
    float hash21(float2 p) {
        float3 p3 = frac(float3(p.xyx) * 0.1031);
        p3 += dot(p3, p3.yzx + 33.33);
        return frac((p3.x + p3.y) * p3.z);
    }
    float val(float2 uv) {
        float2 i = floor(uv), f = frac(uv);
        f = f * f * (3.0 - 2.0 * f);
        return lerp(
            lerp(hash21(i), hash21(i + float2(1.0, 0.0)), f.x),
            lerp(hash21(i + float2(0.0, 1.0)), hash21(i + float2(1.0, 1.0)), f.x),
            f.y
        );
    }
};
WNoise WN;

float rain = saturate(RainAmt);
float spd = clamp(RainSpd, 0.20, 1.50);
float snow = saturate(SnowAmt);
float active = saturate(max(rain, snow)) * (1.0 - step(0.5, Indoors));
float kind = floor(SeedCL.x + 0.001);
float2 q = QuadUV;
float seedA = SeedAB.x;
float seedB = SeedAB.y;

float dayLum = saturate(dot(HorizonCol.rgb, float3(0.28, 0.61, 0.11)) * 1.45);
float3 skyLight = lerp(HorizonCol.rgb, CloudLit.rgb, 0.50) * 1.08 + float3(0.09, 0.12, 0.17);
float nearStreet = (1.0 - smoothstep(90.0, 420.0, Pos.z)) * (1.0 - smoothstep(280.0, 980.0, abs(Pos.x - 90.0)));
float lampPool = nearStreet * LampAmt;
float3 lampCatch = float3(1.18, 0.64, 0.22) * lampPool;

// Sweeping world-space wind-gust envelope so rain visibly rolls across the harbour in organic waves.
float gust = lerp(0.75, 0.38, saturate(spd - 0.2)) + lerp(0.25, 0.62, saturate(spd - 0.2))
    * saturate(0.5 + 0.5 * sin(Pos.y * 0.0011 + Pos.x * 0.0008 - Clock * (0.65 + 0.85 * spd) + sin(Pos.y * 0.0004 + Clock * 0.3) * 2.0));

// Kind 2: Pure organic billowy coastal spray mist drifting across the harbour (zero line/stripe artifacts).
if (kind > 1.5 && kind < 2.5) {
    float mistAmt = smoothstep(0.25, 1.0, rain);
    float layerIdx = seedA * 5.0;
    float2 mUV = float2(Pos.y * 0.00075 - Clock * (0.14 + 0.16 * spd + 0.03 * layerIdx), Pos.z * 0.0011 + Clock * 0.09 * spd);
    float n1 = WN.val(mUV + float2(layerIdx * 4.3, seedB * 8.7));
    float n2 = WN.val(mUV * 2.15 + float2(7.3, 2.9) - Clock * float2(0.18 * spd, -0.10 * spd));
    float wisp = smoothstep(0.32, 0.88, n1 * 0.62 + n2 * 0.38);
    float hFade = smoothstep(-115.0, 140.0, Pos.z) * smoothstep(1550.0, 1100.0, Pos.z);
    float eFade = 1.0 - smoothstep(0.65, 1.0, abs(q.x));
    Veil = saturate(wisp * 0.048 * mistAmt * gust * hFade * eFade * active);
    return skyLight * float3(0.76, 0.83, 0.94) + lampCatch * 0.26;
}

// Kind 1: Crisp flat horizontal 3D expanding puddle & water ripple rings on pier, cobbles & harbour!
if (kind > 0.5 && kind < 1.5) {
    float rate = lerp(1.35, 3.65, saturate((spd - 0.25) / 1.0)) * (0.78 + 0.48 * seedA);
    float life = frac(Clock * rate + seedB * 53.0);
    float r = length(q);

    // Outer primary ripple ring + trailing secondary inner ring expanding outward across the wet surface.
    float ring1Pos = 0.18 + 0.74 * life;
    float ring2Pos = max(0.0, 0.62 * (life - 0.22));
    float ring1 = exp(-pow((r - ring1Pos) * 14.5, 2.0)) * (1.0 - smoothstep(0.45, 1.0, life));
    float ring2 = exp(-pow((r - ring2Pos) * 16.0, 2.0)) * smoothstep(0.20, 0.36, life) * (1.0 - smoothstep(0.65, 1.0, life)) * 0.65;
    // Tiny bright center water-impact bead during the first 16% of the splash.
    float impactBead = exp(-r * r * 52.0) * (1.0 - smoothstep(0.04, 0.20, life)) * 0.95;

    // Directional specular rim on the water crest so rings look genuinely 3D, not flat circles.
    float rimSpec = 0.58 + 0.42 * saturate(-q.x / max(r, 0.05) * 0.65 + q.y / max(r, 0.05) * 0.35 + 0.35);
    float edgeSoft = 1.0 - smoothstep(0.88, 1.0, r);
    float distFade = 1.0 - smoothstep(1300.0, 4100.0, length(Pos - Viewer));
    // Fade smoothly near street front/back edges on King Street so there is never a harsh line.
    float streetEdge = Pos.y < 4400.0 ? 1.0 : (smoothstep(-555.0, -470.0, Pos.x) * smoothstep(715.0, 610.0, Pos.x));

    float ringAlpha = (ring1 + ring2 + impactBead) * rimSpec * edgeSoft * streetEdge * (0.28 + 0.30 * rain) * (0.42 + 0.58 * distFade) * active;
    Veil = saturate(ringAlpha);
    return skyLight * float3(0.84, 0.92, 1.05) * 1.15 + lampCatch * 0.88;
}

// Kind 3: Tiny delicate translucent water-bead bounce on impact (subtle, never chalky).
if (kind > 2.5) {
    float rate = lerp(1.35, 3.65, saturate((spd - 0.25) / 1.0)) * (0.78 + 0.48 * seedA) * 1.35;
    float life = frac(Clock * rate + seedB * 53.0);
    float fadeOut = smoothstep(0.0, 0.14, life) * (1.0 - smoothstep(0.38, 0.88, life));

    float u = q.x;
    float v = q.y * 0.5 + 0.5;
    float spread = 0.22 + 0.58 * life;
    // Two tiny delicate arcing micro-droplets flicking off the impact spot.
    float beadL = exp(-(pow((u + spread * 0.65) * 5.8, 2.0) + pow((v - (0.55 - 0.35 * life)) * 5.5, 2.0)));
    float beadR = exp(-(pow((u - spread * 0.65) * 5.8, 2.0) + pow((v - (0.48 - 0.32 * life)) * 5.5, 2.0)));
    float centerDot = exp(-(u * u * 16.0 + (v - 0.18) * (v - 0.18) * 14.0)) * (1.0 - life);

    float distFade = 1.0 - smoothstep(1100.0, 3400.0, length(Pos - Viewer));
    float streetEdge = Pos.y < 4400.0 ? 1.0 : (smoothstep(-555.0, -470.0, Pos.x) * smoothstep(715.0, 610.0, Pos.x));
    Veil = saturate((beadL + beadR + centerDot * 0.8) * fadeOut * streetEdge * (0.14 + 0.20 * rain) * (0.35 + 0.65 * distFade) * active);
    return skyLight * float3(0.86, 0.94, 1.05) * 1.12 + lampCatch * 0.82;
}

// Kind 0: 3D speed-scaled raindrops (glistening beads -> teardrops -> downpour) vs snowflakes.
float snowBlend = snow / max(rain + snow, 0.001);

// Gravity-tapered water droplet: delicate translucent wake above, tiny crisp bead glint at falling tip!
float rainCore = exp(-q.x * q.x * 13.0);
float leadingBead = exp(-pow((q.y + 0.62) * 3.8, 2.0));
float wake = smoothstep(-1.0, -0.52, q.y) * smoothstep(1.0, -0.35, q.y);
// In slow Drizzle, emphasize the glistening bead over the streak tail!
float beadBias = lerp(0.82, 0.45, saturate((spd - 0.30) / 0.85));
float dropShape = rainCore * lerp(wake * 0.55 + leadingBead * 0.50, leadingBead * 0.95 + wake * 0.22, beadBias);

// Keep rain naturally translucent (never chalky lines), clearly visible & sparkling brightly inside golden streetlamp pools!
float glintBoost = 1.0 + lampPool * 1.65 * (0.35 + 0.65 * seedA);
float intensityAlpha = lerp(0.14, 0.34, seedB) * lerp(0.72, 1.18, rain);
float rainAlpha = dropShape * intensityAlpha * gust * glintBoost;

// Snowflake: soft feathery disc with crisp luminous center and gentle sparkle.
float r = length(q);
float flakeShape = (1.0 - smoothstep(0.18, 0.96, r)) * (0.72 + 0.28 * exp(-r * r * 6.5));
float sparkle = 0.85 + 0.15 * sin(Clock * (3.0 + 4.0 * seedA) + seedB * 25.0);
float snowAlpha = flakeShape * (0.52 + 0.36 * seedB) * sparkle;

float depthFade = 1.0 - smoothstep(1100.0, 3900.0, length(Pos - Viewer));
float baseAlpha = lerp(rainAlpha, snowAlpha, snowBlend) * active * (0.28 + 0.72 * depthFade);
Veil = saturate(baseAlpha);

float3 rainCol = lerp(skyLight * float3(0.76, 0.85, 0.97), skyLight * float3(0.90, 0.95, 1.02), dayLum) * 1.06 + lampCatch * 1.10;
float3 snowCol = max(skyLight * float3(0.95, 0.98, 1.06) * 1.45, float3(0.32, 0.37, 0.46)) + lampCatch * 0.85;
return lerp(rainCol, snowCol, snowBlend);
