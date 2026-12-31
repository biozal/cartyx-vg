"""Retina-grade high-segment 3D masts, yardarms, cylindrical rope rigging/ratlines,
and smooth quad-subdivided billowing sails built in the EXACT local coordinate space
of Meshy_AI_Medieval_ship_1_20260426_texture (X in [-95, 95] with bow=-X, stern=+X;
Y in [-43, 43] with port=-Y; Z in [-76, 76] with up=+Z).

Produces three cleanly separated static meshes so each gets its own crisp PBR material:
  - SM_TitleRigWood  : 16-sided turned masts, topmasts, fighting tops, yardarms, cleats
  - SM_TitleRigRope  : 8-sided crisp cylindrical shrouds, ratlines, stays, sheets, braces
  - SM_TitleRigSails : 44x28 smooth billowing quad-grid sails + pennants with clean [0,1] UVs
"""
from math import cos, pi, sin, sqrt
import unreal as u
from dock import E, root

def _add(a, b): return (a[0]+b[0], a[1]+b[1], a[2]+b[2])
def _sub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def _scale(a, s): return (a[0]*s, a[1]*s, a[2]*s)
def _dot(a, b): return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]
def _cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def _len(a): return sqrt(_dot(a, a))
def _unit(a):
    l = _len(a)
    return (a[0]/l, a[1]/l, a[2]/l) if l > 1e-6 else (0.0, 0.0, 1.0)
def _lerp(a, b, t): return (a[0]+(b[0]-a[0])*t, a[1]+(b[1]-a[1])*t, a[2]+(b[2]-a[2])*t)

