## Revision 48 / v0.3.35

Loosened the adaptive Focal Length bound substantially: the steepest allowed segment is now up to 12 times the overall slope, rather than 3. The screenshot configuration can reach roughly 11x endpoint scale instead of 2.5x, while retaining clearance from the old near-vertical cliff. The 60 cap, depth independence and saved-data preservation remain.

## Revision 47 / v0.3.34

Focal Length now has a depth-aware strong-end limit. The permitted curve keeps its steepest original-layer segment within three times the overall graph slope, preventing a near-vertical last-layer spike instead of only clipping it at 60. The slider accounts for Z Spacing, Z Shift and layer count; inserted layers cannot bypass the limit. The automatic 60 cap remains.

Moving depth controls does not silently change focal calibration. New rigs, Reset and direct Focal Length edits use the safe range. Existing saved/manual samples remain intact until edited. No warning, red marking or generation block is added.

## Revision 46 / v0.3.33

Automatic scale cap is 60, as clarified. Layers at/beyond the camera plane are hidden only in Preview; their Scale/Z values, graph points, list entries and generated data remain. Preview sampling preserves source layer identity for visibility and colour mapping.

Expanded Curve labels Z Position at the top and Scale on the right (90 degrees clockwise); left tick numbers rotate anticlockwise. New-mode GID controls move lower with evenly spread SNV controls. Edit hides GID Start/Layers Above and presents read-only Group IDs without boxes, with Spawn moved into the left slot and remaining controls redistributed. The compact playback icon is a single arrow; scrolling keeps double-arrow/Pause. Compact Curve Expand and Reset swap positions in both modes.

## Revision 45 / v0.3.32

Projection before the camera plane is unchanged. After crossing, scale continues growing from 50 using a positive linear continuation, rather than folding back and shrinking. Values remain finite within the existing 1,000,000 GD scale ceiling. No camera-plane warning or generation block is added.

## Revision 44 / v0.3.31

Z Spacing is now 1.0-30.0 in 0.1 steps, default 30.0. Z Shift remains -300 to 300. Editable Layers Above/Below each require at least one layer, including temporary ECW sliders and removal of original layers.

The Focal Length slider uses a much flatter/safer strength range, with a new default and reset value. Existing saved rig samples remain preserved until edited. Camera-plane crossings no longer throw or block generation: projection uses finite positive scale magnitudes, capped at the existing automatic maximum of 50, including exactly on the plane. No red marking or ratio block is added.

## Revision 43 / v0.3.30

Temporary Layers Above/Below and Z Spacing/Shift controls appear inside the right Preview in expanded Curve, above and below the visible preview area. They share the regular inputs and validation. Layer counts stay read-only in Main Edit. Overlay touch regions no longer pan the preview.

Factory colours match the saved selection: C1 near orange #FF5A00, C2 far red #FF000B, BG blue #287DFF. Preview and generated HSV gradients share the new near/far mapping. P4 preview snapshots migrate older colour-slot ordering to preserve saved appearances.

## Revision 42 / v0.3.29

Expanded Curve has a selected-point details box beside the focal slider, showing point identity, Z Position (1dp) and Scale (4dp). It follows live playback values and displays No point selected when selection is empty.

Large scale jumps remain allowed, with no red marking, warning or generation block.

## Revision 41 / v0.3.28

Distance Between is now Z Spacing: 1.0-300.0, snapped to 0.1, default 30.0. Z Shift sits beneath it with a centred zero and range -300 to 300. GID Start and Spawn are side by side with headings above; controls are redistributed to make room.

Focal calibration is independent of both depth controls. Z Spacing moves layers apart; Z Shift translates the entire layer set. Reaching the camera plane blocks generation with a corrective message rather than changing focal distance. Legacy rigs retain their saved focal calibration through the optional Z1 metadata extension.

## Revision 40 / v0.3.27

Curve axes now follow the currently displayed scale range, including during playback. Removed stale baseline/easing-envelope bounds that compressed a newly flattened curve. The maximum endpoint remains at the top-right for an increasing curve, and scale labels update from the same displayed values. Equal-scale curves use the top boundary.

## Revision 39 / v0.3.26

Preview Zoom now uses native editor limits 0.1�10 and direct editor world-to-screen scale. Legacy relative-fit zoom is migrated; Alt-wheel updates the same Preview Zoom value. Cog/Edit Special setup retains Warp, while regular Edit retains Play Animation. The toolbar no longer opens selected setup markers, and native Edit Special is re-enabled for parallax cogs.

Colour header cells use the same rounded geometry and dimensions as particle cells, with uniform first-row spacing. Factory reset has one descending diagonal; selected-particle green outline is removed. Scroll switches between double arrows and Pause at full opacity. Easing cog is smaller beside the heading. Generate/Apply uses an unscaled native border and gold text.

Focal slider direction is reversed so moving right strengthens perspective; the closest original-neighbour ratio is limited to 3 in addition to the automatic 50 scale cap. List scales display four decimals. CCW grid inset is halved. Expanded graph shows Scale left and virtual Z distance bottom, centred in their gutters.

Playback elapsed time uses actual frame time, with stable graph bounds encompassing the native eased transition. Preview, List and Curve continue to share the same native easing samples.

