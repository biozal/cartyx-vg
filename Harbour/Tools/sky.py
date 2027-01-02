"""Author dynamic sky MPC, tall sky dome backdrop, and 3D GPU weather volume for BostonChapter."""
from pathlib import Path
import random
import unreal as u
from dock import root, props, E, M
from boston_mesh import Wharf, SKY

TOOLS = Path(__file__).parent

# Defaults match the classic Boston blue-hour twilight so chapter startup stays faithful.
SCALAR_DEFAULTS = [
    ('TimeOfDay', 19.65),
    ('CloudCover', 0.48),
    ('CloudDarkness', 0.16),
    ('RainAmount', 0.0),
    ('RainSpeed', 0.72),
    ('SnowAmount', 0.0),
    ('WindStrength', 0.35),
    ('LampFactor', 1.0),
    ('StarVisibility', 0.36),
    ('SunVisibility', 0.0),
    ('MoonVisibility', 0.28),
    ('WeatherOriginY', 0.0),
    ('Indoors', 0.0),
    ('CameraYaw', 0.0),
]

VECTOR_DEFAULTS = [
    ('ZenithColor', (0.008, 0.018, 0.068, 1.0)),
    ('MidSkyColor', (0.036, 0.082, 0.184, 1.0)),
    ('HorizonColor', (0.148, 0.204, 0.305, 1.0)),
    ('SunGlowColor', (0.285, 0.175, 0.075, 0.85)),
    ('SunDir', (0.94, 0.30, -0.14, 0.0)),
    ('MoonDir', (0.96, -0.22, 0.15, 0.0)),
    ('CloudLitColor', (0.235, 0.275, 0.365, 1.0)),
    ('CloudShadowColor', (0.034, 0.054, 0.108, 1.0)),
    ('AmbientTint', (0.038, 0.052, 0.082, 1.0)),
    ('FogTint', (0.043, 0.057, 0.135, 1.0)),
]


def sky_state():
    """Create or refresh /Game/Study/MPC_BostonSky with all sky & weather parameters."""
    name = 'MPC_BostonSky'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mpc = E.load_asset(path)
    else:
        mpc = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.MaterialParameterCollection, u.MaterialParameterCollectionFactoryNew()
        )
    scalars = [
        props(u.CollectionScalarParameter(), parameter_name=k, default_value=float(v))
        for k, v in SCALAR_DEFAULTS
    ]
    vectors = [
        props(u.CollectionVectorParameter(), parameter_name=k, default_value=u.LinearColor(*rgba))
        for k, rgba in VECTOR_DEFAULTS
    ]
    props(mpc, scalar_parameters=scalars, vector_parameters=vectors)
    assert E.save_loaded_asset(mpc, False)
    return mpc


def bind_mpc(mat, node, state, specs, x=-1380, y=900, dy=115):
    """Create MaterialExpressionCollectionParameter nodes for (input_name, param_name) pairs."""
    out = {}
    for i, (inp, pname) in enumerate(specs):
        out[inp] = node('CollectionParameter', x, y + i * dy, collection=state, parameter_name=pname)
    return out


