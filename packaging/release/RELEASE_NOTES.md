For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN), and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.6

- Newer engine. HD textures: a picture that the game draws over is no longer shown in HD, and with a texture filter on, empty parts no longer weigh on edges.

## If you have an older version

Copy your memory cards (`card1.mcd`, `card2.mcd`, in `saves` or `build-release/saves`).

**From 0.3.3, 0.3.4 or 0.3.5:** unzip 0.3.6 over the old folder, open `Dragon_Ball_Final_Bout` and click **Generate & rebuild…**. Saves, settings, mods and your HD pack stay.

**From 0.3.2 or older, or if you moved or renamed the folder:** unzip into a new folder, set up again and copy your memory cards.

## What was tested, and where

On a Mac mini M6, 4x, HD textures:

- Set up from the zip, and a 0.3.5 folder updated: settings, memory card, save state and HD pack kept.
- Fights on all 11 stages at the game's full speed (PAL), with no sound gap.
- No blinking from the HD textures in one fight.
- The video options work; the software renderer runs at full speed.
- One 20-minute session on 7 stages, with at least 14 minutes of real fighting: full speed, no sound gap.

Updates from 0.3.3 and 0.3.4: not tried with this version.

**Windows and Linux:** built and checked, this version not played.

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: OpenGL and 4:3 only. Smoke, trails and lightning move 25 times a second.
- HD textures: OpenGL, internal resolution 4x or more, 680 MB of disk, up to 3.6 GB of memory.
- With HD textures, two short sound gaps when the first fight loads (MacBook M1, 0.3.4 and 0.3.5; not measured with this version).
- Not tested: a whole tournament, the ending, the hidden characters.

Unofficial fan project. Do not share the HD pack or the built game.