## Revision 38 / v0.3.25

Generated particles and factory squares now include the preview's horizontal/vertical warp scale. Distance Between has a linked logarithmic 1�1000 slider; typed values remain available. Preview Zoom is 1�100 and X exits the window.

New/Edit expanded Preview controls swap Grid and Warp positions. Edit replaces Warp with a one-shot Play Animation button, also at the same position in expanded Curve. Preview, Curve and List Scale values share the same animated transition. The Play Animation glyph stays a triangle; scrolling and the compact playback control use a quick double-arrow placeholder.

Each generated/applied rig stores colours, shape, warp, zoom/grid/navigation settings and Z direction in backwards-compatible level metadata. Reopening restores that rig's settings; older rigs without a saved preview use the current preview until applied once. Preview changes alone are included when applying.

## Revision 37 / v0.3.24

Scrolling rows use a fixed resting-world lattice, so changing Preview Zoom or Editor Camera no longer repositions rows. The palette lists actual editor particle buttons and retains their object IDs; atlas-only entries are excluded.

Default preview Z stacking is reversed, with Flip Z Order in settings. Generated test artwork uses the selected particle (factory reset uses square 211), both OBJ colour channels with per-object HSV adjustments matching the preview gradient, and matching B1/Z ordering. Existing level OBJ colour is used as the HSV base. Opacity is not copied. Artwork generation remains controlled by Generate test objects.

## Revision 36 / v0.3.23

Preview Zoom supports 0�100 with separate Editor Camera limits. Zero zoom hides the scene safely. Colour header cells use solid colour layers rather than tinting a black texture. Preview grid opacity is 5%.

Vertical scrolling row spacing is halved. Stopping Scroll preserves the nearest cluster, then smoothly centres it. Expanded footer controls use an even 40-unit pitch. Compact Curve Reset aligns with the window top. Generate/Apply is 1.5 times larger, between Settings and a reserved X button. The X has no assigned action yet.

Warp handles now follow the actual unit object's extent at low zoom. Warp Fit uses stable unwarped bounds so dragging does not change its own sensitivity. Zero-size/nonfinite drag inputs are ignored; tiny handles are hidden until zoomed back in. Triangle plus placement and upper triangle reflection are adjusted.

## Revision 35 / v0.3.22

The shape palette has a fixed C1/C2/BG/factory header above the scrolling shapes. Colour tiles fill the header cells with centred labels. Preview Grid toggle is restored. Preview Zoom and Editor Camera stay enabled and remember separate zoom values; Preview Zoom scales the fitted scene uniformly.

List number fields have more inset space, add-layer triangles are larger with balanced plus placement, and the blank List action is removed. Expanded Curve has tighter equal grid margins and four intermediate grid lines per axis with value labels. Reset, Switch and Collapse share their positions in both expanded views. Scrolling repeats every 300 units and smoothly recentres on the single cluster when stopped.

## Revision 34 / v0.3.21

Removed Curve Bend control; Focal Length now sits below ECW. Expanded sliders match compact track length and thumb size. Round controls are 1.5 times larger, with compact rails centred between SNV and the side windows. EPW colour controls and a factory-shape reset cell live in the shape palette.

Scrolling accepts smooth additive dragging in both axes around the vanishing point. The grid follows the unit layer, including vertical dragging. Additional rows enter from outside the resting view.

# Parallen

Local Windows mod for Geometry Dash 2.2091 and Geode 6.0.0-alpha.1.

Open the Edit tab and press Parallen beside Warp. New Parallax creates a full rig; Edit Parallax creates separate Edit Area Scale triggers referencing an existing rig's Effect IDs, with a fresh activation group.

## Revision 33 — Version 0.3.20

- Icon artwork now loads as ordinary transparent PNG sprites embedded in the DLL. Removed the custom DrawNode subclass and all direct native icon vertex-buffer writes involved in the ray artifacts. Shapes/outlines match the approved drawings; native sprite opacity handles dimmed controls.
- Removed the 1.00 snap buttons and callback in both Curve layouts. Removed both grid visibility controls/preferences from the UI; grids remain visible regardless of previously saved visibility flags. Legacy serialized snap fields are retained only for compatibility.
- Add Above/Below are standalone native green triangles with plus overlays, sized against the adjacent round button diameter. Play/Pause and Fit/Editor Zoom stay fully opaque and switch icons to show their state. Warp keeps its existing toggle dimming.
- Preview grid explicitly uses source-alpha blending, so white and black lines both render at 25% opacity. Its restored thickness and 15-unit offset remain.
- Expanded Curve and Camera Zoom sliders normalize normal/selected/disabled thumb images, content bounds and track height to an actual compact-slider reference. Only track lengths differ. EPW action buttons now sit to the right of the Camera Zoom slider/value box; color blocks remain underneath the label.
- Curve Bend preserves the two endpoint values and reshapes the intermediate scale progression. Per the final clarification, the midpoint's value changes too; it remains green in both the graph and List because it is the midpoint, not because its scale equals 1.000.
- Focal Length's automatic projection range is capped at a largest scale of 50. The strongest endpoint determines a minimum focal gap of `max(0.3, nearDepth / 49)`; logarithmic interpolation retains the ordinary factory natural-perspective setting. Bend applies a normalized power across the endpoint interval instead of scaling those endpoints.
- Existing rig values and explicit manual scale overrides are preserved on reopen and unrelated edits. Focal Length replaces automatic samples (including old automatic endpoint pins); Curve Bend preserves the current endpoints while replacing automatic intermediate samples. Explicit manual overrides are not silently clamped.

