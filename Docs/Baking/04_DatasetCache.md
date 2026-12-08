# Dataset Cache

Every capture is saved to disk as a dataset cache: the rendered views, their camera poses and everything else training needs. The cache is what lets you retrain without rendering, bake variants, build a fallback mesh, or train the same views in another tool.

## Where it lives

Caches are written under the **Dataset Cache Root**, which defaults to `Saved/HarmonyTraining/Datasets` in your project folder. Change it in **Edit > Project Settings > Plugins > Harmony Training** if your project drive is short of space.

A capture rig can keep its captures in a folder of its own: set **Working Directory** in the rig's **Capture** settings (under the advanced properties). Leave it empty to use the Dataset Cache Root. A relative path is relative to the project folder. Captures are large and can always be rendered again, so keep the folder out of `Content` and out of source control. **Ignore Rig Working Directories** in the project settings sends every capture to the Dataset Cache Root whatever the rigs say, which is what scripts that choose their own root want.

Either kind of folder is a working folder: captures sit side by side in it, and pruning looks at one working folder at a time.

Each capture gets its own folder:

| Capture | Folder name |
|---|---|
| A base capture | `<Level>_Base_<yyyymmdd_hhmmss>` |
| A variant option | `<Level>_<Set>_<Option>_<yyyymmdd_hhmmss>` |

Two captures started in the same second get different folders: the second has `_2` at the end of its name.

A cache of about 4,000 views at the default resolution is around 3.6 GB.

A working folder can also hold two folders of Harmony's own, whose names start with a dot: `.harmony_pins`, small files that tell other editors which captures are in use, and `.harmony_work`, the temporary files of a variant bake. They are never listed as captures. Leave them alone while an editor is working in the folder; they are safe to delete when none is.

## What is in a cache

| Path | Contents |
|---|---|
| `harmony_dataset.json` | The manifest: level, job name, output asset, image count and size, and which channels exist. It also records what the capture was made from (the rig, the job, the variant option and the settings that were used) and which assets were trained or baked from it. Its presence marks the folder as a cache. |
| `sparse/0/cameras.txt` | Camera intrinsics, COLMAP text format, `PINHOLE` model. |
| `sparse/0/images.txt` | One camera pose per view, COLMAP text format. |
| `sparse/0/points3D.txt` | The starting points for training (up to 1,000,000), sampled from the scene's depth. |
| `images/frame_000000.png` ... | The training images: 8-bit sRGB, tonemapped, exposure-locked, at the capture resolution. |
| `masks/` | Which pixels are trained (excluded actors and anything beyond the capture radius are masked out). |
| `depth/` | Depth per view as raw 16-bit float files (`.f16`), in metres. 0 means no depth: sky, masked pixels, and surfaces behind glass or on glossy materials. |
| `depth_opaque/` | Depth of opaque geometry only, so it sees through glass. |
| `backgrounds/` | A sky-only render of each view. |
| `glossy/`, `roughness/`, `reflectance/`, `normal/` | Material buffers per view. Normals are world-space in Unreal's axes. |
| `mrq_capture.json` | A summary of the render. |
| `lighting_probe.hdr`, `lighting_probe.json` | The [lighting probe](06_LightingCapture.md) and its measurements. |
| `shadow_height.r16`, `shadow_sun.hdr`, `shadow_total.hdr` | The shadow proxy: ground heights and the sun's share of the light. |
| `reflection_material.png` | The floor material bake, when one was made. |

The rig saves every channel at the capture resolution, in folders without a suffix. Captures made before that change saved half the resolution, in folders with the downscale factor as a suffix (`images_2`, `depth_2` and so on); they are still read and trained as they are.

Variant option caches hold a few extra files that record what the option changed.

