# Studio architecture — proposed evolution

Current code uses Qt-independent Project, Geometry and Modeling, Qt resource IO and a QOpenGLWidget viewport, a cached rig asset loader, runtime validator/evaluator, and a shared document with legacy motion and optional visualRuntime metadata. Extend these layers incrementally; preserve existing file readers and authoring flow.

## Target shared document

A versioned project owns construction layout, parts/meshes and material references, component transforms, typed visual bindings, optional interaction regions and independent collision/selection shapes. Stable IDs identify components across workspaces. No duplicate geometry sources; generated cell meshes are derived outputs and not the source document. Keep authored and imported preview textures distinct. Cache mesh conversion/upload on edits rather than per frame.

Existing Build, Model, UV/Texture and Animate workspaces remain. Interaction and Collision/Selection are planned workspaces. They share the same selection, transactions, undo/redo and persistence. Changes that invalidate spatial references must report a diagnostic rather than silently relocate gameplay access regions.

## Target compatibility and compiler

A project selects a target capability profile pinned to a mod revision. Profiles describe supported formats, actual machine-specific typed channels and coordinate transforms. Do not infer channels from names or assume every machine exposes progress or items. Source contracts can be refreshed explicitly; existing projects must not silently change targets. Unsupported-but-preservable JSON stays intact; unsupported generation is blocked.

Import/normalize -> edit -> validate -> deterministic compile -> review output manifest -> explicit export. Preserve vanilla cuboid export as a separate path. Native mesh geometry must preserve vertex corner attributes, materials, transforms and runtime float validation. Static geometry is clipped into owned cells; moving geometry remains component-local. Never duplicate a moving component in the baked body. Generate only supported resource/data assets; Java registration requirements or existing-save migration remain explicit integration work.

Coordinate conversion must be centralized and tested across all four facings. Animation and native mesh source use block units; legacy layout/voxel/interaction formats have their own conventions. Do not silently use one origin or facing convention for every format.

The runtime registry and schema-2 target persistence are implemented in v0.7-B. Other target document types, native geometry and the compiler are architectural directions, not implemented capabilities.
