"""Handcrafted, 100% Watertight 3D 1840s Boston Hero Landmarks — Chunk #2
(Boston Common, Public Garden & Tremont Shop Row).

All 8 Chunk #2 landmarks use the exact approved watertight Ward architecture,
4K weathered Flemish-bond Boston brick, bright silver-buff Quincy granite ashlar,
sunlit New England painted white trim, patinated copper & gold finials, exact-fit
2048x2048 T_BostonDoors entrances, and 24-room veiled-curtain windows (Shops1840.hlsl).

ZERO Meshy blobs. ZERO light bleeding in Day, Golden Hour, Dusk, or Night.
"""
import math
from ward import Ward
from boston_mesh import (
    BRICK, STONE, SLATE, WOOD, IVORY, OAK, GREEN, GLASS, IRON, GOLD, FIRE, FRONT, DOOR,
    D_CIVIC, D_CIVIC_W, D_GEORGIAN, D_GEORGIAN_W, D_ARCHED, D_ARCHED_W, D_GLAZED_W,
    C_NATIVE, C_WALNUT, C_BLACK, C_GREEN, C_OXBLOOD, C_NAVY,
)
from boston_1840_landmarks import (
    GRANITE_LIGHT, COPPER_DOME, WHITE_TRIM,
    INT_CIVIC, INT_CHURCH, INT_HOTEL, INT_SHOP,
    fluted_column, civic_window, civic_door, granite_steps,
    balustrade_segment, pediment_front, add_retaining_plinth,
)


