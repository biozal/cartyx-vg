"""100% Handcrafted, Watertight 3D Architectural Landmarks for 1840s Boston — Chunk #4
(West End, Bulfinch Triangle & Canal Depots).

All 6 landmarks are real landmarks printed on the 1840 Boston city map, built to the verified
Chunk #1-#3 watertight Ward standard (ZERO light bleed in Day/Golden/Dusk, ZERO door/window
occlusion verified by audit_landmark_openings()):
  1. American House (#9 — 1835 Hanover Street 5-story grand granite hotel with iron balcony)
  2. National Theatre (#16 — 1836 Portland & Travers St. Greek Revival brick playhouse)
  3. Leverett Street Jail (1822 Alexander Parris rusticated Quincy granite prison & gatehouse)
  4. Green Street Church (1826 West End red-brick sanctuary with white gable entry portico,
     eye-level gilded cross, circular rose window, 5.2 m cathedral windows & soaring white spire)
  5. Massachusetts General Hospital — Bulfinch Building (1821 light-granite Ionic portico &
     iconic domed surgical amphitheater "Ether Dome")
  6. Boston & Lowell Railroad Depot (1835 Causeway St. arched brick & granite terminal with
     gilded station clock pediment, passenger platform & twin iron rail tracks)
"""
import math
from ward import Ward
from boston_mesh import (
    BRICK, STONE, SLATE, WOOD, IVORY, OAK, GREEN, GLASS, IRON, GOLD, FIRE, FRONT, DOOR,
    D_CIVIC_W, D_GEORGIAN_W, D_GLAZED_W, D_TAVERN_W, D_ARCHED_W, D_BRACED_W,
    C_NATIVE, C_WALNUT, C_OXBLOOD, C_NAVY, C_BLACK, C_GREEN, C_SLATE,
)
from boston_1840_landmarks import (
    GRANITE_LIGHT, COPPER_DOME, WHITE_TRIM,
    INT_CIVIC, INT_CHURCH, INT_HOTEL, INT_SHOP,
    add_retaining_plinth, granite_steps, fluted_column, balustrade_segment,
    pediment_front, civic_window, civic_door, classical_dome,
)


