# PS3-Survival

A first-person 3D wilderness survival project for PlayStation 3 (HEN/homebrew), built with PSL1GHT and Tiny3D.

## Design rules

- First-person camera only.
- No HUD, status bars, numeric counters, inventory screen, or floating prompts.
- Items are represented as world objects and, later, physically carried in the hands or a sewn hide backpack.
- Hunger is communicated through stomach audio and player reactions, not a meter.
- Poor health is communicated through subtle red peripheral vision, breathing, and movement changes, not a health bar.
- The world itself is the interface.

## Current milestone

A real hardware-rendered 3D forest scene with first-person movement and look controls. This is not a 2D mock-up.

### Controls

- Left stick: walk
- Right stick: look around
- START: exit

## Build

GitHub Actions downloads a pinned PS3DEV toolchain, builds Tiny3D from its upstream PSL1GHT-compatible source, then builds the game ELF/SELF/PKG.

A successful CI build does not prove the game has been tested on physical PS3 hardware; that must be confirmed on the console.

## Planned milestones

1. First-person 3D forest and controller input.
2. Natural audio cues for hunger, fatigue, and injury.
3. World-space item pickup/drop and hand-held objects.
4. Hide-working and sewing progression for a physical backpack; no inventory menu.
5. Survival simulation, weather, wildlife ambience, and save/load.

## Dependencies

- PSL1GHT: https://github.com/ps3dev/PSL1GHT
- Tiny3D: https://github.com/wargio/tiny3D (built in CI, not vendored here)
