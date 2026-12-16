# Studio release roadmap

Development scope agreed December 2026; this is a plan, not a feature-completion report. Existing native development PR #3 remains draft; no merge/retarget is implied.

| Release | Scope | Reference machines |
| --- | --- | --- |
| [0.7](releases/v0.7-scope.md) | Consolidation, compatibility foundation, native mesh v1 import/render/edit/export | Forge Hammer, Steam Engine I |
| [0.8](releases/v0.8-scope.md) | Rendering V2 cell compiler, Voxel V2, four facings and ownership | Coke Oven R06, Steam Boiler |
| [0.9](releases/v0.9-scope.md) | Advanced rig editing and Interaction V3 when supported | Steam Engine I, Coke Oven V3 |
| [1.0](releases/v1.0-acceptance.md) | Integrated, validated authoring and machine packaging | Full regression library |

## Reference library

Use actual mod resources, loaded from a pinned checkout or installed JAR, rather than approximations. Retain small redistributable fixtures for isolated tests.

- Primitive Grinder: mechanical rotation.
- Ore Washer: real models, belts and existing specialized fluid/item visuals (explicitly mark unsupported features).
- Sifter: slider-crank and wear variants.
- Forge Hammer: real item binding and normalized progress; Java ram remains separate.
- Steel Coke Oven R06: static mesh ownership and Voxel V2; R05 stays compatible.
- Steam Boiler: service fittings, module ownership, geometry versions.
- Steam Engine I: native meshes, reviewed UVs and mechanical assembly.

Each increment: inspect targeted source, change the smallest coherent part, run automated tests, then obtain actual Arch/KDE and Minecraft visual acceptance as relevant. A green parser/CI result is not sufficient to claim rendering parity. Linux-first; Windows build verification is a v0.7 release gate, not a requirement to redesign the editor.