# =============================================================================
# 1. AMERICAN HOUSE (#9 — 1835 Hanover Street Grand Granite Hotel!)
# =============================================================================
def build_american_house(cx: float, cy: float, gz_front: float, gz_back: float):
    """Iconic 1835 Lewis Rice Hanover Street Hotel (#9 on 1840 Boston map):
    Grand 5-story Chelmsford light-granite ashlar facade, columned ground lobby arcade,
    ornate 2nd-floor wrought-iron hotel balcony, classical dentil cornice & rooftop
    balustrade with ceremonial flagpole, and warm veiled-curtain guest suites!"""
    w = Ward(18441)
    x0, x1 = cx - 660.0, cx + 660.0    # 13.2 m deep
    y0, y1 = cy - 1080.0, cy + 1080.0  # 21.6 m grand Hanover St. frontage!
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 34.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1320.0, 2160.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 880.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=GRANITE_LIGHT)

    wx0, wx1 = x0 + 90.0, x1 - 35.0
    wy0, wy1 = y0 + 40.0, y1 - 40.0
    wcx = 0.5 * (wx0 + wx1)
    fl_h = 265.0
    wall_h = fl_h * 5.0   # Grand 5-story Boston hotel (13.25 m tall!)
    z_eave = z_deck + wall_h

    # Main 5-story light-granite ashlar hotel block
    w.box((wcx, cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    # Bold granite belt course above ground arcade + classical projecting main cornice & roof balustrade!
    w.box((wcx, cy, z_deck + fl_h + 10.0), (wx1 - wx0 + 36.0, wy1 - wy0 + 36.0, 24.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 18.0), (wx1 - wx0 + 66.0, wy1 - wy0 + 66.0, 38.0), WHITE_TRIM)
    # Flat-backed hip/slate hotel roof + continuous classical rooftop parapet balustrade!
    w.box((wcx, cy, z_eave + 78.0), (wx1 - wx0 - 40.0, wy1 - wy0 - 40.0, 88.0), SLATE)
    balustrade_segment(w, wx0 + 18.0, wy0 + 28.0, wx0 + 18.0, wy1 - 28.0, z_eave + 38.0, 68.0, WHITE_TRIM)
    # Ceremonial rooftop flagpole (famous from the 1840s Lewis Rice lithograph!)
    w.spar((wx0 + 140.0, cy, z_eave + 115.0), (wx0 + 140.0, cy, z_eave + 520.0), 8.0, WHITE_TRIM, 4.0, n=8)
    w.spar((wx0 + 140.0, cy, z_eave + 520.0), (wx0 + 140.0, cy, z_eave + 550.0), 14.0, GOLD, 14.0, n=10)

    # Ornate 2nd-floor projecting iron balcony deck & railing across center lobby entrance!
    bal_x0 = x0 + 12.0
    w.box((0.5 * (bal_x0 + wx0), cy, z_deck + fl_h + 10.0), (wx0 - bal_x0 + 8.0, 1140.0, 24.0), GRANITE_LIGHT)
    # 6 slender Doric lobby arcade columns well clear of all ground doors & windows!
    for dy_c in (-545.0, -345.0, -145.0, 145.0, 345.0, 545.0):
        fluted_column(w, bal_x0 + 16.0, cy + dy_c, z_deck, z_deck + fl_h - 4.0, 18.0, WHITE_TRIM, 'doric')
    balustrade_segment(w, bal_x0 + 14.0, cy - 555.0, bal_x0 + 14.0, cy + 555.0, z_deck + fl_h + 22.0, 56.0, IRON)

    # Grand central double hotel entrance + flanking Hanover St. arcade entrances
    civic_door(w, wx0, cy, z_deck, 174.0, 238.0, D_CIVIC_W, C_WALNUT, side='front',
               arched=False, trim_fin=WHITE_TRIM, transom=True, room_cat=INT_HOTEL)
    for dy_d in (-745.0, 745.0):
        civic_door(w, wx0, cy + dy_d, z_deck, 142.0, 224.0, D_GLAZED_W, C_BLACK, side='front',
                   arched=False, trim_fin=WHITE_TRIM, transom=True, room_cat=INT_HOTEL)
    # Ground-floor parlor & coffee-room windows (cleanly positioned between lobby columns!)
    for dy_g in (-910.0, -445.0, -245.0, 245.0, 445.0, 910.0):
        civic_window(w, wx0, cy + dy_g, z_deck + 54.0, 108.0, 178.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_HOTEL)
    # Upper 4 floors of stately veiled hotel guest suite windows (9 bays wide!)
    upper_dys = (-910.0, -685.0, -455.0, -230.0, 0.0, 230.0, 455.0, 685.0, 910.0)
    for fl in range(1, 5):
        wz = z_deck + fl * fl_h + 52.0
        wh = 166.0 if fl < 4 else 136.0
        for dy in upper_dys:
            civic_window(w, wx0, cy + dy, wz, 108.0, wh, 'front', fl == 1, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_HOTEL)
    # South & North hotel return elevations
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for fl in range(5):
            wz = z_deck + fl * fl_h + 54.0
            wh = 164.0 if fl < 4 else 136.0
            for bx in (wx0 + 240.0, wx0 + 560.0, wx0 + 880.0):
                civic_window(w, bx, sy_w, wz, 106.0, wh, side_n, False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_eave + 560.0)


# =============================================================================
# 2. NATIONAL THEATRE (#16 — 1836 Portland & Travers St. Greek Revival Playhouse!)
# =============================================================================
def build_national_theatre(cx: float, cy: float, gz_front: float, gz_back: float):
    """Historic 1836 National Theatre (#16 on 1840 Boston map, Bulfinch Triangle):
    Monumental 4-column white Ionic Greek Revival entrance portico, triangular pediment
    with gilded theatrical lyre emblem, red-brick & white-trimmed auditorium block,
    grand triple crimson theatre portals & warm glowing velvet box windows!"""
    w = Ward(18442)
    x0, x1 = cx - 900.0, cx + 900.0    # 18.0 m deep theatre hall
    y0, y1 = cy - 740.0, cy + 740.0    # 14.8 m wide
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 54.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1800.0, 1480.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 1020.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=GRANITE_LIGHT)

    # Main Red-Brick Auditorium Hall recessed behind the projecting Ionic portico!
    wx0, wx1 = x0 + 270.0, x1 - 40.0
    wy0, wy1 = y0 + 50.0, y1 - 50.0
    wcx = 0.5 * (wx0 + wx1)
    wall_h = 920.0
    z_eave = z_deck + wall_h
    w.box((wcx, cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), BRICK)
    w.box((wcx, cy, z_deck + 340.0), (wx1 - wx0 + 30.0, wy1 - wy0 + 30.0, 22.0), WHITE_TRIM)
    # Full-depth Greek entablature & triangular pediment projecting forward over the portico!
    w.box((0.5 * (x0 + 55.0 + wx1), cy, z_eave + 44.0), (wx1 - (x0 + 45.0), wy1 - wy0 + 66.0, 88.0), WHITE_TRIM)
    pediment_front(w, x0 + 48.0, wx1, cy, wy1 - wy0 + 30.0, z_eave + 88.0, 275.0, WHITE_TRIM, WHITE_TRIM, SLATE)
    # Gilded theatrical crest/lyre medallion centered inside the white front pediment!
    w.spar((x0 + 44.0, cy, z_eave + 195.0), (x0 + 28.0, cy, z_eave + 195.0), 66.0, GOLD, n=20)
    w.spar((x0 + 26.0, cy, z_eave + 195.0), (x0 + 20.0, cy, z_eave + 195.0), 46.0, BRICK, n=20)
    w.box((x0 + 18.0, cy, z_eave + 195.0), (6.0, 12.0, 62.0), GOLD)

    # 4 Monumental Fluted White Ionic Portico Columns (cleanly framing the 3 theatre doors!)
    col_x = x0 + 110.0
    for dy_c in (-545.0, -195.0, 195.0, 545.0):
        fluted_column(w, col_x, cy + dy_c, z_deck, z_eave, 38.0, WHITE_TRIM, 'ionic')

    # Grand triple arched crimson playhouse doors + tall foyer balcony windows behind the portico!
    for dy_d, dw in [(-370.0, 146.0), (0.0, 178.0), (370.0, 146.0)]:
        civic_door(w, wx0, cy + dy_d, z_deck, dw, 250.0, D_CIVIC_W, C_OXBLOOD, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_HOTEL)
        civic_window(w, wx0, cy + dy_d, z_deck + 435.0, 134.0, 285.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_HOTEL)
    # South & North auditorium brick flank windows
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(4):
            bx = wx0 + 200.0 + i * 345.0
            civic_window(w, bx, sy_w, z_deck + 95.0, 118.0, 210.0, side_n, True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_HOTEL)
            civic_window(w, bx, sy_w, z_deck + 440.0, 118.0, 265.0, side_n, True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_eave + 380.0)


# =============================================================================
# 3. LEVERETT STREET JAIL (1822 Alexander Parris Rusticated Quincy Granite!)
# =============================================================================
def build_leverett_jail(cx: float, cy: float, gz_front: float, gz_back: float):
    """Historic 1822 Leverett Street Jail ('Jail' on 1840 Boston map, designed by Alexander Parris):
    Massive rough-dressed Quincy granite keeper's bastion & cellblock wings, heavy iron-braced
    oak gatehouse portal, recessed iron-grated granite windows, corner stone turrets & slate hip roof!"""
    w = Ward(18443)
    x0, x1 = cx - 860.0, cx + 860.0    # 17.2 m deep
    y0, y1 = cy - 760.0, cy + 760.0    # 15.2 m wide
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 44.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1720.0, 1520.0, pod_h), STONE)
    granite_steps(w, x0 - 4.0, cy, 520.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=STONE)

    # Central heavy rusticated granite keeper's gatehouse + flanking cellblock wings
    wx0, wx1 = x0 + 95.0, x1 - 45.0
    wy0, wy1 = y0 + 55.0, y1 - 55.0
    wcx = 0.5 * (wx0 + wx1)
    wall_h = 860.0
    z_eave = z_deck + wall_h
    w.box((wcx, cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), STONE)
    # Heavy stone belt course & crenellated parapet wall atop the granite bastion
    w.box((wcx, cy, z_deck + 340.0), (wx1 - wx0 + 28.0, wy1 - wy0 + 28.0, 26.0), GRANITE_LIGHT)
    w.box((wcx, cy, z_eave + 18.0), (wx1 - wx0 + 52.0, wy1 - wy0 + 52.0, 38.0), GRANITE_LIGHT)
    # 4 corner stone bastion piers rising into low crenellated watch turrets!
    for sx_t in (wx0 + 48.0, wx1 - 48.0):
        for sy_t in (wy0 + 48.0, wy1 - 48.0):
            w.box((sx_t, sy_t, z_eave + 78.0), (145.0, 145.0, 125.0), STONE)
            w.box((sx_t, sy_t, z_eave + 148.0), (165.0, 165.0, 22.0), GRANITE_LIGHT)
    # Low recessed pitched slate roof behind the stone parapet
    pediment_front(w, wx0 + 60.0, wx1 - 60.0, cy, wy1 - wy0 - 110.0, z_eave + 34.0, 195.0, STONE, GRANITE_LIGHT, SLATE)

    # Projecting central granite portal surround framing the heavy braced oak prison gate!
    gx0 = wx0 - 42.0
    w.box((0.5 * (gx0 + wx0), cy, z_deck + 425.0), (42.0, 380.0, 850.0), GRANITE_LIGHT)
    w.box((0.5 * (gx0 + wx0), cy, z_deck + 868.0), (62.0, 420.0, 36.0), STONE)
    civic_door(w, gx0, cy, z_deck, 174.0, 255.0, D_BRACED_W, C_SLATE, side='front',
               arched=True, trim_fin=STONE, arch_fin=STONE, room_cat=INT_CIVIC)
    civic_window(w, gx0, cy, z_deck + 475.0, 126.0, 215.0, 'front', True, IRON, STONE, STONE, room_cat=INT_CIVIC)

    # Flanking recessed granite cellblock windows with iron trim
    for dy in (-490.0, -310.0, 310.0, 490.0):
        civic_window(w, wx0, cy + dy, z_deck + 95.0, 102.0, 180.0, 'front', False, IRON, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy, z_deck + 465.0, 102.0, 180.0, 'front', False, IRON, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(4):
            bx = wx0 + 235.0 + i * 335.0
            civic_window(w, bx, sy_w, z_deck + 95.0, 100.0, 175.0, side_n, False, IRON, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_deck + 465.0, 100.0, 175.0, side_n, False, IRON, STONE, GRANITE_LIGHT, room_cat=INT_CIVIC)

    return w, (x0, x1, y0, y1, z0, z_eave + 260.0)


# =============================================================================
# 4. GREEN STREET CHURCH (1826 West End Red-Brick Sanctuary & White Steeple!)
# =============================================================================
def build_green_st_church(cx: float, cy: float, gz_front: float, gz_back: float):
    """Unmistakable 1826 West End New England Church ('Church' on 1840 map at Green & Chambers):
    Built with our approved unmistakable church silhouette (ZERO watertable-over-door overlap!):
    - White-columned gable church portico crowned at eye-level by a gleaming GILDED CROSS
    - Circular leaded ROSE WINDOW with 8 radial white mullions & golden medallion dead-center on the tower
    - Full-height soaring 5.2 m arched cathedral sanctuary windows
    - Steep slate church roof, projecting brick bell tower, louvered white belfry, open 8-column
      white bell cupola with visible cast-bronze bell, tall tapered white spire & gilded summit cross!"""
    w = Ward(18444)
    x0, x1 = cx - 880.0, cx + 880.0
    y0, y1 = cy - 660.0, cy + 660.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 54.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1760.0, 1320.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 620.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=GRANITE_LIGHT)

    # 1) Main Red-Brick Sanctuary Nave with steep-pitched church gable roof
    nx0, nx1 = x0 + 260.0, x1 - 45.0
    ny0, ny1 = y0 + 55.0, y1 - 55.0
    ncx = 0.5 * (nx0 + nx1)
    nave_h = 790.0
    z_eave = z_deck + nave_h
    w.box((ncx, cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), BRICK)
    w.box((ncx, cy, z_deck + 32.0), (nx1 - nx0 + 26.0, ny1 - ny0 + 26.0, 64.0), GRANITE_LIGHT)
    w.box((ncx, cy, z_eave + 14.0), (nx1 - nx0 + 56.0, ny1 - ny0 + 56.0, 32.0), WHITE_TRIM)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 28.0, 340.0, BRICK, WHITE_TRIM, SLATE)
    for dy_b in (-585.0, -295.0, 295.0, 585.0):
        w.box((nx0 - 10.0, cy + dy_b, z_deck + nave_h * 0.5), (34.0, 52.0, nave_h), BRICK)
        w.box((nx0 - 14.0, cy + dy_b, z_eave - 12.0), (42.0, 64.0, 24.0), WHITE_TRIM)

    # 2) Projecting Central Red-Brick Bell Tower (with split granite watertable clear of doorway!)
    tx0, tx1 = x0 + 115.0, x0 + 535.0
    tcx = 0.5 * (tx0 + tx1)
    tw_w = 500.0
    tw_h = 1140.0
    z_tw_top = z_deck + tw_h
    w.box((tcx, cy, z_deck + tw_h * 0.5), (tx1 - tx0, tw_w, tw_h), BRICK)
    for sy_wt in (-188.0, 188.0):
        w.box((tcx, cy + sy_wt, z_deck + 32.0), (tx1 - tx0 + 24.0, 148.0, 64.0), GRANITE_LIGHT)
    w.box((tcx, cy, z_deck + 845.0), (tx1 - tx0 + 34.0, tw_w + 34.0, 24.0), WHITE_TRIM)
    w.box((tcx, cy, z_tw_top + 16.0), (tx1 - tx0 + 54.0, tw_w + 54.0, 34.0), WHITE_TRIM)
    for dy_p in (-220.0, 220.0):
        fluted_column(w, tx0 - 8.0, cy + dy_p, z_deck + 360.0, z_tw_top, 18.0, WHITE_TRIM, 'doric')
    balustrade_segment(w, tx0 + 18.0, cy - 230.0, tx0 + 18.0, cy + 230.0, z_tw_top + 32.0, 58.0, WHITE_TRIM)
    for dx_u in (-185.0, 185.0):
        for dy_u in (-225.0, 225.0):
            w.box((tcx + dx_u, cy + dy_u, z_tw_top + 64.0), (32.0, 32.0, 64.0), WHITE_TRIM)
            w.spar((tcx + dx_u, cy + dy_u, z_tw_top + 96.0), (tcx + dx_u, cy + dy_u, z_tw_top + 142.0), 12.0, GOLD, 3.0, n=8)

    # 3) White-Columned Gable Entry Portico + Gleaming Eye-Level Gilded Cross!
    px0 = x0 + 14.0
    p_h = 318.0
    for dy_c in (-178.0, -112.0, 112.0, 178.0):
        fluted_column(w, px0 + 22.0, cy + dy_c, z_deck, z_deck + p_h, 17.0, WHITE_TRIM, 'doric')
    w.box((0.5 * (px0 + tx0), cy, z_deck + p_h + 18.0), (tx0 - px0 + 24.0, 412.0, 36.0), WHITE_TRIM)
    pediment_front(w, px0 - 6.0, tx0 + 6.0, cy, 412.0, z_deck + p_h + 36.0, 118.0, WHITE_TRIM, WHITE_TRIM, SLATE)
    z_xc = z_deck + p_h + 154.0
    w.box((px0 + 14.0, cy, z_xc + 48.0), (14.0, 14.0, 108.0), GOLD)
    w.box((px0 + 14.0, cy, z_xc + 68.0), (14.0, 74.0, 14.0),  GOLD)

    # 4) Circular Leaded Rose Window dead-center above the entry cross!
    rz = z_deck + 675.0
    w.spar((tx0 - 2.0,  cy, rz), (tx0 - 16.0, cy, rz), 132.0, WHITE_TRIM, n=24)
    w.spar((tx0 - 12.0, cy, rz), (tx0 - 20.0, cy, rz), 114.0, GLASS,      n=24)
    w.spar((tx0 - 18.0, cy, rz), (tx0 - 24.0, cy, rz),  44.0, GOLD,       n=16)
    w.spar((tx0 - 22.0, cy, rz), (tx0 - 26.0, cy, rz),  26.0, WHITE_TRIM, n=12)
    for k in range(8):
        ang = k * (math.pi / 4.0)
        w.spar((tx0 - 20.0, cy, rz), (tx0 - 20.0, cy + 114.0 * math.cos(ang), rz + 114.0 * math.sin(ang)), 5.5, WHITE_TRIM, 5.5, n=6)
    civic_window(w, tx0, cy, z_deck + 895.0, 148.0, 210.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    # 5) Multi-Tiered White New England Steeple + Hanging Cast-Bronze Bell + Gilded Summit Cross!
    z_s1 = z_tw_top + 32.0
    w.box((tcx, cy, z_s1 + 110.0), (310.0, 310.0, 220.0), WHITE_TRIM)
    w.box((tcx, cy, z_s1 + 228.0), (348.0, 348.0, 24.0),  WHITE_TRIM)
    for dy_l in (-52.0, 52.0):
        w.box((tcx - 157.0, cy + dy_l, z_s1 + 110.0), (8.0, 62.0, 145.0), IRON)
    z_s2 = z_s1 + 240.0
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0)
        fluted_column(w, tcx + 124.0 * math.cos(ang), cy + 124.0 * math.sin(ang), z_s2, z_s2 + 255.0, 13.0, WHITE_TRIM, 'ionic')
    w.spar((tcx, cy, z_s2 + 185.0), (tcx, cy, z_s2 + 250.0), 11.0, IRON, 11.0, n=8)
    w.spar((tcx, cy, z_s2 + 80.0),  (tcx, cy, z_s2 + 185.0), 54.0, GOLD, 22.0, n=12)
    w.spar((tcx, cy, z_s2 + 255.0), (tcx, cy, z_s2 + 286.0), 152.0, WHITE_TRIM, 152.0, n=8)
    z_s3 = z_s2 + 286.0
    w.spar((tcx, cy, z_s3), (tcx, cy, z_s3 + 660.0), 108.0, WHITE_TRIM, 10.0, n=8)
    w.box((tcx, cy, z_s3 + 710.0), (14.0, 14.0, 135.0), GOLD)
    w.box((tcx, cy, z_s3 + 738.0), (14.0, 88.0, 14.0),  GOLD)

    # 6) Grand Central Walnut Sanctuary Doors + Tall 5.2 m Arched Cathedral Sanctuary Windows!
    civic_door(w, tx0, cy, z_deck, 178.0, 265.0, D_GEORGIAN_W, C_GREEN, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
    for dy in (-440.0, 440.0):
        civic_window(w, nx0, cy + dy, z_deck + 140.0, 148.0, 520.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    for side_n, sy_w in (('south', ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 185.0 + i * 330.0
            civic_window(w, bx, sy_w, z_deck + 140.0, 142.0, 510.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z_s3 + 790.0)


# =============================================================================
# 5. MASSACHUSETTS GENERAL HOSPITAL — 1821 BULFINCH BUILDING & ETHER DOME!
# =============================================================================
def build_mgh_bulfinch(cx: float, cy: float, gz_front: float, gz_back: float):
    """Iconic 1821 Charles Bulfinch Chelmsford Granite Hospital ('Hospital' on 1840 Boston map):
    Grand symmetrical 3-story light-granite wings, projecting 6-column Greek Ionic granite
    portico with triangular pediment & broad ceremonial steps, crowned by the famous central
    domed surgical amphitheater ('Ether Dome') with sky-lit cupola lantern!"""
    w = Ward(18445)
    x0, x1 = cx - 980.0, cx + 980.0    # 19.6 m deep
    y0, y1 = cy - 1060.0, cy + 1060.0  # 21.2 m grand symmetrical hospital facade!
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 84.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1960.0, 2120.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 1080.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=GRANITE_LIGHT)
    # Stone terrace balustrades flanking the grand hospital staircase
    balustrade_segment(w, x0 + 24.0, y0 + 28.0, x0 + 24.0, cy - 580.0, z_deck, 68.0, WHITE_TRIM)
    balustrade_segment(w, x0 + 24.0, cy + 580.0, x0 + 24.0, y1 - 28.0, z_deck, 68.0, WHITE_TRIM)

    # Main 3-story Chelmsford light-granite hospital wings
    wx0, wx1 = x0 + 260.0, x1 - 45.0
    wy0, wy1 = y0 + 55.0, y1 - 55.0
    wcx = 0.5 * (wx0 + wx1)
    wall_h = 910.0
    z_eave = z_deck + wall_h
    w.box((wcx, cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    w.box((wcx, cy, z_deck + 320.0), (wx1 - wx0 + 34.0, wy1 - wy0 + 34.0, 22.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 18.0), (wx1 - wx0 + 58.0, wy1 - wy0 + 58.0, 36.0), WHITE_TRIM)
    pediment_front(w, wx0 + 80.0, wx1, cy, wy1 - wy0 - 30.0, z_eave + 34.0, 230.0, GRANITE_LIGHT, WHITE_TRIM, SLATE)

    # Iconic 6-Column Greek Ionic Central Portico + Pediment (widely spaced clear of doors & windows!)
    col_x = x0 + 95.0
    for dy_c in (-515.0, -315.0, -115.0, 115.0, 315.0, 515.0):
        fluted_column(w, col_x, cy + dy_c, z_deck, z_eave - 12.0, 32.0, WHITE_TRIM, 'ionic')
    w.box((0.5 * (x0 + 48.0 + wx0 + 20.0), cy, z_eave + 26.0), (wx0 - x0 - 15.0, 1150.0, 68.0), WHITE_TRIM)
    pediment_front(w, x0 + 45.0, wx0 + 35.0, cy, 1130.0, z_eave + 60.0, 215.0, GRANITE_LIGHT, WHITE_TRIM, SLATE)

    # Famous Bulfinch "ETHER DOME" surgical amphitheater crowning the center of the hospital!
    dome_x = wx0 + 420.0
    classical_dome(w, dome_x, cy, z_eave + 200.0, 325.0, 165.0, 245.0, WHITE_TRIM, COPPER_DOME, WHITE_TRIM, lantern=True)

    # Grand central hospital entrance + tall sunlit ward windows across both wings!
    civic_door(w, wx0, cy, z_deck, 178.0, 260.0, D_CIVIC_W, C_WALNUT, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CIVIC)
    for dy_p in (-220.0, 220.0):
        civic_window(w, wx0, cy + dy_p, z_deck + 65.0, 112.0, 205.0, 'front', True, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
    for dy_p in (-220.0, 0.0, 220.0):
        civic_window(w, wx0, cy + dy_p, z_deck + 395.0, 112.0, 215.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy_p, z_deck + 680.0, 108.0, 165.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
    for dy_w in (-840.0, -640.0, 640.0, 840.0):
        civic_window(w, wx0, cy + dy_w, z_deck + 65.0, 110.0, 198.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy_w, z_deck + 395.0, 110.0, 205.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy_w, z_deck + 680.0, 106.0, 165.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(4):
            bx = wx0 + 225.0 + i * 355.0
            civic_window(w, bx, sy_w, z_deck + 65.0, 110.0, 195.0, side_n, False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_deck + 395.0, 110.0, 205.0, side_n, False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_deck + 680.0, 106.0, 165.0, side_n, False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_CIVIC)

    return w, (x0, x1, y0, y1, z0, z_eave + 820.0)


# =============================================================================
# 6. BOSTON & LOWELL RAILROAD DEPOT (1835 Causeway St. Brick & Granite Terminal!)
# =============================================================================
def build_lowell_rr_depot(cx: float, cy: float, gz_front: float, gz_back: float):
    """Historic 1835 Boston & Lowell Railroad Depot ('Depot' on 1840 Boston map, Causeway St.):
    Grand red-brick & Quincy granite headhouse with 3 stately arched passenger & locomotive
    portals, classical pediment crowned by a gilded-hand station clock & cupola lantern,
    granite boarding platform, and twin iron railroad tracks leading out toward Lowell R.R. Bridge!"""
    w = Ward(18446)
    x0, x1 = cx - 1020.0, cx + 1020.0   # 20.4 m long train shed + headhouse!
    y0, y1 = cy - 920.0, cy + 920.0     # 18.4 m wide terminal
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 36.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (2040.0, 1840.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 1180.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=GRANITE_LIGHT)

    # 1) Front 2-Story Red-Brick & Granite Station Headhouse (X = x0 + 80 .. x0 + 620)
    hx0, hx1 = x0 + 80.0, x0 + 620.0
    hcx = 0.5 * (hx0 + hx1)
    hy0, hy1 = y0 + 45.0, y1 - 45.0
    head_h = 740.0
    z_heave = z_deck + head_h
    w.box((hcx, cy, z_deck + head_h * 0.5), (hx1 - hx0, hy1 - hy0, head_h), BRICK)
    w.box((hcx, cy, z_deck + 345.0), (hx1 - hx0 + 30.0, hy1 - hy0 + 30.0, 22.0), GRANITE_LIGHT)
    w.box((hcx, cy, z_heave + 16.0), (hx1 - hx0 + 54.0, hy1 - hy0 + 54.0, 34.0), WHITE_TRIM)

    # 2) Long Arched Brick & Slate Train Shed extending back toward the Charles River rail bridge!
    sx0, sx1 = hx1 - 20.0, x1 - 35.0
    scx = 0.5 * (sx0 + sx1)
    shed_h = 660.0
    w.box((scx, cy, z_deck + shed_h * 0.5), (sx1 - sx0, hy1 - hy0 - 60.0, shed_h), BRICK)
    pediment_front(w, hx0 - 10.0, sx1, cy, hy1 - hy0 + 18.0, z_heave + 30.0, 285.0, BRICK, WHITE_TRIM, SLATE)

    # Station Clock centered inside the grand front gable pediment (1840s railroad timepiece!)
    clk_z = z_heave + 158.0
    w.spar((hx0 - 8.0,  cy, clk_z), (hx0 - 20.0, cy, clk_z), 88.0, WHITE_TRIM, n=24)
    w.spar((hx0 - 18.0, cy, clk_z), (hx0 - 24.0, cy, clk_z), 76.0, GOLD,       n=24)
    w.spar((hx0 - 23.0, cy, clk_z), (hx0 - 28.0, cy, clk_z), 66.0, IRON,       n=24)
    w.box((hx0 - 29.0, cy, clk_z + 20.0), (5.0, 7.0, 44.0), GOLD)
    w.box((hx0 - 29.0, cy + 15.0, clk_z), (5.0, 34.0, 7.0), GOLD)

    # Ventilated white timber train-shed cupola lantern riding the ridge!
    cup_x = hx0 + 340.0
    z_cup = z_heave + 295.0
    w.box((cup_x, cy, z_cup + 75.0), (260.0, 260.0, 150.0), WHITE_TRIM)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0)
        fluted_column(w, cup_x + 95.0 * math.cos(ang), cy + 95.0 * math.sin(ang), z_cup + 150.0, z_cup + 290.0, 11.0, WHITE_TRIM, 'doric')
    w.spar((cup_x, cy, z_cup + 290.0), (cup_x, cy, z_cup + 370.0), 115.0, COPPER_DOME, 16.0, n=12)
    w.spar((cup_x, cy, z_cup + 370.0), (cup_x, cy, z_cup + 455.0), 7.0, GOLD, 2.5, n=6)

    # 3) Triple Grand Arched Depot Portals + Station Ticket Hall Windows!
    for dy_d, dw in [(-430.0, 168.0), (0.0, 198.0), (430.0, 168.0)]:
        civic_door(w, hx0, cy + dy_d, z_deck, dw, 252.0, D_CIVIC_W, C_NAVY, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=GRANITE_LIGHT, room_cat=INT_SHOP)
        civic_window(w, hx0, cy + dy_d, z_deck + 415.0, 134.0, 225.0, 'front', True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_CIVIC)
    for dy_w in (-720.0, 720.0):
        civic_window(w, hx0, cy + dy_w, z_deck + 78.0, 118.0, 205.0, 'front', True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_SHOP)
        civic_window(w, hx0, cy + dy_w, z_deck + 415.0, 118.0, 215.0, 'front', False, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_CIVIC)
    # Long rhythm of arched train-shed windows down both North & South brick walls
    for side_n, sy_w in (('south', hy0 + 30.0), ('north', hy1 - 30.0)):
        for i in range(4):
            bx = sx0 + 185.0 + i * 335.0
            civic_window(w, bx, sy_w, z_deck + 120.0, 145.0, 340.0, side_n, True, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_SHOP)

    return w, (x0, x1, y0, y1, z0, z_cup + 465.0)
