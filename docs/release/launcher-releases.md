## Launcher 1.8.5 preparation (2026-12-02)

The user authorized a new launcher release for the Steam Deck update failure.
Use the next unused Stable version, 1.8.5, with the legacy Linux package fix
from PR642 and the launcher Communications controls from PR641. Reviewed notes:
`notes/launcher-v1.8.5.md`. Publish from merged main through the four-platform
workflow and verify all22 assets and Latest download aliases. Published1.8.4
is immutable. This supersedes earlier next-version selections below; game
versions/channels remain independent. Physical Deck acceptance is still pending.

## Launcher1.8.4 preparation (2026-12-01)

The user selected1.8.4 for the explicit offline session merged in PR639. Stable
1.8.3 is already published; never alter that release. Notes are
`notes/launcher-v1.8.4.md`. Publish from the merged default-branch version through
the four-platform workflow and verify all22 assets plus Latest/download aliases.
This supersedes the earlier next-version selections below. Game versions,
selected tracks, original data, saves and settings remain independent.

## Launcher1.8.3 preparation (2026-12-01)

The next Stable launcher is1.8.3. It names the installed game on offline setup completion and rechecks actual runtime files before finishing setup. The reviewed player notes are `notes/launcher-v1.8.3.md`. This supersedes the previous next-version selection below;1.8.2 is already published. Publication must use the four-platform workflow from the merged default-branch source and verify all22 assets before making the release Latest. The Stable game and Preview > MapMaker remain separate.

# One launcher release for Windows, Mac and Linux

The next Stable launcher is **1.8.2**, selected for publication on2026-11-30.
It adds automatic game/Preview checks and MapMaker launcher controls while keeping
main's newer console/focus/status fixes. Reviewed notes: `notes/launcher-v1.8.2.md`.
Publish through the four-platform workflow after its focused launcher-only PR
reaches main, then verify all22 assets. Game Stable0.7.2 and the opt-in MapMaker
Preview remain independent; their published binaries/tags are unchanged.

Earlier Stable launcher **1.6.0** included shared
audio/control settings, independent deadzones and texture/update-notice support.

Stable launcher **1.5.2** is published for Windows, Mac and Linux, including
clearer Windows startup/update error reporting, the shared Fullscreen setting
label and the Developer Tools shortcut warning. The three-host publication
workflow passed and verified all fifteen assets before making it Latest.

The **Launcher release (Windows + Mac + Linux)** workflow builds Windows x64,
Apple Silicon Mac and Linux x64/ARM64 launchers from the same source revision and shared version.
It publishes all four packages in one GitHub release only after all four native jobs pass their
launcher regressions and package checks. Each installed launcher selects its own
platform's update manifest. Game releases remain independent. [Game Stable and named preview channels](releasing.md) do not control launcher self-updates. Publish stable launcher 1.3.0+ before publishing games using the new channel strategy.

## Linux installer assets

The architecture-aware change extends the workflow to four packages: Windows
x64, Mac ARM64, Linux x64 and Linux ARM64, tested on matching native runners.
One `TimeSplitters-Install-Linux.sh` download chooses the Linux CPU and opens the
current launcher after verified installation. The release also keeps both Linux
ZIPs for manual installation. Four sets of versioned package/checksum/update/
build metadata, four ZIP aliases and the installer/checksum total **22 assets**.
All must verify before publication. The fifteen-asset records above describe
historical three-platform releases.

Launcher1.8.0 introduced the published installer and the README links to its
live download. Choose a new unused version and review player-facing notes for
subsequent updates; never overwrite an existing release.
An ARM64 launcher can only offer ARM64 game releases that have actually been
published; it cannot make an x64 runtime compatible with ARM64.

## Publish an update

Write and review `docs/release/notes/launcher-v<version>.md` with the version
change, following the shared [release notes rules](release-notes.md). Explain
the previous problem/limitation and the new behavior for each launcher change.
The publishing workflow rejects missing or incomplete notes before building;
publication also checks before creating a tag/draft. PR references follow the
reviewed explanations. Validation-only builds do not require publication notes.

1. Change `LauncherVersion.Value` in `tools/launcher/LauncherVersion.cs`, plus its
   assembly/file attributes, to a new unused version. Keep the attributes numeric
   (`X.Y.Z.0`); a preview may use `X.Y.Z-beta.1` for `Value`.
2. Merge that change and the desired launcher updates into `main` through a PR.
3. In **Actions → Launcher release (Windows + Mac + Linux) → Run workflow**, select `main`,
   enable **publish**, and run it once. The workflow creates `launcher-vX.Y.Z` at
   the tested commit and publishes all four packages. There is no separate native release
   step and no locally installed SDK or artwork needed on the maintainer's device.

Alternatively, push a `launcher-vX.Y.Z` tag on the merged commit. Its version must
match the source, and the commit must be contained in the default branch. Do not
create a separate manual GitHub release for that tag: let the workflow own its
draft and upload sequence. GitHub's standard Actions token supplies publication
access; no personal access token is needed.

