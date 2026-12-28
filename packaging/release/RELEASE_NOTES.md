For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN), and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.3

- **An HD pack you already have is made again, once: about 9 minutes on an M1, with 1 GB free.** To play at once, press **Cancel**, then **PLAY**.
- **HD textures:** smooth edges on the fighters' names and the word "Meteor"; no more mesh of dots on see-through parts.
- **With a texture filter on**, no more dark line round hills and trees.
- **Play** starts the game right after the HD pack is made.

## If you have an older version

Copy your memory cards (`card1.mcd`, `card2.mcd`, in `saves` or `build-release/saves`). Unzip 0.3.3 over the old folder, open `Dragon_Ball_Final_Bout` and click **Generate & rebuild…**. Saves, settings and mods stay.

**If you installed the older version on 27 December 2026 or later, unzip into a new folder instead**, set up again and copy your memory cards. The same if you moved or renamed it.

Files in `saves/replays` may be deleted: replays are now off.

## What was tested, and where

On our Macs. M1, 4x, HD textures, 60 pictures: 15 seconds of fight on each of the 11 stages at full speed, no sound gap. The Windows kit starts.

| | macOS | Windows | Linux |
|---|---|---|---|
| Set up, HD pack made, played | Yes | **No** | **No** |
| 0.3.2 updated | Yes | **No** | **No** |
| 60 pictures, HD | Yes | **No** | **No** |

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: OpenGL and 4:3 only. Smoke, trails and lightning still move 25 times a second.
- HD textures: OpenGL, internal resolution 4x or more, 680 MB of disk.
- A short sound gap or two when the first fight loads, as in 0.3.2.
- Not tested: a whole tournament, the ending, the hidden characters, long sessions.

Unofficial fan project. Do not share the HD pack or the built game.
