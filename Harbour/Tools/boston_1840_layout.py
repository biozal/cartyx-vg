"""Authoritative 1:1 coordinate blueprint for 1840s Boston — Chunk #1 (Central Wharves, State St. & King's Chapel).

Coordinate convention (Unreal centimeters; 100 cm = 1 meter):
  +X = West (inland up Long Wharf -> State Street -> Court/School Street -> King's Chapel)
  -X = East (out into Boston Harbor)
  +Y = North (toward Faneuil Hall, Quincy Market, Commercial Wharf, North End)
  -Y = South (toward Central Wharf, India Wharf, Milk Street, Old South, Fort Hill)
  +Z = Up (Waterline Z = -100 cm; Wharf deck Z = 0 cm; subtle natural rise inland toward Tremont St. Z = +380 cm)

Origin (0, 0, 0): 1840 shoreline head of Long Wharf at Commercial St. / India St. & State St.
"""

# ---------------------------------------------------------------------------
# 1. Widened Playable Street Specifications (1:1 block lengths, widened rights-of-way)
# ---------------------------------------------------------------------------
# Each street entry: (name, (x0, y0), (x1, y1), total_width_cm, sidewalk_cm, z0_cm, z1_cm, kind)
STREETS_CHUNK_1 = [
    # Grand Waterfront Spine (Long Wharf -> State Street -> Old State House)
    ('Long Wharf',       (-48000,     0), (     0,     0), 4800, 1100,   0,   0, 'wharf'),
    ('State Street',     (     0,     0), ( 30800,     0), 2200,  400,   0, 140, 'spine'),

    # Parallel Central Wharves (all walkable & dockable!)
    ('T Wharf',          (-29000,  6200), (-15000,  6200), 2600,  600,   0,   0, 'wharf'),
    ('T Wharf Neck',     (-15000,     0), (-15000,  6200), 1800,  400,   0,   0, 'wharf'),
    ('Central Wharf',    (-42000, -9600), (     0, -9600), 4400, 1000,   0,   0, 'wharf'),
    ('India Wharf',      (-31000,-20400), (     0,-20400), 4200, 1000,   0,   0, 'wharf'),
    ('City Wharf',       (-14000, 13800), (     0, 13800), 3400,  800,   0,   0, 'wharf'),

    # North-South Waterfront & Cross Arterials
    ('Commercial / India St', (0, -23000), (0, 21000), 2200, 400, 0, 0, 'spine'),
    ('Merchants Row / Broad St', (9100, -21000), (9100, 16500), 1600, 350, 40, 60, 'connector'),
    ('Kilby / Exchange St', (15200, -14000), (15200, 10500), 1200, 250, 70, 80, 'side'),
    ('Congress Street',  (21600, -18000), (21600,  9500), 1300, 275, 100, 110, 'side'),
    ('Devonshire Street',(26400, -16000), (26400,  8500), 1200, 250, 120, 125, 'side'),

    # Washington Street Spine (Old State House -> School St. -> Old South Meeting House)
    ('Washington Street',(30800, -24000), (30800, 14000), 2200, 420, 140, 160, 'spine'),

    # Opening Corridor Connectors to King's Chapel
    ('School Street',    (30800, -16300), (44600, -16300), 1500, 340, 150, 360, 'connector'),
    ('Court Street',     (30800,   1200), (44600,   6400), 1600, 350, 140, 340, 'connector'),
    ('Milk Street',      (     0,  -9600), (30800, -22000), 1500, 320,  20, 165, 'connector'),
    ('Water Street',     ( 9100,  -6200), (30800,  -8800), 1100, 240,  50, 145, 'side'),

    # Market Promenades (Faneuil Hall & Quincy Market — wide for food stands!)
    ('South Market St',  (     0,  9400), ( 9100,  9400), 2200, 450,   0,  45, 'market'),
    ('North Market St',  (     0, 17800), ( 9100, 17800), 2200, 450,   0,  45, 'market'),
    ('Dock Square',      ( 9100,  9400), (21600, 11800), 2400, 500,  45,  95, 'market'),

    # Western Chunk #1 Edge: Tremont Street (King's Chapel, Tremont House, Tremont Theatre)
    ('Tremont Street',   (44600, -26000), (44600,  11000), 2300, 450, 340, 380, 'spine'),
]

# ---------------------------------------------------------------------------
# 2. Opening Story Waypoints: Long Wharf Ship -> King's Chapel
# ---------------------------------------------------------------------------
OPENING_ROUTE_WAYPOINTS = [
    ('LongWharfBerth',    (-25700,  -1500,   0)),  # Mid-wharf packet ship disembarkation apron
    ('LongWharfHead',     (     0,      0,   0)),  # Commercial / India St. crossing by Custom House
    ('StateAtMerchants',  (  9100,      0,  45)),  # Sightline north to Faneuil Hall & Quincy Market
    ('StateAtCongress',   ( 21600,      0, 100)),  # Banking row & Exchange Coffee House south
    ('OldStateHouse',     ( 30800,      0, 140)),  # City Hall / Post Office at head of State St.
    ('WashAtSchool',      ( 30800, -16300, 150)),  # Turn west uphill onto School St. by Old Corner Bookstore
    ('KingsChapelFront',  ( 44600, -15800, 360)),  # King's Chapel portico (Tremont & School) — meet player!
]

