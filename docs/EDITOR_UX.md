# Studio editor experience — v0.5 direction

The v0.4 build proved that C++, Qt and OpenGL could draw cubes, transform them,
and display texture assets. It did **not** yet feel like an editor. This iteration
focuses on the actual authoring workflow rather than increasing the feature count.

## The job Studio must solve

1. Author a **build layout**, including controller and inputs/outputs.
2. Author the **formed visual model** at arbitrary Minecraft-block scale.
3. Inspect/select/rename/organize components without fighting panels.
4. Import existing Java Blockbench/Minecraft model geometry as editable cuboids,
   then assign the mod's PNG textures and correct UVs.
5. Keep all editable sources portable in a Studio document.

## Workspace contract

- **Build** presents the construction layer editor and its palette. Geometry tools
  are hidden; the selected layer and controller location remain visible.
- **Model** gives priority to the 3D canvas, a vertical tool rail and searchable
  Outliner. Model creation and navigation are always one action away.
- **UV / Texture** remains attached to the *same* formed model and selection,
  surfacing face/texture tools instead of creating a separate file/document.
- The Object Inspector is contextual to the selected model part. Model geometry
  can be edited both in the viewport and with precise 1/16-block coordinates.
- Undo/redo, project save, and a true **frame selected** action work across workflows.

## Ore Washer acceptance exercise

The shipped demo is **not** the current real Ore Washer; it is an editable
historical proof-of-concept. The acceptance test must therefore use the actual
Forge resource files, not the demo:

1. Use **File > Open Ore Washer reference project** to load the actual 3×2×3
   construction layout and static `mechanical_ore_washer_north.json` model
   from the bundled samples (origin: the Magneticraft2 mod repository).
2. The importer anchors pixel-space geometry to the build controller;
   it handles the model's unusually large/negative coordinates.
3. Use the Outliner search to locate and rename groups and inspect large numbers
   of elements. Move a beam with the gizmo; verify snapping and undo/redo.
4. Import matching PNG textures from the mod and inspect face UVs.
5. Save/reopen the Studio project. Verify geometry, selection, references, and
   the edited UVs persist.
6. Load the bundled rotor and input-pulley JSONs as **separate groups**. Pivot and motion import/creation
   is a follow-up milestone, not silently assumed from a baked model.

## Known limitations (do not overstate)

- Minecraft JSON import supports **`elements`, face UV, aliases, and axis-angle
  element rotations**. Unresolved `parent`/custom loaders are explicitly rejected
  or warned. It does not yet support Minecraft's `rescale` exactly.
- Imported namespace texture references are not automatic PNG bytes. Load the
  PNGs separately. Vanilla references use the procedural preview if missing.
- Hierarchy is group/part organization, **not** an implemented parent-child
  transform rig. Multi-selection and paintbrush UV editing are not implemented.
- The Forge exporter currently exports construction JSON; formed-model runtime
  and tiled block cell models are future work.
- Screenshots from CI verify window/controls and basic event handling; real
  Arch Linux/KDE input testing remains the next required acceptance step.

## Post-rework priorities

- Real import mapping for the washer's moving model parts, with named pivots.
- Multi-select, true group transforms, keyboard transform entry and align tools.
- Texture atlas/library and paint workflow using actual Magneticraft2 assets.
- Safe, validated tiled model export to the Forge mod (separate integration PR).

Bundled model source references:
- `samples/ore_washer_models/mechanical_ore_washer_north.json`
- `samples/ore_washer_models/mechanical_ore_washer_rotor.json`
- `samples/ore_washer_models/mechanical_ore_washer_input_pulley.json`

They are copied from the user's `hypersmc/magneticraft2-1.20.x` repository;
they are not recreated approximations. The dynamic renderer's additional runtime
transforms remain separate and are **not** inferred by the JSON importer.

### Accurate texture workflow

Import Java model geometry and then load missing resources from an installed
Minecraft client JAR or unpacked resource pack. Resolve the exact
`namespace:block/path` to `assets/namespace/textures/block/path.png`. Give
immediate, visible feedback about unresolved references: magenta checker +
list of missing IDs. Never show an invented spruce/copper material as if it
were the real texture. Embed only required textures in the editable project.
This operation must be offline, leave custom PNGs untouched, and not bundle
Minecraft assets in the public source repository.

## Home navigation and workspace layout (v0.7)

