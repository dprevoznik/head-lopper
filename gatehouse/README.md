# Playing The Endless Pass

Press **Start**. Hold Left or Right to walk. Release the D-pad to stop or change direction to backtrack through the last few screens. The camera follows when you approach the side of the screen.

| Input | Action |
| --- | --- |
| A | Tap for a short hop. Hold for a full jump. |
| B | Swing forward. The axe needs a short windup and recovery. |
| Down in midair | Drop faster. Land on an unarmored beast to bounce. Hold A to extend the bounce. |
| Start during a run | Open the pause overlay. Start or A resumes. Select toggles music while paused. B ends the run and returns to the title screen. |
| B after a fall | Rematch the same opening terrain. |
| Start after a fall | Begin a fresh run. |

Exploring farther to the right earns one point per new tile. Revisiting ground earns no distance points. Jump over beasts to keep your distance, or catch one with the axe for 16 points. Tall armored enemies are worth 24.

You get three hit points per run. Enemy contact takes one point, followed by a brief window of immunity. Falling into a pit ends the run immediately. Save RAM stores the last run seed, best completed score, and farthest completed distance.

## Regional enemies and your rival banner

In the woods, a tusked boar paws the ground and flashes before rushing toward the spot where it saw you. Jump, swing early, or stomp it. On the coast, a crab crouches before its high hop. Slip underneath at the peak or hit it as it lands. Tower sentries face you, brace, and thrust. Get behind the shield or strike during recovery.

The gold pennant marks the farthest distance you reached on any completed run. Passing it plays a chime. Distance and points are saved separately.

## Scoring a run

Press Down on the pause or end-of-run overlay to see distance, health, hunt progress and chain. Press Down again to return to the score. Distance is measured in tiles. Every three kills earn 30 bonus points. Kills also build a chain. The second reward earns four extra points, the third earns eight, and the fourth and subsequent rewards earn twelve. The chain expires after exploring 42 new tiles without another reward. Stopping to aim a jump or moving back to a shelf costs no chain distance.

Viaducts can have a high central landing, a low crossing with a longer opening gap, or an extended high deck. Each new run rolls a route. Rematch reuses the run seed. Scoring faster can bring tougher encounters into the route sooner.

## How the pass is built

The ground climbs and descends across five elevations. You can walk both ways on slopes, climb onto stepped decks, or follow the lower road underneath. Ravines interrupt the road at different heights. The camera follows high jumps. The generator levels the approach to each gap so you can judge the landing. The opening is safe. The opening hills, spacing and first obstacles vary with the run seed. The cartridge saves the last seed so a new run can vary even after a power cycle. Jump to the low span, climb to the high span, then descend. Another crossing appears after two to four ordinary obstacles. Each crossing ends with twelve solid tiles. Jump input is buffered for six simulation steps and there is a short grace period after stepping off an edge.

A new run can open in woods, on the coast, or at the tower. Each region lasts until you reach the top of a climb. The next summit always leads to a different landscape, with a preference for the one you visited less recently. Woods favor rolling hills and long upper decks, coasts favor lower shelves and longer flats, and towers favor high ground and raised crossings. Clouds and birds drift at a slower speed than the road. As difficulty rises, gaps widen from two tiles to at most four, obstacles come closer together, and armored enemies join the mix.


## Climbing the pass

Some stretches of solid road end at a climb. Watch for the first ledges against the
skyline. The coast climbs a sandstone sea cliff, the woods climb a root-covered
ravine, and the tower climbs broken masonry. Hold A for the height to reach the
next ledge and use Left or Right to line up the landing. The camera follows you
up and new height earns distance and road points. Fall below your ledge and the
run ends at any health. The next skyline comes into view above the last ledges. Land on the summit to enter the new region, then keep right along its road.
On a rematch, the gold pennant can mark your previous best height.

The new region’s musical phrase begins at the summit. A hoof scrape, folded claws or a braced
pike signals the next enemy attack. The axe flashes on a hit and recoils with a
clang on a block. Health appears briefly at the bottom right after damage.

## Edit and build

The shared [runtime](../plugins/gatehouse/engine/src/gatehouse_runtime.h) contains the generator, movement, combat, scoring and HUD. The [landscape generator](art/landscapes.py) draws the twelve backgrounds. From this folder, run `python3 art/build_art.py` to regenerate the gameplay graphics with Pillow. Run `python3 art/title_forest.py` for the forest title art. The title generator also uses the DejaVu Serif Condensed Bold and DejaVu Sans Mono Bold fonts.

Build with GBDK on your shell path using `./build-rom.sh`. Open `build/Head-Lopper-Gatehouse.gbc` in a Game Boy Color emulator or flash it to a compatible rewritable cartridge.

### Crimson Tower

Tower visits can reveal the outer spires, vaulted galleries or bell towers. Every 250 points unlocks more pressure after the current encounter. At 250, guarded shelves offer an upper bypass. From 750 onward a guard can wait beyond a bridge landing. Patrols grow more frequent up to 3,000 points, including on runs that start at the tower.
