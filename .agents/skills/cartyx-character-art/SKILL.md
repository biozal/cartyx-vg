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

## Choose the asset

If a design adds or changes a story fact, follow the [story skill](../cartyx-story/SKILL.md) and [lore check](../cartyx-lore-check/SKILL.md) first. Examples include a faction badge, rank, family relationship, public display of magic or the name of a business.

- **Players and equipment** — Follow `art/review/fit-<class>.prompt.txt` and its matching atlas. Tailor eight cuts in a 4 × 2 grid. Keep heads, necks and equipped weapons off the garment sheet. Pair compatible portraits, scale uniformly at the jaw and preserve independent upper, pants, cloak and belt dyes.
- **Residents and crew** — Give each person a job, destination, action and distinctive face. Choose civilian or maritime workwear. Keep their face, skin, clothing and dyes stable across poses. Separate work props when the action changes. See `art/review/trades-v1.prompt.txt` and `art/review/townspeople-v1.prompt.txt`.
- **Named cast and new species** — Preserve identity cues and design their own silhouettes. Keep the guide's black cloak and the individual designs of Sandra and Joey. Establish age- and species-specific landmarks before adapting adult fits.
- **Motion** — Match a reviewed standing pose. Register every planted foot, check the jaw on each view and draw separate walk, run and task poses. Check a complete loop at play speed.

## Review the result

1. Keep new candidates and their prompts alongside the existing sources. Record reference roles, layout, landmarks, dye regions and the intended action. Preserve the approved examples while testing.
2. Follow [the review workflow](../../../docs/character-art.md#review-and-handoff). Check the actual new asset on the web page next to a player and a resident. Look for oversized heads, collar gaps, dye spill and duplicated faces. Test relevant builds, angles and palettes.
3. Use the separate Unreal dock preview for lighting, scale and foot contact. Verify the exporter includes the candidate. The stock comparison contains just the druid, ranger, print seller and cooper. Keep the animated chapter intact during review.
4. Report which images, views, tests and poses were checked, which remain untested and where to review them. Get the user's visual approval before replacing gameplay art. Keep that approval scoped to what was shown. Only refresh the documented references when the user approves a new baseline.
