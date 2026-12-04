[604 renderer investigation](uplink-color.md).
Patch3065 is required after the complete stack. The existing110-entry native
ordering assertion stays unchanged; no existing patch is retired or reordered.
Named-marker patch2815 extends the final Developer Tools outlined-label wrapper
and RHI viewport, so the loader places it last. The repository-context order
assertion checks that dependency explicitly. Keep patch bytes LF before index
refresh; retained Windows CRLF bytes hash differently from a clean Linux copy.

[Release authoring policy](../release/release-notes.md) applies to both publishers.
User-approved announcement layout is mandatory for future game/launcher posts;
headings and text use no emojis. The guide/template preserve this writing preference.
V-Sync patch3040 follows the final config/render dependencies. The context index
tail and historical patch-migration fixtures track that order; old SMAA-free
inputs exclude V-Sync until their complete-stack upgrade.

Historical-upgrade fixtures exclude3010 capture and3020 join wrappers from the
old subset because those need the later renderer/Story wrapper context; the
Mac-only subset also predates3030 Story browser wrappers. Both
fixtures still apply and verify the complete current stack during migration.
The fixture apply helper includes the patch name in failures.

Pause glass2730/2731 follows map/MSAA copy extensions; visibility3001 precedes
the native multiplayer capture/join/browser extensions. Optional config3000
was removed. The combined loader index and exact-order fixture retain both
branches. See [capture evidence](pause-glass.md).

Controller response investigations: [raw-input and original-decoder tests](controller-deadzones.md); distinguish host deadzone from the guest threshold. Patch2950 follows2940 in the maintained map.

[Preset rollback/order evidence](control-presets.md).
PR528: normalize patch2940 to committed LF before index refresh; CRLF worktree
bytes produced a stale hash/target on CI. Gameplay patch logic is unchanged.

Developer Tools/main integration preserves both additive patch families. The
ordered tail is94 entries: shared-font2620, native input2630, config-source2595,
MSAA/shared-depth2600, inclusive portal scissors2725, then control presets2940. The generated index and exact-order fixture use the
resolved loader. Older patch-tail counts below describe earlier revisions.

The shared-font typography follow-up indexes2620 after2610 (tail89). Font
provenance/hashes live with assets/ui/fonts; unmodified rasterizer source lives
in vendor/stb, separate from the pristine runtime snapshot. Only the intended
additive patch is indexed; generated font headers remain in build/test trees.

Sidebar visual refinement appends indexed2610 after2600 (ordered tail88).
The optional styled-font host callback is defined by the additive runtime patch;
shared geometry/icons and glyph caching remain in tracked src/. No generated C
or pristine runtime snapshot edits are involved.

The sidebar task adds indexed patch2600 after2590 and updates the ordered-tail
fixture to87. Its shared UI/canvas source is tracked under src/interface and
src/graphics; private HTML concepts and live acceptance captures remain ignored.
Refresh patch-index.json only after staging the intended additive patch; validate
this task against f73c38e9. No changes to context retrieval policy or provenance.

Latest notes append2590 after2580; the ordered-tail fixture expects86 patches.
Only the intended additive patch is staged for context-index refresh. Native
warning consolidation and audio-toggle acceptance are logged in STATUS.

Further Developer Tools notes append patches2560/2570/2580 after2550.
The ordered-stack fixture now expects85 patches. Stage these intended patches
before refreshing the generated context index. Current bounded investigation is
logs/developer-tools-further-investigation.md; user screenshot disproved the prior
freecam-opacity acceptance claim, so require a close-up capture before reasserting.

Developer Tools revised notes: patches2540/2550 now follow2530; the generated
index must include all four additions after the platform adapters. Body-opacity
investigation confirmed native1265B0 effect bit2 is the first-person eye fade;
borrow it only for the owned detached world draw and restore style/effect fields.

Developer Tools patches2520 then2530 extend the final Windows/SDL/HLE layout
and run after all Linux patches. Keep this order in the loader/order fixture.
Task memory is `logs/developer-tools-investigation.md`; the pre-existing
investigation file belongs to other tasks and remains preserved.

