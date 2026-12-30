"""Build /Game/Study/TitleScreen.umap — real 3D Unreal Engine 5.9 open-sea night title level.
Uses the exact Boston Single-Layer Water shader (Swell.hlsl + Surface.hlsl), dynamic night sky
(ChapterSky.hlsl without land/rooftops and with a large luminous full moon), a massive 1600s
three-masted galleon with GPU wind-billowing sails, and a 3D deck-riding sprite quad for
Adam, Sandra, and Joey on the front bow."""
from math import cos, degrees, sin
from pathlib import Path
import sys
import unreal as u

tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0, str(tools))
from dock import E, M, props, root
import harbour_fish, shipyard, sky, water
from boston_mesh import Wharf, SKY

# Massive 1600s three-masted galleon pivot on the open night ocean (Z = -100 waterline).
# Positive heading (+0.44 rad) brings the front bow closer to the camera on the right
# while the massive multi-masted hull & stern castle sweep grandly back toward center-left.
SHIP_X, SHIP_Y, SHIP_HEADING, SHIP_SIZE = 1280.0, 320.0, 0.44, 3.15
SHIP_PIVOT = (SHIP_X, SHIP_Y, SHIP_HEADING, SHIP_SIZE)

def ship_world(lx, ly, lz):
    c, s = cos(SHIP_HEADING), sin(SHIP_HEADING)
    return (
        SHIP_X + SHIP_SIZE * (lx * c - ly * s),
        SHIP_Y + SHIP_SIZE * (lx * s + ly * c),
        -100.0 + SHIP_SIZE * lz,
    )

