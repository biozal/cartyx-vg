"""Build True 1840s Boston — Chunk #3 (/Game/Study/Boston1840_Chunk3): Beacon Hill & Massachusetts State House!

Built to the approved Chunk #1 & Chunk #2 quality standard:
  - 6 100% handcrafted, watertight 3D landmarks (Massachusetts State House #5 with 12 Corinthian columns & gilded Bulfinch
    dome, Pemberton Square Pavilion, Bowdoin Street Gothic Granite Church, 1737 Hancock House, 1806 West Church,
    and 1807 Charles Street Meeting House) — ZERO Meshy blobs, ZERO light bleed in Day/Golden/Dusk/Night!
  - 24-room veiled-curtain 1840s window interiors (Shops1840.hlsl) & 2048x2048 T_BostonDoors
  - Authentic Beacon Hill uphill cobblestone topography matching Boston1840.hlsl's StreetCut slope cleanly
  - Pemberton Square Green & Louisburg Square Oval Park with wrought-iron fences, classical marble statues,
    1840s compacted dirt & crushed river-pebble park walks (PARK_GRAVEL), Nanite 3D Meshy grass & daisies
    (M_B1840_ParkGrass), and smooth whole-tree Bayer-fade elms & pines (M_B1840_TreeCut)
  - Zero freestanding street-sign clutter (street names live cleanly on the Mariner's Compass!)
  - 4K Retina building, landmark & square plaques (T_B1840_Chunk3Signs.png) + chunk3_buildings.tsv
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
from boston_mesh import (
    Wharf, BRICK, STONE, SLATE, WOOD, IRON, GREEN, GOLD,
    D_GEORGIAN_W, D_CIVIC_W, D_GLAZED_W, D_TAVERN_W,
    C_NATIVE, C_WALNUT, C_OXBLOOD, C_NAVY, C_BLACK, C_GREEN,
)
import ward
from ward import Ward, PAVING, RED, BLUE, SAGE
import signs
import boston_1840_chunk3_signs as c3_signs
import boston_1840_landmarks_chunk2 as lm2
import boston_1840_landmarks_chunk3 as lm3

SOIL = 25
GRASS = 26
BRICK_WALK = 27
FOOTPRINT = 28
PARK_GRAVEL = 32


def ground_z(x: float, y: float = 0.0) -> float:
    """Authentic Beacon Hill uphill topography matching Boston1840.hlsl's exact surfZ curve:
    Flat at Z=0 through Pemberton Sq. & Bowdoin St. (X <= 5600), climbing smoothly up Beacon Hill
    to the State House summit & Charles St. (Z=420 at X=15200), then leveling off gently into the
    green western ridge & Charles River bluff (no steep artificial cobblestone cliff!)."""
    if x <= 5600.0:
        return 0.0
    if x <= 15200.0:
        return 420.0 * ((x - 5600.0) / (15200.0 - 5600.0))
    t = min(1.0, (x - 15200.0) / 4500.0)
    return 420.0 + 55.0 * (1.0 - (1.0 - t) * (1.0 - t))


def load_prop_catalog() -> dict:
    p = tools / 'boston_1840_prop_catalog.json'
    if p.exists():
        return json.loads(p.read_text(encoding='utf-8'))
    return {}


def main():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    dest = root + '/Boston1840_Chunk3'

    if E.does_asset_exist(dest):
        assert levels.load_level(dest)
        existing = list(actors.get_all_level_actors())
        if existing:
            actors.destroy_actors(existing)
    else:
        assert levels.new_level(dest)

    ward.lamps.clear()
    ward.leaves = Wharf(1831)
    ward.smoke = Wharf(1835)
    signs.reset()

    # Reuse verified Retina materials from Chunk #1 & Chunk #2!
    sky_mpc = E.load_asset(root + '/MPC_BostonSky')
    cam_mpc = E.load_asset(root + '/MPC_Boston1840Cam')
    ward_mat = E.load_asset(root + '/M_Boston1840_Ward')
    hero_mat = E.load_asset(root + '/M_Boston1840_HeroDoor')
    weather_mat = E.load_asset(root + '/M_Boston1840_Weather')
    weather_mesh = E.load_asset(root + '/SM_ChapterWeather')
    sky_dome_mat = E.load_asset(root + '/M_ChapterSkyDome')
    sun_mat = E.load_asset(root + '/M_ChapterSun')
    moon_mat = E.load_asset(root + '/M_ChapterMoon')
    sphere = E.load_asset('/Engine/BasicShapes/Sphere')
    assert ward_mat and hero_mat and sky_mpc and cam_mpc, 'Run build_boston_1840_chunk1 & chunk2 first!'

    # Build Chunk #3 dedicated 4K Retina landmark & shop nameplate atlas + material
    def build_chunk3_signs_mat():
        png_path = tools.parent / 'SourceArt/Boston1840/T_B1840_Chunk3Signs.png'
        c3_signs.generate_atlas(png_path)
        tpath = root + '/Boston1840/Textures/T_B1840_Chunk3Signs'
        task = props(
            u.AssetImportTask(),
            filename=str(png_path),
            destination_path=root + '/Boston1840/Textures',
            destination_name='T_B1840_Chunk3Signs',
            automated=True, save=True, replace_existing=True,
            factory=u.TextureFactory(),
        )
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        tex = E.load_asset(tpath)
        assert tex, 'Failed to import T_B1840_Chunk3Signs'
        props(tex, srgb=True, compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
              filter=u.TextureFilter.TF_TRILINEAR, never_stream=True)
        E.save_loaded_asset(tex, False)

        mpath = root + '/M_B1840_Chunk3Signs'
        if E.does_asset_exist(mpath):
            m = E.load_asset(mpath)
            M.delete_all_material_expressions(m)
        else:
            m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_B1840_Chunk3Signs', root, u.Material, u.MaterialFactoryNew())
        props(m, two_sided=True, blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=0.45)
        def n(kind, x, y, **kw):
            return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **kw)
        uv = n('TextureCoordinate', -1050, -80, coordinate_index=0)
        sample = n('TextureSample', -660, -80, texture=tex, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        assert M.connect_material_expressions(uv, '', sample, 'UVs')
        pos_w = n('WorldPosition', -1050, 220)
        sc_p = n('CollectionParameter', -1050, 340, collection=cam_mpc, parameter_name='StreetCut')
        cut_hlsl = """
        float cutMask = 1.0;
        if (StreetCut.w > 0.01 && Pos.x < StreetCut.x) {
            float fade = (Pos.x < StreetCut.y) ? 1.0 : saturate(StreetCut.z);
            float keep = 1.0 - fade;
            int2 pix = int2(floor(Parameters.SvPosition.xy)) & 3;
            float bayer = (float(((pix.x ^ pix.y) & 1) * 8 + (pix.y & 1) * 4 + (((pix.x ^ pix.y) >> 1) & 1) * 2 + ((pix.y >> 1) & 1)) + 0.5) / 16.0;
            cutMask = (keep > bayer) ? 1.0 : 0.0;
        }
        return cutMask;
        """
        cut = n('Custom', -420, 220, code=cut_hlsl, description='SignCut3', output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                inputs=[props(u.CustomInput(), input_name=k) for k in ('Pos', 'StreetCut')])
        assert M.connect_material_expressions(pos_w, '', cut, 'Pos')
        assert M.connect_material_expressions(sc_p, '', cut, 'StreetCut')
        assert M.connect_material_property(sample, 'RGB', u.MaterialProperty.MP_BASE_COLOR)
        glow = n('Multiply', -320, 40)
        assert M.connect_material_expressions(sample, 'RGB', glow, 'A')
        assert M.connect_material_expressions(n('Constant', -500, 90, r=0.26), '', glow, 'B')
        assert M.connect_material_property(glow, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert M.connect_material_property(n('Constant', -320, 140, r=0.42), '', u.MaterialProperty.MP_ROUGHNESS)
        assert M.connect_material_property(cut, '', u.MaterialProperty.MP_OPACITY_MASK)
        M.layout_material_expressions(m)
        assert E.save_loaded_asset(m, False)
        return m

    chunk3_sign_mat = build_chunk3_signs_mat()
    prop_cat = load_prop_catalog()
    rng = random.Random(184330)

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
            for si in range(max(1, c.get_num_materials())):
                c.set_material(si, mat)
        c.set_cast_shadow(shadow)
        c.set_collision_profile_name('BlockAll' if collide else 'NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if collide else u.CollisionEnabled.NO_COLLISION)
        if not collide:
            a.set_actor_enable_collision(False)
        props(c, lighting_channels=u.LightingChannels(ch0, ch1, False), bounds_scale=bounds)
        if tags:
            a.tags = [u.Name(t) for t in tags]
        return a, c

    # =========================================================================
    # 1. DYNAMIC 3D SKY, SUN, MOON & WEATHER (IDENTICAL TO CHUNK #1 & #2)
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
    # 2. SLOPING BEACON HILL COBBLESTONE TERRAIN, SIDEWALKS & HISTORIC SQUARES!
    # =========================================================================
    ground_w = Ward(1843)
    city = Ward(1844)
    street_sign_mesh = Wharf(1845)
    hero_pad_counter = [0]
    building_catalog = []

    def add_sloped_rect(x0, x1, y0, y1, dz=0.0, finish=PAVING, strips=1):
        if x1 <= x0 or y1 <= y0:
            return
        dx = (x1 - x0) / float(strips)
        for s in range(strips):
            xa = x0 + s * dx
            xb = xa + dx
            za, zb = ground_z(xa) + dz, ground_z(xb) + dz
            ground_w.face(
                [(xa, y0, za), (xb, y0, zb), (xb, y1, zb), (xa, y1, za)],
                [(0, 0), (xb - xa, 0), (xb - xa, y1 - y0), (0, y1 - y0)],
                (xb - xa, y1 - y0), finish, 0.5, (0, 0, 1),
            )

    def add_footprint_pad(x0, x1, y0, y1):
        add_sloped_rect(x0, x1, y0, y1, dz=5.2, finish=FOOTPRINT, strips=2)

    def spawn_hero_footprint_pad(label, x0, x1, y0, y1):
        idx = hero_pad_counter[0]
        hero_pad_counter[0] += 1
        pad_w = Ward(1880 + idx)
        za, zb = ground_z(x0) + 5.5, ground_z(x1) + 5.5
        pad_w.face(
            [(x0, y0, za), (x1, y0, zb), (x1, y1, zb), (x0, y1, za)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), FOOTPRINT, 0.5, (0, 0, 1),
        )
        pad_mesh = pad_w.build(f'SM_B1840_C3_HeroPad_{idx}')
        pa, _ = spawn_mesh(f'HeroPad_{label}', pad_mesh, ward_mat, (0, 0, 0),
                           shadow=False, collide=False, ch0=True, ch1=True, bounds=1.5,
                           tags=['Boston1840HeroPad', f'HeroKey:{label}'])
        pa.set_actor_hidden_in_game(True)

    # Continuous Beacon Hill cobblestone street mesh across the playable district + lush green hillside skirts!
    add_sloped_rect(-3800.0,  5600.0, -12500.0, 12500.0, dz=0.0, finish=PAVING, strips=2)
    add_sloped_rect( 5600.0, 15950.0, -12500.0, 12500.0, dz=0.0, finish=PAVING, strips=12)
    # Level green Beacon Hill / Charles River ridge lawn beyond Charles Street & along far north/south edges!
    add_sloped_rect(15950.0, 26500.0, -14500.0, 14500.0, dz=2.0, finish=GRASS, strips=4)
    add_sloped_rect(-3800.0, 16000.0,   4950.0, 14500.0, dz=2.5, finish=GRASS, strips=8)
    add_sloped_rect(-3800.0, 16000.0, -14500.0, -4950.0, dz=2.5, finish=GRASS, strips=8)

    # --- A) PEMBERTON SQUARE COURTYARD GREEN (Row 1: X=1150..2950, Y=-950..+950, Z=0) ---
    ps_x0, ps_x1, ps_y0, ps_y1 = 1150.0, 2950.0, -950.0, 950.0
    add_sloped_rect(ps_x0, ps_x1, ps_y0, ps_y1, dz=3.0, finish=GRASS, strips=1)
    # 1840s compacted dirt & river-gravel cross-promenade through Pemberton Square!
    add_sloped_rect(ps_x0 - 20.0, ps_x1 + 20.0, -180.0, 180.0, dz=4.5, finish=PARK_GRAVEL, strips=1)
    add_sloped_rect(1870.0, 2230.0, ps_y0 - 20.0, ps_y1 + 20.0, dz=4.5, finish=PARK_GRAVEL, strips=1)
    # Low weathered dark-slate curb borders along Pemberton Square walks
    for sy_b in (-188.0, 188.0):
        ground_w.box((1510.0, sy_b, 4.0), (720.0, 16.0, 8.0), SLATE)
        ground_w.box((2590.0, sy_b, 4.0), (720.0, 16.0, 8.0), SLATE)

    # --- B) LOUISBURG SQUARE PRIVATE OVAL PARK (Row 4: X=11380..13380, Y=-950..+1150, sloped Beacon Hill!) ---
    ls_x0, ls_x1, ls_y0, ls_y1 = 11380.0, 13380.0, -950.0, 1150.0
    add_sloped_rect(ls_x0, ls_x1, ls_y0, ls_y1, dz=3.0, finish=GRASS, strips=4)
    # 1840s compacted dirt-and-gravel walkways framing Louisburg Square & connecting its twin classical marble statues!
    add_sloped_rect(ls_x0 - 20.0, ls_x1 + 20.0, -80.0, 280.0, dz=4.5, finish=PARK_GRAVEL, strips=4)
    add_sloped_rect(12200.0, 12560.0, ls_y0 - 20.0, ls_y1 + 20.0, dz=4.5, finish=PARK_GRAVEL, strips=2)
    # Twin iconic Louisburg Square classical marble pedestal statues!
    lm3.louisburg_statue(city, 12380.0, -520.0, ground_z(12380.0) + 4.0)
    lm3.louisburg_statue(city, 12380.0,  720.0, ground_z(12380.0) + 4.0)

    # Historic 1840s Wrought-Iron Square Perimeter Fence Helper (granite curb + rails + pickets + gilded finials!)
    def build_iron_fence_y(fx, y_start, y_end, gaps):
        y = float(y_start)
        step = 180.0
        idx = 0
        gz = ground_z(fx)
        while y <= float(y_end) + 1.0:
            if not any(abs(y - gy) < gr for gy, gr in gaps):
                city.box((fx, y, gz + 20.0), (28.0, step + 2.0, 40.0), STONE)
                city.box((fx, y, gz + 60.0), (10.0, step + 2.0, 8.0), IRON)
                city.box((fx, y, gz + 128.0), (10.0, step + 2.0, 8.0), IRON)
                for p_off in (-60.0, 0.0, 60.0):
                    city.spar((fx, y + p_off, gz + 40.0), (fx, y + p_off, gz + 142.0), 3.4, IRON, n=6)
                if idx % 2 == 0:
                    city.spar((fx, y - step * 0.5, gz + 40.0), (fx, y - step * 0.5, gz + 154.0), 5.8, IRON, n=6)
                    city.box((fx, y - step * 0.5, gz + 158.0), (11.0, 11.0, 11.0), GOLD)
            y += step
            idx += 1
        for gy, gr in gaps:
            for sg in (-1.0, 1.0):
                city.box((fx, gy + sg * (gr + 16.0), gz + 86.0), (50.0, 50.0, 172.0), STONE)
                city.box((fx, gy + sg * (gr + 16.0), gz + 180.0), (62.0, 62.0, 18.0), STONE)
                city.box((fx, gy + sg * (gr + 16.0), gz + 196.0), (20.0, 20.0, 16.0), GOLD)

    def build_iron_fence_x(fy, x_start, x_end, gaps):
        x = float(x_start)
        step = 180.0
        idx = 0
        while x <= float(x_end) + 1.0:
            if not any(abs(x - gx) < gr for gx, gr in gaps):
                gz = ground_z(x)
                city.box((x, fy, gz + 20.0), (step + 2.0, 28.0, 40.0), STONE)
                city.box((x, fy, gz + 60.0), (step + 2.0, 10.0, 8.0), IRON)
                city.box((x, fy, gz + 128.0), (step + 2.0, 10.0, 8.0), IRON)
                for p_off in (-60.0, 0.0, 60.0):
                    gzp = ground_z(x + p_off)
                    city.spar((x + p_off, fy, gzp + 40.0), (x + p_off, fy, gzp + 142.0), 3.4, IRON, n=6)
                if idx % 2 == 0:
                    gzp = ground_z(x - step * 0.5)
                    city.spar((x - step * 0.5, fy, gzp + 40.0), (x - step * 0.5, fy, gzp + 154.0), 5.8, IRON, n=6)
                    city.box((x - step * 0.5, fy, gzp + 158.0), (11.0, 11.0, 11.0), GOLD)
            x += step
            idx += 1

    # Enclose Pemberton Square & Louisburg Square with wide open walkable gates!
    build_iron_fence_y(ps_x0, ps_y0, ps_y1, [(0.0, 230.0)])
    build_iron_fence_y(ps_x1, ps_y0, ps_y1, [(0.0, 230.0)])
    build_iron_fence_x(ps_y0, ps_x0, ps_x1, [(2050.0, 230.0)])
    build_iron_fence_x(ps_y1, ps_x0, ps_x1, [(2050.0, 230.0)])

    build_iron_fence_y(ls_x0, ls_y0, ls_y1, [(100.0, 240.0)])
    build_iron_fence_y(ls_x1, ls_y0, ls_y1, [(100.0, 240.0)])
    build_iron_fence_x(ls_y0, ls_x0, ls_x1, [(12380.0, 240.0)])
    build_iron_fence_x(ls_y1, ls_x0, ls_x1, [(12380.0, 240.0)])

    # Red-brick Beacon Hill sidewalks flanking Federal townhouse & shop rows!
    def add_sidewalk_strip(x_front, y0, y1, depth=215.0):
        x0, x1 = x_front - depth, x_front + 18.0
        add_sloped_rect(x0, x1, y0, y1, dz=4.5, finish=BRICK_WALK, strips=1)
        gz = ground_z(x0 - 8.0)
        ground_w.box((x0 - 8.0, 0.5 * (y0 + y1), gz + 4.0), (18.0, y1 - y0, 8.0), STONE)

    for x_f, y0, y1 in [
        (1250, -4540, -1880), (1250, 3500, 4440),
        (4320, -4640, -1980), (4320, -1460, 2060),
        (7700, -4920, -3140), (7700,  2460, 4950),
        (11350, -4840, -3110), (11350, -2590, -960), (11350, 1420, 2340),
        (14850, -4680, -1250), (14850, 1620, 4220),
    ]:
        add_sidewalk_strip(x_f, y0, y1)

    # =========================================================================
    # 3. GROUNDED BUILD HELPERS & BRASS BUILDING/SQUARE PLAQUES (ZERO STREET-SIGN CLUTTER!)
    # =========================================================================
    def build_at_z(z_base: float, fn):
        n_pts = len(city.pts)
        n_lamps = len(ward.lamps)
        fn(city)
        if abs(z_base) > 0.1:
            for idx in range(n_pts, len(city.pts)):
                city.pts[idx].z += z_base
            for idx in range(n_lamps, len(ward.lamps)):
                lx, ly, lz, lp, lr = ward.lamps[idx]
                ward.lamps[idx] = (lx, ly, lz + z_base, lp, lr)

    def mount_wall_plaque(x: float, y: float, pz: float, label: str, w: float = 220.0, h: float = 84.0):
        if label not in c3_signs.CELLS:
            return
        cx, cy, cw, ch = c3_signs.CELLS[label]
        u0 = (cx + 1.0) / c3_signs.ATLAS_W
        u1 = (cx + cw - 1.0) / c3_signs.ATLAS_W
        v0 = (cy + 1.0) / c3_signs.ATLAS_H
        v1 = (cy + ch - 1.0) / c3_signs.ATLAS_H
        hw, hh = w * 0.5, h * 0.5
        city.box((x, y, pz), (5.0, w * 0.96, h * 0.92), IRON)
        bx = x - 3.8
        pts = [(bx, y - hw, pz - hh), (bx, y + hw, pz - hh), (bx, y + hw, pz + hh), (bx, y - hw, pz + hh)]
        uvs = [(u0 * 256.0, v1 * 256.0), (u1 * 256.0, v1 * 256.0),
               (u1 * 256.0, v0 * 256.0), (u0 * 256.0, v0 * 256.0)]
        street_sign_mesh.face(pts, uvs, (w, h), 0, 0.5, (-1.0, 0.0, 0.0))

    def mount_park_plaque(x: float, y: float, label: str):
        gz = ground_z(x, y)
        city.box((x, y, gz + 16.0), (26, 26, 32), IRON)
        city.spar((x, y, gz + 28.0), (x, y, gz + 190.0), 6.5, IRON, n=8)
        city.box((x, y, gz + 280.0), (14, 14, 12), GOLD)
        mount_wall_plaque(x, y, gz + 234.0, label, w=210.0, h=78.0)

    def build_townhouse(bx, by, bw, fl, col, trm, rf, dr, bid, plaque_label, street_name):
        depth = min(bw, 630.0)
        gz_front = ground_z(bx, by)
        gz_back = ground_z(bx + depth, by)
        z_base = gz_back if (gz_back - gz_front) > 2.0 else gz_front
        def _one(m):
            m.home(bx, by, bw, fl, col, '', trm, rf, door=dr)
            if (gz_back - gz_front) > 2.0:
                rise = gz_back - gz_front
                p_h = rise + 38.0
                m.box((bx + depth * 0.5, by, -p_h * 0.5 + 4.0), (depth + 24.0, bw + 8.0, p_h), STONE)
                n_st = max(2, min(6, int(math.ceil(rise / 18.0))))
                for si in range(n_st):
                    st_top = -si * (rise / float(n_st))
                    st_bot = -rise - 14.0
                    st_x = (bx - 14.0) - (si + 0.5) * 30.0
                    m.box((st_x, by, 0.5 * (st_top + st_bot)), (32.0, 210.0, max(8.0, st_top - st_bot)), STONE)
        build_at_z(z_base, _one)
        if plaque_label:
            mount_wall_plaque(bx - 18.0, by, z_base + 305.0, plaque_label, w=228.0, h=86.0)
        add_footprint_pad(bx - 10.0, bx + depth + 10.0, by - bw * 0.5 - 2.0, by + bw * 0.5 + 2.0)
        catalog_name = plaque_label if plaque_label else f'{street_name} Residence'
        building_catalog.append((bid, catalog_name, street_name,
                                 bx, bx + depth, by - bw * 0.5, by + bw * 0.5, z_base, z_base + fl * 303.0))

    # =========================================================================
    # 4. AUTHENTIC 1840s BEACON HILL RESIDENTIAL FEDERAL ROWHOUSES & CHARLES ST. SHOPS!
    #    - Beacon, Mt. Vernon, Bowdoin, Joy, Chestnut, Pinckney, West Cedar & Acorn Sts. are true
    #      residential Federal brick rowhouse blocks (NO commercial signs on private homes!)
    #    - Period commerce is clustered strictly along Charles St. (foot of the hill) & Pemberton Law Chambers.
    # =========================================================================
    townhouses = [
        # Row 1 — Somerset St. & Pemberton Square (2 private residences + Pemberton Law Chambers + north residence)
        (1250, -4050, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C3-R1-1', '',                        'Somerset St.'),
        (1250, -3190, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C3-R1-2', '',                        'Somerset St.'),
        (1250, -2330, 820, 3, BRICK, GREEN, False, (D_GLAZED_W,   C_GREEN),   'C3-R1-3', 'PEMBERTON LAW CHAMBERS',  'Pemberton Sq.'),
        (1250,  3960, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_NAVY),    'C3-R1-4', '',                        'Pemberton Sq.'),
        # Row 2 — Bowdoin St., Beacon & Mt. Vernon East Slope (2 tight residential Beacon Hill rowhouse terraces!)
        (4320, -4160, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C3-R2-1', '',                        'Beacon St.'),
        (4320, -3300, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C3-R2-2', '',                        'Beacon St.'),
        (4320, -2440, 820, 3, BRICK, SAGE,  False, (D_GEORGIAN_W, C_WALNUT),  'C3-R2-3', '',                        'Joy St.'),
        (4320, -1000, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C3-R2-4', '',                        'Beacon St.'),
        (4320,  -140, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C3-R2-5', '',                        'Mt. Vernon St.'),
        (4320,   720, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_NAVY),    'C3-R2-6', '',                        'Mt. Vernon St.'),
        (4320,  1580, 820, 3, BRICK, GREEN, True,  (D_GEORGIAN_W, C_GREEN),   'C3-R2-7', '',                        'Bowdoin St.'),
        # Row 3 — Beacon Hill Summit flanking Hancock House & State House (tight residential Beacon & Pinckney rows!)
        (7700, -4460, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C3-R3-1', '',                        'Beacon St.'),
        (7700, -3600, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C3-R3-2', '',                        'Beacon St.'),
        (7700,  2920, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_NAVY),    'C3-R3-3', '',                        'Mt. Vernon St.'),
        (7700,  3780, 820, 4, BRICK, SAGE,  True,  (D_GEORGIAN_W, C_GREEN),   'C3-R3-4', '',                        'Pinckney St.'),
        (7700,  4600, 760, 3, BRICK, RED,   False, (D_GEORGIAN_W, C_OXBLOOD), 'C3-R3-5', '',                        'Pinckney St.'),
        # Row 4 — Mt. Vernon St., narrow 5.2 m Acorn St. cobblestone alley & Louisburg Square residences!
        (11350, -4380, 820, 3, BRICK, RED,  True,  (D_GEORGIAN_W, C_OXBLOOD), 'C3-R4-1', '',                        'West Cedar St.'),
        (11350, -3520, 820, 3, BRICK, BLUE, False, (D_GEORGIAN_W, C_BLACK),   'C3-R4-2', '',                        'Acorn St.'),
        (11350, -2160, 820, 4, BRICK, RED,  False, (D_GEORGIAN_W, C_OXBLOOD), 'C3-R4-3', '',                        'Acorn St.'),
        (11350, -1340, 740, 4, BRICK, BLUE, True,  (D_GEORGIAN_W, C_NAVY),    'C3-R4-4', '',                        'Louisburg Sq.'),
        (11350,  1880, 820, 4, BRICK, RED,  False, (D_GEORGIAN_W, C_OXBLOOD), 'C3-R4-5', '',                        'Mt. Vernon St.'),
        # Row 5 — Charles Street (authentic mix of neighborhood storefronts + brick residences!)
        (14850, -4220, 800, 3, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),  'C3-R5-1', '',                        'Charles St.'),
        (14850, -3380, 800, 3, BRICK, GREEN, False, (D_GLAZED_W,   C_GREEN),  'C3-R5-2', 'CHARLES ST. BOOKSHOP',    'Charles St.'),
        (14850, -2540, 800, 3, WOOD,  SAGE,  True,  (D_GEORGIAN_W, C_WALNUT), 'C3-R5-3', '',                        'Charles St.'),
        (14850, -1700, 800, 3, BRICK, BLUE,  False, (D_GLAZED_W,   C_NAVY),   'C3-R5-4', 'BEACON HILL APOTHECARY',  'Charles St.'),
        (14850,  2080, 800, 3, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),  'C3-R5-5', '',                        'Charles St.'),
        (14850,  2920, 800, 3, BRICK, GREEN, True,  (D_GLAZED_W,   C_GREEN),  'C3-R5-6', 'CHARLES ST. PROVISIONER', 'Charles St.'),
        (14850,  3760, 800, 3, BRICK, RED,   False, (D_TAVERN_W,   C_NATIVE), 'C3-R5-7', 'CAMBRIDGE ST. TAVERN',    'Charles & Cambridge'),
    ]
    for t_spec in townhouses:
        build_townhouse(*t_spec)

    # =========================================================================
    # 5. ALL 6 HANDCRAFTED 100% WATERTIGHT 3D BEACON HILL HERO LANDMARKS!
    # =========================================================================
    def place_crafted_hero(bid, label, plaque, street, builder_fn, cx, cy, half_x, plaque_dx=-130.0, plaque_dy=620.0):
        gz_f = ground_z(cx - half_x, cy)
        gz_b = ground_z(cx + half_x, cy)
        hw, (bx0, bx1, by0, by1, zb, zt) = builder_fn(cx, cy, gz_f, gz_b)
        import boston_1840_landmarks as _lm_audit
        occ = _lm_audit.audit_landmark_openings(hw, label)
        assert not occ, 'Landmark door/window occlusion:\n' + '\n'.join(occ)
        mesh = hw.build(f'SM_B1840_C3_{label}')
        spawn_mesh(label, mesh, hero_mat, (0, 0, 0),
                   shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Hero', f'HeroKey:{label}'])
        spawn_hero_footprint_pad(label, bx0, bx1, by0, by1)
        px = bx0 + plaque_dx
        py = cy + plaque_dy
        gpz = ground_z(px, py)
        city.box((px, py, gpz + 14.0), (24, 24, 28), IRON)
        city.spar((px, py, gpz + 24.0), (px, py, gpz + 186.0), 6.0, IRON, n=8)
        city.box((px, py, gpz + 278.0), (14, 14, 12), GOLD)
        mount_wall_plaque(px, py, gpz + 230.0, plaque, w=250.0, h=86.0)
        building_catalog.append((bid, plaque, street, bx0, bx1, by0, by1, zb, zt))

    place_crafted_hero('C3-B01', 'Hero_StateHouse',      'MASSACHUSETTS STATE HOUSE', 'Beacon & Joy St.',    lm3.build_massachusetts_state_house, 8750.0,   600.0, 1080.0, plaque_dx=-190.0, plaque_dy=-880.0)
    place_crafted_hero('C3-B02', 'Hero_PembertonPavilion','PEMBERTON PAVILION',        'Pemberton Sq.',       lm3.build_pemberton_pavilion,        1880.0,  2350.0,  580.0, plaque_dx=-110.0, plaque_dy= 580.0)
    place_crafted_hero('C3-B03', 'Hero_BowdoinChurch',   'BOWDOIN STREET CHURCH',     'Bowdoin St.',         lm3.build_bowdoin_st_church,         5230.0,  3550.0,  860.0, plaque_dx=-125.0, plaque_dy=-560.0)
    place_crafted_hero('C3-B04', 'Hero_HancockHouse',    'HANCOCK HOUSE',             'Beacon St.',          lm3.build_hancock_house,             8250.0, -1950.0,  560.0, plaque_dx=-120.0, plaque_dy=-560.0)
    place_crafted_hero('C3-B05', 'Hero_WestChurch',      'WEST CHURCH',               'Cambridge & Lynde',   lm3.build_west_church,              12350.0,  3350.0,  880.0, plaque_dx=-125.0, plaque_dy=-580.0)
    place_crafted_hero('C3-B06', 'Hero_CharlesMeeting',  'CHARLES ST. MEETING HOUSE', 'Charles & Mt. Vernon',lm3.build_charles_st_meeting_house, 15750.0,   400.0,  880.0, plaque_dx=-125.0, plaque_dy=-560.0)

    # ZERO freestanding street or square signposts in the streets (all street & square names live cleanly on the Mariner's Compass!)
    park_plaques = []
    for sx, sy, slabel in park_plaques:
        mount_park_plaque(sx, sy, slabel)

    # =========================================================================
    # 6. BEACON HILL BENCHES, GASLAMPS & SMOOTH WHOLE-TREE BAYER-FADE ELMS!
    # =========================================================================
    bench_spots = [
        # Pemberton Square benches tucked beside lawn edges clear of footpaths!
        (1580,  -360, 90.0), (2520,  -360, 90.0), (1580,   360, -90.0), (2520,   360, -90.0),
        # Louisburg Square benches framing the private oval park walks!
        (11850, -240, 90.0), (12920, -240, 90.0), (11850,  440, -90.0), (12920,  440, -90.0),
        # State House plaza benches flanking the ceremonial staircase!
        (7180,  -520, 0.0),  (7180,  1720, 0.0),
    ]
    for bx, by, byaw in bench_spots:
        lm2.park_bench(city, bx, by, ground_z(bx, by) + 4.0, byaw)

    # Authentic 1840s curb-mounted Beacon Hill gaslamps spaced cleanly every ~20-30 m at street corners & party-wall joints
    # (NEVER doubled up next to houses, NEVER sitting dead-center in front of any doorway or church stairs!)
    lamp_spots = [
        # Row 1 — Somerset St. & Pemberton Sq. curb edge (X=970)
        ( 970, -3620), ( 970, -1100), ( 970,  1100), ( 970,  3460),
        # Row 2 — Bowdoin St. curb edge (X=4050)
        (4050, -3720), (4050, -1250), (4050,  1150), (4050,  2620),
        # Row 3 — Beacon & Joy St. curb + State House plaza steps (X=7420 / 7180)
        (7420, -4920), (7420, -2920), (7180,  -220), (7180,  1420), (7420,  3350),
        # Row 4 — Mt. Vernon St. & Louisburg Sq. curb edge (X=11080)
        (11080, -3950), (11080, -1080), (11080,  1280), (11080,  2500),
        # Row 5 — Charles St. curb edge (X=14580)
        (14580, -3800), (14580, -1350), (14580,  1550), (14580,  3340),
    ]
    # Automated spacing check: guarantee no two Beacon Hill gaslamps are ever cluttered within 12 m of each other!
    for i in range(len(lamp_spots)):
        for j in range(i + 1, len(lamp_spots)):
            d_ll = math.hypot(lamp_spots[i][0] - lamp_spots[j][0], lamp_spots[i][1] - lamp_spots[j][1])
            assert d_ll >= 1200.0, f'Chunk3 lamps {lamp_spots[i]} and {lamp_spots[j]} too close ({d_ll:.0f}cm)!'
    for lx, ly in lamp_spots:
        build_at_z(ground_z(lx, ly), lambda m, lx_=lx, ly_=ly: m.fixture(lx_, ly_, 0, 56))

    # Reuse Chunk #2's smooth whole-tree Bayer-fade materials (M_B1840_TreeCut + MI_B1840_Tree_*_Cut)!
    tree_keys = [k for k in ('Tree_Verdant', 'Tree_Elm', 'Tree_Pine') if k in prop_cat and E.does_asset_exist(prop_cat[k]['mesh'])]
    tree_cut_mis = {}
    for tk in tree_keys:
        mi_p = root + f'/MI_B1840_{tk}_Cut'
        if E.does_asset_exist(mi_p):
            tree_cut_mis[tk] = E.load_asset(mi_p)

    def place_tree(idx, tx, ty, height_cm, kind_key=None):
        if not tree_keys:
            return
        k = kind_key if (kind_key and kind_key in tree_keys) else tree_keys[idx % len(tree_keys)]
        mesh = E.load_asset(prop_cat[k]['mesh'])
        if not mesh:
            return
        b = mesh.get_bounding_box()
        sc = height_cm / max(1.0, b.max.z - b.min.z)
        lz = ground_z(tx, ty) - b.min.z * sc - 22.0
        spawn_mesh(f'Tree_C3_{idx:02d}_{k}', mesh, tree_cut_mis.get(k), (tx, ty, lz), rot=(0, 0, rng.uniform(0, 360)),
                   scale=(sc, sc, sc), shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Tree'])

    tree_spots = [
        # Pemberton Square Courtyard mature elms (well clear of square plaques!)
        (1520,   640, 1240, 'Tree_Elm'),
        (2580,   640, 1280, 'Tree_Verdant'),
        (2580,  -640, 1220, 'Tree_Elm'),
        # State House ceremonial hillside framing elms (flanking the golden dome!)
        (7360,  2140, 1320, 'Tree_Elm'),
        (7380, -1080, 1260, 'Tree_Verdant'),
        (9650,  2380, 1360, 'Tree_Pine'),
        (9650, -1250, 1280, 'Tree_Elm'),
        # Louisburg Square Oval Park historic elms & evergreens!
        (11780,  780, 1300, 'Tree_Elm'),
        (12980,  780, 1260, 'Tree_Verdant'),
        (12980, -580, 1320, 'Tree_Elm'),
        (11820, -640, 1180, 'Tree_Pine'),
        # Beacon Hill West Slope & scenic Charles River ridge treeline (lush horizon behind Charles St. & churches!)
        (16950,  4600, 1420, 'Tree_Elm'),
        (16950,  2800, 1380, 'Tree_Elm'),
        (16950,  1100, 1360, 'Tree_Pine'),
        (16950,  -450, 1340, 'Tree_Verdant'),
        (16950, -1900, 1360, 'Tree_Elm'),
        (16950, -3500, 1400, 'Tree_Pine'),
        (17850,  3700, 1460, 'Tree_Verdant'),
        (17850,  1950, 1420, 'Tree_Elm'),
        (17850,   200, 1480, 'Tree_Pine'),
        (17850, -1250, 1380, 'Tree_Elm'),
        (17850, -2750, 1420, 'Tree_Verdant'),
        (17850, -4300, 1440, 'Tree_Elm'),
        # North & South wooded Beacon Hill border trees (closing off bare street horizons!)
        ( 6800,  5600, 1380, 'Tree_Elm'),
        ( 9800,  5700, 1420, 'Tree_Verdant'),
        (12800,  5600, 1400, 'Tree_Pine'),
        ( 7200, -5600, 1380, 'Tree_Verdant'),
        (10400, -5700, 1420, 'Tree_Elm'),
        (13400, -5600, 1400, 'Tree_Pine'),
    ]
    for sx, sy, slabel in park_plaques:
        for tx, ty, th, tk in tree_spots:
            d_st = math.hypot(sx - tx, sy - ty)
            assert d_st >= 520.0, f'Chunk3 Plaque {slabel} ({sx},{sy}) too close ({d_st:.0f}cm) to tree ({tx},{ty})!'
    for tidx, (tx, ty, th, tk) in enumerate(tree_spots):
        place_tree(tidx, tx, ty, th, tk)

    # Automated NPC-vs-bench / lamp clearance audit (ZERO NPCs walking over benches or through lamps!)
    npc_routes_c3 = [
        ( 520, -3600,  520,  3200),   # Tremont / Somerset St.
        (3500, -3600, 3500,  3800),   # Bowdoin St.
        (6620, -2800, 6620,  3600),   # Joy St. & State House Plaza
        (10300, -3600, 10300, 3600),  # Mt. Vernon St.
        (13920, -2800, 13920, 3600),  # Charles St.
        (1100,     0,  3100,    0),   # Pemberton Sq. promenade
        (11250,   100, 13500,  100),  # Louisburg Sq. promenade
        (11100, -2850, 13600, -2850), # Acorn Street cobblestone lane!
    ]
    def pt_seg_dist(px, py, ax, ay, bx, by):
        dx, dy = bx - ax, by - ay
        l2 = dx * dx + dy * dy
        if l2 < 1e-3:
            return math.hypot(px - ax, py - ay)
        t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / l2))
        return math.hypot(px - (ax + t * dx), py - (ay + t * dy))

    for ax, ay, bx, by in npc_routes_c3:
        for bnx, bny, _ in bench_spots:
            d = pt_seg_dist(bnx, bny, ax, ay, bx, by)
            assert d >= 105.0, f'Chunk3 NPC route ({ax},{ay})->({bx},{by}) clips bench ({bnx},{bny}) d={d:.0f}cm!'
        for lx, ly in lamp_spots:
            d = pt_seg_dist(lx, ly, ax, ay, bx, by)
            assert d >= 85.0, f'Chunk3 NPC route ({ax},{ay})->({bx},{by}) clips lamp ({lx},{ly}) d={d:.0f}cm!'

    # =========================================================================
    # 7. NANITE 3D MESHY GRASS & WILDFLOWERS IN PEMBERTON SQ. & LOUISBURG SQ.!
    # =========================================================================
    grass_keys = ('Grass_UnrealCluster', 'Grass_Realistic', 'Grass_Daisies', 'Grass_TallMeadow')
    grass_buckets = {k: [] for k in grass_keys}
    grass_meshes = {}
    grass_mis = {}
    grass_min_z = {}
    for gkey in grass_keys:
        if gkey in prop_cat and E.does_asset_exist(prop_cat[gkey]['mesh']):
            gm = E.load_asset(prop_cat[gkey]['mesh'])
            mi = E.load_asset(root + f'/MI_B1840_{gkey}') if E.does_asset_exist(root + f'/MI_B1840_{gkey}') else None
            if gm and mi:
                grass_meshes[gkey] = gm
                grass_mis[gkey] = mi
                grass_min_z[gkey] = float(gm.get_bounding_box().min.z)

    def add_grass_xform(gkey, gx, gy, sxy, sz, sink=10.0):
        if gkey not in grass_meshes:
            return
        gz_surf = ground_z(gx, gy) + 3.0
        z_place = gz_surf - grass_min_z[gkey] * sz - sink
        rot = u.Rotator(rng.uniform(-3.0, 3.0), rng.uniform(-3.0, 3.0), rng.uniform(0.0, 360.0))
        grass_buckets[gkey].append(u.Transform(u.Vector(gx, gy, z_place), rot, u.Vector(sxy, sxy, sz)))

    # Scatter lush 3D grass & daisies in Pemberton Square (avoiding gravel cross-paths!)
    for gx in range(int(ps_x0 + 55), int(ps_x1 - 55), 130):
        for gy in range(int(ps_y0 + 55), int(ps_y1 - 55), 130):
            jx, jy = gx + rng.uniform(-48, 48), gy + rng.uniform(-48, 48)
            if abs(jy) < 215.0 or (1845.0 < jx < 2255.0):
                continue
            rpick = rng.random()
            if rpick < 0.55:
                sc = rng.uniform(0.68, 1.08)
                add_grass_xform('Grass_UnrealCluster', jx, jy, sc, sc * 0.72, sink=12.0)
            elif rpick < 0.82:
                sc = rng.uniform(0.36, 0.58)
                add_grass_xform('Grass_Realistic', jx, jy, sc, sc * 0.68, sink=13.0)
            else:
                sc = rng.uniform(0.52, 0.82)
                add_grass_xform('Grass_Daisies', jx, jy, sc, sc * 0.88, sink=8.0)

    # Scatter lush 3D grass & daisies in Louisburg Square (avoiding gravel paths & marble statue plinths!)
    for gx in range(int(ls_x0 + 55), int(ls_x1 - 55), 130):
        for gy in range(int(ls_y0 + 55), int(ls_y1 - 55), 130):
            jx, jy = gx + rng.uniform(-48, 48), gy + rng.uniform(-48, 48)
            if (-115.0 < jy < 315.0) or (12170.0 < jx < 12590.0):
                continue
            if math.hypot(jx - 12380.0, jy + 520.0) < 165.0 or math.hypot(jx - 12380.0, jy - 720.0) < 165.0:
                continue
            rpick = rng.random()
            if rpick < 0.52:
                sc = rng.uniform(0.68, 1.08)
                add_grass_xform('Grass_UnrealCluster', jx, jy, sc, sc * 0.72, sink=12.0)
            elif rpick < 0.78:
                sc = rng.uniform(0.36, 0.58)
                add_grass_xform('Grass_Realistic', jx, jy, sc, sc * 0.68, sink=13.0)
            else:
                sc = rng.uniform(0.54, 0.86)
                add_grass_xform('Grass_Daisies', jx, jy, sc, sc * 0.92, sink=8.0)

    # Tall meadow reeds hugging tree roots inside Pemberton Square & Louisburg Square
    for tx, ty, th, tk in tree_spots:
        if (ps_x0 < tx < ps_x1 and ps_y0 < ty < ps_y1) or (ls_x0 < tx < ls_x1 and ls_y0 < ty < ls_y1):
            for k in range(5):
                ang = k * (2.0 * math.pi / 5.0) + rng.uniform(-0.3, 0.3)
                jx, jy = tx + 115.0 * math.cos(ang), ty + 115.0 * math.sin(ang)
                add_grass_xform('Grass_TallMeadow', jx, jy, rng.uniform(0.38, 0.56), rng.uniform(0.34, 0.50), sink=10.0)

    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    total_grass = 0
    for gkey, xforms in grass_buckets.items():
        if gkey not in grass_meshes or not xforms:
            continue
        ga = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 0, 0))
        ga.set_actor_label(f'BeaconHill3D_{gkey}')
        ga.static_mesh_component.set_static_mesh(None)
        ga.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
        handles = sds.k2_gather_subobject_data_for_instance(ga)
        sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0], new_class=u.InstancedStaticMeshComponent))
        ism = ga.get_component_by_class(u.InstancedStaticMeshComponent)
        assert ism
        ism.set_static_mesh(grass_meshes[gkey])
        ism.set_material(0, grass_mis[gkey])
        ism.set_mobility(u.ComponentMobility.STATIC)
        ism.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        ism.set_cast_shadow(False)
        props(ism, lighting_channels=u.LightingChannels(True, True, False), bounds_scale=2.2)
        try:
            ism.add_instances(xforms, False, True)
        except Exception:
            for xf in xforms:
                ism.add_instance(xf, True)
        total_grass += len(xforms)
    u.log(f'TOTAL CHUNK #3 NANITE 3D GRASS INSTANCES: {total_grass}')

    # Automated building-to-building overlap audit!
    for i in range(len(building_catalog)):
        bi = building_catalog[i]
        for j in range(i + 1, len(building_catalog)):
            bj = building_catalog[j]
            ox = min(bi[4], bj[4]) - max(bi[3], bj[3])
            oy = min(bi[6], bj[6]) - max(bi[5], bj[5])
            if ox > 20.0 and oy > 20.0:
                u.log_warning(f'CHUNK3 BUILDING OVERLAP: {bi[0]} {bi[1]} vs {bj[0]} {bj[1]} (ox={ox:.0f}, oy={oy:.0f})')

    # Write single-source-of-truth Chunk #3 building catalog!
    tsv_path = Path(__file__).resolve().parent.parent / 'Content' / 'Study' / 'Boston1840' / 'chunk3_buildings.tsv'
    tsv_path.parent.mkdir(parents=True, exist_ok=True)
    tsv_lines = ['#ID\tName\tStreet\tx0\tx1\ty0\ty1\tz_base\tz_top']
    for bid, bname, bst, bx0, bx1, by0, by1, zb, zt in building_catalog:
        tsv_lines.append(f'{bid}\t{bname}\t{bst}\t{bx0:.1f}\t{bx1:.1f}\t{by0:.1f}\t{by1:.1f}\t{zb:.1f}\t{zt:.1f}')
    tsv_path.write_text('\n'.join(tsv_lines) + '\n', encoding='utf-8')

    # Compile & spawn Chunk #3 ground, city, and 4K landmark plaques!
    spawn_mesh('Chunk3_Ground', ground_w.build('SM_B1840_C3_Ground'), ward_mat, (0, 0, 0),
               shadow=False, collide=True, ch0=True, ch1=True, bounds=2.2)
    spawn_mesh('Chunk3_WardCity', city.build('SM_B1840_C3_City'), ward_mat, (0, 0, 0),
               shadow=True, collide=True, ch0=True, ch1=True, bounds=2.2)
    if street_sign_mesh.tri:
        spawn_mesh('Chunk3_Plaques', street_sign_mesh.build('SM_B1840_C3_Signs'), chunk3_sign_mat, (0, 0, 0),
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
    # 8. PREVIEW CAMERAS FOR DAY + DUSK VERIFICATION OF EVERY CHUNK #3 LANDMARK & SQUARE!
    # =========================================================================
    preview_cams = [
        ('Cam_C3_01_StateHouse',     ( 2650,   600, ground_z(4150) + 1540), (0.0,  -1.2, 0.0)),
        ('Cam_C3_02_PembertonSq',    ( -950,   150, ground_z(   0) + 1080), (0.0, -15.0, 0.0)),
        ('Cam_C3_03_BowdoinChurch',  ( 1050,  3550, ground_z(1550) + 1320), (0.0,  -6.5, 0.0)),
        ('Cam_C3_04_HancockHouse',   ( 4750, -1950, ground_z(4750) + 1140), (0.0, -14.0, 0.0)),
        ('Cam_C3_05_LouisburgSq',    ( 8550,   100, ground_z(8550) + 1160), (0.0, -14.5, 0.0)),
        ('Cam_C3_06_WestChurch',     ( 7350,  3350, ground_z(8650) + 1480), (0.0,  -1.5, 0.0)),
        ('Cam_C3_07_CharlesMeeting', (11450,   400, ground_z(12050)+ 1360), (0.0,  -5.5, 0.0)),
    ]
    for idx, (cname, cloc, crot) in enumerate(preview_cams):
        cam = actors.spawn_actor_from_class(u.CameraActor, u.Vector(*cloc), u.Rotator(*crot))
        cam.set_actor_label(cname)
        cam.camera_component.set_field_of_view(48.0)
        props(cam.camera_component, constrain_aspect_ratio=False)
        if idx == 0:
            levels.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation(), 'None')

    ps = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(6620, 600, ground_z(6620) + 90))
    ps.set_actor_label('Chunk3_Start_StateHousePlaza')

    actors.select_nothing()
    assert levels.save_current_level()
    u.log(f'TRUE 1840s BOSTON CHUNK #3 built cleanly at {dest} ({len(ward.lamps)} lamps, {len(tree_spots)} 3D trees, {total_grass} 3D grass, {len(building_catalog)} cataloged buildings)')


if __name__ == '__main__':
    main()
