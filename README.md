# Cartyx - Âmes Perdues

A single-player RPG prototype built in Unreal Engine 5.9 set in the world of Cartyx - an alternative version of Earth but with magic, dragons, and more. While the in-world calendar year is **1652 AD**, the material era, cities, architecture, and street maps correspond to real-world **1840s Earth** (Southern cities embrace steampunk and crystal technology, while the Echor Empire chooses not to adopt it).

<p align="center">
  <img src="docs/title-screen.png" width="100%" alt="Cartyx — Episode 1: Âmes Perdues title screen showing a moonlit 17th-century galleon on the open sea">
</p>

## Play on a Mac

Use an Apple silicon Mac with Xcode and Unreal Engine 5.9. The launcher looks in `/Users/Shared/Epic Games/UE_5.9`. Set `UE_ROOT` to the directory containing `Engine` if Unreal is installed elsewhere.

From the repository root, run

```sh
cd Harbour
./"Play Name We Carry.command" --laptop
```

Omit `--laptop` to use the main display. The launcher builds the C++ plugin when needed and opens the chapter fullscreen with Boston Performance lighting. The chapter includes its maps and art. Node.js is only needed for the art tools.

Choose **Suggest a name → Review contract with these choices → Sign and enter** for a quick start. Use **Customize** to change your appearance, equipment, scores and skills.

| Action | Keyboard | Gamepad · Switch labels |
| --- | --- | --- |
| Walk | WASD or arrows | Left stick or D-pad |
| Run | Hold Shift while moving | Hold R or ZR while moving |
| Interact or advance dialogue | E, Space or Return | A |
| Open the map | M | X or + |
| Save and exit from the street | Esc | Open the map and choose **Save and exit** |

See the [chapter guide](Harbour/README.md#play-the-boston-opening) for the full controls, saves, weather, performance tests and [SRD 5.2.1 attribution](Harbour/README.md#credits).

## Compare the character builds

| Build | What you can review | How to launch |
| --- | --- | --- |
| Boston chapter | Nine species, 12 classes, class portraits, equipped gear, four dye controls and animated residents | Use the command above |
| Cast Study | Six additional species, mixed Boston shifts and an isolated preview save | [Prepare the study assets](art/review/README.md#prepare-the-cast-study) before launching with `-CastStudy` |
| Cast book | Compare faces, proportions, equipment and animations side by side in a browser | [Generate the Unreal comparisons and start the server](art/review/README.md#review-the-unreal-renders) |

For a height check, choose **Player fit → Full figures** in the cast book. For Catfolk, choose **Player fit → Catfolk outfits → Neck close-up** and switch between class portraits and equipped gear.

## Working in this repository

- [Worktree rules](AGENTS.md#required-git-worktrees) cover concurrent changes, builds and review servers. Each agent works in a dedicated linked worktree.
- [Character art guide](docs/character-art.md) covers the approved visual style, jaw and collar placement, clothing and motion.
- [Unreal build and test guide](Harbour/README.md#building-and-testing) covers chapter checks, save tests and screenshots.
- [Story notes](docs/south-of-the-ohio.md) contain spoilers. Follow the [lore checks](AGENTS.md#story-and-lore) before changing story details.
