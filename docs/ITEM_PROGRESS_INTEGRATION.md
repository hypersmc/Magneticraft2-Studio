# Item/progress integration - inspected baseline and acceptance

## Source pins (inspection before changes)

- Studio: `feature/json-animation-export`, PR #3 (draft),
  `84c30528043574c549437ce220e4bb34158cf7b5`.
- Java: merged `master`, `5e5cb3440daa8bd642574c5f473bc5028fecfcb0`.
  PR #11 is merged. No Iron Age/PR #18 source is used or modified.
- Authoritative inputs: `docs/json-animation-item-progress.md`,
  `docs/json-animation-scene-graph.md`, `docs/json-machine-visual-packages.md`,
  `docs/examples/json-forge-hammer-progress-pack/`, and
  `tools/animation/check-item-progress-contract.mjs` in the mod.

## Baseline audit

| Capability | Before this change |
| --- | --- |
| Shared native Animate workspace / same Project and Outliner | Present |
| Real Java scene graph, parent matrices and mechanical tracks | Present |
| Translation, slider-crank, belts, conditions and wear | Present in evaluator; rotation/pivot authoring UI only |
| Read-only local mod/Minecraft asset sources, rig cache | Present |
| v1 binding/scene import, validation and directory export | Present for six mechanical machines |
| ItemStack components, scalar/item channel maps | Not validated or rendered |
| Normalized progress inputs and transform_keyframes | Rejected by the old validator |
| Item binding / progress key editing UI | Missing |
| Minecraft item-model preview | Missing |
| Forge Hammer current default / optional progress example | Missing |

The existing native UI, JSON documents, validator, transform evaluator,
asset readers, mesh cache and GPU renderer are reused. No Java animation
engine or machine gameplay changes belong in this work.

## Important discovered machine boundary

The Forge Hammer Java frame exposes **only** `process` (scalar), `workpiece`
and `output` (items), and RUNNING/STOPPED. It exposes no mechanical angle,
wear integer, OVERLOADED or WORN flag to this scene. Its accepted ram remains
in `BronzeForgeHammerRenderer`, outside the JSON item scene. Adding a fake
ram input to its manifest would trigger fallback, not animate the real ram.
The default scene must keep `workpiece` as an item component to suppress the
Java fallback workpiece. It deliberately renders no output component.

## Verification boundary

Baseline native Qt build and 8 existing CTest suites passed locally. The
unmodified Java item/progress contract script passed against the pinned mod.
Editor/contract checks do not equal in-game Forge acceptance. New exports
need F3+T and player visual regression testing before integration is complete.


## Implementation in this increment

- `VisualContract` keeps the existing v1 validator/evaluator and adds typed
  item/scalar bindings, empty-versus-missing slot semantics, progress tracks,
  strict key bounds, context/scale limits and machine-specific capabilities.
  An unused declared output binding is still preflighted, as in Java.
- `RigTransforms` applies progress translations/rotations in the same order as
  Java. Item-local rotation/scale affect the item's draw only, not children.
- `ItemProgressEditor` lives inside `AnimationWorkspace`, using the same
  MainWindow document, viewport, Outliner, resource loader and asset cache.
  Applied binding/key edits now participate in the existing document history;
  no second animation engine, project schema or undo system is introduced.
- Representative Minecraft item meshes come from actual `models/item` JSON,
  inherited element/display transforms, and PNGs. Generated/handheld sprites
  get alpha-shaped extruded edges; element-based models use the existing block
  model importer. Preview item IDs never enter the exported scene/manifest.
- Meshes/textures are cached outside the frame loop. Moving the playhead,
  changing the item offset, or changing a key does not reread the same JAR or
  rebuild that item's mesh. No measured FPS claim is made.
- The Animate Export action writes a resource-pack **directory**, not a ZIP:
  `pack.mcmeta`, `assets/<ns>/animations/<scene>.json`, and
  `assets/magneticraft2/machine_visuals/<machine>.json`. Existing referenced
  models/textures stay supplied by Minecraft/the installed mod. Export refuses
  unresolved authored-cuboid rigs rather than claiming a model exporter exists.

## Using the Forge Hammer reference

1. Open/create a **multiblock** Studio project, enter **Animate**, and choose
   `bronze_forge_hammer`. Selecting another machine asks before replacing the
   animation document. Existing valid project animation metadata is preserved.
2. Choose the installed merged Magneticraft2 JAR and the local Minecraft
   1.20.1 client JAR (or existing unpacked asset sources). Accept the JAR scene
   only when replacing your edits is intended. Sources remain local/read-only.
3. Select `workpiece`, then **Items / processing keys**. The initial defaults
   are offset `[0.5,1.53125,-0.5625]`, item rotation `[90,0,0]`, uniform scale
   `0.42`, context `none`, scene-root parent, and the real `workpiece` channel.
   Parent choices reuse scene hierarchy validation, including cycle detection.
4. The representative preview defaults to `magneticraft2:iron_bloom`. You can
   type another real item ID (e.g. `magneticraft2:wrought_iron_ingot`) or leave
   it blank for an empty slot. **Frame rig** fits the actual preview geometry.
   This is not live multiplayer inventory or a complete Minecraft ItemRenderer.
