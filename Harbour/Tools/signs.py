"""Bespoke 1600s-1700s Boston building sign geometry, 3D mounting hardware, and Unreal material."""
from math import sin, cos, radians
from pathlib import Path
from boston_mesh import Wharf, IRON, OAK, STONE, GOLD, FRONT
from sign_art import CELLS, ATLAS_W, ATLAS_H

BARK = 20  # Matches ward.BARK (Street.hlsl id 20)

# Collects all textured sign faces across the chapter into one draw-call mesh.
faces = None


def reset():
    global faces
    faces = Wharf(1742)


def add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=4.6):
    """Add a shaped, double-sided sign face (mapped to key in T_BostonSigns) with subtle 3D depth."""
    assert faces is not None, 'Call signs.reset() before placing signs'
    cx, cy, cw, ch = CELLS[key]
    # Inset half-texel to guarantee zero bleeding between atlas cells.
    u0 = (cx + 0.5) / ATLAS_W
    u1 = (cx + cw - 0.5) / ATLAS_W
    v0 = (cy + 0.5) / ATLAS_H
    v1 = (cy + ch - 0.5) / ATLAS_H

    rad = radians(yaw_deg)
    # Local right (+Y) and outward normal (-X) rotated around Z by yaw_deg.
    ny = cos(rad)
    nx = sin(rad)
    out_x = -cos(rad)
    out_y = sin(rad)

    hw, hh = w * 0.5, h * 0.5

    def emit(offset_d, flip_normal=False):
        ox = x + out_x * offset_d
        oy = y + out_y * offset_d
        bl = (ox - nx * hw, oy - ny * hw, z - hh)
        br = (ox + nx * hw, oy + ny * hw, z - hh)
        tr = (ox + nx * hw, oy + ny * hw, z + hh)
        tl = (ox - nx * hw, oy - ny * hw, z + hh)
        if not flip_normal:
            pts = [bl, br, tr, tl]
            uvs = [(u0 * 256., v1 * 256.), (u1 * 256., v1 * 256.),
                   (u1 * 256., v0 * 256.), (u0 * 256., v0 * 256.)]
            out = (out_x, out_y, 0.)
        else:
            pts = [br, bl, tl, tr]
            uvs = [(u0 * 256., v1 * 256.), (u1 * 256., v1 * 256.),
                   (u1 * 256., v0 * 256.), (u0 * 256., v0 * 256.)]
            out = (-out_x, -out_y, 0.)
        faces.face(pts, uvs, (w, h), 0, 0.5, out)

    emit(thickness * 0.5, False)
    if thickness > 0.5:
        emit(-thickness * 0.5, True)


def _rotated_slab(hw, x, y, z, depth, w, h, yaw_deg, kind):
    """Solid 3D wooden core aligned with a possibly angled signboard."""
    rad = radians(yaw_deg)
    ny, nx = cos(rad), sin(rad)
    ox, oy = -cos(rad), sin(rad)
    hd, hw2, hh = depth * 0.5, w * 0.5, h * 0.5

    def pt(sd, sw, sh):
        return (x + ox * sd * hd + nx * sw * hw2,
                y + oy * sd * hd + ny * sw * hw2,
                z + sh * hh)

    # Emit 4 perimeter edges + front/back caps
    for s in (-1, 1):
        hw.sheet([pt(s, -1, -1), pt(s, 1, -1), pt(s, 1, 1), pt(s, -1, 1)],
                 (ox * s, oy * s, 0.), kind)
        hw.sheet([pt(-1, s, -1), pt(1, s, -1), pt(1, s, 1), pt(-1, s, 1)],
                 (nx * s, ny * s, 0.), kind)
        hw.sheet([pt(-1, -1, s), pt(1, -1, s), pt(1, 1, s), pt(-1, 1, s)],
                 (0., 0., float(s)), kind)


