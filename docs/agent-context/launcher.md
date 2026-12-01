Launcher1.8.3 preparation: installed-version setup copy and actual launch-file rechecks use the existing shared tutorial on all hosts. Version/assembly metadata and player notes advance together; the official four-platform publisher must verify22 assets before Latest. Game versions and named Preview tracks remain independent. See `../release/notes/launcher-v1.8.3.md` and `../release/launcher-releases.md`.

[Appearance and setup checks](launcher-appearance.md): shared palette, focus, package preservation, actual-runtime readiness and installed-version completion.

[Release notes](../release/release-notes.md): `release_notes.py` requires versioned
Before/Now prose for game preparation and launcher dispatch/publication. All posts
use the approved emoji-free layout; published retries retain their notes.
Tests: `test_launcher_release.py`, `test_publish_release.py`; no OS adapter changes.

[Cold startup network ordering and tests](launcher-startup.md). Both launcher
hosts use shared TextureUpdateCheck.StartAfter; request ordering changes only.

Launcher1.8.2 adds [automatic game/Preview checks](release-auto-checks.md) and
MapMaker map/music controls while retaining1.8.1 Home update behavior. Notes:
launcher-v1.8.2.md. Use the four-platform workflow after main merge; verify all22
assets. Game releases and selected tracks stay independent.