## Previous Revision 32 — Version 0.3.19

- Replaced the copied level-object icon compositions with direct vector drawings matching the latest reference: split outward triangles, inward collapse triangles, ten-tooth gear, plain-white reset arrow, warp handles, eye/pencil zoom modes, plus, minus, hash, triangle Play, Pause bars and opposing Switch arrows. Shared outlines and optical sizing balance their visual weight; holes remain transparent. Add Above/Below retain native green arrows with the redrawn plus.
- Fixed the actual button offset: replacing a scaled normal image had restored the unscaled content bounds. Icon buttons now explicitly use the image's scaled size for their hit box, centred item/image anchors and a centred image position. This also applies when toggling icons.
- Both expanded footer rows are raised to y=24. Preview's ten color/action controls use a uniform 24-unit pitch centred on the preview; Curve's five action controls are also centred at the same pitch. The rows retain a clear bottom margin.
- Toggle playback uses Pause while active and Play when stopped. Main Edit's existing one-shot playback behavior is preserved.
- Preview grid thickness is restored to its pre-Revision-31 value and opacity is 25%. The 15-unit offset and background-dependent black/white contrast remain.
- A standalone icon-artwork preview is exported from the same contours used by the mod (`dist/icon-preview-r32.png`). Core tests verify filled-contour triangulation and canvas bounds, alongside existing generator/preview regressions. This artwork preview is not an in-game layout screenshot.

## Previous Revision 31 — Version 0.3.18

- Copied the saved Parallen Test icon constructions into native UI nodes, preserving their component objects, colors, per-axis transforms and draw order. Expand, settings, warp, reset, Play (triangle), Grid (hash), Switch (two-way arrows), plus and minus now replace the assigned blank buttons. Fit uses the eye construction; Editor Zoom uses the pencil construction. Add Above/Below combine the native green arrows with the copied plus. Collapse uses the copied back arrow; the one-time snap uses a white 1.00 label. Reserved actions remain blank.
- Reset arrows use a private, shader-free texture conversion to make their fill solid white while preserving the black outline and transparency. Shared game atlases are not modified.
- Inserted List rows retain their normal alternating backgrounds and use orange text in all columns. Original layer numbers remain stable across insertion; an inserted sample between 6 and 7 is labeled 6.5. Selection and conflict highlights remain functional.
- Preview grid lines are half their previous thickness, 50% transparent, and switch between black/white according to background brightness. The grid is shifted 15 world units up/right, preserving its movement with scale-1 objects and its phase at sparse zoom levels.
- Preview has the same brown rounded border as Curve/List in compact, expanded and expanded-Curve sidebar layouts. The expanded Preview's particle-list bottom now aligns with the preview bottom.
- Switch and Collapse join the bottom control rows in both expanded windows. Removed the unassigned standalone footer button beside Apply/Generate.
- Expanded Curve sliders have an identical outer scale (matching groove thickness and thumb size), independent native track lengths, and centres halfway between graph/window boundaries. The vertical slider uses native vertical touch handling.
- Build/test results and capture limitations are recorded in VALIDATION.md. The saved test level was read for reference; no level objects were changed.

## Previous Revision 30 — Version 0.3.17

- New perspective layer model: Layers Above (larger), Layers Below (smaller), Distance Between, and a central 1.000 reference. Factory defaults are 5 above, 5 below and 30-unit depth spacing. Legacy rigs retain their original scales when reopened; adjusting the curve replaces automatic imported samples, while explicit manual scale edits remain overrides.
- Expanded Curve shares Preview's expanded rectangle and switches in place. Preview occupies the right-hand window while Curve is expanded. Focal Length is a vertical slider; Curve Bend is horizontal. Numbers appear on the top/right in expanded mode and hide when compact. White original points, orange inserted points, green unit points and selection outlines replace the old draggable curve handle.
- List columns are Layer / Scale / Group ID, with editable scale/group boxes, single-row selection, matching curve-point selection, permanent orange inserted-row tint, and red invalid/conflicting rows. Manual Group IDs survive changing Start Group ID. New/base settings allow insertion/removal; Main Edit keeps its layer count fixed. The central reference is retained.
- Inserts preserve the original samples and interpolate evenly within each original interval. Up to nine inserts use the agreed position-encoded IDs (1015, 1013/1017, etc.). Collisions are not automatically accepted: red rows block generation.
- Preview dragging is halved. Alt + wheel adds cursor-centred navigation zoom independently of Camera Zoom. Compact view uniformly scales the expanded scene. Its editor-spaced grid scrolls with the 1.000 layer. Native color-wheel controls edit C1, C2 and BG without resetting the view.
- Independent grid buttons in expanded Preview/Curve, contextual scrollable Info, hover tooltips, and Escape-only exit from the main editor. Fit/Warp/Scroll controls remain blank round green buttons. Native Edit Special stays enabled for a valid marker.
- Settings include persistent warning preferences, saved/factory defaults and test objects. More than 25 layers shows Cancel / Generate Anyway unless warnings are disabled. Confirm Before Generate was explicitly omitted. Advanced Mode is a reserved preference with no invented behavior.
- Make Room for Parallax computes a collision-free remap, asks for confirmation, and uses native group/reference replacement on staged objects. Parent groups, area effect links, spawn remaps and Parallen metadata are handled together. Helper blocks stay contiguous, manual IDs retain their status, and replacement objects are created before originals are removed. Native Undo twice restores the preceding level objects.
- Generated rigs now carry hidden native text metadata so manual IDs, inserted positions and exact scales reopen in layer order. Existing rigs without metadata remain supported.
- See [VALIDATION.md](VALIDATION.md) for test results and live-verification limits. Move Z, the reserved fourth List action, Advanced Mode behavior and final icon artwork remain future decisions.

