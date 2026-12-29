---
name: cartyx-lore-check
description: Verify Cartyx world and story claims against biozal/cartyx-lore. Use before giving any narrative recommendation, writing or changing in-world material, or reviewing continuity in Name We Carry, including NPC histories, geography, travel, factions, magic, dialogue, quest text and environmental clues. Use again to check the finished result. Skip purely technical or visual changes with no story implications.
---

# Validate a Cartyx story claim

Use [biozal/cartyx-lore](https://github.com/biozal/cartyx-lore) as the world reference. Check the sources for this task even if an earlier session, an outline or another skill sounds certain. Work read-only. Keep Kanka access, exports, sync scripts and lore edits outside the game-writing task.

## 1. Identify the source you actually have

From the game root run the bundled reader with the relevant topics. It uses Git and Python 3.9+. Resolve installed skill links to their real paths if needed.

```sh
python3 .agents/skills/cartyx-lore-check/scripts/lore_sources.py boston border --find "House Smith"
python3 .agents/skills/cartyx-lore-check/scripts/lore_sources.py valecross academy --find "Caldris"
```

- Choose any combination of `world`, `npc`, `boston`, `border`, `south`, `valecross`, `academy` or use `all`. Add `--extra relative/file.md` for further evidence. The reader prints file hashes, local change state and optional line numbers. Its exit code describes file access. **Read the actual passages in context to decide what they support.**
- The reader checks GitHub HEAD and looks for a sibling `cartyx-lore` or `~/Developer/cartyx-lore`. Set `CARTYX_LORE_DIR` or `--lore` to select another checkout. Verify the printed root. For `working` files inspect the changes with `git -C "$LORE" diff HEAD -- path/to/file.md` and read new files directly. Record their short file hashes alongside the local commit. A later draft needs evidence of a ruling before it supersedes an earlier one.
- If GitHub has a different HEAD, inspect the relevant files at that revision through GitHub or a separate temporary checkout. Compare the versions. Never discard local edits or assume that a branch name proves authority. With only GitHub, use the same checks directly on its default branch at a recorded commit.
- With empty or unreachable GitHub, identify the local-only basis and its limits. Use `--offline` when disconnected. If neither source is available, say what is missing and obtain access or the relevant text before making dependent recommendations or changes. Continue independent work.

## 2. Check every new or affected assertion

Read `AGENT.md`, the relevant entries in `dm/canon-errata.md` and the appropriate period in `dm/campaign-state.md`. Follow the [source map](references/sources.md). Search beyond the topic list for spellings, aliases, related people and contradictory accounts. Read the most recent relevant session itself when the campaign summary lags. Look up both endpoints of journeys and the route connecting them.

1. Identify when the scene occurs, the speaker, the audience, what they can know and the world facts the idea depends on. Include indirect claims in art, inventory, a sign, an optional branch or a quest objective.
2. Apply explicit dated rulings and corrections to the claims they settle. The lore repo identifies Kanka as the live campaign record. Compare its Markdown mirror, recorded events and regional files. A later event can change circumstances without changing an earlier scene. A public cover story can coexist with a private ruling. Preserve the difference.
3. Check whether each detail is **established**, **game direction**, **proposal**, or **open/conflicting**. Keep user decisions about the game distinct from tabletop facts. Mark design notes, uncertain theories, unconfirmed routes and new characters accordingly. A search miss proves nothing by itself.
4. Resolve what the evidence settles. For a remaining contradiction, give the competing sources and a compatible alternative if supported. Preserve existing story decisions. Seek a ruling only when the unresolved point affects the requested decision. Never silently canonize a divergence.

## 3. Show the check

For each recommendation, tie the factual premise to a path and heading or event, then identify what the game would add. Group related claims. Include the checked revision and any material local edits once. Keep GM-only evidence in private review notes. Use spoiler-safe references in public materials. Never paste a private campaign export into this game repo.

After drafting, review the changed lines and every affected branch against the same evidence. Recheck any new premise or changed source. Explain unresolved points and actual checks performed. Avoid claiming a live Kanka check from an export or a GitHub check from a local file.
