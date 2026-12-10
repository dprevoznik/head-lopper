# Playing The Endless Pass

Press **Start**. Hold Left or Right to walk. Release the D-pad to stop or change direction to backtrack through the last few screens. The camera follows when you approach the side of the screen.

| Input | Action |
| --- | --- |
| A | Tap for a short hop. Hold for a full jump. |
| B | Swing forward. The axe needs a short windup and recovery. |
| Down in midair | Drop faster. Land on an unarmored beast to bounce. Hold A to extend the bounce. |
| Start during a run | Open the pause overlay or resume. Select toggles music while paused. B ends the run and returns to the title screen. |
| B after a fall | Rematch the same terrain and starting objective. |
| Start after a fall | Begin a fresh run. |

Exploring farther to the right earns one point per new tile. Revisiting ground earns no distance points. Jump over beasts to keep your distance, or catch one with the axe for 16 points. Tall armored enemies are worth 24. Jump onto a raised shelf to collect its blue ember for 12. You can pass underneath.

You get three hit points per run. Enemy contact takes one point, followed by a brief window of immunity. Falling into a pit ends the run immediately. The standalone cartridge saves your best completed score if the cartridge or emulator supports save memory.

## Regional enemies and your rival banner

In the woods, a tusked boar paws the ground and flashes before rushing toward the spot where it saw you. Jump, swing early, or stomp it. On the coast, a crab crouches before its high hop. Slip underneath at the peak or hit it as it lands. Tower sentries face you, brace, and thrust. Get behind the shield or strike during recovery.

The gold pennant marks the farthest horizontal position you reached on any completed run. Passing it plays a chime. Distance and points are saved separately, so collecting more embers never moves the pennant by itself.

## Scoring a run

Press Down on the pause or end-of-run overlay to see distance, health, objective progress and chain. Press Down again to return to the score. Distance is measured in tiles. Hunt three enemies or collect three embers to earn 30 bonus points. Completing it switches to the other objective. Kills and embers also build a chain. The second reward earns four extra points, the third earns eight, and the fourth and subsequent rewards earn twelve. The chain expires after exploring 42 new tiles without another reward. Stopping to aim a jump or moving back to a shelf costs no chain distance.

Viaducts can have a high central landing, a low crossing with a longer opening gap, or an extended high deck. Their central embers give you a reason to land precisely. Each new run rolls a route and an opening objective. Rematch reuses the run seed and opening objective. Scoring faster can bring tougher encounters into the route sooner.

## How the pass is built

The ground climbs and descends across five elevations. You can walk both ways on slopes, climb onto stepped decks for embers, or follow the lower road underneath. Ravines interrupt the road at different heights. The camera follows high jumps. The generator levels the approach to each gap so you can judge the landing. The opening is safe. The opening hills, spacing and first obstacles vary with the run seed. The cartridge saves the last seed so a new run can vary even after a power cycle. Jump to the low span, climb to the high span, then descend. Another crossing appears after two to four ordinary obstacles. Each crossing ends with twelve solid tiles. Jump input is buffered for six simulation steps and there is a short grace period after stepping off an edge.

A new run can open in woods, on the coast, or at the tower. As you explore fresh ground, the generator rolls for a new region. A return trip is possible, but the next roll favors the landscape you have not just visited. Woods favor rolling hills and long upper decks, coasts favor lower shelves and longer flats, and towers favor high ground and raised crossings. Across a 24-tile approach the sky changes shade, the far scenery gives way first, and the soil, sand or masonry mixes underfoot. Returning along the route retraces the same crossing. Clouds and birds drift at a slower speed than the road. As difficulty rises, gaps widen from two tiles to at most four, obstacles come closer together, and armored enemies join the mix.

## Edit and build

The shared [runtime](../plugins/gatehouse/engine/src/gatehouse_runtime.h) contains the generator, movement, combat, scoring and HUD. The [landscape generator](art/landscapes.py) draws the twelve backgrounds. Run `python3 art/build_art.py` from this folder to regenerate the graphics with Pillow.

Build with GBDK on your shell path using `./build-rom.sh`. Open `build/Head-Lopper-Gatehouse.gbc` in a Game Boy Color emulator or flash it to a compatible rewritable cartridge.

### Crimson Tower

Tower visits can reveal the outer spires, vaulted galleries or bell towers. Every 250 points unlocks more pressure after the current encounter. At 250, guarded shelves offer an upper bypass. At 500, an ember can reward taking it. From 750 onward a guard can wait beyond a bridge landing. Patrols grow more frequent up to 3,000 points, including on runs that start at the tower.
