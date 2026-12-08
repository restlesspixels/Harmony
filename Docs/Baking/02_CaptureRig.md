# The Capture Rig

The Harmony Capture Rig decides where the cameras go. It is a square-format camera that visits every camera position in turn, one shot per rendered frame. This page covers placing it, sizing the view area, choosing a camera pattern, and the settings that control what gets trained.

## Placing the rig

1. Open the **Place Actors** panel, search for **Harmony Capture Rig** and drag it into the level.
2. Move the rig to the spot where your product, vehicle or main subject will stand, with the rig's origin on the floor.

The rig's location matters for two reasons:

- The include and exclude boxes are positioned relative to the rig.
- The [lighting probe](06_LightingCapture.md) is captured above the rig's origin, and the shadow and floor reflection data are captured from the ground around it.

A new rig starts with the **Rows (jittered)** pattern and one include box of 16 x 16 x 2.5 m that begins 20 cm above the rig's origin. That is a sensible starting point for a showroom-sized space.

Keep one rig per level. If a level has several, exclusions, the capture radius and the lighting probe come from the first one found.

## The view area

The view area is where the cameras stand, which is also where a viewer of the finished splat can stand and see a clean image. It is not the area that gets captured: cameras see everything around them.

In the rig's **Details** panel, under **Camera Locations**:

| Setting | What it does |
|---|---|
| **Include Bounds** | A list of boxes that hold camera positions, drawn green. Each has a **Location** (relative to the rig) and a **Box Extent** (half size, in cm) under **Shape**. Boxes can be rotated. |
| **Exclude Bounds** | A list of boxes where no camera is placed, drawn red. Use them to keep cameras out of a pillar, a wall or the space your Unreal geometry will occupy. A rotated exclude box keeps cameras out of its own rotated shape. |
| **Show Camera Sample Markers** | Shows each camera position as a small green cube. |
| **Generate Camera Samples** (button) | Rebuilds the camera positions. This also happens automatically when you edit the rig, add or remove a box, or move a box. |

### Moving and editing boxes

Select a box in the viewport (click its outline) or in the rig's component list, then move, rotate or scale it with the usual transform gizmo. The box keeps its new place: its **Location** follows the gizmo, and the camera positions are rebuilt once when you release the gizmo. The move, the new **Location** and the rebuilt cameras are one undo step.

The same holds for a box's own **Details** (**Location**, **Box Extent**, the transform), for boxes added to or removed from **Include Bounds** and **Exclude Bounds**, and for a box deleted from the component list: the camera positions follow, and undo brings back the box and its cameras together. When you drag a value in the **Details** (a slider or a number box), the box moves as you drag and the camera positions are rebuilt once when you let go, as with the gizmo. Moving the whole rig moves its boxes and cameras with it and rebuilds nothing.

A few rules worth knowing:

- **Rotated exclude boxes.** An exclude box that is turned in the world (by its own rotation or the rig's, at any angle other than 0, 90, 180 or 270 degrees) keeps cameras out of its own rotated shape. An exclude box whose sides line up with the world's axes keeps exactly the test it always had, so those rigs place their cameras exactly as before. A rig saved with a turned exclude box gains camera positions in the corners between the box and its square outline the next time its cameras are rebuilt; captures made before then report the camera layout as changed, which is accurate.
- **No include box, no cameras.** With every include box removed, the rig has no camera positions (all patterns) and a capture is refused with a clear reason. Custom views still count.
- **Levels saved with a box moved away from its Location.** The cameras of such a level were placed from the box's **Location**, so the next rig edit puts the box back there. Move it again with the gizmo to keep the new place.

### Editing boxes from Python or Blueprint

The rig has one function per box edit. Each is one undo step in the editor and rebuilds the camera positions. Locations and rotations are relative to the rig, like a box's **Location**; convert a world point with the rig's `get_actor_transform().inverse_transform_position(...)`.

| Function | What it does |
|---|---|
| `add_capture_volume(exclude, location, extent, rotation)` | Adds an include box (`exclude` False) or an exclude box, named `HarmonyVolume_<n>`, and returns it. `extent` is the half size in cm. |
| `remove_capture_volume(box)` | Deletes one of the rig's boxes. |
| `set_capture_volume_excluded(box, exclude)` | Turns an include box into an exclude box or back, keeping its place, size and rotation. It moves to the end of the other list. |
| `set_capture_volume_transform(box, location, rotation, extent)` | Places, turns and sizes a box. |
| `get_capture_volumes()` | Every box with its size, place, rotation and, for an include box, the camera positions and shots it holds. |
| `get_camera_placement_count()` | How many times the rig has rebuilt its camera positions since it was loaded (to check that an edit rebuilt them once). |

To move a box from a script, use `set_capture_volume_transform`, or `box.set_editor_property("relative_location", ...)`. A plain `box.set_relative_location(...)` calls no editor hook: the box's **Location** is not updated, and the next rig edit puts the box back.

```python
import unreal
rig = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors()[0]
area = rig.add_capture_volume(False, unreal.Vector(0, 1200, 145), unreal.Vector(400, 400, 125), unreal.Rotator(0, 0, 0))
for volume in rig.get_capture_volumes():
    print(volume.box.get_name(), volume.exclude, volume.positions, volume.shots)
```

![The Camera Locations category of the rig's Details panel](../Images/baking/rig-details-camera-locations.png)

### Sizing the view area

- **Cover where the camera will go at runtime**, plus a little margin. If your experience orbits a car at 4 to 7 m, the box should cover that ring. If the viewer walks a room, cover the walkable floor.
- **Set the height to the eye heights you need.** The default box spans 0.2 m to 2.7 m above the floor, which covers a crouch to a raised camera.
- **Do not make it bigger than you need.** With the Rows pattern the camera count stays the same when you resize the box, so a larger box spreads the same cameras more thinly. With Grid, a larger box adds cameras and capture time.
- **Use several include boxes** for an L-shaped space or two separate viewing areas, instead of one box that covers space nobody will stand in.

## Camera patterns

**Sampling Pattern**, under **Camera Locations**, chooses how positions fill the include boxes.

| Pattern | Use it when |
|---|---|
| **Rows (jittered)** | Almost always. It is the default and the recommended pattern. |
| **Grid** | You want a regular, predictable lattice at a fixed spacing, for example to compare with an older capture. |
| **Radial** | The subject is a single object viewed from a ring around it, such as a turntable-style orbit. |

### Rows (jittered) (recommended)

Rows places a set number of rows along each axis of the box, spread edge to edge, then moves each position randomly within its cell. The irregular spacing avoids the repeating patterns a strict grid can leave in a trained splat, and each position takes fewer, better-aimed shots.

Under **Camera Locations**:

| Setting | Default | What it does |
|---|---|---|
| **Rows Per Axis** | 9, 9, 5 | Rows along the box's X, Y and Z. 3 gives one row on each face and one in the middle. Resizing the box changes the spacing, not the count. |
| **Row Spacing** | 0, 0, 0 | One row every this many cm along an axis, so every box gets the same density whatever its size: a large box gets more rows, a small one fewer. An axis left at 0 uses **Rows Per Axis**. Use it when the view area is several boxes of different sizes, such as one per room. |
| **Row Jitter** | 1.0 | How far a position may move from its row point: 0 is a regular grid, 1 is anywhere in its cell. Positions never leave the box. |
| **Random Seed** | 1 | Seed for the jitter and the starting angles. The same seed and settings always give the same cameras. Variant captures rely on this, so do not change it between a base capture and its variants. |
| **Avoid Geometry** | On | A position that would sit inside scene geometry is drawn again within its cell, and dropped if no free spot is found. |
| **Rows Summary** | (read only) | Positions, shots and an estimated capture time. |

Under **Camera Rotation**:

| Setting | Default | What it does |
|---|---|---|
| **Rows Yaw Steps** | 5 | Headings per tilt at each position, evenly spaced. 5 at a 90 degree field of view overlaps neighbouring shots by 18 degrees. |
| **Rows Tilts** | -60, 0, 60 | Camera tilts in degrees (positive looks up). These three with a 90 degree field of view cover the whole sphere. |
| **Random Start Yaw** | On | Each position starts its headings at a random angle, so frame edges do not line up from one position to the next. |
| **Skip Down Tilts on Bottom Row** | On | The lowest row looks out along the floor instead of straight into it. |
| **Skip Up Tilts on Top Row** | On | The highest row skips the upward tilts. |
| **Outer Rows Inward Cone** | 100 | Positions on the box's outer rows keep only shots heading within this many degrees of the box centre, so they look in and across the scene, not out of it. 180 keeps every shot. |

**Reading the Rows Summary.** It looks like this:

```
405 positions, 4324 shots (10.7 a position), about 40 min to capture
```

If positions were removed it adds, for example, `; 12 cells dropped (geometry or exclude boxes)`. The time estimate assumes about 0.56 seconds a shot, measured at resolution 1024 with 8 temporal samples on an RTX 3090-class GPU. Treat it as a guide.

As a reference, a showroom with one 16 x 16 x 2.5 m box and the default 9, 9, 5 rows gives roughly 4,300 shots. That has been enough for a clean result. To shorten a capture, lower **Rows Per Axis** first.

**Covering a whole building.** Give each room or floor its own include box, set **Row Spacing**, and keep a smaller box over the area people look at most for extra density there. For example, Env_Showroom uses a hall box (58 x 20 m, 0.4 to 4.6 m high), a box for the offices under the mezzanine, one for the mezzanine, and the 16 x 16 m stage box, at a spacing of 400, 400, 200: 500 positions and about 4,200 shots. Cameras only learn what they see: a room with no box gives a poor splat and a mesh with holes there.

### Grid

Grid puts a position every **Grid Spacing** cm (default 100) inside each include box and skips positions inside exclude boxes. Every position takes a full sweep: one shot straight up, one straight down, and **Number Of Yaw Steps** headings for each of the remaining pitches.

Shots per position = 2 + **Number Of Yaw Steps** x (**Number Of Pitch Steps** - 2). With the defaults of 8 and 5 that is 26.

Grid grows quickly. A box with a 7 x 7 x 1 m half extent at a spacing of 200 cm gives 128 positions and 3,328 shots. Halving the spacing multiplies that by about eight.

### Radial

Radial places positions on rings that follow the ellipse inscribed in each include box. **Radial Angle Steps** (default 10) sets the positions per ring and **Radial Height Steps** (default 1) the number of rings up the box. Each position takes the same sweep as Grid.

Use it for an object you only view from around its outside. It leaves the middle of the box without cameras, so it suits a walkable space poorly.

### Field of view

**FOV** under **Camera Rotation** (default 90) applies to every pattern. The Rows defaults are tuned for 90 degrees. Leave it unless you have a reason to change it.

## Checking the shots

Before a long capture, look through the rig's camera.

![The Camera Shot category](../Images/baking/rig-details-camera-shot.png)

Under **Camera Shot**, drag **Shot Index** to step through every pose. Pilot the rig (right-click the rig in the Outliner and choose **Pilot**) or use a camera preview to see what each shot sees. The read-only fields show the resolved shot, its location, yaw and pitch indices, and **Total Shots**.

Look for cameras inside walls or furniture, and for cameras pressed against a surface. Fix them with an exclude box or by resizing the include box.

## Added views

Pattern cameras cover the view area evenly. When the trained splat still looks wrong from somewhere (a corner the pattern covers thinly, the hero shot of a marketing camera), add a view there and train it in. You don't need to capture or train the whole scene again.

1. In the Harmony panel's **Capture** step, move the level viewport to where the splat looks wrong and press **Add view**. The view is exactly what the viewport shows: where the camera is and where it looks. Add as many as you need.
2. In the **Generate** step, press **Train added views**. Harmony renders the new views, then trains the splat on from itself for **Added Views Training Steps** (10,000 by default). It uses the last capture plus the new views, weighted up so a few views count among hundreds. The rest of the splat stays as it was.

By default a view uses the rig's field of view, like every other shot. Tick **Use viewport FOV** beside **Add view** to keep the viewport's field of view instead, for example zoomed in on close detail.

Added views are saved with the level, on the rig under **Custom Views > Added Views**. Each entry has:

| Setting | Default | What it does |
|---|---|---|
| **Label** | View *n* | A name for your own reference. |
| **Enabled** | On | Untick to leave the view out without deleting it. |
| **Location**, **Rotation** | | The camera pose in world space. |
| **FOV** | Off (the rig's) | Tick to give the view its own horizontal field of view. |
| **Trained** | | Read-only. The view is in the splat. A new view isn't, and nor is any view after **Train** or **Retrain**, which train from the capture alone. |

A capture of the pattern leaves the added views out, so adding one never marks the capture as out of date. A job that trains the splat (**Train**, **Retrain**, **Capture, train and bake**) trains the enabled added views into it straight after: it renders them, trains them in, then bakes the variant options. **Train added views** on its own is for views you add later.

You can also add a view from the rig's Details panel: move the viewport and press **Add Current View** under **Custom Views**. The advanced **Cluster Size**, **Cluster Radius** and **Focus Distance** settings add a ring of extra cameras around a view. They default to 0, the view alone.

## Exclusions

Some things in the level should not end up in the splat: content you will keep as real Unreal geometry, and things that move while the capture renders. There are two ways to leave them out, and they differ in what happens to their shadows and reflections.

| | Hide for the capture | Exclude |
|---|---|---|
| How | **Actor Hidden In Game** on the actor (the capture renders a Play In Editor copy of the level) | **Excluded Actors** or the `HarmonyExclude` tag, below |
| In the render | Not drawn: no shadow, no reflection | Drawn, then masked out of training |
| Where it stood | Trained: a clean floor | A gap, with its shadow and reflection baked around it |
| Use it for | Content you put back as live geometry, whose shadow and reflection Harmony then draws (see [Lighting and shadows](../Rendering/10_LightingAndShadows.md)) | Things that move during the capture, such as foliage in wind or animated props |

For content you put back as live geometry, hide it. If it stays in the render, its shadow and floor reflection are baked into the splat, and once the live geometry is back they are drawn twice, or no longer match after it changes or moves. Turn **Actor Hidden In Game** off again after the bake.

![The Training category with excluded actors and capture radius](../Images/baking/rig-details-training.png)

Under **Training**:

| Setting | Default | What it does |
|---|---|---|
| **Excluded Actors** | Empty | Actors that are never trained. |
| **Exclude Actor Tag** | `HarmonyExclude` | Any actor with this tag is excluded too. Clear the field to ignore tags. |

From Python or Blueprint, `add_excluded_actors(actors)` adds actors to the list (it skips the rig and actors already listed), `include_actor_in_splat(actor)` puts an actor back in the splat in one undo step whichever way it was excluded (it leaves the list and loses the tag), and `remove_excluded_actor(actor)` takes it off the list only (`None` removes empty entries).

For an excluded actor, every pixel that shows it is left out of training, no starting points are placed on it, and splats that drift into its bounds are removed. The pixels are ignored instead of being treated as empty, so other views are not pushed to "see through" the object. The lighting probe hides excluded actors as well, so they do not appear in the recorded lighting.

**Examples**

- *A display piece you will add back as live geometry:* turn on **Actor Hidden In Game** for the capture rather than excluding it. The floor under it trains clean, and the Shadow Catcher draws its shadow and reflection once it is back.
- *Props that sway or animate during the capture:* give each the actor tag `HarmonyExclude` instead of listing them one by one.

## Capture radius

**Capture Radius Mode**, under **Training**, sets how far away the capture trains.

| Mode | What it does |
|---|---|
| **Project Default** | Uses **Train to Infinity** and **Default Capture Radius Meters** from [Project Settings](03_CaptureAndTrain.md#project-settings). By default that means infinite. |
| **Infinite** | Trains everything the cameras see, however far. The sky and distant scenery become splats. |
| **Custom** | Trains only what lies within **Capture Radius Meters** (default 2000) of the world origin. Farther pixels and the sky are left out, and splats beyond the radius are removed. At runtime Unreal draws its own sky and distant scenery behind the splat. |

The radius is measured from the world origin, not from the rig.

**Which to choose.** Infinite is the default because leaving the sky out also leaves out any glass in front of it, so windows seen against the sky would go untrained. Use **Custom** when the scene has little or no glass against the sky and you want a live Unreal sky, for example for a moving sun or clouds.

## Transparent meshes

Glass and other see-through surfaces are hard to train: the splat has to learn both the glass and what lies behind it from the same pixels. **Hide Translucent Meshes**, under **Capture**, keeps them as real meshes instead.

| Setting | Default | What it does |
|---|---|---|
| **Hide Translucent Meshes** | Off | Hides the level's transparent meshes while the views render, so the splat learns what is behind them. In the Harmony editor mode it is **Transparency** in the Capture step's **Excluded from splat** section; from Python it is `rig.capture.hide_translucent_meshes`. |

**What counts as transparent.** A static mesh, instanced static meshes included, with at least one material slot whose blend mode is neither Opaque nor Masked. A mesh with both opaque and transparent slots is hidden whole. Excluded actors, skeletal meshes, effects and spline meshes are never hidden. Only visibility changes, for the render only: the level is not modified.

**What happens next.** The capture records which meshes it hid. When you export the splat as a `.harmony` file, the **Export** step shows a **Transparent meshes** option that carries those meshes into the file with their materials baked. A Harmony actor showing the imported asset draws them together with the splat. See [The .harmony file](../Rendering/08_HarmonyFile.md).

**Good to know**

- Variant option captures always use the base capture's mode, whatever the rig says now: an option reused or captured on top of a base follows that base, so their images match. The same goes for **Train added views**, **Retrain** and **Resume**: views added to a capture follow that capture's mode.
- Transparent meshes in World Partition cells and level instances are hidden too, as each cell streams in during the render.
- Changing the setting marks the capture as out of date (it shows under excluded or hidden actors), so the next capture renders again.

## Exposure

Every view must be rendered at the same exposure. If auto exposure were left running, each shot would brighten or darken on its own and the trainer would learn those changes as colour. The rig's **Capture** category controls this.

| Setting | Default | What it does |
|---|---|---|
| **Exposure** | Auto | How the capture fixes its exposure. See below. |
| **Exposure EV100** | 10.5 | The exposure used when Harmony has to pick one. Rough guide: interiors 6 to 9, overcast daylight 11 to 12, direct sun 13 to 15. |
| **Disable Lens Effects** (advanced) | On | Turns off bloom, vignette, lens flares, chromatic aberration, film grain and motion blur for the capture. They change from view to view and would be baked into the splat. |

**Exposure** modes:

| Mode | Behaviour |
|---|---|
| **Auto** | Keeps the look your scene already has when it can. If an unbound Post Process Volume fixes the exposure (Min EV100 equal to Max EV100, or Manual metering with **Apply Physical Camera Exposure** off), the scene is captured as it is. If the scene fixes exposure in a way that would not hold through the rig's camera (Manual with the physical camera on, or an exposure compensation curve), Harmony locks the capture at the EV100 that volume gives. If nothing fixes the exposure, it locks at **Exposure EV100**. |
| **Locked** | Always locks at **Exposure EV100**. |
| **Scene** | Leaves the scene's exposure alone. Only use this if you know it is fixed. |

When Harmony locks the exposure it does so with a temporary Post Process Volume in the render only. Your level is not modified.

**Choosing a value.** The simplest route is to set up your scene's exposure the way you want it to look, with an unbound Post Process Volume whose Min and Max EV100 are equal, and leave **Exposure** on **Auto**. If the scene has no fixed exposure, look at the viewport, note the EV100 that looks right, and enter it in **Exposure EV100**. Example values from real captures: a showroom interior 10.5, a sunlit courtyard 14.5, a forest 10.0.

The Output Log reports what was used, for example `exposure: locked by the scene at EV100 10.50 (...)` or `exposure: locked at EV100 10.50`. The same exposure is recorded with the lighting probe so that lit meshes match the splat; see [Lighting Capture](06_LightingCapture.md#the-exposure-chain).

## Output asset and resolution

Also under **Capture**:

| Setting | Default | What it does |
|---|---|---|
| **Output Asset** | Empty | The splat asset to write, as a package path such as `/Game/Splats/SPL_Showroom`. Empty means `/<content root of the level>/Splats/SPL_<level name>`. |
| **Resolution** | 1024 | Square render size of each shot, 256 to 4096. Training images are half of it. Higher values cost render time, RAM and disk. |
| **Temporal Samples** (advanced) | 8 | Samples per shot, 1 to 64. The camera does not move between them; more samples let Lumen and denoisers settle. |

![The Capture category with its settings and buttons](../Images/baking/rig-details-capture.png)

The remaining **Capture** settings are covered where they apply: training in [Capture and Train](03_CaptureAndTrain.md), lighting in [Lighting Capture](06_LightingCapture.md), variants in [Variants](05_Variants.md) and the **Working Directory** in [Dataset Cache](04_DatasetCache.md#where-it-lives).

## Good to know

- Camera positions are saved with the level, so a rig set up once is shared through source control.
- With **Avoid Geometry** on, positions depend on the geometry in the level. Moving large objects can change which cells are dropped, which changes the shot count.
- Custom views are saved with the level too.
- The scene is not frozen during capture. Stop wind, particle systems and animation before you start.
