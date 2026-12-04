Launcher 1.8.5 restores automatic launcher upgrades for older Linux installations, including Steam Deck, and groups chat bindings under Communications.

## What changed

### Update older Steam Deck and Linux launchers
**Before:** Older Linux launchers could download a newer launcher update but reject it because the bundled Steam Deck guide used a location they did not recognize. Retrying the same package did not resolve the error.
**Now:** The Linux packages place the guide where older launchers already accept support documents, allowing the update to install. Existing newer installations retain their verification and repair support. Your installed game, saves and settings are preserved.
**How to use it:** Connect to the internet and reopen the launcher or choose Try again in its update window. If an older failed download is still offered, close and reopen the launcher to check for this version.

### Find chat bindings under Communications
**Before:** The launcher did not have a dedicated Communications group for the All Chat and Team Chat bindings.
**Now:** Controls has a Communications card with primary and alternate bindings for both actions, using the existing capture, conflict checking, clearing and saving controls. Existing bindings are retained. Using chat in the game requires a compatible game build; this launcher release does not update the game automatically.

### Adjust chat text and background
**Before:** Chat text and background appearance could not be adjusted through the
new Communications controls.
**Now:** Communications offers text-size and background-opacity sliders with
percentage labels, plus a message-duration choice. These settings share the
game's existing chat preferences and keep custom values when saved. Seeing the
result during a match requires a compatible game build.

## How to update

While connected, close the game and reopen the launcher to receive its normal launcher update. For manual installation, download and extract the complete package for your platform, keeping companion files together and preserving your game installation, Data, Maps, Saves, Settings, Music and Textures.

## Known issues and compatibility

Packages are provided for Windows x64, Apple Silicon Mac, Linux x64 and Linux ARM64. Steam Deck uses the Linux x64 package. A Linux ARM64 launcher cannot run an x64 game. Game versions and selected channels are unchanged.

The upgrade fix was tested using the published Linux 1.7.2 launcher, including installation, repair and restart. Physical Steam Deck acceptance remains pending and SteamOS support remains experimental. Mac applications remain ad-hoc signed and are not notarized; the existing macOS launch procedure still applies.
