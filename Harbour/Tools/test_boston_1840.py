#!/usr/bin/env python3
"""Automated geometry, layout, cutaway, lamp-spacing & collision validation suite for 1840s Boston (Chunks #1-#3+).

Runs in < 1 second in plain python3 (no Unreal Editor launch required!) to catch visual & gameplay
regressions BEFORE building maps or opening Unreal:
  1. 3D Triangle-level Door & Window Occlusion Audit across ALL 21 handcrafted landmarks (catches
     watertables, string courses, cornices or plinths cutting across doors/windows!).
  2. Building Catalog Overlap & Scale Audit across chunk1/2/3_buildings.tsv.
  3. C++ Row Cutaway Thresholds (PartnerChunkExplorer.h) vs Actual Building Back-Walls Audit (catches
     cutaway thresholds drifting out of sync with street rows!).
  4. Streetlamp Clutter Audit (no per-building duplicate lamps, >= 12 m curb lamp spacing, and zero
     lamps sitting directly in front of hero landmark plaques!).
  5. Collision Profile & Freestanding Street-Sign Guardrail Audit (catches NoCollision regressions
     like invisible weather planes blocking streets, and enforces Mariner's Compass street naming!).

Usage:
  python3 Harbour/Tools/test_boston_1840.py -v
"""
import ast
import math
import re
import sys
import types
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
HARBOUR_DIR = TOOLS_DIR.parent
CONTENT_DIR = HARBOUR_DIR / 'Content' / 'Study' / 'Boston1840'
EXPLORER_H = HARBOUR_DIR / 'Plugins' / 'CartyxPartner' / 'Source' / 'CartyxPartner' / 'Private' / 'PartnerChunkExplorer.h'

# Install a lightweight pure-Python `unreal` stub when running outside Unreal Editor so Ward/Wharf
# builds full 3D triangle meshes natively in ~0.3 seconds!
if 'unreal' not in sys.modules:
    u_stub = types.ModuleType('unreal')

    class _Vec3:
        __slots__ = ('x', 'y', 'z')
        def __init__(self, x=0.0, y=0.0, z=0.0):
            self.x, self.y, self.z = float(x), float(y), float(z)

    class _Vec2:
        __slots__ = ('x', 'y')
        def __init__(self, x=0.0, y=0.0):
            self.x, self.y = float(x), float(y)

    class _IntVec:
        __slots__ = ('x', 'y', 'z')
        def __init__(self, x=0, y=0, z=0):
            self.x, self.y, self.z = int(x), int(y), int(z)

    u_stub.Vector = _Vec3
    u_stub.Vector2D = _Vec2
    u_stub.IntVector = _IntVec
    sys.modules['unreal'] = u_stub

sys.path.insert(0, str(TOOLS_DIR))
import boston_1840_landmarks as lm1
import boston_1840_landmarks_chunk2 as lm2
import boston_1840_landmarks_chunk3 as lm3
import boston_1840_landmarks_chunk4 as lm4


def load_tsv(chunk_idx: int):
    p = CONTENT_DIR / f'chunk{chunk_idx}_buildings.tsv'
    assert p.exists(), f'Missing {p}'
    rows = []
    for line in p.read_text(encoding='utf-8').splitlines():
        if not line.strip() or line.startswith('#'):
            continue
        c = line.split('\t')
        rows.append({
            'id': c[0], 'name': c[1], 'street': c[2],
            'x0': float(c[3]), 'x1': float(c[4]),
            'y0': float(c[5]), 'y1': float(c[6]),
            'z_base': float(c[7]), 'z_top': float(c[8]),
        })
    return rows