When the rig's [Hide Translucent Meshes](02_CaptureRig.md#transparent-meshes) is on, the manifest also has a `translucent_meshes` entry: the transparent meshes the capture hid, each with its actor, component, mesh and materials, and the level they were in. The entry is present only when the setting was on (with an empty list when nothing was hidden). The trained asset keeps a copy, and the **Export** step uses it to find the meshes to carry into a `.harmony` file.

## Pruning

After each capture, Harmony deletes captures in the same working folder that nothing needs any more. It never deletes a capture that something still depends on. These are always kept:

| Kept | Why |
|---|---|
| The newest capture of each rig, level, variant option and output asset | It is what **Retrain From Last Capture**, **Reuse Base for Variants**, a re-bake and **Build Fallback Mesh From Last Capture** use. |
| The capture each splat was last trained from | So the splat can be retrained from the same views, even after later captures. |
| The other captures of a job that has a kept capture | A base capture and the option captures of one **Bake Variants** job belong together. |
| The base capture of a kept option capture | An option is baked against its base. |
| Captures in use | A running job, training or fallback build holds its captures until it ends, in this editor and in any other editor working in the same folder. |
| Folders you brought in yourself | See [Using your own COLMAP folder](#using-your-own-colmap-folder). |
| A capture whose manifest cannot be read | Harmony does not delete what it cannot identify. |
| A capture folder that holds something else | A capture is deleted with everything in it, so one that holds another dataset, a capture or a rig's working folder is kept, with a warning in the log. Move that out; the next prune deletes the capture. |

What is left are superseded captures: older captures of a rig, level, variant option and asset that has a newer one. **Max Cached Datasets** (default 3) is how many of those are kept in each working folder; the oldest beyond that count are deleted. Set it to 0 to keep everything. Because of the rules above, a working folder can hold more captures than this number.

The folder of a capture that failed is removed after the next capture, whatever the setting.

If a file in a capture is open in another program when the capture is deleted, Harmony deletes what it can and logs a warning. The capture stays listed, with files missing, and the next capture's pruning deletes the rest. Close programs that read a capture before you rely on it being gone.

To delete a capture yourself, delete its folder.

If several editors share a working folder, they all need a Harmony version with these rules. A version without them counts every capture alike and can delete one that another editor needs; set **Max Cached Datasets** to 0 there.

More folders under `Saved/HarmonyTraining` are not pruned and are safe to clear when no job is running:

| Folder | Contents |
|---|---|
| `Render` | The Movie Render Queue output folder. |
| `MRQ` | Training start-up data, only used by the training that follows a capture in the same job. |
| `Variants` | The temporary files of a variant bake, when the capture is in the **Dataset Cache Root**. It sits next to that root, so it moves with it when you change the root. A bake deletes its own files when it ends. |
| `Runs` | A small record of each capture job and training: how it ended, and why it failed. It is what tells you, after a crash or a restart, that a job stopped when the editor closed. The newest 200 finished records are kept. Clearing it loses that history, nothing else. |

**Retrain From Last Capture** and the other features above read the dataset cache, not these folders.

## Retraining from a cache

- On the rig: **Retrain From Last Capture** uses the newest base capture of the level whose recorded output asset matches the rig's **Output Asset**, made by this rig, in the rig's working folder or the Dataset Cache Root. See [Capture and Train](03_CaptureAndTrain.md#retrain-from-last-capture).
- From Python you can train any cache by name or path, into any asset. See [Automation](08_Automation.md).

Loading a cache takes about a minute before training starts.

## Using a cache with an external trainer

A cache is a standard COLMAP text dataset with pre-downscaled images, the layout most Gaussian splat trainers read. Caches from Harmony have been trained in Postshot and VkSplat. Point the trainer at the cache folder and check these three things.

**1. Intrinsics and images are the same size.** `cameras.txt` describes the capture resolution, for example:

```
1 PINHOLE 1024 1024 512 512 512 512
```

and the images in `images` are 1024 x 1024, so a trainer needs no downscale factor. An older cache with `images_2` keeps full-resolution intrinsics and half-size images: tell the trainer to use factor 2 (or the `images_2` folder), or halve the width, height, focal lengths and principal point in `cameras.txt`.

**2. Units and axes.** Positions are in metres, in COLMAP's camera convention. Relative to Unreal:

| COLMAP | Unreal |
|---|---|
| X | X |
| Y | -Z |
| Z | -Y |

So a COLMAP point `(x, y, z)` in metres is the Unreal point `100 * (x, -z, -y)` in centimetres.

**3. The images are display-referred.** They are tonemapped 8-bit sRGB at the locked exposure, so they look like the viewport did.

The extra channels (masks, depth, backgrounds, material buffers) are Harmony's own. Other trainers ignore them, which means excluded actors and capture-radius masking are not applied unless your trainer can read `masks_2`.

### Bringing the result back

Import the trained `.ply` like any other splat (see [Importing](../Rendering/02_Importing.md)). The PLY importer converts positions with the same `100 * (x, -z, -y)` mapping that the in-editor trainer uses, so a splat trained from a cache lines up with the level when its Harmony Actor sits at the origin with no rotation or scale, the same as one trained in the editor. This holds as long as your trainer keeps the cache's coordinate frame; a trainer that re-centres or rescales the scene will not line up.

An externally trained splat carries no lighting probe, shadow data or variants. Those are written by Harmony's own training job. You can add the cache's lighting probe, shadow and floor reflection data to the imported asset afterwards with `set_lighting_probe_from_cache` in Python; see [Automation](08_Automation.md).

## Using your own COLMAP folder

Harmony can train from a folder it did not capture: a COLMAP model with its images, from photographs or from another tool. The folder is used where it is; nothing is copied, and Harmony never prunes it.

The folder needs:

| Needs | Details |
|---|---|
| A COLMAP model in text form | `cameras.txt`, `images.txt` and a `points3D.txt` or `points3D.bin`, in `sparse/0`, in `sparse`, or in the folder itself. A binary-only model is converted with `colmap model_converter --output_type TXT`. |
| `PINHOLE` or `SIMPLE_PINHOLE` cameras | Undistort the images first if the model has another camera model. |
| An images folder | `images`, or a downscaled copy named `images_<n>` (for example `images_2`), holding every image that `images.txt` lists. Each image must be the size its camera says, divided by `<n>`, and no larger than 4096 pixels on a side. Harmony picks the first of these folders that fits. |

From Python, check the folder, then give it a manifest:

```python
import unreal

lib = unreal.HarmonyTrainingEditorLibrary
check = lib.check_dataset_folder("D:/Scans/Courtyard")
if not check.valid:
    for error in check.errors:
        unreal.log_error(error)
else:
    reason = lib.create_dataset_manifest("D:/Scans/Courtyard")   # "" when written
```

`check_dataset_folder` changes nothing: it reads the model and the size of a few images, and reports what would stop training. `create_dataset_manifest` writes `harmony_dataset.json` into the folder, and nothing else. After that the folder trains like any cache, by its path (see [Automation](08_Automation.md)).

Keep such a folder outside the Dataset Cache Root, outside any rig's working directory and outside every capture folder. `create_dataset_manifest` refuses a folder anywhere inside one, because a working folder is pruned and a capture folder is deleted whole.

## Good to know

- The rig's buttons always write a cache, whatever **Cache Capture Datasets** says. That setting applies to manual Movie Render Queue jobs.
- Harmony's own loader reads the `PINHOLE` and `SIMPLE_PINHOLE` camera models only. The starting points can be `points3D.txt` or `points3D.bin`.
- A capture made with **Shot Set** on **Custom Views Only** is stored as a base capture. It becomes the "last capture" for **Retrain From Last Capture** until you capture the full set again.
- The manifest records the level, output asset and rig a cache belongs to. The rig's buttons use that to find "the last capture" (captures from Harmony versions that did not record the rig count for every rig); from Python you can train any cache explicitly by path.