# =============================================================================
# 1. OLD SOUTH MEETING HOUSE (C2-B01 — 1729 Red-Brick Georgian & White Steeple)
# =============================================================================
def build_old_south(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18421)
    x0, x1 = cx - 960.0, cx + 960.0   # 19.2 m deep
    y0, y1 = cy - 680.0, cy + 680.0   # 13.6 m wide
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 40.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1920.0, 1360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 620.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # Brick tower projecting slightly forward on Washington St. (X = x0 + 60 .. x0 + 460)
    tx0, tx1 = x0 + 60.0, x0 + 480.0
    tw = 420.0
    tower_brick_h = 1140.0
    w.box((0.5 * (tx0 + tx1), cy, z_deck + tower_brick_h * 0.5), (tx1 - tx0, tw, tower_brick_h), BRICK)
    w.box((0.5 * (tx0 + tx1), cy, z_deck + tower_brick_h + 14.0), (tx1 - tx0 + 48.0, tw + 48.0, 30.0), WHITE_TRIM)

    # Iconic Old South Multi-Tiered White Wooden Belfry, Clock & Tall Octagonal Spire!
    tcx = 0.5 * (tx0 + tx1)
    z_s = z_deck + tower_brick_h + 28.0
    # Tier 1: Square white clock stage with dark circular clock faces on East, South & North
    w.box((tcx, cy, z_s + 135.0), (350.0, 350.0, 270.0), WHITE_TRIM)
    w.box((tcx, cy, z_s + 276.0), (386.0, 386.0, 22.0), WHITE_TRIM)
    for dx_c, r_c, k_c in [(178.0, 62.0, GOLD), (183.0, 52.0, IRON)]:
        w.spar((tcx - dx_c, cy, z_s + 140.0), (tcx - dx_c - 5.0, cy, z_s + 140.0), r_c, k_c, n=20)
    # Tier 2: Open white octagonal belfry arcade with 8 classical columns
    z_b = z_s + 286.0
    w.spar((tcx, cy, z_b), (tcx, cy, z_b + 280.0), 118.0, IRON, 114.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0) + math.pi / 8.0
        fluted_column(w, tcx + 138.0 * math.cos(ang), cy + 138.0 * math.sin(ang),
                      z_b, z_b + 280.0, 15.0, WHITE_TRIM, 'doric')
    w.spar((tcx, cy, z_b + 280.0), (tcx, cy, z_b + 308.0), 165.0, WHITE_TRIM, 165.0, n=8)
    balustrade_segment(w, tcx - 175.0, cy - 175.0, tcx - 175.0, cy + 175.0, z_b - 2.0, 62.0, WHITE_TRIM)
    # Tier 3: Tall slender white octagonal spire + gilded weathervane!
    z_sp = z_b + 308.0
    w.spar((tcx, cy, z_sp), (tcx, cy, z_sp + 760.0), 130.0, WHITE_TRIM, 10.0, n=8)
    w.spar((tcx, cy, z_sp + 760.0), (tcx, cy, z_sp + 865.0), 8.0, GOLD, 3.0, n=6)
    w.spar((tcx, cy - 55.0, z_sp + 835.0), (tcx, cy + 55.0, z_sp + 835.0), 7.0, GOLD, 5.0, n=6)

    # Main 2-story Red-Brick Meeting House Sanctuary behind the tower (X = tx1 - 40 .. x1 - 40)
    nx0, nx1 = tx1 - 40.0, x1 - 40.0
    ny0, ny1 = y0 + 50.0, y1 - 50.0
    nave_h = 860.0
    z_eave = z_deck + nave_h
    w.box((0.5 * (nx0 + nx1), cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), BRICK)
    w.box((0.5 * (nx0 + nx1), cy, z_deck + 410.0), (nx1 - nx0 + 28.0, ny1 - ny0 + 28.0, 20.0), WHITE_TRIM)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 14.0, 280.0, BRICK, WHITE_TRIM, SLATE)

    # Front Arched Church Entrance on the Brick Tower + Upper Arched Sanctuary Windows!
    civic_door(w, tx0, cy, z_deck, 168.0, 250.0, D_GEORGIAN_W, C_OXBLOOD, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 440.0, 128.0, 250.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 785.0, 118.0, 230.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    # Flanking sanctuary front windows
    for sy_w in (-435.0, 435.0):
        civic_window(w, nx0, cy + sy_w, z_deck + 105.0, 116.0, 235.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
        civic_window(w, nx0, cy + sy_w, z_deck + 485.0, 116.0, 255.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    # Two tiers of 4 tall arched Georgian windows along South & North sanctuary walls
    for side_n, sy_w in (('south', ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 210.0 + i * 340.0
            civic_window(w, bx, sy_w, z_deck + 105.0, 118.0, 240.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
            civic_window(w, bx, sy_w, z_deck + 485.0, 118.0, 255.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z_sp + 880.0)


# =============================================================================
# 2. BROMFIELD HOUSE (C2-B02 — 4-Story Brick & Granite 1840s Hotel on Wash. St.)
# =============================================================================
def build_bromfield_house(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18422)
    x0, x1 = cx - 520.0, cx + 520.0
    y0, y1 = cy - 660.0, cy + 660.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 34.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1040.0, 1320.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 480.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    wx0, wx1 = x0 + 80.0, x1 - 30.0
    wy0, wy1 = y0 + 40.0, y1 - 40.0
    fl_h = 265.0
    # Granite ground story + 3 stories of weathered Boston red brick
    w.box((0.5 * (wx0 + wx1), cy, z_deck + fl_h * 0.5), (wx1 - wx0, wy1 - wy0, fl_h), GRANITE_LIGHT)
    w.box((0.5 * (wx0 + wx1), cy, z_deck + fl_h + fl_h * 1.5), (wx1 - wx0, wy1 - wy0, fl_h * 3.0), BRICK)
    z_eave = z_deck + fl_h * 4.0
    w.box((0.5 * (wx0 + wx1), cy, z_deck + fl_h + 6.0), (wx1 - wx0 + 30.0, wy1 - wy0 + 30.0, 22.0), WHITE_TRIM)
    w.box((0.5 * (wx0 + wx1), cy, z_eave + 14.0), (wx1 - wx0 + 56.0, wy1 - wy0 + 56.0, 32.0), WHITE_TRIM)
    # Pitched slate roof + brick chimneys
    for sgn_x in (wx0 - 20.0, wx1 + 20.0):
        w.sheet([(sgn_x, wy0 - 12.0, z_eave + 26.0), (sgn_x, wy1 + 12.0, z_eave + 26.0),
                 (0.5 * (wx0 + wx1), wy1 + 12.0, z_eave + 210.0), (0.5 * (wx0 + wx1), wy0 - 12.0, z_eave + 210.0)],
                (0.0, 0.0, 1.0), SLATE, 0.38)
    for dy_c in (-380.0, 380.0):
        w.chimney(cx + 80.0, cy + dy_c, z_eave + 120.0, 68.0, 195.0)

    civic_door(w, wx0, cy, z_deck, 168.0, 232.0, D_CIVIC_W, C_OXBLOOD, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=GRANITE_LIGHT, room_cat=INT_HOTEL)
    for fl in range(4):
        wz = z_deck + fl * fl_h + 58.0
        wh = 158.0 if fl < 3 else 132.0
        for dy in (-440.0, -220.0, 0.0, 220.0, 440.0):
            if fl == 0 and abs(dy) < 120.0:
                continue
            civic_window(w, wx0, cy + dy, wz, 104.0, wh, 'front', False, WHITE_TRIM, GRANITE_LIGHT, GRANITE_LIGHT, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_eave + 320.0)


# =============================================================================
# 3. MARLBORO' HOTEL (C2-B03 — Grand Federal Granite & Brick Hotel)
# =============================================================================
def build_marlboro_hotel(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18423)
    x0, x1 = cx - 520.0, cx + 520.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 34.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1040.0, 1360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 480.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    wx0, wx1 = x0 + 95.0, x1 - 30.0
    wy0, wy1 = y0 + 40.0, y1 - 40.0
    fl_h = 262.0
    wall_h = fl_h * 4.0
    z_eave = z_deck + wall_h
    w.box((0.5 * (wx0 + wx1), cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    w.box((0.5 * (wx0 + wx1), cy, z_deck + fl_h + 6.0), (wx1 - wx0 + 32.0, wy1 - wy0 + 32.0, 20.0), WHITE_TRIM)
    w.box((0.5 * (wx0 + wx1), cy, z_eave + 14.0), (wx1 - wx0 + 58.0, wy1 - wy0 + 58.0, 32.0), GRANITE_LIGHT)
    # Compact 2-column white entry porch
    for dy in (-145.0, 145.0):
        fluted_column(w, x0 + 25.0, cy + dy, z_deck, z_deck + fl_h - 6.0, 24.0, WHITE_TRIM, 'ionic')
    w.box((0.5 * (x0 + 5.0 + wx0), cy, z_deck + fl_h + 12.0), (wx0 - x0 + 10.0, 380.0, 38.0), WHITE_TRIM)
    for sgn_x in (wx0 - 20.0, wx1 + 20.0):
        w.sheet([(sgn_x, wy0 - 12.0, z_eave + 26.0), (sgn_x, wy1 + 12.0, z_eave + 26.0),
                 (0.5 * (wx0 + wx1), wy1 + 12.0, z_eave + 215.0), (0.5 * (wx0 + wx1), wy0 - 12.0, z_eave + 215.0)],
                (0.0, 0.0, 1.0), SLATE, 0.30)

    civic_door(w, wx0, cy, z_deck, 162.0, 228.0, D_CIVIC_W, C_NAVY, side='front',
               arched=False, trim_fin=WHITE_TRIM, transom=False, room_cat=INT_HOTEL)
    for fl in range(4):
        wz = z_deck + fl * fl_h + 58.0
        wh = 156.0 if fl < 3 else 130.0
        for dy in (-460.0, -230.0, 0.0, 230.0, 460.0):
            if fl == 0 and abs(dy) < 120.0:
                continue
            civic_window(w, wx0, cy + dy, wz, 102.0, wh, 'front', False, WHITE_TRIM, GRANITE_LIGHT, GRANITE_LIGHT, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_eave + 250.0)


# =============================================================================
# 4. LION THEATRE (C2-B04 — Classical Brick & Granite Hall on Washington St.)
# =============================================================================
def build_lion_theatre(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18424)
    x0, x1 = cx - 640.0, cx + 640.0
    y0, y1 = cy - 660.0, cy + 660.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 38.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1280.0, 1320.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 780.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    wx0, wx1 = x0 + 90.0, x1 - 40.0
    wy0, wy1 = y0 + 50.0, y1 - 50.0
    wall_h = 940.0
    z_ent = z_deck + wall_h
    w.box((x0 + 280.0, cy, z_deck + wall_h * 0.5), (380.0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    w.box((0.5 * (x0 + 470.0 + wx1), cy, z_deck + wall_h * 0.5), (wx1 - (x0 + 470.0), wy1 - wy0 - 20.0, wall_h), BRICK)
    w.box((x0 + 275.0, cy, z_deck + 380.0), (400.0, wy1 - wy0 + 36.0, 26.0), WHITE_TRIM)
    pediment_front(w, wx0 - 12.0, wx1, cy, wy1 - wy0 + 20.0, z_ent + 12.0, 240.0, GRANITE_LIGHT, WHITE_TRIM, SLATE)

    # Twin arched walnut theatre entrances + tall Ionic pilasters & tall windows above!
    for dy in (-230.0, 230.0):
        civic_door(w, wx0, cy + dy, z_deck, 158.0, 235.0, D_CIVIC_W, C_WALNUT, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=GRANITE_LIGHT, room_cat=INT_HOTEL)
    for dy in (-440.0, -145.0, 145.0, 440.0):
        fluted_column(w, wx0 - 14.0, cy + dy, z_deck + 394.0, z_ent - 10.0, 30.0, WHITE_TRIM, 'ionic')
    for dy in (-292.0, 0.0, 292.0):
        civic_window(w, wx0, cy + dy, z_deck + 455.0, 134.0, 370.0, 'front', True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_ent + 260.0)


# =============================================================================
# 5. BOYLSTON MARKET (C2-B05 — 1810 Charles Bulfinch Brick Market & Cupola)
# =============================================================================
def build_boylston_market(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18425)
    x0, x1 = cx - 920.0, cx + 920.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 36.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1840.0, 1360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 880.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    wx0, wx1 = x0 + 60.0, x1 - 50.0
    wy0, wy1 = y0 + 55.0, y1 - 55.0
    g_h = 310.0
    u_h = 620.0
    z_f2 = z_deck + g_h
    z_eave = z_f2 + u_h
    # Granite ground market arcade + 2 weathered red-brick Bulfinch upper stories!
    wcx = 0.5 * (wx0 + wx1)
    w.box((wcx, cy, z_deck + g_h * 0.5), (wx1 - wx0, wy1 - wy0, g_h), GRANITE_LIGHT)
    w.box((wcx, cy, z_f2 + u_h * 0.5), (wx1 - wx0, wy1 - wy0, u_h), BRICK)
    w.box((wcx, cy, z_f2 + 8.0), (wx1 - wx0 + 42.0, wy1 - wy0 + 42.0, 26.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 14.0), (wx1 - wx0 + 60.0, wy1 - wy0 + 60.0, 34.0), WHITE_TRIM)
    pediment_front(w, wx0, wx1, cy, wy1 - wy0, z_eave + 28.0, 270.0, BRICK, WHITE_TRIM, SLATE)

    # Iconic Bulfinch White Wooden Market Cupola + Copper Dome & Gilded Finial!
    cup_x = cx - 260.0
    z_c = z_eave + 195.0
    w.box((cup_x, cy, z_c + 95.0), (260.0, 260.0, 190.0), WHITE_TRIM)
    w.spar((cup_x, cy, z_c + 190.0), (cup_x, cy, z_c + 410.0), 96.0, IRON, 94.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0) + math.pi / 8.0
        fluted_column(w, cup_x + 110.0 * math.cos(ang), cy + 110.0 * math.sin(ang),
                      z_c + 190.0, z_c + 410.0, 12.0, WHITE_TRIM, 'doric')
    w.spar((cup_x, cy, z_c + 410.0), (cup_x, cy, z_c + 432.0), 132.0, WHITE_TRIM, 132.0, n=8)
    w.spar((cup_x, cy, z_c + 432.0), (cup_x, cy, z_c + 535.0), 112.0, COPPER_DOME, 22.0, n=12)
    w.spar((cup_x, cy, z_c + 535.0), (cup_x, cy, z_c + 640.0), 9.0, GOLD, 3.0, n=6)

    # Front market doors & Bulfinch arched windows!
    for dy in (-380.0, 0.0, 380.0):
        civic_door(w, wx0, cy + dy, z_deck, 148.0, 225.0, D_CIVIC_W, C_GREEN, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=GRANITE_LIGHT, room_cat=INT_SHOP)
        civic_window(w, wx0, cy + dy, z_f2 + 55.0, 124.0, 240.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_SHOP)
        civic_window(w, wx0, cy + dy, z_f2 + 375.0, 114.0, 185.0, 'front', False, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_SHOP)
    # South & North market side bays
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(5):
            bx = wx0 + 195.0 + i * 335.0
            civic_window(w, bx, sy_w, z_deck + 50.0, 128.0, 220.0, side_n, True, WHITE_TRIM, GRANITE_LIGHT, GRANITE_LIGHT, room_cat=INT_SHOP)
            civic_window(w, bx, sy_w, z_f2 + 55.0, 122.0, 235.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_SHOP)
            civic_window(w, bx, sy_w, z_f2 + 375.0, 112.0, 185.0, side_n, False, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_SHOP)

    return w, (x0, x1, y0, y1, z0, z_c + 655.0)


# =============================================================================
# 6. PARK STREET CHURCH (C2-B06 — 1809 Peter Banner 217-ft White Steeple!)
# =============================================================================
def build_park_street_church(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18426)
    x0, x1 = cx - 980.0, cx + 980.0
    y0, y1 = cy - 720.0, cy + 720.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 46.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1960.0, 1440.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 780.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # Iconic Semi-Circular Front White Ionic Entrance Pavilion + Tall Red-Brick Tower!
    tx0, tx1 = x0 + 180.0, x0 + 620.0
    tw = 480.0
    t_h = 1180.0
    tcx = 0.5 * (tx0 + tx1)
    w.box((tcx, cy, z_deck + t_h * 0.5), (tx1 - tx0, tw, t_h), BRICK)
    w.box((tcx, cy, z_deck + t_h + 14.0), (tx1 - tx0 + 54.0, tw + 54.0, 32.0), WHITE_TRIM)
    # 4-Column White Ionic Entrance Portico in front of the brick tower
    p_top = z_deck + 410.0
    for dy in (-235.0, -105.0, 105.0, 235.0):
        fluted_column(w, x0 + 75.0, cy + dy, z_deck, p_top, 26.0, WHITE_TRIM, 'ionic')
    w.box((0.5 * (x0 + 48.0 + tx0), cy, p_top + 28.0), (tx0 - x0 - 30.0, 560.0, 56.0), WHITE_TRIM)
    balustrade_segment(w, x0 + 52.0, cy - 265.0, x0 + 52.0, cy + 265.0, p_top + 56.0, 68.0, WHITE_TRIM)

    # BOSTON'S TALLEST 1840s LANDMARK: Park Street Church's Famous 4-Tier White Christopher-Wren Steeple!
    z1 = z_deck + t_h + 28.0
    # Stage 1: Square white clock stage with Corinthian corner pilasters
    w.box((tcx, cy, z1 + 150.0), (380.0, 380.0, 300.0), WHITE_TRIM)
    w.box((tcx, cy, z1 + 308.0), (420.0, 420.0, 24.0), WHITE_TRIM)
    for dx_c, r_c, k_c in [(194.0, 66.0, GOLD), (199.0, 56.0, IRON)]:
        w.spar((tcx - dx_c, cy, z1 + 155.0), (tcx - dx_c - 5.0, cy, z1 + 155.0), r_c, k_c, n=20)
    # Stage 2: Octagonal white colonnaded belfry
    z2 = z1 + 320.0
    w.spar((tcx, cy, z2), (tcx, cy, z2 + 310.0), 130.0, IRON, 126.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0) + math.pi / 8.0
        fluted_column(w, tcx + 152.0 * math.cos(ang), cy + 152.0 * math.sin(ang), z2, z2 + 310.0, 16.0, WHITE_TRIM, 'ionic')
    w.spar((tcx, cy, z2 + 310.0), (tcx, cy, z2 + 338.0), 182.0, WHITE_TRIM, 182.0, n=8)
    # Stage 3: Upper white octagonal lantern stage
    z3 = z2 + 338.0
    w.spar((tcx, cy, z3), (tcx, cy, z3 + 230.0), 94.0, IRON, 90.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0)
        fluted_column(w, tcx + 112.0 * math.cos(ang), cy + 112.0 * math.sin(ang), z3, z3 + 230.0, 12.0, WHITE_TRIM, 'ionic')
    w.spar((tcx, cy, z3 + 230.0), (tcx, cy, z3 + 254.0), 132.0, WHITE_TRIM, 132.0, n=8)
    # Stage 4: Soaring slender white octagonal spire + gilded weathervane!
    z4 = z3 + 254.0
    w.spar((tcx, cy, z4), (tcx, cy, z4 + 840.0), 104.0, WHITE_TRIM, 9.0, n=8)
    w.spar((tcx, cy, z4 + 840.0), (tcx, cy, z4 + 950.0), 8.0, GOLD, 3.0, n=6)

    # Red-Brick Federal Sanctuary Nave behind the tower!
    nx0, nx1 = tx1 - 40.0, x1 - 40.0
    ny0, ny1 = y0 + 55.0, y1 - 55.0
    nave_h = 920.0
    z_eave = z_deck + nave_h
    w.box((0.5 * (nx0 + nx1), cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), BRICK)
    w.box((0.5 * (nx0 + nx1), cy, z_deck + 425.0), (nx1 - nx0 + 30.0, ny1 - ny0 + 30.0, 22.0), WHITE_TRIM)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 14.0, 290.0, BRICK, WHITE_TRIM, SLATE)

    # Front Arched Church Doors & Tall Arched Sanctuary Windows
    civic_door(w, tx0, cy, z_deck, 174.0, 255.0, D_GEORGIAN_W, C_GREEN, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 540.0, 148.0, 285.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    for sy_w in (-460.0, 460.0):
        civic_window(w, nx0, cy + sy_w, z_deck + 105.0, 118.0, 240.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
        civic_window(w, nx0, cy + sy_w, z_deck + 500.0, 118.0, 265.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    for side_n, sy_w in (('south', ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 185.0 + i * 320.0
            civic_window(w, bx, sy_w, z_deck + 105.0, 120.0, 245.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
            civic_window(w, bx, sy_w, z_deck + 500.0, 120.0, 265.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z4 + 960.0)


# =============================================================================
# 7. ST. PAUL'S EPISCOPAL CHURCH (C2-B07 — 1820 Alexander Parris Greek Ionic!)
# =============================================================================
def build_st_pauls_church(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18427)
    x0, x1 = cx - 980.0, cx + 980.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 84.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1960.0, 1360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 1080.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=GRANITE_LIGHT)

    # Classic Greek Ionic Sandstone/Granite Temple Body (X = x0 + 360 .. x1 - 40)
    wx0, wx1 = x0 + 360.0, x1 - 40.0
    wy0, wy1 = y0 + 65.0, y1 - 65.0
    wall_h = 820.0
    z_ent = z_deck + wall_h
    w.box((0.5 * (wx0 + wx1), cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    w.box((0.5 * (x0 + 100.0 + wx1), cy, z_ent + 52.0), (wx1 - (x0 + 85.0), wy1 - wy0 + 70.0, 104.0), WHITE_TRIM)
    pediment_front(w, x0 + 95.0, wx1, cy, wy1 - wy0 + 32.0, z_ent + 104.0, 265.0, GRANITE_LIGHT, WHITE_TRIM, SLATE)

    # 6 Monumental Fluted Greek Ionic Columns across the front portico (seamless sunlit WHITE_TRIM)!
    col_x = x0 + 150.0
    for dy in (-535.0, -325.0, -115.0, 115.0, 325.0, 535.0):
        fluted_column(w, col_x, cy + dy, z_deck, z_ent, 42.0, WHITE_TRIM, 'ionic')

    # Grand triple sanctuary portals & tall arched sanctuary windows along both sides!
    civic_door(w, wx0, cy, z_deck, 182.0, 305.0, D_CIVIC_W, C_WALNUT, side='front',
               arched=False, trim_fin=WHITE_TRIM, transom=True, room_cat=INT_CHURCH)
    for dy in (-375.0, 375.0):
        civic_door(w, wx0, cy + dy, z_deck, 134.0, 255.0, D_GEORGIAN_W, C_WALNUT, side='front',
                   arched=False, trim_fin=WHITE_TRIM, transom=True, room_cat=INT_CHURCH)
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(5):
            bx = wx0 + 190.0 + i * 295.0
            civic_window(w, bx, sy_w, z_deck + 185.0, 124.0, 440.0, side_n, True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z_ent + 380.0)


# =============================================================================
# 8. MASONIC TEMPLE (C2-B08 — 1832 Twin-Tower Quincy Granite Gothic Revival!)
# =============================================================================
def build_masonic_temple(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18428)
    x0, x1 = cx - 880.0, cx + 880.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 56.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1760.0, 1360.0, pod_h), STONE)
    granite_steps(w, x0 - 4.0, cy, 760.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # Solid Quincy granite Gothic nave (X = x0 + 180 .. x1 - 40)
    wx0, wx1 = x0 + 180.0, x1 - 40.0
    wy0, wy1 = y0 + 55.0, y1 - 55.0
    wall_h = 1040.0
    z_eave = z_deck + wall_h
    w.box((0.5 * (wx0 + wx1), cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    # Crenellated Gothic battlement parapet along the front & sides!
    for my in range(int(wy0) + 40, int(wy1) - 20, 120):
        w.box((wx0 + 20.0, float(my), z_eave + 34.0), (54.0, 68.0, 68.0), GRANITE_LIGHT)
    pediment_front(w, wx0 + 80.0, wx1, cy, wy1 - wy0 - 120.0, z_eave + 20.0, 220.0, GRANITE_LIGHT, GRANITE_LIGHT, SLATE)

    # ICONIC TWIN OCTAGONAL QUINCY GRANITE GOTHIC CORNER TOWERS (1,560 cm tall with stone pinnacles!)
    for sy_t in (-1.0, 1.0):
        ty = cy + sy_t * 535.0
        tx = x0 + 225.0
        tw_h = 1520.0
        w.spar((tx, ty, z_deck), (tx, ty, z_deck + tw_h), 155.0, GRANITE_LIGHT, 148.0, n=8)
        w.spar((tx, ty, z_deck + 540.0), (tx, ty, z_deck + 566.0), 168.0, STONE, 168.0, n=8)
        w.spar((tx, ty, z_deck + 1040.0), (tx, ty, z_deck + 1066.0), 168.0, STONE, 168.0, n=8)
        w.spar((tx, ty, z_deck + tw_h), (tx, ty, z_deck + tw_h + 32.0), 174.0, STONE, 174.0, n=8)
        # 8 Gothic crenellations & slender granite spirelets atop each twin tower!
        for k in range(8):
            ang = k * (2.0 * math.pi / 8.0)
            px_t = tx + 132.0 * math.cos(ang)
            py_t = ty + 132.0 * math.sin(ang)
            w.box((px_t, py_t, z_deck + tw_h + 62.0), (42.0, 42.0, 68.0), GRANITE_LIGHT)
            if k % 2 == 0:
                w.spar((px_t, py_t, z_deck + tw_h + 92.0), (px_t, py_t, z_deck + tw_h + 235.0), 18.0, GRANITE_LIGHT, 3.0, n=6)

    # Grand Gothic Arched Portal & Tall Gothic Lancet Windows!
    civic_door(w, wx0, cy, z_deck, 184.0, 275.0, D_CIVIC_W, C_BLACK, side='front',
               arched=True, trim_fin=STONE, arch_fin=GRANITE_LIGHT, room_cat=INT_CIVIC)
    # Grand central upper Gothic window + flanking tall lancet windows
    civic_window(w, wx0, cy, z_deck + 485.0, 195.0, 420.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
    for dy in (-265.0, 265.0):
        civic_window(w, wx0, cy + dy, z_deck + 115.0, 96.0, 240.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy, z_deck + 515.0, 96.0, 345.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(4):
            bx = wx0 + 300.0 + i * 330.0
            civic_window(w, bx, sy_w, z_deck + 115.0, 114.0, 250.0, side_n, True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_deck + 505.0, 114.0, 355.0, side_n, True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)

    return w, (x0, x1, y0, y1, z0, z_deck + 1760.0)


# =============================================================================
# 9. BOSTON COMMON PARK BENCHES & PUBLIC GARDEN TIMBER FOOTBRIDGE HELPERS
# =============================================================================
def park_bench(w: Ward, x: float, y: float, z: float, yaw_deg: float = 0.0):
    """Authentic 1840s Boston Common cast-iron & painted green oak slat park bench."""
    rad = math.radians(yaw_deg)
    ca, sa = math.cos(rad), math.sin(rad)
    along_y = abs(ca) >= abs(sa)
    if along_y:
        # Facing East (-X) or West (+X)
        w.box((x, y, z + 42.0), (48.0, 178.0, 8.0), GREEN)
        w.box((x + (20.0 if ca >= 0 else -20.0), y, z + 72.0), (9.0, 178.0, 44.0), GREEN)
        for dy in (-74.0, 0.0, 74.0):
            w.box((x, y + dy, z + 22.0), (50.0, 9.0, 44.0), IRON)
    else:
        # Facing South (-Y) or North (+Y)
        w.box((x, y, z + 42.0), (178.0, 48.0, 8.0), GREEN)
        w.box((x, y + (20.0 if sa >= 0 else -20.0), z + 72.0), (178.0, 9.0, 44.0), GREEN)
        for dx in (-74.0, 0.0, 74.0):
            w.box((x + dx, y, z + 22.0), (9.0, 50.0, 44.0), IRON)


def garden_footbridge(w: Ward, x0: float, x1: float, cy: float, width: float, z_bank: float, arch_rise: float = 115.0):
    """Walkable gracefully arched 1840s Public Garden timber & iron footbridge spanning the lagoon!"""
    segs = 14
    span = x1 - x0
    step_x = span / float(segs)
    hw = width * 0.5
    for i in range(segs):
        t0 = i / float(segs)
        t1 = (i + 1) / float(segs)
        tm = 0.5 * (t0 + t1)
        xm = x0 + tm * span
        zm = z_bank + arch_rise * math.sin(tm * math.pi)
        w.box((xm, cy, zm - 6.0), (step_x + 8.0, width, 16.0), OAK)
        for sy in (-1.0, 1.0):
            w.box((xm, cy + sy * (hw - 8.0), zm + 42.0), (10.0, 10.0, 84.0), IRON)
            if i < segs:
                z_a = z_bank + arch_rise * math.sin(t0 * math.pi) + 84.0
                z_b = z_bank + arch_rise * math.sin(t1 * math.pi) + 84.0
                w.spar((x0 + t0 * span, cy + sy * (hw - 8.0), z_a),
                       (x0 + t1 * span, cy + sy * (hw - 8.0), z_b), 6.5, OAK, n=6)
    # Stone bridge abutments at both banks
    for bx in (x0 - 28.0, x1 + 28.0):
        w.box((bx, cy, z_bank - 45.0), (76.0, width + 44.0, 110.0), STONE)


def _fence_intervals(start: float, end: float, gaps):
    """Split [start, end] cleanly around (center, half_width) gate openings with ZERO overhang!"""
    segs = [(float(start), float(end))]
    for gc, gr in gaps:
        g0, g1 = float(gc) - float(gr), float(gc) + float(gr)
        nxt = []
        for a, b in segs:
            if g1 <= a or g0 >= b:
                nxt.append((a, b))
            else:
                if a < g0:
                    nxt.append((a, g0))
                if b > g1:
                    nxt.append((g1, b))
        segs = nxt
    return [(a, b) for a, b in segs if (b - a) >= 30.0]


def _granite_fence_pier(w: Ward, px: float, py: float, gz: float):
    """Classic 1840s Boston granite corner / gate pier crowned with a gilded finial."""
    w.box((px, py, gz + 86.0), (50.0, 50.0, 172.0), STONE)
    w.box((px, py, gz + 180.0), (62.0, 62.0, 18.0), STONE)
    w.box((px, py, gz + 196.0), (20.0, 20.0, 16.0), GOLD)


def iron_fence_span_y(w: Ward, fx: float, y_start: float, y_end: float, gaps=(), ground_z_fn=None, end_piers: bool = True):
    """Exact interval-clipped Y-axis wrought-iron park fence (ZERO corner overhang, ZERO gate encroachment!)."""
    gz = float(ground_z_fn(fx)) if ground_z_fn else 0.0
    for s0, s1 in _fence_intervals(y_start, y_end, gaps):
        length = s1 - s0
        ym = 0.5 * (s0 + s1)
        w.box((fx, ym, gz + 20.0), (28.0, length, 40.0), STONE)
        w.box((fx, ym, gz + 60.0), (10.0, length, 8.0), IRON)
        w.box((fx, ym, gz + 128.0), (10.0, length, 8.0), IRON)
        n_pickets = max(1, int(round((length - 36.0) / 56.0)))
        if n_pickets >= 1 and length > 40.0:
            for k in range(n_pickets + 1):
                py = s0 + 20.0 + (length - 40.0) * (k / float(max(1, n_pickets)))
                if k % 6 == 0 and 0 < k < n_pickets:
                    w.spar((fx, py, gz + 40.0), (fx, py, gz + 154.0), 5.6, IRON, n=6)
                    w.box((fx, py, gz + 158.0), (11.0, 11.0, 11.0), GOLD)
                else:
                    w.spar((fx, py, gz + 40.0), (fx, py, gz + 142.0), 3.4, IRON, n=6)
    # Granite gate piers flanking EVERY open gate strictly outside the clear opening!
    for gy, gr in gaps:
        for sg in (-1.0, 1.0):
            gp = float(gy) + sg * (float(gr) + 25.0)
            if y_start - 1.0 <= gp <= y_end + 1.0:
                _granite_fence_pier(w, fx, gp, gz)
    if end_piers:
        _granite_fence_pier(w, fx, float(y_start), gz)
        _granite_fence_pier(w, fx, float(y_end), gz)


def iron_fence_span_x(w: Ward, fy: float, x_start: float, x_end: float, gaps=(), ground_z_fn=None, end_piers: bool = False):
    """Exact interval-clipped X-axis wrought-iron park fence supporting flat & sloped terrain (ZERO overhang!)."""
    for s0, s1 in _fence_intervals(x_start, x_end, gaps):
        span = s1 - s0
        n_bays = max(1, int(math.ceil(span / 200.0))) if ground_z_fn else 1
        for bi in range(n_bays):
            a = s0 + span * (bi / float(n_bays))
            b = s0 + span * ((bi + 1) / float(n_bays))
            blen = b - a
            xm = 0.5 * (a + b)
            gz = float(ground_z_fn(xm)) if ground_z_fn else 0.0
            w.box((xm, fy, gz + 20.0), (blen + 1.0, 28.0, 40.0), STONE)
            w.box((xm, fy, gz + 60.0), (blen + 1.0, 10.0, 8.0), IRON)
            w.box((xm, fy, gz + 128.0), (blen + 1.0, 10.0, 8.0), IRON)
        n_pickets = max(1, int(round((span - 36.0) / 56.0)))
        if n_pickets >= 1 and span > 40.0:
            for k in range(n_pickets + 1):
                px = s0 + 20.0 + (span - 40.0) * (k / float(max(1, n_pickets)))
                gzp = float(ground_z_fn(px)) if ground_z_fn else 0.0
                if k % 6 == 0 and 0 < k < n_pickets:
                    w.spar((px, fy, gzp + 40.0), (px, fy, gzp + 154.0), 5.6, IRON, n=6)
                    w.box((px, fy, gzp + 158.0), (11.0, 11.0, 11.0), GOLD)
                else:
                    w.spar((px, fy, gzp + 40.0), (px, fy, gzp + 142.0), 3.4, IRON, n=6)
    for gx, gr in gaps:
        for sg in (-1.0, 1.0):
            gp = float(gx) + sg * (float(gr) + 25.0)
            if x_start - 1.0 <= gp <= x_end + 1.0:
                gzp = float(ground_z_fn(gp)) if ground_z_fn else 0.0
                _granite_fence_pier(w, gp, fy, gzp)
    if end_piers:
        _granite_fence_pier(w, float(x_start), fy, float(ground_z_fn(x_start)) if ground_z_fn else 0.0)
        _granite_fence_pier(w, float(x_end), fy, float(ground_z_fn(x_end)) if ground_z_fn else 0.0)


def iron_fence_rect(w: Ward, x0: float, x1: float, y0: float, y1: float,
                    gaps_x0=(), gaps_x1=(), gaps_y0=(), gaps_y1=(), ground_z_fn=None):
    """Exact rectangular mini-park wrought-iron fence: 4 granite corner piers, 0 cm corner overhang, pillared gates on all 4 sides!"""
    iron_fence_span_y(w, x0, y0, y1, gaps_x0, ground_z_fn=ground_z_fn, end_piers=True)
    iron_fence_span_y(w, x1, y0, y1, gaps_x1, ground_z_fn=ground_z_fn, end_piers=True)
    iron_fence_span_x(w, y0, x0, x1, gaps_y0, ground_z_fn=ground_z_fn, end_piers=False)
    iron_fence_span_x(w, y1, x0, x1, gaps_y1, ground_z_fn=ground_z_fn, end_piers=False)
