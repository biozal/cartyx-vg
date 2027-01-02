"""Build True 1840s Boston — Chunk #2 (/Game/Study/Boston1840_Chunk2):
Boston Common, Public Garden & Tremont Shop Row!

Connects seamlessly along Tremont Street & Washington Street to Chunk #1, using the exact
approved Chunk #1 visual standard:
  - 8 handcrafted 100% watertight 3D landmarks (Old South Meeting House, Bromfield House,
    Marlboro' Hotel, Lion Theatre, Boylston Market, Park Street Church with 217-ft white steeple,
    St. Paul's Greek Ionic Church, and twin-tower Gothic Masonic Temple)
  - 24-room veiled-curtain 1840s window interiors (Shops1840.hlsl) & 2048x2048 T_BostonDoors
  - Boston Common: Tremont St. Mall, wrought-iron perimeter fence & granite gates, clear
    SingleLayerWater Frog Pond, winding gravel footpaths, Great Elm, benches & 3rd-story 3D elms
  - Charles Street & 1840s Public Garden with clear Lagoon & walkable arched oak footbridge
  - 4K Retina street, park, landmark & shop plaques (T_B1840_Chunk2Signs.png) + chunk2_buildings.tsv
"""
import json
import math
import random
import sys
from pathlib import Path
import unreal as u

tools = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0, str(tools))
from dock import root, props, E, M
import boston
import boston_mesh
from boston_mesh import (
    Wharf, BRICK, STONE, SLATE, WOOD, IVORY, OAK, GREEN, GLASS, IRON, GOLD, FIRE, FRONT,
    D_CIVIC_W, D_GLAZED_W, D_GEORGIAN_W, D_TAVERN_W, D_BRACED_W, D_ARCHED_W,
    D_HERO_OAK, D_HERO_WALNUT, D_HERO_OCHRE, D_HERO_SLATE,
    C_NATIVE, C_OAK, C_WALNUT, C_OXBLOOD, C_NAVY, C_BLACK, C_GREEN, C_OCHRE, C_SLATE,
)
import ward
from ward import Ward, PAVING, LINEN, RED, BLUE, SAGE, LEAF, BRASS, PAPER, BARK, FISH
import signs
import sky
import boston_1840_layout as layout
import boston_1840_chunk2_signs as c2_signs
import boston_1840_landmarks_chunk2 as lm2

SOIL = 25
GRASS = 26
BRICK_WALK = 27
FOOTPRINT = 28

CUTAWAY_SNIPPET = """
float cutMask=1.0;
if(StreetCut.w>.01 && Pos.x<StreetCut.x) {
    float fade=(Pos.x<StreetCut.y)?1.0:saturate(StreetCut.z);
    float keep=1.0-fade;
    int2 pix=int2(floor(Parameters.SvPosition.xy))&3;
    float bayer=(float(((pix.x^pix.y)&1)*8+(pix.y&1)*4+(((pix.x^pix.y)>>1)&1)*2+((pix.y>>1)&1))+.5)/16.;
    cutMask=(keep>bayer)?1.0:0.0;
}
"""


def load_prop_catalog() -> dict:
    p = tools / 'boston_1840_prop_catalog.json'
    if p.exists():
        return json.loads(p.read_text(encoding='utf-8'))
    return {}


