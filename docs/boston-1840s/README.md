# Cartyx Boston — 1840s City Map, Streamed 1:1 District Plan & Building Artwork Gallery

> **Approval Gate:** Open this file in VS Code Markdown Preview (`Cmd+Shift+V`) to review the live 3D sky renders, the 1840s Boston maps, the **Long Wharf → King's Chapel** opening corridor, the **7-district 1:1 streaming breakdown**, and the **1840s historical building artwork** before we build the 3D city chunks and Meshy.ai hero assets.

**World Era Note:** While Cartyx's in-world calendar year is **1652 AD**, the game's real-world material era, architecture, and street maps correspond to **1840s Earth** (Southern cities embrace steampunk/crystal technology, whereas the Echor Empire chooses not to embrace that technology). All historical Boston street, wharf, and landmark names on the map are preserved in-world.

---

## 0. Verified 3D Sky, 3D Sun & 3D Moon Upgrade (Completed)

`BostonChapter` now uses the Title Screen's real UE5 `SkyAtmosphere`, `VolumetricCloud`, real-time `SkyLight`, 360° 3D astronomical starfield dome, and real orbiting **3D Sun** and **3D Moon** spheres that dynamically rotate directional lighting and cast real sunlight/moonlight reflections across Boston Harbor:

| Night (3D Moon + Starry Sky + Lunar Water Path) | Dawn (Rising 3D Sun + Morning Harbor Glint) |
| :---: | :---: |
| ![Night sky with 3D Moon and silver harbor reflection](sky/Sky_05_NightClear.jpg) | ![Dawn sky with rising 3D Sun](sky/Sky_07_DawnClouds.jpg) |

| Day (High 3D Sun + Midday Water Glint) | Golden Hour (Setting 3D Sun + Warm Harbor Glow) |
| :---: | :---: |
| ![Day clear sky with high 3D Sun](sky/Sky_01_DayClear.jpg) | ![Golden Hour sky with setting 3D Sun](sky/Sky_03_GoldenClouds.jpg) |

---

## 0B. Approved HD-2D JRPG Camera, Scale & Cutaway Standard (Locked for All Boston Chunks)

This camera framing, lens, and character-to-building scale is **approved and locked** for all 1840s Boston city chunks (`Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerChunkExplorer.h`):

