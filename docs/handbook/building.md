# Building and tests

CMake, Linux, the tests that need no game. 124 files, 2178 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [check\_build.sh](#check_buildsh) | The Linux build checked without the game: GT5's hand-written sources (GT5/src, the boot scaffold) and the ps3recomp runtime compiled by the Linux compiler and ... |
| [deck\_gpu.sh](#deck_gpush) | Steam Deck: a fixed graphics clock while the game runs (GT5\_DECK\_GPU\_CLOCK, MHz; play.sh starts this next to the game). |
| [huge\_code.c](#huge_codec) | Linux only: the program's own code on 2 MB pages. |
| [ppc\_run.h](#ppc_runh) | Runs functions of the game's executable, one instruction after the other, for tests without the game. |
| [ppc\_vec.h](#ppc_vech) | Vectors for ppc\_run.h's interpreter: define PPC\_VECTORS before ppc\_run.h. The instructions the game's replay reader uses (test\_replay\_read.cpp), no more. |
| [test\_auto.cpp](#test_autocpp) | What is on Automatic and goes by earlier races (gt5\_auto.h and .cpp) without the game |
| [test\_autorate.cpp](#test_autoratecpp) | Frame rate on Automatic (gt5\_autorate.cpp) without the game: the screen's own rate from the first look on, and what makes it less. |
| [test\_black\_video.cpp](#test_black_videocpp) | The phone dashboard's video (src/gt5\_black\_video.h): the file hangs together. With a name it is written out, to be looked at with ffprobe or a browser. |
| [test\_bumps.cpp](#test_bumpscpp) | Stronger bumps (src/gt5\_bumps.h) with made-up drives, without the game: a good road, a kerb under one wheel, a wall, a gear change, at every strength. |
| [test\_busy.cpp](#test_busycpp) | The \[busy\] lines (src/gt5\_busy.cpp), on their own: a thread that never leaves one "converted" function, called through two frames on a made-up game stack, has ... |
| [test\_carahead.c](#test_caraheadc) | Car jobs of the next picture while this one is still being drawn (src/gt5\_carahead.cpp, src/native/native\_j75BFE68A.c), without the game. |
| [test\_career.cpp](#test_careercpp) | The career races (src/gt5\_career.h): the mark a race carries, what is written down of a drive, which race is next. |
| [test\_carpower.cpp](#test_carpowercpp) | Engines stronger than the game's 16-bit torque curve (src/gt5\_carstats.cpp, \[bigcurve\]) |
| [test\_chat.cpp](#test_chatcpp) | The votes of a stream's chat (src/gt5\_chat\_votes.h) without the game and without a network: g++ -std=c++20 test\_chat.cpp && ./a.out |
| [test\_chat\_link.cpp](#test_chat_linkcpp) | The chat's votes from the server to the car (src/gt5\_chat.cpp, all of it) without the game and without Twitch |
| [test\_classes.cpp](#test_classescpp) | gt5\_classes.cpp without the game: which cars make a class, the places in them, the result at the finish. Build |
| [test\_cmdpool.cpp](#test_cmdpoolcpp) | The memory for a picture's drawing commands (src/gt5\_cmdpool.cpp) without the game, on a real executable given as argument |
| [test\_convert.cpp](#test_convertcpp) | The queue and the Python runner of src/gt5\_convert.h: one after the other, in order, also what comes later. Build |
| [test\_courselive.cpp](#test_courselivecpp) | The check a Course Maker road goes through before the running game takes it (gt5\_courselive.h), and where on it a car is, without the game |
| [test\_courseroom.cpp](#test_courseroomcpp) | gt5\_courseroom.cpp without the game: a race's memory as the game keeps it (a chain of blocks), an old track's pieces in it, and a new track that is put ... |
| [test\_cover.cpp](#test_covercpp) | The picture on the launcher's first page (src/menu/gt5\_cover.cpp) without the game |
| [test\_cut\_picture.c](#test_cut_picturec) | rsx\_cut\_picture.h: which picture of a replay is left out at a change of camera. |
| [test\_damage.cpp](#test_damagecpp) | gt5\_damage.cpp without the game: the dents' numbers at every level and back again, how the parts are held, a race's numbers, and (1.00) made-up cars that drive ... |
| [test\_dashboard.cpp](#test_dashboardcpp) | gt5\_dashboard.cpp without the game: a made-up race on this PC's own address (127.0.0.1), asked for as a phone does and as nobody should. Build |
| [test\_daylight.cpp](#test_daylightcpp) | "Time of day" (src/gt5\_daylight\_rule.h): the setting, the numbers changed where the game keeps them, the road learnt from a car, its lamps. |
| [test\_deck\_gpu.sh](#test_deck_gpush) | deck\_gpu.sh against a stand-in for SteamOS' steamosctl (check\_build.sh runs it; no Steam Deck needed). |
| [test\_deck\_setup.sh](#test_deck_setupsh) | setup.sh turns the Steam Deck settings on once on a Deck, and never against a choice that was made (check\_build.sh runs it). bash test\_deck\_setup.sh \<setup.sh\> |
| [test\_director.cpp](#test_directorcpp) | Whole made-up races through gt5\_director\_plan.h: what it shows, how long, from where. |
| [test\_director\_game.cpp](#test_director_gamecpp) | The replay director in the game (gt5\_director.cpp, gt5\_director\_file.h, gt5\_replayend.cpp) without the game |
| [test\_disccopy.cpp](#test_disccopycpp) | gt5\_disccopy.cpp: the answer to "copy this file?", and the mark in the game's folder. |
| [test\_driven.cpp](#test_drivencpp) | Does the player drive (src/gt5\_driven.h)? Made-up races, an update of the driver every 60th of a second. |
| [test\_endurance.cpp](#test_endurancecpp) | How long the career's races are: GT5\_RACE\_LAPS (src/gt5\_modevents.cpp \[laps\]) and GT5\_ENDURANCE (src/gt5\_endurance.cpp). |
| [test\_engineer.cpp](#test_engineercpp) | The race engineer (src/gt5\_engineer.h) through whole races without the game: a road with a hairpin and a crossing, cars of known pace, so every gap is known. |
| [test\_extradetail.cpp](#test_extradetailcpp) | Extra detail without the game. Three parts: the rule (gt5\_extradetail.h) on made-up PCs; gt5\_carlod.cpp itself on real executables given as arguments |
| [test\_framerate.cpp](#test_frameratecpp) | gt5\_framerate.cpp without the game: the search on a real executable given as argument, what the beat does to the number, and the wrappers of the script native ... |
| [test\_function\_table.c](#test_function_tablec) | The lifted code's list of functions, for tests that run a finder on an executable without the lifted code (test\_extradetail.cpp): filled at run time. |
| [test\_ghostrace.cpp](#test_ghostracecpp) | "Race the ghosts" (src/gt5\_ghostlap.h, src/gt5\_ghostrace.cpp) without the game |
| [test\_governor.cpp](#test_governorcpp) | Automatic detail (src/gt5\_governor.cpp) against PCs made of numbers: how many pictures a second each makes at each step, and how fast the race runs on it. |
| [test\_guestcopy.cpp](#test_guestcopycpp) | The game's memcpy (src/gt5\_guestcopy.cpp) without the game, with the runtime's real reservation code (spu\_coherency.c) |
| [test\_highfps.cpp](#test_highfpscpp) | Frame rate above 60 (gt5\_highfps.cpp) without the game: - the arithmetic by itself (gt5\_highfps.h); - with an executable given |
| [test\_hudlay.cpp](#test_hudlaycpp) | The race display's places: "Reset all" can be undone (gt5\_hud\_layout.cpp). Settings are a map here. |
| [test\_huge\_code.c](#test_huge_codec) | The test of huge\_code.c: 160 MB of code, one small function somewhere on each 4 KB page. |
| [test\_idlerate.cpp](#test_idleratecpp) | gt5\_idlerate.cpp on Linux, without the game: with GT5\_BACKGROUND=1 the game is asked to run at 30 fps once its window has lost the keyboard (SDL's own note of ... |
| [test\_jobwait.cpp](#test_jobwaitcpp) | The game's waits for a single SPU job (src/gt5\_jobwait.cpp) without the game. |
| [test\_lapline.cpp](#test_laplinecpp) | The lap lines (src/gt5\_lapline.cpp) on a made-up track: laps driven 60 updates a second, as gt5\_telemetry.cpp hands them over, and the files read back by a ... |
| [test\_league.cpp](#test_leaguecpp) | The ranked race's measuring (src/gt5\_league.h) on a made-up track |
| [test\_league\_file.cpp](#test_league_filecpp) | The league's files in the game (src/gt5\_league.cpp): race.txt taken up, the room's settings, the word to the others, the report at the end, the next race while ... |
| [test\_listwait.cpp](#test_listwaitcpp) | The game's wait for its SPU job list (src/gt5\_listwait.cpp) without the game |
| [test\_loadwait.cpp](#test_loadwaitcpp) | gt5\_loadwait.cpp without the game: what it finds in a real executable given as argument, and what its wraps do around stand-in functions (looks and sleeps, the ... |
| [test\_memgfx.cpp](#test_memgfxcpp) | Does the game know a place for all of its graphics memory? |
| [test\_memroom.cpp](#test_memroomcpp) | The sizes of the game's memories (src/gt5\_memroom.cpp) without the game, on a real executable. Build |
| [test\_memwatch.cpp](#test_memwatchcpp) | The game's own allocators, run from its executable, with the watch and the net (src/gt5\_memwatch.cpp) and the larger heap (src/gt5\_memroom.cpp) on them. |
| [test\_menu\_host.h](#test_menu_hosth) | The in-game menu on a real Vulkan device without the game and without a window (SDL's "dummy" video driver), for test\_menu\_sdl.cpp and test\_menu\_pages.cpp |
| [test\_menu\_pages.cpp](#test_menu_pagescpp) | Pictures of everything the in-game menu can show, in every language, at one size, and a check that no text was cut and nothing lies outside its place. |
| [test\_menu\_rows.cpp](#test_menu_rowscpp) | The rows of the F1 menu (src/menu/gt5\_menu\_rows.cpp) without the game and without a picture: which are there, what they say, what a press writes. Build |
| [test\_menu\_sdl.cpp](#test_menu_sdlcpp) | The in-game menu as the Linux build has it, on a real Vulkan device, without the game |
| [test\_menu\_stubs.h](#test_menu_stubsh) | The parts of the game the in-game menu's pages ask, for test\_menu\_sdl.cpp: everything is found, so every row shows; nobody drives. |
| [test\_menuclock.cpp](#test_menuclockcpp) | The menus' own clock (gt5\_menuclock.cpp) without the game: - the arithmetic by itself (gt5\_menuclock.h); - with an executable given |
| [test\_menufill.cpp](#test_menufillcpp) | The menus out to the edges of a wide picture (gt5\_menufill.cpp) without the game |
| [test\_moments.cpp](#test_momentscpp) | Without the game: which moments of a made-up race become clips (gt5\_moments.h), and cutting pieces out of a transport stream (menu/gt5\_rec\_ring.h). Build |
| [test\_moves.cpp](#test_movescpp) | The record of what moves in a race (gt5\_moves.cpp, ps3recomp's rsx\_moves.h and .c) without the game |
| [test\_nearparts.cpp](#test_nearpartscpp) | Src/gt5\_nearparts.cpp on a made-up track in a made-up memory. With a name |
| [test\_onegame.c](#test_onegamec) | The "game" of test\_onegame.sh: src/gt5\_onegame.c is linked in as it is and runs before this. |
| [test\_onegame.sh](#test_onegamesh) | One game per install: play.sh as it is and src/gt5\_onegame.c as it is, with a program that only waits in the game's place |
| [test\_openroof.cpp](#test_openroofcpp) | Src/gt5\_openroof.h without the game: which cars, what is made, what is left alone, what stays behind. Build |
| [test\_owncar.cpp](#test_owncarcpp) | A car of the player's own in the game's car database (src/gt5\_owncar.h), on a small made-up database |
| [test\_owncar\_program.cpp](#test_owncar_programcpp) | Makers of the players' own in the lists of the game's program (src/gt5\_owncar.h, find\_program and put\_makers). |
| [test\_owncar\_save.cpp](#test_owncar_savecpp) | Own cars and the save (src/gt5\_owncar\_save.h), on made-up saves |
| [test\_owncore.cpp](#test_owncorecpp) | Which core is given to the drawing thread, the on/off comparison against made-up frame rates, and on a machine with four fast cores with two logical processors ... |
| [test\_padtime.cpp](#test_padtimecpp) | gt5\_padtime.cpp without the game: the search on real executables given as arguments, and the rule on made-up PCs. Build |
| [test\_party.cpp](#test_partycpp) | The party games' rules on made-up drives (src/gt5\_party.h) |
| [test\_party\_room.cpp](#test_party_roomcpp) | A game of Tag between three copies of the port's own code (src/gt5\_room.cpp, src/gt5\_party.cpp), each its own program with its own address on this PC ... |
| [test\_passcard.cpp](#test_passcardcpp) | gt5\_passcard.cpp without the game: when a change of places is an overtake, the cards one after the other, what it finds in a real executable given as argument ... |
| [test\_paused\_view.cpp](#test_paused_viewcpp) | The camera's changes shown while the race is paused (src/gt5\_paused\_view.h), with made-up cameras. |
| [test\_png.cpp](#test_pngcpp) | Src/menu/gt5\_png.cpp: pictures of many sizes and kinds written, unpacked by another program's code (stb\_image) and compared bit for bit |
| [test\_pspcars.cpp](#test_pspcarscpp) | GT5\_PSP\_CARS (src/gt5\_pspcars.cpp): the number in the game's script, changed as the script is read. Without the game. |
| [test\_purecall.cpp](#test_purecallcpp) | gt5\_purecall.cpp: the call does nothing and is noted; a tight loop, and GT5\_PURE\_CALL=0, end the game. |
| [test\_racefacts.cpp](#test_racefactscpp) | The numbers the port goes by in a race, against the game's own code, for each release of the game |
| [test\_racelook.cpp](#test_racelookcpp) | What the port reads of a race (src/gt5\_telemetry.cpp) against the game's own answers, for each release of the game. |
| [test\_racesave.cpp](#test_racesavecpp) | Src/gt5\_racesave.cpp itself (and gt5\_rewind.cpp, whose hook it hangs on) with a made-up game around it |
| [test\_rain.cpp](#test_raincpp) | Rain on any track (src/gt5\_rain.cpp) on made-up races, without the game |
| [test\_reflectturns.cpp](#test_reflectturnscpp) | gt5\_reflectturns.h on made-up races: which faces of the cars' reflections are drawn when. |
| [test\_replay\_read.cpp](#test_replay_readcpp) | Src/gt5\_replay\_read.h against the game's own replay reader: both walk over the same made-up bits, part by part |
| [test\_replayend.cpp](#test_replayendcpp) | gt5\_replayend.cpp: a replay whose recording can't be read stands at its last good step, with the cars' state as it was then, isn't read any further (the next ... |
| [test\_rewind.cpp](#test_rewindcpp) | Src/gt5\_rewind\_core.h and gt5\_rewind\_heap.h without the game |
| [test\_rewind\_heap.h](#test_rewind_heaph) | A made-up heap laid out like the game's own (runs of 8 KB pages, slabs with a bit for each free piece) and classes with names, for test\_rewind.cpp and ... |
| [test\_rewind\_parts.cpp](#test_rewind_partscpp) | What the port keeps of a race outside the game's memory goes back with it |
| [test\_rewind\_race.cpp](#test_rewind_racecpp) | Src/gt5\_rewind.cpp itself with a made-up game around it |
| [test\_rigscene.cpp](#test_rigscenecpp) | The test robot's scene lines (src/gt5\_rigscene.h): what a line asks for, the race held at a tick, the random numbers. No game. |
| [test\_ringwait.cpp](#test_ringwaitcpp) | The car program's wait for room in its output ring (src/gt5\_ringwait.cpp) without the game |
| [test\_rival.cpp](#test_rivalcpp) | The opponents' drivers (src/gt5\_rival\_driver.h, gt5\_rival\_track.h, gt5\_rival\_people.h) on a made-up track, with plain cars |
| [test\_rival\_track.h](#test_rival_trackh) | A made-up track in the blocks the game keeps one in, and a plain car, for test\_rival.cpp and test\_rewind\_parts.cpp. Before it |
| [test\_room.cpp](#test_roomcpp) | The players' cards without the game and without a network (src/gt5\_room.h, src/gt5\_room.cpp) |
| [test\_roundtrees.cpp](#test_roundtreescpp) | "Round trees" (src/gt5\_roundtrees.h, src/gt5\_roundtrees.cpp) without the game |
| [test\_rules.cpp](#test_rulescpp) | Race rules from mods without the game: the language (src/gt5\_rules.h), and what runs them (src/gt5\_rules.cpp) on a race that is made up here. Build |
| [test\_scenery.cpp](#test_scenerycpp) | The game's own loader for the models along a track, run from its executable over a made-up track, with and without src/gt5\_scenery.cpp. |
| [test\_shaderahead.cpp](#test_shaderaheadcpp) | The programs of a file the game loads (src/gt5\_shaderahead.cpp) on the game's own executables, without the game |
| [test\_shadowgrid.cpp](#test_shadowgridcpp) | gt5\_shadowgrid.h on made-up cameras: a layer fitted as the game does it, put on the grid, then - everything the game's layer covered is still in it |
| [test\_shortcuts.cpp](#test_shortcutscpp) | Src/menu/gt5\_shortcuts.h without the game: what a press of Select and a button does, and what the game sees of it. Build |
| [test\_showcar.cpp](#test_showcarcpp) | The engines of the cars on show in the menus (GT5\_REVS, src/gt5\_showcar.cpp) without the game and without a sound |
| [test\_shutter.cpp](#test_shuttercpp) | A photo's shutter time (src/gt5\_shutter.h, .cpp) without the game: - the moments of a photo's pictures |
| [test\_skept\_dear.cpp](#test_skept_dearcpp) | Which kept models are worth keeping (src/native/skept\_dear.h), on its own |
| [test\_skept\_seen.cpp](#test_skept_seencpp) | Is a part there to stay (src/native/skept\_seen.h)? The same keys are asked for in every picture, as the parts of a full race are, in another order each time ... |
| [test\_skin.cpp](#test_skincpp) | Sharper pictures for the cars of the older games (gt5\_skin\*.h, gt5\_skincar.cpp, the runtime's rsx\_texmade.c), without the game |
| [test\_smoke.cpp](#test_smokecpp) | gt5\_smoke.cpp without the game, on real executables: is the smoke's draw call and the track's number found, are the numbers around it the ones the comment ... |
| [test\_splitbots.cpp](#test_splitbotscpp) | The change to the split-screen race's script (src/gt5\_splitbots.h) on a small script of its own, run by a small machine for such scripts |
| [test\_spu\_prof.sh](#test_spu_profsh) | The branch counts of the SPU jobs (src/native/spu\_prof.py, cmake/spu\_prof.cmake) with this system's clang, CMake and Python |
| [test\_squeeze.cpp](#test_squeezecpp) | When is the game squeezed onto a few processors (numbers of players' logs), how long are the job threads spread out, where to |
| [test\_stdmirrors.cpp](#test_stdmirrorscpp) | The door mirrors' housings of the standard cars with a borrowed cockpit (src/gt5\_stdcockpit.cpp), without the game |
| [test\_steadyview.cpp](#test_steadyviewcpp) | The cockpit's steady view (src/gt5\_steadyview.h) on made-up roads, without the game: g++ -O1 test\_steadyview.cpp && ./a.out |
| [test\_stepblend.cpp](#test_stepblendcpp) | Cones, boards and the race display's needles above 60 pictures a second (gt5\_stepblend.cpp), on the game's own code |
| [test\_stillpicture.cpp](#test_stillpicturecpp) | gt5\_stillpicture.cpp on real executables given as arguments |
| [test\_threadstats.cpp](#test_threadstatscpp) | The \[threads\] line on Linux (src/gt5\_threadstats.cpp): one busy SPU thread, one sleeping game thread, one without a name of its own. |
| [test\_timeline.cpp](#test_timelinecpp) | The \[tl\] lines (src/gt5\_timeline.cpp) and the marks they come from, on their own |
| [test\_trees.cpp](#test_treescpp) | gt5\_trees.cpp without the game, on real executables: are the trees' draw call and its places found, what distance does the draw call see at each step, and on ... |
| [test\_triple.cpp](#test_triplecpp) | The three screens round the player (gt5\_triple.cpp, the runtime's rsx\_eyes.c) without the game and without a picture |
| [test\_tyrehook.cpp](#test_tyrehookcpp) | The tyres that live in the game's own memory (src/gt5\_tyres.cpp), on made-up cars, without the game: off means not one byte changes |
| [test\_tyres.cpp](#test_tyrescpp) | What a tyre goes through (src/gt5\_tyre\_model.h) and the rubber on the road (src/gt5\_tyre\_road.h) without the game |
| [test\_unpack.cpp](#test_unpackcpp) | The PC's unpacker (gt5\_inflate.h) and the two places where it takes the game's (gt5\_unpack.cpp), without the game. |
| [test\_volread.cpp](#test_volreadcpp) | The reader of the game's car database (src/gt5\_volread.cpp) with what uses it (src/gt5\_carstats.cpp, src/gt5\_grip.cpp), on Linux and Windows |
| [test\_wet.cpp](#test_wetcpp) | "Puddles and wet roads" (src/gt5\_wet\_rule.h, src/gt5\_wet.cpp) without the game |
| [thread\_stack.c](#thread_stackc) | Linux only: thread stacks that are too small for this program get a second try with a bigger one. |
| [play.sh](#playsh) | Gran Turismo 5 recomp on Linux: the game with your files in this folder (what play.bat does on Windows). Build it first with setup.sh in the folder above. |
| [setup.sh](#setupsh) | Set up and build GT5 Recomp on Linux with one command. Run it from the gt5-recomp folder: bash setup.sh Run it as often as you like |

## check_build.sh

[GT5/linux/check\_build.sh](../../GT5/linux/check_build.sh), 692 lines

The Linux build checked without the game: GT5's hand-written sources (GT5/src, the boot scaffold) and the ps3recomp runtime compiled by the Linux compiler and linked, with the runtime's smoke title standing in for the lifted game code (GT5\_CHECK\_ONLY in GT5/linux/CMakeLists.txt). No game files are needed and nothing comes out to play. The share repository runs this on every push (.github/workflows/linux-build.yml), so a break like GitHub \#97 (a source only the Windows list had) or \#112 (a function only the Windows build defines) shows there, not at a player's setup.

bash GT5/linux/check\_build.sh \[build folder\] (default GT5/build-check; safe to run again)

- [`fail()`](../../GT5/linux/check_build.sh#L23)
- [`have()`](../../GT5/linux/check_build.sh#L24)
- [`bad()`](../../GT5/linux/check_build.sh#L109)
- [`unit()`](../../GT5/linux/check_build.sh#L110)

## deck_gpu.sh

[GT5/linux/deck\_gpu.sh](../../GT5/linux/deck_gpu.sh), 130 lines

Steam Deck: a fixed graphics clock while the game runs (GT5\_DECK\_GPU\_CLOCK, MHz; play.sh starts this next to the game). deck\_gpu.sh \<MHz\> \<process id of the game\> deck\_gpu.sh back the game is closing: what the first one set goes back to Auto now (PS3\_AT\_EXIT) deck\_gpu.sh \<MHz\> \<process id\> host the first one, started on the Deck itself (below) On Auto the Deck's graphics chip can stay at 200 MHz during a race, because the game keeps the processor far busier than the graphics chip: AlexWooz read 14.0 frames a second that way and 17.6 at a fixed 1100 MHz (GitHub \#44). This is what Quick Access \> Performance \> Manual GPU Clock does, through SteamOS' own command (steamosctl), as the user, no password. - Only when the clock is on Auto. A clock or level somebody set stays; when it is put on Auto later, that is taken.

In the log: `[deck-gpu]`

- [`say()`](../../GT5/linux/deck_gpu.sh#L25)
- [`on_host()`](../../GT5/linux/deck_gpu.sh#L40)
- [`level()`](../../GT5/linux/deck_gpu.sh#L49)
- [`clock()`](../../GT5/linux/deck_gpu.sh#L50)
- [`put()`](../../GT5/linux/deck_gpu.sh#L51)
- [`back()`](../../GT5/linux/deck_gpu.sh#L54)
- [`mine()`](../../GT5/linux/deck_gpu.sh#L59)
- [`done_by_game()`](../../GT5/linux/deck_gpu.sh#L78)
- [`take()`](../../GT5/linux/deck_gpu.sh#L79)

## huge_code.c

[GT5/linux/huge\_code.c](../../GT5/linux/huge_code.c), 129 lines, tried by [test\_huge\_code.c](../../GT5/linux/test_huge_code.c)

Linux only: the program's own code on 2 MB pages.

The converted game is about 200 MB of machine code, and a frame runs through parts of it all over. On the usual 4 KB pages the processor keeps looking up where a page is (its list for code holds 512 to 2048 pages, 2 to 8 MB). On 2 MB pages the same list covers all of it. Linux doesn't use them for a program's file by itself, so at start, before any other thread runs, the code is copied into memory that asks for 2 MB pages, and that memory is put in the code's place in one step (mremap): the same bytes at the same addresses.

GT5\_HUGE\_CODE=0 leaves everything as it is. So does any step that fails before the last one. It costs as much memory as the code is big. One log line says what it did. A profiler (perf) can't name the functions any more.

In the log: `[huge-code]`

- [`hc_own_code(struct dl_phdr_info* i, size_t size, void* out)`](../../GT5/linux/huge_code.c#L31): the program itself is the first one named; its largest part that can be run and not written
- [`hc_big_bytes(uintptr_t lo, uintptr_t hi)`](../../GT5/linux/huge_code.c#L46): how much of \[lo, hi) is on 2 MB pages now, in bytes
- [`hc_never(void)`](../../GT5/linux/huge_code.c#L62)
- [`hc_short_of_memory(size_t n)`](../../GT5/linux/huge_code.c#L73): 2 GB have to stay free besides the copy (kB; 0: not known)
- [`hc_move(hc_range* r, const char** why)`](../../GT5/linux/huge_code.c#L86): 1: the code is on the new pages; 0: left as it was, \*why says why

## ppc_run.h

[GT5/linux/ppc\_run.h](../../GT5/linux/ppc_run.h), 247 lines

Runs functions of the game's executable, one instruction after the other, for tests without the game. One thread, plain integer and floating point code, no vectors. From the interpreter in test\_menuclock.cpp; here calls go into the functions they name. PPC\_VECTORS defined before it: with the vectors of ppc\_vec.h. The test provides: vm\_base (4 GB of guest memory that is there when touched), ppc\_enter (true: it has done the call itself) and ppc\_syscall (r11 its number).

- [`rd(uint32_t ea)`](../../GT5/linux/ppc_run.h#L15)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/ppc_run.h#L16)
- [`rf(uint32_t ea)`](../../GT5/linux/ppc_run.h#L17)
- [`wf(uint32_t ea, double d)`](../../GT5/linux/ppc_run.h#L18)
- [`ppc_call(uint32_t to, ppu_context* c)`](../../GT5/linux/ppc_run.h#L21)
- [`rot(uint64_t v, unsigned n)`](../../GT5/linux/ppc_run.h#L22)
- [`mask64(unsigned b, unsigned e)`](../../GT5/linux/ppc_run.h#L23)
- [`dbl(uint64_t u)`](../../GT5/linux/ppc_run.h#L28)
- [`raw(double d)`](../../GT5/linux/ppc_run.h#L29)
- [`ppc_vec(uint32_t, uint32_t, ppu_context*)`](../../GT5/linux/ppc_run.h#L34)
- [`ppc_run(uint32_t pc, ppu_context* c)`](../../GT5/linux/ppc_run.h#L37)

## ppc_vec.h

[GT5/linux/ppc\_vec.h](../../GT5/linux/ppc_vec.h), 59 lines

Vectors for ppc\_run.h's interpreter: define PPC\_VECTORS before ppc\_run.h. The instructions the game's replay reader uses (test\_replay\_read.cpp), no more. The estimates (vrefp, vrsqrtefp) are worked out exactly here: the game's own refining steps come to the same numbers from either.

- [`v_u(int r, int i)`](../../GT5/linux/ppc_vec.h#L6)
- [`v_su(int r, int i, uint32_t u)`](../../GT5/linux/ppc_vec.h#L7)
- [`v_f(int r, int i)`](../../GT5/linux/ppc_vec.h#L8)
- [`v_sf(int r, int i, float f)`](../../GT5/linux/ppc_vec.h#L9)
- [`ppc_vec(uint32_t w, uint32_t ix, ppu_context* c)`](../../GT5/linux/ppc_vec.h#L11)

## test_auto.cpp

[GT5/linux/test\_auto.cpp](../../GT5/linux/test_auto.cpp), 372 lines

What is on Automatic and goes by earlier races (gt5\_auto.h and .cpp) without the game: the rule on made-up PCs and evenings, what is kept between sessions, the place where a track's loading starts on a real executable, and the driver. Run it in a folder of its own: it writes scratch/measured\_pc.txt there. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include -I\<runtime\>/libs/video test\_auto.cpp ../src/gt5\_find.cpp test\_function\_table.o (test\_function\_table.c, as C); run: test\_auto \[EBOOT.elf\]. Exit 0 = all right.

Settings: `GT5_SMOKE_FULL`, `LD_REFLECTIONS`, `LD_RES_FILL`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_DETAIL_DIST`

- [`check(const char* what, bool ok, double got)`](../../GT5/linux/test_auto.cpp#L13)
- [`ppu_register_function(uint64_t at, void (*fn)(ppu_context*))`](../../GT5/linux/test_auto.cpp#L32)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_auto.cpp#L33)
- [`gt5_setting_str(const char* k, char* out, size_t n)`](../../GT5/linux/test_auto.cpp#L35)
- [`gt5_setting_is(const char* k, const char* v)`](../../GT5/linux/test_auto.cpp#L36)
- [`gt5_setting_float(const char* k, double d)`](../../GT5/linux/test_auto.cpp#L37)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_auto.cpp#L38)
- [`gt5_governor_step(void)`](../../GT5/linux/test_auto.cpp#L39)
- [`rsx_refl_choice(const char* v)`](../../GT5/linux/test_auto.cpp#L40)
- [`rsx_auto_quality_set(int a, int b)`](../../GT5/linux/test_auto.cpp#L41)
- [`rsx_auto_aniso_set(int v)`](../../GT5/linux/test_auto.cpp#L42)
- [`rsx_smoke_whole_set(int v)`](../../GT5/linux/test_auto.cpp#L43)
- [`rsx_finer_set(int v)`](../../GT5/linux/test_auto.cpp#L44)
- [`rsx_finer_auto(void)`](../../GT5/linux/test_auto.cpp#L45)
- [`rsx_auto_quality_asked(void)`](../../GT5/linux/test_auto.cpp#L46)
- [`rsx_auto_shadows(void)`](../../GT5/linux/test_auto.cpp#L47)
- [`rsx_auto_reflections(void)`](../../GT5/linux/test_auto.cpp#L48)
- [`rsx_auto_res_on(void)`](../../GT5/linux/test_auto.cpp#L50)
- [`rsx_auto_res_most(void)`](../../GT5/linux/test_auto.cpp#L51)
- [`rsx_auto_res_window(void)`](../../GT5/linux/test_auto.cpp#L52)
- [`rsx_auto_res_top(void)`](../../GT5/linux/test_auto.cpp#L53)
- [`rsx_auto_res_set(int l)`](../../GT5/linux/test_auto.cpp#L54)
- [`rsx_card_known(char* n, size_t c, unsigned* mb, int* shared)`](../../GT5/linux/test_auto.cpp#L55)
- [`rsx_full_size_set(int r)`](../../GT5/linux/test_auto.cpp#L56)
- [`rsx_full_size_seen(float s)`](../../GT5/linux/test_auto.cpp#L57)
- [`rsx_full_size_share(void)`](../../GT5/linux/test_auto.cpp#L58)
- [`rsx_high_rate_stop(void)`](../../GT5/linux/test_auto.cpp#L59)
- [`u()`](../../GT5/linux/test_auto.cpp#L64)
- [`second(const R& r, double card, double loop, double hz, double slower)`](../../GT5/linux/test_auto.cpp#L66)
- [`race(R& r, double card, double loop, double hz, double slower = 1.0, double hitches = 0.0)`](../../GT5/linux/test_auto.cpp#L71)
- [`pc(int klass, int window, int guess = 1080)`](../../GT5/linux/test_auto.cpp#L80)
- [`be(const unsigned char* p)`](../../GT5/linux/test_auto.cpp#L87)
- [`after(void*)`](../../GT5/linux/test_auto.cpp#L89)
- [`game_load(void*)`](../../GT5/linux/test_auto.cpp#L90)
- [`rules()`](../../GT5/linux/test_auto.cpp#L92)
- [`main(int argc, char** argv)`](../../GT5/linux/test_auto.cpp#L266)

## test_autorate.cpp

[GT5/linux/test\_autorate.cpp](../../GT5/linux/test_autorate.cpp), 132 lines

Frame rate on Automatic (gt5\_autorate.cpp) without the game: the screen's own rate from the first look on, and what makes it less. Run it in a folder of its own. Build: clang++ -std=c++17 -I../src test\_autorate.cpp; exit 0 = all right.

- [`check(const char* what, bool ok, double got)`](../../GT5/linux/test_autorate.cpp#L12)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_autorate.cpp#L23)
- [`gt5_highfps_serial(void)`](../../GT5/linux/test_autorate.cpp#L24)
- [`gt5_highfps_late(void)`](../../GT5/linux/test_autorate.cpp#L25)
- [`gt5_highfps_hold(int at60)`](../../GT5/linux/test_autorate.cpp#L26)
- [`gt5_cool_level(void)`](../../GT5/linux/test_autorate.cpp#L27)
- [`rsx_high_rate_auto(void)`](../../GT5/linux/test_autorate.cpp#L28)
- [`rsx_high_rate_auto_set(int a)`](../../GT5/linux/test_autorate.cpp#L29)
- [`rsx_high_rate_screen_read(int* a, int* b)`](../../GT5/linux/test_autorate.cpp#L30)
- [`rsx_frame_rate_net_talks(void)`](../../GT5/linux/test_autorate.cpp#L31)
- [`after(int beats = 15)`](../../GT5/linux/test_autorate.cpp#L33)
- [`main()`](../../GT5/linux/test_autorate.cpp#L35)

## test_black_video.cpp

[GT5/linux/test\_black\_video.cpp](../../GT5/linux/test_black_video.cpp), 55 lines

The phone dashboard's video (src/gt5\_black\_video.h): the file hangs together. With a name it is written out, to be looked at with ffprobe or a browser. clang++ -std=c++17 -O2 -I../src test\_black\_video.cpp -o test\_black\_video && ./test\_black\_video \[file.mp4\]

- [`check(const char* what, bool ok)`](../../GT5/linux/test_black_video.cpp#L12)
- [`rd(const std::string& s, size_t at)`](../../GT5/linux/test_black_video.cpp#L14)
- [`boxes(const std::string& s, size_t at, size_t end, std::string* names, uint32_t starts[2], ...)`](../../GT5/linux/test_black_video.cpp#L17): The boxes from `at` to `end` fill it exactly; the tables that say where the pictures and the sound start go to `starts`.
- [`main(int argc, char** argv)`](../../GT5/linux/test_black_video.cpp#L34)

## test_bumps.cpp

[GT5/linux/test\_bumps.cpp](../../GT5/linux/test_bumps.cpp), 77 lines

Stronger bumps (src/gt5\_bumps.h) with made-up drives, without the game: a good road, a kerb under one wheel, a wall, a gear change, at every strength. Build and run: g++ -std=c++17 -O1 test\_bumps.cpp && ./a.out Exit 0 = all right.

- [`check(bool ok, const char* what)`](../../GT5/linux/test_bumps.cpp#L9)
- [`drive(What w, float strength)`](../../GT5/linux/test_bumps.cpp#L15): Six seconds, 60 updates a second; it happens after three.
- [`main()`](../../GT5/linux/test_bumps.cpp#L46)

## test_busy.cpp

[GT5/linux/test\_busy.cpp](../../GT5/linux/test_busy.cpp), 197 lines

The \[busy\] lines (src/gt5\_busy.cpp), on their own: a thread that never leaves one "converted" function, called through two frames on a made-up game stack, has to be found there; of three threads for SPU jobs, one in a function of the port's own, one in a converted SPU program and one asleep, the lines have to have both names, the program's and "waiting"; the last two run a job, whose own line has to say how much of it was its own code and which function it waited in; the drawing thread works, copies with a library's function and sleeps, and each has to be found with its caller. Linux: check\_build.sh. Windows: clang-cl /std:c++20 /O2 -I \<runtime\>/include -I \<runtime\>/runtime/ppu -I \<runtime\>/runtime/syscalls -I \<runtime\>/runtime/spu test\_busy.cpp ../src/gt5\_busy.cpp ../src/gt5\_names.cpp ../src/gt5\_timeline.cpp /link /MAP

In the log: `[busy]`

- [`spurs_run_totals(unsigned long long out[6])`](../../GT5/linux/test_busy.cpp#L37)
- [`spurs_run_nojob(void)`](../../GT5/linux/test_busy.cpp#L38)
- [`spu_wwsprof_window(int on)`](../../GT5/linux/test_busy.cpp#L39)
- [`spu_wwsprof_job_of(unsigned long t)`](../../GT5/linux/test_busy.cpp#L40)
- [`ppu_prof_resolve_host(void* p)`](../../GT5/linux/test_busy.cpp#L80): as ppu\_loader.cpp's: the last function at or before it
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_busy.cpp#L93)
- [`put64(uint32_t a, uint64_t v)`](../../GT5/linux/test_busy.cpp#L95)
- [`main()`](../../GT5/linux/test_busy.cpp#L97)

## test_carahead.c

[GT5/linux/test\_carahead.c](../../GT5/linux/test_carahead.c), 482 lines

Car jobs of the next picture while this one is still being drawn (src/gt5\_carahead.cpp, src/native/native\_j75BFE68A.c), without the game.

Settings: `GT5_CAR_AHEAD`

- [`ps3_ms_now(void)`](../../GT5/linux/test_carahead.c#L29)
- [`ps3_ww_report_inline(uint32_t a, uint64_t v, int w)`](../../GT5/linux/test_carahead.c#L30)
- [`ppu_resv_break_store(uint64_t ea)`](../../GT5/linux/test_carahead.c#L31)
- [`ppu_resv_break_line(uint32_t line)`](../../GT5/linux/test_carahead.c#L32)
- [`sys_event_queue_cancel_by_id(u32 id)`](../../GT5/linux/test_carahead.c#L33)
- [`sys_event_queue_uncancel_by_id(u32 id)`](../../GT5/linux/test_carahead.c#L34)
- [`gt5_cool_level(void)`](../../GT5/linux/test_carahead.c#L35)
- [`ps3_ab_on(const char* what)`](../../GT5/linux/test_carahead.c#L38)
- [`opt(const char* name)`](../../GT5/linux/test_carahead.c#L50)
- [`now_us(void)`](../../GT5/linux/test_carahead.c#L72)
- [`busy_us(double us)`](../../GT5/linux/test_carahead.c#L77)
- [`rnd(uint32_t* s)`](../../GT5/linux/test_carahead.c#L78)
- [`state(void)`](../../GT5/linux/test_carahead.c#L96)
- [`nap(void)`](../../GT5/linux/test_carahead.c#L117): every wait goes through here: no run lasts longer than 20 s, whatever stands
- [`raw16(uint32_t a, uint32_t v)`](../../GT5/linux/test_carahead.c#L124): Under a line's lock: past the runtime's stores, which take that lock themselves for a reserved line.
- [`raw32(uint32_t a, uint32_t v)`](../../GT5/linux/test_carahead.c#L125)
- [`pattern(uint32_t picture, uint32_t i, uint32_t k)`](../../GT5/linux/test_carahead.c#L128): the job
- [`count_down(uint32_t at)`](../../GT5/linux/test_carahead.c#L129): a job's end: "this part has one less to do"
- [`the_job(spu_context* c)`](../../GT5/linux/test_carahead.c#L136)
- [`release(uint32_t ea, uint32_t value)`](../../GT5/linux/test_carahead.c#L184): the drawing
- [`wrong(const char* what, uint32_t picture, int i)`](../../GT5/linux/test_carahead.c#L185)
- [`draw(LPVOID arg)`](../../GT5/linux/test_carahead.c#L189)
- [`put_entry(uint32_t a, uint32_t i, uint32_t kind, uint32_t arg)`](../../GT5/linux/test_carahead.c#L235): the game
- [`lowest(uint32_t a)`](../../GT5/linux/test_carahead.c#L241)
- [`wait_list(uint32_t a, const char* why)`](../../GT5/linux/test_carahead.c#L251)
- [`ready(uint32_t n)`](../../GT5/linux/test_carahead.c#L258)
- [`design(uint32_t n, uint32_t* seed)`](../../GT5/linux/test_carahead.c#L261): the list of picture n, without its entries
- [`write_list(uint32_t n, uint32_t* seed, int from, int step)`](../../GT5/linux/test_carahead.c#L295): entries from, from + step, ..
- [`build(uint32_t n, uint32_t* seed, int late)`](../../GT5/linux/test_carahead.c#L316): The builders' part, from this thread: the entries come in a mixed order, the gate opens while some are still missing.
- [`reset_records(uint32_t set)`](../../GT5/linux/test_carahead.c#L325)
- [`start_list(uint32_t a)`](../../GT5/linux/test_carahead.c#L329)
- [`make_set(uint32_t k)`](../../GT5/linux/test_carahead.c#L346): as the game's constructor: the numbers it is given, and the records of six workers
- [`heap_size(void)`](../../GT5/linux/test_carahead.c#L368)
- [`gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how)`](../../GT5/linux/test_carahead.c#L369)
- [`ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, ...)`](../../GT5/linux/test_carahead.c#L370)
- [`main(int argc, char** argv)`](../../GT5/linux/test_carahead.c#L379)

## test_career.cpp

[GT5/linux/test\_career.cpp](../../GT5/linux/test_career.cpp), 228 lines

The career races (src/gt5\_career.h): the mark a race carries, what is written down of a drive, which race is next. clang++ -std=c++17 -O2 -I../src test\_career.cpp -o test\_career

- [`check(const char* what, bool ok)`](../../GT5/linux/test_career.cpp#L10)
- [`kept(int v)`](../../GT5/linux/test_career.cpp#L13): A time as the game keeps it: eight bits, and how often they are doubled.
- [`words(int total, int sec1, int sec2, uint32_t* a, uint32_t* b)`](../../GT5/linux/test_career.cpp#L14)
- [`Drive::look(uint32_t key, int lap, uint32_t ms, bool hands, bool finished = false, int pos = 2, ...)`](../../GT5/linux/test_career.cpp#L24)
- [`Drive::lap(uint32_t key, int n, uint32_t from, uint32_t to, bool hands)`](../../GT5/linux/test_career.cpp#L31)
- [`main()`](../../GT5/linux/test_career.cpp#L36)

## test_carpower.cpp

[GT5/linux/test\_carpower.cpp](../../GT5/linux/test_carpower.cpp), 282 lines

Engines stronger than the game's 16-bit torque curve (src/gt5\_carstats.cpp, \[bigcurve\]): a mod.json and a small car database of its own go through the real module; the game's own code, run from its executable, copies each row into a car's data, sets the engine up and works out the power it shows. No game, no window. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_carpower.cpp ../src/gt5\_carstats.cpp ../src/gt5\_find.cpp Run: test\_carpower EBOOT.elf, and once more with "nohook" after it (a build without the set-up's wrap). Exit 0 = all right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_carpower.cpp#L25)
- [`gt5_volread_specdb(Got got, unsigned)`](../../GT5/linux/test_carpower.cpp#L26)
- [`gt5_volread_specdb_more(int)`](../../GT5/linux/test_carpower.cpp#L27)
- [`gt5_volread_files_line(char*, size_t)`](../../GT5/linux/test_carpower.cpp#L28)
- [`gt5_volread_pictures_there(const char*)`](../../GT5/linux/test_carpower.cpp#L29)
- [`gt5_modfiles_sound(unsigned)`](../../GT5/linux/test_carpower.cpp#L30)
- [`gt5_modfiles_count(void)`](../../GT5/linux/test_carpower.cpp#L31)
- [`gt5_grip_rows(const char**, int*, const char**, int)`](../../GT5/linux/test_carpower.cpp#L32)
- [`gt5_grip_now(void)`](../../GT5/linux/test_carpower.cpp#L33)
- [`check(const char* what, bool good)`](../../GT5/linux/test_carpower.cpp#L52)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_carpower.cpp#L54)
- [`ppc_syscall(ppu_context*)`](../../GT5/linux/test_carpower.cpp#L61)
- [`call(uint32_t code, std::vector<uint64_t> a)`](../../GT5/linux/test_carpower.cpp#L62)
- [`half16(uint32_t ea)`](../../GT5/linux/test_carpower.cpp#L69)
- [`put16(uint8_t* p, int v)`](../../GT5/linux/test_carpower.cpp#L70)
- [`engine(double ps, int points = 16, bool figures = true)`](../../GT5/linux/test_carpower.cpp#L76): a curve with its top in the middle, 1000 to 7000 rpm, and that much power
- [`w32(std::vector<uint8_t>* f, uint32_t v)`](../../GT5/linux/test_carpower.cpp#L91)
- [`table(const std::vector<Row>& rows)`](../../GT5/linux/test_carpower.cpp#L92)
- [`labels(const char* before, const char* after)`](../../GT5/linux/test_carpower.cpp#L100)
- [`engines()`](../../GT5/linux/test_carpower.cpp#L112)
- [`files(Got got)`](../../GT5/linux/test_carpower.cpp#L113)
- [`given(const std::string& name)`](../../GT5/linux/test_carpower.cpp#L124): the row as the game gets it: both hooks see it, one after the other
- [`run(const Row& row, int ratio = 0)`](../../GT5/linux/test_carpower.cpp#L138): ratio: an event's power limit, permille
- [`near_(double a, double b, double part = 0.001)`](../../GT5/linux/test_carpower.cpp#L161)
- [`shape(const Got1& a, const Got1& b)`](../../GT5/linux/test_carpower.cpp#L162): how far the two curves are from being each other's multiple
- [`touch(EXCEPTION_POINTERS* e)`](../../GT5/linux/test_carpower.cpp#L171)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_carpower.cpp#L177)
- [`main(int argc, char** argv)`](../../GT5/linux/test_carpower.cpp#L179)
- [`main()`](../../GT5/linux/test_carpower.cpp#L280)

## test_chat.cpp

[GT5/linux/test\_chat.cpp](../../GT5/linux/test_chat.cpp), 138 lines

The votes of a stream's chat (src/gt5\_chat\_votes.h) without the game and without a network: g++ -std=c++20 test\_chat.cpp && ./a.out

- [`check(bool ok, const char* what)`](../../GT5/linux/test_chat.cpp#L12)
- [`main()`](../../GT5/linux/test_chat.cpp#L18)

## test_chat_link.cpp

[GT5/linux/test\_chat\_link.cpp](../../GT5/linux/test_chat_link.cpp), 252 lines

The chat's votes from the server to the car (src/gt5\_chat.cpp, all of it) without the game and without Twitch: a made-up race here, a server on this PC beside it. scripts/tests/test\_chat\_link.py starts both; the lines this writes tell the server what to do. g++ -std=c++20 test\_chat\_link.cpp -o test\_chat\_link -ldl -lpthread (on Windows also with -DGT5\_CHAT\_OPENSSL) test\_chat\_link \<port\> \[libssl of Windows\]

Settings: `GT5_CHAT`, `GT5_CHAT_CHANNEL`, `LD_FRAMEGEN`

- [`check(bool ok, const char* what)`](../../GT5/linux/test_chat_link.cpp#L16)
- [`gt5_setting_bool(const char* key, int)`](../../GT5/linux/test_chat_link.cpp#L33)
- [`gt5_setting_str(const char* key, char* b, size_t n)`](../../GT5/linux/test_chat_link.cpp#L34)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_chat_link.cpp#L35)
- [`gt5_menu_notice(int, const char* en, const char*, unsigned)`](../../GT5/linux/test_chat_link.cpp#L36)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_chat_link.cpp#L37)
- [`gt5_ppu_hook_in_build(const char* name, unsigned* addr, int*)`](../../GT5/linux/test_chat_link.cpp#L38)
- [`gt5_view_turn_found(void)`](../../GT5/linux/test_chat_link.cpp#L39)
- [`gt5_career_race(void)`](../../GT5/linux/test_chat_link.cpp#L41)
- [`gt5_hard_engine(uint32_t, uint32_t)`](../../GT5/linux/test_chat_link.cpp#L42): gt5\_hardmode.cpp
- [`gt5_damage_engine(uint32_t)`](../../GT5/linux/test_chat_link.cpp#L43): gt5\_damage.cpp
- [`gt5_view_turn_wanted(void)`](../../GT5/linux/test_chat_link.cpp#L44)
- [`rsx_replay_on(void)`](../../GT5/linux/test_chat_link.cpp#L45)
- [`set(const char* k, const char* v)`](../../GT5/linux/test_chat_link.cpp#L47)
- [`notice()`](../../GT5/linux/test_chat_link.cpp#L48)
- [`put32(uint32_t ea, uint32_t v)`](../../GT5/linux/test_chat_link.cpp#L54)
- [`step(double s = 0.2)`](../../GT5/linux/test_chat_link.cpp#L55)
- [`drive(double s)`](../../GT5/linux/test_chat_link.cpp#L61)
- [`until(F f, double s = 30.0)`](../../GT5/linux/test_chat_link.cpp#L63): Real time for what goes through the network; the race stands still in it, as in a very long picture.
- [`tell(const char* what)`](../../GT5/linux/test_chat_link.cpp#L72)
- [`show()`](../../GT5/linux/test_chat_link.cpp#L73)
- [`torque(uint32_t engine, double f)`](../../GT5/linux/test_chat_link.cpp#L74)
- [`mass(uint32_t car, uint32_t p, float* body)`](../../GT5/linux/test_chat_link.cpp#L82)
- [`own()`](../../GT5/linux/test_chat_link.cpp#L89): the car, the view and the picture as the player has them
- [`has(int e)`](../../GT5/linux/test_chat_link.cpp#L93)
- [`main(int argc, char** argv)`](../../GT5/linux/test_chat_link.cpp#L103)

## test_classes.cpp

[GT5/linux/test\_classes.cpp](../../GT5/linux/test_classes.cpp), 101 lines

gt5\_classes.cpp without the game: which cars make a class, the places in them, the result at the finish. Build: clang++ -std=c++17 -I../src test\_classes.cpp ../src/gt5\_classes.cpp (It works in a folder of its own, test\_classes\_tmp.) Exit 0 = all right.

- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_classes.cpp#L23)
- [`gt5_settings_on_change(const char*, Changed fn, void*)`](../../GT5/linux/test_classes.cpp#L24)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_classes.cpp#L25)
- [`gt5_passcard_found(void)`](../../GT5/linux/test_classes.cpp#L26)
- [`gt5_passcard_name(uint32_t slot, char out[32])`](../../GT5/linux/test_classes.cpp#L27)
- [`rsx_replay_on(void)`](../../GT5/linux/test_classes.cpp#L28)
- [`ok(bool good, const char* what)`](../../GT5/linux/test_classes.cpp#L31)
- [`parts(const char* what, const float* pace, int n, const char* want)`](../../GT5/linux/test_classes.cpp#L33)
- [`main()`](../../GT5/linux/test_classes.cpp#L44)

## test_cmdpool.cpp

[GT5/linux/test\_cmdpool.cpp](../../GT5/linux/test_cmdpool.cpp), 124 lines

The memory for a picture's drawing commands (src/gt5\_cmdpool.cpp) without the game, on a real executable given as argument: is the size found and changed, once and nothing else; are two pools as the game sets them up found and measured; is the place of a job that was given up released, and nothing where the parameters aren't as known. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/spu -I\<runtime\>/include test\_cmdpool.cpp ../src/gt5\_cmdpool.cpp ../src/gt5\_find.cpp; run: test\_cmdpool EBOOT.elf \[MB\], one process for each (MB: GT5\_CMD\_POOL\_MB). Exit 0 = all right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_cmdpool.cpp#L21)
- [`gcm_io_offset_to_ea(uint32_t io)`](../../GT5/linux/test_cmdpool.cpp#L25)
- [`be(const unsigned char* p)`](../../GT5/linux/test_cmdpool.cpp#L27)
- [`put(unsigned char* p, uint32_t v)`](../../GT5/linux/test_cmdpool.cpp#L28)
- [`rd32(uint32_t ea)`](../../GT5/linux/test_cmdpool.cpp#L29)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/linux/test_cmdpool.cpp#L30)
- [`check(const char* what, bool ok, double v)`](../../GT5/linux/test_cmdpool.cpp#L33)
- [`main(int argc, char** argv)`](../../GT5/linux/test_cmdpool.cpp#L39)

## test_convert.cpp

[GT5/linux/test\_convert.cpp](../../GT5/linux/test_convert.cpp), 63 lines

The queue and the Python runner of src/gt5\_convert.h: one after the other, in order, also what comes later. Build: clang++ -std=c++20 -I../src test\_convert.cpp test\_convert \<python\> \<empty folder\> Exit 0 = all right.

- [`ok(bool good, const char* what)`](../../GT5/linux/test_convert.cpp#L13)
- [`nap(int ms)`](../../GT5/linux/test_convert.cpp#L14)
- [`main(int argc, char** argv)`](../../GT5/linux/test_convert.cpp#L16)

## test_courselive.cpp

[GT5/linux/test\_courselive.cpp](../../GT5/linux/test_courselive.cpp), 224 lines

The check a Course Maker road goes through before the running game takes it (gt5\_courselive.h), and where on it a car is, without the game: - a small circuit made here is read back as it was made and taken; - every rule by itself: the same circuit with one thing wrong is refused, with the right reason; - cut short at every length, and with bytes changed at random: never read past its end (build with -fsanitize=address to see that), and what is still taken obeys the rules; - along the road: at every row, beside it on both sides, and where a road passes close by itself. With files given (the editor's track.pwy layout), each is read and checked: "taken" or the reason. Build (from GT5/linux): clang++ -std=c++20 -O2 -I../src test\_courselive.cpp -o test\_courselive Run: test\_courselive \[\<road.pwy\> ...\]. Exit 0 = everything right.

- [`want(bool ok, const char* what)`](../../GT5/linux/test_courselive.cpp#L24)
- [`Writer::u(uint32_t v)`](../../GT5/linux/test_courselive.cpp#L31)
- [`Writer::f(float v)`](../../GT5/linux/test_courselive.cpp#L32)
- [`Writer::t(const char* s)`](../../GT5/linux/test_courselive.cpp#L33)
- [`ring(bool loop = true)`](../../GT5/linux/test_courselive.cpp#L37): Two straights and two half circles, 12 m wide, a row every 4 m or so.
- [`bytes(const Road& o)`](../../GT5/linux/test_courselive.cpp#L78)
- [`says(const std::vector<uint8_t>& d, Road* keep = nullptr)`](../../GT5/linux/test_courselive.cpp#L95)
- [`main(int argc, char** argv)`](../../GT5/linux/test_courselive.cpp#L108)

## test_courseroom.cpp

[GT5/linux/test\_courseroom.cpp](../../GT5/linux/test_courseroom.cpp), 195 lines

gt5\_courseroom.cpp without the game: a race's memory as the game keeps it (a chain of blocks), an old track's pieces in it, and a new track that is put together. What is checked: it waits until another thread has let the old track go and no longer; it doesn't wait for a track in another memory, for one whose memory was made anew (its words still lie there), or where there is room beside it; with no memory it gets no pieces, and a good answer is left as it is. And in front of all that: a renderer gets no course as long as one of its three places still holds the track before. Build: clang++ -std=c++17 -I../src -I\<ps3recomp\>/runtime/ppu test\_courseroom.cpp ../src/gt5\_courseroom.cpp. Exit 0 = all right.

- [`ppu_guest_call(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/linux/test_courseroom.cpp#L24)
- [`gt5_raceroom_gfx_short(void)`](../../GT5/linux/test_courseroom.cpp#L28): gt5\_raceroom.cpp: too little graphics memory beside the old track
- [`gcm_io_offset_to_ea(uint32_t io)`](../../GT5/linux/test_courseroom.cpp#L29)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_courseroom.cpp#L36)
- [`rd(uint32_t ea)`](../../GT5/linux/test_courseroom.cpp#L37)
- [`check(bool ok, const char* what)`](../../GT5/linux/test_courseroom.cpp#L38)
- [`memory(uint32_t m, uint32_t lo, uint32_t hi, const std::vector<Block>& blocks)`](../../GT5/linux/test_courseroom.cpp#L42)
- [`pieces(uint32_t mem, uint32_t size, uint32_t want_mem, uint32_t want_size, const char* what)`](../../GT5/linux/test_courseroom.cpp#L54)
- [`build(uint32_t r3)`](../../GT5/linux/test_courseroom.cpp#L62)
- [`picture(bool ready)`](../../GT5/linux/test_courseroom.cpp#L74)
- [`turn(uint32_t k)`](../../GT5/linux/test_courseroom.cpp#L87)
- [`renderer()`](../../GT5/linux/test_courseroom.cpp#L88)
- [`main()`](../../GT5/linux/test_courseroom.cpp#L103)

## test_cover.cpp

[GT5/linux/test\_cover.cpp](../../GT5/linux/test_cover.cpp), 116 lines

The picture on the launcher's first page (src/menu/gt5\_cover.cpp) without the game: what is made of a renderer's rows, that a dark or an empty picture isn't kept, and when one is asked for. Windows. Writes scratch\\launcher.jpg under the current folder.

- [`test_clock()`](../../GT5/linux/test_cover.cpp#L10)
- [`cellPad_now_ms(void)`](../../GT5/linux/test_cover.cpp#L16)
- [`ps3_display_picture_shape(unsigned, unsigned)`](../../GT5/linux/test_cover.cpp#L19)
- [`cellPad_race_pause_state(void)`](../../GT5/linux/test_cover.cpp#L22)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_cover.cpp#L23)
- [`rsx_replay_on(void)`](../../GT5/linux/test_cover.cpp#L24)
- [`asked(double seconds, bool free, bool photo, bool around)`](../../GT5/linux/test_cover.cpp#L26): Is a picture asked for within so many seconds of this? around: the game puts its picture together in steps (a page around a race)
- [`check(const char* what, bool ok)`](../../GT5/linux/test_cover.cpp#L34)
- [`scene(unsigned w, unsigned h, unsigned pitch, int light)`](../../GT5/linux/test_cover.cpp#L37): A road under a sky, and a bright mark one pixel in 40 that a careless reduction would lose or double.
- [`there(const wchar_t* f)`](../../GT5/linux/test_cover.cpp#L48)
- [`run(unsigned w, unsigned h, unsigned pitch, float shape, int light)`](../../GT5/linux/test_cover.cpp#L49)
- [`main()`](../../GT5/linux/test_cover.cpp#L58)

## test_cut_picture.c

[GT5/linux/test\_cut\_picture.c](../../GT5/linux/test_cut_picture.c), 85 lines

rsx\_cut\_picture.h: which picture of a replay is left out at a change of camera. The numbers are those of a replay on Europe 1.00 (draws into the 3D picture's surface before and after its depth is copied). Exit 0 = all right. Build: cc -I\<ps3recomp\>/libs/video test\_cut\_picture.c

- [`ok(int good, const char* what)`](../../GT5/linux/test_cut_picture.c#L7)
- [`picture(rsx_cut_picture* c, int replay, unsigned first, unsigned late)`](../../GT5/linux/test_cut_picture.c#L8)
- [`main(void)`](../../GT5/linux/test_cut_picture.c#L23)

## test_damage.cpp

[GT5/linux/test\_damage.cpp](../../GT5/linux/test_damage.cpp), 211 lines

gt5\_damage.cpp without the game: the dents' numbers at every level and back again, how the parts are held, a race's numbers, and (1.00) made-up cars that drive into something: what is bent, that it is put back after each step, the pits, a race wound back. Build: clang++ -std=c++20 -I../src -I\<runtime\>/ppu test\_damage.cpp ../src/gt5\_damage.cpp Exit 0 = all right.

Settings: `GT5_DAMAGE`

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_damage.cpp#L25): the game is loaded once main has said which one it is
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_damage.cpp#L26)
- [`gt5_setting_int(const char*, int)`](../../GT5/linux/test_damage.cpp#L27)
- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_damage.cpp#L28)
- [`gt5_setting_str(const char*, char* out, size_t n)`](../../GT5/linux/test_damage.cpp#L29)
- [`gt5_settings_on_change(const char* key, Changed fn, void*)`](../../GT5/linux/test_damage.cpp#L30)
- [`gt5_race_hands(void)`](../../GT5/linux/test_damage.cpp#L31)
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/linux/test_damage.cpp#L32)
- [`gt5_menu_notice(int, const char* en, const char*, unsigned)`](../../GT5/linux/test_damage.cpp#L33)
- [`gt5_rewind_part(const char*, uint32_t size, void (*k)(void*), void (*b)(const void*))`](../../GT5/linux/test_damage.cpp#L34)
- [`gt5_rewind_part_moves(const char*, void (*m)(void*, uint32_t (*)(uint32_t)))`](../../GT5/linux/test_damage.cpp#L35)
- [`gt5_find_release(void)`](../../GT5/linux/test_damage.cpp#L42)
- [`gt5_event_mode(void)`](../../GT5/linux/test_damage.cpp#L43)
- [`check(const char* what, bool ok)`](../../GT5/linux/test_damage.cpp#L49)
- [`race_word()`](../../GT5/linux/test_damage.cpp#L52)
- [`race(int type, bool online, uint32_t word)`](../../GT5/linux/test_damage.cpp#L53)
- [`wf(uint32_t ea, float f)`](../../GT5/linux/test_damage.cpp#L65)
- [`w32(uint32_t ea, uint32_t v)`](../../GT5/linux/test_damage.cpp#L66)
- [`slip(int i)`](../../GT5/linux/test_damage.cpp#L67)
- [`step(float ax = 0, float ay = 0)`](../../GT5/linux/test_damage.cpp#L70)
- [`drive(float seconds, float ax = 0, float ay = 0)`](../../GT5/linux/test_damage.cpp#L86)
- [`start(const char* how, float v, float dir = 0)`](../../GT5/linux/test_damage.cpp#L87)
- [`bent()`](../../GT5/linux/test_damage.cpp#L92)
- [`power()`](../../GT5/linux/test_damage.cpp#L93)
- [`sound()`](../../GT5/linux/test_damage.cpp#L94)
- [`crashes()`](../../GT5/linux/test_damage.cpp#L96)
- [`main(int argc, char** argv)`](../../GT5/linux/test_damage.cpp#L144)

## test_dashboard.cpp

[GT5/linux/test\_dashboard.cpp](../../GT5/linux/test_dashboard.cpp), 252 lines

gt5\_dashboard.cpp without the game: a made-up race on this PC's own address (127.0.0.1), asked for as a phone does and as nobody should. Build: clang++ -std=c++20 -I../src test\_dashboard.cpp -lpthread (Windows: ws2\_32.lib) Run: test\_dashboard; test\_dashboard serve \<seconds\> \[menu\|shift\]: the made-up race for a browser on this PC. Exit 0 = all right.

Settings: `GT5_DASHBOARD`, `GT5_DASHBOARD_PORT`

- [`gt5_setting_str(const char* key, char* buf, size_t cap)`](../../GT5/linux/test_dashboard.cpp#L19)
- [`gt5_setting_int(const char* key, int d)`](../../GT5/linux/test_dashboard.cpp#L26)
- [`gt5_setting_bool(const char* key, int d)`](../../GT5/linux/test_dashboard.cpp#L27)
- [`gt5_settings_on_change(const char*, Changed fn, void*)`](../../GT5/linux/test_dashboard.cpp#L28)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_dashboard.cpp#L29)
- [`gt5_menu_notice(int, const char* t, const char*, unsigned)`](../../GT5/linux/test_dashboard.cpp#L30)
- [`gt5_car_state_read(Gt5CarState* st)`](../../GT5/linux/test_dashboard.cpp#L32): Two minutes of a lap: up through the gears, off the pedal, down again; the tyres and the fuel go down.
- [`ok(bool good, const char* what)`](../../GT5/linux/test_dashboard.cpp#L61)
- [`join(int port)`](../../GT5/linux/test_dashboard.cpp#L67)
- [`hear(dsock s, double seconds, bool* closed = nullptr)`](../../GT5/linux/test_dashboard.cpp#L79): What comes back in `seconds`, or until the line is closed (closed says which).
- [`ask(int port, const std::string& req, double seconds = 2.0, bool* closed = nullptr)`](../../GT5/linux/test_dashboard.cpp#L95)
- [`is(const std::string& r, const char* status)`](../../GT5/linux/test_dashboard.cpp#L104)
- [`count(const std::string& r, const char* what)`](../../GT5/linux/test_dashboard.cpp#L105)
- [`set(std::string* which, const char* v)`](../../GT5/linux/test_dashboard.cpp#L111)
- [`nap(double s)`](../../GT5/linux/test_dashboard.cpp#L116)
- [`main(int argc, char** argv)`](../../GT5/linux/test_dashboard.cpp#L118)

## test_daylight.cpp

[GT5/linux/test\_daylight.cpp](../../GT5/linux/test_daylight.cpp), 185 lines

"Time of day" (src/gt5\_daylight\_rule.h): the setting, the numbers changed where the game keeps them, the road learnt from a car, its lamps. Then the call before each view of the track (src/gt5\_daylight.cpp) with the wet road beside it. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include -I\<runtime\>/libs/video test\_daylight.cpp -lpthread; exit 0 = all right.

- [`setting()`](../../GT5/linux/test_daylight.cpp#L15)
- [`keep()`](../../GT5/linux/test_daylight.cpp#L24)
- [`track(float s, float* length_out = nullptr)`](../../GT5/linux/test_daylight.cpp#L54): a bent ring with a hill, about 3 km
- [`road()`](../../GT5/linux/test_daylight.cpp#L62)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_daylight.cpp#L123)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_daylight.cpp#L124)
- [`ppu_register_function(uint64_t, void (*)(ppu_context*))`](../../GT5/linux/test_daylight.cpp#L125)
- [`ppu_guest_call(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/linux/test_daylight.cpp#L126)
- [`gt5_setting_str(const char*, char* b, size_t n)`](../../GT5/linux/test_daylight.cpp#L127)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_daylight.cpp#L128)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_daylight.cpp#L129)
- [`gt5_race_course(void)`](../../GT5/linux/test_daylight.cpp#L130)
- [`gt5_radar_world(Gt5RadarWorld*)`](../../GT5/linux/test_daylight.cpp#L131)
- [`gt5_car_state_fresh(void)`](../../GT5/linux/test_daylight.cpp#L132)
- [`gt5_wet_course(uint32_t, uint32_t, float* cover)`](../../GT5/linux/test_daylight.cpp#L133)
- [`gt5_wet_wanted(void)`](../../GT5/linux/test_daylight.cpp#L134)
- [`gt5_wet_frame(void)`](../../GT5/linux/test_daylight.cpp#L135)
- [`gt5_wet_camera(float, float)`](../../GT5/linux/test_daylight.cpp#L136)
- [`rsx_card_known(char*, size_t, unsigned*, int*)`](../../GT5/linux/test_daylight.cpp#L137)
- [`rsx_dl_set_hour(float hour, const float*, const float*, const float*, float, float cover)`](../../GT5/linux/test_daylight.cpp#L138)
- [`rsx_dl_set_lamps(const rsx_dl_lamp*, u32)`](../../GT5/linux/test_daylight.cpp#L139)
- [`track()`](../../GT5/linux/test_daylight.cpp#L141)
- [`main()`](../../GT5/linux/test_daylight.cpp#L176)

## test_deck_gpu.sh

[GT5/linux/test\_deck\_gpu.sh](../../GT5/linux/test_deck_gpu.sh), 116 lines

deck\_gpu.sh against a stand-in for SteamOS' steamosctl (check\_build.sh runs it; no Steam Deck needed).

- [`want()`](../../GT5/linux/test_deck_gpu.sh#L20)
- [`begin()`](../../GT5/linux/test_deck_gpu.sh#L24)
- [`go()`](../../GT5/linux/test_deck_gpu.sh#L26)
- [`until_said()`](../../GT5/linux/test_deck_gpu.sh#L27)
- [`gone()`](../../GT5/linux/test_deck_gpu.sh#L94)

## test_deck_setup.sh

[GT5/linux/test\_deck\_setup.sh](../../GT5/linux/test_deck_setup.sh), 18 lines

setup.sh turns the Steam Deck settings on once on a Deck, and never against a choice that was made (check\_build.sh runs it). bash test\_deck\_setup.sh \<setup.sh\>

- [`clean()`](../../GT5/linux/test_deck_setup.sh#L9)

## test_director.cpp

[GT5/linux/test\_director.cpp](../../GT5/linux/test_director.cpp), 456 lines

Whole made-up races through gt5\_director\_plan.h: what it shows, how long, from where. g++ -std=c++17 -O2 -I GT5/src GT5/linux/test\_director.cpp && ./a.out \[-v\] Everything is held against what the made-up race knows of itself (who was where, who went past whom, how high the ground lies and where it ends), not against the planner's own numbers.

- [`ok(bool yes, const char* what)`](../../GT5/linux/test_director.cpp#L17)
- [`Dice::roll()`](../../GT5/linux/test_director.cpp#L20)
- [`Dice::in(float a, float b)`](../../GT5/linux/test_director.cpp#L20)
- [`World::wrap(int i)`](../../GT5/linux/test_director.cpp#L30)
- [`World::mix(const std::vector<float>& a, float s)`](../../GT5/linux/test_director.cpp#L31)
- [`World::at(float s, float nn)`](../../GT5/linux/test_director.cpp#L32)
- [`World::dir(float s)`](../../GT5/linux/test_director.cpp#L38)
- [`World::find(V3 p, float* s, float* nn)`](../../GT5/linux/test_director.cpp#L39): the nearest metre of the middle
- [`World::make(const Leg* legs, int count, int times, float hills, bool round, Dice& d)`](../../GT5/linux/test_director.cpp#L46)
- [`Race::at(int f, int i)`](../../GT5/linux/test_director.cpp#L99)
- [`Race::run(const World& world, int n, float seconds, int race_laps, float calm, Dice& d, ...)`](../../GT5/linux/test_director.cpp#L101)
- [`Race::lose(int car, int f0, int count)`](../../GT5/linux/test_director.cpp#L170): The recording loses a car: from f on it drifts off, `frames` later it is put back.
- [`Race::give(Plan& plan, int me)`](../../GT5/linux/test_director.cpp#L182)
- [`check(const char* name, const Race& r, Plan& plan, Tally& sum, bool ground, bool strict = true)`](../../GT5/linux/test_director.cpp#L198)
- [`main(int argc, char** argv)`](../../GT5/linux/test_director.cpp#L347)

## test_director_game.cpp

[GT5/linux/test\_director\_game.cpp](../../GT5/linux/test_director_game.cpp), 460 lines

The replay director in the game (gt5\_director.cpp, gt5\_director\_file.h, gt5\_replayend.cpp) without the game: a made-up race written as a replay's file, encrypted as the game does it, and a camera unit by hand that steps through it. Held against where the cars really are: what it writes, when it says "another picture", whom it asks for, and that it writes nothing at all while it is off, the car's own cameras are chosen, Photo Mode has the picture, the player has taken a car, or no replay plays. Run: test\_director\_game \[0..5\], one of the releases' layouts. Exit 0 = everything right. With -DGT5\_FIND\_REAL and gt5\_find.cpp: test\_director\_game \<EBOOT.elf\> \[a replay of it\]: that all of it is found, and the key fits.

- [`rd(uint32_t a)`](../../GT5/linux/test_director_game.cpp#L44)
- [`wr(uint32_t a, uint32_t v)`](../../GT5/linux/test_director_game.cpp#L45)
- [`rf(uint32_t a)`](../../GT5/linux/test_director_game.cpp#L46)
- [`wf(uint32_t a, float f)`](../../GT5/linux/test_director_game.cpp#L47)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_director_game.cpp#L57)
- [`ppu_register_function(uint64_t a, void (*fn)(ppu_context*))`](../../GT5/linux/test_director_game.cpp#L58)
- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_director_game.cpp#L59)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_director_game.cpp#L60)
- [`gt5_telemetry_org(void)`](../../GT5/linux/test_director_game.cpp#L61)
- [`gt5_ticks_wrap_for_telemetry(void)`](../../GT5/linux/test_director_game.cpp#L62)
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_director_game.cpp#L63)
- [`game_road(ppu_context*)`](../../GT5/linux/test_director_game.cpp#L68)
- [`game_camera(ppu_context*)`](../../GT5/linux/test_director_game.cpp#L75)
- [`main(int argc, char** argv)`](../../GT5/linux/test_director_game.cpp#L76)
- [`gt5_find_release(void)`](../../GT5/linux/test_director_game.cpp#L126)
- [`gt5_find_segments(void)`](../../GT5/linux/test_director_game.cpp#L127)
- [`gt5_find_rd32(uint32_t a)`](../../GT5/linux/test_director_game.cpp#L128)
- [`gt5_find_in_image(uint32_t a)`](../../GT5/linux/test_director_game.cpp#L129)
- [`gt5_find_string(const char* s, uint32_t from)`](../../GT5/linux/test_director_game.cpp#L130)
- [`gt5_find_word(uint32_t v, uint32_t a, uint32_t hi)`](../../GT5/linux/test_director_game.cpp#L131)
- [`gt5_find_vtable(const char* t)`](../../GT5/linux/test_director_game.cpp#L132)
- [`gt5_find_slot_opd(uint32_t v, int i)`](../../GT5/linux/test_director_game.cpp#L133)
- [`gt5_find_opd_code(uint32_t o)`](../../GT5/linux/test_director_game.cpp#L134)
- [`race()`](../../GT5/linux/test_director_game.cpp#L143)
- [`car_at(int i, float f, float* turned = nullptr)`](../../GT5/linux/test_director_game.cpp#L154): in the game's world
- [`Film::Film()`](../../GT5/linux/test_director_game.cpp#L167)
- [`Film::put(uint64_t v, int k)`](../../GT5/linux/test_director_game.cpp#L177)
- [`Film::nought(uint64_t k)`](../../GT5/linux/test_director_game.cpp#L178)
- [`Film::real(float f)`](../../GT5/linux/test_director_game.cpp#L179)
- [`Film::frame(int f)`](../../GT5/linux/test_director_game.cpp#L180)
- [`Film::file()`](../../GT5/linux/test_director_game.cpp#L197)
- [`game_camera(ppu_context* c)`](../../GT5/linux/test_director_game.cpp#L221)
- [`step(float clock)`](../../GT5/linux/test_director_game.cpp#L241)
- [`same()`](../../GT5/linux/test_director_game.cpp#L269)
- [`same_but_cut()`](../../GT5/linux/test_director_game.cpp#L270)
- [`look()`](../../GT5/linux/test_director_game.cpp#L275): at one step of ours or of the game's
- [`main(int argc, char** argv)`](../../GT5/linux/test_director_game.cpp#L303)

## test_disccopy.cpp

[GT5/linux/test\_disccopy.cpp](../../GT5/linux/test_disccopy.cpp), 62 lines

gt5\_disccopy.cpp: the answer to "copy this file?", and the mark in the game's folder. g++ -std=c++20 -I GT5/src -I \<runtime\>/runtime -I \<runtime\>/runtime/ppu GT5/linux/test\_disccopy.cpp GT5/src/gt5\_disccopy.cpp

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_disccopy.cpp#L14)
- [`gt5_setting_int(const char*, int d)`](../../GT5/linux/test_disccopy.cpp#L15)
- [`check(bool ok, const char* what)`](../../GT5/linux/test_disccopy.cpp#L19)
- [`text(const std::filesystem::path& p)`](../../GT5/linux/test_disccopy.cpp#L20)
- [`main(int argc, char**)`](../../GT5/linux/test_disccopy.cpp#L27)

## test_driven.cpp

[GT5/linux/test\_driven.cpp](../../GT5/linux/test_driven.cpp), 63 lines

Does the player drive (src/gt5\_driven.h)? Made-up races, an update of the driver every 60th of a second. clang++ -std=c++17 -O2 -I../src test\_driven.cpp -o test\_driven

- [`check(const char* what, bool ok)`](../../GT5/linux/test_driven.cpp#L10)
- [`race::run(double seconds, bool mine, bool display, uint32_t self = 0x1000)`](../../GT5/linux/test_driven.cpp#L16)
- [`race::still(double seconds)`](../../GT5/linux/test_driven.cpp#L25): no updates: paused, or loading
- [`race::none()`](../../GT5/linux/test_driven.cpp#L26)
- [`race::now(bool h, bool s)`](../../GT5/linux/test_driven.cpp#L27)
- [`main()`](../../GT5/linux/test_driven.cpp#L32)

## test_endurance.cpp

[GT5/linux/test\_endurance.cpp](../../GT5/linux/test_endurance.cpp), 333 lines

How long the career's races are: GT5\_RACE\_LAPS (src/gt5\_modevents.cpp \[laps\]) and GT5\_ENDURANCE (src/gt5\_endurance.cpp). Event files go through the port's own hook of the game's file loads (gt5\_hook\_modfile\_load, src/gt5\_modfiles.cpp) as the game hands them over, and what comes out is compared with what went in.

test\_endurance made-up event files, no game files needed (check\_build.sh) test\_endurance mod the same with a mod on that doubles every race's laps and changes the starts test\_endurance FILE... event files of your own copy (GT5\_MODS\_DUMP=1 writes them), named ...aspec\_race\~r618.xml or .../aspec\_race/r618.xml: checked and listed, nothing is written

Settings: `GT5_ENDURANCE`, `GT5_RACE_LAPS`

- [`gt5_setting_float(const char* key, double unset)`](../../GT5/linux/test_endurance.cpp#L38)
- [`gt5_setting_str(const char* key, char* buf, size_t cap)`](../../GT5/linux/test_endurance.cpp#L39)
- [`gt5_setting_int(const char*, int def)`](../../GT5/linux/test_endurance.cpp#L43)
- [`gt5_hardmode_found(void)`](../../GT5/linux/test_endurance.cpp#L44)
- [`gt5_hardcore_found(void)`](../../GT5/linux/test_endurance.cpp#L45)
- [`gt5_ppu_hook_in_build(const char* name, unsigned*, int*)`](../../GT5/linux/test_endurance.cpp#L46)
- [`race_cars_events_apply(const char*, unsigned char*, uint64_t)`](../../GT5/linux/test_endurance.cpp#L47)
- [`race_cars_wanted(void)`](../../GT5/linux/test_endurance.cpp#L48)
- [`gt5_music_path_watch(void)`](../../GT5/linux/test_endurance.cpp#L49)
- [`gt5_music_path_seen(const char*)`](../../GT5/linux/test_endurance.cpp#L50)
- [`gt5_music_library_wanted(void)`](../../GT5/linux/test_endurance.cpp#L51)
- [`gt5_music_library_seen(const unsigned char*, uint64_t)`](../../GT5/linux/test_endurance.cpp#L52)
- [`gt5_heavy_path_watch(void)`](../../GT5/linux/test_endurance.cpp#L53)
- [`gt5_heavy_path_seen(const char*, size_t)`](../../GT5/linux/test_endurance.cpp#L54)
- [`gt5_rig_path_watch(void)`](../../GT5/linux/test_endurance.cpp#L55)
- [`gt5_rig_path_seen(const char*)`](../../GT5/linux/test_endurance.cpp#L56)
- [`gt5_texcars_path_watch(void)`](../../GT5/linux/test_endurance.cpp#L57)
- [`gt5_showcar_wanted(void)`](../../GT5/linux/test_endurance.cpp#L58)
- [`gt5_showcar_path_seen(const char*)`](../../GT5/linux/test_endurance.cpp#L59)
- [`gt5_texcars_path_seen(const char*)`](../../GT5/linux/test_endurance.cpp#L60)
- [`gt5_stdcockpit_on(void)`](../../GT5/linux/test_endurance.cpp#L61)
- [`gt5_stdcockpit_alias(const char*, char*, size_t)`](../../GT5/linux/test_endurance.cpp#L62)
- [`gt5_splitbots_wanted(void)`](../../GT5/linux/test_endurance.cpp#L63)
- [`ps3_freeze_note(int, const char*)`](../../GT5/linux/test_endurance.cpp#L64)
- [`ps3_freeze_file(const char*)`](../../GT5/linux/test_endurance.cpp#L65)
- [`ps3_on_loaded(void (*)(void))`](../../GT5/linux/test_endurance.cpp#L66)
- [`ps3_indirect_call(ppu_context*)`](../../GT5/linux/test_endurance.cpp#L67)
- [`gt5_splitbots_script(const unsigned char*, uint64_t, std::vector<uint8_t>*)`](../../GT5/linux/test_endurance.cpp#L71)
- [`gt5_splitbots_ready()`](../../GT5/linux/test_endurance.cpp#L72)
- [`gt5_owncar_on()`](../../GT5/linux/test_endurance.cpp#L73)
- [`gt5_owncar_make(const std::string&, const std::function<bool(const std::string&, std::vector<uint8_t>*)>&, ...)`](../../GT5/linux/test_endurance.cpp#L74)
- [`gt5_owncar_ready()`](../../GT5/linux/test_endurance.cpp#L76)
- [`gt5_owncar_texts_wanted()`](../../GT5/linux/test_endurance.cpp#L77)
- [`gt5_owncar_path(const std::string&)`](../../GT5/linux/test_endurance.cpp#L78)
- [`gt5_owncar_texts(const unsigned char*, uint64_t)`](../../GT5/linux/test_endurance.cpp#L79)
- [`gt5_openroof_on()`](../../GT5/linux/test_endurance.cpp#L80)
- [`gt5_openroof_make(const std::string&, const std::function<bool(const std::string&, std::vector<uint8_t>*)>&, ...)`](../../GT5/linux/test_endurance.cpp#L81)
- [`gt5_openroof_ready()`](../../GT5/linux/test_endurance.cpp#L82)
- [`gt5_career_there(void)`](../../GT5/linux/test_endurance.cpp#L83)
- [`gt5_hardcore_wanted(void)`](../../GT5/linux/test_endurance.cpp#L84)
- [`gt5_hardcore_apply(const char*, unsigned char*, uint64_t)`](../../GT5/linux/test_endurance.cpp#L85)
- [`gt5_career_races()`](../../GT5/linux/test_endurance.cpp#L86)
- [`gt5_league_room_file()`](../../GT5/linux/test_endurance.cpp#L87)
- [`gt5_league_wanted(void)`](../../GT5/linux/test_endurance.cpp#L88)
- [`gt5_volread_same_files(const char*)`](../../GT5/linux/test_endurance.cpp#L89): the liveries were made from this game's files
- [`check(bool ok, const char* what, const std::string& more =)`](../../GT5/linux/test_endurance.cpp#L92)
- [`be32(uint32_t a, uint32_t v)`](../../GT5/linux/test_endurance.cpp#L100)
- [`load(const std::string& path, const std::string& text, double ask, uint64_t options = 0)`](../../GT5/linux/test_endurance.cpp#L103): The file as the game's load leaves it, with 64 bytes behind it that must stay as they are, through the hook.
- [`tags(const std::string& s)`](../../GT5/linux/test_endurance.cpp#L120): Every tag of a file in order, without the space around them: "\<race\_limit\_laps value="60" /\>" ...
- [`number(const std::string& tag)`](../../GT5/linux/test_endurance.cpp#L131)
- [`races(const std::string& s)`](../../GT5/linux/test_endurance.cpp#L138)
- [`compare(const std::string& name, const std::string& before, const std::string& after, double ask, ...)`](../../GT5/linux/test_endurance.cpp#L157): What must hold whatever the file: nothing but the three numbers differs, no race gets longer, one that isn't an endurance race stays, one by time never lasts longer than asked, the day is over with the race as in the ...
- [`file(const std::vector<Race>& rr, int indent = 2, const char* start =)`](../../GT5/linux/test_endurance.cpp#L184): An event file like the game's, made up here. indent: the spaces in front of each line.
- [`race(const char* type, const char* course, double laps, double minutes, double clock)`](../../GT5/linux/test_endurance.cpp#L199)
- [`made_up()`](../../GT5/linux/test_endurance.cpp#L210)
- [`laps_of(const std::string& s)`](../../GT5/linux/test_endurance.cpp#L245)
- [`by_setting()`](../../GT5/linux/test_endurance.cpp#L251)
- [`with_mod()`](../../GT5/linux/test_endurance.cpp#L273)
- [`main(int argc, char** argv)`](../../GT5/linux/test_endurance.cpp#L300)

## test_engineer.cpp

[GT5/linux/test\_engineer.cpp](../../GT5/linux/test_engineer.cpp), 238 lines

The race engineer (src/gt5\_engineer.h) through whole races without the game: a road with a hairpin and a crossing, cars of known pace, so every gap is known. Build and run: g++ -std=c++17 -O1 test\_engineer.cpp && ./a.out Exit 0 = all right.

- [`line(float x, float y)`](../../GT5/linux/test_engineer.cpp#L16)
- [`arc(float cx, float cy, float r, float a0, float a1)`](../../GT5/linux/test_engineer.cpp#L17)
- [`make_road()`](../../GT5/linux/test_engineer.cpp#L18)
- [`where(double m)`](../../GT5/linux/test_engineer.cpp#L31)
- [`braking(double m)`](../../GT5/linux/test_engineer.cpp#L40): Slow round the hairpin: braking from 80 m before it to its middle.
- [`pace(double m)`](../../GT5/linux/test_engineer.cpp#L41)
- [`Race::run()`](../../GT5/linux/test_engineer.cpp#L55)
- [`Race::count(int say, int n = -1)`](../../GT5/linux/test_engineer.cpp#L128)
- [`Race::list()`](../../GT5/linux/test_engineer.cpp#L129)
- [`main(int argc, char**)`](../../GT5/linux/test_engineer.cpp#L132)

## test_extradetail.cpp

[GT5/linux/test\_extradetail.cpp](../../GT5/linux/test_extradetail.cpp), 338 lines

Extra detail without the game. Three parts: the rule (gt5\_extradetail.h) on made-up PCs; gt5\_carlod.cpp itself on real executables given as arguments: is everything found that the distance needs, and what do the level words hold for the track, the cars and the reflection pass while the distance is raised; the driver (gt5\_extradetail.cpp) with a clock of the test's own. What gt5\_auto.cpp chooses is a stand-in here. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu test\_extradetail.cpp ../src/gt5\_extradetail.cpp ../src/gt5\_shadowreach.cpp test\_function\_table.o (test\_function\_table.c, as C); run: test\_extradetail \[EBOOT.elf...\], one process for each file. Exit 0 = all right.

Settings: `GT5_SMOKE_FULL`, `PS3_CAR_DETAIL`

- [`gt5_envshadow_refresh(void)`](../../GT5/linux/test_extradetail.cpp#L23)
- [`ps3_ab_on(const char*)`](../../GT5/linux/test_extradetail.cpp#L24)
- [`gt5_envshadow_car_begin(void)`](../../GT5/linux/test_extradetail.cpp#L25)
- [`gt5_envshadow_car_end(uint64_t)`](../../GT5/linux/test_extradetail.cpp#L26)
- [`gt5_carshadow_init(uint32_t, uint32_t)`](../../GT5/linux/test_extradetail.cpp#L27)
- [`gt5_carshadow_refresh(void)`](../../GT5/linux/test_extradetail.cpp#L28)
- [`gt5_carshadow_active(void)`](../../GT5/linux/test_extradetail.cpp#L29)
- [`gt5_carshadow_skip(ppu_context*)`](../../GT5/linux/test_extradetail.cpp#L30)
- [`gt5_carshadow_gov_near(int)`](../../GT5/linux/test_extradetail.cpp#L31)
- [`gt5_carshadow_fade_begin(ppu_context*)`](../../GT5/linux/test_extradetail.cpp#L32)
- [`gt5_carshadow_fade_end(ppu_context*)`](../../GT5/linux/test_extradetail.cpp#L33)
- [`ppu_register_function(uint64_t, void (*)(ppu_context*))`](../../GT5/linux/test_extradetail.cpp#L34)
- [`gt5_setting_float(const char* k, double d)`](../../GT5/linux/test_extradetail.cpp#L37)
- [`gt5_setting_is(const char* k, const char* v)`](../../GT5/linux/test_extradetail.cpp#L38): 1 stands for "auto"
- [`gt5_setting_str(const char*, char* b, size_t n)`](../../GT5/linux/test_extradetail.cpp#L44)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_extradetail.cpp#L45)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_extradetail.cpp#L47)
- [`ps3_qpc_us(void)`](../../GT5/linux/test_extradetail.cpp#L51)
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_extradetail.cpp#L52)
- [`cellGcm_refresh_us(void)`](../../GT5/linux/test_extradetail.cpp#L53)
- [`rsx_card_time_read(unsigned long long* us, unsigned* n)`](../../GT5/linux/test_extradetail.cpp#L54)
- [`rsx_frame_rate_half(void)`](../../GT5/linux/test_extradetail.cpp#L55)
- [`rsx_high_rate_want(void)`](../../GT5/linux/test_extradetail.cpp#L57)
- [`gt5_highfps_serial(void)`](../../GT5/linux/test_extradetail.cpp#L58)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_extradetail.cpp#L59)
- [`rsx_photo_wanted(void)`](../../GT5/linux/test_extradetail.cpp#L61)
- [`gt5_smoke_step(int step)`](../../GT5/linux/test_extradetail.cpp#L63)
- [`gt5_trees_step(int step)`](../../GT5/linux/test_extradetail.cpp#L65)
- [`gt5_daylight_wanted(void)`](../../GT5/linux/test_extradetail.cpp#L71): gt5\_daylight.cpp, test\_daylight.cpp
- [`gt5_daylight_course(uint32_t, uint32_t)`](../../GT5/linux/test_extradetail.cpp#L72)
- [`gt5_daylight_track_ready(void (*)(void))`](../../GT5/linux/test_extradetail.cpp#L73)
- [`gt5_daylight_second(int, float, float)`](../../GT5/linux/test_extradetail.cpp#L74)
- [`gt5_wet_wanted(void)`](../../GT5/linux/test_extradetail.cpp#L75): gt5\_wet.cpp, test\_wet.cpp
- [`gt5_wet_second(int, float, float)`](../../GT5/linux/test_extradetail.cpp#L76)
- [`gt5_roundtrees_second(int, float, float)`](../../GT5/linux/test_extradetail.cpp#L77): gt5\_roundtrees.cpp, test\_roundtrees.cpp
- [`gt5_auto_second(bool race, float, float, float, float busy, float)`](../../GT5/linux/test_extradetail.cpp#L78): gt5\_auto.cpp, test\_auto.cpp
- [`gt5_auto_beat(void)`](../../GT5/linux/test_extradetail.cpp#L79)
- [`gt5_autorate_beat(void)`](../../GT5/linux/test_extradetail.cpp#L80)
- [`gt5_auto_distance(void)`](../../GT5/linux/test_extradetail.cpp#L81)
- [`gt5_cmdpool_beat()`](../../GT5/linux/test_extradetail.cpp#L82)
- [`gt5_cmdpool_share()`](../../GT5/linux/test_extradetail.cpp#L83)
- [`check(const char* what, bool ok, double got)`](../../GT5/linux/test_extradetail.cpp#L86)
- [`shown_at(const Pc& pc, float f)`](../../GT5/linux/test_extradetail.cpp#L96)
- [`run(gt5_extradetail_rule& r, const Pc& pc, int seconds, int* lost, int* top)`](../../GT5/linux/test_extradetail.cpp#L102)
- [`rule()`](../../GT5/linux/test_extradetail.cpp#L114)
- [`be(const unsigned char* p)`](../../GT5/linux/test_extradetail.cpp#L165)
- [`near_to(float a, float b)`](../../GT5/linux/test_extradetail.cpp#L166)
- [`game_fn(ppu_context* ctx)`](../../GT5/linux/test_extradetail.cpp#L171)
- [`push(bool env)`](../../GT5/linux/test_extradetail.cpp#L183)
- [`car(int i)`](../../GT5/linux/test_extradetail.cpp#L195)
- [`elf(const char* path)`](../../GT5/linux/test_extradetail.cpp#L204)
- [`main(int argc, char** argv)`](../../GT5/linux/test_extradetail.cpp#L329)

## test_framerate.cpp

[GT5/linux/test\_framerate.cpp](../../GT5/linux/test_framerate.cpp), 181 lines

gt5\_framerate.cpp without the game: the search on a real executable given as argument, what the beat does to the number, and the wrappers of the script native and of the race's draw step, called through their descriptors; that the draw step is the function that writes the number is read from its code. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu test\_framerate.cpp ../src/gt5\_framerate.cpp ../src/gt5\_find.cpp; run: test\_framerate \<EBOOT.elf\>. Exit 0 = all found and all steps right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_framerate.cpp#L21)
- [`gt5_setting_is(const char*, const char*)`](../../GT5/linux/test_framerate.cpp#L22)
- [`cellPad_now_ms(void)`](../../GT5/linux/test_framerate.cpp#L23)
- [`rsx_frame_rate_set_switch(int*)`](../../GT5/linux/test_framerate.cpp#L24)
- [`rsx_frame_rate_set_beat(void (*fn)(void))`](../../GT5/linux/test_framerate.cpp#L25)
- [`gt5_highfps_beat(void)`](../../GT5/linux/test_framerate.cpp#L26)
- [`gt5_highfps_interval(int before)`](../../GT5/linux/test_framerate.cpp#L28)
- [`tail(void*)`](../../GT5/linux/test_framerate.cpp#L37)
- [`native(ppu_context*)`](../../GT5/linux/test_framerate.cpp#L38): what the game's native does: the script's number goes in
- [`draw(ppu_context*)`](../../GT5/linux/test_framerate.cpp#L48): the race's draw step: its own number goes in, every picture
- [`ppu_register_function(uint64_t addr, void (*fn)(ppu_context*))`](../../GT5/linux/test_framerate.cpp#L61)
- [`be(const unsigned char* p)`](../../GT5/linux/test_framerate.cpp#L64)
- [`put(uint32_t ea, uint32_t v)`](../../GT5/linux/test_framerate.cpp#L65)
- [`writes_it(uint32_t code, int depth)`](../../GT5/linux/test_framerate.cpp#L71): Does this function, or one it calls (at most `depth` calls down), write 1 or 2 to +0x1C of the application?
- [`main(int argc, char** argv)`](../../GT5/linux/test_framerate.cpp#L93)

## test_function_table.c

[GT5/linux/test\_function\_table.c](../../GT5/linux/test_function_table.c), 16 lines

The lifted code's list of functions, for tests that run a finder on an executable without the lifted code (test\_extradetail.cpp): filled at run time. A file of its own, as the readers' copy is declared const.

- [`test_function_table_add(uint64_t addr, void (*func)(void*))`](../../GT5/linux/test_function_table.c#L9)

## test_ghostrace.cpp

[GT5/linux/test\_ghostrace.cpp](../../GT5/linux/test_ghostrace.cpp), 341 lines

"Race the ghosts" (src/gt5\_ghostlap.h, src/gt5\_ghostrace.cpp) without the game: a lap cut out of a made-up replay of each kind, the car's place at a moment, the gap at the player's place, the clock between two steps, the camera, the shape; then the whole of it with lap files in a folder of its own, made-up steps of a race and made-up pictures. Build: clang++ -std=c++20 -ffp-contract=off -I../src test\_ghostrace.cpp ../src/gt5\_ghostrace.cpp -lpthread Run: test\_ghostrace \[an empty folder it may write to\]; without one only the first half. Exit 0 = all right.

Settings: `GT5_GHOST_RACE`

- [`check(bool good, const char* f, ...)`](../../GT5/linux/test_ghostrace.cpp#L23)
- [`Made::Made(int r, int e, int c)`](../../GT5/linux/test_ghostrace.cpp#L39)
- [`Made::put(uint64_t v, int k)`](../../GT5/linux/test_ghostrace.cpp#L49)
- [`Made::nought(uint64_t k)`](../../GT5/linux/test_ghostrace.cpp#L50)
- [`Made::real(float f)`](../../GT5/linux/test_ghostrace.cpp#L51)
- [`Made::frame(const std::vector<At>& cars)`](../../GT5/linux/test_ghostrace.cpp#L52)
- [`Made::file()`](../../GT5/linux/test_ghostrace.cpp#L73)
- [`on_track(double way, int lap, uint32_t ms, double aside = 0.0)`](../../GT5/linux/test_ghostrace.cpp#L86)
- [`ms_of(int f)`](../../GT5/linux/test_ghostrace.cpp#L94)
- [`made_up(int race, int entry, int car)`](../../GT5/linux/test_ghostrace.cpp#L97): Car 0: the end of a lap, a lap of 6 s, one of 5 s, the beginning of a third. Car 1: a lap of 7.5 s, gone for some frames in the middle.
- [`laps()`](../../GT5/linux/test_ghostrace.cpp#L113)
- [`clock_()`](../../GT5/linux/test_ghostrace.cpp#L165)
- [`camera()`](../../GT5/linux/test_ghostrace.cpp#L185)
- [`gt5_setting_bool(const char* key, int)`](../../GT5/linux/test_ghostrace.cpp#L234)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_ghostrace.cpp#L235)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_ghostrace.cpp#L236)
- [`gt5_radar_found(void)`](../../GT5/linux/test_ghostrace.cpp#L237)
- [`cellGcm_pictures_prepared(void)`](../../GT5/linux/test_ghostrace.cpp#L238)
- [`cellGcm_pictures_flipped(void)`](../../GT5/linux/test_ghostrace.cpp#L239)
- [`now()`](../../GT5/linux/test_ghostrace.cpp#L241)
- [`lap_file(const std::filesystem::path& p, uint64_t course, unsigned time, const char* name, ...)`](../../GT5/linux/test_ghostrace.cpp#L243)
- [`whole(const char* folder)`](../../GT5/linux/test_ghostrace.cpp#L252)
- [`main(int argc, char** argv)`](../../GT5/linux/test_ghostrace.cpp#L331)

## test_governor.cpp

[GT5/linux/test\_governor.cpp](../../GT5/linux/test_governor.cpp), 174 lines

Automatic detail (src/gt5\_governor.cpp) against PCs made of numbers: how many pictures a second each makes at each step, and how fast the race runs on it. What it must do: nothing on a PC that keeps up, whatever the screen shows; the steps a slow processor needs; and where a step wins nothing, give it back and not try it again in every race.

- [`ps3_on_loaded(void (*)(void))`](../../GT5/linux/test_governor.cpp#L16)
- [`gt5_setting_float(const char* key, double if_unset)`](../../GT5/linux/test_governor.cpp#L17)
- [`gt5_setting_is(const char*, const char*)`](../../GT5/linux/test_governor.cpp#L18)
- [`gt5_setting_str(const char*, char* b, size_t n)`](../../GT5/linux/test_governor.cpp#L19)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_governor.cpp#L20)
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_governor.cpp#L21)
- [`rsx_frame_rate_has_switch(void)`](../../GT5/linux/test_governor.cpp#L22)
- [`rsx_frame_rate_chosen30(void)`](../../GT5/linux/test_governor.cpp#L23)
- [`rsx_rate_requests(void)`](../../GT5/linux/test_governor.cpp#L24)
- [`rsx_photo_wanted(void)`](../../GT5/linux/test_governor.cpp#L25)
- [`rsx_high_rate_screen_read(int* mhz, int* sync)`](../../GT5/linux/test_governor.cpp#L26)
- [`gt5_cool_level(void)`](../../GT5/linux/test_governor.cpp#L27)
- [`gt5_car_detail_found(void)`](../../GT5/linux/test_governor.cpp#L28)
- [`gt5_car_passes_found(void)`](../../GT5/linux/test_governor.cpp#L29)
- [`gt5_world_shadow_found(void)`](../../GT5/linux/test_governor.cpp#L30)
- [`gt5_carlod_gov_attach(int)`](../../GT5/linux/test_governor.cpp#L31)
- [`gt5_carlod_gov_caps(float, float, float, int, int, int)`](../../GT5/linux/test_governor.cpp#L32)
- [`gt5_carlod_gov_draws(void)`](../../GT5/linux/test_governor.cpp#L33)
- [`gt5_car_shadow_rough_found(void)`](../../GT5/linux/test_governor.cpp#L34)
- [`gt5_carlod_gov_rough(int)`](../../GT5/linux/test_governor.cpp#L35)
- [`gt5_carshadow_found(void)`](../../GT5/linux/test_governor.cpp#L36)
- [`gt5_envshadow_found(void)`](../../GT5/linux/test_governor.cpp#L37)
- [`gt5_envshadow_gov_attach(void)`](../../GT5/linux/test_governor.cpp#L38)
- [`gt5_envshadow_gov_rate(int)`](../../GT5/linux/test_governor.cpp#L39)
- [`gt5_envshadow_gov_far(int)`](../../GT5/linux/test_governor.cpp#L40)
- [`gt5_ticks_wrap_for_governor(void)`](../../GT5/linux/test_governor.cpp#L41)
- [`gt5_world_detail_found(void)`](../../GT5/linux/test_governor.cpp#L42)
- [`gt5_carlod_gov_world(float)`](../../GT5/linux/test_governor.cpp#L43)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_governor.cpp#L44)
- [`gt5_telemetry_found(void)`](../../GT5/linux/test_governor.cpp#L45)
- [`gt5_car_state_fresh(void)`](../../GT5/linux/test_governor.cpp#L46)
- [`gt5_car_state_read(Gt5CarState* s)`](../../GT5/linux/test_governor.cpp#L47)
- [`run(double seconds, double (*fps)(int), double (*clock)(int))`](../../GT5/linux/test_governor.cpp#L55)
- [`race(double seconds, double (*fps)(int), double (*clock)(int))`](../../GT5/linux/test_governor.cpp#L73)
- [`want(const char* what, bool ok)`](../../GT5/linux/test_governor.cpp#L80)
- [`real(int)`](../../GT5/linux/test_governor.cpp#L85)
- [`all(int)`](../../GT5/linux/test_governor.cpp#L86)
- [`fifty(int)`](../../GT5/linux/test_governor.cpp#L87)
- [`thirty(int)`](../../GT5/linux/test_governor.cpp#L88)
- [`limited(int)`](../../GT5/linux/test_governor.cpp#L89): the card, or a limiter: no step wins anything
- [`slow(int step)`](../../GT5/linux/test_governor.cpp#L90)
- [`two_enough(int step)`](../../GT5/linux/test_governor.cpp#L92)
- [`busy_first(int step)`](../../GT5/linux/test_governor.cpp#L93): something else holds the first 20 s back
- [`slow_clock(int step)`](../../GT5/linux/test_governor.cpp#L94)
- [`main()`](../../GT5/linux/test_governor.cpp#L96)

## test_guestcopy.cpp

[GT5/linux/test\_guestcopy.cpp](../../GT5/linux/test_guestcopy.cpp), 186 lines

The game's memcpy (src/gt5\_guestcopy.cpp) without the game, with the runtime's real reservation code (spu\_coherency.c): the same bytes and result as a plain copy whatever lines are reserved, nothing outside touched, a held reservation is ended, a line is never seen half written under its lock, and the cases it leaves to the game's own loop. Run by check\_build.sh; builds on Windows too. With GUESTCOPY\_LIFT=\<file\> (the converted memcpy of a copy of the game) that one is the reference, and the time both take is printed.

- [`ppu_resv_break_line(uint64_t)`](../../GT5/linux/test_guestcopy.cpp#L37)
- [`spu_ch_wake(spu_context*)`](../../GT5/linux/test_guestcopy.cpp#L38)
- [`st(uint64_t a64, T v)`](../../GT5/linux/test_guestcopy.cpp#L42)
- [`rd32(uint64_t a)`](../../GT5/linux/test_guestcopy.cpp#L54)
- [`rd64(uint64_t a)`](../../GT5/linux/test_guestcopy.cpp#L55)
- [`rd16(uint64_t a)`](../../GT5/linux/test_guestcopy.cpp#L56)
- [`reference(ppu_context* c)`](../../GT5/linux/test_guestcopy.cpp#L67)
- [`reference(ppu_context* c)`](../../GT5/linux/test_guestcopy.cpp#L69)
- [`check(bool ok, const char* what)`](../../GT5/linux/test_guestcopy.cpp#L77)
- [`call(uint64_t to, uint64_t from, uint64_t n)`](../../GT5/linux/test_guestcopy.cpp#L79)
- [`main()`](../../GT5/linux/test_guestcopy.cpp#L85)

## test_highfps.cpp

[GT5/linux/test\_highfps.cpp](../../GT5/linux/test_highfps.cpp), 985 lines

Frame rate above 60 (gt5\_highfps.cpp) without the game: - the arithmetic by itself (gt5\_highfps.h); - with an executable given: the search, then the real wrappers around stand-ins for the game's functions, in a made-up race on a made-up clock: a race thread that makes a step every beat, a drawing thread that takes two states, and a car whose drawn places are compared with where it was at the time; - the hand-over with two real threads as fast as they can, and the game's script on a third; - a photo's shutter time (gt5\_shutter.cpp) in the same race while it stands still; - all of it again where the menus' clock (gt5\_menuclock.cpp) isn't in or only reports: races are what they were. Build (from GT5/linux, ps3recomp beside GT5)

Settings: `GT5_SPEED`

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_highfps.cpp#L68)
- [`ppu_register_function(uint64_t a, void (*fn)(ppu_context*))`](../../GT5/linux/test_highfps.cpp#L69)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_highfps.cpp#L70)
- [`cellGcm_clock_us(void)`](../../GT5/linux/test_highfps.cpp#L71)
- [`cellGcm_beat_time_us(void)`](../../GT5/linux/test_highfps.cpp#L78)
- [`cellGcm_refresh_us(void)`](../../GT5/linux/test_highfps.cpp#L79)
- [`ps3_host_sleep_on(void*, unsigned us)`](../../GT5/linux/test_highfps.cpp#L80)
- [`rsx_high_rate_want(void)`](../../GT5/linux/test_highfps.cpp#L87)
- [`gt5_telemetry_org_seen(uint32_t)`](../../GT5/linux/test_highfps.cpp#L88)
- [`rsx_high_rate_asked(void)`](../../GT5/linux/test_highfps.cpp#L89)
- [`rsx_high_rate_set(unsigned us)`](../../GT5/linux/test_highfps.cpp#L90)
- [`rsx_high_rate_ready(void)`](../../GT5/linux/test_highfps.cpp#L91)
- [`gt5_framerate_app(void)`](../../GT5/linux/test_highfps.cpp#L92)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_highfps.cpp#L93)
- [`cellGcm_fast_beat_on(void)`](../../GT5/linux/test_highfps.cpp#L94)
- [`gt5_menuclock_ready(const char** why)`](../../GT5/linux/test_highfps.cpp#L95)
- [`gt5_stepblend_start(void)`](../../GT5/linux/test_highfps.cpp#L97)
- [`gt5_moves_on(void)`](../../GT5/linux/test_highfps.cpp#L100)
- [`gt5_moves_step(uint32_t, uint32_t, double, double)`](../../GT5/linux/test_highfps.cpp#L101)
- [`gt5_moves_car(uint32_t, uint32_t, uint32_t, uint32_t)`](../../GT5/linux/test_highfps.cpp#L102)
- [`gt5_moves_camera(uint32_t, uint32_t, uint32_t)`](../../GT5/linux/test_highfps.cpp#L103)
- [`gt5_moves_end(uint32_t, uint32_t)`](../../GT5/linux/test_highfps.cpp#L104)
- [`rd(uint32_t ea)`](../../GT5/linux/test_highfps.cpp#L125)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_highfps.cpp#L126)
- [`rf(uint32_t ea)`](../../GT5/linux/test_highfps.cpp#L127)
- [`wf(uint32_t ea, double d)`](../../GT5/linux/test_highfps.cpp#L128)
- [`pose(double x, double y = 0, double z = 0, double yaw_deg = 0)`](../../GT5/linux/test_highfps.cpp#L132)
- [`arithmetic()`](../../GT5/linux/test_highfps.cpp#L141)
- [`state_write(uint32_t ea, const gt5hf::Pose& p)`](../../GT5/linux/test_highfps.cpp#L294)
- [`meter_publish(uint32_t m)`](../../GT5/linux/test_highfps.cpp#L300): GT5's hand-over: the step's result becomes the published pair; the next number written is one nobody holds.
- [`fake_step(ppu_context* c)`](../../GT5/linux/test_highfps.cpp#L309)
- [`fake_take(ppu_context* c)`](../../GT5/linux/test_highfps.cpp#L323)
- [`fake_end(ppu_context*)`](../../GT5/linux/test_highfps.cpp#L337)
- [`fake_car(ppu_context* c)`](../../GT5/linux/test_highfps.cpp#L338)
- [`fake_screen(ppu_context*)`](../../GT5/linux/test_highfps.cpp#L352)
- [`call(uint32_t opd, uint32_t self)`](../../GT5/linux/test_highfps.cpp#L359): as the game calls a vtable's function
- [`World::run()`](../../GT5/linux/test_highfps.cpp#L376)
- [`race(World& w, int n, const std::function<double(int)>& draw, ...)`](../../GT5/linux/test_highfps.cpp#L398): `n` pictures; what each shows. draw(i) = how long picture i takes the drawing thread, wait(i) = how long it waits for the card after it has started and before it takes the states.
- [`reset_game()`](../../GT5/linux/test_highfps.cpp#L440)
- [`shake(const std::vector<Shot>& s, size_t from, double v)`](../../GT5/linux/test_highfps.cpp#L459): The error of the drawn movement: how much the distance between two pictures differs from speed \* the time between them.
- [`executable(const char* path)`](../../GT5/linux/test_highfps.cpp#L467)
- [`share(uint32_t opd)`](../../GT5/linux/test_highfps.cpp#L505): Another class uses this descriptor too, as a mod might have it: not one to wrap.
- [`speed_x(int n)`](../../GT5/linux/test_highfps.cpp#L511): 300 km/h
- [`rate(const std::vector<Shot>& s, size_t from)`](../../GT5/linux/test_highfps.cpp#L512)
- [`rnd(double lo, double hi)`](../../GT5/linux/test_highfps.cpp#L514)
- [`one_rate(const char* what, int want, double fps_lo, double fps_hi, double draw_lo, double draw_hi, ...)`](../../GT5/linux/test_highfps.cpp#L516)
- [`made_up_race()`](../../GT5/linux/test_highfps.cpp#L540)
- [`two_threads()`](../../GT5/linux/test_highfps.cpp#L869): Two real threads: the hand-over as fast as it goes against pictures as fast as they go. Whatever is taken must be of one pass, with that pass's time.
- [`nothing()`](../../GT5/linux/test_highfps.cpp#L930): Something of the race isn't as expected: nothing goes in, and nothing is offered.
- [`main(int argc, char** argv)`](../../GT5/linux/test_highfps.cpp#L951)

## test_hudlay.cpp

[GT5/linux/test\_hudlay.cpp](../../GT5/linux/test_hudlay.cpp), 28 lines

The race display's places: "Reset all" can be undone (gt5\_hud\_layout.cpp). Settings are a map here.

Settings: `GT5_HUD_LAYOUT`, `GT5_HUD_LAYOUT_WAS`

- [`gt5_setting_str(const char* k,char* b,size_t n)`](../../GT5/linux/test_hudlay.cpp#L9)
- [`gt5_setting_set(const char* k,const char* v)`](../../GT5/linux/test_hudlay.cpp#L10)
- [`gt5_settings_on_change(const char* k,void(*f)(const char*,const char*,const char*,void*),void*)`](../../GT5/linux/test_hudlay.cpp#L11)
- [`is(const char* w,const std::string& a,const std::string& b)`](../../GT5/linux/test_hudlay.cpp#L13)
- [`main()`](../../GT5/linux/test_hudlay.cpp#L14)

## test_huge_code.c

[GT5/linux/test\_huge\_code.c](../../GT5/linux/test_huge_code.c), 55 lines

The test of huge\_code.c: 160 MB of code, one small function somewhere on each 4 KB page. All are called in a shuffled order before and after the move, and each must still give its own number. Then 4,000 of them over and over, for the time: about what a frame of the game touches (16 MB of code, all of it in the processor's caches). Prints both times.

- [`run(int n, int rounds, unsigned* bad)`](../../GT5/linux/test_huge_code.c#L16)
- [`main(void)`](../../GT5/linux/test_huge_code.c#L31)

## test_idlerate.cpp

[GT5/linux/test\_idlerate.cpp](../../GT5/linux/test_idlerate.cpp), 70 lines

gt5\_idlerate.cpp on Linux, without the game: with GT5\_BACKGROUND=1 the game is asked to run at 30 fps once its window has lost the keyboard (SDL's own note of it) and nobody plays, and back to normal once the window has it again; before SDL has started, and with the setting off, nothing is asked. SDL and the game are stood in for here. About eight seconds. Build: clang++ -std=c++20 -DGT5\_FOCUS\_SDL -I../src -I\<SDL2's include\> test\_idlerate.cpp. Exit 0 = all right.

Settings: `GT5_BACKGROUND`

- [`SDL_WasInit(Uint32 f)`](../../GT5/linux/test_idlerate.cpp#L14)
- [`SDL_GetKeyboardFocus(void)`](../../GT5/linux/test_idlerate.cpp#L15)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_idlerate.cpp#L16)
- [`gt5_setting_str(const char* key, char* buf, size_t cap)`](../../GT5/linux/test_idlerate.cpp#L17)
- [`gt5_cool_level(void)`](../../GT5/linux/test_idlerate.cpp#L22)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_idlerate.cpp#L23)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_idlerate.cpp#L24): a menu
- [`cellPad_race_pause_state(void)`](../../GT5/linux/test_idlerate.cpp#L25)
- [`cellPad_last_activity_ms(void)`](../../GT5/linux/test_idlerate.cpp#L26)
- [`cellPad_now_ms(void)`](../../GT5/linux/test_idlerate.cpp#L27): nobody has played for a minute
- [`gt5_menu_is_open(void)`](../../GT5/linux/test_idlerate.cpp#L28)
- [`rsx_replay_on(void)`](../../GT5/linux/test_idlerate.cpp#L29)
- [`rsx_frame_rate_has_switch(void)`](../../GT5/linux/test_idlerate.cpp#L30)
- [`rsx_rate_request(int who, int on)`](../../GT5/linux/test_idlerate.cpp#L31)
- [`look(const char* what, int want)`](../../GT5/linux/test_idlerate.cpp#L38)
- [`wait_ms(int ms)`](../../GT5/linux/test_idlerate.cpp#L44)
- [`main()`](../../GT5/linux/test_idlerate.cpp#L46)

## test_jobwait.cpp

[GT5/linux/test\_jobwait.cpp](../../GT5/linux/test_jobwait.cpp), 265 lines

The game's waits for a single SPU job (src/gt5\_jobwait.cpp) without the game. First the port's answer to "is this job done?" beside the game's own rule for it, on random numbers. Then a few hundred pictures: six SPUs take jobs from a list and write how far they are, as the job manager does (under the line's lock, then spu\_coh\_notify\_write), while two threads wait for jobs of it, as the game's main thread and the race's own do. Checked: no wait ends before its job is done, no wake is lost, every request for the list is taken back, and how long a thread was still asleep afterwards. The real spu\_coherency.c. test\_jobwait \[pictures\] \[work of a job in us\] \[2 = the waits of the 2.xx releases, 1 = those of 1.00\] \[broken\] GT5\_JOB\_WAIT=0: how it was before. "broken" with GT5\_JOB\_WAIT=2: the game's look gives wrong answers, the check has to see it. Built and run by check\_build.sh

- [`spu_ch_wake(spu_context*)`](../../GT5/linux/test_jobwait.cpp#L23)
- [`ppu_resv_break_line(uint32_t)`](../../GT5/linux/test_jobwait.cpp#L24)
- [`ps3_ab_on(const char*)`](../../GT5/linux/test_jobwait.cpp#L25)
- [`ps3_qpc_us(void)`](../../GT5/linux/test_jobwait.cpp#L26)
- [`cellSpurs_waited_for(unsigned ea, unsigned wid, int on, unsigned jobs)`](../../GT5/linux/test_jobwait.cpp#L34)
- [`cellSpurs_list_name(unsigned)`](../../GT5/linux/test_jobwait.cpp#L42)
- [`put16(uint32_t a, uint32_t v)`](../../GT5/linux/test_jobwait.cpp#L44)
- [`put32(uint32_t a, uint32_t v)`](../../GT5/linux/test_jobwait.cpp#L45)
- [`gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how)`](../../GT5/linux/test_jobwait.cpp#L50)
- [`look_as(ppu_context* c, bool broken)`](../../GT5/linux/test_jobwait.cpp#L61): The game's rule, written down once more from its code: the smallest of the seven against the step.
- [`look(ppu_context* c)`](../../GT5/linux/test_jobwait.cpp#L68)
- [`game_asks(ppu_context* c)`](../../GT5/linux/test_jobwait.cpp#L71): is it done? and marked so if it is
- [`game_waits(ppu_context* c)`](../../GT5/linux/test_jobwait.cpp#L84)
- [`cpu_us()`](../../GT5/linux/test_jobwait.cpp#L94): of this thread
- [`now_ns()`](../../GT5/linux/test_jobwait.cpp#L106)
- [`ticket(uint32_t t, uint32_t step, uint32_t gen)`](../../GT5/linux/test_jobwait.cpp#L108)
- [`wait_for(ppu_context* c, uint32_t t)`](../../GT5/linux/test_jobwait.cpp#L115): as src/native/ppu\_natives.txt has it built
- [`main(int argc, char** argv)`](../../GT5/linux/test_jobwait.cpp#L124)

## test_lapline.cpp

[GT5/linux/test\_lapline.cpp](../../GT5/linux/test_lapline.cpp), 326 lines

The lap lines (src/gt5\_lapline.cpp) on a made-up track: laps driven 60 updates a second, as gt5\_telemetry.cpp hands them over, and the files read back by a reader of this test's own. No game, no window.

- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_lapline.cpp#L12)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_lapline.cpp#L13)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_lapline.cpp#L14)
- [`ok(bool yes, const char* what)`](../../GT5/linux/test_lapline.cpp#L17)
- [`Track3::Track3()`](../../GT5/linux/test_lapline.cpp#L27)
- [`Track3::at(double d, float* o)`](../../GT5/linux/test_lapline.cpp#L36)
- [`Drive::lap()`](../../GT5/linux/test_lapline.cpp#L50)
- [`Drive::way(double t)`](../../GT5/linux/test_lapline.cpp#L51): (0 at the line, the lap's length at the end)
- [`Drive::speed(double t)`](../../GT5/linux/test_lapline.cpp#L52)
- [`car_at(const Drive& v, double t, uint64_t number)`](../../GT5/linux/test_lapline.cpp#L55)
- [`Player::send(uint32_t lt, int crossed, uint32_t done, double done_dist, bool done_whole = false)`](../../GT5/linux/test_lapline.cpp#L78)
- [`Player::lap(Drive next)`](../../GT5/linux/test_lapline.cpp#L89): Updates until the line, and over it. next: the drive after it.
- [`Player::step(double dt)`](../../GT5/linux/test_lapline.cpp#L106)
- [`Player::anew()`](../../GT5/linux/test_lapline.cpp#L114)
- [`read_file(const fs::path& f)`](../../GT5/linux/test_lapline.cpp#L119)
- [`files()`](../../GT5/linux/test_lapline.cpp#L141)
- [`clean()`](../../GT5/linux/test_lapline.cpp#L150)
- [`against(const File3& f, const Drive& v, double* worst_ms, double* worst_m, double* worst_v)`](../../GT5/linux/test_lapline.cpp#L153): How far a file is from the drive it was made of: the worst time and place of all its points.
- [`main()`](../../GT5/linux/test_lapline.cpp#L168)

## test_league.cpp

[GT5/linux/test\_league.cpp](../../GT5/linux/test_league.cpp), 507 lines

The ranked race's measuring (src/gt5\_league.h) on a made-up track: every PC of a room has its own judge, sees the other cars a little late and in an order of its own, and hears the others' words; the reports are compared with what really happened. No game, no window. test\_league --out FILE writes the reports of one race (league/test/game\_reports.json for the service's tests).

- [`ok(bool yes, const std::string& what)`](../../GT5/linux/test_league.cpp#L13)
- [`num(const std::string& j, const std::string& key, size_t from = 0)`](../../GT5/linux/test_league.cpp#L18)
- [`Track::Track()`](../../GT5/linux/test_league.cpp#L28)
- [`Track::at(double s, double d, float* pos, float* way)`](../../GT5/linux/test_league.cpp#L36): d: metres to the left of the middle
- [`World::room(int n, int laps_)`](../../GT5/linux/test_league.cpp#L71)
- [`World::shown(const Sim& c)`](../../GT5/linux/test_league.cpp#L92)
- [`World::step()`](../../GT5/linux/test_league.cpp#L104)
- [`World::run(double seconds)`](../../GT5/linux/test_league.cpp#L185)
- [`World::idle(double seconds)`](../../GT5/linux/test_league.cpp#L186)
- [`plain(double pace, double line)`](../../GT5/linux/test_league.cpp#L190): A plain driver: its own pace, its own line, slower in the bends.
- [`line_of(const std::string& report, int seat)`](../../GT5/linux/test_league.cpp#L195)
- [`whole_race(const char* out)`](../../GT5/linux/test_league.cpp#L201)
- [`contacts()`](../../GT5/linux/test_league.cpp#L263)
- [`nothing_happens()`](../../GT5/linux/test_league.cpp#L321)
- [`company()`](../../GT5/linux/test_league.cpp#L336)
- [`leaving()`](../../GT5/linux/test_league.cpp#L351)
- [`again()`](../../GT5/linux/test_league.cpp#L372)
- [`beside_the_road()`](../../GT5/linux/test_league.cpp#L394)
- [`files()`](../../GT5/linux/test_league.cpp#L413)
- [`late_news()`](../../GT5/linux/test_league.cpp#L447)
- [`cost()`](../../GT5/linux/test_league.cpp#L466)
- [`main(int argc, char** argv)`](../../GT5/linux/test_league.cpp#L492)

## test_league_file.cpp

[GT5/linux/test\_league\_file.cpp](../../GT5/linux/test_league_file.cpp), 107 lines

The league's files in the game (src/gt5\_league.cpp): race.txt taken up, the room's settings, the word to the others, the report at the end, the next race while the game runs, the race's time over. The game's own parts are stand-ins; a race of one lap in three seconds of real time. Run in an empty folder. No game, no window.

Settings: `GT5_LAN`

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_league_file.cpp#L13)
- [`ps3net_title_bound(unsigned short)`](../../GT5/linux/test_league_file.cpp#L14)
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/linux/test_league_file.cpp#L15)
- [`gt5_menu_notice(int, const char* en, const char*, unsigned)`](../../GT5/linux/test_league_file.cpp#L16)
- [`gt5_room_send(const void* p, int len, uint32_t ip)`](../../GT5/linux/test_league_file.cpp#L17)
- [`gt5_room_wake(void)`](../../GT5/linux/test_league_file.cpp#L18)
- [`ok(bool yes, const char* what)`](../../GT5/linux/test_league_file.cpp#L20)
- [`put(const std::string& text)`](../../GT5/linux/test_league_file.cpp#L21)
- [`race(const char* id, int laps, long long at, long long until)`](../../GT5/linux/test_league_file.cpp#L22)
- [`main()`](../../GT5/linux/test_league_file.cpp#L28)

## test_listwait.cpp

[GT5/linux/test\_listwait.cpp](../../GT5/linux/test_listwait.cpp), 174 lines

The game's wait for its SPU job list (src/gt5\_listwait.cpp) without the game: one thread asks "finished?" and sleeps 100 us until it is, as the game's main thread does, seven threads work through the list and write how far they are, as the SPUs do (under the line's lock, then spu\_coh\_notify\_write), and leave the list's workload some time after that. The real sys\_timer.c and spu\_coherency.c. Checked: the wait never ends before the list is finished, no wake is lost, and how long the thread was still asleep afterwards. test\_listwait \[frames\] \[work in us\] GT5\_LIST\_WAIT=0: how it was before Built and run by check\_build.sh; on Windows with clang-cl, synchronization.lib and winmm.lib.

- [`spu_ch_wake(spu_context*)`](../../GT5/linux/test_listwait.cpp#L27)
- [`ppu_resv_break_line(uint32_t)`](../../GT5/linux/test_listwait.cpp#L28)
- [`ps3_ab_on(const char*)`](../../GT5/linux/test_listwait.cpp#L29)
- [`ppu_thread_note_block(uint64_t)`](../../GT5/linux/test_listwait.cpp#L30)
- [`gt5_cool_level(void)`](../../GT5/linux/test_listwait.cpp#L34)
- [`ppu_log_host_chain(const char*)`](../../GT5/linux/test_listwait.cpp#L35)
- [`ps3_guest_system_time_us(void)`](../../GT5/linux/test_listwait.cpp#L36)
- [`ps3_qpc_us(void)`](../../GT5/linux/test_listwait.cpp#L37)
- [`put16(uint32_t a, uint32_t v)`](../../GT5/linux/test_listwait.cpp#L40)
- [`put32(uint32_t a, uint32_t v)`](../../GT5/linux/test_listwait.cpp#L41)
- [`get16(uint32_t a)`](../../GT5/linux/test_listwait.cpp#L42)
- [`get32(uint32_t a)`](../../GT5/linux/test_listwait.cpp#L43)
- [`list_finished(uint32_t obj, uint32_t n)`](../../GT5/linux/test_listwait.cpp#L48): The game's own function (Europe 2.11 0x00B99444).
- [`now_us()`](../../GT5/linux/test_listwait.cpp#L60)
- [`cpu_us()`](../../GT5/linux/test_listwait.cpp#L64): of this thread
- [`main(int argc, char** argv)`](../../GT5/linux/test_listwait.cpp#L77)

## test_loadwait.cpp

[GT5/linux/test\_loadwait.cpp](../../GT5/linux/test_loadwait.cpp), 745 lines

gt5\_loadwait.cpp without the game: what it finds in a real executable given as argument, and what its wraps do around stand-in functions (looks and sleeps, the beat, the logos' list) and to a page change that is made as the game makes one (its objects, its order, its virtual calls through the executable's own vtables). Build: clang++ -std=c++17 -I../src -I\<ps3recomp\>/runtime/ppu test\_loadwait.cpp ../src/gt5\_loadwait.cpp ../src/gt5\_find.cpp; run once per executable: test\_loadwait \<EBOOT.elf\>. Exit 0 = all found and all steps right.

Settings: `GT5_FAST_LOAD`, `GT5_LOGOS`, `GT5_PAGE_SPEED`

In the log: `[load]`

- [`gt5_busy_load(void)`](../../GT5/linux/test_loadwait.cpp#L31)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_loadwait.cpp#L50)
- [`ppu_register_function(uint64_t a, Fn f)`](../../GT5/linux/test_loadwait.cpp#L52)
- [`gt5_setting_float(const char* k, double d)`](../../GT5/linux/test_loadwait.cpp#L53)
- [`cellGcm_fast_beat(unsigned us, unsigned hold)`](../../GT5/linux/test_loadwait.cpp#L54)
- [`cellGcm_fast_beat_on(void)`](../../GT5/linux/test_loadwait.cpp#L55)
- [`cellGcm_refresh_us(void)`](../../GT5/linux/test_loadwait.cpp#L56)
- [`cellGcm_vblank_total(void)`](../../GT5/linux/test_loadwait.cpp#L58)
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_loadwait.cpp#L59)
- [`rsx_frame_rate_net_talks(void)`](../../GT5/linux/test_loadwait.cpp#L61)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_loadwait.cpp#L62)
- [`be(const unsigned char* p)`](../../GT5/linux/test_loadwait.cpp#L69)
- [`rd(uint32_t ea)`](../../GT5/linux/test_loadwait.cpp#L70)
- [`put(uint32_t ea, uint32_t v)`](../../GT5/linux/test_loadwait.cpp#L71)
- [`getf(uint32_t ea)`](../../GT5/linux/test_loadwait.cpp#L72)
- [`putf(uint32_t ea, float f)`](../../GT5/linux/test_loadwait.cpp#L73)
- [`paced(int least, int most, double can, double reading, double pause, int* top)`](../../GT5/linux/test_loadwait.cpp#L80): The pace of a race load: a PC that keeps at most `can` beats a second, `reading` of the time in file reads, a break of the looks after `pause` seconds (the display's beat meanwhile). The pace after two seconds.
- [`pace_check(void)`](../../GT5/linux/test_loadwait.cpp#L92)
- [`nap(uint64_t us)`](../../GT5/linux/test_loadwait.cpp#L124)
- [`fake_poll(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L125)
- [`fake_checkin(ppu_context*)`](../../GT5/linux/test_loadwait.cpp#L127)
- [`fake_exit(ppu_context*)`](../../GT5/linux/test_loadwait.cpp#L128)
- [`fake_none(ppu_context*)`](../../GT5/linux/test_loadwait.cpp#L129)
- [`fake_question(ppu_context* c, bool yes)`](../../GT5/linux/test_loadwait.cpp#L136)
- [`fake_ready(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L145)
- [`fake_view(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L146)
- [`fake_wait(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L147)
- [`fake_logo_wait(ppu_context*)`](../../GT5/linux/test_loadwait.cpp#L152)
- [`fake_logo_step(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L154): The logo list's step as the game does it: time passes, a step that is over hands on to the next.
- [`call(uint32_t opd, ppu_context& c)`](../../GT5/linux/test_loadwait.cpp#L174)
- [`running(uint32_t a)`](../../GT5/linux/test_loadwait.cpp#L215)
- [`run(uint32_t a, bool on)`](../../GT5/linux/test_loadwait.cpp#L216)
- [`restart(uint32_t a)`](../../GT5/linux/test_loadwait.cpp#L217)
- [`step_slot(uint32_t a, int slot, uint32_t context)`](../../GT5/linux/test_loadwait.cpp#L218): a virtual call, as the game's code makes it
- [`fake_step(ppu_context* c)`](../../GT5/linux/test_loadwait.cpp#L229)
- [`actor_frame(uint32_t a, uint32_t context)`](../../GT5/linux/test_loadwait.cpp#L246): 0x6F9364 / 0x641874
- [`game_frame(uint32_t n)`](../../GT5/linux/test_loadwait.cpp#L253): 0x6196D4 -\> 0x60F400
- [`new_transition(uint32_t tr, uint32_t out, uint32_t in)`](../../GT5/linux/test_loadwait.cpp#L269): 0x60E828 and the look for the two
- [`page_goes(uint32_t n, bool in)`](../../GT5/linux/test_loadwait.cpp#L275): 0x60F80C / 0x60FB98
- [`change(uint32_t n, uint32_t tr, uint32_t out, uint32_t in, int gap, ...)`](../../GT5/linux/test_loadwait.cpp#L285)
- [`about(int is, int want)`](../../GT5/linux/test_loadwait.cpp#L301)
- [`listen(bool on)`](../../GT5/linux/test_loadwait.cpp#L306)
- [`said()`](../../GT5/linux/test_loadwait.cpp#L312)
- [`count(const char* what)`](../../GT5/linux/test_loadwait.cpp#L322)
- [`pages(const uint32_t* nat, bool long_one)`](../../GT5/linux/test_loadwait.cpp#L330)
- [`logic(const uint32_t* nat, const uint32_t* logo)`](../../GT5/linux/test_loadwait.cpp#L515)
- [`vtable_of(const char* cls)`](../../GT5/linux/test_loadwait.cpp#L616): by the class's type information
- [`waits(const uint32_t* nat)`](../../GT5/linux/test_loadwait.cpp#L627)
- [`main(int argc, char** argv)`](../../GT5/linux/test_loadwait.cpp#L673)

## test_memgfx.cpp

[GT5/linux/test\_memgfx.cpp](../../GT5/linux/test_memgfx.cpp), 196 lines

Does the game know a place for all of its graphics memory? Its own graphics start-up, the table it fills there and its own "address -\> offset", run from its executable, with the hook of src/gt5\_memroom.cpp on it. Then the "wait here" jumps it writes where an SPU job is to put commands: do they stand there for all of main memory? No game, no window. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_memgfx.cpp ../src/gt5\_memroom.cpp ../src/gt5\_find.cpp run: test\_memgfx EBOOT.elf. Exit 0 = all right. MEMTEST\_FAULT=1: the hooks are in the build but do nothing (the run must fail); 2: they aren't in the build (the game must keep its 256 MB of both); 3: only the one of the jumps does nothing (must fail).

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_memgfx.cpp#L23)
- [`cellGcmSetIoRoom(uint32_t)`](../../GT5/linux/test_memgfx.cpp#L24)
- [`cellGcmSetLocalSize(uint32_t b)`](../../GT5/linux/test_memgfx.cpp#L25)
- [`gt5_ppu_hook_in_build(const char* n, unsigned*, int*)`](../../GT5/linux/test_memgfx.cpp#L26)
- [`gcm_io_offset_to_ea(uint32_t io)`](../../GT5/linux/test_memgfx.cpp#L27): as in the game: block by block
- [`check(const char* what, bool ok)`](../../GT5/linux/test_memgfx.cpp#L30)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_memgfx.cpp#L45): Only these run; whatever else they call says 0. The system's answer goes where the start-up wants it (r3: its frame + 0x9C).
- [`ppc_syscall(ppu_context* c)`](../../GT5/linux/test_memgfx.cpp#L68)
- [`call(uint32_t code, uint64_t a0, uint64_t a1 = 0, uint64_t a2 = 0, uint64_t a3 = 0, ...)`](../../GT5/linux/test_memgfx.cpp#L69)
- [`table()`](../../GT5/linux/test_memgfx.cpp#L78): The table "address -\> offset" reads: lwz rX,d(r2) or lis/addi in its first instructions.
- [`waits(uint32_t ea, uint32_t away)`](../../GT5/linux/test_memgfx.cpp#L93)
- [`touch(EXCEPTION_POINTERS* e)`](../../GT5/linux/test_memgfx.cpp#L118)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_memgfx.cpp#L125)
- [`main(int argc, char** argv)`](../../GT5/linux/test_memgfx.cpp#L127)

## test_memroom.cpp

[GT5/linux/test\_memroom.cpp](../../GT5/linux/test_memroom.cpp), 81 lines

The sizes of the game's memories (src/gt5\_memroom.cpp) without the game, on a real executable. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_memroom.cpp ../src/gt5\_memroom.cpp ../src/gt5\_find.cpp run: test\_memroom EBOOT.elf \[own\|bad\] (own: GT5\_HEAP\_ROOM=0 GT5\_GRAPHICS\_MB=0 are set; bad: the word's neighbour is damaged first, so nothing may be changed). Exit 0 = all right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_memroom.cpp#L16)
- [`cellGcmSetIoRoom(uint32_t b)`](../../GT5/linux/test_memroom.cpp#L17)
- [`cellGcmSetLocalSize(uint32_t b)`](../../GT5/linux/test_memroom.cpp#L18)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_memroom.cpp#L19)
- [`gcm_io_offset_to_ea(uint32_t)`](../../GT5/linux/test_memroom.cpp#L20)
- [`check(const char* what, bool ok)`](../../GT5/linux/test_memroom.cpp#L23)
- [`be(const unsigned char* p, int n)`](../../GT5/linux/test_memroom.cpp#L24)
- [`main(int argc, char** argv)`](../../GT5/linux/test_memroom.cpp#L26)

## test_memwatch.cpp

[GT5/linux/test\_memwatch.cpp](../../GT5/linux/test_memwatch.cpp), 524 lines

The game's own allocators, run from its executable, with the watch and the net (src/gt5\_memwatch.cpp) and the larger heap (src/gt5\_memroom.cpp) on them. No game, no window. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_memwatch.cpp ../src/gt5\_memwatch.cpp ../src/gt5\_memroom.cpp ../src/gt5\_raceroom.cpp ../src/gt5\_scenery.cpp ../src/gt5\_find.cpp; run: test\_memwatch EBOOT.elf (one process a run). Exit 0 = all right. Faults put in on purpose: MEMTEST\_FAULT=1 the hooks are left out, 2 a piece is written over the next one's header. The run must fail with either.

- [`gt5_roundtrees_ended(uint32_t heap)`](../../GT5/linux/test_memwatch.cpp#L29): gt5\_roundtrees.cpp
- [`rsx_scene_forget(uint32_t, uint32_t)`](../../GT5/linux/test_memwatch.cpp#L30): the renderer's kept scene (libs/video/rsx\_scene.c)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_memwatch.cpp#L32)
- [`cellGcmSetIoRoom(uint32_t)`](../../GT5/linux/test_memwatch.cpp#L33)
- [`cellGcmSetLocalSize(uint32_t)`](../../GT5/linux/test_memwatch.cpp#L34)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_memwatch.cpp#L35)
- [`gcm_io_offset_to_ea(uint32_t)`](../../GT5/linux/test_memwatch.cpp#L36)
- [`check(const std::string& what, bool ok)`](../../GT5/linux/test_memwatch.cpp#L47)
- [`ppu_call(uint32_t code, uint32_t lr, std::vector<uint64_t> a)`](../../GT5/linux/test_memwatch.cpp#L62)
- [`ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t, ...)`](../../GT5/linux/test_memwatch.cpp#L73)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_memwatch.cpp#L84)
- [`ppc_syscall(ppu_context* c)`](../../GT5/linux/test_memwatch.cpp#L104)
- [`touch(EXCEPTION_POINTERS* e)`](../../GT5/linux/test_memwatch.cpp#L117)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_memwatch.cpp#L124)
- [`toc_near(uint32_t code)`](../../GT5/linux/test_memwatch.cpp#L125): of the nearest descriptor before it, among the program's own (1.00 and 2.01 have several)
- [`main(int argc, char** argv)`](../../GT5/linux/test_memwatch.cpp#L138)

## test_menu_host.h

[GT5/linux/test\_menu\_host.h](../../GT5/linux/test_menu_host.h), 212 lines

The in-game menu on a real Vulkan device without the game and without a window (SDL's "dummy" video driver), for test\_menu\_sdl.cpp and test\_menu\_pages.cpp: the device, the "game's" picture with the menu over it, keys, controller and mouse.

- [`check(bool ok, const char* what)`](../../GT5/linux/test_menu_host.h#L30)
- [`mem_type(uint32_t bits, VkMemoryPropertyFlags f)`](../../GT5/linux/test_menu_host.h#L48)
- [`window_images(VkFormat fmt)`](../../GT5/linux/test_menu_host.h#L57)
- [`vulkan_start()`](../../GT5/linux/test_menu_host.h#L70)
- [`to(VkImage im, VkImageLayout a, VkImageLayout b)`](../../GT5/linux/test_menu_host.h#L118)
- [`picture(const char* save = nullptr)`](../../GT5/linux/test_menu_host.h#L136)
- [`wait_ms(int ms, const char* save = nullptr)`](../../GT5/linux/test_menu_host.h#L176)
- [`push_key(SDL_Scancode sc, bool up)`](../../GT5/linux/test_menu_host.h#L183)
- [`key(SDL_Scancode sc)`](../../GT5/linux/test_menu_host.h#L190)
- [`press(unsigned buttons, int ms = 60)`](../../GT5/linux/test_menu_host.h#L194)
- [`window_event(Uint8 what)`](../../GT5/linux/test_menu_host.h#L195)
- [`mouse(int x, int y, bool click)`](../../GT5/linux/test_menu_host.h#L201)

## test_menu_pages.cpp

[GT5/linux/test\_menu\_pages.cpp](../../GT5/linux/test_menu_pages.cpp), 255 lines

Pictures of everything the in-game menu can show, in every language, at one size, and a check that no text was cut and nothing lies outside its place.

test\_menu\_pages \<folder\> \<width\> \<height\> \[languages, "en,de"\] \[what, "graphics"\]

A size as wide as three screens side by side is taken for that (PS3\_TRIPLE): the menu stands on the middle one. Writes \<folder\>/\<width\>x\<height\>\_\<language\>\_\<what\>.png and one sheet per language with all of them side by side, small. Built as test\_menu\_sdl.cpp is (test\_menu\_host.h).

Settings: `GT5_HUD_RADAR`, `GT5_HUD_RADAR_STYLE`, `GT5_LAUNCH_WINDOW`, `GT5_OSD`, `LD_AA`, `LD_FRAMEGEN`, `LD_HDR`, `LD_HDR_PAPER`, `LD_REFLECTIONS`, `LD_RES_TARGET`, `LD_SHADOWS`, `PAD_BACKGROUND`, `PAD_DS_HAPTICS`, `PAD_HAP_ROAD`, `PS3_CAR_DETAIL`, `PS3_LANG`, `PS3_SKIP_INTRO`, `PS3_TRIPLE`

- [`scene()`](../../GT5/linux/test_menu_pages.cpp#L25)
- [`save(const char* what)`](../../GT5/linux/test_menu_pages.cpp#L46)
- [`shoot(const char* what)`](../../GT5/linux/test_menu_pages.cpp#L65)
- [`sheet()`](../../GT5/linux/test_menu_pages.cpp#L82)
- [`main(int argc, char** argv)`](../../GT5/linux/test_menu_pages.cpp#L94)

## test_menu_rows.cpp

[GT5/linux/test\_menu\_rows.cpp](../../GT5/linux/test_menu_rows.cpp), 434 lines

The rows of the F1 menu (src/menu/gt5\_menu\_rows.cpp) without the game and without a picture: which are there, what they say, what a press writes. Build: clang++ -std=c++20 -I\<runtime\>/runtime/settings -I../src/menu test\_menu\_rows.cpp ../src/menu/gt5\_menu\_rows.cpp, and gt5\_settings.c as C. Run it in a folder of its own. Exit 0 = all right.

Settings: `GT5_FREECAM`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_X`, `GT5_HUD_THEME`, `GT5_LAUNCH_WINDOW`, `GT5_LOOK`, `GT5_LOOK_FILE`, `GT5_LOOK_LUT`, `GT5_MENU_LANG`, `GT5_MUSIC`, `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_SPEED`, `GT5_UNIT_POWER`, `GT5_UNIT_SPEED`, `GT5_UNIT_TORQUE`, `GT5_VOLUME`, `LD_AA`, `LD_AA_PLAIN`, `LD_ANISO`, `LD_FRAMEGEN`, `LD_FRAMEGEN_MULT`, `LD_HDR`, `LD_HDR_PAPER`, `LD_REFLECTIONS`, `LD_RES_TARGET`, `LD_SHADOWS`, `PAD_HAP_ENGINE`, `PAD_HAP_ROAD`, `PAD_HAP_TYRES`, `PS3_DETAIL_DIST`, `PS3_LANG`, `PS3_MONITOR`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`, `PS3_WHEEL`

- [`check(const char* what, bool ok, const std::string& got =)`](../../GT5/linux/test_menu_rows.cpp#L17)
- [`gt5m::row_session(const char* key, bool on)`](../../GT5/linux/test_menu_rows.cpp#L32)
- [`row(const char* id)`](../../GT5/linux/test_menu_rows.cpp#L35)
- [`says(const char* id)`](../../GT5/linux/test_menu_rows.cpp#L42)
- [`stored(const char* key)`](../../GT5/linux/test_menu_rows.cpp#L43)
- [`press(const char* id, int dir)`](../../GT5/linux/test_menu_rows.cpp#L44)
- [`put(const char* key, const char* value)`](../../GT5/linux/test_menu_rows.cpp#L50)
- [`offers(const char* id, const char* name)`](../../GT5/linux/test_menu_rows.cpp#L51)
- [`list(const char* id)`](../../GT5/linux/test_menu_rows.cpp#L57)
- [`main(int argc, char** argv)`](../../GT5/linux/test_menu_rows.cpp#L59)

## test_menu_sdl.cpp

[GT5/linux/test\_menu\_sdl.cpp](../../GT5/linux/test_menu_sdl.cpp), 732 lines

The in-game menu as the Linux build has it, on a real Vulkan device, without the game: opened by F1 and by the controller's Select + Start, driven by keys, the controller and the mouse, a setting changed and written to settings.sh, screenshots, the messages of the PS3's own system, "Quit the game?" on Esc and on the window's X. SDL's "dummy" video driver: there is no window to see.

test\_menu\_sdl \[folder\] also writes what is on the screen as pictures (.ppm) there

Built from src/menu/{gt5\_menu,gt5\_menu\_ui,gt5\_menu\_vk,gt5\_menu\_sdl,gt5\_menu\_rows,gt5\_drift\_ui,gt5\_ghostrace\_ui,gt5\_shot\_file,gt5\_shot\_vk,gt5\_png,gt5\_photo,gt5\_photo\_file,gt5\_photo\_vk}.cpp, gt5\_binds.c, Dear ImGui and the runtime's gt5\_settings.c (linux/check\_build.sh). On Windows with -DGT5\_MENU\_SDL.

Settings: `GT5_LAUNCH_WINDOW`, `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_GRAIN`, `GT5_LOOK_LUT`, `GT5_LOOK_LUT_MIX`, `GT5_LOOK_PIXELS`, `GT5_LOOK_SHARPEN`, `GT5_LOOK_VIGNETTE`, `GT5_LOOK_WARM`, `GT5_MENU_LANG`, `GT5_MENU_STYLE`, `GT5_OSD`, `GT5_PHOTO_APERTURE`, `GT5_PHOTO_BORDER`, `GT5_PHOTO_CAPTION`, `GT5_PHOTO_CROP`, `GT5_PHOTO_PAN`, `GT5_PHOTO_SAMPLES`, `GT5_PHOTO_SHUTTER`, `GT5_PHOTO_SIZE`, `GT5_SHOT_DIR`, `LD_RES_TARGET`, `PS3_WINDOW_SIZE`

- [`shots()`](../../GT5/linux/test_menu_sdl.cpp#L26): The PNG a screenshot made: size and colour of the picture's corner and its middle, unpacked by the test itself (stb\_image).
- [`is_the_game(const std::string& f)`](../../GT5/linux/test_menu_sdl.cpp#L34)
- [`value(const char* k)`](../../GT5/linux/test_menu_sdl.cpp#L44)
- [`file()`](../../GT5/linux/test_menu_sdl.cpp#L45)
- [`look_test(const char* what, bool menus = false)`](../../GT5/linux/test_menu_sdl.cpp#L56)
- [`named_look(const char* name, const char* what)`](../../GT5/linux/test_menu_sdl.cpp#L91): a look with a name is a colour table (gt5\_look\_grades.h)
- [`scene(unsigned k, unsigned q, unsigned r, unsigned c)`](../../GT5/linux/test_menu_sdl.cpp#L102): The "game" shows another picture for every point of the lens, a few pictures after it was asked to, as the real one does.
- [`part_of_time(double steps)`](../../GT5/linux/test_menu_sdl.cpp#L110): which part of it the race is drawn at, of as many as the whole photo has pictures
- [`asked_now()`](../../GT5/linux/test_menu_sdl.cpp#L114): the point of the lens, and where in the window's pixel the picture has been moved to
- [`photo_picture(bool generated, const char* save = nullptr)`](../../GT5/linux/test_menu_sdl.cpp#L127)
- [`photo_test(const char* what, bool generated, unsigned samples, unsigned times = 1, unsigned drawn = 1)`](../../GT5/linux/test_menu_sdl.cpp#L149): A photo from the panel as it is, taken with Enter. times: as many points as the window has, each way; drawn: what the renderer does of it.
- [`photo_tests(bool all)`](../../GT5/linux/test_menu_sdl.cpp#L210)
- [`main(int argc, char** argv)`](../../GT5/linux/test_menu_sdl.cpp#L338)

## test_menu_stubs.h

[GT5/linux/test\_menu\_stubs.h](../../GT5/linux/test_menu_stubs.h), 169 lines

The parts of the game the in-game menu's pages ask, for test\_menu\_sdl.cpp: everything is found, so every row shows; nobody drives.

- [`gt5_party_view(party::View* out)`](../../GT5/linux/test_menu_stubs.h#L25)
- [`gt5_courselive_sheet(Gt5RoadSheet* o)`](../../GT5/linux/test_menu_stubs.h#L26): \[road\] no road changes here
- [`gt5_party_wanted(void)`](../../GT5/linux/test_menu_stubs.h#L28)
- [`gt5_party_blind(void)`](../../GT5/linux/test_menu_stubs.h#L29)
- [`gt5_car_passes_found(void)`](../../GT5/linux/test_menu_stubs.h#L30)
- [`gt5_envshadow_found(void)`](../../GT5/linux/test_menu_stubs.h#L31)
- [`gt5_hud_found(void)`](../../GT5/linux/test_menu_stubs.h#L32)
- [`gt5_skip_found(void)`](../../GT5/linux/test_menu_stubs.h#L33)
- [`gt5_world_shadow_found(void)`](../../GT5/linux/test_menu_stubs.h#L34)
- [`gt5_hud_pieces_reach(void)`](../../GT5/linux/test_menu_stubs.h#L35)
- [`gt5_autopilot_set(int)`](../../GT5/linux/test_menu_stubs.h#L36)
- [`gt5_freecam_set(int)`](../../GT5/linux/test_menu_stubs.h#L37)
- [`gt5_freecam_keys(unsigned)`](../../GT5/linux/test_menu_stubs.h#L38)
- [`gt5_freecam_mouse(int, int)`](../../GT5/linux/test_menu_stubs.h#L39)
- [`gt5_freecam_wheel(int)`](../../GT5/linux/test_menu_stubs.h#L40)
- [`gt5_freecam_reset(void)`](../../GT5/linux/test_menu_stubs.h#L41)
- [`gt5_freecam_follow(int)`](../../GT5/linux/test_menu_stubs.h#L42)
- [`gt5_freecam_pad(int, unsigned, int, int, int, int, int, int)`](../../GT5/linux/test_menu_stubs.h#L43)
- [`gt5_freecam_on(void)`](../../GT5/linux/test_menu_stubs.h#L47)
- [`gt5_freecam_state(void)`](../../GT5/linux/test_menu_stubs.h#L48)
- [`gt5_freecam_lens(double ox, double oy, double focus, double jx, double jy)`](../../GT5/linux/test_menu_stubs.h#L49)
- [`gt5_freecam_lens_taken(void)`](../../GT5/linux/test_menu_stubs.h#L50): the game has begun a picture with the last lens each time
- [`gt5_freecam_moves(void)`](../../GT5/linux/test_menu_stubs.h#L51)
- [`gt5_freecam_car_away(void)`](../../GT5/linux/test_menu_stubs.h#L52)
- [`gt5_shutter_open(int on)`](../../GT5/linux/test_menu_stubs.h#L56)
- [`gt5_shutter_can(void)`](../../GT5/linux/test_menu_stubs.h#L57)
- [`gt5_shutter_set(double steps, int with_car)`](../../GT5/linux/test_menu_stubs.h#L58)
- [`rsx_photo_want(int times)`](../../GT5/linux/test_menu_stubs.h#L61)
- [`rsx_photo_wanted(void)`](../../GT5/linux/test_menu_stubs.h#L62)
- [`rsx_photo_drawn(void)`](../../GT5/linux/test_menu_stubs.h#L63)
- [`rsx_photo_point(int x, int y)`](../../GT5/linux/test_menu_stubs.h#L64)
- [`rsx_fg_shows(void)`](../../GT5/linux/test_menu_stubs.h#L65): rsx\_framegen.h (asked on Windows only)
- [`rsx_photo_took(int* x, int* y)`](../../GT5/linux/test_menu_stubs.h#L66)
- [`gt5_freecam_pose(double pose[7])`](../../GT5/linux/test_menu_stubs.h#L67)
- [`gt5_music_next_song(void)`](../../GT5/linux/test_menu_stubs.h#L68)
- [`gt5_music_prev_song(void)`](../../GT5/linux/test_menu_stubs.h#L69)
- [`music_host_song(char*, int, char*, int, unsigned*)`](../../GT5/linux/test_menu_stubs.h#L70): \[song\] no music of the player's own
- [`gt5_race_course(void)`](../../GT5/linux/test_menu_stubs.h#L71)
- [`music_host_nonstop(void)`](../../GT5/linux/test_menu_stubs.h#L72)
- [`music_host_nonstop_live(void)`](../../GT5/linux/test_menu_stubs.h#L73)
- [`music_host_levels(float*, int)`](../../GT5/linux/test_menu_stubs.h#L74)
- [`gt5_menu_status_row(float*, float*)`](../../GT5/linux/test_menu_stubs.h#L75)
- [`gt5_menu_loading(float*)`](../../GT5/linux/test_menu_stubs.h#L76)
- [`gt5_replay_panel(float*, float*)`](../../GT5/linux/test_menu_stubs.h#L77)
- [`gt5_race_gauges(void)`](../../GT5/linux/test_menu_stubs.h#L78)
- [`gt5_spotter_light(float*, float*)`](../../GT5/linux/test_menu_stubs.h#L79)
- [`gt5_engineer_card(char*, size_t, float*, float*, int*)`](../../GT5/linux/test_menu_stubs.h#L80)
- [`gt5_telemetry_found(void)`](../../GT5/linux/test_menu_stubs.h#L81)
- [`gt5_telemetry_race_found(void)`](../../GT5/linux/test_menu_stubs.h#L82)
- [`gt5_car_state_fresh(void)`](../../GT5/linux/test_menu_stubs.h#L83)
- [`gt5_race_shown(void)`](../../GT5/linux/test_menu_stubs.h#L84)
- [`gt5_hud_on_screen(void)`](../../GT5/linux/test_menu_stubs.h#L85)
- [`gt5_car_state_read(Gt5CarState*)`](../../GT5/linux/test_menu_stubs.h#L86)
- [`gt5_telemetry_steer_hint(float)`](../../GT5/linux/test_menu_stubs.h#L87)
- [`gt5_telemetry_frame(void)`](../../GT5/linux/test_menu_stubs.h#L88)
- [`gt5_radar_found(void)`](../../GT5/linux/test_menu_stubs.h#L89)
- [`gt5_showcar_found(void)`](../../GT5/linux/test_menu_stubs.h#L90)
- [`gt5_racesave_found(void)`](../../GT5/linux/test_menu_stubs.h#L91): \[racesave\]
- [`gt5_racesave_here(void)`](../../GT5/linux/test_menu_stubs.h#L92)
- [`gt5_racesave_there(void)`](../../GT5/linux/test_menu_stubs.h#L93)
- [`gt5_racesave_waiting(void)`](../../GT5/linux/test_menu_stubs.h#L94)
- [`gt5_racesave_save(void)`](../../GT5/linux/test_menu_stubs.h#L95)
- [`gt5_racesave_go(void)`](../../GT5/linux/test_menu_stubs.h#L96)
- [`gt5_rewind_found(void)`](../../GT5/linux/test_menu_stubs.h#L97): \[rewind\]
- [`gt5_rewind_here(void)`](../../GT5/linux/test_menu_stubs.h#L98)
- [`gt5_rewind_going(void)`](../../GT5/linux/test_menu_stubs.h#L99)
- [`gt5_rewound_now(void)`](../../GT5/linux/test_menu_stubs.h#L100)
- [`gt5_rewind_button(int, int)`](../../GT5/linux/test_menu_stubs.h#L101)
- [`gt5_passcard_found(void)`](../../GT5/linux/test_menu_stubs.h#L102)
- [`gt5_passcard_rows_found(void)`](../../GT5/linux/test_menu_stubs.h#L103)
- [`gt5_passcard_beyond_latin(void)`](../../GT5/linux/test_menu_stubs.h#L104)
- [`gt5_tyres_read(Gt5TyreShow* out)`](../../GT5/linux/test_menu_stubs.h#L105)
- [`gt5_passcard_read(Gt5PassCard* out)`](../../GT5/linux/test_menu_stubs.h#L106)
- [`gt5_rules_read(Gt5RulesShow* out)`](../../GT5/linux/test_menu_stubs.h#L108)
- [`gt5_chat_read(Gt5ChatShow* out)`](../../GT5/linux/test_menu_stubs.h#L109)
- [`gt5_classes_read(Gt5ClassView* out)`](../../GT5/linux/test_menu_stubs.h#L111)
- [`gt5_classes_letter(uint32_t entry)`](../../GT5/linux/test_menu_stubs.h#L112)
- [`gt5_radar_read(Gt5Radar* out, float range)`](../../GT5/linux/test_menu_stubs.h#L114)
- [`gt5_ghostrace_wanted(void)`](../../GT5/linux/test_menu_stubs.h#L125): \[ghosts\] test\_ghostrace.cpp has them
- [`gt5_ghostrace_beyond_latin(void)`](../../GT5/linux/test_menu_stubs.h#L126)
- [`gt5_ghostrace_read(Gt5GhostPicture*)`](../../GT5/linux/test_menu_stubs.h#L127)
- [`gt5_radar_world(Gt5RadarWorld*)`](../../GT5/linux/test_menu_stubs.h#L128)
- [`inl_profile_in_use(int)`](../../GT5/linux/test_menu_stubs.h#L129)
- [`ps3_display_aspect(void)`](../../GT5/linux/test_menu_stubs.h#L131)
- [`ps3_display_triple(float* hidden)`](../../GT5/linux/test_menu_stubs.h#L132)
- [`ps3_display_triple_could(void*)`](../../GT5/linux/test_menu_stubs.h#L133)
- [`ps3_display_full(void*, int rect[4])`](../../GT5/linux/test_menu_stubs.h#L134)
- [`rsx_auto_res_own(void)`](../../GT5/linux/test_menu_stubs.h#L135)
- [`rsx_auto_res_most(void)`](../../GT5/linux/test_menu_stubs.h#L136)
- [`rsx_auto_res_top(void)`](../../GT5/linux/test_menu_stubs.h#L137)
- [`ps3_savedata_since_ms(void)`](../../GT5/linux/test_menu_stubs.h#L138)
- [`cellPad_race_pause_state(void)`](../../GT5/linux/test_menu_stubs.h#L140)
- [`rsx_replay_on(void)`](../../GT5/linux/test_menu_stubs.h#L141)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_menu_stubs.h#L143)
- [`cellPad_now_ms(void)`](../../GT5/linux/test_menu_stubs.h#L147)
- [`ps3_display_picture_shape(unsigned w, unsigned h)`](../../GT5/linux/test_menu_stubs.h#L149)
- [`gt5_auto_in_use(const char*, char*, size_t)`](../../GT5/linux/test_menu_stubs.h#L150)
- [`gt5_units_own(int*, int*)`](../../GT5/linux/test_menu_stubs.h#L151)
- [`cellPad_name(char* buf, int cap)`](../../GT5/linux/test_menu_stubs.h#L152)
- [`cellPad_symbol_device(void)`](../../GT5/linux/test_menu_stubs.h#L153)
- [`rsx_card_known(char*, size_t, unsigned* own_mb, int* shared)`](../../GT5/linux/test_menu_stubs.h#L154)
- [`rsx_card_time_read(unsigned long long* us, unsigned* pictures)`](../../GT5/linux/test_menu_stubs.h#L155): as busy as the test says
- [`ps3_host_language(char* out, size_t n)`](../../GT5/linux/test_menu_stubs.h#L167)

## test_menuclock.cpp

[GT5/linux/test\_menuclock.cpp](../../GT5/linux/test_menuclock.cpp), 1109 lines

The menus' own clock (gt5\_menuclock.cpp) without the game: - the arithmetic by itself (gt5\_menuclock.h); - with an executable given: the search (every place against the address it has in the disassembly), then the game's OWN functions, run from the executable by a small interpreter below, through the real wrappers: the showroom's and paint room's step, held buttons, garage cards, chasing actors, the loading bar, the text cursor, the easings. Each at 60 pictures a second against the same without the wrappers (it must be the same to the last bit), and at 15 to 1000 a second against where things are at 60 at the same time. What they call beyond their own sums (drawing, objects, physics) is a stand-in that notes the call; - a film

Settings: `GT5_MENU_CLOCK`

- [`gt5_setting_float(const char* key, double d)`](../../GT5/linux/test_menuclock.cpp#L60)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_menuclock.cpp#L61)
- [`ppu_register_function(uint64_t a, void (*fn)(ppu_context*))`](../../GT5/linux/test_menuclock.cpp#L62)
- [`cellGcm_clock_us(void)`](../../GT5/linux/test_menuclock.cpp#L63)
- [`cellGcm_refresh_us(void)`](../../GT5/linux/test_menuclock.cpp#L64)
- [`cellGcm_fast_beat_on(void)`](../../GT5/linux/test_menuclock.cpp#L65)
- [`gt5_framerate_app(void)`](../../GT5/linux/test_menuclock.cpp#L66)
- [`gt5_highfps_picture(double* a, double* b)`](../../GT5/linux/test_menuclock.cpp#L67)
- [`gt5_highfps_menu_begin(void)`](../../GT5/linux/test_menuclock.cpp#L68)
- [`gt5_highfps_menu_end(int may)`](../../GT5/linux/test_menuclock.cpp#L69)
- [`gt5_highfps_screen(void)`](../../GT5/linux/test_menuclock.cpp#L70)
- [`rd(uint32_t ea)`](../../GT5/linux/test_menuclock.cpp#L76)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_menuclock.cpp#L77)
- [`rf(uint32_t ea)`](../../GT5/linux/test_menuclock.cpp#L78)
- [`wf(uint32_t ea, double d)`](../../GT5/linux/test_menuclock.cpp#L79)
- [`arithmetic()`](../../GT5/linux/test_menuclock.cpp#L83)
- [`plain(uint32_t f, int deep)`](../../GT5/linux/test_menuclock.cpp#L143)
- [`rot(uint64_t v, unsigned n)`](../../GT5/linux/test_menuclock.cpp#L165)
- [`mask64(unsigned b, unsigned e)`](../../GT5/linux/test_menuclock.cpp#L166)
- [`dbl(uint64_t u)`](../../GT5/linux/test_menuclock.cpp#L171)
- [`raw(double d)`](../../GT5/linux/test_menuclock.cpp#L172)
- [`interpret(uint32_t pc, ppu_context* c)`](../../GT5/linux/test_menuclock.cpp#L174)
- [`real(ppu_context* c)`](../../GT5/linux/test_menuclock.cpp#L419)
- [`count(ppu_context* c)`](../../GT5/linux/test_menuclock.cpp#L420)
- [`call(uint32_t opd, uint32_t self, uint32_t second = 0, double f1 = 0)`](../../GT5/linux/test_menuclock.cpp#L430): as the game calls a vtable's function
- [`direct(uint32_t code, uint32_t toc, uint32_t self, uint32_t second = 0, double f1 = 0, ...)`](../../GT5/linux/test_menuclock.cpp#L442): a bl
- [`decode()`](../../GT5/linux/test_menuclock.cpp#L471): The decoder, as fast as it can: every free place gets the next picture at once.
- [`film_step(ppu_context* c)`](../../GT5/linux/test_menuclock.cpp#L490)
- [`stand_in(uint32_t, ppu_context* c)`](../../GT5/linux/test_menuclock.cpp#L502)
- [`sum_of_memory()`](../../GT5/linux/test_menuclock.cpp#L527)
- [`reset_menu()`](../../GT5/linux/test_menuclock.cpp#L534)
- [`picture(double us, unsigned refreshes, Total& t, Shot* out, const Shot* last)`](../../GT5/linux/test_menuclock.cpp#L570): One picture that covers `us`, `refreshes` of them by the pacer's count.
- [`play(double beats, double fps, const std::vector<int>& shape, Total& t)`](../../GT5/linux/test_menuclock.cpp#L618): `beats` beats at a rate: with a shape the pacer's whole refreshes, picture by picture; else more than 60, evenly spaced.
- [`at(const std::vector<Shot>& s, double t, const std::function<double(const Shot&)>& get)`](../../GT5/linux/test_menuclock.cpp#L647): between two pictures: a line
- [`until(const std::vector<Shot>& s, double from, double to, double part, ...)`](../../GT5/linux/test_menuclock.cpp#L658): Beats until something is `part` of the way from `from` to `to`.
- [`speeds(const std::vector<Shot>& s, const Total& t)`](../../GT5/linux/test_menuclock.cpp#L676): How fast each thing goes, 1 = as it should.
- [`line(const char* what, Speeds v, const Speeds& one)`](../../GT5/linux/test_menuclock.cpp#L701)
- [`film(const char* what, double fps, const std::vector<int>& shape, uint32_t length, ...)`](../../GT5/linux/test_menuclock.cpp#L710): A film of film\_den / film\_num pictures a second in a menu whose own cover `shape` refreshes, or are drawn `fps` times a second (no shape). Returns the film's speed, 1 = right.
- [`films(bool wrapped)`](../../GT5/linux/test_menuclock.cpp#L760)
- [`further(int i, uint32_t by)`](../../GT5/linux/test_menuclock.cpp#L790): Another region's copy of 2.11 or 2.17: each number `by` further on, or each by another distance (0), its two instructions to match, and something else in the old place.
- [`another_region(uint32_t by)`](../../GT5/linux/test_menuclock.cpp#L791)
- [`executable(const char* path, const std::string& mode, bool region, uint32_t by)`](../../GT5/linux/test_menuclock.cpp#L804)
- [`main(int argc, char** argv)`](../../GT5/linux/test_menuclock.cpp#L1078)

## test_menufill.cpp

[GT5/linux/test\_menufill.cpp](../../GT5/linux/test_menufill.cpp), 990 lines

The menus out to the edges of a wide picture (gt5\_menufill.cpp) without the game: made-up pages with widgets in the places and sizes the menus have, for each layout of a widget in memory (1.00, 2.01, 2.11), drawn through the real gt5\_menufill\_draw. The game's drawing is a stand-in that works out where each widget ends up, from the same fields and in the same order as the game's matrix code (2.11: 004FF63C), and can write to the widgets meanwhile, as the game's scripts do from their own thread. Checked: - 16:9: not a byte of the pages is written; - GT Life, the title menu, before a race, the results, a replay, the Tuning Shop: what goes out does, the rest stays; - what the game writes before, during and after a drawing: every picture shows the widgets in the same place; - the setting switched off, a widget hidden, another page of the menu, the shape changed: all is as the game had it

Settings: `GT5_MENU_FILL`

- [`ppu_register_function(uint64_t a, void (*fn)(ppu_context*))`](../../GT5/linux/test_menufill.cpp#L56)
- [`ps3_display_aspect(void)`](../../GT5/linux/test_menufill.cpp#L57)
- [`ps3_display_wide(void)`](../../GT5/linux/test_menufill.cpp#L58)
- [`ps3_display_triple(float*)`](../../GT5/linux/test_menufill.cpp#L59)
- [`gt5_setting_is(const char* key, const char* value)`](../../GT5/linux/test_menufill.cpp#L60)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_menufill.cpp#L61)
- [`gt5_ppu_hook_in_build(const char* name, unsigned*, int*)`](../../GT5/linux/test_menufill.cpp#L63)
- [`rd(uint32_t ea)`](../../GT5/linux/test_menufill.cpp#L72)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_menufill.cpp#L73)
- [`rf(uint32_t ea)`](../../GT5/linux/test_menufill.cpp#L74)
- [`wf(uint32_t ea, float f)`](../../GT5/linux/test_menufill.cpp#L75)
- [`text(const char* s)`](../../GT5/linux/test_menufill.cpp#L95)
- [`table(const std::string& cls)`](../../GT5/linux/test_menufill.cpp#L96)
- [`make(const char* cls, uint32_t parent, float x, float y, float w, float h, bool parts = false)`](../../GT5/linux/test_menufill.cpp#L107)
- [`page()`](../../GT5/linux/test_menufill.cpp#L136)
- [`show(uint32_t w, bool on)`](../../GT5/linux/test_menufill.cpp#L137)
- [`set_x(uint32_t w, float x)`](../../GT5/linux/test_menufill.cpp#L138)
- [`get_x(uint32_t w)`](../../GT5/linux/test_menufill.cpp#L139)
- [`draw_tree(uint32_t w, Rect g, float zx, float zy, float ox, float oy)`](../../GT5/linux/test_menufill.cpp#L148): g: the parent's box on the canvas, before its matrix
- [`game_draw(ppu_context* ctx)`](../../GT5/linux/test_menufill.cpp#L163)
- [`no_draw(ppu_context*)`](../../GT5/linux/test_menufill.cpp#L169)
- [`wrap()`](../../GT5/linux/test_menufill.cpp#L170)
- [`picture(uint32_t p, bool race = false)`](../../GT5/linux/test_menufill.cpp#L173)
- [`at(uint32_t w)`](../../GT5/linux/test_menufill.cpp#L179)
- [`is(uint32_t w, float x, float wide, float d = 0.6f)`](../../GT5/linux/test_menufill.cpp#L180)
- [`gone(uint32_t w)`](../../GT5/linux/test_menufill.cpp#L181)
- [`edges(uint32_t w)`](../../GT5/linux/test_menufill.cpp#L182)
- [`heap()`](../../GT5/linux/test_menufill.cpp#L184)
- [`same_heap(std::vector<unsigned char> a, std::vector<unsigned char> b)`](../../GT5/linux/test_menufill.cpp#L186): Are the pages as they were, but for the "changed" bits, which the game clears itself?
- [`setting(bool on)`](../../GT5/linux/test_menufill.cpp#L195)
- [`new_heap()`](../../GT5/linux/test_menufill.cpp#L196)
- [`home(bool parts = false)`](../../GT5/linux/test_menufill.cpp#L201)
- [`test_home()`](../../GT5/linux/test_menufill.cpp#L223)
- [`test_written_over()`](../../GT5/linux/test_menufill.cpp#L277): What the game writes over: a value it sets itself is its new one.
- [`test_pages()`](../../GT5/linux/test_menufill.cpp#L308)
- [`test_replay()`](../../GT5/linux/test_menufill.cpp#L350)
- [`test_slid()`](../../GT5/linux/test_menufill.cpp#L380)
- [`test_tuning()`](../../GT5/linux/test_menufill.cpp#L401)
- [`test_no_hook()`](../../GT5/linux/test_menufill.cpp#L449): A build without the hook for the direction keys: what has buttons stays in the middle, all else goes out.
- [`test_series()`](../../GT5/linux/test_menufill.cpp#L475): Pages come and go in the same memory, and more of them than are remembered.
- [`test_manual()`](../../GT5/linux/test_menufill.cpp#L507)
- [`test_first_release()`](../../GT5/linux/test_menufill.cpp#L524): What only 1.00 has: blurs behind popups and dialogs, a sheet higher than the picture, the title's "5" loose in the strip's group, Profile 100 further left, the manual's page to read and the news.
- [`test_seasonal()`](../../GT5/linux/test_menufill.cpp#L576): Seasonal Events: the widgets as the game had them (2.11 with the Master Mod).
- [`test_settings()`](../../GT5/linux/test_menufill.cpp#L612): A car's settings in the Tuning Shop as a whole, a part's window, and Arcade Mode's custom events.
- [`test_sheets()`](../../GT5/linux/test_menufill.cpp#L647)
- [`test_arcade()`](../../GT5/linux/test_menufill.cpp#L665)
- [`test_licence()`](../../GT5/linux/test_menufill.cpp#L685)
- [`test_photo()`](../../GT5/linux/test_menufill.cpp#L715)
- [`test_keys()`](../../GT5/linux/test_menufill.cpp#L739): The box the direction keys' search cuts to: that of a page with pieces out at the edges is as wide as the picture.
- [`test_memory()`](../../GT5/linux/test_menufill.cpp#L781)
- [`game_viewport(ppu_context* ctx)`](../../GT5/linux/test_menufill.cpp#L820): the answer: a script value with the numbers in an object of it
- [`test_cost()`](../../GT5/linux/test_menufill.cpp#L829)
- [`load(const char* path)`](../../GT5/linux/test_menufill.cpp#L849)
- [`made_up_code()`](../../GT5/linux/test_menufill.cpp#L867): The code that makes getViewport known, as 2.11 has it: lis r4 / lis r5 / addi r4,name / addi r5,descriptor.
- [`main(int argc, char** argv)`](../../GT5/linux/test_menufill.cpp#L895)

## test_moments.cpp

[GT5/linux/test\_moments.cpp](../../GT5/linux/test_moments.cpp), 247 lines

Without the game: which moments of a made-up race become clips (gt5\_moments.h), and cutting pieces out of a transport stream (menu/gt5\_rec\_ring.h). Build: clang++ -std=c++17 -I../src test\_moments.cpp Run: test\_moments \[stream.ts\]. Exit 0 = all right.

- [`ok(bool good, const char* what)`](../../GT5/linux/test_moments.cpp#L17)
- [`Sim::Sim()`](../../GT5/linux/test_moments.cpp#L30)
- [`Sim::now(bool finished = false, uint32_t total = 0)`](../../GT5/linux/test_moments.cpp#L31)
- [`Sim::run(double s, const std::function<void(double)>& f = nullptr)`](../../GT5/linux/test_moments.cpp#L46)
- [`Sim::swap(int a, int b)`](../../GT5/linux/test_moments.cpp#L50)
- [`near_(double a, double b, double d)`](../../GT5/linux/test_moments.cpp#L53)
- [`race()`](../../GT5/linux/test_moments.cpp#L55)
- [`finish()`](../../GT5/linux/test_moments.cpp#L107)
- [`joined()`](../../GT5/linux/test_moments.cpp#L153)
- [`stream()`](../../GT5/linux/test_moments.cpp#L184): A stream as FFmpeg makes it, as far as the ring looks at it: tables, a key frame every half second, audio between.
- [`main(int argc, char** argv)`](../../GT5/linux/test_moments.cpp#L231)

## test_moves.cpp

[GT5/linux/test\_moves.cpp](../../GT5/linux/test_moves.cpp), 375 lines

The record of what moves in a race (gt5\_moves.cpp, ps3recomp's rsx\_moves.h and .c) without the game: the real wrappers of gt5\_highfps.cpp, found in an executable of the game, around stand-ins for its functions (test\_highfps.cpp's), a made-up race of 16 cars with wheels and two cameras, and a reader that does what the renderer will: it takes a finished picture's corners to another moment with the record alone. Checked against where everything really was then. Build (from GT5/linux, ps3recomp beside GT5): clang -std=c17 -O2 -c ../../ps3recomp/libs/video/rsx\_moves.c -o rsx\_moves.o && clang++ -std=c++20 -O2 -pthread -I../src -I../../ps3recomp/runtime/ppu -I../../ps3recomp/include -I../../ps3recomp/libs/video test\_moves.cpp ../src/gt5\_moves.cpp ../src/gt5\_highfps.cpp ../src/gt5\_find.cpp rsx\_moves.o -o test\_moves Run: test\_moves \<EBOOT.elf\> \[against\|wrong\], once for each release

Settings: `GT5_SPEED`

- [`cellGcm_flip_request_count(void)`](../../GT5/linux/test_moves.cpp#L18)
- [`euler(double x, double y, double z, double q[4])`](../../GT5/linux/test_moves.cpp#L27)
- [`car_speed(int i)`](../../GT5/linux/test_moves.cpp#L34): metres a second: standing, creeping, up to 360 km/h
- [`car_at(int i, double step)`](../../GT5/linux/test_moves.cpp#L36): Where a car is at a time in steps of the race: along a bend, on a hill.
- [`on(const P7& a, const double q[4], double x, double y, double z)`](../../GT5/linux/test_moves.cpp#L47): something fixed to a thing
- [`spin_of(int i)`](../../GT5/linux/test_moves.cpp#L56): radians a second: up to 5 a step
- [`wheel_at(int i, int k, double step)`](../../GT5/linux/test_moves.cpp#L57)
- [`cam_at(int c, double step)`](../../GT5/linux/test_moves.cpp#L63): behind car 9, and one that turns on the spot
- [`put_state(uint32_t ea, const P7& p, double w)`](../../GT5/linux/test_moves.cpp#L72)
- [`car_obj(int i)`](../../GT5/linux/test_moves.cpp#L79)
- [`car_state(int i, uint32_t n)`](../../GT5/linux/test_moves.cpp#L80)
- [`cam_state(int c, uint32_t n)`](../../GT5/linux/test_moves.cpp#L81)
- [`many_step(ppu_context* c)`](../../GT5/linux/test_moves.cpp#L84)
- [`many_car(ppu_context* c)`](../../GT5/linux/test_moves.cpp#L106)
- [`cam_status(int c)`](../../GT5/linux/test_moves.cpp#L117)
- [`ask_camera(int c)`](../../GT5/linux/test_moves.cpp#L118)
- [`off(const P7& a, const P7& b)`](../../GT5/linux/test_moves.cpp#L128)
- [`turned(const P7& a, const P7& b)`](../../GT5/linux/test_moves.cpp#L129)
- [`find(const rsx_moves_step_rec& s, uint32_t id, int kind, int part = 0)`](../../GT5/linux/test_moves.cpp#L135)
- [`projection(double p[16])`](../../GT5/linux/test_moves.cpp#L142)
- [`view_of(const P7& c, double v[16])`](../../GT5/linux/test_moves.cpp#L143)
- [`project(const double pvm[16], const double c[3], double clip[4])`](../../GT5/linux/test_moves.cpp#L144)
- [`between(Worst& w, double now)`](../../GT5/linux/test_moves.cpp#L154): Between two of the game's pictures, at `now`: the newest two steps, and the picture's things moved there.
- [`many_race(World& w, int n, double draw_lo, double draw_hi, double every_us, ...)`](../../GT5/linux/test_moves.cpp#L227)
- [`show(const char* what, const Worst& w, double most = 1.5)`](../../GT5/linux/test_moves.cpp#L278)
- [`torn()`](../../GT5/linux/test_moves.cpp#L287): one thread hands in, two read as fast as they can
- [`main(int argc, char** argv)`](../../GT5/linux/test_moves.cpp#L321)

## test_nearparts.cpp

[GT5/linux/test\_nearparts.cpp](../../GT5/linux/test_nearparts.cpp), 236 lines

Src/gt5\_nearparts.cpp on a made-up track in a made-up memory. With a name: a track's file (taken out of the game's volume and unpacked) instead, its numbers printed.

- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_nearparts.cpp#L16)
- [`gt5_setting_float(const char* key, double)`](../../GT5/linux/test_nearparts.cpp#L17)
- [`gt5_memwatch_scene_of(uint32_t)`](../../GT5/linux/test_nearparts.cpp#L18)
- [`gt5_memwatch_for_scene(uint32_t, uint32_t size, uint32_t align, uint32_t)`](../../GT5/linux/test_nearparts.cpp#L19)
- [`is(const char* what, long long a, long long b)`](../../GT5/linux/test_nearparts.cpp#L27)
- [`wrf(uint32_t ea, float f)`](../../GT5/linux/test_nearparts.cpp#L28)
- [`track(int parts, int spots, bool old, int foreign, bool own_addresses)`](../../GT5/linux/test_nearparts.cpp#L33): parts: a row of boxes of 10 x 10 metres, 50 m apart; viewpoints at 0, 400, 800 ..; each names the two parts at it
- [`list(int spot)`](../../GT5/linux/test_nearparts.cpp#L53)
- [`drawn(uint32_t piece, int kind, int half)`](../../GT5/linux/test_nearparts.cpp#L63)
- [`addresses(uint32_t card)`](../../GT5/linux/test_nearparts.cpp#L81): What the game does with a model's offsets (2.11: 008C8534, one offset: 00EC8954): those from +6C on are places in the half on the graphics card.
- [`upright(bool own_addresses)`](../../GT5/linux/test_nearparts.cpp#L93): A track of an earlier game with a wall, a road, a wall and a ceiling on a road, a low kerb and a piece with a shadow of its own; each in its own piece.
- [`main(int argc, char** argv)`](../../GT5/linux/test_nearparts.cpp#L131)

## test_onegame.c

[GT5/linux/test\_onegame.c](../../GT5/linux/test_onegame.c), 12 lines

The "game" of test\_onegame.sh: src/gt5\_onegame.c is linked in as it is and runs before this.

- [`main(void)`](../../GT5/linux/test_onegame.c#L5)

## test_onegame.sh

[GT5/linux/test\_onegame.sh](../../GT5/linux/test_onegame.sh), 65 lines

One game per install: play.sh as it is and src/gt5\_onegame.c as it is, with a program that only waits in the game's place (check\_build.sh runs it; needs flock and python3).

- [`end_all()`](../../GT5/linux/test_onegame.sh#L8)
- [`ok()`](../../GT5/linux/test_onegame.sh#L14)
- [`said()`](../../GT5/linux/test_onegame.sh#L15)
- [`born()`](../../GT5/linux/test_onegame.sh#L16)
- [`words()`](../../GT5/linux/test_onegame.sh#L17)
- [`held()`](../../GT5/linux/test_onegame.sh#L50)

## test_openroof.cpp

[GT5/linux/test\_openroof.cpp](../../GT5/linux/test_openroof.cpp), 86 lines

Src/gt5\_openroof.h without the game: which cars, what is made, what is left alone, what stays behind. Build: clang++ -std=c++20 -I../src test\_openroof.cpp test\_openroof \<python\> \<empty folder\> \<GT5/scripts\> Exit 0 = all right.

- [`ok(bool good, const char* what)`](../../GT5/linux/test_openroof.cpp#L12)
- [`main(int argc, char** argv)`](../../GT5/linux/test_openroof.cpp#L14)

## test_owncar.cpp

[GT5/linux/test\_owncar.cpp](../../GT5/linux/test_owncar.cpp), 648 lines

A car of the player's own in the game's car database (src/gt5\_owncar.h), on a small made-up database: reading and writing the tables, a car's rows, names, parts, lists, numbers, the figures of car.txt, texts, paths, pictures, and what isn't as expected. Build: clang++ -std=c++20 -I../src test\_owncar.cpp Exit 0 = all right. test\_owncar \<folder\> the same on the tables of your own game: \<folder\>/\<TABLE\>.dbt ..., and the lists and scripts by their paths below it

- [`ok(bool good, const std::string& what)`](../../GT5/linux/test_owncar.cpp#L15)
- [`bytes(const std::string& s)`](../../GT5/linux/test_owncar.cpp#L16)
- [`no_tail(Bytes b)`](../../GT5/linux/test_owncar.cpp#L17)
- [`near_(double a, double b)`](../../GT5/linux/test_owncar.cpp#L18)
- [`file(const std::filesystem::path& p, Bytes* o)`](../../GT5/linux/test_owncar.cpp#L20)
- [`small()`](../../GT5/linux/test_owncar.cpp#L34)
- [`from(const std::map<std::string, Bytes>& v)`](../../GT5/linux/test_owncar.cpp#L123)
- [`cars_of(std::initializer_list<std::pair<const char*, const char*>> texts)`](../../GT5/linux/test_owncar.cpp#L125)
- [`World::get(const std::string& n)`](../../GT5/linux/test_owncar.cpp#L136)
- [`World::rows(const std::string& n)`](../../GT5/linux/test_owncar.cpp#L137)
- [`World::labels(const std::string& n)`](../../GT5/linux/test_owncar.cpp#L138)
- [`table_program(const std::map<std::string, Bytes>& base, const std::string& dir, bool room)`](../../GT5/linux/test_owncar.cpp#L142): What the game's program knows of makers, as the TUNER table has them (here and in the real game they are the same).
- [`codes(const std::string& xml, const std::string& what, const std::string& with)`](../../GT5/linux/test_owncar.cpp#L153): \<what code="..." with it in the line
- [`empty_showrooms(const std::map<std::string, Bytes>& base, const std::string& dir, const Built& b, ...)`](../../GT5/linux/test_owncar.cpp#L165): The showrooms that came into the dealership: each must have a car for sale, found the way the game does (the car's number, the maker's number in its row, the label its program has for that).
- [`first_row_of(uint32_t table, const Car& c)`](../../GT5/linux/test_owncar.cpp#L189)
- [`model_row(const World& w, const std::string& code)`](../../GT5/linux/test_owncar.cpp#L195)
- [`checks(const std::map<std::string, Bytes>& base, const std::string& dir, ...)`](../../GT5/linux/test_owncar.cpp#L202)
- [`program()`](../../GT5/linux/test_owncar.cpp#L356)
- [`png(int w, int h, int depth, int kind, const Bytes& px, const Bytes& colours)`](../../GT5/linux/test_owncar.cpp#L411): A PNG with nothing packed; how: the way each line is written (0 to 4), one after the other. px: the bytes of the lines.
- [`shown(const Bytes& f)`](../../GT5/linux/test_owncar.cpp#L447): What the graphics card makes of the game's file.
- [`apart(const Picture& a, const Picture& b)`](../../GT5/linux/test_owncar.cpp#L469): on the average, of 255, as seen on black
- [`write_png(const char* p, const Picture& s)`](../../GT5/linux/test_owncar.cpp#L476)
- [`pictures(const char* theirs, const char* out)`](../../GT5/linux/test_owncar.cpp#L478)
- [`main(int argc, char** argv)`](../../GT5/linux/test_owncar.cpp#L531)

## test_owncar_program.cpp

[GT5/linux/test\_owncar\_program.cpp](../../GT5/linux/test_owncar_program.cpp), 104 lines

Makers of the players' own in the lists of the game's program (src/gt5\_owncar.h, find\_program and put\_makers). The game's own code, run from its executable, makes the lists' beginnings and is asked for labels and numbers, before and after. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_owncar\_program.cpp ../src/gt5\_find.cpp Run: test\_owncar\_program EBOOT.elf \[folder with the car tables of that game: GENERIC\_CAR.dbt ...\]. Exit 0 = all right.

- [`ppc_enter(uint32_t, ppu_context*)`](../../GT5/linux/test_owncar_program.cpp#L12)
- [`ppc_syscall(ppu_context*)`](../../GT5/linux/test_owncar_program.cpp#L13)
- [`ok(bool good, const std::string& what)`](../../GT5/linux/test_owncar_program.cpp#L26)
- [`call(uint32_t code, uint64_t a, uint64_t b = 0)`](../../GT5/linux/test_owncar_program.cpp#L27)
- [`label_of(int k, uint32_t n)`](../../GT5/linux/test_owncar_program.cpp#L34)
- [`number_of(int k, const std::string& s)`](../../GT5/linux/test_owncar_program.cpp#L35)
- [`file(const std::string& p, std::vector<uint8_t>* d)`](../../GT5/linux/test_owncar_program.cpp#L36)
- [`main(int argc, char** argv)`](../../GT5/linux/test_owncar_program.cpp#L46)

## test_owncar_save.cpp

[GT5/linux/test\_owncar\_save.cpp](../../GT5/linux/test_owncar_save.cpp), 406 lines

Own cars and the save (src/gt5\_owncar\_save.h), on made-up saves: what lies on the disk names no own car, what the game gets has them again, and without the mod, with another donor, with a sold car or a broken file nothing else is touched. Build: clang++ -std=c++20 -I../src test\_owncar\_save.cpp -ldl (needs SQLite: Windows has it, Linux libsqlite3) Exit 0 = all right. test\_owncar\_save \<GT5.0\> \<folder of tables\> \[file\] the same with a save of your own (a copy is changed, in memory) and your game's tables; file: what the disk gets

- [`ok(bool good, const std::string& what)`](../../GT5/linux/test_owncar_save.cpp#L16)
- [`file(const std::filesystem::path& p, Bytes* o)`](../../GT5/linux/test_owncar_save.cpp#L19)
- [`put(const char* p, const Bytes& b)`](../../GT5/linux/test_owncar_save.cpp#L29)
- [`Tree::name(const std::string& s)`](../../GT5/linux/test_owncar_save.cpp#L35)
- [`Tree::map(uint32_t n)`](../../GT5/linux/test_owncar_save.cpp#L36)
- [`Tree::list(uint32_t n)`](../../GT5/linux/test_owncar_save.cpp#L37)
- [`Tree::u64(unsigned long long v)`](../../GT5/linux/test_owncar_save.cpp#L38)
- [`Tree::u32(uint32_t v)`](../../GT5/linux/test_owncar_save.cpp#L39)
- [`Tree::blob(const Bytes& x)`](../../GT5/linux/test_owncar_save.cpp#L40)
- [`Tree::car(const Bytes& x)`](../../GT5/linux/test_owncar_save.cpp#L41)
- [`Tree::block()`](../../GT5/linux/test_owncar_save.cpp#L42)
- [`car640(uint32_t code, uint32_t garage, const uint32_t* parts, uint32_t miles)`](../../GT5/linux/test_owncar_save.cpp#L53)
- [`make_db(const std::vector<G>& cars, Bytes* out)`](../../GT5/linux/test_owncar_save.cpp#L66)
- [`column(const Bytes& d640)`](../../GT5/linux/test_owncar_save.cpp#L78)
- [`make_save(const std::vector<G>& cars, const Bytes& driven, const Bytes& arcade, ...)`](../../GT5/linux/test_owncar_save.cpp#L79)
- [`seen(const Bytes& f)`](../../GT5/linux/test_owncar_save.cpp#L103): Everything a reader sees: each row, each number and block of the tree. skip: our own table left out.
- [`differing(const std::vector<std::string>& a, const std::vector<std::string>& b)`](../../GT5/linux/test_owncar_save.cpp#L127)
- [`ask(const Bytes& f, const std::string& what, int cols)`](../../GT5/linux/test_owncar_save.cpp#L134)
- [`change(const Bytes& f, const std::vector<std::pair<std::string, std::vector<Db::V>>>& what)`](../../GT5/linux/test_owncar_save.cpp#L143): as the game changes its save
- [`names_own(const Bytes& f)`](../../GT5/linux/test_owncar_save.cpp#L153): an own number in a place where a car is
- [`car(const char* id, uint32_t code, const char* donor, uint32_t donor_code, uint32_t donor_rows)`](../../GT5/linux/test_owncar_save.cpp#L175)
- [`parts_of(const Car& c, bool own, uint32_t* r)`](../../GT5/linux/test_owncar_save.cpp#L185)
- [`made_up()`](../../GT5/linux/test_owncar_save.cpp#L187)
- [`with_yours(const char* save, const char* tables, const char* keep)`](../../GT5/linux/test_owncar_save.cpp#L311)
- [`main(int argc, char** argv)`](../../GT5/linux/test_owncar_save.cpp#L397)

## test_owncore.cpp

[GT5/linux/test\_owncore.cpp](../../GT5/linux/test_owncore.cpp), 159 lines

Which core is given to the drawing thread, the on/off comparison against made-up frame rates, and on a machine with four fast cores with two logical processors each, the threads' real processors. Run by check\_build.sh; builds on Windows too.

- [`my_tid()`](../../GT5/linux/test_owncore.cpp#L13)
- [`mask_of(unsigned long tid)`](../../GT5/linux/test_owncore.cpp#L14)
- [`set_env(const char* k, const char* v)`](../../GT5/linux/test_owncore.cpp#L24)
- [`my_tid()`](../../GT5/linux/test_owncore.cpp#L29)
- [`mask_of(unsigned long tid)`](../../GT5/linux/test_owncore.cpp#L30)
- [`set_env(const char* k, const char* v)`](../../GT5/linux/test_owncore.cpp#L39)
- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_owncore.cpp#L44)
- [`noise()`](../../GT5/linux/test_owncore.cpp#L50)
- [`run(double base, double effect, double wobble, int preset, int n, int* on, double* mean)`](../../GT5/linux/test_owncore.cpp#L53): A run of n periods; returns the pairs it took, 0 = not decided. effect: what "on" does to the frame rate.
- [`main()`](../../GT5/linux/test_owncore.cpp#L69)

## test_padtime.cpp

[GT5/linux/test\_padtime.cpp](../../GT5/linux/test_padtime.cpp), 123 lines

gt5\_padtime.cpp without the game: the search on real executables given as arguments, and the rule on made-up PCs. Build: clang++ -std=c++17 -I../src test\_padtime.cpp ../src/gt5\_padtime.cpp ../src/gt5\_find.cpp; run: test\_padtime \[EBOOT.elf...\]. Exit 0 = all found and all steps right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_padtime.cpp#L21)
- [`gt5_setting_is(const char*, const char*)`](../../GT5/linux/test_padtime.cpp#L22)
- [`ps3_qpc_us(void)`](../../GT5/linux/test_padtime.cpp#L23)
- [`rsx_us_to_next_beat(void)`](../../GT5/linux/test_padtime.cpp#L24)
- [`cellPad_us_since_read(void)`](../../GT5/linux/test_padtime.cpp#L25)
- [`check(const char* what, bool ok, double got)`](../../GT5/linux/test_padtime.cpp#L29)
- [`run(int n, unsigned wake, unsigned poll, unsigned spike, int every, int* missed, ...)`](../../GT5/linux/test_padtime.cpp#L37): A PC whose thread wakes `wake` us late (now and then `spike`) and whose read takes `poll`: runs the rule over `n` refreshes
- [`be(const unsigned char* p)`](../../GT5/linux/test_padtime.cpp#L58)
- [`elf(const char* path)`](../../GT5/linux/test_padtime.cpp#L60)
- [`main(int argc, char** argv)`](../../GT5/linux/test_padtime.cpp#L94)

## test_party.cpp

[GT5/linux/test\_party.cpp](../../GT5/linux/test_party.cpp), 266 lines

The party games' rules on made-up drives (src/gt5\_party.h): Tag, Hide and seek and Cat and mouse from the countdown to the result, players who leave, two PCs' clocks, and the packets whole and broken. Build: clang++ -std=c++20 -I../src test\_party.cpp Exit 0 = all right.

- [`ok(bool good, const char* what)`](../../GT5/linux/test_party.cpp#L13)
- [`car(float x, float y, float vx = 0, float vy = 0, float fx = 1, float fy = 0)`](../../GT5/linux/test_party.cpp#L15)
- [`Room::Room(uint8_t game, int players, uint32_t seed = 7)`](../../GT5/linux/test_party.cpp#L23)
- [`Room::run(double s, void (*f)(Room&) = nullptr)`](../../GT5/linux/test_party.cpp#L28)
- [`Room::who(uint8_t role)`](../../GT5/linux/test_party.cpp#L37)
- [`Room::many(uint8_t role)`](../../GT5/linux/test_party.cpp#L38)
- [`main()`](../../GT5/linux/test_party.cpp#L41)

## test_party_room.cpp

[GT5/linux/test\_party\_room.cpp](../../GT5/linux/test_party_room.cpp), 162 lines

A game of Tag between three copies of the port's own code (src/gt5\_room.cpp, src/gt5\_party.cpp), each its own program with its own address on this PC (127.0.0.2 to .4), over real sockets: the first one owns the room. The cars are made up: who is it drives to the next one's place, 100 metres on, and touches it. All three have to tell the same story. Build: clang++ -std=c++20 -I../src -I\<ps3recomp\>/runtime/ppu test\_party\_room.cpp ../src/gt5\_room.cpp ../src/gt5\_party.cpp -lpthread Takes 30 seconds. Exit 0 = all right.

Settings: `GT5_LAN`, `GT5_PARTY`

- [`gt5_league_wanted(void)`](../../GT5/linux/test_party_room.cpp#L34): test\_league\_file.cpp
- [`gt5_league_run(double)`](../../GT5/linux/test_party_room.cpp#L35)
- [`gt5_league_packet(room::In&)`](../../GT5/linux/test_party_room.cpp#L36)
- [`now()`](../../GT5/linux/test_party_room.cpp#L42)
- [`ip_of(int i)`](../../GT5/linux/test_party_room.cpp#L43)
- [`ip4(const std::string& s)`](../../GT5/linux/test_party_room.cpp#L44)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_party_room.cpp#L48)
- [`cellGame_get_title_id(void)`](../../GT5/linux/test_party_room.cpp#L49)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_party_room.cpp#L50)
- [`ps3_indirect_call_to(ppu_context*, uint32_t)`](../../GT5/linux/test_party_room.cpp#L51)
- [`gt5_setting_bool(const char*, int d)`](../../GT5/linux/test_party_room.cpp#L52)
- [`gt5_setting_str(const char* k, char* b, size_t n)`](../../GT5/linux/test_party_room.cpp#L53)
- [`gt5_settings_path(void)`](../../GT5/linux/test_party_room.cpp#L54)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_party_room.cpp#L55)
- [`ps3net_side_open(unsigned short port)`](../../GT5/linux/test_party_room.cpp#L56)
- [`ps3net_side_send(const void* p, int len, uint32_t ip)`](../../GT5/linux/test_party_room.cpp#L63)
- [`ps3net_side_recv(void* out, int max, uint32_t* ip, int wait_ms)`](../../GT5/linux/test_party_room.cpp#L72)
- [`ps3net_title_bound(unsigned short)`](../../GT5/linux/test_party_room.cpp#L84)
- [`ps3net_title_connected_to(unsigned short)`](../../GT5/linux/test_party_room.cpp#L85): the third can't tell: there is one room only
- [`gt5_race_shown(void)`](../../GT5/linux/test_party_room.cpp#L86)
- [`rsx_replay_on(void)`](../../GT5/linux/test_party_room.cpp#L87)
- [`gt5_race_course(void)`](../../GT5/linux/test_party_room.cpp#L88)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_party_room.cpp#L89)
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/linux/test_party_room.cpp#L90)
- [`gt5_hudlay_hide(const char*, int)`](../../GT5/linux/test_party_room.cpp#L91)
- [`gt5_car_state_fresh(void)`](../../GT5/linux/test_party_room.cpp#L92)
- [`gt5_car_state_read(Gt5CarState* s)`](../../GT5/linux/test_party_room.cpp#L93)
- [`gt5_radar_world(Gt5RadarWorld* w)`](../../GT5/linux/test_party_room.cpp#L94)
- [`copy(int me)`](../../GT5/linux/test_party_room.cpp#L103): one line per piece of news, on stdout
- [`main(int argc, char** argv)`](../../GT5/linux/test_party_room.cpp#L137)

## test_passcard.cpp

[GT5/linux/test\_passcard.cpp](../../GT5/linux/test_passcard.cpp), 257 lines

gt5\_passcard.cpp without the game: when a change of places is an overtake, the cards one after the other, what it finds in a real executable given as argument, and how it asks the game for a car's name (stand-ins for the game's two functions). Build: clang++ -std=c++17 -I../src -I\<ps3recomp\>/runtime/ppu test\_passcard.cpp ../src/gt5\_passcard.cpp ../src/gt5\_classes.cpp ../src/gt5\_find.cpp Run: test\_passcard, or once per executable: test\_passcard \<EBOOT.elf\>. Exit 0 = all right.

Settings: `GT5_CLASSES`, `GT5_HUD_NAMES`, `GT5_HUD_OVERTAKE`

- [`gt5_setting_bool(const char* k, int)`](../../GT5/linux/test_passcard.cpp#L31)
- [`gt5_setting_is(const char* k, const char* v)`](../../GT5/linux/test_passcard.cpp#L33)
- [`gt5_hud_rows_found(void)`](../../GT5/linux/test_passcard.cpp#L34)
- [`gt5_settings_on_change(const char* key, Changed fn, void*)`](../../GT5/linux/test_passcard.cpp#L38)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_passcard.cpp#L39)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_passcard.cpp#L40)
- [`gt5_telemetry_race_found(void)`](../../GT5/linux/test_passcard.cpp#L41)
- [`gt5_telemetry_race_cars(uint32_t, uint64_t* car, int max)`](../../GT5/linux/test_passcard.cpp#L42)
- [`rsx_replay_on(void)`](../../GT5/linux/test_passcard.cpp#L48)
- [`gt5_rewind_going(void)`](../../GT5/linux/test_passcard.cpp#L49)
- [`gt5_hook_note(void)`](../../GT5/linux/test_passcard.cpp#L52)
- [`ok(bool good, const char* what)`](../../GT5/linux/test_passcard.cpp#L56)
- [`put(uint32_t ea, uint32_t v)`](../../GT5/linux/test_passcard.cpp#L57)
- [`ps3_indirect_call_to(ppu_context* ctx, uint32_t target)`](../../GT5/linux/test_passcard.cpp#L61)
- [`rule()`](../../GT5/linux/test_passcard.cpp#L89)
- [`rows()`](../../GT5/linux/test_passcard.cpp#L127): The running order names the cars: after cards(), whose cars are the race's
- [`cards()`](../../GT5/linux/test_passcard.cpp#L152)
- [`main(int argc, char** argv)`](../../GT5/linux/test_passcard.cpp#L202)

## test_paused_view.cpp

[GT5/linux/test\_paused\_view.cpp](../../GT5/linux/test_paused_view.cpp), 82 lines

The camera's changes shown while the race is paused (src/gt5\_paused\_view.h), with made-up cameras. clang++ -std=c++17 -I GT5/src GT5/linux/test\_paused\_view.cpp && ./a.out

- [`check(bool ok, const char* what)`](../../GT5/linux/test_paused_view.cpp#L9)
- [`view_of(const double p[3], double yaw, double pitch, float m[16], float back[3])`](../../GT5/linux/test_paused_view.cpp#L12): The view of an eye at p that looks along yaw and pitch (radians): the inverse of (right, up, back, position).
- [`eye_of(const float m[16], double e[3])`](../../GT5/linux/test_paused_view.cpp#L26)
- [`fov_of(const float m[16])`](../../GT5/linux/test_paused_view.cpp#L30)
- [`proj_of(double fovy, float m[16])`](../../GT5/linux/test_paused_view.cpp#L31)
- [`main()`](../../GT5/linux/test_paused_view.cpp#L38)

## test_png.cpp

[GT5/linux/test\_png.cpp](../../GT5/linux/test_png.cpp), 114 lines

Src/menu/gt5\_png.cpp: pictures of many sizes and kinds written, unpacked by another program's code (stb\_image) and compared bit for bit; the file's own sums worked out again the slow way; a file that can't be written leaves nothing behind.

test\_png \[large\] large: also the time and the size of a photo of 7680 x 4320 at 16 bits

- [`check(bool ok, const char* what, unsigned w, unsigned h)`](../../GT5/linux/test_png.cpp#L19)
- [`rnd()`](../../GT5/linux/test_png.cpp#L20)
- [`file(const char* f)`](../../GT5/linux/test_png.cpp#L22)
- [`be(const uint8_t* p)`](../../GT5/linux/test_png.cpp#L30)
- [`sound(const std::vector<uint8_t>& f)`](../../GT5/linux/test_png.cpp#L33): The chunks' sums bit by bit, their order, and that the packed stream ends with the sum of what is in it.
- [`value(int kind, unsigned x, unsigned y, int c, unsigned w)`](../../GT5/linux/test_png.cpp#L60)
- [`main(int argc, char** argv)`](../../GT5/linux/test_png.cpp#L72)

## test_pspcars.cpp

[GT5/linux/test\_pspcars.cpp](../../GT5/linux/test_pspcars.cpp), 98 lines

GT5\_PSP\_CARS (src/gt5\_pspcars.cpp): the number in the game's script, changed as the script is read. Without the game. test\_pspcars made-up scripts, read in every size test\_pspcars \<script.adc\>... ... and the game's own packed\_main\_loop.adc (unpacked): one number of it changes, nothing else Build: clang++ -std=c++20 -O2 -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_pspcars.cpp. Exit 0 = all right.

- [`gt5_setting_int(const char*, int def)`](../../GT5/linux/test_pspcars.cpp#L10)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_pspcars.cpp#L10)
- [`check(const char* what, bool ok, double v = 0)`](../../GT5/linux/test_pspcars.cpp#L12)
- [`num(Bytes& o, uint32_t v)`](../../GT5/linux/test_pspcars.cpp#L15)
- [`word(Bytes& o, uint32_t v)`](../../GT5/linux/test_pspcars.cpp#L16)
- [`function(Bytes& o, uint8_t op, uint32_t name, uint32_t file, uint32_t value, ...)`](../../GT5/linux/test_pspcars.cpp#L18): A function with nothing in it but a number, as the game's compiler writes it (op 0A or 14).
- [`script(uint32_t before, uint32_t* at, uint32_t value = 50, uint8_t op = 0x14, ...)`](../../GT5/linux/test_pspcars.cpp#L27): A script with `before` names ahead of the ones that matter; at: where the number is.
- [`read(const Bytes& f, uint32_t piece, uint32_t reader = 0x30001000)`](../../GT5/linux/test_pspcars.cpp#L43): The game's reader: file bytes into memory in pieces (piece 0: sizes at random, as names and numbers come), the hook after each.
- [`with(Bytes f, uint32_t at, uint32_t v)`](../../GT5/linux/test_pspcars.cpp#L60)
- [`main(int argc, char** argv)`](../../GT5/linux/test_pspcars.cpp#L62)

## test_purecall.cpp

[GT5/linux/test\_purecall.cpp](../../GT5/linux/test_purecall.cpp), 65 lines

gt5\_purecall.cpp: the call does nothing and is noted; a tight loop, and GT5\_PURE\_CALL=0, end the game.

test\_purecall the usual way, then a loop test\_purecall off with GT5\_PURE\_CALL=0

- [`put32(uint32_t a, uint32_t v)`](../../GT5/linux/test_purecall.cpp#L25)
- [`frame(uint32_t sp, uint32_t up, uint32_t lr)`](../../GT5/linux/test_purecall.cpp#L26)
- [`main(int argc, char** argv)`](../../GT5/linux/test_purecall.cpp#L28)

## test_racefacts.cpp

[GT5/linux/test\_racefacts.cpp](../../GT5/linux/test_racefacts.cpp), 148 lines

The numbers the port goes by in a race, against the game's own code, for each release of the game: where the saved race and the rewind find what has no name of its own (gt5\_racesave.cpp kWhere, gt5\_rewind\_game.h kRel): for each number one place in the code that reads or makes that very thing, the same instruction of the same function in every release; the table of the heap's sizes, and the names of the classes that are the race (kRules); the word that says whether a race's cars are loaded with their cabins (gt5\_racecars.cpp), and what Hard mode and the cars' names go by. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu test\_racefacts.cpp ../src/gt5\_find.cpp Run: test\_racefacts EBOOT.elf. Exit 0 = all right.

- [`gt5_setting_bool(const char*, int d)`](../../GT5/linux/test_racefacts.cpp#L26)
- [`gt5_setting_float(const char*, double d)`](../../GT5/linux/test_racefacts.cpp#L27)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_racefacts.cpp#L28)
- [`ps3_on_loaded(void (*)(void))`](../../GT5/linux/test_racefacts.cpp#L29)
- [`gt5_menu_notice(int, const char*, const char*, unsigned)`](../../GT5/linux/test_racefacts.cpp#L30)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_racefacts.cpp#L31)
- [`gt5_main_heap(void)`](../../GT5/linux/test_racefacts.cpp#L32)
- [`gt5_telemetry_org(void)`](../../GT5/linux/test_racefacts.cpp#L33)
- [`gt5_telemetry_places(float*, int)`](../../GT5/linux/test_racefacts.cpp#L34)
- [`gt5_event_mode(void)`](../../GT5/linux/test_racefacts.cpp#L35)
- [`gt5_hardcore_wanted(void)`](../../GT5/linux/test_racefacts.cpp#L36)
- [`gt5_race_hands(void)`](../../GT5/linux/test_racefacts.cpp#L37)
- [`gt5_wet_line(void)`](../../GT5/linux/test_racefacts.cpp#L38)
- [`gt5_drivers_here(void)`](../../GT5/linux/test_racefacts.cpp#L39)
- [`ppu_lwmutex_known(uint32_t)`](../../GT5/linux/test_racefacts.cpp#L40)
- [`gt5_guest_write(uint32_t, const void*, uint32_t)`](../../GT5/linux/test_racefacts.cpp#L41)
- [`cellGame_get_title_id(void)`](../../GT5/linux/test_racefacts.cpp#L42)
- [`gt5_passcard_race_enter(ppu_context*, uint32_t)`](../../GT5/linux/test_racefacts.cpp#L43)
- [`gt5_tyres_race_enter(ppu_context*)`](../../GT5/linux/test_racefacts.cpp#L44)
- [`gt5_grip_race_enter(ppu_context*)`](../../GT5/linux/test_racefacts.cpp#L45)
- [`gt5_rewind_jump(uint32_t, int)`](../../GT5/linux/test_racefacts.cpp#L46)
- [`gt5rw::heap_sizes()`](../../GT5/linux/test_racefacts.cpp#L48)
- [`gt5rw::part_back(const PartBytes&, uint32_t (*)(uint32_t))`](../../GT5/linux/test_racefacts.cpp#L48)
- [`gt5rw::parts_now()`](../../GT5/linux/test_racefacts.cpp#L48)
- [`is(const char* what, long long got, long long want)`](../../GT5/linux/test_racefacts.cpp#L51)
- [`Look::ok(uint32_t ea, uint32_t n)`](../../GT5/linux/test_racefacts.cpp#L94)
- [`main(int argc, char** argv)`](../../GT5/linux/test_racefacts.cpp#L96)

## test_racelook.cpp

[GT5/linux/test\_racelook.cpp](../../GT5/linux/test_racelook.cpp), 181 lines

What the port reads of a race (src/gt5\_telemetry.cpp) against the game's own answers, for each release of the game. The reader's search runs on the game's executable; then races are made up in memory, and the game's own functions (ppc\_run.h) and the reader are asked the same: laps, times, places, how many cars, which is a ghost, what kind of race. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/runtime/spu -I\<runtime\>/include -I\<runtime\>/libs/video -I\<runtime\>/runtime/memory -I\<runtime\> test\_racelook.cpp test\_function\_table.c ../src/gt5\_find.cpp Run: test\_racelook EBOOT.elf. Exit 0 = all right.

- [`ppu_register_function(uint64_t, void (*)(ppu_context*))`](../../GT5/linux/test_racelook.cpp#L22)
- [`gt5_setting_str(const char*, char* b, size_t n)`](../../GT5/linux/test_racelook.cpp#L23)
- [`gt5_setting_bool(const char*, int d)`](../../GT5/linux/test_racelook.cpp#L24)
- [`gt5_setting_int(const char*, int d)`](../../GT5/linux/test_racelook.cpp#L25)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_racelook.cpp#L26)
- [`gt5_owncar_is(uint64_t)`](../../GT5/linux/test_racelook.cpp#L27)
- [`gt5_chat_car_changed(uint32_t)`](../../GT5/linux/test_racelook.cpp#L36)
- [`gt5_tyres_read(Gt5TyreShow*)`](../../GT5/linux/test_racelook.cpp#L37)
- [`gt5_tyres_take(uint32_t)`](../../GT5/linux/test_racelook.cpp#L38)
- [`gt5_rewind_part(const char*, uint32_t, void (*)(void*), void (*)(const void*))`](../../GT5/linux/test_racelook.cpp#L39)
- [`gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t)))`](../../GT5/linux/test_racelook.cpp#L40)
- [`cellPad_drive_feel(int, int)`](../../GT5/linux/test_racelook.cpp#L41)
- [`cellPad_drive_gas(float, float, int, float)`](../../GT5/linux/test_racelook.cpp#L42)
- [`pad_drive_speed(float)`](../../GT5/linux/test_racelook.cpp#L43)
- [`pad_drive_haptics(int, float, float, float, int, const float*, const float*, const float*, const float*, ...)`](../../GT5/linux/test_racelook.cpp#L44)
- [`wheel_host_jolt(float)`](../../GT5/linux/test_racelook.cpp#L45)
- [`wheel_host_car_speed(float)`](../../GT5/linux/test_racelook.cpp#L46)
- [`gt5_damage_take(uint32_t)`](../../GT5/linux/test_racelook.cpp#L47)
- [`gt5_hard_update(const uint32_t*, int, uint32_t)`](../../GT5/linux/test_racelook.cpp#L48)
- [`gt5_ghostrace_car(double, double, int, uint64_t, const float*)`](../../GT5/linux/test_racelook.cpp#L49)
- [`gt5_chat_update(const Gt5CarState*, const Gt5ChatRace*)`](../../GT5/linux/test_racelook.cpp#L50)
- [`gt5_classes_update(const int*, int, int, int)`](../../GT5/linux/test_racelook.cpp#L51)
- [`gt5_lapline_update(const Gt5LapNow*)`](../../GT5/linux/test_racelook.cpp#L52)
- [`gt5_passcard_update(double, const int*, int, int, const float*, const uint64_t*)`](../../GT5/linux/test_racelook.cpp#L53)
- [`gt5_rules_update(const Gt5CarState*, const Gt5ChatRace*, const Gt5RulesLook*)`](../../GT5/linux/test_racelook.cpp#L54)
- [`gt5_league_update(league::In&)`](../../GT5/linux/test_racelook.cpp#L56)
- [`ppc_enter(uint32_t, ppu_context*)`](../../GT5/linux/test_racelook.cpp#L57)
- [`ppc_syscall(ppu_context*)`](../../GT5/linux/test_racelook.cpp#L58)
- [`same(const char* what, long long game, long long port)`](../../GT5/linux/test_racelook.cpp#L72)
- [`ok(bool good, const char* what)`](../../GT5/linux/test_racelook.cpp#L77)
- [`ask(uint32_t code, uint32_t toc, uint64_t a, uint64_t b = 0, uint64_t c5 = 0)`](../../GT5/linux/test_racelook.cpp#L78)
- [`rnd()`](../../GT5/linux/test_racelook.cpp#L86)
- [`w16(uint32_t ea, uint32_t v)`](../../GT5/linux/test_racelook.cpp#L87)
- [`main(int argc, char** argv)`](../../GT5/linux/test_racelook.cpp#L89)

## test_racesave.cpp

[GT5/linux/test\_racesave.cpp](../../GT5/linux/test_racesave.cpp), 666 lines

Src/gt5\_racesave.cpp itself (and gt5\_rewind.cpp, whose hook it hangs on) with a made-up game around it: the game's heap, its named classes, a race with sixteen cars whose opponents are drawn by lot, one step after the other. The race is saved in the middle, the game "quits" (its memory is wiped, everything of the port's is as at a start), it starts again with everything at other addresses and other opponents drawn, and the race that goes on is compared with the one that was never interrupted, step for step. Then all that has to be refused: cut, changed and foreign files, another build, another game, another car, another place on the grid, another track. Build: clang++ -std=c++17 -O2 -I../src -I\<ps3recomp\>/runtime/ppu test\_racesave.cpp ../src/gt5\_rewind.cpp; prints "0 wrong", then what it costs. "test\_racesave save=60,again=25" runs the test the game itself has in it.

Settings: `GT5_RACE_SAVE`

- [`is(const char* what, long long got, long long want)`](../../GT5/linux/test_racesave.cpp#L34)
- [`t::Mem::at(uint32_t ea, uint32_t)`](../../GT5/linux/test_racesave.cpp#L43)
- [`t::Mem::rd32(uint32_t ea)`](../../GT5/linux/test_racesave.cpp#L44)
- [`t::Mem::rd16(uint32_t ea)`](../../GT5/linux/test_racesave.cpp#L45)
- [`gt5_setting_bool(const char* k, int)`](../../GT5/linux/test_racesave.cpp#L61)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_racesave.cpp#L62)
- [`gt5_menu_notice(int, const char* en, const char*, unsigned)`](../../GT5/linux/test_racesave.cpp#L63)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_racesave.cpp#L64)
- [`gt5_main_heap(void)`](../../GT5/linux/test_racesave.cpp#L65)
- [`gt5_telemetry_org(void)`](../../GT5/linux/test_racesave.cpp#L66)
- [`gt5_event_mode(void)`](../../GT5/linux/test_racesave.cpp#L67)
- [`gt5_hardcore_wanted(void)`](../../GT5/linux/test_racesave.cpp#L68)
- [`gt5_race_hands(void)`](../../GT5/linux/test_racesave.cpp#L69)
- [`gt5_wet_line(void)`](../../GT5/linux/test_racesave.cpp#L70): the road is more than half wet
- [`gt5_drivers_here(void)`](../../GT5/linux/test_racesave.cpp#L71)
- [`ppu_lwmutex_known(uint32_t a)`](../../GT5/linux/test_racesave.cpp#L72)
- [`gt5_guest_write(uint32_t to, const void* from, uint32_t n)`](../../GT5/linux/test_racesave.cpp#L73)
- [`gt5_find_release(void)`](../../GT5/linux/test_racesave.cpp#L74)
- [`gt5_find_release_name(void)`](../../GT5/linux/test_racesave.cpp#L75)
- [`cellGame_get_title_id(void)`](../../GT5/linux/test_racesave.cpp#L76)
- [`gt5_find_segments(void)`](../../GT5/linux/test_racesave.cpp#L78)
- [`Game::clock()`](../../GT5/linux/test_racesave.cpp#L105)
- [`Game::draw()`](../../GT5/linux/test_racesave.cpp#L106)
- [`gt5_telemetry_places(float* p, int)`](../../GT5/linux/test_racesave.cpp#L108)
- [`rd(uint32_t ea)`](../../GT5/linux/test_racesave.cpp#L113)
- [`fill(uint32_t ea, uint32_t n, uint32_t v = 0)`](../../GT5/linux/test_racesave.cpp#L114)
- [`object(uint32_t bytes, uint32_t first = 0)`](../../GT5/linux/test_racesave.cpp#L115)
- [`leads()`](../../GT5/linux/test_racesave.cpp#L118): Where in their pieces the race's objects begin: in every session somewhere else.
- [`new_program(uint32_t shift)`](../../GT5/linux/test_racesave.cpp#L128): The port and the game as at a start of the program; shift: how much else lies in the heap before.
- [`pack(uint32_t kind, uint32_t slot, uint32_t km)`](../../GT5/linux/test_racesave.cpp#L143): A car as the game packs it for its list: a head, then what makes it this car.
- [`of_blob(uint32_t ea, uint32_t i)`](../../GT5/linux/test_racesave.cpp#L153)
- [`new_race(const Choice& c)`](../../GT5/linux/test_racesave.cpp#L158)
- [`quit_race()`](../../GT5/linux/test_racesave.cpp#L222)
- [`hands_at(uint32_t clock)`](../../GT5/linux/test_racesave.cpp#L224): the same at the same moment of the race
- [`game_step()`](../../GT5/linux/test_racesave.cpp#L225)
- [`lives(uint32_t ea)`](../../GT5/linux/test_racesave.cpp#L267)
- [`others(uint32_t n)`](../../GT5/linux/test_racesave.cpp#L268): the drawing's thread, between two steps
- [`beat()`](../../GT5/linux/test_racesave.cpp#L269)
- [`race_sum()`](../../GT5/linux/test_racesave.cpp#L287)
- [`drive(int n)`](../../GT5/linux/test_racesave.cpp#L308)
- [`grid(int n = 90)`](../../GT5/linux/test_racesave.cpp#L309)
- [`wait()`](../../GT5/linux/test_racesave.cpp#L310)
- [`said(const char* t)`](../../GT5/linux/test_racesave.cpp#L311)
- [`save()`](../../GT5/linux/test_racesave.cpp#L312)
- [`go()`](../../GT5/linux/test_racesave.cpp#L313)
- [`file(const char* p =)`](../../GT5/linux/test_racesave.cpp#L314)
- [`put_file(const std::vector<uint8_t>& b, const char* p =)`](../../GT5/linux/test_racesave.cpp#L315)
- [`untouched(const char* what, const Choice& c, uint32_t shift)`](../../GT5/linux/test_racesave.cpp#L318): The race that starts now is driven on its own, whatever is saved: every step of it as if nothing had been asked.
- [`play()`](../../GT5/linux/test_racesave.cpp#L333)
- [`rig()`](../../GT5/linux/test_racesave.cpp#L621): The game's own test as the rig runs it (GT5\_RACE\_SAVE\_TEST).
- [`main(int argc, char** argv)`](../../GT5/linux/test_racesave.cpp#L635)

## test_rain.cpp

[GT5/linux/test\_rain.cpp](../../GT5/linux/test_rain.cpp), 89 lines

Rain on any track (src/gt5\_rain.cpp) on made-up races, without the game: the numbers GT5's own "it rains" writes (its function, run on the same bytes in all five releases, gave the ones below), nothing else of the race changed, and the races that are left alone.

Settings: `GT5_RAIN`

- [`gt5_setting_str(const char* key, char* out, size_t n)`](../../GT5/linux/test_rain.cpp#L14)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_rain.cpp#L15)
- [`gt5_racesave_weather(uint8_t* d)`](../../GT5/linux/test_rain.cpp#L17)
- [`gt5_damage_race(uint8_t*)`](../../GT5/linux/test_rain.cpp#L18)
- [`gt5_hard_online(void)`](../../GT5/linux/test_rain.cpp#L19)
- [`gt5_wet_race(int may_rain, float water)`](../../GT5/linux/test_rain.cpp#L23)
- [`check(const char* what, bool ok)`](../../GT5/linux/test_rain.cpp#L27)
- [`put64(uint32_t at, uint64_t v)`](../../GT5/linux/test_rain.cpp#L28)
- [`get64(uint32_t at)`](../../GT5/linux/test_rain.cpp#L29)
- [`start(int type, int online, uint32_t flags, const char* set)`](../../GT5/linux/test_rain.cpp#L32): A race with the given type, online or not, and weather flags; -\> how many bytes outside the weather's changed (-1: the game's own function would not run).
- [`main()`](../../GT5/linux/test_rain.cpp#L50)

## test_reflectturns.cpp

[GT5/linux/test\_reflectturns.cpp](../../GT5/linux/test_reflectturns.cpp), 121 lines

gt5\_reflectturns.h on made-up races: which faces of the cars' reflections are drawn when. - no picture draws nothing, no two neighbours differ by more than one face, and no face gets old; - at 40 to 78 pictures a second no more than half of the faces are drawn, above that fewer, each side still 26 times a second; - a side is never drawn together with the one opposite; - all six at the start, after a gap, after a jump of the car, and for as long as two cars share the cube; - a car that drives like a car is never taken for a jump or for two. Build: clang++ -std=c++17 -I../src test\_reflectturns.cpp. Exit 0 = all right.

- [`R(double lo, double hi)`](../../GT5/linux/test_reflectturns.cpp#L16)
- [`count(unsigned f)`](../../GT5/linux/test_reflectturns.cpp#L19)
- [`drive::step()`](../../GT5/linux/test_reflectturns.cpp#L24)
- [`drive::pos(float p[3])`](../../GT5/linux/test_reflectturns.cpp#L25)
- [`steady(double fps, double v, double rough, int rate)`](../../GT5/linux/test_reflectturns.cpp#L28)
- [`main()`](../../GT5/linux/test_reflectturns.cpp#L58)

## test_replay_read.cpp

[GT5/linux/test\_replay\_read.cpp](../../GT5/linux/test_replay_read.cpp), 298 lines

Src/gt5\_replay\_read.h against the game's own replay reader: both walk over the same made-up bits, part by part (the race, a car's lap times, the car itself; whole and then in steps), and have to stop at the same bit with the same numbers in hand. The game's functions are run from its executable (ppc\_run.h); the one that hands out bits is answered here. Build: clang++ -std=c++20 -ffp-contract=off -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_replay\_read.cpp ../src/gt5\_find.cpp Run: test\_replay\_read EBOOT.elf (2.11 or 2.17: their reader knows the older kinds as well, 1.00's among them), or with an opened replay: test\_replay\_read file.plain. Nothing: only what needs neither. Exit 0 = all right.

- [`check(bool good, const char* f, ...)`](../../GT5/linux/test_replay_read.cpp#L29)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_replay_read.cpp#L49)
- [`ppc_syscall(ppu_context*)`](../../GT5/linux/test_replay_read.cpp#L55)
- [`call(uint32_t code, std::initializer_list<uint64_t> a)`](../../GT5/linux/test_replay_read.cpp#L56)
- [`rnd()`](../../GT5/linux/test_replay_read.cpp#L68)
- [`make_bits(size_t bytes, unsigned ones)`](../../GT5/linux/test_replay_read.cpp#L69): ones: how many bits of 256 are set
- [`putb(size_t k, bool on)`](../../GT5/linux/test_replay_read.cpp#L74)
- [`put32(size_t bit, uint32_t v)`](../../GT5/linux/test_replay_read.cpp#L75)
- [`putf(size_t bit, float f)`](../../GT5/linux/test_replay_read.cpp#L76)
- [`some(float most)`](../../GT5/linux/test_replay_read.cpp#L77)
- [`odd(float f)`](../../GT5/linux/test_replay_read.cpp#L81)
- [`walk(int part, int kind, int steps, unsigned ones, Reader& r, int* longest)`](../../GT5/linux/test_replay_read.cpp#L84): One part, whole and then `steps` steps. 0: the bits asked for something no replay has (tried again).
- [`against_the_game()`](../../GT5/linux/test_replay_read.cpp#L146)
- [`touched(EXCEPTION_POINTERS* e)`](../../GT5/linux/test_replay_read.cpp#L164)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_replay_read.cpp#L171)
- [`pose_steps(void (*step)(Pose&, float*, float*), float* unturned)`](../../GT5/linux/test_replay_read.cpp#L175): A car's place and turning in made-up steps (whole ones among them, whose speed is nearly the one before, as in a real replay), read by `step` from s\_game. What comes back
- [`step_spu(Pose& p, float* vs, float* ss)`](../../GT5/linux/test_replay_read.cpp#L204)
- [`step_ppu(Pose& p, float* vs, float* ss)`](../../GT5/linux/test_replay_read.cpp#L205)
- [`main(int argc, char** argv)`](../../GT5/linux/test_replay_read.cpp#L208)

## test_replayend.cpp

[GT5/linux/test\_replayend.cpp](../../GT5/linux/test_replayend.cpp), 102 lines

gt5\_replayend.cpp: a replay whose recording can't be read stands at its last good step, with the cars' state as it was then, isn't read any further (the next read could "succeed" with nonsense) and is noted, with the step and the length, in every release; the next play is read again, and any other answer of the game's step stays.

In the log: `[replay]`

- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_replayend.cpp#L25)
- [`gt5_find_release(void)`](../../GT5/linux/test_replayend.cpp#L27)
- [`put32(uint32_t a, uint32_t v)`](../../GT5/linux/test_replayend.cpp#L29)
- [`fill(const F& f, uint8_t v)`](../../GT5/linux/test_replayend.cpp#L33)
- [`holds(const F& f, uint8_t v)`](../../GT5/linux/test_replayend.cpp#L34)
- [`step(const F& f, uint32_t answer, uint64_t before, bool moves)`](../../GT5/linux/test_replayend.cpp#L44)
- [`main(int argc, char** argv)`](../../GT5/linux/test_replayend.cpp#L58)

## test_rewind.cpp

[GT5/linux/test\_rewind.cpp](../../GT5/linux/test_rewind.cpp), 341 lines

Src/gt5\_rewind\_core.h and gt5\_rewind\_heap.h without the game: a made-up race on a made-up heap (laid out like the game's own) is kept, wound back and driven on, and every word is compared with whole copies taken beside it. Build: clang++ -std=c++17 -O2 -I../src test\_rewind.cpp; prints "0 wrong", then what it costs.

- [`is(const char* what, long long got, long long want)`](../../GT5/linux/test_rewind.cpp#L19)
- [`Mem::at(uint32_t ea, uint32_t n)`](../../GT5/linux/test_rewind.cpp#L29)
- [`Mem::ok(uint32_t ea, uint32_t n)`](../../GT5/linux/test_rewind.cpp#L35)
- [`Mem::rd32(uint32_t ea)`](../../GT5/linux/test_rewind.cpp#L36)
- [`Mem::rd16(uint32_t ea)`](../../GT5/linux/test_rewind.cpp#L37)
- [`Mem::rd8(uint32_t ea)`](../../GT5/linux/test_rewind.cpp#L38)
- [`live(const Block& b)`](../../GT5/linux/test_rewind.cpp#L43)
- [`write_to(const Block& b, uint32_t off, const void* p, uint32_t n)`](../../GT5/linux/test_rewind.cpp#L44)
- [`us_since(std::chrono::steady_clock::time_point t)`](../../GT5/linux/test_rewind.cpp#L45)
- [`ring_random(uint32_t seed, size_t room, uint32_t max_n)`](../../GT5/linux/test_rewind.cpp#L48)
- [`ring_small(uint32_t seed)`](../../GT5/linux/test_rewind.cpp#L90): A ring of a few words and states of none to four: every way two of them can touch comes up.
- [`ring_words()`](../../GT5/linux/test_rewind.cpp#L111)
- [`heap_and_walk(FakeHeap& fh)`](../../GT5/linux/test_rewind.cpp#L166)
- [`step(Race& w, const float* steer)`](../../GT5/linux/test_rewind.cpp#L214): uses nothing but its memory and the player's hands
- [`race(bool numbers)`](../../GT5/linux/test_rewind.cpp#L230)
- [`rules()`](../../GT5/linux/test_rewind.cpp#L294)
- [`main()`](../../GT5/linux/test_rewind.cpp#L323)

## test_rewind_heap.h

[GT5/linux/test\_rewind\_heap.h](../../GT5/linux/test_rewind_heap.h), 113 lines

A made-up heap laid out like the game's own (runs of 8 KB pages, slabs with a bit for each free piece) and classes with names, for test\_rewind.cpp and test\_rewind\_race.cpp. Before it: mem (rd32, rd16), Mem::at(ea, n), IMG and HEAP.

- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/linux/test_rewind_heap.h#L12)
- [`wr16(uint32_t ea, uint32_t v)`](../../GT5/linux/test_rewind_heap.h#L13)
- [`wrf(uint32_t ea, float f)`](../../GT5/linux/test_rewind_heap.h#L14)
- [`rdf(uint32_t ea)`](../../GT5/linux/test_rewind_heap.h#L15)
- [`FakeHeap::FakeHeap()`](../../GT5/linux/test_rewind_heap.h#L25)
- [`FakeHeap::write()`](../../GT5/linux/test_rewind_heap.h#L34)
- [`FakeHeap::alloc(uint32_t n)`](../../GT5/linux/test_rewind_heap.h#L45)
- [`FakeHeap::set(uint32_t bits, uint32_t i, bool f)`](../../GT5/linux/test_rewind_heap.h#L71)
- [`FakeHeap::take(uint32_t rec, uint32_t c)`](../../GT5/linux/test_rewind_heap.h#L76)
- [`FakeHeap::free(uint32_t ea)`](../../GT5/linux/test_rewind_heap.h#L87)
- [`make_class(const char* name)`](../../GT5/linux/test_rewind_heap.h#L101): returns what an object's first word is

## test_rewind_parts.cpp

[GT5/linux/test\_rewind\_parts.cpp](../../GT5/linux/test_rewind_parts.cpp), 453 lines

What the port keeps of a race outside the game's memory goes back with it: the opponents' drivers (src/gt5\_rival.cpp) and the tyres (src/gt5\_tyres.cpp), both as they are in the game, under src/gt5\_rewind.cpp itself. A made-up game around them: cars that turn as they are steered with the grip their tyres have, on the made-up track of test\_rival.cpp. Each moment of the race is written down, the game's memory and the features' own; after every rewind the race has to be the one it was at that moment, and driven on with the same hands the same step for step. Build: clang++ -std=c++17 -O2 -I../src -I\<ps3recomp\>/runtime/ppu test\_rewind\_parts.cpp ../src/gt5\_rival.cpp ../src/gt5\_tyres.cpp "0 wrong", then what it costs. An argument: that many cars (16). A second one, "test": the rewind's own test (GT5\_REWIND\_TEST), on a road that has taken rubber: both drives have to be the same.

Settings: `GT5_REWIND`, `GT5_RIVAL`, `GT5_TYRES`, `GT5_TYRE_WEAR`

- [`real_us()`](../../GT5/linux/test_rewind_parts.cpp#L35)
- [`test_clock()`](../../GT5/linux/test_rewind_parts.cpp#L36)
- [`clock_on(double us)`](../../GT5/linux/test_rewind_parts.cpp#L37)
- [`is(const char* what, long long got, long long want)`](../../GT5/linux/test_rewind_parts.cpp#L40)
- [`t::Mem::at(uint32_t ea, uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L50)
- [`t::Mem::rd32(uint32_t ea)`](../../GT5/linux/test_rewind_parts.cpp#L51)
- [`t::Mem::rd16(uint32_t ea)`](../../GT5/linux/test_rewind_parts.cpp#L52)
- [`Game::phys(int i)`](../../GT5/linux/test_rewind_parts.cpp#L71)
- [`gt5_setting_bool(const char* k, int d)`](../../GT5/linux/test_rewind_parts.cpp#L86)
- [`gt5_setting_int(const char* k, int d)`](../../GT5/linux/test_rewind_parts.cpp#L87)
- [`gt5_setting_str(const char* k, char* b, size_t n)`](../../GT5/linux/test_rewind_parts.cpp#L88)
- [`gt5_settings_on_change(const char* k, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_rewind_parts.cpp#L90)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_rewind_parts.cpp#L91)
- [`gt5_menu_notice(int, const char*, const char*, unsigned)`](../../GT5/linux/test_rewind_parts.cpp#L92)
- [`gt5_ppu_hook_in_build(const char*, unsigned* a, int*)`](../../GT5/linux/test_rewind_parts.cpp#L93)
- [`gt5_main_heap(void)`](../../GT5/linux/test_rewind_parts.cpp#L94)
- [`gt5_telemetry_org(void)`](../../GT5/linux/test_rewind_parts.cpp#L95)
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/linux/test_rewind_parts.cpp#L96)
- [`gt5_damage_before(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L97)
- [`gt5_damage_bend(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L98)
- [`gt5_damage_step(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L99)
- [`gt5_event_mode(void)`](../../GT5/linux/test_rewind_parts.cpp#L100)
- [`gt5_hardcore_wanted(void)`](../../GT5/linux/test_rewind_parts.cpp#L101)
- [`gt5_race_hands(void)`](../../GT5/linux/test_rewind_parts.cpp#L102)
- [`gt5_drivers_here(void)`](../../GT5/linux/test_rewind_parts.cpp#L103)
- [`ppu_lwmutex_known(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L104)
- [`gt5_guest_write(uint32_t to, const void* from, uint32_t n)`](../../GT5/linux/test_rewind_parts.cpp#L105)
- [`gt5_find_release(void)`](../../GT5/linux/test_rewind_parts.cpp#L106)
- [`gt5_racesave_before(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L107)
- [`gt5_racesave_after(uint32_t)`](../../GT5/linux/test_rewind_parts.cpp#L108)
- [`gt5_racesave_session(int)`](../../GT5/linux/test_rewind_parts.cpp#L109)
- [`gt5_find_segments(void)`](../../GT5/linux/test_rewind_parts.cpp#L110)
- [`gt5_find_vtable(const char* n)`](../../GT5/linux/test_rewind_parts.cpp#L111)
- [`gt5_find_slot_opd(uint32_t vt, int slot)`](../../GT5/linux/test_rewind_parts.cpp#L112)
- [`gt5_find_opd_code(uint32_t opd)`](../../GT5/linux/test_rewind_parts.cpp#L113)
- [`ppu_register_function(uint64_t a, void (*fn)(ppu_context*))`](../../GT5/linux/test_rewind_parts.cpp#L114)
- [`rsx_replay_on(void)`](../../GT5/linux/test_rewind_parts.cpp#L115)
- [`cellAudio_set_add(void (*)(float*, unsigned))`](../../GT5/linux/test_rewind_parts.cpp#L116)
- [`wheel_host_tyres_wanted(void)`](../../GT5/linux/test_rewind_parts.cpp#L117)
- [`wheel_host_tyres(const WheelTyres*)`](../../GT5/linux/test_rewind_parts.cpp#L118)
- [`gt5_race_field_found(void)`](../../GT5/linux/test_rewind_parts.cpp#L119)
- [`gt5_race_field(Gt5RaceField* f)`](../../GT5/linux/test_rewind_parts.cpp#L120)
- [`gt5_telemetry_places(float*, int)`](../../GT5/linux/test_rewind_parts.cpp#L127)
- [`object(uint32_t bytes, uint32_t first = 0)`](../../GT5/linux/test_rewind_parts.cpp#L136)
- [`lay(int i, float x, float y, float th, float v)`](../../GT5/linux/test_rewind_parts.cpp#L140): a car's place, front and speed as the game has them
- [`new_session()`](../../GT5/linux/test_rewind_parts.cpp#L148)
- [`call(uint32_t k, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t* back)`](../../GT5/linux/test_rewind_parts.cpp#L183): one of the three, by its descriptor
- [`who_fn(ppu_context* c)`](../../GT5/linux/test_rewind_parts.cpp#L192)
- [`ai_fn(ppu_context* c)`](../../GT5/linux/test_rewind_parts.cpp#L193): the game's own driver: along the line at a walking racer's pace. It steers to the right by plus
- [`in_fn(ppu_context* c)`](../../GT5/linux/test_rewind_parts.cpp#L208)
- [`hands(uint32_t clock)`](../../GT5/linux/test_rewind_parts.cpp#L217): how fast the player goes at a moment of the race
- [`game_step()`](../../GT5/linux/test_rewind_parts.cpp#L218)
- [`beat()`](../../GT5/linux/test_rewind_parts.cpp#L273)
- [`add(uint64_t s, const void* p, size_t n)`](../../GT5/linux/test_rewind_parts.cpp#L285)
- [`moment()`](../../GT5/linux/test_rewind_parts.cpp#L288)
- [`now()`](../../GT5/linux/test_rewind_parts.cpp#L306)
- [`compare(const char* what, bool to_the_bit)`](../../GT5/linux/test_rewind_parts.cpp#L310)
- [`drive(int n)`](../../GT5/linux/test_rewind_parts.cpp#L322)
- [`wind(int held, bool to_the_bit, bool pause = false)`](../../GT5/linux/test_rewind_parts.cpp#L325): Held for so many steps from here, let go, and driven on until it is as far as it was, and further.
- [`main(int argc, char** argv)`](../../GT5/linux/test_rewind_parts.cpp#L344)

## test_rewind_race.cpp

[GT5/linux/test\_rewind\_race.cpp](../../GT5/linux/test_rewind_race.cpp), 363 lines

Src/gt5\_rewind.cpp itself with a made-up game around it: the game's heap, its named classes, a race with sixteen cars and their drivers in it, one step after the other as the race's thread makes them, other threads that write meanwhile, pauses, the pits, a race started again, another race in the same memory. Every state is compared with the one the race had then. Build: clang++ -std=c++17 -O2 -I../src -I\<ps3recomp\>/runtime/ppu test\_rewind\_race.cpp; prints "0 wrong", then what it costs.

- [`real_us()`](../../GT5/linux/test_rewind_race.cpp#L23)
- [`test_clock()`](../../GT5/linux/test_rewind_race.cpp#L24)
- [`clock_on(double us)`](../../GT5/linux/test_rewind_race.cpp#L25): one beat, however long it took here
- [`is(const char* what, long long got, long long want)`](../../GT5/linux/test_rewind_race.cpp#L28)
- [`t::Mem::at(uint32_t ea, uint32_t)`](../../GT5/linux/test_rewind_race.cpp#L37)
- [`t::Mem::rd32(uint32_t ea)`](../../GT5/linux/test_rewind_race.cpp#L38)
- [`t::Mem::rd16(uint32_t ea)`](../../GT5/linux/test_rewind_race.cpp#L39)
- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_rewind_race.cpp#L55)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_rewind_race.cpp#L56)
- [`gt5_menu_notice(int, const char* en, const char*, unsigned)`](../../GT5/linux/test_rewind_race.cpp#L57)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_rewind_race.cpp#L58)
- [`gt5_main_heap(void)`](../../GT5/linux/test_rewind_race.cpp#L59)
- [`gt5_telemetry_org(void)`](../../GT5/linux/test_rewind_race.cpp#L60)
- [`gt5_event_mode(void)`](../../GT5/linux/test_rewind_race.cpp#L61)
- [`gt5_hardcore_wanted(void)`](../../GT5/linux/test_rewind_race.cpp#L62)
- [`gt5_race_hands(void)`](../../GT5/linux/test_rewind_race.cpp#L63)
- [`gt5_drivers_here(void)`](../../GT5/linux/test_rewind_race.cpp#L64)
- [`ppu_lwmutex_known(uint32_t a)`](../../GT5/linux/test_rewind_race.cpp#L65)
- [`gt5_guest_write(uint32_t to, const void* from, uint32_t n)`](../../GT5/linux/test_rewind_race.cpp#L66)
- [`gt5_find_release(void)`](../../GT5/linux/test_rewind_race.cpp#L67)
- [`gt5_racesave_before(uint32_t)`](../../GT5/linux/test_rewind_race.cpp#L68)
- [`gt5_racesave_after(uint32_t)`](../../GT5/linux/test_rewind_race.cpp#L69)
- [`gt5_racesave_session(int)`](../../GT5/linux/test_rewind_race.cpp#L70)
- [`gt5_find_segments(void)`](../../GT5/linux/test_rewind_race.cpp#L71)
- [`Game::clock()`](../../GT5/linux/test_rewind_race.cpp#L81)
- [`gt5_telemetry_places(float* p, int)`](../../GT5/linux/test_rewind_race.cpp#L83)
- [`fill(uint32_t ea, uint32_t n, uint32_t v = 0)`](../../GT5/linux/test_rewind_race.cpp#L88)
- [`object(uint32_t bytes, uint32_t first = 0)`](../../GT5/linux/test_rewind_race.cpp#L89)
- [`new_session()`](../../GT5/linux/test_rewind_race.cpp#L91)
- [`end_session()`](../../GT5/linux/test_rewind_race.cpp#L109): everything back to the heap, and full of something else
- [`hands_at(uint32_t clock)`](../../GT5/linux/test_rewind_race.cpp#L115): the same at the same moment of the race
- [`game_step()`](../../GT5/linux/test_rewind_race.cpp#L116)
- [`others(uint32_t n)`](../../GT5/linux/test_rewind_race.cpp#L146): the drawing's thread, between two steps
- [`stranger_sum()`](../../GT5/linux/test_rewind_race.cpp#L152)
- [`beat()`](../../GT5/linux/test_rewind_race.cpp#L153)
- [`race_sum()`](../../GT5/linux/test_rewind_race.cpp#L172): The race's own state, without what isn't put back.
- [`part_save(void* p)`](../../GT5/linux/test_rewind_race.cpp#L183)
- [`part_load(const void* p)`](../../GT5/linux/test_rewind_race.cpp#L184)
- [`has(uint32_t ea)`](../../GT5/linux/test_rewind_race.cpp#L186)
- [`play()`](../../GT5/linux/test_rewind_race.cpp#L188)
- [`main(int argc, char** argv)`](../../GT5/linux/test_rewind_race.cpp#L327)

## test_rigscene.cpp

[GT5/linux/test\_rigscene.cpp](../../GT5/linux/test_rigscene.cpp), 79 lines

The test robot's scene lines (src/gt5\_rigscene.h): what a line asks for, the race held at a tick, the random numbers. No game.

- [`ok(bool yes, const char* what)`](../../GT5/linux/test_rigscene.cpp#L8)
- [`main()`](../../GT5/linux/test_rigscene.cpp#L11)

## test_ringwait.cpp

[GT5/linux/test\_ringwait.cpp](../../GT5/linux/test_ringwait.cpp), 162 lines

The car program's wait for room in its output ring (src/gt5\_ringwait.cpp) without the game: a few SPUs with a ring each, one drawing thread that gets through what they make, in order, more slowly than they make it. After every wait there is room, no wake is lost, and an interrupt or a stop ends a wait. Run by check\_build.sh; builds on Windows too.

As in the game (rsx\_vertex\_queue.c, RSX\_FEW\_WAKES), a label nobody sleeps for is held back until 24 have come together, there is nothing left to draw, or an SPU goes to sleep.

test\_ringwait \[seconds\] \[SPUs\] GT5\_RING\_WAIT=0: how it was before (the program's own loop)

- [`ps3_ab_on(const char*)`](../../GT5/linux/test_ringwait.cpp#L32)
- [`us(Clock::duration d)`](../../GT5/linux/test_ringwait.cpp#L37)
- [`cpu_s()`](../../GT5/linux/test_ringwait.cpp#L38)
- [`label_of(int i)`](../../GT5/linux/test_ringwait.cpp#L52)
- [`base_of(int i)`](../../GT5/linux/test_ringwait.cpp#L53)
- [`rd(uint32_t a)`](../../GT5/linux/test_ringwait.cpp#L54)
- [`wr(uint32_t a, uint32_t v)`](../../GT5/linux/test_ringwait.cpp#L55)
- [`let_go()`](../../GT5/linux/test_ringwait.cpp#L69)
- [`rsx_vq_nudge(void)`](../../GT5/linux/test_ringwait.cpp#L75)
- [`room(uint32_t get, uint32_t put, uint32_t need, uint32_t wrapped)`](../../GT5/linux/test_ringwait.cpp#L77)
- [`spu(int i, bool on)`](../../GT5/linux/test_ringwait.cpp#L79)
- [`main(int argc, char** argv)`](../../GT5/linux/test_ringwait.cpp#L108)

## test_rival.cpp

[GT5/linux/test\_rival.cpp](../../GT5/linux/test_rival.cpp), 144 lines

The opponents' drivers (src/gt5\_rival\_driver.h, gt5\_rival\_track.h, gt5\_rival\_people.h) on a made-up track, with plain cars: the track's blocks whole and broken, a race that goes round, room beside others, a car that stands on the line, letting faster ones by, the same race twice. No game needed. Build: clang++ -std=c++17 -O1 -I../src test\_rival.cpp Exit 0 = all right.

- [`ok(bool good, const char* what)`](../../GT5/linux/test_rival.cpp#L14)
- [`race(const Track& t, int n, double seconds, uint32_t seed, int standing, int quick, ...)`](../../GT5/linux/test_rival.cpp#L17)
- [`main()`](../../GT5/linux/test_rival.cpp#L66)

## test_rival_track.h

[GT5/linux/test\_rival\_track.h](../../GT5/linux/test_rival_track.h), 89 lines

A made-up track in the blocks the game keeps one in, and a plain car, for test\_rival.cpp and test\_rewind\_parts.cpp. Before it: gt5\_rival\_people.h and using namespace rival.

- [`be(std::vector<uint8_t>& v, size_t o, uint32_t w)`](../../GT5/linux/test_rival_track.h#L8)
- [`le(std::vector<uint8_t>& v, size_t o, uint32_t w)`](../../GT5/linux/test_rival_track.h#L9)
- [`bits(float f)`](../../GT5/linux/test_rival_track.h#L10)
- [`make(float half_width)`](../../GT5/linux/test_rival_track.h#L12)
- [`block(const std::vector<uint8_t>& v, uint32_t at)`](../../GT5/linux/test_rival_track.h#L63)
- [`work_out(const Made& m, Track* t)`](../../GT5/linux/test_rival_track.h#L64)
- [`Plain::step(const CarOut& o, float dt)`](../../GT5/linux/test_rival_track.h#L74)

## test_room.cpp

[GT5/linux/test\_room.cpp](../../GT5/linux/test_room.cpp), 442 lines

The players' cards without the game and without a network (src/gt5\_room.h, src/gt5\_room.cpp): the packets, whole and broken, the picture's way from the launcher's file to the one the game opens, the save's reader on a save made here, the copy's own thread with another player played by this test, and what the game's questions about that player are answered with (stand-ins for the game's functions). Build: clang++ -std=c++20 -I../src -I\<ps3recomp\>/runtime/ppu test\_room.cpp ../src/gt5\_room.cpp Run: test\_room; or test\_room \<GT5.0\>: what the card says of that save; or test\_room \<card.bmp\> \<out.png\>: the picture as the game opens it. Exit 0 = all right.

Settings: `GT5_LAN`, `GT5_ROOM_CARD`

- [`setenv2(const char* k, const std::string& v)`](../../GT5/linux/test_room.cpp#L32)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_room.cpp#L43)
- [`cellGame_get_title_id(void)`](../../GT5/linux/test_room.cpp#L44)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_room.cpp#L45)
- [`gt5_setting_bool(const char* k, int d)`](../../GT5/linux/test_room.cpp#L46)
- [`gt5_settings_path(void)`](../../GT5/linux/test_room.cpp#L47)
- [`gt5_settings_on_change(const char*, Changed, void*)`](../../GT5/linux/test_room.cpp#L48)
- [`ps3net_side_open(unsigned short)`](../../GT5/linux/test_room.cpp#L49)
- [`ps3net_side_send(const void* p, int len, uint32_t ip)`](../../GT5/linux/test_room.cpp#L50)
- [`ps3net_side_recv(void* out, int max, uint32_t* ip, int wait_ms)`](../../GT5/linux/test_room.cpp#L56)
- [`ps3net_title_bound(unsigned short)`](../../GT5/linux/test_room.cpp#L74)
- [`ps3net_title_connected_to(unsigned short)`](../../GT5/linux/test_room.cpp#L75)
- [`gt5_party_run(double, const Here&)`](../../GT5/linux/test_room.cpp#L84): test\_party\_room.cpp
- [`gt5_party_packet(int, In&, uint32_t, const char*, double)`](../../GT5/linux/test_room.cpp#L85)
- [`gt5_party_wanted(void)`](../../GT5/linux/test_room.cpp#L86)
- [`gt5_league_wanted(void)`](../../GT5/linux/test_room.cpp#L87): test\_league\_file.cpp
- [`gt5_league_run(double)`](../../GT5/linux/test_room.cpp#L88)
- [`gt5_league_packet(room::In&)`](../../GT5/linux/test_room.cpp#L89)
- [`gt5_party_listens(void)`](../../GT5/linux/test_room.cpp#L90)
- [`ok(bool good, const char* what)`](../../GT5/linux/test_room.cpp#L93)
- [`put(uint32_t ea, uint32_t v)`](../../GT5/linux/test_room.cpp#L97)
- [`get(uint32_t ea)`](../../GT5/linux/test_room.cpp#L98)
- [`alloc(uint32_t n)`](../../GT5/linux/test_room.cpp#L100)
- [`cstr(uint32_t ea)`](../../GT5/linux/test_room.cpp#L101)
- [`str_at(uint32_t p)`](../../GT5/linux/test_room.cpp#L103)
- [`ps3_indirect_call_to(ppu_context* c, uint32_t target)`](../../GT5/linux/test_room.cpp#L107)
- [`bl(uint32_t at, uint32_t to)`](../../GT5/linux/test_room.cpp#L130)
- [`text(const char* s)`](../../GT5/linux/test_room.cpp#L131)
- [`call(uint32_t self, uint32_t arg)`](../../GT5/linux/test_room.cpp#L134)
- [`kept(const Call* k)`](../../GT5/linux/test_room.cpp#L143)
- [`Made::u8(int v)`](../../GT5/linux/test_room.cpp#L150)
- [`Made::u32(uint32_t v)`](../../GT5/linux/test_room.cpp#L151)
- [`Made::key(const char* n)`](../../GT5/linux/test_room.cpp#L152)
- [`Made::map(uint32_t n)`](../../GT5/linux/test_room.cpp#L161)
- [`Made::list(uint32_t n)`](../../GT5/linux/test_room.cpp#L162)
- [`Made::i32(int v)`](../../GT5/linux/test_room.cpp#L163)
- [`Made::blob(const std::vector<uint8_t>& d)`](../../GT5/linux/test_room.cpp#L164)
- [`a_save(int lv, uint32_t licences, bool driver)`](../../GT5/linux/test_room.cpp#L167)
- [`a_bmp(bool top_down)`](../../GT5/linux/test_room.cpp#L200)
- [`write(const std::string& p, const std::vector<uint8_t>& b)`](../../GT5/linux/test_room.cpp#L213)
- [`read(const std::string& p)`](../../GT5/linux/test_room.cpp#L221)
- [`wait_for(int type, uint32_t ip, Packet* out, int ms = 3000)`](../../GT5/linux/test_room.cpp#L228)
- [`send(const Out& o, uint32_t ip)`](../../GT5/linux/test_room.cpp#L243)
- [`main(int argc, char** argv)`](../../GT5/linux/test_room.cpp#L245)

## test_roundtrees.cpp

[GT5/linux/test\_roundtrees.cpp](../../GT5/linux/test_roundtrees.cpp), 912 lines

"Round trees" (src/gt5\_roundtrees.h, src/gt5\_roundtrees.cpp) without the game: a made-up picture of a tree, cards with it as the game has them in a track's model (two crossed, one alone, both sides apart, half a picture for all four wings), and things that are no tree.

test\_roundtrees the checks test\_roundtrees --count \<file\>... numbers for parts of a real track, written to a file outside of this repository (at the end --where: also where the trees stand that stay cards) test\_roundtrees --file \<file\>... whole tracks through the hook, in a made-up memory (at the end --weak: as on a weak card; for --count too) test\_roundtrees --draw \<file\> \<picture.png\> \[tree\] \[way\] \[kind\] before and after, seen from the road (a plain drawing routine of its own)

Build: clang++ -std=c++20 -O2 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_roundtrees.cpp

- [`roundtrees::why(int k, V3 at)`](../../GT5/linux/test_roundtrees.cpp#L21)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_roundtrees.cpp#L29)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_roundtrees.cpp#L30)
- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_roundtrees.cpp#L31)
- [`gt5_setting_float(const char*, double)`](../../GT5/linux/test_roundtrees.cpp#L33)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_roundtrees.cpp#L34)
- [`gt5_memwatch_scene_of(uint32_t)`](../../GT5/linux/test_roundtrees.cpp#L35)
- [`gt5_memwatch_for_scene(uint32_t, uint32_t size, uint32_t align, uint32_t)`](../../GT5/linux/test_roundtrees.cpp#L36)
- [`check(const char* what, bool ok, const std::string& got =)`](../../GT5/linux/test_roundtrees.cpp#L45)
- [`f(double a, double b = 0, double c = 0)`](../../GT5/linux/test_roundtrees.cpp#L52)
- [`noise(int x, int y)`](../../GT5/linux/test_roundtrees.cpp#L56)
- [`broad(float b)`](../../GT5/linux/test_roundtrees.cpp#L57)
- [`conifer(float b)`](../../GT5/linux/test_roundtrees.cpp#L58)
- [`atlas()`](../../GT5/linux/test_roundtrees.cpp#L59)
- [`Store::corner(V3 p, float u, float v, float sun, float sky)`](../../GT5/linux/test_roundtrees.cpp#L80)
- [`Store::card(V3 foot, float az, float half, float h, float u0, float u1, float sun_a, float sun_b, ...)`](../../GT5/linux/test_roundtrees.cpp#L88)
- [`Store::part(const Picture& pic, Known& known, bool culled = false)`](../../GT5/linux/test_roundtrees.cpp#L96)
- [`plain()`](../../GT5/linux/test_roundtrees.cpp#L103)
- [`pos_of(const Made& m, const Format& f, int i)`](../../GT5/linux/test_roundtrees.cpp#L105)
- [`formats()`](../../GT5/linux/test_roundtrees.cpp#L107)
- [`body_checks(const char* what, const Part& part, const Made& m, V3 foot, float height, float half, ...)`](../../GT5/linux/test_roundtrees.cpp#L136): The shell is closed and looks outward: from a point on the trunk every triangle shows its back.
- [`sides(const uint8_t* corners, const Format& f, const std::vector<uint16_t>& index, bool culled, ...)`](../../GT5/linux/test_roundtrees.cpp#L163): How much of it one sees, level, from 16 sides: the least of them and the mean, m2.
- [`shapes()`](../../GT5/linux/test_roundtrees.cpp#L179)
- [`File::u32(uint32_t o, uint32_t v)`](../../GT5/linux/test_roundtrees.cpp#L345)
- [`File::u16(uint32_t o, uint32_t v)`](../../GT5/linux/test_roundtrees.cpp#L346)
- [`File::get(uint32_t bytes)`](../../GT5/linux/test_roundtrees.cpp#L347)
- [`File::text(const char* t)`](../../GT5/linux/test_roundtrees.cpp#L348)
- [`call_part(uint32_t entry, uint32_t file, uint32_t number)`](../../GT5/linux/test_roundtrees.cpp#L350)
- [`forget_part(uint32_t p)`](../../GT5/linux/test_roundtrees.cpp#L359)
- [`make_file(uint32_t base, const Picture& pic, const Store& trees, bool relative)`](../../GT5/linux/test_roundtrees.cpp#L362): Parts: 0 trees, 1 the road, 2 trees far from it, 3 a shadow, 4 trees with "both sides", 5 trees with a value of a corner nobody knows
- [`shape(uint32_t at, const Store& s, float far_)`](../../GT5/linux/test_roundtrees.cpp#L419): A shape as the loader has it: the entry, corners, indices. far\_: the trees stand 3 km away.
- [`hook()`](../../GT5/linux/test_roundtrees.cpp#L429)
- [`whole(const char* name)`](../../GT5/linux/test_roundtrees.cpp#L505): A whole track through the hook.
- [`Real::at_line(const V3& foot, float far_, float along)`](../../GT5/linux/test_roundtrees.cpp#L564): A spot of the line: `far_` metres from a tree, before it when negative; or, with far\_ 0, `along` metres on from the spot nearest to it.
- [`Real::from_line(float x, float z)`](../../GT5/linux/test_roundtrees.cpp#L584)
- [`load(const char* name, Real* o)`](../../GT5/linux/test_roundtrees.cpp#L597)
- [`pixels(const V3& eye, const V3& ahead, const uint8_t* corners, const Format& f, ...)`](../../GT5/linux/test_roundtrees.cpp#L635): What a graphics card has to look at of these triangles from one spot of the line, looking along it: pixels of a screen of 1920 x 1080, 45 degrees high. Holes in the picture count, they are looked at too
- [`count(const char* name)`](../../GT5/linux/test_roundtrees.cpp#L651)
- [`Canvas::Canvas(int w_, int h_)`](../../GT5/linux/test_roundtrees.cpp#L713)
- [`Mips::Mips(const Picture& p)`](../../GT5/linux/test_roundtrees.cpp#L719)
- [`draw(Canvas& c, int x0, int y0, int w, int h, const Eye& eye, const Mips& pic, ...)`](../../GT5/linux/test_roundtrees.cpp#L731)
- [`write_png(const char* name, int w, int h, const std::vector<uint8_t>& rgb)`](../../GT5/linux/test_roundtrees.cpp#L784)
- [`picture(const char* file, const char* out, int which, int way, int kind)`](../../GT5/linux/test_roundtrees.cpp#L823): One tree of a real track in three rows: the game's cards, the round tree near the road, the one with few corners.
- [`main(int argc, char** argv)`](../../GT5/linux/test_roundtrees.cpp#L899)

## test_rules.cpp

[GT5/linux/test\_rules.cpp](../../GT5/linux/test_rules.cpp), 335 lines

Race rules from mods without the game: the language (src/gt5\_rules.h), and what runs them (src/gt5\_rules.cpp) on a race that is made up here. Build: g++ -std=c++20 -I../src test\_rules.cpp ../src/gt5\_rules.cpp (It works in a folder of its own, test\_rules\_tmp.) Exit 0 = all right.

Settings: `PS3_LANG`

- [`ok(bool good, const std::string& what)`](../../GT5/linux/test_rules.cpp#L21)
- [`gt5_setting_str(const char* key, char* out, size_t n)`](../../GT5/linux/test_rules.cpp#L32)
- [`gt5_menu_notice(int slot, const char* en, const char*, unsigned ms)`](../../GT5/linux/test_rules.cpp#L33)
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/linux/test_rules.cpp#L34)
- [`ps3_host_language(char* out, size_t n)`](../../GT5/linux/test_rules.cpp#L35)
- [`rsx_replay_on(void)`](../../GT5/linux/test_rules.cpp#L36)
- [`gt5_career_race(void)`](../../GT5/linux/test_rules.cpp#L37)
- [`gt5_event_mode(void)`](../../GT5/linux/test_rules.cpp#L38)
- [`gt5_rewind_going(void)`](../../GT5/linux/test_rules.cpp#L39)
- [`gt5_rewound_now(void)`](../../GT5/linux/test_rules.cpp#L40)
- [`gt5_rewind_part(const char*, uint32_t size, void (*save)(void*), void (*load)(const void*))`](../../GT5/linux/test_rules.cpp#L41)
- [`gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t)))`](../../GT5/linux/test_rules.cpp#L42)
- [`gt5_effects_rules(const Gt5ChatRace*, float power, float kilos, float turn, int mirror, int nohud)`](../../GT5/linux/test_rules.cpp#L43)
- [`one(const std::string& expr, const rules::Values& v = rules::Values())`](../../GT5/linux/test_rules.cpp#L47): what a line of it comes to
- [`is(const std::string& expr, double want, const rules::Values& v = rules::Values())`](../../GT5/linux/test_rules.cpp#L57)
- [`wrong(const std::string& text, const std::string& says)`](../../GT5/linux/test_rules.cpp#L58)
- [`language()`](../../GT5/linux/test_rules.cpp#L64)
- [`Run::Run(const std::string& t)`](../../GT5/linux/test_rules.cpp#L97)
- [`Run::go(double seconds)`](../../GT5/linux/test_rules.cpp#L98)
- [`Run::var(const char* n)`](../../GT5/linux/test_rules.cpp#L99)
- [`Run::now()`](../../GT5/linux/test_rules.cpp#L100)
- [`running()`](../../GT5/linux/test_rules.cpp#L103)
- [`races()`](../../GT5/linux/test_rules.cpp#L165)
- [`put(const char* path, const std::string& t)`](../../GT5/linux/test_rules.cpp#L176)
- [`got(const char* path)`](../../GT5/linux/test_rules.cpp#L177)
- [`nap(int ms)`](../../GT5/linux/test_rules.cpp#L178)
- [`whole()`](../../GT5/linux/test_rules.cpp#L180)
- [`file_of(const std::string& name, const char* file)`](../../GT5/linux/test_rules.cpp#L235)
- [`shipped()`](../../GT5/linux/test_rules.cpp#L236)
- [`main()`](../../GT5/linux/test_rules.cpp#L320)

## test_scenery.cpp

[GT5/linux/test\_scenery.cpp](../../GT5/linux/test_scenery.cpp), 433 lines

The game's own loader for the models along a track, run from its executable over a made-up track, with and without src/gt5\_scenery.cpp. No game, no window, no files: a read is "done" two milliseconds after it began. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_scenery.cpp ../src/gt5\_scenery.cpp ../src/gt5\_find.cpp; run: test\_scenery EBOOT.elf. Exit 0 = all right.

- [`tex_note()`](../../GT5/linux/test_scenery.cpp#L39): A texture is written into the store; the store's account of its memory is made
- [`tex_table()`](../../GT5/linux/test_scenery.cpp#L40)
- [`gt5_memwatch_own(uint32_t size, uint32_t align)`](../../GT5/linux/test_scenery.cpp#L41)
- [`gt5_raceroom_textures()`](../../GT5/linux/test_scenery.cpp#L43)
- [`clock_us()`](../../GT5/linux/test_scenery.cpp#L46)
- [`check(const char* what, bool good)`](../../GT5/linux/test_scenery.cpp#L52)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_scenery.cpp#L54)
- [`ppc_syscall(ppu_context* c)`](../../GT5/linux/test_scenery.cpp#L75)
- [`call(uint32_t code, std::vector<uint64_t> a)`](../../GT5/linux/test_scenery.cpp#L76)
- [`ppu_guest_call_ct(uint32_t code, uint32_t, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t, ...)`](../../GT5/linux/test_scenery.cpp#L84)
- [`wr16(uint32_t ea, int v)`](../../GT5/linux/test_scenery.cpp#L86)
- [`half(uint32_t ea)`](../../GT5/linux/test_scenery.cpp#L87)
- [`track(int models, int each, int store)`](../../GT5/linux/test_scenery.cpp#L92): a ring of models, 12 m apart; each has pieces of its own and shares one with the next
- [`there(int k)`](../../GT5/linux/test_scenery.cpp#L112): all pieces read: a place, and not one of the two reads under way
- [`drive(double fps, double seconds, double speed, double from, int look)`](../../GT5/linux/test_scenery.cpp#L123): look: every so many pictures it looks back for a moment
- [`touch(EXCEPTION_POINTERS* e)`](../../GT5/linux/test_scenery.cpp#L164)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_scenery.cpp#L171)
- [`main(int argc, char** argv)`](../../GT5/linux/test_scenery.cpp#L173)

## test_shaderahead.cpp

[GT5/linux/test\_shaderahead.cpp](../../GT5/linux/test_shaderahead.cpp), 92 lines

The programs of a file the game loads (src/gt5\_shaderahead.cpp) on the game's own executables, without the game: the two functions are found in each release and are the ones that take an entry apart; and with entries made here, the renderer is told of each program with the right place, size and word, and the game's function still runs, with its registers. test\_shaderahead \<PPU ELF\>

- [`ps3_on_loaded(void (*)(void))`](../../GT5/linux/test_shaderahead.cpp#L26)
- [`ppu_register_function(uint64_t a, Fn f)`](../../GT5/linux/test_shaderahead.cpp#L27)
- [`rsx_shader_ahead(uint32_t stage, const uint8_t* code, uint32_t size, uint32_t about)`](../../GT5/linux/test_shaderahead.cpp#L28)
- [`rd(uint32_t a)`](../../GT5/linux/test_shaderahead.cpp#L34)
- [`put(uint32_t a, uint32_t v)`](../../GT5/linux/test_shaderahead.cpp#L35)
- [`put16(uint32_t a, uint32_t v)`](../../GT5/linux/test_shaderahead.cpp#L36)
- [`be64(const uint8_t* p)`](../../GT5/linux/test_shaderahead.cpp#L37)
- [`tail(void* c)`](../../GT5/linux/test_shaderahead.cpp#L38)
- [`game_vertex(ppu_context* c)`](../../GT5/linux/test_shaderahead.cpp#L39)
- [`game_fragment(ppu_context* c)`](../../GT5/linux/test_shaderahead.cpp#L40): as a function that ends in a call
- [`main(int argc, char** argv)`](../../GT5/linux/test_shaderahead.cpp#L42): one a run: gt5\_find.cpp looks once which release it is

## test_shadowgrid.cpp

[GT5/linux/test\_shadowgrid.cpp](../../GT5/linux/test_shadowgrid.cpp), 207 lines

gt5\_shadowgrid.h on made-up cameras: a layer fitted as the game does it, put on the grid, then - everything the game's layer covered is still in it; - a point that stands still in the world falls on the same place of a texel in every picture, whatever the camera does; - all layers have the same directions (the game reckons with sizes and places between them); - it finds out by itself whether the matrices start from the world or from the camera; - what doesn't look as it should is left alone; - three screens around the player (rsx\_eyes.h): everything they show between a layer's two distances is in it, in all three directions, from the first picture on, whatever the game fitted to its one wide picture. Build: clang++ -std=c++17 -I../src -I../../ps3recomp/libs/video test\_shadowgrid.cpp. Exit 0 = all right.

- [`R(double lo, double hi)`](../../GT5/linux/test_shadowgrid.cpp#L17)
- [`as_float(G::mat m)`](../../GT5/linux/test_shadowgrid.cpp#L20)
- [`view_of(const double* eye, double yaw, double pitch, G::mat v)`](../../GT5/linux/test_shadowgrid.cpp#L21)
- [`fit(const G::mat view, const double* sun, double n, double f, int kind, G::mat p, ...)`](../../GT5/linux/test_shadowgrid.cpp#L31): The game's fit: a rectangle around the view from n to f as the light sees it, turned with the camera. kind 0: one matrix from the world; 1: one from the camera; 2: the light's view apart, from the world; 3
- [`screens()`](../../GT5/linux/test_shadowgrid.cpp#L61)
- [`main()`](../../GT5/linux/test_shadowgrid.cpp#L129)

## test_shortcuts.cpp

[GT5/linux/test\_shortcuts.cpp](../../GT5/linux/test_shortcuts.cpp), 74 lines

Src/menu/gt5\_shortcuts.h without the game: what a press of Select and a button does, and what the game sees of it. Build: clang++ -std=c++20 -I../src/menu test\_shortcuts.cpp; prints "0 wrong".

- [`is(const char* what, int got, int want)`](../../GT5/linux/test_shortcuts.cpp#L8)
- [`main()`](../../GT5/linux/test_shortcuts.cpp#L11)

## test_showcar.cpp

[GT5/linux/test\_showcar.cpp](../../GT5/linux/test_showcar.cpp), 723 lines

The engines of the cars on show in the menus (GT5\_REVS, src/gt5\_showcar.cpp) without the game and without a sound: the real source with a made-up game around it. Nothing is heard: SDL's sound device is a stand-in that plays at the real pace and keeps what it is given. Checked: - recordings: made-up ones, one for each of three engine speeds, whole and cut off anywhere; the note follows the rpm between them; - the engine: starts, idles, climbs to its limit and not past it, dies away; an electric motor; nothing louder than the format holds; - the list of cars out of a small car database, and the one in mods/car\_sounds.txt's form; - the three pages with a car on show, in the sizes 1.00's layouts have, with the widgets of each release, and pages that are not them; - a whole visit to the dealership

Settings: `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_REVS_VOLUME`, `PS3_MUTE`

- [`setting(const char* k)`](../../GT5/linux/test_showcar.cpp#L49)
- [`gt5_setting_is(const char* k, const char* v)`](../../GT5/linux/test_showcar.cpp#L50)
- [`gt5_setting_int(const char* k, int d)`](../../GT5/linux/test_showcar.cpp#L51)
- [`gt5_setting_bool(const char* k, int d)`](../../GT5/linux/test_showcar.cpp#L52)
- [`gt5_ppu_hook_in_build(const char* n, unsigned*, int*)`](../../GT5/linux/test_showcar.cpp#L53)
- [`ppu_register_function(uint64_t at, void (*fn)(ppu_context*))`](../../GT5/linux/test_showcar.cpp#L54)
- [`sys_ppu_thread_create(ppu_context* c)`](../../GT5/linux/test_showcar.cpp#L55)
- [`sys_heap_malloc(uint32_t, uint32_t n)`](../../GT5/linux/test_showcar.cpp#L63)
- [`pad_rev_feel(int part)`](../../GT5/linux/test_showcar.cpp#L64)
- [`gt5_modfiles_fetch(ppu_context* ctx, const char* path, void (*got)(void*, const unsigned char*, size_t), ...)`](../../GT5/linux/test_showcar.cpp#L70)
- [`ps3_ffmpeg_ac3_mono(const unsigned char*, size_t, float* out, size_t cap)`](../../GT5/linux/test_showcar.cpp#L85): "AC3": a quarter as loud for 0.8 s (the starter), then 2.6 s of an engine that fades out at its end
- [`ppu_guest_call_ct(uint32_t code, uint32_t toc, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t, uint64_t, ...)`](../../GT5/linux/test_showcar.cpp#L96)
- [`gt5_sdl_init_lock(void)`](../../GT5/linux/test_showcar.cpp#L102)
- [`gt5_sdl_init_unlock(void)`](../../GT5/linux/test_showcar.cpp#L103)
- [`Device::play()`](../../GT5/linux/test_showcar.cpp#L115)
- [`SDL_InitSubSystem(Uint32 what)`](../../GT5/linux/test_showcar.cpp#L125)
- [`SDL_WasInit(Uint32)`](../../GT5/linux/test_showcar.cpp#L126)
- [`SDL_GetKeyboardFocus(void)`](../../GT5/linux/test_showcar.cpp#L127)
- [`SDL_GetError(void)`](../../GT5/linux/test_showcar.cpp#L128)
- [`SDL_OpenAudioDevice(const char* name, int capture, const SDL_AudioSpec* want, SDL_AudioSpec* have, int changes)`](../../GT5/linux/test_showcar.cpp#L129)
- [`SDL_PauseAudioDevice(SDL_AudioDeviceID, int)`](../../GT5/linux/test_showcar.cpp#L141)
- [`SDL_CloseAudioDevice(SDL_AudioDeviceID)`](../../GT5/linux/test_showcar.cpp#L142)
- [`SDL_GetAudioDeviceStatus(SDL_AudioDeviceID)`](../../GT5/linux/test_showcar.cpp#L143)
- [`SDL_GetQueuedAudioSize(SDL_AudioDeviceID)`](../../GT5/linux/test_showcar.cpp#L144)
- [`SDL_QueueAudio(SDL_AudioDeviceID id, const void* p, Uint32 n)`](../../GT5/linux/test_showcar.cpp#L145)
- [`le(Bytes& b, size_t at, uint32_t v, int n)`](../../GT5/linux/test_showcar.cpp#L159)
- [`be(Bytes& b, uint32_t v, int n = 4)`](../../GT5/linux/test_showcar.cpp#L160)
- [`esgx(const std::vector<uint32_t>& rpm)`](../../GT5/linux/test_showcar.cpp#L163): An .esgx: for each rpm a tone of rpm/30 Hz, coded as PS-ADPCM without prediction. 10080 samples are whole turns for 1000, 3000, 6000.
- [`sgd()`](../../GT5/linux/test_showcar.cpp#L194)
- [`labels(const std::vector<Label>& l)`](../../GT5/linux/test_showcar.cpp#L197)
- [`strings(const std::vector<std::string>& l)`](../../GT5/linux/test_showcar.cpp#L205)
- [`table(const std::vector<std::pair<uint32_t, Bytes>>& rows)`](../../GT5/linux/test_showcar.cpp#L213): by row number
- [`look(uint32_t name)`](../../GT5/linux/test_showcar.cpp#L221)
- [`motor(uint32_t sound, int red)`](../../GT5/linux/test_showcar.cpp#L222)
- [`game_files(const char* dir)`](../../GT5/linux/test_showcar.cpp#L224)
- [`tone(RevLayer& l, double rpm)`](../../GT5/linux/test_showcar.cpp#L239): Hz, by how often it goes from well below zero to well above it
- [`Heard::loud()`](../../GT5/linux/test_showcar.cpp#L250)
- [`run(RevEngine& e, double s, float pedal, bool stop = false, double* top = nullptr)`](../../GT5/linux/test_showcar.cpp#L251)
- [`sounds()`](../../GT5/linux/test_showcar.cpp#L263)
- [`lists()`](../../GT5/linux/test_showcar.cpp#L342)
- [`wf(uint32_t ea, float f)`](../../GT5/linux/test_showcar.cpp#L372)
- [`class_table(const std::string& cls)`](../../GT5/linux/test_showcar.cpp#L373)
- [`make(const char* cls, uint32_t parent, float x, float y, float w, float h, bool parts = false)`](../../GT5/linux/test_showcar.cpp#L385): parts: its box is in parts of its parent's, as the scripts may give it
- [`show(uint32_t w, bool on)`](../../GT5/linux/test_showcar.cpp#L410)
- [`fade(uint32_t w, float v)`](../../GT5/linux/test_showcar.cpp#L411)
- [`layout(const Layout& l)`](../../GT5/linux/test_showcar.cpp#L413)
- [`text_of(uint32_t str, TextKind kind)`](../../GT5/linux/test_showcar.cpp#L424): What the game's function reads of the text it is given.
- [`dealer(bool parts = false)`](../../GT5/linux/test_showcar.cpp#L433): CarDealerRoot
- [`used()`](../../GT5/linux/test_showcar.cpp#L447): UsedCarDealerRoot
- [`own()`](../../GT5/linux/test_showcar.cpp#L460): CarDetailPopup
- [`drawn(uint32_t page, bool runs, uint32_t* scene = nullptr)`](../../GT5/linux/test_showcar.cpp#L473): Draws a page with the engine running (or not) and says what command came of it; "none" when the page isn't one with a car on show.
- [`pages()`](../../GT5/linux/test_showcar.cpp#L492)
- [`visit()`](../../GT5/linux/test_showcar.cpp#L538)
- [`ppc_enter(uint32_t to, ppu_context* c)`](../../GT5/linux/test_showcar.cpp#L621)
- [`ppc_syscall(ppu_context*)`](../../GT5/linux/test_showcar.cpp#L628)
- [`load(const char* path)`](../../GT5/linux/test_showcar.cpp#L630)
- [`program(const char* path)`](../../GT5/linux/test_showcar.cpp#L647)
- [`main(int argc, char** argv)`](../../GT5/linux/test_showcar.cpp#L694)

## test_shutter.cpp

[GT5/linux/test\_shutter.cpp](../../GT5/linux/test_shutter.cpp), 212 lines

A photo's shutter time (src/gt5\_shutter.h, .cpp) without the game: - the moments of a photo's pictures: every part of the time once, in an order that is spread from the start and doesn't go along with the lens's points; their sum is what a shutter open for that time sees (a moving bar against the exact trapezoid); - when the race stands, and which car the camera looks at; - gt5\_shutter.cpp between stand-ins for gt5\_highfps.cpp and the free camera, with states of cars in a made-up memory: where a car is drawn at each moment, and that with the camera going along it stays where it is in the picture. The same through the real wrappers and with the game's executables: test\_highfps.cpp. Build: clang++ -std=c++20 -I../src -I../../ps3recomp/runtime/ppu -I../../ps3recomp/include test\_shutter.cpp ../src/gt5\_shutter.cpp -o test\_shutter

- [`gt5_highfps_use(void)`](../../GT5/linux/test_shutter.cpp#L28)
- [`moments()`](../../GT5/linux/test_shutter.cpp#L39)
- [`streak()`](../../GT5/linux/test_shutter.cpp#L78): A bar 0.3 wide goes `way` in the shutter's time: how long it covers each place, against the average of the pictures.
- [`numbers()`](../../GT5/linux/test_shutter.cpp#L93)
- [`looks()`](../../GT5/linux/test_shutter.cpp#L106)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_shutter.cpp#L123)
- [`wf(uint32_t ea, double d)`](../../GT5/linux/test_shutter.cpp#L124)
- [`rf(uint32_t ea)`](../../GT5/linux/test_shutter.cpp#L125)
- [`picture(uint32_t newer, uint32_t older)`](../../GT5/linux/test_shutter.cpp#L133): A picture as the game draws it: the states are taken, its own fraction is 1 in the pause; then each car is set up.
- [`stand()`](../../GT5/linux/test_shutter.cpp#L146)
- [`joined()`](../../GT5/linux/test_shutter.cpp#L148)
- [`main()`](../../GT5/linux/test_shutter.cpp#L201)

## test_skept_dear.cpp

[GT5/linux/test\_skept\_dear.cpp](../../GT5/linux/test_skept_dear.cpp), 79 lines

Which kept models are worth keeping (src/native/skept\_dear.h), on its own: models that record some of their parts again and again are played through 20,000 pictures with the rule and with the one before it, in which only a model that went whole paid for its recordings. Counted is what the drawing thread saves: a part drawn from what was kept saves 1, a recording costs SKD\_RECORD. - one restless part among 40 mustn't have the other 39 drawn the game's way; - a model all of whose parts change in every picture has to rest nearly all the time (Kart Space, for which the rule was made); - no pattern may save less than with no guard and no keeping at all, by more than what a model may run up before it rests; - what was restless once doesn't rest longer the next time. Linux: check\_build.sh. Windows: clang-cl /std:c++20 /O2 test\_skept\_dear.cpp

- [`play(uint32_t parts, uint32_t pictures, int old, F loose)`](../../GT5/linux/test_skept_dear.cpp#L19): parts: of the model; loose(picture): how many of them are recorded in it; whole: it goes whole when none is
- [`main()`](../../GT5/linux/test_skept_dear.cpp#L38)

## test_skept_seen.cpp

[GT5/linux/test\_skept\_seen.cpp](../../GT5/linux/test_skept_seen.cpp), 64 lines

Is a part there to stay (src/native/skept\_seen.h)? The same keys are asked for in every picture, as the parts of a full race are, in another order each time, and after the third picture none of them may be new any more. Beside it the rule before this one: one place a key. - a key asked for the first time is new, whatever else is there; - keys that come once only (something in every picture another one) don't throw out those that stay. Linux: check\_build.sh. Windows: clang-cl /std:c++20 /O2 test\_skept\_seen.cpp

- [`before(uint32_t* t, uint64_t h, uint32_t picture)`](../../GT5/linux/test_skept_seen.cpp#L15)
- [`key(uint64_t n)`](../../GT5/linux/test_skept_seen.cpp#L24)
- [`main()`](../../GT5/linux/test_skept_seen.cpp#L29)

## test_skin.cpp

[GT5/linux/test\_skin.cpp](../../GT5/linux/test_skin.cpp), 545 lines

Sharper pictures for the cars of the older games (gt5\_skin\*.h, gt5\_skincar.cpp, the runtime's rsx\_texmade.c), without the game: pictures drawn here, a car's file made up here, a folder of its own, and a renderer that only keeps what it is sent. test\_skin all of it test\_skin \<car file\>.. the same promises on real cars (never shipped, the player's own) Build: clang++ -std=c++17 -O2 -I\<runtime\>/include -I\<runtime\>/libs/video test\_skin.cpp \<runtime\>/libs/video/rsx\_texmade.c. Exit 0 = all right.

- [`check(const char* what, bool ok, double v = 0)`](../../GT5/linux/test_skin.cpp#L15)
- [`rsx_card_known(char*, size_t, unsigned* mb, int* shared)`](../../GT5/linux/test_skin.cpp#L19)
- [`cellPad_race_pause_state(void)`](../../GT5/linux/test_skin.cpp#L20)
- [`gt5_setting_str(const char*, char* o, size_t n)`](../../GT5/linux/test_skin.cpp#L21)
- [`rsx_texpack_hash(const uint8_t* d, uint32_t row, uint32_t rows, uint32_t, uint32_t tag, uint32_t w, ...)`](../../GT5/linux/test_skin.cpp#L22)
- [`draw_one(int w, int h, float turn)`](../../GT5/linux/test_skin.cpp#L27)
- [`promises(const std::vector<skin::Picture>& old, const std::vector<skin::Picture>& neu, int S, ...)`](../../GT5/linux/test_skin.cpp#L47)
- [`lettering()`](../../GT5/linux/test_skin.cpp#L68): What went wrong on a real car once (a yellow one with outlined letters): black letters with a grey rim one point wide, and two dark stripes with one point of yellow between them.
- [`level_lines()`](../../GT5/linux/test_skin.cpp#L116): lines that run level: they have no steps, so they must stay in their row whatever touches their ends
- [`rings()`](../../GT5/linux/test_skin.cpp#L169): a flap's edge: a light ring in the mask. In the colours it is one dark line on the right half and two on the left half, with the ring between them
- [`pictures()`](../../GT5/linux/test_skin.cpp#L193)
- [`w32(std::vector<uint8_t>& f, size_t at, uint32_t v)`](../../GT5/linux/test_skin.cpp#L242): ---- a car's file, made up: `sets` surfaces with a colour picture and a mask each
- [`w16(std::vector<uint8_t>& f, size_t at, uint32_t v)`](../../GT5/linux/test_skin.cpp#L243)
- [`pack_old(const skin::Picture& p, bool alpha, std::vector<uint8_t>& out)`](../../GT5/linux/test_skin.cpp#L244): plainly: the block's darkest and lightest point
- [`car_file(int sets, float turn, bool old_game = true)`](../../GT5/linux/test_skin.cpp#L257)
- [`cars()`](../../GT5/linux/test_skin.cpp#L280)
- [`a_file(uint64_t name, int scale, int w, int h, skin::NewCar& c, uint8_t fill)`](../../GT5/linux/test_skin.cpp#L304): ---- the folder
- [`folder()`](../../GT5/linux/test_skin.cpp#L313)
- [`gone(void* g)`](../../GT5/linux/test_skin.cpp#L357)
- [`frame(u32 most)`](../../GT5/linux/test_skin.cpp#L359)
- [`wait_until(const std::function<bool()>& f, const char* what)`](../../GT5/linux/test_skin.cpp#L375)
- [`renderer()`](../../GT5/linux/test_skin.cpp#L380)
- [`unpacked(const uint8_t* b, uint8_t* o)`](../../GT5/linux/test_skin.cpp#L432): Many parts of a car are drawn wherever the mask is more than 0: what is empty must reach the card as 0, and what isn't as more
- [`gaps()`](../../GT5/linux/test_skin.cpp#L441): a slanting gap between two panels, two points wide and just deep enough for the game to leave it out (at or under 64)
- [`empty_or_not()`](../../GT5/linux/test_skin.cpp#L460)
- [`whole_way()`](../../GT5/linux/test_skin.cpp#L496): the job: a car comes from the loading thread, and the renderer gets its pictures
- [`rules()`](../../GT5/linux/test_skin.cpp#L515)
- [`main(int argc, char** argv)`](../../GT5/linux/test_skin.cpp#L526)

## test_smoke.cpp

[GT5/linux/test\_smoke.cpp](../../GT5/linux/test_smoke.cpp), 137 lines

gt5\_smoke.cpp without the game, on real executables: is the smoke's draw call and the track's number found, are the numbers around it the ones the comment there says, and what does the draw call see at each step. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_smoke.cpp ../src/gt5\_find.cpp test\_function\_table.o (test\_function\_table.c, as C); run: test\_smoke EBOOT.elf, one process for each file. Exit 0 = all right.

- [`ppu_register_function(uint64_t at, void (*fn)(ppu_context*))`](../../GT5/linux/test_smoke.cpp#L17)
- [`gt5_setting_is(const char*, const char* v)`](../../GT5/linux/test_smoke.cpp#L20)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_smoke.cpp#L22)
- [`check(const char* what, bool ok, const float& got)`](../../GT5/linux/test_smoke.cpp#L27)
- [`rdf(uint32_t ea)`](../../GT5/linux/test_smoke.cpp#L32)
- [`wrf(uint32_t ea, float f)`](../../GT5/linux/test_smoke.cpp#L33)
- [`be(const unsigned char* p)`](../../GT5/linux/test_smoke.cpp#L34)
- [`after(void*)`](../../GT5/linux/test_smoke.cpp#L39)
- [`game_draw(ppu_context* ctx)`](../../GT5/linux/test_smoke.cpp#L40): stands in for the game's draw call: which number is there
- [`draw(uint32_t opd, uint32_t self)`](../../GT5/linux/test_smoke.cpp#L46)
- [`main(int argc, char** argv)`](../../GT5/linux/test_smoke.cpp#L56)

## test_splitbots.cpp

[GT5/linux/test\_splitbots.cpp](../../GT5/linux/test_splitbots.cpp), 377 lines

The change to the split-screen race's script (src/gt5\_splitbots.h) on a small script of its own, run by a small machine for such scripts: who is in the race before and after, how many pictures, tracks with less room, broken scripts. Build: clang++ -std=c++20 -I../src test\_splitbots.cpp Exit 0 = all right. test\_splitbots \<GameParameterUtilImpl.adc\> \[\<where the changed one goes\>\] the same on a script of your own game

- [`ok(bool good, const char* what)`](../../GT5/linux/test_splitbots.cpp#L16)
- [`num(long long n)`](../../GT5/linux/test_splitbots.cpp#L23)
- [`obj(const std::string& kind)`](../../GT5/linux/test_splitbots.cpp#L24)
- [`fun(std::function<Val(std::vector<Val>&)> f)`](../../GT5/linux/test_splitbots.cpp#L25)
- [`truth(const Val& v)`](../../GT5/linux/test_splitbots.cpp#L26)
- [`same(const Val& a, const Val& b)`](../../GT5/linux/test_splitbots.cpp#L27)
- [`World::outside(const std::string& n)`](../../GT5/linux/test_splitbots.cpp#L39)
- [`World::entry()`](../../GT5/linux/test_splitbots.cpp#L40)
- [`World::get(const Val& on, const std::string& n)`](../../GT5/linux/test_splitbots.cpp#L41)
- [`World::put(const Val& to, const Val& v, std::vector<Val>& loc)`](../../GT5/linux/test_splitbots.cpp#L54)
- [`World::run(const Script& s, const Func& f, std::vector<Val> args)`](../../GT5/linux/test_splitbots.cpp#L63)
- [`new_race()`](../../GT5/linux/test_splitbots.cpp#L114)
- [`make(const std::vector<uint8_t>& script, World& w, int players)`](../../GT5/linux/test_splitbots.cpp#L134)
- [`pictures(const std::vector<uint8_t>& script, const char* mode, int cars, bool room_split, ...)`](../../GT5/linux/test_splitbots.cpp#L171): How many pictures a race of this kind gets.
- [`Maker::sym(const std::string& s)`](../../GT5/linux/test_splitbots.cpp#L200)
- [`Maker::func(const char* name, std::vector<std::string> params, uint32_t depth, uint32_t locals, ...)`](../../GT5/linux/test_splitbots.cpp#L202): One step a line: "\<what\> \<words\>". A name with :: lies outside the function.
- [`Maker::head(const std::vector<std::string>& params, uint32_t depth, uint32_t locals, uint32_t others, ...)`](../../GT5/linux/test_splitbots.cpp#L233)
- [`Maker::bytes(uint32_t funcs)`](../../GT5/linux/test_splitbots.cpp#L243)
- [`made(bool newer, int spoil = 0)`](../../GT5/linux/test_splitbots.cpp#L257)
- [`all(const std::vector<uint8_t>& was, bool newer)`](../../GT5/linux/test_splitbots.cpp#L302)
- [`main(int argc, char** argv)`](../../GT5/linux/test_splitbots.cpp#L341)

## test_spu_prof.sh

[GT5/linux/test\_spu\_prof.sh](../../GT5/linux/test_spu_prof.sh), 57 lines

The branch counts of the SPU jobs (src/native/spu\_prof.py, cmake/spu\_prof.cmake) with this system's clang, CMake and Python (check\_build.sh runs it; no game files needed): does clang take the file spu\_prof.py writes, does it use the counts, and does the build step give them to the right source?

- [`ok()`](../../GT5/linux/test_spu_prof.sh#L10)
- [`wrong()`](../../GT5/linux/test_spu_prof.sh#L11)

## test_squeeze.cpp

[GT5/linux/test\_squeeze.cpp](../../GT5/linux/test_squeeze.cpp), 207 lines

When is the game squeezed onto a few processors (numbers of players' logs), how long are the job threads spread out, where to; on Windows also real threads' processors. Run by check\_build.sh; builds on Windows too.

- [`cellGcm_flip_present_count(void)`](../../GT5/linux/test_squeeze.cpp#L13)
- [`rule(int n, int full, double full_busy, int half, double half_busy, double idle_busy, ...)`](../../GT5/linux/test_squeeze.cpp#L18)
- [`used(unsigned long tid, double real)`](../../GT5/linux/test_squeeze.cpp#L33): a busy PC must not decide this test
- [`look(double* busy, int* parked)`](../../GT5/linux/test_squeeze.cpp#L41)
- [`mask_of(unsigned long tid)`](../../GT5/linux/test_squeeze.cpp#L42)
- [`main()`](../../GT5/linux/test_squeeze.cpp#L54)

## test_stdmirrors.cpp

[GT5/linux/test\_stdmirrors.cpp](../../GT5/linux/test_stdmirrors.cpp), 305 lines

The door mirrors' housings of the standard cars with a borrowed cockpit (src/gt5\_stdcockpit.cpp), without the game: the list itself, the triangle lists read and written, a shape made in the layout the game's files have and the part made from it, broken shapes, and which of the game's draw calls get the other model. The game's own 42 car files: wip\_v0102/deck1221/wish2. g++ -std=c++17 -O2 -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_stdmirrors.cpp && ./a.out Exit 0 = everything right.

- [`ps3_on_loaded(void (*)(void))`](../../GT5/linux/test_stdmirrors.cpp#L14)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_stdmirrors.cpp#L15)
- [`gt5_memwatch_own(uint32_t size, uint32_t align)`](../../GT5/linux/test_stdmirrors.cpp#L17)
- [`w16(uint32_t a, uint32_t v)`](../../GT5/linux/test_stdmirrors.cpp#L21)
- [`pack(uint32_t at, uint32_t bits, const std::vector<int>& codes, const std::vector<uint16_t>& ix)`](../../GT5/linux/test_stdmirrors.cpp#L25): The game's own way of writing them: the indexes, and for every triangle which edge of the one before it goes on from.
- [`lists()`](../../GT5/linux/test_stdmirrors.cpp#L36)
- [`the_list()`](../../GT5/linux/test_stdmirrors.cpp#L60)
- [`shape(uint32_t second_tris)`](../../GT5/linux/test_stdmirrors.cpp#L103)
- [`make(const StdShell& s, int side, uint32_t* tris, Room* room, uint32_t size = 0x4000)`](../../GT5/linux/test_stdmirrors.cpp#L130)
- [`parts_made()`](../../GT5/linux/test_stdmirrors.cpp#L144)
- [`glasses_for(uint32_t cabin, uint32_t want)`](../../GT5/linux/test_stdmirrors.cpp#L190): Two glasses' scripts with the check sum `want`: the last four bytes of the second are worked out for it (each bit changes the sum in its own way).
- [`calls()`](../../GT5/linux/test_stdmirrors.cpp#L214): The four calls: which of them get the other model. As the game has it: the view points at the car as it is drawn, an object without the car's name and without the byte that says a player drives it.
- [`main()`](../../GT5/linux/test_stdmirrors.cpp#L295)

## test_steadyview.cpp

[GT5/linux/test\_steadyview.cpp](../../GT5/linux/test_steadyview.cpp), 95 lines

The cockpit's steady view (src/gt5\_steadyview.h) on made-up roads, without the game: g++ -O1 test\_steadyview.cpp && ./a.out

- [`view(float r[4][3], float head, float pitch, float roll, float x, float y, float z)`](../../GT5/linux/test_steadyview.cpp#L9)
- [`pitch_of(float r[4][3])`](../../GT5/linux/test_steadyview.cpp#L17)
- [`head_of(float r[4][3])`](../../GT5/linux/test_steadyview.cpp#L18)
- [`roll_of(float r[4][3])`](../../GT5/linux/test_steadyview.cpp#L19)
- [`square(float r[4][3])`](../../GT5/linux/test_steadyview.cpp#L24): how far from three unit vectors at right angles
- [`main()`](../../GT5/linux/test_steadyview.cpp#L35)

## test_stepblend.cpp

[GT5/linux/test\_stepblend.cpp](../../GT5/linux/test_stepblend.cpp), 561 lines

Cones, boards and the race display's needles above 60 pictures a second (gt5\_stepblend.cpp), on the game's own code: a small interpreter runs, from an executable of the game, the function that writes a step's list of things, the one that draws them and the ones the drawing asks, the rings the step numbers come from, and the race display's hand-over, its taking and its "block of player i". Around them the real wrappers, and test\_highfps.cpp's made-up race and clock. Checked: what is drawn against where every thing was at the picture's moment; that the game's lists and the display's own copies hold what the steps wrote and nothing else. Build (from GT5/linux, ps3recomp beside GT5): clang++ -std=c++20 -O2 -pthread -I../src -I../../ps3recomp/runtime/ppu -I../../ps3recomp/include test\_stepblend.cpp ../src/gt5\_stepblend.cpp ../src/gt5\_highfps.cpp ../src/gt5\_find.cpp -o test\_stepblend Run

Settings: `GT5_SPEED`

- [`gt5_hud_each_picture(void)`](../../GT5/linux/test_stepblend.cpp#L23)
- [`rd64(uint32_t a)`](../../GT5/linux/test_stepblend.cpp#L35)
- [`wr64(uint32_t a, uint64_t v)`](../../GT5/linux/test_stepblend.cpp#L36)
- [`go(ppu_context* c, uint32_t to)`](../../GT5/linux/test_stepblend.cpp#L38)
- [`stop(uint32_t pc, uint32_t w)`](../../GT5/linux/test_stepblend.cpp#L46)
- [`set_cr(ppu_context* c, int f, double a, double b, bool so = false)`](../../GT5/linux/test_stepblend.cpp#L52)
- [`exec(ppu_context* c, uint32_t pc)`](../../GT5/linux/test_stepblend.cpp#L57)
- [`fresh()`](../../GT5/linux/test_stepblend.cpp#L174)
- [`method(uint32_t opd, uint32_t r3, uint32_t r4 = 0, uint32_t r5 = 0)`](../../GT5/linux/test_stepblend.cpp#L180): as the game calls a class' function
- [`lifted_fn(ppu_context* c)`](../../GT5/linux/test_stepblend.cpp#L191)
- [`turned(double x, double y, double z, double about_x, double about_z)`](../../GT5/linux/test_stepblend.cpp#L211)
- [`thing_at(int i, double n)`](../../GT5/linux/test_stepblend.cpp#L221): Most things stand. 3, 4 and 5 were hit (at 60, 30 and 5 m a second, turning up to 25 radians a second), 6 rocks, 7 flies and is put back. Between the steps too.
- [`thing(int i, double n)`](../../GT5/linux/test_stepblend.cpp#L232): As a step writes it: the same rotation, now and then with the other sign.
- [`dial(int player, int k, double n)`](../../GT5/linux/test_stepblend.cpp#L238): revs, speed ...: what the step writes, a line between two steps
- [`block_of(int copy, int player)`](../../GT5/linux/test_stepblend.cpp#L245)
- [`state_size()`](../../GT5/linux/test_stepblend.cpp#L246)
- [`blend_step(ppu_context* c)`](../../GT5/linux/test_stepblend.cpp#L249)
- [`blend_take(ppu_context* c)`](../../GT5/linux/test_stepblend.cpp#L289)
- [`look_at_pass()`](../../GT5/linux/test_stepblend.cpp#L303)
- [`turn_between(const gt5hf::Pose& a, const gt5hf::Pose& b)`](../../GT5/linux/test_stepblend.cpp#L330)
- [`blend_car(ppu_context* c)`](../../GT5/linux/test_stepblend.cpp#L338): the car, and then everything else of the picture
- [`blend_end(ppu_context*)`](../../GT5/linux/test_stepblend.cpp#L384): the display's own taking, at a picture's end
- [`opd_for(int i, std::function<void(ppu_context*)> f)`](../../GT5/linux/test_stepblend.cpp#L397)
- [`set_up()`](../../GT5/linux/test_stepblend.cpp#L404): the objects the game's functions work on, as the disassembly has them
- [`start_race()`](../../GT5/linux/test_stepblend.cpp#L434)
- [`a_race(const char* what, int want, int pictures, double draw_lo, double draw_hi, ...)`](../../GT5/linux/test_stepblend.cpp#L442)
- [`a_photo(const char* what, int want)`](../../GT5/linux/test_stepblend.cpp#L458): The race is paused and a photo taken with the longest time: what was hit before is drawn at each picture's moment, as the cars are.
- [`run_all(bool off)`](../../GT5/linux/test_stepblend.cpp#L487)
- [`main(int argc, char** argv)`](../../GT5/linux/test_stepblend.cpp#L545)

## test_stillpicture.cpp

[GT5/linux/test\_stillpicture.cpp](../../GT5/linux/test_stillpicture.cpp), 74 lines

gt5\_stillpicture.cpp on real executables given as arguments: the count of quick pictures is found where the disassembly has it, every refresh puts it back to 0, and GT5\_PICTURE\_SHIFT=1 leaves it alone. Build: clang++ -std=c++17 -I../src test\_stillpicture.cpp ../src/gt5\_stillpicture.cpp ../src/gt5\_find.cpp; run: test\_stillpicture \[EBOOT.elf...\]. Exit 0 = all found and all right.

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_stillpicture.cpp#L20)
- [`gt5_setting_float(const char*, double)`](../../GT5/linux/test_stillpicture.cpp#L21)
- [`check(const char* what, bool ok, uint32_t got)`](../../GT5/linux/test_stillpicture.cpp#L25)
- [`be32(const unsigned char* p)`](../../GT5/linux/test_stillpicture.cpp#L31)
- [`be64(const unsigned char* p)`](../../GT5/linux/test_stillpicture.cpp#L32)
- [`elf(const char* path)`](../../GT5/linux/test_stillpicture.cpp#L34)
- [`main(int argc, char** argv)`](../../GT5/linux/test_stillpicture.cpp#L67)

## test_threadstats.cpp

[GT5/linux/test\_threadstats.cpp](../../GT5/linux/test_threadstats.cpp), 73 lines

The \[threads\] line on Linux (src/gt5\_threadstats.cpp): one busy SPU thread, one sleeping game thread, one without a name of its own. The busy one must be counted, under its kind, and be the busiest. Run by check\_build.sh.

Settings: `PS3_THREAD_STATS`

- [`gt5_owncore_period(const gt5_owncore_thread* t, int n, double, double s)`](../../GT5/linux/test_threadstats.cpp#L19)
- [`gt5_squeeze_threads(const gt5_owncore_thread*, int)`](../../GT5/linux/test_threadstats.cpp#L25)
- [`gt5_squeeze_second(void)`](../../GT5/linux/test_threadstats.cpp#L26)
- [`gt5_busy_period(const gt5_busy_thread* t, int n, double, unsigned long, double)`](../../GT5/linux/test_threadstats.cpp#L28)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_threadstats.cpp#L38)
- [`main()`](../../GT5/linux/test_threadstats.cpp#L41)

## test_timeline.cpp

[GT5/linux/test\_timeline.cpp](../../GT5/linux/test_timeline.cpp), 207 lines

The \[tl\] lines (src/gt5\_timeline.cpp) and the marks they come from, on their own: two threads do what the SPU job manager's converted code does around a job (the runtime's own spu\_drain.c, its short way for a plain return in use as in the game), one thread waits and draws as the game's and the drawing's do, and the lines have to say so. The marks have to be gone afterwards. Linux: check\_build.sh. Windows (spu\_drain.c compiled as C first): clang-cl /std:c++20 /O2 -mavx2 -I \<runtime\>/include -I \<runtime\>/runtime/spu -I \<runtime\>/runtime/platform test\_timeline.cpp ../src/gt5\_timeline.cpp spu\_drain.obj

In the log: `[tl]`

- [`unexpected(const char* name)`](../../GT5/linux/test_timeline.cpp#L30)
- [`spu_check_stack_reset(spu_context*, spu_drain_fn)`](../../GT5/linux/test_timeline.cpp#L31)
- [`spu_dfast_note_drain(spu_context*)`](../../GT5/linux/test_timeline.cpp#L32)
- [`spu_direct_hop(spu_context*)`](../../GT5/linux/test_timeline.cpp#L33)
- [`spu_dispatch_plain_fn(spu_context*, spu_drain_fn)`](../../GT5/linux/test_timeline.cpp#L34)
- [`spu_halt(spu_context*)`](../../GT5/linux/test_timeline.cpp#L35)
- [`spu_indirect_branch(spu_context*)`](../../GT5/linux/test_timeline.cpp#L36)
- [`spu_jcap_active(const spu_context*)`](../../GT5/linux/test_timeline.cpp#L37)
- [`spu_jcap_drain_leave(spu_context*, uint32_t)`](../../GT5/linux/test_timeline.cpp#L38)
- [`spu_jcap_op_irq(spu_context*, uint32_t)`](../../GT5/linux/test_timeline.cpp#L39)
- [`spu_jmp_no_unwind(void*)`](../../GT5/linux/test_timeline.cpp#L40)
- [`spu_lifted_lookup(const spu_context*, uint32_t)`](../../GT5/linux/test_timeline.cpp#L41)
- [`spu_lookup(uint32_t, int)`](../../GT5/linux/test_timeline.cpp#L42)
- [`spu_restart_dispatch(spu_context*)`](../../GT5/linux/test_timeline.cpp#L43)
- [`spu_wws_irq_enter_direct(spu_context*)`](../../GT5/linux/test_timeline.cpp#L44)
- [`yz_lockstep_tick(spu_context*)`](../../GT5/linux/test_timeline.cpp#L45)
- [`pause_us(int us)`](../../GT5/linux/test_timeline.cpp#L53): awake: a sleep of 1 ms can take 15 on Windows
- [`callee(spu_context* c, uint32_t back)`](../../GT5/linux/test_timeline.cpp#L59)
- [`job(spu_context* c, int us)`](../../GT5/linux/test_timeline.cpp#L60)
- [`put32(uint8_t* p, uint32_t v)`](../../GT5/linux/test_timeline.cpp#L62)
- [`worker(int which)`](../../GT5/linux/test_timeline.cpp#L64): as the lifted manager: gt5\_j75BFE68A\_spu\_func\_000031B0
- [`game(void)`](../../GT5/linux/test_timeline.cpp#L91): thread 3 of the game: 8 ms of short naps, 4 ms of its own; a drawing pass that ends at a label
- [`slow_drawing(void)`](../../GT5/linux/test_timeline.cpp#L107): The drawing in a second recording: passes of 60 ms, so one runs at each edge, with 15 ms of waiting for the card inside
- [`covered(const std::string& s, const char* line)`](../../GT5/linux/test_timeline.cpp#L128): hundredths of a ms in the entries of the lines that begin so
- [`record(void)`](../../GT5/linux/test_timeline.cpp#L137)
- [`count(const std::string& s, const char* line, char what)`](../../GT5/linux/test_timeline.cpp#L148): entries of a kind in the lines that begin so
- [`main(int argc, char**)`](../../GT5/linux/test_timeline.cpp#L156)

## test_trees.cpp

[GT5/linux/test\_trees.cpp](../../GT5/linux/test_trees.cpp), 275 lines

gt5\_trees.cpp without the game, on real executables: are the trees' draw call and its places found, what distance does the draw call see at each step, and on 1.00, with a stand-in that hands out the trees' memory as the game's function does (its order, its shares, its checks): is anything ever written past the end, does the view keep all its trees, do the mirrors keep the ones they had. Build: clang++ -std=c++17 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_trees.cpp ../src/gt5\_find.cpp test\_function\_table.o (test\_function\_table.c, as C); run: test\_trees EBOOT.elf, one process for each file. Exit 0 = all right.

- [`ppu_register_function(uint64_t at, void (*fn)(ppu_context*))`](../../GT5/linux/test_trees.cpp#L19)
- [`gt5_setting_float(const char*, double unset)`](../../GT5/linux/test_trees.cpp#L22)
- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_trees.cpp#L24)
- [`check(const char* what, bool ok, double got)`](../../GT5/linux/test_trees.cpp#L28)
- [`wrf(uint32_t ea, float f)`](../../GT5/linux/test_trees.cpp#L33)
- [`be(const unsigned char* p)`](../../GT5/linux/test_trees.cpp#L34)
- [`game_set(uint32_t self, const std::vector<group>& g, float far2, int share)`](../../GT5/linux/test_trees.cpp#L45)
- [`game_draw(ppu_context* ctx)`](../../GT5/linux/test_trees.cpp#L66): stands in for the game's draw call
- [`draw(uint32_t pass)`](../../GT5/linux/test_trees.cpp#L83)
- [`swap_half()`](../../GT5/linux/test_trees.cpp#L93): 0x0047CFB8
- [`set_track()`](../../GT5/linux/test_trees.cpp#L101)
- [`as_set()`](../../GT5/linux/test_trees.cpp#L105)
- [`main(int argc, char** argv)`](../../GT5/linux/test_trees.cpp#L110)

## test_triple.cpp

[GT5/linux/test\_triple.cpp](../../GT5/linux/test_triple.cpp), 127 lines

The three screens round the player (gt5\_triple.cpp, the runtime's rsx\_eyes.c) without the game and without a picture: - a place in the world is seen, through the widened projection and a screen's own turn, exactly where a straight line from the eye through the real screens on the desk meets it, for desks of all sorts; - no screen shows anything the game's wide projection leaves out; - a zoomed camera stays as narrow as the game made it; a mirror, half a screen and rubbish are left alone; - the camera's own function (the hook) and the wrapper after it don't widen twice; the numbers of the player count at once. Build: clang++ -std=c++17 -I\<runtime\>/libs/video -I\<runtime\>/runtime/ppu -I../src test\_triple.cpp, and libs/video/rsx\_eyes.c as C. Exit 0 = all right.

Settings: `PS3_TRIPLE_ANGLE`, `PS3_TRIPLE_BEZEL`, `PS3_TRIPLE_DISTANCE`, `PS3_TRIPLE_WIDTH`

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_triple.cpp#L22)
- [`ps3_display_triple(float* hidden)`](../../GT5/linux/test_triple.cpp#L23)
- [`ps3_display_aspect(void)`](../../GT5/linux/test_triple.cpp#L24)
- [`gt5_setting_float(const char* key, double unset)`](../../GT5/linux/test_triple.cpp#L25)
- [`gt5_setting_int(const char* key, int unset)`](../../GT5/linux/test_triple.cpp#L26)
- [`gt5_settings_on_change(const char* key, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_triple.cpp#L27)
- [`gt5_ppu_hook_in_build(const char*, unsigned* addr, int*)`](../../GT5/linux/test_triple.cpp#L28)
- [`rsx_replay_on(void)`](../../GT5/linux/test_triple.cpp#L29)
- [`gt5_freecam_on(void)`](../../GT5/linux/test_triple.cpp#L30)
- [`R(double a, double b)`](../../GT5/linux/test_triple.cpp#L34)
- [`projection(double high_deg, double shape, float m[16])`](../../GT5/linux/test_triple.cpp#L35)
- [`set(const char* key, double v)`](../../GT5/linux/test_triple.cpp#L41)
- [`main()`](../../GT5/linux/test_triple.cpp#L43)

## test_tyrehook.cpp

[GT5/linux/test\_tyrehook.cpp](../../GT5/linux/test_tyrehook.cpp), 324 lines

The tyres that live in the game's own memory (src/gt5\_tyres.cpp), on made-up cars, without the game: off means not one byte changes; in a race the grip, the gauge and the wear are ours and the slip angle is put back to the bit; new tyres, a restart, a played-back car, numbers that can't be; and what the wheel and the display are told.

Settings: `GT5_LAN`, `GT5_TYRES`, `GT5_TYRE_WEAR`

- [`gt5_setting_int(const char* k, int d)`](../../GT5/linux/test_tyrehook.cpp#L22)
- [`gt5_setting_bool(const char* k, int d)`](../../GT5/linux/test_tyrehook.cpp#L23)
- [`gt5_settings_on_change(const char*, void (*fn)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_tyrehook.cpp#L24)
- [`gt5_ppu_hook_in_build(const char*, unsigned* a, int*)`](../../GT5/linux/test_tyrehook.cpp#L25)
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/linux/test_tyrehook.cpp#L26)
- [`gt5_damage_before(uint32_t)`](../../GT5/linux/test_tyrehook.cpp#L27)
- [`gt5_damage_bend(uint32_t)`](../../GT5/linux/test_tyrehook.cpp#L28)
- [`gt5_damage_step(uint32_t)`](../../GT5/linux/test_tyrehook.cpp#L29)
- [`gt5_rewind_part(const char*, uint32_t, void (*)(void*), void (*)(const void*))`](../../GT5/linux/test_tyrehook.cpp#L30): (test\_rewind\_parts.cpp)
- [`gt5_rewind_part_moves(const char*, void (*)(void*, uint32_t (*)(uint32_t)))`](../../GT5/linux/test_tyrehook.cpp#L31)
- [`gt5_rewind_again(void)`](../../GT5/linux/test_tyrehook.cpp#L33)
- [`cellAudio_set_add(void (*add)(float*, unsigned))`](../../GT5/linux/test_tyrehook.cpp#L35)
- [`wheel_host_tyres_wanted(void)`](../../GT5/linux/test_tyrehook.cpp#L38)
- [`wheel_host_tyres(const WheelTyres* t)`](../../GT5/linux/test_tyrehook.cpp#L39)
- [`gt5_event_mode(void)`](../../GT5/linux/test_tyrehook.cpp#L44)
- [`rnd()`](../../GT5/linux/test_tyrehook.cpp#L49): the same numbers on every system
- [`ok(bool b, const char* what)`](../../GT5/linux/test_tyrehook.cpp#L50)
- [`w32(uint32_t a, uint32_t v)`](../../GT5/linux/test_tyrehook.cpp#L56)
- [`w16(uint32_t a, int v)`](../../GT5/linux/test_tyrehook.cpp#L57)
- [`r32(uint32_t a)`](../../GT5/linux/test_tyrehook.cpp#L58)
- [`wf(uint32_t a, float f)`](../../GT5/linux/test_tyrehook.cpp#L59)
- [`rf(uint32_t a)`](../../GT5/linux/test_tyrehook.cpp#L60)
- [`Car::Car(int i)`](../../GT5/linux/test_tyrehook.cpp#L67)
- [`Car::w(int i)`](../../GT5/linux/test_tyrehook.cpp#L68)
- [`put_car(int n, bool wears, float mu = 1.35f)`](../../GT5/linux/test_tyrehook.cpp#L71)
- [`tick(int n, float speed, float slip, int locked = -1, float x = 0.0f)`](../../GT5/linux/test_tyrehook.cpp#L97)
- [`enter(int type, int online)`](../../GT5/linux/test_tyrehook.cpp#L130)
- [`sum()`](../../GT5/linux/test_tyrehook.cpp#L138): of the cars; what the race is, the test itself writes
- [`plain(int ticks, bool wears)`](../../GT5/linux/test_tyrehook.cpp#L145): The made-up game without us: what memory looks like after the same ticks.
- [`release(const char* name, unsigned addr, Layout l)`](../../GT5/linux/test_tyrehook.cpp#L152)
- [`main()`](../../GT5/linux/test_tyrehook.cpp#L316)

## test_tyres.cpp

[GT5/linux/test\_tyres.cpp](../../GT5/linux/test_tyres.cpp), 350 lines

What a tyre goes through (src/gt5\_tyre\_model.h) and the rubber on the road (src/gt5\_tyre\_road.h) without the game: a car as a point with four wheels that laps a made-up track at the limit of its grip, cold starts, stints, a locked wheel, rain, any length of step. g++ -std=c++17 -O2 test\_tyres.cpp && ./a.out \[folder for the traces as CSV\] Exit 0 = all right.

- [`check(bool ok, const char* what)`](../../GT5/linux/test_tyres.cpp#L17)
- [`Track::Track()`](../../GT5/linux/test_tyres.cpp#L33)
- [`speeds(const Car& c, float grip, float push)`](../../GT5/linux/test_tyres.cpp#L55): The speed at every metre of a lap at the limit, with so much grip on the four wheels.
- [`stint(const Car& c, const Drive& d, int laps, Road* road = nullptr, Trace* out = nullptr, ...)`](../../GT5/linux/test_tyres.cpp#L83)
- [`say(const char* what, const std::vector<Lap>& l)`](../../GT5/linux/test_tyres.cpp#L158)
- [`main(int argc, char** argv)`](../../GT5/linux/test_tyres.cpp#L167)

## test_unpack.cpp

[GT5/linux/test\_unpack.cpp](../../GT5/linux/test_unpack.cpp), 109 lines

The PC's unpacker (gt5\_inflate.h) and the two places where it takes the game's (gt5\_unpack.cpp), without the game. test\_unpack small streams made by hand, damaged ones, and the game's job and file calls on made-up memory test\_unpack \<file\> ... and the streams in a file made with zlib: count, then {size, packed size, crc32, packed bytes} Build: clang++ -std=c++17 -O2 -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_unpack.cpp. Exit 0 = all right.

- [`gt5_skincar_seen(const unsigned char*, size_t)`](../../GT5/linux/test_unpack.cpp#L10)
- [`gt5_setting_is(const char*, const char*)`](../../GT5/linux/test_unpack.cpp#L11)
- [`check(const char* what, bool ok, double v)`](../../GT5/linux/test_unpack.cpp#L13)
- [`crc(const uint8_t* p, size_t n)`](../../GT5/linux/test_unpack.cpp#L14)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/linux/test_unpack.cpp#L15)
- [`main(int argc, char** argv)`](../../GT5/linux/test_unpack.cpp#L17)

## test_volread.cpp

[GT5/linux/test\_volread.cpp](../../GT5/linux/test_volread.cpp), 555 lines

The reader of the game's car database (src/gt5\_volread.cpp) with what uses it (src/gt5\_carstats.cpp, src/gt5\_grip.cpp), on Linux and Windows: a made-up executable whose few functions look to the reader as the game's file functions do, each with a stand-in here, over a made-up volume with a small car database in it. So the reader finds the functions, starts its thread, lists the folders, reads and unpacks the files, and an engine swap reaches the row the game is given. No game, no window. Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include test\_volread.cpp ../src/gt5\_volread.cpp ../src/gt5\_carstats.cpp ../src/gt5\_grip.cpp Run: test\_volread a game whose functions aren't found: said in one line, nothing changes, and it ends test\_volread lists \<folder\> a first start with no mod

Settings: `GT5_GRIP_SPORTS`

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_volread.cpp#L51)
- [`ppu_register_function(uint64_t addr, void (*fn)(ppu_context*))`](../../GT5/linux/test_volread.cpp#L52)
- [`sys_heap_malloc(uint32_t, uint32_t n)`](../../GT5/linux/test_volread.cpp#L53)
- [`sys_heap_free(uint32_t, void*)`](../../GT5/linux/test_volread.cpp#L61)
- [`gt5_modfiles_count(void)`](../../GT5/linux/test_volread.cpp#L62)
- [`gt5_modfiles_sound(unsigned)`](../../GT5/linux/test_volread.cpp#L63)
- [`cellPad_race_pause_state(void)`](../../GT5/linux/test_volread.cpp#L72)
- [`gt5_race_view_age_ms(void)`](../../GT5/linux/test_volread.cpp#L73)
- [`cellPad_last_activity_ms(void)`](../../GT5/linux/test_volread.cpp#L74)
- [`cellPad_now_ms(void)`](../../GT5/linux/test_volread.cpp#L75)
- [`rsx_shader_prep_scan_guest(uint32_t, uint32_t, uint32_t*, uint32_t*, uint32_t*)`](../../GT5/linux/test_volread.cpp#L76)
- [`rsx_shader_prep_scan_unknown(uint64_t*, const char**)`](../../GT5/linux/test_volread.cpp#L77)
- [`rsx_shader_prep_lists_ready(void)`](../../GT5/linux/test_volread.cpp#L78)
- [`rsx_shader_prep_take_shds(uint32_t, uint32_t, uint32_t*, uint32_t*, uint32_t*, uint32_t*)`](../../GT5/linux/test_volread.cpp#L79)
- [`rsx_shader_prep_found_dir(uint32_t*, uint32_t*)`](../../GT5/linux/test_volread.cpp#L80)
- [`rsx_shader_prep_store_dir(uint32_t*)`](../../GT5/linux/test_volread.cpp#L81)
- [`rsx_shader_prep_found_flush(void)`](../../GT5/linux/test_volread.cpp#L82)
- [`rsx_shader_prep_found_coverage(void)`](../../GT5/linux/test_volread.cpp#L83)
- [`lifted(uint32_t code, Fn f)`](../../GT5/linux/test_volread.cpp#L87)
- [`rd32(uint32_t a)`](../../GT5/linux/test_volread.cpp#L88)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/linux/test_volread.cpp#L89)
- [`check(const std::string& what, bool good)`](../../GT5/linux/test_volread.cpp#L91)
- [`text_of(const fs::path& p)`](../../GT5/linux/test_volread.cpp#L92)
- [`call_opd(uint32_t opd, ppu_context* c)`](../../GT5/linux/test_volread.cpp#L95): A call by descriptor, as the lifted code does it: the first word is the code, and what is registered for it runs.
- [`sys_ppu_thread_create(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L102)
- [`put16(uint8_t* p, int v)`](../../GT5/linux/test_volread.cpp#L120)
- [`put32(uint8_t* p, uint32_t v)`](../../GT5/linux/test_volread.cpp#L121)
- [`w32(Bytes* f, uint32_t v)`](../../GT5/linux/test_volread.cpp#L122)
- [`table(const std::vector<std::pair<uint32_t, Bytes>>& rows)`](../../GT5/linux/test_volread.cpp#L123)
- [`labels(const std::vector<std::pair<std::string, uint32_t>>& l)`](../../GT5/linux/test_volread.cpp#L131)
- [`str(const std::string& t)`](../../GT5/linux/test_volread.cpp#L143)
- [`strings()`](../../GT5/linux/test_volread.cpp#L144)
- [`put_file(const std::string& path, const Bytes& f, bool packed)`](../../GT5/linux/test_volread.cpp#L153): packed: {C5EEF7FF, minus its size, little-endian}, then here the file with every byte turned around (the game's own is zlib's).
- [`engine(const Made& c)`](../../GT5/linux/test_volread.cpp#L173)
- [`chassis(const Made& c)`](../../GT5/linux/test_volread.cpp#L182)
- [`drivetrain(const Made& c)`](../../GT5/linux/test_volread.cpp#L183)
- [`gear(const Made& c, int kind)`](../../GT5/linux/test_volread.cpp#L184)
- [`tyres(int grip)`](../../GT5/linux/test_volread.cpp#L185)
- [`car_id(int i)`](../../GT5/linux/test_volread.cpp#L186)
- [`make_volume()`](../../GT5/linux/test_volread.cpp#L187)
- [`path_at(uint32_t a)`](../../GT5/linux/test_volread.cpp#L224)
- [`fo_ctor(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L225)
- [`fo_dtor(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L226)
- [`fo_open(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L227): r3 stays: the request
- [`fo_close(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L228)
- [`device_opens(uint32_t file, uint32_t frame)`](../../GT5/linux/test_volread.cpp#L230): Opening for reading goes through the volume's device: its slot 34, which asks slot 60 whether the file is to be copied to the hard disk.
- [`dev_ask(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L239): the game's own answer: copy it
- [`dev_open(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L240)
- [`run_list(void* p)`](../../GT5/linux/test_volread.cpp#L246): (reached by a tail call, as lifted code does it)
- [`fo_run(ppu_context*)`](../../GT5/linux/test_volread.cpp#L273)
- [`load(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L275): load(result, path, 0, {buffer, capacity}, range, 0)
- [`unpack(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L286)
- [`unpack_end(ppu_context* c)`](../../GT5/linux/test_volread.cpp#L294)
- [`not_called(ppu_context*)`](../../GT5/linux/test_volread.cpp#L295)
- [`op(uint32_t w)`](../../GT5/linux/test_volread.cpp#L299)
- [`bl(uint32_t to)`](../../GT5/linux/test_volread.cpp#L300)
- [`name_and_vtable(const char* name, uint32_t at, uint32_t vt)`](../../GT5/linux/test_volread.cpp#L302)
- [`opd(uint32_t code, uint32_t toc)`](../../GT5/linux/test_volread.cpp#L310)
- [`add(uint32_t code, Fn f)`](../../GT5/linux/test_volread.cpp#L311)
- [`make_program(bool whole)`](../../GT5/linux/test_volread.cpp#L317)
- [`in_memory(const std::string& name)`](../../GT5/linux/test_volread.cpp#L344)
- [`row(const std::string& name, uint32_t id, const Bytes& own, bool by_index = false, ...)`](../../GT5/linux/test_volread.cpp#L356)
- [`wait_for(const std::function<bool()>& f, int ms = 20000)`](../../GT5/linux/test_volread.cpp#L366)
- [`ms_since(std::chrono::steady_clock::time_point t)`](../../GT5/linux/test_volread.cpp#L371)
- [`start()`](../../GT5/linux/test_volread.cpp#L372)
- [`ended(const char* p)`](../../GT5/linux/test_volread.cpp#L373)
- [`lists()`](../../GT5/linux/test_volread.cpp#L376)
- [`again()`](../../GT5/linux/test_volread.cpp#L393)
- [`swap()`](../../GT5/linux/test_volread.cpp#L422)
- [`grip()`](../../GT5/linux/test_volread.cpp#L452)
- [`none()`](../../GT5/linux/test_volread.cpp#L474)
- [`be(const uint8_t* p, int n)`](../../GT5/linux/test_volread.cpp#L482)
- [`find(const char* elf)`](../../GT5/linux/test_volread.cpp#L484): A game's own program: every address a branch goes to is taken as a function's start, as the lifter does; nothing of it runs.
- [`main(int argc, char** argv)`](../../GT5/linux/test_volread.cpp#L522)

## test_wet.cpp

[GT5/linux/test\_wet.cpp](../../GT5/linux/test_wet.cpp), 351 lines

"Puddles and wet roads" (src/gt5\_wet\_rule.h, src/gt5\_wet.cpp) without the game: a made-up track of triangles as they lie in the game's memory, wheels rolling round it, and the water of a race from the first drop to a dry road. Then the hooks with all of it in a made-up memory, and what they tell the renderer.

Build: clang++ -std=c++20 -I../src -I\<runtime\>/runtime/ppu -I\<runtime\>/include -I\<runtime\>/libs/video test\_wet.cpp -lpthread

- [`ps3_on_loaded(void (*fn)(void))`](../../GT5/linux/test_wet.cpp#L18)
- [`gt5_ppu_hook_in_build(const char*, unsigned*, int*)`](../../GT5/linux/test_wet.cpp#L19)
- [`gt5_setting_bool(const char*, int)`](../../GT5/linux/test_wet.cpp#L20)
- [`gt5_settings_on_change(const char*, void (*)(const char*, const char*, const char*, void*), void*)`](../../GT5/linux/test_wet.cpp#L21)
- [`rsx_wet_set(const rsx_wet_now* n)`](../../GT5/linux/test_wet.cpp#L22)
- [`rsx_wet_map(const u8* m)`](../../GT5/linux/test_wet.cpp#L23)
- [`rsx_wet_noise(u8* m)`](../../GT5/linux/test_wet.cpp#L24)
- [`check(const char* what, bool ok, const std::string& got =)`](../../GT5/linux/test_wet.cpp#L27)
- [`f(double a, double b = 0, double c = 0)`](../../GT5/linux/test_wet.cpp#L34)
- [`w32(std::vector<uint8_t>& o, uint32_t v)`](../../GT5/linux/test_wet.cpp#L36)
- [`wf(std::vector<uint8_t>& o, float v)`](../../GT5/linux/test_wet.cpp#L37)
- [`height(float x, float z)`](../../GT5/linux/test_wet.cpp#L41): A straight road along z, 14 m wide, falling 2 % to both sides and 4 % along it from z = 300 on; grass beside it rises like a bank, so the gutters are low. At z = 100 the road has a dip of 6 cm, 12 m long.
- [`road()`](../../GT5/linux/test_wet.cpp#L50)
- [`ground()`](../../GT5/linux/test_wet.cpp#L71)
- [`wheels()`](../../GT5/linux/test_wet.cpp#L127)
- [`water()`](../../GT5/linux/test_wet.cpp#L154)
- [`p32(uint32_t a, uint32_t v)`](../../GT5/linux/test_wet.cpp#L220)
- [`pf(uint32_t a, float v)`](../../GT5/linux/test_wet.cpp#L221)
- [`step(uint32_t weather, float line, float off, float rain, float clouds)`](../../GT5/linux/test_wet.cpp#L224)
- [`until(bool (*ok)())`](../../GT5/linux/test_wet.cpp#L235)
- [`course(float* cover)`](../../GT5/linux/test_wet.cpp#L236)
- [`hooks()`](../../GT5/linux/test_wet.cpp#L238)
- [`main()`](../../GT5/linux/test_wet.cpp#L342)

## thread_stack.c

[GT5/linux/thread\_stack.c](../../GT5/linux/thread_stack.c), 84 lines

Linux only: thread stacks that are too small for this program get a second try with a bigger one.

GT5's per-thread data (static TLS) is large, so glibc's smallest thread stack in this program is about 344 KiB. A library that asks for less gets EINVAL from pthread\_create. SDL 2.30.0's PulseAudio hotplug thread asks for 256 KiB and then waits forever for a thread that never started, so the game stayed on a black screen at start with sound through PulseAudio or PipeWire (GitHub \#20; found by melroy89, SDL fixed it in 2.30.12).

In the log: `[threads]`

- [`gt5_thread_begin(void* p)`](../../GT5/linux/thread_stack.c#L25)
- [`gt5_create(gt5_create_fn fn, pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), ...)`](../../GT5/linux/thread_stack.c#L35)

## play.sh

[GT5/play.sh](../../GT5/play.sh), 263 lines

Gran Turismo 5 recomp on Linux: the game with your files in this folder (what play.bat does on Windows). Build it first with setup.sh in the folder above. bash GT5/play.sh bash GT5/play.sh deck the Steam Deck settings (below; or GT5\_PRESET=deck, which bash setup.sh --deck puts in GT5/settings.sh) bash GT5/play.sh settings the settings (GT5/linux/settings\_menu.py; it writes GT5/settings.sh) bash GT5/play.sh sync the save on several PCs, through a folder they share (GT5/scripts/save\_sync.py) bash GT5/play.sh swap any car's engine in any other car (GT5/scripts/engine\_swap.py) bash GT5/play.sh steam the game in Steam's list, with pictures; "steam off" takes it out (GT5/scripts/steam\_add.py) Keyboard while no controller is connected: Z = Cross (OK) X = Circle A = Square S = Triangle Q/W = L1/R1 1/2 = L2/R2 arrows = D-pad Enter = Start Tab = Select Esc = quit

In the log: `[smaa]`

## setup.sh

[setup.sh](../../setup.sh), 419 lines

Set up and build GT5 Recomp on Linux with one command. Run it from the gt5-recomp folder: bash setup.sh Run it as often as you like; it does whatever is still to do. It checks the tools (and with --install-deps installs the missing ones through your package manager, asking for your password), fetches and patches ps3recomp, makes the Python environment, then checks your game files and says exactly what's missing or wrong. When everything is in place it generates the game code from your EBOOT.elf and builds GT5/build-linux/gt5 (the first time takes 20 to 60 minutes). Then play with bash GT5/play.sh. --no-build stops after the checks.

- [`ok()`](../../setup.sh#L70)
- [`todo()`](../../setup.sh#L71)
- [`stop()`](../../setup.sh#L72)
- [`have()`](../../setup.sh#L73)
- [`deck_line()`](../../setup.sh#L82): --deck / --deck off: "export GT5\_PRESET=deck" in GT5/settings.sh, or out of it again; the file's other lines stay.
- [`deck_write()`](../../setup.sh#L83)
- [`deck_first()`](../../setup.sh#L94): After a build on a Steam Deck (LCD "Jupiter", OLED "Galileo"): on, once, unless the player has chosen already.
- [`cpu_has()`](../../setup.sh#L131)
- [`check_tool()`](../../setup.sh#L176)
