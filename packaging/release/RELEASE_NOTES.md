For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN) on the first start, and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.2.0

- **HD textures in one click.** Turn on **HD Textures (from your disc)** in the **Mods** page. The pack is made once, with a progress bar and a **Cancel** button.
- **Damaged drawings are left out.** If the graphics card returns noise or stripes, the drawing keeps the clean-up pass.
- **Your own packs are safe.** A pack that you changed, or that someone else made, is never touched.
- **No more dark dots** round smoke in HD.
- **New name: DualPass HD**, called TwinPass HD in 0.1.0.

The game itself plays as in 0.1.0.

## If you have 0.1.0

Unzip 0.2.0 in a new folder, build again, start the game once and quit. Then copy from the old folder:

- `card1.mcd` and `card2.mcd`, over the new ones. They are in `saves`, or in `build-release/saves` if you changed settings in the setup window; the new version makes its own in one of the two.
- `build-release/mods/texture-packs`, your HD pack, to the same place. The switch then corrects it.

## What was tested, and where

| | macOS | Windows | Linux |
|---|---|---|---|
| Kit built, contents checked | Yes | Yes | Yes |
| HD tool, made-up pictures | Yes | Yes | Yes |
| HD switch, real disc | Yes | **No** | **No** |
| A fight in HD | Yes | **No** | **No** |

Tell us how it runs there in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- HD textures need OpenGL, an internal resolution of 4x or more, and about 610 MB.
- The check for damaged drawings was tried with made-up damage only.
- A fight draws 25 new pictures per second, as on the PlayStation. The picture is 4:3.
- Not tested: a whole tournament, the ending, the hidden characters, long sessions.

Thanks to [Gregware-p](https://github.com/Gregware-p), who fixed the HD step on Windows and reported the damaged pictures in Micro Machines V3.

Unofficial fan project. Keep the HD pack and the built game for yourself.
