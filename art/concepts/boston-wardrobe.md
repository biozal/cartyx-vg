# Boston animated wardrobe

This page documents the playable chapter's existing animation sheets. For new character art, use the [approved Long Wharf lineup](../../docs/character-art.md) for style and proportions. Refer to these chapter sheets for character identity, pose timing, views and registration.

The character editor assembles painted layers locally. Built-in OpenAI image generation supplied the original transparent PNGs below. Each source links to the prompt used for that sheet. No image service is called during play.

The editor uses the same [Unreal compositor](../../Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerTailor.cpp) for the large preview and the playable character. Neck markers register each outfit independently, so adding a set takes two movement sheets shared across all 20 head designs. A face and its hairstyle stay together. Human faces have four choices. Each other species has two. Classic remains available for independent hairstyles and beards.

The colors in the source art are intentional. Indigo marks hair or crests, teal marks cloth, and the magenta marks above collars never appear in play. Test new sheets with `Tools/test_chapter.sh` from Harbour. It assembles all 60 sets, checks the collar and boot lines, and writes the rendered frames under `Saved/Agent/Tailor-*.png`. Check new poses beside a Boston resident at play scale and again in the zoomed creator.

The playable chapter uses the [town](../../Harbour/Plugins/CartyxPartner/Resources/BostonNeighbors.png) and [crew](../../Harbour/Plugins/CartyxPartner/Resources/WharfCrew.png) sheets plus their work and walking poses. The [fitted residents](../review/README.md#boston-residents) have separate faces and dyeable civilian clothes for standing previews. They still need activity and movement frames for gameplay.

## Faces and hair

| Subject | Source | Generation prompt |
| --- | --- | --- |
| Human | [Faces.png](../../Harbour/Plugins/CartyxPartner/Resources/Faces.png) | [Prompt](Faces.prompt.txt) |
| Elf and dwarf | [Kin0.png](../../Harbour/Plugins/CartyxPartner/Resources/Kin0.png) | [Prompt](Kin0.prompt.txt) |
| Halfling and gnome | [Kin1.png](../../Harbour/Plugins/CartyxPartner/Resources/Kin1.png) | [Prompt](Kin1.prompt.txt) |
| Orc and goliath | [Kin2.png](../../Harbour/Plugins/CartyxPartner/Resources/Kin2.png) | [Prompt](Kin2.prompt.txt) |
| Tiefling and dragonborn | [Kin3.png](../../Harbour/Plugins/CartyxPartner/Resources/Kin3.png) | [Prompt](Kin3.prompt.txt) |

## Player outfits

| Subject | Source | Generation prompt |
| --- | --- | --- |
| Coat, standing and walking | [Kit0.png](../../Harbour/Plugins/CartyxPartner/Resources/Kit0.png) | [Prompt](Kit0.prompt.txt) |
| Coat, running | [Sprint0.png](../../Harbour/Plugins/CartyxPartner/Resources/Sprint0.png) | [Prompt](Sprint0.prompt.txt) |
| Steel, standing and walking | [Kit1.png](../../Harbour/Plugins/CartyxPartner/Resources/Kit1.png) | [Prompt](Kit1.prompt.txt) |
| Steel, running | [Sprint1.png](../../Harbour/Plugins/CartyxPartner/Resources/Sprint1.png) | [Prompt](Sprint1.prompt.txt) |
| Leather, standing and walking | [Kit2.png](../../Harbour/Plugins/CartyxPartner/Resources/Kit2.png) | [Prompt](Kit2.prompt.txt) |
| Leather, running | [Sprint2.png](../../Harbour/Plugins/CartyxPartner/Resources/Sprint2.png) | [Prompt](Sprint2.prompt.txt) |

## Sandra and Joey

| Subject | Source | Generation prompt |
| --- | --- | --- |
| Sandra, standing and walking | [Sandra.png](../../Harbour/Plugins/CartyxPartner/Resources/Sandra.png) | [Prompt](sandra.prompt.txt) |
| Sandra, running | [SandraRun.png](../../Harbour/Plugins/CartyxPartner/Resources/SandraRun.png) | [Prompt](SandraRun.prompt.txt) |
| Joey, standing and walking | [Joey.png](../../Harbour/Plugins/CartyxPartner/Resources/Joey.png) | [Prompt](joey.prompt.txt) |
| Joey, running | [JoeyRun.png](../../Harbour/Plugins/CartyxPartner/Resources/JoeyRun.png) | [Prompt](JoeyRun.prompt.txt) |

## Boston routines

| Subject | Source | Generation prompt |
| --- | --- | --- |
| Porter and crate | [Freight.png](../../Harbour/Plugins/CartyxPartner/Resources/Freight.png) | [Prompt](Freight.prompt.txt) |
| Sailors | [SailorSteps.png](../../Harbour/Plugins/CartyxPartner/Resources/SailorSteps.png) | [Prompt](SailorSteps.prompt.txt) |
| Chandler, fishmonger, sailmaker and innkeeper | [Trades0.png](../../Harbour/Plugins/CartyxPartner/Resources/Trades0.png) | [Prompt](Trades0.prompt.txt) |
| Printer, apothecary, coachman and minister | [Trades1.png](../../Harbour/Plugins/CartyxPartner/Resources/Trades1.png) | [Prompt](Trades1.prompt.txt) |
| Clerk, cooper, rope maker and watch | [Trades2.png](../../Harbour/Plugins/CartyxPartner/Resources/Trades2.png) | [Prompt](Trades2.prompt.txt) |
