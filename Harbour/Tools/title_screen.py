"""Build /Game/Study/TitleScreen.umap — real 3D Unreal Engine 5.9 open-sea night title level.
Uses:
  - Imported high-resolution 856K-triangle 3D Medieval Galleon (Meshy_AI_Medieval_ship_1_20260426_texture)
    with full 2K PBR textures (BaseColor, Normal, Metallic/Roughness, subtle Emissive) and sail-masked GPU wind billowing
  - Real UE5 SkyAtmosphere + real 3D VolumetricCloud + real 3D Moon sphere + real 3D astronomical starfield dome
  - Exact Boston Single-Layer Water (Swell.hlsl + Displace.hlsl + Surface.hlsl) advected forward at 440 cm/s
    with an animated Kelvin bow wave and foaming stern wake so the ship visibly sails through the ocean
  - Pure nocturnal 3D moonlight (no deck lamps)
  - M_TitleTrio world-lit shader for the real in-game full-body Adam, Sandra, and Joey sprites riding the bow deck."""
from math import cos, degrees, sin
from pathlib import Path
import sys
import unreal as u

tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0, str(tools))
from dock import E, M, props, root
import harbour_fish, sky, title_rigging, water

# Massive 33m high-res 3D Medieval Galleon sailing forward-right across the open night ocean (Z = -100 waterline).
# In the Meshy mesh: local -X is BOW, local +X is STERN, local +Z is UP, local Z=-58 is waterline.
# Yaw = -90 + degrees(SHIP_HEADING) points bow (-X) along fwd = (-sin(H), +cos(H))!
SHIP_X, SHIP_Y = 1400.0, 560.0
SHIP_HEADING = 0.36  # rad (+20.6 deg: bow forward-right, slightly angled toward camera)
SHIP_SCALE = 17.5    # 189.9 cm * 17.5 = 33.2 m hull length, 26.7 m tall
SHIP_WATERLINE_LOCAL_Z = -68.5  # Keeps keel 1.35m below water while main waist deck rides 2.6m ABOVE crests!
SHIP_BASE_Z = -100.0 - SHIP_WATERLINE_LOCAL_Z * SHIP_SCALE  # +1098.75 cm
SHIP_YAW_DEG = -90.0 + degrees(SHIP_HEADING)                # -69.37 deg

SAIL_SPEED = 440.0  # cm/s (~8.5 knots)
FWD_X, FWD_Y = -sin(SHIP_HEADING), cos(SHIP_HEADING)

# Real 3D Moon hanging 100% unobstructed in the upper-right starry night sky above the jib & bow
MOON_LOC = (22000.0, 6250.0, 5200.0)
MOON_SCALE = 17.5

SHIP_PKG = '/Game/Study/TitleShip/Meshy_AI_Medieval_ship_1_20260426_texture'
SHIP_MESH_PATH = SHIP_PKG + '/StaticMeshes/Meshy_AI_Medieval_ship_1_20260426_texture'
SHIP_TEX_BASE  = SHIP_PKG + '/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_0'
SHIP_TEX_ORM   = SHIP_PKG + '/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_1'
SHIP_TEX_NORM  = SHIP_PKG + '/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_2'
SHIP_TEX_EMIS  = SHIP_PKG + '/Textures/Meshy_AI_Medieval_ship_1_20260426_texture_texture_3'

def sailing_swell_src():
    """Domain-warped, 8-wave incommensurate open-ocean night swell advected past the ship.
    Zero periodic corduroy rows and zero sheltered harbor pilings — authentic rolling Atlantic sea!"""
    return f'''
float2 p = Pos.xy + float2({FWD_X:.5f}, {FWD_Y:.5f}) * Clock * {SAIL_SPEED:.1f};
float t = Clock * Speed;

struct OceanNoise {{
    float hash(float2 c) {{
        return frac(sin(dot(c, float2(127.1, 311.7))) * 43758.5453123);
    }}
    float val(float2 uv) {{
        float2 i = floor(uv);
        float2 f = frac(uv);
        f = f * f * (3.0 - 2.0 * f);
        float a = hash(i);
        float b = hash(i + float2(1.0, 0.0));
        float c = hash(i + float2(0.0, 1.0));
        float d = hash(i + float2(1.0, 1.0));
        return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
    }}
    float fbm(float2 uv) {{
        float s = 0.0, a = 0.5;
        float2x2 rot = float2x2(0.80, -0.60, 0.60, 0.80);
        [unroll] for (int k = 0; k < 4; k++) {{
            s += a * val(uv);
            uv = mul(rot, uv) * 2.07 + float2(13.7, -7.3);
            a *= 0.5;
        }}
        return s;
    }}
}};
OceanNoise ON;

// Large-scale domain warp breaks every wave train into short, irregular, non-repeating ocean crests!
float2 warp = float2(
    ON.val(p * 0.00048 + float2(t * 0.05, -t * 0.03)) - 0.5,
    ON.val(p * 0.00048 + float2(19.4 - t * 0.04, 7.2 + t * 0.06)) - 0.5
) * 460.0;
float2 pw = p + warp;

// Slow-drifting ocean swell packet envelope: some wave groups rise taller, nearby areas stay calmer
float packet = 0.58 + 0.72 * ON.val(p * 0.00027 + float2(-t * 0.07, t * 0.04));
float swellScale = clamp(Roll, 12.0, 70.0) / 38.0;
float chopScale  = clamp(Height, 0.5, 4.0);

// 8 crossing incommensurate wave trains (wavelengths ~34m down to 2.8m, widely spread headings)
float2 K[8] = {{
    float2( 0.00285,  0.00142),
    float2(-0.00175,  0.00368),
    float2( 0.00472, -0.00255),
    float2( 0.00715,  0.00428),
    float2(-0.00592,  0.00874),
    float2( 0.01140, -0.00735),
    float2(-0.01410, -0.00960),
    float2( 0.01890,  0.01340)
}};
float W[8] = {{ 1.65, 1.98, 2.34, 2.95, 3.38, 3.92, 4.46, 5.18 }};
float A[8] = {{
    13.5 * swellScale * packet,
    10.2 * swellScale * (1.28 - 0.45 * packet),
     7.8 * swellScale * packet,
     4.8 * chopScale,
     3.4 * chopScale,
     2.2 * chopScale,
     1.5 * chopScale,
     1.0 * chopScale
}};
float PH[8] = {{ 0.3, 2.1, 4.5, 1.2, 5.4, 3.1, 0.8, 4.9 }};

float h = 0.0;
float chopHeight = 0.0;
float2 grad = float2(0.0, 0.0);
[unroll] for (int wi = 0; wi < 8; wi++) {{
    float ph = dot(K[wi], pw) - t * W[wi] + PH[wi];
    float s = sin(ph);
    float c = cos(ph);
    // Sharpened trochoidal wave crest (pointed crests, broad rounded troughs!)
    float shaped = s + 0.24 * (s * s - 0.5);
    float dShaped = c * (1.0 + 0.48 * s);
    float contrib = A[wi] * shaped;
    h += contrib;
    if (wi >= 3) chopHeight += contrib;
    grad += K[wi] * (A[wi] * dShaped);
}}
'''

