# Class art review

Use the [Long Wharf character guide](../../docs/character-art.md) for approved player and NPC examples, sheet layouts, fit and dyes. The [character art skill](../../.agents/skills/cartyx-character-art/SKILL.md) gives agents the creation and review workflow.

Open [Review Class Art.command](Review%20Class%20Art.command) in Finder. The launcher starts a local Node server and opens [the review](http://127.0.0.1:4381/). On first use it installs the PNG decoder from the lockfile using npm. The server listens only on the Mac’s loopback address.

## Animated Boston cast

The [cast book](http://127.0.0.1:4383/harbor) shows the animated cast and character creator. The [fitting room](#fitting-room) on port 4381 is a separate view of the earlier clothing studies. The examples below use port 4383 for the cast book. If another worktree is using it, set `REVIEW_PORT` to an unused port and change the links to match.

### Prepare the Cast Study

Use a linked worktree with Node.js and npm. From the repository root, run

```sh
cd art/review
npm ci --ignore-scripts --no-audit --no-fund
npm run study
```

`npm run study` builds both comparison sets, generates the mixed shifts, six additional species and short beards, then runs `node install-harbor.mjs --study`. After editing sources or switching revisions, repeat `npm run study`. Each worktree has its own generated files.

| Files | Purpose |
| --- | --- |
| [harbor](harbor/) and [harbor-v2](harbor-v2/) | Source sheets for building the test fixtures, cast and additional species. Keep working prompts local. |
| `harbor-v2/preview/` and `harbor-data.js` | Generated browser images, comparison data and test fixtures. Rebuild them with `npm run build:review`, or run `npm test` to rebuild and check them. |
| `Harbour/Saved/Agent/CastStudy/` | Generated species, mixed shifts and separate preview saves. Keep `--study` on the installer to write here. |
| `Harbour/Plugins/CartyxPartner/Resources/Quay/` | Shared player layers and the installed Boston chapter. Unreal packages everything under Resources. Only [install approved artwork](#current-unreal-chapter) here. |

To play the preview from `art/review`, run

```sh
(cd ../../Harbour && ./"Play Name We Carry.command" --laptop -CastStudy)
```

The [chapter guide](../../Harbour/README.md#boston-character-art) explains which choices are available in each build and where the saves live.

### Review the Unreal renders

After preparing the study, run the following from `art/review`. Close the interactive preview before running the Unreal test in the same worktree.

```sh
node anchor-review.mjs
(cd ../../Harbour && Tools/test_chapter.sh -RenderOffscreen -LookResume -HeadFit -CastStudy)
UNREAL_HEAD_FIT=1 ANCHOR_CAST=1 node --test *.test.mjs
REVIEW_PORT=4383 node server.mjs
```

`anchor-review.mjs` draws the web reference. Unreal writes the actual portraits and gear views to `Harbour/Saved/Agent/HeadFit-*.png`. The study checks 19,200 portraits, 161,280 travel poses, 1,408 exposed-skin portraits and 480 short facial hair renders. The standard and study runs share the same image paths. If **Player fit** is blank or the extra species are missing, repeat the commands with `-CastStudy` and reload the page. If the server is already running from this worktree, skip the last command.

For a browser-only check, run `ANCHOR_CAST=1 node --test *.test.mjs` after preparing the study and start the same server. [Sailors](http://127.0.0.1:4383/harbor#ship), [Town](http://127.0.0.1:4383/harbor#town) and [Conversation](http://127.0.0.1:4383/harbor#talk) work without Unreal. The browser omits scene lighting. The [earlier cast](http://127.0.0.1:4383/harbor?review=0) is available for comparison.

### Species review

The cast book opens on the mixed cast. Use [Town](http://127.0.0.1:4383/harbor?view=anchors#town) or [Sailors](http://127.0.0.1:4383/harbor?view=anchors#ship) and filter by species. Choose **Current** in Fit to see the previous lineup. Each shift has 24 humans, three gnomes and three dwarves. This is a casting decision for these roles. It does not establish the population of Boston.

The [NPC library](http://127.0.0.1:4383/harbor?view=anchors#library) keeps Catfolk, Goblins, Crowfolk, Turtlefolk, Lionfolk and Robots outside the regular Boston roster. The [face gallery](http://127.0.0.1:4383/harbor?species=catfolk&figure=1#faces) includes both House cats and Wild cats. Pick a coat color, then compare both body selections, back views and full figures. The [Robot study](http://127.0.0.1:4383/harbor?species=robot&figure=1#faces) uses a complete mechanical body. Check [species proportions](../../docs/character-art.md#species-proportions-and-materials) before adding outfits.

The [Hair tab](http://127.0.0.1:4383/harbor?species=goblin#hair) pairs three-quarter and rear views for the six species. The Goblins have 30 painted hairstyles tied to their portraits. Check the low ties, plait and bald crown against the matching faces. Catfolk use 15 rear patterns for house cats and another 15 for wild cats, shared between bodies. Try a dye and check the ear tips and nape. Crowfolk, Lionfolk, Turtlefolk and Robots share one rear per group of three portraits on each body. The view shows the painted features available in the study. Independent human hairstyles remain on the original hair-compatible species.

Use `robot-panel-motion.png` and `robot-panel-talk.png` for the [Robot bodies](http://127.0.0.1:4383/harbor?species=robot#library). Check that the grille or enamel panel stays in place as the pincers cross it.

The six species are visual previews. Species abilities are undecided. Gear choices affect character data for all six. Catfolk wear the class garment for portraits and their equipped armor or custom outfit for travel. Their paws, tail and hocks come from the underlying coat sheet. The neck takes its fur from the selected jaw or nape and follows the garment opening. Crowfolk keep a feathered travel outfit. Turtlefolk and Robots use separate body designs instead of removable clothing. The species bodies share a stride cycle between walk and run previews.

### Wardrobe review

Use **Player fit** after [rendering the study in Unreal](#review-the-unreal-renders). The gallery presents still frames. Verify the transitions in the playable chapter.

- [Catfolk outfits](http://127.0.0.1:4383/harbor?view=catgear#fit) compares 12 class portraits and three starting outfits. Switch between House and Wild, then inspect the neck, moving hem, tail and bare paws.
- [Neck close-up](http://127.0.0.1:4383/harbor?view=catgear&closeup=1&gear=1#fit) shows the same Unreal renders at the collar. Check both sides of each join, especially the steel and leather rear views. An opaque shadow can look like an empty shirt even when the head overlaps the sprite. Verify that the fur extends inside the opening and follows coat changes. Keep the head stationary when changing equipment in the same pose.
- [Body designs](http://127.0.0.1:4383/harbor?view=designs#fit) shows four Robot chassis and four Turtlefolk shells. Each design works with either face set. The original two drawings occupy rows 0 and 1 in the saved selection. The two newer drawings come from the corresponding `*-designs.png` sheet. Each pair of source rows holds four forward poses and four rear poses. The standing pose supplies the portrait. Keep the neck stud or forward shell opening anchored in every frame.
- [Armor dyes](http://127.0.0.1:4383/harbor?view=dyes#fit) shows the original appearance, one change at a time and all four changes together. The class exporter uses [regions.mjs](regions.mjs) and the same coordinates as the original fitted art to write the four material IDs to `dyes-*.png`. The skin mask takes precedence. Run `UNREAL_HEAD_FIT=1 ANCHOR_CAST=1 node --test wardrobe.test.mjs` to compare rendered layers, silhouettes and equipment in motion.
- [Goblin faces](http://127.0.0.1:4383/harbor?species=goblin#fit) use `creator-goblin-fierce.png` with the existing hair and face IDs. Compare with [the two NPCs](http://127.0.0.1:4383/harbor?species=goblin&motion=talking#library) using the separate six-view `cast-goblins.png` sheet. Their jaw pivots belong to the visitor turn table. Player jaw measurements belong in [portrait-anchors.mjs](portrait-anchors.mjs).

Use the stable shift and slot assignments in [cast-species.js](cast-species.js). Dwarf bodies have dedicated working, walking, gesture, frontal and guard drawings. Place the handoff to stationary feet below **every** hand pose. The dwarf cut is at row 201 of the 240-pixel conversation frame. The shell and machine frames use row 205. Check the [canvas worker](http://127.0.0.1:4383/harbor?view=anchors#talk) with Next frame. Both low hands must disappear when both arms rise. A Turtlefolk head turns on the neck opening at (126, 113) in this frame, ahead of the shell.

### Anchor review

Open [Full figures](http://127.0.0.1:4383/harbor?view=scale#fit) after running the Unreal fit check with `-CastStudy`. Compare Gnome, Human, Dragonborn, four Dwarf cuts and both Catfolk collections on the same floor line. Change Body and Pose to check the portrait, gear, walk, run and rear view. These are single frames from Unreal. The head crops in Face fit center on each collar and cannot show stature.

At 100% player height, the catalog scales the whole sprite around its feet. Gnomes match Boston residents at 0.72. Dragonborn use 1.20 to allow for the lower head position. Keep these defaults in `Harbour/Tools/partner_catalog.py` when regenerating `Catalog.json`. In `Harbour`, run `Tools/test_chapter.sh -RenderOffscreen -CastStudy -StudySpecies=gnome` to capture the character creator and three dock poses in `Saved/Agent`. Substitute `human`, `dragonborn` or `catfolk` for direct comparisons.

The Dwarf player uses the Heavy garment as the base for all four cuts. `FDwarfPattern` registers the collar, belt, hips, ankles and soles separately, leaving the face and neckline intact. Keep the build in `DwarfBuild` so switching species preserves the other body selection. Changes at the shoulder also belong in [the web comparison](anchor-review.mjs). Adjust individual Dragonborn profiles in [portrait-anchors.mjs](portrait-anchors.mjs) and rerun `node export-anchors.mjs` before compiling.

In the [short facial hair comparison](http://127.0.0.1:4383/harbor?styles=short#beards), switch faces and compare the bare jaw, Designer stubble and Pyramid. **Show first fit** restores the former jaw overlays for both styles. Use [short-beards.mjs](short-beards.mjs) to measure the gap below the nose and the corners of the mouth. The rear edge of the stubble follows the ear and jaw in [portrait-anchors.mjs](portrait-anchors.mjs). Pyramid uses separate near and far spans. Check the Orc tusks and smiling faces before approving changes.

After the portrait sheets exist, run `node build-harbor.mjs --anchors trims` to rebuild just these two styles in the browser and Unreal study. The two columns start at head coordinates (70, 88) and share a local pivot of (58, 70). Each row corresponds to one of 15 faces. In Unreal, blend the dyed bristles with the underlying skin and preserve the packed normal in the alpha channel. The `-CastStudy` fit check compares all 240 combinations with their bare faces at two scales.

**Player fit** — Open [the comparison](http://127.0.0.1:4383/harbor?view=anchors#fit). The left side uses [Unreal fit sheets](../../Harbour/README.md#boston-character-art). The right side uses the web renderer for the nine original species, both bodies, all 15 faces and all four builds on the Monk outfit. The two renderers share [skull and garment landmarks](portrait-anchors.mjs). The [female Ranger](http://127.0.0.1:4383/harbor?view=ranger#fit) shows the actual Unreal ponytail portrait, travel coat, walk and mirrored run on Average. Pick a single face to see all four views. Check under the ear and along the jaw, especially Profiles I and III–VI.

After changing the head or hair landmarks, run the following from `art/review` in the linked worktree. Keep the generated `PartnerAnchors.inl` with its source change. The study command requires the isolated species assets described above.

```sh
node export-anchors.mjs
npm run study
node anchor-review.mjs
(cd ../../Harbour && Tools/build_partner.sh && Tools/test_chapter.sh -RenderOffscreen -LookResume -HeadFit -CastStudy)
UNREAL_HEAD_FIT=1 ANCHOR_CAST=1 node --test *.test.mjs
```

The Unreal test draws all species in the study, including the original nine. The optional pixel comparison reads the saved Unreal output and renders the web reference from source. It checks the visible jaw, throat and lapels at both hair settings and the default Ranger at the upper lapel. A disconnected jaw can pass an overlap check. Inspect the enlarged silhouette and walk cycle as well.

Choose **Anchors → Visible** and enlarge a portrait. In [portrait-anchors.mjs](portrait-anchors.mjs), record each head once in its 256-pixel source tile. Mark the skull pivot (white), the nape behind the ear, the throat under the jaw and the visible ear-to-chin contour (turquoise). The contour masks painted neck remnants. Register the skull pivot to the pose socket. Record both lapels and the V (gold) relative to the garment marker. A single neck connects those points, with the back hair behind it. Each build uses one uniform scale for the head and hair. Full necks use a wider opening at the lapels.

Review Slim III, IV and V side by side, with short hair and bare. Select a face to compare builds. Check the silhouette, jaw shadow and both lapels. Run `node --test anchor-review.test.mjs` to catch displaced pivots and steps under the ear. For new poses, use the same named [socket per animation frame](https://dev.epicgames.com/documentation/en-us/unreal-engine/paper-2d-sprite-sockets-in-unreal-engine) and [directional offsets and cutouts](https://github.com/LiberatedPixelCup/Universal-LPC-Spritesheet-Character-Generator/blob/master/tools/README.md). Check each new angle in motion before adopting it.

**Gnome hair** — [Player fit](http://127.0.0.1:4383/harbor?view=anchors&species=gnome#fit) and the revised [Hair gallery](http://127.0.0.1:4383/harbor?species=gnome#hair) share [gnome-hair.js](gnome-hair.js). Register the near temple, far hairline and ear rim in each original head tile. Keep the side locks behind the pointed ears and eyewear. Check the bun above the skull, then inspect the fringe over both eyes. In **Back**, use the hair-only layer on the gnome skull. The complete rear cut already contains human ears. Run `node anchor-review.mjs gnome` after landmark changes and refresh the browser.

**Residents and sailors** — Open [Sailors](http://127.0.0.1:4383/harbor?view=anchors#ship), [Town](http://127.0.0.1:4383/harbor?view=anchors#town) or [Conversation](http://127.0.0.1:4383/harbor?view=anchors&closeup=1#talk). Pause, select **Next frame** and switch **Fit** between **Current** and **Anchor study** to compare a held pose. **Anchors → Visible** shows the pivot in white and the neck edges in gold. The generator writes separate local study sheets under `harbor-v2/preview`. The usual install script leaves these sheets out of the game.

Record horizontal and vertical head landmarks together in `napes` and `napeRows` in [neck-rig.mjs](neck-rig.mjs). Verify the widest collar on each view, then keep that pivot fixed through the movement. Record the front-facing group offsets in `frontalRows`. Horizon turns and the porter's front and rear views use their own drawing coordinates. Adam, Sandra and Joey have complete painted frames with the heads already attached. Preserve those frames and their original stance registration.

**Head fit**. Open [Neck close-up](http://127.0.0.1:4383/harbor?view=neck#talk). Check the canvas worker turning to both partners, the baker at the market, and the innkeeper. Step through a reply with Next frame. Look for any slip along the collar, a second neck under the ear or a change in head width when the mouth opens. Compare Talking and Listening on both Sailors and Town. Review work separately with each tool in hand.

1. Use a single exposed neck on the body. Keep the upper three rows clear. Measure the collar position and width on each pose with [neck-rig.mjs](neck-rig.mjs). Mark a neck obscured by a prop explicitly in `raisedTools`. Keep the feet planted during gestures.
2. Mark the axis below the skull between the ears for each drawing in `napes` on its 64 px tile. Check the closed mouth, speaking, frontal, nod and profile views independently. A hat, plait, beard or fuller jaw can change the outer bounds. A costume change should preserve the face proportions. Keep the peg inside the jaw by at least three pixels across its width.
3. Mirror each head at the socket. Register gestures in [build-harbor.mjs](build-harbor.mjs) before drawing. To move a head, choose another registered drawing or move the torso and attachment together. Use the front-facing torso for the middle participant. Check the color and shadow under the jaw at full size as well as the overlap tests.
4. Use [one skin palette](skin-palette.mjs) from the closed-mouth cheek for the neck, chest and hands throughout the shift. Keep the painted shadow below the chin. Blend only the lower edge of the exposed throat, only where every pose and its mirror have a fully opaque body underneath. Preserve beard tips and the jaw silhouette.
5. The importer follows [Unreal's per-frame sprite socket approach](https://dev.epicgames.com/documentation/en-us/unreal-engine/paper-2d-sprite-sockets-in-unreal-engine) and [Spine's use of skin-specific constraints](https://esotericsoftware.com/spine-skins). It requires neither tool at build time.

### Companion conversations

The approved one-on-one animation references are [Adam Paquette](http://127.0.0.1:4383/harbor?with=guide#talk), [Sandra](http://127.0.0.1:4383/harbor?with=sandra#talk) and [Joey](http://127.0.0.1:4383/harbor?with=joey#talk). Choose **Group** to switch partners, **Next speaker** to jump to a reply and **Neck close-up** to check expressions. Compare all three companions [speaking](http://127.0.0.1:4383/harbor?motion=talking#party) or [listening](http://127.0.0.1:4383/harbor?motion=listening#party) using either relative or equal heights. The Ranger represents the player for review. These previews leave Unreal and the story dialogue unchanged.

- The full scene and the Companions tab use the Boston scales from `PartnerStreet.cpp`. Adam is 1.06, Sandra 0.77 and Joey 0.65 relative to the sample player. Choose **Equal height** on the Companions tab to compare drawings at the same size. The Ranger has a separate lowered gaze for the children. Check both ends of a turn.
- Use the [source sheets](harbor-v2/) named `dialogue-*`. Each sheet holds 16 full figures in four rows. Keep the whole chin, collar and shoulders in each pose. Register the boots before measuring lip positions in `compileDialogue`. The seven additional mouth poses let held gestures continue through several syllables.
- Match Adam's restrained glove movements, Sandra's satchel grip and pointing gesture, and Joey's two-handed explanation. [Conversation timing](conversation.js) gives each participant four speaking gestures and four silent reactions. Rebuild just these sheets with `node build-harbor.mjs --review dialogue`.

### Sailor equipment

Open [Ready](http://127.0.0.1:4383/harbor?motion=ready#ship) and pause to compare Unarmed, Cutlass and Dagger on the same pose. Keep weapons separate from the nine costumes. Register the grip under the fingers for each pose in [sailor-gear.js](sailor-gear.js) and check both shifts. Rebuild with `node build-harbor.mjs --review guard`. This is an equipment art check only.

### Town and crew

**Group behavior**. [Conversation](http://127.0.0.1:4383/harbor#talk) uses six trios and three patterns of replies. In [conversation.js](conversation.js), the speaker includes both partners and looks to the next speaker at the end of a turn. The third participant can follow that gaze before the next reply. The two listeners react at different times. This staging draws on [Auer's work on three-party gaze](https://www.benjamins.com/catalog/ais.10.09aue) and [a study of timing in unstructured conversation](https://journals.plos.org/plosone/article?id=10.1371%2Fjournal.pone.0309831). The timing, roles and poses are artistic choices. They add no story dialogue.

### Current Unreal chapter

**Faces and facial hair** — The Boston creator offers 15 faces per species and body. The six additional profiles appear first in the menu and occupy slots 9–14 in the atlas. The creator offers 35 [chart styles](https://commons.wikimedia.org/wiki/File:Facial_hairstyles.svg), four more styles and a clean-shaven option. The source atlas keeps the retired Toothbrush slot so later styles retain their original positions. The creator omits it from menus and randomization. Characters saved with that style load clean-shaven. Dwarves have another eight designs. The game remaps old Clasped waterfall and Kings chain saves to Swept point and Short twists. Each male face that supports facial hair has its own fitted jaw. See [beard-fit.mjs](beard-fit.mjs) and [portrait-review.mjs](portrait-review.mjs).

**Residents** — [harbor-cast.mjs](harbor-cast.mjs) assigns roles to the existing route indices. Two shifts share 30 positions, with four people aboard, five sailors ashore and 21 townspeople. There are 18 sailor faces, nine sailor outfits, 40 town faces and 40 town outfits. Two town looks recur across shifts with different tints. The name on the save chooses a stable shift. Pass `-HarborShift=0` or `-HarborShift=1` to force it for inspection. Dress colors are baked per assignment using natural fabric or one of five tints. Tune the pigments in [build-harbor.mjs](build-harbor.mjs). Check hands against sleeves on every frame after changing skin tones.

**Rebuild** — Keep the source sheets in [harbor/](harbor/) and [harbor-v2/](harbor-v2/). Review candidates on the page before promotion. Once approved, [install-harbor.mjs](install-harbor.mjs) packs the reviewed PNGs into [the game atlases](../../Harbour/Plugins/CartyxPartner/Resources/Quay/Boston/) and generates `PartnerMotion.inl` from the browser timing and equipment data. Check in both outputs with the source changes. The installer also copies the 16 shared player layers directly under `Quay/`. Leave the older comparison sheets in the ignored preview folder. The game needs no running review server.

```sh
cd art/review
test -d node_modules/pngjs || npm ci --ignore-scripts --no-audit --no-fund
npm run build:review
node install-harbor.mjs
node --test *.test.mjs
cd ../../Harbour
Tools/test_chapter.sh -RenderOffscreen -HarborShift=0
Tools/test_chapter.sh -RenderOffscreen -HarborShift=1
Tools/test_chapter.sh -RenderOffscreen -LookResume
```

- **Mandatory improved animation standard** — Every new character, companion, NPC, monster, or creature added to the game must follow the improved HD-2D animation standard in [docs/character-art.md](../../docs/character-art.md#motion-and-daily-life): true 8-frame hand-painted locomotion cycles, true 4-direction facing (straight-ahead South toward the camera, Left/Right profiles, full rear North), grounded vertical bounce with 1-frame head follow-through and trailing hair/cape/tail motion (no face rotation), and fluent sitting animations where applicable.
- **Residents** use four columns of 272 px cells. The first five rows hold idle, walking, eight job poses and a second set of resting gestures. The porter keeps six cargo rows. Each resident has 12 speaking and listening combinations, optional frontal views, sailor equipment rows, plus dedicated 8-frame walk and run gait tracks processed with grounded HD-2D follow-through in [motion-fx.mjs](motion-fx.mjs). Use the generated layout for offsets. The sole is at y = 228. Use explicit neck landmarks when a raised prop extends above the collar.
- **Party** sheets (Adam, Joey, and Sandra) use 23 rows (92 frames): standing views, 8-frame directional walk and run cycles (even + odd breakdown rows), six conversation gesture rows, and 16 sitting/sit-down frames (`sit-guide`, `sit-sandra`, `sit-joey`). The HUD samples the same pose in a separate portrait crop with ordinary transparency. Ranger conversation sheets are review stand-ins. In gameplay the player keeps their selected appearance and turns toward the speaker. For the player, each 384 px garment cell has its collar at (192,60) and boots at y = 320, compiled into a 17-row (68-frame) world atlas combining idle (4), even walk/run (`{sex}-{0..2}`), hand-painted odd walk/run breakdowns (`mid-{sex}-{0..2}`), and 16 sitting/sit-down frames (`sit-{sex}-{0..2}`).
- **Class portraits** use the fitting room's approved `fit-*.png` cuts. [class-portraits.mjs](class-portraits.mjs) registers the eight garments for each sheet at the same collar and sole as the player's travel equipment. The creator and dialogue panel use cell 1 of the preview atlas. Choose **Gear**, **Walk**, **Run** or **Sit** to inspect the directional equipment and 8-frame/sitting animations instead.
- **Exposed skin** uses the same shaded cheek color as the neck. [garment-skin.mjs](garment-skin.mjs) traces uncovered areas on each of the eight Barbarian and Monk tiles. Zero protects cloth, wraps, fur and hardware. A value of 160 represents the cheek midtone. Class exports rebuild these maps, or run `node garment-skin.mjs` to regenerate them alone. When a new outfit exposes skin, add its traces and load its map in `FClassGarment::Load`. Check the [female](http://127.0.0.1:4383/quay/HeadFit-skin-female.png) and [male](http://127.0.0.1:4383/quay/HeadFit-skin-male.png) Unreal comparisons after the head fit test.
- **Player heads** use 256 px cells with a chin pivot at (128,158) across three dedicated view banks: straight-ahead **South** front views (`front-bare.png`, `front-hair-{sex}.png`, `front-beards.png`), 3/4 **Side/Portrait** views (`base-*.png`, `hair-{sex}.png`, fitted beards), and **North** rear views (`bare.png`, `back-{sex}.png`, `rear-{sex}.png`). Front 3/4 hair has an additional (12,20) inset. Each fitted beard uses a 160 × 168 crop beginning at (62,89) with its pivot at (66,69). Each face has six columns and eight rows in its species sheet. The browser and Unreal must sample the same cell. Preserve the original face and haircut IDs in saves.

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

Run `npm test` from this folder to generate the local fixtures and check face registration, neck continuity, distinct fits, resident silhouettes and dye behavior.
