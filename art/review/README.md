# Class art review

Use the [Long Wharf character guide](../../docs/character-art.md) for approved player and NPC examples, sheet layouts, fit and dyes. The [character art skill](../../.agents/skills/cartyx-character-art/SKILL.md) gives agents the creation and review workflow.

Open [Review Class Art.command](Review%20Class%20Art.command) in Finder. The launcher starts a local Node server and opens [the review](http://127.0.0.1:4381/). On first use it installs the PNG decoder from the lockfile using npm. The server listens only on the Mac’s loopback address.

## Animated Boston cast

Open [harbor.html](harbor.html) directly in a browser or visit [the cast book](http://127.0.0.1:4381/harbor) with the review server running. Select a card to enlarge it. Check Working, Walking and Resting for the crew and town, then compare the guide, Sandra and Joey in Idle, Walk and Run. The browser shows the same sprite sheets as Unreal. It uses a neutral hair color and omits scene lighting. Children appear smaller in play.

**Faces and facial hair** — Select a species and body under Faces. Choose Bald and None to see a raw head. Hair shows every cut. Facial hair shows the [36 chart styles](https://commons.wikimedia.org/wiki/File:Facial_hairstyles.svg) in their original order, with four more styles and a clean-shaven option. The chart supplied the categories. The drawings are original. Dwarf beards isolates the additional eight designs. Use **Show first fit** to compare the previous beard placement without changing the head. All 72 male heads that accept facial hair have their own upper lip, near ear, far cheek and slope measurements in [beard-fit.mjs](beard-fit.mjs).

**Residents** — [harbor-cast.mjs](harbor-cast.mjs) assigns roles to the existing route indices. Two shifts share 30 positions, with four people aboard, five sailors ashore and 21 townspeople. There are 18 sailor faces, nine sailor outfits, 40 town faces and 40 town outfits. Two town looks recur across shifts with different tints. The name on the save chooses a stable shift. Pass `-HarborShift=0` or `-HarborShift=1` to force it for inspection. Dress colors are baked per assignment using natural fabric or one of five tints. Tune the pigments in [build-harbor.mjs](build-harbor.mjs). Check hands against sleeves on every frame after changing skin tones.

**Rebuild** — [harbor/](harbor/) holds the 66 original sheets and their matching generation prompts and references. Built-in OpenAI image generation produced the source drawings. The importer uses local PNGs and the existing creator catalog. Check in the regenerated [game atlases](../../Harbour/Plugins/CartyxPartner/Resources/Quay/) and `harbor-data.js` along with any changed sources.

```sh
cd art/review
test -d node_modules/pngjs || npm ci --ignore-scripts --no-audit --no-fund
node build-harbor.mjs
node --test *.test.mjs
cd ../../Harbour
Tools/test_chapter.sh -RenderOffscreen -HarborShift=0
Tools/test_chapter.sh -RenderOffscreen -HarborShift=1
```

- **Residents** use four columns of 272 px cells. Rows show the resting pose, walk cycle and job. The porter has six rows for carrying sideways, walking empty-handed, carrying toward and away from the camera, lifting or lowering, and resting. Set the sole at y = 228. Use explicit neck landmarks when a raised prop extends above the collar.
- **Party** sheets use four standing views followed by three walk and three run rows. For the player, each 384 px garment cell has its collar at (192,60) and boots at y = 320. The front and side body views share a three-quarter portrait. The rear uses separate artwork.
- **Player heads** use 256 px cells with a chin pivot at (128,158). Front hair has an additional (12,20) inset. Each fitted beard uses a 160 × 168 crop beginning at (62,89) with its pivot at (66,69). Each face has six columns and eight rows in its species sheet. The browser and Unreal must sample the same cell. Preserve the original face and haircut IDs in saves.

## Fitting room

The body artwork from commit `a0274c4` is approved. This pass reviews the faces, proportions and independent dyes. Start with the [NPC comparison](http://127.0.0.1:4381/#ranger) or [all eight Ranger builds](http://127.0.0.1:4381/?view=builds#ranger). Select a figure to inspect it. **All designs** compares the twelve classes using the selected head, body, build and colors.

- **New NPC** and **Old NPC** compare the new and original print seller or cooper beside a player on a shared ground line. Switching builds keeps the same resident as a reference.
- **[Faces](http://127.0.0.1:4381/?view=faces#ranger)** shows the previous head on the left and the revised portrait on the right, with identical clothes and dyes.
- **Neck fit** compares both joins on the same drawing. The new neck follows the underside of the jaw and tapers into the selected collar. Each body offers two matching heads. Changing bodies keeps the first or second choice within the new set.
- **Boston** compares the in-game outfit with the fitted version. **Classic** compares the original pixel sprites with Boston.
- **Outfit dye** has separate Upper, Pants, Cloak and Belt controls. Pick a part and a swatch or custom color. The circular arrow restores one part and **Reset all** clears all four. Each control names the corresponding garment, including substitutes like a waist sash, pelt or robe skirt. Monk has no cloak, so that control is disabled. The renderer assigns each pixel to at most one color using seam positions and source colors. Small details near the seams can fall into an adjacent region.

Use **Approve** or **Revise** for each class’s fit. Local notes and decisions include the head, body, build and four dyes. They live in `decisions.json`, excluded from Git. **Undo decision** returns a fit to undecided and keeps notes. **Export review** downloads Markdown.

These are standing three-quarter previews with an approximation of the game palette. They do not include walking, combat, equipment overlays or Unreal lighting. The review app has no route to apply changes to the game.

## Boston residents

Open [NPCs](http://127.0.0.1:4381/residents) from the review header. **Print sellers** and **Coopers** each show four faces. Choose **Same outfit** to see all four in the original colors, or **Vary colors** for the dock palettes. Set the dress or shirt and the apron independently using swatches or the square custom color picker. The circular arrow restores a single material. **Reset** restores one person. **Close-up** shows the faces and collar fit.

The browser remembers each person's colors locally. **Export colors** saves eight records in `boston-residents.json`. Each record has a body, face index within that body, upper color and apron color. The two colors are six-digit RGB values or `natural`. The web page never edits the game's save or artwork.

The [six additional heads](assets/townspeople-v1.png) were generated with [this prompt](townspeople-v1.prompt.txt) from the approved [trade sheet](assets/trades-v1.png). Face zero on each sheet keeps the approved portrait and body. `residents.mjs` defines the new portrait landmarks, skin adjustments, clothing masks and dock palettes. Keep a resident's face and dyes stable between poses. In a group, use distinct faces first, then vary outfits if a face must repeat.

## Long Wharf in Unreal

Open [Preview Dock.command](../../Harbour/Preview%20Dock.command) on the MacBook. It exports the female druid and male ranger to `Harbour/Saved/DockFit` and starts the Boston chapter in a separate, save-free comparison mode. A print seller and a cooper stand beside them. The four figures share a depth plane, the wharf lights and the resident sprite renderer. The new outfits are standing poses only. Normal play keeps the animated outfits.

- **F** cycles through four face pairs. **T** cycles through four palettes independently of the face. The first face pair, original clothing colors and smaller head sizes are the defaults.
- **N** swaps the print seller and cooper between the new and original designs at the current detail level. **F** or **T** returns to the new designs.
- **P** switches everyone in the dock preview, including the walking residents and deckhands, between 178 pixels (default) and 89 pixels from crown to sole. Both versions are sampled from source art.
- **H** switches all four fitted characters between the current and previous head sizes. Each pair uses the same texture sampling bounds and boot position. Legacy NPCs stay unchanged.
- **B** cycles through Average, Muscular, Heavy and Slim.
- **Z** toggles the regular game camera and a closer view. **Esc** exits.

To inspect the mustached cooper directly, run `./"Preview Dock.command" -DockFace=4 -DockZoom` from `Harbour`. Omit `-DockZoom` for gameplay distance.

To test the controls, run `./"Preview Dock.command" -PartnerTest -RenderOffscreen -unattended` from `Harbour`. Check `Saved/Agent/DockFit*.png` for the game view, close views and slim pair.

## Portrait reference

The [player portrait sheet](assets/faces-v4.png) was generated with the built-in OpenAI image tool using [this prompt](faces-v4.prompt.txt), the creator faces, Boston neighbors and approved Barbarian sheet. The original assets remain intact. The four adults measured without hats on `BostonNeighbors.png` have crown-to-chin heights of 84–88 pixels and standing heights of 346–350 pixels. Base head heights are 24.2% of total height on Slim, 24.8% on Average and 25.4% on Muscular and Heavy. The swept male portrait uses 92% of the base ratio and the narrower bearded one uses 97%. Both axes scale together at the jaw. The current fit reduces each head’s linear dimensions by 4% from that base. The mustached cooper uses a 7% reduction and a tapered neck. On Average the swept silhouette now spans about 42 pixels at double detail, down from 44.

The [two new residents](assets/trades-v1.png) use separate heads and work clothes. The [prompt](trades-v1.prompt.txt) used the assembled druid and ranger as style references and `BostonNeighbors.png` for the clothing and occupations. See `portraits.mjs` for jaw, collar and sole measurements. These two standing examples remain the approved reference. See the [cast book](harbor.html) for the animated chapter.

## Artwork

Built-in OpenAI image generation supplied ten outfit sheets. Each has a female row and a male row. The four columns are Slim, Average, Muscular and Heavy. The renderer measures each cell independently using the magenta collar marker and the soles, then draws it at a uniform aspect ratio. Female garments are 250 preview units tall and male garments are 264, with a shared baseline. Faces keep their native proportions across builds.

| Class | Fitted artwork | Prompt |
| --- | --- | --- |
| Barbarian | [Battle wraps](assets/fit-barbarian.png) | [Prompt](fit-barbarian.prompt.txt) |
| Ranger | [Travel cloak](assets/fit-ranger.png) | [Prompt](fit-ranger.prompt.txt) |
| Rogue | [Soft leather](assets/fit-rogue.png) | [Prompt](fit-rogue.prompt.txt) |
| Warlock | [Cinder robes](assets/fit-warlock.png) | [Prompt](fit-warlock.prompt.txt) |
| Bard | [Quilted leather](assets/fit-bard.png) | [Prompt](fit-bard.prompt.txt) |
| Cleric, Fighter and Paladin | [Steel armor](assets/fit-fighter.png) | [Prompt](fit-fighter.prompt.txt) |
| Druid | [Forest tunic](assets/fit-druid.png) | [Prompt](fit-druid.prompt.txt) |
| Monk | [Training wraps](assets/fit-monk.png) | [Prompt](fit-monk.prompt.txt) |
| Sorcerer | [Ember silk](assets/fit-sorcerer.png) | [Prompt](fit-sorcerer.prompt.txt) |
| Wizard | [Bound spellbook](assets/fit-wizard.png) | [Prompt](fit-wizard.prompt.txt) |

Cleric, Fighter and Paladin share the steel garment and class dye defaults from the Boston preview. The Barbarian silhouette draws on the exposed arms and wrapped clothing in [D&D Beyond’s 2024 artwork](https://www.dndbeyond.com/posts/1750-2024-barbarian-vs-2014-barbarian-whats-new). The source sheets are original Cartyx designs.

The previous [second wardrobe](assets/wardrobe-v2.png), [Monk](assets/monk.png), [first wardrobe](assets/wardrobe.png) and [early Ranger](assets/ranger.png) remain intact. The renderer reads existing Boston heads and legacy equipment from the game resources.

Run `node --test *.test.mjs` from this folder to check face registration, neck continuity, distinct fits, resident silhouettes and dye behavior.
