# .harmony Files

A `.harmony` file holds a whole Harmony asset in one file that does not depend on the engine version. Use it to move assets between Unreal Engine versions (a `.uasset` saved by a newer engine cannot be opened by an older one), between projects, or into tools outside Unreal.

---

## What a .harmony file carries

Unlike a PLY export, nothing about the splat is lost:

- the splat data byte for byte, in the asset's own encoding (a Compressed asset stays compressed and is not re-encoded)
- the variant sets with all their option data
- the lighting probes (the asset's own and each variant option's): the HDR image and the sun, exposure and radiance data
- the shadow proxy (ground height map) and the reflection proxy (floor material)
- optionally, the fallback mesh: each of its looks (the base and each variant option that has a fallback of its own) as a glTF binary, when the file is written from the Harmony editor mode's **Export** step with **Fallback mesh** on
- optionally, the transparent meshes: the glass and other see-through meshes the capture hid (the rig's **Transparency** option, under **Excluded from splat**), each a glTF binary with its materials baked, plus where it goes, when the file is written from the **Export** step with **Transparent meshes** on
- optionally, a placed actor's transform, label and component settings: near fade, depth offset, opacity and splat scale, active variants, and the lighting, shadow catcher and reflection settings

What does not travel:

| Not carried | Why |
|---|---|
| Fallback meshes (unless embedded) | **Fallback Tiers** are written as asset paths only. The static meshes, materials and textures are separate assets; move them yourself, or export from the **Export** step with **Fallback mesh** on to carry the mesh in the file. |
| **Transition Duration** | The variant fade time on the Harmony component is not written. It returns to its default (0.5 s) on import. |
| Shadow catcher **Casters** | The listed actors belong to the level. The **Caster Tag** is carried. |
| Project settings | Composition, tonemapping and the other [rendering settings](04_RenderingSettings.md) belong to the project. |

The importing project needs a Harmony release at least as new as the one that wrote the file. Nothing else from the exporting project is needed.

---

## Exporting

| From | How | Writes |
|---|---|---|
| Content Browser | Right-click one or more Harmony Data Assets > **Export to .harmony...** | The asset |
| Level | Right-click one or more Harmony Actors > **Export to .harmony...** (in the menu's **Harmony** section) | The asset and the actor's settings |
| Python | `unreal.HarmonyFileLibrary.export_harmony_asset(asset, path)` or `export_harmony_actor(actor, path)` | As above |
| Harmony editor mode | **Export** step, format **.harmony** | The asset; with **Lighting** off without the light probes, shadow proxy and floor reflection; with **Fallback mesh** on also the fallback mesh; with **Transparent meshes** on (shown when there are some) also the transparent meshes |

With one item selected you are asked for a file name. With several you are asked for a folder, and each item is written as `<Name>.harmony`. A notification with an **Open folder** link appears when the export finishes.

Export from the **level** when you want the splat to arrive already positioned and configured. Export from the **Content Browser** when you only want the data.

Only the **Export** step writes transparent meshes. An asset that holds transparent meshes (imported from a `.harmony` file) and is exported from the Content Browser, the level or Python is written without them, with a warning in the Output Log; re-export it from the **Export** step to keep the glass.

## Importing

| Into | How |
|---|---|
| Content Browser (asset only) | Drag the `.harmony` file in, or use **Import**. |
| Level (asset and actor) | **Tools > Harmony > Import .harmony into Level...** Pick the file, then choose where to save the asset. A Harmony Actor is placed with the file's transform and settings. If the file was exported from the Content Browser and has no actor, the new actor is placed at the origin with default settings. |
| Python | `unreal.HarmonyFileLibrary.import_harmony_file(path, "/Game/Splats/Scene", save)` or `import_harmony_file_into_level(path, "/Game/Splats/Scene", save)` |

**Save afterwards.** **Import .harmony into Level...** creates the asset but does not save it to disk. Use **File > Save All** (or save the asset and the level) before closing the editor, or the import is lost. In Python, pass `True` for `save` to save the asset as part of the import.

The asset path you choose must not already exist. Importing never overwrites an asset.

In Python a successful export returns `""` (the error string) and a failed one returns `None`. An import returns `(asset, error)` or `(actor, error)`.

**Embedded fallback mesh.** When the file carries a fallback mesh, each look is imported as a static mesh (with its materials and textures) by the engine's glTF importer, into `<asset folder>/<asset name>_Fallback/<look>`, and the imported asset's **Fallback Tiers** point at them: the base look is the tier's mesh, each variant option an **Own Mesh** option (a glTF file cannot say "the base mesh with these materials", so an option that only changed materials arrives with its own copy of the mesh). The materials are unlit; a glossy floor arrives without its reflection. If the meshes cannot be imported, the splat asset is imported anyway and the problem is reported. A Content Browser import (drag and drop) imports the meshes a moment after the asset.

**Transparent meshes.** When the file carries transparent meshes, each is imported as a static mesh (with its materials and textures) by the engine's glTF importer into `<asset folder>/<asset name>_Translucent/<name>`, with Nanite turned off (see-through materials do not render with Nanite). The imported asset's **Translucent Meshes** lists them with their placements, and a Harmony Actor shows them with the splat, in packaged games too. If they cannot be imported, the splat asset is imported anyway and the problem is reported. A Content Browser import brings them a moment after the asset.

Fields in the file that the importing version of Harmony does not know are skipped with a warning in the Output Log (category `LogHarmonyFile`). Fields the importing version has that the file lacks keep their defaults.

---

## Good to know

- **Files are large.** A `.harmony` file is roughly the size of the asset's data. Chunks are zlib-compressed where that makes them smaller.
- **It is an interchange format, not a runtime format.** Packaged games load ordinary cooked assets. `.harmony` import and export are editor features.
- **Engine version.** The file itself is engine-independent, but you still need a Harmony release built for the engine you are importing into.

---

## Format (version 1)

This section is for people writing their own reader. All integers are little endian. The layout resembles glTF's GLB: a JSON manifest plus binary chunks.

**Header** (32 bytes): `"HRMY"`, `uint32` format version, `uint32` chunk count, `uint32` flags (0), `uint64` chunk table offset, `uint64` reserved.

**Chunk table** (40 bytes per chunk): `char[4]` type (`JSON`, `BUFF`, `IMG `, `GLB `), `uint32` codec (0 stored, 1 zlib blocks), `uint64` offset, `uint64` stored size, `uint64` raw size, `uint32` CRC-32 of the raw bytes (zlib's `crc32`), `uint32` reserved.

**zlib blocks**: `uint32` block size B, `uint32` block count N, N × `uint32` stored block sizes, then the blocks. Block *i* is raw bytes `[i·B, min((i+1)·B, raw size))`. A block whose stored size equals its raw size is stored as is; any other is one zlib stream (RFC 1950). Blocks are 8 MiB.

**Manifest** (the one `JSON` chunk, UTF-8):

```json
{
  "format": "harmony", "formatVersion": 1,
  "generator": { "engine": "5.9.0-...", "plugin": "Harmony" },
  "asset": { "name": "...", "path": "...", "class": "HarmonyDataAsset", "properties": { ... } },
  "actor": { "label": "...", "hiddenInGame": false,
             "transform": { "location": [x, y, z], "rotation": [x, y, z, w], "scale": [x, y, z] },
             "components": { "GaussianSplatComponent": { ... }, "LightingComponent": { ... }, "ShadowCatcherComponent": { ... } } },
  "fallbackMeshes": [ { "name": "Base", "tier": "High", "variantSet": "", "option": "", "glb": <chunk>, "bytes": N },
                      { "name": "Time_Dusk", "tier": "High", "variantSet": "Time", "option": "Dusk", "glb": <chunk>, "bytes": N } ],
  "translucentMeshes": [ { "name": "SM_Window", "variantSet": "", "option": "", "glb": <chunk>, "bytes": N,
                           "transforms": [ { "location": [x, y, z], "rotation": [x, y, z, w], "scale": [x, y, z] }, ... ] } ]
}
```

`properties` are the asset's saved properties by their C++ names (see the [Asset reference](06_AssetReference.md#property-names-for-tools)): numbers, bools, strings (names, strings, enums by value name; maps, sets and values JSON cannot hold, such as NaN, as Unreal export text), objects (structs) and arrays, except:

- An array of numbers, or of structs made of numbers of one type, is `{ "type": "f32x4", "count": N, "buffer": <chunk> }`: the N elements packed as in memory. Scalar types are `u8 i8 u16 i16 u32 i32 u64 i64 f32 f64`; a struct of n is `<scalar>x<n>` (`FVector4f` is `f32x4`).
- A lighting probe's cubemap is `{ "image": <chunk>, "name", "width", "height", "slices", "format": "BGRE8", "compressionSettings", "lodGroup", "srgb" }`: the texture's source pixels, 4 bytes (RGBE) each. A long-lat probe is one slice of width × width/2.

`fallbackMeshes` (only in a file that embeds the fallback mesh) lists the fallback tier's looks; each `glb` chunk (type `GLB `) is a complete glTF 2.0 binary file: unlit materials (`KHR_materials_unlit`), PNG textures, metres, y up. The base look has empty `variantSet` and `option`. The asset's own `FallbackTiers` property still holds the asset paths of the project that wrote the file.

`translucentMeshes` (only in a file that embeds transparent meshes) lists the meshes the capture hid, one entry per mesh and material combination. Each `glb` chunk (type `GLB `) is a complete glTF 2.0 binary file with one node at identity: vertices in the mesh's own frame, metres, y up; lit PBR materials (base colour and opacity, metallic/roughness, normal, emissive; `alphaMode` `BLEND` for the see-through slots); PNG textures. `transforms` are the mesh's placements in the asset's frame, in Unreal units (cm) and axes, the same form as `actor.transform`: place the GLB's scene at each one. `variantSet` and `option` are empty (shown with every look). The asset's own `TranslucentMeshes` property is never written as a property; its meshes travel as these GLBs.

A file written without lighting has no `LightingProbe`, `ShadowProxy` and `ReflectionProxy` properties, and its variant options no `LightingProbe`; a reader keeps its defaults (no lighting).

Older readers skip the `GLB ` chunks and the `fallbackMeshes` and `translucentMeshes` keys; none of them needed a new format version. A file exported from a placed actor may also carry `actor.components.TranslucentMeshComponent` (the actor's transparent-mesh settings); an older build skips it with a line in the Output Log.

Editor-only properties are not written: the asset's records of what it was made from (`Provenance` on the asset and on each variant option, a fallback tier's `SourceCaptureName` and `SourcePointSetId`) name capture folders of the machine that trained, and stay with the `.uasset`. An imported asset has no record.

The format version only goes up for changes an older reader cannot handle; readers refuse newer versions. New fields need no new version.

### Reference reader

[`harmony_file_reader.py`](harmony_file_reader.py), next to this page, is a reference reader in plain Python:

```bash
python harmony_file_reader.py Scene.harmony                  # summary
python harmony_file_reader.py Scene.harmony --manifest       # the manifest
python harmony_file_reader.py A.harmony --compare B.harmony  # same contents?
```

---

## Next steps

- [Asset reference](06_AssetReference.md): what the properties mean
- [Importing splats](02_Importing.md): other import formats