### Perspective definition

This is a Parallen projection parameter, not a recovered physical GD camera distance. For original depth `z = layerPosition * Distance`, let `near` be the nearest positive layer position, `u` the Focal Length slider and `v` Curve Bend:

`f = near * Distance + 30 * 100^(3u - 1)`

`scale = (f / (f - z)) ^ (2^(4(v - 0.5)))`

Factory `u = 1/3`, `v = 0.5` gives natural perspective; the centre remains 1.000. Inserted samples interpolate the original interval rather than moving its endpoints. Explicitly edited scales override their samples. Camera Zoom and navigation zoom are separate scene transforms.

## Previous Revision 29 — Version 0.3.16

- Removed the three-cluster limit and whole-cluster recycling. The shared world-space lattice supplies every visible repetition at each layer's depth, with 450-unit base spacing and right-to-left motion. Warped extents and pan determine visible copy ranges; modulo phase keeps motion continuous across loop boundaries. Only unresolved subpixel repetition density is thinned to one sample per pixel.
- Fit mode disables Camera Zoom's slider and text entry, greys its label/value/background, and dims its track and thumb. In-game mode restores the controls and their saved camera value.
- Warp mode renders only one scale-1.000 reference object, even if the current layer configuration has no exact unit layer. Its resting fit uses that unit object; the shared shape transform still applies to every layer when leaving Warp.
- Collapsing EPW switches Warp off and hides its handles, preserving the transform and resuming the saved scrolling state.
- Generator/preview checks cover copy ranges exceeding three clusters and phase-wrap continuity for fractional scales. Native build/link and tests passed; live visual verification remains pending.

## Previous Revision 28 — Version 0.3.15

- Reference animation now travels right to left. Each cluster has one moving world position; each layer projects `(anchor - travel) * scale`. Its layers align when that world position crosses the preview centre, then fan out with depth. Both movement and the initial 450-unit world spacing use the same layer scaling.
- Exactly three clusters remain allocated. Recycling now waits until every layer has cleared the left edge, then restarts the whole cluster beyond the right edge for every layer, at least 450 world units beyond the rightmost other cluster. This avoids small layers popping into the middle when a slow layer delays recycling. No visible individual layer resets.
- Zoom to Fit uses only the centred resting shape. Pan, cluster positions, scrolling travel, Play/Warp stream activation and intermediate Edit playback scales do not enter fit bounds. Current configured resting scales, shape warp, Camera Zoom and viewport dimensions determine the fit multiplier.
- Reference reviewed from Video Project 4.mp4 by sampling its visible gameplay section. Build/link and generator/preview checks passed; the mod itself has not been visually verified in-game.

## Previous Revision 27 — Version 0.3.14

- New leftmost blank green toggle switches Zoom to Fit (default, full opacity) and In-game Zoom (dim). Camera Zoom remains a separate value; fit applies one uniform display multiplier to sizes, camera offsets and cluster positions around PW's centre.
- Fit includes the layers' warped extents, pan and initial three-cluster footprint with eight-unit margins. It never enlarges beyond the in-game reference. Animated travel is excluded from fit bounds so the view does not continuously zoom out and prevent recycling.
- Camera Zoom occupies a full row below EPW; the centred blank button row beneath is Fit, Warp, Play/Scroll, Reset View, Collapse.
- Scrolling maintains exactly three layer clusters, initially 450 units apart. Layers retain their individual scale-based speeds. A cluster is recycled as a whole only when its leftmost layer edge is beyond the right viewport boundary; it restarts at the left edge, with spacing toward the other clusters where the viewport permits. No layer wraps independently and no extra offscreen clusters are allocated.
- Both modes and layouts share the same fit toggle and cluster state. Warp pauses cluster travel and shows one editable cluster; leaving Warp restores the stream.
- Build/link and generator/preview checks pass. Live visual verification remains pending.

## Previous Revision 26 — Version 0.3.13

- Animated preview duplicates are 450 units apart in both layouts. Copy placement, viewport coverage and per-layer wrapping use the same spacing constant.
- Release build/link and generator/preview checks passed; live visual verification remains pending.

