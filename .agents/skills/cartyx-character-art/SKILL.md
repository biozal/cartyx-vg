---
name: cartyx-character-art
description: Create, generate, revise, integrate or review character art for Cartyx - Name We Carry. Use for player or NPC sprites, named cast, civilian or crew outfits, class and equipment sheets, faces, neck fit, body builds, dyes, motion poses, character creator visuals and Unreal Long Wharf comparisons. Applies when writing art prompts or changing character rendering in this project.
---

# Cartyx character art

## Start with the approved lineup

Work from the repository containing `Harbour/CartyxHarbour.uproject`. Read [the illustrated character guide](../../../docs/character-art.md) at `docs/character-art.md`. Resolve this skill's real path first if installed through a symlink.

Open at least one assembled player and one assembled resident from `docs/character-art/`. Use them as visual inputs when generating art. Compare [druid](../../../docs/character-art/druid.png) with [print seller](../../../docs/character-art/print-seller.png) or [ranger](../../../docs/character-art/ranger.png) with [cooper](../../../docs/character-art/cooper.png). Inspect the [mustached cooper](../../../docs/character-art/cooper-mustache.png) for the nape and collar. If these files are unavailable, locate the project checkout before making visual judgments.

Match the high-resolution, hand-painted pixel miniatures at double detail. Use grounded anatomy, individual faces, small expressive eyes, crisp contours, tactile materials and warm upper-left light. Keep the face, clothing and surrounding cast at the same level of finish. Use older chapter sheets for movement, story identity and framing only.

