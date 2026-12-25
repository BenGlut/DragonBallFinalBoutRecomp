Dragon Ball - Final Bout Recompiled, for macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** On the first start, choose your own Dragon Ball - Final Bout European disc (SLES-03735, CUE/BIN). The kit translates the game from it and builds it on your computer. Later starts go straight to the game.

[**How to install and play, in four steps**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.2.0

- **HD textures in one click.** Turn on **HD Textures (from your disc)** in the launcher's **Mods** page. The pack is made from your disc, once, with a progress bar and a **Cancel** button. Every drawing that the graphics card returns is checked: a damaged one is not used. [More about it](https://github.com/BenGlut/DragonBallFinalBoutRecomp#hd-textures).

## If you have 0.1.0

Unzip 0.2.0 in a new folder and build the game again. Copy `build-release/saves` from the old folder to keep your memory cards, and `build-release/mods/texture-packs` to keep an HD pack that you already made: when you turn the new switch on, the pack is checked and moved to its new folder, `SLES-03735-twinpass`, in about a minute. A pack that you changed, or that someone else made, is not touched.

## What is tested

- **macOS (Apple Silicon)**: the switch made the 996 pictures in 6 minutes, with a real disc. A fight then ran at 50 pictures per second, with nearly every texture in HD.
- **Windows and Linux: built and checked automatically, not played.** The tool behind the switch passes its automatic tests there. Nobody has tried the switch itself with a real disc yet. Reports are welcome in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).
- Not tested yet: a whole tournament, the ending, the hidden characters and long sessions.

## What you need

- Your own European disc, as a CUE + BIN image. The Japanese and American versions are not supported.
- CMake, Ninja, a C/C++ compiler and Python 3.11 or newer (on macOS: `brew install cmake ninja python`; on Windows the setup offers to download them).
- For the second HD pass: a graphics card with Vulkan or Metal, and a download of about 50 MB, once.

The switch comes from Micro Machines V3 Recompiled. Thanks to [Gregware-p](https://github.com/Gregware-p), who found and fixed the fault that made it hang on Windows, then reported damaged pictures from a graphics card and a wrong pack folder. Both are corrected here.

This is an unofficial fan project. Keep the HD pack and the built game for yourself: they are made from your disc.
