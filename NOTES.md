# NOTES — Dragon Ball - Final Bout (Europe) recompilation

Working log for the psxrecomp port of **Dragon Ball - Final Bout (Europe)**, SLES-03735.
Facts here were read from the user's own disc; no disc bytes are committed.

## Disc

One raw image, 162,137,472 bytes = 68,936 sectors of 2,352, every sector MODE2 with a valid sync and address.
MD5 `89022642b1435d3e3193484449065a93`, SHA-1 `0f8f7c8ce61f2b92a278fd00ccdc2899df5014bf`, CRC32 `bd23df84`.
The dump came without a `.cue`; a one-track `MODE2/2352` sheet (INDEX 01 00:00:00) is right.

**No CD audio track is missing.** Three independent facts:
- the ISO volume (`DRAGON_BALL_FB`, created 2001-11-08) declares 68,936 sectors, the exact size of the image;
- the 24 positions in the EXE's file table (below) all point at ISO files of this one track;
- no `CdlPlay` was found among the immediate commands passed to the libcd calls (Setmode, Pause, ReadS, Setfilter, SeekL, GetTN...).

Music and voices are XA ADPCM inside the `.STR` files, plus SPU samples.

### File system (by LBA)

| LBA | Size | File | Content |
|---|---|---|---|
| 24-58 | 2,624 each | `CHARSEL/CS_N00..CS_N11.TIM` | 18 TIM pictures (character names, by their file name) |
| 61, 101 | 78 KB, 75 KB | `JOCHU/JOCHU.BIN`, `MODE/MODE.BIN` | Runs of TIM pictures |
| 139-534 | 31-82 KB | `OPENBG/*.TIM`, `OPENETC/*.TIM` | Title, options and warning pictures |
| 552-1019 | 8-443 KB | `MENU/STEP00,01,02,03,40,999.BIN` | **Code overlays** (below) |
| 1046 | 9,142,272 | `TITLE/BTCHARA.DAT` | 2,650 `Psdp` blocks, other data between them |
| 5510 | 4,241,408 | `TITLE/CHARSEL.BIN` | 72 `Psdp` blocks |
| 7581 | 831,488 | `TITLE/HAIKEI.DAT` | 41 `Psdp` blocks |
| 7987, 8408 | 862,208 / 661,504 | `TITLE/OPENBG.BIN`, `OPENETC.BIN` | 18 and 16 `Psdp` blocks |
| 8731 | 1,167,360 | `TITLE/TENKAWIN.BIN` | Not identified |
| 9301 | 325,632 | `TITLE/VABDATA.BIN` | Sound data (by name; no plain VAB or SEQ header) |
| 9460 | 190,464 | `SLES_037.35` | PS-X EXE |
| 9554, 10604 | 2.1 MB, 28.5 MB | `LOGO.STR`, `TITLE/OPENING.STR` | MDEC movies 320x240 with XA stereo |
| 24510 | 2,834,432 | `BATTLE/BTWINV.DAT` | Not identified |
| 25894-44934 | 10-13 MB each | `BATTLE/DEMOXA01..03.STR`, `FINISH.STR` | XA audio, 18 or more channels in most files |
| 49958 | 38,559,744 | `CASTROLL.STR` | XA audio, 4 stereo channels |

`Psdp` = magic, u32 unpacked size, packed data; decoded by STEP40 (`0x8004211C` tests the magic, `0x80042C44` opens one
of 4 streams).

## Executable and overlays

`SLES_037.35`: load 0x80010000, size 0x2E000, entry 0x80010B98, stack 0x801FFFF0 (PsyQ libraries of December 1996).
It stays resident; its BSS ends at 0x8003DE60. The first word of the EXE is the overlay address, **0x8003DEF0**.

| Step | File | Size | Callback |
|---|---|---|---|
| 0 | `STEP00.BIN` | 0x1F1C | 0x8003DF20 |
| 1 | `STEP01.BIN` | 0x37890 | 0x80053074 |
| 2 | `STEP02.BIN` | 0x1A2CC | 0x8004AB70 |
| 3 | `STEP03.BIN` | 0x28406 | 0x80056BB8 (memory cards; texts in English, plus unused-looking French ones) |
| 4 | `STEP40.BIN` | 0x6C0E4 | 0x80053774 (the largest) |
| 5 | `STEP999.BIN` | 0xCB60 | 0x8003E110 |

