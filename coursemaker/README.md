# GT5 Course Maker

A track editor for the tracks made in Gran Turismo 5's own Course Maker. It opens the tracks in the game's save,
shows their road as the game stores it, lets you reshape that road and change the track's settings, and saves
the track back into the game.

The launcher's Mods page has a **Course Maker...** button. The program is `GT5CourseMaker.exe` in the install
folder, next to `GT5Launcher.exe`.

## What it does

- **Open from game** lists the tracks in the game's save with their pictures, titles and lengths.
- The map shows the stored road: its sections, corners, start and finish, and the elevation profile under it.
  The numbers under the map (length, corners, longest straight, height difference) are worked out from the road.
- **Pull**: drag the road and the stretch around it follows. **Reach** sets how far along the road the pull
  spreads. **Smooth**: rub along the road to even out its bends. Drag the elevation profile up or down to raise
  or lower the road. Every change can be undone (Ctrl+Z) as far back as you like.
- The settings the game made the track from can be changed too: title, author, circuit or point to point,
  length type and length, seed, weather, time of day, and each section's curviness, sharpness, width and banking.
- A new track starts as a preview drawn from those settings. **Make the road editable** turns it into a road of
  its own.
- **Save to game** replaces one of the game's tracks (a copy of the old one is kept first, in the GT5 folder's
  `coursemaker_backups`) or adds a new one to the game's track list. Close the game first.
- Projects are saved as `.gt5track` files. **File > Export** also makes a track zip to share (the same zip the
  install's `GT5\scripts\course_tracks.py export` makes, so it can be imported with that script), a picture of the
  map, and the two track pictures the game uses.

One thing to know: if a track is edited again in the game's own Course Maker, the game builds the road anew from
the settings, and a shape drawn here is gone.

## Running it

    GT5CourseMaker.exe [track.gt5track | course0001.pwy | track.zip]
    GT5CourseMaker.exe --game <GT5 folder>

`--game` is the GT5 folder (the one with `hdd0` in it) when the program isn't in the install folder. Adding a
new track to the game's track list uses the install's track helper (`GT5\scripts\course_tracks.py`, run with the
install's own Python in `venv`); replacing a track works without it.

Settings (window size, recent files, view choices) are kept in `%APPDATA%\GT5 Course Maker\settings.txt`.
Languages: English, Español, Português (Brasil), Français, Italiano, Deutsch and 中文. The Course Maker uses the
launcher's language setting, or the Windows language when that isn't set. The texts are in `lang\<code>.txt`, one
`key<TAB>text` per line (the English keys are in `Strings.cs`); the build puts them inside the exe.

## Building it

The launcher's build (`launcher\build-launcher.ps1`, run by setup and update) builds it. By itself:

    powershell -ExecutionPolicy Bypass -File coursemaker\build-coursemaker.ps1

It uses the C# compiler that comes with Windows (.NET Framework 4), so nothing is downloaded. C# 5 only.

For testing: `--selftest <file>` checks the game's track files (read and written back byte for byte), the road
tools and the preview, and writes the results to the file. `--write-test` with it also replaces and adds tracks
in the `--game` folder, so only use it on a copy. `--screenshot <folder>` saves pictures of the window in a few
states.

## The files

| File | What is in it |
| --- | --- |
| `Program.cs` | Start, command line, self-test |
| `MainForm.cs` | The main window: menus, toolbar, undo, files, save to game |
| `Panels.cs` | Settings panel, road tools bar, sections list and editor |
| `Canvas.cs` | The map |
| `Profile.cs` | Elevation profile and the numbers under the map |
| `Road.cs` | The stored road: its geometry, and the pull, smooth and lift tools |
| `Generator.cs` | The preview drawn from the settings, and the checks |
| `PwyFormat.cs` | The game's track file (`courseNNNN.pwy`): its cipher and layout |
| `GameStore.cs` | The game's save folders, track pictures, backups, the track helper |
| `GameDialogs.cs` | Open from game, Save to game, About, Help |
| `Model.cs` | The track and its `.gt5track` file |
| `Look.cs`, `Widgets.cs` | Colours and the controls |
| `Strings.cs` | Every text the program shows |