Home suspends the editing surface, rather than closing its document. The Current Project card and File → Resume project (Ctrl+Shift+R) restore the same live document, including unsaved edits, history, selection and workspace; playback is paused while Home is visible. Save/Save As remain available on Home when a document is active. New, Open, examples and application exit still check for unsaved changes before replacing/closing it; cancellation leaves the live document intact. This is session navigation, not crash recovery or multi-document editing.

The modeling context toolbar lives inside the canvas on its own row, independent of the global workspace tabs, so saved Qt toolbar layouts cannot push the global navigation around. Inactive modeling controls are disabled; the camera selector remains available. Mechanical controls retain their minimum sizes inside scrollable animation panels. An empty selection clears stale property/UV values and the UV atlas displays an empty-state hint.

## Camera navigation

Build and Model share camera controls: left-drag empty space or Alt+left-drag to orbit in Perspective; right/middle-drag pans; wheel zooms at the cursor on the camera target plane. Top/Front/Right remain orthographic and left-drag empty space pans. Orbit tracks the direction of the drag; panning uses the actual camera right/up vectors with world-units-per-pixel scaling. Camera drags do not deselect geometry or start edits. Build's explicit Frame centers on the current construction layer; changing workspace no longer resets the view automatically. Model tool handles and draw gestures still take precedence over normal left-drag navigation.

### v0.7 interface cohesion pass

Home is now a bounded desktop project launcher: active document/resume, create or
open, recent projects, then secondary examples. It does not replace the live
document; navigating Home retains the document, undo history and editor layout.

The editor uses neutral charcoal surfaces, compact controls and copper only for
active/primary actions. Build opens a horizontal split between the existing 3D
preview and editable layer canvas; model docks and modeling-only toolbar actions
are hidden by default. Model, UV and Animate retain the existing view and tools.
The inspector shows an explicit empty state if no cuboid is selected.

View > Panels exposes the native Qt dock toggles; docks can be moved, tabbed or
floated when unlocked. View > Lock panel positions prevents moving/floating, and
Reset workspace layout restores defaults. Workspace changes choose relevant
panels automatically; Home/resume restores the current dock layout. The docking
state preference uses a new v0.7 key to avoid inheriting older layouts. Project
data and runtime exports are unchanged.

### v0.7 Studio visual direction

The approved industrial design uses the supplied Magneticraft2 gear mark, slate
and blue graphite surfaces, restrained copper selection states and one compact
icon-based tool strip above the docked workspace. The Home sidebar switches
between Overview, Recent projects and Examples. Current Project includes a
geometry-derived preview and retains the live document. Example and recent
thumbnails are material-coloured projections of actual authored geometry or
construction cells, not photorealistic renders or complete in-game machine rigs.
Thumbnail generation is bounded: recent files larger than 8 MiB use a generic
project icon, and very large models skip geometry preview. The editor uses the
existing OpenGL model and animation preview unchanged.

The scene tree has a dedicated visibility toggle and group/part icons. Material
swatches assign the existing part material with the normal undo/edit workflow.
A non-interactive orientation indicator reads the actual viewport camera matrix.
Home remains a navigation action; New/Open are available from the launcher and
File menu. The dock state key was bumped again to preserve the two fixed toolbar
rows. Per-workspace custom layout presets remain a follow-up; the existing
lock/reset and Home/resume behavior are retained.


### v0.7 workspace composition

Build uses a bounded right-hand construction panel with dimension readout,
editable layer grid, and the actual project role palette (including Air).
The construction preview displays all layers by default; uncheck Preview all
layers to isolate the current layer. No formed parts are generated from these
role cells. The grid and palette use matching role colors.

The Model outliner reserves only a fixed-width visibility column, allowing
names to use the remaining width. Textured and Solid viewport modes are
presentation-only: Solid uses material colors without changing geometry,
UVs, texture bindings or export. Missing PNG warnings remain visible, and
representative item sprites in Animate retain their texture cutout.

UV opens with approximately 40% of the central space for the six-face net/atlas
and 60% for the existing 3D viewport (subject to window size and user resizing).
Animate places component settings to the right, with a resizable bottom
preview area: mechanical angle controls on the Mechanical tab, normalized
processing progress and the actual editable keyframe table on the Items tab.
Play/pause and supported machine state controls remain accessible in either
tab. No extra animation runtime, simulated inventory, or exported preview
state is introduced. Existing Studio project and resource format versions
remain unchanged. The dock preference key has been bumped for the new layout;
the old saved window geometry is retained.
