# PassthroughClock (untested draft)

Quest 3 Beat Saber mod: settings menu toggle for passthrough + wrist clock.

## Build
1. Install QPM-rust and Android NDK (r27), then `qpm restore` and `qpm qmod build`.
2. Set `packageVersion` in mod.json to your Beat Saber version.
3. Install the .qmod in QuestPatcher / QAVS.

## Unverified parts
- Passthrough relies on OVRManager being present in the game; if not, only the transparent camera is applied.
- Game manifest needs the passthrough feature (com.oculus.feature.PASSTHROUGH); QuestPatcher can add it.
- API names (VRController::Update, get_node) may differ by game version.

Author: horizonsmall. Licensed under the MIT License (see LICENSE).
