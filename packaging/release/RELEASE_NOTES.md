For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN), and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.5

- Skies are smooth: the console's dot pattern (dithering) is now off by default.
- Engine updated.
- A disc of another pressing with the same game program is accepted by the setup window. **Not tried:** we have one pressing.

## If you have an older version

Copy your memory cards (`card1.mcd`, `card2.mcd`, in `saves` or `build-release/saves`).

**From 0.3.3 or 0.3.4:** unzip 0.3.5 over the old folder, open `Dragon_Ball_Final_Bout` and click **Generate & rebuild…**. Saves, settings, mods and your HD pack stay.

**From 0.3.2 or older, or if you moved or renamed the folder:** unzip into a new folder, set up again and copy your memory cards.

## What was tested, and where

On our Macs, 4x, HD textures:

- **Mac mini M6:** set up from the zip; a 0.3.4 folder updated (settings, memory card, save state and HD pack kept); then 20 minutes of fights in one session on 7 of the 11 stages, at the game's full speed (PAL), with no sound gap.
- **MacBook M1:** the first fight, loaded at real speed.

The update from 0.3.3 was tried with 0.3.4, not with this version. The Windows kit starts. 0.3.4 was built on a Windows 11 PC and reached a fight there; this version was not tried there.

| | macOS | Windows | Linux |
|---|---|---|---|
| Set up, HD pack made, played | Yes | **No** | **No** |
| 0.3.4 updated | Yes | **No** | **No** |

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: OpenGL and 4:3 only. Smoke, trails and lightning move 25 times a second.
- HD textures: OpenGL, internal resolution 4x or more, 680 MB of disk, up to 3.2 GB of memory.
- With HD textures, two short sound gaps when the first fight loads (MacBook M1, 9 of 9 runs). None in 4 runs without HD textures.
- Not tested: a whole tournament, the ending, the hidden characters.

Unofficial fan project. Do not share the HD pack or the built game.