| Parameter | Approved Value | Why / Gameplay Feel |
| :--- | :---: | :--- |
| **Camera Rotation** | **Locked `Yaw = 0°`** (non-rotating classic JRPG) | Eliminates camera confusion on multi-street grids; players navigate with Left Stick / WASD / Arrows only |
| **Field of View (`FOV`)** | **`48.0°`** | Matches the spacious original Wharf demo framing while keeping layered HD-2D pop-up depth |
| **Camera Distance** | **`2,950 cm` (29.5 m)** behind party (`+180–260 cm` auto-ease at grand vistas) | Shows full 3-story brick facades, slate roofs, street signs, both sides of wharves, and 3D sky |
| **Camera Height & Pitch** | **`+1,020 cm` (10.2 m)** above ground, **`-15.5°` pitch** (`+1.6°..+2.6°` gentle upward vista tilt at King's Chapel / Old State House / Custom House) | Exact `~7%` character-to-screen ratio matching the original Wharf demo |
| **Tilt-Shift & Vignette** | **`F/2.4`** (`36 mm` sensor, focal plane locked on party) + **`0.48`** vignette | Soft Octopath Traveler / DQ3 HD-2D diorama blur on distant skyline & foreground edges |
| **Look-Ahead Pan Lead** | Smooth `VInterpTo` (`+80 cm X`, `±145 cm Y` toward walk direction) | Silky horizontal/vertical street tracking without sudden snaps |
| **Character vs. Architecture Scale** | Adult quad **`216 cm`** (`~160 cm` visible), Sandra **`0.79×`**, Joey **`0.68×`** vs. **`282 cm`** doors, **`606–909 cm`** 2–3 story shops, **`21–24.5 m`** moored tall ships | Doors tower cleanly ~1.6× over characters; ships and civic landmarks feel monumental |
| **Walk / Run Speed** | Walk **`285 cm/s`** (`165 cm` cycle) · Run **`680 cm/s`** (`295 cm` cycle) | Stride animation driven by real ground distance covered; ~50s run from Long Wharf to King's Chapel |
| **Occlusion Cutaway** | Occlusion-gated 4×4 Bayer dither (`MPC_Boston1840Cam`) on foreground buildings/signs + smooth roof-clearance lift + bounding-box ship corridor hiding strictly when inland (`Pos.X >= 40 cm`) | Open streets stay 100% solid; turning Left/Right behind foreground blocks or walking behind moored ships on Commercial/India St. keeps the party crystal clear without popping ships on docks |

| Long Wharf (Approved Camera & Clear Docks) | India Wharf (Parallel Floating Ship & Seawall) |
| :---: | :---: |
| ![Approved Long Wharf camera angle](chunk1/Chunk1_07_LongWharf_Golden.jpg) | ![Approved India Wharf camera angle](chunk1/Chunk1_02_IndiaWharf_Golden.jpg) |

| State Street (Rainy Dusk & Street Signs) | King's Chapel (Portico & Burying Ground) |
| :---: | :---: |
| ![Approved State Street rainy dusk camera](chunk1/Chunk1_08_StateStreet_RainDusk.jpg) | ![Approved King's Chapel camera angle](chunk1/Chunk1_09_KingsChapel_Dusk.jpg) |

---

## 1. 1840s Boston City Maps for Approval

### A. Your Master Map — `art/maps/boston-city-map-1840.png` (G.W. Boynton, c. 1838–1840)
- **Orientation:** **North points RIGHT** · Harbor & Wharves at **BOTTOM** · Boston Common & Public Garden at **TOP** · South End at **LEFT** · North End at **RIGHT**.
- **Strengths:** Cleanest single-sheet street & wharf plan of 1840 Boston with 19 numbered civic landmarks, every major wharf, all churches (`■`), railroads, and ferries.

![User-provided 1840 Boynton map of Boston](artwork/map_1840_user_boynton.png)

### B. Complementary High-Detail 1840s Cross-Reference Maps

1. **1840 Boynton / S.N. Dickinson (*Boston Almanac*, BPL 10937)** — Matches your exact map plate with clearer labels for the South Cove, North End alleys, and wharves ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1840_Boston_map_byGeorgeWBoynton_SamuelNDickinson_10937.png)):

![1840 Boynton / Dickinson Boston Almanac map](artwork/map_1840_boynton_dickinson.png)

2. **1842 H.S. Tanner (*The American Traveller*, 8th Ed. — North-Up Orientation)** — Includes a **Scale of Feet (0–3,000 ft)** and shows Charlestown, South Boston, and all harbor approaches oriented true North-up for exact 1:1 Unreal world-coordinate projection ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Boston_1842.jpg)):

![1842 H.S. Tanner North-Up map of Boston with Scale of Feet](artwork/map_1842_tanner_northup.jpg)

---

## 2. Opening Story Route: Closest Dock → King's Chapel

With the updated story opening — **Adam, Sandra, and Joey disembark from their ship and walk to King's Chapel to meet the player character** — here are the measured real-world 1840 distances from the closest central wharves to **King's Chapel** (NE corner of **Tremont St. & School St.**):