def mount_hanging_iron(hw, wall_x, y, arm_z, sign_x, sign_z, w, h, key,
                       yaw_deg=0.0, ornate=False, core_kind=OAK,
                       core_w=0.56, core_h=0.54, chain_span=0.24):
    """Wrought-iron wall bracket with brace, finial, hanging rings/chains, solid timber core & sign."""
    with hw.fittings():
        # Vertical forged iron wall plate bolted to facade
        hw.box((wall_x - 3, y, arm_z - 8), (6, 12, 68), IRON)
        for dz in (-30, 18):
            hw.spar((wall_x - 5, y, arm_z + dz), (wall_x - 9, y, arm_z + dz), 2.4, IRON, n=6)
        # Main horizontal forged bracket arm projecting out past sign
        arm_end = sign_x - 22
        hw.spar((wall_x - 3, y, arm_z), (arm_end, y, arm_z), 3.6, IRON, n=6)
        # Forged spear/ball finial at tip
        hw.spar((arm_end, y, arm_z), (arm_end - 11, y, arm_z), 5.2, IRON, 1.5, n=6)
        # Diagonal braces up and down to wall
        hw.spar((wall_x - 3, y, arm_z + 44), (sign_x + 12, y, arm_z), 2.6, IRON, n=5)
        hw.spar((wall_x - 3, y, arm_z - 34), (sign_x + 26, y, arm_z), 2.4, IRON, n=5)
        if ornate:
            # Decorative wrought-iron top scroll & gilt finial above arm
            for i in range(6):
                t0, t1 = i / 6., (i + 1) / 6.
                p0 = (wall_x - 10 - t0 * (wall_x - sign_x), y, arm_z + 18 * sin(t0 * 3.14159))
                p1 = (wall_x - 10 - t1 * (wall_x - sign_x), y, arm_z + 18 * sin(t1 * 3.14159))
                hw.spar(p0, p1, 1.9, IRON, n=4)
            hw.spar((sign_x, y, arm_z), (sign_x, y, arm_z + 18), 2.4, GOLD, 1.2, n=6)
        # Crossbar parallel to the signboard + twin short hanging iron chains
        rad = radians(yaw_deg)
        ny, nx = cos(rad), sin(rad)
        bar_span = w * chain_span
        for side in (-1, 1):
            bx = sign_x + nx * side * bar_span
            by = y + ny * side * bar_span
            hw.spar((sign_x, y, arm_z), (bx, by, arm_z), 2.6, IRON, n=5)
            # Short iron suspension chain extending cleanly into top edge of board
            top_z = sign_z + h * 0.28
            hw.spar((bx, by, arm_z), (bx, by, top_z), 1.9, IRON, n=5)
            hw.spar((bx - 2, by, arm_z - 5), (bx + 2, by, arm_z - 5), 3.6, IRON, n=6)
        # Inset solid wooden core aligned with the signboard
        _rotated_slab(hw, sign_x, y, sign_z, 4.2, w * core_w, h * core_h, yaw_deg, core_kind)
    add_plate(key, sign_x, y, sign_z, w, h, yaw_deg=yaw_deg, thickness=5.2)


def mount_hanging_yardarm(hw, wall_x, y, arm_z, sign_x, sign_z, w, h, key, yaw_deg=0.0):
    """Nautical timber yardarm bracket with iron bands & hemp rope strops (Sailmaker)."""
    with hw.fittings():
        # Heavy oak spar beam & angled timber knee brace
        hw.spar((wall_x, y, arm_z), (sign_x - 24, y, arm_z), 6.2, OAK, 4.4, n=8)
        hw.spar((wall_x, y, arm_z - 46), (sign_x + 14, y, arm_z - 2), 4.6, OAK, n=6)
        # Iron collar straps
        for ox in (wall_x - 14, sign_x + 10, sign_x - 18):
            hw.spar((ox + 2, y, arm_z), (ox - 2, y, arm_z), 6.6, IRON, n=8)
        # Cross spar & hemp rope hangers
        rad = radians(yaw_deg)
        ny, nx = cos(rad), sin(rad)
        bar_span = w * 0.24
        hw.spar((sign_x - nx * (bar_span + 10), y - ny * (bar_span + 10), arm_z),
                (sign_x + nx * (bar_span + 10), y + ny * (bar_span + 10), arm_z), 3.4, OAK, n=6)
        for side in (-1, 1):
            bx = sign_x + nx * side * bar_span
            by = y + ny * side * bar_span
            hw.spar((bx, by, arm_z), (bx, by, sign_z + h * 0.30), 2.1, BARK, n=5)
        _rotated_slab(hw, sign_x, y, sign_z, 4.4, w * 0.58, h * 0.56, yaw_deg, OAK)
    add_plate(key, sign_x, y, sign_z, w, h, yaw_deg=yaw_deg, thickness=5.4)


