## MapMaker Preview0.8.0-mapmaker.2 preparation (2026-12-01)

The user requested a replacement current MapMaker Preview for Windows/Mac/Linux. Version0.8.0-mapmaker.2 uses the existing `mapmaker` channel and includes the reported UI repairs, aligned map-transfer send windows and the current launcher1.8.3. All nine matching platform assets must be uploaded and verified while the release is a draft before publication with prerelease=true and latest=false. It supersedes0.8.0-mapmaker.1 as the track's update candidate while published historical tags/assets remain immutable. Player notes: `notes/v0.8.0-mapmaker.2.md`. Source preparation is not publication or complete native editor acceptance.

# Game releases: Stable and named previews

The next Stable release is **0.7.2**, the maintenance scope selected by the user
on 2026-11-27. It includes online reconnect, Uplink/color, marker and terminal
input fixes since 0.7.1. Publish independent launcher **1.8.0** first through the
official four-platform workflow and verify its22 assets, then prepare the game
draft with all nine Windows x64/Mac ARM64/Linux x64 assets. Linux ARM64 game
support remains a developer source build. Source preparation is not publication
or proof of complete platform/gameplay acceptance.

[Discord release notifications](discord-announcements.md): Stable and previews post to release-updates; announcements is for team posts.

[Back to the README](../../README.md) | [Launcher releases](launcher-releases.md)

Game and launcher versions are independent. Windows packaging and native
Mac/Linux packages require the same clean source revision. The local publisher
supplies Windows assets; matching native assets and host acceptance remain
separate work. Keep issues open until the release containing their fixes is live.

Historical Online multiplayer preview **0.7.0-beta.1** was published for all three
platforms in **Preview -> Beta**. Preserve that immutable release; it is not the
new Stable0.7.0. See [beta scope](online-beta.md), current
[player instructions](../players/multiplayer.md) and [evidence](../project/STATUS.md).

## MapMaker Preview publication (2026-11-29)

Published [MapMaker Preview **v0.8.0-mapmaker.1**](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/tag/v0.8.0-mapmaker.1)
from `feature/mapmaker-upstream` at `c9b9b6d312bb92eda9299a1996cf227a28c3b5bb`.
This uses the existing **Preview > MapMaker** named track. Stable stays on its
published release and does not automatically select MapMaker. The user's chosen
workflow is the existing in-place channel switch: saves/settings remain shared,
normal backup/rollback rules apply, and there is no new separate installation or
copied-save policy. Back up saves before testing and before returning to Stable.
Use the version selector to switch back through the usual confirmation.