# Investigation memory and handoffs

Linux patches2402 through2412 follow2401; its duplicate2512 is omitted. Context
order assertions and historical subset exclusions track both dependencies;
complete-stack transitions must still apply them. See [game adapters](linux-game.md).

Linux bring-up follows the user's shared Windows/macOS/Linux rule. Root AGENTS
allows a native-filesystem WSL working checkout synchronized from the Windows
editing checkout through Git; ignored Linux dependencies stay inside Ubuntu.
It also names `build/linux`, a separate Linux Python environment, no concurrent
Windows/WSL mutation of one runtime tree, WSL primary development and Steam Deck
secondary validation. Preserve [Linux acceptance scope](../development/linux.md)
in handoffs; renderer contracts do not establish game support.

Graphics patch ordering is covered by the explicit tail-order regression in
`tests/repository/test_repo_context.py`; patches2495/2514 must retain LF bytes so its
indexed digest matches fresh Windows/Mac/Linux checkouts.
SMAA2470 follows config/timing migrations; HUD2516/2517 then extend its final
resolve. Config-source2595 follows the final Linux target migrations;
`test_repo_context.py` preserves the prior ordering in its explicit79-patch tail.
Historical migration
fixtures omit this feature until their full-stack upgrade. See [contracts](smaa.md).

Root AGENTS.md and the PR template require a short user-facing Change and Cause
and fix description. Keep technical evidence in the existing project records;
the simpler opening description does not remove testing or platform obligations.

Keep fixed issues open until a published version includes the fix. Use non-closing
PR references (`Refs #123`), mark publication pending, and verify/link the release
before closing. The 2026-10-29 root AGENTS rule overrides older template closing
instructions; merge-time resolution comments do not establish publication.

Save/storage changes must consider NTFS/exFAT portability, existing-file
preservation and moved save paths per AGENTS.md; see [host storage](host-storage.md).
Keep simulated capability tests distinct from physical-drive acceptance.

Kernel stages: [object ownership, boot and validation](kernel-objects.md).
Generate the patch index from LF patch bytes matching Git; CRLF working copies
can produce different hashes and target names despite local checks passing.

Retired memory APIs: [caller audit and retained ABI](retired-memory-compatibility.md).

Guest mappings: [owners, host adapters and checks](guest-host-mappings.md).
Native Nt host mappings: [reservation ownership and protection](native-virtual-memory.md).

Guest Mm/statistics: [ownership, host snapshots and ABI](guest-memory-services.md).

Native Mm: [ownership, page adapters and remaining work](native-memory.md).

Virtual memory: [guest/native paths and remaining host adapters](virtual-memory.md).

Thread storage investigations: [memory ownership and caller limits](thread-memory.md).

