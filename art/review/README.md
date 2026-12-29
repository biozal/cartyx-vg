# Class art review

Open [Review Class Art.command](Review%20Class%20Art.command) in Finder. The launcher starts a local Node server and opens [the review](http://127.0.0.1:4381/). On first use it installs the PNG decoder from the lockfile using npm. The server listens only on the Mac’s loopback address.

## Fitting room

Start with [all eight Barbarian builds](http://127.0.0.1:4381/?view=builds#barbarian). Select any figure to inspect it. **All builds** compares the eight fits of the selected outfit. **All designs** compares the twelve classes using the selected head, body, build and dye.

- **Outfit** keeps the last artwork on the left and the new cut on the right. Only the original Ranger and Rogue references show weapons. Every new garment leaves both hands and the weapon slot free.
- **Neck fit** compares both joins on the same drawing. The new neck follows the underside of the jaw and tapers into the selected collar. Body selection picks a matching head by default. Select another head to test mixed combinations.
- **Boston** compares the in-game outfit with the fitted version. **Classic** compares the original pixel sprites with Boston.
- **Outfit dye** offers seven swatches and a custom color picker. The circular arrow restores the original colors. Dye uses color ranges and brightness from the source garment, so related materials may pick up a little of the dye. The separate face layer is untouched.

Use **Approve** or **Revise** on the four new designs. Local notes and decisions include the head, body, build and dye. They live in `decisions.json`, excluded from Git. **Undo decision** returns a class to undecided and keeps notes. **Export review** downloads Markdown. The eight retained designs remain references and have no approval buttons.

These are standing three-quarter previews with an approximation of the game palette. They do not include walking, combat, equipment overlays or Unreal lighting. The review app has no route to apply changes to the game.

## Artwork

Built-in OpenAI image generation supplied ten new outfit sheets and their prompts. Each has a female row and a male row. The four columns are Slim, Average, Muscular and Heavy. The renderer measures each cell independently using the magenta collar marker and the soles, then draws it at a uniform aspect ratio. Female garments are 250 preview units tall and male garments are 264, with a shared baseline. Faces keep their native proportions across builds.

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

Run `node --test tailoring.test.mjs` from this folder to check face registration, neck continuity, distinct fits and dye behavior.
