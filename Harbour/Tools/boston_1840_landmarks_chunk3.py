"""100% Handcrafted, Watertight 3D Architectural Landmarks for 1840s Boston — Chunk #3 (Beacon Hill & State House).

Reuses the verified watertight Ward building standard from Chunk #1 & Chunk #2:
  - Solid masonry bodies (ZERO gaps or light bleed in Day, Golden Hour, Dusk or Night!)
  - 24-room veiled-curtain 1840s window interiors (Shops1840.hlsl + T_B1840_WindowInteriors)
  - Exact-fit 2048x2048 T_BostonDoors architectural doors & granite ceremonial staircases
  - Seamless WHITE_TRIM (31) columns, GRANITE_LIGHT (29) ashlar, COPPER_DOME (30) & GOLD gilded accents

Landmarks:
  1. Massachusetts State House (#5, 1798 Charles Bulfinch — 12 Corinthian columns, arched brick arcade & gilded dome!)
  2. Pemberton Square Pavilion (1835 Greek Revival granite & red-brick Federal townhouse anchor)
  3. Bowdoin Street Church (1831 Gothic Revival Quincy granite nave & castellated bell tower)
  4. Hancock House (1737–1863 historic cut-granite gambrel Beacon Hill mansion beside the State House)
  5. West Church (1806 Asher Benjamin red-brick Federal sanctuary with Corinthian pilasters & white cupola)
  6. Charles Street Meeting House (1807 Asher Benjamin brick church with projecting clock belfry & spire)
"""
import math
from ward import Ward
from boston_mesh import (
    BRICK, STONE, SLATE, WOOD, IVORY, OAK, GREEN, GLASS, IRON, GOLD, FIRE, FRONT, DOOR,
    D_CIVIC_W, D_GEORGIAN_W, D_GLAZED_W, D_TAVERN_W,
    C_NATIVE, C_WALNUT, C_OXBLOOD, C_NAVY, C_BLACK, C_GREEN,
)
from boston_1840_landmarks import (
    GRANITE_LIGHT, COPPER_DOME, WHITE_TRIM,
    INT_CIVIC, INT_CHURCH, INT_HOTEL, INT_SHOP,
    add_retaining_plinth, granite_steps, fluted_column, balustrade_segment,
    pediment_front, civic_window, civic_door,
)


