// 1840s Boston Retina-Sharp Hero Landmark Architectural Shader (M_Boston1840_Landmark)
// Upgrades Meshy 1840s Boston civic landmarks (Custom House, Quincy Market, Faneuil Hall,
// Court House, King's Chapel, Tremont Theatre, Tremont House) to 4K Retina world-space
// Flemish-bond Boston brick (matching Boston1840.hlsl 100%), coursed Quincy/Braintree granite
// ashlar, bright white painted Georgian/Greek Revival trim, sparkling multi-pane windows with
// sky reflections & warm dusk glow, and weathered Boston slate/copper roofs!

float3 raw = max(RawBase, 0.0005);
float luma = dot(raw, float3(0.299, 0.587, 0.114));
float maxC = max(raw.r, max(raw.g, raw.b));
float minC = min(raw.r, min(raw.g, raw.b));
float sat = (maxC - minC) / max(maxC, 0.001);
float redDom = raw.r - max(raw.g, raw.b);

float3 an = abs(SurfNorm);
float isVert = 1.0 - smoothstep(0.42, 0.68, an.z);
float isRoof = smoothstep(0.46, 0.72, an.z);
float flatWall = smoothstep(0.72, 0.94, max(an.x, an.y)) * isVert;

// Distortion-free world-space architectural coordinates (cm)
float2 wallP = (an.x > an.y) ? float2(Pos.y, Pos.z) : float2(Pos.x, Pos.z);
float2 roofP = Pos.xy;
float2 p = lerp(wallP, roofP, isRoof);

// Shared Retina stone micro-grain & weathering samplers (identical scale & DNA to Boston1840.hlsl!)
float seed = BrickSeed;
float grain = Texture2DSample(Stone, StoneSampler, p / 138.0 + seed).r - 0.30;
float2 coord = p + seed * 97.0;
float stone = Texture2DSample(Stone, StoneSampler, coord / 58.0).r;
float runoff = Texture2DSample(Stone, StoneSampler, coord / float2(90.0, 394.0)).r;
float stain = Texture2DSample(Stone, StoneSampler, coord / 346.0).r;
float2 relief = stone - float2(
    Texture2DSample(Stone, StoneSampler, (coord + float2(1.5, 0.0)) / 58.0).r,
    Texture2DSample(Stone, StoneSampler, (coord + float2(0.0, 1.5)) / 58.0).r
);
float3 oak = Texture2DSample(Oak, OakSampler, wallP / float2(180.0, 120.0) + seed).rgb;

// -------------------------------------------------------------------------
// 1. REGION CLASSIFICATION (Brick vs Granite vs Painted White Trim vs Glass vs Roof)
// -------------------------------------------------------------------------
// A) Weathered 1840s Boston red brick walls (Faneuil Hall & Tremont Theatre flanks)
float brickMask = 0.0;
if (BrickMode > 0.5) {
    brickMask = isVert
        * smoothstep(0.022, 0.062, redDom)
        * smoothstep(0.14, 0.30, sat)
        * smoothstep(0.028, 0.075, luma)
        * (1.0 - smoothstep(0.46, 0.62, luma));
}

// B) Recessed dark window glass cavities on vertical walls
// Tight smoothstep swallows blurry Meshy baked muntin smudges cleanly without speckled borders!
float winLow = 1.0 - smoothstep(WindowThresh * 0.84, WindowThresh, luma);
float winNeutral = 1.0 - smoothstep(0.24, 0.44, sat);
float winMask = isVert * winLow * winNeutral * (1.0 - brickMask);
// Exclude very bottom 48 cm of ground plinth/curb crevices from turning into glass
float surfZ = (Pos.x <= 5600.0) ? 0.0 : (Pos.x <= 15200.0 ? 420.0 * ((Pos.x - 5600.0) / 9600.0) : 420.0 + 560.0 * pow(min(1.0, (Pos.x - 15200.0) / 5600.0), 2.0));
float aboveBase = smoothstep(surfZ + 48.0, surfZ + 115.0, Pos.z);
winMask *= aboveBase;

