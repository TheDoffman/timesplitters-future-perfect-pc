# Shared Online Story campaign lifecycle

The user confirmed on 2026-11-09 that Time to Split is playable from start to
finish with two, three and four players. This is human acceptance of mission
one, not agent verification of the remaining campaign.

The shared lifecycle and host pause-menu changes were committed as4d00f4e0
and integrated into online-story-coop on2026-11-09. Continue Story work there;
the temporary lifecycle branch is no longer the active development branch.

`pc_story_load.inc` includes `pc_story_campaign.inc` before the shared adapters.
It owns campaign eligibility and the original US mission-table scene lookup:
13 records at4D1AC0/stride44h, gameplay scene at+6, intro/outro at+20h/+24h.
The lifecycle stays within typed Online Story, enabled networking, gameplay
stage1, original gameplay flags80008, and active phase15. Checkpoints, restart,
cameras, objectives, dialogue, world objects, effects and drops use that common
scope. Intro/outro movies and rewards retain their separate transition paths.
Arcade, System Link and Local Story retain their original paths.

## Loading, completion and ownership

Objective notices in `pc_story_objectives.inc` track the first applied host
snapshot separately from the guest record's existing values. Setup can already
load an active objective; equality is not evidence that its banner was shown.
Cache identity/kind/flags/state, not the periodically refreshed packet serial.
Keep notifications pending through suspended control and the global cinematic
flag7DE45C bit02000000. A delayed queue entry can be erased by intro setup:
acknowledge delivery only once its elapsed timer at+144 is nonnegative outside
the cinematic; retry a discarded entry after control returns. For a matching first
snapshot, retain an existing native kind6 queue entry referencing that record;
otherwise call original227430 once when the owned context is ready. Actual
status changes still request their normal notice. No VM callbacks are replayed.
Original227430 maps context+4 to the local HUD, and148DC0 queues its kind6 entry
in7A6160 + local_port*177Ch, sixteen slots of16Ch at+38h, record pointer+164h.
Online P2/P3/P4 own local HUD0; never use their global actor slot as a HUD index.
The original-US fixture executes both routines for each guest slot in parties
2/3/4, covering first matching state, later transitions, deferred control,
refresh/retry deduplication and native-already-queued notices. Existing runtime
CI includes it through `test_quit_menu.py`. The current-menu four-player
Scotland `--objective-probe` observes queue identity and the visible phase,
then retains per-peer `objective-visible.png` for actual banner review.

Story Coop Developer Tools use host-owned speed/audio/god/ammo values over
the reliable class1E channel (`pc_story_tools.inc`). Guests retain only local
camera/movement controls. Host checkpoint advance uses native capture followed
by the synchronized restart, flushing capture before reload; it never sends
bookmark pointers or snapshots. See [Tools policy](developer-tools-integration.md).

`pc_story_network_prepare` preserves the joined ownership header through every
intro, ending, reward page and next-mission GO. Late-join bootstrap applies to
any recognized gameplay mission. `pc_story_network_stage_builder` uses the
selected mission's real gameplay scene for original65940's eligibility checks.
Missions without an ending movie must enter rewards from gameplay directly:
pretending scene106 is already open makes the original builder advance too
early. Guest completion recording accepts a direct gameplay-to-rewards message
only when that mission has no ending movie. It temporarily restores the selected
mission/difficulty globals for original668F0 and preserves the prior values.

Original ready exchange, reliable generations, reload epochs and match identity
remain unchanged. No guest pointers or checkpoint buffers cross the wire.
Checkpoint capture/restore extends native two-player bookmarks to slots2/3;
host-only full-level/checkpoint reload, Game Over, leave, departure and rejoin
rules apply throughout the campaign. Guest rewards precede the waiting page.

## Authored starts and cameras

