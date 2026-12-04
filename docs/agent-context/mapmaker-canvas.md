# Responsive MapMaker canvas

`mapmaker_canvas_widgets` rebases the ten animated HUD records at778A00,
stride48, initialized by00334EB0. Cached X endpoints and widths are affine in
screen width and percent origin; slot0 startX and slot2 width identify their
current basis, including reinitialization. Current X follows the original
sqrt(phase) interpolation for entering/exiting widgets. Y, opacity, visibility,
clocks and editor state stay intact. The canvas tick updates before drawing;
restoring4:3/preview rebases the records too. No menu rebuild is necessary.

The small tile-model preview has a separate world-space path. Additive2640
wraps30CCD0 and32DBA0 for the two root-editor calls. The root HUD computes its
frame height using the screen-width denominator at3115B8/311623 even though
its X metric stays proportional to640. `mapmaker_canvas_preview_frame` fixes
the authored4:3 border rectangle before30CCD0 draws it, retaining width and
bottom anchor. The modified stack arguments intentionally remain for the
immediately following preview call (3116B2/311705). Other border callers and
inactive canvases bypass the repair.

`mapmaker_canvas_preview_rect` maps these same fresh edges to the original
640-wide world canvas. It restores the native22-X-unit content viewport
inside the24-X-unit border (3077F2..3078B9/311534..31162F), with its
3:4 height and the shared center. Both render and clip rectangles use this
inset, so arrows and model share the authored scale. Native live measurement
is frame47,295,201,410; content center124,352 and size140x105. The earlier70% model-only shrink is removed. Eight viewport words at
[778D34]+4..20 are temporary; animation targets stay intact. The preview scope
suspends the expanded canvas hint, undoes the inherited Hor+ lens via1C5D0,
flushes, and restores viewport/lens/placement/tag. Full3D view, other callers
and4:3 stay native. No model transform or asset moves. Canvas fixtures lift
both production wrappers, check border/model centres, proportional geometry
across output shapes, deferred lifetime, argument guards and restoration.

