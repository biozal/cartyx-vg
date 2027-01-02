// 24-Room 1840s Boston Window Interiors Veiled Behind Period Curtains, Lace Sheers & Linen Blinds!
// Category encoded in floor(seed):
//   1 = Civic Offices & Law Libraries (Court House, Custom House — Row 0)
//   2 = Church Sanctuary & Civic Hall (King's Chapel, Faneuil Hall — Row 1)
//   3 = Theatre Boxes & Grand Hotel Suites (Tremont Theatre, Tremont House — Row 2)
//   4 = 1840s Shops, Taverns & Market Stalls (Quincy Market — Row 3)
//   0 = General 1840s Boston Townhouse & Merchant Mix (Rows 0, 2, 3)
float2 uv = t;
float2 q = uv * 2.0 - 1.0;
float cat = floor(seed);
float litSeed = frac(seed);

// Per-window constant hashes derived PURELY from the window's unique seed (zero mid-pane splits!)
float wHash = frac(sin(litSeed * 127.1 + cat * 311.7 + 0.37) * 43758.5453);
float wHash2 = frac(sin(litSeed * 269.5 + cat * 183.3 + 1.19) * 43758.5453);
float wHash3 = frac(sin(litSeed * 419.2 + cat * 71.9 + 2.53) * 43758.5453);

float rowIdx = 3.0;
if (cat >= 1.0 && cat <= 4.0) {
    rowIdx = clamp(cat - 1.0, 0.0, 3.0);
} else {
    float rPick = frac(wHash * 3.71 + litSeed * 1.93);
    rowIdx = (rPick < 0.55) ? 3.0 : ((rPick < 0.80) ? 2.0 : 0.0);
}
float colIdx = clamp(floor(frac(wHash * 6.37 + wHash2 * 2.91 + litSeed * 4.13) * 6.0), 0.0, 5.0);
float flipX = step(0.5, frac(wHash2 * 11.7 + litSeed * 3.3));

// True 3D camera parallax depth looking into the room behind the glass & curtains
float3 viewDir = normalize(Pos - Viewer);
float parU = (abs(SurfNorm.x) > abs(SurfNorm.y)) ? viewDir.y : viewDir.x;
float parV = viewDir.z;
float2 roomUV = float2(lerp(uv.x, 1.0 - uv.x, flipX), 1.0 - uv.y);
roomUV = lerp(float2(0.08, 0.08), float2(0.92, 0.92), roomUV);
roomUV += clamp(float2(parU * (flipX > 0.5 ? -0.065 : 0.065), -parV * 0.050), -0.055, 0.055);
roomUV = clamp(roomUV, float2(0.025, 0.025), float2(0.975, 0.975));

// Subtle 4-tap soft optical diffusion (simulating dusty wavy 1840s crown glass + curtain veil!)
float2 blurOff = float2(0.011 / 6.0, 0.011 / 4.0);
float2 baseAtlas = (float2(colIdx, rowIdx) + roomUV) / float2(6.0, 4.0);
float3 roomTex = 0.25 * (
    Texture2DSample(Interiors, InteriorsSampler, baseAtlas + float2( blurOff.x,  blurOff.y)).rgb +
    Texture2DSample(Interiors, InteriorsSampler, baseAtlas + float2(-blurOff.x,  blurOff.y)).rgb +
    Texture2DSample(Interiors, InteriorsSampler, baseAtlas + float2( blurOff.x, -blurOff.y)).rgb +
    Texture2DSample(Interiors, InteriorsSampler, baseAtlas + float2(-blurOff.x, -blurOff.y)).rgb
);
// Tone down interior crispness/saturation so the room reads subtly through glass & fabric, never like a bright screen!
float roomLum = dot(roomTex, float3(0.299, 0.587, 0.114));
roomTex = lerp(float3(roomLum, roomLum * 0.92, roomLum * 0.80), roomTex, 0.62) * 0.68;

// -------------------------------------------------------------------------
// PERIOD 1840s CURTAINS, SHEER LACE VEILS & PULLED LINEN BLINDS ON EVERY WINDOW!
// -------------------------------------------------------------------------
bool isTransom = (size.x > size.y * 1.27);
float stylePick = wHash3;
// Pleated vertical fabric folds (primary wide pleats + fine lace/linen weave)
float pleatPhase = uv.x * (26.0 + 12.0 * wHash) + wHash2 * 6.283;
float pleats = 0.68 + 0.20 * cos(pleatPhase) + 0.10 * cos(pleatPhase * 2.13 + 1.1);
float fineWeave = 0.94 + 0.06 * sin(uv.x * 115.0) * sin(uv.y * 115.0);

// Subtle per-window warm room glow (used to backlight curtains & blinds realistically at Dusk!)
float litMask = smoothstep(0.16, 0.70, litSeed);
float flicker = 1.0 + 0.020 * sin(Clock * 3.5 + wHash * 31.0) + 0.012 * cos(Clock * 7.1 + wHash2 * 17.0);
float3 backlitGlow = lerp(float3(0.14, 0.15, 0.18), float3(0.92, 0.58, 0.26), litMask) * (0.45 + 0.75 * roomLum);

// Curtain fabric tint: cream lace/linen, warm buff, muted sage-linen, or deep crimson/slate side drapes
float3 sheerTint = lerp(float3(0.68, 0.62, 0.52), float3(0.80, 0.72, 0.58), wHash);
float3 drapeTint = (cat == 3.0) ? float3(0.32, 0.10, 0.10)   // Theatre/Hotel velvet burgundy drapes
                 : (cat == 1.0) ? float3(0.24, 0.22, 0.18)   // Court House / Custom House muted taupe/slate drapes
                 : (cat == 2.0) ? float3(0.58, 0.52, 0.44)   // Church ivory linen
                 : lerp(float3(0.28, 0.24, 0.19), float3(0.20, 0.26, 0.22), wHash2);

