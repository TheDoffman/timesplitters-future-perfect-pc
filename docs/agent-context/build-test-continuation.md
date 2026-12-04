# Native release validation: readiness and precision

Patch3065 adds `-ffp-contract=off` to the shared native title target, matching the
separate floating-point operations expected by the guest fixtures. Apple Clang
otherwise fused operations and changed two bounce tilt fields by1.86265e-8:
six single updates differed from two three-tick updates. Disabling contraction
passes the original exact state and sound assertions; tolerances are not widened.
The original-code fixture compiler uses the same flag. Both native build receipts
record `guest_float_contract: off`; confirm the actual guest compile commands.

The POSIX crash fixture faults at its own undefined instruction on ARM64/x64,
keeps compile objects until Mac dSYM generation, and waits for completed report
metadata before advancing to a second watchdog event. Fixed sleep durations and
Darwin `raise()` sampled libc rather than the fixture site. Report counts,
symbols, register/context data, bounds and personal-file guards remain required.

The local real-XMV cadence fixture supports Windows/Linux decoder adapters.
Mac production currently skips XMV when verified FFmpeg headers are absent and
has no dylib loader; merely finding Homebrew headers or private movies does not
enable decoding. That fixture reports the MAC-009 capability skip on Darwin.
Do not infer movie playback from native menu boot or apply this skip to working
Windows/Linux cases. See the backlog for the adapter and movie acceptance work.
See [native isolation and replay](#native-build-isolation-and-replay).

# Build-Test guide continuation

[Main guide](build-test.md).

## Native build isolation and replay

Game0.7.2/launcher1.8.0 preparation requires three game packages/nine assets and
four launcher packages/22 assets. Windows Build routes runtime, display, input
and saves into `build/native-test-settings`, rejects linked fixtures and restores
the caller's environment even on failure. Native checks must not read personal
AppData settings. Controls replay warms SDL pad discovery with
`recomp_bindings_present_mask` before queueing timed mouse input. Cold discovery
was measured at110ms, exceeding the unchanged production100ms stale-motion guard.
Every camera/input assertion remains. Run the native Build checks and the full
publisher suite; this fixture repair does not establish actual gameplay.

## Game release channels and maintenance publication (2026-10-22)

`tools/release/release_channels.py` owns canonical X.Y.Z[-channel.N] package identity and
the minimum launcher 1.3.0. `tools/release/release-version.py` writes an explicitly chosen
VERSION only; no automatic increment/tag/publication. The next Stable source
version is 0.3.2. Both game packagers validate identity before staging and emit
release_channel in BUILD.json. Official packages continue optional texture delivery.

`publish-release.py` defaults to exact origin/main; --branch permits pushed feature
previews and Stable release/ or hotfix/ branches with a published Stable ancestor.
It validates monotonic versions within stable major/minor lines or exact preview
base/channel series. Notes choose an ancestor in that series, falling back to
Stable; unrelated/nonancestor experiments never become a baseline. Channel JSON
records exact source and included/latest published Stable; a missing latest
Stable is disclosed. --notes-file supplies reviewed feature notes for unmerged
branches. Prepared package reuse includes the channel metadata; publication
retains latest=false and existing package/installer/hash/rollback checks.

The release CI scope selects release_channels.py and release-version.py and
existing test_publish_release.py covers their identity, preparation, branch,
hotfix, unrelated-baseline and prepared-retry contracts using fake GitHub.
LauncherSharedUiChecks covers shared channel selection/preferences/metadata;
launcher_versions.cs covers paginated discovery. Run the existing Windows launcher
suite and both-host CI. See docs/project/STATUS.md for measured local results; no runtime game
behavior or generated guest code changed, and no game build/publication is
established by these asset-free checks.

Grouped Preview UI: GameChannelPickerPage.cs uses both hosts' *Page.cs includes.
tests/launcher/launcher_shared_ui.cs covers tracks, Save state and launcher_saves.cs
(sparse backups, update protection, restore failures). Run
tools/build/build-launcher.ps1 -Test. --render-preview uses synthetic tracks.
No game build or publisher/tag-format change is required for this grouping.

Local Windows artwork selection: build-launcher.ps1 resolves explicit image
arguments first, then validates each build/launcher-art PNG against the shared
artwork pin, then uses the existing private legacy fallback if no cached file
exists. fetch-launcher-art.ps1 recovers the pinned banner/backdrop/logo without
executing downloaded code. -RequireArtwork checks the selected resources; normal
local rebuilds now reuse the same verified art as release CI when cached.

Beta publication (2026-10-23): release_channels.identity defaults to history parsing;
publishing=True rejects alpha/preview/rc/legacy suffixes. Version preparation,
both package entry points and publisher preflight enforce that mode. Beta's
canonical identity is beta/Beta; a custom Beta display name is rejected. Historical
identities remain readable for baselines without joining Beta's series. Publisher
fixtures now use beta.N, with explicit legacy rejection/history and independent
Beta baseline tests. Existing generic semantic-version ordering tests still cover
alpha/beta ordering separately from the new publication policy.

## Temporal Uplink regression route

`tests/support/rhi_screen_copy.h` exercises the production GPU screen-copy pass by
copying a saved texture region after clearing the source scene. Run
`python -m pytest tests/graphics/test_rhi_menu_sampling.py -q` on Windows. The shared
runtime patch stack is checked by `tests/repository/test_patch_updates.py`; a native GL
build and live Scotland the Brave Uplink view remain separate platform and
visual validation routes. Replay captures alone cannot verify this effect
because the host copies are not serialized into replay frames.

## Water and impact-spark checks

See [water tests](water-tests.md) for CPU/GPU validation and live limits; see
[spark timing](native-impact-sparks.md) for the original guest regression route.

CI discovers unittest in each owning test folder. Changes to project_paths.py
or conftest.py select all runtime and launcher suites.

[Request CI](kernel-objects.md).

Stage0219 device/name source and contracts use maintained src/runtime and tests/compiler
paths; see [device ownership](kernel-devices.md). Shared CI selects every new portable
contract and actual-header probe. The Windows real-host binding fixture skips on Mac;
that skip does not replace native Mac compilation or title gameplay.

[Unlock migrations](unlock-content.md).

Original sharing bridges and ordinal80 cleanup: [contracts and checks](kernel-sharing.md).

Stage0220 migration models: native-checkpoint, old-controls and old-Mac fixtures
omit0220 together with its0219 prerequisite while constructing historical inputs.
Each complete upgrade explicitly asserts the original sharing include/provider
and ordinal80/16byte cleanup. Full current stacks still include0220. No loader,
patch bytes, runtime behavior, strict warnings or final upgrade checks are weakened.

Online loopback CI synchronization: test_online.py's three-peer handshake waits
for the host's two authenticated latency replies as well as each guest's first
reply, matching its existing assertions. The same four-second deadline, nonce/
credential/replay checks and relay assertions remain. A partial host roster must
not end that wait. This test-only fix changes no transport or runtime behavior.

Original request lifetime/callback prerequisites: [contracts and ABI boundary](request-lifetime.md).

Stage0222: [original driver-call composition and opaque stack payload](driver-call.md).

Driver fault controls must compile under Clang/Werror before runtime rejection:
target expected-pointer weakening retains the expected operand; separate wrong
rollback location/pointer controls retain put. See test_io_target/test_io_call;
unused-mutant compiler errors are fixture failures, never passing fault evidence.

Stage0223: [private request construction and completion delivery](transfer-completion.md).

Stage0224: [host-owned FIFO request scheduling](transfer-completion.md#host-owned-request-queue).

Stage0225: [StartIo callback composition and acceptance](transfer-completion.md#startio-callback-composition); maintained maps include the new provider.

Stage0226: [exclusive waiting membership and device queue mirrors](transfer-completion.md#device-queue-mirrors).

Stage0227: [persistent device queue lifetime and scoped scheduler APIs](transfer-completion.md#persistent-device-queue-lifetime).

Stage0228: [read-only caller-owned request adoption and range lifetime](transfer-completion.md#caller-owned-request-adoption).

Stages0229/0231: [events and targets](transfer-completion.md). Stage0232: [symbolic links](symbolic-links.md).

Stages0233/0234: [routing](guest-paths.md), [original host storage](host-storage.md).

Vehicle mouse coverage: `tests/gameplay/test_mounted_mouse.py` exercises shared
mode `0x400` seat ownership and both host adapter bodies. Its optional supported-XBE
fixture (`vehicle_mouse_guest.c`) runs original seat dispatch, gun update and camera
math, and rejects the old mouse route. This is separate from live mission acceptance;
see [mounted and vehicle mouse contracts](mounted-mouse.md).

The mounted original-vehicle fixture additionally runs 1730E0 track output and
link restoration across camera headings, forward/reverse and steering. Original
CA040 camera coverage now includes nonzero driver pitch; its original custom
ABI saves ESI, while the pitch branch uses other registers as scratch. Existing
zero-pitch ABI expectations remain checked. See [tank controls](mounted-mouse.md).

Stage0235: [original pool imports and native surface retirement](kernel-pool.md).

Stage0236: [original absolute-time codec and guest calendar imports](kernel-time.md).

The0236 upgrade source checker reads UTF-8 explicitly: Windows cp1252 cannot
decode existing bridge box-drawing comments. CI4cb4697c found this fixture-only
error; native calendar source and the accepted game binary do not change.

[Native multiplayer and crossplay validation](multiplayer-ui.md).

[Strings](kernel-strings.md), [RTL](kernel-rtl.md), [formatting](guest-printf.md), [numbers](guest-numbers.md).

[Crash evidence and historical upgrades](build-test-details.md#crash-evidence-and-historical-upgrades).

Crossplay: [acceptance](multiplayer-ui.md#physical-windowsmac-online-acceptance).

Markers: test_ui_layout.py; test_patch_updates.py covers 2290/2291.

Mech/cockpit: test_mounted_mouse.py; [scope](mounted-mouse.md).

Physics: [checks](build-test-details.md#guest-physical-state-regression).

[Story flag and Clang fixtures](build-test-details.md#story-release-flag-regression).

[Languages](launcher.md#complete-game-language-packs-discussion-263).

[2x tests](original-upscale.md).

[Linux release/CI/POSIX](linux-game.md).

[RTL](guest-stack-trace.md), [host policy](execution-host.md), [context](context-execution.md).

GPU asserts stay on; AO logs scene/pixel failures.

Local-player tests: controls-options.md.

### FFmpeg pin (2026-10-31)

`tools/build/fetch-video.ps1` downloads the BtbN month-end build
`autobuild-2026-09-30-13-08/ffmpeg-n8.1.3-9-g29e619e767-win64-lgpl-shared-8.1.zip`
(SHA-256 `3e47bda1…6811a`, also recorded by `tools/release/package-release.py`). The
previous pin named BtbN's daily-rebuilt `latest` asset; month-end builds are retained. Without
`third_party/ffmpeg/include` the runtime builds without `XMV_HAVE_FFMPEG`
(no XMV movie playback), so fetch FFmpeg before a release build.

A `--local-preview` package of a compile-only (unsealed) build gets its
`Support/Online/network-build.json` stamp written into the staged copy only
(`local_preview: true`); `build/windows/generated` stays unsealed and
BUILD.json keeps `network_sealed: false`.

## Controller profile guards

`test_controller_profile.py` now executes the real native key/pad guards and
runtime key dispatcher, requiring neutral gameplay keys during freecam while
raw camera keys remain held. Its shared sampler fixture tests blocked/resumed
automatic and assigned pads for both host defines. Existing parser, ownership,
disconnect and focus cases remain; its current shared settings action constants
are included explicitly. The suite already runs in runtime-patches CI, alongside
the Developer Tools flight/mouse fixture. Patch-order tail gains2630 after2620.
Stage0236: [original absolute-time codec and guest calendar imports](kernel-time.md).

The0236 fixture reads UTF-8 for bridge box-drawing comments (CI4cb4697c);
native calendar source and the accepted binary are unchanged.

## Linux ARM64

Linux ARM64: `tools/build/build-native-linux-arm64.py` cross-builds using the pinned Steam Runtime 4 sysroot, ARM64 DXC and decoder-only FFmpeg. Setup prepares the runtime before revision checks; all builds apply the complete patch ledger. pkg-config searches only target dependencies. `tests/gameplay/test_linux_arm64.py` executes the Linux register adapter/device policy and checks fresh/incremental orchestration and checksum rejection. Native ARM64 execution is separate from cross compilation. See [Linux integration](linux-game.md).


The Linux-only protected-page test also cross-compiles the existing ARM64 fixture with the actual arena/alias services and Linux ucontext, then runs under qemu-aarch64 when available. It skips without native ARM64 or that explicit tool pair. The portable context test still runs on MSVC. DXC setup always verifies/replays the pinned package even if old headers exist.

The rolling DXC mirror removed build -1; its archived bytes retain the original donor SHA256. Build -2 requires GLIBC_2.43 and cannot replace it against this sysroot (GLIBC_2.41). The pin uses the archived -1 and HTTPS.

ARM64 setup also installs/verifies the shared SPIRV-Cross pin required by current main's OpenGL backend. Both Vulkan and OpenGL compile; the receipt records both, matching x64 source policy.

Steam Runtime 4 omits GTK3 development files. `config/build/linux-arm64-gtk.json` pins the Debian 13 ARM64 GTK/AT-SPI/epoxy build overlay by package URL/version/SHA256. Setup uses dpkg-deb extraction into the private sysroot only, without host installation or maintainer scripts. The target still needs compatible distro runtime libraries.

The portable ARM64 regression file is also registered in runtime-suites.json so Windows and Mac PR shards run it alongside the Linux foundation job. The corrupt-sysroot fixture supplies a sufficient free-space observation to isolate checksum rejection from CI disk availability.

The portable MMIO fixture computes the bounded device-array offset before pointer addition. This keeps intermediate pointers inside the array under UBSan; production adapter code is unchanged. Clang sanitizer acceptance is part of the normal compiler fixture path.

The simulated Linux context typedefs use fixture-private names after real standard headers load. Darwin stdlib includes native signal/context declarations; these remain separate from the simulated Linux ABI so the same production-adapter fixture compiles on Mac.