# ---------------------------------------------------------------------------
# 3. Hero Landmark Anchors (1:1 real footprints in cm, yaw in deg, asset path)
# ---------------------------------------------------------------------------
HERO_LANDMARKS_CHUNK_1 = {
    'KingsChapel': {
        'pos': (42200, -13800, 355), 'yaw': 180.0, 'target_length_cm': 3660,
        'asset': '/Game/Study/Boston1840/KingsChapel/kings_chapel/StaticMeshes/kings_chapel',
        'status': 'imported_unreal',
    },
    'CustomHouse1840': {
        'pos': (2400, -4800, 10), 'yaw': 0.0, 'target_length_cm': 4270,
        'asset': '/Game/Study/Boston1840/CustomHouse1840/custom_house_1840s/StaticMeshes/custom_house_1840s',
        'status': 'imported_unreal',
    },
    'OldStateHouse1840': {
        'pos': (31800, 0, 140), 'yaw': 180.0, 'target_length_cm': 3350,
        'asset': '/Game/Study/Boston1840/OldStateHouse1840/old_state_house_1840s/StaticMeshes/old_state_house_1840s',
        'status': 'imported_unreal',
    },
    'CourtHouse1836': {
        'pos': (36800, -8200, 220), 'yaw': 90.0, 'target_length_cm': 3800,
        'asset': '/Game/Study/Boston1840/CourtHouse1836/court_house_1836/StaticMeshes/court_house_1836',
        'status': 'imported_unreal',
    },
    'TremontHouse': {
        'pos': (48200, -13200, 370), 'yaw': 0.0, 'target_length_cm': 5200,
        'asset': '/Game/Study/Boston1840/TremontHouse1829/tremont_house_1829/StaticMeshes/tremont_house_1829',
        'status': 'imported_unreal',
    },
    'TremontTheatre': {
        'pos': (41600, -19800, 355), 'yaw': 180.0, 'target_length_cm': 3400,
        'asset': '/Game/Study/Boston1840/TremontTheatre1827/tremont_theatre_1827/StaticMeshes/tremont_theatre_1827',
        'status': 'imported_unreal',
    },
    'FaneuilHall': {
        'pos': (12200, 13600, 55), 'yaw': 180.0, 'target_length_cm': 3100,
        'asset': '/Game/Study/Boston1840/FaneuilHall1840/faneuil_hall_1840s/StaticMeshes/faneuil_hall_1840s',
        'status': 'imported_unreal',
    },
    'QuincyMarket': {
        'pos': (4800, 13600, 20), 'yaw': 180.0, 'target_length_cm': 16300,
        'asset': '/Game/Study/Boston1840/QuincyMarket1840/quincy_market_1840s/StaticMeshes/quincy_market_1840s',
        'status': 'imported_unreal',
    },
}

HERO_LANDMARKS_CITYWIDE = {
    'StateHouse1840':        '/Game/Study/Boston1840/StateHouse1840/state_house_1840s/StaticMeshes/state_house_1840s',
    'ParkStreetChurch1840':  '/Game/Study/Boston1840/ParkStreetChurch1840/park_street_church_1840s/StaticMeshes/park_street_church_1840s',
    'OldSouth1840':          '/Game/Study/Boston1840/OldSouth1840/old_south_1840s/StaticMeshes/old_south_1840s',
    'OldNorth1840':          '/Game/Study/Boston1840/OldNorth1840/old_north_1840s/StaticMeshes/old_north_1840s',
    'MasonicTemple1832':     '/Game/Study/Boston1840/MasonicTemple1832/masonic_temple_1832/StaticMeshes/masonic_temple_1832',
    'TrinityChurch1829':     '/Game/Study/Boston1840/TrinityChurch1829/trinity_church_1829/StaticMeshes/trinity_church_1829',
    'BoylstonMarket1840':    '/Game/Study/Boston1840/BoylstonMarket1840/boylston_market_1840s/StaticMeshes/boylston_market_1840s',
}

# ---------------------------------------------------------------------------
# 4. Local Downloaded Ships Available for Wharf Berths (~/Downloads/ships/)
# ---------------------------------------------------------------------------
LOCAL_SHIP_BERTHS = [
    ('LongWharf_South_Packet', (-26500, -3400, -100),   0.0, 'Meshy_AI_Medieval_ship_1_20260426_texture.glb'),
    ('LongWharf_Outer_Galleon',(-42000, -3400, -100),   0.0, 'Meshy_AI_Timber_Galleon_20260301_texture.glb'),
    ('LongWharf_North_Trader', (-24000,  3400, -100), 180.0, 'Meshy_AI_Crimson_Sail_Trader_20261026_texture.glb'),
    ('TWharf_FishingBoat',     (-25500,  8600, -100),  90.0, 'Meshy_AI_Old_Fishing_Boat_3D_20261129_image-to-3d-texture.glb'),
    ('CentralWharf_Lionhead',  (-30000, -6400, -100), 180.0, 'Meshy_AI_The_Lionhead_Galleon_20261202_texture.glb'),
    ('CentralWharf_Rowboat',   (-11500, -6400, -100),  20.0, 'Meshy_AI_Netted_Rowboat_20260704_texture_remesh_tri.glb'),
    ('IndiaWharf_Midnight',    (-22000,-17200, -100), 180.0, 'Meshy_AI_Crimson_Sails_Of_The_Midnight_Galleon_20261202_texture.glb'),
]
