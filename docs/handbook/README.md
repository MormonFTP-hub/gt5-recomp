# Handbook for modders

Every source file of the port and every function in it, with what it is for. For textures, liveries, music, car numbers and events
you need none of this: that is in [MODDING.md](../../MODDING.md) and needs no code.

## The pages

| Page | What is on it |
|---|---|
| [Driving and controllers](driving.md) | pads, wheels, vibration, grip, the car data for other programs |
| [Races, career and what mods change](races.md) | cars' numbers, events, the career, replays, ghosts, mods' files |
| [What the picture is made of](picture.md) | shadows, rain, trees, crowd, car models, anti-aliasing |
| [Cameras and the cockpit](cameras.md) | free camera, field of view, wide screens, mirrors, windows |
| [Menus and the race display](menus.md) | the F1 menu, the race display, Photo Mode, screenshots |
| [Sound and music](sound.md), [Films](films.md) | your own music, the spotter; recording |
| [Playing together](online.md) | rooms, party games, chat, Discord |
| [Speed, time, memory and starting up](engine.md) | the frame rate, waiting, threads, the logs |
| [The game's functions written anew](natives.md) | single functions of the game as native code |
| [The launcher](launcher.md), [the Course Maker](coursemaker.md) | the two Windows programs |
| [Scripts](scripts.md), [Building and tests](building.md) | setting up, saves, mods, looking into the game; tests that need no game |
| [Which file reads which setting](settings-in-code.md) | from a line in `settings.bat` to the source |
| [Which file writes which line of the log](log-words.md) | from `[rain]` in the log to the source |

All pages but this one are made from the comments in the source by `GT5/scripts/handbook.py` with every release. Is something
wrong or missing there, the comment is the place to mend it. In a folder that has been set up,
`python GT5/scripts/handbook.py make` writes them again and adds pages for `ps3recomp`, the part that stands in for the PS3.

## How the port is put together

1. **The game's code.** Setup translates the program on your own disc, function by function, into C++ (`relift.ps1`). It lies in
   `GT5/generated`, is made on your PC and is never shared. A function is called by its address there: `func_0040FD44`.
2. **The PS3.** `ps3recomp` answers what the game asks of the console: picture, sound, controllers, files, threads.
3. **This port's changes.** Everything in `GT5/src`: it hooks into the game's functions, reads and changes the game's memory, and adds
   what the game never had.
4. **The programs around it.** The launcher, the Course Maker and the scripts.

## I want to change ...

| What | Start here |
|---|---|
| a car's numbers, a race's prizes and laps, a file of the game | no code: `mod.json`, [MODDING.md](../../MODDING.md). How it gets into the game: `gt5_carstats.cpp`, `gt5_modevents.cpp`, `gt5_modfiles.cpp` |
| how much grip the tyres have | `gt5_grip.cpp` |
| how the opponents drive | `gt5_hardmode.cpp`, its numbers in `gt5_hardmode.h` |
| which button does what | `gt5_padmap.cpp` |
| the weather | `gt5_rain.cpp`, a short one and a good first example |
| the race display | the game's own pieces: `gt5_hud.cpp`; the port's own (radar, pedals): `gt5_menu_ui.cpp` |
| the camera | `gt5_freecam.cpp`, `gt5_cockpit.cpp`, `gt5_chaseswing.cpp` |
| how far away things are drawn | `gt5_carlod.cpp`, `gt5_trees.cpp`, `gt5_scenery.cpp` |
| the colours of the finished picture | `gt5_look.cpp`, `gt5_look_dx12.cpp`, `gt5_look_vk.cpp` |
| what other programs get to know about the car | `gt5_telemetry.cpp`, `gt5_gt7.h` |
| a save | `save_edit.py` |
| a track | `PwyFormat.cs` in the Course Maker, `gt5_courselive.cpp` in the game |

## Taking over a function of the game

`gt5_rain.cpp` does all of this in a hundred lines. Read it beside these steps.

1. **Find the function.** `native_by_name.py` finds the code behind a name the game's scripts use, `native_name.py` the name behind an
   address. `showfn.py` prints a translated function, `fnat.py` says which function an address is in and who calls it, `opdrefs.py`
   where its address is kept. `dbg_trace.py` writes a line to the log each time a function runs.
2. **Pin it.** One line in `ppu_natives.txt`: the address, `wrap:` and a name of yours, and a check sum of the code that must stand
   there. `ppu_native_patch.py` with `--elf` prints it. Another release of the game has the function elsewhere and gets its own line; where no line
   fits, your hook is left out and nothing breaks.
3. **Write the two functions.** For `wrap:rain_example` they are called `gt5_pre_` and `gt5_hook_` and the name. The first runs before
   the game's and may answer 1: then the game's own doesn't run. The second runs after it. `hook:` instead of `wrap:` needs only
   the second.
4. **Read and write the game's memory** at `vm_base` plus the address. Numbers there are big-endian: turn them round, as `rd32()` does.
   The function's first arguments are in `gpr[3]`, `gpr[4]` and so on, its answer goes into `gpr[3]`.
5. **Say whether it is there.** `gt5_ppu_hook_in_build()` answers whether the hook fitted this copy of the game. Ask it before you
   promise anything in a menu.
6. **Add the file** to both `CMakeLists.txt`, the one in `GT5` and the one in `GT5/linux`.

## Adding a setting

1. Choose a name that begins with `GT5_` and read it with `gt5_setting_str()`, `gt5_setting_int()` or `gt5_setting_bool()`. A line in
   `settings.bat` is all it needs: `set "GT5_MY_THING=1"`. Not set must mean: the game as it was.
2. The rows of the launcher and of the F1 menu are made by a script from a list that is not in this repository yet. In a pull request, write
   what the row should be called and which values it has; it is put into the list when your change is taken over.
3. A card on the launcher's Mods page is one entry in `Gallery.cs` and its two texts in `TextsMods.cs`.

## Trying it

- `build.cmd` builds the game. After a change in `mod.json` instructions run `relift.ps1` first.
- Write one line to the log when your change takes hold, with a word of its own in front: `[rain] this race: rain`. It ends up in
  `play.err`, and that line is what helps when somebody else reports a problem.
- Arithmetic and rules belong in a header without anything of the game in it. Then a small program can test them: `test_rain.cpp` is one,
  and `check_build.sh` runs them all on Linux without the game.
- Look at the picture, not only at the log.

## What you may share

Your own work: source, `mod.json`, pictures and music you made. Never the game's files, a built `gt5.exe`, or anything from `GT5/generated`.
[CONTRIBUTING.md](../../CONTRIBUTING.md) has the rest.