| Wharf | Route to King's Chapel | Distance from 1840 Wharf Head | Distance from Mid-Wharf Ship Berth |
| :--- | :--- | :---: | :---: |
| **Long Wharf** *(Recommended #1)* | Long Wharf → **State St.** → **Washington St.** → **School St.** → **King's Chapel** | **608 m (1,994 ft)** | **865 m (2,836 ft)** |
| **Central Wharf** *(Immediate neighbor south)* | Central Wharf → **Milk St.** → **Washington St.** → **School St.** → **King's Chapel** | **648 m (2,124 ft)** | **856 m (2,810 ft)** |

- **Why Long Wharf is the ideal opening dock:** It is the **closest inner shoreline head** to King's Chapel (608 m), was Boston's premier 1840 packet/passenger arrival pier, and forms an unbroken sightline straight up **State Street** directly toward **City Hall / Old State House (#1)** — with **T Wharf**, **Central Wharf**, **City Wharf**, **Custom House (#6)**, **Faneuil Hall (#2)**, and **Quincy Market (#3)** immediately adjacent!
- **Primary Route (608 m from wharf head / ~5–7 min walk, widened for stalls + NPCs + 4-person party):**
  1. Disembark ship on **Long Wharf** → walk past counting houses, cargo cranes, **T Wharf**, and **Custom House (#6)** onto **Commercial / India St.**
  2. Walk west up **State St.** past **Merchants Row** (vista north to **Faneuil Hall #2** & **Quincy Market #3**), banking houses, and **Congress St.** (vista south to **Exchange Coffee House #17**), arriving at **City Hall / Old State House (#1)**.
  3. Turn south on **Washington St.** (163 m) past **Old Corner Bookstore** to **School St.** *(Alternate north route: continue straight up **Court St.** past **Court House #7** → **Tremont St.** past **King's Chapel Burying Ground**, 632 m!)*
  4. Walk uphill west on **School St.** (138 m) past **Old Court House / Boston Latin School** straight to **King's Chapel** at **Tremont & School St.**, flanked by **Tremont House (#8)** and **Tremont Theatre (#14)**!

---

## 3. 1:1 Scale Streamed District Chunking Plan

The entire 1840 peninsula spans **~2,540 m N–S × ~2,110 m E–W**. We divide it into **7 naturally bounded, streamed districts** keeping block lengths at **1:1** while reclaiming **1.5–3.0 m per side** from deep building lots to widen streets cleanly for food stands, crowds, and the 4-person party:

| District Chunk | Name & Focus | Approx. 1:1 Size | Key Landmarks & Wharves Included |
| :---: | :--- | :---: | :--- |
| **Chunk #1** *(Build First!)* | **Central Wharves, State St. & King's Chapel** | ~1,050 × 650 m | **Long, T, Central, India & City Wharves** (all boardable ships), **Custom House (#6)**, **Old State House / City Hall (#1)**, **Faneuil Hall (#2)**, **Quincy Market (#3)**, **Court House (#7)**, **Tremont House (#8)**, **Tremont Theatre (#14)**, **Exchange (#17) & N.E. (#18) Coffee Houses**, **King's Chapel & Burying Ground**, **Old South**, **Brattle St. Church** |
| **Chunk #2** | **Boston Common, Public Garden & Tremont Shop Row** | ~900 × 600 m | **Boston Common**, **Public Garden**, **Park Street Church**, **St. Paul's**, **Boylston Market (#4)**, **Bromfield House (#10)**, **Masonic Temple (#11)**, **Lion Theatre (#15)**, **Marlboro' Hotel (#19)**, **B.&P. R.R. Depot** |
| **Chunk #3** | **Beacon Hill & State House** | ~950 × 550 m | **Massachusetts State House (#5)**, **Pemberton Sq.**, **Bowdoin St. Church**, **Charles St. Meeting House**, **West Church**, **Beacon Hill residential brick slopes** |
| **Chunk #4** | **West End, Bulfinch Triangle & Canal Depots** | ~1,000 × 800 m | **MGH Hospital**, **Leverett St. Jails**, **American House (#9)**, **National Theatre (#16)**, **Lowell R.R. Depot**, **Canal & Warren Bridges** |
| **Chunk #5** | **North End & Commercial Waterfront** | ~950 × 850 m | **Commercial, Lewis, Union, Rhodes, Marine Railway, Battery, Gray's & Towne's Wharves**, **E.B. & Chelsea Ferries**, **Old North Church**, **Copp's Hill**, **New North**, **North Square** |
| **Chunk #6** | **Fort Hill, Franklin Place & South Harbor Wharves** | ~850 × 700 m | **Fort Hill** (80-ft hill + circular plaza), **Athenaeum (#12)**, **Odeon (#13)**, **Trinity Church (1829 Gothic)**, **Holy Cross Cathedral**, **Rowe's / Foster's / Arch / Fort Hill / Liverpool / Russia / Bull's / Maine Wharves** |
| **Chunk #7** | **South Cove, Worcester R.R. & South End Neck** | ~1,000 × 900 m | **Worcester R.R. Depot**, **Howe's / Lloyd's / Hobbs / Hayward / Herman Wharves**, **Free Bridge**, **Hollis St. / Pine St. / Essex St. Churches** |

**Playable Street-Width Standard (1:1 Blocks, Widened Rights-of-Way):**
- **Wharf Aprons:** 10–14 m clear aprons flanking central warehouses (1:1)
- **Grand Spines** (*State, Tremont, Washington, Beacon, Broad, Commercial*): **18–24 m** building-to-building (3.5–4.5 m sidewalks for food stands + 10–14 m cobbled street)
- **Market Promenades** (*N./S. Market Sts., Dock Sq., Faneuil Hall Sq.*): **20–26 m** (double-row food stalls + crowds)
- **Primary Connectors** (*School, Milk, Court, Merchants Row, Hanover, Summer*): **13–16 m**
- **Side Streets & Alleys** (*Water, Congress, Devonshire, Kilby, Brattle, Bromfield*): **9–12 m** (stalls/props on one side only)

---

## 4. 1840s Building Artwork Gallery (For Visual Approval Before 3D Creation)

### Priority 1 — Chunk #1 Opening Corridor (Long Wharf → State St. → King's Chapel)

#### 1. Long Wharf, Central Wharf & India Wharf *(Procedural Modular Granite/Brick Kit + Hero Cupola)*
- **1840s Look:** Massive granite-walled piers carrying 4–5 story unified red-brick & Quincy granite warehouse spines, pitched slate roofs, cargo hoist gables, and Central Wharf's central octagonal cupola pavilion.
- **Source:** John Bachmann 1850 Bird's-Eye View ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1850_Wharves_BirdsEyeView_Boston_byJohnBachmann.png))

![1850 Bird's-Eye View of Boston Wharves by John Bachmann](artwork/01_wharves_1850_bachmann.png)

#### 2. Custom House (#6) — Ammi B. Young Granite Temple (1837–47) *(Meshy.ai Hero 3D Asset)*
- **1840s Look:** Monumental cruciform Greek Revival temple of light-gray Quincy granite with 32-ft monolithic fluted Doric columns and a heavy **low Roman granite dome** — **NO 1915 skyscraper clock tower!**
- **Source:** 1840 architectural elevation & plans by C.H. Billings / G.G. Smith ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:New_custom_house,_Boston._A.B._Young,_Archt._East_view_-_drawn_by_C.H._Billings_;_engraved_by_G.G._Smith._LCCN2014645160.jpg))

![1840 Boston Custom House elevation and architectural plans by A.B. Young](artwork/02_custom_house_1840s_young.jpg)

#### 3. City Hall / Post Office (#1) — Old State House & State Street *(Meshy.ai Hero 3D Asset)*
- **1840s Look:** Iconic 2.5-story red-brick Georgian building with white wooden tiered cupola, **Isaiah Rogers's 1830 Greek Revival Doric columned end porticos**, and Simon Willard clock — presiding straight down bustling State Street!
- **Sources:** 1830 Old State House ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1830_OldStateHouse_Boston.png)) & 1840 State Street view ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1840_StateSt_Boston_USA.png))