Player notes: [v0.8.0-mapmaker.1](notes/v0.8.0-mapmaker.1.md). The version was
checked against the public release catalog before publication. Matching native Mac ARM64 and Linux x64 ZIP/SHA/BUILD assets were added on
2026-11-30 from the same immutable source tag. Native packages remain experimental;
complete editor/physical input/public WAN acceptance remains incomplete. MapMaker requires installer1.8.1+; the normal channel update installs bundled
Preview launcher1.8.2-mapmaker.1 for its new controls. The portable ZIP is an
alternative. Exact-version/game-only installation can preserve an older launcher. No Stable launcher
assets were replaced. Clean source, the full regression suite, launcher tests,
exact-ZIP fresh/upgrade installation, portable Online checks and package integrity
passed for the original Windows publication. Native checks and remaining gaps are
recorded separately. The release contains all nine Windows/Mac/Linux ZIP, checksum
and BUILD assets.
Mac requires macOS27+ (installed Tcl/Tk/tommath), Linux glibc2.39+.
See [native acceptance](../project/STATUS.md#mapmaker-native-packages-and-mac-mini-acceptance-2026-11-30). Its tag
is pinned to the tested commit; use a new Preview version for changed builds.

Do not merge the feature into Stable merely to publish its Preview. Named
previews publish from their selected feature branch and remain prereleases with
latest=false. A local test package is prepared through make-local-release.py;
it is not a substitute for the public publisher's clean-source checks.

## Versions and channels

| Purpose | Example tag | Channel | GitHub status |
| --- | --- | --- | --- |
| Stable game | `v0.3.2` | `stable` | Regular release, never Latest |
| Maintenance fix | `v0.3.3` | `stable` | Regular release, never Latest |
| Beta testing | `v0.4.0-beta.1` | `beta` | Pre-release |
| Named feature test | `v0.4.0-story-coop.1` | `story-coop` | Pre-release |
| Launcher | `launcher-v1.3.0` | Independent launcher updates | Stable launcher owns Latest |

Choose the intended version explicitly. Patch increments are fixes/maintenance;
minor increments are new features; major increments are deliberate compatibility
or project milestones. Before 1.0 the port remains experimental: document save,
settings and multiplayer compatibility in each release. Stable means the default
supported game channel, not a claim of complete original-game fidelity.

A preview's base number is its intended future release. Both a co-op branch with
recent main fixes and one without them can use `0.4.0-story-coop.1`; the commit
and notes identify their actual contents. Once published, the next changed build
is `.2`. New general tests use `beta.N`; the track is always named **Beta**. Named
feature tests keep their own suffixes, such as `story-coop.N`. New alpha,
preview and rc suffixes are rejected by version preparation, packaging and
publishing. Historical versions remain readable for exact-version history and
repair, and are excluded from Beta update selection.

Stable hotfixes such as `0.3.3` are not blocked by a published `0.4.0-story-coop.8`.
Ordering is checked within the stable major/minor maintenance line, or within a
preview's exact base version and channel. Independent experiments never compete
for the same update candidate. Prefer merging relevant Stable fixes into each
feature branch before a public test. If a feature slips to another target minor,
start the new series there and retain the original published tags.

## Prepare the version and source

Start independent release-tooling changes from main. For ordinary Stable game
releases merge the intended changes and VERSION into main. A release must have a
clean checkout exactly matching its pushed origin branch. No uncommitted game
changes or dirty source receipts are accepted.

```powershell
# Explicitly choose a version; this edits VERSION only, without publishing.
.\.venv\Scripts\python.exe tools/release/release-version.py 0.3.2
# Review and commit VERSION with the intended changes through a PR.
```

For an urgent fix after main has moved ahead, create `hotfix/0.3.3` from the
`v0.3.2` tag, apply the fix, prepare VERSION `0.3.3`, review and push the branch.
Stable publication accepts main, or an explicitly selected `hotfix/` or
`release/` branch descending from a published Stable release. Merge the fix back
into main through a PR; do not replace main's development VERSION with an older
maintenance version. The local publisher checks provenance and ancestry; normal
repository review/branch protection still applies.

Feature previews may publish an explicitly selected pushed branch without
merging unfinished work into main. On that branch:

```powershell
.\.venv\Scripts\python.exe tools/release/release-version.py 0.4.0-story-coop.1
# Review, commit and push VERSION plus the intended feature changes first.
.\Publish-Release.ps1 -Branch story-coop -ChannelName 'Story Co-op Preview' -PrepareOnly
```

Channel IDs are lowercase letters/digits/hyphens, start with a letter, and are at
most 40 characters; preview counters start at 1 without leading zeros. Display
names may vary independently and are limited to 80 printable characters. A custom
name is specified on each invocation. The tag, package and channel ID must agree.

For general Beta testing, prepare `0.4.0-beta.1` on the intended pushed branch:

```powershell
.\.venv\Scripts\python.exe tools/release/release-version.py 0.4.0-beta.1
# Review, commit and push the version and intended changes first.
.\Publish-Release.ps1 -Branch beta-testing -PrepareOnly
```

This appears as **Preview -> Beta**. Repeat the same branch argument without
`-PrepareOnly` to publish after reviewing the package and notes. Beta's display
name is fixed; `-ChannelName` customizes named feature tracks only.

## Build, inspect and publish

Game 0.5.0 includes a Linux x64 package on Stable, with experimental platform
support. Build it from the same clean source with `--release-media` and use
`tools/release/package-native-linux.py --version v0.5.0` after the native and
launcher checks. Retain its dependency source audit, actual launcher minimum and
optional-texture policy. Verify the clean-userspace package and isolated gameplay
checks in [Linux acceptance](../development/linux-acceptance.md); publish the
remaining native desktop GPU/Wayland/controller/Steam Deck gaps explicitly.
Attach the verified Linux ZIP, checksum and BUILD receipt alongside Windows/Mac,
then verify all nine assets and combined platform metadata before publishing.

The complete regression suite uses up to four workers and reuses successful
compiler environment setup. No cases are omitted. Use `-TestWorkers 1` for a
serial diagnostic run, or `-TestWorkers N` to set the worker count. Any test or
worker failure still stops packaging. See [measured timings and safeguards](../development/release-performance.md).

Use the existing checkout, pinned upstream/dependencies and supported US Xbox
data. Validate its executable before generation/game validation. Keep personal
saves and settings intact. Check free space before a full build/package.
Install GitHub CLI and authenticate outside automated validation if necessary.

For main's Stable release:

```powershell
git switch main
git pull --ff-only origin main
.\Publish-Release.ps1 -PrepareOnly
# Review build/releases/<package>.notes.md and the package/receipts.
.\Publish-Release.ps1
```

For a named preview, repeat the same branch and display-name arguments when
publishing the prepared package:

```powershell
.\Publish-Release.ps1 -Branch story-coop -ChannelName 'Story Co-op Preview' -NotesFile logs/story-coop-release.md -PrepareOnly
.\Publish-Release.ps1 -Branch story-coop -ChannelName 'Story Co-op Preview' -NotesFile logs/story-coop-release.md
```

For the maintenance example use `-Branch hotfix/0.3.3`. `-Draft` uploads a draft
instead of making it public. `-PrepareOnly` creates no tag or GitHub release.

The publisher validates the full patch stack, rebuilds Release with native checks,
runs Python tests, verifies package hashes/manifests and exercises the production
launcher installer with disposable fixtures. It checks preservation of game data,
saves, settings and textures and tests the bundled Online runtime. Existing
prepared packages are reusable only for the exact commit, repository, version and
channel metadata; changed assets or a moved origin branch stop publication.

Publish **launcher 1.3.0 or newer for both Windows and Mac first**. The game
publisher checks that a compatible stable launcher with both ZIPs is already
published. Launcher 1.3.0 separates game channels from launcher self-updates;
older launchers' Preview selector includes unrelated experiments.

Publication pins the exact tested tag, creates a draft, uploads the ZIP, checksum
and BUILD receipt, verifies asset names/sizes, then publishes. Game releases
always use `--latest=false`; only previews set `--prerelease`. Tags/assets are
never overwritten or moved. If upload fails, inspect its draft before retrying;
the game publisher refuses an existing draft/release instead of replacing it.
Keep recovery/provenance records and use a new version for changed published code.

The local publisher currently builds/uploads the Windows game ZIP. The native
Mac packager produces a matching versioned package from the exact existing tag
and matching native build revision, with the same channel identity in BUILD.json.
Attach only verified Mac assets/checksums for that tag. A missing Mac package
means that release is unavailable on Mac; never substitute another channel's
package. Windows validation does not establish Mac runtime acceptance.

## Release notes and provenance

Follow the shared [player-facing release notes rules](release-notes.md). Before
preparation, commit `docs/release/notes/v<version>.md` with reviewed Before/Now
explanations, or select an equally reviewed file with `-NotesFile`. A PR title
list or a known-issues-only file cannot replace the explanation of the changes.
Missing or incomplete notes stop preparation before a build or package reuse.

Stable notes compare against the highest earlier published Stable game ancestor,
even across minor versions. For the first Stable game release only, when no
Stable game has been published, use the most recently published earlier game
prerelease that is an ancestor. Thus `v0.3.2` compares against
`v0.3.1-alpha.2`; subsequent Stable releases compare against Stable releases,
even if newer previews exist. Launcher releases and drafts are never candidates.
Preview notes compare against the highest suitable ancestor in the same release
series, falling back to an ancestor Stable release. Nonancestor commits cannot
become a baseline. A maintenance branch still requires a published Stable ancestor.

Below the reviewed explanations, the publisher links merged game-related PRs
from the exact commit range as references.
Launcher-only, documentation-only and release housekeeping PRs are excluded.
Feature-branch work may not have a merged PR: use `-NotesFile` to supply reviewed
Markdown describing the changes, known issues, test steps and compatibility.
The file is limited to 64 KiB. Notes are regenerated on every invocation; review
them before publication. Missing PR metadata fails rather than guessing.

A hidden `tsfp-release` JSON comment declares schema, channel ID/name, minimum
launcher, source branch/commit, initial package platforms, included Stable
ancestor and latest published Stable at preparation time. If a preview omits the
latest Stable release, visible notes say so. This proves ancestry of published
Stable releases, not inclusion of every unreleased main fix. BUILD.json records
source/package provenance and the canonical version-derived channel identity.
The launcher validates tag/channel agreement and hides the metadata from displayed
notes. Legacy releases without metadata remain installable.

Promoting work to Stable uses a new suffix-free version and fresh validation;
never turn an existing preview tag into Stable or rename its ZIP. A preview alone
does not reserve its target minor release for that feature.

## Launcher behavior and recovery

Fresh installs default to Stable. The top-level **Update channel** has only
**Stable** and **Preview**. Selecting Preview reveals **Testing track**, containing
**Beta** and published named features such as **Story Co-op**. The
launcher remembers the track when switching through Stable; checks stay within
the selected track. Beta releases use `-beta.N` and channel ID `beta`; named
feature IDs remain unchanged. Old Preview/general-preview preferences migrate
to Beta, preserving the remembered named feature when present. Historical alpha
and `-preview.N` releases stay in Game versions without being relabeled Beta.
This migration never opts the launcher itself into test updates. Launcher self-updates remain Stable unless a
separate explicit launcher preview preference is configured.

Select **Stable** and confirm **Switch game channel** to return from a newer
preview to the available Stable game. Same-channel checks never automatically
downgrade. **Game versions** remains available for exact-version comparisons;
installing a version also records its channel. An unavailable/withdrawn channel
stays selected without silently switching to another experiment or Stable.

Switching replaces the game runtime while preserving saves, settings, imported
data and installed textures. Test releases currently use the existing save
location: back up saves before testing or use a separate portable installation
with its own saves. No automatic save conversion or compatibility guarantee is
provided. State multiplayer version compatibility in each preview's notes.

## Optional textures and local packaging

Official game ZIPs omit enhanced textures. Ordinary source builds and publishing
need no texture LFS hydration. Players opt into the separate pack through the
shared launcher; updates, repairs and rollbacks preserve installed/custom packs.
Do not remove a pack because a new game ZIP omits it.

```powershell
.\.venv\Scripts\python.exe tools/release/package-release.py
```

This creates a versioned ZIP/checksum under build/releases using default settings,
without game data or personal files. It requires the matching successful Release
build and includes the portable Online/Python dependencies and licenses. An
explicit `--with-textures` offline bundle is separate from official publishing;
audit/hydrate its assets and preserve the 6 GiB pack budget. Optional pack
publication follows [the texture guide](../textures/textures.md), including hash/LFS checks.

## Issue-form versions and validation

Published game tags (`v...`) and launcher tags (`launcher-v...`) are refreshed in
the bug form by **Issue form versions**. Drafts and unshipped source bumps are
excluded; Stable and preview versions remain available. Required inputs remain
empty text fields. The workflow proposes reference-list updates through a PR;
it does not push to main. Launcher publication dispatches it explicitly because
GITHUB_TOKEN-created release events do not start another workflow.

Local checks use simulated GitHub and disposable data; they never publish:

```powershell
.\.venv\Scripts\python.exe -m pytest tests/launcher/test_publish_release.py tests/launcher/test_native_mac_package.py tests/launcher/test_launcher_release.py tests/repository/test_ci_runtime_scope.py -q
powershell -NoProfile -File tools/build/build-launcher.ps1 -Test
```

The release CI suite includes publisher/version/channel checks; both launcher
hosts run shared channel-selection/preferences/metadata fixtures. Run native Mac
launcher/package/lifecycle checks on macOS. A source version change requires no
gameplay test by itself; publishing still runs the actual build/package gates.

## Explicit repair of an existing preview

Normal publication refuses existing releases and never moves a published tag.
Only when a user explicitly requests replacing an existing preview, use the
Python publisher's `--replace-existing` mode with the same `--branch`,
`--channel-name` and reviewed `--notes-file` arguments. First run it with
`--prepare-only`, review its new assets/notes, then repeat without that switch.
This mode rejects Stable, drafts and immutable GitHub releases. It requires a
new, clean, pushed source commit and runs the full normal validation pipeline.

Retain the old release's three published assets and receipt locally for recovery
before recycling the ordinary output names. The prepared replacement receipt
pins the old release identity, notes and asset hashes; concurrent edits stop the
repair. Publication temporarily drafts the release, updates its tag to the
verified source commit, replaces the three exact assets, verifies uploaded
sizes/digests/source, and republishes the same release ID/URL without becoming
Latest. Unexpected assets are preserved by refusing the operation. A failure
after drafting leaves the release hidden for manual inspection/recovery; never
blindly repeat or overwrite an uncertain result.

Explain the correction and repack date in the release notes. Already-installed
copies with the same version will not be selected as a newer update; users must
reinstall the corrected package (preserving Data/Settings/Saves/Textures) or use
a launcher repair route verified to fetch the current assets. Do not claim
same-version clients update automatically. This exception does not authorize
replacing other releases, moving unrelated tags or publishing a launcher.
