# DinoTrials

An original Unreal Engine 5.9 C++ survival prototype. The test world is generated at runtime from engine basic shapes. Creature and item models are early procedural blockouts.

## Build and run

Install Unreal Engine 5.9 and Visual Studio with Game development with C++ and a Windows SDK. Open `DinoTrials.uproject` and build the module when prompted. Press Play in the editor, or launch UnrealEditor with the project path, `/Engine/Maps/Entry -game`.

For a command-line build, run the engine's `Build.bat DinoTrialsEditor Win64 Development -Project="<absolute path>/DinoTrials.uproject" -WaitMutex`.

## Controls

| Input | Action |
| --- | --- |
| WASD / mouse | Move / look |
| Shift / Space / Ctrl | Sprint / jump / hold to crouch |
| E | Gather, start fishing, or time a fishing attempt |
| C, Up/Down, Enter | Open crafting, select and craft. C closes the menu |
| B | Build the next shelter piece near the player |
| G | Place the selected crafted bed or tanner |
| Z | Sleep near a placed bed, or respawn after collapse |
| F / R | Eat / drink stored water |
| N | Advance the clock six hours for testing |
| P, 1/2/3 | Settings, video/audio/look sensitivity |
| H, T/L/K | Toggle hunter survey mode, select target/location/kit |

## Survival

Gather leaves, sticks, stone, edible plants and fresh water using E. Nodes replenish after 45 seconds. The resource rows are east of the starting point.

Energy declines throughout the day and faster during sprinting. Crafting, building, jumping and fishing also spend energy. Low energy slows movement. Craft and place a bed, then press Z nearby to sleep until dawn. Hunger, thirst and temperature can drain health. Press Z after collapse to respawn at the start with inventory retained.

The shelter is constructed one piece at a time. Press B on open ground to place a floor. Within 550 cm of an unfinished floor, B adds each of four walls and then the ceiling. The first wall includes a doorway. A completed shelter moderates temperature inside its footprint.

| Piece | Leaves | Sticks | Stone |
| --- | ---: | ---: | ---: |
| Floor | 8 | 6 | 4 |
| Each wall | 6 | 4 | 2 |
| Ceiling | 10 | 6 | 3 |

Each piece also costs 3 energy. A complete shelter costs 42 leaves, 28 sticks and 15 stone.

Crafting offers spear, sharpstone, bed, leaf poncho, tanner and hatchet as inventory items. The poncho provides passive cold protection while owned and requires a nearby placed tanner to craft. A spear in inventory unlocks the fishing timing challenge. The hatchet and sharpstone currently have inventory representations only.

Fishing uses a moving marker and a green timing zone. Aim at a fishing spot and press E, then press E or Space when the marker is inside the zone. Three successful timings catch a fish. A miss ends the attempt.

Wildlife awareness combines a forward sight cone, line of sight and movement noise. Crouching reduces sight and hearing ranges. Creatures are stationary blockouts and do not yet react with locomotion.

## World and lighting

The game mode generates a cave blockout, resources and creature models. Coelophysis and Plateosaurus represent the Late Triassic, while Stegosaurus represents the Late Jurassic. The labeled regions share a test space. H enters the survey prototype and L switches locations. Matching surveys earn credits and unlock kits.

The sun and moon move through a 20-minute day and a 28-day lunar cycle. Sky Atmosphere, a movable skylight, directional moonlight, a small artistic nighttime fill and automatic exposure support the day/night transition. The moon's apparent size and brightness are artistic settings. Weather currently changes haze and ambient temperature. The system does not simulate a physical water cycle.

## Verification

In the editor Automation window, run `DinoTrials.Climate.Cycles` and `DinoTrials.Survival.Recipes`. In Play, use N to inspect dusk and night. Gather resources, craft a bed and tanner, place shelter pieces, and test sleep and fishing. Observe the awareness indicator while walking and crouching near a creature.

## Future minigames

- Plant identification using fictional field-guide features.
- Fire tending with a temperature and airflow display.
- Reading tracks from spacing and freshness.
- Cooking by managing heat and timing.
- Cave navigation using landmarks and echoes.

These are design candidates and are not implemented.

## Production work

Replace the basic-shape models with original or licensed skeletal dinosaurs, animation, vegetation, terrain, cave meshes, clothing, furniture, tools, audio and UI art. Add authored maps, creature navigation and reactions, persistent saves, placement validation, richer weather and water simulation. The hunter mode remains a survey prototype.

## Source layout

- `DinoGame.h` and `DinoGame.cpp` contain the player, input and interactions.
- `DinoSurvival.cpp` contains recipes, needs, building, sleep and fishing.
- `DinoModels.cpp` contains procedural models, resource renewal and wildlife awareness.
- `DinoLighting.cpp` contains the sky and light cycle.
- `DinoWorld.cpp` contains the test area, climate and HUD.
- `DinoClimateTests.cpp` contains automation tests.
