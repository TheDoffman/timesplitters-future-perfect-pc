# MapMaker display layout

MapMaker's 2D editor automatically uses the selected widescreen or ultrawide
output, including Auto resolution changes. The grid fills the expanded canvas;
menus and preview tiles retain the original proportional UI scale. Toolbar
placement, drawing and picking share that logical canvas. Extra width shows more
of the map; it does not stretch tiles, icons or text. There is no player setting
to maintain separately from the game's existing display options.

The original 4:3 and portrait fit, MapMaker play (scene 100), and the editor's
3D preview keep their existing rendering paths. The optional raised limits,
overlap and stacked-item switches are independent of display layout.

The small tile preview and purple outline retain their original4:3 proportions
when resizing. Border and model share the same bottom-anchored rectangle while
the surrounding editor uses the expanded canvas. The tile and arrows retain
the original inset within the outline.

## Action hints

Keyboard/mouse controls have their own compact shortcut panel, with smaller
text and mouse icons, spaced rows and a padded section divider. Mouse icons
have a smooth, subtle white edge filtered with the artwork, no individual
background, and stay within their rows. The same smooth edge is used on the
regular keyboard and controller artwork throughout the game. The controller
Help question mark is centered between the four face buttons; its clickable
area follows the same position. Its Mouse Controls
section shows the supplied mouse images with a contextual left-click action,
right-drag panning and wheel zoom on separate rows. Open menus show left-click
selection and right-click Back. The Keyboard section below shows each currently
assigned key beside its action (Select/Place, Back, Rotate, Delete and other
context-specific actions). Unavailable actions are omitted. The panel follows
the output width and moves clear of open dialogs; it does not use controller
button positions. The2D navigation instructions are hidden in3D view.

Using a controller restores the original controller diagram automatically,
with the supplied game button artwork replacing its old face-button sprites.
The full button diagram sits in the bottom-right corner; its central question
mark opens the original contextual Help mode and moves with the buttons.
Keyboard/mouse use restores the shortcut panel. Connecting an idle controller
does not change the view. Key labels follow Controls settings. The full
Controls menu remains available for detailed help.

## Implementation

`src/interface/pc_mapmaker_widescreen.inc` expands the logical UI width from
640 to the selected output aspect times 480 while retaining the 640x480 guest
render target. A recorded canvas hint changes screen-space normalization before
GPU clipping, then uses the full output viewport. Scissors follow that canvas;
both axes retain the same physical scale. Full-screen effects retain their
original canvas. Common and legacy GL renderers share the policy. The
original full views' right edge, width, centre and controller pointer bounds
follow the same canvas; other viewports are left alone. Owned values are
restored on exit, preview or return to 4:3 without replacing another owner's
viewport or display dimensions. Restoration flushes the final deferred batch
before resetting the renderer placement.

`sub_00308F40` is the original default-view calculation. Its new shared wrapper
preserves the original vertical zoom and map centre, then exposes the extra
horizontal cells. Live width changes update both cell-to-pixel and inverse
picking values together. The menu transform setter `sub_00080EA0` follows the
new canvas when converting percentage positions. It translates the original
640x480 menu region without expanding its percentage scale, preserving square
previews and icon sizes. Partial views keep their authored transform. Existing zoom, pan, occupancy and file-format rules
remain owned by the game.

All editor menu routes use `pc_menu_mouse_canvas_position` through the shared
menu adapter. Its inverse matches the canvas projection, including fractional
output ratios, integer canvas rounding and a letterboxed client window. A
stationary mouse is reprojected once when the canvas or client size changes;
normal stationary frames still permit controller navigation.

`TSFP_MAPMAKER_WIDESCREEN=0` is a developer comparison/recovery switch. It is
not needed for normal play or supplied by the launcher.

## Validation

Asset-free tests cover 1080p, 4K, 16:9, ultrawide, 32:9, unusual output sizes,
4:3 and portrait; square grid cells, inverse picking across the full width,
repeated frames, resize, default zoom, preview/scene restoration and pointer
ownership. The existing deferred-batch and pointer mutation tests remain in
place. See `tests/mapmaker/test_mapmaker_canvas.py`,
`test_mapmaker_widescreen.py`, `test_mapmaker_pointer.py` and
`tests/graphics/test_ui_layout.py`.

Measured Windows build and visual results belong in
[STATUS](../project/STATUS.md#responsive-mapmaker-canvas-2026-11-28). Native
Mac/Linux visual acceptance is tracked separately in the Mac backlog.
