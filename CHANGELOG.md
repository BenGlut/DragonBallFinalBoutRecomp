# Changelog

Newest first. Versions follow `0.MINOR.PATCH`: MINOR for something new for the player, PATCH for corrections only.

## 0.3.6 (2026-12-29)

### Changed

- Engine updated to the newer common engine of our ports. For HD textures: a picture drawn over after it was sent is no longer shown in
  HD, and with a texture filter on, empty parts of a picture no longer weigh on its edges.

## 0.3.5 (2026-12-29)

### Changed

- A disc of another pressing with the same game program is accepted by the setup window (not tried: we have one pressing).
- Dithering is off by default: at 4x the console's dot pattern showed on skies. A choice you made in the video settings is kept.
- Engine updated.

### Known issues

- The two short sound gaps while the first fight loads are still there (MacBook M1: 9 of 9 runs, with 0.3.4, with 0.3.5 and with a smaller
  graphics memory for HD). They come with the HD textures: 0 gaps in 4 of 4 runs without them; 60 pictures on or off changes nothing.
- With HD textures the game takes up to 3.2 GB of memory: the graphics card keeps each HD picture it has shown, uncompressed, up to 2048 MB.
  A smaller limit is not safe: with 512 MB one stage runs at 16 steps a second instead of 50; 1024 MB saves only 0.3 to 0.4 GB.

## 0.3.4 (2026-12-28)

### Changed

- HD textures: the sky of the title screen and the drawing behind the Options screen get both passes, as does an older copy of that
  drawing on the disc, met on no screen visited. The pack tool took all three for special effects and gave them the first pass only.
  The launcher makes the pack again, once.
- An update compiles everything again (about as long as the first setup), so that nothing of the older version stays in the game.
- Engine updated. With HD textures on, it no longer goes through every texture it tracks for each thing it draws. On this game that
  is not visible: with 60 pictures on, the main thread took 35-36 % of a core before and 36 % after (Mac M4).

## 0.3.3 (2026-12-28)

### Fixed

- HD textures: the names of the fighters and the word "Meteor" have a smooth edge on their dark box. A mesh of single dots seen on
  see-through parts of 0.3.2 is gone.
- With a texture filter on, a dark line ran round hills, trees and other cut-out pictures. It is gone.
- **Play** starts the game right after the HD pack is made, without opening the launcher again.
- On a Mac whose Python has no certificates, the setup left out a tool that compiles parts of the game met while playing.

### Changed

- An older HD pack is made again, once, with a progress bar. **Cancel**, then **PLAY** starts the game at once with the old pack.
- A new version unzipped over the old folder asks to update. Before, the old game started without a word.
- The game is built without the engine's diagnostic recorders.
- Recording of replays is off. Files that an earlier version left in `saves/replays` may be deleted.

### Known issues

- With 60 pictures, smoke, trails and lightning still move 25 times a second.
- Two short sound gaps while the first fight loads: in 12 of 12 runs on a MacBook M1, 0.3.2 too, with the texture filter off or on. The
  longest wait between two steps there is 0.2 to 0.5 s.
- An older version installed on 27 December 2026 or later, or a folder moved or renamed after its setup, is not updated in place:
  unzip the new version into a new folder (see the README).

## 0.3.2 (2026-12-27)

### Fixed

- HD textures: hills, rocks and energy effects have a smooth edge. In 0.3.1 and before, the edge kept one step for each dot of the original
  while the inside was HD.

### Changed

- An older HD pack is made again, once, with a progress bar. **Cancel**, then **PLAY** starts the game at once with the old pack; the new one
  is made at the next start. The old pack is only replaced when the new one is complete.

### Checked

- In the macOS kit: an HD pack of 0.3.1 taken over, also after a Cancel and after a stop halfway. 60 pictures a second with HD textures, and
  as much memory as 0.3.1.

### Known issues