// C) Painted white Georgian trim / Ionic columns / cornice / balustrade (especially King's Chapel & Faneuil Hall)
float trimMask = 0.0;
if (KingsChapelMode > 0.5) {
    // In King's Chapel Meshy bake: stone blocks sit at luma ~0.035..0.165; columns/cornice/balustrade/arches sit > 0.175!
    trimMask = smoothstep(0.160, 0.235, luma) * (1.0 - isRoof * 0.45);
} else if (BrickMode > 0.5) {
    // Faneuil Hall & Tremont Theatre white painted cornices, arch keystones & columns
    trimMask = smoothstep(0.38, 0.56, luma) * (1.0 - sat * 1.4) * (1.0 - brickMask);
} else {
    // Classical Greek Revival granite landmarks: keep sculpted fluted columns & entablatures clean of mortar grids
    trimMask = (1.0 - flatWall) * isVert * smoothstep(0.16, 0.30, luma);
}
trimMask = saturate(trimMask * (1.0 - winMask));

// -------------------------------------------------------------------------
// 2. WEATHERED 1840s BOSTON FLEMISH-BOND BRICK (exact Boston1840.hlsl DNA!)
// -------------------------------------------------------------------------
float2 bScale = float2(34.0, 8.5);
float2 bCell = (wallP + float2(1.2 * grain, 0.86 * grain + 0.3 * sin(0.048 * wallP.x + seed))) / bScale;
bCell.x += 0.5 * fmod(floor(bCell.y), 2.0);
float2 bf = frac(bCell);
float2 bBlock = floor(bCell);
float bSplit = 0.657 + 0.035 * sin(17.3 * bBlock.y + seed);
float bHead = step(bSplit, bf.x);
bBlock.x = 2.0 * bBlock.x + bHead;
bf.x = (bf.x - bHead * bSplit) / lerp(bSplit, 1.0 - bSplit, bHead);
float2 bScaleAdj = float2(bScale.x * lerp(bSplit, 1.0 - bSplit, bHead), bScale.y);
float2 bd = min(bf, 1.0 - bf) * bScaleAdj;
float bJoint = min(bd.x, bd.y);
float bn = frac(52.982 * frac(dot(bBlock, float2(0.06711, 0.005837)) + seed));
float bClinker = smoothstep(0.80, 1.0, frac(bn * 7.13 + seed * 5.3));
float bFaded = smoothstep(0.76, 1.0, frac(bn * 3.71 + seed * 2.9));
float bFired = frac(bn * 4.45 + seed * 1.61);

// Historic Faneuil Hall / Boston colonial aged plum-russet & warm earthy clay brick (matches townhouses!)
float3 darkBrick = float3(0.092, 0.034, 0.028);
float3 lightBrick = float3(0.295, 0.102, 0.068);
float3 clay = lerp(darkBrick, lightBrick, bn);
clay = lerp(clay, float3(0.048, 0.032, 0.028), bClinker * 0.78);
clay = lerp(clay, float3(0.285, 0.188, 0.142), bFaded * 0.62);
clay = lerp(clay, float3(0.265, 0.162, 0.108), smoothstep(0.72, 1.0, bFired) * 0.52);
float agePatch = Texture2DSample(Stone, StoneSampler, wallP / 520.0 + seed * 4.3).r;
clay *= lerp(0.78, 1.15, agePatch);

float bChip = 1.85 * (stone - 0.31) + grain * 0.78;
float bFace = smoothstep(0.18, 1.18, bJoint + bChip + (bn - 0.5) * 0.72);
float2 bBevel = (2.0 * step(0.5, bf) - 1.0) * (1.0 - smoothstep(0.12, 2.25, bd + bChip));
float3 bMortar = lerp(float3(0.135, 0.118, 0.098), float3(0.245, 0.222, 0.192), stone * 0.85 + grain * 0.55);
// Preserve sculpted architectural AO from RawBase (arches, pilasters, cornice overhangs!)
float brickAO = clamp(luma / 0.18, 0.52, 1.24);
float3 brickCol = lerp(bMortar, clay * (0.50 + stone * 1.54 + grain * 0.82), bFace) * brickAO;
// Rainwater streaks & subtle lime efflorescence matching neighboring Boston townhouses
float bStreak = 1.0 - smoothstep(0.14, 0.42, runoff + grain * 0.52);
float bSalt = smoothstep(0.38, 0.62, stain + grain * 0.82 + agePatch * 0.22) * 0.42;
brickCol = lerp(brickCol, float3(0.28, 0.255, 0.215), bSalt * 0.45);
brickCol *= max(0.34, 1.0 - 0.38 * bStreak);
float3 brickNorm = normalize(float3(0.80 * bBevel + relief * 1.30, 1.0));
float brickRough = lerp(0.84, 0.68, bFace);

