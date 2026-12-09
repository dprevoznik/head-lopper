# Playing The Endless Pass

Press **Start**. Hold Left or Right to walk. Release the D-pad to stop or change direction to backtrack through the last few screens. The camera follows when you approach the side of the screen.

| Input | Action |
| --- | --- |
| A | Tap for a short hop. Hold for a full jump. |
| B | Swing forward. The axe needs a short windup and recovery. |
| Down in midair | Drop faster. Land on an unarmored beast to bounce. Hold A to extend the bounce. |
| B after a fall | Rematch the same terrain and starting objective. |
| Start after a fall | Begin a fresh run. |

Exploring farther to the right earns one point per new tile. Revisiting ground earns no distance points. Jump over beasts to keep your distance, or catch one with the axe for 16 points. Tall armored enemies are worth 24. Jump onto a raised shelf to collect its blue ember for 12. You can pass underneath.

A missed jump or enemy contact ends the run. The standalone cartridge saves your best completed score if the cartridge or emulator supports save memory.

## Regional enemies and your rival banner

In the woods, a tusked boar paws the ground and flashes before rushing toward the spot where it saw you. Jump, swing early, or stomp it. On the coast, a crab crouches before its high hop. Slip underneath at the peak or hit it as it lands. Tower sentries face you, brace, and thrust. Get behind the shield or strike during recovery.

The gold pennant marks the farthest horizontal position you reached on any completed run. Passing it plays a chime. Distance and points are saved separately, so collecting more embers never moves the pennant by itself.

## Scoring a run

The lower HUD shows your current objective. Hunt three enemies or collect three embers to earn 30 bonus points. Completing it switches to the other objective. Kills and embers also build a chain. The second reward earns four extra points, the third earns eight, and the fourth and subsequent rewards earn twelve. The chain expires after exploring 42 new tiles without another reward. Stopping to aim a jump or moving back to a shelf costs no chain distance.

Viaducts can have a high central landing, a low crossing with a longer opening gap, or an extended high deck. Their central embers give you a reason to land precisely. Each new run rolls a route and an opening objective. Rematch repeats both, even when a different scoring strategy changes when the scenery unlocks.

## How the pass is built

The ground climbs and descends across five elevations. You can walk both ways on slopes, climb onto stepped decks for embers, or follow the lower road underneath. Ravines interrupt the road at different heights. The camera follows high jumps. The generator levels the approach to each gap so you can judge the landing. The opening is safe. The first broken viaduct introduces a three-platform crossing over a ravine. Jump to the low span, climb to the high span, then descend. Another crossing appears after two to four ordinary obstacles. Each crossing ends with twelve solid tiles. Jump input is buffered for six simulation steps and there is a short grace period after stepping off an edge.

The run starts in the woods and reaches the coast at 50 points. The coast leads into the tower at 150 points. Inside the tower, scenery changes every 96 new tiles. As difficulty rises, gaps widen from two tiles to at most four, obstacles come closer together, and armored enemies join the mix.

## Edit and build

The shared [runtime](../plugins/gatehouse/engine/src/gatehouse_runtime.h) contains the generator, movement, combat, scoring and HUD. The [landscape generator](art/landscapes.py) draws the twelve backgrounds. Run `python3 art/build_art.py` from this folder to regenerate the graphics with Pillow.

Build with GBDK on your shell path using `./build-rom.sh`. Open `build/Head-Lopper-Gatehouse.gbc` in a Game Boy Color emulator or flash it to a compatible rewritable cartridge.

### Crimson Tower

Reach 150 points in a single run to enter the Crimson Tower. Distance, ember pickups and axe kills all count. The first tower view shows the outer spires. Later visits pass through vaulted galleries and bell towers, before returning to the outer spires. Tower crossings come closer together and can have wider gaps. Starting a fresh run resets the unlock.