def sky_dome_material(state):
    """Build /Game/Study/M_ChapterSkyDome: 360-degree Title-Screen 3D sky & starfield dome."""
    name = 'M_ChapterSkyDome'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    props(m, two_sided=True, shading_model=u.MaterialShadingModel.MSM_UNLIT)
    if hasattr(m, 'b_is_sky'):
        m.set_editor_property('b_is_sky', True)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    args = dict(
        Pos=node('WorldPosition', -1100, -140),
        Viewer=node('CameraPositionWS', -1100, 0),
        Clock=node('Time', -1100, 140),
    )
    args.update(bind_mpc(m, node, state, [
        ('TimeOfDay', 'TimeOfDay'),
        ('CloudCover', 'CloudCover'),
        ('CloudDark', 'CloudDarkness'),
        ('RainAmt', 'RainAmount'),
        ('SnowAmt', 'SnowAmount'),
        ('WindAmt', 'WindStrength'),
        ('StarVis', 'StarVisibility'),
        ('SunVis', 'SunVisibility'),
        ('MoonVis', 'MoonVisibility'),
        ('ZenithCol', 'ZenithColor'),
        ('MidCol', 'MidSkyColor'),
        ('HorizonCol', 'HorizonColor'),
        ('SunGlowCol', 'SunGlowColor'),
        ('SunDir', 'SunDir'),
        ('MoonDir', 'MoonDir'),
        ('CloudLit', 'CloudLitColor'),
        ('CloudShad', 'CloudShadowColor'),
        ('FogTint', 'FogTint'),
    ], x=-1380, y=280, dy=95))

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    custom = node(
        'Custom', -520, 0,
        code=(TOOLS / 'ChapterSkyDome.hlsl').read_text(),
        description='ChapterSkyDome3D',
        output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in args],
    )
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m


