// 24-Room Hand-Painted 1840s Boston Window Interior Atlas (6x4 = 24 unique rooms x 2 flips = 48 views!)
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

// Per-window constant hash derived PURELY from the window's unique seed (NEVER Pos.xyz!),
// so NO window ever splits across two rooms mid-pane while every neighboring window shows a distinct room!
float wHash = frac(sin(litSeed * 127.1 + cat * 311.7 + 0.37) * 43758.5453);
float wHash2 = frac(sin(litSeed * 269.5 + cat * 183.3 + 1.19) * 43758.5453);

float rowIdx = 3.0;
if (cat >= 1.0 && cat <= 4.0) {
    rowIdx = clamp(cat - 1.0, 0.0, 3.0);
} else {
    // General city townhouses: mix Shops/Parlors (55%), Hotel/Parlor Rooms (25%), and Offices/Studies (20%)
    float rPick = frac(wHash * 3.71 + litSeed * 1.93);
    rowIdx = (rPick < 0.55) ? 3.0 : ((rPick < 0.80) ? 2.0 : 0.0);
}
float colIdx = floor(frac(wHash * 6.37 + wHash2 * 2.91 + litSeed * 4.13) * 6.0);
colIdx = clamp(colIdx, 0.0, 5.0);
float flipX = step(0.5, frac(wHash2 * 11.7 + litSeed * 3.3));

// True 3D camera parallax depth looking straight into the room (works on all 4 cardinal walls!)
float3 viewDir = normalize(Pos - Viewer);
float parU = (abs(SurfNorm.x) > abs(SurfNorm.y)) ? viewDir.y : viewDir.x;
float parV = viewDir.z;
float2 roomUV = float2(lerp(uv.x, 1.0 - uv.x, flipX), 1.0 - uv.y);
// Slight zoom + clamped 3D parallax offset so neighboring atlas tiles NEVER bleed across edges!
roomUV = lerp(float2(0.08, 0.08), float2(0.92, 0.92), roomUV);
roomUV += clamp(float2(parU * (flipX > 0.5 ? -0.075 : 0.075), -parV * 0.060), -0.062, 0.062);
roomUV = clamp(roomUV, float2(0.015, 0.015), float2(0.985, 0.985));

float2 atlasUV = (float2(colIdx, rowIdx) + roomUV) / float2(6.0, 4.0);
float3 roomTex = Texture2DSample(Interiors, InteriorsSampler, atlasUV).rgb;

// Natural room-by-room illumination rhythm + subtle warm gaslamp/candlelight flicker at Dusk!
float litMask = smoothstep(0.18, 0.68, litSeed);
float flicker = 1.0 + 0.022 * sin(Clock * 3.7 + wHash * 31.0) + 0.014 * cos(Clock * 7.4 + wHash2 * 17.0);
float dayVis = lerp(0.32, 0.58, litMask);
float duskGlow = lerp(0.18, 1.75, litMask) * flicker;
// Soft warm hearth/lamp color boost at Dusk; crisp natural interior depth by Day
float3 duskWarm = roomTex * lerp(float3(0.75, 0.80, 0.92), float3(1.22, 1.04, 0.84), litMask);
float3 inside = lerp(roomTex * dayVis, duskWarm * duskGlow, LampAmt);

// Crisp 1840s Georgian / Greek Revival muntin bars (tall multi-pane sashes vs wide horizontal transoms)
float2 panes = (size.x > size.y * 1.27) ? float2(4.0, 1.0) : ((size.y > size.x * 1.65) ? float2(3.0, 5.0) : float2(3.0, 4.0));
float2 grid = uv * panes;
float2 bar = abs(frac(grid + 0.5) - 0.5);
float2 aaB = max(fwidth(grid) * 0.65, 0.012);
float2 openPane = smoothstep(0.022 - aaB, 0.040 + aaB, bar);
float aperture = openPane.x * openPane.y * smoothstep(0.0, 2.3, lip);
if (panes.y > 1.0) aperture *= smoothstep(0.012, 0.036, abs(q.y));

// Realistic glossy glass outdoor sky reflection varying gently pane-by-pane!
float paneSeed = frac(dot(floor(grid), float2(0.371, 0.162)) + litSeed);
float3 reflection = lerp(float3(0.028, 0.052, 0.105), HorizonCol.rgb * 0.32, 0.55) * (0.24 + 0.62 * t.y + 0.34 * paneSeed);
reflection *= 0.58 + 0.40 * smoothstep(-0.3, 0.28, q.y + sin(uv.x * 4.0 + litSeed) * 0.2);

col = lerp(float3(0.42, 0.38, 0.33), float3(0.006, 0.010, 0.018), aperture);
glow = aperture * (inside + reflection * lerp(0.85, 0.42, LampAmt * litMask));
Relief = float3(0.0, 0.0, 1.0);
FinishRoughness = lerp(0.56, 0.14, aperture);