Main loop (0x80010EA4): step = u16 at gp+264 (0x80034F2C) >> 4; the 12-byte records at 0x8002BC98 hold {file position pointer,
sectors, function}. It loads the file at 0x8003DEF0, waits, then calls the function. Each overlay is plain MIPS code and data,
not compressed or relocated, starting with its own number (5 to 10) and a table of function pointers.

File table: 0x8002BD28, 4 bytes per file, BCD minute / second / frame, no names in the EXE.

For psxrecomp: `aot/overlays.json` (`fixed_address_files`, 6 images, `static_output`) compiles the overlays ahead of time and
checks the pointer and the six table entries; `overlay_region_floor = "0x3DEF0"`, since the overlays start 0x110 bytes before
the end of the boot EXE's last page (zero padding).

## Build and test (2026-12-25, macOS arm64)

- Framework: BenGlut/psxrecomp `kit-common`, see `framework_pins.txt`. The measures below were made with `24fcb8f5` (upstream master of
  25 December 2026), those of the 60 pictures with the engine named in their section.
- Overlays: 15,141 audited static variants from the 6 files. Peak memory of the build about 0.65 GB.
- Debug server on port **4372** (Micro Machines V3 uses 4370, Grand Theft Auto 4371).
- Pad words (active low): Cross 0xBFFF, Square 0x7FFF, Triangle 0xEFFF, Circle 0xDFFF, Start 0xFFF7, Up 0xFFEF, Right 0xFFDF,
  Down 0xFFBF, Left 0xFF7F.

Boot path: OpenBIOS, EXE entry at frame 141, legal warning, movie, intro (Start skips it), title, menu (step 1). Battle, VS COM,
character select, VS screen, then step 4 for the fight and step 2 for the next opponent.

- Speed in a fight: 49.7 frames/s (PAL). Audio: 0 underruns; the drive is idle during the fight, so its sound comes from the SPU.
- Interpreter: 553,122 instructions in about 9,100 frames (some 60 per frame), so nearly all code runs native.

### Second test round (2026-12-25)

- Menu: Battle (VS COM, VS MAN), Tournament (The Tournament, Build up the Tournament), Build-up (4 icons), Options.
- Step value during a fight: 0x40 VS COM, 0x41 VS MAN, 0x42 Tournament, 0x44 Build-up. Step 0x30 / 0x31 are the card screens before
  and after a Build-up fight.
- Build-up saves one block, `BESLES-03735-000`, title "DBF 00GOKU LV001 BP00000". Load was checked after restarting the game.
- Two test sessions, the longer one 21,027 frames: 0 audio underruns, 0 dispatch misses, about 44 interpreted instructions per frame.
- Framework save states (debug command `savestate`, op save / load) work, also across a restart.
- A fresh recursive clone builds with `--mode release` in under 3 minutes, and its executable reaches the game's entry point.

## Pictures and HD textures (2026-12-25)

- `Psdp` is an LZSS: magic, u32 unpacked size, then flag bytes read from bit 0; 1 = one literal byte, 0 = a u16 with
  distance = value >> 5 and length = (value & 31) + 3. Bytes before the start are 0.
- Every picture is a TIM: 190 different ones, 1,336 picture and palette pairs. The game uploads them unchanged, so CRC-32
  names of the disc data match the uploads.
- VRAM: fighter skin at (640,256), copied to (704,256) for the second player; stage at (640,0); effects at (512,0); fight
  display at (896,256). Palettes at (768,448), (832,448), (896,448) and (992,448).
- Models: textured polygons hold `uv0 clut uv1 page uv2 uv3 r g b code` (16 bytes). A model comes before its TIM in the
  file. Backgrounds are Sony BGD + CEL blocks (32 x 32 tiles), after their TIM.
- `tools/assets/dbfb_hdpack.py` reads which part of a picture is used with which palette from those records: pass 2 (AI) works
  only there. Parts with different palettes are kept apart in both passes, or the neighbour's colours show at tile corners.
  Backgrounds go through pass 2 whole, put together from their map as on the screen, then each tile is cut out again (`scene()`,
  version 4). Enlarged alone, a tile does not know its neighbour: 134 of 570 smooth borders had a line of over 2 levels in 0.2.0.
  A tile shown in several places is taken from the one with its most frequent neighbours. Some tiles are off the 16 texel grid,
  and some have bit 14 set in their page word, which the console ignores; version 3 left those out of pass 2.