## Previous Revision 25 — Version 0.3.12

- Expanded PW is now a layout of the existing SetupWindow, not a second popup. One PreviewView node renders both compact and expanded PW; switching instantly changes its viewport and shows/hides the relevant controls. Original Edit-only hidden controls remain hidden when collapsing.
- Shape, warp, zoom, pan, playback flag and stream travel share one state and one update path. Compact PW uses the same editor-cube size reference, centre-pivot camera projection and particle renderer as expanded PW, without the previous fit-to-max normalization. The smaller view crops the same scene rather than rescaling it.
- Each animated layer travels at `311.58 * layerScale` units/second, with copies 150 units apart within that layer. Independent per-layer wrapping prevents phase jumps at fractional scales. Warp pauses travel; collapsing does not pause or reset it.
- Expanded buttons, left to right: blank green Warp, Play/Scroll, Reset View, Collapse. Reset View clears pan and its interpolation target in both layouts, leaving the selected shape, warp, camera zoom and stream state intact.
- Left/right warp midpoints change X scale only; top/bottom midpoints change Y scale only. Corners apply one shared scale multiplier, preserving existing proportions. These controls do not introduce skew; the native square/edge handle artwork remains.
- Hidden inputs, sliders and scroll areas are disabled until their layout is shown again. The existing compact Reset/Play, Curve Reset and snap controls retain their functionality.
- Release build/link and generator/preview checks pass. Live UI verification remains pending.

## Previous Revision 24 — Version 0.3.11

- Camera Zoom uses PW's centre as its fixed pivot. Object sizes, panned layer positions and scrolling copy offsets scale together about that centre. Removed the corner-dependent displacement introduced in Revision 23.
- Centred layers stay centred at every zoom. Scale 1 at zoom 1 retains the default editor-cube size reference.
- Projection checks cover positive/negative pan and zoom 0.40–3.00, including centred-layer invariance. Live visual verification remains pending.

## Previous Revision 23 — Version 0.3.10

- Fixed missing particle cells: the picker menu now has explicit full-content bounds and a bottom-left anchor, so GenericContentLayer does not cull it when scrolled to the top. Added a visible selection outline and touch stealing for drag scrolling.
- PW expands and collapses with a 0.24-second eased rectangle transition, independent of GD's Fast Menus setting. Closing during expansion starts from the current rectangle. A blank collapse button is directly right of Play/Scroll.
- Warp, Play/Scroll and Collapse are matching blank round green buttons. The working stream toggle remains intact; Warp still pauses it and blocks panning.
- Renamed Zoom Value to Camera Zoom. The slider starts eight units after the label's actual right edge, with a fitted track and adjacent value box. Unfocused input is restored to the accepted two-decimal value.
- Camera projection now includes the moving bottom-left reference instead of only multiplying sprite size. For each axis, the centred preview uses `(scale - 1) * (halfViewport * (1 - zoom) + pan * baseUnit * zoom)`. This is the world-space corner-follow projection with its fixed reference offset calibrated at zoom 1. Scale 1 stays independent of the pivot; other layers separate on zoom-out when the reference is centred. This model still needs comparison against live helper positions and the supplied in-game examples; passing mathematical tests does not establish pixel-exact native behaviour.
- Retained outlined squares until a particle is selected. Selected particles draw back layers first in both views, keeping smaller opaque shapes visible.
- Release compilation/linking and generator/preview-math CTest pass. Live UI capture failed twice; visual/native-camera verification remains pending.

## Previous Revision 22 — Version 0.3.9

- The previously spare Preview button opens an expanded preview. Closing it restores the compact layout and its Z/GID/Scale table. Preview selections and warping remain available when reopening the expanded view.
- Expanded LW contains an evenly spaced, vertically scrolling four-column picker using the native particle atlas and available editor palette entries. Selected shapes also appear in compact PW.
- Zoom Value has a linked slider and input (0.40–3.00, default 1.00). At 1.00, scale 1 uses a 30-unit cube at default editor zoom (0.75), cancelling popup scaling. Other layers use the same reference.
- Matching round green Warp and Scroll controls, without speed/spacing captions. Warp uses native editor square/crossbar handle artwork at eight outer positions, with centre-based scale/skew and no centre handle. The reference gizmo has a minimum usable size at low zoom.
- Scroll moves repeated preview sets left to right at 311.58 editor units/second, 150 units between centres. Dragging during scrolling affects the vertical camera offset only. Warp disables panning and pauses the stream phase; leaving Warp resumes it with the transformed shape and preserved vertical offset.
- Large rigs use at most 250 representative layers in expanded PW; generated level objects are unchanged. The stream keeps enough copies to span PW with offscreen overlap rather than allocating based on potentially enormous layer scales.
- Generator and preview-math checks cover zoom calibration, scroll speed/wrap, warp pause, corner scaling and edge skew. Native build/link passed; live UI verification is recorded in VALIDATION.md.

## Previous version 0.3.8

- Curve grid strokes halved, retaining the current outer window border thickness.
- Minimum scale appears once beneath the bottom-left grid corner; the duplicated left-axis minimum is omitted. Bottom labels, including the maximum, are centred on their corresponding vertical grid lines.
- Z, GID and Scale all turn green in a locked unit-scale row, matching the Curve point.
- Release build/link passed. In-game visual confirmation remains pending.

