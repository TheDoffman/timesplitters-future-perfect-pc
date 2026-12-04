# Custom maps in multiplayer

Players select their saved maps through the existing host options: Options >
MapMaker Level > Local Disk (C:), then choose the map, mode and rules. The same
native host/guest callbacks and payload transport serve Community, Private
Server and LAN. Custom Arcade metadata uses the saved map title; create hints
show the selection route. No directory or relay administration is added.

`src/interface/pc_mapmaker_network.inc` owns the guest handoff. The existing
3559A0 frame wrapper sets context before native processing, then installs and
pumps transfers afterward. Only the native 353FE0 map callers 3563B9/35645A
and type 0x30 are intercepted. A canonical connected peer has bit zero set at
774180 + index*30C + 34; ready peers have additional bits. Its IP comes from
66648C + index*16. Do not require an exact flag byte or the host's XNet address
conversion cache: neither represents native connected-player admission.

All maps require guest consent. Standard and expanded maps send used+4 bytes
(up to 0x7FFE0) using `pc_network_maps.inc` and `pc_map_transfer.h`: session key,
unique request generation, 1024-byte chunks, 64-part send window aligned to acknowledgement blocks, selective
acknowledgments, retry and 30-second progress timeout. The outer compatibility
and Online token checks execute before extension dispatch; extensions are
consumed before the title's small receive-buffer limit. Host offers come only
from the validated native roster. Guests accept only their cached actual host
and session key; ACKs must match the offered IP, generation, size and CRC.

Before any map body is sent, OFFER carries title, map/audio sizes, generation, map CRC, optional music filename and audio SHA-256.
The receiver allocates no document and ignores DATA until the guest explicitly
accepts that exact offer. `pc_mapmaker_consent.inc` opens a native modal through
the normal menu tick, independently of Online/Private/LAN menu storage. Its
123CD..123CF callbacks use verified unused US INT3 bytes. The prompt shows map
name/size and temporary use; Decline and leave is the default, Back also declines.
Action labels use native 75-percent size escapes, with the uppercase pass disabled
only on action rows so the commands survive. The header and map details keep
their native sizes. Native width measurement and painting share these size escapes; native row
hit areas and selection bars are retained. The existing `mp_divider` adds a
native silver type9 separator (decorative ID249) between the details and Decline;
it follows the shared separator painter and does not become a focus target.
Approval is scoped to session epoch, host/session key and document generation,
size, title and CRC. Changed offers require a fresh decision; stale callbacks
cannot authorize them. Decline notifies the host and leaves through native
session teardown. No blanket or persisted permission is added.

Only after ACCEPT does the receiver stage the entire document and verifies its transport CRC plus
header/version, exact used length and the existing editor structural validator
before copying into an owned contiguous container. It clears the unused tail.
Native map loading mutates ownership bytes after disk CRC verification, so the
runtime transport must not reapply the stale disk CRC. The terminator's second
word is its own offset, not a payload length. Guest commit acknowledgment
releases the host's original 32KB prefix and native readiness ACK. Additive patch
2660 also wraps native355030: the original native map message is ignored unless
it matches the prefix of an approved, committed document. This prevents bypass
through the old receive path. The received map's actual title must match its
offer before installation. Session
changes cancel pending sends; immutable snapshots and a final comparison
prevent mixing a changed prefix with an installed tail. Map documents stay in
memory and do not create or overwrite saves. Transfer progress/failure is
available through the shared menu notice API.

Regression routes: `test_map_transfer.py` (loss, duplicates, reorder, missing
final ACK, all size tiers and malformed packets; map title bounds),
`test_map_transport.py` (production transport in two processes, LAN and lossy
Online bridge, two maximum-sized revisions, one-byte title receive buffer and
no host address-cache entry), and `test_mapmaker_network.py` (native handoff,
ready-peer flags, session retirement, changed snapshot, full validator and
atomic install). Windows/macOS runtime collection discovers these tests; the
explicit Linux UDP CI step includes them. The two-process fixture retains per-peer logs and reports transfer progress on failure, so a deadline is distinguishable from a rejected offer or failed installation. Platform execution and live service
acceptance are recorded in STATUS, separately from implementation.

## Optional music bundles (2026-11-29, local uncommitted)

`pc_map_music.h` bounds sharing to 64 MiB of WAV/MP3 audio, independently of
512 KiB map capacity and the local 512 MiB music import limit. TSFMAP2 offers
132 bytes of metadata; total bytes identify the immutable map+audio snapshot.
ACCEPT part1 requests map only; part2 requests both. No body/allocation precedes
consent. The map prefix retains its CRC; audio has a separate SHA-256 checked
before readiness. DATA stays 1024 bytes. ACK uses an aligned 64-part bitmap plus
a cumulative preceding prefix, bounded by actually sent parts. Global sender
and receiver bitmaps cover the full bundle. Timeout measures lack of progress,
not total download duration. Older builds require matching game compatibility.

`pc_network_map_prepare` copies verified audio and a session/generation token
under the lock; `pc_network_map_install_for` checks that token before the normal
memory-only map validator/install callback. Temporary file creation and player
lifetime are outside the network lock. `pc_music_session.h` bridges the early
MapMaker network include to the later single custom-music implementation.
Hosted audio uses OS temporary streams (Windows delete-on-close; POSIX anonymous files), never Music or save directories;
a fresh playback stream supports restart/looping. Session retirement stops only
session-sourced playback and closes the cache. Map-only suppresses local map
music references, including conflicting same-name local files. Personal Arcade
music still follows the existing preference. Unavailable decoders, invalid WAV
payloads or temporary-file failures fall back to stock music.

The native modal retains default Decline and the silver separator; an audio
offer adds its filename/rounded size and Map only / Map and music actions.
Host snapshots are read once for a changed map, shared across peers, immutable
through that offer cycle. Guest cache failure cannot bypass map validation.

Launcher bundles and their explicit permanent import choice are documented in
[map transfer](map-transfer.md) and [player guide](../mapmaker/mapmaker-map-transfer.md).
Tests extend the existing codec, production LAN/Online transport, consent,
guest-handoff and music-player fixtures; no public service administration changes.

Conditional music display: host audio discovery and launcher MapEntry.MusicName
require the map's active imported-music choice (info word+0x0E == -1 plus a valid
F7 reference). A stale F7 with a stock music choice never adds an export option
or hosted audio offer. Native music details/actions are conditional on offered
audio bytes; maps without available custom audio retain the normal two actions.
SavesPage.SelectMap also collapses IncludeMapMusic for stock/invalid/no selection.
launcher_shared_ui.cs switches between musical and standard maps to assert it.
Windows temporary streams use GetTempPathW + CREATE_NEW + DELETE_ON_CLOSE,
avoiding MSVC tmpfile's root-directory permission requirement; POSIX uses tmpfile.
custom_music.c verifies Windows delete-on-close and session replay/cleanup.

The receiver acknowledges its first incomplete64-part block. Sender packets stay within that block until its holes are acknowledged, including a short final block. Sending beyond it left received chunks unacknowledged and could phase-lock retries onto periodic packet loss. The codec regression seeds the captured hole213/outstanding256..276 state, drops every11th DATA packet, and requires commit within12 seconds of simulated time. It fails on the old sender and passes with aligned blocks. The Online fixture retains per-peer logs and a per-packet relay trace on failure, and emits complete peer diagnostics rather than a truncated tuple. Wire format, consent, native installation validation and retry/timeout settings are unchanged.
