# How to install Brokeboy in FL Studio (Windows)

## 1. Download the plugin
1. Open https://github.com/misterilias/brokeboy/actions
2. Click the newest run with a **green check mark**.
3. Scroll down to **Artifacts** and click **Brokeboy-vst3**. A zip file downloads.

## 2. Put it where FL Studio looks
1. Unzip the file. Inside is a folder called **Brokeboy.vst3**.
2. Copy that whole folder to `C:\Program Files\Common Files\VST3`
   (Windows asks for permission: click **Continue**).
   Updating? Replace the old **Brokeboy.vst3** — close FL Studio first.

## 3. Load it in FL Studio
1. **Options → Manage plugins → Find installed plugins** (wait for the scan).
2. In the list, find **Brokeboy** and tick the star so it shows up in your favorites.
3. On a mixer track, click an empty slot → **Brokeboy**.

## Using it
- The four tiles are your effects, left to right in the order the sound goes through them.
- **Click a tile** to see its knobs. **Click the small square** to switch it on or off.
  **Drag a tile** sideways to change the order.
- **ADVANCED** shows the extra controls.
- **OUT** sets the final volume.
- Everything saves with your FL Studio project.

### Delay knobs
| Knob | What it does |
|---|---|
| TIME | Echo length, locked to your song's tempo (D = dotted, T = triplet) |
| FEEDBACK | How many repeats |
| DIRT | How dark and crunchy the repeats get |
| MIX | How loud the echoes are against your sound |
| FREE TIME | Off = tempo-locked. On = TIME is in milliseconds |
| PING-PONG | Echoes bounce left and right |
| WOBBLE | Old-tape wobble in the pitch of the echoes |
| LOW CUT / HIGH CUT | Remove rumble / brightness from the echoes |
| DUCK | Echoes get quieter while you're singing or playing, and swell in the gaps |