## Previous version 0.3.7

- Locked unit-scale entries show green Scale text in the List, matching the locked Curve point. Highlighting follows the snap toggle.
- Curve border now uses the same dark brown and 1-unit stroke as the List border. Curve background and grid colours are unchanged; grid strokes retain their match to the Curve border thickness.
- Curve plot has equal 12-unit margins on every side. Grid segments end at the maximum-value top/right boundaries instead of extending to the window edge. Left-axis labels rotate 90 degrees anticlockwise and remain at one decimal place.
- Release build/link and generator/regression suite passed. Visual confirmation remains pending.

## Previous version 0.3.6

- Raised each List row's inner bottom edge by 1.5 units while keeping its top edge fixed. Text is vertically centred using the adjusted inner box's midpoint; column positions and outer row heights are unchanged.
- Release build passed. Visual balance still requires in-game confirmation.

## Previous version 0.3.5

- List row insets use equal 1.5-unit top/bottom padding. Internal dividers lie on row boundaries; the final row has no black bottom divider.
- Curve point radii reduced to 0.75 units (0.4 for dense curves). Grid segments and the rounded border now use the same 0.6 stroke setting.
- Settings sliders are centred on the midpoint between the left and right panel borders. Labels form a right-aligned column with a 10-unit gap before the value boxes, whose right edges still match the visible slider ends.
- In Edit Parallax, Easing heading/gear moved to Y=110, easing selection to Y=86, and Move Time to Y=55, distributing them more evenly below GID Spawn and above the footer.
- Footer settings cog is scaled to the actual displayed diameter of its neighbouring green button, matching the other green buttons.
- Release build/link and generator/regression suite passed. Visual layout remains unverified.

## Previous version 0.3.4

- List row background strips and their rounded clip now meet the inside edge of the outer border, removing the previous four-unit side gaps. Text retains its previous global column centres.
- Curve grid left/bottom margins reduced equally from 22 to 16 units, with the one-decimal axis labels repositioned accordingly.
- Axis text uses the same native bigFont glyph geometry and spacing with a private CPU-generated fill-only atlas. Dark baked outline/shadow pixels are masked out before the texture is uploaded through the standard texture API. GD's standard text shader is retained; no custom shader code is created or installed. Other fonts and labels are unchanged.
- Matching SD/HD/UHD atlas dimensions are checked before use. Font-image or texture-creation failures log an error and retain native text rendering instead of replacing it with invalid data.
- Release build/link and generator/regression suite passed. A native zero-glyph sample confirmed 224 bright fill pixels and 278 dark outline/shadow pixels. Runtime appearance and font loading still require in-game verification.

## Previous version 0.3.3

- Curve grid left/bottom margins reduced equally from 30 to 22 units, with axis numbers repositioned into the smaller gutters.
- Fixed invisible List row styling: GD's GenericContentLayer hides zero-sized direct children, so row backgrounds/dividers now live inside correctly positioned 24-unit-high row containers with the text. Alternating full-row tones, rounded darker insets and black separators survive scroll culling together.
- Removed the extra inner border around the List window; the outer rounded surround remains.
- Release build/link and generator/regression suite passed. Source-level diagnosis matches GD's scroll-culling implementation; in-game visual confirmation remains pending.

## Previous version 0.3.2

- Removed the custom Curve-axis font shader after two v0.3.1 popup-opening crashes reported identical NVIDIA OpenGL driver access violations. The shader is the leading suspect; removing it requires in-game confirmation to establish whether the crash is resolved. Axis text temporarily uses unmodified native bigFont rendering, including its baked outline/shadow.
- Both right arrows (opening selector and easing selector) point right again, with their artwork flipped vertically instead of pointing down.
- Opening window height reduced from 215 to 190 units, removing excess space above the rig count while retaining centred controls.
- Release build/link and generator/regression tests passed. Source inspection confirms no custom shader creation or assignment remains. Runtime New/Edit opening checks remain pending.

## Previous version 0.3.1

- Curve numbers use one decimal place and the same bigFont glyphs with a fill-only shader masking the atlas's baked outline/shadow. Grid left/bottom margins both measure 30 units. Curve dots are smaller again (0.9 units, or 0.5 for dense curves).
- List headers are Z, GID and Scale, centred on the same column positions as their values. All row text is white bigFont at a common scale. Z reflects each layer's generated Z order (matching its GID). Alternating whole-row tones, darker rounded insets, an inner surround and thin black dividers follow the supplied comment reference.
- Value-box right edges align with the visible groove ends, including the easing chooser's inputs.
- Regular Edit Parallax Play is a one-shot restart action with a 0.2-second original-state hold before animating to edited values. In-place Edit-set Play retains its existing toggle behavior. Preview squares are vertically and horizontally centred when reset.
- Added one unassigned blank green Preview button and one in the footer's left gap. The text-fitted Apply/Generate button is centred between the panels; the settings cog and new footer button are centred in their remaining gaps.
- The selector's small Parallax heading is removed and its number box is closer to Edit Parallax. Its right arrow points down. The right easing arrow also points down, and Easing is centred above the selected easing name.
- Release compilation/link and the generator/regression suite passed. In-game visual checks, playback interaction and the GPU-compiled fill-only font shader remain unverified.

