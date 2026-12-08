# In-Engine 3DGS Training

Harmony trains Gaussian splats on your GPU inside the Unreal editor. There is no CUDA, Python environment or separate trainer to install, and the editor stays usable while it runs.

![Harmony mode on its Generate step, showing the trained splat at eye level](Images/training/harmony-mode-generate.jpg)

## How it works

1. **Starting points.** Training starts from points built from the captured depth, so the splat begins with roughly the right shape.
2. **Training.** Each step draws the splat from one of the captured cameras, compares it with that camera's image, and adjusts every splat's position, size, colour and opacity to close the gap. Splats are added where detail is missing and removed where they are not needed, up to the splat budget.
3. **Live preview.** The splat appears in the viewport and sharpens as it trains. A temporary actor draws it, so nothing is added to your level.
4. **Saving.** The result is compressed and saved as a Harmony Data Asset, together with the captured lighting probe, shadow and reflection data.
5. **Variants.** Each variant option is trained after the base, starting from the base splat, so it takes far fewer steps.

Some views are held out of training and used only to measure the result, so the quality figures reflect views the splat was not trained on.

![The trained splat beside the Unreal level it was captured from, from the same camera](Images/training/level-vs-splat.jpg)

## The important settings

These are on the panel's **Generate** step. The defaults suit most scenes.

![The Generate step of the Harmony panel](Images/training/generate-panel.png)

| Setting | What it does |
|---|---|
| **Output asset** | Where the splat is saved. Empty names it after the level. |
| **Steps (thousands)** | How long training runs. More steps give a sharper splat, with less gained each time. |
| **Splat budget (thousands)** | The most splats training may grow to. More splats hold more detail and cost more graphics memory, disk and rendering time. The panel shows the graphics memory it needs. |
| **Speed** | **Keep editor smooth** trains in what is left of each editor frame. **Train fastest** finishes sooner and makes the editor slow meanwhile. |
| **Variant steps** | How long each variant option trains, starting from the base splat. |
| **Reuse base** | Keeps the last base splat and capture, and only captures and trains the variant options. Use it to add or redo options while the base look of the scene is unchanged. |
| **Mesh** | The fallback mesh: **Target triangles**, texture **Pages** and **Page size**, **Voxel size** and whether to give it a **Glossy floor**. |

**Retrain** trains again from the last capture without rendering it again, for example with more steps or a bigger budget. **Rebuild mesh** builds only the fallback mesh.

## Fixing weak spots

If the splat looks wrong from a particular place, move the viewport there and press **Add view** on the Capture step. **Train added views** renders just those views and trains them into the splat as it is, so the rest of the splat stays as it was.

## Preview and compare

The **Preview** step shows the **Scene** (the level without splats), the **Splats** alone, or the **Mesh** alone. **Compare** splits the viewport in two with linked cameras: the level on the left and the splat or mesh on the right.

![Preview with Compare on: the Unreal level on the left and the trained splat on the right, with linked cameras](Images/training/preview-compare.jpg)

## Fallback mesh

The same capture also builds a simplified, textured mesh of the scene, for platforms or distances where splats cost too much. It is built from the captured depth and images, not from the splat, and its materials are unlit so it shows the scene exactly as captured.

![The same view as the Unreal level, the trained splat and the fallback mesh](Images/training/level-splat-mesh.jpg)

## Export

The **Export** step writes the result to a folder outside the project:

![The Export step of the Harmony panel](Images/training/export-panel.png)

| Format | Contains |
|---|---|
| **Harmony file (.harmony)** | Everything: the splat, its lighting data, the fallback mesh, the transparent meshes and variants. Loads in any engine version Harmony supports. |
| **PLY (.ply)** and **SPZ (.spz)** | The splat, for other splat tools and viewers |
| **glTF binary (.glb)** | The fallback mesh |

With **Transparency** ticked under **Excluded from splat** in the Capture step, glass and other see-through meshes are hidden while the views render, so the splat holds what is behind them. The Export step's .harmony format then shows **Transparent meshes**, which stores those meshes in the file as glTF, with their materials baked, in place around the splat. After import, a Harmony actor shows them with the splat, in packaged games too. The level that was captured must be open when you export. For now, variant options use the base look's transparent meshes.

## Training your own images

Set **Source** on the Capture step to **External COLMAP** and choose a folder with a COLMAP text model (`sparse/0`) and its images. There is no Capture step; Generate trains from that folder.

## Good to know

- Training needs Windows or macOS with a Shader Model 6 GPU. It has been tested on an RTX 3090-class card and on an Apple M4 Mac. Cards with less video memory, and large scenes on a Mac, are untested.
- Anything else that loads the GPU slows training down.
- **Cancel** stops the capture or the training at any time.

## More detail

| Page | What it covers |
|---|---|
| [Capture and train](Baking/03_CaptureAndTrain.md) | Job progress, the numbers in the notification, and every training option |
| [Fallback mesh](Baking/07_FallbackMesh.md) | Mesh tiers, glossy floors and using the mesh |
| [Variants](Baking/05_Variants.md) | Training variant options |
| [The .harmony file](Rendering/08_HarmonyFile.md) | The engine-version-independent file format |