- The AI model moves flat colours by 3 to 7 levels out of 255. Pass 2 gives every 16 x 16 texel square its average colour back.
- A graphics card can return noise or stripes without an error, so each AI area is compared with the picture it was made from.
  An area keeps pass 1 when a square of 8 x 8 texels is more than 55 levels away, or a square of 4 x 4 more than 70. The good
  pictures reach 48.0 and 64.3 (05b09b41-3964a2fc.png: a small square full of sharp lines moves a lot), noise gives 64 or more.
  The large squares alone hide a small damaged patch in their average; the small ones alone cannot tell it from sharp lines.
  Micro Machines V3 uses the same rule.
- A save state keeps the list of HD pictures of its pack. After a change of that list, the original textures show until the
  next screen loads.
- Counted in the running game (`docs/hd-coverage.json`, 2026-12-26): every textured draw has its HD picture in the title, all menus
  opened, the 11 stages, a lost fight to its game over, a tournament up to its first fight and the memory card screen. Two things
  stay original: the films, and a black area drawn behind the Bandai logo, read from what a film left in video memory. The same for a
  build-up fight, won, up to its save, and for a battle against the computer, won, up to the next fight. Not counted: the later fights
  of a tournament, the ending, the choice of buttons in the options.
- The large ball of the versus screen can show its original picture for a moment while its HD picture is read (2 draws of 2,830 there).
- At the start of a fight the pictures are read while the screen fades in from black: in the first 20 pictures of the fade 94 % of
  the draws already show in HD, then 99.9 % or more (Mac, internal disk).
- Every file of the disc that is not a film was looked at: 37 of 48 hold TIMs and the tool reads them all. The rest is sound,
  programs and tables. Not looked for: pictures without a TIM header inside the programs; the count above would show them.
- The pack needed six engine fixes to show fully. They are in the engine used since 0.2.0; without them, a fight whose HD pictures
  are larger than the 64 MiB decode budget keeps most original textures.

**Smooth edges (pack version 5, 0.3.2, 2026-12-26):**

- Cause of the steps: only Scale2x put the holes back, and it rounds corners but keeps one step for each dot of a line that is nearly upright.
  `outline()` lays the drawn or empty dots of 5 x 5 texels under a soft curve (0.8 texel) and cuts it at the half. Lines and gaps of one
  texel stay as they were; so do square corners, because on a sheet they are where the box of the next drawing ends (without that rule, four
  dots of the neighbours showed beside the VS sign).
- Parts with different palettes are different drawings: no edge between them. A background is one picture that goes round.
- 1,073 pictures as in version 4, 81 of them the same bytes. HD count with it: 5,206,434 of 5,206,434 textured draws, on the menus, a fight
  on each of the 11 stages and a battle won (counted before the rule for square corners, which changes no name).
- An older pack is made again when the launcher opens with the switch on. Tested in the macOS kit of 0.3.2 built by GitHub (run 52018662301,
  `83c605b`), set up from the disc by clicks (261 s), with a real pack of 0.3.1: **Cancel**, then **PLAY** starts the game with the old pack
  and leaves no tool at work; everything killed 100 s into the work leaves the old pack byte for byte; the next start makes the new one in
  518 s, the same bytes as in the development build. Old pack and work together took 1,590 MB at most, 944 MB more than before.
- The same kit, 1080p, both switches on, a fight played by the computer, 10 s: 60 pictures shown a second (each one new, no sound gap), 2.3 to 2.4 GB of memory. The public 0.3.1 on the same day: 60, 2.3 to 2.4 GB.
  (Taken before the setup was checked for its overlay tools; not re-measured. The 0.3.3 figures below are another measure, at 4x.)
- Still stepped: a border between an opaque and a see-through part (names, "Meteor"). Neither side is empty, and the engine reads bit 15 from
  the original texel. In places of single dots set crosswise (right side of the moon) a mesh of small dots stays.

**Dark box of the names, dots, and the texture filter (pack version 6, 0.3.3, 2026-12-28):**

- Measured with GitHub's macOS kit (run 52173688081, `9653e7a`, engine bda6654b) on a Mac mini M6 at 1920x1440.
- Pack version 6: a soft edge between an opaque and a see-through part too (names, "Meteor"), and no mesh of single dots. 1,073 pictures with
  the same names as in version 5, 638 MB.
- Dark line with a filter on: the empty dots of an HD picture are black, and the filter mixes them in. The engine now gives them the colour of
  their neighbours, only while a filter is on: a coloured picture takes more room, so fewer fit in memory, and effects came a picture late.