Remote human aim initialization lives in `pc_story_aim.inc`, after the original
frame and cinematic update. Native DA2A0 resets actor+BC0 (cached muzzle world Y)
to zero. Story D19F0 approaches native BB8 by .01 per update; remote25A7F0 uses
BC0 at25B30F while the owned view uses BB8 at25AE4F. At Scotland's negative
world height this made remote models aim upward for many seconds despite zero
look pitch. Seed BC0 from native BB8 once the new remote body's arm layer is
ready, adjust the current B8C aim point by that height difference, and reset
actor+B94/model+C0 to native -999 filter sentinels. Native57880/57550 then acquire
the actual target without easing from spawn. Ordinary subsequent smoothing,
look, native animation timing and all owned views remain original.
A guest can become active before its first cinematic packet, at a constructor
origin; clear initialization history during cinematics and acquire the final
post-warp muzzle when control returns. Do not retain an early seed across the
authored intro. A skipped intro may never become active on a guest: track body
world Y and reacquire after a vertical discontinuity greater than4 units in one
observation, including the first owner movement packet placing that replica.
Normal smaller changes retain native smoothing. Initialization binds body/model/spawn/match/reload epoch/scene, including reused
checkpoint addresses; canonical human links and cinematic/freeze guards apply.
The original-US fixture executes D19F0 across13 scenes,2/3/4 humans and every
owned slot, including reused-body reload epochs and preserving later easing.
The current-menu Scotland `--aim-pose-probe --fire-probe --restart-probe` retains
early/later arm-controller and muzzle-height captures on load and level restart.
Add --aim-checkpoint-probe to enable Tools only in the disposable host controls
copy and invoke its native checkpoint capture/reload through F1/search/button.
Aim assertions cover only enabled native arm overlays (D0 bit1 clear), with at
least one active remote layer per view. Keep disabled full-body/cinematic poses
original; verify initialization when the arm layer becomes enabled. STATUS
records exact native checkpoint-load and reviewed pose acceptance.

Guest health HUD recovery lives in `pc_story_hud.inc`, called from the shared
Story frame adapter. Original14D3A0 draws body+268's component while its float
at+140 is positive. Original13A2C0 ages that timer and40 segment flash clocks,
updates20 health/armor threshold states and starts a two-second display when
they change. It never changes health. A7870's only13A2C0 call is in its first
entity-list pass (head7B4CC0, next+0), gated by body+78==0; the other pass omits
HUD aging. Do not force the bar hidden or subtract damage again to repair it.
The adapter supplements this original update only for a validated locally owned
guest human missing that native path. It scans the bounded update list once,
skips bodies already eligible there, fails closed on invalid/cyclic lists, and
deduplicates by guest frame/match/reload epoch/scene. The guest-frame counter
7497B8 keeps fractional beta-rate updates distinct within one60-Hz tick. Reciprocal human
context/body/actor links, active state and existing Story/cinematic/freeze
guards apply. Host, NPCs, Local Story and Arcade retain native behavior.
The original-US HUD fixture covers all13 scenes,2/3/4 humans, expiry and later
damage, native-list suppression, duplicate/fractional frames and invalid/paused scopes.
`story_pair_game.py --mission 1 --health-fade-probe --skip-intro` uses ordinary
host pistol input and read-only guest health/HUD captures through current Online
menus. Require damage to show the HUD, stable health through a four-second wait,
and an expired timer; inspect hit/expired PNGs. Saves/settings remain isolated.
Recycle obsolete command PNGs before a new pass: retained captures from earlier
tests count toward the runner's48-image limit. Keep selected before/after proof.