# =============================================================================
# 1. MASSACHUSETTS STATE HOUSE (#5 — 1798 Charles Bulfinch Masterpiece!)
# =============================================================================
def build_massachusetts_state_house(cx: float, cy: float, gz_front: float, gz_back: float):
    """Iconic 1798 Bulfinch Massachusetts State House crowning Beacon Hill:
    Grand sweeping granite stairs, red-brick arched lower arcade, projecting 12-column
    white Corinthian colonnade portico, triangular pediment, white circular drum,
    gleaming Bulfinch dome, lantern & gilded pinecone finial!"""
    w = Ward(18431)
    x0, x1 = cx - 1080.0, cx + 1080.0
    y0, y1 = cy - 1180.0, cy + 1180.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    # Grand elevated Quincy granite ceremonial terrace + broad front staircase!
    pod_h = 112.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (2160.0, 2360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 1340.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=GRANITE_LIGHT)
    # Ceremonial terrace balustrade flanking the staircase
    balustrade_segment(w, x0 + 26.0, y0 + 28.0, x0 + 26.0, cy - 700.0, z_deck, 78.0, WHITE_TRIM)
    balustrade_segment(w, x0 + 26.0, cy + 700.0, x0 + 26.0, y1 - 28.0, z_deck, 78.0, WHITE_TRIM)

    # Main Red-Brick Federal State House Body (3 grand stories: arcade + piano nobile + attic!)
    wx0, wx1 = x0 + 280.0, x1 - 50.0
    wy0, wy1 = y0 + 70.0, y1 - 70.0
    wcx = 0.5 * (wx0 + wx1)
    g_h = 330.0
    u_h = 680.0
    z_f2 = z_deck + g_h
    z_eave = z_f2 + u_h

    # Ground-floor projecting brick arched arcade base + main 3-story red-brick nave
    w.box((wcx, cy, z_deck + (g_h + u_h) * 0.5), (wx1 - wx0, wy1 - wy0, g_h + u_h), BRICK)
    # Projecting central brick arcade pedestal under the iconic Bulfinch colonnade (X = x0 + 70 .. wx0 + 10)
    arc_x0 = x0 + 75.0
    arc_cx = 0.5 * (arc_x0 + wx0 + 10.0)
    arc_w = (wx0 + 10.0) - arc_x0
    w.box((arc_cx, cy, z_deck + g_h * 0.5), (arc_w, 1260.0, g_h), BRICK)
    w.box((arc_cx, cy, z_f2 + 12.0), (arc_w + 36.0, 1296.0, 26.0), WHITE_TRIM)
    # Continuous white string courses & main entablature cornice
    w.box((wcx, cy, z_f2 + 10.0), (wx1 - wx0 + 40.0, wy1 - wy0 + 40.0, 24.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 24.0), (wx1 - wx0 + 68.0, wy1 - wy0 + 68.0, 48.0), WHITE_TRIM)
    # Slate hip/gable main roof behind the Bulfinch attic pediment
    pediment_front(w, wx0 + 80.0, wx1, cy, wy1 - wy0 - 40.0, z_eave + 44.0, 240.0, BRICK, WHITE_TRIM, SLATE)

    # ICONIC BULFINCH PROJECTING 12-COLUMN WHITE CORINTHIAN COLONNADE PORTICO (2nd/3rd Story!)
    col_x = arc_x0 + 42.0
    col_top = z_eave - 20.0
    # Paired outer columns + rhythmic central Corinthian columns (classic Bulfinch rhythm!)
    for dy in (-575.0, -495.0, -340.0, -185.0, -55.0, 55.0, 185.0, 340.0, 495.0, 575.0):
        fluted_column(w, col_x, cy + dy, z_f2 + 24.0, col_top, 26.0, WHITE_TRIM, 'ionic')
    # Side return columns of the portico
    for sy_c in (-575.0, 575.0):
        fluted_column(w, col_x + 115.0, cy + sy_c, z_f2 + 24.0, col_top, 26.0, WHITE_TRIM, 'ionic')
    # Portico entablature, triangular white pediment & Bulfinch attic stage above the colonnade!
    w.box((0.5 * (arc_x0 - 10.0 + wx0 + 20.0), cy, col_top + 38.0), (wx0 - arc_x0 + 40.0, 1290.0, 76.0), WHITE_TRIM)
    pediment_front(w, arc_x0 - 14.0, wx0 + 40.0, cy, 1270.0, col_top + 74.0, 215.0, WHITE_TRIM, WHITE_TRIM, SLATE)
    # Central square attic pedestal rising behind the pediment to support the dome drum!
    dome_x = wx0 + 360.0
    z_attic = z_eave + 48.0
    w.box((dome_x, cy, z_attic + 145.0), (760.0, 960.0, 290.0), BRICK)
    w.box((dome_x, cy, z_attic + 296.0), (795.0, 995.0, 28.0), WHITE_TRIM)
    # Arched attic windows across the brick drum base
    for dy in (-290.0, 0.0, 290.0):
        civic_window(w, dome_x - 380.0, cy + dy, z_attic + 65.0, 118.0, 165.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)

    # FAMOUS BULFINCH CIRCULAR COLONNADED DRUM + GLEAMING GILDED DOME + LANTERN + PINECONE!
    z_drum = z_attic + 310.0
    w.spar((dome_x, cy, z_drum), (dome_x, cy, z_drum + 160.0), 355.0, WHITE_TRIM, 350.0, n=16)
    w.spar((dome_x, cy, z_drum + 160.0), (dome_x, cy, z_drum + 190.0), 372.0, WHITE_TRIM, 372.0, n=16)
    # Multi-tier curved golden Bulfinch Dome (1802 copper-sheathed & gilded — iconic Beacon Hill crown!)
    z_d0 = z_drum + 190.0
    dome_tiers = [
        (0.0,   115.0, 345.0, 326.0),
        (115.0, 235.0, 326.0, 282.0),
        (235.0, 345.0, 282.0, 212.0),
        (345.0, 430.0, 212.0, 128.0),
        (430.0, 485.0, 128.0,  78.0),
    ]
    for za, zb, ra, rb in dome_tiers:
        w.spar((dome_x, cy, z_d0 + za), (dome_x, cy, z_d0 + zb), ra, GOLD, rb, n=20)
    # White octagonal cupola lantern crowning the dome + gilded pinecone finial!
    z_lan = z_d0 + 485.0
    w.spar((dome_x, cy, z_lan), (dome_x, cy, z_lan + 195.0), 68.0, IRON, 65.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0)
        fluted_column(w, dome_x + 80.0 * math.cos(ang), cy + 80.0 * math.sin(ang), z_lan, z_lan + 195.0, 10.0, WHITE_TRIM, 'doric')
    w.spar((dome_x, cy, z_lan + 195.0), (dome_x, cy, z_lan + 220.0), 96.0, WHITE_TRIM, 96.0, n=8)
    w.spar((dome_x, cy, z_lan + 220.0), (dome_x, cy, z_lan + 295.0), 78.0, GOLD, 18.0, n=12)
    w.spar((dome_x, cy, z_lan + 295.0), (dome_x, cy, z_lan + 365.0), 22.0, GOLD, 5.0, n=8)

    # Grand triple arched arcade entrances (under the colonnade) & stately veiled civic windows!
    for dy in (-350.0, 0.0, 350.0):
        civic_door(w, arc_x0, cy + dy, z_deck, 164.0, 250.0, D_CIVIC_W, C_GREEN, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CIVIC)
    # Arched piano-nobile windows behind the colonnade
    for dy in (-350.0, 0.0, 350.0):
        civic_window(w, wx0, cy + dy, z_f2 + 120.0, 146.0, 310.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
    # Left & Right red-brick wings (3 full floors of veiled civic office & legislative windows!)
    for dy in (-890.0, -720.0, 720.0, 890.0):
        civic_window(w, wx0, cy + dy, z_deck + 62.0, 114.0, 200.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy, z_f2 + 88.0, 114.0, 235.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
        civic_window(w, wx0, cy + dy, z_f2 + 415.0, 108.0, 170.0, 'front', False, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
    # South & North wing elevations
    for side_n, sy_w in (('south', wy0), ('north', wy1)):
        for i in range(5):
            bx = wx0 + 205.0 + i * 335.0
            civic_window(w, bx, sy_w, z_deck + 62.0, 112.0, 195.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_f2 + 88.0, 112.0, 230.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)
            civic_window(w, bx, sy_w, z_f2 + 415.0, 106.0, 168.0, side_n, False, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CIVIC)

    return w, (x0, x1, y0, y1, z0, z_lan + 380.0)


# =============================================================================
# 2. PEMBERTON SQUARE PAVILION (C3-B02 — 1835 Greek Revival Granite Mansion Row)
# =============================================================================
def build_pemberton_pavilion(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18432)
    x0, x1 = cx - 580.0, cx + 580.0
    y0, y1 = cy - 760.0, cy + 760.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 44.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1160.0, 1520.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 560.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=GRANITE_LIGHT)

    wx0, wx1 = x0 + 95.0, x1 - 35.0
    wy0, wy1 = y0 + 45.0, y1 - 45.0
    wcx = 0.5 * (wx0 + wx1)
    fl_h = 270.0
    wall_h = fl_h * 4.0
    z_eave = z_deck + wall_h
    # Rusticated granite ground floor + 3-story Federal red-brick mansion facade
    w.box((wcx, cy, z_deck + fl_h * 0.5), (wx1 - wx0, wy1 - wy0, fl_h), GRANITE_LIGHT)
    w.box((wcx, cy, z_deck + fl_h + (wall_h - fl_h) * 0.5), (wx1 - wx0, wy1 - wy0, wall_h - fl_h), BRICK)
    w.box((wcx, cy, z_deck + fl_h + 8.0), (wx1 - wx0 + 36.0, wy1 - wy0 + 36.0, 22.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 14.0), (wx1 - wx0 + 58.0, wy1 - wy0 + 58.0, 34.0), WHITE_TRIM)
    pediment_front(w, wx0, wx1, cy, wy1 - wy0, z_eave + 28.0, 210.0, BRICK, WHITE_TRIM, SLATE)

    # 4-Column White Greek Ionic Entrance Portico
    for dy in (-195.0, -75.0, 75.0, 195.0):
        fluted_column(w, x0 + 30.0, cy + dy, z_deck, z_deck + fl_h - 6.0, 22.0, WHITE_TRIM, 'ionic')
    w.box((0.5 * (x0 + 8.0 + wx0), cy, z_deck + fl_h + 12.0), (wx0 - x0 + 12.0, 460.0, 40.0), WHITE_TRIM)
    balustrade_segment(w, x0 + 14.0, cy - 220.0, x0 + 14.0, cy + 220.0, z_deck + fl_h + 32.0, 56.0, WHITE_TRIM)

    civic_door(w, wx0, cy, z_deck, 162.0, 232.0, D_CIVIC_W, C_BLACK, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=GRANITE_LIGHT, room_cat=INT_CIVIC)
    for fl in range(4):
        wz = z_deck + fl * fl_h + 56.0
        wh = 162.0 if fl < 3 else 132.0
        for dy in (-520.0, -260.0, 0.0, 260.0, 520.0):
            if fl == 0 and abs(dy) < 150.0:
                continue
            civic_window(w, wx0, cy + dy, wz, 108.0, wh, 'front', False, WHITE_TRIM, GRANITE_LIGHT, WHITE_TRIM, room_cat=INT_CIVIC)

    return w, (x0, x1, y0, y1, z0, z_eave + 250.0)


# =============================================================================
# 3. BOWDOIN STREET CHURCH (C3-B03 — 1831 Gothic Quincy Granite Church!)
# =============================================================================
def build_bowdoin_st_church(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18433)
    x0, x1 = cx - 860.0, cx + 860.0
    y0, y1 = cy - 660.0, cy + 660.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 54.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1720.0, 1320.0, pod_h), STONE)
    granite_steps(w, x0 - 4.0, cy, 720.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # Rough Quincy granite Gothic nave + central projecting castellated bell tower!
    tx0, tx1 = x0 + 95.0, x0 + 535.0
    tcx = 0.5 * (tx0 + tx1)
    tw_h = 1540.0
    w.box((tcx, cy, z_deck + tw_h * 0.5), (tx1 - tx0, 480.0, tw_h), GRANITE_LIGHT)
    w.box((tcx, cy, z_deck + 540.0), (tx1 - tx0 + 34.0, 514.0, 24.0), STONE)
    w.box((tcx, cy, z_deck + 1050.0), (tx1 - tx0 + 34.0, 514.0, 24.0), STONE)
    w.box((tcx, cy, z_deck + tw_h + 16.0), (tx1 - tx0 + 44.0, 524.0, 32.0), STONE)
    # 4 Gothic corner turret pinnacles + crenellations atop the stone bell tower!
    for dx_p in (-200.0, 200.0):
        for dy_p in (-220.0, 220.0):
            w.box((tcx + dx_p, cy + dy_p, z_deck + tw_h + 80.0), (62.0, 62.0, 115.0), GRANITE_LIGHT)
            w.spar((tcx + dx_p, cy + dy_p, z_deck + tw_h + 135.0), (tcx + dx_p, cy + dy_p, z_deck + tw_h + 310.0), 26.0, GRANITE_LIGHT, 4.0, n=6)
    for my in (-110.0, 0.0, 110.0):
        w.box((tx0 + 18.0, cy + my, z_deck + tw_h + 60.0), (46.0, 58.0, 64.0), GRANITE_LIGHT)

    nx0, nx1 = tx1 - 30.0, x1 - 40.0
    ny0, ny1 = y0 + 50.0, y1 - 50.0
    nave_h = 920.0
    z_eave = z_deck + nave_h
    w.box((0.5 * (nx0 + nx1), cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), GRANITE_LIGHT)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 14.0, 275.0, GRANITE_LIGHT, STONE, SLATE)

    # Arched Gothic walnut church portal & lancet windows!
    civic_door(w, tx0, cy, z_deck, 178.0, 268.0, D_CIVIC_W, C_WALNUT, side='front',
               arched=True, trim_fin=STONE, arch_fin=GRANITE_LIGHT, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 595.0, 142.0, 340.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 1110.0, 130.0, 280.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)
    for dy in (-415.0, 415.0):
        civic_window(w, nx0, cy + dy, z_deck + 120.0, 112.0, 255.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)
        civic_window(w, nx0, cy + dy, z_deck + 500.0, 112.0, 275.0, 'front', True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)
    for side_n, sy_w in (('south', wy0 := ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 175.0 + i * 290.0
            civic_window(w, bx, sy_w, z_deck + 120.0, 112.0, 255.0, side_n, True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)
            civic_window(w, bx, sy_w, z_deck + 500.0, 112.0, 275.0, side_n, True, WHITE_TRIM, STONE, GRANITE_LIGHT, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z_deck + tw_h + 320.0)


# =============================================================================
# 4. HANCOCK HOUSE (C3-B04 — Historic 1737 Cut-Granite Mansion on Beacon St.)
# =============================================================================
def build_hancock_house(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18434)
    x0, x1 = cx - 560.0, cx + 560.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 62.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1120.0, 1360.0, pod_h), STONE)
    granite_steps(w, x0 - 4.0, cy, 420.0, gz_front, z_deck, tread=34.0, cheek_walls=True, finish=STONE)

    wx0, wx1 = x0 + 110.0, x1 - 50.0
    wy0, wy1 = y0 + 55.0, y1 - 55.0
    wcx = 0.5 * (wx0 + wx1)
    wall_h = 680.0
    z_eave = z_deck + wall_h
    # Cut-granite Georgian manor body with white quoined corners & gambrel slate roof!
    w.box((wcx, cy, z_deck + wall_h * 0.5), (wx1 - wx0, wy1 - wy0, wall_h), GRANITE_LIGHT)
    w.box((wcx, cy, z_deck + 345.0), (wx1 - wx0 + 28.0, wy1 - wy0 + 28.0, 20.0), WHITE_TRIM)
    w.box((wcx, cy, z_eave + 14.0), (wx1 - wx0 + 52.0, wy1 - wy0 + 52.0, 32.0), WHITE_TRIM)
    # Classic colonial gambrel roof + rooftop white balustrade + twin chimneys!
    pediment_front(w, wx0, wx1, cy, wy1 - wy0, z_eave + 26.0, 255.0, GRANITE_LIGHT, WHITE_TRIM, SLATE)
    balustrade_segment(w, wx0 + 165.0, cy - 420.0, wx0 + 165.0, cy + 420.0, z_eave + 240.0, 62.0, WHITE_TRIM)
    for dy_ch in (-360.0, 360.0):
        w.box((wcx, cy + dy_ch, z_eave + 310.0), (120.0, 145.0, 220.0), BRICK)

    # Colonial carved wood entrance portico + balcony over the front door!
    for dy in (-125.0, 125.0):
        fluted_column(w, x0 + 40.0, cy + dy, z_deck, z_deck + 335.0, 20.0, WHITE_TRIM, 'doric')
    w.box((0.5 * (x0 + 22.0 + wx0), cy, z_deck + 345.0), (wx0 - x0 + 8.0, 310.0, 32.0), WHITE_TRIM)
    balustrade_segment(w, x0 + 26.0, cy - 145.0, x0 + 26.0, cy + 145.0, z_deck + 360.0, 52.0, WHITE_TRIM)

    civic_door(w, wx0, cy, z_deck, 148.0, 228.0, D_GEORGIAN_W, C_OXBLOOD, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_HOTEL)
    civic_window(w, wx0, cy, z_deck + 415.0, 128.0, 205.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_HOTEL)
    for dy in (-440.0, -240.0, 240.0, 440.0):
        civic_window(w, wx0, cy + dy, z_deck + 78.0, 106.0, 188.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_HOTEL)
        civic_window(w, wx0, cy + dy, z_deck + 415.0, 106.0, 178.0, 'front', False, WHITE_TRIM, STONE, WHITE_TRIM, room_cat=INT_HOTEL)

    return w, (x0, x1, y0, y1, z0, z_eave + 420.0)


