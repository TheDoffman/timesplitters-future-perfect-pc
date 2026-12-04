Launcher 1.8.2 finds new game and Preview builds automatically and brings the MapMaker launcher controls into the regular launcher update.

## What changed

### Find new builds while the launcher stays open
**Before:** Game update checks ran when opening the launcher, changing tracks or choosing Check for updates. A build published later could remain unnoticed until another check.
**Now:** The launcher checks every five minutes and when you return to the window after a check becomes due. It refreshes your selected Stable or Preview track and discovers newly published Preview tracks. Checks wait during gameplay and installation. A background connection failure keeps the last known result. You still choose whether to install an offered game update.

### Use the MapMaker Preview from the normal launcher
**Before:** The expanded MapMaker controls and music-aware map sharing controls were available only in the launcher bundled with the Preview ZIP.
**Now:** The regular launcher includes those controls and can import or export maps with optional custom music. The music option appears for maps using custom music, and importing music asks before keeping it permanently. Your existing maps and songs are retained.
**How to use it:** Select **Preview > MapMaker** and install the compatible game build. Open **Settings > MapMaker** for expanded limits or the Saves page for map sharing. These settings need a compatible game; updating the launcher alone does not enable experimental gameplay in Stable.

### Read console output and Home status more clearly
**Before:** Console output was difficult to scan by severity, pointer focus could replace normal control borders, and long texture-status text could overlap the game-status row.
**Now:** Console severity uses distinct colors, ordinary pointer focus retains normal borders, and Home gives game status, texture status and progress their own space. Keyboard focus cues remain available.

### Identify the running launcher version
**Before:** The Windows title bar retained an old version and local-build label even in a published launcher.
**Now:** The title bar shows the actual running launcher version, matching its package.

## How to update

Close the game, then reopen the launcher to receive its normal launcher update, or download and extract the complete package for your platform. Keep the bundled companion files with the launcher. Your game version and selected game channel remain unchanged, along with maps, saves, settings and optional textures.

## Known issues and compatibility

Windows x64, Apple Silicon Mac and Linux x64/ARM64 are supported by the launcher packages. Linux ARM64 game releases still require an available compatible build; the launcher cannot run an x64 game on ARM64. The Mac app remains ad-hoc signed, not notarized. Physical Steam Deck acceptance remains incomplete.

This updates the launcher only. The Stable game remains 0.7.2 and MapMaker remains an opt-in game Preview. Native MapMaker input and public online acceptance still have gaps; imported music playback is WAV-only on native Mac/Linux in the current game Preview. All multiplayer players need compatible game builds and original supported game data.