// -------------------------------------------------------------------------
// 3. COURSED QUINCY / BRAINTREE GRANITE ASHLAR (4K Retina sharpness!)
// -------------------------------------------------------------------------
float2 gScale = (KingsChapelMode > 0.5) ? float2(56.0, 26.0) : float2(68.0, 32.0);
float2 gCell = wallP / gScale;
gCell.x += 0.5 * fmod(floor(gCell.y), 2.0);
float2 gf = frac(gCell);
float2 gBlock = floor(gCell);
float2 gd = min(gf, 1.0 - gf) * gScale;
float gJoint = min(gd.x, gd.y);
float gn = frac(52.982 * frac(dot(gBlock, float2(0.06711, 0.005837)) + seed * 1.7));
float gn2 = frac(gn * 13.71 + 0.27);
float gFace = smoothstep(0.35, 2.05, gJoint + (stone - 0.32) * 1.4);
float2 gBevel = (2.0 * step(0.5, gf) - 1.0) * (1.0 - smoothstep(0.3, 3.2, gd)) * flatWall;

float3 graniteCol;
if (KingsChapelMode > 0.5) {
    // Authentic real-world King's Chapel (Boston): sunlit warm pale silver-buff Braintree granite!
    // Mixes pale weathered silver-grey granite with warm tan-buff lichen blocks & bright pale lime mortar.
    float3 coolBlock = float3(0.31, 0.315, 0.305);
    float3 warmBlock = float3(0.41, 0.375, 0.320);
    float3 baseStone = lerp(coolBlock, warmBlock, gn * 0.72 + gn2 * 0.28);
    // Keep sculpted block depth & shadow relief from RawBase while lifting dark gloomy charcoal 2.6x!
    float kcAO = clamp(pow(max(luma, 0.025) / 0.105, 0.55), 0.58, 1.28);
    float3 kcMortar = float3(0.50, 0.48, 0.43) * (0.86 + 0.28 * stone);
    float stoneTex = (0.76 + 0.62 * stone + 0.34 * grain);
    graniteCol = lerp(kcMortar, baseStone * stoneTex, lerp(1.0, gFace, flatWall * 0.88)) * kcAO;
    graniteCol *= GraniteTint.rgb;
} else {
    // Crisp Quincy granite ashlar preserving Meshy architectural AO (columns, entablatures, niches, plinths)
    // while replacing blurry baked texels with razor-sharp coursed ashlar blocks + quartz speckle!
    float3 blockTone = lerp(float3(0.86, 0.87, 0.89), float3(1.10, 1.06, 0.99), gn);
    float stoneDetail = (0.74 + 0.68 * stone + 0.38 * grain);
    float3 rawLift = lerp(raw, pow(raw, 0.88) * 1.08, 0.35);
    float3 blockFace = rawLift * blockTone * stoneDetail * GraniteTint.rgb;
    float3 gMortar = rawLift * float3(0.62, 0.60, 0.57) * GraniteTint.rgb;
    graniteCol = lerp(gMortar, blockFace, lerp(1.0, gFace, flatWall * 0.82));
    // Subtle weathering rain runoff & base damp
    float gStreak = 1.0 - smoothstep(0.14, 0.38, runoff + grain * 0.45);
    graniteCol *= max(0.68, 1.0 - 0.18 * gStreak);
}
float3 graniteNorm = normalize(float3(RawNorm.xy * 0.58 + gBevel * 0.62 + relief * 1.28, RawNorm.z));
float graniteRough = lerp(0.86, 0.72, gFace * (0.65 + 0.35 * stone));

