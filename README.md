# DinoTrials

An original, source-only Unreal Engine 5.9 prehistoric survival prototype. The repository was empty when checked out. The test world is generated at runtime using engine basic shapes, so no binary map or marketplace assets are required.

## Build

1. Install Unreal Engine 5.9 and the Visual Studio C++ game development workload, including a Windows SDK.
2. Open `DinoTrials.uproject` and accept the prompt to build the C++ module. Alternatively generate Visual Studio project files from the project context menu and build the Development Editor target.
3. Open the project and press Play. The default map is the engine Entry map, with the test area spawned by `ADinoGameMode`.
4. For a command-line build, run the engine's `Build.bat DinoTrialsEditor Win64 Development -Project="<absolute path>/DinoTrials.uproject" -WaitMutex`.

No optional plugins are required. Engine 5.9 and the C++ toolchain were unavailable in the initial workspace, so compilation and in-engine play remain unverified.

## Controls

| Input | Action |
| --- | --- |
| WASD / mouse | Move / look |
| Shift / Space | Sprint / jump |
| E | Gather the object under the crosshair |
| C | Craft a gathering tool from 2 sticks and 1 stone |
| B | Place a shelter using 3 leaves and 2 sticks |
| F / R | Consume food / stored water |
| H | Switch survival and hunter survey modes |
| T / L / K | Cycle target / travel to the next location / cycle unlocked field kit in survey mode |
| P | Toggle settings, then 1 for video quality, 2 for audio volume, 3 for look sensitivity |

## Stage 1 — Foundation

The C++ runtime module owns the character, HUD, game mode and world objects. The game mode creates a flat test area, resource nodes, a blockout cave and period-labeled creature placeholders. The camera and movement use the engine character movement component and collision. The map is generated at runtime to keep the initial repository text-only.

Test by pressing Play, walking around the resource rows and entering the cave. Check movement, jumping, collision and crosshair focus.

## Stage 2 — Survival

Gather nodes by aiming and pressing E. Gather leaves, sticks and stone, craft a tool, then interact with a fishing spot for food. Edible plants and fresh water can also be collected. Place a shelter and enter it to stabilize the temperature target. Status values change over time and are shown in the HUD.

Test crafting with insufficient and sufficient resources, consume food and water, and sprint to check energy use. Resource nodes currently disappear after collection. There is no save system, death or respawn flow.

## Stage 3 — Hunter survey prototype

H switches to a prototype expedition survey. L moves between the Triassic floodplain and Jurassic ridge and selects a compatible target. T cycles the available Triassic targets. Aim at a matching creature and press E to record a survey for credits. K cycles field kits after reaching the credit thresholds. Higher-tier kits extend survey interaction range by 100 cm per tier.

Test target and location matching, credit awards and kit unlock thresholds. Creatures are stationary placeholders and are removed after a survey. Switching back to survival restores the previous position. This is an early survey loop. Weapon selection, hunting mechanics and trophy scoring are not implemented.

## Stage 4 — Environment and settings

The game mode updates the sun and fog once per second. A 20-minute day drives a repeating 28-day seasonal temperature cycle and a simple wet-haze schedule. The moon counter is a phase index only. There is no physical water simulation. Settings expose engine scalability, application volume and look sensitivity. Audio and sensitivity are session-only.

Test P and the number keys, then observe changes in quality and the settings display. Environment values can be tested by temporarily shortening the day duration in `DinoWorld.cpp`.

## Structure

- `Source/DinoTrials/DinoGame.h` declares the runtime actors and shared state.
- `DinoGame.cpp` implements player controls, interaction and inventory.
- `DinoWorld.cpp` builds the test area, updates climate and draws the HUD.
- `Config/` contains startup map, game mode and input mappings.
- `DinoTrials.uproject` and the target and module files define the build.

## Next stages

1. Compile and play-test in 5.9. Address any platform or engine API differences. Add Unreal automation tests for resource transactions, status bounds and progression.
2. Extract inventory, recipes, needs and expedition state into independent components or data assets. Add save/load, renewable resources, failure and recovery, and placement validation.
3. Replace stationary creature shapes with skeletal actors, animation blueprints, perception and navigation. Separate maps by geological period and design a full expedition selection interface and rewards.
4. Add authored terrain, caves and water using Landscape, Water and appropriate navigation. Extend climate with bounded weather events, hydrology and seasonal vegetation. Profile before increasing population.
5. Build UMG menus and persistent settings, add audio, accessibility, localization and packaged-build tests.

## Production assets

Replace basic shapes with original or properly licensed dinosaur skeletal meshes, locomotion and interaction animations, prehistoric vegetation, terrain materials, cave meshes, survivor models, tool and shelter meshes, UI art, ambience and creature audio. Create period-specific environment references and validate species assignments. Coelophysis and Plateosaurus represent the Late Triassic, while Stegosaurus represents the Late Jurassic. The prototype places labeled regions in a shared test space for convenience. No third-party assets are bundled.

## Automation

In the editor Automation window, run DinoTrials.Climate.Cycles. The test covers day wrapping, wet-day scheduling and seasonal repetition. It has not been run in this workspace.
