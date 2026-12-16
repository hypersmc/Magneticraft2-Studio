# MGC2 Studio — project vision

Studio is the native, Linux-first machine authoring companion to Magneticraft2 (Forge 1.20.1). It lets authors design, model, texture, animate, configure spatial definitions, validate and compile supported machine resources from one editable project. The existing Qt 6 / C++17 / OpenGL architecture is retained.

## Boundaries

- Minecraft-first geometry, pixel density, origins, winding and materials; no silent stretching or approximation on export.
- Java owns server-authoritative gameplay, recipes, inventories, mechanical/thermal/electrical networks, permissions and save migrations. Studio is not a second simulation engine.
- Existing cuboid projects, motion bindings and JSON version 1 resources remain supported. Unsupported data must be retained for round trips or rejected explicitly; never silently drop it.
- Deterministic generated resources, immutable versioned target contracts and explicit user approval for destructive changes.
- Preview may approximate Minecraft rendering, but must label incomplete geometry, unavailable game state and unsupported loaders. Export validity and actual in-game acceptance are different gates.
- Reuse the shared document, viewport, asset cache, Outliner and undo history. Do not introduce separate independent machine representations.

Not a Blender replacement, Java editor, world editor or thermodynamic simulation. New technology systems will be added only against established mod contracts.

See [roadmap](ROADMAP.md), [architecture](ARCHITECTURE.md) and [Forge compatibility](compatibility/magneticraft2-forge-1.20.1.md).