- One saved fight, 288 pictures. Filter off, pack version 5: all the same bytes as in 0.3.2 but one, which 0.3.2 itself does not show
  alike twice. Filter on: 0.3.2 adds 699,082 dark dots, this kit none (it has 39,892 fewer than without the filter).
- With the filter on, the HD picture of an energy effect can come one or two pictures late.
- Filter switched during a fight, computer slowed to 30 ms a step or more: the game's own textures show in places until the HD ones are back,
  5 steps after "on", 7 after "off". From then on every picture to the end (step 60) is the same bytes as in a run that never switched.
- Speed on a MacBook M1, the same kit folder, 4x, HD and 60 pictures on, the real sound device at volume 0, 15 s of a fight on each of the
  11 stages: 49.65 to 50.16 steps a second, no sound gap, 1.8 to 2.9 GB of memory (menu: 1.1 GB). HD count there: at least 99.96 % of the
  textured draws. Filter on, the three slowest stages: 49.75 to 49.83, no gap.
- Passes of the pack (version 6): 883 colour pictures have both passes of DualPass HD; the 190 index pictures, used when the game shows colours
  that are not a palette of the disc, have the first only. 17 of the 190 textures of the disc (sparks, auras) have no colour picture: a choice of
  the tool not yet compared on a sheet.
- First fight after power-on, 10 s from its loading, three times each on the M1: two short sound gaps in every run, 0.3.2 and 0.3.3, filter
  off and on; none in the 10 s after. Not new, cause not looked for yet. The longest wait between two steps there: 0.20 to 0.31 s
  without the filter in 0.3.3, 0.39 to 0.48 s with it (0.3.2: 0.18 to 0.25 s and 0.25 to 0.30 s).
- Turning the filter on in the middle of a fight gives one or two gaps and a wait of up to 0.33 s. Only a debug command does that: the kit has
  no key for it, a player chooses the filter before the game starts.
- New player: set up by clicks in 95 s, pack made and **PLAY** pressed in the same launcher, the game runs 276 s after the first click.
- Update over a set-up 0.3.2 with a real pack: 1,082 files of the player (saves, settings, mods, pack) the same bytes, and the program is the
  one of a fresh setup (same names, same code size). Older files than the kit's only: see the README for one installed later.

## Fights played by the computer (2026-12-25)

- With no input after the opening movie and the title, the game runs a demonstration fight: step 0x47, Goku against Pan,
  from about picture 7,640 after power-on (two and a half minutes).
- In a VS MAN fight, bit 0 of the bytes at 0x80072638 (player 1) and 0x800726B4 (player 2) hands that fighter to the computer.
  With both set, any two fighters fight each other. The README pictures were made this way.

## 60 pictures a second in fights (2026-12-26, macOS arm64, 4:3, OpenGL)

`mods/plugins/dbfb_smooth.c`, off by default. A fight does one step per picture, 25 a second, each lasting 2 VBlanks of 50 Hz. The step keeps
its 2 VBlanks. The game's drawing is called 2 or 3 times more per step, with camera, sky and fighters placed between their last two steps,
and each added picture is shown at its own moment of a 60 Hz screen (`psx_mod_present_display_at`). The last drawing of a step is the
original's: it tests the hits. Everything the added drawings move is put back.

Measured before the change of engine of 0.3.0, on psxrecomp `7b5072f7` + the timed pictures; each test plays the same save state with the
option off, on, and off again, and its thresholds were written before the run. The trial kits of 0.3.0 gave the results after this list:

- Rate, as a player starts it: 59.6 pictures a second, 589 of 596 different from the one before; 49.8 without the option. HD on: 59.6
  and 59.7 on two other fights.
- Same fight: state equal at every one of 1,200 steps on three stages, 450 steps with random buttons on pad 1
  against the computer, with and without pauses, and 374 steps through a K.O., the winner and the fade. The voices of the sound chip get the same values in the same order on the same VBlanks. On
  one stage only about 700 of the 1,200 steps were at 60 (the fault corrected below); run again on the new engine, see below.
- The run with random buttons was called "two players" here until 26 December. It was not: the step was 0x44, so the computer held fighter 2.
  Check that 0x80034F2C is 0x41 before a two-player test. The main menu is one Start after the title screen.
- Memory that differs after 1,200 steps: drawing lists, screen points and packets. 0x8002C758 only counts drawings.
- When a picture cannot be placed, the fight shows 50. A first refusal is asked again after 5 steps, a second in a row after 500.