# =============================================================================
# 5. WEST CHURCH (C3-B05 — 1806 Asher Benjamin Red-Brick Federal Church!)
# =============================================================================
def build_west_church(cx: float, cy: float, gz_front: float, gz_back: float):
    """Authentic 1806 Asher Benjamin Old West Church (131 Cambridge St., Boston):
    Prominent projecting central red-brick bell tower rising proudly above a gabled
    red-brick sanctuary nave, triple arched Federal portals, paired white Doric tower
    pilasters, clock stage with gilded hands & white balustrade, open 8-column white
    belfry cupola with visible cast-bronze bell, copper dome, white spire & gilded cross!"""
    w = Ward(18435)
    x0, x1 = cx - 880.0, cx + 880.0
    y0, y1 = cy - 680.0, cy + 680.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 46.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1760.0, 1360.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 860.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # 1) Main Red-Brick Sanctuary Nave (recessed slightly behind the projecting bell tower!)
    nx0, nx1 = x0 + 230.0, x1 - 45.0
    ny0, ny1 = y0 + 55.0, y1 - 55.0
    ncx = 0.5 * (nx0 + nx1)
    nave_h = 840.0
    z_eave = z_deck + nave_h
    w.box((ncx, cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), BRICK)
    w.box((ncx, cy, z_deck + 325.0), (nx1 - nx0 + 30.0, ny1 - ny0 + 30.0, 22.0), WHITE_TRIM)
    w.box((ncx, cy, z_eave + 14.0), (nx1 - nx0 + 54.0, ny1 - ny0 + 54.0, 32.0), WHITE_TRIM)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 28.0, 250.0, BRICK, WHITE_TRIM, SLATE)

    # 2) Prominent Projecting Central Red-Brick Bell Tower (trademark 1806 Asher Benjamin elevation!)
    tx0, tx1 = x0 + 55.0, x0 + 505.0
    tcx = 0.5 * (tx0 + tx1)
    tw_w = 560.0
    tw_h = 1280.0
    z_tw_top = z_deck + tw_h
    w.box((tcx, cy, z_deck + tw_h * 0.5), (tx1 - tx0, tw_w, tw_h), BRICK)
    # Crisp white Federal string courses & tower entablature cornice
    w.box((tcx, cy, z_deck + 325.0), (tx1 - tx0 + 30.0, tw_w + 30.0, 22.0), WHITE_TRIM)
    w.box((tcx, cy, z_deck + 855.0), (tx1 - tx0 + 34.0, tw_w + 34.0, 26.0), WHITE_TRIM)
    w.box((tcx, cy, z_tw_top + 16.0), (tx1 - tx0 + 52.0, tw_w + 52.0, 34.0), WHITE_TRIM)
    # Paired white Doric pilasters framing the upper clock stage of the brick tower
    for dy_p in (-242.0, -182.0, 182.0, 242.0):
        fluted_column(w, tx0 - 8.0, cy + dy_p, z_deck + 868.0, z_tw_top, 15.0, WHITE_TRIM, 'doric')
    # Decorative white balustrade + 4 corner finials crowning the brick tower!
    balustrade_segment(w, tx0 + 18.0, cy - 260.0, tx0 + 18.0, cy + 260.0, z_tw_top + 32.0, 62.0, WHITE_TRIM)
    for dx_u in (-205.0, 205.0):
        for dy_u in (-255.0, 255.0):
            w.box((tcx + dx_u, cy + dy_u, z_tw_top + 68.0), (34.0, 34.0, 70.0), WHITE_TRIM)
            w.spar((tcx + dx_u, cy + dy_u, z_tw_top + 102.0), (tcx + dx_u, cy + dy_u, z_tw_top + 150.0), 14.0, GOLD, 4.0, n=8)
    # Authentic Federal Clock Face on the projecting tower front (white dial rim, dark clock face, gilded hands!)
    clk_z = z_deck + 1075.0
    w.spar((tx0 - 4.0, cy, clk_z), (tx0 - 16.0, cy, clk_z), 96.0, WHITE_TRIM, n=24)
    w.spar((tx0 - 14.0, cy, clk_z), (tx0 - 20.0, cy, clk_z), 84.0, GOLD, n=24)
    w.spar((tx0 - 19.0, cy, clk_z), (tx0 - 25.0, cy, clk_z), 74.0, IRON, n=24)
    w.box((tx0 - 26.0, cy, clk_z + 24.0), (5.0, 8.0, 52.0), GOLD)   # minute hand (12 o'clock)
    w.box((tx0 - 26.0, cy + 18.0, clk_z), (5.0, 38.0, 8.0), GOLD)   # hour hand (3 o'clock)

    # 3) Multi-Tiered White Federal Belfry Cupola, Visible Bronze Bell, Copper Dome, Spire & Gilded Cross!
    z_b0 = z_tw_top + 32.0
    # Square white wooden pedestal base of cupola
    w.box((tcx, cy, z_b0 + 85.0), (330.0, 330.0, 170.0), WHITE_TRIM)
    w.box((tcx, cy, z_b0 + 178.0), (366.0, 366.0, 22.0), WHITE_TRIM)
    # Open octagonal 8-column white belfry with visible cast-bronze church bell suspended inside!
    z_bell = z_b0 + 190.0
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0)
        fluted_column(w, tcx + 132.0 * math.cos(ang), cy + 132.0 * math.sin(ang), z_bell, z_bell + 255.0, 14.0, WHITE_TRIM, 'ionic')
    # Hanging cast-bronze church bell inside the open belfry
    w.spar((tcx, cy, z_bell + 180.0), (tcx, cy, z_bell + 250.0), 12.0, IRON, 12.0, n=8)
    w.spar((tcx, cy, z_bell + 78.0),  (tcx, cy, z_bell + 180.0), 54.0, GOLD, 22.0, n=12)
    # White octagonal cornice + graceful patinated copper Federal cupola dome!
    w.spar((tcx, cy, z_bell + 255.0), (tcx, cy, z_bell + 286.0), 162.0, WHITE_TRIM, 162.0, n=8)
    w.spar((tcx, cy, z_bell + 286.0), (tcx, cy, z_bell + 390.0), 140.0, COPPER_DOME, 72.0, n=16)
    w.spar((tcx, cy, z_bell + 390.0), (tcx, cy, z_bell + 455.0), 72.0,  COPPER_DOME, 22.0, n=16)
    # Slender Federal spire finial + unmistakable Gilded Church Cross!
    z_sp = z_bell + 455.0
    w.spar((tcx, cy, z_sp), (tcx, cy, z_sp + 240.0), 22.0, WHITE_TRIM, 5.0, n=8)
    w.box((tcx, cy, z_sp + 285.0), (12.0, 12.0, 115.0), GOLD)  # vertical cross staff
    w.box((tcx, cy, z_sp + 305.0), (12.0, 74.0, 12.0),  GOLD)  # horizontal cross bar!

    # 4) Triple Arched Federal Sanctuary Portals & Tall Arched Church Windows!
    # Central projecting tower grand arched portal + tall choir window above
    civic_door(w, tx0, cy, z_deck, 168.0, 245.0, D_GEORGIAN_W, C_OXBLOOD, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 410.0, 148.0, 325.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    # Flanking nave wing arched doors + tall arched church windows
    for dy in (-445.0, 445.0):
        civic_door(w, nx0, cy + dy, z_deck, 134.0, 228.0, D_GEORGIAN_W, C_OXBLOOD, side='front',
                   arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
        civic_window(w, nx0, cy + dy, z_deck + 410.0, 126.0, 305.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    # Side sanctuary windows along north & south brick elevations
    for side_n, sy_w in (('south', ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 185.0 + i * 335.0
            civic_window(w, bx, sy_w, z_deck + 88.0, 114.0, 205.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
            civic_window(w, bx, sy_w, z_deck + 410.0, 114.0, 295.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z_sp + 360.0)


# =============================================================================
# 6. CHARLES STREET MEETING HOUSE (C3-B06 — 1807 Asher Benjamin Clock Tower!)
# =============================================================================
def build_charles_st_meeting_house(cx: float, cy: float, gz_front: float, gz_back: float):
    w = Ward(18436)
    x0, x1 = cx - 880.0, cx + 880.0
    y0, y1 = cy - 660.0, cy + 660.0
    z0 = gz_back
    add_retaining_plinth(w, x0, x1, y0, y1, gz_front, z0, STONE)

    pod_h = 44.0
    z_deck = z0 + pod_h
    w.box((cx, cy, z0 + pod_h * 0.5), (1760.0, 1320.0, pod_h), GRANITE_LIGHT)
    granite_steps(w, x0 - 4.0, cy, 740.0, gz_front, z_deck, tread=34.0, cheek_walls=False, finish=STONE)

    # Projecting Red-Brick Front Tower + White Arched Belfry + Copper Lantern!
    tx0, tx1 = x0 + 100.0, x0 + 500.0
    tcx = 0.5 * (tx0 + tx1)
    t_h = 1120.0
    w.box((tcx, cy, z_deck + t_h * 0.5), (tx1 - tx0, 440.0, t_h), BRICK)
    w.box((tcx, cy, z_deck + t_h + 14.0), (tx1 - tx0 + 48.0, 488.0, 30.0), WHITE_TRIM)
    # Clock & White Octagonal Belfry Stage
    z1 = z_deck + t_h + 28.0
    w.box((tcx, cy, z1 + 135.0), (355.0, 355.0, 270.0), WHITE_TRIM)
    w.box((tcx, cy, z1 + 278.0), (390.0, 390.0, 24.0), WHITE_TRIM)
    for dx_c, r_c, k_c in [(181.0, 58.0, GOLD), (186.0, 50.0, IRON)]:
        w.spar((tcx - dx_c, cy, z1 + 140.0), (tcx - dx_c - 5.0, cy, z1 + 140.0), r_c, k_c, n=20)
    z2 = z1 + 290.0
    w.spar((tcx, cy, z2), (tcx, cy, z2 + 270.0), 112.0, IRON, 108.0, n=8)
    for k in range(8):
        ang = k * (2.0 * math.pi / 8.0) + math.pi / 8.0
        fluted_column(w, tcx + 134.0 * math.cos(ang), cy + 134.0 * math.sin(ang), z2, z2 + 270.0, 14.0, WHITE_TRIM, 'ionic')
    w.spar((tcx, cy, z2 + 270.0), (tcx, cy, z2 + 298.0), 160.0, WHITE_TRIM, 160.0, n=8)
    w.spar((tcx, cy, z2 + 298.0), (tcx, cy, z2 + 430.0), 135.0, COPPER_DOME, 18.0, n=12)
    w.spar((tcx, cy, z2 + 430.0), (tcx, cy, z2 + 570.0), 8.0, GOLD, 3.0, n=6)

    # Red-Brick Federal Sanctuary behind tower
    nx0, nx1 = tx1 - 35.0, x1 - 45.0
    ny0, ny1 = y0 + 50.0, y1 - 50.0
    nave_h = 880.0
    z_eave = z_deck + nave_h
    w.box((0.5 * (nx0 + nx1), cy, z_deck + nave_h * 0.5), (nx1 - nx0, ny1 - ny0, nave_h), BRICK)
    w.box((0.5 * (nx0 + nx1), cy, z_deck + 400.0), (nx1 - nx0 + 28.0, ny1 - ny0 + 28.0, 20.0), WHITE_TRIM)
    pediment_front(w, nx0, nx1, cy, ny1 - ny0, z_eave + 14.0, 265.0, BRICK, WHITE_TRIM, SLATE)

    civic_door(w, tx0, cy, z_deck, 162.0, 244.0, D_GEORGIAN_W, C_OXBLOOD, side='front',
               arched=True, trim_fin=WHITE_TRIM, arch_fin=WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 455.0, 128.0, 250.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    civic_window(w, tx0, cy, z_deck + 790.0, 118.0, 220.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    for dy in (-415.0, 415.0):
        civic_window(w, nx0, cy + dy, z_deck + 100.0, 114.0, 225.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
        civic_window(w, nx0, cy + dy, z_deck + 470.0, 114.0, 255.0, 'front', True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
    for side_n, sy_w in (('south', ny0), ('north', ny1)):
        for i in range(4):
            bx = nx0 + 185.0 + i * 300.0
            civic_window(w, bx, sy_w, z_deck + 100.0, 116.0, 230.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)
            civic_window(w, bx, sy_w, z_deck + 470.0, 116.0, 255.0, side_n, True, WHITE_TRIM, WHITE_TRIM, WHITE_TRIM, room_cat=INT_CHURCH)

    return w, (x0, x1, y0, y1, z0, z2 + 580.0)


# =============================================================================
# 7. LOUISBURG SQUARE CLASSICAL PEDESTAL STATUE (Aristides / Columbus Style!)
# =============================================================================
def louisburg_statue(w: Ward, x: float, y: float, z: float):
    """Iconic carved Quincy granite plinth & classical white marble figure inside Louisburg Square oval park."""
    w.box((x, y, z + 26.0), (138.0, 138.0, 52.0), STONE)
    w.box((x, y, z + 115.0), (96.0, 96.0, 128.0), GRANITE_LIGHT)
    w.box((x, y, z + 186.0), (112.0, 112.0, 18.0), WHITE_TRIM)
    # Classical draped white marble standing figure
    w.spar((x, y, z + 195.0), (x, y, z + 295.0), 26.0, WHITE_TRIM, 20.0, n=10)
    w.spar((x, y, z + 295.0), (x, y, z + 355.0), 24.0, WHITE_TRIM, 16.0, n=10)
    w.spar((x, y, z + 355.0), (x, y, z + 392.0), 15.0, WHITE_TRIM, 11.0, n=10)