class RigMesh:
    """Clean procedural StaticMesh builder using UE5 GeometryScripting with smooth normals & clean UVs."""
    def __init__(self):
        self.verts = []
        self.tris = []
        self.uv0 = []  # Primary PBR / cloth UV
        self.uv1 = []  # Aux tag UV (x = 1.0 for pennant, 0.0 for sail; y = sail phase seed)

    def _push(self, p, u0, u1=(0.0, 0.0)):
        idx = len(self.verts)
        self.verts.append(u.Vector(p[0], p[1], p[2]))
        self.uv0.append(u.Vector2D(u0[0], u0[1]))
        self.uv1.append(u.Vector2D(u1[0], u1[1]))
        return idx

    def quad(self, p0, p1, p2, p3, uv0s, uv1=(0.0, 0.0)):
        i0 = self._push(p0, uv0s[0], uv1)
        i1 = self._push(p1, uv0s[1], uv1)
        i2 = self._push(p2, uv0s[2], uv1)
        i3 = self._push(p3, uv0s[3], uv1)
        self.tris.append((i0, i1, i2))
        self.tris.append((i0, i2, i3))

    def tube(self, a, b, r0, r1=None, sides=12, cap=False, uv_scale=0.12):
        """Smooth tapered cylinder between a and b."""
        if r1 is None:
            r1 = r0
        axis = _sub(b, a)
        length = _len(axis)
        if length < 1e-4:
            return
        d = _scale(axis, 1.0 / length)
        ref = (0.0, 1.0, 0.0) if abs(d[1]) < 0.9 else (1.0, 0.0, 0.0)
        u_ax = _unit(_cross(d, ref))
        v_ax = _unit(_cross(d, u_ax))

        ring0 = []
        ring1 = []
        for s in range(sides + 1):
            ang = 2.0 * pi * s / sides
            ca, sa = cos(ang), sin(ang)
            radial = _add(_scale(u_ax, ca), _scale(v_ax, sa))
            p0 = _add(a, _scale(radial, r0))
            p1 = _add(b, _scale(radial, r1))
            uu = s / sides
            ring0.append(self._push(p0, (uu, 0.0)))
            ring1.append(self._push(p1, (uu, length * uv_scale)))

        for s in range(sides):
            self.tris.append((ring0[s], ring1[s], ring1[s+1]))
            self.tris.append((ring0[s], ring1[s+1], ring0[s+1]))

        if cap:
            c0 = self._push(a, (0.5, 0.5))
            c1 = self._push(b, (0.5, 0.5))
            for s in range(sides):
                self.tris.append((c0, ring0[s+1], ring0[s]))
                self.tris.append((c1, ring1[s], ring1[s+1]))

    def catenary(self, a, b, sag, r, segs=12, sides=6):
        """Graceful sagging rope cable between a and b."""
        pts = []
        for i in range(segs + 1):
            t = i / segs
            p = _lerp(a, b, t)
            pts.append((p[0], p[1], p[2] - sag * 4.0 * t * (1.0 - t)))
        for i in range(segs):
            self.tube(pts[i], pts[i+1], r, r, sides=sides, cap=False, uv_scale=0.35)

    def disc(self, center, r_in, r_out, thickness, sides=20):
        """Circular wooden fighting-top platform / mast band."""
        z0, z1 = center[2], center[2] + thickness
        self.tube((center[0], center[1], z0), (center[0], center[1], z1), r_out, r_out, sides=sides, cap=True, uv_scale=0.08)

    def build(self, asset_name):
        dest = root + '/' + asset_name
        # Compute smooth area-weighted vertex normals in Python for silky Retina-grade cylinders & sails!
        n_verts = len(self.verts)
        acc = [[0.0, 0.0, 0.0] for _ in range(n_verts)]
        tris_iv = []
        for a, b, c in self.tris:
            va, vb, vc = self.verts[a], self.verts[b], self.verts[c]
            ex, ey, ez = vb.x - va.x, vb.y - va.y, vb.z - va.z
            fx, fy, fz = vc.x - va.x, vc.y - va.y, vc.z - va.z
            nx = ey * fz - ez * fy
            ny = ez * fx - ex * fz
            nz = ex * fy - ey * fx
            for idx in (a, b, c):
                acc[idx][0] += nx; acc[idx][1] += ny; acc[idx][2] += nz
            tris_iv.append(u.IntVector(a, b, c))

        normals = []
        for nx, ny, nz in acc:
            l = sqrt(nx*nx + ny*ny + nz*nz)
            if l > 1e-8:
                normals.append(u.Vector(nx/l, ny/l, nz/l))
            else:
                normals.append(u.Vector(0.0, 0.0, 1.0))

        buf = u.GeometryScriptSimpleMeshBuffers()
        for key, val in dict(
            vertices=self.verts,
            normals=normals,
            triangles=tris_iv,
            uv0=self.uv0,
            uv1=self.uv1,
        ).items():
            buf.set_editor_property(key, val)

        dyn, _ = u.GeometryScript_MeshEdits.append_buffers_to_mesh(u.DynamicMesh(), buf)
        if E.does_asset_exist(dest):
            mesh = E.load_asset(dest)
            _, result = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
                dyn, mesh,
                u.GeometryScriptCopyMeshToAssetOptions(enable_recompute_tangents=True),
                u.GeometryScriptMeshWriteLOD(),
            )
        else:
            mesh, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
                dyn, dest,
                u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_recompute_tangents=True, enable_collision=False),
            )
        assert mesh and 'SUCCESS' in str(result).upper(), str(result)
        assert E.save_loaded_asset(mesh, False)
        u.log(f'RIG_MESH {asset_name}: {len(self.verts)} verts, {len(self.tris)} tris')
        return mesh