def mount_lintel(hw, x, y, z, w, h, key, core_h_frac=0.44, core_w_frac=0.76, corbels=True):
    """Compact shaped wooden lintel/fascia plaque mounted cleanly above a doorway."""
    with hw.fittings():
        hw.box((x + 3.2, y, z), (5.5, w * core_w_frac, h * core_h_frac), OAK)
        if corbels:
            for side in (-1, 1):
                cy = y + side * w * 0.30
                hw.box((x + 10, cy, z - h * core_h_frac * 0.45), (18, 8, 12), OAK)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def mount_wall_plaque(hw, x, y, z, w, h, key):
    """Flush vertical framed shop plaque mounted directly on a wall pier (Bindery)."""
    with hw.fittings():
        hw.box((x + 3.0, y, z), (5.0, w * 0.56, h * 0.78), OAK)
        for sy in (-1, 1):
            for sz in (-1, 1):
                hw.spar((x + 1, y + sy * w * 0.25, z + sz * h * 0.36),
                        (x - 2, y + sy * w * 0.25, z + sz * h * 0.36), 1.8, GOLD, n=6)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def mount_stone_tablet(hw, x, y, z, w, h, key):
    """Carved Georgian limestone & slate civic frieze tablet (Customs, Town House)."""
    with hw.fittings():
        hw.box((x + 3.5, y, z), (6.5, w * 0.84, h * 0.48), STONE)
        # Subtle stone sill molding beneath the tablet
        hw.box((x + 1.0, y, z - h * 0.26), (11, w * 0.90, 4.5), STONE)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def mount_notice_header(hw, x, y, z, w, h, key):
    """Carved weathered-oak pediment header tucked cleanly on top of a public notice board."""
    with hw.fittings():
        hw.box((x + 3.2, y, z - 2), (5.5, w * 0.78, h * 0.34), OAK)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def mount_interior_rope(hw, x, y, z, w, h, key, beam_z=432):
    """Weathered loft timber plank suspended by twin hemp ropes from upper beam (Sail Loft)."""
    with hw.fittings():
        hw.box((x + 3.2, y, z), (5.2, w * 0.78, h * 0.48), OAK)
        for side in (-1, 1):
            ry = y + side * w * 0.34
            hw.spar((x + 3, ry, z + h * 0.22), (x + 22, ry + side * 8, beam_z), 2.1, BARK, n=5)
            hw.spar((x + 22, ry + side * 8, beam_z), (x + 26, ry + side * 8, beam_z), 4.5, IRON, n=6)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def mount_interior_wall(hw, x, y, z, w, h, key, backing_w=0.72, backing_h=0.58, cord=False):
    """Carved tavern overmantel crest or framed printer's broadside plaque."""
    with hw.fittings():
        hw.box((x + 3.4, y, z), (5.8, w * backing_w, h * backing_h), OAK)
        if cord:
            pin_z = z + h * 0.46
            hw.spar((x + 6, y, pin_z), (x + 1, y, pin_z), 3.2, GOLD, n=6)
            for side in (-1, 1):
                hw.spar((x + 3, y, pin_z), (x + 3, y + side * w * 0.34, z + h * 0.28), 1.3, BARK, n=4)
    add_plate(key, x, y, z, w, h, yaw_deg=0.0, thickness=0.4)


def import_textures(tools):
    """Import T_BostonSigns (sRGB RGBA) and T_BostonSigns_M (linear masks) into /Game/Study."""
    import unreal as u
    from dock import root, props, E

    assets = u.AssetToolsHelpers.get_asset_tools()
    src = tools.parent / 'SourceArt'
    loaded = {}
    for name, is_srgb, comp in [
        ('T_BostonSigns', True, u.TextureCompressionSettings.TC_DEFAULT),
        ('T_BostonSigns_M', False, u.TextureCompressionSettings.TC_MASKS),
    ]:
        png = src / f'{name}.png'
        assert png.exists(), f'Missing {png} — run Tools/sign_art.py first'
        task = props(
            u.AssetImportTask(),
            filename=str(png),
            destination_path=root,
            automated=True,
            save=True,
            replace_existing=True,
            factory=u.TextureFactory(),
        )
        assets.import_asset_tasks([task])
        tex = E.load_asset(root + '/' + name)
        assert tex, f'Failed to import {name}'
        props(
            tex,
            srgb=is_srgb,
            compression_settings=comp,
            filter=u.TextureFilter.TF_TRILINEAR,
            never_stream=True,
        )
        E.save_loaded_asset(tex, False)
        loaded[name] = tex
    return loaded['T_BostonSigns'], loaded['T_BostonSigns_M']


def material(tools):
    """Build or rebuild M_ChapterSigns using Signs.hlsl and the imported sign atlases."""
    import unreal as u
    from dock import root, props, E, M

    col_tex, mat_tex = import_textures(tools)
    name = 'M_ChapterSigns'
    path = root + '/' + name
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, u.Material, u.MaterialFactoryNew()
        )
    props(m, two_sided=True, blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=0.45)

    def node(kind, x, y, **kwargs):
        return props(M.create_material_expression(m, getattr(u, 'MaterialExpression' + kind), x, y), **kwargs)

    args = dict(
        UV=node('TextureCoordinate', -1000, 0, coordinate_index=0),
        Pos=node('WorldPosition', -1000, 180),
        ColorMap=node('TextureObject', -1000, -240, texture=col_tex),
        MatMap=node('TextureObject', -1000, -480, texture=mat_tex),
    )
    vec = u.CustomMaterialOutputType.CMOT_FLOAT3
    one = u.CustomMaterialOutputType.CMOT_FLOAT1
    outputs = [
        ('Light', vec, 'EMISSIVE_COLOR'),
        ('Relief', vec, 'NORMAL'),
        ('Metal', one, 'METALLIC'),
        ('Rough', one, 'ROUGHNESS'),
        ('Cut', one, 'OPACITY_MASK'),
    ]
    n = node(
        'Custom', -520, 0,
        code=(tools / 'Signs.hlsl').read_text(),
        description='1700s Boston building signs',
        output_type=vec,
        inputs=[props(u.CustomInput(), input_name=k) for k in args],
        additional_outputs=[props(u.CustomOutput(), output_name=k, output_type=t) for k, t, _ in outputs],
    )
    for key, val in args.items():
        assert M.connect_material_expressions(val, '', n, key), key
    for pin, _, dest in [('', vec, 'BASE_COLOR'), *outputs]:
        assert M.connect_material_property(n, pin, getattr(u.MaterialProperty, 'MP_' + dest)), dest
    assert E.save_loaded_asset(m, False)
    return m
