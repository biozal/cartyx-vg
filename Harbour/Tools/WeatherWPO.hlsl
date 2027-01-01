// 4-layer GPU 3D weather kinematics wrapped seamlessly around WeatherOriginY:
//   kind 0: speed-scaled 3D raindrops (slow drizzle beads -> steady teardrops -> fast downpour) / snowflakes
//   kind 1: flat horizontal 3D expanding puddle & water ripple rings lying on ground/water
//   kind 2: subtle atmospheric wind-driven rain-mist veils (zero stripe lines)
//   kind 3: tiny delicate upward impact splash droplets on pier, cobbles & water
float rain = saturate(RainAmt);
float spd = clamp(RainSpd, 0.20, 1.50);
float snow = saturate(SnowAmt);
float active = saturate(max(rain, snow)) * (1.0 - step(0.5, Indoors));
if (active < 0.005) {
    return float3(0.0, 0.0, -5000.0);
}

float kind = floor(SeedCL.x + 0.001);
float seedC = frac(SeedCL.x);
float seedA = SeedAB.x;
float seedB = SeedAB.y;
float normHomeY = SeedCL.y;
float2 q = QuadUV;
float3 baseCenter = Pos - float3(0.0, 0.5 * q.x, 0.5 * q.y);

// Kind 2: Soft wind-driven coastal rain-mist curtains (mainly visible in steady Rain & Downpour).
if (kind > 1.5 && kind < 2.5) {
    if (rain < 0.20) return float3(0.0, 0.0, -5000.0);
    float3 center = float3(baseCenter.x, OriginY, 740.0);
    float3 target = center + float3(0.0, q.x * 3200.0, q.y * 860.0);
    return target - Pos;
}

// Kind 1 (flat horizontal ground/water ripple rings) & Kind 3 (tiny delicate splash beads).
if (kind > 0.5) {
    bool isSplash = (kind > 2.5);
    float density = isSplash ? saturate((rain - 0.20) * 1.15) : saturate(rain * 0.92 + 0.08 * step(0.05, rain));
    if (rain < 0.01 || seedC > density) return float3(0.0, 0.0, -5000.0);

    float rate = lerp(1.35, 3.65, saturate((spd - 0.25) / 1.0)) * (0.78 + 0.48 * seedA);
    if (isSplash) rate *= 1.35;
    float cycle = floor(Clock * rate + seedB * 53.0);
    float life = frac(Clock * rate + seedB * 53.0);
    float jY = frac(sin(cycle * 91.7 + seedA * 173.3) * 43758.5) - 0.5;
    float jX = frac(sin(cycle * 53.1 + seedB * 211.9) * 28471.3) - 0.5;

    float wx = baseCenter.x + jX * 155.0;
    float worldYRaw = (normHomeY - 0.5) * 4200.0 + jY * 240.0;
    float wy = OriginY + (frac((worldYRaw - OriginY) / 4200.0 + 0.5) - 0.5) * 4200.0;

    // Snap precisely onto pier deck (Z=1.8), King Street cobbles (Z=1.8), or harbour water (Z=-95.5).
    float wz = -95.5;
    bool onWater = false;
    bool valid = true;
    if (wy < 4400.0) {
        if (wx >= -430.0 && wx <= 210.0) {
            wz = 1.8;
        } else if (wx > -1060.0 && wx < 2520.0) {
            wz = -95.5;
            onWater = true;
        } else {
            valid = false;
        }
    } else {
        // Cover full King Street / Market Row cobblestones smoothly up to storefronts & steps.
        if (wx >= -555.0 && wx <= 715.0) {
            wz = 1.8;
        } else {
            valid = false;
        }
    }
    if (!valid) return float3(0.0, 0.0, -5000.0);

    if (!isSplash) {
        // Flat horizontal quad lying directly on the wet surface (true 3D perspective oval!).
        float maxRad = (onWater ? (12.0 + 11.0 * seedB) : (7.5 + 6.5 * seedB)) * lerp(0.72, 1.15, rain);
        float rad = maxRad * (0.24 + 0.76 * sqrt(life));
        float3 target = float3(wx + q.x * rad, wy + q.y * rad, wz);
        return target - Pos;
    } else {
        // Tiny delicate upward water-bead bounce right at the impact point (only 3..6 cm tall!).
        float hop = sin(saturate(life * 1.4) * 3.14159);
        float halfW = (2.2 + 2.4 * seedB) * (0.45 + 0.65 * life);
        float halfH = (2.4 + 2.8 * seedA) * (0.25 + 0.85 * hop);
        float3 target = float3(wx, wy, wz + halfH * 0.9) + float3(0.0, q.x * halfW, q.y * halfH);
        return target - Pos;
    }
}

// Kind 0: 3D speed-scaled raindrops (drizzle beads -> steady teardrops -> driving downpour) or snowflakes.
float snowBlend = snow / max(rain + snow, 0.001);
// Keep Drizzle gently sparse, steady Rain balanced, Downpour full, and Snow at ~2,700 lush flakes.
float rainKeep = saturate(pow(rain, 0.82));
float keepFrac = lerp(rainKeep, active * 0.44, snowBlend);
if (seedC > keepFrac * 0.98 + 0.02) {
    return float3(0.0, 0.0, -5000.0);
}

float rainFall = (1080.0 + 520.0 * seedA) * spd;
float fallSpeed = lerp(rainFall, 78.0 + 62.0 * seedA, snowBlend);
float windPush = lerp(-185.0 * spd, -95.0, snowBlend) * (0.35 + WindAmt * 0.85);
float breezeWobble = lerp(lerp(14.0, 2.0, saturate(spd)), 42.0, snowBlend);

float worldYRaw = (normHomeY - 0.5) * 4400.0 + Clock * windPush
    + sin(Clock * (1.05 + seedB * 1.35) + seedA * 6.283) * breezeWobble;
float wy = OriginY + (frac((worldYRaw - OriginY) / 4400.0 + 0.5) - 0.5) * 4400.0;
float wz = frac((baseCenter.z - Clock * fallSpeed) / 1750.0) * 1750.0;
float wx = baseCenter.x + cos(Clock * (0.85 + seedA * 1.25) + seedB * 6.283) * lerp(lerp(8.0, 1.5, saturate(spd)), 28.0, snowBlend);

float camDist = length(float3(wx, wy, wz) - Viewer);
float vis = smoothstep(420.0, 920.0, camDist) * smoothstep(3.0, 36.0, wz) * smoothstep(1745.0, 1580.0, wz);

// Drizzle = tiny glistening beads (halfH ~4.5..9 cm); Rain = natural teardrops (11..22 cm); Downpour = brisk driving drops (18..34 cm).
float rainHalfW = (0.56 + 0.34 * seedB) * lerp(0.92, 1.15, saturate(spd));
float rainHalfH = lerp(4.5 + 4.5 * seedA, 18.0 + 16.0 * seedA, saturate((spd - 0.28) / 0.92));
float halfW = lerp(rainHalfW, 3.2 + 3.0 * seedB, snowBlend) * vis;
float halfH = lerp(rainHalfH, 3.2 + 3.0 * seedB, snowBlend) * vis;
float slant = lerp(-0.145 * (0.25 + WindAmt * 0.75) * saturate(spd + 0.15), 0.0, snowBlend);

float3 rightVec = float3(0.0, 1.0, 0.0);
float3 upVec = normalize(float3(0.0, slant, 1.0));
float3 target = float3(wx, wy, wz) + rightVec * (q.x * halfW) + upVec * (q.y * halfH);
return target - Pos;
