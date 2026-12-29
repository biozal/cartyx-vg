# Where to verify a Cartyx claim

All paths in this file start at the root of [cartyx-lore](https://github.com/biozal/cartyx-lore). Follow links and read headings in the current checkout. This index is a starting point for research.

| Question | Open first | Cross-check |
| --- | --- | --- |
| Which account applies? | `AGENT.md`, `dm/canon-errata.md` including later corrections to earlier rulings | `dm/campaign-state.md`, `kanka-export/markdown/events/` and the relevant character, family or organization records. Compare in-world dates separately from session and revision dates. |
| Who can act in Boston? | `regions/north-east/factions/echor-empire.md` under The One Crown Network, The Ban and House Adams | `dm/regions/north-east/factions/echor-empire/house-adams.md`. Check the authority and knowledge of each individual. The Boston city file may be an empty stub. |
| Who controls a crossing? | `regions/region-map.md` under The Contested Border and the Tennessee rulings in `dm/canon-errata.md` | The same house folder's `house-brown.md` and `house-smith.md`, then `dm/regions/south/cities/corridor-states.md` and `louisville.md`. Distinguish government, legal powers, influence and covert action. |
| Does the journey work? | `dm/regions/south/states/tennessee.md` under Echor on the Border, Roads & Rivers and Rail | Under `dm/regions/south/cities/` check `nashville.md`, `chattanooga.md`, `atlanta.md` and each stop. Distinguish a road, a railway, a transfer and a direct passenger service. |
| Which name or family story can someone use? | `dm/canon-errata.md` under the 2026-10-28 Caldris ruling and any later revisions | `kanka-export/markdown/families/234393-234393.md`, linked characters, campaign events and the Echor hooks. Compare aliases, relationships, motivation, timing, public accounts and private knowledge. |
| Who can receive research? | `dm/regions/south/cities/cumming.md` under The School and Transit | `dm/regions/south/factions/arcanum-conclave.md` under Leadership, then academy rulings in the errata. Verify the officeholder for the relevant era. A proposed delivery, appointment and archive access are three independent questions. |
| Is an NPC, belief, business or landmark plausible? | `npc-guidelines.md`, `settlements.md`, `franchise-glossary.md`, `races.md`, `gods.md`, `lore.md` as applicable | Search city rosters, neighboring settlements, factions and Kanka names for collisions. Same first names alone do not establish identity. Check local relationships and occupations. Use real history for texture within the setting's constraints. |

## Practical review

Set `LORE` to the root printed by the reader. Search the working files, including newer local material. Limit the search to relevant Markdown. Avoid credentials, backups, raw exports and sync utilities.

```sh
rg -n -i -g '*.md' 'Caldris|Valecross|Miramar' "$LORE/dm" "$LORE/regions" "$LORE/kanka-export/markdown"
rg -n -i -g '*.md' 'Nashville|Chattanooga|Knoxville|rail' "$LORE/dm/regions/south/states/tennessee.md"
```

A useful review entry has four parts. Give the claim, the source revision and section, the status and the consequence for this scene. Keep the evidence with the creator-facing explanation. A character's spoken line should sound like that character.

**Example** — For a proposal that an Ohio official orders Louisville to surrender a register, check the border ruling, the city's Government & Guard section and the official's jurisdiction. Where the sources establish influence only, propose a bargain for the register. Label that bargain as a game invention. Recheck the premise if the date or location changes.