For the playable chapter, start with the [animated cast instructions](../../../art/review/README.md#animated-boston-cast) and [cast book](../../../art/review/harbor.html). Check each new beard against the actual upper lip, visible ear, far cheek and chin in `art/review/beard-fit.mjs`. A beard that faces the camera on a turned head needs a fresh fit. Recheck the near side, foreshortening, lip contact and plait direction at both portrait and gameplay scale.

Check [short facial hair](http://127.0.0.1:4383/harbor?styles=short#beards) separately. Designer stubble follows the portrait's own jawline. Pyramid uses the clear space below the nose, upper lip and mouth corners in [short-beards.mjs](../../../art/review/short-beards.mjs). Preserve the mouth, tusks, underlying skin shading and head silhouette. Keep the retired Toothbrush slot out of selection and randomization. Preserve the atlas numbering of the remaining styles. See the [review instructions](../../../art/review/README.md#anchor-review).

## Choose the asset

For the Cast Study, [prepare local assets](../../../art/review/README.md#prepare-the-cast-study) in the task worktree. Rebuild after changing revisions. The study installer takes `--study` and the Unreal launcher takes `-CastStudy`. [Render the comparisons](../../../art/review/README.md#review-the-unreal-renders) before inspecting Player fit. Compare Gnome, Human and Dragonborn on one floor line at default height. Check the Catfolk neck from the selected jaw fur into both collar edges, including the back of the steel and leather outfits. Inspect both coat collections during travel and ensure a change of garment leaves the skull in place.

Check the [wardrobe review](../../../art/review/README.md#wardrobe-review). Keep the four dye slots independent across portrait, equipment and travel views. Test each piece alone and compare with the combined colors. Verify that the Catfolk coat, paws and tail survive changing classes. Every new Robot chassis or Turtlefolk shell needs its own body drawings, with both forward and rear poses registered to the same floor. Keep the choice independent of the face set.

Goblin candidates have broad, short faces, long knobbly noses, heavy brows, uneven teeth and a threatening expression. Vary the jaw, nose, warts and scars on both face sets. Check the player anchors and separately check the open-mouth, profile and downward views in the NPC library. Preserve current save IDs when changing the art.

Robots wear no clothes. Build the whole body as a machine, including the neck joint, hands and feet. Keep the crystal power source inside the housing. Use a brass grille or solid enamel panel on the chest. Keep the same mechanical design during work, travel, speaking and listening. Use the `robot-panel-*` sheets for body references.

Read [species proportions and materials](../../../docs/character-art.md#species-proportions-and-materials) before choosing a body. Draw dwarves short, fat and broad across the chest, waist and hips, with thick limbs and short legs. This applies to both women and men in every pose. A shrunken human or a stretched sprite fails the silhouette check. Use the dedicated dwarf wardrobe in the cast study.

Compare front and rear views in the [Hair tab](http://127.0.0.1:4383/harbor?species=goblin#hair). Anchor the rear at the nape, letting ponytails and plaits hang past the attachment point. Give each Goblin its own rear haircut. Keep House cats and Wild cats separate and match the ears, markings and dye in both views.

If a design adds or changes a story fact, follow the [story skill](../cartyx-story/SKILL.md) and [lore check](../cartyx-lore-check/SKILL.md) first. Examples include a faction badge, rank, family relationship, public display of magic or the name of a business.

Build Catfolk, Crowfolk and Turtlefolk from species-specific bodies. Keep the cat's lean silhouette and tail, the crow's scaled hands and bare talons, and the turtle's forward neck, massive shell, belly plates and minimal accessories visible across motion sets. Check these details in the NPC library and the creator. The game's working names are Catfolk, Goblin, Crowfolk, Turtlefolk, Lionfolk and Robot. Keep their casting examples outside the ordinary Boston shifts.

- **Players and equipment** — Follow `art/review/fit-<class>.prompt.txt` and its matching atlas. Tailor eight cuts in a 4 × 2 grid. Keep heads, necks and equipped weapons off the garment sheet. Pair compatible portraits, scale uniformly at the jaw and preserve independent upper, pants, cloak and belt dyes.
- **Residents and crew** — Give each person a job, destination, action and distinctive face. Choose civilian or maritime workwear. Keep their face, skin, clothing and dyes stable across poses. Separate work props when the action changes. See `art/review/trades-v1.prompt.txt` and `art/review/townspeople-v1.prompt.txt`.
- **Named cast and new species** — Preserve identity cues and design their own silhouettes. Keep the guide's black cloak and the individual designs of Sandra and Joey. Establish age- and species-specific landmarks before adapting adult fits.
- **Companion conversations** — Use the [approved conversation references](../../../art/review/README.md#companion-conversations) for Adam Paquette, Sandra and Joey. Preserve each companion's distinct gestures, register the boots and keep the head and collar together. Hold gestures across syllables. Check the listening reaction and the player's eye line at both adult and child height.
- **Motion** — Match a reviewed standing pose. Register every planted foot, check the jaw on each view and draw separate walk, run and task poses. Check a complete loop at play speed.

## Review the result

For player necks, follow the [shared anchor workflow](../../../art/review/README.md#anchor-review). Export the measured jaw, nape, throat, skull pivot and hair landmarks with `node export-anchors.mjs` from `art/review`. Rebuild the plugin before testing and check in the generated `PartnerAnchors.inl` with the source. Mask any painted neck below the jaw and place the hair lining behind the neck. Run the Unreal check with `-CastStudy` for the full installed study, then compare pixels with `UNREAL_HEAD_FIT=1 ANCHOR_CAST=1 node --test *.test.mjs`. Check the [Ranger ponytail](http://127.0.0.1:4383/harbor?view=ranger#fit) in portrait, gear, walk and run poses.

For Boston player faces, use the [Unreal fit check](../../../Harbour/README.md#boston-character-art) and the **Player fit** tab in the cast book. Run `Tools/test_chapter.sh -RenderOffscreen -LookResume -HeadFit` from `Harbour` in your linked worktree to refresh the sheets. Check a narrow and a broad jaw on all four builds with hair hidden, then with hair. Preserve the face aspect ratio, keep accessories on the same pivot, and check that the neck follows the jaw color and shadow during motion. The raw Faces tab omits the body and cannot verify a join.

Check the jaw and collar separately. Let the jaw control the upper neck and the garment control the base. Trace the near lip, lowest point and far lip of each new garment in `FNeckline` in `PartnerTailor.cpp`. Enlarge human male Profiles III, IV and V on Slim in **Player fit**. Both ivory lapels of the Monk robe should remain visible, with no shelf of skin past the front or back. Check that Profile III still has a fuller neck than IV and V. Repeat in travel gear during a side step and from the back.

For modular NPCs, use the [cast book neck fitting procedure](../../../art/review/README.md#animated-boston-cast) and [neck rig](../../../art/review/neck-rig.mjs). Measure the peg on each body pose and the anatomical attachment point on each head angle. Keep the joint fixed while changing direction, mouth or hairstyle. Check narrow and broad heads, the front-facing canvas worker and both mirrored views in [Neck close-up](http://127.0.0.1:4383/harbor?view=neck#talk). Pixel overlap alone cannot establish that a join looks natural.

Sample one [skin palette](../../../art/review/skin-palette.mjs) per identity from the resting face. Continue it across exposed skin and preserve the painted chin shadow. Blend away the throat edge only over fully covered pixels in every pose. Check that cloth and hair stay outside the skin mask.

1. Keep new candidates and their prompts alongside the existing sources. Record reference roles, layout, landmarks, dye regions and the intended action. Preserve the approved examples while testing.
2. Follow [the review workflow](../../../docs/character-art.md#review-and-handoff). Check the actual new asset on the web page next to a player and a resident. Look for oversized heads, collar gaps, dye spill and duplicated faces. Test relevant builds, angles and palettes.
3. Use the separate Unreal dock preview for lighting, scale and foot contact. Verify the exporter includes the candidate. The stock comparison contains just the druid, ranger, print seller and cooper. Keep the animated chapter intact during review.
4. Report which images, views, tests and poses were checked, which remain untested and where to review them. Get the user's visual approval before replacing gameplay art. Keep that approval scoped to what was shown. Only refresh the documented references when the user approves a new baseline.