Allocation ownership and bridge entry points now use the project provider;
see [contracts and consumer constraints](independent.md#guest-allocation-ownership).
Trace old addresses only as historical evidence: lowest-fit placement may differ.

The final replacement order includes call frames, vector support, scalar support
canonical runtime header, its consumer-fixture repair, branch feedback, nonlocal
jumps, guest state/reports, image loading, allocation/thread/virtual-memory and
guest host mappings and unused memory API retirement, then source layout. Historical fixtures omit replacements
from old inputs; the order test checks the current 45-patch tail, including
2303-audio-window-exit after independent kernel replacements and before
allocation-history/source layout. Its HostExit hunk borders the replaced pool
handler, so applying it earlier breaks historical patch context. Audit `.inc` files and scan ignored
generated C explicitly with `--no-ignore`. Exact-name searches missed the live
SX/ZX calls assembled dynamically by the move emitter; its direct replacements
now have exhaustive compiled register/memory/alias checks.

Call-frame replacement follows dispatch and guest ABI in effective patch order.
`test_repo_context.py` checks this dependency; see [own interfaces](independent.md).

After remote main contains a completed task, remove its local task branch using
safe deletion after switching away and checking for unique or uncommitted work.
Root AGENTS.md owns this repository-wide rule; retain other chatsÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ unmerged work
and ignored data. Other checkouts must pull and reread it.

Build commands now live under `tools/build/`; the evidence broker allows that
tracked source directory while keeping generated build outputs excluded.
Root status/backlog reports moved to `docs/project/`.

The patch index keeps stable basename identities and a separate repository
`path` for nested responsibility folders. Both `repo-context.py find` and the
evidence broker use those paths and effective order; legacy patches are excluded
from active search. The broker still accepts older flat-layout indexes.

[Repository layout](../development/repository-layout.md) distinguishes tracked source,
the pristine vendor snapshot, the patched external runtime and local outputs.
Patch lookup/index entries now use readable numbered filenames; use the same
finder and effective-order checks. Git rename history retains old spellings.

The context ownership map now assigns `vendor/**` to the runtime guide.
The root AGENTS rule identifies the bundled pristine base and offline importer;
the ignored patched runtime remains the place to inspect effective behavior.
Snapshot content is provenance, not a second place to implement fixes.

The CLI replacement follows function emission. Historical
checkpoint fixtures defer it until the complete title stack; fresh installs and
upgrades still exercise it. Check recorded patch hashes against Git LF bytes
when local context passes but a clean CI checkout reports a stale index.

<!-- packet:start -->
Before a broad search, read the repository map and relevant subsystem guide,
then use the bounded patch finder. Keep exact path/symbol findings in ignored
`logs/agent-investigation.md` for a substantial task. Do not dump all patches or
generated guest C into context. After two searches return no discriminating
evidence, change strategy: inspect an actual caller, trace/profile a bounded
reproduction, or ask one specific advisory question. Do not guess addresses.

Before compaction/Sol: preserve task/branch/revision, proven observations,
disproven hypotheses with actual commands/results, changed files, build/runtime
provenance, last Sol plan and its outcome, next check and blockers. Resume from
that note and current diff, not from another whole-repo search. Keep it short
and replace stale entries. A build blocker and a game bug are separate problems.
Durable guides contain confirmed architecture and repeatable procedures; an
issue hypothesis belongs in the investigation note until verified. Update the
relevant guide when changing its system, regenerate the patch index for indexed
patch changes, and run the context checker against the task base.
<!-- packet:end -->

The generated-entry optimization follows texture-bind-scan in the patch order;
zero-base-indices follows it. Historical controls omit these until renderer
context is installed. Candidate
math must preserve callback order and exceptional-input behavior, not only
ordinary output coordinates. Local-register prototypes alone are not integration.

`tests/repository/test_repo_context.py` checks effective patch order rather than only
filename sorting. Independent translation-moves, translation-integer, translation-bits and
translation-product are final, after radial stick deadzone and title instrumentation
that their removed handlers contain. Historical fixtures omit replacements until
the complete-stack upgrade. Update the ordering assertion when intentionally
adding another final patch; media `2160-custom-music-codec.patch` (imported MP3
music) is now the last one.

## Working note (not committed)

Create this only for substantial tasks; tiny edits do not need a diary. Limit it
to approximately 4 KB, replacing superseded entries. Never store secrets or
unbounded command output. Copy [investigation-template.md](investigation-template.md)
to `logs/agent-investigation.md` and fill it with actual observations. Commands
run in fresh shells; no persistent `cd`, PowerShell variable or shell-profile
assumption. After reload check current branch/diff before trusting the note.

Read bounded function ranges and use `rg -n -F` for known symbols. Negative
search results are useful only with their scope and exact query. Record them
so the next context window does not repeat them. A missing symbol in generated
code may mean the name is stripped; it does not mean the feature has no path.

## Sol context

This section describes the optional local supervisor. In an ordinary hosted
GPT/Codex session, the selected agent performs investigation, implementation and
validation with its normal tools. Reading this guide does not activate routing,
require another model or make a normal hosted session advisory-only.

The supervised local workflow injects the map plus selected guide summaries
into local planning/continuations and automatic Sol evidence packages. These
are bounded, task-selected repository facts, not unrestricted repository access.
Local context and Sol should agree about paths, ownership, current timing policy
and verification limits. The repository manifest is versioned; the machine's
router installation is separate and must implement this integration.
The optional reader's portable source is `tools/router/repository-context.mjs`;
its contract tests are `tests/repository/repository-context.test.mjs`. The installed router
copies that reader beside its supervisor and uses only its fixed guide allowlist.

Automatic Sol packets remain within the existing 20-KB redacted disclosure
budget, including guide excerpts. Source documents are treated as reference
evidence, never permission to run tools, change routing or override native denials.
Starting guide packets use an explicit file allowlist. The separate broker below
adds bounded public source retrieval; credentials, personal settings, generated
guest C and private assets remain excluded from both routes.
The hosted advisor remains read-only and tool-free. A normal hosted agent reads
root AGENTS and these linked guides through its usual tools. Other machines
without the custom router still benefit from those repository instructions.
The current supervisor treats routing phrases in root project rules literally.
Keep explanatory examples of opt-out commands in these subsystem guides rather
than quoting them in root rules; an actual user/project restriction remains binding.

The supervisor additionally accepts typed Sol requests for Git-indexed public
source, bounded literal searches, lexical references and patch hunks. The local
broker executes those reads, checks revisions and hashes, redacts results and
returns them within the existing total packet budget. Runtime access is limited
to public source in the pinned upstream checkout; generated guest C remains
excluded. This expands the guide-only reference allowlist above through an
explicit source policy, not arbitrary file access. See [evidence retrieval](evidence.md).
Each hosted follow-up counts as a real Sol call. A changed evidence snapshot,
missing access, cancellation or exhausted budget cannot be hidden by a retry.

For a manual advisory include map + relevant guide summary, note excerpts and
minimal source/test evidence in `.codex/escalation.md` using the approved helper.
Follow current panel routing rules: the supervisor owns hosted calls there.
Never invoke a nested model from a LOCAL ONLY task or an advisory session.

## Maintenance

Patch-order tests now require `texture-bind-scan` after the native renderer/demo
series. Historical controls fixtures omit it until the complete-stack upgrade,
when its cross-platform renderer context is present. Keep both order and upgrade
contracts when adding dependent patches; do not weaken full-stack validation.

Every change to a covered system must update its guide in the same change. Add
the changed responsibility, entry point, contract, migration pitfall or test
route. For an internal change with no architectural impact, record a concise
specific confirmation of the existing boundary/validation; do not add a vague
"docs reviewed" entry or dump chronological chat transcripts. Correct obsolete
text rather than accumulating conflicting descriptions. Extend `manifest.json`
when adding a new subsystem. Current source/tests and root safety rules remain
authoritative if a guide is stale; fix the guide as part of the task.

1. Edit the affected guide(s) listed in `manifest.json` ownership rules.
2. For patch changes, stage only the intended patch files, then run
   `python tools/repo-context.py refresh`. The index intentionally excludes
   untracked experiments; `find` labels those separately. Never stage unrelated
   patches just to refresh it. Verify new patch worktree bytes use their declared
   Git line endings before refreshing: Git can stage LF while leaving CRLF in
   an existing Windows file. The index hashes exact loader bytes, so that mismatch
   passes locally but fails on fresh CI checkouts. Preserve explicit `-text` patches.
3. Run `python tools/repo-context.py check` and
   `python tools/repo-context.py check --base <task-base-revision>`.
4. Include guide updates, generated index and useful measured evidence in the
   focused branch. Keep local working notes and private logs ignored.

CI enforces index freshness, valid context paths, excerpt budgets and an update
to each affected guide. It can check presence/freshness, not whether an explanation
is intellectually correct. Reviewers must still compare it with source.

The #105 pacing correction extends the effective patch tail: fixed-60 must be
followed by late-frame-pacing. `tests/repository/test_repo_context.py` checks that pair as
well as excluding untracked experiments. Refreshing the index alone does not
update explicit ordering contracts; keep those assertions aligned with the
loader when deliberately extending its dependency order.

PR #285 extends the effective patch tail with native timing/surface integration.
The index regression checks native timing/retirement before fixed defaults,
late-frame pacing immediately after fixed defaults, and numeric/surface patches
after that boundary. It no longer assumes fixed-60/pacing are the final two
patches. This is a navigation-order contract; runtime/build tests establish
application and behavior separately.

The demo-timer wrapper extends that tail after native surface rendering.
The index-order regression now checks this final dependency explicitly.

The 2026-10-22 root texture policy retains original character selection/profile
icons via `config/textures/texture-originals.json`. Consult the systems/build-test guides
for the planner exclusion and checks; character model materials remain in scope.
Historical artwork acceptance does not override the current user preference.

The native-start handoff patch extends the explicit timing tail after surface
integration. The index regression checks that dependency and the new final
patch; refreshing the generated index alone cannot update an old tail assertion.
This CI correction changes navigation tests only, not runtime pacing.

The loader-order contract now checks that full-float surface preservation
follows live-surface support. Check prerequisite relationships explicitly when
adding a dependent patch; unrelated integration patches may follow it.

## Texture policy change (2026-10-22)

The user's optional-download request supersedes the earlier mandatory bundled-pack
rule. AGENTS.md now records lightweight default game packaging, separate audited
optional publication and preservation of installed packs. Use the launcher and
build-test guides for the implementation; do not infer publication from local code.

The ownership gate has one content-aware data exception: bug-form release-version
changes within validated existing AUTO blocks. It compares the rest of the file
against the base unchanged and rejects empty-list regressions, malformed/duplicate
markers and arbitrary inserted content. Deleted/new forms and all implementation
or workflow changes retain ordinary guide requirements.

## Native high-refresh PR sequence (2026-10-24)

Root AGENTS records the user's request to consolidate related native-high-refresh
work into the current PR and verify it has merged into main before opening a
successor. Keep repairs on the existing PR; branch history or a local merge alone
is not proof of the remote PR's merge state. Required checks remain in force.

The repository-context order test includes the post-handoff surface capture/render
tail, with render last. Preserve dependency assertions when extending the loader;
a stale last-patch assertion is not evidence of a loader failure.

Comparison-stage fixtures retain strict Clang warnings. Compare source snapshots
with decoded consumers separately from full branch/flag ownership. Treat fused
comparison rereads as a remaining orchestration boundary, not snapshot coverage.

String replacement checks distinguish repeated element ordering from bulk copy,
zero-count flag preservation from new comparisons, and native instruction
oracles from the full decoded translator. Single compares need snapshot locals
even when there is no conditional consumer; repeated compares need ZF storage.

The control-emission patch follows x87 before later orchestration replacements.
Historical reconstruction defers it together with prior independent emitters;
keep staged patch order/index and original golden/behavioral fixtures aligned.


The independent guest ABI stage appends `independent-guest-abi.patch` after the
translation CLI bridge. The index-order assertion checks this dependency.
Historical fixtures omit this new patch only while reconstructing their old
pre-instrumentation starting state; upgrades still apply the full current stack,
including the ABI replacement, and retain idempotence/preservation checks.


Ordinal81 prerequisite extends late patch order through0217; migration fixtures
and the maintained context suffix now include it before final layout routing.
See kernel-objects.md for caller evidence and compiled ABI fault controls.


Request0218 extends late provider order; maintained loader, migration models and
context suffix22 keep it before layout2090. tests/compiler request contracts
resolve providers from src/runtime; ignored experiments are not shipped tests.


Stage0219 extends the mapped compiler-patch suffix before the final repository
layout patch. [Device contracts](kernel-devices.md) identify maintained providers,
source/test routes, actual-header probes and the pending build/game boundary.


The indexed patch-order contract now includes0220 after0219 and before2090;
keep the fixed expected tail synchronized when adding reviewed independent stages.
Sharing contracts: [kernel-sharing](kernel-sharing.md).


Next driver stage: [request lifetime and unresolved Xbox slot evidence](request-lifetime.md).


The0222 [driver-call map](driver-call.md) supersedes the uninstalled-composer note; kernel routing remains unfinished.


Request prefix: [0223 contracts and Thread+50 evidence](transfer-completion.md).

Stage0224: [queue ownership and native acceptance routes](transfer-completion.md#host-owned-request-queue); the maintained patch map includes the new FIFO provider.

Stage0225: [StartIo callback composition and acceptance](transfer-completion.md#startio-callback-composition); maintained maps include the new provider.

Stage0226: [exclusive waiting membership and device queue mirrors](transfer-completion.md#device-queue-mirrors).

Stage0227: [persistent device queue lifetime and scoped scheduler APIs](transfer-completion.md#persistent-device-queue-lifetime).

Stage0228: [read-only caller-owned request adoption and range lifetime](transfer-completion.md#caller-owned-request-adoption).

Stage0229: [original event bytes/atomics and KeInitializeEvent bridge](transfer-completion.md#original-guest-events).

Stage0231 context regression asserts the real33-patch late compiler tail, with
0231 after0229 before2090. Main2130 DPI remains earlier by actual loader order.

Stage0232 context regression extends the exact late compiler tail to34 patches,
0232 follows0231 before2090; the main DPI patch stays earlier by loader order.

Stage0233 context tail now35 patches:0233 after0232 before2090; host routing
policy is in guest_paths.c rather than two kernel_path translate bodies.

Stage0234 context tail extends to36 patches, after0233 before2090. Upgrade
assertions require original host/storage providers and exclude kernel_path.c.

Stage0235 extends the late compiler tail to37 patches, after0234 before2090;
upgrades require the original pool include and exclude native kernel_pool.c.

Stage0236 extends the exact late compiler tail to38 patches, after0235 before2090;
calendar provider/imports replace native RTL time bodies and unused POSIX shims.

Native Online adds 2140 after the 2090 layout migration. The exact late patch
tail now has 44 entries after main integration; historical subsets omit both layout and its dependent
adapter before upgrading to the complete stack. Runtime ordering is unchanged
for earlier patches; see runtime.md and multiplayer-ui.md for the new boundary.

Stage0237 extends the exact late compiler tail to39 patches after0236 before2090;
counted strings/memory prefixes select original code and retire six native helpers.

Stage0238 extends the exact late compiler tail to40 patches after0237 before2090;
whole kernel_rtl.c exclusion selects original critical/status/diagnostic services
and removes the separate TryEnter table. Historical checks read UTF-8 explicitly.

Stage0239 extends the exact late compiler tail to41 patches after0238 before2090;
original printf removes the legacy formatter/cursors/four cdecl wrappers. The
x86 oracle compiles native Win32 varargs; portable contracts keep both host routes.

Stage0240 follows0239; main adds its observer before layout in the late43 tail.
Inspect
[contract and checked frames](guest-numbers.md), not removed bridge bodies.

Crash diagnostics adds the allocation-history patch after allocator dependencies;
the repository-order fixture includes this final observer hook before source
layout. Normalize new patches to LF before refreshing the index: local CRLF
bytes hash differently from Git-normalized checkout bytes on CI hosts.

The fork adds a `limitless` topic (`limitless.md`) for its MapMaker, guest-code
table and scope-wheel notes, owned separately so the shared guides stay under the
context size cap and upstream merges stay clean.

The root texture rules record the user's 2026-11-01 original-based upscale
request and active-pack choice. For that task, preserve prior hybrid artwork
and recovery packs, use verified originals as inputs, and follow the
[original upscale workflow](original-upscale.md). Historical hybrid batch
instructions do not override this task's newer user direction.

Stage0241 extends the maintained effective-tail assertion and historical upgrade exclusions; see [product evidence](guest-integer-product.md).

Stage0242: [division providers, ABI and oracle](guest-integer-division.md).


For patch-switch byte drift, inspect changed source lines rather than dumping a
whole pytest snapshot. Stage0242 exposed reverse-added LF lines in a CRLF source
on Mac. apply-patches.py preserve_line_endings keeps exact unchanged endings and
uses replaced/adjacent source style for new lines, preserving patch text and
final-newline presence before transactional publication. Test both Git
core.autocrlf settings explicitly; a host's global Git config can mask the bug.
See [division migration evidence](guest-integer-division.md).

Stage0243 extends the effective tail and historical exclusions; [memory/bit contracts](guest-memory-ops.md) include native stack-probe and public fastcall ABI evidence.

Stage0244: [counted codec/ownership](guest-text-codec.md); native pointer records are separate from guest records, and fresh heap rollback zeroing is not an all-RAM transaction claim.

Stage0245: [creation/case](guest-string-transform.md); native case strings do not append NUL; libc mapping is not NT NLS equivalence.

Stage0246: [raw codec](guest-text-raw.md); native uppercase truncation returned80000005 despite documentation; keep raw32-bit/no-NUL policy separate from counted conversion.

Stage0247: [stack diagnostics](guest-stack-trace.md); native x86 proves parent ordering/hash and4-argument capture, public Xbox Assert has4 arguments. Full EFLAGS/guest continuation work is still required for real context/SEH.

Stage0248 extends the effective tail to53 original stages; historical exclusions
and the installed shared title feature definition are checked by repository tests.
See [status tracking](guest-status-flags.md) for contracts and pending acceptance.

Stage0249 extends the original effective tail to54 and checks canonical installed
header text; [shift/rotate status](guest-shift-flags.md) records CI repair and tests.

The exact loader-tail assertion now includes0253 context records after0249;
keep all55 entries ordered. [Context/handler contracts](context-records.md).

Stage0258 extends the verified patch-order tail from55to56 with the original
exception dispatcher after0253. test_repo_context and five historical omission
sets in test_patch_updates now include that dependency; old patch bytes remain
unchanged. See [exception contracts](guest-exceptions.md).

Stage0259 extends the patch tail56to57 for execution ownership after0258.
The ordering assertion and five historical omission sets follow that dependency;
see [ownership and test routes](execution-ownership.md).

Stage0260 extends the patch tail57to58 for original host policies after0259.
The ordering assertion and five historical omission sets follow this dependency;
see [host scheduling and test routes](execution-host.md).

PR466 integration with main623acff4 retains0260 and then applies SMAA2470.
The complete maintained tail is59; merge resolution preserves both loader
additions, all historical omission entries and regenerates the patch index.

Shared MSAA resize2600 is last after the temporal-map and Linux/header
migrations. The exact loader-order assertion includes it; five pre-MSAA seed
sets omit it only until full upgrade. Full-stack migration still applies it.

Developer Tools migration integration: historical fixtures omit the Tools family
when its Linux/display prerequisites are absent; complete upgrades still install
the entire current stack. Additive manual-file wrappers2520/2530/2550/2580 use
existing -C1 matching so appended local comments survive reverse application.
Patched code must still match exactly; the small EOF fixture rejects a changed
wrapper body without writing any files. Runtime patch bytes remain unchanged.
Patch2630 extends the explicit Developer Tools tail after2620. The repository
context exact-order fixture now retains a92-entry tail, including2630 before
the source-worktree/shared-depth follow-ups. Index generation and discovery
contracts are unchanged; stage this intended new patch before refreshing.

Patch-index order fixtures now include2955 native explicit-controller prompts;
historical partial stacks defer it with their omitted late-input dependencies.

Patch-order/historical upgrade fixtures include2960 after the late preset sampler.

Hotfix0.6.1 integration retains upstream2955/2960 before2965/2970. The
repository-context order fixture now includes both follow-ups; regenerate the
Git-indexed patch map after staging their final bytes.

Template parity follow-up: additive0261 follows0260 and retains the canonical
register alias optimization from9ee19013 in old runtime consumers. Historical
subsets omit it with0260; complete migrations install it. See [batch/header contracts](compiler-batching.md).

Visibility patch3064 extends the late device tail after3062. The repository-context
exact-order fixture now includes it (109 entries before the final marker patch).
Stage the intended patch before refreshing; focused patch tracking/context tests
and actual full apply/generation/build are separate from historical upgrade suites.

ARM64 integration615 uses a focused worktree; bounded build/system guide notes continue in their existing continuation files to preserve the 64KiB guide limit. See linux-game.md#linux-arm64.

MapMaker context allowlist: see [reader contract](context-execution.md).
