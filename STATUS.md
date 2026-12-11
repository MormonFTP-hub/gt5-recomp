# 📋 Current state

*Last updated: 24 November 2026*

## 🟢 Playable

Gran Turismo 5 boots, plays and saves on PC. Races run at roughly 45 to 58 frames per second on a
fast desktop, and most modes of the game work. It's still a work in
progress: see the known issues below, and please [report what you find](https://github.com/MormonFTP-hub/gt5-recomp/issues/new/choose).

## 🏎️ Tested rig

| Part | |
|---|---|
| CPU | Intel Core i9-14900KF (8 performance + 16 efficient cores, 32 threads) |
| Graphics | NVIDIA GeForce RTX 4070 Ti SUPER, 16 GB (driver 616.56) |
| Memory | 32 GB DDR5-6000 |
| Storage | 1 TB NVMe SSD (the game and its shader cache live here) |
| System | Windows 11 Home (build 26200) |
| Monitor | 2560×1440 at 164 Hz; the game draws its 1080p mode (races at 1728×972), scaled to the window |
| Controller | DualSense over Bluetooth |
| Game | Europe **BCES00569**, disc executable 01.00, no update |
| Port settings | `play.bat` as shipped (live D3D12 renderer, 2 extra SPU threads, pad works in the background) |

## 📊 Results on that rig

From a 10-minute session on 9 November 2026:

| | Frames per second |
|---|---|
| Races | 45 to 58 (median 47) |

The FPS counter in the window title read up to about 120 in that session, because it was counting
every frame twice; that was fixed the same day, and the numbers above are the game's own frames.
Speed depends mostly on the CPU: the graphics work runs on one thread, so fast single-core
performance matters more than the graphics card.

## ✅ Works

- A-Spec and B-Spec races, licence tests, special events, replays
- Photo Mode (photos save as JPEG), Course Maker, GT TV (movies with sound), Music Library,
  Photo Album, Garage, Driver List, Parts Shop, Manual
- Buying cars and saving, on-screen keyboard (a Windows text box)
- DualSense, DualShock 4, Xbox/XInput pads and keyboard
- Watch mode for B-Spec and replays (F9): half the drawing work, full race speed
- The US release (BCUS98114) too: players have raced on it (an i5-1135G7 laptop with Iris Xe graphics,
  and a GTX 1650 laptop), with frame rates to match those machines. Thanks for the reports!
- The Hong Kong / Asian release (BCAS20108), new: a player ran it on v0.1.18, with the launcher and the
  game's own text in Chinese ([discussion #18](https://github.com/MormonFTP-hub/gt5-recomp/discussions/18))
- Game updates (2.xx), new: the Asian release's update 2.01 boots, loads a long-played career save and
  races in Arcade Mode. It needs the update's data as well as its executable (README, Game updates).
  Frame rates on it aren't measured yet
- Update 2.17 (the last), new: the US release's 2.17 runs menus, GT Mode and a full 16-car Arcade
  race at 60 fps (found and tested by a contributor), and the European 2.17 reaches a 16-car Arcade
  race too (README, Game updates)
- DLC, new: with US 2.17, the gift cars arrive in the garage and every pack (Racing Car Pack, Car
  Packs 2 and 3, the 2012 car packs, Course Pack, Speed Test, Twin Ring Motegi) installs from
  Downloadable Content, once the DLC and its licence keys are in `GT5\hdd0` (README, DLC)
- One-click install: `GT5-Installer.bat` (README, Install)
- Ultrawide monitors (21:9, 32:9), new: the game draws a wider view itself and keeps the HUD and
  menus 16:9 in the middle (checked in 2560×1080, 3440×1440 and 3840×1080 windows, not yet on a real
  ultrawide monitor: [tell us how it looks](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=1-tried-it.yml))

## 🔧 Being worked on

- **Vulkan on Windows**: built in at install; pick it under Display > Renderer. It has the in-game menu, fills the screen and
  has the Shadows setting and texture packs, but not yet Resolution, DLSS or the AMD / NVIDIA frame generators, and it is slower than DirectX 12.
- **Linux, new and early** (a native build: Vulkan, SDL2, `setup.sh`; README, Linux). Its first test
  ran on Ubuntu 24.04 with no graphics card (software Vulkan): menus, GT Mode and Arcade up to the
  pre-race screen work, the race itself stayed black there. Not yet tried on a real Linux PC with a
  graphics card, a Steam Deck, or under Proton/Wine:
  [tell us how it goes](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=1-tried-it.yml).
- Steering wheels with force feedback: new in v0.1.2. Your PC wheel appears to the game as a Logitech
  G27; without a wheel it was checked that the game accepts it, a race steers from it, and the game's
  force-feedback commands arrive. The first real wheel, a player's Genius Speed Wheel 3 Vibration (no
  force feedback, both pedals on one axis), attaches and gets the game's commands in a race
  ([#29](https://github.com/MormonFTP-hub/gt5-recomp/pull/29)); since 13 Nov it's found by itself and
  its pedal axis splits into throttle and brake: on v0.1.39 the player raced a full 16-car field with it,
  using the keyboard for the menus. Since 15 Nov a wheel with no d-pad moves through the menus itself
  (rim for left / right, throttle and brake for down / up), which works on that wheel now, and since
  v0.1.59 the steering and pedals no longer stay stuck in a race when a busy PC falls behind (checked
  with a simulated wheel). The second real wheel, a player's Thrustmaster T-GT, has force feedback that
  works and pulls the right way; since v0.1.69 Thrustmaster wheels get their own pedal layout (normal and
  combined pedal mode), a button can be a pedal, and a button can be reverse (manual gearbox only). Its
  button numbers aren't known yet. Wheel owners:
  [tell us how it goes](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=1-tried-it.yml),
  with `GT5\logs\play.err` attached (settings are in the README's FAQ).
- **The picture can freeze on one screen at the first start** while the game carries on behind it
  (the menu sounds still react to the controller). Two players have seen it; restarting the game got
  past it. Being looked into ([#10](https://github.com/MormonFTP-hub/gt5-recomp/issues/10)). One
  sure cause, **Alt+Enter** (found by a player), is fixed since v0.1.17: Alt+Enter now does nothing,
  and the launcher's borderless full screen fills the screen instead. A second one, found in testing:
  under heavy CPU load the opening movie could stop on one frame for good; since v0.1.21 it's skipped
  (GT TV still has it). The last possible cause is the graphics driver resetting or refusing a frame.
  **If it still happens to you:** attach that run's log to #10: `GT5\logs\play.err`, or
  `GT5\logs\play.prev.err` once you've started the game again (since v0.1.10 each start keeps the
  previous log); a line starting with `[d3d-fail]` says what failed.
- More speed on 4-6 core CPUs and laptops. On 6 of the tested rig's efficient cores, with nothing else
  running, races hold 49-55 game frames a second (an earlier "about 22" was measured while another game
  shared the graphics card). Laptops do much worse: a tester's i5-1135G7 races at about 13, with its CPU
  at its power limit. The work now is cutting the CPU the game needs per frame (about 100 ms of CPU
  time per frame on a fast core, 160 ms on 4 efficient cores), and threads that spin while they wait.
  Lifted SPU code keeps its registers in CPU registers since 13 Nov, and GT5's SPURS jobs take 20% less
  CPU. Since v0.1.41 the graphics threads sleep instead of spinning on CPUs with 8 threads or fewer:
  on 4 cores that's 20% less CPU at the same frame rate, and +25% frames when the CPU is shared with
  other programs. On 4 small cores the sound mixer, one thread GT5 can't split, ran flat out and short
  of real time; since v0.1.43 it takes 22% less time (all SPU jobs 14% less CPU). A player's
  Ryzen 5 3600 showed that drawing fewer frames doesn't help there: the launcher's 30 fps setting
  halved the frames drawn and left the game's speed unchanged, so it's no longer picked by itself.
  Laptops now draw on their dedicated graphics card (v0.1.20).
- Shorter shader-compile stutter the first time a scene is seen

## ❌ Not supported yet

- Ultrawide on releases other than the European disc 01.00: they keep the 16:9 picture for now
- Game updates other than 2.01, 2.17 (US, Europe) and 2.11 with the GT5 Master Mod (Europe: run on the test PC,
  menus, Arcade's Master level and races at Rome; US: a player's report, menus, the mod's debug menu, an A-Spec race) are untried. Each can change the game's SPU programs again; setup's
  `SPU jobs found in EBOOT.elf: N of 15` says whether yours are all known

## ⚠️ Known issues

- The first visit to a scene stutters while its shaders compile; later visits load them from the cache.
  New shaders compile on up to 8 threads since 13 Nov, which made those stutters about three times
  shorter (a race start with about 340 new shaders: 3.4 s instead of 12.2 s).
- Online features don't work, except LAN play on update 2.11 with the GT5 Master Mod (README, LAN play): so far
  tried with two copies of the game on one PC only.
- Some graphics glitches remain. If a track looks wrong, please
  [report it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new/choose) with the track, its time
  and weather, and a screenshot. (Textures showing another texture's picture, like banners across the
  road at Chamonix, are fixed since v0.1.16: [#14](https://github.com/MormonFTP-hub/gt5-recomp/issues/14).)
- The mouse change (Steam's controller mouse is ignored, the real mouse stays free) hasn't been
  tried with a physical controller yet.

## 📰 Recent changes

The last few days; the full history since 1 November is in [CHANGELOG.md](CHANGELOG.md).

- **7 Dec 2026 (latest):** The finish music starts at the line only with `GT5_MUSIC_FINISH_AT=line` again; without it, as the results come up, as before (Keroppi). The finish change also works on Europe 2.17, and the American 2.11 shares 2.11's code (ElGFAS).
- **7 Dec 2026 (v0.1.210):** No more rainbow car paint on the car select screen after a long session: a full table of the game's pictures now frees the place of the one unused the longest instead of dropping the new car's paint (6.2Destroyer; to be confirmed by players).
- **7 Dec 2026 (v0.1.209):** Your finish music starts as FINISH shows: the game keeps about 2.5 seconds of music queued, which held the finish music back until the results came up; that queue is now dropped at the line (Keroppi; not raced here, to be confirmed by players).
- **7 Dec 2026 (v0.1.208):** Vulkan releases unused pipelines when its table is full instead of skipping new drawings ([#99](https://github.com/MormonFTP-hub/gt5-recomp/issues/99); to be confirmed by players).
- **7 Dec 2026 (v0.1.207):** A DualSense over Bluetooth vibrates ([#114](https://github.com/MormonFTP-hub/gt5-recomp/discussions/114); no Sony controller here, to be confirmed by players); the finish music at the line also starts when the final lap's clock stops while the car still moves, and logs more of the lap record (Keroppi; not raced here).
- **7 Dec 2026 (v0.1.206):** The right-stick camera also turns the bumper, cockpit and roof views to the side (6.2Destroyer; not raced here); Linux links again after a re-lift ([#112](https://github.com/MormonFTP-hub/gt5-recomp/issues/112)).
- **7 Dec 2026 (v0.1.205):** From players' v0.1.204 reports: in a Time Trial with One Make Race checked, the second script error now goes to the game's own top-level catch, as on the PS3, and two mistakes in the catch are fixed (to be confirmed by players); the finish music at the line no longer starts as the final lap begins, and reads more of the lap record at the line; the chase view's orbit camera stops at the car's side, and points where the stick points where the game doesn't use up and down (JohnnyGusta, Keroppi, 6.2Destroyer). Not raced here.
- **7 Dec 2026 (v0.1.204):** Fixes from players' v0.1.202 reports: No rear-view mirror no longer freezes the game when a race switches to the bumper view (that view's mirror stays now); the Time Trial script catch reads the saved return address correctly, so it can act at last (to be confirmed by players); the finish music at the line has two more signs of the finish, and the log shows the lap counter per lap (JohnnyGusta, Keroppi). Not raced here.
- **7 Dec 2026 (v0.1.203):** Replay to video now writes the .mp4 while you record, with the install's FFmpeg, and the video runs in real time (v0.1.202's pictures came out as fast-forward at 1080p); `GT5_REC_CODEC=nvenc`, `amf` or `qsv` lets the graphics card encode. F10 works as the record key (and for the other port keys). The Time Trial script catch also puts back the floating-point and vector registers. Better German, French, Spanish, Italian and Portuguese texts for v0.1.202's rows, and plainer help texts. Tried in a menu boot here, not in a race.
- **7 Dec 2026 (v0.1.202):** Replay to video: `GT5_REC_KEY` (off by default) records the window's picture while a replay or a race plays, and `GT5\scripts\encode_replays.ps1` makes the .mp4 (DirectX 12 only, no sound; to be confirmed by players). Your finish music can start at the line instead of the results screen (`GT5_MUSIC_FINISH_AT=line` or the launcher's Sound page tick; unset = as before, to be confirmed by players). Arcade Time Trial with the One Make Race box checked no longer ends the game after the load: the script VM's fatal errors are handed to the game's own catches (a guest-side exception catch, on by default, `GT5_EH_CATCH=0` turns it off). To be confirmed by players. No rear-view mirror also leaves the car's second mirror drawing out as well, and No rain and dirt on the glass keeps the glass drawn on rain tracks instead of turning every window white (JohnnyGusta); the spectators switch's log now says whether the wrapped render is reached on your version, and the car-stats window's note says what to do to see the car list. Not raced here yet.
- **6 Dec 2026 (v0.1.201):** Launcher > Mods > Profile pictures... puts a picture of your own in place of a profile picture you took in the game (Keroppi).
- **6 Dec 2026 (v0.1.200):** Your own music now plays at the race finish and on the screen after a race, where the game's own finish tune and its "before a race" choice kept it out (Keroppi).
- **6 Dec 2026 (v0.1.199):** The gears can come from an H-shifter on its own USB cable: put the shifter in the gear on its row in F1 > Controls > Wheel buttons and pedals (Rudeus).
- **6 Dec 2026 (v0.1.198):** Update now no longer copies the launcher into the Temp folder, which Microsoft Defender took for a trojan (#103), and the steering bar starts again with each race (#86).
- **6 Dec 2026 (v0.1.197):** The radar and the pedal display no longer go away in fast banked turns (Daytona), and the radar's Crosshair style has no dark disc behind it. Not raced here.
- **6 Dec 2026 (v0.1.196):** The radar can go top middle or anywhere you set, and has two more styles, Crosshair and Minimal (launcher > Game > In a race). Not tried in a race yet.
- **6 Dec 2026 (v0.1.195):** In the chase view the controller's right stick can swing the camera around your car, as in Forza (launcher > Game > Camera, off by default). Not tried in a race yet.
- **6 Dec 2026 (v0.1.194):** The radar, the lap time difference and the race position on Discord read the race's data on 2.11 too (the radar stayed hidden there). Not raced here yet.
- **6 Dec 2026 (v0.1.193):** From players' requests: a **radar** in races, **chase view distance and height** ([#65](https://github.com/MormonFTP-hub/gt5-recomp/issues/65)), **steer with the stick without delay** ([#86](https://github.com/MormonFTP-hub/gt5-recomp/issues/86)), your own music with a folder for menus, races, slideshows and the race finish, a pedal dead zone for wheels and **Fill the screen** as a setting. Arcade Time Trial no longer closes the game on 2.11 with the Master Mod, and *No rear-view mirror* and *No car interiors* now act in a race. None of it raced here yet.
- **6 Dec 2026 (v0.1.192):** With the Vulkan renderer, car tail lights are red again and lamp glass keeps its tint (the renderer lacked the blend GT5 tints them with; Photo Mode's shots use it too) ([#99](https://github.com/MormonFTP-hub/gt5-recomp/issues/99)). The Linux build no longer stalls on one big generated file with Clang 20 or newer ([#97](https://github.com/MormonFTP-hub/gt5-recomp/issues/97)). Not yet tried by players.
- **6 Dec 2026 (v0.1.191):** `PAD_STICK_RANGE` in `settings.bat`: full steering with less stick travel, for a wheel seen as a pad ([#86](https://github.com/MormonFTP-hub/gt5-recomp/issues/86)). The Linux build compiles again with GCC 16's C++ library and links again ([#97](https://github.com/MormonFTP-hub/gt5-recomp/issues/97)). The install no longer stops at the launcher when the Windows user name has a space.
- **5 Dec 2026 (v0.1.190):** Three fixes for the slow-PC rows from a player's report on Europe 2.11: **Cars in a race** no longer keeps licence tests and missions from loading (they keep their own cars), **No rear-view mirror** now leaves the mirror's drawing step out directly, and **No car interiors** works on Europe 2.11. Not yet tried in a race here.
- **4 Dec 2026 (v0.1.189):** Choose the monitor the game opens on: launcher > Display > **Monitor** (shows with two or more monitors), or `PS3_MONITOR` in `settings.bat` ([#89](https://github.com/MormonFTP-hub/gt5-recomp/discussions/89)). A player confirmed it opens on their second monitor.
- **4 Dec 2026 (v0.1.188):** For slow PCs, part 7: `PS3_DRAW_DIST` in `settings.bat`, a shorter draw distance on tracks that set their own (experimental). Not yet tried in a race.
- **4 Dec 2026 (v0.1.187):** For slow PCs, part 6: **Sun shadows redrawn** and **Reflections redrawn** (30, 15 or 8 times a second), **No car interiors** (experimental). Not yet tried in a race.
- **4 Dec 2026 (v0.1.186):** For slow PCs, part 5: **Cars in a race** (12, 8, 6 or 4), **No rear-view mirror**, **No spectators**, **No rain and dirt on the glass**. Not yet tried in a race.
- **4 Dec 2026 (v0.1.185):** For slow PCs, part 4: **Track detail** fixed (it did nothing in v0.1.183-184), and **Shadow distance**, **Shadow layers**, **Shadows from lamps** and **Simplest models** for tracks. Not yet tried in a race.
- **4 Dec 2026 (v0.1.184):** For slow PCs, part 3: one **Detail** setting (Original, Lighter, Light, Very light, 1999) that sets the other rows in one step. Not yet tried in a race.
- **4 Dec 2026 (v0.1.183):** For slow PCs, part 2: a **Detail** page in the launcher, **Track detail**, Resolution down to 240p, **Texture detail** and sharp-pixel textures. Not yet tried in a race.
- **4 Dec 2026 (v0.1.182):** For slow PCs: **Cars cast no shadows** and **No cars in reflections** on the F1 menu's Performance page, Car detail down to 10 %, and an **Old-console picture** (big pixels, fewer colours; only a look). Not yet tried in a race.
- **4 Dec 2026 (v0.1.181):** The game on your Discord profile (Rich Presence), as an option with an application ID of your own: launcher > Game > **Discord application ID**. Not yet tried with the real Discord.
- **4 Dec 2026 (v0.1.180):** Credits and levels: launcher > Mods > Save backups > **Credits and levels...** changes the credits and the A-Spec and B-Spec levels in the save, with a backup first (tried in the menus on Europe 1.00 only).
- **4 Dec 2026 (v0.1.179):** A screenshot key: **F8** saves the finished picture as a PNG in `screenshots`, at the window picture's full size (DirectX 12, not with frame generation).
- **4 Dec 2026 (v0.1.178):** Mods' `files` folders can reach the files the game streams too (scripts, menu packs, models, textures, sounds) with the experimental `GT5_MODS_STREAM=1`; tried with scripts and a menu pack only.
- **4 Dec 2026 (v0.1.177):** Event changes: prize money, experience and laps for every event of the career (launcher > Mods > Events), or any number of a single event in a mod's `"events"` part.
- **4 Dec 2026 (v0.1.176):** Mods can bring their own copy of a file of the game (a `files` folder in the mod): the car database, events, text, scripts and the like, not yet models, textures or sounds.
- **4 Dec 2026 (v0.1.175):** Car stats: the car `*` is every car (for example every price halved with one line).
- **4 Dec 2026 (v0.1.174):** Car stats: rev limit, drag, front weight and price for a car (launcher > Mods > Car stats), and power and torque changes now work on every car (119 cars and the race cars without a shown figure ignored them).
- **4 Dec 2026 (v0.1.173):** your own music in the game from a folder of files (launcher > Game > Sound), and Photo Mode's export saves a file.
- **4 Dec 2026 (v0.1.172):** colour looks (Vivid, Warm, Cool, Soft, Black and white, and four numbers of your own), launcher > Display > Colours; DirectX 12.
- **4 Dec 2026 (v0.1.171):** car data over UDP for dashboards, rev lights and shakers (DiRT Rally or OutGauge format), a pedal display and a lap time difference; all options, launcher > Game > In a race.
- **4 Dec 2026 (v0.1.170):** camera presets in the launcher (Game > Camera): a few starting points and your own.
- **4 Dec 2026 (v0.1.169):** F7 hides the HUD (everything drawn over the 3D picture) for videos and screenshots.
- **4 Dec 2026 (v0.1.168):** trophies: a list in the launcher (Play page) and a "Trophy earned" notice in the game; the platinum is given with the last of the others.
- **4 Dec 2026 (v0.1.167):** head tracking in the cockpit view (OpenTrack's UDP output; launcher > Game > Camera).
- **4 Dec 2026 (v0.1.166):** frames reach the screen evenly spaced with vertical sync off (JohnnyGusta's choppy 60); Linux builds get the native SPU code (pull request #79 by zarif98).
- **4 Dec 2026 (v0.1.165):** mods can be installed from a zip and shared as one (launcher > Mods), each mod says when it can't work as it is, and the save can be backed up and restored there.
- **4 Dec 2026 (v0.1.164):** a new party key after a kick.
- **4 Dec 2026 (v0.1.163):** Yas Marina taken out of the real circuits (it doesn't finish loading); a full lap of Silverstone checked; computer cars don't get round real circuits yet.
- **4 Dec 2026 (v0.1.162):** party hosts can kick a player; plain reasons when you leave a party or the relay says no; GT5 Course Maker is easier to use (start card, help, plain words, sharp at high scaling).
- **4 Dec 2026 (v0.1.161):** real circuits from other Gran Turismo games in GT5 Course Maker (File > New from a real circuit...); the start area is locked and the start line fixed on new tracks; safer track and ghost changes; one party relay per party.
- **4 Dec 2026 (v0.1.160):** **GT5 Course Maker**, a track editor (launcher > Mods > Course Maker...); share Course Maker tracks and ghost laps; online parties get a live list, private parties and a relay.
- **3 Dec 2026:** a **Car stats** window in the launcher's Mods page: pick a car, set its weight, power or torque (v0.1.159).
- **3 Dec 2026:** car-stats mods: a mod can change a car's weight, power and torque, and a player with one on shows `-mod` after their name in LAN play and online parties (v0.1.158).
- **3 Dec 2026:** a Mods page in the launcher: the mods in `GT5\mods`, RPCS3's community patches for your copy of the game (9 of 19 work on the European 2.11), the Master Mod and texture packs, in one place (v0.1.157).
- **3 Dec 2026:** the launcher and the F1 menu in Spanish, Portuguese (Brazil), French, Italian and German (v0.1.156).
- **2 Dec 2026:** installing a game update from a .pkg ends with the update's executable and asks for the rebuild, also for the disc's own DATA000.PKG and for a newer update on top of an older one (#69) (v0.1.150).
- **1 Dec 2026:** problem reports from the launcher also hold the logs of game updates, DLC, the Master Mod and rebuilds (#69) (v0.1.149).
- **1 Dec 2026 (evening):** with the Xbox button symbols, START in a replay's pause bar and in Photo Travel shows the Xbox Menu button too (#69) (v0.1.148).
- **1 Dec 2026 (afternoon):** LAN play can have a password: the game's network traffic is then encrypted, and only PCs with the same password see each other's rooms. Tried with two copies on one PC (v0.1.147).
- **1 Dec 2026 (morning):** the installer's downloads get through networks that block the certificate revocation check ("CRYPT_E_REVOCATION_OFFLINE", #76) (v0.1.146).
- **30 Nov 2026 (last):** a Car detail setting (F1 menu, Performance) makes far cars switch to their simpler models sooner, for less processor work in big races: on one 6-core processor a 16-car race went from 19 to 39 fps at 50 % (v0.1.145).
- **30 Nov 2026 (before that):** with the Xbox button symbols, Photo Mode and Photo Travel show Xbox buttons too (#69) (v0.1.144).
- **30 Nov 2026 (earlier):** an update that was stopped while it built the game finishes on the next try instead of saying "Already on" (v0.1.143).
- **30 Nov 2026 (late night):** the game is built for the PC's own processor, so ones without AVX2 (down to SSE4.2) can run it, more slowly; the last helper-processor routines that could fall back to the interpreter are converted code. This update converts and compiles the whole game once. No real processor without AVX2 has tried it yet (v0.1.142).
- **30 Nov 2026 (night):** LAN play on update 2.11 with the GT5 Master Mod: a new launcher page, then Online Race > LAN Battle in the game. Tried with two copies on one PC; two real PCs not yet (v0.1.141).
- **30 Nov 2026 (evening):** softer edges on fences and tree leaves in the 720p mode and when Resolution is at least twice a 16:9 window (#64) (v0.1.140).
- **30 Nov 2026 (later):** on a CPU with few cores the race no longer falls into slow motion when the processor is busy, and the drawing threads waste less processor time (v0.1.139).
- **30 Nov 2026:** the force feedback strength setting works on wheels whose driver ignored it (Thrustmaster T-GT) (v0.1.138).
- **29 Nov 2026 (late night):** the cockpit view can look into turns, following the steering (v0.1.137).
- **29 Nov 2026 (night):** the cockpit view can keep its horizon level, and its head movement can be turned down (launcher Game page, F1 menu) (v0.1.136).
- **29 Nov 2026 (evening):** at 21:9 and wider, menu text (car descriptions, Information and Tuning Shop dialogs) is no longer cut off at half its width (#70) (v0.1.135).
- **29 Nov 2026 (afternoon):** big smoke and dust clouds no longer turn into lines on DirectX 12 (#62) (v0.1.134).
- **29 Nov 2026 (later):** the bumper view's rear-view mirror shows on DirectX 12 again (#68) (v0.1.133).
- **29 Nov 2026:** with Xbox button symbols, Square shows X too (#69); a PlayStation G923 set up through G HUB gets its clutch pedal (#62) (v0.1.132).
- **28 Nov 2026 (night):** the Master Mod button and the game version window recognise 2.11 data copied in by hand without its PARAM.SFO (it read as 1.00) (v0.1.130).
- **28 Nov 2026 (evening):** the GT5 Master Mod is one button (launcher **Help** > **GT5 Master Mod** > **Install it**): the game goes to 2.11 if needed, the newest Master Mod for your release comes from the mod's own site and is installed, also over one copied in by hand (Master Mod 2.0.1 came out today); a gamepad with a vibration driver is no longer taken for a steering wheel, and a controller driver that crashes no longer takes the game with it (#67) (v0.1.129).

- **28 Nov 2026 (afternoon):** car reflections no longer turn into coloured noise after about half an hour of play: the port's table of the game's pictures filled up and dropped new ones; it now reuses the places of unused ones (v0.1.128).
- **28 Nov 2026 (morning):** DLSS, DLAA and FSR pick textures one step sharper, keeping more of the road's detail in motion (#64) (v0.1.127).
- **28 Nov 2026:** ultrawide screens get the whole screen again in 1080p mode (it was a squeezed 16:9 box; #61), both renderers; the Xbox button (or a PS button) can open the in-game menu (Controls > Menu buttons on a controller) (v0.1.125).
- **27 Nov 2026 (late night):** switching anti-aliasing in the F1 menu between DLAA, FSR Native AA and SMAA now switches the method (it kept the first one; DLAA to SMAA left none) (v0.1.124).
- **27 Nov 2026 (night):** **SMAA anti-aliasing** built into the game, on any graphics card with DirectX 12: no add-on, no blur in motion, 0.16 ms at 2304x1296 on the tested rig (v0.1.123; tried on an NVIDIA card only).
- **27 Nov 2026 (evening):** with *Throttle and brake* on, GT5's menus keep the PS3 pad's buttons (the triggers no longer press ✕ / □ there); the layout follows the race view (v0.1.122).
- **27 Nov 2026 (later):** **AMD FSR anti-aliasing** on any graphics card with DirectX 12: *FSR: Native AA* and the Quality / Balanced / Performance upscaling modes, next to DLSS (v0.1.121; tried on an NVIDIA card only).
- **27 Nov 2026:** *Throttle and brake* on the triggers works on the 2.xx game updates too (they number pads one higher than 1.00; the port now reads the numbers from the game) (v0.1.120; #60).
- **26 Nov 2026 (later):** cockpit screens show their numbers instead of white boxes on DirectX 12 (a texture format the renderer had no case for; seen on the McLaren MP4-12C here, Ferrari 599 and Enzo in a player's pictures), and a **Player name** box on the launcher's Game page replaces "User" in GT Life and races (v0.1.119).
- **26 Nov 2026:** a wheel without a clutch pedal no longer drops a manual car into neutral under hard braking (the Driving Force Pro gets its own pedal layout); test builds sit next to **Update now** in the launcher, each with its own notes (also a pre-release on GitHub and a post in the Discord's new #gt5-test-builds) (v0.1.118; not tried with a real wheel here).
- **25 Nov 2026:** the game's own "Installing data" on game updates no longer stops at about 18 % (the same fault could give a black screen at start on the US disc); a night cockpit at 4K or 5K is no longer too dark; split screen with DLSS shows both players; a PS4 controller over Bluetooth works without Steam; a free camera (F6) and a field of view for the outside race views; frames evenly spaced; 5K in the 1080 video mode keeps the whole picture and DLSS; the converted SPU code runs without the run-time dispatcher (every copy converts the game code again once, about 3 minutes); the launcher's mouse wheel no longer changes settings by itself (v0.1.117; not tried on the US disc or with a real DualShock 4 here).
- **24 Nov 2026:** wheels: each pedal can be on a device of its own (the in-game menu takes a pedal from whichever device you push it on), and wheel bases that don't call themselves a wheel (a MOZA R5 Base) are found by themselves (v0.1.113; not tried with real hardware here).
- **24 Nov 2026:** setup needs only your game: the installer no longer asks for the PS3 system software file, and RPCS3 is not used anywhere (game updates and DLC packages are unpacked, and executables unlocked, by the port's own tool; checked byte for byte against RPCS3 on Europe's updates) (v0.1.115).
- **23 Nov 2026:** all SPU code runs as converted code (nothing interpreted during play) and the first geometry jobs are native; shorter stalls while the game loads and streams data (a likely cause of Rome's 3-5 fps on 2.11 with the Master Mod, not yet confirmed by a player); a batch of small speed and stability fixes found by comparing with the GT6 port Project Grand Tourer Advanced; the GT5 Master Mod installs from the launcher (**Help** > **Install a game mod**; run here on Europe 2.11, North America not run here); the launcher builds the game by itself after a game update; wheels whose pedals or buttons are a USB device of their own (not yet tried on real hardware); saves go into the game's own folder on every PC; frame generation on 60 Hz screens (not yet tried on one) (v0.1.111, converts the game code again once). Then the launcher's **Help** > **Game version and DLC** changes the game to any version from 1.00 to 2.17, downloading Sony's own updates and checking each against Sony's list (v0.1.112).
- **20 Nov 2026:** shaders no longer stall the game: they are prepared before the game starts and built in the background on all cores, and with Asynchronous shader loading (on by default, DirectX 12) an object whose shader is not ready yet is drawn at once by a general stand-in (a first race on a PC that has never played: about 90 draws missing for a moment, where about 2,500 were, and 0.3 s of waiting in all); frame generation makes frames on every screen (menus, replays, pause); the controller buttons are the game's own again by default, with the triggers layout as a choice; Button symbols: Xbox buttons or your keyboard keys in the game's menus (a choice in Controls); the launcher offers Save a report after a crash or freeze (logs with your user name and folders taken out); Frame rate 60 or 30; a faster start with a big shader cache (v0.1.109).
- **18 Nov 2026:** the picture fills the screen; sharper shadows (new Shadows setting) and textures; DLSS / DLAA on every 3D screen; controller triggers are throttle and brake; Esc asks before quitting, F1 pauses the race; sound follows the Windows output device, with Volume; the window starts borderless and is sharp at any Windows scaling; Vulkan gets the in-game menu and is set up at install; a resizable launcher and an installer that checks the PC first (v0.1.108).
- **17 Nov 2026:** NVIDIA DLSS / DLAA anti-aliasing (optional, fetched from NVIDIA by the launcher; DLAA costs 1-2 fps on an RTX 4070 Ti SUPER), frame generation presented evenly and a new generator that uses the game's real motion, menu rows that grey out when they don't apply, F8 snapshot for bug reports (v0.1.101, DirectX 12, no re-lift); in-game menu: cockpit view, mouse steering and force feedback settings apply while playing (v0.1.100, no re-lift); render resolution 1080p to 5K whatever the game's mode (4K at 57-60 fps in a race on an RTX 4070 Ti SUPER) and a settings menu inside the game on F1 or Select + Start, most settings applied while playing (v0.1.99, DirectX 12, no re-lift); frame rate multiplier: 2x/3x/4x frame generation on screens faster than 60 Hz, about 118 frames a second on a 165 Hz screen with the game at 57 (v0.1.98, DirectX 12, no re-lift); fix for new cars no longer being drawn after a long session through the dealerships (DirectX 12 pipeline table full), and a picture check that every release now has to pass (v0.1.97, no re-lift); FIX for cars missing body panels since v0.1.92 (a change to the SPU translation; switched off), and the waiting threads sleep on every processor: about a fifth less CPU on big ones (v0.1.96, no re-lift); the SPU workers are woken one at a time instead of all together: 6% less CPU for the whole game, +4% frames a second where the CPU is the limit (v0.1.95, no re-lift); the native grid pass and pack pass of v0.1.93 did not run in the game (they stood aside while SPU interrupts were enabled, which is always); fixed and counted in a race, SPU workers about 3% less CPU (v0.1.94, no re-lift); native code for the busiest geometry functions (grid pass 4 times faster alone) and a cheaper SPU-to-runtime path: SPU workers 3.6% less CPU (v0.1.93, no re-lift); the SPU translator writes faster code (registers kept whole, the +0 rule off the float chains) and the reverb and the EQ's FFT are native: sound jobs 17% less time, same output (v0.1.92, one re-lift)
- **16 Nov 2026:** the first native code in place of translated PS3 code: the sound mixer's inner loops, 44% less time for the mixer job, same output bit for bit (v0.1.91, no re-lift); a real-speed 30 fps game mode (mod `half-rate`; frame generation fills it back to 60): roughly a third less CPU (v0.1.90, one re-lift); the game's vector and float maths run as whole vectors and byte shuffles, as RPCS3 does them: the main game thread does 17% less work per frame, same results (v0.1.89, one re-lift: the update rebuilds the game code); mouse steering: left click = OK, right click = back and the wheel moves up/down at the menus; keyboard: an arrow-key tap moves one place in the menus (it moved two), the keyboard works with a pad connected, and mouse steering speed goes down to 1% in steps of 0.5 (launcher number box); a `[threads]` line in `logs\play.err` every 5 s says how busy each kind of thread is (`PS3_THREAD_STATS=0` turns it off);
  DirectX 12: the drawing threads hand work over with less cache traffic (-20% per call); Vulkan: the start-up shader list keeps the most recently used shaders, and a full list no longer
  freezes the first race start for ~11 s; Vulkan: new scenes no longer stay half-drawn for a minute on slow PCs (each shader built once,
  builders above normal priority, what's on screen first) and a minimised window comes back (v0.1.80); texture dumping and HD texture packs on DirectX 12: `PS3_TEX_DUMP=1` (or the launcher's Display page)
  writes the game's textures to `GT5\textures\dump`, and files named by the same hash in `GT5\textures\replace` are used
  instead at any size, PNG or DDS ([MODDING.md](MODDING.md#2-textures-and-hd-texture-packs)) (v0.1.78); Vulkan: no more washed-out (or too dark) races, as the exposure is measured from the right surface;
  readbacks without a wait and shaders built ahead at start-up are on by default on Windows (v0.1.77); Linux: your own keyboard keys (`PS3_KEYS` in `GT5/settings.sh`) and the small-CPU setting up to
  12 threads, as on Windows (v0.1.76); a wider cockpit view and the seat moved forward, back, up or down (launcher Display > Cockpit
  view, off by default; only the view from the driver's seat changes) (v0.1.75); your own keyboard keys: every pad button can take the keys you choose, on the launcher's Controls
  page (labelled with what each button does in GT5) or with `PS3_KEYS` (v0.1.74); Vulkan: frame generation works there too (57 new pictures a second instead of 26 at Speed 30 fps),
  presents are evenly spaced on a thread of their own, and its command thread is cheaper (+17% game fps in a test
  race) (v0.1.73); mouse steering (launcher Controls, off by default): in races the mouse turns the wheel, left button
  accelerates, right brakes, with a speed setting and optional self-centring; menus and pauses leave the mouse alone (v0.1.72).
- **15 Nov 2026:** Vulkan draws at 1080p in the 1080p mode, and its window title shows the frame rate and resolution
  (v0.1.71); **Update now** opens an update window with a progress bar over your Photo Mode pictures, the full text one
  click away and saved to `GT5\logs\update.log`, and a crash report names the DLL a crash happened in (v0.1.70); the
  launcher keeps lines of your own in `settings.bat` (v0.1.67); steering wheels: Thrustmaster pedals the right way round in normal and combined mode, a button can
  be a pedal (`brake=4`), and a button can be reverse with the manual gearbox (v0.1.69); sound on busy and small CPUs: no more 85 ms holes, and the sound no longer runs up to 80 ms late
  (the 2.11 "audio lag", v0.1.68); the check that an SPU job's code is unchanged costs half as much, a little less CPU for the
  sound on small CPUs (v0.1.66); on 6-core/12-thread CPUs the game's waiting threads sleep instead of spinning, as on
  8-thread ones: 5-14% less CPU at the same frame rate (v0.1.65); Linux and the Vulkan renderer: races no longer start far too dark, and car reflections and
  shadows are drawn in full (v0.1.64); less CPU for every frame on small CPUs and the Steam Deck, from AlexWooz's pull request #33,
  and the sound mixer's filters a little cheaper (v0.1.63, one re-lift); in the cockpit view, dust and smoke from the cars ahead stay outside instead of covering
  the dashboard (v0.1.62); a steering wheel's steering and pedals no longer get stuck in a race when the PC is too
  busy for the game to keep up (v0.1.59); the sound chain needs less CPU (its EQ module a third less), for the audio lag on small
  CPUs (v0.1.57); renderer choice in the launcher (Display > Renderer): DirectX 12, the default, or Vulkan,
  experimental and slower on Windows for now, added to `gt5.exe` with a one-time build (v0.1.56);
  Esc asks before it quits the game (v0.1.55); frame generation (beta, launcher Display): 30 fps and watch mode look like 60, frames made
  on the graphics card, presented on a thread of its own so the game keeps its speed (v0.1.54);
  saves over 2 MB (`GT5.0` + `GT5.1`, a big garage on 2.xx) load again instead of the
  game closing at every start; a steering wheel with no d-pad moves through the menus: the rim for left / right,
  throttle and brake for down / up, and spare buttons can be the d-pad (v0.1.53).
- **14 Nov 2026:** Photo Mode: Auto Focus no longer fills the viewfinder with ghost copies, and photos after the first keep the right exposure, and new cars get a proper Garage picture instead of a black square (v0.1.51); Linux: the game window opens on KDE Plasma under Wayland (v0.1.50); no more freezes when new shaders are needed (they build in the background), and
  road markings and shadows get the PS3's polygon offset (v0.1.49); Photo Mode pictures keep their colours: no more yellow-green tint or coloured ghost copies (v0.1.48);
  the game starts on PCs where Windows forces Control Flow Guard on, and Options >
  Display no longer crashes it (v0.1.47); races at 1080p get the right brightness: auto-exposure read a leftover image, so
  tracks could come out blown-out white (Speed Test) or far too dark (v0.1.46); game updates and DLC
  install from their `.pkg` files (launcher, Help), through RPCS3 (v0.1.45); the launcher says why the game stopped when Windows recorded it (v0.1.44); SPU code leaner: the sound mixer 22% faster, all SPU jobs 14% less CPU (one re-lift)
  (v0.1.43).
- **13 Nov 2026:** Linux and the Steam Deck much quicker (menus ~17 → ~25-27 fps, race frames ~180 →
  ~110 ms on a Deck) and the PS3's vector multiply-add four lanes at once on every PC, from a community
  pull request ([#30](https://github.com/MormonFTP-hub/gt5-recomp/pull/30)); a steering wheel that stops
  answering no longer keeps driving the car (v0.1.42); on CPUs with 8 threads or fewer, the graphics threads sleep instead of spinning
  while they wait: on 4 cores, 20% less CPU at the same frame rate, and +25% frames when the CPU is
  shared (v0.1.41); car tail lights and headlights show their lamps again (they were a pale mirror of the
  sky); with a game update (2.xx), the cockpit view's windows are clear again (they showed a
  blown-out, speckled copy of the screen with a second HUD); the first real steering wheel tried (a Genius Speed Wheel 3): it's now found by
  itself, and wheels with both pedals on one axis get throttle and brake (before, resting was half
  throttle); the stutter the first time you see a car or track is about three times shorter: new
  shaders compile on up to 8 threads (from a community pull request) (v0.1.32); DLC works offline with
  your own licences (v0.1.31); game update 2.17, the last one, runs on the US and European releases (from a
  community pull request; one re-lift) (v0.1.30); SPU code runs leaner: SPURS jobs take 20% less CPU, about 7% more frames on a
  4-core CPU (one re-lift, done by `update.ps1`); about 10% faster on small CPUs and laptops before
  that: waits that no longer spin a core, plus four speed-ups from the upstream ps3recomp project
  (v0.1.28).
- **12 Nov 2026:** a native Linux build, new and early (`setup.sh`, `GT5/play.sh`); the opening movie is skipped, so it can't freeze the first start (v0.1.21);
  laptops draw on their dedicated graphics card, and the launcher has a **Speed**
  setting (30 fps, for a graphics card at its limit) (v0.1.20); a black screen from a split or missing `GT.VOL` is
  fixed or explained (v0.1.19); the Hong Kong release runs; wrong track textures fixed (banners across the road at Chamonix, scrambled Eiger):
  the game's graphics-memory copies now happen (v0.1.16); Alt+Enter no longer freezes the picture
  (v0.1.17); the launcher: every setting in one window (resolution, borderless full screen, wheel,
  language, mods), Play, one-click updates and a log saver, in English or Chinese; double-click
  `Update.bat`; updates no longer stop with "Access is denied"; the version in the window title.
- **11 Nov 2026:** 1080p: the game uses its own 1080p mode (races at 1728×972 instead of 1152×648, same
  speed on the tested rig; `PS3_VIDEO_MODE=720` for slow graphics chips); v0.1.10's window showed only
  part of that picture, fixed in v0.1.12; the previous run's log is kept as `play.prev.err`; the installer fits high-DPI (4K) screens, unpacks RPCS3 on Windows 10 too,
  and keeps a log; the US release confirmed working by players.
- **10 Nov 2026:** one-click installer (`GT5-Installer.bat`); ultrawide monitors (21:9, 32:9): a wider view, HUD kept 16:9 in the middle;
  black screen on start fixed for everyone building from GitHub (the SPU code is
  now compiled; run `update.ps1`); steering wheels and force feedback (v0.1.2, untested on real wheels: owners
  wanted); one-command setup that checks your files and builds the game (`setup.ps1`); numbered
  versions and one-command updates (`update.ps1`); FAQ at the top of the README.
- **9 Nov 2026:** noisy distant road and track textures fixed (Tsukuba); each frame shown once
  (fixes flicker); the mouse is no longer held inside the window; optional watch mode (F9); tools
  for other releases (US untested); feedback forms, modding guide and game-code mods.
- **7 Nov 2026:** the graphics thread processes the game's commands about twice as fast, and each
  draw costs about 17% less CPU time.
- **6 Nov 2026:** graphics commands recorded on a second thread; quicker hand-off between the PS3's
  main processor and its SPUs.

---

Tried it? Say how it went in the [discussion](https://github.com/MormonFTP-hub/gt5-recomp/discussions)
or in the [Workshop Discord](https://discord.gg/9cVPS7r5Ha) (#gt5-test-reports).
