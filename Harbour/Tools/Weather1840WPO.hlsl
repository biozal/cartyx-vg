// World-space-locked 4-layer GPU 3D weather kinematics for 1840s Boston Chunk #1!
// EVERY raindrop, snowflake, ground ripple ring, and impact splash is anchored to a FIXED world-space
// (X, Y) home coordinate wrapped seamlessly around PlayerPos.xy — so splashes, puddles & precipitation
// NEVER slide or follow the party as you walk or run in ANY direction (North, South, East, or West)!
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

// Stable world-space home coordinates derived purely from immutable per-particle seeds (NEVER Pos.xy!).
float originX = PlayerPos.x;
float originY = PlayerPos.y;
float normHomeX = frac(seedA * 13.73 + seedB * 29.41 + seedC * 7.19);
float spanX = 4800.0;
float spanY = 5200.0;

// Helper inline surface elevation matching build_boston_1840_chunk1.py's exact harbor, wharves & sloped streets!
// (Inland X>=0 climbs smoothly from Z=0 at X<=1000 to Z=420 at King's Chapel X=10600 & Beacon Hill +980;
//  Harbor X<0 snaps onto the 5 timber wharves at Z=3.2 or harbor water at Z=-96.5.)

// Kind 2: Soft organic world-drifting coastal rain-mist curtains (visible in Rain & Downpour).
if (kind > 1.5 && kind < 2.5) {
    if (rain < 0.22) return float3(0.0, 0.0, -5000.0);
    float layerIdx = floor(seedA * 5.0 + 0.01);
    float homeX = originX - 1100.0 + layerIdx * 780.0;
    float baseZ = (homeX <= 4600.0) ? 0.0 : (homeX <= 12400.0 ? 420.0 * ((homeX - 4600.0) / 7800.0) : 420.0 + 560.0 * pow(min(1.0, (homeX - 12400.0) / 4200.0), 2.0));
    float3 center = float3(homeX, originY, baseZ + 680.0);
    float3 target = center + float3(0.0, q.x * 3600.0, q.y * 860.0);
    return target - Pos;
}

// Kind 1 (flat horizontal ground/water ripple rings) & Kind 3 (tiny delicate splash beads).
if (kind > 0.5) {
    bool isSplash = (kind > 2.5);
    float density = isSplash ? saturate((rain - 0.18) * 1.15) : saturate(rain * 0.92 + 0.08 * step(0.05, rain));
    if (rain < 0.01 || seedC > density) return float3(0.0, 0.0, -5000.0);

    float rate = lerp(1.35, 3.55, saturate((spd - 0.25) / 1.0)) * (0.78 + 0.48 * seedA);
    if (isSplash) rate *= 1.35;
    float cycle = floor(Clock * rate + seedB * 53.0);
    float life = frac(Clock * rate + seedB * 53.0);
    float jX = frac(sin(cycle * 53.1 + seedB * 211.9) * 28471.3) - 0.5;
    float jY = frac(sin(cycle * 91.7 + seedA * 173.3) * 43758.5) - 0.5;

    // 100% WORLD-LOCKED X & Y wrapped seamlessly around the party — NEVER moves with Adam!
    float worldXRaw = (normHomeX - 0.5) * spanX + jX * 260.0;
    float worldYRaw = (normHomeY - 0.5) * spanY + jY * 260.0;
    float wx = originX + (frac((worldXRaw - originX) / spanX + 0.5) - 0.5) * spanX;
    float wy = originY + (frac((worldYRaw - originY) / spanY + 0.5) - 0.5) * spanY;

    // Exact surface Z for Chunk #1: sloped streets, 5 unobstructed timber wharves, or Boston Harbor water!
    float wz = -96.5;
    bool onWater = false;
    if (wx >= -20.0) {
        if (wx <= 4600.0) wz = 5.5;
        else if (wx <= 12400.0) wz = 420.0 * ((wx - 4600.0) / 7800.0) + 5.5;
        else {
            float t = min(1.0, (wx - 12400.0) / 4200.0);
            wz = 420.0 + 560.0 * (t * t) + 5.5;
        }
    } else {
        bool onPier =
            (wx >= -3800.0 && abs(wy) <= 290.0) ||                                    // Long Wharf
            (wx >= -2170.0 && wx <= -1730.0 && wy >= 240.0 && wy <= 1870.0) ||        // T Wharf Neck
            (wx >= -3100.0 && wx <= -1400.0 && wy >= 1610.0 && wy <= 2090.0) ||       // T Wharf
            (wx >= -2150.0 && wy >= 3310.0 && wy <= 3790.0) ||                        // City Wharf
            (wx >= -3500.0 && wy >= -2610.0 && wy <= -2090.0) ||                      // Central Wharf
            (wx >= -2900.0 && wy >= -4950.0 && wy <= -4450.0);                        // India Wharf
        if (onPier) {
            wz = 3.2;
        } else {
            wz = -96.5;
            onWater = true;
        }
    }

    if (!isSplash) {
        // Flat horizontal quad lying directly on the wet cobbles, dock planks, or harbor water!
        float maxRad = (onWater ? (14.0 + 12.0 * seedB) : (8.5 + 7.5 * seedB)) * lerp(0.75, 1.18, rain);
        float rad = maxRad * (0.24 + 0.76 * sqrt(life));
        float3 target = float3(wx + q.x * rad, wy + q.y * rad, wz);
        return target - Pos;
    } else {
        // Tiny delicate upward water-bead bounce right at the fixed world-space impact spot!
        float hop = sin(saturate(life * 1.4) * 3.14159);
        float halfW = (2.6 + 2.8 * seedB) * (0.45 + 0.65 * life);
        float halfH = (2.8 + 3.2 * seedA) * (0.25 + 0.85 * hop);
        float3 target = float3(wx, wy, wz + halfH * 0.9) + float3(0.0, q.x * halfW, q.y * halfH);
        return target - Pos;
    }
}