float curtainCov = 0.0;
float3 curtainCol = sheerTint;

if (isTransom) {
    // Arched & rectangular door transoms: soft frosted/veiled sheer cloth glow so interior barely peeks through
    curtainCov = 0.72;
    curtainCol = sheerTint * (0.78 + 0.22 * cos(uv.x * 22.0));
} else if (stylePick < 0.36) {
    // STYLE A: Full-height sheer pleated ivory lace/muslin curtain across the entire window (soft veiled silhouette!)
    float sw = 0.06 * sin(uv.y * 4.5 + wHash * 6.0);
    float edgeExtra = smoothstep(0.58, 0.92, abs(q.x) + sw);
    curtainCov = lerp(0.76, 0.94, edgeExtra);
    curtainCol = sheerTint * pleats * fineWeave;
} else if (stylePick < 0.70) {
    // STYLE B: Heavy swagged side drapes pulled slightly back + sheer translucent lace veil across the center!
    float swag = 0.22 * smoothstep(-0.9, 0.6, q.y) - 0.26 * pow(q.y + 0.15, 2.0);
    float sideEdge = 0.26 + 0.22 * wHash + swag;
    float heavySide = smoothstep(sideEdge - 0.05, sideEdge + 0.05, abs(q.x));
    float centerSheer = 0.70 + 0.10 * sin(uv.x * 34.0 + wHash2 * 5.0);
    curtainCov = lerp(centerSheer, 0.96, heavySide);
    curtainCol = lerp(sheerTint * pleats * fineWeave, drapeTint * (0.55 + 0.45 * pleats), heavySide);
} else {
    // STYLE C: Pulled 1840s translucent linen roller shade / blind (55%-82% down from top) + lower cafe sheer!
    float blindDrop = lerp(0.18, 0.46, wHash2); // UV.y = 0 is bottom, 1 is top -> blind covers uv.y > blindDrop
    float blindMask = smoothstep(blindDrop - 0.025, blindDrop + 0.025, uv.y);
    float hemBar = smoothstep(0.016, 0.0, abs(uv.y - blindDrop));
    float slats = 0.90 + 0.10 * cos(uv.y * 78.0);
    float lowerSheer = 0.66;
    curtainCov = lerp(lowerSheer, 0.91, blindMask);
    curtainCol = lerp(sheerTint * pleats * fineWeave, sheerTint * 0.92 * slats * (1.0 - hemBar * 0.55), blindMask);
}

// Blend veiled room behind the illuminated/shaded curtain fabric:
// By Day: cool dim interior & soft cream/taupe curtains behind glossy sky-reflecting glass!
// At Dusk: warm amber interior softly backlights the pleated curtains & roller blinds, barely showing room silhouettes!
float dayRoomMul = lerp(0.16, 0.28, litMask);
float duskRoomMul = lerp(0.10, 0.95, litMask) * flicker;
float3 rawInsideDay = roomTex * dayRoomMul;
float3 rawInsideDusk = roomTex * lerp(float3(0.70, 0.76, 0.88), float3(1.18, 0.98, 0.76), litMask) * duskRoomMul;

float3 curtainDay = curtainCol * lerp(0.16, 0.26, litMask);
float3 curtainDusk = curtainCol * backlitGlow * lerp(0.14, 0.96, litMask) * flicker;

float3 insideDay = lerp(rawInsideDay, curtainDay, curtainCov);
float3 insideDusk = lerp(rawInsideDusk, curtainDusk, curtainCov);
float3 inside = lerp(insideDay, insideDusk, LampAmt);

// Crisp 1840s Georgian / Greek Revival muntin bars (tall multi-pane sashes vs wide horizontal transoms)
float2 panes = isTransom ? float2(4.0, 1.0) : ((size.y > size.x * 1.65) ? float2(3.0, 5.0) : float2(3.0, 4.0));
float2 grid = uv * panes;
float2 bar = abs(frac(grid + 0.5) - 0.5);
float2 aaB = max(fwidth(grid) * 0.65, 0.012);
float2 openPane = smoothstep(0.022 - aaB, 0.040 + aaB, bar);
float aperture = openPane.x * openPane.y * smoothstep(0.0, 2.3, lip);
if (panes.y > 1.0) aperture *= smoothstep(0.012, 0.036, abs(q.y));

// Realistic glossy glass outdoor sky reflection (stronger over dark glass so windows look like real 1840s panes!)
float paneSeed = frac(dot(floor(grid), float2(0.371, 0.162)) + litSeed);
float3 reflection = lerp(float3(0.030, 0.056, 0.112), HorizonCol.rgb * 0.36, 0.58) * (0.26 + 0.64 * t.y + 0.36 * paneSeed);
reflection *= 0.60 + 0.38 * smoothstep(-0.3, 0.28, q.y + sin(uv.x * 4.0 + litSeed) * 0.2);

col = lerp(float3(0.42, 0.38, 0.33), float3(0.008, 0.012, 0.020), aperture);
glow = aperture * (inside + reflection * lerp(0.95, 0.52, LampAmt * litMask));
Relief = float3(0.0, 0.0, 1.0);
FinishRoughness = lerp(0.56, 0.14, aperture);