![Old State House as City Hall in 1830 with Doric portico](artwork/03_old_state_house_1830_cityhall.png)

![State Street Boston in 1840](artwork/04_state_street_1840.png)

#### 4. Suffolk County Court House (#7, 1836) *(Meshy.ai Hero 3D Asset)*
- **1840s Look:** Severe Greek Revival **Quincy granite** ashlar temple on Court Square by Solomon Willard, fronted by colossal monolithic Doric granite columns and heavy triangular pediment.
- **Source:** Library of Congress photograph prior to 1912 demolition ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1909_courthouse_CourtSq_Boston_byJamesMurray_LC.jpg))

![1836 Suffolk County Court House on Court Square](artwork/05_court_house_1836.jpg)

#### 5. Tremont House (#8, 1829) *(Meshy.ai Hero 3D Asset)*
- **1840s Look:** Grand 4-story hammered **Quincy granite** Greek Revival luxury hotel across from King's Chapel, anchored by a projecting 4-column Doric granite portico (20-ft shafts) and crisp symmetrical sash windows.
- **Source:** 1834 Hinton engraving ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:HINTON(1834)_2.375_Tremont_House,_Boston.jpg))

![Tremont House luxury hotel, 1834 engraving](artwork/06_tremont_house_1834.jpg)

#### 6. King's Chapel & Tremont Theatre (#14) — The Opening Destination *(Meshy.ai Hero 3D Assets)*
- **1840s Look:** Philip Harry's extraordinary c. 1843 painting captures the **exact 1840s street canyon** where Adam, Sandra, and Joey meet the player: **King's Chapel** (dark charcoal-gray rough Quincy granite walls, flat-topped square bell tower with balustrade, gray-painted wooden Ionic colonnade, iron-fenced Burying Ground), directly opposite **Tremont Theatre (#14)** (pedimented granite Ionic temple facade) and **Tremont House (#8)**!
- **Sources:** Philip Harry c. 1843 MFA Boston painting ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:TremontSt_ca1843_Boston_byPhilipHarry_MFABoston.png)) & 1833 King's Chapel engraving ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:King's_Chapel,_Boston,_1833.jpg))