// Kind 0: 3D speed-scaled raindrops (drizzle beads -> steady teardrops -> driving downpour) or snowflakes.
float snowBlend = snow / max(rain + snow, 0.001);
float rainKeep = saturate(pow(rain, 0.82));
float keepFrac = lerp(rainKeep, active * 0.52, snowBlend);
if (seedC > keepFrac * 0.98 + 0.02) {
    return float3(0.0, 0.0, -5000.0);
}

float rainFall = (1080.0 + 520.0 * seedA) * spd;
float fallSpeed = lerp(rainFall, 78.0 + 62.0 * seedA, snowBlend);
float windPushY = lerp(-185.0 * spd, -95.0, snowBlend) * (0.35 + WindAmt * 0.85);
float breezeWobbleY = lerp(lerp(14.0, 2.0, saturate(spd)), 42.0, snowBlend);
float breezeWobbleX = lerp(lerp(8.0, 1.5, saturate(spd)), 28.0, snowBlend);

// 100% WORLD-LOCKED X & Y wrapped seamlessly around PlayerPos.xy!
float worldXRaw = (normHomeX - 0.5) * spanX + cos(Clock * (0.85 + seedA * 1.25) + seedB * 6.283) * breezeWobbleX;
float worldYRaw = (normHomeY - 0.5) * spanY + Clock * windPushY + sin(Clock * (1.05 + seedB * 1.35) + seedA * 6.283) * breezeWobbleY;
float wx = originX + (frac((worldXRaw - originX) / spanX + 0.5) - 0.5) * spanX;
float wy = originY + (frac((worldYRaw - originY) / spanY + 0.5) - 0.5) * spanY;

// Compute local terrain height so rain & snow cleanly reach ground level from harbor (Z=-96) all the way up Beacon Hill (Z=+420..+980)!
float surfZ = -96.0;
if (wx >= -20.0) {
    if (wx <= 1000.0) surfZ = 4.0;
    else if (wx <= 10600.0) surfZ = 420.0 * ((wx - 1000.0) / 9600.0) + 4.0;
    else {
        float t = min(1.0, (wx - 10600.0) / 3400.0);
        surfZ = 420.0 + 560.0 * (t * t) + 4.0;
    }
}
float dropPhaseZ = frac(seedA * 3.71 + seedB * 9.13 + seedC * 5.27);
float localZ = frac(dropPhaseZ - (Clock * fallSpeed) / 2100.0) * 2100.0;
float wz = surfZ + localZ;

float camDist = length(float3(wx, wy, wz) - Viewer);
float vis = smoothstep(520.0, 1080.0, camDist) * smoothstep(4.0, 38.0, localZ) * smoothstep(2090.0, 1850.0, localZ);

// Scaled cleanly for our approved 2,950 cm HD-2D camera (crisp raindrops & soft snowflakes without lens clutter)
float rainHalfW = (0.72 + 0.42 * seedB) * lerp(0.95, 1.22, saturate(spd));
float rainHalfH = lerp(6.0 + 5.5 * seedA, 22.0 + 18.0 * seedA, saturate((spd - 0.28) / 0.92));
float halfW = lerp(rainHalfW, 4.2 + 3.8 * seedB, snowBlend) * vis;
float halfH = lerp(rainHalfH, 4.2 + 3.8 * seedB, snowBlend) * vis;
float slant = lerp(-0.145 * (0.25 + WindAmt * 0.75) * saturate(spd + 0.15), 0.0, snowBlend);

float3 rightVec = float3(0.0, 1.0, 0.0);
float3 upVec = normalize(float3(0.0, slant, 1.0));
float3 target = float3(wx, wy, wz) + rightVec * (q.x * halfW) + upVec * (q.y * halfH);
return target - Pos;
