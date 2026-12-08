# Licensing

Harmony is free. To make Harmony assets you sign in with a free Restless Pixels account, once per PC. Rendering what you already have needs no account, and packaged games never check anything.

---

## What needs an account

Signing in gives this PC a Harmony licence. These need one:

| | |
|---|---|
| **Import** | Bringing `.ply`, `.splat`, `.npz`, `.spz`, `.ksplat`, `.sog` and `.harmony` files in, from the Content Browser, drag and drop, Python or Blueprint |
| **Capture** | Every capture job (Capture, Capture and train, Train, Bake variants, Resume), from the Harmony panel, the capture rig's buttons or a script, and Harmony Training renders set up by hand in Movie Render Queue |
| **Training** | `TrainSplat`, `TrainSplatFromDataset` and training sessions |
| **Variant bakes** | `BakeVariantOption` and `BakeVariantOptionDynamic` |
| **Fallback meshes** | Building the mesh fallback and its variant meshes |
| **Export** | The Export step and every export to `.harmony`, `.ply`, `.spz` and `.glb` |

A job checks once, when it starts, and keeps its licence until it ends. A capture's training, or a bake's many training runs, never stop halfway because a licence ran out in the meantime.

## What's free

- Rendering splats, in the editor and in packaged games.
- Opening and editing levels that already contain Harmony assets. Assets made with a licence stay usable: nothing in an asset expires.
- Measuring the lighting probe and the floor reflection.
- Reading the documentation and the `.harmony` file format.

Each person who brings files into a project, or makes assets with Harmony, signs in on their own PC.

## Packaged games

Packaged games contain no licensing code. They never contact Restless Pixels, never check a licence and never show a licence message. The licensing modules are editor-only and are not cooked or packaged.

---

## Signing in

Any of these works, and each needs doing once per PC:

- **The Harmony panel.** When this PC isn't signed in, Capture and Generate show "Sign in to Harmony (free) to capture." with a **Sign in** button.
- **Editor Preferences > Plugins > Harmony Account** (or **Tools > Harmony > Harmony Account…**) shows the account, its plan and when the licence ends, with **Sign in**, **Sign out** and **Manage PCs**.
- **A refused action.** Importing, exporting or starting a job without a licence shows a notification with a **Sign in** button.

Sign in opens your browser on the Restless Pixels portal. Create a free account there, or sign in to an existing one, and approve the request. The editor picks the result up by itself. If the browser can't reach the editor (a remote desktop, a locked-down PC), choose **Use a code instead** and approve the code from any device.

### Headless and build machines

Sign a PC in without a window:

```bat
UnrealEditor-Cmd.exe <Project>.uproject -run=HarmonySignIn
```

The log shows a code and a web address. Approve the code from any device; the command ends once the PC is signed in.

Add `-status` to check the sign-in and licence (it fetches a licence if the PC has none, for example after you confirm your email), or `-signout` to sign the PC out. The exit code is 0 when the PC holds a valid licence.

---

## Offline use

- A licence lasts **30 days** and works offline for all of that time.
- In the **last 7 days** the editor renews it in the background whenever Harmony is used. Nothing to do.
- If the licence server can't be reached in that week, the Harmony panel says so: "Harmony can't reach the licence server; your licence ends on {date}."
- When the licence ends without being renewed, making assets stops until the PC is back online. Rendering carries on.
- Starting a job with less than a day left renews first (it waits up to about 20 seconds).

---

## What the plugin sends, and when

Only to the Restless Pixels portal, and only from the editor:

| When | What |
|---|---|
| **Signing in** | The PC's name, a hashed machine ID (not the ID itself), the operating system and its version, and the engine and Harmony versions |
| **Renewing** (about monthly, only when Harmony is used) | The same, plus the IP address the server sees |
| **Signing out** | A request to revoke this PC's sign-in |

The editor also fetches a small public setting that says how an editor without a licence shows splats. Nothing is sent about your projects, levels, assets or captures.

The sign-in is stored for your user account on this PC, under `~/.config/restlesspixels/<portal>/harmony/` (on Windows, in your user folder). Signing out removes it.

The privacy notice, and the list of PCs signed in to your account, are on the portal: [portal.restlesspixels.com](https://portal.restlesspixels.com/?product=harmony).

---

## Settings

| | |
|---|---|
| `HARMONY_PORTAL_URL` | An environment variable that points the editor at another portal, for example a local test server. Unset, the editor uses `https://portal.restlesspixels.com`. Each portal keeps its own sign-in. |

---

## Troubleshooting

| | |
|---|---|
| **"Sign in to Harmony (free) to …"** | This PC isn't signed in. Click **Sign in** in the panel or the notification, or use **Editor Preferences > Plugins > Harmony Account**. |
| **A message from the server with a button** | The account needs something done on the portal, such as confirming its email. The button opens the right page. |
| **"Harmony can't reach the licence server"** | The licence still works until the date shown. Check the PC's internet connection or proxy; the editor retries by itself. |
| **Signed in on another PC** | Each PC signs in on its own. See and remove PCs with **Manage PCs** in the Harmony Account window. |
