# Unreal Scene Capture

Harmony captures an Unreal level from many cameras so it can be trained into a Gaussian splat. Everything happens in the **Harmony** editor mode; there is no Level Sequence or render preset to set up.

![Harmony mode on its Capture step, with the camera area and camera positions drawn in the level](Images/capture/harmony-mode-capture.jpg)

## How it works

1. **Open Harmony mode.** Pick **Harmony Mode** from the editor's mode menu. The Harmony panel opens beside the viewport.
2. **Create a capture rig.** The panel offers **Create capture rig** when the level has none. The rig holds every capture and training setting for this level, and the panel picks it up automatically.
3. **Draw a camera area.** A camera area is a box over the part of the level viewers will stand in. Harmony fills it with rows of camera positions across its width, depth and height. Add more areas to cover more ground.
4. **Capture.** Harmony renders every view with Movie Render Queue in a Play In Editor window. Progress shows in the panel, and you can cancel at any time.
5. **Train.** The capture becomes a dataset on disk, which the **Generate** step trains into a splat. See [In-engine 3DGS training](Training.md).

![Camera positions filling the camera area; each marker is a position that is rendered in several directions](Images/capture/camera-positions.jpg)

## What a capture records

Each camera position is rendered in several directions and tilts. A typical exterior capture is a few thousand images.

![A sample of the images captured from the camera area](Images/capture/captured-frames.jpg)

Every view saves more than colour. The extra channels guide the training and the fallback mesh:

![One captured view: colour, depth, normals and roughness](Images/capture/frame-channels.jpg)

| Output | Used for |
|---|---|
| **Colour** | What the splat learns to look like |
| **Depth** | The splat's starting points, and keeping its shape accurate |
| **Normals and roughness** | The fallback mesh and glossy floors |
| **Masks** | Leaving out excluded actors |
| **Lighting probe** | A 360 degree HDR image and the sun, used to light meshes you add later |
| **Shadow and reflection data** | The ground shape and floor shininess, used to shadow and reflect meshes you add later |

The capture is saved as a standard COLMAP dataset (images, camera poses and points), so you can retrain it with other settings without rendering again, or train it in another tool. See [Dataset cache](Baking/04_DatasetCache.md).

## The important settings

These are on the panel's **Capture** step. Hover any setting in the panel for its full description.

![The Capture step of the Harmony panel](Images/capture/capture-panel.png)

| Setting | What it does |
|---|---|
| **Source** | **Unreal capture** captures this level. **External COLMAP** trains from images made elsewhere, and skips the Capture step. |
| **Camera areas** | Where the cameras go. Expand an area to change its size, rows, location and rotation. Bigger or more areas cover more ground and take longer to capture. |
| **Yaw steps** and **Tilts** | How many directions each camera position looks in, around and up and down. More directions fill in more of the scene. |
| **Field of view** | The cameras' field of view. Wide angles see more per image. |
| **Avoid geometry** | Moves camera positions out of walls and props so no view starts inside an object. |
| **Excluded from splat** | Actors left out of the capture, such as a car you will place as a real mesh. Actors tagged `HarmonyExclude` are left out too. |
| **Variants** | Extra looks captured into the same splat: **Lighting Levels** (sublevels such as Day and Dusk), **Material Swaps** or **Level Variant Sets** from the Variant Manager. Experimental. |
| **Image quality** | **Resolution** of each image and anti-aliasing **Samples**. Higher is sharper and slower. |
| **Exposure** | **Auto** or a fixed exposure value, so every view is exposed the same. |
| **Lighting outputs** | Whether to record the lighting probe, shadow data and floor reflection. |
| **Added views** | Extra cameras placed by hand. Move the viewport to where the splat looks wrong and press **Add view**. |

The panel shows how many images the next capture renders and roughly how long it takes, before you start.

## Good to know

- A splat is a view of the scene **from the camera area**. It looks right from inside and near the area, and less right the further you move away.
- Capture needs Windows or macOS with a Shader Model 6 GPU. The splat it produces renders on every platform Harmony supports.
- The level must be saved, and Play In Editor must not be running when you start.

## More detail

| Page | What it covers |
|---|---|
| [Bake an Unreal scene](Guides/02_BakeAnUnrealScene.md) | A start-to-finish walkthrough |
| [Capture rig](Baking/02_CaptureRig.md) | Camera patterns, shot preview, custom views, exclusions and exposure in depth |
| [Variants](Baking/05_Variants.md) | Authoring and capturing variants |
| [Lighting capture](Baking/06_LightingCapture.md) | The lighting probe, shadow proxy and floor reflection |
| [Dataset cache](Baking/04_DatasetCache.md) | The COLMAP layout and external trainers |
| [Automation](Baking/08_Automation.md) | Python and Blueprint entry points |