**Measured again in the macOS trial kits of 0.3.0** (built by GitHub: `03f67ace`, then `96f5447` where said):

- Rate, 10 s each, a fight that moves: 59.7 pictures a second as a player starts it, 593 of 597 different from the one before; 49.8 without the
  option (`96f5447`). HD on: 59.6 and 59.7 on two moving fights, 59.7 on a calm one. No sound gap.
- Same fight: 1,200 steps on three fights, one of them in `96f5447`; the fight that had only about 700 steps at 60 above now has them all.
  State equal at every step, voices equal on the same VBlanks.
- Two human players (step 0x41, both computer bits clear, each pad moves only its own fighter): the same for 450 steps, with and without
  pauses. The pads are the debug server's ports, not two physical controllers.
- Going back to 50 when a picture cannot be placed: 49.7 shown a second, 2 refusals in 25 s, no picture placed (`96f5447`).
- One whole fight of two players in HD at 60, to its end: 49.9 guest frames a second, no sound gap (`96f5447`).
- A first round of these used a fight that stood still (both life bars empty) and passed, because the threshold compared with the option off.
  It does not count. The rate test now fails when fewer than half of the pictures differ without the option.
- One try to reach a throw between two players failed.
- A save state really made with HD switched off, loaded after a new start with HD on (2026-12-26, kit of 0.3.0): 35 HD draws per guest
  frame, the fight display in HD, stage and fighters original; the next fight 748, all HD.
- CRC-32 of the overlay code was not seen once in 4,519 samples of the main thread in a fight at 60: the faster one of the engine's
  branch `kit-next` would bring nothing here.
- A save state with another HD pack's identity, loaded right after a start: 38 HD draws per guest frame instead of 928, nothing broken on
  the pictures looked at, and 723 in the next fight. In a session that has already shown the same pictures, HD stays on at once.

**Energy effects between two steps (0.3.1, development build of `a4d426e`, engine 1513ecec, 2026-12-26):**

- Effects made of a model: 60 places, GsDOBJ5 at 0x8007C234, GsCOORDINATE2 at 0x8007C6E4. One that both steps show with the same model
  is moved in a straight line; one that jumps more than 1024 is a new one and stays. `DBFB_EFFECTS=25` gives the 0.3.0 way.
- Same fight: 900 steps on two saved fights with balls of energy, option off, on, off: state equal at every step, 2,180 and 1,556 voices
  equal on the same VBlanks. 642 and 813 effects moved, none left out, no picture refused.
- A ball on film, 27 pictures: before, 11 jumps of 32 to 37 points out of 960 with still pictures between them, then a slow end; now a move
  in all 27, 13 to 18 points until it leaves the screen.
- On film from power-on, HD on: auras, balls and two Meteor combos at close range, 59.7 new pictures a second for 56 s. No torn fighter
  and no misplaced effect on one picture a second, 90 pictures of the combos (three times 30 in a row) and 30 of an aura. Step by step (public
  macOS kit, 500 steps through both combos): state equal at every step, 1,058 voices equal on the same VBlanks, 157 effects moved, 0 refused.
- GitHub's macOS kit of 0.3.1 (`52308fb`, run 51994607596), first start and both switches by clicks: 59.6 pictures a second shown with HD on,
  592 of 596 different from the one before, no sound gap; 49.8 without the option. Same fight: 1,200 steps with balls of energy, state equal
  at every step, 2,865 voices equal on the same VBlanks, 1,032 effects moved. A save state of 0.3.0 loads (same engine), its HD pack is kept.
- Still 25 a second: flat effects (0x8007EC44: smoke), trails (0x800A85EC) and stage animations (0x800A8778: lightning).

**Failed at the first run, then repeated:**

- Going back to 50: the test looked for a refusal during 10 s, but the mod asks only every 20 s (500 steps), so it saw none. The test was
  wrong: its window is now 25 s. Repeated: 49.7 a second, 2 refusals, no picture placed.
- HD on, third fight: 524 of 597 pictures new (88 %) where the test asked for 95 %. The fighters stand still there: the same scene without
  the option has 440 of 498 new (88 %). The test was wrong: it now asks for 95 %, or no more than 2 points less than the same scene without
  the option. Repeated: 526 of 598.
- These two runs still showed a real fault: one refusal while a save state loads kept the fight at 50 for 20 s. Corrected (5 steps).

**Still failed:** VSync on, 58.9 to 59.0 new pictures a second in four runs of 10 s, where the test asked for at least 59. The threshold stays.
Without VSync the same scene gives 59.0.

