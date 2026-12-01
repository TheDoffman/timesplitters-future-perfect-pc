## Explicit offline choice (2026-12-01)

Windows StartupWindow and native NativeStartup keep failed launcher checks or
updates on the update window, with Try again and Play offline. The existing
8-second CheckWithTimeout boundary still cancels stalled lookups and observes
late failures. Try again starts a new attempt; a failed lookup never silently
opens the installed launcher. Windows missing/security-blocked application
recovery retains its separate Retry/folder/log controls. Native update failure
keeps two visible actions; full logs remain in the installation.

Play offline opens the installed launcher rather than automatically starting a
game. Shared OfflineSession.Enabled is process-only: Windows forwards --offline
through StartApplication/--from-bootstrap, native startup keeps it in the same
process (native --offline also selects it). Nothing writes a saved offline
preference. Game catalog checks, scheduled checks and optional texture checks
skip requests for this session; normal startup restores checking. The actual
runtime/data/renderer and game-running guards remain authoritative.

Home uses shared GameUpdateActionPage.PlayCaption: Play offline for an offline,
ready installation; ordinary Play after a later successful check outside an
explicit offline session. Automatic catalog failure preserves known catalog and
notices but marks the presentation offline, suppressing stale Update now. WPF
also lets ready offline Play take precedence over an update-check Retry action.
The game still needs to be installed and supported Xbox data imported first.

Checks: launcher_startup.cs injects lookup failure and verifies no auto-launch,
two choices, retry, explicit offline dispatch and restoration of normal state.
launcher_shared_ui.cs covers bounded failures/cancellation, no texture requests,
and native two-action recovery; launcher_play_state.cs covers captions, stale
updates, Retry, pending checks, running/busy/data guards and reconnection.
Validation receipts and render-only fixtures are recorded in STATUS.md.

## Cold startup network ordering (2026-11-23)

Both WPF Launcher.Loaded and Mac/Linux NativeWindow.Opened now await the shared
TextureUpdateCheck.StartAfter(Check()) before continuing startup. StartAfter
waits for the initial game-release check, then starts the optional texture check
without waiting for its download/scan. This avoids simultaneous cold HTTP
requests after updates, when --skip-self-update bypasses the bootstrap request.
The pinned macOS .NET8 runtime reproduced a fatal access violation in HTTP/socket
code with the previous ordering. This is a launcher sequencing mitigation, not
an upstream runtime fix. Texture opt-in, background scanning, cancellation and
manual checks remain; no settings/dependency change. Shared code retains C#5 syntax.
The shared UI suite covers deferred startup, nonblocking completion, opt-out and
closing while the initial check is pending. See STATUS for native reproduction
and bounded restart evidence; Windows/Linux execution remains pending. Existing launcher-build.yml runs the
shared suite. Cold-start probes must enable a disposable texture opt-in and
--skip-self-update; the ordinary rendered package preview omits network work.