class TestBoston1840Landmarks(unittest.TestCase):
    """3D mesh-level checks on all 21 handcrafted watertight landmarks across Chunks #1-#3."""

    ALL_LANDMARKS = [
        # Chunk #1 (7 landmarks)
        ('C1_CustomHouse',        lm1.build_custom_house,             (2800, -1950, 0.0, 0.0)),
        ('C1_QuincyMarket',       lm1.build_quincy_market,            (2950,  3450, 0.0, 0.0)),
        ('C1_FaneuilHall',        lm1.build_faneuil_hall,             (6950,  3200, 38.0, 74.0)),
        ('C1_CourtHouse',         lm1.build_court_house,              (12350, -550, 290.0, 340.0)),
        ('C1_KingsChapel',        lm1.build_kings_chapel,             (12800, -3520, 290.0, 350.0)),
        ('C1_TremontTheatre',     lm1.build_tremont_theatre,          (12650, -5450, 290.0, 345.0)),
        ('C1_TremontHouse',       lm1.build_tremont_house,            (16600, -4750, 420.0, 430.0)),
        # Chunk #2 (8 landmarks)
        ('C2_OldSouth',           lm2.build_old_south,                (2180,  3750, 0.0, 0.0)),
        ('C2_BromfieldHouse',     lm2.build_bromfield_house,          (1750,  1050, 0.0, 0.0)),
        ('C2_MarlboroHotel',      lm2.build_marlboro_hotel,           (1750, -1550, 0.0, 0.0)),
        ('C2_LionTheatre',        lm2.build_lion_theatre,             (1870, -3250, 0.0, 0.0)),
        ('C2_BoylstonMarket',     lm2.build_boylston_market,          (2150, -5250, 0.0, 0.0)),
        ('C2_ParkStChurch',       lm2.build_park_street_church,       (5230,  3550, 0.0, 0.0)),
        ('C2_StPaulsChurch',      lm2.build_st_pauls_church,          (5230,   550, 0.0, 0.0)),
        ('C2_MasonicTemple',      lm2.build_masonic_temple,           (5130, -2150, 0.0, 0.0)),
        # Chunk #3 (6 landmarks)
        ('C3_StateHouse',         lm3.build_massachusetts_state_house,(8750,   600, 90.0, 185.0)),
        ('C3_PembertonPavilion',  lm3.build_pemberton_pavilion,       (1880,  2350, 0.0, 0.0)),
        ('C3_BowdoinChurch',      lm3.build_bowdoin_st_church,        (5230,  3550, 0.0, 21.0)),
        ('C3_HancockHouse',       lm3.build_hancock_house,            (8250, -1950, 92.0, 140.0)),
        ('C3_WestChurch',         lm3.build_west_church,              (12350, 3350, 257.0, 334.0)),
        ('C3_CharlesMeeting',     lm3.build_charles_st_meeting_house, (15750,  400, 405.0, 449.0)),
        # Chunk #4 (6 landmarks)
        ('C4_AmericanHouse',      lm4.build_american_house,           ( 1920, -350,   0.0,   0.0)),
        ('C4_NationalTheatre',    lm4.build_national_theatre,         ( 5240, 2600,   0.0,   0.0)),
        ('C4_LeverettJail',       lm4.build_leverett_jail,            ( 8580, 2820,   0.0,   0.0)),
        ('C4_GreenStChurch',      lm4.build_green_st_church,          ( 8600,-1820,   0.0,   0.0)),
        ('C4_MGHBulfinch',        lm4.build_mgh_bulfinch,             (12360,-1480,   0.0,   0.0)),
        ('C4_LowellDepot',        lm4.build_lowell_rr_depot,          (12420, 3540,   0.0,   0.0)),
    ]

    def test_zero_door_or_window_occlusion(self):
        """Every door & window on every landmark must be 100% free of protruding brick/granite/trim."""
        all_violations = []
        for name, fn, args in self.ALL_LANDMARKS:
            w, bounds = fn(*args)
            self.assertGreater(len(w.tri), 100, f'{name} has suspiciously few triangles')
            for p in w.pts:
                self.assertTrue(math.isfinite(p.x) and math.isfinite(p.y) and math.isfinite(p.z), f'{name}: non-finite vertex')
            all_violations.extend(lm1.audit_landmark_openings(w, name))
        self.assertEqual(all_violations, [], '\n'.join(all_violations))