![Tremont Street c. 1843 by Philip Harry showing Tremont House (left), King's Chapel (center), and Tremont Theatre (right)](artwork/07_kings_chapel_tremont_1843.png)

![King's Chapel, Boston, 1833](artwork/08_kings_chapel_1833.jpg)

---

### Priority 2 — Core Market, Civic & Church Landmarks Across Boston

#### 7. Faneuil Hall (#2 — Post-1805 Bulfinch 3-Story) & Quincy Market (#3 — 1826 Granite Hall) *(Meshy.ai Hero Assets + Modular Market Wings)*
- **Sources:** Bartlett engraving ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Bartlett_Faneuil_Hall_From_the_Water.jpg)) & c. 1835 H. Billings engraving ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:QuincyMarket_ca1835_byHBillings_Boston.png))

![Faneuil Hall from the water (W.H. Bartlett engraving, post-1805 Bulfinch 3-story form)](artwork/09_faneuil_hall_bartlett.jpg)

![Quincy Market (Faneuil Hall Market) c. 1835 by H. Billings](artwork/10_quincy_market_1835.png)

#### 8. Massachusetts State House (#5 — Bulfinch 1798) & Park Street Church (1809) *(Meshy.ai Hero 3D Assets)*
- **Sources:** 1827 A.J. Davis drawing ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Massachusetts_State_House_1827.jpg)) & Park Street Church print ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:ParkStChurch_Boston.png))

![Massachusetts State House on Beacon Hill (1827 A.J. Davis — Bulfinch original without later rear wings)](artwork/11_state_house_1827_bulfinch.jpg)

![Park Street Church (217-ft white steeple — tallest landmark in 1840s Boston)](artwork/12_park_street_church.png)

#### 9. Historic Churches: Old South, Old North (Christ Church) & 1829 Gothic Trinity Church *(Meshy.ai Hero 3D Assets)*
- **Sources:** Old South ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Old_South_Meeting_House_1877_in_Boston_MA.jpg)), Old North ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Old_North_Church_Boston_1882.jpg)), 1829 Summer St. Trinity Church ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:TrinityChurch_SummerSt_Boston.jpg))

![Old South Meeting House (Washington & Milk Sts.)](artwork/13_old_south_1877.jpg)

![Old North Church / Christ Church (North End)](artwork/14_old_north_1882.jpg)

![1829 Gothic Revival Quincy granite Trinity Church on Summer Street (before 1872 fire)](artwork/15_trinity_summer_st_1829.jpg)

#### 10. Secondary Map Landmarks: Masonic Temple (#11), Pearl St. Athenaeum (#12), Boylston Market (#4), American House (#9), Exchange Coffee House (#17) *(Hero Masonic Temple + Procedural Brick/Granite Blocks)*
- **Sources:** Masonic Temple ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:1850_MasonicTemple_BirdsEyeView_Boston_byJohnBachmann.png)), Pearl St. Athenaeum ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:BostonAthenaeum_PearlSt_1830.png)), Boylston Market ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Boylston_Market_(08_02_003687).jpg)), American House ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:American_House_Hanover_Street,_Boston_-_by_Lewis_Rice_LCCN2002717211.jpg)), Exchange Coffee House ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:ExchangeCoffeeHouse_1848_Boston_Drake1917.png))

![Masonic Temple (1832 twin-tower Quincy granite Gothic facing Boston Common)](artwork/16_masonic_temple_1850.png)

![Boston Athenaeum on Pearl Street (1830)](artwork/17_athenaeum_pearl_st_1830.png)

![Boylston Market (Charles Bulfinch 1810 red-brick market with cupola)](artwork/18_boylston_market.jpg)

