# Online text chat

Community and Private Server connections support chat in the lobby and during
matches. Use **All Chat** or **Team Chat**, type a message, then press Enter to
send or Escape to cancel. New keyboard profiles use Y/U; their Xbox Y action
uses T. Existing bindings are preserved: a missing All Chat binding tries Y,
T, then Enter, and a missing Team Chat binding tries U. An occupied choice is
left alone, and an explicitly unbound chat action stays unbound.

Both actions are configurable under Controls > Keyboard & Mouse > Communications
in game and Settings > Controls > Communications in the launcher. Each action
appears once in its dedicated section. Primary and alternate bindings,
conflict confirmation, clear, reset, save and reload use the existing controls
model. Controller button assignments remain unchanged. Chat needs a keyboard.

The compact translucent feed sits at the lower left. All/Team labels, colored
names and authenticated player numbers distinguish senders. Recent lines fade
individually after ten seconds; opening chat shows more history. Tab switches
All/Team without losing the draft or caret; unconfirmed teams keep All selected
and show feedback. Page Up/Down scroll the
latest 32 messages. Ctrl+A selects the draft for replacement. Messages support
up to 120 printable Latin-1 characters, matching the existing game text input.
Use `/mute N`, `/unmute N` and `/clear` for local display controls, where N is
the number shown beside a sender. A muted player's messages remain available
to the server operator. Sent All and Team messages can appear in a compatible
service's authenticated live operator view.

**Chat appearance** under Communications in game and launcher controls text
size (75–150%), background opacity (0–100%) and message duration (3–30 seconds).
Text size and opacity use draggable sliders with percentage readouts and
left/right adjustment in game; duration remains a dropdown. Valid custom
values are retained. Game slider saves wait for release and 250ms inactivity;
leaving the page flushes pending changes, and failed saves restore prior values.
Restore chat
appearance selects the original 100% text, 185/255 backdrop and ten-second
duration; it leaves bindings alone. Launcher edits apply when saved.

Team destinations and optional profile names come from the host's read-only
game roster. Team chat becomes available when the host confirms the current
teams. Missing or stale reports, a host change, and a connection with local
players on different teams disable team delivery until membership is clear.
All Chat remains available in the lobby. No team message falls back to All.
The original LAN-only path has no companion transport and is not covered.

## Client implementation

`online_chat.py` adds bounded reliable messages to the existing authenticated
host/guest transport. Packet kinds 6/7 carry requests/delivery, 8 acknowledges,
9 reports the recipient's team availability, and 10 reports refusal. The host
derives recipients, names and sender IDs. Requests carry a random message ID
and intended team; a changed team is refused. Duplicate display and fanout are
suppressed. Retries end after 12 seconds; queues, recent IDs, history and send
rate are bounded. Gameplay datagrams retain their existing delivery policy.
No additional player-facing port is opened.

`pc_chat_roster.h` captures current host actor names, teams and owner/virtual
peer mappings. The separate 796-byte `.chat-roster` report preserves the existing
player-identity ABI. The companion validates it and cross-checks the current
authenticated roster. The native capture reads guest memory without changing
actors, teams, input settings or migration state.

The shared `.chat` IPC has a 24-byte header and 32 172-byte rows (5,528 bytes).
The 144-byte `.chat-request` includes the session and monotonic request serial.
Acknowledgement prevents a new submission overwriting an unread request. New
connections reset chat state; host migration preserves already received lines.
Local IPC files follow the existing owned-session startup/exit cleanup.

`pc_multiplayer_chat.inc` uses the shared final-frame canvas and embedded font
on Windows, macOS and Linux. Message wrapping is cached by content and size.
Typing owns the existing text queue and blocks local gameplay input. Losing
focus or changing sessions cancels the draft; another text dialog retains its
input ownership. Guest menu cleanup and chat cancellation release only their
own text session, atomically under the input adapter's lock. Ordinary lobby and
gameplay menu ticks cannot dismiss the chat editor or discard its draft.
This UI runs independently of Developer Tools being enabled.

`pc_chat_settings.h` defines appearance ranges/defaults shared by the native
settings writer and guest menu. The optional root `chat` object in
`pc-controls.json` stores integer `text_size`, `background_opacity` (0–255), and
`message_duration` (seconds). Existing files need no migration. Saving uses the
existing atomic backup writer and retains unknown members and bindings. The
launcher model uses the same contract. Cached settings reads avoid disk I/O in
the render loop. Message arrival timestamps follow session/serial identities
through snapshot refreshes and row shifts; the final two seconds fade each
message independently. Opening history reveals expired rows without changing
their timestamps. Wrapping is cached by content, width and selected font size.

Patch `3070-multiplayer-chat-bindings.patch` extends the final runtime control
vocabulary after the control-preset rollback. The new host shortcuts are skipped
by the Xbox pad sampler. The bundled companion, release file list and network
identity include the chat module; all participants need matching rebuilt games.

Hosts send bounded live chat reports at most once per second when the service
explicitly advertises `chat_observer`. The optional report includes sent messages
and channel metadata. Local drafts and local command feedback stay client-side.
The community service, dashboard, deployment and operator authentication remain
private per [the client/server boundary](../agent-context/online-client-boundary.md).

## Validation

`test_online_chat.py` exercises actual UDP delivery, loss/retries, duplicate and
forged packets, authoritative team routing, stale/changed teams, migration,
reconnects and negotiated observer reports. `test_chat_roster.py` compiles the
capture and checks its Python ABI. `test_multiplayer_chat.py` compiles the shared
input/layout fixture, including staggered expiry, history, Tab ownership,
draft preservation and scaled layouts; `test_chat_bindings.py` uses the patched runtime parser
and settings writer. Launcher model/UI checks cover both native and Windows
hosts, including appearance save/reload, custom values and restore. The guest
menu fixture checks save failure rollback. `chat_preview.c` optionally renders
the production layout/font offline.

The native guest menu rebuild restores prior dropdown indices by row ID after
the page build callback. `kb_refresh` reapplies appearance choices afterward,
including restore-default and failed-save rebuilds; the regression checks the
following tick to catch an accidental write-back from old rows.

These checks are separate from three-machine gameplay, WAN acceptance and a
published game/launcher update. See [STATUS](../project/STATUS.md) for measured
host results and remaining acceptance work.
