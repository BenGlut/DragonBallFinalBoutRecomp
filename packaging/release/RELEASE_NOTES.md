For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN) on the first start, and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.0

- **60 pictures a second in fights.** Turn on **60 pictures a second (fights)** in the **Mods** page. The original draws 25. The camera, the fighters and the background move in between; the fight itself keeps its speed, its hits and its timing. It is **off** by default.

- **HD textures: no more grid in the sky.** A pack you already made gets its new backgrounds at the next start.

## If you have an older version

Unzip 0.3.0 in a new folder, build again, start the game once, quit, then copy from the old folder:

- `card1.mcd` and `card2.mcd`, over the new ones. They are in `saves`, or in `build-release/saves` if you changed settings in the setup window.
- `build-release/mods/texture-packs`, your HD pack, to the same place.

**Save states of earlier versions no longer load. Save on the memory card before you update**. A memory card used with 0.2.0 loads.

## What was tested, and where

| | macOS | Windows | Linux |
|---|---|---|---|
| Kit built, contents checked | Yes | Yes | Yes |
| 60 pictures in a fight | Yes | **No** | **No** |
| 60 pictures with HD textures | Yes | **No** | **No** |

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: needs OpenGL and 4:3; otherwise the fight shows 50. Energy effects still move 25 times a second. The picture comes about 10 ms later than without the option.
- Throws were not checked at 60.
- HD textures need OpenGL, an internal resolution of 4x or more, and about 680 MB. A save state made with HD textures off, or with another HD pack, shows original pictures until the next fight.
- Not tested: a whole tournament, the ending, the hidden characters, long sessions.

Unofficial fan project. Keep the HD pack and the built game for yourself.