def sun_material(state):
    """Build /Game/Study/M_ChapterSun: real 3D solar sphere with animated granulation & corona."""
    name = 'M_ChapterSun'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    props(m, two_sided=False, shading_model=u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    code = '''
    float3 n = normalize(WorldN);
    float3 v = normalize(Eye - Pos);
    float ndv = saturate(dot(n, v));

    struct Solar {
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
            [unroll] for (int k = 0; k < 4; k++) { s += a * noise(p); p *= 2.15; a *= 0.5; }
            return s;
        }
    };
    Solar Sol;
    float t = Clock * 0.16;
    float gran = Sol.fbm(n * 6.5 + float3(t, -t * 0.7, t * 0.4));
    float fine = Sol.fbm(n * 15.0 + float3(-t * 1.1, t * 0.8, 0.0));
    float cells = 0.82 + 0.24 * gran + 0.12 * fine;

    // Hot white-gold core transitioning cleanly to warm amber/crimson limb at low sun
    float3 warmLimb = normalize(SunGlowCol.rgb + float3(0.05, 0.02, 0.0)) * 1.45;
    float3 hotCore = lerp(warmLimb, float3(1.0, 0.97, 0.86), 0.72);
    float limbCurve = pow(ndv, 0.48);
    float3 photosphere = lerp(warmLimb * 0.95, hotCore * 2.45, limbCurve) * cells;

    // Subtle soft corona edge shimmer
    float corona = pow(1.0 - ndv, 2.2) * 0.55;
    float vis = saturate(SunVis * 1.25);
    return (photosphere + warmLimb * corona) * vis * 1.85;
    '''
    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    args = dict(
        Pos=node('WorldPosition', -900, -140),
        Eye=node('CameraPositionWS', -900, 0),
        WorldN=node('VertexNormalWS', -900, 140),
        Clock=node('Time', -900, 280),
    )
    args.update(bind_mpc(m, node, state, [
        ('SunGlowCol', 'SunGlowColor'),
        ('SunVis', 'SunVisibility'),
    ], x=-1180, y=380, dy=110))
    custom = node('Custom', -420, 0, code=code, description='ChapterSun3D', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m


def moon_material(state):
    """Build /Game/Study/M_ChapterMoon: Title-Screen 3D lunar surface with procedural maria & craters."""
    name = 'M_ChapterMoon'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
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

    float3 sunPhase = normalize(float3(-0.88, 0.34, 0.32));
    float ndl = saturate(dot(n, sunPhase));
    float lit = 0.22 + 0.78 * pow(ndl, 0.55);
    float ndv = saturate(dot(n, v));
    float limb = smoothstep(0.0, 0.42, ndv);

    return albedo * lit * (0.55 + 0.45 * limb) * 1.48 * saturate(MoonVis * 1.35);
    '''
    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    args = dict(
        Pos=node('WorldPosition', -850, -120),
        Eye=node('CameraPositionWS', -850, 20),
        WorldN=node('VertexNormalWS', -850, 160),
    )
    args.update(bind_mpc(m, node, state, [('MoonVis', 'MoonVisibility')], x=-1120, y=300, dy=100))
    custom = node('Custom', -420, 0, code=code, description='ChapterMoon3D', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m


def sky_mesh():
    """Tall backdrop panel at X=9200 (past ExponentialHeightFog cutoff) so fog never washes out the sky."""
    m = Wharf(105)
    m.panel(9200, 0, -210, 18500, 6800, SKY)
    return m.build('SM_ChapterSky')


def sky_material(state):
    """Build /Game/Study/M_ChapterSky using ChapterSky.hlsl and MPC_BostonSky."""
    name = 'M_ChapterSky'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    props(m, two_sided=True, shading_model=u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    args = dict(
        Pos=node('WorldPosition', -1100, -140),
        Viewer=node('CameraPositionWS', -1100, 0),
        Clock=node('Time', -1100, 140),
    )
    args.update(bind_mpc(m, node, state, [
        ('TimeOfDay', 'TimeOfDay'),
        ('CloudCover', 'CloudCover'),
        ('CloudDark', 'CloudDarkness'),
        ('RainAmt', 'RainAmount'),
        ('SnowAmt', 'SnowAmount'),
        ('WindAmt', 'WindStrength'),
        ('LampAmt', 'LampFactor'),
        ('StarVis', 'StarVisibility'),
        ('SunVis', 'SunVisibility'),
        ('MoonVis', 'MoonVisibility'),
        ('ZenithCol', 'ZenithColor'),
        ('MidCol', 'MidSkyColor'),
        ('HorizonCol', 'HorizonColor'),
        ('SunGlowCol', 'SunGlowColor'),
        ('SunDir', 'SunDir'),
        ('MoonDir', 'MoonDir'),
        ('CloudLit', 'CloudLitColor'),
        ('CloudShad', 'CloudShadowColor'),
        ('FogTint', 'FogTint'),
    ], x=-1380, y=280, dy=95))

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    custom = node(
        'Custom', -520, 0,
        code=(TOOLS / 'ChapterSky.hlsl').read_text(),
        description='ChapterSky',
        output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in args],
    )
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m


def weather_mesh(drop_count=6200, ring_count=1500, splash_count=500):
    """Build /Game/Study/SM_ChapterWeather: 4-layer GPU weather volume.
    UV2.x encodes kind + seedC*0.99:
      kind 0: 3D micro-raindrops (speed-scaled beads/teardrops) / fluttering snowflakes
      kind 1: flat horizontal 3D ground & water expanding raindrop ripple rings
      kind 2: subtle atmospheric wind-gust rain-mist veils (no stripe artifacts)
      kind 3: delicate tiny upward micro-splash droplets on heavy rain impacts
    """
    rng = random.Random(177504)
    pts, tri, uv0, uv1, uv2 = [], [], [], [], []

    def add_quad(px, py, pz, sa, sb, kind_code, norm_y):
        base = len(pts)
        for qy, qz in ((-1.0, -1.0), (1.0, -1.0), (1.0, 1.0), (-1.0, 1.0)):
            pts.append(u.Vector(px, py + 0.5 * qy, pz + 0.5 * qz))
            uv0.append(u.Vector2D(qy, qz))
            uv1.append(u.Vector2D(sa, sb))
            uv2.append(u.Vector2D(kind_code, norm_y))
        tri.append(u.IntVector(base, base + 1, base + 2))
        tri.append(u.IntVector(base, base + 2, base + 3))

    # Layer 0: 3D rain micro-droplets & snowflakes across foreground, wharf, harbour, and street.
    for i in range(drop_count):
        u_x = (i + rng.random()) / drop_count
        px = -1850.0 + (u_x ** 1.28) * 4450.0
        norm_y = rng.random()
        py = (norm_y - 0.5) * 4400.0
        pz = rng.random() * 1750.0
        sa = rng.random()
        sb = rng.random()
        sc = (i + 0.5) / drop_count
        add_quad(px, py, pz, sa, sb, sc * 0.99, norm_y)

    # Layer 1: Flat horizontal 3D expanding ripple rings on pier planks, cobblestones & harbour water.
    for i in range(ring_count):
        u_x = (i + rng.random()) / ring_count
        if i % 10 < 6:
            px = -550.0 + rng.random() * 1270.0  # covers pier (-210..210) AND full King Street (-550..720)
        else:
            px = -1050.0 + (u_x ** 1.12) * 3550.0  # harbour water surface
        norm_y = rng.random()
        py = (norm_y - 0.5) * 4200.0
        sa = rng.random()
        sb = rng.random()
        sc = (i + 0.5) / ring_count
        add_quad(px, py, 1.5, sa, sb, 1.0 + sc * 0.99, norm_y)

    # Layer 2: 5 soft depth-layered wind-driven harbour mist/spray veils.
    curtain_xs = (-240.0, 520.0, 1450.0, 2550.0, 3850.0)
    for idx, cx in enumerate(curtain_xs):
        add_quad(cx, 0.0, 740.0, idx / float(len(curtain_xs)), rng.random(), 2.0 + idx * 0.16, 0.5)

    # Layer 3: Delicate micro-splash bounce droplets right on impact points.
    for i in range(splash_count):
        if i % 10 < 7:
            px = -550.0 + rng.random() * 1270.0
        else:
            px = -950.0 + rng.random() * 3100.0
        norm_y = rng.random()
        py = (norm_y - 0.5) * 4200.0
        sa = rng.random()
        sb = rng.random()
        sc = (i + 0.5) / splash_count
        add_quad(px, py, 1.5, sa, sb, 3.0 + sc * 0.99, norm_y)

    v = Wharf(1775)
    v.pts = pts
    v.tri = tri
    v.uv = uv0
    v.dims = uv1
    v.info = uv2
    v.normals = [u.Vector(-1.0, 0.0, 0.0)] * len(pts)
    return v.build('SM_ChapterWeather')


def weather_material(state):
    """Build /Game/Study/M_ChapterWeather: unlit translucent 3D rain & snow shader."""
    name = 'M_ChapterWeather'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    props(
        m,
        two_sided=True,
        shading_model=u.MaterialShadingModel.MSM_UNLIT,
        blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
    )

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1

    uv0 = node('TextureCoordinate', -1350, -360, coordinate_index=0)
    uv1 = node('TextureCoordinate', -1350, -240, coordinate_index=1)
    uv2 = node('TextureCoordinate', -1350, -120, coordinate_index=2)
    pos_raw = node(
        'WorldPosition', -1350, 0,
        world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS,
    )
    pos_w = node('WorldPosition', -1350, 120)
    viewer = node('CameraPositionWS', -1350, 240)
    clock = node('Time', -1350, 360)

    mpc_nodes = bind_mpc(m, node, state, [
        ('RainAmt', 'RainAmount'),
        ('RainSpd', 'RainSpeed'),
        ('SnowAmt', 'SnowAmount'),
        ('WindAmt', 'WindStrength'),
        ('OriginY', 'WeatherOriginY'),
        ('Indoors', 'Indoors'),
        ('LampAmt', 'LampFactor'),
        ('HorizonCol', 'HorizonColor'),
        ('CloudLit', 'CloudLitColor'),
    ], x=-1350, y=500, dy=95)

    wpo_args = dict(
        Pos=pos_raw,
        Viewer=viewer,
        Clock=clock,
        QuadUV=uv0,
        SeedAB=uv1,
        SeedCL=uv2,
        RainAmt=mpc_nodes['RainAmt'],
        RainSpd=mpc_nodes['RainSpd'],
        SnowAmt=mpc_nodes['SnowAmt'],
        WindAmt=mpc_nodes['WindAmt'],
        OriginY=mpc_nodes['OriginY'],
        Indoors=mpc_nodes['Indoors'],
    )
    wpo = node(
        'Custom', -640, -180,
        code=(TOOLS / 'WeatherWPO.hlsl').read_text(),
        description='WeatherWPO',
        output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in wpo_args],
    )
    for k, v in wpo_args.items():
        assert M.connect_material_expressions(v, '', wpo, k), k
    assert M.connect_material_property(wpo, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    col_args = dict(
        Pos=pos_w,
        Viewer=viewer,
        Clock=clock,
        QuadUV=uv0,
        SeedAB=uv1,
        SeedCL=uv2,
        RainAmt=mpc_nodes['RainAmt'],
        RainSpd=mpc_nodes['RainSpd'],
        SnowAmt=mpc_nodes['SnowAmt'],
        Indoors=mpc_nodes['Indoors'],
        LampAmt=mpc_nodes['LampAmt'],
        HorizonCol=mpc_nodes['HorizonCol'],
        CloudLit=mpc_nodes['CloudLit'],
    )
    col = node(
        'Custom', -640, 260,
        code=(TOOLS / 'WeatherColor.hlsl').read_text(),
        description='WeatherColor',
        output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in col_args],
        additional_outputs=[props(u.CustomOutput(), output_name='Veil', output_type=one)],
    )
    for k, v in col_args.items():
        assert M.connect_material_expressions(v, '', col, k), k
    assert M.connect_material_property(col, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert M.connect_material_property(col, 'Veil', u.MaterialProperty.MP_OPACITY)
    assert E.save_loaded_asset(m, False)
    return m


def chapter_deck_material(state):
    """Build /Game/Study/M_ChapterDeck from Timber.hlsl with dynamic sky, rain, and snow."""
    name = 'M_ChapterDeck'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    grain = E.load_asset(root + '/T_SaltOak')
    assert grain

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    inputs = {
        k: node('TextureCoordinate', -1040, 140 * i, coordinate_index=i)
        for i, k in enumerate(['BoardUV', 'Dimensions', 'Finish'])
    }
    inputs['Grain'] = node('TextureObject', -1040, -260, texture=grain)
    inputs['Pos'] = node('WorldPosition', -1040, 440)
    inputs['Clock'] = node('Time', -1040, 560)
    inputs['SurfNorm'] = node('VertexNormalWS', -1040, 680)
    inputs.update(bind_mpc(mat, node, state, [
        ('AmbientTint', 'AmbientTint'),
        ('HorizonCol', 'HorizonColor'),
        ('RainAmt', 'RainAmount'),
        ('SnowAmt', 'SnowAmount'),
    ], x=-1360, y=500, dy=110))

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    outputs = [('Relief', vec, 'NORMAL'), ('Rough', one, 'ROUGHNESS'), ('Metal', one, 'METALLIC'), ('Bounce', vec, 'EMISSIVE_COLOR')]
    code = node(
        'Custom', -500, 0,
        code=(TOOLS / 'Timber.hlsl').read_text(),
        description='Chapter oak & weather',
        inputs=[props(u.CustomInput(), input_name=k) for k in inputs],
        output_type=vec,
        additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=v) for k, v, _ in outputs],
    )
    for k, v in inputs.items():
        assert M.connect_material_expressions(v, '', code, k), k
    for k, _, slot in [('', vec, 'BASE_COLOR')] + outputs:
        assert M.connect_material_property(code, k, getattr(u.MaterialProperty, 'MP_' + slot)), slot
    assert E.save_loaded_asset(mat, False)
    return mat


def chapter_water_material(state, near_x=-228.0):
    """Build /Game/Study/M_ChapterWater from Surface.hlsl with dynamic sky tint & rain ripples."""
    import harbour_fish
    from quay_layout import NEAR_LAMPS_Y

    tide_state = harbour_fish.sea_state()
    name = 'M_ChapterWater'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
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
    shared = dict(Pos=loc, Clock=time, **harbour_fish.controls(mat, tide_state))

    front_post_x = near_x + 26.0
    near_lamp_x = near_x + 36.0
    pier_prefix = f'float FrontPostX={front_post_x:.1f},NearEdgeX={near_x:.1f},NearLampX={near_lamp_x:.1f};\n'

    def shader(file, y, inputs, outputs):
        prefix = pier_prefix if file == 'Surface.hlsl' else ''
        src = (TOOLS / 'Swell.hlsl').read_text() + '\n' + prefix + (TOOLS / file).read_text()
        sh = node(
            'Custom', -720, y, description=file, code=src, output_type=vec,
            inputs=[props(u.CustomInput(), input_name=k) for k in inputs],
            additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=v) for k, v in outputs],
        )
        for k, out in inputs.items():
            assert M.connect_material_expressions(out, '', sh, k), k
        return sh

    def connect(s, output, prop):
        assert M.connect_material_property(s, output, getattr(u.MaterialProperty, 'MP_' + prop)), prop

    vertical = shader('Displace.hlsl', -450, shared, [])
    connect(vertical, '', 'WORLD_POSITION_OFFSET')

    sky_inputs = bind_mpc(mat, node, state, [
        ('MidCol', 'MidSkyColor'),
        ('HorizonCol', 'HorizonColor'),
        ('SunGlowCol', 'SunGlowColor'),
        ('LampAmt', 'LampFactor'),
        ('RainAmt', 'RainAmount'),
        ('SnowAmt', 'SnowAmount'),
    ], x=-1580, y=560, dy=105)

    surface_inputs = dict(
        shared,
        LampY=node('Constant2Vector', -1250, 925, r=NEAR_LAMPS_Y[0], g=NEAR_LAMPS_Y[1]),
        Eye=node('CameraPositionWS', -1250, 260),
        Chop=param('Short ripples', 1, 410),
        FoamStrength=param('Sea foam', 1, 575),
        Glints=param('Lamp shimmer', 1, 740),
        **sky_inputs,
    )
    surface = shader(
        'Surface.hlsl', 50, surface_inputs,
        [('WaveNormal', vec), ('Radiance', vec), ('Rough', one), ('Bend', u.CustomMaterialOutputType.CMOT_FLOAT2)],
    )
    for pin, slot in [('', 'BASE_COLOR'), ('WaveNormal', 'NORMAL'), ('Radiance', 'EMISSIVE_COLOR'), ('Rough', 'ROUGHNESS'), ('Bend', 'REFRACTION')]:
        connect(surface, pin, slot)
    connect(node('Constant', -240, 410, r=.22), '', 'SPECULAR')
    connect(node('Constant', -240, 500, r=.045), '', 'OPACITY')

    volume = node('SingleLayerWaterMaterialOutput', -90, 910)
    density = node('CollectionParameter', -1010, 1250, collection=tide_state, parameter_name='Water density')

    def coefficient(i, values):
        n = node('Constant3Vector', -585, 915 + 155 * i, constant=u.LinearColor(*values, 1))
        if i < 2:
            mul = node('Multiply', -325, 930 + 155 * i)
            assert M.connect_material_expressions(n, '', mul, 'A')
            assert M.connect_material_expressions(density, '', mul, 'B')
            n = mul
        cname = M.get_material_expression_input_names(volume)[i]
        assert M.connect_material_expressions(n, '', volume, cname)

    coefficient(0, (.00022, .0011, .00115))
    coefficient(1, (.013, .0048, .0041))
    coefficient(3, (.8, .96, 1.0))
    assert E.save_loaded_asset(mat, False)
    return mat

