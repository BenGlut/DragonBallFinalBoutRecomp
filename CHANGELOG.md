# Changelog

Newest first. Versions follow `0.MINOR.PATCH`: MINOR for something new for the player, PATCH for corrections only.

## Unreleased

### Fixed

- HD texture tool: its launcher mode, which nothing uses yet, no longer hangs on Windows. Found and fixed by Gregware-p in
  Micro Machines V3 (BenGlut/MicroMachinesV3Recomp#3). The command that players run was not affected.

## 0.1.0 - 2026-12-25

### Added

- The game as a kit for macOS (Apple Silicon), Windows x64 and Linux x64: it is built on the player's computer from their own disc.
- Higher internal resolution with OpenGL, and the free OpenBIOS.
- TwinPass HD: `tools/assets/dbfb_hdpack.py` makes HD textures from the player's disc.

### Known issues

- Windows and Linux were built and checked automatically, not played.
- With HD textures, the original pictures can show for a moment at the start of a fight: about 45 of the 996 pictures are ready in advance.
- A whole tournament, the ending, the hidden characters and long sessions are not tested.
