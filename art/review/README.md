# Class art review

Open [Review Class Art.command](Review%20Class%20Art.command) in Finder on the Mac. The launcher starts a local Node server and opens [the review](http://127.0.0.1:4381/). On first use it installs the PNG decoder from the lockfile using npm. The server binds only to the Mac’s loopback address.

Choose **All designs** for the full lineup. Select a class to compare the current Boston outfit with the proposed standing pose. Use **Neck fit** to isolate the jaw and collar on the existing garment, or **Classic** to see the older sprite. Head selection is independent of frame. The two frames change the width of the shared Boston clothes. Classic reads separate female and male bodies. The web renderer approximates the in-game palette and shows unlit three-quarter views. These are design proofs, with no animation or Unreal lighting.

Use **Approve** or **Revise** in Outfit view. Changes to notes and decisions are stored in `decisions.json` beside this page and excluded from Git. **Undo decision** returns a class to undecided and keeps notes. **Export review** downloads Markdown. The web app has no route to apply a design to the game.

## Source art

Built-in OpenAI image generation supplied three transparent source sheets, all outside Harbour. The web renderer combines them with the existing Boston heads. The game’s resources remain the source for current outfits and Classic sprites.

| Asset | Proposal | Prompt |
| --- | --- | --- |
| [Monk](assets/monk.png) | Training wraps and cloth slippers | [Monk prompt](monk.prompt.txt) |
| [Wardrobe sheet](assets/wardrobe.png) | Barbarian, Druid, Rogue, Sorcerer, Warlock and Wizard | [Wardrobe prompt](wardrobe.prompt.txt) |
| [Ranger](assets/ranger.png) | Buckskin, bow and forest cloak | [Ranger prompt](ranger.prompt.txt) |

Bard, Cleric, Fighter and Paladin remain references. Alternate drawings of three of those classes on the wardrobe sheet are unused. The current Boston game has three garment sets selected by equipment. This is why some current outfits are identical apart from cloth color.