// -------------------------------------------------------------------------
// 4. PAINTED NEW ENGLAND IVORY-WHITE TRIM, IONIC COLUMNS & BALUSTRADES
// -------------------------------------------------------------------------
float3 trimCol;
if (KingsChapelMode > 0.5) {
    // Bright sunlit New England painted cream-white wood/stone trim (matching real King's Chapel photo!)
    float tAO = clamp(pow(max(luma, 0.12) / 0.30, 0.52), 0.70, 1.22);
    trimCol = float3(0.74, 0.71, 0.65) * tAO * (0.91 + 0.24 * stone + 0.14 * grain);
} else {
    float tAO = clamp(pow(max(luma, 0.10) / 0.36, 0.62), 0.68, 1.18);
    trimCol = lerp(raw * 1.15, float3(0.64, 0.61, 0.56) * tAO, 0.48) * (0.90 + 0.26 * stone + 0.14 * grain) * GraniteTint.rgb;
}
float3 trimNorm = normalize(float3(RawNorm.xy * 0.70 + relief * 0.75, RawNorm.z));
float trimRough = 0.56;

// -------------------------------------------------------------------------
// 5. CRISP GEORGIAN & GREEK REVIVAL MULTI-PANE GLASS WINDOWS (MATCHING BOSTON1840.HLSL!)
// -------------------------------------------------------------------------
float2 paneStep = max(PaneScale.xy, float2(18.0, 22.0));
float2 wUV = wallP / paneStep;
float2 wFrac = frac(wUV);
float2 wCell = floor(wUV);
float2 wDist = min(wFrac, 1.0 - wFrac);
// Crisp thin white/ivory Georgian muntin bars + thicker meeting rail every 3rd pane row
float barW = (KingsChapelMode > 0.5 || BrickMode > 0.5) ? 0.075 : 0.062;
float majorRail = (fmod(abs(wCell.y), 3.0) < 0.5 && wFrac.y < 0.11) ? 1.0 : 0.0;
float2 aaW = max(fwidth(wUV) * 0.72, 0.012);
float2 paneOpen = smoothstep(barW - aaW, barW + aaW, wDist);
float glassMask = paneOpen.x * paneOpen.y * (1.0 - majorRail * 0.85);

// Per-pane subtle angle glint + room-by-room warm candle/gaslight variation (matching Boston1840.hlsl id==7!)
float paneSeed = frac(sin(dot(wCell, float2(127.1, 311.7))) * 43758.5453);
float2 roomCell = floor(wallP / float2(165.0, 260.0));
float roomSeed = frac(sin(dot(roomCell, float2(269.5, 183.3))) * 43758.5453);
float litRoom = smoothstep(0.32, 0.78, roomSeed);
float flicker = 1.0 + 0.025 * sin(Clock * 2.9 + roomSeed * 21.0);

// Rich deep reflective 1840s hand-blown glass (exact Boston1840.hlsl id==7 palette — never washed-out ice blue!)
float3 skyRefl = lerp(float3(0.014, 0.028, 0.068), HorizonCol.rgb * 0.17 + float3(0.010, 0.020, 0.042), 0.58);
float gradY = 0.28 + 0.68 * wFrac.y;
float3 glassReflect = skyRefl * (0.45 + 0.65 * gradY + 0.42 * paneSeed);
float3 warmInterior = float3(1.0, 0.41, 0.11) * litRoom * flicker * lerp(0.06, 0.92, LampAmt) * (0.45 + 0.55 * (1.0 - wFrac.y));

float3 muntinPaint = MuntinCol.rgb * (0.88 + 0.22 * stone);
float3 winCol = lerp(muntinPaint, float3(0.008, 0.013, 0.022), glassMask);
float3 winEmissive = (glassReflect + warmInterior) * glassMask;
float3 winNorm = normalize(float3(float2((0.5 - glassMask) * 0.18, (0.5 - glassMask) * 0.18), 1.0));
float winRough = lerp(0.54, 0.12, glassMask);

