# Cartyx - Name We Carry

## Required Git worktrees

**Every agent must use a dedicated linked Git worktree and a separate branch for each task.** This applies to code, documentation, art, generated assets, tests, builds and Unreal sessions. Reserve the primary checkout for inspection and worktree administration. Several agents can be active at once.

1. Before making changes, run `git worktree list`, `git status --short --branch` and `git rev-parse --show-toplevel`. Resume a linked worktree only if it belongs to this task. The first checkout in the worktree list is the primary one.
2. Otherwise create a sibling worktree from the requested base, defaulting to local `main`. Choose a unique task name. For example, run `git worktree add -b market-paths ../cartyx-rpg-market-paths main` from the primary checkout. Never switch branches in the primary checkout or take over an occupied branch.
3. Set the working directory of every command and the target of every file edit to the task worktree. Verify the branch and project path before building, launching Unreal or committing. Use local build outputs, logs and test saves. Use separate ports for simultaneous review servers.
4. Keep other agents’ changes and running processes intact. Never reset, stash, clean, move or remove someone else's worktree or files. Resolve overlapping changes on your own branch. Stage only the files for your task.
5. Report the worktree path, branch and commit at handoff. Keep an active worktree available for follow-up. Remove only your own clean worktrees after their work is safely integrated and no process is using them.

## Story and lore

Before **any story recommendation or change**, including brainstorming in chat, use [$cartyx-story](.agents/skills/cartyx-story/SKILL.md) and follow [$cartyx-lore-check](.agents/skills/cartyx-lore-check/SKILL.md). Agents without skill discovery should open both files directly. This also covers dialogue, quest logic, NPC histories, locations, travel, magic, factions and visual details that make claims about the world.

Check the relevant passages in [biozal/cartyx-lore](https://github.com/biozal/cartyx-lore) or its local checkout. Cite the evidence and revision, distinguish game decisions and new proposals from established lore, and check the final result again. Flag conflicting or missing evidence. If no lore source is accessible, hold dependent recommendations and edits until it is available. Preserve GM-only information and keep lore access read-only during game work.

## Character artwork

Use [$cartyx-character-art](.agents/skills/cartyx-character-art/SKILL.md) for player, NPC and story character artwork, generation prompts, clothing, equipment, face fitting, dyes, sprite animation and character rendering. Agents without skill discovery should read that file directly.

Start with the [illustrated Long Wharf guide](docs/character-art.md) and its assembled player and resident examples. The approved style lives in the double-detail dock comparison. The playable Boston chapter uses the [animated cast and modular creator](art/review/README.md#animated-boston-cast). Keep new candidates in review until the user approves them for gameplay.