Leave **publish** off for a build/test run with downloadable Actions artifacts.
Relevant launcher PRs run this validation automatically, with no publication
credentials. Windows is built first so all native jobs receive the same original
artwork and newly generated shared icon. Mac uses the pinned SDK and locked NuGet
dependencies. Source artwork remains ignored; `config/build/launcher-artwork.json` pins
the archive and three embedded PNG checksums from the existing Windows release.
The artwork extractor reads that assembly in reflection-only mode. Changing art
requires updating those shared pins after the new assets are available.

## Published assets and failure handling

New releases contain one versioned ZIP and one direct-download alias per platform,
four SHA-256 sidecars, four build receipts and four update manifests, plus the Linux
installer/checksum (twenty-two assets):

- Windows: `launcher-update.json`, selecting `windows-x64`.
- Mac: `launcher-update-macos-arm64.json`, selecting `macos-arm64`.
- Linux: `launcher-update-linux-x64.json`, selecting `linux-x64`.
- Linux ARM64: `launcher-update-linux-arm64.json`, selecting `linux-arm64`.

The workflow verifies internal manifests, archive hashes, permissions, source
receipts and uploaded GitHub digests before publishing. Failed builds leave no
release; failed uploads leave a draft that can be resumed. Published assets and
tags are immutable: fixes require a new version.

Stable launcher releases become **Latest**. README buttons download the matching
`TimeSplitters-Launcher-windows-x64.zip`, `TimeSplitters-Launcher-macos-arm64.zip`
or `TimeSplitters-Launcher-linux-x64.zip` / `TimeSplitters-Launcher-linux-arm64.zip`
through GitHub's `/releases/latest/download/` route. A separate link opens release
notes and checksums. Previews do not replace Latest.
Versioned ZIP names and update manifests retain their existing format, so
installed launchers can still discover, verify and repair their matching package.
Aliases are uploaded from the verified versioned ZIP paths without creating
local copies. Stale aliases in build folders are ignored. Both public ZIP names
have identical bytes and SHA-256 digests; the versioned checksum sidecars also
verify the aliases. All22 assets must verify before a draft becomes public.

Publication explicitly refreshes the issue-form version workflow because releases
created using `GITHUB_TOKEN` do not trigger its release event.

Generated changelogs explicitly compare against the highest earlier published
stable `launcher-vX.Y.Z` release, including for launcher previews. Game tags,
drafts and launcher prereleases cannot become the baseline. Release history is
paged; incomplete history stops publication. With no previous stable launcher,
the notes describe an initial launcher release without an unrelated comparison.
The publication job checks out full Git history and tags so the changelog can
inspect that range. A successful build job does not supply history to this job.

The change list includes only merged PRs in that commit range touching launcher
source, packaging, artwork/SDK pins or embedded default controls. Game-only,
documentation-only and issue/release housekeeping PRs are excluded. Mixed PRs
remain included when they change launcher inputs.
Mixed PRs touching game source, patches or texture assets use the neutral
"Launcher updates" label instead of advertising a game feature in their title.
Changed-file lists are paged and checked for completeness, including renamed paths. The full source comparison
link is explicitly labeled because GitHub's compare view also shows game changes.

The Mac target is ARM64, not Intel. The app retains its existing ad-hoc signing;
Developer ID signing/notarization and clean-machine Gatekeeper acceptance remain
separate delivery work. This workflow releases the launcher only; native game
packages and original game data are not bundled. CI package tests use disposable
fixtures and never use personal saves or settings.

## Mac application signing and the v1.2.19 migration

The Mac builder signs nested native libraries, then the completed application
bundle, using a local ad-hoc identity. It strictly verifies the complete signature
before generating file hashes. The release manifest includes the canonical
`TimeSplitters Launcher.app/Contents/_CodeSignature/CodeResources` seal. Mac CI
also verifies the extracted/installed app, rejects a missing seal and a changed
Info.plist, then verifies the repaired bundle before accepting the package.

This fixes a packaging gap in v1.2.19: the executable was ad-hoc signed but the
assembled .app was not sealed. Direct executable tests did not check Finder's
bundle signature. An intact ZIP or a successful command-line launch therefore
was not evidence that a downloaded app would pass macOS launch assessment.

Ad-hoc signing does not establish an Apple Developer ID or notarization. A browser
download can still be blocked by Gatekeeper. Do not claim a warning-free install,
notarization or clean-machine acceptance from `codesign --verify` alone. Never
remove quarantine or disable Gatekeeper in the build, updater or automated tests.
Developer ID signing and notarization require separate credentials/setup.

**One-time Mac migration:** v1.2.19's updater rejects the newly required signature
file. Users of that version must manually install the first corrected Mac package;
its automatic updater cannot perform this transition. Close the launcher, keep
the existing game installation, saves, settings and ISO, and replace only
`TimeSplitters Launcher.app` and `Support/Launcher/manifest.json` with the corrected
release's copies. Subsequent corrected versions accept and preserve the seal.
Windows update layout/discovery is unchanged. Release notes must disclose this
Mac migration; do not replace the immutable v1.2.19 download in place.
