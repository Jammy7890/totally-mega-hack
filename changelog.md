# Changelog

## v0.4.1
- Replaces the incorrect 1861-1885 tiled rock/wood textures with the one-cell Decorative Colored Grid Patterned Square overlay (ID 1820).
- Places each block overlay at the source block's exact coordinates instead of reconstructing a cell center.
- Removes random glint clutter from the block-face pass.
- Adds a regression test for exact source-coordinate alignment, including blocks whose coordinates are not on the assumed 15-unit cell-center offset.


## v0.3.3
- Replaces tiny pulsing block marks with larger surface-decoration assets on normal blocks.
- Reduces top-edge decoration density so platforms are not covered in repeated accents.
- Fixes Theme Colors off mode so generated objects no longer reference uninitialized custom channels.


## v0.3.2
- Fixes Steam installation detection by targeting the game's own `geode\mods` folder before checking AppData.
- Automatically requests administrator permission when installing into Program Files.


## v0.3.1
- Adds a one-click Windows installer for first install and in-place updates.
- Installer validates the mod ID and GD 2.2091 target, backs up the previous package, and removes duplicate copies from the active mods folder.
- Successful builds publish a stable installer download URL.


## v0.3.0
- Adds a Block Details pass that places a visible motif on every recognized full-size normal block.
- Moves generated block details and edge treatments to the top decoration layer.
- Raises top-edge decoration coverage.
- Turns Background and Theme Colors off by default, including a one-time settings migration for existing users.
- Adds tests verifying every normal block receives a detail and existing decoration entries do not remove or replace layout blocks.


## v0.2.0
- Updates compatibility to Geometry Dash 2.2091 and Geode 6.0.0.
- Fixes the ambiguous CCPoint position assignment that stopped the earlier Geode build.
- Makes the generated decoration object cap strict.
- Fixes ground decoration so it appears below the lowest exposed blocks.
- Prevents outlines from being placed into cells occupied by gameplay objects.

## v0.1.0
- Initial Jammy7890 build.
- Adds procedural decoration presets for existing editor levels.
- Adds density, seed rolling, selected-only mode, palette options, and session undo/remove.
- Adds native generator tests and Windows/macOS/Android CI builds.
- Targets Geometry Dash 2.2091 with Geode 6.0.0.

- Prioritizes per-block motifs before optional effects, and renders outlines/glow on the front decoration layer.
- Increases the default object budget to 20,000 and keeps generated block motifs on the default object color unless Theme Colors is enabled.