![American House on Hanover Street](artwork/19_american_house_hanover.jpg)

![Exchange Coffee House on Congress Square (1848)](artwork/20_exchange_coffee_house_1848.png)

#### 11. 1840s Boston Harbor Ships (For Every Dock & Boardable Vessel) *(Meshy.ai Hero Ship Classes)*
- **1840s Vessel Roster:** Black-hulled 3-masted packet/merchant ships (110–150 ft) with white gunwale stripes & copper bottoms, 2-masted coastal brigs & schooners (65–100 ft), harbor lighters/barges, and working rowboats.
- **Sources:** Robert Salmon 1843 *Boston Harbor* ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Robert_Salmon_-_Boston_Harbor_-_2015.19.77_-_National_Gallery_of_Art.jpg)) & Fitz Henry Lane 1846–47 *Harbor of Boston* ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Harbor_of_Boston,_with_the_City_in_the_Distance,_about_1846-1847,_Fitz_H._Lane_-_Cleveland_Museum_of_Art_-_DSC08928.JPG))

![Robert Salmon, Boston Harbor, 1843 (authentic 1840s packet ships, brigs & harbor sloops)](artwork/21_harbor_ships_1843_salmon.jpg)

![Fitz Henry Lane, Harbor of Boston with the City in the Distance, c. 1846-47](artwork/22_harbor_skyline_1846_lane.jpg)

---

## 5. Production Split: Meshy.ai Hero Assets vs. Procedural Modular Kits