The [keyboard shortcut panel](controls-options.md#mapmaker-action-hints) uses
this same logical screen width for its right anchor; its rows keep the native
font metric and move clear of intersecting menu rectangles. Controller layout
remains original. Its fixture covers4:3/wide anchors and dialog placement.

Native GCC acceptance keeps fatal warnings in pointer mutation fixtures: fault
replacements retain references to locals/helpers whose behavior was removed.
The full menu fixture defines POSIX/default libc declarations, aligns its GCC
floating-point contraction policy before guest stub definitions, and checks the
inactive canvas placement helper. Compile failures are never mutation evidence.
The crane scissor fixture extracts both production legacy GL functions
(`native_canvas_w` and `native_apply_scissor`) and checks full-canvas scaling,
partial viewports and offscreen isolation without requiring a GL device.
Comprehensive acceptance evidence is in STATUS (2026-11-28). Windows live
transitions and Linux CPU fixtures pass. Follow-up widget rebasing passes78
Windows and27 Linux checks; root/menu/picker resizing and clicks pass live on
Windows. Mac/legacy GL and Linux game visuals, physical
controller/multiplayer editing and maximum-capacity live maps remain pending.

Authoritative behavior: [player/developer guide](../mapmaker/mapmaker-widescreen.md).

<!-- packet:start -->
`pc_mapmaker_widescreen.inc` owns the 2D scene-102 logical canvas. It uses the
existing `pc_display_hud_scale` output policy and a recorded renderer canvas hint,
with guarded snapshots of up to 16 full guest views, screen width,
pointer transform and four pointer bounds. The guest render target is unchanged.
The mode tick runs before menu input; the grid draw hooks also synchronize it.
The `editor+0x25C & 0x02000000` preview branch, scene changes, narrow outputs
and the developer-off switch restore the owned canvas. New viewport/display
state is not overwritten. No settings or map data are rewritten.
<!-- packet:end -->

Verified US view model: pixel width/height at 0x783DE4/0x783CCC;
left/top at 0x783DD8/0x783CC0; cell widths at 0x783DE0/0x783DDC;
pixels per cell at 0x783F2C/0x783F28 and their inverse at 0x783DD4/0x783F20.
`00308B10` consumes the forward transform; `002F8140` consumes its inverse.
`00308F40` fits the initial view, so its additive responsive-canvas patch wraps
the generated original to preserve vertical zoom. Regenerate after adding this
wrapper. The `00080EA0` menu transform setter independently recomputes the
percent scale from 0,0,640,480 (factor0.01). Preserve that 640x480 metric
scale and translate both horizontal edges by (canvas_width-640)/2. Expanding
the percent scale stretches tile thumbnails and enlarges toolbar icons. The
field consumes the extra width; proportional widgets remain centred. Partial
views retain their original transform. Restore caller arguments using the entry stack frame, since translated
RET advances ESP. Temporary menu views retain canvas ownership for input.
Never edit the generated C.

`pc_display_ui.inc` resolves placement for an active canvas while retaining
the logical scope's placement for restoration. `pc_display_ui_canvas_reset`
flushes the previous scope and restores AUTO with the guest registers saved.
This clears the canvas hint before the next scene. Each flushed scope records
placement 8 with a validated `0xCA4E0000 | width` tag (zero resets), then STRETCH
for editor widgets. Original STRETCH effects temporarily use the original canvas.
`graphics/ui_canvas.h` supplies the shared hint validation and screen-space undo.
Capture and interpolation snapshots record the raw canvas intent separately
from placement, so a frame starting between scopes retains it.
The additive `*-mapmaker-ui-renderer.patch` follows the final portal-scissor
patch in `tools/build/apply-patches.py`: programmable screen-space constants and
transformed FVF normalize the new width before clipping, the full viewport is
retained, and scissors use the same width. Partial/offscreen viewports and world
programs keep guest dimensions; recorded guest state/resources are unchanged.
The legacy GL GPU, CPU fallback, transformed FVF and scissor paths share that
policy. A viewport squeeze alone clips the additional right-hand workspace;
the pre-clipping projection contract is covered by production-source tests.

`pc_menu_mouse.h` supplies a height-scaled, left-anchored inverse. Unlike the
centred fit, it derives horizontal coordinates from the recorded integer width and vertical
coordinates from 480, matching renderer rounding at both edges.
`pc_menu_mouse_guest.inc` chooses it only for the active editor canvas; editor
pointer, menus, footer and row hit tests all use that same adapter. The pointer
tracks canvas/client dimensions to reproject after a resize without taking
ownership from a stationary controller on ordinary frames.

Tests: `test_mapmaker_canvas.py` exercises production guest-memory policy and
projection/picking invariants across output shapes; `test_mapmaker_widescreen.py`
keeps deferred-scope mutations and the fallback fit; `test_mapmaker_pointer.py`
covers resize and stationary-controller ownership. These and the shared UI/menu
regressions are registered in `tools/ci/runtime-suites.json`. Native Windows
build/tests and measured visual checks are in STATUS. Mac/Linux use the same
policy and canvas adapters; native visual checks remain pending.

The active full editor camera can already have the canvas aspect in its fresh
projection. `pc_display_camera` corrects horizontal scale by the selected output
aspect divided by that original matrix aspect, rather than widening twice.
GPU projection and CPU frustum share the correction; partial views and inactive
editor cameras retain the base path. Canvas fixtures cover original4:3 and
already-expanded matrices; cutscene/decal/FOV regressions protect other cameras.

## Tile picker viewport repair (2026-12-01)

The tile picker uses descriptor52DDFC (tick316920/draw316B30), not the two root-HUD callers. `mapmaker_canvas_picker_rect` temporarily maps its world viewport and clip X coordinates to640 and restores its180x135 model fit. The right-half centre is recomputed from the current logical width on every draw, so a cached640-wide preview survives resizing. Other descriptors, inactive canvas and4:3 remain native. The same preview scope flushes and restores all eight viewport words and the projection. `test_mapmaker_canvas.py` covers stale picker coordinates at853/913/1280 logical widths, model size, clip, restoration and unrelated descriptors. Live acceptance is separate.

316B30(menu) tail-forwards its verified argument to32DBA0, so the picker scope validates that argument directly. The controller-owner getter774B0 deliberately skips this type0 picker. ARM widget restoration permits floating-point round-trip differences in owned X fields (measured7.63e-6 logical units); metadata, phase/timers and inactive calls remain bit-exact.
