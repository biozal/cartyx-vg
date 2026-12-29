// Weathered 1600s-1700s painted, gilded and carved Boston building signs.
// ColorMap: sRGB painted face + alpha silhouette mask.
// MatMap:   Linear R=height/relief, G=metallic/gilt, B=roughness.
float4 tex = Texture2DSample(ColorMap, ColorMapSampler, UV);
float3 mat = Texture2DSample(MatMap, MatMapSampler, UV).rgb;

// Finite-difference relief normal from height channel (2048px atlas).
float eps = 1. / 2048.;
float hC = mat.r;
float hX = Texture2DSample(MatMap, MatMapSampler, UV + float2(eps, 0.)).r;
float hY = Texture2DSample(MatMap, MatMapSampler, UV + float2(0., eps)).r;
float2 slope = (float2(hC - hX, hC - hY)) * 3.4;
Relief = normalize(float3(slope, 1.));

float3 col = tex.rgb;
Metal = mat.g * .78;
Rough = clamp(mat.b, .28, .92);
Cut = tex.a;

// Match Boston's soft dusk skylight bounce + gentle legibility fill (no neon glow).
float distanceFade = saturate((Pos.x - 2450.) / 4100.);
float3 glow = col * float3(.078, .084, .096) + col * float3(.085, .072, .048);
glow = lerp(glow, float3(.043, .057, .135), .81 * distanceFade);
col *= 1. - .88 * distanceFade;

Light = glow;
return col;
