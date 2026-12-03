# Auto Deco

A free Geometry Dash Geode mod that decorates **levels you already have**. Open a level in the editor, open the Deco window, choose a style, and generate a decorative pass without manually placing every detail.

## Features

- Built for **Geometry Dash 2.2091 + Geode 6.0.0**.
- Strict generation object cap, and ground decoration is placed under the lowest exposed row instead of inside the floor.

- Procedural presets: Slaughterhouse-inspired, Acheron-inspired, Bloodbath-inspired, Nine Circles, Sonic Wave, Toxic Factory, Frostbite, Neon Grid, Minimal Clean, and Chaos.
- Outlines, glow, top/ground details, hanging and side decorations, props, and background details.
- Density control and a reproducible random seed.
- **Selected Only** mode to decorate just the objects you selected.
- **Replace Last**, **Undo Last**, and **Remove All** controls for generated objects in the current editor session.
- Optional palette color triggers and a configurable editor layer.
- No AI API key, subscription, or paid service required.

## Install

This initial build targets **Geometry Dash 2.2091** and **Geode 6.0.0**.

1. Install Geode for GD 2.2091.
2. Open this repository's **Actions** tab.
3. Open the latest successful **Build Auto Deco** run.
4. Download the **Auto-Deco-Builds** artifact and extract the ZIP.
5. Put the Windows `.geode` file into `%LOCALAPPDATA%\GeometryDash\geode\mods`.
6. Start Geometry Dash and enable Auto Deco in Geode if needed.

The artifact is a build, not a promise that every platform has been tested in-game. CI compiles the mod and runs native generator tests; manual in-game testing is still needed.

## Use on an existing level

1. Make a copy of your level first. Procedural decoration can add thousands of objects.
2. Open your copied level in the editor.
3. Press the green **Deco** button, use **Editor Pause → Auto Deco**, or press **Ctrl+Shift+D**.
4. Choose a preset and adjust density / toggles.
5. Press **Decorate**. Use **Roll** for another variation.
6. Use **Undo Last** or **Remove All** to remove Auto Deco output from this editor session.

To decorate only selected blocks, enable **Selected Only** before pressing Decorate.

## Safety and limitations

- The generator is designed to add decoration, not gameplay. Generated hazards are filtered out before the action completes.
- The object cap defaults to 8,000 per pass to reduce editor slowdowns.
- Undo tracking is session-only. Close/reopen the editor and the mod cannot identify older generated objects for its Remove All button.
- If a preset uses color triggers, they may only show their intended palette during playtesting/preview.
- This version targets GD 2.2091 / Geode 6.0.0. This build is specifically for GD 2.2091 / Geode 6 and will not load on GD 2.2081 / Geode 5.

## Build

The GitHub Actions workflow runs native generator tests and builds Windows, macOS, Android 32-bit, and Android 64-bit packages. Builds are uploaded as the **Auto-Deco-Builds** artifact.

For a local build, install the Geode CLI and matching SDK, then run:

```sh
geode sdk install 6.0.0
geode sdk install-binaries
geode build
```

## Credits and licence

The procedural generator, presets, UI, and editor bridge in this project are based on the MIT-licensed [Auto Deco project by trollwithglasses](https://github.com/trollwithglasses/auto-deco). See [CREDITS.md](CREDITS.md) and [LICENSE](LICENSE). This repository carries forward the upstream MIT licence and attribution.