5. Keep the neutral default keys for unchanged appearance. Or press **Hammer
   test curve**, then **Apply keys**, to reproduce the Java test pack's 0.18
   block rise and 25-degree turn at progress 0.5. Scrub the normalized playhead
   to 0, 0.25, 0.5, 0.75 and 1; insert/remove interior keys and edit XYZ/rotation
   fields. Apply validates the whole pair before changing the document.
6. **Play** advances the explicit editor simulation. Clearing Running freezes
   the progress playhead; manually scrubbing while stopped represents a new
   externally supplied progress value. Mechanical preview angles remain
   separately controllable: a stopped recipe is not an implied shaft clutch.
7. Save/reopen the Studio project; Ctrl+Z / redo restore binding and key edits.
   Export from Animate, copy the generated folder into a test installation's
   `resourcepacks`, enable it, reload and perform the acceptance checks below.

All available item/scalar channels are taken from the pinned machine adapter.
Other six previously supported machines do not gain fabricated item/progress
channels. Unsupported state controls are disabled in the inspector, rather
than implying Hammer has a wear/overload input. The renderer's existing
conditions and separate worn/overloaded machine capabilities remain usable.

## Explicit remaining boundaries

- There is no live Java connection. Preview IDs are representative local item
  resources; Java still supplies real ItemStacks/NBT/progress during gameplay.
- Custom Forge item model loaders and built-in special renderers are reported
  unsupported. Item overrides report that only the base model is previewed;
  real NBT predicates, tint providers, enchantment glint, biome/light/shader
  parity are not simulated. Animated item PNGs are rejected rather than
  stretching their sprite sheet. Generated sprite previews are bounded to
  256x256 with a face budget; none of these preview limits change Java exports.
- The Forge Hammer scene is an **item presentation override**. This increment
  does not assemble its full V2 static body, Java ram, fluids and live gameplay
  into an automatic whole-machine Studio replica. An existing authored static
  model can remain visible in the shared viewport. Do not label the isolated
  item screenshot as a complete machine preview.
- Binding/key poses are editable numerically with live 3D feedback. A new
  timeline-diamond UI and direct item/keyframe viewport gizmos are not added.
- The old generic exporter/modeling limitations remain; no arbitrary custom
  machine channels or brand-new Java renderers are generated by Studio.
- Compilation, contract parity and UI interaction are verified separately from
  actual Forge acceptance. This work is not merge-ready merely because tests
  pass. No changes were made to the Minecraft mod or its gameplay.

## Reproducible checks

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a ./build/studio-item-progress-ui-tests item-progress.png
./build/studio-item-progress-tests /tmp/studio-item-contract
node /path/to/mod/tools/animation/check-item-progress-contract.mjs
python3 tools/animation/verify-java-item-progress.py \
  --mod-root /path/to/mod --exports /tmp/studio-item-contract \
  --gson /path/to/gson.jar
```

Use the pinned Java revision above for this parity test. It compiles the
**unmodified** `AnimationDefinition`, `MachineVisualDefinition`,
`AnimationFrame`, `DrivenProgress`, `DrivenRotation` and `DrivenTranslation`
with small test-only Minecraft type stubs. A PoseStack recorder checks
non-commuting parent/progress/item transforms. This is not a Gradle/Forge
build, and does not execute `ItemRenderer`, full lighting or game networking.
The stubs cannot be used as a replacement Java runtime; belt construction in
this harness deliberately throws. Existing Studio belt/slider-crank/wear
regressions are exercised by their previous suites, not this stub.

The two exported packs are parsed by the actual Java source; five progress
samples and composed-parent transforms are compared with Studio. Invalid
scenes are tested in both implementations. Source SHA-256 values are written
beside the exported test fixtures for reproducibility. The existing CI
workflows are extended to run these checks when the patch is pushed; local
results must not be misrepresented as a new remote CI run.

## Required player acceptance before completion

- [ ] Build/run the patched branch on Arch/KDE. Edit, undo/redo, save/reopen
      bindings and keys; inspect the representative bloom and another item.
- [ ] Test **default** pack alone: genuine input, unchanged default pose,
      unchanged mechanically driven ram, and no extra floating output.
- [ ] Test **moving** pack alone: center pose at progress 0/1, +0.18 Y / 25 Z
      degrees at 50%. Remove power or stall output and check the real Java
      progress/visual pauses without a decorative animation clock continuing.
- [ ] Empty the input: no item should render. Complete a recipe: output,
      inventory consumption, power and wear remain unchanged.
- [ ] Attach an item to a parent, export and verify parent/item transforms in
      game. Test N/E/S/W orientations, reload, save/reopen and chunk unload.
- [ ] Supply an intentionally invalid test pack and verify Java fallback;
      restore the valid pack. Never alter production gameplay for this check.
- [ ] Recheck an existing lathe/washer/sifter scene, belts/slider-crank and
      available worn/overloaded states. Keep prior mechanical behavior intact.

Dedicated multiplayer and measured performance remain separate unverified
checks, not claims derived from native test success.

## December 2026 consolidation

The historical patch above was reapplied unchanged against its exact Studio base, then the contract workflow was pinned to mod master `d863ce3c9e1ad82594297daf87c04c227590920b`. The current mod reference Node script and all three portable C++ test executables passed locally. This environment has no CMake/Qt or JDK; full native/Java parity is deferred to CI and in-game acceptance remains pending. See [current compatibility baseline](compatibility/magneticraft2-forge-1.20.1.md).