## Previous version 0.3.0

- Generated test-object stacks now sit 30 units left of Spawn, at the same height.
- GD's Edit Special button opens the same in-place parallax settings as the Parallen toolbar when a generated cog is selected. Normal objects retain GD's normal action.
- List styling follows the supplied GD comment-list reference: rounded brown rows, alternating brown fills, a dark rounded surround, and native fonts. Four blank round green buttons are stacked along its left side, intentionally with no action assigned yet.
- Preview and Curve controls are stacked outside their panels on the right, all using the same button size and 24-unit vertical spacing. Middle labels and value boxes are closer, with shorter centred sliders.
- Min/Max fields display three decimal places initially, while sliding, and after finishing text entry. Existing stored trigger precision is retained when unrelated fields are changed.
- Preview has a rounded black background with no grey border. Curve uses matching corner radius, with sampled reference colours: background RGB 161/88/44 and grid/number ink RGB 148/78/39.
- Curve reserves left/bottom gutters for live scale numbers on both axes. Grid lines extend to the top and right of the panel. The horizontal scale labels represent the evenly spaced input scales; the vertical labels represent the resulting scales.
- Curve lines are thinner. Circular layer points are smaller and drawn after every line segment, so lines cannot cover the points. The draggable handle is a hollow white circle.
- Release DLL compiled and the existing generator/regression suite passed. Visual layout and Edit Special interaction still require in-game verification; previous game-capture attempts timed out.

## Previous version 0.2.8

- Corrected the previously missing base-rig modification path. Selecting a base Area Scale rig's marker now opens its full settings with Apply, retaining its current activation group and saved layer scales. Applying changes replaces that base rig's Spawn, Area Scale controls, Move/Follow controls, camera/corner/vanishing-point helpers and marker at the original anchor. It does not generate a new Edit Area Scale batch.
- Edit Area Scale markers continue to modify their own batch in place. Both kinds leave objects untouched on cancel or unchanged Apply. Replacement reuses the selected parallax's IDs instead of treating them as collisions with a different rig.
- Independent Edit batches and layer artwork are excluded from base-rig replacement. Layer-count or GID Start changes are rejected when dependent Edit batches exist, to keep those references valid.
- Release build and tests passed. Added coverage confirms every generated base-rig object is included and other rigs, Edit batches and layer artwork are excluded. In-game replacement remains unverified; native replacement Undo still takes two steps.

## Previous version 0.2.7

- Edit Area Scale batches are discovered independently from their base rigs. Selecting an Edit-set marker reopens that batch's saved scale values, Spawn GID, duration, easing and rate, with the base rig used only as the playback starting state.
- Edit-set markers now use the Edit batch's own activation group. For v0.2.6 markers that incorrectly referenced the base rig, an adjacent Edit Spawn can identify the batch until Apply repairs the link. Ambiguous batches prompt for one set.
- Apply with changes replaces that batch's Spawn, Edit Area Scale triggers and marker at its existing location. It does not remove the base rig, layer artwork or other Edit sets. Replacement creation must succeed before any previous objects are removed. Existing objects are checked for changes before replacement.
- Closing without Apply, or applying unchanged settings, leaves the batch untouched. Timing/easing-only changes preserve its exact layer scales instead of recalculating a default curve.
- Native undo records replacement as two steps: Undo once removes the replacement; Undo again restores the old batch. Redo twice reapplies it.
- Release build and generator/recovery tests passed. Tests verify independent Edit values, complete/uniform batch recognition, marker ownership and base-rig exclusion. In-game replacement and Undo interaction remain unverified.

## Previous version 0.2.6

- Generation adds the marker from the single-object Parallen Test reference (object 3646), one standard grid square (30 units) right of the Spawn trigger at the same height.
- Select a generated marker and press the Parallen toolbar button to open that rig's Edit Parallax view directly. Multiple markers from the same rig are accepted; markers from different rigs prompt for one rig. Without a linked marker, the normal chooser/direct-New route remains.
- Markers persist their rig link through the original rig activation-group membership. Markers generated with Edit triggers link back to the original rig, rather than the fresh Edit activation group.
- Release DLL build and generator tests passed, including marker offset, serialization roundtrip, extra memberships, wrong rig/object rejection, and exactly one marker per newly generated rig. In-game interaction remains unverified due to capture failures.

## Previous version 0.2.5

- Pressing Parallen in a level with no compatible rigs opens New Parallax directly. Levels with existing rigs retain the New/Edit chooser. Inventory is checked on every click, including after generating or undoing a rig.
- Release DLL compiled successfully; in-game routing verification remains pending.

## Previous version 0.2.4

- Fixed positioning for all setup and easing sliders through one shared placement helper. It measures the native groove centre in the parent coordinate system and moves the slider as a whole to the requested centre, accounting for CCLayer anchors, internal offsets and scaling. Thumb interaction stays in the same transformed hierarchy.
- Successful Release build. Each slider logs its requested and resulting track centre when created for runtime verification. Visual playtesting remains pending.