def build_title_sky_material(sky_mpc):
    """ChapterSky.hlsl with zero Boston rooftops and a prominent full moon for open sea."""
    name = 'M_TitleSky'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(m, two_sided=True, shading_model=u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y, **args):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **args)

    args = dict(
        Pos=node('WorldPosition', -1100, -140),
        Viewer=node('CameraPositionWS', -1100, 0),
        Clock=node('Time', -1100, 140),
    )
    args.update(sky.bind_mpc(m, node, sky_mpc, [
        ('TimeOfDay', 'TimeOfDay'), ('CloudCover', 'CloudCover'), ('CloudDark', 'CloudDarkness'),
        ('RainAmt', 'RainAmount'), ('SnowAmt', 'SnowAmount'), ('WindAmt', 'WindStrength'),
        ('LampAmt', 'LampFactor'), ('StarVis', 'StarVisibility'), ('SunVis', 'SunVisibility'),
        ('MoonVis', 'MoonVisibility'), ('ZenithCol', 'ZenithColor'), ('MidCol', 'MidSkyColor'),
        ('HorizonCol', 'HorizonColor'), ('SunGlowCol', 'SunGlowColor'), ('SunDir', 'SunDir'),
        ('MoonDir', 'MoonDir'), ('CloudLit', 'CloudLitColor'), ('CloudShad', 'CloudShadowColor'),
        ('FogTint', 'FogTint'),
    ], x=-1380, y=280, dy=95))

    src = (tools / 'ChapterSky.hlsl').read_text()
    # Remove Section 5 (distant Boston skyline) so the ocean horizon is 100% open sea with zero land.
    cut = src.find('// 5. Distant Boston skyline')
    assert cut > 0, 'ChapterSky skyline marker not found'
    src = src[:cut] + '\nreturn sky;\n'
    # Align horizon pitch to the open ocean waterline (Z = -100) and enlarge the full moon dramatically.
    src = src.replace(
        'float horizonPitch = atan2(380.0 - Viewer.z, max(Pos.x - Viewer.x, 1000.0));',
        'float horizonPitch = atan2(-100.0 - Viewer.z, max(Pos.x - Viewer.x, 1000.0));',
    )
    src = src.replace('float pitchAbove = rawPitch - horizonPitch;\nfloat h = saturate(pitchAbove / 0.088);',
                      'float pitchAbove = rawPitch - horizonPitch;\nfloat h = saturate(pitchAbove / 0.36);')
    src = src.replace('float2 sunPos = float2(SunDir.x, horizonPitch + SunDir.y * 0.088);\nfloat2 moonPos = float2(MoonDir.x, horizonPitch + MoonDir.y * 0.088);',
                      'float2 sunPos = float2(SunDir.x, horizonPitch + SunDir.y * 0.36);\nfloat2 moonPos = float2(MoonDir.x, horizonPitch + MoonDir.y * 0.36);')
    src = src.replace('float moonR = 0.0138;', 'float moonR = 0.052;')
    src = src.replace('float3 phaseLight = normalize(float3(0.58, 0.22, 0.78));',
                      'float3 phaseLight = normalize(float3(0.18, 0.14, 0.97));')
    src = src.replace('float lunarHalo = exp(-moonAng * 26.0) * 0.38 + exp(-moonAng * 9.0) * 0.13;',
                      'float lunarHalo = exp(-moonAng * 10.0) * 0.46 + exp(-moonAng * 3.8) * 0.18;')
    src = src.replace('float moonWash = 1.0 - 0.82 * exp(-moonAng * 18.0) * MoonVis;',
                      'float moonWash = 1.0 - 0.84 * exp(-moonAng * 9.0) * MoonVis;')
    # Crisp pinpoint starfield density across the wide open-ocean night sky
    src = src.replace('float s1 = S.starLayer(celUV, 52.0, 0.12, Clock, tintA);',
                      'float s1 = S.starLayer(celUV, 96.0, 0.15, Clock, tintA);')
    src = src.replace('float s2 = S.starLayer(celUV + float2(1.73, 0.61), 108.0, 0.16, Clock * 1.15, tintB);',
                      'float s2 = S.starLayer(celUV + float2(1.73, 0.61), 188.0, 0.18, Clock * 1.15, tintB);')

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    custom = node('Custom', -520, 0, code=src, description='TitleSky', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in args])
    for k, v in args.items():
        assert M.connect_material_expressions(v, '', custom, k), k
    assert M.connect_material_property(custom, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(m, False)
    return m

def build_title_ocean_material(sky_mpc, tide_mpc):
    """Exact Boston Single-Layer Water (Swell.hlsl + Displace.hlsl + Surface.hlsl) tuned for
    open ocean at night: zero pier pilings/shadows and a shimmering silver-gold moonlight path."""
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

    swell_src = (tools / 'Swell.hlsl').read_text()
    # Open ocean has full swell everywhere (no harbor pier sheltering!)
    swell_src = swell_src.replace('float shelter=saturate((abs(p.x)-360.)/760.);', 'float shelter=1.0;')

    vertical = shader(swell_src + '\n' + (tools / 'Displace.hlsl').read_text(), 'TitleDisplace', -450, shared, [])
    assert M.connect_material_property(vertical, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    surf_src = (tools / 'Surface.hlsl').read_text()
    # Remove dock pilings & pier shadow for pure open ocean, keep crisp Boston ripple detail across the entire sea,
    # and cast a shimmering silver-gold moonlight reflection path aligned with the moon on the right!
    surf_src = surf_src.replace('float nearWater = 1.0-smoothstep(-120.,1450.,p.x);',
                                'float nearWater = 1.0-smoothstep(4200.,13500.,length(p-Eye.xy));')
    surf_src = surf_src.replace('float atPost = 1.-smoothstep(1010.,1060.,abs(p.y));', 'float atPost = 0.0;')
    surf_src = surf_src.replace('float shade = smoothstep(189.,370.,abs(p.x));', 'float shade = 1.0;')
    surf_src = surf_src.replace(
        'float across = p.y - (p.y<0. ? LampY.x : LampY.y) * (p.x-Eye.x)/(-192.-Eye.x);\n'
        'float lamp = exp(-abs(across+grad.y*260.)*.019) * smoothstep(230.,600.,-p.x);\n'
        'float sparkle = smoothstep(.034,.104,-grad.x+.032*cap.z) * smoothstep(.21,.64,scatter);\n'
        'light += Glints * float3(1.,.46,.135)*lamp*(.034+1.68*sparkle) * lerp(.06,1.,LampAmt);',
        'float moonAz = 0.31;\n'
        'float rayY = Eye.y + tan(moonAz) * max(100., p.x - Eye.x);\n'
        'float moonBand = exp(-abs((p.y - rayY) + grad.y * 520.) * 0.00072) * smoothstep(-2200., 1200., p.x);\n'
        'float sparkle = smoothstep(.022,.092,-grad.x+.036*cap.z) * smoothstep(.18,.62,scatter);\n'
        'light += Glints * float3(.68,.78,.96) * moonBand * (.048 + 1.48 * sparkle);\n'
        'float bowGlow = exp(-length(p - float2(1050., 1350.)) * 0.0014);\n'
        'light += float3(1.0, .56, .20) * bowGlow * (.03 + .38 * sparkle);',
    )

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
             FoamStrength=param('Sea foam', 1.35, 575),
             Glints=param('Lamp shimmer', 1.25, 740)),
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

def build_title_galleon_material(tide_mpc):
    """M_TitleGalleon: Ship.hlsl surface + TitleMooring.hlsl wind-billowing sails & wave heave."""
    name = 'M_TitleGalleon'
    path = root + '/' + name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    props(mat, two_sided=True)

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    common = dict(
        Tile=node('TextureCoordinate', -1620, -300, coordinate_index=0),
        Finish=node('TextureCoordinate', -1620, -140, coordinate_index=2),
        Vertex=node('WorldPosition', -1620, -540, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),
    )
    for i, key in enumerate(['BaseX', 'BaseY', 'Heading', 'Size']):
        common[key] = node('ScalarParameter', -1660, 15 + i * 143, parameter_name=key, default_value=float(SHIP_PIVOT[i]),
                           use_custom_primitive_data=True, primitive_data_index=i)

    swell_src = (tools / 'Swell.hlsl').read_text().replace('float shelter=saturate((abs(p.x)-360.)/760.);', 'float shelter=1.0;')
    motion_src = (tools / 'TitleMooring.hlsl').read_text().replace('// SAMPLE_SURFACE', swell_src)
    motion = harbour_fish.controls(mat, tide_mpc)

    sh_wpo = node('Custom', -660, -690, code=motion_src, description='TitleGalleonWindAndSwell', output_type=vec,
                  inputs=[props(u.CustomInput(), input_name=k) for k in dict(common, **motion, Clock=None)])
    for k, v in dict(common, **motion, Clock=node('Time', -1200, -375)).items():
        assert M.connect_material_expressions(v, '', sh_wpo, k), k
    assert M.connect_material_property(sh_wpo, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    surf_src = (tools / 'Ship.hlsl').read_text().replace('// SAMPLE_SURFACE', swell_src)
    # Give unfurled sails a gentle moonlit luminescence so they gleam softly against the starry sky
    surf_src = surf_src.replace('ember=c*.34;', 'ember=c*.38;')
    surf_args = dict(common, **motion, Clock=node('Time', -1100, 894), Pos=node('WorldPosition', -1080, 1080),
                     Dimensions=node('TextureCoordinate', -1120, 370, coordinate_index=1),
                     Oak=node('TextureObject', -1150, 577, texture=E.load_asset(root + '/T_SaltOak')))
    sh_surf = node('Custom', -660, 225, code=surf_src, description='TitleGalleonSurface', output_type=vec,
                   inputs=[props(u.CustomInput(), input_name=k) for k in surf_args],
                   additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=v)
                                       for k, v in [('Bounce', vec), ('Metal', one), ('Rough', one)]])
    for k, v in surf_args.items():
        assert M.connect_material_expressions(v, '', sh_surf, k), k
    for pin, dest in [('', 'BASE_COLOR'), ('Bounce', 'EMISSIVE_COLOR'), ('Metal', 'METALLIC'), ('Rough', 'ROUGHNESS')]:
        assert M.connect_material_property(sh_surf, pin, getattr(u.MaterialProperty, 'MP_' + dest)), dest
    assert E.save_loaded_asset(mat, False)
    return mat