class TestBoston1840LayoutsAndCutaways(unittest.TestCase):
    """Cross-checks building catalogs, C++ row cutaways, streetlamps & collision guardrails."""

    def test_building_catalogs_zero_overlaps_and_valid_scale(self):
        for cidx in (1, 2, 3, 4):
            rows = load_tsv(cidx)
            self.assertGreaterEqual(len(rows), 10, f'Chunk #{cidx} building catalog unexpectedly empty')
            for r in rows:
                self.assertGreaterEqual(r['x1'] - r['x0'], 400.0, f'Chunk #{cidx} {r["id"]} too shallow')
                self.assertGreaterEqual(r['y1'] - r['y0'], 400.0, f'Chunk #{cidx} {r["id"]} too narrow')
                self.assertGreaterEqual(r['z_top'] - r['z_base'], 550.0, f'Chunk #{cidx} {r["id"]} too short')
            for i in range(len(rows)):
                for j in range(i + 1, len(rows)):
                    a, b = rows[i], rows[j]
                    ox = min(a['x1'], b['x1']) - max(a['x0'], b['x0'])
                    oy = min(a['y1'], b['y1']) - max(a['y0'], b['y0'])
                    self.assertFalse(
                        ox > 20.0 and oy > 20.0,
                        f'Chunk #{cidx} overlap: {a["id"]} ({a["name"]}) vs {b["id"]} ({b["name"]}) ox={ox:.0f} oy={oy:.0f}'
                    )
                    # Every standalone Hero Landmark (-B) on Chunks #4+ must have >= 350 cm walkable side alley from neighbors!
                    if cidx >= 4 and ox > 200.0 and (('-B' in a['id']) ^ ('-B' in b['id'])):
                        gap_y = max(a['y0'] - b['y1'], b['y0'] - a['y1'])
                        self.assertGreaterEqual(
                            gap_y, 350.0,
                            f'Chunk #{cidx} cramped gap ({gap_y:.0f} cm < 350 cm) between {a["id"]} ({a["name"]}) and {b["id"]} ({b["name"]})!'
                        )
                    # Adjacent brick rowhouses on Chunks #3+ must either be TRUE zero-gap flush (<= 2 cm party wall)
                    # OR separated by a real walkable street/alley (>= 300 cm) — NEVER a weird 40 cm crack!
                    if cidx >= 3 and ox > 200.0 and ('-R' in a['id'] and '-R' in b['id']):
                        gap_y = max(a['y0'] - b['y1'], b['y0'] - a['y1'])
                        self.assertFalse(
                            2.0 < gap_y < 300.0,
                            f'Chunk #{cidx} awkward narrow crack ({gap_y:.0f} cm) between {a["id"]} and {b["id"]} — make flush (0 cm) or full alley (>= 300 cm)!'
                        )

    def test_row_cutaways_match_townhouse_back_walls(self):
        """Ensure RowEnterC*/RowCutC* in PartnerChunkExplorer.h match real procedural townhouse back walls."""
        src = EXPLORER_H.read_text(encoding='utf-8')
        def parse_arr(name):
            m = re.search(rf'static const double {name}\[\d+\]\s*=\s*\{{([^}}]+)\}};', src)
            self.assertIsNotNone(m, f'Missing {name} in PartnerChunkExplorer.h')
            return [float(tok.strip()) for tok in m.group(1).split(',') if tok.strip()]

        for cidx, max_cut_row in [(2, 2), (3, 4), (4, 4)]:
            enters = parse_arr(f'RowEnterC{cidx}')
            cuts = parse_arr(f'RowCutC{cidx}')
            rows = load_tsv(cidx)
            # Group procedural townhouse/shop rows by row prefix (e.g. C3-R1, C3-R2, ...)
            for r_num in range(1, max_cut_row + 1):
                prefix = f'C{cidx}-R{r_num}-'
                r_blds = [b for b in rows if b['id'].startswith(prefix)]
                if not r_blds:
                    continue
                back_x = max(b['x1'] for b in r_blds)
                enter_x = enters[r_num - 1]
                cut_x = cuts[r_num]
                self.assertLessEqual(
                    abs(enter_x - back_x), 150.0,
                    f'Chunk #{cidx} Row {r_num}: RowEnter ({enter_x:.0f}) drifted from townhouse back wall ({back_x:.0f})!'
                )
                self.assertGreaterEqual(
                    cut_x, back_x + 20.0,
                    f'Chunk #{cidx} Row {r_num}: RowCut ({cut_x:.0f}) cuts short of townhouse back wall ({back_x:.0f})!'
                )
                # Verify every hero landmark starting on this row sits south of RowCut (so hero cutaway works cleanly)
                front_x = min(b['x0'] for b in r_blds)
                for hb in rows:
                    if '-B' in hb['id'] and abs(hb['x0'] - front_x) < 350.0:
                        self.assertLess(
                            hb['x0'], cut_x,
                            f'Chunk #{cidx} Hero {hb["id"]} x0={hb["x0"]:.0f} is NOT < RowCut ({cut_x:.0f})!'
                        )

    def test_streetlamps_not_overplaced_or_blocking_plaques(self):
        """Verify zero automatic per-building duplicate lamps & >= 12 m curb lamp spacing across Chunks #1-#4."""
        for cidx in (1, 2, 3, 4):
            src = (TOOLS_DIR / f'build_boston_1840_chunk{cidx}.py').read_text(encoding='utf-8')
            self.assertNotIn(
                'bx - 165', src,
                f'Chunk #{cidx} still contains per-building duplicate lamppost at bx - 165!'
            )
            # Parse lamp_spots list in Chunks #2 & #3 and assert >= 12 m spacing
            m = re.search(r'lamp_spots\s*=\s*(\[[\s\S]*?\n\s*\])', src)
            if m:
                pts = ast.literal_eval(m.group(1))
                for i in range(len(pts)):
                    for j in range(i + 1, len(pts)):
                        d = math.hypot(pts[i][0] - pts[j][0], pts[i][1] - pts[j][1])
                        self.assertGreaterEqual(
                            d, 1200.0,
                            f'Chunk #{cidx} lamps {pts[i]} & {pts[j]} cluttered ({d:.0f} cm < 1200 cm)!'
                        )
                # Real-world streetlamp rule: a lamppost NEVER sits dead-center in front of a building's
                # front steps or doorway! Lamps belong at building corners, side alleys, or intersections.
                blds = load_tsv(cidx)
                blocked = []
                for lx, ly in pts:
                    for b in blds:
                        cy = 0.5 * (b['y0'] + b['y1'])
                        is_hero = '-B' in b['id']
                        # Check if lamp sits directly in front of this building's facade (within 650 cm in -X)
                        if (b['x0'] - 650.0) <= lx <= (b['x0'] + 40.0):
                            clear_half = 320.0 if is_hero else 170.0
                            if abs(ly - cy) < clear_half:
                                blocked.append(
                                    f'Chunk #{cidx} lamp ({lx},{ly}) sits directly in front of '
                                    f'{b["id"]} {b["name"]} entrance (front x={b["x0"]:.0f}, cy={cy:.0f})!'
                                )
                self.assertEqual(blocked, [], '\n'.join(blocked))
                # Real-world clearance rule: never embed a gaslamp inside a tree trunk or low canopy (< 300 cm)!
                tm = re.search(r'tree_spots\s*=\s*(\[[\s\S]*?\n\s*\])', src)
                if tm:
                    trees = ast.literal_eval(tm.group(1))
                    tree_hits = []
                    for lx, ly in pts:
                        for t in trees:
                            dt = math.hypot(lx - t[0], ly - t[1])
                            if dt < 300.0:
                                tree_hits.append(
                                    f'Chunk #{cidx} lamp ({lx},{ly}) embedded in tree ({t[0]},{t[1]}) (d={dt:.0f} cm < 300 cm)!'
                                )
                    self.assertEqual(tree_hits, [], '\n'.join(tree_hits))

    def test_nocol_profile_and_zero_street_sign_clutter(self):
        """Ensure non-colliding actors persist NoCollision and zero freestanding street-name signposts exist."""
        for cidx in (3, 4):
            src = (TOOLS_DIR / f'build_boston_1840_chunk{cidx}.py').read_text(encoding='utf-8')
            self.assertIn("set_collision_profile_name('BlockAll' if collide else 'NoCollision')", src)
            self.assertIn('park_plaques = []', src)
        exp_src = EXPLORER_H.read_text(encoding='utf-8')
        self.assertIn('BostonWeather', exp_src)
        self.assertIn('NoCollision', exp_src)

    def test_shader_pins_and_flat_district_cutaway(self):
        """Catch HLSL shader compile errors (undeclared StreetCut/CutMask on HeroDoor) & flat vs sloped cutaway bugs."""
        hlsl_src = (TOOLS_DIR / 'Boston1840.hlsl').read_text(encoding='utf-8')
        exp_src = EXPLORER_H.read_text(encoding='utf-8')
        # 1. Flat districts (Chunks #2 & #4) must pass StreetCut.w == 2.0 so Boston1840.hlsl uses surfZ=0!
        self.assertIn('StreetCut.w>1.5', hlsl_src, 'Boston1840.hlsl missing flat-district surfZ=0 branch (StreetCut.w>1.5)!')
        self.assertIn('2.0f : 1.0f', exp_src, 'PartnerChunkExplorer.h must emit StreetCut.w = 2.0f on flat chunks!')
        # 2. Verify M_Boston1840_HeroDoor (opaque) NEVER receives un-stripped StreetCut/CutMask code!
        for p in sorted(TOOLS_DIR.glob('build_boston_1840_chunk*.py')):
            src = p.read_text(encoding='utf-8')
            if 'refresh_ward_shader(hero_mat' in src:
                self.assertIn(
                    'refresh_ward_shader(hero_mat, strip_cutaway=True)', src,
                    f'{p.name}: hero_mat (M_Boston1840_HeroDoor) MUST strip StreetCut/CutMask or Metal SM6 fails to compile!'
                )
        # 3. Verify Chunk #4 enables used_with_nanite on M_B1840_TreeCut so trees never flash grey on load!
        c4_src = (TOOLS_DIR / 'build_boston_1840_chunk4.py').read_text(encoding='utf-8')
        self.assertIn("used_with_nanite", c4_src, 'M_B1840_TreeCut must set used_with_nanite=True!')
        # 4. Verify ResetPartyTrail passes FlatChunk to AnalyticalGroundZ so party doesn't spawn floating!
        self.assertIn('AnalyticalGroundZ(Party[1].Pos.X, Party[1].Pos.Y, FlatChunk)', exp_src)

    def test_props_trees_lamps_benches_zero_collisions(self):
        """Verify lamps, trees, and benches NEVER collide with buildings or each other across Chunks #2-#4."""
        for cidx in (2, 3, 4):
            src = (TOOLS_DIR / f'build_boston_1840_chunk{cidx}.py').read_text(encoding='utf-8')
            blds = load_tsv(cidx)
            lm = re.search(r'lamp_spots\s*=\s*(\[[\s\S]*?\n\s*\])', src)
            tm = re.search(r'tree_spots\s*=\s*(\[[\s\S]*?\n\s*\])', src)
            bm = re.search(r'bench_spots\s*=\s*(\[[\s\S]*?\n\s*\])', src)
            lamps = ast.literal_eval(lm.group(1)) if lm else []
            trees = ast.literal_eval(tm.group(1)) if tm else []
            benches = ast.literal_eval(bm.group(1)) if bm else []
            issues = []
            # Lamps vs buildings & benches
            for lx, ly in lamps:
                for b in blds:
                    if (b['x0'] - 25.0) <= lx <= (b['x1'] + 25.0) and (b['y0'] - 25.0) <= ly <= (b['y1'] + 25.0):
                        issues.append(f'Chunk #{cidx} lamp ({lx},{ly}) inside building {b["id"]} {b["name"]}!')
                for bn in benches:
                    if math.hypot(lx - bn[0], ly - bn[1]) < 150.0:
                        issues.append(f'Chunk #{cidx} lamp ({lx},{ly}) embedded in bench ({bn[0]},{bn[1]})!')
            # Trees vs buildings
            for t in trees:
                tx, ty = t[0], t[1]
                for b in blds:
                    if (b['x0'] - 50.0) <= tx <= (b['x1'] + 50.0) and (b['y0'] - 50.0) <= ty <= (b['y1'] + 50.0):
                        issues.append(f'Chunk #{cidx} tree ({tx},{ty}) embedded in building {b["id"]} {b["name"]}!')
            # Benches vs buildings
            for bn in benches:
                bx, by = bn[0], bn[1]
                for b in blds:
                    if (b['x0'] - 25.0) <= bx <= (b['x1'] + 25.0) and (b['y0'] - 25.0) <= by <= (b['y1'] + 25.0):
                        issues.append(f'Chunk #{cidx} bench ({bx},{by}) embedded in building {b["id"]} {b["name"]}!')
            self.assertEqual(issues, [], '\n'.join(issues))

    def test_launch_scripts_and_flag_ordering(self):
        """Verify Play.command auto-enables CartyxPartner and Explore scripts always parse --half before plugin flags."""
        play_src = (HARBOUR_DIR / 'Play.command').read_text(encoding='utf-8')
        self.assertIn('-EnablePlugins=CartyxPartner', play_src)
        for cmd in sorted(HARBOUR_DIR.glob('Explore 1840s Boston*.command')):
            csrc = cmd.read_text(encoding='utf-8')
            self.assertIn('--half|--windowed', csrc, f'{cmd.name} must handle --half before -EnablePlugins=CartyxPartner!')
            self.assertIn('-EnablePlugins=CartyxPartner', csrc)

    def test_mini_park_fences_zero_corner_overhang_and_clear_gates(self):
        """Verify interval-clipped park fences NEVER overhang past corners and leave every gate 100% open."""
        from ward import Ward
        fw = Ward(9999)
        x0, x1, y0, y1 = 11380.0, 13680.0, -4650.0, -2900.0
        lm2.iron_fence_rect(fw, x0, x1, y0, y1,
                            gaps_x0=[(-3775.0, 220.0)], gaps_x1=[(-3775.0, 220.0)],
                            gaps_y0=[(12530.0, 220.0)], gaps_y1=[(12530.0, 220.0)])
        # Every vertex must stay strictly within the 32 cm corner granite pier cap — ZERO 91 cm corner overhangs!
        xs = [p.x for p in fw.pts]
        ys = [p.y for p in fw.pts]
        self.assertGreaterEqual(min(xs), x0 - 33.0, f'Fence overhangs past x0 ({min(xs):.1f} < {x0 - 33.0:.1f})!')
        self.assertLessEqual(max(xs), x1 + 33.0, f'Fence overhangs past x1 ({max(xs):.1f} > {x1 + 33.0:.1f})!')
        self.assertGreaterEqual(min(ys), y0 - 33.0, f'Fence overhangs past y0 ({min(ys):.1f} < {y0 - 33.0:.1f})!')
        self.assertLessEqual(max(ys), y1 + 33.0, f'Fence overhangs past y1 ({max(ys):.1f} > {y1 + 33.0:.1f})!')
        # Verify all 4 gates have ZERO vertices inside their central clear opening (+/- 180 cm)!
        for p in fw.pts:
            if abs(p.x - x0) < 40.0 or abs(p.x - x1) < 40.0:
                self.assertGreaterEqual(abs(p.y - (-3775.0)), 180.0, f'Fence protrudes into X-edge gate at y={p.y:.1f}!')
            if abs(p.y - y0) < 40.0 or abs(p.y - y1) < 40.0:
                self.assertGreaterEqual(abs(p.x - 12530.0), 180.0, f'Fence protrudes into Y-edge gate at x={p.x:.1f}!')
        # Verify Chunks #2, #3, #4 all use the shared interval-clipped iron_fence helpers (no legacy centered loops!)
        for cidx in (2, 3, 4):
            csrc = (TOOLS_DIR / f'build_boston_1840_chunk{cidx}.py').read_text(encoding='utf-8')
            self.assertNotIn('def build_iron_fence_y', csrc, f'Chunk #{cidx} still uses legacy overhanging fence loop!')
            self.assertIn('lm2.iron_fence_', csrc, f'Chunk #{cidx} must use shared interval-clipped lm2.iron_fence_*!')


if __name__ == '__main__':
    unittest.main()
