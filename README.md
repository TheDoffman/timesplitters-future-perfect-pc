<p align="right">
<a href="https://ko-fi.com/thedoffman"><img src="docs/assets/ko-fi.png" alt="Support the project on Ko-fi" title="Support us on Ko-fi" width="40" height="32"></a>
<a href="https://discord.gg/hFkfcCUm56"><img src="docs/assets/discord-community.svg" alt="Join the TimeSplitters: Future Perfect Recomp Discord community" title="Join our Discord community" width="32" height="32"></a>
</p>

<div align="center">

<a name="timesplitters-future-perfect"></a>

# TimeSplitters: Future Perfect Recomp

Keyboard & mouse · 4K & ultrawide · Custom controls · Online multiplayer

Choose your platform to download the launcher.

<table>
  <tr>
    <td align="center" valign="top" width="33%">
      <h3>Windows</h3>
      <p>Windows 10/11 &middot; x64</p>
      <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-windows-x64.zip"><img src="docs/assets/download-windows-launcher.svg" alt="Download the Windows x64 launcher" width="240" height="45"></a>
      <p><sub>Launcher ZIP</sub></p>
    </td>
    <td align="center" valign="top" width="33%">
      <h3>macOS</h3>
      <p>Apple Silicon &middot; M1 or newer</p>
      <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-macos-arm64.zip"><img src="docs/assets/download-mac-launcher.svg" alt="Download the macOS Apple Silicon launcher" width="240" height="45"></a>
      <p><sub>Launcher ZIP</sub></p>
    </td>
    <td align="center" valign="top" width="34%">
      <h3>Linux</h3>
      <p>Linux launcher &middot; x64 / ARM64</p>
      <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Install-Linux.sh"><img src="docs/assets/download-linux-launcher.svg" alt="Download the Linux launcher installer" width="240" height="45"></a>
      <p><sub>Installer detects your CPU &middot; Python 3 required</sub></p>
      <p><sub>Manual ZIPs: <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-linux-x64.zip">x64</a> &middot; <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-linux-arm64.zip">ARM64</a></sub></p>
      <hr>
      <p><a href="docs/development/linux.md#linux-arm64-developer-build"><strong>ARM64 game &middot; Build from source</strong></a><br><sub>Experimental &middot; No prebuilt game package yet</sub></p>
    </td>
  </tr>
</table>

<sub>Latest stable launchers: Windows/Mac ZIPs and the Linux installer &middot; <a href="https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest">Release notes &amp; checksums</a></sub>

