# In-Engine 3DGS Rendering

Harmony draws Gaussian splats in the Unreal editor and in packaged games, on Windows (D3D12) and macOS. Splats are drawn alongside your meshes, lights, translucency and post-processing, so you can put a vehicle, a character or a product into a captured environment.

![A baked showroom rendered as a Gaussian splat, with a real car mesh standing in it](Images/hero/vehicle-in-splat.jpg)

## How it works

1. **Import.** Drag a splat file into the Content Browser. Harmony reads `.ply`, `.spz`, `.sog`, `.splat`, `.ksplat`, `.npz` and `.harmony`, and saves it as a compressed **Harmony Data Asset**. Splats trained by Harmony are saved as one already.
2. **Place.** Drag the asset into the level. This creates a **Harmony Actor**, which draws the splat and holds its lighting and shadow components. You can also add a Harmony component to any actor of your own.
3. **Draw.** Every frame Harmony sorts the splats by depth, culls the ones that are off screen, too faint or too small, and blends the rest as soft, coloured ellipses into their own layer.
4. **Compose.** That layer is combined with Unreal's image according to the **Composition** mode, with meshes in front of and behind the splats where they belong. Splats write their depth into the scene, so depth of field and TSR treat them at their real distance.

![A Harmony Actor and its settings in the Details panel](Images/rendering/placing-harmony-actor-details.jpg)

## Composition and colour

**Composition** decides how splats and Unreal content are layered.

![The three composition modes: Integrated, Background Plate and Splats Only](Images/rendering/settings-composition-modes.jpg)

| Mode | What you get |
|---|---|
| **Integrated** (default) | Splats are drawn both behind and in front of Unreal geometry and translucency, sorted by depth, with soft edges where they meet. |
| **Background Plate** | Splats are a backdrop and Unreal content is always on top. Cheaper. |
| **Splats Only** | The level contains nothing but splats. Cheapest. |

Splats already contain their final colours, so running them through Unreal's tonemapper changes their look. **Tonemapping** controls this.

![The three tonemapping modes compared](Images/rendering/settings-tonemapping-modes.jpg)

| Mode | Splat colours | Unreal content |
|---|---|---|
| **Early Masked** | Exactly as captured | Tonemapped to match Unreal's tonemapper |
| **Tonemap Compensation** (default) | Approximately as captured | Tonemapped by Unreal as normal. Cheaper. |
| **Stock Tonemapping** | Tonemapped like any other pixel | Tonemapped by Unreal as normal |

## Lighting, shadows and reflections

Splats trained by Harmony carry the lighting they were captured with, so meshes you add can match them:

- **Harmony Lighting** lights the level from the captured 360 degree lighting probe and sun, and sets the exposure to the capture's.
- **Harmony Shadow Catcher** draws your meshes' contact and sun shadows onto the splat, following the captured ground shape.
- **Floor reflections** mirror your meshes in glossy captured floors.

![The Harmony Lighting component's settings](Images/rendering/lighting-component-details.png)

## Variants

One asset can hold several looks, such as a time of day or material options. Switch them from the Details panel, Blueprint, Sequencer or the Variant Manager, with an animated fade between looks.

![Switching a showroom splat between its Day and Dusk variants from Harmony mode's Preview step](Images/rendering/harmony-variants.gif)

## The important settings

Project-wide settings are in **Edit > Project Settings > Plugins > Harmony**. Per-splat settings are on the Harmony component.

| Setting | Where | What it does |
|---|---|---|
| **Composition** | Project | How splats and Unreal content are layered (above). |
| **Tonemapping** | Project | How splat colours survive the tonemapper (above). |
| **Splat Resolution** | Project | Draws the splat layer at a lower resolution and scales it up, while Unreal content stays sharp. An easy saving on slower GPUs. |
| **Dynamic Splat Resolution** | Project | Lowers splat resolution only while the camera moves, to hold a target frame rate. |
| **Sorting** | Project | Sort splats on the **GPU**, the **CPU**, or let **Auto** choose each frame. |
| **Splat Min Alpha** | Project | Skips faint splats. Raising it removes haze and floaters and speeds things up. |
| **Opacity Scale** and **Splat Scale** | Component | Make one splat more or less solid, and its splats larger or smaller. |
| **Camera Near Fade** | Component | Fades out splats very close to the camera, so it can pass through them cleanly. |
| **Depth Write** | Component | Writes splat depth for depth of field, fog and TSR. Off (**None**) by default, which is faster. |
| **Splat Depth Offset** | Component | Pushes splats back in depth so meshes standing on the splat's ground are not cut into. |
| **Variant** and **Transition Duration** | Component | Which look is shown, and how long a switch takes. |

To cut a hole in a splat or hide part of it, place a **Harmony Volume** (a box or sphere that removes or pushes back the splats inside it).

## More detail

| Page | What it covers |
|---|---|
| [Render your first splat](Guides/01_RenderYourFirstSplat.md) | Install, import, place and play |
| [Importing](Rendering/02_Importing.md) | Supported formats and their constraints |
| [Placing splats](Rendering/03_PlacingSplats.md) | The Harmony Actor, component and Volume |
| [Rendering settings](Rendering/04_RenderingSettings.md) | Every project setting: composition, tonemapping, performance and culling |
| [Compression and decimation](Rendering/05_CompressionAndDecimation.md) | Smaller assets and fewer splats |
| [Variants](Rendering/09_Variants.md) | Switching looks at runtime |
| [Lighting and shadows](Rendering/10_LightingAndShadows.md) | The lighting probe, shadow catcher and reflections |
| [Running on low-end hardware](Guides/03_LowEndHardware.md) | The settings that make splats cheaper to draw |