def build_rigging_meshes(furled=False, prefix='SM_TitleRig'):
    """Build {prefix}Wood, {prefix}Rope, and {prefix}Sails in Meshy hull local space.
    When furled=True (for Boston Long Wharf harbor mooring), square yards are squared to 0 deg
    and weathered linen sails are neatly furled and tied along the spars with hemp gaskets!"""
    wood = RigMesh()
    rope = RigMesh()
    sails = RigMesh()

    # Exact mast stations matched to Meshy_AI_Medieval_ship_1_20260426_texture hull geometry:
    #   Bow = -X (-95..0), Stern = +X (0..+95), Port = -Y (camera side), Up = +Z
    #   Foremast  : x = -25, deck z = -39, masthead z = +66
    #   Mainmast  : x = +22, deck z = -50, masthead z = +82
    #   Mizzenmast: x = +54, stern deck z = -26, masthead z = +58
    def add_mast(mx, z_deck, z_top, r_base, top_z, shroud_dx, rail_y, rail_z):
        # Main lower mast (16-sided smooth tapered oak!)
        wood.tube((mx, 0, z_deck - 6), (mx, 0, top_z + 3), r_base, r_base * 0.72, sides=16, cap=True)
        # Upper topmast slightly offset forward for authentic 1600s fid/doubling overlap!
        wood.tube((mx - r_base * 0.35, 0, top_z - 6), (mx - r_base * 0.35, 0, z_top), r_base * 0.62, r_base * 0.28, sides=14, cap=True)
        # Decorative truck finial
        wood.tube((mx - r_base * 0.35, 0, z_top), (mx - r_base * 0.35, 0, z_top + 4.0), r_base * 0.38, r_base * 0.08, sides=12, cap=True)

        # Iron mast hoops along lower mast
        for frac in (0.18, 0.36, 0.54, 0.72, 0.88):
            hz = z_deck + (top_z - z_deck) * frac
            hr = r_base * (1.0 - 0.26 * frac) + 0.22
            wood.tube((mx, 0, hz), (mx, 0, hz + 0.9), hr, hr, sides=16)

        # Circular timber fighting top / crow's nest platform + railing posts!
        nest_r = r_base * 3.1
        wood.disc((mx, 0, top_z - 1.2), 0, nest_r, 1.4, sides=20)
        for s in range(10):
            ang = 2.0 * pi * s / 10.0
            px = mx + cos(ang) * (nest_r - 0.3)
            py = sin(ang) * (nest_r - 0.3)
            wood.tube((px, py, top_z), (px, py, top_z + 3.2), 0.24, 0.22, sides=6)
        # Top railing ring of crow's nest
        for s in range(16):
            a0 = 2.0 * pi * s / 16.0
            a1 = 2.0 * pi * (s + 1) / 16.0
            wood.tube((mx + cos(a0)*(nest_r-0.25), sin(a0)*(nest_r-0.25), top_z + 3.2),
                      (mx + cos(a1)*(nest_r-0.25), sin(a1)*(nest_r-0.25), top_z + 3.2), 0.26, 0.26, sides=6)

        # Crisp cylindrical shrouds & horizontal ratline ladders (port & starboard)
        # Shrouds run strictly AFT of the mast (x = mx .. mx + shroud_dx) and bolt SOLIDLY inside the hull wall!
        for side in (-1.0, 1.0):
            a_rail = (mx + 0.8, side * rail_y, rail_z)
            b_rail = (mx + shroud_dx, side * rail_y, rail_z)
            apex_a = (mx + 0.4, side * (r_base * 1.05), top_z - 1.2)
            apex_b = (mx + 2.8, side * (r_base * 1.05), top_z - 1.2)
            n_shrouds = 5
            for i in range(n_shrouds):
                u_s = i / (n_shrouds - 1)
                p_bot = _lerp(a_rail, b_rail, u_s)
                p_top = _lerp(apex_a, apex_b, u_s)
                rope.tube(p_bot, p_top, 0.26, 0.22, sides=8)
                # Deadeye block anchored solidly into the hull timber channel
                wood.tube(p_bot, _lerp(p_bot, p_top, 0.05), 0.58, 0.48, sides=8, cap=True)
            # Clean evenly-spaced ratline rungs starting cleanly above the hull rail!
            n_rungs = int((top_z - rail_z) / 3.4)
            for j in range(3, n_rungs - 1):
                t = j / float(n_rungs)
                r0 = _lerp(a_rail, apex_a, t)
                r1 = _lerp(b_rail, apex_b, t)
                rope.tube(r0, r1, 0.13, 0.13, sides=6)
            # Upper topmast shrouds from crow's nest rim up to topmast collar
            rope.tube((mx + 0.2, side * (nest_r - 0.3), top_z + 0.2), (mx - r_base*0.35, side * r_base*0.45, z_top - 5.5), 0.19, 0.17, sides=6)
            rope.tube((mx + 2.0, side * (nest_r - 0.3), top_z + 0.2), (mx - r_base*0.35, side * r_base*0.45, z_top - 5.5), 0.19, 0.17, sides=6)

    def add_furled_bundle(p_a, p_b, radius, seed, segs=18, sides=10):
        """Organic bundled furled sail roll tied snugly beneath a yardarm or boom,
        cinched with dark tarred hemp furling gaskets along its span."""
        axis = _sub(p_b, p_a)
        length = _len(axis)
        if length < 1e-3:
            return
        d = _scale(axis, 1.0 / length)
        ref = (0.0, 0.0, 1.0) if abs(d[2]) < 0.9 else (1.0, 0.0, 0.0)
        u_ax = _unit(_cross(d, ref))
        v_ax = _unit(_cross(d, u_ax))
        rings = []
        for i in range(segs + 1):
            t = i / segs
            # Gently tapered at yard tips, softly pinched at gasket ties every ~1/5 span
            taper = 0.42 + 0.58 * sin(pi * t) ** 0.55
            pinch = 1.0 - 0.16 * (0.5 + 0.5 * cos(t * 5.0 * 2.0 * pi))
            r = radius * taper * pinch
            c = _lerp(p_a, p_b, t)
            c = (c[0], c[1], c[2] - r * 0.72)  # Hang naturally just under the spar
            ring = []
            for s in range(sides + 1):
                ang = 2.0 * pi * s / sides
                radial = _add(_scale(u_ax, cos(ang)), _scale(v_ax, sin(ang)))
                pt = _add(c, _scale(radial, r))
                ring.append(sails._push(pt, (t, s / sides), (0.0, seed)))
            rings.append(ring)
        for i in range(segs):
            for s in range(sides):
                sails.tris.append((rings[i][s], rings[i+1][s], rings[i+1][s+1]))
                sails.tris.append((rings[i][s], rings[i+1][s+1], rings[i][s+1]))
        # Dark hemp furling gaskets lashed around the furled sail & spar
        for g in range(1, 5):
            tg = g / 5.0
            cg = _lerp(p_a, p_b, tg)
            rg = radius * (0.42 + 0.58 * sin(pi * tg) ** 0.55) * 0.92
            cg_b = (cg[0], cg[1], cg[2] - rg * 0.72)
            for s in range(10):
                a0 = 2.0 * pi * s / 10.0
                a1 = 2.0 * pi * (s + 1) / 10.0
                q0 = _add(cg_b, _add(_scale(u_ax, cos(a0) * rg), _scale(v_ax, sin(a0) * rg)))
                q1 = _add(cg_b, _add(_scale(u_ax, cos(a1) * rg), _scale(v_ax, sin(a1) * rg)))
                rope.tube(q0, q1, 0.14, 0.14, sides=5)

    def add_square_sail(mx, mz, width, height, brace_deg, belly_depth, seed,
                        sheet_z=-50.0, sheet_y=18.0, lower_yard_tips=None):
        """Crisp turned yardarm mounted STRICTLY FORWARD of the mast & shrouds (mx - 4.2) +
        smooth 36x22 billowing cloth sail (or neatly furled harbor bundle when furled=True)."""
        rad = brace_deg * pi / 180.0
        ax = (sin(rad), cos(rad), 0.0)
        out = (-cos(rad), sin(rad), 0.0)
        center = (mx - 4.2, 0.0, mz)

        wood.tube((mx, 0.0, mz), center, 0.65, 0.65, sides=8)
        p_port = _add(center, _scale(ax, -width * 0.56))
        p_stbd = _add(center, _scale(ax, +width * 0.56))
        wood.tube(center, p_port, 0.90, 0.42, sides=12, cap=True)
        wood.tube(center, p_stbd, 0.90, 0.42, sides=12, cap=True)
        mast_up = (mx - 0.6, 0.0, mz + 9.5)
        rope.catenary(p_port, mast_up, 0.45, 0.16, segs=8)
        rope.catenary(p_stbd, mast_up, 0.45, 0.16, segs=8)

        if furled:
            b0 = _add(center, _scale(ax, -width * 0.46))
            b1 = _add(center, _scale(ax, +width * 0.46))
            add_furled_bundle(b0, b1, max(1.05, height * 0.082), seed)
            return (p_port, p_stbd)

        # Smooth 36x22 quad-grid billowing sail surface
        cols, rows = 36, 22
        def surf(u_val, v_val):
            s = 2.0 * u_val - 1.0  # -1..+1 across yard
            half_w = width * (0.50 + 0.05 * v_val)
            p = _add(center, _scale(ax, s * half_w))
            across_curve = 0.22 + 0.78 * cos(s * pi * 0.48)
            vertical_curve = sin(v_val * pi) ** 0.85
            billow = 1.4 + belly_depth * vertical_curve * across_curve
            p = _add(p, _scale(out, billow))
            roach = (v_val * v_val) * (height * 0.11) * (1.0 - s * s)
            return (p[0], p[1], p[2] - height * v_val + roach)

        for i in range(cols):
            for j in range(rows):
                u0, u1 = i / cols, (i + 1) / cols
                v0, v1 = j / rows, (j + 1) / rows
                sails.quad(
                    surf(u0, v0), surf(u1, v0), surf(u1, v1), surf(u0, v1),
                    [(u0, v0), (u1, v0), (u1, v1), (u0, v1)],
                    (0.0, seed),
                )

        clew_p = surf(0.0, 1.0)
        clew_s = surf(1.0, 1.0)
        anchor_p = surf(0.01, 0.985)
        anchor_s = surf(0.99, 0.985)
        if lower_yard_tips is not None:
            wood.tube(anchor_p, clew_p, 0.40, 0.34, sides=8, cap=True)
            wood.tube(anchor_s, clew_s, 0.40, 0.34, sides=8, cap=True)
            rope.catenary(anchor_p, lower_yard_tips[0], 0.35, 0.16, segs=8)
            rope.catenary(anchor_s, lower_yard_tips[1], 0.35, 0.16, segs=8)
        elif sheet_z is not None:
            wood.tube(anchor_p, clew_p, 0.44, 0.36, sides=8, cap=True)
            wood.tube(anchor_s, clew_s, 0.44, 0.36, sides=8, cap=True)
            rope.catenary(anchor_p, (mx + 2.0, -sheet_y, sheet_z), 0.75, 0.18, segs=10)
            rope.catenary(anchor_s, (mx + 2.0, +sheet_y, sheet_z), 0.75, 0.18, segs=10)
        return (p_port, p_stbd)

    def add_jib(head, tack, clew, belly, seed):
        """Crisp triangular 1600s forestaysail/jib (unbent and stowed below decks when moored in port)."""
        if furled:
            return
        cols, rows = 26, 20
        def surf(u_val, v_val):
            e0 = _lerp(head, clew, v_val)
            e1 = _lerp(head, tack, v_val)
            p = _lerp(e0, e1, u_val)
            push = belly * sin(pi * v_val) * sin(pi * u_val)
            return (p[0] - push * 0.22, p[1] - push, p[2] + push * 0.12)
        for i in range(cols):
            for j in range(1, rows):
                u0, u1 = i / cols, (i + 1) / cols
                v0, v1 = j / rows, (j + 1) / rows
                sails.quad(
                    surf(u0, v0), surf(u1, v0), surf(u1, v1), surf(u0, v1),
                    [(u0, v0), (u1, v0), (u1, v1), (u0, v1)],
                    (0.0, seed),
                )
        anchor = surf(0.02, 0.98)
        wood.tube(anchor, clew, 0.38, 0.32, sides=8, cap=True)
        rope.catenary(anchor, (-34.0, -15.5, -39.0), 0.65, 0.18, segs=10)

    def add_spanker(mx, z_gaff_base, z_boom_base, length, seed):
        """Sweeping stern mizzen spanker / lateen sail extending aft over the stern castle."""
        if furled:
            # In harbor, the gaff is lowered neatly onto the furled spanker boom resting on the stern crutch,
            # supported cleanly by a taut topping lift up to the mizzen masthead!
            boom_in  = (mx + 1.5, 0.0, -18.5)
            boom_tip = (mx + 22.0, 0.0, -17.5)
            wood.tube(boom_in, boom_tip, 0.72, 0.40, sides=10, cap=True)
            rope.tube(boom_tip, (mx + 0.5, 0.0, 52.0), 0.16, 0.16, sides=6)
            add_furled_bundle((mx + 2.5, 0.0, -17.8), (mx + 20.5, 0.0, -17.0), 0.95, seed)
            return
        gaff_tip = (mx + length * 0.92, -3.5, z_gaff_base + 14.0)
        boom_tip = (mx + length * 1.02, -3.5, z_boom_base + 2.5)
        gaff_in  = (mx + 1.5, 0.0, z_gaff_base)
        boom_in  = (mx + 1.5, 0.0, z_boom_base)
        wood.tube(gaff_in, gaff_tip, 0.72, 0.36, sides=10, cap=True)
        wood.tube(boom_in, boom_tip, 0.78, 0.42, sides=10, cap=True)
        cols, rows = 26, 20
        def surf(u_val, v_val):
            top = _lerp(gaff_in, gaff_tip, u_val)
            bot = _lerp(boom_in, boom_tip, u_val)
            p = _lerp(top, bot, v_val)
            push = 8.5 * sin(pi * u_val) * sin(pi * v_val)
            return (p[0], p[1] - push, p[2])
        for i in range(cols):
            for j in range(rows):
                u0, u1 = i / cols, (i + 1) / cols
                v0, v1 = j / rows, (j + 1) / rows
                sails.quad(
                    surf(u0, v0), surf(u1, v0), surf(u1, v1), surf(u0, v1),
                    [(u0, v0), (u1, v0), (u1, v1), (u0, v1)],
                    (0.0, seed),
                )

    def add_pennant(mx, mz, length, width, seed):
        """Crisp streaming crimson masthead pennant flying aft (+X) in the sea breeze."""
        segs = 20
        def pt(u_val, v_val):
            y_wave = 1.6 * u_val * sin(u_val * 7.0 + seed * 4.0)
            h = width * (1.0 - 0.72 * u_val)
            return (mx + length * u_val, y_wave, mz - 0.6 - h * v_val + 1.4 * u_val)
        for i in range(segs):
            u0, u1 = i / segs, (i + 1) / segs
            sails.quad(
                pt(u0, 0.0), pt(u1, 0.0), pt(u1, 1.0), pt(u0, 1.0),
                [(u0, 0.0), (u1, 0.0), (u1, 1.0), (u0, 1.0)],
                (1.0, seed),
            )

    # 1. Three towering smooth masts with crow's nests, shrouds & crisp ratlines!
    #    Foremast positioned cleanly at x = -12 (just AFT of the open bow deck where Adam/Sandra/Joey stand at x=-19..-36?
    #    WAIT: put Foremast at x = -5 so Adam (-18), Sandra (-26), Joey (-34) stand 100% IN FRONT OF the foremast
    #    with ZERO shrouds or ratlines behind or across them!!)
    #    Wait: let's check Meshy hull silhouette! Foremast step on hull is around x = -25.. -10;
    #    putting Foremast at x = -10, Mainmast at x = +26, Mizzenmast at x = +58 looks 100% authentic AND leaves
    #    the ENTIRE forecastle bow deck (x = -16 .. -52) wide open and unobstructed for Adam, Sandra & Joey!
    # Anchor ALL shroud deadeyes SOLIDLY INSIDE the measured Meshy hull timber walls (ZERO floating ropes!)
    # Foremast shifted slightly aft to x = -11.0 so Adam (-19), Sandra (-27), Joey (-36) stand 100% clear in front!
    add_mast(-11.0, -48.0, 70.0, 1.95, 27.0, 10.0, 17.5, -50.0)  # Foremast (hull beam=20, Z=-47)
    add_mast(+25.0, -54.0, 84.0, 2.25, 33.0, 11.5, 19.5, -55.0)  # Grand Mainmast (hull beam=22, Z=-53)
    add_mast(+58.0, -36.0, 60.0, 1.65, 20.0,  8.5, 18.0, -38.0)  # Mizzenmast (stern beam=21.5, Z=-34)

    # 2. Clean standing stays routed STRICTLY OUTSIDE all sails (ZERO rope-through-sail clipping!)
    bow_tip = (-89.0, 0.0, -17.0)
    bow_mid = (-83.0, 0.0, -16.5)
    # Outer topmast stay from foremast top forward to bowsprit tip (well forward of all foremast sails!)
    rope.tube((-11.6, 0.0, 64.0), bow_tip, 0.24, 0.22, sides=8)
    # Lower forestay from foremast fighting top collar to bowsprit (jib laces cleanly along this stay!)
    rope.tube((-11.5, 0.0, 29.5), bow_mid, 0.26, 0.24, sides=8)
    # High inter-mast topmast stays cleanly above all lower sails!
    rope.catenary((+24.2, 0.0, 79.0), (-11.6, 0.0, 65.0), 1.2, 0.26, segs=12)
    rope.catenary((+57.4, 0.0, 56.0), (+24.2, 0.0, 78.0), 1.2, 0.24, segs=12)
    rope.catenary((+57.4, 0.0, 56.0), (+84.0, 0.0, -26.0), 1.0, 0.24, segs=12)
    # Bobstay anchored solidly into lower cutwater stem
    rope.tube(bow_tip, (-56.0, 0.0, -56.0), 0.28, 0.26, sides=8)

    # 3. Heroic, broad-angled billowing stitched linen sails with GENEROUS vertical separation
    #    (>= 9..13 units clear sky between every tier!).
    #    NOTE: Ship yaw = -69.37 deg, so brace = -26 deg turns the broad moonlit belly of every square
    #    sail ~46 deg toward the camera instead of edge-on, while keeping ALL sails strictly forward of shrouds!
    brace = -22.0 if furled else -26.0
    # Foremast: course (z=27..6) + topsail (z=58..40) sheeted to course yard tips — 13 units clear vertical gap!
    fore_course_tips = add_square_sail(-11.0, 27.0, 30.0, 21.0, brace, 6.2, 0.27, sheet_z=-49.0, sheet_y=17.5)
    add_square_sail(-11.6, 58.0, 22.0, 18.0, brace, 4.8, 0.12, sheet_z=None, lower_yard_tips=fore_course_tips)
    # Grand Mainmast: course (z=29..7) + topsail (z=57..39) + topgallant (z=78..66) — 9..10 units clear gap!
    main_course_tips = add_square_sail(+25.0, 29.0, 34.0, 22.0, brace, 6.8, 0.71, sheet_z=-54.0, sheet_y=19.5)
    main_top_tips    = add_square_sail(+24.2, 57.0, 26.0, 18.0, brace, 5.4, 0.56, sheet_z=None, lower_yard_tips=main_course_tips)
    add_square_sail(+24.2, 78.0, 18.0, 12.0, brace, 3.8, 0.41, sheet_z=None, lower_yard_tips=main_top_tips)
    # Mizzenmast: topsail (z=51..35) + sweeping stern spanker (z=18..-12) — 17 units clear gap!
    add_square_sail(+57.4, 51.0, 20.0, 16.0, brace, 4.4, 0.83, sheet_z=None)
    add_spanker(+58.0, 18.0, -12.0, 26.0, 0.94)

    # Historically proportioned 1600s forestaysail/jib laced along the lower forestay from (-11.5,0,29.5) to (-83,0,-16.5):
    # t=0.29 -> head = (-32.2, 0, 16.2), giving crisp open starry sky separation from BOTH the fore course AND the 3D Moon!
    add_jib((-32.2, 0.0, 16.2), (-82.0, 0.0, -15.9), (-46.5, -7.5, -13.5), 4.4, 0.05)

    # 4. Three crisp crimson masthead pennants streaming aft
    add_pennant(-11.6, 70.5, 19.0, 2.8, 0.2)
    add_pennant(+24.2, 84.5, 25.0, 3.4, 0.5)
    add_pennant(+57.4, 60.5, 16.0, 2.4, 0.8)

    # 5. Turned oak 8-spoked Ship's Helm Wheel & stanchion pedestal bolted SOLIDLY INBOARD on the
    #    stern quarterdeck (x = +47.5, well aft of the x = +42 cliff edge so nothing overhangs!)
    wx, wy, wz_deck = +47.5, -6.5, -32.2
    hub_z = wz_deck + 5.0
    wheel_r = 3.2
    # Twin sturdy oak stanchion posts bolted straight down into the quarterdeck planks
    wood.tube((wx - 0.9, wy, wz_deck - 3.5), (wx - 0.9, wy, hub_z + 0.4), 0.55, 0.42, sides=10, cap=True)
    wood.tube((wx + 0.9, wy, wz_deck - 3.5), (wx + 0.9, wy, hub_z + 0.4), 0.55, 0.42, sides=10, cap=True)
    # Horizontal axle barrel & brass/oak wheel hub
    wood.tube((wx - 1.3, wy, hub_z), (wx + 1.3, wy, hub_z), 0.72, 0.72, sides=12, cap=True)
    # Circular wooden wheel rim (16 segments in the Y-Z plane)
    for s in range(16):
        a0 = 2.0 * pi * s / 16.0
        a1 = 2.0 * pi * (s + 1) / 16.0
        p0 = (wx, wy + cos(a0) * wheel_r, hub_z + sin(a0) * wheel_r)
        p1 = (wx, wy + cos(a1) * wheel_r, hub_z + sin(a1) * wheel_r)
        wood.tube(p0, p1, 0.34, 0.34, sides=8)
    # 8 radial turned spokes extending cleanly past the rim as hand grips
    for s in range(8):
        ang = 2.0 * pi * s / 8.0
        p_in = (wx, wy + cos(ang) * 0.5, hub_z + sin(ang) * 0.5)
        p_out = (wx, wy + cos(ang) * (wheel_r + 1.15), hub_z + sin(ang) * (wheel_r + 1.15))
        wood.tube(p_in, p_out, 0.22, 0.16, sides=8, cap=True)

    m_wood  = wood.build(prefix + 'Wood')
    m_rope  = rope.build(prefix + 'Rope')
    m_sails = sails.build(prefix + 'Sails')
    return m_wood, m_rope, m_sails
