# Current state

What works and what doesn't, as of v1.7.0. Every change, with dates, is in [CHANGELOG.md](CHANGELOG.md).

<a id="playable"></a><a id="-playable"></a><a id="-works"></a>

## Playable

Gran Turismo 5 starts, plays and saves on PC: A-Spec and B-Spec, licence tests, special events, Arcade with Time Trial and Drift
Trial, replays, Photo Mode and Photo Travel, Course Maker, GT TV with sound, the Music Library, the dealerships, GT Auto, the tuning
shop, the garage, the manual and the on-screen keyboard. Trophies are kept on the PC. LAN play and online parties work on update 2.11
with the GT5 Master Mod.

A player began a new save and finished every A-Spec, B-Spec and DLC event with v1.4.1, without a crash, at 58 frames a second on
average.

In races the processor sets the pace, not the graphics card: [Will it run on my PC?](docs/WILL-IT-RUN.md)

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

On it, a race with 12 cars at 1440p runs at 100 to 165 frames a second (v1.1.0; 165 is the screen's rate). Slow PCs are tried on the
same PC held to a few of its efficient cores. There is no AMD or Intel graphics card here, no laptop, no Steam Deck and no North
American or Japanese copy. For those, what players report is all there is.

<a id="releases"></a>

## What each release has

| Release | Who runs it |
|---|---|
| Europe (BCES00569) | 1.00 and 2.11 with the Master Mod: here and by players. 2.17: here and by players. |
| North America (BCUS98114) | 1.00 and 2.11 with the Master Mod: by players. 2.17: menus, GT Mode, Arcade and DLC, by a player. |
| Asia (BCAS20108) | 1.00: by a player, with the launcher and the game's own text in Chinese. 2.01 loads a long career save and races in Arcade. |
| Japan (BCJS30001) | 2.11 with the Master Mod: by one player. [Car stats](https://github.com/MormonFTP-hub/gt5-recomp/issues/246) gets no list of cars. |

Nearly everything works on all of them, because the port is made from your own copy of the game. What isn't there:

| Feature | Not on |
|---|---|
| LAN play and online parties | anything but 2.11 with the Master Mod |
| Players' cards in rooms | anything but 2.11 |
| Standard cars with a cockpit | 1.00 |
| What goes by laps and places: race rules, car classes, radar, spotter, race engineer, overtaken cars' names, sector times, highlights, lap comparison, party games, racing a ghost, a saved race, and the career, championship and licence makers | Asia 2.01 |

The game writes the list for your own copy at each start, into `GT5\logs\features.txt`, and the menus leave out what it doesn't have.
DLC needs update 2.17. More on copies, updates, the Master Mod, wheels and pads: [Compatibility](docs/COMPATIBILITY.md).

<a id="renderers"></a>

## DirectX 12, Vulkan and Linux

- **DirectX 12** is the default on Windows and has everything.
- **Vulkan on Windows** (All settings > PC > **Renderer**) is slower than DirectX 12
  ([#38](https://github.com/MormonFTP-hub/gt5-recomp/issues/38)). It has no HDR and no Photo Mode in a race.
- **Linux** is a native build with Vulkan and SDL2, with the F1 menu and a settings program in the terminal in place of the launcher.
  What it doesn't have stands at the end of [Linux](docs/LINUX.md).
- **Steam Deck**: a full starting grid runs at 59.5 frames a second with the
  [Steam Deck settings](docs/LINUX.md#steam-deck), which `setup.sh` turns on by itself, and at 33.5 without them
  ([#44](https://github.com/MormonFTP-hub/gt5-recomp/pull/44)).

<a id="opt-in"></a><a id="-being-worked-on"></a>

## Off until you turn them on

Whatever changes how the game plays or looks is a mod in the launcher and off at first. What makes it faster or sharper is on, round trees and
sharper standard cars too.
What nobody has tried in a race yet is in [What needs a tester](docs/TESTING.md).

<a id="confirmed"></a>

## Fixed, still waiting for a player's word

- Online and LAN races with three or more players (v1.6.1).
- Graphics stops on AMD cards ([#129](https://github.com/MormonFTP-hub/gt5-recomp/issues/129)), and going on after a crash in the
  graphics driver.
- Vibration on Xbox and other controllers (v1.6.3), and part by part (v1.7.0).
- Processors without AVX2: cars, windows, grass and trees prepared by PC code (v1.7.0).
- Vulkan drawing with parts missing after long sessions ([#82](https://github.com/MormonFTP-hub/gt5-recomp/issues/82),
  [#99](https://github.com/MormonFTP-hub/gt5-recomp/issues/99)).

<a id="not-supported"></a><a id="-not-supported-yet"></a>

## Not supported

- Sony's online services: PlayStation Network, rankings, online races other than LAN play and online parties,
  voice and text chat.
- Proton and Wine: not tried.
- Encrypted disc images (a "Redump" `.iso`): decrypt it first, or use a folder dump of the disc.
- The game's own "export as a video": it needs the PS3's recorder. The port's own recorder makes the video
  instead ([A replay as a video file](docs/FAQ.md#replay-video)).
- Event results can't be changed in a save, and the garage editor can't pick a car's colour.
- VR and your own 3D tracks: in the works, not in a release yet ([Roadmap](docs/ROADMAP.md#in-the-works)).
- A ready-made download: there can't be one ([why](docs/FAQ.md#download)).

<a id="known-problems"></a>

## Known problems

- **Races stay below 60 on slower processors**, full grids first of all ([Will it run on my PC?](docs/WILL-IT-RUN.md)). The slowest
  places are Rome near the Colosseum ([#158](https://github.com/MormonFTP-hub/gt5-recomp/issues/158)) and the Le Mans finish.
- **The graphics stop on a Radeon RX 9070 XT** after half an hour or more, with update 2.11 and FSR
  ([#260](https://github.com/MormonFTP-hub/gt5-recomp/issues/260)). The cause isn't found. Two players with that card have had no more stops since
  **Upscaling** is off, and after a stop the game offers to go on without FSR.
- **Freezes with no cause found yet:** at the start or after the logo
  ([#74](https://github.com/MormonFTP-hub/gt5-recomp/issues/74), [#146](https://github.com/MormonFTP-hub/gt5-recomp/issues/146)), in a
  race ([#83](https://github.com/MormonFTP-hub/gt5-recomp/issues/83)) and after buying a car
  ([#95](https://github.com/MormonFTP-hub/gt5-recomp/issues/95)). None of these came with a log. The launcher's **? > Save report**
  puts everything we need into one zip.
- **Intel built-in graphics (Iris Xe):** the game stopped or froze for several players
  ([#130](https://github.com/MormonFTP-hub/gt5-recomp/issues/130), [#165](https://github.com/MormonFTP-hub/gt5-recomp/issues/165)).
- **Intel Arc:** an A380 stopped when the car lists were scrolled fast
  ([#143](https://github.com/MormonFTP-hub/gt5-recomp/issues/143)). The likely cause is switched off; nobody with an Arc has said yet
  whether that helped.
- **Frame generation on 60 Hz screens** can switch off or halve the rate
  ([#53](https://github.com/MormonFTP-hub/gt5-recomp/issues/53)).
- **Picture:** tracks with weather are very bright when a race starts in full sun (one player).
- **Sound** crackles while the processor is fully busy.
- **The first visit to a car or track** can stutter for a moment while its shaders are made.

Something else? [Report it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new/choose) with the track, its time and weather, and
a screenshot.

<a id="-recent-changes"></a>

## Recent changes

They are in [CHANGELOG.md](CHANGELOG.md), and one line for each version in [VERSIONS.md](VERSIONS.md).