Human animation recovery in `story_human_pose_frame` is conditional on actual
model-clock progress. The earlier Scotland investigation found missing callbacks
and frozen clocks, but callback absence alone does not prove that a model is
stalled. A mission-one host/guest trace showed native rendering advancing the
clock by1/60 second and the old fallback adding another1/60 each update.
The adapter now compares primary/next clip times, clip identities and loop cycle
with its last completed observation, including any fallback advance. Native
progress resets the stall count; a single held update is allowed. Only two
successive unchanged observations enable one5FEB0 advance per update. This
preserves native30Hz held frames and recovers continuously frozen models after
a short observation window. No playback speed, clip selection or callback is
changed. The original5FDC0 freeze/cinematic path remains authoritative.
Clock history is local per human and bound to body/model, match, reload epoch
and scene. Invalid/frozen/scripted contexts clear their history; global
cinematic/pause/non-Story exclusions clear all history. Restart/rejoin or a
replaced model must establish fresh observations. Bounded optional
`TSFP_STORY_TRACE` records previous/observed/post-fallback clock values and
whether recovery ran (at most16 rows per slot/process).
The campaign CPU matrix covers all13 missions,2/3/4 humans and both roles:
clock progress, intermittent held updates, sustained stalls and continued
recovery, next-channel progress, loop changes, reload/model identity, authored
callbacks and frozen/cinematic exclusions. The original-US contract verifies
the advancing wrapper and freeze gate. STATUS records live timing evidence
separately from full mission acceptance.

Online roles are fixed by `story_player_character` in `pc_story_lobby.inc`:
slot0 is Cortez12, slot1 is this mission's original Splitscreen sidekick from
mission-table row+Eh, slot2 is selectable Private Hicks104, and slot3 is
Private Jones103. First-mission P2 is the original Story Hicks75. Lobby,
validated host/guest launch configs, restart and next-mission preparation all
apply the same mapping while retaining joined ownership and other config data.
P1 remains Cortez12 even where the original final mission selected variant116.

