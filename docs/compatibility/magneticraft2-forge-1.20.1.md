# Forge 1.20.1 compatibility baseline

Audit date: 2026-12-16. Studio baseline: PR #3 `feature/json-animation-export` at `84c30528043574c549437ce220e4bb34158cf7b5`. Mod master: `d863ce3c9e1ad82594297daf87c04c227590920b` (Steel Coke Oven R06 merged). Steam Age and Interaction V3 remain development branches; do not treat their evolving definitions as stable contracts.

| Contract | Source in mod repository | Studio direction |
| --- | --- | --- |
| visual_animation + machine_visual v1 | docs/json-animation-scene-graph.md, docs/json-machine-visual-packages.md | Preserve typed runtime bindings, parent transforms, fallback, belts and constraints |
| Item/progress extension | docs/json-animation-item-progress.md, tools/animation/check-item-progress-contract.mjs | Forge Hammer actual process/workpiece/output channels; no fabricated ram/overload/wear input |
| Native mesh v1 | docs/steam-json-mesh-format.md; JsonMeshLoader/JsonMeshGeometry | Indexed triangles, corner attributes, explicit UVs and space/lighting; float32 validation |
| Rendering V2 + Voxel V2 | MultiblockRenderParts, SteelProcessModelParts; multiblock_voxels resources | Future compiler; owned cells only, versioned profiles and distinct collision/selection |
| Interaction V3 | feature/multiblock-interaction-v3; MultiblockInteractionCodec | Development only; manual regions, toggle/item access, state requirements; do not export automation fields not accepted by parser |

Native mesh v1 bounds: block-local [0,1] before/after transform; component positions within ±64 blocks; up to 65,536 vertices and 32,768 triangles per model. Vertex tuple is [x,y,z,u,v,nx,ny,nz]; triangle tuple is [textureAlias,a,b,c]. UVs are normalized sprite coordinates with top-left origin, normals unit length, outward winding. Treat exact Java loader as authoritative; verify numerical edge cases rather than relaxing it.

The original item/progress patch used the November merged Bronze revision. The CI parity harness now pins the above December master revision. The current master item/progress reference script passed locally; full Qt/Java parity and Forge acceptance remain outstanding. Comparison with the November runtime shows changes to `AnimationDefinition` and `SliderCrankSolver` for the optional `follower_side` (`positive` default, `negative` for Steam I). Studio still assumes positive closure; negative follower poses must not be considered supported until validator/evaluator and tests are updated. The existing six machine profiles are not a full manifest catalog. A later target profile must be selected and validated explicitly against real Java source. Preview does not read a live machine inventory or replace Minecraft's renderer.
