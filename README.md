# Harmony

Gaussian splats for Unreal Engine: capture a level, train it into a splat, and render splats alongside your Unreal content, all inside the editor.

![The Harmony editor mode: capture a level, train it into a splat on the GPU, compare it with the level, then export it](Docs/Images/hero/harmony-workflow.gif)

> **Alpha.** Harmony is in active development. Settings and asset formats may change between releases.

**[Live demo](https://spacemonster.s3.us-east-1.amazonaws.com/harmony/demo/index.html)** · **[Video overview](https://youtu.be/ZiBRiuQxpFk)** · **[Documentation](Docs/README.md)** · **[Releases](https://github.com/restlesspixels/Harmony/releases)**

---

## 1. Unreal scene capture

The **Harmony** editor mode walks you through it: **Capture**, **Generate**, **Preview**, **Export**. Draw a camera area over the part of the level people will stand in, and Harmony places the cameras, renders every view and records the lighting.

![Harmony mode on its Capture step, with the camera area and camera positions drawn in the level](Docs/Images/capture/harmony-mode-capture.jpg)

- Cameras fill the camera area automatically, and keep clear of walls and props.
- Each view saves colour, depth, normals and roughness, plus a lighting probe, shadow and floor reflection data.
- Variants (lighting levels, material swaps or Variant Manager sets) are captured into the same splat.
- Captures are saved as a standard COLMAP dataset, so you can also train them in other tools.

![A sample of the images captured from the camera area](Docs/Images/capture/captured-frames.jpg)

![One captured view: colour, depth, normals and roughness](Docs/Images/capture/frame-channels.jpg)

**[How scene capture works →](Docs/SceneCapture.md)**

---

## 2. In-engine 3DGS training

Training runs on your GPU inside the editor. There is nothing else to install and no CUDA requirement. Watch the splat sharpen in the viewport while you keep working.

![The trained splat beside the Unreal level it was captured from, from the same camera](Docs/Images/training/level-vs-splat.jpg)

![Harmony mode on its Generate step, showing the trained splat at eye level](Docs/Images/training/harmony-mode-generate.jpg)

- Set the training length and the most splats it may grow to; the panel shows the graphics memory that needs.
- Train from an Unreal capture, or from your own COLMAP images.
- A textured fallback mesh is built from the same capture, for platforms or distances where splats cost too much.
- Compare the level with the splat or mesh side by side with linked cameras, and add a view wherever the splat looks wrong to train it in.
- Export to `.harmony`, `.ply`, `.spz` or `.glb`.

![The same view as the Unreal level, the trained splat and the fallback mesh](Docs/Images/training/level-splat-mesh.jpg)

**[How training works →](Docs/Training.md)**

---

## 3. In-engine 3DGS rendering

Harmony draws splats in the editor and in packaged games on Windows and macOS, mixed with your meshes, lights, translucency and effects.

![A baked showroom rendered as a Gaussian splat in Unreal, with a real car mesh standing in it](Docs/Images/hero/vehicle-in-splat.jpg)

- Imports `.ply`, `.spz`, `.sog`, `.splat`, `.ksplat`, `.npz` and `.harmony`.
- Meshes sit inside the splat with correct occlusion, and splats can write depth for depth of field, fog and TSR.
- Splats stay close to their captured colours while Unreal content is tonemapped as usual.
- Meshes you add are lit from the captured lighting, cast shadows onto the splat and reflect in glossy floors.
- Variants switch with animated transitions, from the Details panel, Blueprint, Sequencer or the Variant Manager.

![Switching a showroom splat between its Day and Dusk variants from Harmony mode's Preview step](Docs/Images/rendering/harmony-variants.gif)

![The three composition modes: Integrated, Background Plate and Splats Only](Docs/Images/rendering/settings-composition-modes.jpg)

**[How rendering works →](Docs/SplatRendering.md)**

---

## Install

Download the zip for your engine version from [Releases](https://github.com/restlesspixels/Harmony/releases) and extract it into `<YourProject>/Plugins/`, or clone the engine branch:

```
git clone -b ue5.9 https://github.com/restlesspixels/Harmony.git Plugins/Harmony
```

Then open your project. There is no compile step. See [Installation](Docs/Rendering/01_Installation.md) for details.

Harmony is free. Making assets with it (importing, capturing, training, baking, exporting) needs a free Restless Pixels account: sign in once per PC from the Harmony panel or **Tools > Harmony > Harmony Account…**. Rendering needs no account, and packaged games never check. See [Licensing](Docs/Licensing.md).

| | |
|---|---|
| **Unreal Engine** | 5.9.0 exactly. The binaries are tied to the engine build. |
| **Rendering** | Windows (D3D12) and macOS, in the editor and in packaged games |
| **Capture and training** | Editor only, Windows or macOS with a Shader Model 6 GPU |

New here? Start with [Render your first splat](Docs/Guides/01_RenderYourFirstSplat.md) or [Bake an Unreal scene](Docs/Guides/02_BakeAnUnrealScene.md). Everything else is in the [documentation](Docs/README.md).

---

Harmony is made by [Restless Pixels](https://restlesspixels.com/harmony/). It is closed source and distributed as precompiled binaries. The current release is **0.0.3 for Unreal Engine 5.9.0**.
