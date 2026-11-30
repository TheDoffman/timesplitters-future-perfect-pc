# MapMaker map transfer (.tsmap)

Owner doc: [mapmaker-map-transfer.md](../mapmaker/mapmaker-map-transfer.md).

Maps are XAPI save directories `UserData/45410066/<hash>` beside profiles, not
inside them: every profile of a save folder shares them. The hash is the lifted
`sub_0037DCE0` (`h*0x10000+c mod 0xFFFFFFFFFFC5` over the UTF-16 name
`MapMaker: <name>`). Files: `SaveMeta.xbx` and `anicemap.mkr` (tier body +
zero-key HMAC-SHA1). Body name +0x72, pieces +0x14, used +0x258, CRC at used.

Entry points: `tools/launcher/MapTransfer.cs` (List, Parse, Pack/Unpack,
Rename, Export, ImportInto, Import); Saves page section in `SavesPage.cs`;
pickers in `Launcher.cs` (WPF dialogs) and `macos/NativeWindow.cs` (Avalonia
StorageProvider). Import holds the save lock, refuses while the game runs,
calls `SaveBackups.CreateLocked` (reason `Before map import`, now accepted by
the manifest check), never writes existing files and stages in
`.tsmap-import-<guid>`. Caps: 1023 pieces (the game cap since .55), tileset < 7, five size tiers.

Tests: `tests/launcher/launcher_maps.cs` via shared UI checks, plus a page
test in `launcher_shared_ui.cs`; both builds compile them (build-launcher.ps1,
NativeLauncher.csproj). Windows passed 2026-11-06; Mac and in-game loading of
an imported map are unverified. Older launchers list a `Before map import`
backup as needing attention.

Optional audio bundles (2026-11-29, local): shared MapTransfer format2 appends
bounded64MiB audio with SHA-256 metadata; v1 remains readable and map-only exports
stay v1. SavesPage offers explicit permanent Map+music versus Map-only import,
bound to package Identity. Map-only strips the F7 reference; importing music
uses full SHA-256 base32 filenames, rewrites the map CRC/HMAC and never overwrites
songs. Music helpers remain in MapTransfer.cs so common-only launcher compilation
does not gain a MusicLibrary dependency. Shared launcher_maps.cs covers bundles,
collisions, deduplication, corruption and changed-file consent. See
[player format details](../mapmaker/mapmaker-map-transfer.md) and
[hosted session behavior](mapmaker-multiplayer.md#optional-music-bundles-2026-11-29-local-uncommitted).

MapEntry.MusicName reflects the active map music reference, not merely the
presence of an F7 chunk. SavesPage hides IncludeMapMusic otherwise; the shared
UI test verifies hiding after changing back to standard music. Stock maps keep
the ordinary native consent menu with no music rows/actions.
