"""Build True 1840s Boston — Chunk #4 (/Game/Study/Boston1840_Chunk4):
West End, Bulfinch Triangle & Canal Depots!

Built to the approved Chunk #1-#3 visual & automated-validation standard:
  - 6 100% handcrafted, watertight 3D landmarks from the real 1840 Boston map:
      1. American House (#9 — 1835 Hanover St. 5-story grand granite hotel)
      2. National Theatre (#16 — 1836 Portland & Travers St. Greek Revival playhouse)
      3. Leverett Street Jail (1822 Alexander Parris rusticated Quincy granite prison)
      4. Green Street Church (1826 West End red-brick sanctuary & soaring white steeple)
      5. Massachusetts General Hospital — 1821 Bulfinch granite building & Ether Dome
      6. Boston & Lowell Railroad Depot (1835 Causeway St. terminal & iron rail tracks)
  - Authentic residential West End Federal brick rowhouses (zero shop signs on private homes!),
    with period commerce strictly on Hanover St., Merrimac St. & Causeway Depot Inn
  - Hospital Green manicured waterfront lawn with wrought-iron fence, 1840s compacted dirt &
    river-pebble walks (PARK_GRAVEL), Nanite 3D Meshy grass & daisies, and whole-tree Bayer-fade elms
  - Clear SingleLayerWater Charles River with granite seawall embankment & TWO walkable 1840s
    timber-and-granite pile bridges: Canal Bridge (1809) & Lowell R.R. / Warren Bridge (1828)
  - Zero freestanding street signs (all street names live on the Mariner's Compass),
    clean curb-mounted gaslamps (>= 12 m spacing, zero entrance blockage), and NoCollision
    profile persistence on sky/weather/pads/plaques!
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
    Wharf, BRICK, STONE, SLATE, WOOD, OAK, IRON, GREEN, GOLD,
    D_GEORGIAN_W, D_CIVIC_W, D_GLAZED_W, D_TAVERN_W, D_BRACED_W,
    C_NATIVE, C_WALNUT, C_OXBLOOD, C_NAVY, C_BLACK, C_GREEN,
)
import ward
from ward import Ward, PAVING, RED, BLUE, SAGE
import timber_mesh
import signs
import boston_1840_landmarks as lm1
import boston_1840_landmarks_chunk2 as lm2
import boston_1840_landmarks_chunk4 as lm4
import boston_1840_chunk4_signs as c4_signs

SOIL = 25
GRASS = 26
BRICK_WALK = 27
FOOTPRINT = 28
PARK_GRAVEL = 32


def ground_z(x: float, y: float = 0.0) -> float:
    """Flat West End, Bulfinch Triangle (filled Mill Pond) & Causeway St. waterfront basin (Z=0)."""
    return 0.0


def load_prop_catalog() -> dict:
    p = tools / 'boston_1840_prop_catalog.json'
    if p.exists():
        return json.loads(p.read_text(encoding='utf-8'))
    return {}


def main():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    dest = root + '/Boston1840_Chunk4'

    if E.does_asset_exist(dest):
        assert levels.load_level(dest)
        existing = list(actors.get_all_level_actors())
        if existing:
            actors.destroy_actors(existing)
    else:
        assert levels.new_level(dest)

    ward.lamps.clear()
    ward.leaves = Wharf(1841)
    ward.smoke = Wharf(1845)
    signs.reset()

    # Reuse verified Retina materials from Chunks #1-#3!
    sky_mpc = E.load_asset(root + '/MPC_BostonSky')
    cam_mpc = E.load_asset(root + '/MPC_Boston1840Cam')
    ward_mat = E.load_asset(root + '/M_Boston1840_Ward')
    hero_mat = E.load_asset(root + '/M_Boston1840_HeroDoor')
    deck_mat = E.load_asset(root + '/M_ChapterDeck')
    water_mat = E.load_asset(root + '/M_Boston1840_Water')
    water_mesh = E.load_asset(root + '/SM_TidalGrid')
    weather_mat = E.load_asset(root + '/M_Boston1840_Weather')
    weather_mesh = E.load_asset(root + '/SM_ChapterWeather')
    sky_dome_mat = E.load_asset(root + '/M_ChapterSkyDome')
    sun_mat = E.load_asset(root + '/M_ChapterSun')
    moon_mat = E.load_asset(root + '/M_ChapterMoon')
    sphere = E.load_asset('/Engine/BasicShapes/Sphere')
    assert ward_mat and hero_mat and water_mat and sky_mpc and cam_mpc, 'Run Chunk #1 & #2 first!'

    # Refresh M_Boston1840_Ward (with flat-district StreetCut) & M_Boston1840_HeroDoor (OPAQUE, NO StreetCut/CutMask!)
    def refresh_ward_shader(mat, strip_cutaway=False):
        code = (tools / 'Boston1840.hlsl').read_text()
        start = code.index('// A tiny room')
        end = code.index('} else if(id==8.)', start)
        code = code[:start] + (tools / 'Shops1840.hlsl').read_text() + code[end:]
        if strip_cutaway:
            cut_i = code.index('// Full-Street South Cutaway:')
            code = code[:cut_i] + 'return col;\n'
        else:
            code = code.replace('// The sky has', (tools / 'Street1840.hlsl').read_text() + '\n// The sky has')
        custom_node = M.get_material_property_input_node(mat, u.MaterialProperty.MP_BASE_COLOR)
        if custom_node and isinstance(custom_node, u.MaterialExpressionCustom):
            custom_node.set_editor_property('code', code)
            M.layout_material_expressions(mat)
            E.save_loaded_asset(mat, False)
            u.log(f'Refreshed HLSL on {mat.get_name()} cleanly (strip_cutaway={strip_cutaway})')

    refresh_ward_shader(ward_mat, strip_cutaway=False)
    refresh_ward_shader(hero_mat, strip_cutaway=True)

    # Ensure M_B1840_TreeCut & its MI instances have bUsedWithNanite=True so trees never fall back to default material!
    tree_cut_mat = E.load_asset(root + '/M_B1840_TreeCut') if E.does_asset_exist(root + '/M_B1840_TreeCut') else None
    if tree_cut_mat:
        try:
            tree_cut_mat.set_editor_property('used_with_nanite', True)
            M.recompile_material(tree_cut_mat)
            E.save_loaded_asset(tree_cut_mat, False)
        except Exception as exc:
            u.log_warning(f'Could not set used_with_nanite on M_B1840_TreeCut: {exc}')
        for tk in ('Tree_Elm', 'Tree_Verdant', 'Tree_Pine'):
            mip = root + f'/MI_B1840_{tk}_Cut'
            if E.does_asset_exist(mip):
                mi_a = E.load_asset(mip)
                if mi_a:
                    E.save_loaded_asset(mi_a, False)

    # Build Chunk #4 dedicated 4K Retina landmark & commercial plaque atlas + material (two_sided=True!)
    def build_chunk4_signs_mat():
        png_path = tools.parent / 'SourceArt/Boston1840/T_B1840_Chunk4Signs.png'
        c4_signs.generate_atlas(png_path)
        tpath = root + '/Boston1840/Textures/T_B1840_Chunk4Signs'
        task = props(
            u.AssetImportTask(),
            filename=str(png_path),
            destination_path=root + '/Boston1840/Textures',
            destination_name='T_B1840_Chunk4Signs',
            automated=True, save=True, replace_existing=True,
            factory=u.TextureFactory(),
        )
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        tex = E.load_asset(tpath)
        assert tex, 'Failed to import T_B1840_Chunk4Signs'
        props(tex, srgb=True, compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
              filter=u.TextureFilter.TF_TRILINEAR, never_stream=True)
        E.save_loaded_asset(tex, False)

        mpath = root + '/M_B1840_Chunk4Signs'
        if E.does_asset_exist(mpath):
            m = E.load_asset(mpath)
            M.delete_all_material_expressions(m)
        else:
            m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_B1840_Chunk4Signs', root, u.Material, u.MaterialFactoryNew())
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
        cut = n('Custom', -420, 220, code=cut_hlsl, description='SignCut4', output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                inputs=[props(u.CustomInput(), input_name=k) for k in ('Pos', 'StreetCut')])
        assert M.connect_material_expressions(pos_w, '', cut, 'Pos')
        assert M.connect_material_expressions(sc_p, '', cut, 'StreetCut')
        assert M.connect_material_property(sample, 'RGB', u.MaterialProperty.MP_BASE_COLOR)
        glow = n('Multiply', -320, 40)
        assert M.connect_material_expressions(sample, 'RGB', glow, 'A')
        assert M.connect_material_expressions(n('Constant', -500, 90, r=0.24), '', glow, 'B')
        assert M.connect_material_property(glow, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert M.connect_material_property(n('Constant', -320, 140, r=0.45), '', u.MaterialProperty.MP_ROUGHNESS)
        assert M.connect_material_property(cut, '', u.MaterialProperty.MP_OPACITY_MASK)
        M.layout_material_expressions(m)
        assert E.save_loaded_asset(m, False)
        return m

    chunk4_sign_mat = build_chunk4_signs_mat()
    prop_cat = load_prop_catalog()
    rng = random.Random(184440)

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
    # 1. DYNAMIC 3D SKY, SUN, MOON & WEATHER (IDENTICAL TO CHUNKS #1-#3)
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
    # 2. WEST END COBBLESTONE BASIN, HOSPITAL GREEN, CHARLES RIVER & BRIDGES!
    # =========================================================================
    ground_w = Ward(1844)
    city = Ward(1845)
    street_sign_mesh = Wharf(1846)
    hero_pad_counter = [0]
    building_catalog = []

    def add_flat_rect(x0, x1, y0, y1, z=0.0, finish=PAVING):
        if x1 <= x0 or y1 <= y0:
            return
        ground_w.face(
            [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), finish, 0.5, (0, 0, 1),
        )

    def add_footprint_pad(x0, x1, y0, y1):
        add_flat_rect(x0, x1, y0, y1, z=5.2, finish=FOOTPRINT)

    def spawn_hero_footprint_pad(label, x0, x1, y0, y1):
        idx = hero_pad_counter[0]
        hero_pad_counter[0] += 1
        pad_w = Ward(1940 + idx)
        pad_w.face(
            [(x0, y0, 5.5), (x1, y0, 5.5), (x1, y1, 5.5), (x0, y1, 5.5)],
            [(0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)],
            (x1 - x0, y1 - y0), FOOTPRINT, 0.5, (0, 0, 1),
        )
        pad_mesh = pad_w.build(f'SM_B1840_C4_HeroPad_{idx}')
        pa, _ = spawn_mesh(f'HeroPad_{label}', pad_mesh, ward_mat, (0, 0, 0),
                           shadow=False, collide=False, ch0=True, ch1=True, bounds=1.5,
                           tags=['Boston1840HeroPad', f'HeroKey:{label}'])
        pa.set_actor_hidden_in_game(True)

    # Playable West End & Bulfinch Triangle cobblestones (X = -3800 .. 14850) + lush north/south verges!
    add_flat_rect(-3800.0, 14850.0, -12500.0, 12500.0, z=0.0, finish=PAVING)
    add_flat_rect(-3800.0, 14850.0,   5050.0, 14500.0, z=2.5, finish=GRASS)
    add_flat_rect(-3800.0, 14850.0, -14500.0, -4950.0, z=2.5, finish=GRASS)

    # Heavy Quincy Granite Causeway Seawall Embankment along the Charles River shoreline (X = 14850)!
    # Main wall top sits flush at Z = 0 cm (level with cobblestones); raised granite coping & iron railing stop
    # cleanly at BOTH bridgehead granite abutment piers so stone NEVER pokes through oak bridge planks!
    ground_w.box((14850.0, 0.0, -112.0), (140.0, 25000.0, 224.0), STONE)
    # Deep gravelly Charles River bed beneath the clear SingleLayerWater (X = 14850 .. 25500)
    add_flat_rect(14850.0, 25500.0, -14500.0, 14500.0, z=-195.0, finish=SOIL)
    # Distant East Cambridge / Charlestown green shorebank across the river (X = 18520 .. 26500)!
    add_flat_rect(18520.0, 26500.0, -14500.0, 14500.0, z=6.0, finish=GRASS)
    ground_w.box((18520.0, 0.0, -109.0), (140.0, 25000.0, 228.0), STONE)

    # Clear SingleLayerWater Charles River surface (reusing Chunk #1/#2's SM_TidalGrid + M_Boston1840_Water!)
    if water_mesh and water_mat:
        spawn_mesh('CharlesRiver_Water', water_mesh, water_mat, (16680.0, 0.0, -56.0),
                   scale=(1.45, 4.6, 1.0), shadow=False, collide=False, ch0=True, ch1=True, bounds=3.0)

    # --- A) TWO WALKABLE 1840s TIMBER-PILE CHARLES RIVER BRIDGES (REAL LONG-WHARF OAK DECK PLANKS!) ---
    bridge_j = timber_mesh.Joinery(1848)
    bridge_openings = [(-120.0, 286.0), (3540.0, 286.0)]

    def build_river_bridge(y_center: float, x_start: float, x_end: float, width: float = 560.0):
        # Individual 29 cm transverse multi-toned weathered oak deck planks spanning cleanly between
        # the Boston seawall abutment (x_start) and East Cambridge stone bank (x_end) — ZERO stone clipping!
        b_len = x_end - x_start
        b_cx = 0.5 * (x_start + x_end)
        half_w = width * 0.5
        plank_w = 29.0
        n_planks = int(round(b_len / plank_w))
        actual_pw = b_len / float(max(1, n_planks))
        for i in range(n_planks):
            px = x_start + (i + 0.5) * actual_pw
            bridge_j.board((px, y_center, 0.0), timber_mesh.Y, timber_mesh.X,
                           width, actual_pw - 1.5, 11.0, 1.0, timber_mesh.DECK)
        # Matching Quincy granite bridgehead abutment piers at all 4 bridge corners so wooden handrails
        # terminate cleanly INTO solid granite piers (never poking into brick or seawall coping!)
        rail_x0, rail_x1 = x_start + 26.0, x_end - 26.0
        rail_len = rail_x1 - rail_x0
        rail_cx = 0.5 * (rail_x0 + rail_x1)
        for sy in (-half_w + 14.0, half_w - 14.0):
            ry = y_center + sy
            for pier_x in (x_start - 4.0, x_end + 4.0):
                ground_w.box((pier_x, ry, 62.0), (54.0, 54.0, 124.0), STONE)
                ground_w.box((pier_x, ry, 130.0), (66.0, 66.0, 16.0), STONE)
                ground_w.box((pier_x, ry, 144.0), (20.0, 20.0, 14.0), GOLD)
            # Heavy longitudinal oak curb beam & timber bridge rails cleanly spanned pier-to-pier!
            bridge_j.board((rail_cx, ry, 12.0), timber_mesh.X, timber_mesh.Y,
                           rail_len, 22.0, 16.0, 1.0, timber_mesh.GIRDER)
            bridge_j.board((rail_cx, ry, 92.0), timber_mesh.X, timber_mesh.Y,
                           rail_len, 16.0, 13.0, 0.9, timber_mesh.GIRDER)
            bridge_j.board((rail_cx, ry, 54.0), timber_mesh.X, timber_mesh.Y,
                           rail_len, 12.0, 10.0, 0.8, timber_mesh.GIRDER)
            n_posts = max(2, int(round(rail_len / 220.0)))
            for k in range(1, n_posts):
                rx = rail_x0 + rail_len * (k / float(n_posts))
                bridge_j.board((rx, ry, 56.0), timber_mesh.Z, timber_mesh.X,
                               92.0, 18.0, 18.0, 0.9, timber_mesh.POST)
        # Heavy timber pile bents & round weathered oak pilings descending cleanly into the Charles River!
        px = x_start + 320.0
        while px < x_end - 160.0:
            bridge_j.board((px, y_center, -20.0), timber_mesh.Y, timber_mesh.X,
                           width + 36.0, 32.0, 26.0, 1.0, timber_mesh.GIRDER)
            for dy_p in (-half_w * 0.88, -half_w * 0.30, half_w * 0.30, half_w * 0.88):
                bridge_j.cylinder((px, y_center + dy_p, -118.0), 21.0, 192.0, timber_mesh.POST, n=12, lip=1.2)
            px += 420.0

    # 1. Canal Bridge (Craigie's Bridge, 1809) at Y = -120
    build_river_bridge(-120.0, 14850.0, 18450.0, width=560.0)
    # 2. Warren Bridge (1828) at Y = +3540 (clean weathered oak toll bridge, zero stray metal bars!)
    build_river_bridge(3540.0, 14850.0, 18450.0, width=560.0)

    # Exact interval-clipped granite seawall coping & iron waterfront safety railing (ZERO encroachment into bridgeheads!)
    for s0, s1 in lm2._fence_intervals(-12400.0, 12400.0, bridge_openings):
        seg_len = s1 - s0
        ym = 0.5 * (s0 + s1)
        ground_w.box((14830.0, ym, 8.0), (88.0, seg_len, 16.0), STONE)
    for s0, s1 in lm2._fence_intervals(-4800.0, 4800.0, bridge_openings):
        seg_len = s1 - s0
        ym = 0.5 * (s0 + s1)
        ground_w.box((14830.0, ym, 38.0), (26.0, seg_len, 44.0), STONE)
        ground_w.box((14830.0, ym, 92.0), (12.0, seg_len, 10.0), IRON)
        n_bars = max(1, int(round((seg_len - 36.0) / 60.0)))
        for k in range(n_bars + 1):
            py = s0 + 18.0 + (seg_len - 36.0) * (k / float(max(1, n_bars)))
            ground_w.spar((14830.0, py, 58.0), (14830.0, py, 104.0), 4.2, IRON, n=6)

    # --- B) HOSPITAL GREEN & WEST END PARK LAWN (Row 4 South: X = 11380 .. 13680, Y = -4650 .. -2900) ---
    # Aligned flush with MGH's front portico (X = 11380) & leaving a clean 3.6 m walkable lane beside MGH (-2900..-2540)!
    hg_x0, hg_x1, hg_y0, hg_y1 = 11380.0, 13680.0, -4650.0, -2900.0
    add_flat_rect(hg_x0, hg_x1, hg_y0, hg_y1, z=3.0, finish=GRASS)
    # 1840s compacted dirt & river-pebble cross-walkways through Hospital Green!
    add_flat_rect(hg_x0 - 20.0, hg_x1 + 20.0, -3955.0, -3595.0, z=4.5, finish=PARK_GRAVEL)
    add_flat_rect(12350.0, 12710.0, hg_y0 - 20.0, hg_y1 + 20.0, z=4.5, finish=PARK_GRAVEL)
    # Low weathered slate walk edging along Hospital Green paths
    for sy_b in (-3963.0, -3587.0):
        ground_w.box((11865.0, sy_b, 4.0), (960.0, 16.0, 8.0), SLATE)
        ground_w.box((13195.0, sy_b, 4.0), (960.0, 16.0, 8.0), SLATE)

    # Exact interval-clipped wrought-iron Hospital Green fence (4 granite corner piers, ZERO overhang, pillared gates on all 4 sides!)
    lm2.iron_fence_rect(city, hg_x0, hg_x1, hg_y0, hg_y1,
                        gaps_x0=[(-3775.0, 220.0)], gaps_x1=[(-3775.0, 220.0)],
                        gaps_y0=[(12530.0, 220.0)], gaps_y1=[(12530.0, 220.0)])

    # Red-brick sidewalks with sleek 8 cm granite curbs along West End & Bulfinch Triangle rows!
    def add_sidewalk_strip(x_front, y0, y1, depth=215.0):
        x0, x1 = x_front - depth, x_front + 18.0
        add_flat_rect(x0, x1, y0, y1, z=4.5, finish=BRICK_WALK)
        ground_w.box((x0 - 8.0, 0.5 * (y0 + y1), 4.0), (18.0, y1 - y0, 8.0), STONE)

    for x_f, y0, y1 in [
        (1250, -4820, -2180), (1250,  1420, 4880),
        (4320, -4820, -2180), (4320, -1580, 1060), (4320, 3600, 4520),
        (7700, -4880, -3100), (7700,  -480, 1300), (7700, 3830, 4730),
        (11350,  340,  2100),
    ]:
        add_sidewalk_strip(x_f, y0, y1)

    # =========================================================================
    # 3. PLAQUE & BUILDING HELPERS (ZERO STREET SIGNS, ZERO SIGNS ON PRIVATE HOMES!)
    # =========================================================================
    def mount_wall_plaque(x: float, y: float, pz: float, label: str, w: float = 220.0, h: float = 84.0):
        if label not in c4_signs.CELLS:
            return
        cx, cy, cw, ch = c4_signs.CELLS[label]
        u0 = (cx + 1.0) / c4_signs.ATLAS_W
        u1 = (cx + cw - 1.0) / c4_signs.ATLAS_W
        v0 = (cy + 1.0) / c4_signs.ATLAS_H
        v1 = (cy + ch - 1.0) / c4_signs.ATLAS_H
        hw, hh = w * 0.5, h * 0.5
        city.box((x, y, pz), (5.0, w * 0.96, h * 0.92), IRON)
        bx = x - 3.8
        pts = [(bx, y - hw, pz - hh), (bx, y + hw, pz - hh), (bx, y + hw, pz + hh), (bx, y - hw, pz + hh)]
        uvs = [(u0 * 256.0, v1 * 256.0), (u1 * 256.0, v1 * 256.0),
               (u1 * 256.0, v0 * 256.0), (u0 * 256.0, v0 * 256.0)]
        street_sign_mesh.face(pts, uvs, (w, h), 0, 0.5, (-1.0, 0.0, 0.0))

    def build_townhouse(bx, by, bw, fl, col, trm, rf, dr, bid, plaque_label, street_name, side_windows=(True, True)):
        depth = min(bw, 630.0)
        city.home(bx, by, bw, fl, col, '', trm, rf, door=dr, side_windows=side_windows)
        if plaque_label:
            mount_wall_plaque(bx - 18.0, by, 305.0, plaque_label, w=228.0, h=86.0)
        add_footprint_pad(bx - 10.0, bx + depth + 10.0, by - bw * 0.5 - 2.0, by + bw * 0.5 + 2.0)
        catalog_name = plaque_label if plaque_label else f'{street_name} Residence'
        building_catalog.append((bid, catalog_name, street_name,
                                 bx, bx + depth, by - bw * 0.5, by + bw * 0.5, 0.0, fl * 303.0))

    # =========================================================================
    # 4. WEST END RESIDENTIAL BRICK ROWHOUSES & HANOVER/BULFINCH/CAUSEWAY SHOPS!
    # =========================================================================
    townhouses = [
        # Row 1 — Hanover St. & Bowdoin Square (true zero-gap flush Boston brick rowhouse terraces!)
        (1250, -4270, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C4-R1-1', '',                       'Hanover St.'),
        (1250, -3450, 820, 3, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C4-R1-2', '',                       'Hanover St.'),
        (1250, -2630, 820, 3, BRICK, GREEN, False, (D_GLAZED_W,   C_GREEN),   'C4-R1-3', 'HANOVER ST. APOTHECARY', 'Hanover St.'),
        (1250,  1880, 820, 3, BRICK, BLUE,  False, (D_GLAZED_W,   C_NAVY),    'C4-R1-4', 'HANOVER ST. DRY GOODS',  'Hanover St.'),
        (1250,  2700, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C4-R1-5', '',                       'Bowdoin Sq.'),
        (1250,  3520, 820, 3, BRICK, GREEN, False, (D_TAVERN_W,   C_NATIVE),  'C4-R1-6', 'BOWDOIN SQ. TAVERN',     'Bowdoin Sq.'),
        (1250,  4330, 800, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C4-R1-7', '',                       'Bowdoin Sq.'),
        # Row 2 — Portland St., Merrimac St. & Bulfinch Triangle (zero-gap connected brick rowhouses!)
        (4320, -4280, 820, 4, BRICK, RED,   False, (D_GEORGIAN_W, C_OXBLOOD), 'C4-R2-1', '',                       'Merrimac St.'),
        (4320, -3460, 820, 3, BRICK, BLUE,  True,  (D_GEORGIAN_W, C_NAVY),    'C4-R2-2', '',                       'Merrimac St.'),
        (4320, -2640, 820, 4, BRICK, SAGE,  False, (D_GEORGIAN_W, C_WALNUT),  'C4-R2-3', '',                       'Merrimac St.'),
        (4320, -1120, 820, 3, BRICK, GREEN, False, (D_BRACED_W,   C_NATIVE),  'C4-R2-4', 'MERRIMAC HARNESS SHOP',  'Merrimac & Friend'),
        (4320,  -300, 820, 4, BRICK, BLUE,  True,  (D_GEORGIAN_W, C_BLACK),   'C4-R2-5', '',                       'Portland St.'),
        (4320,   520, 820, 4, BRICK, RED,   False, (D_GEORGIAN_W, C_OXBLOOD), 'C4-R2-6', '',                       'Portland St.'),
        (4320,  4060, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_NAVY),    'C4-R2-7', '',                       'Travers St.'),
        # Row 3 — Leverett St., Green St. & Chambers St. (zero-gap connected West End brick residences!)
        (7700, -4380, 820, 3, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C4-R3-1', '',                       'Chambers St.'),
        (7700, -3560, 820, 4, BRICK, RED,   True,  (D_GEORGIAN_W, C_OXBLOOD), 'C4-R3-2', '',                       'Chambers St.'),
        (7700,   -20, 820, 4, BRICK, BLUE,  False, (D_GEORGIAN_W, C_NAVY),    'C4-R3-3', '',                       'Green St.'),
        (7700,   800, 820, 3, BRICK, SAGE,  True,  (D_GEORGIAN_W, C_WALNUT),  'C4-R3-4', '',                       'Leverett St.'),
        (7700,  4280, 820, 4, BRICK, RED,   False, (D_GEORGIAN_W, C_OXBLOOD), 'C4-R3-5', '',                       'Leverett St.'),
        # Row 4 — Causeway St. between MGH & Boston & Lowell R.R. Depot (zero-gap flush!)
        (11350,  780, 820, 3, BRICK, BLUE,  False, (D_GEORGIAN_W, C_BLACK),   'C4-R4-1', '',                       'Causeway St.'),
        (11350, 1600, 820, 3, BRICK, RED,   True,  (D_TAVERN_W,   C_NATIVE),  'C4-R4-2', 'CAUSEWAY DEPOT INN',     'Causeway St.'),
    ]
    for idx_t, t_spec in enumerate(townhouses):
        bx, by, bw = t_spec[0], t_spec[1], t_spec[2]
        y0_t, y1_t = by - bw * 0.5, by + bw * 0.5
        has_left = any(
            j != idx_t and abs(o[0] - bx) < 120.0 and abs((o[1] + o[2] * 0.5) - y0_t) < 160.0
            for j, o in enumerate(townhouses)
        )
        has_right = any(
            j != idx_t and abs(o[0] - bx) < 120.0 and abs((o[1] - o[2] * 0.5) - y1_t) < 160.0
            for j, o in enumerate(townhouses)
        )
        build_townhouse(*t_spec, side_windows=(not has_left, not has_right))

    # =========================================================================
    # 5. ALL 6 HANDCRAFTED, AUDIT-VERIFIED 1840 WEST END & BULFINCH LANDMARKS!
    # =========================================================================
    def place_crafted_hero(bid, label, plaque, street, builder_fn, cx, cy, plaque_dx=-130.0, plaque_dy=-600.0):
        hw, (bx0, bx1, by0, by1, zb, zt) = builder_fn(cx, cy, 0.0, 0.0)
        occ = lm1.audit_landmark_openings(hw, label)
        assert not occ, 'Landmark door/window occlusion:\n' + '\n'.join(occ)
        mesh = hw.build(f'SM_B1840_C4_{label}')
        spawn_mesh(label, mesh, hero_mat, (0, 0, 0),
                   shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Hero', f'HeroKey:{label}'])
        spawn_hero_footprint_pad(label, bx0, bx1, by0, by1)
        px = bx0 + plaque_dx
        py = cy + plaque_dy
        city.box((px, py, 14.0), (24, 24, 28), IRON)
        city.spar((px, py, 24.0), (px, py, 186.0), 6.0, IRON, n=8)
        city.box((px, py, 278.0), (14, 14, 12), GOLD)
        mount_wall_plaque(px, py, 230.0, plaque, w=250.0, h=86.0)
        building_catalog.append((bid, plaque, street, bx0, bx1, by0, by1, zb, zt))

    place_crafted_hero('C4-B01', 'Hero_AmericanHouse',  'AMERICAN HOUSE',        'Hanover St.',            lm4.build_american_house,  1920.0,  -350.0, plaque_dx=-125.0, plaque_dy=-780.0)
    place_crafted_hero('C4-B02', 'Hero_NationalTheatre','NATIONAL THEATRE',      'Portland & Travers St.', lm4.build_national_theatre,5120.0,  2380.0, plaque_dx=-135.0, plaque_dy=-600.0)
    place_crafted_hero('C4-B03', 'Hero_LeverettJail',   'LEVERETT STREET JAIL',  'Leverett St.',           lm4.build_leverett_jail,   8580.0,  2640.0, plaque_dx=-125.0, plaque_dy=-600.0)
    place_crafted_hero('C4-B04', 'Hero_GreenStChurch',  'GREEN STREET CHURCH',   'Green & Chambers St.',   lm4.build_green_st_church, 8600.0, -1820.0, plaque_dx=-130.0, plaque_dy=-540.0)
    place_crafted_hero('C4-B05', 'Hero_MGHBulfinch',    'MASS. GENERAL HOSPITAL','Allen & Blossom St.',    lm4.build_mgh_bulfinch,   12360.0, -1480.0, plaque_dx=-165.0, plaque_dy=-820.0)
    place_crafted_hero('C4-B06', 'Hero_LowellDepot',    'BOSTON & LOWELL DEPOT', 'Causeway & Lowell St.',  lm4.build_lowell_rr_depot,12420.0,  3540.0, plaque_dx=-135.0, plaque_dy=-720.0)

    # ZERO freestanding street signs (all street & bridge names live cleanly on the Mariner's Compass!)
    park_plaques = []

    # =========================================================================
    # 6. HOSPITAL GREEN BENCHES, CLEAN CURB GASLAMPS & WHOLE-TREE BAYER-FADE ELMS!
    # =========================================================================
    bench_spots = [
        # Hospital Green peaceful patient/visitor benches tucked along gravel walks!
        (11920, -4120, 90.0), (13140, -4120, 90.0), (11920, -3420, -90.0), (13140, -3420, -90.0),
        # Causeway St. Charles River waterfront benches overlooking the river & bridges!
        (14560, -2450, 180.0), (14560, -1250, 180.0), (14560, 1050, 180.0), (14560, 2250, 180.0),
    ]
    for bx, by, byaw in bench_spots:
        lm2.park_bench(city, bx, by, 4.0, byaw)

    # Authentic 1840s curb-mounted gaslamps placed ONLY at street corners, party-wall joints & bridge heads
    # (NEVER doubled up next to houses, NEVER sitting dead-center in front of any doorway or church stairs!)
    lamp_spots = [
        # Row 1 — Hanover St. & Bowdoin Sq. curb (X=970)
        (  970, -3920), (  970, -1880), (  970,  1120), (  970,  3170),
        # Row 2 — Merrimac & Portland St. curb (X=4050)
        ( 4050, -3930), ( 4050, -1880), ( 4050,   170), ( 4050,  1410), ( 4050,  4560),
        # Row 3 — Chambers, Green & Leverett St. curb (X=7420)
        ( 7420, -3990), ( 7420,  -420), ( 7420,  1560), ( 7420,  3640),
        # Row 4 — Causeway St., Hospital Green & Depot forecourt curb (X=11080)
        (11080, -4580), (11080, -2740), (11080,   260), (11080,  2280),
        # Row 5 — Charles River Embankment & Canal / Warren Bridges (staggered waterfront lanterns!)
        (14580, -3450), (14580,  -450), (14580,  3180),
        (16550,  -360), (18250,   120),
        (16550,  3300), (18250,  3780),
    ]
    for i in range(len(lamp_spots)):
        for j in range(i + 1, len(lamp_spots)):
            d_ll = math.hypot(lamp_spots[i][0] - lamp_spots[j][0], lamp_spots[i][1] - lamp_spots[j][1])
            assert d_ll >= 1200.0, f'Chunk4 lamps {lamp_spots[i]} and {lamp_spots[j]} too close ({d_ll:.0f}cm)!'
    for lx, ly in lamp_spots:
        city.fixture(lx, ly, 0, 56)

    # Smooth whole-tree Bayer-fade elms & pines (M_B1840_TreeCut + MI_B1840_Tree_*_Cut)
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
        lz = -b.min.z * sc - 22.0
        spawn_mesh(f'Tree_C4_{idx:02d}_{k}', mesh, tree_cut_mis.get(k), (tx, ty, lz), rot=(0, 0, rng.uniform(0, 360)),
                   scale=(sc, sc, sc), shadow=True, collide=True, ch0=True, ch1=True, bounds=1.8,
                   tags=['Boston1840Tree'])

    tree_spots = [
        # Hospital Green stately elms & evergreens overlooking MGH & Charles River!
        (11820, -4320, 1300, 'Tree_Elm'),
        (13240, -4320, 1340, 'Tree_Verdant'),
        (11820, -3220, 1260, 'Tree_Pine'),
        (13240, -3220, 1320, 'Tree_Elm'),
        # Green Street Church & MGH ceremonial avenue framing elms
        ( 7360, -2820, 1260, 'Tree_Elm'),
        ( 7360,  -820, 1280, 'Tree_Verdant'),
        (11020,  -280, 1320, 'Tree_Elm'),
        # East Cambridge & Charlestown far-shore river treeline (dense wooded horizon across Charles River!)
        (19300, -4700, 1500, 'Tree_Elm'),
        (19300, -3500, 1460, 'Tree_Verdant'),
        (19300, -2300, 1440, 'Tree_Pine'),
        (19300, -1100, 1480, 'Tree_Verdant'),
        (19300,   100, 1460, 'Tree_Elm'),
        (19300,  1300, 1500, 'Tree_Pine'),
        (19300,  2500, 1460, 'Tree_Elm'),
        (19300,  3700, 1480, 'Tree_Verdant'),
        (19300,  4900, 1500, 'Tree_Pine'),
        (20350, -4100, 1560, 'Tree_Verdant'),
        (20350, -2900, 1520, 'Tree_Elm'),
        (20350, -1700, 1540, 'Tree_Pine'),
        (20350,  -500, 1560, 'Tree_Elm'),
        (20350,   700, 1540, 'Tree_Verdant'),
        (20350,  1900, 1560, 'Tree_Elm'),
        (20350,  3100, 1520, 'Tree_Pine'),
        (20350,  4300, 1560, 'Tree_Verdant'),
        (21250, -3400, 1600, 'Tree_Pine'),
        (21250, -1200, 1620, 'Tree_Verdant'),
        (21250,  1100, 1600, 'Tree_Elm'),
        (21250,  3400, 1620, 'Tree_Pine'),
        # North & South West End green border trees
        ( 5800,  5800, 1400, 'Tree_Elm'),
        ( 9600,  5800, 1440, 'Tree_Verdant'),
        (13200,  5800, 1420, 'Tree_Pine'),
        ( 6000, -5800, 1400, 'Tree_Verdant'),
        ( 9800, -5800, 1440, 'Tree_Elm'),
        (13400, -5800, 1420, 'Tree_Pine'),
    ]
    for tidx, (tx, ty, th, tk) in enumerate(tree_spots):
        place_tree(tidx, tx, ty, th, tk)

    # Automated NPC-vs-bench / lamp clearance audit!
    npc_routes_c4 = [
        (  520, -3800,   520,  3800),   # Hanover St.
        ( 3500, -3800,  3500,  3800),   # Merrimac & Portland St.
        ( 6620, -3800,  6620,  3800),   # Chambers, Green & Leverett St.
        (10300, -3800, 10300,  3800),   # Blossom & Causeway St.
        (14180, -3800, 14180,  3200),   # Causeway Waterfront Promenade
        (11300, -3775, 13750, -3775),   # Hospital Green gravel walk
        (14600,  -120, 18100,  -120),   # Canal Bridge promenade
        (14600,  3540, 18100,  3540),   # Lowell R.R. / Warren Bridge
    ]
    def pt_seg_dist(px, py, ax, ay, bx, by):
        dx, dy = bx - ax, by - ay
        l2 = dx * dx + dy * dy
        if l2 < 1e-3:
            return math.hypot(px - ax, py - ay)
        t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / l2))
        return math.hypot(px - (ax + t * dx), py - (ay + t * dy))

    for ax, ay, bx, by in npc_routes_c4:
        for bnx, bny, _ in bench_spots:
            d = pt_seg_dist(bnx, bny, ax, ay, bx, by)
            assert d >= 105.0, f'Chunk4 NPC route ({ax},{ay})->({bx},{by}) clips bench ({bnx},{bny}) d={d:.0f}cm!'
        for lx, ly in lamp_spots:
            d = pt_seg_dist(lx, ly, ax, ay, bx, by)
            assert d >= 85.0, f'Chunk4 NPC route ({ax},{ay})->({bx},{by}) clips lamp ({lx},{ly}) d={d:.0f}cm!'

    # =========================================================================
    # 7. NANITE 3D MESHY GRASS & WILDFLOWERS IN HOSPITAL GREEN!
    # =========================================================================
    grass_keys = ('Grass_UnrealCluster', 'Grass_Realistic', 'Grass_Daisies', 'Grass_TallMeadow')
    grass_buckets = {k: [] for k in grass_keys}
    grass_meshes, grass_mis, grass_min_z = {}, {}, {}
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
        z_place = 3.0 - grass_min_z[gkey] * sz - sink
        rot = u.Rotator(rng.uniform(-3.0, 3.0), rng.uniform(-3.0, 3.0), rng.uniform(0.0, 360.0))
        grass_buckets[gkey].append(u.Transform(u.Vector(gx, gy, z_place), rot, u.Vector(sxy, sxy, sz)))

    for gx in range(int(hg_x0 + 55), int(hg_x1 - 55), 130):
        for gy in range(int(hg_y0 + 55), int(hg_y1 - 55), 130):
            jx, jy = gx + rng.uniform(-48, 48), gy + rng.uniform(-48, 48)
            if (-3990.0 < jy < -3560.0) or (12315.0 < jx < 12745.0):
                continue
            rpick = rng.random()
            if rpick < 0.54:
                sc = rng.uniform(0.68, 1.08)
                add_grass_xform('Grass_UnrealCluster', jx, jy, sc, sc * 0.72, sink=12.0)
            elif rpick < 0.80:
                sc = rng.uniform(0.36, 0.58)
                add_grass_xform('Grass_Realistic', jx, jy, sc, sc * 0.68, sink=13.0)
            else:
                sc = rng.uniform(0.54, 0.86)
                add_grass_xform('Grass_Daisies', jx, jy, sc, sc * 0.90, sink=8.0)

    for tx, ty, th, tk in tree_spots:
        if hg_x0 < tx < hg_x1 and hg_y0 < ty < hg_y1:
            for k in range(5):
                ang = k * (2.0 * math.pi / 5.0) + rng.uniform(-0.3, 0.3)
                add_grass_xform('Grass_TallMeadow', tx + 115.0 * math.cos(ang), ty + 115.0 * math.sin(ang),
                                rng.uniform(0.38, 0.56), rng.uniform(0.34, 0.50), sink=10.0)

    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    total_grass = 0
    for gkey, xforms in grass_buckets.items():
        if gkey not in grass_meshes or not xforms:
            continue
        ga = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 0, 0))
        ga.set_actor_label(f'WestEnd3D_{gkey}')
        ga.set_actor_enable_collision(False)
        ga.static_mesh_component.set_static_mesh(None)
        ga.static_mesh_component.set_collision_profile_name('NoCollision')
        ga.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
        handles = sds.k2_gather_subobject_data_for_instance(ga)
        sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0], new_class=u.InstancedStaticMeshComponent))
        ism = ga.get_component_by_class(u.InstancedStaticMeshComponent)
        assert ism
        ism.set_static_mesh(grass_meshes[gkey])
        ism.set_material(0, grass_mis[gkey])
        ism.set_mobility(u.ComponentMobility.STATIC)
        ism.set_collision_profile_name('NoCollision')
        ism.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        ism.set_cast_shadow(False)
        props(ism, lighting_channels=u.LightingChannels(True, True, False), bounds_scale=2.2)
        try:
            ism.add_instances(xforms, False, True)
        except Exception:
            for xf in xforms:
                ism.add_instance(xf, True)
        total_grass += len(xforms)
    u.log(f'TOTAL CHUNK #4 NANITE 3D GRASS INSTANCES: {total_grass}')

    # Automated building-to-building overlap audit!
    for i in range(len(building_catalog)):
        bi = building_catalog[i]
        for j in range(i + 1, len(building_catalog)):
            bj = building_catalog[j]
            ox = min(bi[4], bj[4]) - max(bi[3], bj[3])
            oy = min(bi[6], bj[6]) - max(bi[5], bj[5])
            assert not (ox > 20.0 and oy > 20.0), f'CHUNK4 BUILDING OVERLAP: {bi[0]} {bi[1]} vs {bj[0]} {bj[1]} (ox={ox:.0f}, oy={oy:.0f})'

    # Write single-source-of-truth Chunk #4 building catalog!
    tsv_path = Path(__file__).resolve().parent.parent / 'Content' / 'Study' / 'Boston1840' / 'chunk4_buildings.tsv'
    tsv_path.parent.mkdir(parents=True, exist_ok=True)
    tsv_lines = ['#ID\tName\tStreet\tx0\tx1\ty0\ty1\tz_base\tz_top']
    for bid, bname, bst, bx0, bx1, by0, by1, zb, zt in building_catalog:
        tsv_lines.append(f'{bid}\t{bname}\t{bst}\t{bx0:.1f}\t{bx1:.1f}\t{by0:.1f}\t{by1:.1f}\t{zb:.1f}\t{zt:.1f}')
    tsv_path.write_text('\n'.join(tsv_lines) + '\n', encoding='utf-8')

    # Compile & spawn Chunk #4 ground, timber bridges, city, and 4K landmark plaques!
    spawn_mesh('Chunk4_Ground', ground_w.build('SM_B1840_C4_Ground'), ward_mat, (0, 0, 0),
               shadow=False, collide=True, ch0=True, ch1=True, bounds=2.2)
    spawn_mesh('Chunk4_TimberBridges', bridge_j.build('SM_B1840_C4_Bridges'), deck_mat, (0, 0, 0),
               shadow=True, collide=True, ch0=True, ch1=True, bounds=2.2)
    spawn_mesh('Chunk4_WardCity', city.build('SM_B1840_C4_City'), ward_mat, (0, 0, 0),
               shadow=True, collide=True, ch0=True, ch1=True, bounds=2.2)
    if street_sign_mesh.tri:
        spawn_mesh('Chunk4_Plaques', street_sign_mesh.build('SM_B1840_C4_Signs'), chunk4_sign_mat, (0, 0, 0),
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
    # 8. PREVIEW CAMERAS FOR DAY + DUSK/GOLDEN VERIFICATION OF EVERY CHUNK #4 LANDMARK!
    # =========================================================================
    preview_cams = [
        ('Cam_C4_01_MGHBulfinch',    ( 8250, -1480, 1280), (0.0,  -6.5, 0.0)),
        ('Cam_C4_02_AmericanHouse',  (-1950,  -350, 1280), (0.0,  -7.5, 0.0)),
        ('Cam_C4_03_NationalTheatre',( 1120,  2380, 1180), (0.0,  -8.8, 0.0)),
        ('Cam_C4_04_LeverettJail',   ( 4750,  2640, 1160), (0.0, -11.5, 0.0)),
        ('Cam_C4_05_GreenStChurch',  ( 3950, -1820, 1340), (0.0,  -7.2, 0.0)),
        ('Cam_C4_06_LowellDepot',    ( 8150,  3540, 1240), (0.0,  -8.5, 0.0)),
        ('Cam_C4_07_CanalBridge',    (12850,  -120, 1180), (0.0, -14.0, 0.0)),
    ]
    for idx, (cname, cloc, crot) in enumerate(preview_cams):
        cam = actors.spawn_actor_from_class(u.CameraActor, u.Vector(*cloc), u.Rotator(*crot))
        cam.set_actor_label(cname)
        cam.camera_component.set_field_of_view(48.0)
        props(cam.camera_component, constrain_aspect_ratio=False)
        if idx == 0:
            levels.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation(), 'None')

    ps = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(10300, -1480, 90))
    ps.set_actor_label('Chunk4_Start_MGHPlaza')

    actors.select_nothing()
    assert levels.save_current_level()
    u.log(f'TRUE 1840s BOSTON CHUNK #4 built cleanly at {dest} ({len(ward.lamps)} lamps, {len(tree_spots)} 3D trees, {total_grass} 3D grass, {len(building_catalog)} cataloged buildings)')


if __name__ == '__main__':
    main()