Renderer restart metadata and shared preference: [in-game flow](opengl-recovery.md#in-game-renderer-restart).

## Game update progress (issue #558)

Shared update progress/reuse, copied UI dependencies, test routes and native
acceptance: [details](game-update-progress.md).

Native selector fixtures archive an active/unexpected session record only when
its referenced processes are demonstrably no longer this owned installation.
Live/unknown identities are refused; original records are retained in evidence.
This resets interrupted test fixtures without changing production GameSessions
recovery. Native parent/child identity tracking remains mandatory for Story reads.

Native selector integration probe: test-linux-launcher-renderers.py stages an owned
minimal installation under private/test-saves/native-linux/launcher-session. The
opt-in NativeEndToEnd renderer plan opens the actual Settings page, switches from
the opposite saved choice, saves, and passes StartInfo's selected backend intact
to MonitorGame. Test environment cannot override RECOMP_D3D8_BACKEND. Existing
Mac lifecycle checks remain strict. Linux selector reports window observation as
unverified and requires selected-backend presents instead; this is lifecycle/
routing coverage, not physical visibility or update-recovery approval. Original
assets are read separately; this fixture is not release package relocation.
Selector Save uses the actual Avalonia routed click (qualified to avoid the
window Button helper name). Failure reports retain initial/running/final window
states and rendering/persistence observations; minimize/restore assertions remain
strict. Both selector cases run even if one returns a failed contract.

Launcher renderer selector restored in development (2026-11-22): shared
SettingsPage Graphics > Advanced offers Vulkan (Default) and OpenGL. GameSettings
loads/saves launcher.renderer and sends the selected RECOMP_D3D8_BACKEND after
scrubbing inherited overrides on every host. Retired D3D11/malformed values use
the default. Legacy manifest renderer=gl retains OpenGL as its default. Unknown
settings remain preserved. Save/Cancel/dirty-state and restart persistence have
shared UI regressions; the Windows settings child checks both actual environments.
New build/package supported_renderers receipts advertise compiled choices; old
receipts allow only their primary backend. Unsupported selection remains saved
but launch fails clearly with update/selection guidance. Native launch/--check preflight and Configure now follow the selected renderer.
Mac common OpenGL validates DXC/other shared dylibs and sets its library path
without Vulkan driver metadata/ICD/loader requirements; full installation Verify
still checks the primary package. Checkout GL retains pinned SDK integrity checks
for its shared compiler, but injects no Vulkan overrides. Legacy gl manifests
keep their existing route. Native Mac execution remains unverified.
Windows automatic recovery is now accepted; native gates remain0. See
[selector and acceptance](opengl-recovery.md).
RendererGameSmoke now selects/saves both choices through the actual UI and
LaunchGame; game hardware acceptance remains separate from launcher unit checks.

Stable game0.7.0 and launcher1.7.0 were published on2026-11-19 for Windows,
Apple Silicon Mac and Linux. Game source is b1ca2c16; launcher source is merged
main9c54bd49, with the same source tree. All9 game and15 launcher public assets,
versionless launcher aliases and README download routes were verified. The
Stable launcher owns Latest; the game uses latest=false. The public0.7.0-beta.1
remains immutable historical preview material. This supersedes the integration-only
version hold below; future releases must query GitHub for unused versions.

README now previews published1.8.0 with isolated sample0.7.2/Stable data.
`docs/assets/render-launcher-preview.ps1` checks the published Windows assembly
hash and renders LauncherAppearance at1184x684. Provenance: docs/assets/README.md.
README links the verified Linux installer; ARM64 launcher availability remains
separate from source-only ARM64 game support. Documentation only; no behavior change.

The Windows game package README now describes the native Multiplayer menu,
community relay without player port forwarding, and the distinct private-server
invite/router requirements. Packaging and launcher install checks remain the
validation route; this changes instructions only, not runtime networking.

[Background texture checks](background-texture-checks.md): one shared, nonblocking startup check and a persistent footer status replace automatic checking on Settings entry.

[Compact settings cards](compact-launcher-settings.md). Shared SettingsTiles and card expanders replace tall stacked sections; save/apply behavior is unchanged.

V-Sync: shared Display checkbox/GameSettings.VSync persists runtime.conf `vsync`;
Save/Cancel, draft tracking and transactions are shared by WPF/Avalonia. FPS/VRR
choices remain independent. See [Video Options](video-options.md#optional-v-sync-2026-11-17).
Live game Console: shared ConsolePage.cs tails the validated current/last GameSessions log pair, with bounded UTF-8 reads, pause, clear-view, error filtering and auto-scroll. Both hosts expose a single Tools & Logs navigation entry, with Repair / Verify, System & Reports and Console tabs in MaintenanceArea. ConsolePage uses embedded layout (no duplicate heading/padding), survives tab switching, and remains available during gameplay. Windows Refresh enables RepairNav while gameMonitoring is active; MonitorGame refreshes navigation on entry/exit, while maintenance actions retain busy/game guards; capture pipes remain independently drained. Windows writes and native Drain flush promptly. Native capture retains its existing 4 MiB per-stream limit. Shared UI tests exercise live appends, split UTF-8, truncation, bounds and session replacement. Preview: --render-console-preview <png>. Native Linux compilation verified on Windows; native runtime visual acceptance pending.

`GameLogTail.IsError` classifies message content independently of the OUT/ERR
stream label. The first explicit severity in the log header wins; INFO/WARN
remain in the full view. For unlevelled runtime diagnostics it removes only
zero failure/error counters and explicit no-error phrases before matching
failure terms. Positive counters (including `device_failed`) and separate
failures on an otherwise healthy statistics line remain visible. Do not suppress
entire renderer/audio tags or specific missing-file paths. The existing shared
UI suite runs the classification matrix and appended/partial log regression on
all launcher hosts; raw log storage and the full console view are unchanged.

[Sync telemetry](network-sync-telemetry.md).
Integration version policy (2026-11-17): native multiplayer merges into main
with VERSION0.6.2, per user request. Main's0.6.3-sun-fix.1 was accidental;
the earlier0.7.0-beta.1 preview below is historical and does not authorize a
version increment or publication for this integration.
Online game beta0.7.0-beta.1 was published November13 from46f1a2d0
on feature/native-multiplayer-ui (release443677772). Beta metadata targets
Preview/Beta, with Windows, Apple Silicon Mac and Linux assets;
minimum launcher1.6.2. Stable0.6.2/Latest launcher1.6.2 unchanged. [Scope](../release/online-beta.md).
Native package availability and acceptance evidence remain in STATUS.md.

Installed display-reader capability: BUILD.json display_settings_version gates
Crosshair Size (>=4) and Weapon FOV degrees (>=5). Missing/invalid metadata
retains V1-V3 compatibility; unpackaged development builds support5. Older
games get a disabled crosshair slider and validation rejects unsupported writes
before any transaction. Windows packages emit5; native Mac/Linux build receipts
emit5 and their packagers preserve the actual binary receipt value.

Weapon FOV reference angles: GameSettings preserves V5 width/height/worldFov/
weaponDegrees/crosshair,40-100 degrees. V3/V4 remain exact legacy percentages.
New regression covers V5 persistence, bounds and malformed records; see
[weapon aperture](video-options.md). No new launcher Weapon FOV control added.

[Crosshair sizing](hud-sizing.md): one shared percentage slider and V4
display preferences;100% preserves legacy files. HUD Scale removed, including
its model field; valid older preview values load and normalize to100.
Save/Cancel and dirty tracking cover Crosshair Size. Native visuals pending.

Launcher1.6.2 packages restored editable controls and per-player deadzone sliders;
game0.6.2 adds the high-FPS turret/prompt fixes. Three-host release verification
remains required; see docs/release/launcher-releases.md.

Keyboard edits now preserve controller sources on the edited action, including
conflict reassignment, unbinding and keyboard reset; reset retains device/pad
presets. Shared Binding returns only key/none slots, and serialization retains
up to four pad tokens beside the two keyboard slots (runtime2965 supports six).
Legacy Y/Black/White keyboard labels now name fixed extra gameplay actions.
See [keyboard/controller independence and checks](control-presets.md).

Launcher1.6.0 prepares the shared audio, Modern controls/deadzones, texture
preference and game update-notice additions for Windows/Mac/Linux. The official
three-host release workflow remains required after the version change reaches
main: fifteen assets, alias parity, exact source receipts and Stable Latest.
Version preparation itself does not publish or establish hardware acceptance.

[Game update notice](main-menu-update.md).

[Controller deadzones](controller-deadzones.md).

[Preset rollback](control-presets.md).

Enhanced textures now round-trip the game's `pc-textures.ini` sidecar.
GameSettings loads its value ahead of legacy launcher.enhanced_textures JSON;
missing files retain the legacy preference. LauncherPlatform appends the file
at settings index8 on all hosts. Save writes both formats in the existing
transaction; stale models detect game edits before writing. Shared UI checks
cover game-written ON/OFF, unrelated saves and concurrent edit rejection.

Developer Tools enablement uses an inline amber warning and live assigned-shortcut
hint directly beneath its checkbox; enabling never opens a prompt. RefreshBindings
updates the hint after edits/unbinding. Shared UI checks preserve opt-in Save state
and On/Off persistence, require colocated warning text and reject a Continue prompt.

[Developer Tools integration](developer-tools-integration.md).

PRs/main use one `PR validation` gate in `runtime-patches.yml`. Its plan
selects runtime, launcher, Linux, issue forms/resolution and texture jobs;
`ci-pr-gate.py` rejects failures, cancellation, missing outputs and
unexpected skips. Launcher builds run once; standalone compatibility
is manual-only. The repair worker requires this gate/workflow.
Scope/gate/worker tests run in the plan; host suites remain unchanged.

# Launcher and menu shortcuts

Audio overhaul controls share the same C#/guest V1/V2 format. `GameSettings`
retains independent spatial/range/environment/ambience preferences; all-default
children serialize as V1, custom choices as V2. `SettingsPage` includes each in
dirty-state tracking and preserves them while the master switch is OFF. Shared
UI tests cover custom round trips, external edits and unrelated-save retention;
the full Windows launcher suite passed. The offscreen
`--render-settings-audio` preview selects tab3 and is forwarded by Bootstrap.
See [audited scope and validation](../development/audio-overhaul.md).

Six shared Audio sliders independently save master/effects/music/dialogue/
ambience/movies to `pc-audio-mix.ini` (strict MIX_V1,0..100). This eighth settings
file participates in conflict checks and the existing rollback transaction;
the enhancement schema is unchanged. Sliders track draft state with enhancement
OFF too. Shared UI tests cover category order, malformed bytes, external edits
and failure at the final file. Windows suite passes; physical Mac/Linux pending.
Both launcher preview routes select tab3 for `--render-settings-audio`.

Dialogue focus and Impact range share the mix sidecar: V2 adds ducking0/1 and
Original/Reduced/Night0..2 after the six percentages. V1 loads both opt-ins OFF;
neutral saves retain V1. Shared controls remain independent of Enhanced Audio.
All six combinations, migration, unrelated-save retention and invalid tokens
pass the Windows shared UI suite (44groups); source serves Mac/Linux too.

## macOS storage (discussion #502)

`Program.FindInstallRoot` discovers the entry-point bundle/checkouts;
`MacStorage.Resolve` independently chooses the writable installation, defaulting
to `~/Library/Application Support/TimeSplitters`. `storage-root.txt` there remembers
an existing chosen folder. Missing/invalid selections stop with a chooser, never
fall back to fresh saves. `--root`, `--portable`, `.tsfp-portable` and developer
checkouts retain their original roots. `--check` remains read-only.
Default translocated launches copy the read-only bundle into permanent storage;
explicit portable/root translocation retains the existing recovery chooser.

`NativeStorageWindow` handles first use and Home's Game storage action. Normal
unconfigured launches detect legacy files beside the bundle and automatically
call `MacStorageMigration.Migrate` to copy them into Application Support. The
copy-folder picker imports installations stored elsewhere the same way; the
separate Choose existing game folder picker prepares/remembers a folder in place,
including external or moved installs even when Application Support has data. Explicit
folder preferences, portable/root overrides and developer checkouts opt out.
`Use existing files beside this app` is an explicit keep-in-place alternative.

Migration copies Data/Saves/Settings/Textures, runtime/support, backups/logs and
channel/texture preferences into a same-volume sibling `.TimeSplitters-migration`
recovery folder. It acquires the source installation lock, rejects pending
updates/restores and any destination with existing data, reserves regular-file
allocation space, copies sparse saves with byte verification and rechecks the
source snapshot. The complete managed install is published by directory rename;
the original stays as a backup. Verified staged files resume after interruptions;
source edits restart only the owned staging payload. A completion receipt prevents
old saves being recopied over new progress. Preference-only destination metadata
is retained in staging during promotion. A pending journal supplies the source
even if the entry-point app moved. Cancel leaves the original usable.
Internal absolute save-folder preferences follow the copy; separate external
save paths retain their exact values and data. Completed migrations surface the
backup path through the normal last-result status. `--check` never migrates.

For an app opened from /Applications, `MacStorage.Prepare` installs a complete
updateable launcher alongside the runtime in the writable folder, then opens it
with `--root`. It copies the signed bundle bytes, reconstructs the existing
launcher-manifest format and uses Core.ApplyLauncher's transaction under the normal
installation lock. This lets Finder's entry-point app be moved/replaced independently
and leaves its folder untouched. Complete newer managed launchers are never
downgraded by an older entry point; corrupt newer installs require repair. Normal
forwarding retains startup update checks. Windows/Linux routing is unchanged.

`tests/launcher/mac_storage.cs` runs in native `--test` and independently through
`--test-storage`; LocationUi checks storage choices before writes. Native Mac
storage fixtures live beside the built `.app`, outside both its bundle and the
macOS `/var` temp alias, so they exercise the normal destination-path checks.
package verification also checks a signed app after automatic migration.
Finder/Gatekeeper/signature/update/restart and prerequisite acceptance remain
separate from Windows cross-compilation and WSL filesystem contracts (STATUS).

GameSettings preserves [Weapon FOV](video-options.md#weapon-aperture) in display V3.

Linux release packaging closes dependencies for all launcher/Python ELFs,
not only the game. Provider/source and notice verification is described in
[Linux release contracts](linux-game.md#experimental-release-preparation).

[Settings shortcuts](controls-options.md); [graphics contract](../development/graphics-options.md).
Launcher graphics UI regression changes all shared controls, saves, reloads
the model and reopens the page; AnisotropicFiltering names the AF selector.
The shared WPF/Avalonia UI suite also exercises graphics ON/OFF saving and
reopening. Native execution remains a separate host check.

FPS / Ping uses `GameSettings.ShowCounter` and the game-owned
`debug.show_counter` boolean in controls JSON. Both launcher UI hosts share
this control. Legacy runtime FPS diagnostics and other debug keys are preserved.
The settings regression covers game-written values and launcher persistence.
Post-process AA: `GameSettings.PostAntiAliasing` maps Off/FXAA/SMAA to the
existing `EdgeSmoothing` and `Smaa` keys. `SettingsPage.PostAntiAliasing` replaces
the separate controls; saving normalizes them within the existing transaction.
Legacy dual-enabled choices display SMAA. Advanced holds MSAA/supersampling/cache/console scale;
scale appears only at Original resolution. View & HUD holds FOV/FPS, General holds startup.
Both WPF and Avalonia consume this page/model; native Mac execution is unverified.

Linux x64 now links the existing Avalonia host/pages through
`tools/launcher/linux/LinuxLauncher.csproj` (`LINUX`); Windows WPF and Mac
`MACOS` retain their adapters. `build-linux-launcher.py` uses a SHA-512-pinned
8.0.426 Linux SDK and the same locked Avalonia 11.3.22 graph. Layout/theme
translation is shared; Linux generated XAML stays under its build output.
`LauncherPlatform` selects linux-x64 release names, ELF game paths in
`build/linux/game`, POSIX locks, executable permissions and direct restart.
`NativeHost` validates ELF x64 instead of Mach-O, uses the system Vulkan ICD,
clears inherited driver overrides, isolates XDG storage and opens with xdg-open.
Mac CoreGraphics/open and Windows WPF/system calls retain their branches.
Linux display enumeration uses shared presets/Auto/saved custom resolutions;
window observation is unavailable (Wayland), so post-play rollback cleanup is
conservatively deferred. Do not equate process startup with visual acceptance.

Linux build `--test --package` runs adapter/install contracts, shared restart/texture
checks, the same 37 UI groups and actual package corruption/repair/helper restart
with rendered output, all under Xvfb and disposable roots. The reusable launcher
workflow requires Windows, Mac and Linux before verifying all 15 release assets
(including stable ZIP aliases). No publication is performed by local builds.
Linux game runtime publication remains separate; no compatible release is
offered until a matching runtime ZIP is published. See
[Linux launcher](../players/linux-launcher.md) for usage and STATUS for host evidence.

Game 0.4.2 preparation retains Stable channel selection, optional texture delivery
and the existing install/preservation contracts. Its packages embed launcher 1.4.2;
game and launcher publication remain independent.

## Discord community link

`ReleaseClient.DiscordInvite` owns the public, non-expiring community invite.
The shared `Launcher.xaml` has a labeled Discord-logo navigation button and a
Home community card beneath the game controls. The card explains the benefits
and offers `JoinDiscordButton`; the sidebar shortcut stays in place. WPF
routes it through `Open`, while Avalonia uses `NativeHost.Open`. Both open the
same browser destination only on click. This is separate from Rich Presence
settings and does not join a server or transmit diagnostics automatically.
The README's local SVG button links to the same invite. Validate with the
Windows launcher build/tests and shared-layout translation checks; native Mac
browser dispatch and visual acceptance still need a Mac host.

Launcher 1.5.0 accompanies game 0.5.0. Publication requires Windows, Mac and Linux
host checks and all fifteen assets, including the three README download aliases.
Native game-package checks create their disposable installations beside the
archive, matching launcher-package checks. macOS's standard /var temp alias must
not trigger the installer's unchanged rejection of linked installation paths.
Mac Online formula notices now use the existing flat `.txt` license layout;
notice bytes and the installer's protected-file rules stay unchanged.

Save-folder selection and custom-volume backup/restore now share SaveLocations.cs; see [save locations](save-locations.md). SavesPage exposes native Windows/Mac folder pickers and explicit copy without deleting original saves.

README download buttons now use stable platform ZIP aliases. Launcher publication
uploads each alias from its verified versioned ZIP, retaining updater names and
requiring all ten assets before publication. No local alias copies are created.

Windows build/test receipts: [release validation reuse](release-speed.md).
Launcher CI retains the cache regression in its startup/package test step;
the step indentation is corrected with the suite scheduling maintenance.

Build/release/CI helpers now live under their matching `tools/` folders.
Launcher implementation stays under `tools/launcher/`; installed package paths
remain separate from repository source locations.
NativeHost's inline Vulkan Python imports from `tools/build`; the native-launcher
suite executes that embedded code against an isolated grouped helper fixture.

The launcher compatibility selector follows the game-icon patch into
`patches/platform/`. Its scope and tests are unchanged; nested runtime patches
continue to select runtime CI jobs through the existing `patches/**` rule.

Compatibility scope matching now uses the numbered patch filenames documented
in [patch maintenance](../../patches/README.md); selection behavior is unchanged.
The obsolete generic README download SVG was removed; the Windows and Mac
buttons and launcher implementation remain unchanged.

<!-- packet:start -->
The desktop launcher is C# under `tools/launcher/`, NOT the guest recompilation
runtime. Windows uses WPF; native Mac uses Avalonia plus thin platform adapters.
Shared policy belongs in the existing C# models, not a second Mac copy.
`Launcher.cs` coordinates UI; `Launcher.xaml`, page classes and themes define
shared layout; `Ui.cs` maps controls/events. `LauncherPlatform.cs` owns OS/package
names and development-checkout versus installed paths. Read it before assuming
that `Data`, `Settings`, `Saves`, `Bin` and root checkout paths are interchangeable.

`ReleaseClient.cs`/`GameVersionsPage.cs`: published game releases and selection;
`SelfUpdate.cs`/`UpdateRestart.cs`: launcher updates and restart;
`DownloadTransfer.cs`: transfers; `InstallationMaintenance.cs`: repairs;
`GameSessions.cs`: game launch/lifetime; `GameSettings.cs`/`SettingsPage.cs`:
settings; `TexturePack.cs`/`TextureDownload.cs`: optional textures.
`GameSettings.NativeFps` stores original(0)/120/180/240 beta selection in a separate
`pc-frame-rate.ini` and exports `TSFP_NATIVE_FPS`; it needs a compatible game
build and does not revive interpolation or change the console interrupt clock.
Legacy144 sidecars load as120 without writes; explicit save uses the new preset.
Launcher version and game version are separate. A source commit is not a
published release. Use `tools/ci/launcher-compatibility.py --local` for API-free
shared checks, plus affected host lifecycle/build checks. Never start publishing
or change credentials just to validate a launcher edit.
<!-- packet:end -->

PR checks: `runtime-patches.yml` now calls the existing `launcher-build.yml`
when `launcher-compatibility.py scope` selects launcher inputs, then includes
that result in the candidate `PR validation` gate. The separate launcher
compatibility required check stays active until the branch ruleset migrates.

## Enhanced Audio beta preference

`GameSettings.EnhancedAudio` and the shared `SettingsPage` Audio tab expose
**Enhanced Audio (Beta)** on Windows/WPF and Mac/Avalonia. The sixth entry in
`LauncherPlatform.Settings` is `pc-audio.ini` in the same directory as display
settings (`config/` for a development checkout, `Settings/` when installed).
It uses the game's `TSFP_AUDIO_V1 0|1` sidecar, defaults OFF, and participates
in normal dirty-state comparison, concurrent-edit protection and six-file save
rollback. There is no duplicate launcher JSON or environment-only preference.
The launcher follows its normal save-before-launch policy; the in-game toggle
still updates playback live. Earlier games may ignore this optional sidecar.
Shared C# UI tests cover opt-in, game-menu round trips, draft state, invalid/
concurrent inputs and rollback after an audio-file write failure. Windows build
and tests passed locally; native Mac UI/build execution remains pending MAC-120.

## Saved settings button

`SettingsPage` snapshots its deferred draft after a successful save and disables
Save using the existing theme. Shared input events and binding refreshes compare
against that snapshot: edits re-enable Save, reverting edits disables it, and
failed saves leave it available. Tab/filter navigation and immediate texture
update checks do not dirty the deferred draft. The first save remains available
for defaults/migration. Behavioral coverage runs in `tests/launcher/launcher_shared_ui.cs` on
both hosts; no new platform adapter or persistence format is introduced.

After the PR #382 layout migration, validate this work with
`tools/build/build-launcher.ps1 -Test`; its fixtures now live in `tests/launcher/`.
The publisher is `tools/release/launcher-release.py`, automation selection is
`tools/ci/launcher-compatibility.py`, and artwork pins are under `config/build/`.
Use `tools/project_paths.py` for dynamic helper lookup and the maintained folder
maps for literal command paths. Old copied compiler/publication scripts in
ignored build staging are historical artifacts, not supported entry points.

## Capture health diagnostics

Launcher v1.3.1 packages capture-health reporting and the 60/120/180/240 FPS
presets already on main. The shared version and numeric assembly attributes
advance together; package format, updater manifest names and optional-texture
delivery stay unchanged. Release validation uses the existing dual-host workflow.

Both launch adapters pass the persistent session ID as `TSFP_CAPTURE_SESSION`.
`GameSessions.CaptureSession` positively verifies the game PID/start-time pair.
`CrashReports.CaptureHealth` shares storage probing, bounded record parsing,
session/PID matching, 15-second freshness and helper lifetime checks across hosts.
It distinguishes missing helper, unverified old game, stopped/stale helper,
unwritable storage and live armed/unarmed capture. File presence alone never
establishes support. Diagnostics refresh is explicit; it does not run a test crash.
The ordinary Diagnostics report and Windows live-hang view include this summary.
Only fixed status text enters copied diagnostics; raw heartbeat fields stay local.
`breadcrumbs.txt` joins the bounded report export/retention allowlist (8 KiB).

## Launcher v1.4.0 preparation

The shared `LauncherVersion.Value` and numeric assembly/file attributes advance
together to 1.4.0 / 1.4.0.0. This release includes save management, texture health,
Save-button state and the shared visual/density changes. The existing tag-triggered
`launcher-release.yml` builds both hosts from the merged main commit and owns
publication; platform manifests and versioned ZIP naming stay unchanged.
A version commit alone is not a published release.

`Ui.TextChanged` uses Avalonia's synchronous `TextProperty` notification; the
routed TextChanged event is deferred and left Save's draft snapshot stale until
the dispatcher ran. WPF retains its immediate event. The existing shared Save
state regression exercises immediate edit/revert for every text field on both
hosts; do not weaken it with sleeps or omit the Mac path.

The native `JsonAdapter.Deserialize` normalizes malformed System.Text.Json input
to InvalidDataException, the shared corruption/recovery contract. This lets
backup version labels fall back to Unknown for damaged BUILD records while
preserving those records, and lets texture status retain malformed receipts.
It never accepts damaged archives. Native parser and shared backup/receipt
regressions cover these cases; packaged repair exercises the same path.

README's single `docs/assets/launcher-preview.png` now depicts v1.4.0, rendered
with `--render-preview` from a local build of the published `launcher-v1.4.0`
source (2a2ffe36) and pinned artwork. `docs/assets/README.md` records source,
application/PNG hashes, dimensions and synthetic-channel provenance. Keep the
caption's Stable-default/sample-data distinction; this render is UI evidence,
not a real installation or gameplay test.

## Shared page presentation

`PageTheme.Header` owns the category, 28px title, description and silver-blue
separator used by Settings, Saves, Maintenance, What's New and Game versions.
`PageTheme.Badge`/`SetBadge` share neutral/info/success/warning treatments; every
state includes a text label, so color alone is never the status indicator.
Repair badges use verification results; texture health uses completed checks or
installs and reports an incomplete check on errors. Release badges distinguish
updates from different channels and newer installed builds. Preview/Beta labels
remain separate from installation state.

`SettingsPage.Field` reserves the same caption height across paired columns and
retains labeled-by accessibility. Graphics lists display, camera, frame rate and
quality before texture management, with the existing fixed Save/Cancel footer.
Both hosts consume these page helpers; no duplicate native layout is required.
`PageTheme.Details` supplies initially collapsed, keyboard-operable explanations.
Resolution/FOV/high-refresh/performance help, texture help/update preferences,
Discord setup and backup-storage notes use it. Texture actions, installed/available
versions, saved mode, Beta/compatibility warnings and restore protection stay
visible. Settings captions reserve 20px, with shorter labels; paired inputs retain
labeled-by accessibility. Layout changes do not alter defaults or persistence.
Visual-only validation uses the existing Windows `--render-settings-graphics`,
`--render-settings-preview`, `--render-repair-preview`, `--render-news-preview`
and `--render-versions-preview` modes plus shared UI checks. Native Mac layout,
DPI and keyboard acceptance still require a native host.

## Flow and ownership

### Save manager and archive safety

`SavesPage.cs` is shared WPF/Avalonia UI under `SavesHost`; both navigation adapters
route Saves there and lock other operations while its cancellable work runs.
`SavesPage` receives the native Mac window’s lifetime installation-lock ownership;
its busy state serializes save work without reacquiring `mac.lock`. Standalone
backup/restore callers still acquire the installation lock, as do Windows calls.
`SaveBackups.cs` archives only `LauncherPlatform.Saves(root)` into `Backups/Saves`.
It records UTC/date, game version and reason, hashes metadata and nonzero 64 KiB
blocks, omits empty regions and verifies the completed archive before publishing
its GUID-named `.tsfpsave` file. Limits are 1,024 files, 64 GiB logical, 512 MiB
nonempty data, 8,192 blocks and 4 MiB manifest. List shows the latest 200 valid
archives; invalid files are retained. No import/export or automatic pruning.

`Core.ApplyScope` calls `BeforeGameChange` only for game updates/repairs/rollback;
backup failure blocks installation. Launcher self-update is excluded. Restore
stages and checks all files, creates a pre-restore backup, then swaps save folders.
The bounded owner journal under `.launcher/save-restore` supports interruption
recovery. Cleanup failure after commit must never roll back partially deleted
old files. Recovery keeps the installed save folder and validates its undo
archive before discarding the old one. The Windows adapter marks staged files
sparse with FSCTL_SET_SPARSE; native SetLength leaves unwritten holes on Mac.
See [Microsoft's sparse-file contract](https://learn.microsoft.com/en-us/windows/win32/api/winioctl/ni-winioctl-fsctl_set_sparse).
Tests live in `tests/launcher/launcher_saves.cs` and run through shared UI checks
on both hosts. They use synthetic data only; Mac execution remains host-specific.

### Texture status and verification

`TextureDownload.InstalledVersion` reads the bounded local receipt;
`Verify` compares the schema-3 file index and computes required part bytes without
changing textures. `SettingsPage` shows installed/available versions and saved
Classic/Enhanced mode, labels drafts, and offers Verify plus confirmed repair.
Unknown custom files are outside verification and remain untouched.

The launcher publication job requires a full-history checkout (`fetch-depth: 0`)
for `launcher_pr_notes` to inspect the previous launcher tag and merged commit
range. Build-job history does not carry into the separate publication job.
`test_launcher_release.py` checks this prerequisite; tags and published assets
remain immutable during interrupted-publication recovery.

Read [launcher usage](../players/launcher.md), [Windows launcher](../players/windows-launcher.md),
[Mac launcher](../players/mac-launcher.md) and [release process](../release/launcher-releases.md)
only as needed. `Bootstrap.cs` handles startup; `Core.cs` contains shared
installation/path/transaction primitives. `LauncherPlatform.cs` chooses host
executable names, locks, restart/open behavior and file operations.

Release selection and UI do not own installation safety. Follow the existing
validation/staging/rollback code when updating downloaded content. Keep package
integrity, local data, settings and saves intact. Do not replace a whole settings
file to change one option. `ReleaseNews.cs`, release-note classes and
`WhatsNewPage.cs` handle displayed news; `CrashReports.cs` and
`DiagnosticIssueDraft.cs` handle diagnostics. Review redaction before collecting
or sending diagnostic data.

Root `Play.cmd` variants and `Play-Native-Mac.command` launch development builds;
they are not the packaged launcher's installer. `tools/build/build-launcher.ps1` and
`tools/build/build-mac-launcher.py` build the desktop UI. `tools/launcher/macos/` holds
native project/adapters; shared behavior stays above it. Do not run the
interactive launcher as an automated gameplay test.

## Checks

`tests/launcher/test_launcher_compatibility.py` checks local selection and the API-free
workflow; C# behavioral fixtures under `tests/launcher_*.cs` cover updates,
settings, sessions, startup, downloads and lifecycle. Python harnesses choose
appropriate compilation/host checks. See `.github/workflows/launcher-build.yml`,
`launcher-compatibility.yml` and [compatibility docs](../release/launcher-compatibility.md).
Use the harness's explicit result; a skipped compiler/native UI test is not a
pass on that host. A Windows build does not prove Mac UI or process behavior.

## GitHub issue automation

Issue forms: `.github/ISSUE_TEMPLATE/`; normalization/labels/version options:
`tools/ci/issue-forms.py` and issue workflows under
`.github/workflows/`. PR resolution notes: `tools/ci/issue-resolution.py`,
`.github/pull_request_template.md` and `issue-resolution-comments.yml`.
New PR descriptions contain only Change and Cause and fix in plain language;
release-reference PRs follow the same format. Resolution notes already accept
Cause and fix without Validation; older PRs with Validation remain supported.
The compatibility worker requests a short explanation for its repair PR, with
validation in STATUS.md and platform follow-up in MAC_PORT_BACKLOG.md. Existing
check selection and merge gates are unchanged.
Use live GitHub issue/release metadata for a request that requires current data.
Local Git history and stale advisory files do not replace a live issue body.
Publishing a fix, merging, releasing and creating issues are different actions;
preserve the user's actual authorization.

### Published version references (PR #283)

The bug form's `BEGIN AUTO LAUNCHER VERSIONS` block now includes published
launcher `v1.2.23`, retaining the earlier release references. This is reference data in
`.github/ISSUE_TEMPLATE/01-bug-report.yml`, generated by the existing
`tools/ci/issue-forms.py` release-list refresh. Required version/platform inputs
remain empty for the reporter to fill in.
No launcher executable, installer, update policy or game behavior changes.
`tests/repository/test_issue_forms.py` covers bounded/sorted release references and empty
required inputs. The repository-context
check requires this owning guide for structural issue-form changes; validated
AUTO version-list-only refreshes are exempt.

### Enhancement requests in Ideas

The issue chooser's `config.yml` uses a contact link to
`discussions/new?category=ideas`; the former `02-enhancement.yml` form is removed.
Bug reports retain their form, release references and automatic labels. Existing
enhancement bodies remain recognized by the label helper for historical issues.
The shared `DiagnosticIssueDraft.Create(true, ...)` opens the same Ideas URL for
both launcher hosts without attaching diagnostics or changing the clipboard
payload contract. Launcher v1.2.23 is the first version carrying this link for
Windows x64 and native Mac ARM64. The shared version and numeric assembly
attributes advance together; publishing still requires the dual-platform
release workflow's successful builds, package checks and verified upload.
README, contribution and launcher guidance use the discussion route. The version
refresh test verifies that chooser links survive and the old form stays absent;
the existing launcher maintenance fixture checks destination and diagnostic isolation.
`publish_version_pr` describes continued Ideas routing in generated version-refresh
PRs; its mocked creation fixture checks this explanation alongside the uploaded files.

## Auto display selection

Shared `DisplayModes.cs` and `SettingsPage.cs` expose Auto in the aspect and
resolution selectors; custom numeric inputs are hidden for Auto. The stored
`1,1` mode is resolved by the game on the active display, not by the launcher
from its own primary monitor. `GameSettings.CanAutoResolution` gates it on the
installed `BUILD.json` boolean `auto_display_resolution` (local unpackaged
development builds allow it). Both release packagers advertise the capability;
older manifests keep their original default and manual choices. New compatible
settings default to Auto, while saved dimensions remain unchanged. A saved
Auto choice remains readable after installing an older game; its runtime falls
back to console output, and the settings page explains that a manual choice or
newer game is needed before saving. Opening settings never rewrites that file.

## Retired bundled character icons (#74)

`Core.InstallPending` reads `BUILD.json` â†’ `textures.retired`, emitted by the
shared pack auditor from `config/textures/texture-originals.json`. Each key records the
previous bundled DDS and public JSON hashes. `AddRetiredTextures` preserves
the entire pair if either existing member differs; absent members need no action.
Matching removals carry a hash precondition through `ApplyScope` and its normal
backup/recovery journal. Rollback restores removed originals. Backup cleanup
accepts only flat keyed files whose recorded retirement hashes still match;
unknown texture backups stay protected. This policy is shared by both hosts.
`tests/launcher/launcher_textures.cs` runs upgrade, custom-pair, partial-pair, rollback,
failure and late-change checks in both launcher builds. Already published
launchers require an update carrying this migration before upgrading the game.
Launcher 1.2.24 packages this migration for both hosts. Its shared version and
numeric assembly/file attributes advance together. The game publisher requires
a published stable 1.2.24+ with both platform ZIPs whenever the pack manifest
declares retired replacements; older bundled packs retain their 1.2.22 minimum.

## Optional texture delivery (2026-10-22)

`SettingsPage` owns both hosts' optional check/download/confirmation/cancel UI.
`TextureBusyChanged` locks the WPF/Avalonia host navigation and update actions.
Released launchers embed the `config/texture-download.json` URL; keep this public
endpoint and the publisher's default path stable during repository moves.
`TextureDownload` reads schema-3 `config/texture-download.json` (bounded to 8 MiB),
verifies per-part/per-file hashes and adopts matching files from existing packs
without receipts. Schema-1 receipts remain supported. Downloads merge keyed pairs
through `TexturePack`'s per-part recovery journal; identical pairs aren't rewritten.
Unrelated keys and settings remain. Completed parts survive interruption and are
rechecked on retry. Opt-in lives in `.launcher/texture-opt-in.json`; opening Settings
checks for updates, but downloads always require confirmation. Opt-out deletes only
that preference. Classic/Enhanced persistence is separate and defaults to Classic.

The catalog in `config/textures/texture-pack.json` declares optional delivery; normal
Windows/Mac game packages omit the assets. The download index must contain a
published schema-3 manifest, produced by `texture-release.py` after auditing and
uploading the committed pack. Committing DDS files alone does not make them
downloadable: the launcher reads this index, not Git LFS or the repository tree.
Merge each generated index after its remote assets verify; no launcher rebuild
is needed to discover it. No OS-specific texture protocol is needed.
Portable and host validation routes are recorded in build-test.md and MAC-057.

Texture operations disable Mac page navigation through the shared busy state,
keeping the Settings download progress and Cancel control accessible until completion.

## Release-reference refresh safety

`tools/ci/issue-forms.py` refuses an empty game or launcher result when that category
already lists versions, before writing either block. This covers empty, filtered
or category-incomplete responses; intentional removal of the last release needs
a reviewed manual reference edit. Initially empty categories remain supported.
PR #303 restored the references from the live published release API; the bad
refresh's upstream empty response has not been independently attributed.
`repo-context.py` exempts only valid version data inside both existing AUTO blocks;
question/schema, marker, publisher and workflow changes still require guides.

## Weapon-slot bindings

`GameSettings` appends weapon-slot actions from embedded
`config/pc-controls.default.json`, retaining the original 24 action indices
and adding exactly ten weapon slots (34 actions total).
Windows and Mac launcher binding views use the shared action count; native
in-game settings use `PC_ACTION_COUNT`. Missing bindings migrate in the draft
only, respecting custom keys and explicit Unbound. Stock White=1/Black=2 move
to Z/X if free; conflicting custom assignments are never stolen. Saving and
resetting use the existing transactional settings paths.

The binding table now exposes `GameSettings.BindingSlots = 2` on both launcher
hosts. Legacy four-source keyboard profiles retain their first two alternatives
and normalize on Save; loading does not rewrite the player's configuration.
The native runtime dialogs use the matching `PC_BINDING_SLOTS`. The in-game
themed editor applies bindings live through the shared runtime settings API;
launcher Save retains its existing close-game requirement.

## Stable and named preview releases (2026-10-22)

Story beta alias: [publication handoff and compatibility contract](../release/story-coop-beta-handoff.md). Exact legacy selection stays unchanged.

Launcher 1.3.0 source separates game channels from launcher self-updates.
`GameChannels` in ReleaseClient.cs owns canonical tag-derived IDs, optional
`tsfp-release` note metadata, channel options, preference migration and cross-channel
install eligibility. New game versions are X.Y.Z or X.Y.Z-channel.N; legacy
Beta tags map to the beta track; alpha/preview/rc tags remain history-only. New installs choose Stable; old preview
preferences affect only the game. Save preserves unrelated preference keys and
writes game_channel plus preview=false for older-client recovery. SelfUpdate
reads the separate launcher_preview preference, default false on both hosts.

ReadGameCatalog and CheckLauncher page through the release list, refusing a
partial catalog at their cap. Windows Launcher and Mac NativeWindow populate
channel options from verified platform packages and retain unavailable selections.
Game checks select exactly one channel; switching to Stable may install a lower
version after confirmation. Same-channel checks do not downgrade. Exact-version
installation saves its channel; normal installer/repair/rollback protections stay
in Core. Visible notes omit channel JSON and describe named game channels
separately from launcher updates. Saves remain shared and require backup before
preview testing; no save-format migration or profile copy is introduced.

Publisher and both game packagers record channel identity; publication requires
a published stable launcher 1.3.0+ with Windows/Mac assets. VERSION 0.3.2 is the
next Stable game source version, not a published release. The docs/release/releasing.md
process covers explicit feature/hotfix branches, version choice and rollout.
Shared UI fixtures execute channel isolation, preference preservation/migration,
metadata checks and return-to-Stable eligibility on both hosts; Windows versions
fixtures cover paginated discovery. Native Mac host acceptance remains pending
in MAC-062 and docs/project/STATUS.md.


Installation-copy follow-up: README's primary Windows installation row and
Windows launcher setup now explicitly keep Stable selected. Screenshot provenance
in docs/assets/README.md treats its old channel as illustrative. Older Windows
launcher release/update guidance now describes paginated channel-specific game
selection and independent Stable launcher updates; previews remain opt-in tests.
This follow-up changes documentation only, with no runtime or installer change.


Preview grouping follow-up: `GameChannelPickerPage.cs` is the shared WPF/Avalonia
Home selector hosted by GameChannelPickerHost. Its top-level choices are Stable
and Preview; Preview reveals Beta and named feature tracks. Canonical
channel IDs/tags and release selection stay unchanged. game_preview_track remembers
the last testing track across Stable and restarts; game_channel still stores the
actual selected ID for compatibility. Catalog refreshes suppress selection events,
and unavailable tracks remain selected. Both hosts lock both selectors while busy.
Shared UI checks exercise grouped options, remembered selections, silent refresh,
missing-track retention and disabled controls. Developer render previews show an
explicit synthetic Story Co-op sample; normal launchers list published tracks only.


Local artwork correction: the Windows builder now prefers hash-verified cached
resources in build/launcher-art (recovered by fetch-launcher-art.ps1 from the
config/build/launcher-artwork.json pin), then falls back to legacy private source art.
Explicit build arguments remain supported. Older private artwork is preserved;
the incorrect local banner came from 1.2.12 and lacked the pinned backdrop.
Top-right badge wording is restored to Stable Channel/Preview Channel on both
hosts; the grouped selector itself remains Stable/Preview. No release artwork
pin or published asset was changed.


Beta naming (2026-10-23): canonical general-track ID/name are beta/Beta and tags
use -beta.N. GameChannels.FromTag marks old alpha/preview/rc releases as legacy;
they remain repairable in Game versions, outside Choices and Beta candidates.
Old general-preview preference IDs/remembered tracks and the old boolean Preview
flag migrate to beta; named features and unrelated preferences remain intact.
GameChannelPickerPage shows Beta under Preview and retains the feature suffixes.
Old general-track note metadata remains readable without relabeling legacy builds.
Shared UI fixtures check Beta-only candidates, hidden legacy tracks/history,
preference migration and existing grouped selectors on both hosts.

Launcher changelog correction: tools/release/launcher-release.py launcher_notes pages the
published release history and explicitly supplies the highest earlier stable
launcher tag to GitHub's generated notes API. This prevents a game alpha from
becoming the implicit comparison baseline; drafts, launcher previews and later
versions are excluded. Initial launcher notes avoid implicit generation, and
incomplete pagination fails closed. tests/launcher/test_launcher_release.py covers mixed
paginated history, initial releases and the history cap in the existing dual-host
publication test route. No launcher binaries or OS adapters change.

launcher_pr_notes filters generated PR references to merges in the exact Git
range and launcher payload/build paths via launcher_release_path. Game-only,
docs and automation PRs are omitted; mixed launcher/game PRs remain eligible.
File pagination, rename sources and API truncation are validated (the 3,000-file
cap uses the local merge diff). The source comparison link explicitly includes
game history. Offline release fixtures cover filtering, range and complete files.
Mixed PRs touching game runtime/patch/texture source use a neutral launcher label
so their game feature titles do not become advertised launcher features.

Game changelog bootstrap: tools/release/publish-release.py preflight uses the most
recently published earlier ancestor game prerelease (including legacy alpha)
only when publishing the first Stable game and no Stable game exists. Later
Stable notes select the highest earlier Stable ancestor across minor versions;
preview series policy is unchanged. Maintenance branches still need a Stable
ancestor. Launcher tags, drafts, future versions and nonancestor previews are
excluded. tests/launcher/test_publish_release.py verifies baseline selection and generated
notes payload/range through the existing release test route. No host adapters change.

Story branch preview preparation: `0.4.0-story-coop.1` uses channel ID
`story-coop` and display name `Story Co-op Preview`. It follows the existing
clean/pushed branch publisher, optional-texture policy and immutable preview tags.
This version preparation is not publication or native Mac Online acceptance.


Preview packaging follow-up: `Core.AtomicReplace` is shared by metadata,
`GameSessions` records and `GameSettings` writes. The original atomic replacement
runs on every host. Windows retries only IO errors32/33/1175, while both paths
still exist, for at most20 waits of50ms. Other errors, missing paths and
non-Windows failures propagate immediately. No destination delete/copy fallback
is used; existing backup arguments and session WriteThrough flushing remain.
Microsoft documents1175 as retaining both original names;1176/1177 can move or
remove names and are deliberately not retried:
[ReplaceFile](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-replacefilew).
`launcher_updates.cs` covers real locked-file recovery with backup retention,
synthetic1175 recovery, bounded permanent failure and immediate1176 rejection.
Existing download/session/settings suites exercise the shared callers.
Generated preview notes now direct users to Preview, then the named Testing
track, matching the shared launcher UI. `test_publish_release.py` checks this.
## Online companion icon

`IconBuilder.WriteMultiplayer` reuses the launcher/game aperture and supplies a
compact two-player mark in seven transparent icon sizes. Existing launcher/game
render paths are unchanged. `tools/build/build-online-icon.ps1` writes ignored
`build/online-icon` resources; the game icon build invokes it and Online packaging
regenerates/copies `Support/Online/multiplayer.ico`. OnlineTheme applies it to the
browser and invitation popup. No new Mac launcher resource or artwork is needed;
native Mac Online remains deferred. Icon frames, package placement and real Tk
window assignment are checked in `tests/repository/test_game_icon.py`.

## Multiplayer Dock artwork (2026-10-30)

`IconBuilder.WriteMultiplayerPng` renders the same multiplayer vector artwork at
512px for Mac; `build-online-icon.ps1` emits it beside the existing ICO. The Mac
companion consumes that PNG through Tk iconphoto, and packaging requires it.
No separate icon design or launcher setting is introduced. Native Online now
uses the shared browser with a bundled runtime; see multiplayer-ui.md.

## Extended crash report export (in development)

`CrashReports` exports the allowlisted `guest-memory.bin`, `model-tree.bin` and
`diagnostics.json` alongside existing files, with separate bounded size limits.
The Diagnostics page labels the action Export report ZIP and opens the destination
folder after export on both hosts. Evidence availability is separate from root
cause determination. The shared page offers an extended-diagnostics checkbox;
its session-only preference is passed by `GameSettings.StartInfo` through
`TSFP_CRASH_EXTENDED` and resets when the launcher closes. Compatible Windows
capture is implemented; native Mac collection is implemented but requires host
validation and may report process-memory-access-denied under macOS policy. Tests cover
new file inclusion while retaining unknown-file exclusion and bounded exports.

## Complete game language packs (discussion #263)

`GameSettings.LanguagePack` stores en/fr/de/it/es under the existing controls
JSON's `launcher.language_pack` key. The shared `SettingsPage` Audio & language
tab provides one complete-language selector, English by default. Normal draft,
Save/Cancel, concurrent-edit detection and rollback cover this key on both hosts.
`StartInfo` exports `TSFP_GAME_LANGUAGE` after removing inherited overrides and
checks the selected non-English `sounds_{f,g,i,s}.pak` signature before launch.
Imported files are never renamed, copied or rewritten. Both launchers use this
same model/page; NativeHost preserves the language environment setting.

Game manifests advertise `language_packs: true`. Missing/false flags retain saved
preferences but block non-English Save/launch with an update message; English
continues to work with older games. Source builds without BUILD.json are treated
as development builds. Windows package and native Mac build metadata emit the
capability for builds containing platform patch 2310. There are no independent
voice/text selectors. Shared UI contracts exercise every language, return to
English, Cancel/dirty state, unchanged archive bytes, missing/invalid packs,
older releases and conflicting/malformed preferences. Native Mac execution is
pending MAC-127; see STATUS for measured host evidence.

The US-gate repair also requires the shared guest hooks in
src/interface/pc_game_language_guest.h, composed in pc_native_numeric.h.
Correct launcher environment/EEPROM output alone was insufficient on the US
title. The local combined test runtime must be refreshed after this rebuild;
its separate Settings/Saves and linked Data remain intact.

Mac installed packages forward native BUILD language_packs to the top-level
release manifest through package-native-mac.py, alongside auto_display_resolution.
Absent capabilities remain false for older native builds. The portable Mac
package suite exercises the real manifest/archive writer for true/false/missing
flags, with only host binary tools replaced by fixtures. Native loading still
requires Mac execution.

Linux packaged NativeHost verifies all listed Bin hashes before play and sets
relocatable FFmpeg/Online interpreter/script/manifest/handshake paths. Checkout
routing and Mac GPU/runtime selection remain unchanged. Runtime dependency
packaging is separate from the launcher self-contained build.

NativeGamePackageChecks is the shared Mac/Linux fresh/upgrade package verifier.
It exercises the real installer, native hashes, launcher completeness, executable
corruption rejection and personal-file preservation. Mac retains its signature
callback; Linux handles --verify-game-package without opening an interactive UI.

POSIX installation marks exactly Support/Python/bin/python3 and python-real as
executables. The native game-package verifier now starts the installed bundled
interpreter and checks Tk/TLS/crypto imports and certificate trust, catching mode
loss during unpack/install rather than only checking the original staging tree.

Graphics controls passed shared Avalonia UI and Linux adapter tests in an isolated integration with feature/linux-launcher at 80239186; see the graphics guide.

## Supersampling preference

GameSettings and shared SettingsPage expose restart-required 100/125/150/200%
supersampling independently of output resolution and legacy console scale.
pc-graphics.ini reads V1 (100%) or V2 with a sixth index0..3; defaults write V1,
non-defaults V2. Existing settings transactions/concurrent-edit rejection remain.
Model and WPF/Avalonia UI fixtures cover saving/reopening and 200% pixel-cost
guidance. Older games/launchers cannot consume non-default V2 graphics files.

Local multiplayer: GameSettings.PlayerDevice/SetPlayerDevices expose all four
profiles without discarding bindings or unknown fields. Shared SettingsPage
adds Players 2–4 beside the existing Player 1 selector. Validation rejects
reused controllers and a disabled Player 1 before mutating the draft. Settings
still use the existing transaction/concurrent-edit checks. Player 1 alone can
use keyboard/mouse. Native launcher visual validation remains pending.

For legacy non-primary profiles, absent device/profile entries display the runtime's numbered-pad default. Explicit port ordering and xinput aliases are preserved; invalid local-device values fail with an explanatory error before indexing selector labels.

Local multiplayer explains the native profile screen's automatic Start-to-join.
There is no auto-join checkbox or setting; legacy auto_assign_players is ignored.
Manual device assignments remain available. README documents the player-count,
Start-order and profile-selection sequence.

Unassigned device choices are labeled Automatic (legacy JSON none). Presence detection makes these available for joining; this is not a separate opt-in setting.

Linux installed executable modes also preserve the bundled GTK module-query
tool; clean-userspace launcher UI acceptance detects dynamic session libraries
that do not appear in ELF imports. See [Linux release checks](linux-game.md).

Native game-package checks now install into fresh/upgrade paths containing
spaces and Unicode. Linux additionally executes the installed GTK SVG query
helper, checking its executable mode and relocated module closure.

Linux launcher identity: LinuxLauncher.csproj embeds launcher.ico; NativeApplication.ApplyWindowIcon assigns it to startup/main/location windows. Release artwork validation requires the icon, and Linux shared UI tests decode each assigned icon.
Destination free-space checks in Core and diagnostics use TsfpDiskSpace.Available from ImportGame.cs (also compiled into the Windows bootstrap). It probes an existing destination ancestor so POSIX home/SD mounts and symlinks use their own filesystem capacity. Native operation exceptions now open a dialog even on Home; status/log text remains.

Launcher 1.5.1 packages these icon/storage/error-reporting fixes through the
shared Windows/Mac/Linux release workflow; physical Steam Deck acceptance is
still pending. Version and assembly attributes remain synchronized.

NativeApplication.FitLauncher sizes the Mac/Linux main window to the current
monitor working area in logical pixels, reserving decoration space. A uniform
Viewbox keeps the shared 1000x720 layout reachable on small/scaled desktops.
MessageDialog bounds its width and scroll body to its owner. --render-deck and
--render-deck-settings preserve the fitted size for Xvfb visual checks. Shared
UI tests cover 1280x800, 1024x640, 853x533 and desktop geometry.


## Antivirus blocking diagnostics (issue #476)

`AntivirusErrors` in DownloadTransfer.cs recognizes only Windows native errors
225/226 and their HRESULT_FROM_WIN32 IO equivalents. Windows process starts,
helper copies, installed-file copies/backups, hash reads and game/launcher
extraction retain operation paths in AntivirusBlockedException; copy failures
name both source and destination because Windows does not identify the side.
The original exception stays in InnerException, including recovery aggregates.
RecoveryInfo gives antivirus-specific retry/history guidance without calling
access denial or missing files a confirmed detection. Missing startup files
include the application path and conditional quarantine guidance. Bootstrap
startup/update logs retain complete exceptions; helper result files preserve
antivirus details even if transaction recovery also fails. Startup recovery
scrolls long messages; the Windows main UI shows a blocking-error dialog.
Security settings, update validation and transaction/recovery policy are unchanged.

Windows `build-launcher.ps1 -Test` runs the synthetic native/IO error-code,
negative-classification, retry/log/path, long-path layout and preservation checks
in launcher_startup.cs. The existing shared UI suite also checks host scoping:
MACOS/LINUX never interpret Windows numeric error codes as antivirus evidence.
Native host execution and real McAfee detection remain separate acceptance work.

Fullscreen control: SettingsPage retains BorderlessFullscreen's checkbox identity
and staged Save behavior, labels it Fullscreen, and explains windowed/borderless
and next-launch semantics in its tooltip. GameSettings keeps the existing
runtime.conf fullscreen boolean; in-game Window mode Apply/Keep now saves this
same key. No second launcher preference, OS-specific settings model or default
change. See video-options.md for the shared live-window and rollback contract.

## Launcher 1.5.2 release preparation

The shared version and numeric assembly/file attributes advance together to
1.5.2 / 1.5.2.0. Publication still requires the existing Windows, Mac and Linux
workflow checks and all fifteen verified assets. This version-only change
retains update, installation, preservation and optional-texture contracts.
Game 0.5.2 is prepared independently as a Windows/Linux draft, with native Mac
game packaging deferred to the maintainer's Mac at the matching tag revision.

Mac/Linux JsonAdapter writes JSON data with literal '+' axis tokens, matching
the Framework writer. The compact runtime parser does not decode Unicode escapes;
the shared inherited-pad-source regression checks the saved token spelling too.
JSON is used as data/files, not embedded HTML.

Controller deadzones in SettingsPage use eight shared percentage sliders (0..100,
1% steps) with live readouts and accessible names. Only edits update the raw model;
opening the page preserves unrounded legacy values. Each player's movement/aim
sliders share a named PageTheme.Details Expander. Only Player1 starts expanded;
expansion is excluded from Draft() and keeps pending values. The tab is Controls.
Shared UI checks cover defaults, presentation-only toggling, readouts and per-player
persistence. Save/conflict handling and game-side deadzone behavior are unchanged.

[Linux installer/CPU](linux-launcher-architecture.md).

## Windows graphics packaging

`tools/release/package-release.py` requires a Vulkan-enabled Windows CMake cache
and verified `third_party/dxc/receipt.json`, and bundles dxcompiler/dxil plus
their licenses and receipt. Package metadata lists both backends and the default.
The GPU Vulkan loader/driver remains system-owned. See
[Windows Vulkan](../players/windows-vulkan.md).