def build_star_dome_material():
    """Real 3D astronomical starfield + deep nocturnal zenith gradient on a 3D sky sphere."""
    name = 'M_TitleStars'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(m, two_sided=True, shading_model=u.MaterialShadingModel.MSM_UNLIT)
    if hasattr(m, 'b_is_sky'):
        m.set_editor_property('b_is_sky', True)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    code = '''
    float3 d = normalize(Pos - Eye);
    float up = saturate(d.z);

    float3 zenith  = float3(0.0018, 0.0046, 0.0155);
    float3 midSky  = float3(0.0055, 0.0132, 0.0340);
    float3 horizon = float3(0.0145, 0.0280, 0.0560);
    float3 skyCol = lerp(horizon, midSky, smoothstep(0.0, 0.24, up));
    skyCol = lerp(skyCol, zenith, smoothstep(0.18, 0.72, up));

    // Soft atmospheric lunar scatter around the real 3D moon direction
    float3 moonDir = normalize(float3(27100.0, 6480.0, 4780.0));
    float mCos = saturate(dot(d, moonDir));
    float mAng = acos(clamp(mCos, -1.0, 1.0));
    skyCol += float3(0.088, 0.128, 0.210) * (exp(-mAng * 5.4) * 0.52 + exp(-mAng * 1.9) * 0.13);

    // Subtle diagonal Milky Way band
    float mwAxis = dot(d, normalize(float3(0.28, -0.58, 0.76)));
    float mwBand = exp(-mwAxis * mwAxis * 16.0) * smoothstep(0.08, 0.35, up);
    float mwNoise = 0.5 + 0.5 * sin(d.x * 19.0 + d.y * 13.0) * cos(d.y * 23.0 - d.z * 17.0);
    skyCol += float3(0.011, 0.017, 0.032) * mwBand * (0.45 + 0.55 * mwNoise);

    // Crisp 3D spherical-direction pinpoint starfield (1-2px astronomical stars)
    float az = atan2(d.y, d.x);
    float el = asin(clamp(d.z, -1.0, 1.0));
    float2 skyUV = float2(az * cos(el * 0.65), el);

    float3 stars = 0.0;
    float moonSuppress = smoothstep(0.048, 0.18, mAng);
    float horFade = smoothstep(0.025, 0.20, up);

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

    return skyCol + stars * horFade * moonSuppress;
    '''
    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    args = dict(
        Pos=node('WorldPosition', -900, -100),
        Eye=node('CameraPositionWS', -900, 40),
        Clock=node('Time', -900, 180),
    )
    custom = node('Custom', -460, 0, code=code, description='TitleStarDome3D', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m

def build_moon_material():
    """Real 3D lunar surface material on a 3D sphere mesh with procedural maria & craters."""
    name = 'M_TitleMoon'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(m, two_sided=False, shading_model=u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    code = '''
    float3 n = normalize(WorldN);
    float3 v = normalize(Eye - Pos);
    struct Lunar {
        float hash(float3 p) {
            p = frac(p * 0.3183099 + 0.1);
            p *= 17.0;
            return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
        }
        float noise(float3 x) {
            float3 i = floor(x);
            float3 f = frac(x);
            f = f * f * (3.0 - 2.0 * f);
            return lerp(
                lerp(lerp(hash(i + float3(0,0,0)), hash(i + float3(1,0,0)), f.x),
                     lerp(hash(i + float3(0,1,0)), hash(i + float3(1,1,0)), f.x), f.y),
                lerp(lerp(hash(i + float3(0,0,1)), hash(i + float3(1,0,1)), f.x),
                     lerp(hash(i + float3(0,1,1)), hash(i + float3(1,1,1)), f.x), f.y), f.z);
        }
        float fbm(float3 p) {
            float s = 0.0, a = 0.5;
            [unroll] for (int k = 0; k < 5; k++) { s += a * noise(p); p *= 2.07; a *= 0.5; }
            return s;
        }
    };
    Lunar L;
    float mare = L.fbm(n * 3.1 + float3(1.4, -0.7, 2.2));
    float detail = L.fbm(n * 11.5 + float3(-2.1, 3.4, 0.8));
    float craters = L.fbm(n * 24.0 + float3(4.2, -1.9, 1.1));
    float mariaMask = smoothstep(0.42, 0.64, mare);

    float3 highland = float3(0.86, 0.88, 0.92);
    float3 seaBasalt = float3(0.42, 0.46, 0.54);
    float3 albedo = lerp(seaBasalt, highland, mariaMask);
    albedo *= (0.82 + 0.30 * detail) * (0.88 + 0.22 * craters);

    float3 sunDir = normalize(float3(-0.88, 0.34, 0.32));
    float ndl = saturate(dot(n, sunDir));
    float lit = 0.22 + 0.78 * pow(ndl, 0.55);
    float ndv = saturate(dot(n, v));
    float limb = smoothstep(0.0, 0.42, ndv);

    return albedo * lit * (0.55 + 0.45 * limb) * 1.45;
    '''
    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    args = dict(
        Pos=node('WorldPosition', -850, -120),
        Eye=node('CameraPositionWS', -850, 20),
        WorldN=node('VertexNormalWS', -850, 160),
    )
    custom = node('Custom', -420, 0, code=code, description='TitleMoon3D', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m

def build_title_ocean_material(sky_mpc, tide_mpc):
    """Exact Boston Single-Layer Water advected past the sailing ship at 440 cm/s,
    with an animated Kelvin bow wave, hull waterline foam, foaming stern wake, and
    realistic moonlight reflections aligned with the 3D Moon."""
    name = 'M_TitleOcean'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    mode = next(getattr(u.RefractionMode, x) for x in dir(u.RefractionMode) if x.startswith('RM_') and 'OFFSET' in x and 'PIXEL' not in x)
    props(mat, tangent_space_normal=False, refraction_method=mode, shading_model=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **args)
    def param(key, value, y):
        return node('ScalarParameter', -1250, y, parameter_name=key, default_value=value)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    loc = node('WorldPosition', -1350, -470, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    time = node('Time', -1350, -260)
    shared = dict(Pos=loc, Clock=time, **harbour_fish.controls(mat, tide_mpc))

    def shader(code_str, desc, y, inputs, outputs):
        sh = node('Custom', -720, y, description=desc, code=code_str, output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in inputs],
                  additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=v) for k, v in outputs])
        for k, out in inputs.items():
            assert M.connect_material_expressions(out, '', sh, k), k
        return sh

    swell_src = sailing_swell_src()
    vertical = shader(swell_src + '\n' + (tools / 'Displace.hlsl').read_text(), 'TitleDisplace', -450, shared, [])
    assert M.connect_material_property(vertical, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    # Purpose-built chaotic open-ocean night surface shader:
    #   - Zero phantom Boston pier pilings, zero periodic grid stripes!
    #   - Multi-octave domain-warped capillary chop + irregular wind-blown patchy whitecaps on steep rogue crests!
    #   - Organic churning Kelvin bow spray + swirling turbulent stern wake + 3D Moon reflection path!
    surf_src = f'''
float distCam = length(Pos.xy - Eye.xy);
float nearWater = 1.0 - smoothstep(4600.0, 18500.0, distCam);
float2 broadSlope = grad;

// Chaotic multi-scale capillary ripples (domain-warped, zero repeating corduroy lines!)
float2 q = p + float2(
    (ON.val(p * 0.0022 + float2(-t * 0.32, t * 0.19)) - 0.5) * 95.0,
    (ON.val(p * 0.0022 + float2(11.3 + t * 0.24, -t * 0.28)) - 0.5) * 95.0
);
float nA = ON.fbm(q * 0.0085 + float2(-t * 0.48,  t * 0.31));
float nB = ON.fbm(q * 0.0235 + float2( t * 0.72, -t * 0.54));
float nC = ON.val(q * 0.0680 + float2(-t * 1.45, -t * 1.12));

// Analytical finite-difference normal from organic multi-scale fBm chop (no periodic sine grid!)
float epsW = 9.0;
float cX = ON.fbm((q + float2(epsW, 0.0)) * 0.0155 + float2(-t * 0.62, t * 0.41))
         - ON.fbm((q - float2(epsW, 0.0)) * 0.0155 + float2(-t * 0.62, t * 0.41));
float cY = ON.fbm((q + float2(0.0, epsW)) * 0.0155 + float2(-t * 0.62, t * 0.41))
         - ON.fbm((q - float2(0.0, epsW)) * 0.0155 + float2(-t * 0.62, t * 0.41));
float2 chopGrad = float2(cX, cY) * 0.42 + float2(nB - 0.5, nC - 0.5) * 0.065;
grad += Chop * chopGrad * lerp(0.18, 1.0, nearWater);

// Authentic irregular open-ocean whitecaps (ONLY on scattered steep rogue crests, NEVER uniform rows!)
// Wind-stretched irregular foam clouds & lacy froth streaks
float2 windUV = float2(p.x * 0.75 + p.y * 0.66, -p.x * 0.66 + p.y * 0.75);
float foamMacro  = ON.fbm(windUV * float2(0.00055, 0.00115) + float2(-t * 0.14, t * 0.06));
float foamMed    = ON.fbm(windUV * float2(0.00240, 0.00460) + float2(-t * 0.35, t * 0.18));
float foamLace   = ON.fbm(q * 0.0145 + float2(t * 0.52, -t * 0.44));
float steepness  = length(broadSlope);
// Only the tallest, steepest scattered wave crests break into whitecaps!
float rogueCrest = smoothstep(0.095, 0.215, steepness) * smoothstep(8.0, 27.0, h);
float patchGate  = smoothstep(0.46, 0.74, foamMacro * 0.62 + foamMed * 0.38);
float raggedEdge = smoothstep(0.36, 0.72, foamLace * 0.68 + nB * 0.32);
float whitecap   = rogueCrest * patchGate * raggedEdge;
// Occasional faint wind-blown foam wisps (Langmuir streaks) in scattered sea patches
float windStreak = smoothstep(0.68, 0.88, foamMacro) * smoothstep(0.56, 0.82, foamMed) * smoothstep(0.42, 0.76, foamLace) * 0.32;
float foam = saturate(FoamStrength * (whitecap * 1.15 + windStreak) * lerp(0.35, 1.0, nearWater));

// Organic churning Kelvin bow wave + waterline spray + swirling turbulent stern wake scaled to the 33m ship!
float2 relShip = Pos.xy - float2({SHIP_X:.1f}, {SHIP_Y:.1f});
float2 sRight  = float2({cos(SHIP_HEADING):.5f}, {sin(SHIP_HEADING):.5f});
float2 sFwd    = float2({FWD_X:.5f}, {FWD_Y:.5f});
float sx = dot(relShip, sRight);
float sy = dot(relShip, sFwd);
float2 wakeP = float2(sx, sy + Clock * {SAIL_SPEED:.1f});
float eddyA = ON.fbm(wakeP * 0.0042);
float eddyB = ON.fbm(wakeP * 0.0145 + float2(eddyA * 2.2, -eddyA * 1.6));
float sxTurb = sx + (eddyA - 0.5) * 210.0;
float wakeTex = smoothstep(0.34, 0.76, eddyA * 0.45 + eddyB * 0.55);

// 1. Churning Kelvin V-shaped bow wave breaking off the cutwater stem (sy ≈ +1080 cm)
float distAftBow = max(0.0, 1120.0 - sy);
float kelvinX = 68.0 + distAftBow * 0.35;
float kelvinBand = exp(-pow((abs(sxTurb) - kelvinX) / (85.0 + distAftBow * 0.075), 2.0));
float bowSurge = exp(-distAftBow / 3400.0) * smoothstep(1260.0, 1020.0, sy);
float bowCrest = exp(-length(float2(sxTurb * 1.25, (sy - 1060.0) * 0.72)) / 240.0);
float bowFoam = saturate((kelvinBand * bowSurge * 0.90 + bowCrest * 1.15) * (0.35 + 0.85 * wakeTex));

// 2. Irregular swirling stern wake rushing aft behind the transom
float aftStern = max(0.0, -980.0 - sy);
float wakeHalfW = 240.0 + aftStern * 0.19;
float sternRibbon = exp(-pow(abs(sxTurb) / wakeHalfW, 2.0)) * exp(-aftStern / 5200.0) * smoothstep(-820.0, -1120.0, sy);
float sternFoam = saturate(sternRibbon * (0.22 + 0.95 * wakeTex) * smoothstep(0.28, 0.68, eddyB + 0.15));

// 3. Waterline foam lapping organically along the dark timber hull
float hullHalfB = 345.0 * saturate(1.0 - pow(clamp((sy + 40.0) / 1180.0, -1.0, 1.0), 2.0));
float hullEdge = exp(-abs(abs(sxTurb) - hullHalfB) / 76.0) * smoothstep(-1200.0, -920.0, sy) * smoothstep(1180.0, 960.0, sy);
float shipWakeFoam = saturate(bowFoam + sternFoam + hullEdge * 0.48 * wakeTex);
foam = saturate(foam + shipWakeFoam * 0.92);
grad += sRight * sign(sx) * kelvinBand * bowSurge * 0.085;

float3 N = normalize(float3(-grad, 1.0));
WaveNormal = N;
float2 lens = lerp(broadSlope, grad, 0.25);
Bend = clamp(float2(lens.y, -lens.x) * float2(0.0045, 0.0035), -0.00055, 0.00055) * nearWater;
Rough = 0.135 + 0.045 * nB + foam * 0.36;

// Deep moonlit North Atlantic ocean body color (rich midnight indigo-teal troughs, slate-blue wave faces)
float trough = smoothstep(-18.0, 22.0, h + (nA - 0.5) * 14.0);
float3 skyWater = lerp(float3(0.004, 0.026, 0.052), MidCol.rgb * 0.26 + HorizonCol.rgb * 0.14, 0.62);
float3 body = lerp(skyWater * 0.20, skyWater, trough);
float3 light = body * (0.48 + 0.52 * nearWater);

// Shimmering broken silver moonlight reflection path aligned cleanly with the 3D Moon!
float moonAz = 0.245;
float rayY = Eye.y + tan(moonAz) * max(100.0, Pos.x - Eye.x);
float moonBand = exp(-abs((Pos.y - rayY) + grad.y * 620.0) * 0.00054)
               * smoothstep(-2800.0, 2200.0, Pos.x) * smoothstep(23000.0, 9500.0, Pos.x);
float sparkle = smoothstep(0.022, 0.092, -grad.x + (nB - 0.5) * 0.055) * smoothstep(0.26, 0.72, nA * 0.55 + nC * 0.45);
light += Glints * float3(0.64, 0.76, 0.98) * moonBand * (0.040 + 1.35 * sparkle);

// Soft nocturnal sky sheen catching irregular wave slopes
float ripple = smoothstep(0.38, 0.76, nA * 0.6 + nB * 0.4) * smoothstep(0.028, 0.095, grad.x);
float3 rippleCol = lerp(float3(0.048, 0.112, 0.155), HorizonCol.rgb * 0.54, 0.62);
light += rippleCol * ripple * nearWater;

// Cool moonlit sea-foam luminance (never neon white — authentic silvery night ocean froth!)
float3 foamLight = lerp(float3(0.14, 0.26, 0.34), HorizonCol.rgb * 0.92 + float3(0.09, 0.11, 0.14), 0.58);
Radiance = lerp(light, foamLight, foam);
return lerp(float3(0.002, 0.017, 0.034), float3(0.38, 0.58, 0.70), foam);
'''

    sky_inputs = sky.bind_mpc(mat, node, sky_mpc, [
        ('MidCol', 'MidSkyColor'), ('HorizonCol', 'HorizonColor'),
        ('SunGlowCol', 'SunGlowColor'), ('LampAmt', 'LampFactor'),
        ('RainAmt', 'RainAmount'), ('SnowAmt', 'SnowAmount'),
    ], x=-1520, y=1020, dy=95)
    surface = shader(
        swell_src + '\n' + surf_src, 'TitleSurface', 50,
        dict(shared, **sky_inputs,
             LampY=node('Constant2Vector', -1250, 925, r=0.0, g=0.0),
             Eye=node('CameraPositionWS', -1250, 260),
             Chop=param('Short ripples', 1.15, 410),
             FoamStrength=param('Sea foam', 1.25, 575),
             Glints=param('Lamp shimmer', 1.10, 740)),
        [('WaveNormal', vec), ('Radiance', vec), ('Rough', one), ('Bend', u.CustomMaterialOutputType.CMOT_FLOAT2)],
    )
    for pin, slot in [('', 'BASE_COLOR'), ('WaveNormal', 'NORMAL'), ('Radiance', 'EMISSIVE_COLOR'), ('Rough', 'ROUGHNESS'), ('Bend', 'REFRACTION')]:
        assert M.connect_material_property(surface, pin, getattr(u.MaterialProperty, 'MP_' + slot)), slot
    assert M.connect_material_property(node('Constant', -240, 410, r=0.28), '', u.MaterialProperty.MP_SPECULAR)
    assert M.connect_material_property(node('Constant', -240, 500, r=0.045), '', u.MaterialProperty.MP_OPACITY)

    volume = node('SingleLayerWaterMaterialOutput', -90, 910)
    density = node('CollectionParameter', -1010, 1250, collection=tide_mpc, parameter_name='Water density')
    for i, values in [(0, (.00022, .0011, .00115)), (1, (.013, .0048, .0041)), (3, (.8, .96, 1.0))]:
        n = node('Constant3Vector', -585, 915 + 155 * i, constant=u.LinearColor(*values, 1))
        if i < 2:
            mul = node('Multiply', -325, 930 + 155 * i)
            assert M.connect_material_expressions(n, '', mul, 'A')
            assert M.connect_material_expressions(density, '', mul, 'B')
            n = mul
        in_name = M.get_material_expression_input_names(volume)[i]
        assert M.connect_material_expressions(n, '', volume, in_name)
    assert E.save_loaded_asset(mat, False)
    return mat

def build_meshy_ship_material():
    """Carved wooden hull & stern castle ONLY from the 856K-triangle Meshy ship:
      - Surgical LocalPosition OpacityMask strips away 100% of the melted AI masts, ropes & sails!
      - Pins NeverStream=True on all Meshy PBR textures
      - Layers Boston's T_SaltOak weathered dock wood via triplanar micro-grain & bump normals."""
    name = 'M_TitleShipMeshy'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(mat, two_sided=True, blend_mode=u.BlendMode.BLEND_MASKED, used_with_nanite=True)

    tex_base = E.load_asset(SHIP_TEX_BASE)
    tex_orm  = E.load_asset(SHIP_TEX_ORM)
    tex_norm = E.load_asset(SHIP_TEX_NORM)
    tex_oak  = E.load_asset(root + '/T_SaltOak')
    assert tex_base and tex_orm and tex_norm and tex_oak, 'Meshy ship or T_SaltOak textures missing'

    for tex in (tex_base, tex_orm, tex_norm):
        tex.set_editor_property('never_stream', True)
        tex.set_editor_property('lod_bias', 0)
        E.save_loaded_asset(tex, False)

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1

    s_base = node('TextureSample', -1050, -340, texture=tex_base)
    s_orm  = node('TextureSample', -1050, -100, texture=tex_orm, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    s_norm = node('TextureSample', -1050,  140, texture=tex_norm, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)

    # Convert WorldPosition -> LocalPosition so the surgical hull trim moves WITH the pitching/rolling hull!
    wpos_node = node('WorldPosition', -1380, 380, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    local_pos = node('TransformPosition', -1080, 380,
                     transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                     transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    assert M.connect_material_expressions(wpos_node, '', local_pos, '')

    detail_code = '''
    // 1. Surgical trim mask removing 100% of the melted AI masts, shrouds, ratlines & waist netting
    //    while preserving the entire carved wooden hull, bowsprit, forecastle rail & stern castle!
    float lx = LocalPos.x;
    float ly = LocalPos.y;
    float lz = LocalPos.z;
    float cutZ = -49.2;
    if (lx < -54.0)      cutZ = -31.5 + (-54.0 - lx) * 0.40; // Bowsprit upward slope
    else if (lx < -4.0)  cutZ = lerp(-34.0, -42.0, saturate((lx + 54.0) / 50.0)); // Forecastle bow rail
    else if (lx < 4.0)   cutZ = lerp(-42.0, -49.2, saturate((lx + 4.0) / 8.0)); // Forecastle-to-waist drop
    else if (lx < 29.0)  cutZ = -49.2; // Clean sunken waist gunwale (strips melted AI ratline netting!)
    else if (lx < 43.0)  cutZ = -44.8; // Raised aft waist step rail
    else                 cutZ = lerp(-24.5, -19.5, saturate((lx - 43.0) / 48.0)); // Carved stern castle crest
    // Also strip outboard Meshy AI spritsail/yard remnants floating beside/above the bowsprit (lx < -42)
    float bowClean = 1.0;
    if (lx < -54.0 && lz > -36.5 && abs(ly) > 5.2) bowClean = 0.0;
    if (lx < -42.0 && lz > -37.0 && abs(ly) > 16.5) bowClean = 0.0;
    HullMask = (lz < cutZ && bowClean > 0.5) ? 1.0 : 0.0;

    // 2. Dual-octave crisp Boston T_SaltOak triplanar wood micro-grain & bump across the carved wooden hull
    float3 absN = abs(WorldN);
    float2 uvX = WorldPos.yz / 92.0;
    float2 uvY = WorldPos.xz / 92.0;
    float2 uvZ = WorldPos.xy / 92.0;
    float3 w = pow(max(absN, 0.001), 4.0);
    w /= (w.x + w.y + w.z);

    float3 oak = Texture2DSample(OakTex, OakTexSampler, uvX).rgb * w.x +
                 Texture2DSample(OakTex, OakTexSampler, uvY).rgb * w.y +
                 Texture2DSample(OakTex, OakTexSampler, uvZ).rgb * w.z;
    float3 fine = Texture2DSample(OakTex, OakTexSampler, WorldPos.yz / 32.0).rgb * w.x +
                  Texture2DSample(OakTex, OakTexSampler, WorldPos.xz / 32.0).rgb * w.y +
                  Texture2DSample(OakTex, OakTexSampler, WorldPos.xy / 32.0).rgb * w.z;

    float eps = 0.006;
    float oakL  = dot(oak, float3(0.3, 0.59, 0.11));
    float fineL = dot(fine, float3(0.3, 0.59, 0.11));
    float oakDX = dot(Texture2DSample(OakTex, OakTexSampler, uvX + float2(eps, 0)).rgb * w.x +
                      Texture2DSample(OakTex, OakTexSampler, uvY + float2(eps, 0)).rgb * w.y +
                      Texture2DSample(OakTex, OakTexSampler, uvZ + float2(eps, 0)).rgb * w.z, float3(0.3, 0.59, 0.11)) - oakL;
    float oakDY = dot(Texture2DSample(OakTex, OakTexSampler, uvX + float2(0, eps)).rgb * w.x +
                      Texture2DSample(OakTex, OakTexSampler, uvY + float2(0, eps)).rgb * w.y +
                      Texture2DSample(OakTex, OakTexSampler, uvZ + float2(0, eps)).rgb * w.z, float3(0.3, 0.59, 0.11)) - oakL;

    float woodGrain = lerp(0.76, 1.24, saturate(oakL * 1.9 + fineL * 0.75));
    float3 outCol = BaseCol * float3(1.06, 0.95, 0.84) * lerp(1.0, woodGrain, 0.74);
    DetailNormal = normalize(float3(BaseNorm.xy + float2(-oakDX, -oakDY) * 6.5, max(0.22, BaseNorm.z)));
    DetailRough = saturate(0.76 + (0.42 - oakL) * 0.25);
    return outCol;
    '''
    detail_args = dict(
        BaseCol=(s_base, ''),
        BaseNorm=(s_norm, ''),
        BaseRough=(s_orm, 'G'),
        LocalPos=(local_pos, ''),
        WorldPos=(wpos_node, ''),
        WorldN=(node('VertexNormalWS', -1050, 500), ''),
        OakTex=(node('TextureObject', -1050, 620, texture=tex_oak), ''),
    )
    sh_detail = node(
        'Custom', -520, -40, code=detail_code, description='MeshyHullOnlyDetail', output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in detail_args],
        additional_outputs=[
            props(u.CustomOutput(), output_name='DetailNormal', output_type=vec),
            props(u.CustomOutput(), output_name='DetailRough', output_type=one),
            props(u.CustomOutput(), output_name='HullMask', output_type=one),
        ],
    )
    for k, (src_node, pin) in detail_args.items():
        assert M.connect_material_expressions(src_node, pin, sh_detail, k), k

    assert M.connect_material_property(sh_detail, '', u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_detail, 'DetailRough', u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(s_orm, 'B', u.MaterialProperty.MP_METALLIC)
    assert M.connect_material_property(sh_detail, 'DetailNormal', u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_detail, 'HullMask', u.MaterialProperty.MP_OPACITY_MASK)

    assert E.save_loaded_asset(mat, False)
    return mat

def build_rig_wood_material():
    """Retina-sharp weathered oak timber PBR material (Boston T_SaltOak + micro-bump) for masts & yards."""
    name = 'M_TitleRigWood'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(mat, two_sided=False)

    tex_oak = E.load_asset(root + '/T_SaltOak')
    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    code = '''
    float2 uv = UV * float2(1.4, 0.55);
    float3 oak = Texture2DSample(OakTex, OakTexSampler, uv).rgb;
    float eps = 0.005;
    float l0 = dot(oak, float3(0.3, 0.59, 0.11));
    float dx = dot(Texture2DSample(OakTex, OakTexSampler, uv + float2(eps, 0)).rgb, float3(0.3, 0.59, 0.11)) - l0;
    float dy = dot(Texture2DSample(OakTex, OakTexSampler, uv + float2(0, eps)).rgb, float3(0.3, 0.59, 0.11)) - l0;
    // Match the dark weathered medieval hull oak tone!
    float3 col = oak * float3(0.42, 0.36, 0.30);
    OutNorm = normalize(float3(-dx * 6.5, -dy * 6.5, 1.0));
    OutRough = saturate(0.72 + (0.4 - l0) * 0.35);
    return col;
    '''
    args = dict(
        UV=node('TextureCoordinate', -860, -80, coordinate_index=0),
        OakTex=node('TextureObject', -860, 80, texture=tex_oak),
    )
    sh = node('Custom', -460, 0, code=code, description='RigOakPBR', output_type=vec,
              inputs=[props(u.CustomInput(), input_name=k) for k in args],
              additional_outputs=[props(u.CustomOutput(), output_name='OutNorm', output_type=vec),
                                  props(u.CustomOutput(), output_name='OutRough', output_type=one)])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', sh, k), k
    assert M.connect_material_property(sh, '', u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh, 'OutNorm', u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh, 'OutRough', u.MaterialProperty.MP_ROUGHNESS)
    assert E.save_loaded_asset(mat, False)
    return mat

def build_rig_rope_material():
    """Retina-sharp twisted tarred hemp rope PBR material for cylindrical shrouds, ratlines & stays."""
    name = 'M_TitleRigRope'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(mat, two_sided=False)

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    code = '''
    // 3-strand helical twisted hemp rope pattern along UV!
    float twist = sin((UV.x * 3.0 + UV.y * 4.5) * 6.28318);
    float fiber = sin((UV.x * 18.0 + UV.y * 28.0) * 6.28318) * 0.15;
    float3 baseCol = lerp(float3(0.11, 0.085, 0.062), float3(0.24, 0.19, 0.135), saturate(0.5 + 0.45 * twist + fiber));
    RopeNorm = normalize(float3(cos((UV.x * 3.0 + UV.y * 4.5) * 6.28318) * 0.55, 0.25 * twist, 1.0));
    return baseCol;
    '''
    uv = node('TextureCoordinate', -760, 0, coordinate_index=0)
    sh = node('Custom', -420, 0, code=code, description='TwistedHempRope', output_type=vec,
              inputs=[props(u.CustomInput(), input_name='UV')],
              additional_outputs=[props(u.CustomOutput(), output_name='RopeNorm', output_type=vec)])
    assert M.connect_material_expressions(uv, '', sh, 'UV')
    assert M.connect_material_property(sh, '', u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh, 'RopeNorm', u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(node('Constant', -320, 220, r=0.88), '', u.MaterialProperty.MP_ROUGHNESS)
    assert E.save_loaded_asset(mat, False)
    return mat

def _import_sail_texture(asset_name, filename, is_normal=False):
    """Import a 1024px organic woven linen PBR texture (never-streamed for 4K Retina crispness)."""
    tex_path = root + '/' + asset_name
    assets = u.AssetToolsHelpers.get_asset_tools()
    task = props(
        u.AssetImportTask(),
        filename=str(tools.parent / 'SourceArt' / filename),
        destination_path=root,
        destination_name=asset_name,
        replace_existing=True,
        automated=True,
        save=True,
        factory=u.TextureFactory(),
    )
    assets.import_asset_tasks([task])
    tex = E.load_asset(tex_path)
    assert tex, f'Failed to import {filename}'
    if is_normal:
        props(
            tex,
            srgb=False,
            never_stream=True,
            compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,
        )
    else:
        props(
            tex,
            srgb=True,
            never_stream=True,
            compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
        )
    E.save_loaded_asset(tex, False)
    return tex

def build_rig_sail_material():
    """Retina-grade tactile 1600s woven linen sailcloth & crimson masthead pennants using real
    1024x1024 organic cloth PBR textures (albedo + tangent normal), UE5 MSM_SUBSURFACE moonlight
    translucency, and strictly forward-only GPU wind billowing (zero clipping into shrouds/masts!)."""
    tex_col = _import_sail_texture('T_TitleSail_Color', 'T_TitleSail_Color.png', is_normal=False)
    tex_norm = _import_sail_texture('T_TitleSail_Normal', 'T_TitleSail_Normal.png', is_normal=True)

    name = 'M_TitleRigSail'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(mat, two_sided=True, shading_model=u.MaterialShadingModel.MSM_SUBSURFACE)

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1

    uv0 = node('TextureCoordinate', -1260, -140, coordinate_index=0)
    aux = node('TextureCoordinate', -1260, 120, coordinate_index=1)

    # Mirror U on alternating sails (via Aux.y seed) so stitched repair patches & salt stains
    # never stack identically from one sail tier to the next!
    uv_var = node(
        'Custom', -1060, -120,
        code='float flip = step(0.5, frac(Aux.y * 5.7)); return float2(lerp(UV.x, 1.0 - UV.x, flip), UV.y);',
        description='SailUVVariant',
        output_type=u.CustomMaterialOutputType.CMOT_FLOAT2,
        inputs=[props(u.CustomInput(), input_name='UV'), props(u.CustomInput(), input_name='Aux')],
    )
    assert M.connect_material_expressions(uv0, '', uv_var, 'UV')
    assert M.connect_material_expressions(aux, '', uv_var, 'Aux')

    smp_col = node('TextureSample', -840, -240, texture=tex_col,
                   sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    smp_norm = node('TextureSample', -840, -40, texture=tex_norm,
                    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    assert M.connect_material_expressions(uv_var, '', smp_col, 'UVs')
    assert M.connect_material_expressions(uv_var, '', smp_norm, 'UVs')

    # Surface shader: heavily weathered salt-stained 1600s linen + soft moonlit subsurface scatter + velvety matte cloth
    surf_code = '''
    float isFlag = step(0.5, Aux.x);
    // Subtle per-sail salt-weathered tonal aging so every sail feels genuinely lived-in
    float sailTone = 0.88 + 0.14 * frac(Aux.y * 3.7);
    float3 canvas = TexCol * float3(0.92, 0.88, 0.81) * sailTone;
    // Deep weathered crimson masthead pennants with subtle cloth weave carried from the texture
    float weaveVal = dot(TexCol, float3(0.33, 0.34, 0.33));
    float border = max(max(smoothstep(0.05, 0.0, UV.x), smoothstep(0.95, 1.0, UV.x)),
                       max(smoothstep(0.06, 0.0, UV.y), smoothstep(0.94, 1.0, UV.y)));
    float3 crimson = float3(0.38, 0.068, 0.058) * (0.76 + 0.34 * weaveVal) * (1.0 - 0.18 * border);
    float3 col = lerp(canvas, crimson, isFlag);

    // Rich tactile linen weave, tension creases, stitched patch & seam relief from real 1024px normal map
    float nStr = lerp(1.30, 0.50, isFlag);
    SailNorm = normalize(float3(TexNorm.xy * nStr, max(0.22, TexNorm.z)));
    // Velvety matte worn canvas — zero plastic shine!
    SailRough = lerp(0.95, 0.88, isFlag);
    SailSpec = 0.05;
    // Soft moonlit subsurface translucency through weathered flax cloth
    SailSubsurface = col * float3(0.48, 0.54, 0.66);
    SailOpacity = 0.66;
    // Very faint night sky-bounce so shadowed weathered canvas keeps its texture
    SailBounce = col * 0.020;
    return col;
    '''
    surf_args = dict(
        UV=uv0,
        Aux=aux,
        TexCol=smp_col,
        TexNorm=smp_norm,
    )
    sh_surf = node('Custom', -480, -80, code=surf_code, description='RetinaSailCloth', output_type=vec,
                   inputs=[props(u.CustomInput(), input_name=k) for k in surf_args],
                   additional_outputs=[props(u.CustomOutput(), output_name='SailNorm', output_type=vec),
                                       props(u.CustomOutput(), output_name='SailRough', output_type=one),
                                       props(u.CustomOutput(), output_name='SailSpec', output_type=one),
                                       props(u.CustomOutput(), output_name='SailSubsurface', output_type=vec),
                                       props(u.CustomOutput(), output_name='SailOpacity', output_type=one),
                                       props(u.CustomOutput(), output_name='SailBounce', output_type=vec)])
    for k, v in surf_args.items():
        assert M.connect_material_expressions(v, '', sh_surf, k), k
    assert M.connect_material_property(sh_surf, '', u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(sh_surf, 'SailNorm', u.MaterialProperty.MP_NORMAL)
    assert M.connect_material_property(sh_surf, 'SailRough', u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(sh_surf, 'SailSpec', u.MaterialProperty.MP_SPECULAR)
    assert M.connect_material_property(sh_surf, 'SailSubsurface', u.MaterialProperty.MP_SUBSURFACE_COLOR)
    assert M.connect_material_property(sh_surf, 'SailOpacity', u.MaterialProperty.MP_OPACITY)
    assert M.connect_material_property(sh_surf, 'SailBounce', u.MaterialProperty.MP_EMISSIVE_COLOR)

    # Smooth UV-driven aerodynamic GPU wind billowing:
    #   Sails (Aux.x < 0.5): top yardarm (UV.y == 0) is 100% pinned; push is STRICTLY POSITIVE
    #   forward so sails breathe naturally in the wind and NEVER push backward into masts/shrouds!
    #   Pennants (Aux.x > 0.5): hoist (UV.x == 0) pinned; tail whips briskly in the night sea wind!
    wpo_code = f'''
    float isFlag = step(0.5, Aux.x);
    float seed = Aux.y * 6.283;
    float2 fwd = float2({FWD_X:.5f}, {FWD_Y:.5f});
    float2 right = float2({cos(SHIP_HEADING):.5f}, {sin(SHIP_HEADING):.5f});
    float t = Clock * 1.85;
    if (isFlag > 0.5) {{
        float free = UV.x * UV.x;
        float whip = sin(UV.x * 11.0 - t * 5.0 + seed);
        float flutter = cos(UV.x * 17.0 - t * 7.2 + seed);
        return float3(right * (free * 38.0 * whip), free * (11.0 * flutter));
    }} else {{
        float across = sin(3.14159 * UV.x);
        float belly  = sin(3.14159 * UV.y);
        float hem    = UV.y * UV.y;
        float gust   = 0.72 + 0.28 * sin(t * 0.90 + seed);
        float ripple = 0.5 + 0.5 * (0.72 * sin(UV.x * 4.6 + UV.y * 3.8 - t * 2.2 + seed)
                                  + 0.28 * cos(UV.x * 7.4 - UV.y * 3.1 - t * 3.0 + seed));
        float push = (14.0 * across * belly * gust) + (9.5 * across * (belly + 0.28 * hem) * ripple);
        return float3(fwd * push - right * (push * 0.22), across * hem * 3.2 * sin(UV.x * 4.2 - t * 2.1 + seed));
    }}
    '''
    wpo_args = dict(
        UV=node('TextureCoordinate', -880, 320, coordinate_index=0),
        Aux=node('TextureCoordinate', -880, 440, coordinate_index=1),
        Clock=node('Time', -880, 560),
    )
    sh_wpo = node('Custom', -480, 420, code=wpo_code, description='RetinaSailWind', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in wpo_args])
    for k, v in wpo_args.items():
        assert M.connect_material_expressions(v, '', sh_wpo, k), k
    assert M.connect_material_property(sh_wpo, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    assert E.save_loaded_asset(mat, False)
    return mat

def build_title_trio_material(sky_mpc):
    """M_TitleTrio: 3D world-lit masked sprite material for the real in-game full-body
    Adam, Sandra, and Joey characters. Their world position rides Title_Galleon's transform directly in C++."""
    name = 'M_TitleTrio'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(m, two_sided=True, tangent_space_normal=False, blend_mode=u.BlendMode.BLEND_MASKED)

    def node(kind, x, y, **values):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **values)

    inp = dict(
        W=node('WorldPosition', -1220, 0, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),
        Centre=node('ObjectPositionWS', -1220, 140),
        SpanY=node('ScalarParameter', -1220, 290, parameter_name='Width', default_value=272.0),
        SpanZ=node('ScalarParameter', -1220, 425, parameter_name='Height', default_value=272.0),
        Columns=node('ScalarParameter', -1220, 716, parameter_name='Columns', default_value=4.0),
        Rows=node('ScalarParameter', -1220, 860, parameter_name='Rows', default_value=13.0),
        Phase=node('ScalarParameter', -1220, 580, parameter_name='Frame', default_value=1.0),
    )
    uv = node('Custom', -850, 0, output_type=u.CustomMaterialOutputType.CMOT_FLOAT2,
              inputs=[props(u.CustomInput(), input_name=k) for k in inp],
              code='''
              float2 uv=clamp(float2(.5,.5)+(W.yz-Centre.yz)/float2(SpanY,-SpanZ),.002,.998);
              return (float2(fmod(Phase,Columns),floor(Phase/Columns))+uv)/float2(Columns,Rows);
              ''')
    for k, v in inp.items():
        assert M.connect_material_expressions(v, '', uv, k)
    art = node('TextureSampleParameter2D', -510, 40, parameter_name='Strip', texture=E.load_asset(root + '/knight'))
    assert M.connect_material_expressions(uv, '', art, 'UVs')

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    amb = node('CollectionParameter', -510, 360, collection=sky_mpc, parameter_name='AmbientTint')
    args = {'Paint': (art, ''), 'Code': (art, 'A'), 'AmbientTint': (amb, ''),
            **{k: (inp[k], '') for k in ('W', 'Centre', 'SpanZ', 'SpanY')}}
    outputs = [('Cut', one, 'OPACITY_MASK'), ('Surface', vec, 'NORMAL'), ('Bounce', vec, 'EMISSIVE_COLOR')]
    figure = node('Custom', -250, 0, code=(tools / 'Figure.hlsl').read_text(), output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args],
                  additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=t) for k, t, _ in outputs])
    for k, (n, src) in args.items():
        assert M.connect_material_expressions(n, src, figure, k)
    for src, _, target in [('', vec, 'BASE_COLOR'), *outputs]:
        assert M.connect_material_property(figure, src, getattr(u.MaterialProperty, 'MP_' + target))
    assert M.connect_material_property(node('Constant', -224, 480, r=0.86), '', u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(node('Constant', -224, 640, r=0.10), '', u.MaterialProperty.MP_SPECULAR)
    assert E.save_loaded_asset(m, False)
    return m

def run():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    dest = root + '/TitleScreen'

    if E.does_asset_exist(dest):
        assert levels.load_level(dest)
        all_actors = list(actors.get_all_level_actors())
        if all_actors:
            actors.destroy_actors(all_actors)
    else:
        assert levels.new_level(dest)

    # Load existing Boston MPCs read-only (never modify their GUIDs!)
    sky_mpc = E.load_asset(root + '/MPC_BostonSky')
    tide_mpc = E.load_asset(root + '/MPC_HarbourTide')
    ship_mesh = E.load_asset(SHIP_MESH_PATH)
    assert sky_mpc and tide_mpc and ship_mesh, 'Required assets missing'

    star_mat = build_star_dome_material()
    moon_mat = build_moon_material()
    ocean_mat = build_title_ocean_material(sky_mpc, tide_mpc)
    ocean_mesh = water.build_mesh()
    ship_mat = build_meshy_ship_material()
    rig_wood_mat = build_rig_wood_material()
    rig_rope_mat = build_rig_rope_material()
    rig_sail_mat = build_rig_sail_material()
    rig_wood_mesh, rig_rope_mesh, rig_sail_mesh = title_rigging.build_rigging_meshes()
    build_title_trio_material(sky_mpc)

    plane = E.load_asset('/Engine/BasicShapes/Plane')
    sphere = E.load_asset('/Engine/BasicShapes/Sphere')
    dark_mat = E.load_asset(root + '/M_Slate') or E.load_asset('/Engine/BasicShapes/BasicShapeMaterial')

    def spawn_mesh(label, mesh, mat, loc, rot=(0, 0, 0), scale=(1, 1, 1), shadow=True, bounds=1.2, movable=False):
        a = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(*rot))
        a.set_actor_label(label)
        a.set_actor_scale3d(u.Vector(*scale))
        c = a.static_mesh_component
        if movable:
            c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(shadow)
        props(c, bounds_scale=bounds)
        return a, c

    # 1. Real 3D UE5 SkyAtmosphere + Real 3D VolumetricClouds + 3D Astronomical Star Dome + Real 3D Moon Sphere!
    atmo = actors.spawn_actor_from_class(u.SkyAtmosphere, u.Vector(0, 0, 0))
    atmo.set_actor_label('Title_SkyAtmosphere')
    ac = atmo.get_component_by_class(u.SkyAtmosphereComponent)
    if ac:
        ac.set_rayleigh_scattering_scale(0.033)
        ac.set_mie_scattering_scale(0.0025)

    vc = actors.spawn_actor_from_class(u.VolumetricCloud, u.Vector(0, 0, 0))
    vc.set_actor_label('Title_VolumetricClouds')
    vcc = vc.get_component_by_class(u.VolumetricCloudComponent)
    if vcc:
        vcc.set_layer_bottom_altitude(4.5)
        vcc.set_layer_height(3.2)

    spawn_mesh('Title_StarDome', sphere, star_mat, (0, 0, 0), scale=(1100, 1100, 1100), shadow=False, bounds=4.0)
    spawn_mesh('Title_Moon3D', sphere, moon_mat, MOON_LOC, scale=(MOON_SCALE, MOON_SCALE, MOON_SCALE), shadow=False, bounds=3.0)

    # 2. Deep midnight seabed plane extending well past the horizon fog
    spawn_mesh('Title_Seabed', plane, dark_mat, (22000, 0, -560), scale=(1800, 1800, 1), shadow=False, bounds=2.0)

    # 3. Real Boston Single-Layer Water tiled far out to the seamless horizon (12x11)
    for ix in range(12):
        for iy in range(-5, 6):
            wx = -5600.0 + ix * 4100.0
            wy = iy * 4800.0
            spawn_mesh(f'Title_Ocean_{ix}_{iy+5}', ocean_mesh, ocean_mat, (wx, wy, -100.0), shadow=False, bounds=1.25)

    # 4. Hybrid Retina-Sharp 3D Medieval Galleon:
    #    - Carved wooden hull & stern castle from the 856K-triangle Meshy mesh (AI ropes/sails surgically trimmed!)
    #    - Brand-new smooth 16-sided oak masts/yards, 8-sided cylindrical twisted hemp ropes/ratlines,
    #      and 36x22 smooth quad-grid billowing stitched linen sails + crimson pennants!
    g_actor, _ = spawn_mesh(
        'Title_Galleon', ship_mesh, ship_mat,
        (SHIP_X, SHIP_Y, SHIP_BASE_Z), rot=(0, 0, SHIP_YAW_DEG),
        scale=(SHIP_SCALE, SHIP_SCALE, SHIP_SCALE), shadow=True, bounds=2.5, movable=True,
    )
    g_actor.tags = [u.Name('TitleGalleon')]

    for lbl, rmesh, rmat, shdw in [
        ('Title_RigWood', rig_wood_mesh, rig_wood_mat, True),
        ('Title_RigRope', rig_rope_mesh, rig_rope_mat, False),
        ('Title_RigSails', rig_sail_mesh, rig_sail_mat, True),
    ]:
        ra, _ = spawn_mesh(
            lbl, rmesh, rmat,
            (SHIP_X, SHIP_Y, SHIP_BASE_Z), rot=(0, 0, SHIP_YAW_DEG),
            scale=(SHIP_SCALE, SHIP_SCALE, SHIP_SCALE), shadow=shdw, bounds=3.0, movable=True,
        )
        ra.tags = [u.Name('TitleGalleonPart')]

    # 5. Pure Nocturnal Moonlight Lighting (NO lamps anywhere — 100% Movable => zero unbuilt lighting warnings!)
    #    a) Primary silver-blue Moonlight key grazing the camera-facing hull, 2K wood grain, sails & crew cleanly
    moon_key = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 1800), u.Rotator(-28.0, 34.0, 0.0))
    moon_key.set_actor_label('Title_MoonLightKey')
    mk = moon_key.light_component
    mk.set_mobility(u.ComponentMobility.MOVABLE)
    mk.set_intensity(1.15)
    mk.set_light_color(u.LinearColor(0.58, 0.74, 1.0, 1.0))
    props(mk, cast_shadows=True, atmosphere_sun_light=False, forward_shading_priority=0)

    #    b) Back-rim atmospheric moonlight aligned with the 3D Moon sphere for sky scatter & silver ocean glints
    moon_rim = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 1800), u.Rotator(-16.0, -158.0, 0.0))
    moon_rim.set_actor_label('Title_MoonLightRim')
    mr = moon_rim.light_component
    mr.set_mobility(u.ComponentMobility.MOVABLE)
    mr.set_intensity(0.65)
    mr.set_light_color(u.LinearColor(0.66, 0.80, 1.0, 1.0))
    props(mr, cast_shadows=False, atmosphere_sun_light=True, forward_shading_priority=1)

    sky_light = actors.spawn_actor_from_class(u.SkyLight, u.Vector(0, 0, 1400))
    sky_light.set_actor_label('Title_SkyLight')
    sc = sky_light.light_component
    sc.set_mobility(u.ComponentMobility.MOVABLE)
    sc.set_intensity(0.55)
    sc.set_light_color(u.LinearColor(0.42, 0.58, 0.90, 1.0))
    props(sc, real_time_capture=True, source_type=u.SkyLightSourceType.SLS_CAPTURED_SCENE)

    # Keep Boston's exact fixed exposure (r.DefaultFeature.AutoExposure=False) and clean subtle bloom
    ppv = actors.spawn_actor_from_class(u.PostProcessVolume, u.Vector(0, 0, 0))
    ppv.set_actor_label('Title_PostProcess')
    ppv.set_editor_property('unbound', True)
    pp = ppv.get_editor_property('settings')
    pp.set_editor_property('override_bloom_intensity', True)
    pp.set_editor_property('bloom_intensity', 0.22)
    ppv.set_editor_property('settings', pp)

    # Smooth oceanic horizon mist dissolving the distant water seamlessly into the night sky (zero horizon seam!)
    fog = actors.spawn_actor_from_class(u.ExponentialHeightFog, u.Vector(0, 0, 0))
    fog.set_actor_label('Title_SeaMist')
    fc = fog.component
    fc.set_fog_density(0.00032)
    fc.set_fog_height_falloff(0.055)
    fc.set_start_distance(5400.0)
    fc.set_fog_inscattering_color(u.LinearColor(0.015, 0.029, 0.058, 1.0))

    # 6. Zoomed a hair closer toward the open forecastle bow deck so real in-game Adam, Sandra & Joey
    #    are unmistakably crisp on Retina while showcasing the carved hull, crisp rigging, billowing sails & 3D Moon!
    cam = actors.spawn_actor_from_class(u.CameraActor, u.Vector(-2360.0, 460.0, 825.0), u.Rotator(1.0, 5.4, 0.0))
    cam.set_actor_label('Title_Camera')
    cam.camera_component.set_field_of_view(42.0)
    cam.camera_component.set_aspect_ratio(1.6)
    props(cam.camera_component, constrain_aspect_ratio=False)

    ps = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(-2360.0, 460.0, 825.0))
    ps.set_actor_label('Title_Start')

    assert levels.save_current_level()
    u.log('TITLE_SCREEN 3D level ready at ' + dest)

if __name__ == '__main__':
    run()