def build_title_trio_material(sky_mpc, tide_mpc):
    """M_TitleTrio: 3D world-lit masked sprite plane for Adam, Sandra & Joey riding the 3D galleon bow."""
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
        SpanY=node('ScalarParameter', -1220, 290, parameter_name='Width', default_value=360.0),
        SpanZ=node('ScalarParameter', -1220, 425, parameter_name='Height', default_value=240.0),
        Columns=node('ScalarParameter', -1220, 716, parameter_name='Columns', default_value=8.0),
        Rows=node('ScalarParameter', -1220, 860, parameter_name='Rows', default_value=1.0),
        Phase=node('ScalarParameter', -1220, 580, parameter_name='Frame', default_value=0.0),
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
    assert M.connect_material_property(node('Constant', -224, 480, r=0.82), '', u.MaterialProperty.MP_ROUGHNESS)
    assert M.connect_material_property(node('Constant', -224, 640, r=0.14), '', u.MaterialProperty.MP_SPECULAR)

    # Exact hull pitch, roll, and heave transform from TitleMooring.hlsl!
    swell_src = (tools / 'Swell.hlsl').read_text().replace('float shelter=saturate((abs(p.x)-360.)/760.);', 'float shelter=1.0;')
    wpo_code = 'float2 Tile=0.,Finish=0.;\n' + (tools / 'TitleMooring.hlsl').read_text().replace('// SAMPLE_SURFACE', swell_src)
    wpo_args = dict(Vertex=inp['W'], Clock=node('Time', -1350, 1035), **harbour_fish.controls(m, tide_mpc))
    for i, key in enumerate(('BaseX', 'BaseY', 'Heading', 'Size')):
        wpo_args[key] = node('Constant', -1400, 1200 + i * 130, r=float(SHIP_PIVOT[i]))
    wave = node('Custom', -580, 923, code=wpo_code, output_type=vec,
                inputs=[props(u.CustomInput(), input_name=k) for k in wpo_args])
    for k, v in wpo_args.items():
        assert M.connect_material_expressions(v, '', wave, k)
    assert M.connect_material_property(wave, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    assert E.save_loaded_asset(m, False)
    return m

def build_sky_panel_mesh():
    m = Wharf(771)
    m.panel(16500, 0, -900, 48000, 14500, SKY)
    return m.build('SM_TitleSky')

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

    sky_mpc = E.load_asset(root + '/MPC_BostonSky')
    tide_mpc = E.load_asset(root + '/MPC_HarbourTide')
    assert sky_mpc and tide_mpc, 'Existing Boston MPCs must be loaded read-only'

    sky_mat = build_title_sky_material(sky_mpc)
    sky_mesh = build_sky_panel_mesh()
    ocean_mat = build_title_ocean_material(sky_mpc, tide_mpc)
    ocean_mesh = water.build_mesh()
    galleon_mat = build_title_galleon_material(tide_mpc)
    galleon_mesh = shipyard.galleon(SHIP_SIZE).build('SM_TitleGalleon')
    build_title_trio_material(sky_mpc, tide_mpc)

    plane = E.load_asset('/Engine/BasicShapes/Plane')
    dark_mat = E.load_asset(root + '/M_Slate') or E.load_asset('/Engine/BasicShapes/BasicShapeMaterial')

    def spawn_mesh(label, mesh, mat, loc, rot=(0, 0, 0), scale=(1, 1, 1), shadow=True, bounds=1.2):
        a = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(*rot))
        a.set_actor_label(label)
        a.set_actor_scale3D(u.Vector(*scale)) if hasattr(a, 'set_actor_scale3D') else a.set_actor_scale3d(u.Vector(*scale))
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(shadow)
        props(c, bounds_scale=bounds)
        return a, c

    # 1. Night Sky Dome Wall (far past fog, zero land)
    spawn_mesh('Title_Sky', sky_mesh, sky_mat, (0, 0, 0), shadow=False, bounds=4.0)

    # 2. Deep midnight seabed plane so SingleLayerWater absorbs deep ocean color
    spawn_mesh('Title_Seabed', plane, dark_mat, (6000, 0, -480), scale=(420, 480, 1), shadow=False, bounds=2.0)

    # 3. Real Boston Single-Layer Water tiled across endless open ocean (5x7 = 205m x 336m)
    for ix in range(5):
        for iy in range(-3, 4):
            wx = -3600.0 + ix * 4100.0
            wy = iy * 4800.0
            spawn_mesh(f'Title_Ocean_{ix}_{iy+3}', ocean_mesh, ocean_mat, (wx, wy, -100.0), shadow=False, bounds=1.25)

    # 4. Massive 1600s Three-Masted Galleon sailing right across the open night sea
    g_actor, g_comp = spawn_mesh(
        'Title_Galleon', galleon_mesh, galleon_mat,
        (SHIP_X, SHIP_Y, -100.0), rot=(0, 0, degrees(SHIP_HEADING)),
        scale=(SHIP_SIZE, SHIP_SIZE, SHIP_SIZE), shadow=True, bounds=2.2,
    )
    for i, v in enumerate(SHIP_PIVOT):
        g_comp.set_default_custom_primitive_data_float(i, float(v))

    # 5. All lights Movable so there is ZERO unbuilt static lighting warning!
    #    Balanced moonlight + midnight ocean skylight + gentle warm amber lantern fills (zero white blow-out!).
    moon_light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 1800), u.Rotator(-28.0, -142.0, 0.0))
    moon_light.set_actor_label('Title_MoonLight')
    mc = moon_light.light_component
    mc.set_mobility(u.ComponentMobility.MOVABLE)
    mc.set_intensity(1.35)
    mc.set_light_color(u.LinearColor(0.58, 0.74, 1.0, 1.0))
    props(mc, cast_shadows=True)

    sky_light = actors.spawn_actor_from_class(u.SkyLight, u.Vector(0, 0, 1400))
    sky_light.set_actor_label('Title_SkyLight')
    sc = sky_light.light_component
    sc.set_mobility(u.ComponentMobility.MOVABLE)
    sc.set_intensity(0.42)
    sc.set_light_color(u.LinearColor(0.24, 0.36, 0.62, 1.0))
    props(sc, real_time_capture=False, source_type=u.SkyLightSourceType.SLS_CAPTURED_SCENE)

    # Gentle warm amber deck lantern near the bow (illuminates the trio warmly without overexposing!)
    bow_lpos = ship_world(-115, 365, 225)
    bow_lamp = actors.spawn_actor_from_class(u.PointLight, u.Vector(*bow_lpos))
    bow_lamp.set_actor_label('Title_BowLantern')
    bc = bow_lamp.light_component
    bc.set_mobility(u.ComponentMobility.MOVABLE)
    bc.set_intensity(28.0)
    bc.set_light_color(u.LinearColor(1.0, 0.68, 0.32, 1.0))
    props(bc, use_inverse_squared_falloff=False, light_falloff_exponent=2.0, attenuation_radius=1250.0, cast_shadows=False)

    # Gentle warm stern castle lantern glow
    stern_lpos = ship_world(-95, -315, 240)
    stern_lamp = actors.spawn_actor_from_class(u.PointLight, u.Vector(*stern_lpos))
    stern_lamp.set_actor_label('Title_SternLantern')
    stc = stern_lamp.light_component
    stc.set_mobility(u.ComponentMobility.MOVABLE)
    stc.set_intensity(22.0)
    stc.set_light_color(u.LinearColor(1.0, 0.60, 0.24, 1.0))
    props(stc, use_inverse_squared_falloff=False, light_falloff_exponent=2.0, attenuation_radius=1400.0, cast_shadows=False)

    # Keep project's exact Boston exposure (r.DefaultFeature.AutoExposure=False) and tame bloom gently
    ppv = actors.spawn_actor_from_class(u.PostProcessVolume, u.Vector(0, 0, 0))
    ppv.set_actor_label('Title_PostProcess')
    ppv.set_editor_property('unbound', True)
    pp = ppv.get_editor_property('settings')
    pp.set_editor_property('override_bloom_intensity', True)
    pp.set_editor_property('bloom_intensity', 0.28)
    ppv.set_editor_property('settings', pp)

    # Subtle distant horizon ocean mist (starts well past the ship)
    fog = actors.spawn_actor_from_class(u.ExponentialHeightFog, u.Vector(0, 0, 0))
    fog.set_actor_label('Title_SeaMist')
    fc = fog.component
    fc.set_fog_density(0.00014)
    fc.set_fog_height_falloff(0.18)
    fc.set_start_distance(7200.0)
    fc.set_fog_inscattering_color(u.LinearColor(0.025, 0.045, 0.095, 1.0))

    # 6. Title Screen Camera framing the endless open night ocean, big full moon on the right,
    #    massive 3-masted 1600s galleon with full sails & crimson flags, and Adam/Sandra/Joey on the bow!
    cam = actors.spawn_actor_from_class(u.CameraActor, u.Vector(-3850.0, 560.0, 740.0), u.Rotator(-2.6, 0.5, 0.0))
    cam.set_actor_label('Title_Camera')
    cam.camera_component.set_field_of_view(46.0)
    cam.camera_component.set_aspect_ratio(1.6)
    props(cam.camera_component, constrain_aspect_ratio=False)

    # PlayerStart so Unreal creates a valid PlayerController cleanly
    ps = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(-3850.0, 560.0, 740.0))
    ps.set_actor_label('Title_Start')

    assert levels.save_current_level()
    u.log('TITLE_SCREEN 3D level ready at ' + dest)

if __name__ == '__main__':
    run()