- **Meshy.ai Hero 3D Assets (Chunk #1 Priority First):**
  1. **Chunk #1 Opening Corridor (6 buildings):** King's Chapel, Custom House (1840s dome, NO tower), Old State House / City Hall (1830 Doric portico), Suffolk County Court House (1836), Tremont House (1829), Tremont Theatre (1827) — plus **Faneuil Hall** & **Quincy Market** central dome/porticos.
  2. **Boardable Harbor Ships (3 classes):** 3-Masted 1840s Packet Ship, 2-Masted Coastal Brig/Schooner, Harbor Lighter/Barge.
  3. **Later Chunks Hero Landmarks (6 buildings):** Massachusetts State House, Park Street Church, Old South Meeting House, Old North Church, Masonic Temple, 1829 Gothic Trinity Church.
- **Procedural Modular Unreal Builders (Self-Built):**
  - **Wharf & Counting House Kit** (Long Wharf & Central Wharf granite/brick warehouse spines, timber/granite quays, hoist gables)
  - **Boston Granite Style Commercial Kit** (State St., Court St., Market flanking blocks)
  - **Federal / Greek Revival Brick Urban Block Kit** (Washington St., School St., Hanover St., Beacon Hill townhouses, hotels & theatres)
  - **Street Life & Market Props** (food stands, awnings, cobblestones, gas/whale-oil lamps, barrels, crates, Burying Ground iron fences & slate headstones).

---

## 6. All 15 Generated Meshy.ai 3D Hero Landmarks (450 Credits Used · 2,650 Remaining)

All 15 flagship 1840s Boston hero landmarks were generated from clean studio architectural concepts via `Harbour/Tools/meshy_generate.py` (**30 credits each**, PBR textured, 80K triangles) and imported into Unreal under `/Game/Study/Boston1840/`:

### Chunk #1 — Central Wharves, State St. & King's Chapel (8/8 Complete)

| King's Chapel (`kings_chapel.glb`) | 1840s Custom House (`custom_house_1840s.glb`) | 1830–40s Old State House (`old_state_house_1840s.glb`) | 1836 Court House (`court_house_1836.glb`) |
| :---: | :---: | :---: | :---: |
| ![King's Chapel 3D Meshy render](meshy_previews/kings_chapel_preview.png) | ![1840s Custom House 3D Meshy render](meshy_previews/custom_house_1840s_preview.png) | ![1830-40s Old State House 3D Meshy render](meshy_previews/old_state_house_1840s_preview.png) | ![1836 Court House 3D Meshy render](meshy_previews/court_house_1836_preview.png) |

| Tremont House (`tremont_house_1829.glb`) | Tremont Theatre (`tremont_theatre_1827.glb`) | Faneuil Hall (`faneuil_hall_1840s.glb`) | Quincy Market (`quincy_market_1840s.glb`) |
| :---: | :---: | :---: | :---: |
| ![Tremont House 3D Meshy render](meshy_previews/tremont_house_1829_preview.png) | ![Tremont Theatre 3D Meshy render](meshy_previews/tremont_theatre_1827_preview.png) | ![Faneuil Hall 3D Meshy render](meshy_previews/faneuil_hall_1840s_preview.png) | ![Quincy Market 3D Meshy render](meshy_previews/quincy_market_1840s_preview.png) |

### Chunks #2–#7 — Citywide Skyline & District Landmarks (7/7 Complete)

| Massachusetts State House (`state_house_1840s.glb`) | Park Street Church (`park_street_church_1840s.glb`) | Old South Meeting House (`old_south_1840s.glb`) | Old North Church (`old_north_1840s.glb`) |
| :---: | :---: | :---: | :---: |
| ![Massachusetts State House 3D Meshy render](meshy_previews/state_house_1840s_preview.png) | ![Park Street Church 3D Meshy render](meshy_previews/park_street_church_1840s_preview.png) | ![Old South Meeting House 3D Meshy render](meshy_previews/old_south_1840s_preview.png) | ![Old North Church 3D Meshy render](meshy_previews/old_north_1840s_preview.png) |

| 1832 Masonic Temple (`masonic_temple_1832.glb`) | 1829 Trinity Church (`trinity_church_1829.glb`) | Boylston Market (`boylston_market_1840s.glb`) |
| :---: | :---: | :---: |
| ![1832 Masonic Temple 3D Meshy render](meshy_previews/masonic_temple_1832_preview.png) | ![1829 Trinity Church 3D Meshy render](meshy_previews/trinity_church_1829_preview.png) | ![Boylston Market 3D Meshy render](meshy_previews/boylston_market_1840s_preview.png) |

---

## 7. Meshy Community Shopping List (Free Web-UI Downloads While We Build)

Since you already have great **trees** (`~/Downloads/trees`), **7 sailing ships & boats** (`~/Downloads/ships`), and **street rats** (`~/Downloads/rats`), here are the highest-value **1840s street, market, dock, and churchyard props** to grab from the Meshy Community (`meshy.ai/discover`) — drop them into categorized folders like `~/Downloads/props/` or `~/Downloads/vehicles/`:

### Highest Priority for Chunk #1 (Long Wharf → State St. → King's Chapel)
1. **Market & Food Stands** (`~/Downloads/stalls/`)
   - Wooden market stall with striped cloth awning (2–3 variations: bakery/bread, fruit/produce, fish/oysters)
   - Pushcart / wooden hand-barrow with spoked wheels (hot pies, roasted chestnuts, fish)
   - Display baskets / crates of apples, bread loaves, salted fish, and vegetables
2. **1840s Horse-Drawn Vehicles & Horses** (`~/Downloads/vehicles/`)
   - 19th-century horse-drawn wooden cargo dray / freight wagon (for Long Wharf & State St.)
   - 1840s horse-drawn passenger carriage / stagecoach / omnibus (like the one in Philip Harry's 1843 Tremont St. painting!)
   - Draft horse & carriage horse (harnessed or standing)
3. **Street Furniture & Lighting** (`~/Downloads/street_props/`)
   - 19th-century cast-iron gas streetlamp post (black iron pole + hexagonal glass lantern)
   - Cast-iron street bollards & granite hitching posts
   - Wooden park / street benches (for King's Chapel courtyard & Boston Common)
   - Vintage wooden drinking fountain / town water pump
4. **Waterfront & Dock Props** (`~/Downloads/dock_props/`)
   - Heavy wooden cargo crane / jib hoist (for Long & Central Wharves)
   - Coiled hemp mooring ropes, wooden barrels / hogshead casks, wooden shipping crates, burlap grain/coffee sacks
   - Iron ship anchors, lobster traps / fishing nets, wooden gangplank
5. **King's Chapel Burying Ground & City Details** (`~/Downloads/church_props/`)
   - Wrought-iron cemetery fence sections & arched iron gate
   - Weathered 17th/18th-century dark slate headstones & tabletop box tombs
   - Pigeons / seagulls (harbor & street ambience alongside your rats!)
   - Stray dogs / cats (optional street life)
