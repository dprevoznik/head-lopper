# Head Lopper — Gatehouse prototype

A single Game Boy Color level for the ModRetro Chromatic, featuring Norgal and Agatha Blue Witch from Andrew MacLean's *Head Lopper*. The prototype uses original pixel sprites drawn for the cartridge. The standalone cartridge and official ModRetro preview build share a GBDK runtime. The GB Studio project at `../project.gbsproj` launches that runtime through a local engine plugin.

## Play

Open `build/Head-Lopper-Gatehouse.gbc` in a Game Boy Color emulator or run it from compatible Game Boy Color cartridge hardware. Press Start to begin.

| Input | Action |
| --- | --- |
| D-pad Left / Right | Move and face |
| A | Jump |
| B | Swing the axe |
| Up + B | Cast Agatha's pulse |
| Start | Retry after a loss or replay after a clear |

Cross nine areas, from the Crag Road to the Crownless King's arena. Use the bright ledges to cross the waterfall ravine and broken span. A fall costs one health and returns Norgal to the last solid ground. Walk past the fire at the High Overlook to recover health. Clear the enemies in an area to open its exit.

Watch for the spark before an enemy charges. Shielded beasts and the Crownless King leave an opening after their attacks. Jump over the King's ground shockwave and hit him during recovery. Agatha's pulse pushes nearby enemies away and exposes them. Her portrait dims while the recharge meter fills over 30 seconds. Retry starts at the beginning of the current area.

## Edit and build

- `../plugins/gatehouse/engine/src/gatehouse_runtime.h` contains gameplay, combat, rendering, and HUD logic for both builds.
- `src/gatehouse.c` is the standalone cartridge entry point.
- `art/landscapes.py` defines the nine landscape panels and their ledges and pitfalls. Run `python3 art/build_art.py` with Pillow to generate PNGs and banked C asset data.
- `art/character-sprites.png` shows Norgal's poses, monsters, and Agatha's portrait.
- `art/landscape-panels.png` shows the nine backgrounds.
- `art/gameplay-preview.png` contains frames captured from the expanded preview ROM in PyBoy.

Build from this folder with GBDK on the shell path:

```sh
./build-rom.sh
```
