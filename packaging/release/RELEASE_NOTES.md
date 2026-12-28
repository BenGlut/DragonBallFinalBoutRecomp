For macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** Choose your own European disc (SLES-03735, CUE/BIN) on the first start, and the kit builds the game. [**How to install and play**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.3.3

- **An HD pack you already have is made again, once: about 9 minutes on an M1, with 1 GB free.** To play at once, press **Cancel**, then **PLAY**.
- **HD textures:** smooth edges on the fighters' names and the word "Meteor"; no more mesh of dots on see-through parts.
- **With a texture filter on**, no more dark line round hills and trees.
- **Play** starts the game right after the HD pack is made.
- A new version can be unzipped over the old folder, see below.

## If you have an older version

Keep a copy of your memory cards, `card1.mcd` and `card2.mcd` (in `saves` or `build-release/saves`). Unzip 0.3.3 over the old folder, open `Dragon_Ball_Final_Bout` and click **Generate & rebuild…**. Saves, settings and mods stay.

**If you installed the older version on 27 December 2026 or later, unzip into a new folder instead**, set up again and copy your memory cards. The same if you moved or renamed the old folder.

Recording of replays is now off: files in `saves/replays` may be deleted.

## What was tested, and where

On our own Macs (M1, M4 and M6), with the macOS kit below. On the M1, at 4x with HD textures and 60 pictures: a fight on each of the 11 stages, full speed, no gap in the sound. Nobody has played on Windows or Linux yet; the Windows kit starts.

| | macOS | Windows | Linux |
|---|---|---|---|
| Kit built, contents checked | Yes | Yes | Yes |
| Set up from the disc, HD pack made, played | Yes | **No** | **No** |
| 0.3.2 updated in its folder | Yes | **No** | **No** |
| 60 pictures with HD textures | Yes | **No** | **No** |

Tell us how it runs in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- 60 pictures: needs OpenGL and 4:3; otherwise the fight shows 50. Smoke, trails and lightning still move 25 times a second.
- HD textures need OpenGL, an internal resolution of 4x or more, and about 680 MB of disk.
- Not tested: a whole tournament, the ending, the hidden characters, long sessions.

Unofficial fan project. Keep the HD pack and the built game for yourself.
