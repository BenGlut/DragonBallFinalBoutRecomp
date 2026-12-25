# Roadmap

## Works (checked 2026-12-25, macOS arm64, OpenGL, quick build)

- Boot with OpenBIOS, legal warning, intro movie, title screen and main menu.
- Battle > VS COM: character select, one full fight (Goku beats Frieza), then the VS screen of the next opponent.
- Walking, jumping, punches, kicks and energy attacks; about 50 frames/s, no audio underrun.
- Battle > VS MAN with two pads. The ten characters of the select screen were each seen in a fight.
- Tournament: eight entrants, bracket, start of the first fight.
- Build-up: new character, one full fight, memory-card save, load after a restart.
- Options: the screen opens and the gauge setting can be entered.
- The demonstration fight after the opening movie, and fights with the computer on both sides (see NOTES.md).
- HD textures made from the player's disc (`tools/assets/dbfb_hdpack.py`), 50 frames/s; the kits have the engine fixes it needs,
  the framework pinned on `main` does not yet (see NOTES.md).
- Release 0.1.0: setup kits for macOS, Windows and Linux without game data. The macOS kit was installed through its setup window
  (3 minutes), one full fight was played in it with HD textures at 49.7 frames/s; the Windows and Linux kits were built and checked
  by GitHub, the Windows one also starts there. Nobody has played on those two yet.
- Fresh recursive clone built with `--mode release`: starts and reaches the game (no fight played with it).

## Fails

- No fault seen in the game so far.
- psxrecomp master `fa5e969a` does not compile on macOS, so the framework is pinned one merge earlier (see NOTES.md).

## Not tested

- A whole tournament, the other three Build-up icons, Build up the Tournament, most options, the hidden characters.
- The end of the game and its credits, the second memory card, a real controller, long sessions.
- Playing on Windows and Linux; saving and loading in a kit (checked with a source build).

## Next steps

1. List the project in the psxrecomp README (needs the owner's go-ahead).
2. Return to psxrecomp master when it takes the recomp-image-core fix.
3. Widescreen: find the fight camera and check whether it uses the GTE; keep the health bars at the edges.
4. HD textures: measure psxrecomp #1180 (smaller pictures in memory, all ready before the fight). The one-click
   switch is ready on the branch `hd-button`, for the next kit.
5. Mods: a "watch" mode (computer against computer), faster loading.
6. A whole tournament and the ending, then a session of an hour.