## Previous version 0.2.3

- Opening window is narrower, with automatically sized New/Edit buttons at double the previous text scale. The centred Parallax selector uses horizontal native arrows and a boxed number below Edit. Rig counts use singular/plural wording.
- Removed the Preview and Curve headings. Their Reset, Play and snap controls use identical blank round green buttons. Toggle states fade to one-third opacity when off.
- Increased drag sensitivity from 0.55 to 1.8 while preserving interpolation and eased stopping.
- Settings sliders share a common horizontal centre and width, placed halfway between their associated value rows.
- Generation Settings includes an opt-in Generate test objects checkbox on both setup screens. It adds one stacked solid square per layer, all on B1, using each layer GID as both group and Z order. White-channel brightness progresses from -1 (black) to 0 (white).
- The Easing gear opens a native-styled 19-choice grid with live GD easing previews, selected-choice highlight, restart, Duration and Ease Rate inputs/sliders, and OK. This recreates the pictured chooser because its native Windows constructor is not available in the SDK bindings.

Validation: Release DLL built; generator and test-square checks passed. The installed v0.2.3 was confirmed loaded in Geode's log. Visual inspection was blocked by repeated Windows capture timeouts.

Precision: a temporary Area Scale object, never inserted into the level, was assigned X=1.0815 and Y=1.234567. GD's native serializer saved X=1.0815 and Y=1.23457. Area Scale storage therefore supports more than two decimal places; the native field display is not the storage limit. Extra stacked triggers are unnecessary solely to get in-between values. The startup probe logs this result when an editor is first opened.

## Previous version 0.2.2

- Applied the supplied New/Edit layout diagram for placement: Preview above Curve at left, settings in the centre, and a full-height List at right, retaining native GD inputs, sliders, buttons, arrows and fonts.
- Reset controls sit inside their corresponding panels; Edit Play sits below Preview Reset, and the 1.00 snap toggle stays inside Curve.
- New has Min/Max Scale, Layers, GID Start and GID Spawn. Edit has Min/Max Scale, GID Spawn, Easing with rate cog, and Move Time. Immutable Edit rig settings remain available internally for validation.
- Generate and its separate blank-popup cog sit below the central settings. Both titles show the parallax index.
- Preview rendering is clipped to its own panel, while panning remains unrestricted. Input regions leave the panel controls clickable.
- Corrected the initial Edit easing label to display the rig's saved easing choice.

## Previous version 0.2.1

- Both setup screens use click-and-drag preview panning at 55% input sensitivity, with exponential interpolation and a short eased stop toward the final drag target. Reset View clears the target and current position immediately.
- Removed the joystick and visible List scrollbar; the list remains scrollable.
- Added a cog immediately beside Generate on both screens, opening an empty native GD popup. The existing Edit easing-rate cog is separate.
- Matched the Parallen toolbar button's stored animation scale and animation settings to the Warp button.
- Preserved Reset Curve, Reset View, Edit playback, and Snap to 1.00.

The layout diagram was supplied after version 0.2.1 and applied in version 0.2.2. The drawn joystick is superseded by the agreed drag panning; the Curve lock position uses the existing native 1.00 snap toggle.

Validation: updated Release DLL compiled with MSVC using the existing local Geode SDK, generated bindings and cached libraries. The generator CTest passed (216 curve/layout combinations plus boundary checks). In-game appearance, drag feel and toolbar animation still need playtesting. Fresh SDK configuration attempted a network download and failed; `native-build/Parralen.vcxproj` is a local fallback that references the existing dependencies without rebuilding them.

## Previous version 0.2.0

- Smaller setup window, smaller labels and number fields, native sliders, black preview, and native easing arrows.
- Every group on a generated vanishing point is marked as a parent, including all its layer groups.
- Fade Time defaults to 0.5 seconds.
- All 19 native easing choices. The gear opens Easing Rate. Playback uses GD's own easing implementation.
- Two-circle joystick, twice the previous speed, smooth acceleration and deceleration, with no position clamp. Squares can travel outside the preview area. Reset View recentres them.
- Parallen's toolbar button matches Warp's dimensions and uses a native green button background with a layered-squares symbol.

Existing rigs are not silently rewritten. The parent-group correction applies to newly generated rigs; existing markers can be corrected using GD's group editor.

## Build

Use Visual Studio 2022 with MSVC 19.44 or later, CMake 3.25 or later, the Geode v6.0.0-alpha.1 SDK and its GD 2.2091 bindings. Set GEODE_SDK to the SDK folder and use the Geode CLI for normal packaging. The core checks can be built separately with PARRALEN_CORE_ONLY=ON.

## Validation

The native DLL compiles successfully. Generator checks cover 216 curve/layout combinations, 30- and 100-layer group layouts, shifted groups and Effect IDs, ten memberships per vanishing point, parent flags for every membership, unchanged-property sentinels in edit triggers, all easing identifiers/rates, and the 0.5-second default.

Visual playtesting of version 0.2.0 remains pending: computer capture timed out, and the computer-control tool subsequently paused following Escape. Do not treat a successful compile as visual verification.
