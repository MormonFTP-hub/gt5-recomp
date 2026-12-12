# Current state

What works, what doesn't, and what each release of the game has, as of v0.1.221 (10 December 2026). Every change,
with dates, is in [CHANGELOG.md](CHANGELOG.md); settings nobody has tried in a race yet are in
[What needs a tester](docs/TESTING.md).

<a id="playable"></a><a id="-playable"></a><a id="-works"></a>

## Playable

Gran Turismo 5 starts, plays and saves on PC, and most of the game works: A-Spec and B-Spec, licence tests,
special events, Arcade with Time Trial and Drift Trial, replays, Photo Mode and Photo Travel, Course Maker, GT TV
with sound, the Music Library, the dealerships, GT Auto, the tuning shop, the garage, the manual and the
on-screen keyboard. Trophies are kept on the PC.

On the tested PC below, races run at or close to 60 frames a second. On most PCs the processor sets the pace,
not the graphics card: a player's i5-9400F with a GTX 1650 ran the first 85 seconds of a 12-car race at 20-21
frames a second, and at 30 with **Cars cast no shadows**. The launcher's **Detail** page and **Frame rate 30**
are for such PCs ([A slow PC or laptop](docs/FAQ.md#slow-pc)).

<a id="tested-pc"></a><a id="-results-on-that-rig"></a>

## The tested PC

| Part | |
|---|---|
| Processor | Intel Core i9-14900KF (8 performance and 16 efficient cores, 32 threads) |
| Graphics | NVIDIA GeForce RTX 4070 Ti SUPER, 16 GB |
| Memory | 32 GB DDR5-6000 |
| Storage | 1 TB NVMe SSD |
| System | Windows 11 Home |
| Monitors | 2560x1440 at 164 Hz, and a 21:9 second monitor |
| Controller | DualSense over Bluetooth |
| Game | Europe BCES00569: the disc's 1.00, and 2.11 with the GT5 Master Mod |

Slow PCs are tried on the same PC held to a few of its efficient cores.

<a id="releases"></a>

## What each release has

Which releases have been run:

- **Europe** (BCES00569): 1.00 is tested here with every release; 2.11 with the GT5 Master Mod runs here; 2.17
  reaches a 16-car Arcade race.
- **North America** (BCUS98114): 1.00 is raced by players; 2.11 with the Master Mod by players; 2.17 runs menus,
  GT Mode and a 16-car Arcade race (found by a contributor), and DLC.
- **Asia** (BCAS20108): 1.00 by a player, with the launcher and the game's own text in Chinese; 2.01 starts,
  loads a long-played career save and races in Arcade.
- **Japan**: not tried.

Most of the port works the same on every release, because it is made from your own copy of the game. A few
features change the game's code in fixed places, and those places are only known for some releases:

| Feature | Europe 1.00 | Asia 1.00 | 2.11 | Europe 2.17 | Asia 2.01 |
|---|---|---|---|---|---|
| Car stats mods | yes | no | yes | no | no |
| Cars in a race (Arcade races) | yes | no | yes | no | no |
| No car interiors | yes | no | yes | no | no |
| No rear-view mirror in the cockpit view | yes | no | yes | no | no |
| No rear-view mirror in the bumper view | yes | yes | yes | yes | yes |
| Chase view distance and height | yes | no | yes | no | no |
| Reflections redrawn | yes | yes ¹ | yes | no | no |
| Your own music per situation (menus, races, after a race) | yes | yes ¹ | yes | no | no |
| Your own music in the GT Mode shops | yes | not checked | yes | no | no |
| Your finish music at the line | yes | not checked | yes | yes | no |
| One Make Race fix for Time Trial and Drift Trial | yes | no | yes | no | no |
| Time Trial script error catch | yes | no | yes | no | no |
| Guard against impossible script list sizes | yes | yes ¹ | yes | no | no |
| Mods with their own copy of a game file, event changes | yes | yes ¹ | yes | yes ² | yes ² |
| Radar; lap times and position in car data | yes | yes | yes | yes | no |
| LAN play and online parties | no | no | with the Master Mod | no | no |
| 36 small functions as faster native code | yes | yes ¹ | no | no | no |

"2.11" is Europe's and North America's: they have the same code. DLC works with update 2.17.
¹ The same code as Europe 1.00 in the same place, found by reading the game's code; not run on Asia 1.00 here.
² Found by the game's code; not run on that release here.

Everything else that depends on the game's code is found on all five: ultrawide, the cockpit view settings,
the outside views' field of view, the orbit camera, the free camera, the pedal display and lap time difference,
car data for other programs, Car and Track detail, every shadow setting (distance, layers, lamps, sun shadows
redrawn, far shadows, car shadows, simplest cars in shadows), Automatic detail, No spectators, No rain and dirt
on the glass, Cars cast no shadows and No cars in reflections. North America 1.00 and 2.17 were not checked one
by one. For your own copy, the launcher's **Help** > **Game version and DLC** > **What this version has...**
lists every such feature and whether your release has it; the game writes the same list at each start
(`[features]` lines in `GT5\logs\play.err`, and `GT5\logs\features.txt`).

<a id="renderers"></a>

## DirectX 12, Vulkan and Linux

- **DirectX 12** is the default on Windows and has everything.
- **Vulkan on Windows** (launcher > **Display** > **Renderer**) is slower than DirectX 12
  ([#38](https://github.com/MormonFTP-hub/gt5-recomp/issues/38)). The launcher greys what it lacks: the colour
  look rows, frame generation's Generator and Multiplier, Asynchronous shader loading, Prepare shaders before
  playing and Save the game's textures. Screenshots (F8), recording a video, SMAA and HDR are DirectX 12 only.
  Texture packs work with both.
- **Linux** is a native build with Vulkan and SDL2 ([Linux](docs/LINUX.md)). Players have raced on it. It has no
  launcher, installer or F1 menu, so nothing the F1 menu draws over the game: no radar, pedal display, lap time
  difference or colour looks. Also not on Linux: screenshots and recording, steering wheels, mouse and stick
  steering, monitor choice, ultrawide, Automatic detail and car-stats mods. The Detail settings and the parts
  that hook into the game's code (mirrors, reflections, the chase camera, mods that replace game files) need
  the build made with `GT5_LINUX_FULL=1 bash setup.sh`, which has not been tried in a race. `play.sh` names any
  setting the Linux build doesn't use.
- **Steam Deck**: the Linux build runs in a distrobox, at about 25-30 frames a second in menus and 8-10 in races.
  The `deck` preset (`bash GT5/play.sh deck`) has not been tried on a Deck.

<a id="opt-in"></a><a id="-being-worked-on"></a>

## Off until you turn them on, and not tried in a race

These are in v0.1.221 and off by default. They were not tried in a race here, and no player has said how they
went yet. [What needs a tester](docs/TESTING.md) says how to turn each on and what to send.

- For slow PCs: car shadows for only your car and the nearest ones, simplest cars in shadows, far shadows
  redrawn, Automatic detail (also on the 2.xx releases), Shadow layers Off, no rear-view mirror in the bumper view.
- Picture: HDR, Detail distance, frame generation filling 30 back up to 60 with Vulkan, texture packs with Vulkan.
- Sound: 5.1 and 7.1 speakers by ear, the three switches against sound gaps.
- Controls: a profile for a real wheel (and its reconnect, [#34](https://github.com/MormonFTP-hub/gt5-recomp/issues/34)),
  the launcher with a real controller and its big-screen layout, looking around with the right stick in the
  bumper, cockpit and roof views.
- Together and extras: online parties through the relay between two real PCs, a replay as a video file.
- Tools: the garage editor on a real save, the installer on a Japanese or Chinese Windows.
- Linux: the `GT5_LINUX_FULL` build and the Steam Deck preset.

<a id="not-supported"></a><a id="-not-supported-yet"></a>

## Not supported

- Sony's online services: PlayStation Network, rankings, online races other than LAN play and online parties,
  voice and text chat.
- The Japanese release, Proton and Wine: not tried.
- The game's own "export as a video": it needs the PS3's recorder. The port's own recorder makes the video
  instead ([A replay as a video file](docs/FAQ.md#replay-video)).
- Event results can't be changed in a save, and the garage editor can't pick a car's colour.
- A ready-made download: there can't be one ([why](docs/FAQ.md#download)).

<a id="known-problems"></a>

## Known problems

- **Freezes with no cause found yet:** [#10](https://github.com/MormonFTP-hub/gt5-recomp/issues/10),
  [#74](https://github.com/MormonFTP-hub/gt5-recomp/issues/74), [#83](https://github.com/MormonFTP-hub/gt5-recomp/issues/83),
  [#93](https://github.com/MormonFTP-hub/gt5-recomp/issues/93), [#95](https://github.com/MormonFTP-hub/gt5-recomp/issues/95),
  [#130](https://github.com/MormonFTP-hub/gt5-recomp/issues/130).
  When the game stops for 12 seconds, crashes or loses the graphics card, it now writes one report file
  (`GT5\logs\freeze_<date>-<time>.txt`, or `crash_...`), and the launcher's **Make a report** puts it in a zip to
  attach. After a start where the graphics card stopped responding, the next start records more by itself.
- **Linux on AMD (RADV):** the road and cars missing ([#82](https://github.com/MormonFTP-hub/gt5-recomp/issues/82)),
  or a black picture late in a long session ([#99](https://github.com/MormonFTP-hub/gt5-recomp/issues/99)).
  The most likely cause, a full table of graphics pipelines, is handled since v0.1.208; to be confirmed by
  players.
- **Vulkan is slower than DirectX 12 on Windows** ([#38](https://github.com/MormonFTP-hub/gt5-recomp/issues/38)).
- **An Intel Iris Xe laptop where the game closed at the first frame** ([#40](https://github.com/MormonFTP-hub/gt5-recomp/issues/40)):
  seen with screen-recording or frame-counter overlays loaded (OBS, RivaTuner); try without them.
- **The first visit to a car or track** can stutter briefly while its shaders are made. Prepare shaders before
  playing and Asynchronous shader loading (both on by default with DirectX 12) keep it short.
- **Some graphics glitches remain.** If a track looks wrong,
  [report it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new/choose) with the track, its time and
  weather, and a screenshot.
- **Fixed, waiting for a player's word:** the graphics stopping on AMD cards at 1440p and up, or with FSR
  ([#140](https://github.com/MormonFTP-hub/gt5-recomp/issues/140),
  [#129](https://github.com/MormonFTP-hub/gt5-recomp/issues/129), v0.1.230), car lamps after a photo in Photo Travel
  ([#128](https://github.com/MormonFTP-hub/gt5-recomp/issues/128), v0.1.219), helmet and suit colours on 2.xx
  (v0.1.219), car stats on North America 2.11 (v0.1.213), rainbow paint on the car select screen after a long
  session (v0.1.210), vibration on a DualSense over Bluetooth (v0.1.207).

Confirmed by players since v0.1.212: paddles on their own USB cable
([#120](https://github.com/MormonFTP-hub/gt5-recomp/issues/120)), Arcade Time Trial with One Make Race ticked,
your own music at the B-Spec finish and after a race, and your own music in the GT Mode shops.

<a id="-recent-changes"></a>

## Recent changes

The last few releases; all of them are in [CHANGELOG.md](CHANGELOG.md) and [VERSIONS.md](VERSIONS.md).

- **v0.1.223** (11 Dec): the game's log is written by a thread of its own, so a busy drive no longer freezes the game; the driving signal holds after a hitch; log lines for Hide the HUD (F7)
- **v0.1.222** (10 Dec): the PC check catches processors that calculate wrongly under load, and the game keeps off them; no false freeze report during a slow start; car shadows "yours and the nearest" go to the cars you can see first; a benchmark log line (`GT5_BENCH=1`); much smaller update and game logs; the README split into pages under `docs/`.
- **v0.1.221** (10 Dec): a report file when the game freezes or crashes; update channels (Newest, Weekly,
  Stable) and **Back to** the version before; the launcher with a controller, a big-screen layout, a Basics
  page and search; an installer that checks the folder and the PC first; profiles for a wheel or controller;
  5.1 and 7.1 speakers; HDR; Detail distance; two more shadow settings; shaders prepared for other settings
  too; Frame rate 30 beside frame generation, which now fills 30 up to 60 with Vulkan too; the online parties'
  relay takes over sooner; mods in an order, a garage editor, texture packs with Vulkan; what your game
  version has; a Steam Deck preset.
- **v0.1.220** (10 Dec): car shadows for only your car and the nearest ones; Automatic detail; shader
  compiles step back during a race on small processors.
- **v0.1.219** (10 Dec): car lamps no longer show an old photo (#128); helmet and suit colours on 2.xx;
  more is recorded after the graphics card stops responding (#129).
- **v0.1.218** (9 Dec): smoother music in the GT Mode shops; the help of **Sun shadows redrawn** says what
  fewer redraws do in a race.
- **v0.1.217** (9 Dec): the second half of the fix for flicker with **Sun shadows redrawn** below every frame.
- **v0.1.216** (9 Dec): **Smooth the final picture (test)**, for blocky rain drops on the windscreen.
- **v0.1.215** (9 Dec): No rear-view mirror also in the bumper view; Shadow layers can be Off; your own music
  in the GT Mode shops.
- **v0.1.214** (8 Dec): your own music after a finished race and at the B-Spec finish, and **F5** for the next
  song; the game's 720p mode can be picked again, for ultrawide screens (#64).
- **v0.1.213** (8 Dec): Arcade Time Trial and Drift Trial start with One Make Race ticked; car stats on North
  America 2.11.
- **v0.1.212** (8 Dec): paddles on their own USB cable (#120).

---

Tried it? Say how it went in the [discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions)
or in the [Workshop Discord](https://discord.gg/9cVPS7r5Ha) (#gt5-test-reports).
