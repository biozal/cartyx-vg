# Cartyx — Episode 1: Âmes Perdues

For player and NPC artwork, start with the [illustrated character guide](../docs/character-art.md) and [character art skill](../.agents/skills/cartyx-character-art/SKILL.md). Use [Preview Dock.command](Preview%20Dock.command) for the four approved standing poses. The [Cast Study](../art/review/README.md#prepare-the-cast-study) adds six preview species in a separate save slot.

## Launch Cartyx

Open **[Play Cartyx.command](../Play%20Cartyx.command)** (or [Harbour/Play Cartyx.command](Play%20Cartyx.command) / [Play Name We Carry.command](Play%20Name%20We%20Carry.command)) in Finder. This Mac launcher uses Unreal Engine 5.9, Xcode and the Boston Performance profile, rebuilding the C++ plugin when needed. With external monitors attached, run `./"Play Cartyx.command" --laptop` for fullscreen on the built-in display.

The game opens on the animated **Cartyx** Title Screen (*Episode 1 - Âmes Perdues*):

- **Continue** — Appears whenever a saved character exists and jumps directly back to their saved location and checkpoint.
- **New Game** — Launches the SRD 5.2.1 Character Creator, then enters Boston on Long Wharf and creates a dedicated save slot.
- **Load Game** — Appears when one or more saved characters exist under `Saved/SaveGames/Slots/` (legacy `Saved/SaveGames/Partner.json` saves are detected automatically). Shows character name, species/class, location, progress, playtime, and last saved time, with Load and Delete actions.
- **Settings** — Accessible from both the Title Screen and the in-game Pause Menu (`Esc` / **Menu**), persisted to `Saved/Config/CartyxSettings.json`:
  - **Video** — Display mode (Fullscreen / Borderless / Windowed), Resolution, Hardware Ray Tracing (On/Off), Render Scale, VSync, Frame Rate Limit, and FPS counter.
  - **Graphics** — Overall Quality presets (Low / Medium / High / Epic / Performance) plus individual View Distance, Shadows, Global Illumination, Reflections, Anti-Aliasing, Textures, Effects, and Post Processing levels.
  - **Audio** — Mute All, Master / Music / Sound Effects / World Ambience / Dialogue & Voice volumes, and Subtitles.
  - **Keyboard** — Live key rebinding for all gameplay actions with automatic conflict swapping.
  - **Controller** — Enable/disable gamepad, prompt style (Auto / Xbox / PlayStation / Nintendo), stick deadzone & sensitivity, invert axes, vibration, and live controller button rebinding.
- **Credits** — Explains how Cartyx was created, its tabletop world origins, art & engine architecture, and open licenses (editable in [Resources/Title/Credits.json](Plugins/CartyxPartner/Resources/Title/Credits.json)).

During play, press **Esc** (or click **Menu**) to open the **Pause Menu** to Resume, Save Game, Load Game, adjust Settings live, Return to the Title Screen, or Save & Quit. Run `./Tools/test_title.sh -RenderOffscreen` to verify the Title Screen, Settings persistence, Credits, Pause Menu, and Save/Load flow automatically.

## Play the Boston opening

> **1840s Boston Multi-Street Explorer (`Explore 1840s Boston.command`):** Run `./"Explore 1840s Boston.command"` (or `./Play.command --boston1840`) to explore the real 1840s Boston Chunk #1 map (Long Wharf, T Wharf, City/Central/India Wharves, Quincy Market, Faneuil Hall, State St., Old State House, Washington St., School St., and King's Chapel) with Adam, Sandra, and Joey. Uses the **approved non-rotating HD-2D JRPG camera** (`FOV 48°`, `29.5 m` distance, `+10.2 m` height, `-15.5°` pitch, `F/2.4` tilt-shift, `0.48` vignette, occlusion-gated foreground cutaway, and automatic landmark vista framing — full spec & reference renders in [docs/boston-1840s/README.md](../docs/boston-1840s/README.md#0b-approved-hd-2d-jrpg-camera-scale--cutaway-standard-locked-for-all-boston-chunks)).

From **New Game**, name the partner who answers a freight notice for a job from Boston to Nashville. Choose a species and class, adjust the rest of the sheet, then sign the notice. To start quickly, choose **Suggest a name**, **Review contract with these choices**, then **Sign and enter**. Choose **Customize** to edit appearance, background, equipment, scores and skills. Use the arrows under the character to rotate it and **Portrait**, **Gear**, **Walk** or **Run** to compare the class portrait and travel poses. Head right past Customs to the man in the black cloak by the red awning.

| Control | In Boston |
| --- | --- |
| WASD or arrow keys | Walk. W moves toward the buildings, S toward the camera |
| Shift | Hold while moving to run |
| E, Space or Return | Interact or advance a conversation |
| 1 or 2 | Choose a reply when both choices appear |
| M | Open or close the route map |
| X | Leave a workroom |
| V | Cycle through travel coat, steel armor and leather with the Boston art style |
| G | Preview sailor poses with empty hands, cutlass or dagger. Press again to return to work. |
| T | Cycle time of day (Dusk, Night, Dawn, Day, Golden Hour) |
| C | Cycle cloud cover (Partly cloudy, Clear sky, Overcast) |
| F | Cycle weather (Dry, Drizzle, Rain, Downpour, Snow) |
| U | Toggle smooth continuous day/night cycle |
| NumPad 8 / 2 or Page Up / Down | Cycle forward or backward through the 16 sky and weather presets |
| R | Switch between calm and rough water |
| F5 | Save the journey |
| Esc | Close a conversation or map, leave an interior, or save and quit from the street |

The **Exit** button also saves and quits during play. One local character and checkpoint live in `Saved/SaveGames/Partner.json`. Story changes and entering or leaving buildings save automatically. **Continue save** restores the saved version. After changing appearance, **Save look & continue** keeps the saved name, stats, inventory and checkpoint and applies just the look. It appears on Identity and Look when the selected species and class match the save. Signing a new contract asks before replacing the journey.

### Gamepad

The Mac build uses Unreal’s gamepad input. The button labels below match the Switch Pro Controller. Use the left stick or D-pad to move the turquoise outline, **A** to select and **B** to go back. **L / R** change creator pages and **+** advances. Select the name field to enter letters with **A**, change case with **Y**, delete with **X** and finish with **+**. You can also choose **Suggest a name** or **Continue save**.

| Control | In Boston |
| --- | --- |
| Left stick or D-pad | Walk. Tilt the stick partway for smaller movements. |
| R or ZR | Hold while moving to run |
| A | Interact or continue. Move left or right to choose a reply, then press A. |
| B | Close the map, cancel a conversation or leave an interior |
| X or + | Open the map. Choose **Save and exit** here to quit. |
| Y | Cycle Boston outfits |
| Click right stick | Cycle sailor equipment poses, then resume work |
| L | Toggle waves |
| Hold ZL and tap the D-pad | Up or down cycles sky presets. Left changes clouds and right changes weather. The map also has time and weather buttons. |
| Minus | Save |

The route runs from the landing and chandlery through the wharf, Market Row and King Street to the coach yard. Step toward the buildings to reach a shopkeeper. Inside the sail loft, Crown and Anchor or printing office, move left to investigate a clue or right to talk to the owner. A d20 roll, ability modifier and applicable proficiency or Expertise determine each optional clue. The roll persists in the save. Either escape route can reach the wagon.

This is a single-player opening prototype. The current chapter ends in Boston. The road south, train, combat, full class feature and spell choices, audio and releases for other platforms remain future work. The streets compress the real geography into a side-scrolling route. The rooms are separate sets in the same level. Travel by boat and waiting for the watch happen between scenes. [Story notes with spoilers](../docs/south-of-the-ohio.md)

[Full-resolution Boston screenshots and walking benchmark](Results/Chapter/README.md)

### Boston character art

| Launch mode | Available characters | Save relative to `Harbour` |
| --- | --- | --- |
| Standard chapter | Nine species, 12 classes, two shifts of 30 residents | `Saved/SaveGames/Partner.json` |
| `-CastStudy` | Adds Catfolk, Goblin, Crowfolk, Turtlefolk, Lionfolk and Robot. Each shift uses 24 Humans, three Gnomes and three Dwarves. | `Saved/Agent/CastStudy/Preview.json` |

[Prepare the study files](../art/review/README.md#prepare-the-cast-study) before the first launch with `./"Play Name We Carry.command" --laptop -CastStudy`. The six additional species are appearance previews. Their species abilities are still undecided. Omit the flag to return to the standard save.

**Height and build** are separate controls. At 100% height, Gnomes use the same scale as their Boston counterparts and Dragonborn stand taller than Humans. The slider adjusts height relative to the selected species. Dwarves start on Heavy and retain their own Stout, Heavy, Burly or Massive selection when switching species.

**Catfolk** have House and Wild collections. Choose the coat in **Colors**. Switch classes in **Identity** to change the portrait, then compare equipment in **Gear**. The neck follows the selected fur down to each garment opening. Crowfolk keep their feathered travel outfit when the class changes.

Open **Look → Armor dyes** for Upper, Pants / hem, Cloak / trim and Belt. Choose **Original** beside one piece to restore its natural finish. **Reset all dyes** clears the four overrides. The same selections follow the character through class changes, equipment changes, travel, conversations and saves. Catfolk coat color stays under **Colors**.

In the **Cast Study** preview, choose Robot or Turtlefolk and open **Look → Body**. Select a chassis or shell independently of the head. **Body dyes** controls the finishes. Their equipment still counts on the sheet. The body drawings stay visible in every class.

**Identity** shows six face choices for your selected species and body. Choose **All 15 faces**, **Look** or **Customize** to open the full gallery. The nine original species keep their existing face IDs. On hair-compatible species, choose from 24 cuts plus Bald. Male characters with facial hair have 39 options and a Clean shaven button. Dwarves have eight additional options on page five. A save using the retired Toothbrush style loads clean shaven. Dragonborn retain their natural head shapes without hair or beards. **Colors** adjusts the palette. **Body** sets proportions and lets the original species switch between Boston and Classic.

**Portrait** shows the selected face on the approved class drawing. It is also used when the player speaks. For regular fitted clothing, Build selects a slim, average, muscular or heavy cut. Cleric and Paladin share the Fighter's armor drawing. Choose **Gear**, **Walk**, **Run** or a rotation arrow to see the animated outfit worn in Boston. The class artwork currently has one standing angle.

The playable cast loads from `Plugins/CartyxPartner/Resources/Quay/Boston`. In conversation, Adam, Joey and Sandra use the same gestures on their world sprites and dialogue portraits. The traveler keeps their customized appearance. The sailor equipment preview is temporary and leaves walking, lifting and conversations uninterrupted. It has no effect on combat or inventory.

Start the [Boston cast book](../art/review/README.md#review-the-unreal-renders) to compare both shifts, inspect the guide and children, or try hair and beards over the raw faces. The character name selects a stable cast of 30 residents. For an explicit cast, use `./"Play Name We Carry.command" --laptop -HarborShift=0` or change the last digit to `1`.

**Player fit** uses the Unreal renderer. Run `Tools/test_chapter.sh -RenderOffscreen -LookResume -HeadFit` from `Harbour` to refresh `Saved/Agent/HeadFit-*.png` for all 270 original faces, four builds, ten garments and 28 frames of each travel outfit. Add `-CastStudy` after installing the study to check the full catalog including the house cat collection. The check measures the nape and throat at the skull attachment and checks overlap at both the jaw and collar without hair or a beard. The [Ranger comparison](http://127.0.0.1:4383/harbor?view=ranger#fit) shows all female human faces in the default ponytail with portrait and movement samples. Follow the [shared anchor workflow](../art/review/README.md#anchor-review) to export landmarks and compare rendered pixels against the web reference.

**Match gear** uses the class equipment selected under **Origin → Equipment**. Chain mail or a chain shirt uses the steel set. Leather and studded leather use the short cape and quilted leather. Other starting kits use the travel coat. Choosing a specific outfit overrides this visually. In town, press **V** to cycle the looks. The matching look restores automatic selection. Appearance changes never grant armor, change the inventory or alter AC.

[Animated art and build steps](../art/review/README.md#animated-boston-cast) · [Source sheets](../art/review/harbor/) · [Previous wardrobe](../art/concepts/boston-wardrobe.md)

### Motion and the waterfront

- Travel speed defaults to 248 cm/s outside combat. Hold Shift for 644 cm/s. Each cycle advances by actual distance travelled. The normal-size stride covers 320 cm running or 152 cm walking. The character sheet’s SRD speed is unchanged.
- `PartnerTailor.cpp` assembles a Boston character using 544-pixel preview cells and 272-pixel world cells across a 17-row (68-frame) world atlas: dedicated straight-ahead South front-facing heads (`front-bare`, `front-hair-*`, `front-beards`), 3/4 side profiles (mirrored for left), full rear North views, true 8-frame hand-painted walk and run cycles (`mid-*` breakdown poses with grounded HD-2D vertical bounce, 1-frame head follow-through, and trailing hair/cape wave), and 16 sitting/sit-down frames (`sit-*`). Companions (Adam, Sandra, Joey) and all 60 Boston residents also use 8-frame walk/run gaits, and the player plus companions support fluent chair and church pew sitting via `ESeatState` in `PartnerStreet.cpp`. Every new character, NPC, monster, or creature added to the game must follow the same [improved animation standard](../docs/character-art.md#motion-and-daily-life). `PartnerWalk.cpp` supplies the eight-pose Classic gait.
- `PartnerRoutines.cpp` assigns a repeating sequence to each of 30 Boston residents. Ten walk routes on shore, four patrol the ship, the porter moves a crate between the pier and deck, and the others work at their stations. Nearby conversations appear over the speaker. Look for the loading ramp left of Customs and the shoppers on Market Row.
- `PartnerNavigation.cpp` checks the next 276 cm of a pedestrian's route. When another walker, the party or a street obstacle blocks it, a bounded A* search plans a detour with clearance for both people. Oncoming pedestrians favor their own right when both directions are open. The crew and cargo porter yield on their marked deck and ramp routes.
- The collision tests in `PartnerStreet.cpp` use foot positions, 38 cm clearance around wharf freight and a separate footprint for each bystander. Once the guide and children join, they follow the leader’s trail. Position recovery searches for a free spot if a previously saved position is now blocked.
- `Tools/berth.py` sets the merchant vessel’s heading, loading ramp, mooring lines, four deck positions and channel width. Crew positions use the same pitch, roll and heave as the hull. Head left from Customs to inspect the ship. The earlier BostonWharf study is separate.

### Building and testing

- `Tools/generate.sh chapter` builds the chapter from the approved BostonWharf level on first use and replaces generated chapter actors on later runs. `Tools/ward.py` defines shops, street furniture, the Boston churchyard and landmarks. `Tools/workrooms.py` builds the four interiors (sail loft, Crown and Anchor tavern, printing office, and Boston Church sanctuary). Keep walkable bounds, seat positions and host positions in `PartnerStreet.cpp` aligned with those meshes.
- `Tools/build_partner.sh` builds the optional CartyxPartner module. The map, art and catalog are checked in. `Tools/partner_catalog.py` only needs the sibling Glimdrath and cartyx-sim checkouts when regenerating the catalog.
- `Tools/test_chapter.sh -RenderOffscreen` verifies input, pedestrian passing, cargo, resident routines, conversations, 60 combinations of faces and outfits, deck gestures, fluent seating (tavern chairs and Boston Church pew scene), and level 1 defaults. It exercises both story routes and checks 33 screenshots at the drawable resolution. Add `-LookResume` for a separate three-capture test that changes a Monk’s face and reloads the Market Row checkpoint.
- To compare the same character on the contract and on the dock, run `Tools/test_chapter.sh -RenderOffscreen -StudySpecies=gnome` from `Harbour`. Try `human` and `dragonborn` as well. For Catfolk use `-StudySpecies=catfolk -CastStudy` after preparing the study. Each run saves Creator, Dock, Walk and Run images under `Saved/Agent`.
- Standard tests write `Saved/SaveGames/PartnerTest.json`. Study tests write `Saved/Agent/CastStudy/Test.json`. Both modes replace `Saved/Agent/ChapterTest.log` on the next run. Run one chapter check at a time in each worktree.
- `./"Benchmark Name We Carry.command"` measures a 55-second walk and run with the fullscreen drawable, 100% scale, dynamic resolution off and hardware Lumen. The validator checks display settings, the level and arrival at the coach yard.

### Credits

The civilian art and movement sheets were created with built-in OpenAI image generation. The source sheets are in [Resources](Plugins/CartyxPartner/Resources). Prompts for the [residents](../art/concepts/boston-neighbors.prompt.txt), [crew](../art/concepts/wharf-crew.prompt.txt), [dock work](../art/concepts/wharf-walk.prompt.txt), [town walking](../art/concepts/town-walk.prompt.txt) and [deck gestures](../art/concepts/deck-work.prompt.txt) are saved alongside the concept art.

The Classic creator uses Glimdrath art. The [Boston creator, guide, children and work poses](../art/review/harbor/) use original sprite sheets made with built-in OpenAI image generation. The new wharf background and guide concept were made with OpenAI image generation. [Background prompt](../art/concepts/creator-wharf.prompt.txt) · [Guide prompt](../art/concepts/wharf-guide.prompt.txt) · [Black cloak](../art/concepts/wharf-guide-black.prompt.txt) · [Cinzel font license](Plugins/CartyxPartner/Resources/cinzel-license.txt)

The character sheet adapts the level 1 character creation rules. This work includes material from the System Reference Document 5.2.1 (“SRD 5.2.1”) by Wizards of the Coast LLC, available at https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative Commons Attribution 4.0 International License, available at https://creativecommons.org/licenses/by/4.0/legalcode.

## Original fixed-camera studies

Open **Play.command** in Finder to launch the HarbourWater level fullscreen through Unreal Editor at the main display’s current pixel resolution. Use **Software.command** for a fresh process with hardware ray tracing disabled. **Edit.command** opens the level in the editor. The first run may take several minutes to compile shaders. Press **Esc** in the game to quit the preview and leave the editor open.

| Key | Test |
| --- | --- |
| R | Toggle calm and rough water in the custom water preview |
| Esc | Quit the standalone preview |
| 1 / 2 | Request software / hardware Lumen in the regular launch. Hardware depends on engine and device support |
| 3 | Toggle frame rate |
| 4 | Toggle frame time breakdown |
| 5 | Save a screenshot under Saved/Screenshots |
| 6 / 7 | Preview 70% or 100% internal resolution during manual testing only |

Compare the lamp reflections, shadow contact at the boots, the silhouettes against the water and the clarity of the idle animations. Wait for shader compilation and lighting to settle. At 60 fps the total budget is 16.67 ms per frame. A switch requesting hardware tracing alone cannot verify that the GPU executed that path.

## Boston wharf preview

**Play Boston.command** starts BostonWharf in Performance mode at 100% render scale with hardware Lumen requested on supported Macs. This is the starting point for new wharf work. Press **R** to change the sea state and **Esc** to quit. **Play.command** still opens Greystone.

| From the Harbour directory | Result |
| --- | --- |
| `./Play.command --boston` | Same as the Boston shortcut |
| `./Play.command --boston --editor` | Start a new Unreal Editor session with the same lighting profile |
| `./Play.command --boston --original` | Original lighting with hardware ray tracing requested |
| `./Play.command --boston --software` | Performance lighting with hardware ray tracing disabled |
| `./Benchmark.command --boston` | Measure Performance mode with hardware ray tracing on and off |

The Boston launchers select `[SystemSettingsPerformance]` in `Config/DefaultEngine.ini`. The profile uses fewer indirect lighting samples and updates the Lumen scene less often. It keeps full-resolution water reflections and the existing shadow settings. The window glass and boot shadows use unlit materials. Recheck translucent lighting when adding lit glass or spell effects. Switching maps inside an existing editor session keeps that session’s lighting settings.

The approved Performance preview on an Apple M5 Max at 3456 × 2168 with hardware ray tracing averaged 63.9 FPS in calm water over 30 seconds and 62.9 FPS in rough water over 60 seconds. The 95th percentile frame times were 16.63 ms and 17.04 ms respectively. The rough-water run occasionally exceeded the 16.67 ms frame budget for 60 FPS.

[Compare the façades, interiors and sky](Results/Boston/interiors.html) from the same camera.

[Compare the two earlier Boston lighting and skyline passes](Results/Boston/index.html) or [view the approved naval gate](Results/Windows/After.png). The camera angle and ship positions differ between the two shots.

The imperial customs office overlooks a working wharf. Castle Greystone remains the naval seat of House Adams in the other scene. The visual references are the brick stores and steeples in [James Turner's 1745 view](https://web.csulb.edu/colleges/cla/projects/EM/turner.html) and the waterfront in [Paul Revere's depiction of the 1768 landing](https://www.sec.state.ma.us/divisions/commonwealth-museum/exhibits/online/occupation/occupation-of-boston.pdf#page=1). The arrangement is fictional. The distant buildings use forced perspective and have no interiors or gameplay collision.

Run `./Tools/generate.sh boston` to rebuild the Boston scenery. On first run it duplicates HarbourWater. Later runs replace the generated Boston actors in that copy. `Tools/boston_mesh.py` builds the town, waterfront and sky using the ship and dock geometry helpers. `Tools/Boston.hlsl` uses the existing stone and oak textures. The maps share the party, custom tide, fish, pier and ship assets.

Boston uses lighting channel 1 for the buildings and their low directional light. The customs lamps cast shadows on both channels. Directional shadows cover the wharf and town with four cascades. The brick material varies the firing colour, mortar depth, stains and chipped edges. The two decks of cloud drift independently in `Tools/BostonSky.hlsl`. The distant chimneys stay fixed.

[Compare the sky with the 1775 plan](Results/Boston/sky.html). The initial prototype view looked inland along the axis of Long Wharf towards King Street and the Town House (guided by the [1775 town plan](https://www.loc.gov/item/2018590109/) and [Lieutenant Page’s plan of Boston in 1775](https://www.loc.gov/item/gm71000620/)). Moving forward, although Cartyx's in-world calendar year is **1652 AD**, the game's material era, cities, and street layouts correspond to **real-world 1840s Earth** (with Echor rejecting the steampunk technology embraced in Southern cities), using real 1840s city maps (`art/maps/boston-city-map-1840.png`) and real map names at near-1:1 streamed district scale.

The [Old State House](https://historyofmassachusetts.org/wp-content/uploads/2017/04/Old-State-House-Boston-Mass-circa-1900.jpg) informed the gable, clock and balcony. The [Moses Pierce House](https://historyofmassachusetts.org/wp-content/uploads/2021/03/Moses-Pierce-House-Boston-HABS.jpg) informed the narrow brick frontage. The paired sashes, light stone piers and balustrade on the customs office take cues from [Fydell House in Boston, Lincolnshire](https://c8.alamy.com/comp/2DDHYDM/fydell-house-originally-built-in-the-1700s-boston-lincolnshire-uk-2DDHYDM.jpg). These photographs guided the original meshes. The scene uses no embedded photographs.

`Tools/counting_house.py` builds the customs office, ten shallow furnished sets and a separate transparent glass mesh. The sets are composed for the dock camera. They cannot be entered. `Tools/Room.hlsl` shades the contents around the candles, and `Tools/Window.hlsl` adds faint reflections. Smaller windows across the water use a simplified interior in `Tools/Boston.hlsl`. Hoist openings with pulleys and stacked freight remain on the gabled warehouses.

## Comparing the two water implementations

| Finder launcher | Action |
| --- | --- |
| Play.command | Run the custom water in HarbourWater |
| Play Plugin Water.command | Run the Water plugin in HarbourPlugin |
| Compare Water.command | Run both scenes fullscreen with hardware ray tracing on, then both with it off |

Press **Esc** to quit a preview. You can also open the plugin map with `./Play.command --editor --plugin` or try it with `./Play.command --plugin --software`.

HarbourPlugin shares the gate, dock, camera, boot shadows and fish with HarbourWater. The fish swim 5 cm deeper in the plugin version to clear the Gerstner crests. Its Water Zone generates a tiled mesh for a Water Body Lake. The bounded water body represents a sheltered basin. Ten Gerstner waves share a wind direction with varying angles and wavelengths. MI_HarbourLake inherits the plugin’s Water_Material_Lake and adjusts its exposed ripple scale, roughness, specular, scattering and absorption controls. No changes were made to engine assets. The plugin is marked experimental in the installed Unreal 5.9 build.

The comparison checks the camera, graphics settings, output size and plugin mesh. It writes the full-resolution stills, frame timings and a local index.html comparison viewer under Results in a folder named for the timestamp and resolution. Drag the divider to compare the same features and use the menu to switch ray tracing modes. Use the two Play launchers to judge the motion.

## Ships in the channel

[Compare the ships at the gameplay camera distance](Results/Fleet/index.html). Both stills use calm water, full render scale and hardware ray tracing off.

Use **Edit.command** to open `/Game/Study/HarbourWater`. The older `Harbour` level is the original blockout. In the editor use Play to see the gameplay camera and animation. The editor viewport can show light icons and a different aspect ratio.

`Tools/shipyard.py` builds a two-masted customs ship, a single-masted cutter and a merchant vessel. The ship material reuses T_SaltOak. The hulls, cabin windows, anchor, rigging, sails and pennants are geometry. The lamp spill is painted in the shader and follows the vessel.

The visible sprites span about 184–199 cm including headgear. The rails rise 102 cm from the deck and the cabin doors measure 102 × 216 cm regardless of hull scale. At the deck the customs ship is about 19.2 m long, the cutter 16.6 m and the trader 18.1 m, excluding bowsprits. The exploration view crops the masts and the outer vessels. The main ship carries the imperial insignia on a lower sail so it remains visible.

`Tools/Mooring.hlsl` samples the same wave phases as the custom water, filtering waves by hull length. The ships rise, pitch and roll as rigid bodies. The topsails and pennants deform separately. This is visual motion for moored scenery, with no gameplay physics or collision. The plugin comparison uses the same gentle idle motion without sampling the plugin’s Gerstner surface.

Set the ship positions, headings and sizes in `Tools/fleet.py` so both the mesh and the motion pivot move together. Run `./Tools/generate.sh fleet` and `./Tools/generate.sh fleet --plugin` to update the two levels independently of the water or dock. Both share the same ships and material.

## Windows at night

[Compare the window light and ship size](Results/Windows/index.html). The ship shader draws the light behind each pane, with a single interior spanning the five windows of a cabin. The portholes have a recessed glass surface and a raised bronze rim. The light and reflections are stylised shader effects, so the interiors do not need additional point lights or playable rooms.

Run `./Tools/generate.sh glazing` to update the gatehouse glass and distant windows in both water levels. This uses `Gate.hlsl` and `Quayside.hlsl`. Rebuild the ships separately with the fleet commands above to update the portholes and cabin glazing.

## Greystone sea gate

[Compare the gate before and after](Results/SeaGate/index.html) at the same camera distance. The divider starts over the arch. The gatehouse is scenery for the harbour study. The portcullis and rear doors are fixed and the gate has no collision. The rear dock pile under the threshold ends below the paving. The right dock lamp sits beyond the arch, and the loose crate joins the cargo at the opposite end of the quay. The lamp pedestals and custom water glints use the same positions in `Tools/quay_layout.py`.

Run `./Tools/generate.sh gate` to refresh only the gatehouse in HarbourWater. Run `./Tools/generate.sh gate --plugin` to place the same gate and lights in HarbourPlugin. Both levels share the meshes, texture and material. The original Harbour retains its blockout.

`Tools/gate_mesh.py` builds the limestone courses, arch, paved passage, aged copper roofs, windows, hanging lanterns and cloth. `Tools/gate.py` imports the generated slab texture from `SourceArt/T_Greystone.png` on first build. Reimport T_Greystone in Unreal to change the source texture. `Tools/Gate.hlsl` shades the surfaces and draws Echor’s sunray over the sea on the standard. The wind moves the lower folds and fringe through the material’s World Position Offset.

## Dock timber

Both water previews share the same oak deck and pilings. The original Harbour level keeps its blockout. Open [the before and after comparison](Results/Timber/index.html) to compare the dock at the exploration camera distance.

Run `./Tools/generate.sh dock` to rebuild just the dock in HarbourWater. The two static meshes and M_SaltOak material are shared with HarbourPlugin once both maps have been built. `Tools/timber_mesh.py` lays out the planks, staggered joints, ironwork and rope from fixed seeds. The backing block remains under the boards. This is scenery for the fixed camera, with collision disabled on the decorative meshes.

`Tools/dock.py` imports the generated oak colour texture from `SourceArt/T_SaltOak.png` on first build. Reimport T_SaltOak in Unreal after replacing the PNG. `Tools/Timber.hlsl` uses the grain to vary roughness and tangent normals. Lantern highlights respond to the lights. The cool sky tint and wet patches are painted into the shader and stay fixed when the waves change.

## Water and character contact

The original Harbour map remains in Content/Study for reference. HarbourWater uses a custom subdivided mesh with Unreal’s Single Layer Water shading model. Unreal loads the Water plugin, but this scene does not use its Water Body actors or wave assets. The controls on M_HarbourTide adjust fine ripples, foam and lantern shimmer. The amber accents are stylized. The castle and ship reflections come from the scene. The boot shadows use the fixed dock camera and the sole positions in these five idle sprites. Moving the camera or changing animations will require updating the projection.

### Custom water controls

Press **R** during the custom water preview to alternate between calm and a 65 cm swell without reloading. The change lasts for this run. The BP_WaveControl actor updates the shared material parameter for the water and fish.

Open **Content → Study → MPC_HarbourTide** in Unreal. Both the custom surface and the fish read this material parameter collection.

| Parameter | Default | Effect |
| --- | --- | --- |
| Water density | 0.82 | Absorption and scattering relative to the earlier custom shader. Lower values reveal fish deeper down. |
| Long swell cm | 0 | Peak displacement of the long waves. Try 65 for rougher water. The shader limits this contribution to 70 cm in the channel and 28 cm under the dock. |
| Swell height | 0.58 | Multiplier for the four short waves. Leave this at its default when testing long swells. |
| Current speed | 0.54 | Rate of the wave animation |

The two longer waves have 8 m and 12 m wavelengths. Their amplitude increases smoothly from 3.6 to 11.2 m away from the dock centerline. The short waves can add up to another 2.9 cm at the default setting. This is a visual simulation. The boats are stationary and there is no breaking surf, flooding or buoyancy simulation.

Tools/framing.py sets the camera for both study maps. Tools/harbour_fish.py builds a 3D fish and places fifteen instances on staggered loops so just a few are visible at once. Swim.hlsl controls the path, tail flick and diving. In HarbourWater it samples the same Swell.hlsl as the surface. The fish are for visual testing and their GPU animation has no collision or gameplay behavior.

## Rebuilding

The level and materials live under /Game/Study. The project is content-only. Unreal runs Tools/build.py in its bundled Python interpreter to author the level. The animated materials run on the GPU without Python at play time. Close Unreal first and back up any manual edits to generated assets. The command below updates the water, fish, dock, gate, ships, camera and boot shadows in HarbourWater. If the level is missing, the script makes a copy of Harbour. Run ./Tools/generate.sh without arguments to regenerate the original Harbour level and its Dock_ actors. Existing copies of the level retain their own geometry.

```sh
cd ~/Developer/cartyx-rpg/Harbour
./Tools/generate.sh water
```

To rebuild the plugin water, run `./Tools/generate.sh plugin_water`. This needs Metal rendering to build the plugin’s water info meshes. It copies HarbourWater only on first creation. Later rebuilds replace the plugin actors and refresh the shared gate, dock, ships, camera, boot shadows and fish. Keep edits to the two levels in sync when comparing them.

For another installation location set UE_ROOT to the folder containing Engine. The scripts default to /Users/Shared/Epic Games/UE_5.9.

The four temporary character strips in SourceArt are eight-frame southeast idle animations from the owner's existing Glimdrath PixelLab archives (knight, paladin, mage and rogue). The sentry reuses the knight. The geometry, lighting and procedural materials are specific to this test. The concept study in ../art/concepts/greystone.png is a visual reference only.

## Measuring the Mac render paths

Run **Benchmark.command** with other previews closed. It launches Play.command twice. Both use the main display’s current backing pixels, 100% screen percentage and no dynamic resolution. The first requests hardware ray tracing on Metal SM6. The second passes `-noraytracing`. Each run waits for shaders, warms up for 120 frames, captures a still and records ten seconds of frame timings. Leave the application in front without changing settings during a run.

Saved/Agent contains the timestamped PNGs, JSON reports and logs. Tools/check_benchmark.py checks the reported back buffer, resolution settings, scene and ray tracing state before printing results. Compare frame rate and 95th percentile frame time against the target, along with GPU time. These measurements apply to this staged Mac scene. Each target device needs a separate run using its actual gameplay settings.
