For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN) on the first start, and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.2

- **HD textures have smooth edges.** Hills, rocks, trees, names and energy effects kept a stair-stepped edge, one step for each dot of the original.
- **Your HD pack is made again, once: TO CHECK minutes on an Apple Silicon Mac, with TO CHECK MB of free space.** To play at once with the pack you have, press **Cancel**, then **PLAY**: the new one is made at the next start. The old pack stays until the new one is complete.

## If you have an older version

Unzip 0.3.2 in a new folder, build again, start the game once, quit, then copy from the old folder:

- `card1.mcd` and `card2.mcd`, over the new ones. They are in `saves`, or in `build-release/saves` if you changed settings in the setup window.
- `build-release/mods/texture-packs`, your HD pack, to the same place.

**Save states** of 0.3.1 and 0.3.0 load too. Those of 0.2.0 and older do not: save on the memory card before you update.

## What was tested, and where

| | macOS | Windows | Linux |
|---|---|---|---|
| Kit built, contents checked | Yes | Yes | Yes |
| HD pack of 0.3.1 made again | TO CHECK | **No** | **No** |
| 60 pictures in a fight | Yes | **No** | **No** |
| 60 pictures with HD textures | Yes, TO CHECK a second | **No** | **No** |

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: needs OpenGL and 4:3; otherwise the fight shows 50. Smoke, trails and lightning still move 25 times a second. The picture comes about 10 ms later than without the option.
- HD textures need OpenGL, an internal resolution of 4x or more, and about 680 MB. A save state made with HD textures off, or with another HD pack, shows original pictures until the next fight; so does one made with the pack of 0.3.1.
- Not tested: a whole tournament, the ending, the hidden characters, long sessions.

Unofficial fan project. Keep the HD pack and the built game for yourself.
