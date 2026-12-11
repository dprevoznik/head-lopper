# Head Lopper — The Endless Pass

An endless, single-life platformer for Game Boy Color and ModRetro Chromatic. Press **Start** at the forest overlook to send Norgal into the pass. Each run opens in the Woods, on the Coast, or at the Crimson Tower.

![The forest title screen with the distant castle and fog around Press Start](gatehouse/art/title-screen.png)

**Follow the road, then climb.** Walk through hills and broken viaducts, jump gaps, and choose which enemies to fight. When footholds appear, the road turns upward. The Woods have a root-covered ravine, the Coast has a sandstone sea cliff, and the Tower has broken masonry. On the final jumps, the next skyline comes into view. Landing on the summit changes the region and its musical phrase, and the road continues sideways.

**A run starts with three hit points.** Enemy contact costs one. A pit or a fall below your last climb ledge ends the run at any health. New ground and new height earn points. Axe kills and downward stomps build a hunt bonus and a distance-limited chain. Your best score and farthest distance are separate records. A gold pennant marks your previous distance record on the route.

| Input | Action |
| --- | --- |
| Left / Right | Walk, backtrack, or line up a ledge. |
| A | Tap for a short hop, hold for a higher jump. |
| B | Swing the axe in the direction Norgal faces. |
| Down in the air | Descend faster. Stomp a beast, boar, or crab to bounce. |
| Start during a run | Pause. Start or A resumes, Select toggles music, and B returns to the title. |
| Down while paused or after death | Show or hide run statistics. |
| After death | B rematches the same seed. Start generates a fresh run. |

## Play or build

Download the [ready-to-play cartridge ROM](gatehouse/build/Head-Lopper-Gatehouse.gbc?raw=1) for a Game Boy Color emulator or compatible rewritable cartridge. Save RAM stores the last seed and your completed-run records. For regional enemies, scoring, and climb timing, see the [player guide](gatehouse/README.md).

Open the [GB Studio project](project.gbsproj), or build the standalone ROM from the repository root with GBDK’s `lcc` on your path.

```sh
./gatehouse/build-rom.sh
```

The build writes `gatehouse/build/Head-Lopper-Gatehouse.gbc`.