**Not tested:** 16:9, Windows, Linux. The list of moves we could read has no throw; the attack at close range is the Meteor Smash (R2 + direction).

## Long test of 0.3.5 (2026-12-29, Mac mini M6)

20 minutes of fights in one session, 4x, HD on, 60 pictures off, silent sound driver, the game program of 0.3.5 (built before dithering
became off by default). Written before the run: 49.5 steps a second or more in every 10 s window, no sound gap, the session never ends by
itself. `soak_034.py`:

```
soak: memory in the menu 908 MB
fight  1 stage  0: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 2369 MB
fight  2 stage  1: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 2267 MB
fight  3 stage  2: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 1989 MB
fight  4 stage  3: 150 s measured, slowest 49.71 steps/s, sound gaps 0, memory 1891 MB
fight  5 stage  4: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 2063 MB
fight  6 stage  5: 150 s measured, slowest 49.71 steps/s, sound gaps 0, memory 1796 MB
fight  7 stage  6:  90 s measured, slowest 49.72 steps/s, sound gaps 0, memory 3168 MB
SOAK: 20.2 min, 7 fights, 16.5 min measured in fights, slowest 10 s window 49.71 steps/s, sound gaps 0 in fights and 0 over the whole session (loads between fights included), memory first 908, highest 3168, last 3168 MB, HD 13606477 drawn of 13608028 matched
```

## Long test of 0.3.6 (2026-12-29, Mac mini M6)

The same test as for 0.3.5, on the Mac kit of 0.3.6 updated over 0.3.5 (engine 615b3ee8). Same thresholds, written before the run.

```
soak: memory in the menu 952 MB
fight  1 stage  0: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 2496 MB
fight  2 stage  1: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 2321 MB
fight  3 stage  2: 150 s measured, slowest 49.71 steps/s, sound gaps 0, memory 2044 MB
fight  4 stage  3: 150 s measured, slowest 49.71 steps/s, sound gaps 0, memory 1959 MB
fight  5 stage  4: 150 s measured, slowest 49.66 steps/s, sound gaps 0, memory 2124 MB
fight  6 stage  5: 150 s measured, slowest 49.72 steps/s, sound gaps 0, memory 1867 MB
fight  7 stage  6:  90 s measured, slowest 49.72 steps/s, sound gaps 0, memory 3587 MB
SOAK: 20.2 min, 7 fights, 16.5 min measured in fights, slowest 10 s window 49.66 steps/s, sound gaps 0 in fights and 0 over the whole session (loads between fights included), memory first 952, highest 3587, last 3587 MB, HD 13890218 drawn of 13891653 matched
```

The highest memory is 3,587 MB, against 3,168 MB for 0.3.5 in the same test (the seventh fight, stage 6, in both). One run of each: the cause
was not looked for. In the same day's update proof, stage 6 alone in its 11-stage run stayed at 3,181 MB.

**How much of it was play (rule C98).** 16.5 of the 20.2 minutes were measured in a fight, both fighters driven by the computer. The picture at
the end of each fight shows both fighters up in fights 2 to 7 (840 s, 14 minutes); in fight 1 one fighter was down and the time of the knockout
is not known, so it is not counted. Sound was heard in every 10-second window.

**Video options of 0.3.6 (rule C23), and blinking.** 0.3.6 kit, OpenGL 4x, one paused moment of a fight: texture filter, dithering, HD textures
off and internal resolution (1x) each change the picture, and setting everything back gives the same bytes. Software renderer: 49.74 steps a
second, no sound gap. No blinking from the HD textures at two moments of one fight (pictures with HD on and off flip alike). The pictures
were looked at.

**Edge repair against kit-common-next-4 (2026-12-29, Mac mini M6).** Our empty-edge scene on c0a9650d without the repair d211657d still
draws the dark line with the bilinear filter (darkest 144 and 135; `gl_hd_texture_pack_test` fails, the 11 other engine tests pass). With the
repair all 12 pass. The repair stays.

**HD count of 0.3.6 (2026-12-29, Mac mini M6).** All 25 scenes counted again on the 0.3.6 kit, because the newer engine stops showing in HD a
picture that the game draws over: 99.97 % of all textured draws are in HD (99.98 % of those the pack has a picture for). Lowest: character
choice 99.30 % (all have a picture; a few draws while the screen loads) and start and intro 98.36 % (the black area behind the Bandai logo,
as before). Counts in `docs/hd-coverage.json`.