Story's native friendly predicate D6F00 ignores actor team numbers in mode10.
It tests bit8000 in the character definition selected by actor+48 (table53C508,
stride20). Cortez and the authored sidekick carry that bit; selectable Private
Hicks/Jones do not. Shared team1 therefore did not prevent the reticle's D00F0
predicate from treating extra humans as hostile. Do not alter global character
flags: an NPC can use the same definition and must retain authored behavior.
Additive patch3060 wraps D6F00 through `pc_story_network_friendly`. It returns
friendly only for two validated human contexts in typed Online Story: canonical
context/actor slots, active party bounds, reciprocal body/actor/context links
and the existing Story team scope must all match. All other arguments/modes
use the original predicate. No model metadata, target selection, damage rules
or color tables are rewritten. Original D00F0 then suppresses its hostile
reticle indication naturally. Native Story transport remains under MAC-013.
The original-US targeting fixture executes actual D6F00 and D00F0 code: it
first reproduces hostile extras, then covers every human pair across13 missions,
2/3/4 humans and both peer roles, preserving friendly/hostile NPCs (including an
NPC with Private Hicks's definition), incomplete links, Local Story and Arcade
team rules. Existing runtime CI runs this through `test_quit_menu.py`.
The four-player runner's `--friendly-probe` uses ordinary mouse input to aim
owned P1/P2 views at P3/P4, captures the native F84 target and checks bounded
D011C reticle-caller traces. It restores the original look before movement.

`pc_story_network_spawn_pad` asks original CF060 for local slot0 for P1 and
local slot1 for every other online player. The temporary slot, cached-pad and
random-map selector changes are restored before returning; player ownership,
body creation, native authored starts and checkpoint lookup remain engine-owned.
This replaces the former mission-one placement of all peers beside Cortez and
the primary-pad fallback for extra players. P2 keeps that native start. P3/P4
use private tokens7F02/7F03 and copy its32-byte record, offsetting world X by
-1.25/+1.25 metres and world Z by+2 metres. This leaves the mission-one
Hicks approach clear. Height, heading and metadata stay authored.
Private rejoin tokens7F01..7F03 retain P2 pad metadata and the host's validated
numeric rejoin pose; record/tag/index hooks never index ordinary pad tables with
a private token. Local Story, Arcade and movies use their original paths.

All players retain the first mission's native type27 hanging camera intro,
including secondary humans (user correction2026-11-23). No upright secondary
view composition, initial-look rewrite or opening viewmodel omission is applied.
Native camera updates, rendering, animation callbacks and pistol handoff remain
on their original paths. Spawn spacing above is independent of camera position.
The bounded runner accepts `--presentation-probe --opening-view-probe --skip-intro`
for mission0. Fresh early capture sidecars record camera type, animation time,
eye/forward/up/target and human positions. The probe requires all four owned
views to retain type27, advancing animation and inverted up vectors; later
movement, firing and restart probes verify the handoff into ordinary gameplay.
Movement inputs run in actual human-slot order. The role/start probe checks
separated adjacent guest positions and native P1/P2 source selection.
The handoff ammo probe compares pre-movement snapshots; later native Story
grants/pickups may legitimately change one owner's ammunition. Firing consumes
from each owner's post-movement ammo baseline.
The bounded spawn trace reserves six observations per actual slot so repeated
lookups for one human cannot consume another human's evidence.

Camera tags, fades, inset views, active cue lifetime and rally positions use the
shared numeric snapshot path. A fresh later mission must not wait for Time to
Split's pistol handoff: `opening` is specific to mission one. Later missions
lock input for the active authored camera and release it at its end.
For a host camera begin triggered by a remote human without a local view,
`story_cine_script` runs native D4B00 on the host's actual camera owner. The
triggering human remains the rally anchor and enters native suspended state256;
only the camera owner retains update/end callbacks. Explicit ends for that
anchor route to the owner, while native C8640 completion finds the same real
view and D4BE0 restores all humans. Reset clears the owner. This prevents
Local Story CB110 from hiding the host's only view while no host camera can
advance the scene, as observed at Scotland's guest-operated portcullis lever.
Existing valid local views and non-Online Story paths retain native behavior.
Scotland's later25C525/25C555 warp can also displace the host camera owner.
The host frame restores a displaced active cue through the scoped native begin,
retaining its update/end callbacks, cue serial and scene anchor. Intact cameras
are not restarted. A remote rally anchor retains its exact own feet; applying
the ordinary guest staging offset to itself creates position feedback as its
owned pose returns to the host. Other humans still stage adjacent to the anchor.
`test_story_original_camera_owner` executes supported US D4B00/CB110/C8640/
D4BE0 for every triggering role in parties of2/3/4, including native completion,
explicit end, callback ownership and restored control. Its reverted-owner
mutation must reproduce the failed host view. It uses the existing menu CI route.
The original-camera fixture includes a scripted displacement before completion;
the campaign fixture feeds each remote anchor's staged pose back for60 updates
and requires stable feet and rally serial.
The live lever route is `story_pair_game.py --load-probe --lobby-controls
--mission 1 --difficulty 1 --players 2 --portcullis-probe --skip-intro`.
Both disposable controls copies enable Tools and bind N to no-clip through
the bounded runner's `--bind-test-flight` option (the default is unbound).
Host native checkpoint advance
and God mode provide setup; guest native no-clip flight reaches the recorded
lever platform and is disabled before the ordinary E interaction. The probe
requires visible type17 cameras on both peers, native completion/control return,
and host movement through the raised portcullis. Do not describe flight setup
as a validated staircase walking route. The bounded runner samples the first
1200 gameplay ticks at100ms and later gameplay at500ms to keep long probes
within its2400-sample/600-second limits; command captures remain immediate.
For later missions, the owned actor's valid inventory selection is saved at
the active-camera boundary and reselected through the original API after the
camera ends and state2 returns. This prevents a cinematic's older unarmed view
from replacing a recently delivered firearm, without awarding inventory/ammo.
The save is bound to that context/actor and consumed once; reset invalidates it.
The first mission's sniper preparation guard, ammo/grant callsites and broken barricade
mesh remain scoped to their authored content. Do not copy those scripts, weapon
IDs or mesh IDs into other missions. The previously deferred extra sniper freeze
still needs human retesting; generalization is not proof of its resolution.

## Authored inventory grants

The first three-player Scotland probe reached scene4, released all cameras and
passed owned movement, but both guests retained fists (view weapon37) while
the host received its firearm. Bounded tracing identified native script grant
callerC0407 awarding raw weapons56 and5 to the primary human. Later missions
relay only this authored primary-human grant; ordinary pickups and NPC grants
stay individual. Its preceding native ammo callsC03A5/C03BD carry exact primary
and secondary ammo quantities. A grant alone left guests with empty firearms;
the relay now retains these quantities and uses the original ammo-pickup API
before the original inventory grant/select calls. Scotland requests80 pistol
rounds; the native cap produces60 total (eight loaded/52 reserve). Keep the
native cap rather than interpreting the request as a magazine count.
The mission-one pistol/rifle ammo pairs and animation callback suppression
retain their original content scope.

Loadout records use version3 magicSLD3 and a44-byte layout, adding two bounded
ammo-kind/quantity pairs to the legacy fields. Values are numeric, with no
pointers; legacy mission-one records require zero exact-ammo quantities.
Per-weapon replay slots and selected-scene match validation retain both awards.
Later missions use equipped2 for a
carried item without changing selection; equipped1 selects a newly awarded
firearm. Existing inventory never refills or overrides the user's selection.
If the grant arrives before the host's equip action, remember the guest's
selection and finish that transition once, only if the guest has not switched
weapons meanwhile. The later equip snapshot must not award ammo again.
The gameplay content identity separates these builds from older previews.
The campaign fixture executes these grants with every later scene and party
size, each guest ownership slot, reordered carried/firearm messages, grant-before-
equip delivery, intervening guest selection, rejected ammo bounds and repeat
delivery. Live firing and restart acceptance is recorded separately in STATUS.

## Regression and live routes

The Windows bounded runner's read-only `world_probe` includes active type64
pickup entities: native weapon/type, runtime ID and all matching pool entries,
position/bounds, update owner/callback, native pad, item phase/state/flags,
source and per-player cooldowns. Human snapshots also expose inventory state;
network snapshots expose replay/incoming markers. These observations do not
grant inventory, invoke pickup logic or change checkpoint state. Compare a
settled post-reload capture with the actual owned body before driving movement;
the guest can briefly be at its constructor origin before the host pose arrives.

Scotland's post-checkpoint K-SMG failure (2026-11-30) concerns NPC-dropped
weapon48. The manual demonstration retained matching runtimeID457 on both peers:
the guest touched the landed gun without receiving it; the host then collected
it. Original34FF30 removes pickup callback3/C1850 and installs physics
callback6/34E260. Native34E260's landing branch removes callback6, restores
callback3, then removes the body. `pc_story_drops.inc` now restores that callback
pair when the host reports a landed drop; removing only its rigid body stranded
pickup detection. Native requests, host grants and the accepted-picker field
remain authoritative. The drop-state fixture covers landing and recovery; the
original constructor fixture models native callback registration. Observer fields
include pickup/physics callbacks, body handle and last picker.

Scotland's gate camera uses authored tagCRCM/type17. Original25C525/25C555
returns Local Story P2 to first person after a scripted warp; the local player
watches P1's shared scene. `pc_story_cinematic.inc` recovers an online guest's
displaced first-person view while the same host cue remains active. Intact
cameras retain their playback position; explicit host end still wins. The lobby
fixture reproduces that reset with an unchanged cue serial. The current-Online
route is `story_pair_game.py --load-probe --lobby-controls --mission 1
--difficulty 1 --scotland-checkpoint-probe --skip-intro`. Measured Windows
acceptance is in STATUS; fixture passes alone do not establish collection or
rendered cutscene parity.
The two-client route enables God mode only through the isolated host Tools UI,
then uses its native checkpoint advance. `scotland_checkpoint_game.py` follows
the demonstrated doorway/column path, targets the courtyard guard by position
(NPC slots recycle), waits for an unclaimed landed weapon48 with callbackC1850,
and requires guest48/49 with no host48. It never grants inventory or warps a body
through observation hooks. Gate captures require state256/type17 on both views;
native camera end and ordinary movement remain part of the same run.

The existing `test_quit_menu.py` Story lobby fixture includes
`story_campaign_lifecycle.inc`: all13 authored scene IDs times2/3/4 players.
It executes production checkpoint capture, extra bookmarks, ordered capture
plus restart reception, full-level reload, duplicate rejection, guest authority,
fresh camera state, guest reward recording/readiness and late-join preparation.
Original-code config tests seed all13 US records and movie metadata, then execute
the real65940 completion/ending/reward builder for every party size. Existing
mission-one and mutation checks remain active. These are controlled engine-boundary
tests; they do not prove authored checkpoint scripts, collision or full missions.

`Test-StoryCoop.ps1 -Players 2|3|4` opens isolated manual games.
Both this launcher and `story_pair_game.py` now use the current `online_private`
HTTPS directory/UDP relay implementation via `story_coop_local.LocalTestDirectory`.
Only the isolated service URL and certificate pin are overridden. Automated
inputs traverse Story > Online > Online > Matches Available > Start New Match >
Create Lobby (guests select the listed host). No `TSFP_ONLINE_TEST_COMMAND` or
removed `lobby_server` fixture is used by these Story routes. Captures retain
network-chooser, native-match-browser and native-create-options for review.
Role/start evidence resolves the owned slot from the active actor with local_port0;
guest admission can differ from process launch order. Reordered actor/ownership
fixtures reject missing or ambiguous owners before checking native start traces.
`Test-StoryCoop.ps1 -Seconds 15` bounds a launcher smoke run; manual play has no
limit by default. Directory certificates remain in isolated test storage.
The native menu's lobby wrapper must delegate to `story_lobby_lookup` before
its original/Arcade fallback. That preserves automatic guest readiness, authored
Options/Progress controls and Story party returns; bypassing it leaves GO blocked.
The production FOV/dispatcher fixture exercises this composition through the
public lookup for both host and guest, including one-time reliable Ready.
 The bounded runner
accepts three players too. Use `tests/network/story_pair_game.py --load-probe
--lobby-controls --mission 1 --difficulty 0 --players 3 --fire-probe --restart-probe --skip-intro`
for Scotland the Brave loading, owned movement/fire and coordinated level reload.
It waits for actual gameplay after later intros, compares the selected scene and
each player's original weapon/ammo on restart. The authored checkpoint walking
route remains specific to mission one; do not relabel it as campaign coverage.

The shared helpers require no new OS adapter. Existing native Story transport
remains unsupported (MAC-013); Windows fixtures do not establish Mac/Linux live
Story acceptance. Keep that capability gap distinct from shared policy coverage.

## Character/start parity validation (2026-11-21)

`test_story_original_splitscreen_spawns` executes the verified original US CF060
against two authored starts and checkpoint bookmarks, comparing online parties
of2/3/4 with its actual local P1/P2 results. Its all-primary mutation must fail.
`test_story_original_config_stages` compares P2 with the original65940 builder
for all13 missions. The campaign fixture checks host/guest config ownership and
roles; the start matrix checks all13 scenes and both peer roles. These remain
in the existing menu CI route. The bounded four-client first-mission runner
adds `--role-spawn-probe`, which checks config/model IDs and traced native starts;
read-only actor snapshots now include model kinds. Live results are in STATUS.

Patch3045 wraps original158BC0, the Story character dependency preload. After
its authored NPC cast is registered, `pc_story_network_player_assets` passes each
configured human model to the original D7780 dependency registration. This
includes body, hands and animation resources for Hicks/Jones, which are absent
from some missions' fixed cast. It runs only in typed Online Story gameplay
loading; movies, local play and other modes retain their original preload.
The native wrapper shares the adapter but its unsupported Story transport stays
inactive. Missing assets are not hidden with a filename-pointer guard.

The same patch wraps original62F50's exact generic-catalog request. Typed online
Story gameplay reads the original complete dictionary from the bounded P5CK
entry in `pak/arcade/l_100.pak`, through the existing translated game root. Its
918 generic rows match the ordinary Story base; original per-level/cinematic
tables still merge afterward. The extra human body/hand rows are otherwise
absent from the Story catalog. `pc_story_catalog.h` bounds the index/payload,
validates offsets and strings, and rejects compressed/malformed entries. The
replacement uses the original scene arena (3DFA0 tag1), preserving registers,
arguments and the ordinary fallback. No game archive is modified or extracted
to disk. The menu CI route tests the reader, guest adapter and original catalog.

Original62790 omits the shared character archive in Story. Before158BC0, the
adapter mounts `pak/chr.pak` through original622D0(path,0,1), exactly matching
the Arcade mount parameters. Native archive deduplication, lookup and lifetime
remain responsible for the payloads. No model-cache retry or forced resurrection
is added. Resource snapshots include the model pointer at+4; dictionary entries
or metadata flags alone do not establish loaded/constructed models.


## Vehicle observer presentation (2026-11-30)

`pc_story_vehicle.inc` and patch3070 retain the original movement/vehicle packet
formats. PC mouse aim changes native gun data+24 (yaw) and+1C (pitch), while
original35B5D0 sends the player's separate camera angles. Sending sampled body
heading alone also failed live. For owned canonical gunner seats3/4, the
synchronous serializer carries the gun angles in those existing mounted look
fields and restores both local camera fields without changing registers/cursor.
Drivers, passengers, stale bindings and other modes retain the native path.

`pc_network_bots_guest_decode` recognizes only the native35D150 vehicle-reference
call (return35D715). After its normal/custom entity decoder has advanced the
cursor, `pc_story_network_vehicle_received` validates the remote human, vehicle,
seat, gun links and authored limits, then applies the received gun
angles before original17CE00 publishes the seated pose through17AEE0. Initial
boarding allows an empty seat; another seat occupant is rejected. Native
17CE00 does not refresh gun+D8, and vehicle dismount can retain that earlier
local operator. The sender checks D8 for local-input ownership; the receiver
uses the canonical seat owner instead. All three
entity-reference routes retain their original ABI. No additional simulation or
animation tick, body-heading cache or independent packet stream is introduced.

Original35BB10 rejects locally owned vehicles, decodes physics, calls165A40,
then unconditionally subtracts entity+1A8 from physical+140. Physics flag8000
requires direct origin publication; the extra subtraction lowered the observed
Scotland truck by0.3952 units and displaced it horizontally. The scoped167780
wrapper recognizes only that receiver call (return35BD41), validates the rigid
handle/generation/owner and reruns165A40 for origin-mode vehicles before the
original model publication. Native sleep/wake, quaternion and velocities remain
unchanged. No persistent identity cache or second wire protocol is introduced.

`test_story_original_vehicle_presentation` executes the supported US movement
serializer/35D150 receiver, vehicle sender/receiver, physical lookup, bounds
transform and publisher. It covers origin modes, awake/asleep, owner rejection,
canonical human/seat checks, initial boarding and camera restoration. Original
model-layer reset/seat-pose notifications are controlled fixture services; live
acceptance checks real poses. Sender, receiver and origin mutations must fail.
The existing menu CI selection runs it. `story_pair_game.py --load-probe
--lobby-controls --mission 1 --players 2 --vehicle-probe` uses the current native
Online menus, isolated Tools flight only for setup, ordinary E/mouse mounting
and turning, native pause Restart Checkpoint between owner roles, and read-only
body/physical origins. See STATUS for measured live
acceptance; CPU fixtures alone do not establish rendered vehicle alignment.

The bounded observer's legacy `story_checkpoints` field contains bookmark masks
at bookmark+4; `story_checkpoint_indices` reads the actual index at+0. Mask3
means bookmarks0/1 are present, not index3. Native17D1D0 selects a seat from
its authored local entry vector at seat+20/+24/+28, transformed by the physical
matrix and entity origin. Boarding requires horizontal distance<2, inward
facing (dot<-.2), a clear ray to the seat's model point and native A/Use input.
Use a point slightly outside that entry; the occupied gunner camera position
can be inside the truck bed and is not a valid boarding setup point.