**[Install & play](#start-playing)** · [Launcher guides](#guides--support) · [Multiplayer](docs/players/multiplayer.md) · [Build from source](docs/development/building.md)

<sub>Windows 10/11 x64 · Native Apple Silicon Mac · Linux x64 · Experimental port · Supported US Xbox game required</sub>

</div>

**Latest Stable releases:** [Game 0.7.2](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/tag/v0.7.2)
and [launcher 1.8.0](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/tag/launcher-v1.8.0).
The launcher has a redesigned home screen, guided setup and a Linux installer.
Online Arcade hosting and joining are available through the game's **Multiplayer**
menu on all three game platforms. Update the launcher and game before playing together.

<table>
  <tr>
    <td width="50%"><a href="docs/assets/gameplay-story1.jpg"><img src="docs/assets/gameplay-story1.jpg" alt="Dual-wielding weapons on an orange battlefield beneath an exploding aircraft" width="100%"></a></td>
    <td width="50%"><a href="docs/assets/gameplay-story2.jpg"><img src="docs/assets/gameplay-story2.jpg" alt="Fighting a burning helicopter from a moving train in story mode" width="100%"></a></td>
  </tr>
  <tr>
    <td width="50%"><a href="docs/assets/gameplay-arcade2.jpg"><img src="docs/assets/gameplay-arcade2.jpg" alt="Defending a cyan-lit compound alongside robots in an Arcade match" width="100%"></a></td>
    <td width="50%"><a href="docs/assets/gameplay-arcade1.jpg"><img src="docs/assets/gameplay-arcade1.jpg" alt="Exchanging laser fire across a neon nightclub in an Arcade match" width="100%"></a></td>
  </tr>
</table>

<p align="center"><sub>In-game screenshots as of v0.3.2</sub></p>

> [!IMPORTANT]
> You need your own supported **US Xbox ISO or extracted game data**. Import it through the launcher.
> Original game files are not included. No platform version needs an emulator.

<a name="start-playing"></a>

## <img src="docs/assets/icon-play.svg" alt="" width="24" height="24"> Start playing

Windows, Mac and Linux x64 use the same installation steps:

| Step | Installation |
| :---: | --- |
| **01** | **Download the launcher:** [Windows x64](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-windows-x64.zip), [Mac (Apple Silicon)](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Launcher-macos-arm64.zip), or the [Linux installer](https://github.com/TheDoffman/timesplitters-future-perfect-pc/releases/latest/download/TimeSplitters-Install-Linux.sh). The download starts directly; you can also use the buttons above. |
| **02** | **Extract and open.** Extract the whole ZIP to a writable folder. On Windows, open **TimeSplitters Launcher.exe**, keeping `Bin` and `Support` with it. On Mac, open **TimeSplitters Launcher.app**, keeping its `Support` folder beside it. On Linux, run `bash TimeSplitters-Install-Linux.sh`; it verifies and installs the matching x64 or ARM64 launcher, then opens it. Python 3 is required. For a manual ZIP, preserve executable permissions and run **TimeSplitters.Launcher**, keeping `Support` with it. ARM64 game support remains a developer source build. The larger Linux game ZIP also includes **Launch.sh**. |
| **03** | **Install the game runtime.** Keep **Stable** selected in the game version / channel picker. Follow guided setup and choose **Install game**, or use **Install release** on Home. The launcher downloads and verifies the latest available game build for your platform. Choose a preview only when opting into testing. |
| **04** | **Import your game once.** In guided setup, choose **Choose ISO**. You can also use **Locate ISO** or **Use extracted files** in the installation tools for a folder containing `default.xbe`, `pak` and `xmv`. |
| **05** | **Press Play.** The launcher minimizes while the game runs and returns when you finish. |

**Next time:** open the launcher and choose **Play**. Installed play remains
available offline. Use **Check updates → Update release** to install a newer game
build when available. Launcher and game versions are separate.

Source contributors: ordinary clones and builds do not require the Enhanced
texture download. See [cloning without optional textures](CONTRIBUTING.md#clone-without-optional-textures).

### Launcher preview

![Launcher 1.8.0 with its navy home screen, TimeSplitters artwork, Stable version picker, settings gear and Play button](docs/assets/launcher-preview.png)

Launcher **1.8.0** puts **Play**, the **settings gear** and the **game version /
channel picker** on a simpler home screen. Deep navy panels, blue actions and
serif text surround the original TimeSplitters artwork. **What's new** opens the
release notes; guided first-install setup helps new players get started.

Rendered from the published Windows launcher with illustrative game **0.7.2**
installation data and **Stable** selected. This is an interface preview, not a
screenshot of a running game.

<details>
<summary><strong>System requirements, channels and keeping your saves</strong></summary>

- **Windows:** Windows 10/11 x64 with .NET Framework 4.8.
- **Linux:** x64, Ubuntu 24.04 / glibc 2.39 or newer, a desktop display and a working system Vulkan driver. Wayland needs XWayland. See the [Linux launcher guide](docs/players/linux-launcher.md).
- **Mac:** Apple Silicon (M1 or newer). The launcher targets macOS 12+; the
  published game 0.7.2 package requires **macOS 27+**. Check each game release's
  requirements before downloading. The [Mac guide](docs/players/macos.md)
  separately documents source builds and the legacy OpenGL fallback.
- Your supported **US Xbox game**, title ID `45410066`; [exact executable hash](docs/development/building.md#inputs-and-generated-files).
- Internet access for the initial runtime download. Allow about **5 GB** for
  original game data, plus the installed runtime, update staging, rollback and
  any optional textures. Package download sizes vary by platform.
- **Stable** is the default game channel. Choose **Preview**, then **Beta** or a named feature under **Testing track** for opt-in testing. Each track follows its own updates in launcher 1.3.0+. See [release channels](docs/release/releasing.md).
- Keep the whole installation together, especially `Data`, `Settings`, `Saves`
  and the launcher's recovery files. Normal updates preserve existing data,
  settings and saves.
- **Mac launcher storage:** defaults to `~/Library/Application Support/TimeSplitters`,
  independently of the `.app` location. Existing installations beside the app
  migrate automatically, retaining the original as a backup. Portable mode remains
  available. See [storage and migration](docs/players/macos.md#launcher-storage).

The game packages and launcher ZIPs do not require Python, Git or developer tools.
The optional Linux installer script requires Python 3. The Mac launcher
includes .NET and does not need CrossOver or the .NET SDK.

</details>

### Platform status

This is an experimental port. Full campaign completion and complete rendering
and audio fidelity remain unverified. See [measured progress](docs/project/STATUS.md).

| Platform | Support and known limits |
| --- | --- |
| **Windows 10/11 x64** | [Vulkan rendering and startup troubleshooting](docs/players/windows-vulkan.md), keyboard and mouse, graphics settings and experimental Online/LAN multiplayer. See the [Windows launcher guide](docs/players/launcher.md), including [startup security prompts](docs/players/launcher.md#windows-security-prompts-at-startup). |
| **Mac (Apple Silicon)** | Native launcher, game and experimental Online/LAN multiplayer. Intel Macs are unsupported. The app is not notarized; see [Mac installation and recovery guidance](docs/players/mac-launcher.md#shared-behavior-and-distribution), [Mac controls and source builds](docs/players/macos.md) and [remaining Mac work](docs/project/MAC_PORT_BACKLOG.md). |
| **Linux x64 (experimental)** | Native launcher and portable SDL/Vulkan game package, with experimental Online/LAN multiplayer. Package, isolated gameplay and X11/Wayland renderer checks pass under Ubuntu/WSL. Physical desktop GPU/Wayland, controller and Steam Deck acceptance remain pending. See the [Linux launcher guide](docs/players/linux-launcher.md) and [acceptance limits](docs/development/linux-acceptance.md). |
| **Linux ARM64 (developer build)** | Native game cross-build available [from source](docs/development/linux.md#linux-arm64-developer-build). The full build and MMIO tests under emulation pass; physical ARM64 handheld gameplay and performance remain unverified. A native ARM64 launcher is available through the Linux installer above; no prebuilt ARM64 game package is available. |

<a name="pc-features"></a>

## <img src="docs/assets/icon-settings.svg" alt="" width="24" height="24"> PC features

| Feature | Details |
| --- | --- |
| **Keyboard and mouse** | Direct aiming, customizable bindings, mouse-driven menus and input prompts that follow your controls. |
| **Widescreen & HUD** | 1080p, 1440p, 4K and ultrawide support, adjustable field of view and crosshair size. |
| **V-Sync** | Optional in-game and launcher setting, independent of the selected frame-rate target. |
| **Anti-aliasing** | Optional [SMAA 1x High](docs/players/smaa.md) smooths jagged edges on compatible Direct3D 11/Vulkan builds. |
| **High frame rate** | Original 60 FPS by default; compatible game builds offer opt-in [120/180/240 FPS beta settings](docs/analysis/native-high-refresh.md). |
| **Launcher** | Game installation, updates, repair, rollback, compact settings and live game output under **Tools & Logs → Console**. |
| **Local split-screen** | Play with multiple players on the same screen using controllers. |
| **Online multiplayer** | Experimental Arcade multiplayer on Windows, Mac and Linux: community Online lobbies, Invite Only codes, player-hosted Private Servers and LAN. Bot support is experimental. |
| **Extras** | Optional [Discord Rich Presence](docs/players/discord-presence.md), FPS overlays and local crash diagnostics. |

Availability depends on your platform and installed game version. Check the
launcher's **Release notes**, [platform status](#platform-status) and
[measured progress](docs/project/STATUS.md) for support and known limits.

## MapMaker extensions

Optional MapMaker additions, off by default. Turn them on in the launcher's
**Settings → MapMaker** tab: raised limits (1023 tiles, 500 items, 511 Story
AI, sixteen floors on an 80x80 grid), overlapping tiles, stacked items, story
bosses, creatures, props and vehicles, open-sky tiles, extra skies, weather
and music, imported music, and logic delays. The editor is also fully usable
with mouse and keyboard. Maps within the original limits keep the original
format; larger maps need these extensions and can't be sent over System Link.
See the [MapMaker guide](docs/mapmaker/mapmaker-limitless.md).

The editor follows the game's display settings automatically. Widescreen and
ultrawide outputs expose more workspace while tiles, text and mouse picking
retain their proportions. See [MapMaker display layout](docs/mapmaker/mapmaker-widescreen.md).

These extensions were contributed by
[Just-Intent's TimeSplitters 3 Limitless project](https://github.com/Just-Intent/timesplitters3-limitless/tree/mapmaker-for-upstream).

## Multiplayer

### Local split-screen

1. Connect your controllers and choose the number
   of players.
2. Press **Start** on your controllers in the order you want to join.
3. Select or create a profile, then continue.

Join assignments last for the session. To configure the devices manually, use the launcher
or the in-game **Controls > General > Local multiplayer**.

**Automatic**
lets the game use a connected controller without a fixed assignment. To change the player count, return to the main menu;
joining during an active match is not supported. Only one keyboard/mouse player
is supported; additional players need controllers.

### Online / LAN

Everyone needs the **same game build and matching supported US Xbox game data**.
Hosting and joining use the game's own menus:

- **Join:** choose **Multiplayer → Online**, select a match, then **Join** and
  **Ready**. Invite Only matches require the host's **lobby code**.
- **Host:** choose **Online → Start New Match**, select **Arcade** and **Open**
  or **Invite Only**, then **Create Lobby**. Set the map and rules in **Options**;
  when everyone is Ready, choose **Go**. Community Online uses a relay and
  players do not need port forwarding.
- **Private Server:** run your own match list and share its **server invite**.
  Only the server owner needs working UPnP or manual port forwarding. A server
  invite connects to the match list; a lobby code unlocks an Invite Only match.
- **LAN:** choose **Multiplayer → LAN** for players on the same local network.

Online Arcade and bots remain experimental. **Story co-op requires a separate
compatible testing build** and is not enabled by the general Stable release.
See the [multiplayer guide](docs/players/multiplayer.md) for private-server ports,
firewalls, rematches, bots and troubleshooting.

## Enhanced textures

Enhanced textures are an optional launcher download for Windows, Mac and Linux.
**Classic** textures remain the default.

Use **Game settings → Graphics → Enhanced textures → Check texture downloads**,
then **Download / update textures**. Enable and save
**Use enhanced textures (Beta)** to use it on future launches. See the
[texture guide](docs/textures/textures.md) for availability, coverage and known issues.

Optional startup update checks run in the background and report in the launcher
footer. Downloads still require confirmation. Game updates preserve installed
and custom texture packs even though game ZIPs omit the optional pack.

## Developer Tools

Enable **Developer Tools** in **Extras > Developer Tools** or the launcher, then
press **F1** to open the sidebar. It includes free camera, no-clip, game speed,
input/video settings, and diagnostics. Change its shortcut in **Key bindings**.

In multiplayer, the host controls the **Tools** tab through **Options > Developer
Tools** (default **Off**). **Settings** and **Diagnostics** remain accessible;
**Time & audio** and **Player & progression** are unavailable online.

See [validation](docs/project/STATUS.md) for Developer Tools checks and the
remaining native Mac/Linux gameplay and visual acceptance work.

<a name="guides--support"></a>

## <img src="docs/assets/icon-support.svg" alt="" width="24" height="24"> Guides & support

[All documentation](docs/README.md) · [Repository layout and naming](docs/development/repository-layout.md)

| Playing | Development |
| --- | --- |
| [Windows launcher](docs/players/launcher.md) | [Build from source](docs/development/building.md) |
| [Mac launcher](docs/players/mac-launcher.md) | [Native Mac build](docs/players/macos.md) |
| [Linux launcher](docs/players/linux-launcher.md) | [Linux build & acceptance](docs/development/linux.md) |
| [Controls & display](docs/players/windows-settings.md) | [Shared Windows/Mac architecture](docs/development/shared-platform.md) |
| [Multiplayer](docs/players/multiplayer.md) | [Release publishing](docs/release/releasing.md) |
| [Textures](docs/textures/textures.md) | [Isolated gameplay testing](docs/development/testing-profile.md) |
| [Crash reports](docs/players/windows-crash-logger.md) | [Repository map for agents](docs/agent-context/README.md) |

**[Report a bug](https://github.com/TheDoffman/timesplitters-future-perfect-pc/issues/new?template=01-bug-report.yml)**
with your installed versions, platform and steps to reproduce. Open
**Tools & Logs → System & Reports** for diagnostics or **Console** for live game
output. Nothing uploads automatically.
Keep personal saves and game data private.

Suggest improvements in **[Ideas](https://github.com/TheDoffman/timesplitters-future-perfect-pc/discussions/categories/ideas)**.
To contribute, run the [local CI preflight](docs/development/ci.md#run-runtime-checks-before-pushing)
for runtime changes and read the [contributing guide](CONTRIBUTING.md),
[project rules](AGENTS.md) and [code of conduct](CODE_OF_CONDUCT.md).
Report security vulnerabilities privately using the [security policy](SECURITY.md).

## Credits & license

The project statically recompiles the Xbox executable into native code; it does
not recover the original C/C++ source. The pinned runtime source is bundled with its credits and licenses, and the [independent tooling replacement](docs/development/independent-runtime.md) is in progress. See [bundled runtime source](docs/development/building.md#bundled-runtime-source) for setup verification and remaining dependencies.

The Linux ARM64 port was contributed by [DCKcode in discussion #615](https://github.com/TheDoffman/timesplitters-future-perfect-pc/discussions/615).

Original project code and documentation are licensed under **GPL-3.0-only**,
except where stated otherwise. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
When distributing GPL-covered binaries, provide corresponding source and build
instructions and preserve the required notices. Upstream and third-party
components retain their own [licenses and credits](LICENSES/README.md).

**This license does not cover the original TimeSplitters game or its assets.**
You must supply your own supported game files. Original game data, generated
game code, personal settings and saves are not included in this repository.
