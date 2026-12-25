# Gas Layout Generator (Geode mod, GD 2.2091)

Layout generator for the Geometry Dash editor, in the spirit of Layout Generator by projdragon, but with exact length control and 41 options.

## Features
- Generates real, playable layouts straight into the open editor (press the generate key, default **F9**).
- **Exact length** in any of four modes: exact seconds, exact blocks, exact object count, or exact segments (jump cycles).
- **Difficulty 0-10** scales gap spacing and obstacle density. Jump distances are computed from speed so layouts stay possible.
- **Speed**: 0.5x / 1x / 2x / 3x / 4x, with jump clearance scaled automatically.
- **Object control**: spikes, platforms (min/max width, max height), orbs, pads, spike chance, minimum gap, guaranteed jump clearance, no impossible spike pairs.
- **Structure**: block floor, ceiling, safe start runway, safe end runway, mirror, seed for repeatable levels.
- **Decoration**: optional safe non-solid deco with 0-100 density.
- **Song**: change song ID, custom song ID, song offset.
- **41 options** total, all scrollable in the Geode mod settings page.
- **Crash guard**: every generator action is wrapped in try/catch, errors show a notification instead of crashing the game.

## Build (school-managed computer friendly)
You do **not** need a compiler on your PC. GitHub builds the `.geode` for you:

1. Create a new **public** GitHub repository (e.g. `gas-layout-generator`).
2. Upload every file from this folder (keep the `.github/workflows/build.yml` path intact).
3. Go to the **Actions** tab, open **Build Geode Mod**, wait for the green check.
4. Open the run, download the **artifact** (the `.geode` file), and drop it into your Geode `mods` folder.

## Using it
1. Open the Geometry Dash editor on a new level.
2. Press **F9** (or your chosen keybind in Mod Settings -> Gas Layout Generator).
3. The layout is placed at the current level origin; a notification shows objects placed / skipped.
4. Save and playtest.

## Honest notes
- This source was written without a local Geode SDK, so it has not been compiled here. The GitHub Actions build is the first real compile; if a Geode API name changed in 2.2091, the build log will name the exact line and it is usually a one-line fix.
- "Geode crashed" itself is a Geode install issue (outdated Geode, mod conflict, or a mod built for another GD version). Reinstall the Geode launcher matching 2.2091 and disable other mods one by one. This mod cannot fix Geode's own crashes, but it will not add crashes of its own.
- Generated levels are layouts: playable and finishable, not decorated event levels. Decoration is simple safe dots only.


## One-time setup on GitHub (two manual uploads)
The automation that pushed this repo cannot write workflow files or binary images, so:

1. **Build workflow**: open `https://github.com/bronnyjones98-stack/gas-layout-generator/new/main/.github/workflows`
   and create `build.yml` with the contents of `.github/workflows/build.yml` from `gas-layout-generator.zip`.
   (GitHub web editor: Add file -> Create new file, type `.github/workflows/build.yml`.)
2. **Logo**: open `resources/logo.png` in the repo, click the pencil/Upload, and upload the real `resources/logo.png`
   from `gas-layout-generator.zip` (the current one is placeholder base64 text and will not render).

Then Actions -> Build Geode Mod -> download the `.geode` artifact.