- With 60 pictures, smoke, trails and lightning still move 25 times a second.
- HD textures: the dark edge of the names and of the word "Meteor" keeps its steps. It lies between an opaque and a see-through part, which
  the engine reads from the original dot.

## 0.3.1 (2026-12-26)

### Changed

- With **60 pictures a second (fights)**, the energy effects move in every picture too: balls and the other effects made of a 3D model.
  They moved 25 times a second in 0.3.0. The fight itself is the same, step by step.

### Checked

- HD textures counted in the running game: nothing is missing on the screens reached. See `docs/hd-coverage.json`.
- A save state of 0.3.0 (main menu) and a Build-up save on the memory card load in 0.3.1.

### Known issues

- With 60 pictures, smoke, trails and lightning still move 25 times a second.

## 0.3.0 (2026-12-26)

### Added

- **60 pictures a second (fights)** in the launcher's **Mods** page, off by default. The original draws 25. The camera, the fighters and
  the background are drawn in between two steps of the game; the steps, the hits and the timing stay the original's. It needs OpenGL
  and 4:3; when a picture cannot be placed, the fight shows 50.

### Changed

- The engine is now the one shared with the author's other games, on psxrecomp of 25 December 2026.

### Fixed

- HD textures: fine lines formed a grid in the sky and showed the squares of the backgrounds, in 0.2.0 too. Each background is now
  enlarged as one picture. Four backgrounds also had parts without pass 2. A pack made with an older version gets the new backgrounds
  at the next start; the rest of the pack stays. The pack now takes about 680 MB.

### Known issues

- With 60 pictures, energy effects still move 25 times a second, and the picture comes about 10 ms later than without the option.
- Throws were not checked at 60 pictures.
- A save state made with HD textures off, or with another HD pack, shows the original pictures until the next fight.
- Save states of earlier versions no longer load. Save on the memory card before you update.

## 0.2.0 (2026-12-25)

### Added

- HD textures with one switch: turn on **HD Textures (from your disc)** in the launcher's **Mods** page, and the pack is made with a
  progress bar and a Cancel button. Taken from Micro Machines V3 0.11.1. Tried with a real disc on macOS only.
- The pack has its own folder, `mods/texture-packs/SLES-03735-dualpass`, and is loaded from there whatever folder is chosen in
  **HD Texture Packs**. A pack made with 0.1.0 is checked and moved there; one that the player changed is not touched.
- Every drawing that comes back from the AI pass is compared with the one it was made from. Some graphics cards return noise or
  stripes without an error: such a drawing keeps pass 1, and above 5 % the whole pack does. Reported by Gregware-p.

### Changed

- TwinPass HD is now called DualPass HD. It is the same method.

### Fixed

- HD textures: no more dark dots round smoke and shadows. The rounded outline no longer grows beside a see-through colour. Found in
  Micro Machines V3. A pack made with 0.1.0 is corrected in place.
- HD texture tool: its launcher mode no longer hangs on Windows. Found and fixed by Gregware-p in Micro Machines V3
  (BenGlut/MicroMachinesV3Recomp#3). The command of version 0.1.0 was not affected.

### Known issues

- A new kit keeps the memory cards in `saves`, or in `build-release/saves` when a setting was changed in the setup window.
- Windows and Linux were built and checked automatically, not played.

## 0.1.0 (2026-12-25)

### Added

- The game as a kit for macOS (Apple Silicon), Windows x64 and Linux x64: it is built on the player's computer from their own disc.
- Higher internal resolution with OpenGL, and the free OpenBIOS.
- TwinPass HD (called DualPass HD since 0.2.0): `tools/assets/dbfb_hdpack.py` makes HD textures from the player's disc.

### Known issues

- Windows and Linux were built and checked automatically, not played.
- With HD textures, the original pictures can show for a moment at the start of a fight: about 45 of the 996 pictures are ready in advance.
- A whole tournament, the ending, the hidden characters and long sessions are not tested.