def main():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    dest = root + '/Boston1840_Chunk2'

    if E.does_asset_exist(dest):
        assert levels.load_level(dest)
        existing = list(actors.get_all_level_actors())
        if existing:
            actors.destroy_actors(existing)
    else:
        assert levels.new_level(dest)

    ward.lamps.clear()
    ward.leaves = Wharf(1821)
    ward.smoke = Wharf(1825)
    signs.reset()

    # Reuse Chunk #1's verified Retina materials (M_Boston1840_Ward, M_Boston1840_HeroDoor, Water, Weather, Sky!)
    sky_mpc = E.load_asset(root + '/MPC_BostonSky')
    cam_mpc = E.load_asset(root + '/MPC_Boston1840Cam')
    ward_mat = E.load_asset(root + '/M_Boston1840_Ward')
    hero_mat = E.load_asset(root + '/M_Boston1840_HeroDoor')
    sign_mat = E.load_asset(root + '/M_B1840_Signs')
    water_mat = E.load_asset(root + '/M_Boston1840_Water')
    water_mesh = E.load_asset(root + '/SM_TidalGrid')
    weather_mat = E.load_asset(root + '/M_Boston1840_Weather')
    weather_mesh = E.load_asset(root + '/SM_ChapterWeather')
    sky_dome_mat = E.load_asset(root + '/M_ChapterSkyDome')
    sun_mat = E.load_asset(root + '/M_ChapterSun')
    moon_mat = E.load_asset(root + '/M_ChapterMoon')
    sphere = E.load_asset('/Engine/BasicShapes/Sphere')
    plane = E.load_asset('/Engine/BasicShapes/Plane')
    dark_mat = E.load_asset(root + '/M_Slate') if E.does_asset_exist(root + '/M_Slate') else E.load_asset('/Engine/BasicShapes/BasicShapeMaterial')
    assert ward_mat and hero_mat and water_mat and sky_mpc and cam_mpc, 'Run build_boston_1840_chunk1 first to generate shared 1840s materials!'

    # Build Chunk #2 dedicated 4K Retina street/park/landmark sign atlas & material
    def build_chunk2_signs_mat():
        png_path = tools.parent / 'SourceArt/Boston1840/T_B1840_Chunk2Signs.png'
        c2_signs.generate_atlas(png_path)
        tpath = root + '/Boston1840/Textures/T_B1840_Chunk2Signs'
        task = props(
            u.AssetImportTask(),
            filename=str(png_path),
            destination_path=root + '/Boston1840/Textures',
            destination_name='T_B1840_Chunk2Signs',
            automated=True, save=True, replace_existing=True,
            factory=u.TextureFactory(),
        )
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        tex = E.load_asset(tpath)
        assert tex, f'Failed to import {png_path}'
        props(tex, srgb=True, compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
              filter=u.TextureFilter.TF_TRILINEAR, never_stream=True)
        E.save_loaded_asset(tex, False)

        mname = 'M_B1840_Chunk2Signs'
        mpath = root + '/' + mname
        if E.does_asset_exist(mpath):
            m = E.load_asset(mpath)
            M.delete_all_material_expressions(m)
        else:
            m = u.AssetToolsHelpers.get_asset_tools().create_asset(mname, root, u.Material, u.MaterialFactoryNew())
        props(m, two_sided=True, blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=0.4)
        def n_(kind, x, y, **kwargs):
            return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)
        args = dict(
            UV=n_('TextureCoordinate', -1000, 0, coordinate_index=0),
            Pos=n_('WorldPosition', -1000, 180),
            Viewer=n_('CameraPositionWS', -1000, 340),
            Atlas=n_('TextureObject', -1000, -220, texture=tex),
        )
        args.update(sky.bind_mpc(m, n_, cam_mpc, [('StreetCut', 'StreetCut')], x=-1340, y=340, dy=110))
        vec = u.CustomMaterialOutputType.CMOT_FLOAT3
        one = u.CustomMaterialOutputType.CMOT_FLOAT1
        hlsl = (
            "float4 s=Texture2DSample(Atlas,AtlasSampler,UV);\n"
            + CUTAWAY_SNIPPET +
            "\nCut=s.a*cutMask;\n"
            "Emiss=s.rgb*0.18;\n"
            "Rough=0.58;\n"
            "return s.rgb;\n"
        )
        outputs = [('Emiss', vec, 'EMISSIVE_COLOR'), ('Rough', one, 'ROUGHNESS'), ('Cut', one, 'OPACITY_MASK')]
        cn = n_('Custom', -520, 0, code=hlsl, description='Chunk2 Street & Park Signs', output_type=vec,
                inputs=[props(u.CustomInput(), input_name=k) for k in args],
                additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=t) for k, t, _ in outputs])
        for k, v in args.items():
            assert M.connect_material_expressions(v, '', cn, k)
        for pin, _, dest_p in [('', vec, 'BASE_COLOR'), *outputs]:
            assert M.connect_material_property(cn, pin, getattr(u.MaterialProperty, 'MP_' + dest_p))
        M.layout_material_expressions(m)
        assert E.save_loaded_asset(m, False)
        return m

    chunk2_sign_mat = build_chunk2_signs_mat()
    prop_cat = load_prop_catalog()
    rng = random.Random(184220)

    def spawn_mesh(label, mesh, mat, loc, rot=(0, 0, 0), scale=(1, 1, 1), shadow=True,
                   collide=False, ch0=True, ch1=True, movable=False, bounds=1.4, tags=None):
        a = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(*rot))
        a.set_actor_label(label)
        a.set_actor_scale3d(u.Vector(*scale))
        c = a.static_mesh_component
        if movable:
            c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if collide else u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(shadow)
        props(c, bounds_scale=bounds, lighting_channels=u.LightingChannels(ch0, ch1, False))
        if tags:
            a.tags = [u.Name(t) for t in tags]
        return a, c

    # =========================================================================
    # 1. REAL 3D SKY + SKYLIGHT + VOLUMETRIC CLOUDS + 3D WEATHER VOLUME!
    # =========================================================================
    atmo = actors.spawn_actor_from_class(u.SkyAtmosphere, u.Vector(0, 0, 0))
    atmo.set_actor_label('Chapter_SkyAtmosphere')
    ac = atmo.get_component_by_class(u.SkyAtmosphereComponent)
    if ac:
        ac.set_rayleigh_scattering_scale(0.033)
        ac.set_mie_scattering_scale(0.0018)

    vc = actors.spawn_actor_from_class(u.VolumetricCloud, u.Vector(0, 0, 0))
    vc.set_actor_label('Chapter_VolumetricClouds')
    vcc = vc.get_component_by_class(u.VolumetricCloudComponent)
    if vcc:
        vcc.set_layer_bottom_altitude(4.5)
        vcc.set_layer_height(3.2)

    sl = actors.spawn_actor_from_class(u.SkyLight, u.Vector(8000, 0, 2600))
    sl.set_actor_label('Chapter_SkyLight')
    sl.tags = [u.Name('BostonSkyLight')]
    slc = sl.light_component
    slc.set_mobility(u.ComponentMobility.MOVABLE)
    slc.set_intensity(0.45)
    slc.set_light_color(u.LinearColor(0.48, 0.62, 0.92, 1.0))
    props(slc, real_time_capture=True, source_type=u.SkyLightSourceType.SLS_CAPTURED_SCENE)

    spawn_mesh('Chapter_SkyDome', sphere, sky_dome_mat, (0, 0, 0), scale=(2400, 2400, 2400),
               shadow=False, movable=True, bounds=4.0, tags=['BostonSkyDome'])
    spawn_mesh('Chapter_Sun3D', sphere, sun_mat, (26000, 0, 2600), scale=(18.0, 18.0, 18.0),
               shadow=False, movable=True, bounds=3.0, tags=['BostonSun3D'])
    spawn_mesh('Chapter_Moon3D', sphere, moon_mat, (26000, -2400, 2600), scale=(22.0, 22.0, 22.0),
               shadow=False, movable=True, bounds=3.0, tags=['BostonMoon3D'])
    if weather_mesh and weather_mat:
        spawn_mesh('Chapter_Weather', weather_mesh, weather_mat, (0, 0, 0), scale=(1.0, 1.0, 1.0),
                   shadow=False, collide=False, ch0=False, ch1=True, movable=True, bounds=8.0, tags=['BostonWeather'])

    sun = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 4200), u.Rotator(0.0, -24.0, 162.0))
    sun.set_actor_label('Chapter_SunLight')
    sun.tags = [u.Name('BostonSunLight')]
    sc_l = sun.light_component
    sc_l.set_mobility(u.ComponentMobility.MOVABLE)
    sc_l.set_intensity(4.5)
    sc_l.set_light_color(u.LinearColor(1.0, 0.90, 0.78, 1.0))
    props(sc_l, cast_shadows=True, atmosphere_sun_light=True, forward_shading_priority=1,
          shadow_cascade_bias_distribution=0.85, dynamic_shadow_distance_movable_light=28000.0,
          dynamic_shadow_cascades=4, lighting_channels=u.LightingChannels(True, True, False))

    rim = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 3200), u.Rotator(0.0, -14.0, 14.0))
    rim.set_actor_label('Chapter_CelestialRimLight')
    rim.tags = [u.Name('BostonCelestialRim')]
    rc = rim.light_component
    rc.set_mobility(u.ComponentMobility.MOVABLE)
    rc.set_intensity(0.75)
    rc.set_light_color(u.LinearColor(0.66, 0.80, 1.0, 1.0))
    props(rc, cast_shadows=False, atmosphere_sun_light=True, forward_shading_priority=2,
          lighting_channels=u.LightingChannels(True, True, False))

    fog = actors.spawn_actor_from_class(u.ExponentialHeightFog, u.Vector(0, 0, 140))
    fog.set_actor_label('Chapter_Fog')
    fog.tags = [u.Name('BostonFog')]
    fc = fog.get_component_by_class(u.ExponentialHeightFogComponent)
    if fc:
        fc.set_fog_density(0.00024)
        fc.set_start_distance(4600.0)
        fc.set_fog_max_opacity(0.24)
        fc.set_fog_inscattering_color(u.LinearColor(0.06, 0.08, 0.14, 1.0))

    # =========================================================================
    # 2. GRITTY 1840s COBBLE STREETS, BRICK SIDEWALKS, BOSTON COMMON & PUBLIC GARDEN
    # =========================================================================
    ground_w = Ward(1842)
    city = Ward(1843)
    street_sign_mesh = Wharf(1844)
    hero_pad_counter = [0]
    building_catalog = []

    def add_footprint_pad(x0, x1, y0, y1):
        ground_w.face(
            [(x0, y0, 5.2), (x1, y0, 5.2), (x1, y1, 5.2), (x0, y1, 5.2)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), FOOTPRINT, 0.5, (0, 0, 1),
        )

    def spawn_hero_footprint_pad(label, x0, x1, y0, y1):
        idx = hero_pad_counter[0]
        hero_pad_counter[0] += 1
        pad_w = Ward(1870 + idx)
        pad_w.face(
            [(x0, y0, 5.5), (x1, y0, 5.5), (x1, y1, 5.5), (x0, y1, 5.5)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), FOOTPRINT, 0.5, (0, 0, 1),
        )
        pad_mesh = pad_w.build(f'SM_B1840_C2_HeroPad_{idx}')
        pa, _ = spawn_mesh(f'HeroPad_{label}', pad_mesh, ward_mat, (0, 0, 0),
                           shadow=False, collide=False, ch0=True, ch1=True, bounds=1.5,
                           tags=['Boston1840HeroPad', f'HeroKey:{label}'])
        pa.set_actor_hidden_in_game(True)

    # Continuous cobblestone road deck across Chunk #2 (excluding recessed Frog Pond & Public Garden Lagoon basins!)
    # Split cleanly around Frog Pond (X=9100..11100, Y=-200..+1600) & Lagoon (X=15800..17200, Y=-2400..+2400)
    def add_ground_rect(x0, x1, y0, y1, z=0.0, finish=PAVING):
        if x1 <= x0 or y1 <= y0:
            return
        ground_w.face(
            [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), finish, 0.5, (0, 0, 1),
        )

    # Cobblestone city streets & generous outer horizon skirts (no floating map edges from ANY camera angle!)
    add_ground_rect(-3800.0, 7000.0, -12500.0, 12500.0, 0.0, PAVING)
    add_ground_rect(13600.0, 14600.0, -12500.0, 12500.0, 0.0, PAVING)
    add_ground_rect(7000.0, 13600.0, -12500.0, -6100.0, 0.0, PAVING)  # Boylston St. & South Back Bay apron
    add_ground_rect(7000.0, 13600.0,  5300.0,  6600.0, 0.0, PAVING)   # Beacon St. North edge of Common
    add_ground_rect(14600.0, 24500.0, -12500.0, -5600.0, 0.0, PAVING)
    add_ground_rect(14600.0, 24500.0,  4800.0, 12500.0, 0.0, GRASS)
    add_ground_rect(18600.0, 24500.0, -5600.0,  4800.0, 2.0, GRASS)   # West Back Bay horizon meadows
    # Lush raised Beacon Hill green berm & closed granite retaining walls supporting Massachusetts State House!
    add_ground_rect(7000.0, 14600.0,  6600.0, 12500.0, 260.0, GRASS)
    ground_w.box((10800.0, 6610.0, 130.0), (7640.0, 60.0, 265.0), STONE)
    ground_w.box(( 7000.0, 9550.0, 130.0), (  60.0, 5940.0, 265.0), STONE)
    ground_w.box((14600.0, 9550.0, 130.0), (  60.0, 5940.0, 265.0), STONE)

    # Boston Common lush green New England grass meadows surrounding Frog Pond (X = 7000..13600, Y = -6100..+5300)!
    fp_x0, fp_x1, fp_y0, fp_y1 = 9100.0, 11100.0, -200.0, 1600.0
    add_ground_rect(7000.0, fp_x0, -6100.0, 5300.0, 2.0, GRASS)
    add_ground_rect(fp_x1, 13600.0, -6100.0, 5300.0, 2.0, GRASS)
    add_ground_rect(fp_x0, fp_x1, -6100.0, fp_y0, 2.0, GRASS)
    add_ground_rect(fp_x0, fp_x1, fp_y1, 5300.0, 2.0, GRASS)

    # Public Garden lush botanical lawns surrounding Public Garden Lagoon (X = 14600..18600, Y = -5600..+4800)!
    lg_x0, lg_x1, lg_y0, lg_y1 = 15800.0, 17200.0, -2400.0, 2400.0
    add_ground_rect(14600.0, lg_x0, -5600.0, 4800.0, 2.0, GRASS)
    add_ground_rect(lg_x1, 18600.0, -5600.0, 4800.0, 2.0, GRASS)
    add_ground_rect(lg_x0, lg_x1, -5600.0, lg_y0, 2.0, GRASS)
    add_ground_rect(lg_x0, lg_x1, lg_y1, 4800.0, 2.0, GRASS)

    # Recessed granite basins + clear animated SingleLayerWater for BOTH Frog Pond AND Public Garden Lagoon!
    def build_water_basin(lbl, x0, x1, y0, y1):
        xc, yc = 0.5 * (x0 + x1), 0.5 * (y0 + y1)
        wx, wy = x1 - x0, y1 - y0
        # Stone pond bed at Z = -145 cm so clear SingleLayerWater shows natural depth!
        add_ground_rect(x0 - 30, x1 + 30, y0 - 30, y1 + 30, -145.0, SOIL)
        # Solid granite basin walls & wide walkable granite coping rim around the perimeter!
        ground_w.box((x0 - 24, yc, -68.0), (54.0, wy + 80.0, 152.0), STONE)
        ground_w.box((x1 + 24, yc, -68.0), (54.0, wy + 80.0, 152.0), STONE)
        ground_w.box((xc, y0 - 24, -68.0), (wx + 80.0, 54.0, 152.0), STONE)
        ground_w.box((xc, y1 + 24, -68.0), (wx + 80.0, 54.0, 152.0), STONE)
        # Wide gravel promenade walkway hugging the pond edge!
        add_ground_rect(x0 - 280, x0 - 45, y0 - 280, y1 + 280, 4.0, SOIL)
        add_ground_rect(x1 + 45, x1 + 280, y0 - 280, y1 + 280, 4.0, SOIL)
        add_ground_rect(x0 - 45, x1 + 45, y0 - 280, y0 - 45, 4.0, SOIL)
        add_ground_rect(x0 - 45, x1 + 45, y1 + 45, y1 + 280, 4.0, SOIL)
        # Shimmering SingleLayerWater surface seated at Z = -22 cm (18 cm below granite coping!)
        if water_mesh and water_mat:
            wb = water_mesh.get_bounding_box()
            sx = (wx + 20.0) / max(1.0, wb.max.x - wb.min.x)
            sy = (wy + 20.0) / max(1.0, wb.max.y - wb.min.y)
            spawn_mesh(lbl, water_mesh, water_mat, (xc, yc, -22.0), scale=(sx, sy, 1.0),
                       shadow=False, collide=False, ch0=True, ch1=True, bounds=2.0)

    build_water_basin('Common_FrogPond_Water', fp_x0, fp_x1, fp_y0, fp_y1)
    build_water_basin('PublicGarden_Lagoon_Water', lg_x0, lg_x1, lg_y0, lg_y1)

    # Walkable arched 1840s timber footbridge spanning the Public Garden Lagoon at Y = 0!
    lm2.garden_footbridge(city, lg_x0 - 45.0, lg_x1 + 45.0, 0.0, 290.0, 6.0, arch_rise=118.0)

    # Winding Boston Common & Public Garden gravel footpaths (SOIL finish at Z = 4.2 cm!)
    # Tremont Street Mall shaded elm promenade along East edge of Boston Common
    add_ground_rect(6420.0, 7000.0, -6100.0, 5300.0, 4.2, BRICK_WALK)
    # Cross-Common avenues connecting Park St. Gate, Central Mall Gate, West/Boylston Gate -> Frog Pond -> Charles St. -> Footbridge!
    add_ground_rect(6950.0, 14650.0,  2450.0,  2890.0, 4.2, SOIL)   # Park St. Mall -> Beacon Hill walk
    add_ground_rect(6950.0,  9050.0,   480.0,   920.0, 4.2, SOIL)   # Central Mall Gate -> Frog Pond East bank
    add_ground_rect(11150.0, 15750.0, -220.0,   220.0, 4.2, SOIL)   # Frog Pond -> Charles St. -> Public Garden Footbridge!
    add_ground_rect(17250.0, 18500.0, -220.0,   220.0, 4.2, SOIL)   # Public Garden Footbridge West walk
    add_ground_rect(6950.0, 13650.0, -3820.0, -3380.0, 4.2, SOIL)   # Boylston / West St. Mall across South Common
    add_ground_rect(10000.0, 10440.0, -6100.0, -240.0, 4.2, SOIL)   # Great Elm & South Common North-South path
    add_ground_rect(10000.0, 10440.0,  1640.0, 5300.0, 4.2, SOIL)   # Frog Pond North -> Beacon St. / State House walk

    # Granary Burying Ground (NE corner of Tremont St. North of Park Street Church — exact 1840 map!)
    add_ground_rect(4320.0, 5650.0, 4680.0, 5760.0, 3.5, GRASS)
    add_ground_rect(4440.0, 5530.0, 4800.0, 5640.0, 4.5, SOIL)
    for gy in range(4680, 5761, 180):
        city.box((4320.0, float(gy), 26.0), (34.0, 180.0, 52.0), STONE)
        city.spar((4320.0, float(gy), 52.0), (4320.0, float(gy), 146.0), 4.5, IRON, n=6)

    # Boston Common Historic Wrought-Iron Perimeter Fence with Wide Open Granite-Pillared Gates!
    common_east_gaps = [(2670.0, 290.0), (700.0, 290.0), (-3600.0, 290.0)]
    for fy in range(-6080, 5281, 185):
        if any(abs(fy - gy) < gr for gy, gr in common_east_gaps):
            continue
        city.box((7000.0, float(fy), 22.0), (30.0, 185.0, 44.0), STONE)
        city.spar((7000.0, float(fy), 44.0), (7000.0, float(fy), 148.0), 4.5, IRON, n=6)
    for gy, gr in common_east_gaps:
        for sg in (-1.0, 1.0):
            city.box((7000.0, gy + sg * (gr + 16.0), 92.0), (54.0, 54.0, 184.0), STONE)
            city.box((7000.0, gy + sg * (gr + 16.0), 192.0), (66.0, 66.0, 18.0), STONE)
    # Charles Street West Common Fence with wide gate to Public Garden Footbridge (Y = 0) & Park path (Y = +2670)
    common_west_gaps = [(0.0, 320.0), (2670.0, 290.0), (-3600.0, 290.0)]
    for fy in range(-6080, 5281, 185):
        if any(abs(fy - gy) < gr for gy, gr in common_west_gaps):
            continue
        city.box((13600.0, float(fy), 22.0), (30.0, 185.0, 44.0), STONE)
        city.spar((13600.0, float(fy), 44.0), (13600.0, float(fy), 148.0), 4.5, IRON, n=6)

    # Red-brick Boston sidewalks flanking Washington St., Tremont Row & Charles St. shops!
    def add_sidewalk_strip(x_front, y0, y1, depth=215.0):
        x0, x1 = x_front - depth, x_front + 18.0
        add_ground_rect(x0, x1, y0, y1, 4.5, BRICK_WALK)
        ground_w.box((x0 - 8.0, 0.5 * (y0 + y1), 7.0), (18.0, y1 - y0, 14.0), STONE)

    for x_f, y0, y1 in [
        (1250, 1920, 2780), (1250, -660, 160),
        (4300, 1670, 2530), (4300, -1160, -340), (4300, -5880, -3040),
        (14680, 3050, 3950),
    ]:
        add_sidewalk_strip(x_f, y0, y1)

    # =========================================================================
    # 3. SIGNPOST & WALL PLAQUE HELPERS (T_B1840_Chunk2Signs.png)
    # =========================================================================
    def mount_wall_plaque(x: float, y: float, pz: float, label: str, w: float = 210.0, h: float = 84.0):
        if label not in c2_signs.CELLS:
            return
        cx, cy, cw, ch = c2_signs.CELLS[label]
        u0 = (cx + 1.0) / c2_signs.ATLAS_W
        u1 = (cx + cw - 1.0) / c2_signs.ATLAS_W
        v0 = (cy + 1.0) / c2_signs.ATLAS_H
        v1 = (cy + ch - 1.0) / c2_signs.ATLAS_H
        hw, hh = w * 0.5, h * 0.5
        city.box((x, y, pz), (5.0, w * 0.96, h * 0.92), IRON)
        bx = x - 3.8
        pts = [(bx, y - hw, pz - hh), (bx, y + hw, pz - hh), (bx, y + hw, pz + hh), (bx, y - hw, pz + hh)]
        uvs = [(u0 * 256.0, v1 * 256.0), (u1 * 256.0, v1 * 256.0),
               (u1 * 256.0, v0 * 256.0), (u0 * 256.0, v0 * 256.0)]
        street_sign_mesh.face(pts, uvs, (w, h), 0, 0.5, (-1.0, 0.0, 0.0))

    def mount_street_sign(x: float, y: float, label: str):
        city.box((x, y, 16.0), (26, 26, 32), IRON)
        city.spar((x, y, 28.0), (x, y, 234.0), 6.5, IRON, n=8)
        city.box((x, y, 306.0), (14, 14, 12), GOLD)
        cx, cy, cw, ch = c2_signs.CELLS[label]
        u0 = (cx + 1.0) / c2_signs.ATLAS_W
        u1 = (cx + cw - 1.0) / c2_signs.ATLAS_W
        v0 = (cy + 1.0) / c2_signs.ATLAS_H
        v1 = (cy + ch - 1.0) / c2_signs.ATLAS_H
        w, h = 152.0, 68.0
        hw, hh = w * 0.5, h * 0.5
        pz = 266.0
        city.box((x, y, pz), (4.0, w * 0.94, h * 0.90), IRON)
        for sign_side in (1.0, -1.0):
            bx = x - 3.2 * sign_side
            pts = ([(bx, y - hw, pz - hh), (bx, y + hw, pz - hh), (bx, y + hw, pz + hh), (bx, y - hw, pz + hh)]
                   if sign_side > 0 else
                   [(bx, y + hw, pz - hh), (bx, y - hw, pz - hh), (bx, y - hw, pz + hh), (bx, y + hw, pz + hh)])
            uvs = [(u0 * 256.0, v1 * 256.0), (u1 * 256.0, v1 * 256.0),
                   (u1 * 256.0, v0 * 256.0), (u0 * 256.0, v0 * 256.0)]
            street_sign_mesh.face(pts, uvs, (w, h), 0, 0.5, (-sign_side, 0.0, 0.0))

    def build_shop(bx, by, bw, fl, col, sname, trm, rf, dr, bid, plaque_label, street_name):
        depth = min(bw, 630.0)
        city.home(bx, by, bw, fl, col, '', trm, rf, door=dr)
        mount_wall_plaque(bx - 18.0, by, 305.0, plaque_label, w=228.0, h=86.0)
        city.fixture(bx - 165.0, by - bw * 0.35, 0, 56)
        add_footprint_pad(bx - 10.0, bx + depth + 10.0, by - bw * 0.5 - 2.0, by + bw * 0.5 + 2.0)
        building_catalog.append((bid, plaque_label, street_name,
                                 bx, bx + depth, by - bw * 0.5, by + bw * 0.5, 0.0, fl * 303.0))

    # =========================================================================
    # 4. HANDCRAFTED 1840s WASHINGTON ST. & TREMONT ROW SHOPS (VEILED 24-ROOM WINDOWS!)
    # =========================================================================
    shops = [
        # Washington Street Row 1 shops (between Old South, Bromfield House & Marlboro' Hotel)
        (1250,  2350, 820, 3, BRICK, 'DRY GOODS',  BLUE,  False, (D_GLAZED_W, C_NAVY),      'C2-R1-1', 'WASHINGTON TEA & SPICE', 'Washington St.'),
        (1250,  -250, 780, 3, BRICK, 'SILVER',     SAGE,  True,  (D_GEORGIAN_W, C_OXBLOOD), 'C2-R1-2', 'WASHINGTON HABERDASHER', 'Washington St.'),
        # Tremont Shop Row (Row 2 facing Boston Common!)
        (4300,  2100, 820, 3, BRICK, 'PRINTING OFFICE', BLUE, False, (D_GLAZED_W, C_NAVY),  'C2-R2-1', 'TREMONT BOOKSHOP',       'Tremont St.'),
        (4300,  -750, 780, 3, BRICK, 'APOTHECARY', GREEN, True,  (D_GEORGIAN_W, C_GREEN),   'C2-R2-2', 'WINTER ST. APOTHECARY',  'Tremont & Winter St.'),
        (4300, -3450, 780, 3, BRICK, 'DRY GOODS',  RED,   False, (D_GLAZED_W, C_OXBLOOD),   'C2-R2-3', 'TEMPLE PLACE TAILOR',    'Tremont & Temple Pl.'),
        (4300, -4450, 780, 2, WOOD,  'BAKER',      SAGE,  True,  (D_GEORGIAN_W, C_WALNUT),  'C2-R2-4', 'WEST ST. CONFECTIONERY', 'Tremont & West St.'),
        (4300, -5450, 820, 3, BRICK, 'THE CROWN AND ANCHOR', GREEN, False, (D_TAVERN_W, C_NATIVE), 'C2-R2-5', 'BOYLSTON ST. TAVERN', 'Tremont & Boylston St.'),
        # Charles St. / Public Garden corner florist
        (14680, 3500, 840, 2, BRICK, 'DRY GOODS',  GREEN, True,  (D_GLAZED_W, C_GREEN),     'C2-R3-1', 'CHARLES ST. FLORIST',    'Charles St.'),
    ]
    for s_spec in shops:
        build_shop(*s_spec)

    # =========================================================================
    # 5. ALL 8 HANDCRAFTED 100% WATERTIGHT 3D CHUNK #2 HERO LANDMARKS!
    # =========================================================================
    def place_crafted_hero(bid, label, plaque, street, builder_fn, cx, cy, plaque_dx=-110.0, plaque_dy=560.0):
        hw, (bx0, bx1, by0, by1, zb, zt) = builder_fn(cx, cy, 0.0, 0.0)
        mesh = hw.build(f'SM_B1840_C2_{label}')
        spawn_mesh(label, mesh, hero_mat, (0, 0, 0),
                   shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Hero', f'HeroKey:{label}'])
        spawn_hero_footprint_pad(label, bx0, bx1, by0, by1)
        px = bx0 + plaque_dx
        py = cy + plaque_dy
        city.box((px, py, 14.0), (24, 24, 28), IRON)
        city.spar((px, py, 24.0), (px, py, 186.0), 6.0, IRON, n=8)
        city.box((px, py, 278.0), (14, 14, 12), GOLD)
        mount_wall_plaque(px, py, 230.0, plaque, w=235.0, h=86.0)
        building_catalog.append((bid, plaque, street, bx0, bx1, by0, by1, zb, zt))

    # Row 1 — Washington Street Landmarks
    place_crafted_hero('C2-B01', 'Hero_OldSouth',      'OLD SOUTH MEETING HOUSE', 'Washington & Milk',    lm2.build_old_south,        2180.0,  3750.0, plaque_dx=-100.0, plaque_dy=-560.0)
    place_crafted_hero('C2-B02', 'Hero_BromfieldHouse','BROMFIELD HOUSE',         'Washington & Bromfield',lm2.build_bromfield_house, 1750.0,  1050.0, plaque_dx=-90.0,  plaque_dy= 540.0)
    place_crafted_hero('C2-B03', 'Hero_MarlboroHotel', "MARLBORO' HOTEL",         'Washington St.',       lm2.build_marlboro_hotel,   1750.0, -1550.0, plaque_dx=-90.0,  plaque_dy= 560.0)
    place_crafted_hero('C2-B04', 'Hero_LionTheatre',   'LION THEATRE',            'Washington St.',       lm2.build_lion_theatre,     1870.0, -3250.0, plaque_dx=-110.0, plaque_dy= 560.0)
    place_crafted_hero('C2-B05', 'Hero_BoylstonMarket','BOYLSTON MARKET',         'Wash. & Boylston',     lm2.build_boylston_market,  2150.0, -5250.0, plaque_dx=-120.0, plaque_dy=-590.0)

    # Row 2 — Tremont Street & Boston Common Frontage Landmarks!
    place_crafted_hero('C2-B06', 'Hero_ParkStChurch',  'PARK STREET CHURCH',      'Park & Tremont St.',   lm2.build_park_street_church,5230.0,  3550.0, plaque_dx=-120.0, plaque_dy=-640.0)
    place_crafted_hero('C2-B07', 'Hero_StPaulsChurch', "ST. PAUL'S CHURCH",       'Tremont St.',          lm2.build_st_pauls_church,   5230.0,   550.0, plaque_dx=-185.0, plaque_dy= 710.0)
    place_crafted_hero('C2-B08', 'Hero_MasonicTemple', 'MASONIC TEMPLE',          'Tremont & Temple Pl.', lm2.build_masonic_temple,    5130.0, -2150.0, plaque_dx=-110.0, plaque_dy= 580.0)

    # Beacon Hill Skyline Backdrop on the North Horizon (Massachusetts State House seated solidly atop green Beacon Hill!)
    sh_mesh = E.load_asset(layout.HERO_LANDMARKS_CITYWIDE['StateHouse1840'])
    if sh_mesh:
        b = sh_mesh.get_bounding_box()
        sc = 2850.0 / max(1.0, b.max.z - b.min.z)
        spawn_mesh('Skyline_StateHouse_BeaconHill', sh_mesh, None, (10800.0, 8200.0, 260.0 - b.min.z * sc),
                   rot=(0, 0, 180.0), scale=(sc, sc, sc), shadow=True, collide=False, ch0=True, ch1=True, bounds=2.2)

    # =========================================================================
    # 6. BOSTON COMMON BENCHES, GAS LAMPS & STREET / PARK SIGNPOSTS
    # =========================================================================
    # Park benches along Tremont Street Mall, Frog Pond promenade, and Public Garden!
    for bx, by, byaw in [
        (6680,  3100, 0.0), (6680,  1400, 0.0), (6680,  -850, 0.0), (6680, -2650, 0.0), (6680, -4550, 0.0),
        (8860,   250, 0.0), (8860,  1150, 0.0), (11340,  450, 180.0), (10100, -420, 90.0), (10100, 1820, -90.0),
        (15550, -850, 0.0), (15550,  850, 0.0), (17450, -750, 180.0), (17450, 750, 180.0),
    ]:
        lm2.park_bench(city, bx, by, 4.0, byaw)

    # Warm amber 1840s gaslamps along Washington St., Tremont St., Common Mall, Frog Pond & Charles St.!
    for lx, ly in [
        (780,  3200), (780,  1500), (780, -600), (780, -2500), (780, -4600),
        (3720, 4400), (3720, 2600), (3720, 1200), (3720, -100), (3720, -1500), (3720, -3100), (3720, -4900),
        (6650, 2200), (6650,  100), (6650, -2100), (6650, -4100),
        (8900,  440), (11300,  960), (10220, -1900), (10220, 2670),
        (13850, 2200), (13850,  400), (13850, -1800), (13850, -3800),
        (15600,  300), (17400,  300),
    ]:
        city.fixture(lx, ly, 0, 56)

    # Clean, well-spaced street & park signposts (audited >= 600 cm from every tree!)
    street_sign_placements = [
        ( 650,  2780, 'WASHINGTON ST.'),
        ( 650, -4300, 'BOYLSTON ST.'),
        (3620,  4450, "TO KING'S CHAPEL & DOCKS"),
        (3620,  2650, 'BROMFIELD ST.'),
        (3620,  1400, 'TREMONT ST.'),
        (3620,  -300, 'WINTER ST.'),
        (3620, -1400, 'TEMPLE PLACE'),
        (3620, -3950, 'WEST ST.'),
        (4150,  5150, 'GRANARY BURYING GROUND'),
        (6720,  2980, 'PARK ST.'),
        (6720,   980, 'BOSTON COMMON'),
        (8820,  1500, 'FROG POND'),
        (13920,  560, 'CHARLES ST.'),
        (14720,  560, 'PUBLIC GARDEN'),
        (10480, 5450, 'BEACON ST.'),
    ]
    for sx, sy, slabel in street_sign_placements:
        mount_street_sign(sx, sy, slabel)

    # =========================================================================
    # 7. MATURE 3RD-STORY 3D TREES — TREMONT MALL ELMS, BOSTON COMMON, GREAT ELM & PUBLIC GARDEN!
    # =========================================================================
    tree_keys = [k for k in ('Tree_Verdant', 'Tree_Elm', 'Tree_Pine') if k in prop_cat and E.does_asset_exist(prop_cat[k]['mesh'])]

    def place_tree(idx, tx, ty, height_cm, kind_key=None, in_lawn=True):
        if not tree_keys:
            return
        k = kind_key if (kind_key and kind_key in tree_keys) else tree_keys[idx % len(tree_keys)]
        if not in_lawn:
            pr = 166.0
            ground_w.box((tx - pr, ty, 8), (18, pr * 2 + 18, 18), STONE)
            ground_w.box((tx + pr, ty, 8), (18, pr * 2 + 18, 18), STONE)
            ground_w.box((tx, ty - pr, 8), (pr * 2 + 18, 18, 18), STONE)
            ground_w.box((tx, ty + pr, 8), (pr * 2 + 18, 18, 18), STONE)
            g0 = pr - 10.0
            add_ground_rect(tx - g0, tx + g0, ty - g0, ty + g0, 4.0, GRASS)
            s0 = pr * 0.64
            add_ground_rect(tx - s0, tx + s0, ty - s0, ty + s0, 5.5, SOIL)
        mesh = E.load_asset(prop_cat[k]['mesh'])
        if not mesh:
            return
        b = mesh.get_bounding_box()
        sc = height_cm / max(1.0, b.max.z - b.min.z)
        lz = -b.min.z * sc - 22.0
        spawn_mesh(f'Tree_C2_{idx:02d}_{k}', mesh, None, (tx, ty, lz), rot=(0, 0, rng.uniform(0, 360)),
                   scale=(sc, sc, sc), shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Tree'])

    tree_spots = [
        # Granary Burying Ground mature churchyard trees
        (4850,  5150, 1220, 'Tree_Elm',     True),
        (5380,  5450, 1180, 'Tree_Verdant', True),
        # Tremont Street Mall classic Boston Common American Elms (just inside the Common fence!)
        (7450,  4350, 1280, 'Tree_Elm',     True),
        (7450,  1900, 1320, 'Tree_Verdant', True),
        (7450,  -450, 1260, 'Tree_Elm',     True),
        (7450, -2450, 1300, 'Tree_Verdant', True),
        (7450, -4950, 1240, 'Tree_Elm',     True),
        # Boston Common Great Elm (towering historic centerpiece!) & rolling meadow groves
        (10850, -2150, 1620, 'Tree_Elm',     True),  # THE GREAT ELM OF BOSTON COMMON!
        ( 8650,  3900, 1340, 'Tree_Verdant', True),
        (11950,  3950, 1360, 'Tree_Elm',     True),
        (12450,  1550, 1280, 'Tree_Pine',    True),
        ( 8450, -1650, 1300, 'Tree_Verdant', True),
        ( 8650, -4850, 1280, 'Tree_Elm',     True),
        (12250, -1850, 1340, 'Tree_Verdant', True),
        (12450, -4750, 1320, 'Tree_Pine',    True),
        # Public Garden lush botanical trees framing the Lagoon & Footbridge!
        (15150,  3100, 1260, 'Tree_Verdant', True),
        (15150, -1650, 1300, 'Tree_Elm',     True),
        (15150, -4200, 1280, 'Tree_Pine',    True),
        (17850,  2850, 1340, 'Tree_Elm',     True),
        (17850,  1100, 1260, 'Tree_Verdant', True),
        (17850, -1450, 1320, 'Tree_Verdant', True),
        (17850, -3950, 1280, 'Tree_Pine',    True),
    ]
    for sx, sy, slabel in street_sign_placements:
        for tx, ty, th, tk, _ in tree_spots:
            d_st = math.hypot(sx - tx, sy - ty)
            assert d_st >= 600.0, f'Chunk2 Sign {slabel} ({sx},{sy}) too close ({d_st:.0f}cm) to tree ({tx},{ty})!'
    for tidx, (tx, ty, th, tk, in_lawn) in enumerate(tree_spots):
        place_tree(tidx, tx, ty, th, tk, in_lawn)

    # Granary Burying Ground slate headstones!
    if 'Burying_Gravestones' in prop_cat and E.does_asset_exist(prop_cat['Burying_Gravestones']['mesh']):
        gmesh = E.load_asset(prop_cat['Burying_Gravestones']['mesh'])
        if gmesh:
            gb = gmesh.get_bounding_box()
            gsc = 220.0 / max(1.0, gb.max.x - gb.min.x, gb.max.y - gb.min.y)
            for gidx, (gx, gy, gyaw) in enumerate([
                (4580, 4920, 0), (4920, 5020, 8), (5280, 4950, -6),
                (4620, 5380, 5), (5060, 5480, -9), (5380, 5260, 4),
            ]):
                spawn_mesh(f'Granary_Stones_{gidx:02d}', gmesh, None, (gx, gy, 4.0 - gb.min.z * gsc),
                           rot=(0, 0, gyaw), scale=(gsc, gsc, gsc), shadow=True, collide=False, ch0=True, ch1=True)

    # Automated building-to-building overlap audit!
    for i in range(len(building_catalog)):
        bi = building_catalog[i]
        for j in range(i + 1, len(building_catalog)):
            bj = building_catalog[j]
            ox = min(bi[4], bj[4]) - max(bi[3], bj[3])
            oy = min(bi[6], bj[6]) - max(bi[5], bj[5])
            if ox > 20.0 and oy > 20.0:
                u.log_warning(f'CHUNK2 BUILDING OVERLAP: {bi[0]} {bi[1]} vs {bj[0]} {bj[1]} (ox={ox:.0f}, oy={oy:.0f})')

    # Write single-source-of-truth Chunk #2 building catalog!
    tsv_path = Path(__file__).resolve().parent.parent / 'Content' / 'Study' / 'Boston1840' / 'chunk2_buildings.tsv'
    tsv_path.parent.mkdir(parents=True, exist_ok=True)
    tsv_lines = ['#ID\tName\tStreet\tx0\tx1\ty0\ty1\tz_base\tz_top']
    for bid, bname, bst, bx0, bx1, by0, by1, zb, zt in building_catalog:
        tsv_lines.append(f'{bid}\t{bname}\t{bst}\t{bx0:.1f}\t{bx1:.1f}\t{by0:.1f}\t{by1:.1f}\t{zb:.1f}\t{zt:.1f}')
    tsv_path.write_text('\n'.join(tsv_lines) + '\n', encoding='utf-8')

    # Compile & spawn Chunk #2 ground, city, and 4K street signs!
    spawn_mesh('Chunk2_Ground', ground_w.build('SM_B1840_C2_Ground'), ward_mat, (0, 0, 0),
               shadow=False, collide=True, ch0=True, ch1=True, bounds=2.2)
    spawn_mesh('Chunk2_WardCity', city.build('SM_B1840_C2_City'), ward_mat, (0, 0, 0),
               shadow=True, collide=True, ch0=True, ch1=True, bounds=2.2)
    if street_sign_mesh.tri:
        spawn_mesh('Chunk2_StreetSigns', street_sign_mesh.build('SM_B1840_C2_Signs'), chunk2_sign_mat, (0, 0, 0),
                   shadow=False, collide=False, ch0=True, ch1=True, bounds=2.2)

    for idx, (lx, ly, lz, power, radius) in enumerate(ward.lamps):
        pl = actors.spawn_actor_from_class(u.PointLight, u.Vector(lx, ly, lz))
        pl.set_actor_label(f'Chapter_Lamp_{idx:03d}')
        plc_i = pl.light_component
        plc_i.set_mobility(u.ComponentMobility.MOVABLE)
        plc_i.set_intensity_units(u.LightUnits.CANDELAS)
        plc_i.set_intensity(power)
        plc_i.set_light_color(u.LinearColor(1.0, 0.455, 0.148, 1.0))
        plc_i.set_attenuation_radius(radius * 1.45)
        plc_i.set_source_radius(14.0)
        plc_i.set_cast_shadows(False)
        props(plc_i, lighting_channels=u.LightingChannels(True, True, False))

    # =========================================================================
    # 8. PREVIEW CAMERAS FOR DAY + DUSK VERIFICATION OF EVERY CHUNK #2 LANDMARK & PARK!
    # =========================================================================
    preview_cams = [
        ('Cam_C2_01_ParkStChurch',   ( 1180,  3550, 1280), (0.0,  -9.5, 0.0)),
        ('Cam_C2_02_StPaulsChurch',  ( 1450,   550, 1120), (0.0, -15.0, 0.0)),
        ('Cam_C2_03_MasonicTemple',  ( 1450, -2150, 1180), (0.0, -14.5, 0.0)),
        ('Cam_C2_04_OldSouth',       (-1450,  3750, 1180), (0.0, -14.0, 0.0)),
        ('Cam_C2_05_BoylstonMarket', (-1450, -5250, 1140), (0.0, -15.0, 0.0)),
        ('Cam_C2_06_FrogPond',       ( 6200,   700, 1080), (0.0, -15.5, 0.0)),
        ('Cam_C2_07_PublicGarden',   (13100,     0, 1080), (0.0, -15.5, 0.0)),
    ]
    for idx, (cname, cloc, crot) in enumerate(preview_cams):
        cam = actors.spawn_actor_from_class(u.CameraActor, u.Vector(*cloc), u.Rotator(*crot))
        cam.set_actor_label(cname)
        cam.camera_component.set_field_of_view(48.0)
        props(cam.camera_component, constrain_aspect_ratio=False)
        if idx == 0:
            levels.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation(), 'None')

    ps = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(3620, 3550, 90))
    ps.set_actor_label('Chunk2_Start_ParkAndTremont')

    actors.select_nothing()
    assert levels.save_current_level()
    u.log(f'TRUE 1840s BOSTON CHUNK #2 built cleanly at {dest} ({len(ward.lamps)} lamps, {len(street_sign_placements)} signs, {len(tree_spots)} 3D trees, {len(building_catalog)} cataloged buildings)')


if __name__ == '__main__':
    main()