// -------------------------------------------------------------------------
// 6. WEATHERED BOSTON CHARCOAL-SLATE ROOFS & VERDIGRIS COPPER DOME
// -------------------------------------------------------------------------
float2 rScale = float2(24.0, 18.0);
float2 rCell = roofP / rScale;
rCell.x += 0.5 * fmod(floor(rCell.y), 2.0);
float2 rf = frac(rCell);
float2 rBlock = floor(rCell);
float rn = frac(52.982 * frac(dot(rBlock, float2(0.06711, 0.005837)) + seed * 2.3));
float2 rd = min(rf, 1.0 - rf) * rScale;
float rJoint = smoothstep(0.15, 1.75, min(rd.x, rd.y));
float3 slateCol = lerp(float3(0.045, 0.056, 0.070), float3(0.125, 0.142, 0.162), rn * 0.72 + 0.28 * stone);
// Subtle rainwater chalk streaks on weathered Boston slate
float chalk = smoothstep(0.56, 0.86, runoff + grain * 0.35) * 0.28;
slateCol = lerp(slateCol, float3(0.24, 0.255, 0.27), chalk) * (0.56 + 0.44 * rJoint);
// Preserve light stone/white roof decks/balustrades vs actual dark roofs!
float isDarkRoof = 1.0 - smoothstep(0.22, 0.42, luma);
float3 copperCol = lerp(float3(0.11, 0.24, 0.20), float3(0.22, 0.39, 0.33), saturate(runoff * 0.7 + stain * 0.5)) * (0.76 + 0.44 * rn);
float useCopper = CopperDome * smoothstep(0.18, 0.52, saturate((raw.g - raw.r) * 4.0 + smoothstep(1050.0, 1380.0, Pos.z)));
float3 roofBase = lerp(slateCol, copperCol, useCopper);
float3 roofCol = lerp(graniteCol, roofBase, isDarkRoof);
float3 roofNorm = normalize(float3(RawNorm.xy * 0.55 + relief * 0.85 + float2(0.0, 0.42 * smoothstep(0.78, 1.0, rf.y) * isDarkRoof), RawNorm.z));
float roofRough = lerp(graniteRough, 0.54, isDarkRoof);

// -------------------------------------------------------------------------
// 7. COMPOSITE ALL ARCHITECTURAL LAYERS + DYNAMIC BOSTON RAIN & SNOW!
// -------------------------------------------------------------------------
float3 col = graniteCol;
float3 norm = graniteNorm;
float rough = graniteRough;
float3 glow = float3(0.0, 0.0, 0.0);

col = lerp(col, brickCol, brickMask);
norm = lerp(norm, brickNorm, brickMask);
rough = lerp(rough, brickRough, brickMask);

col = lerp(col, trimCol, trimMask);
norm = lerp(norm, trimNorm, trimMask);
rough = lerp(rough, trimRough, trimMask);

col = lerp(col, roofCol, isRoof);
norm = lerp(norm, roofNorm, isRoof);
rough = lerp(rough, roofRough, isRoof);

col = lerp(col, winCol, winMask);
norm = lerp(norm, winNorm, winMask);
rough = lerp(rough, winRough, winMask);
glow += winEmissive * winMask;

// Dynamic Boston Weather integration (Rain darkening/sheen + Snow roof/cornice accumulation)
if (RainAmt > 0.01) {
    float rainWet = RainAmt * lerp(0.42, 0.82, isRoof) * (1.0 - winMask);
    col *= lerp(1.0, 0.72, rainWet * 0.65);
    rough = lerp(rough, 0.16, rainWet);
}
if (SnowAmt > 0.01) {
    float upMask = smoothstep(0.32, 0.78, SurfNorm.z);
    float drift = smoothstep(0.18, 0.68, stain + grain * 0.72 + 0.25 * upMask);
    float snowCov = saturate(upMask * (0.45 + 0.55 * drift) * SnowAmt * 1.15) * (1.0 - winMask);
    col = lerp(col, float3(0.78, 0.84, 0.92), snowCov);
    rough = lerp(rough, 0.62, snowCov);
}

// Soft skylight ambient bounce (matching Boston1840.hlsl so landmarks sit naturally in the exact same world light!)
glow += col * AmbientTint.rgb * 0.82;

OutNorm = normalize(norm);
OutRough = clamp(rough, 0.10, 0.94);
OutEmissive = glow;
return col;
