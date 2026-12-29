# Class art review

Open [Review Class Art.command](Review%20Class%20Art.command) in Finder on the Mac. The launcher starts a local Node server and opens [the review](http://127.0.0.1:4381/). On first use it installs the PNG decoder from the lockfile using npm. The server binds only to the Mac’s loopback address.

Choose **All designs** for the full lineup. The first row contains the six revised outfits. The page opens with the swept male head on Corin’s frame. Switch heads and frames independently in Preview.

- **Outfit** compares the previous draft and the revised outfit. For Monk and Sorcerer, the left side shows Boston.
- **Neck fit** compares the old and new joins on identical clothes. The preview follows the jaw under each male head to exclude the neck fragment already painted there. It draws a single neck from the ear to the collar, with the width set by the frame. For the four retained outfits this view uses the existing Boston garments.
- **Boston** compares the six revised outfits with their in-game versions.
- **Classic** shows the older separate female and male sprites next to Boston’s shared clothing.

These are standing three-quarter previews with an approximation of the game palette. Animation and Unreal lighting remain outside the scope of this page.

Use **Approve** or **Revise** in Outfit or Boston view. Changes to notes and decisions are stored in `decisions.json` beside this page and excluded from Git. **Undo decision** returns a class to undecided and keeps notes. **Export review** downloads Markdown. The web app has no route to apply a design to the game.

## Source art

Built-in OpenAI image generation supplied the transparent source sheets, all outside Harbour. The web renderer combines them with the existing Boston heads. The game’s resources remain the source for current outfits and Classic sprites.

| Asset | Proposal | Prompt |
| --- | --- | --- |
| [Revised wardrobe](assets/wardrobe-v2.png) | Barbarian, Druid, Ranger, Rogue, Warlock and Wizard | [Revision prompt](wardrobe-v2.prompt.txt) |
| [Monk](assets/monk.png) | Training wraps and cloth slippers | [Monk prompt](monk.prompt.txt) |
| [First wardrobe](assets/wardrobe.png) | Sorcerer and earlier drafts of Barbarian, Druid, Rogue, Warlock and Wizard | [Wardrobe prompt](wardrobe.prompt.txt) |
| [Earlier Ranger](assets/ranger.png) | Buckskin, bow and forest cloak | [Ranger prompt](ranger.prompt.txt) |

Bard, Cleric, Fighter and Paladin remain references. Alternate drawings of three of those classes on the wardrobe sheet are unused. The current Boston game has three garment sets selected by equipment. This is why some current outfits are identical apart from cloth color.
