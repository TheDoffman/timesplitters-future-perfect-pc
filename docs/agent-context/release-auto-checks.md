# Automatic game-release checks

`ReleaseCheckSchedule` in `tools/launcher/ReleaseClient.cs` is shared WPF/Avalonia
policy: one request at a time, a monotonic five-minute deadline after each
completed attempt, manual refresh bypassing that deadline, and a permanent Stop
on window close. Each thin host adapter wakes every30 seconds and on activation.
Busy operations, running games, closed windows and layout renders defer automatic
checks. Deferred work becomes eligible when idle; it does not advance the deadline.

Windows `LauncherWindow.Check(bool automatic)` and native `NativeWindow.Check`
reuse the existing verified paginated catalog, canonical channel selection and
update notice. Success refreshes all available Preview tracks while retaining the
selected channel. Background failures log locally and keep the previous catalog and game notice.
They mark the presentation offline so a ready installed game shows Play offline
instead of a stale Update now. A later successful lookup restores the normal
action. Manual failures retain explicit recovery. An explicitly selected offline
session skips these requests until normal launcher startup.
No automatic game download, installation, channel preference write or switch is
introduced. Launcher self-updates continue through the existing startup workflow.

Both hosts cancel in-flight requests on close, stop timers and prevent stale
callbacks from touching disposed windows. NativeWindow adds explicit checking
state to its hidden picker and appearance version menu, matching Windows guards.

Checks: shared `launcher_shared_ui.cs` fake-clock coverage for deadlines, focus
throttling, overlap, busy deferral, retries/manual refresh and stopping. Windows
`launcher_appearance.cs` drives the actual shell/catalog against an injected HTTP
endpoint: a new Preview track appears without selecting it, the opted-in MapMaker
track discovers a newer build, offline polling preserves the previous result and
preferences, and no game asset download/install occurs. Production timers use
Stopwatch time; no test environment switch changes their real interval.

Build with the existing Windows/native launcher builders and host tests. See
[STATUS](../project/STATUS.md) for measured host results and publication state.

Release1.8.2 also makes the Windows appearance title use LauncherVersion.Value,
matching the native title and package. The real shell fixture checks that label.
