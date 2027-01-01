# Scripts

Setting up, building, saves, mods, looking into the game. 232 files, 2395 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [comment\_guard.py](#comment_guardpy) | Takes "paste this command" malware out of comments (.github/workflows/comment-guard.yml runs it). |
| [gen\_lang.py](#gen_langpy) | The in-game menu's translations. |
| [settings\_menu.py](#settings_menupy) | The settings of GT5 Recomp on Linux and the Steam Deck, in a terminal: the launcher's and the F1 menu's rows. |
| [abroute.ps1](#abrouteps1) | Same route under several settings, muted and behind other windows |
| [activity.ps1](#activityps1) | Short muted run, sampling guest thread stacks: activity.ps1 -Tag ac -At 35 -Seconds 75 -Blocks 1 \[-Tids 15,16,...\] |
| [adcgrep.py](#adcgreppy) | Find a symbol across dumped scripts and show the symbols around it: adcgrep.py \<word\> \[width\] |
| [adcstr.py](#adcstrpy) | Print a dumped script's symbol strings: adcstr.py \<name part\> \[start\] \[length\] |
| [add\_dlss.ps1](#add_dlssps1) | NVIDIA DLSS for this PC's game, on a PC with an NVIDIA RTX card. |
| [add\_esrgan.ps1](#add_esrganps1) | Real-ESRGAN for the launcher's HD pack maker (Mods page, "Upscaler"). The pack maker works without it (its built-in upscaler needs nothing) |
| [add\_fsr.ps1](#add_fsrps1) | AMD FSR for this PC's game: FSR 3 frame generation and, with Direct3D 12, FSR's anti-aliasing and upscaling. |
| [add\_texpack.ps1](#add_texpackps1) | A texture pack from a zip, into GT5\\textures\\replace\\\<name\> (the launcher's Mods page: Install a texture pack). |
| [add\_texpack.py](#add_texpackpy) | A texture pack into GT5/textures/replace, on Linux (setup.sh --textures calls it; on Windows: add\_texpack.ps1). |
| [add\_vulkan.ps1](#add_vulkanps1) | The Vulkan renderer in this PC's gt5.exe. setup.ps1 (so the installer) and update.ps1 run it with -Prepare before they build the game, so the game is built ... |
| [add\_xess.ps1](#add_xessps1) | Intel XeSS for this PC's game: upscaling and anti-aliasing with Direct3D 12, on any graphics card that can run the game with it. |
| [addon\_common.ps1](#addon_commonps1) | What the add scripts (add\_vulkan.ps1, add\_fsr.ps1, add\_dlss.ps1, add\_xess.ps1) share, and the one progress format they all print. They dot-source it |
| [audioab.ps1](#audioabps1) | Short runs comparing audio settings: audioab.ps1 -Prefix ab -Seconds 50 -Count 3 -Env @{AUDIO\_EXTRA\_LEAD="0"} Prints the silent % of each 5 s of mixed audio. |
| [audiochannels.py](#audiochannelspy) | Which channel of a surround capture carries what (no ears needed): |
| [audiocheck.py](#audiocheckpy) | Look for clicks and clipping in a captured run: audiocheck.py \<f32\> \<from sec\> \<to sec\> \[--out spectrogram.png\] |
| [audiocmd.ps1](#audiocmdps1) | Short muted run, saving the sound command area several times: audiocmd.ps1 -Tag ac -Blocks 1 \[-At 45\] \[-Seconds 70\] |
| [audiojob.ps1](#audiojobps1) | Short muted run, dumping the sound job lists: audiojob.ps1 -Tag aj -Blocks 1 \[-At 38\] \[-Seconds 62\] |
| [audiolevel.py](#audiolevelpy) | Levels of an AUDIO\_WAV capture: audiolevel.py \<file.f32\> \[--ch 2\|6\|8\] \[--wav out.wav\] \[--rate 48000\] |
| [audiolive.ps1](#audioliveps1) | Short muted run that looks at the audio threads while it plays: audiolive.ps1 -Tag al \[-At 35\] \[-Seconds 60\] \[-Env @{}\] |
| [audiomem.ps1](#audiomemps1) | Short muted run, dumping the sound library's state: audiomem.ps1 -Tag am -At 35 -Seconds 62 -Blocks 1 |
| [audiopeak.ps1](#audiopeakps1) | The Windows peak meter for gt5.exe's own audio session: audiopeak.ps1 -At 60 -Seconds 15 Reads what actually reaches the output device from this process ... |
| [audioprobe.ps1](#audioprobeps1) | Short muted run with audioprobe.py alongside: audioprobe.ps1 -Tag ap -Blocks 1 \[-Wait 10\] \[-Sec 30\] \[-Seconds 55\] |
| [audioprobe.py](#audioprobepy) | Per-second activity of the sound buffers in a running gt5.exe: audioprobe.py --sec 20 \[--wait 12\] --out f |
| [audiorms.py](#audiormspy) | RMS and peak of a captured mix per N seconds: audiorms.py \<f32\> \[--step 5\] |
| [audiowatch.ps1](#audiowatchps1) | Short muted run, logging changes to the sound library's records: audiowatch.ps1 -Tag aw -Blocks 1 \[-Wait 10\] \[-Sec 25\] \[-Seconds 50\] |
| [autodrive.ps1](#autodriveps1) | Drive a fresh gt5.exe through PAD\_FILE, with generous waits, to Arcade's pre-race screen and, with -Race, on into the race with the accelerator held |
| [build\_run.ps1](#build_runps1) | Runs the build for build.cmd (inside its Visual Studio environment) and recovers from a crashed or damaged compile, which heavy parallel builds do now and ... |
| [car\_example.py](#car_examplepy) | The example of an own car: a small made-up coupe, drawn by this script and nothing else. It stands for no real car. |
| [car\_goals.py](#car_goalspy) | Goals for the garage, each with a prize. |
| [car\_model.py](#car_modelpy) | A car model of the player's own, made into the game's car model files. |
| [car\_picture.py](#car_picturepy) | The small picture of an own car for the menus, drawn from its body.glb when its folder has no thumb.png. |
| [car\_share.py](#car_sharepy) | Send a car from your garage to a friend, and put the cars friends send you into your garage. |
| [career\_card.py](#career_cardpy) | What the career card shows, read from the save: nothing is changed, so the game may be running. |
| [career\_cup.py](#career_cuppy) | Championships of one's own: a name, a car, the rivals' cars, up to twelve races, points; to drive, to keep and to share. |
| [career\_licence.py](#career_licencepy) | Licence tests and missions of one's own: a car, a track, a time or a place for each medal; to drive, to keep and to share. |
| [career\_race.py](#career_racepy) | Races that follow one another in GT Mode: rivals, a run with one car, the Nurburgring in traffic. |
| [career\_rivals.py](#career_rivalspy) | The twelve rivals of career\_race.py: who they are, how they drive, what they drive and what they say. Data only. |
| [career\_season.py](#career_seasonpy) | A racing career of its own: seasons, a table, teams, sponsors and rivals who remember the player. |
| [career\_season\_data.py](#career_season_datapy) | What the racing career (career\_season\_rules.py) is made of: the classes, the tracks, the drivers, the teams and the sponsors. Data only. |
| [career\_season\_rules.py](#career_season_rulespy) | The rules of the racing career, without a file, without the game and without the launcher (career\_season.py has those). |
| [career\_season\_words.py](#career_season_wordspy) | Every word of the racing career: what the drivers say, what the sponsors wish, what happened. Each text in the order of LANGS |
| [career\_tool.py](#career_toolpy) | The career outside the game: the used car lot (which cars it has today and on the next days), moving the game's day on, New Game+ (a new career that keeps the ... |
| [carfps.py](#carfpspy) | Frame rate on the car screen under one setting, by fixed timings rather than by reading the screen: carfps.py \<tag\> \[NAME=VALUE ...\] |
| [copy\_vcrt.ps1](#copy_vcrtps1) | Puts Microsoft's Visual C++ runtime files beside gt5.exe after a good build (build\_run.ps1 runs it) |
| [course\_tracks.py](#course_trackspy) | List, share and edit the tracks made in GT5's Course Maker. |
| [cpu\_level.ps1](#cpu_levelps1) | Prints the processor level the game code is built for on this PC (GT5\_CPU in GT5\\CMakeLists.txt): avx2 AVX2, FMA, BMI1, BMI2, MOVBE, LZCNT, POPCNT |
| [cpusample.ps1](#cpusampleps1) | Per-thread CPU over a window of a running gt5.exe: cpusample.ps1 -At 50 -Window 5 -Log \<run .err file\> Prints each busy host thread's share of one core, with ... |
| [cubemips.py](#cubemipspy) | Do the reflection cube's mip rows change? cubemips.py \<surface dump dir\> |
| [dbg\_adc.py](#dbg_adcpy) | Temporary: dump each Adhoc script to analysis/adc/ as func\_00B866DC loads it. |
| [dbg\_modlist.py](#dbg_modlistpy) | Temporary: trace the walk of the script module list in func\_00B835A4 (chunk 030). |
| [dbg\_native.py](#dbg_nativepy) | Temporary: log script function and native calls by name. Undo with dbg\_trace.py --clean. |
| [dbg\_throw.py](#dbg_throwpy) | Temporary: log each C++ throw (func\_00D20138 = \_\_cxa\_throw). Undo with dbg\_trace.py --clean. |
| [dbg\_trace.py](#dbg_tracepy) | Temporary call trace of lifted functions: prints r3/r4 after every call inside them. |
| [demosheet.py](#demosheetpy) | Skip to the attract demo and keep small pictures of it: demosheet.py \<name\> \[count\] \[gap s\] \[start s\] |
| [disc\_copies.ps1](#disc_copiesps1) | Runs disc\_copies.py with the port's own Python, for the launcher (? \> Folders \> Free up space). |
| [disc\_copies.py](#disc_copiespy) | What an install holds that the port no longer needs: first of all the game's second copy of itself (GT5/hdd0/game/\<ID\>/USRDIR/PDIPFS), up to 8 GB. |
| [downloads\_table.py](#downloads_tablepy) | The table of what the install and its add-ons download, made from the scripts themselves. |
| [drawcounts.py](#drawcountspy) | Draws per frame from a RSX\_DRAW\_CSV log, runs of equal counts collapsed: drawcounts.py \<csv\> |
| [drawframe.py](#drawframepy) | Show one frame's draws from a RSX\_DRAW\_CSV log: drawframe.py \<csv\> \<frame\> |
| [drawgroups.py](#drawgroupspy) | One captured frame's draws grouped by pipeline: drawgroups.py \<csv\> \[--frame N\] \[--surf 0x1980000\] \[--top K\] |
| [drawshader.py](#drawshaderpy) | Print the shader of a capture's biggest scene draw: drawshader.py \<tag\> \[--surf 0x1980000\] \[--rank 0\] \[--match text\] |
| [drive.ps1](#driveps1) | Drive a running gt5.exe by hand: send a press through PAD\_FILE, wait, show the newest frame. |
| [dxt1view.py](#dxt1viewpy) | Show a raw DXT1 level as an image, from each block's first colour: dxt1view.py \<raw\> \<w\> \<h\> \<out.png\> \[--be\] |
| [encode\_replays.ps1](#encode_replaysps1) | A recording's pictures (the folders of PNG frames the in-game video recorder makes, GT5\_REC\_KEY) into a video file, with the FFmpeg this install already has. |
| [engine\_swap.py](#engine_swappy) | Any car's engine in any other car, in a terminal: what the launcher's Engine swaps window does, for Linux and the Steam Deck. |
| [fencewatch.py](#fencewatchpy) | Readable timeline of the frame fence in a running gt5.exe: fencewatch.py \<gwatch output\> \[--every s\] |
| [fetch\_file.ps1](#fetch_fileps1) | A download that goes on where it stopped, for get-git.ps1, get-python.ps1, get-ffmpeg.ps1 and get-toolchain.ps1. They dot-source it and call Get-File. |
| [fifofind.py](#fifofindpy) | Walk RSX commands in a saved FIFO dump and list label writes: fifofind.py \<file\> \<io of first byte, hex\> |
| [filter\_functions.py](#filter_functionspy) | Keep only find\_functions.py results that start in executable sections. |
| [find\_setjmp.py](#find_setjmppy) | Locate the guest libc setjmp/longjmp and their call sites by instruction shape. |
| [fix\_game\_files.ps1](#fix_game_filesps1) | Checks the game's data in GT5\\vfs\\PS3\_GAME before a build or a run, and puts split files back together. |
| [fix\_spu\_access.ps1](#fix_spu_accessps1) | Gives GT5\\spu (the compiled SPU code) this install's normal permissions again when it has a closed list. |
| [fnat.py](#fnatpy) | Which lifted function holds a return address, and who calls a function: fnat.py 008FA0BC \[--callers 008F9DE8\] |
| [fpscmp.py](#fpscmppy) | Frame rate against draw count over a run, for comparing builds: fpscmp.py \<tag\> \[\<tag\> ...\] \[--from n\] |
| [framekeep.py](#framekeeppy) | Keep only the newest frame dumps of a running game: framekeep.py \<dir\> \<seconds\> |
| [ftblocks.py](#ftblockspy) | Real frame rate across a LD\_FRAME\_TRACE run: ftblocks.py \<err log\> |
| [ftsum.py](#ftsumpy) | Summarize a LD\_FRAME\_TRACE run: ftsum.py \<err log\> \[--tail n\] |
| [game\_version.ps1](#game_versionps1) | Takes the game to the version you choose: the disc's 1.00 or any official update up to 2.17 (the Master Mod needs exactly 2.11). |
| [game\_version.py](#game_versionpy) | Game updates and the GT5 Master Mod for the Linux build (setup.sh runs it): |
| [ghostrace.py](#ghostracepy) | The laps "Race the ghosts" shows (GT5\_GHOST\_RACE): files in GT5\\ghostrace, one for each ghost lap. |
| [ghosts.py](#ghostspy) | List, share and add GT5 ghost laps (the one-lap ghosts Time Trial saves). |
| [gmem.py](#gmempy) | Read guest memory of a running gt5.exe by pointer chains: gmem.py "name=\*186E860" "dump name+0,256" ... |
| [gp.py](#gppy) | Drive a running test game by hand and look at it: gp.py \<button\>\[\*n\] ... \[--wait s\] \[--snap name\] \[--tag lp\] \[--full\] |
| [gsample.py](#gsamplepy) | Sample guest call stacks of chosen threads from a live gt5.exe: gsample.py --tid 18,28 \[--n 2000\] \[--ms 2\] \[--depth 5\] |
| [gstack.py](#gstackpy) | Guest call stacks of a running gt5.exe, read from outside: gstack.py \[--depth N\] \[--tid a,b\] \[--mem ea,len ...\] |
| [gvar.py](#gvarpy) | Read host variables of a running gt5.exe by symbol name: gvar.py s\_fifo\_getoff s\_stop\_ea:8 \[--watch n gap\] |
| [gwatch.py](#gwatchpy) | Log changes to guest memory of a running gt5.exe, polled from outside: gwatch.py --out file --sec 30 \[--wait 12\] EA,LEN \[EA,LEN ...\] (hex). |
| [handbook.py](#handbookpy) | The handbook for modders: every source file of the port and every function in it, made from the source's own comments. |
| [hle\_coverage.py](#hle_coveragepy) | Which of the title's firmware imports have an HLE handler in the generated table? |
| [hoststack.py](#hoststackpy) | Host call stacks of a running gt5.exe, from outside: hoststack.py \[--depth N\] \[--name text\] \[--all\] |
| [idlefps.ps1](#idlefpsps1) | Frame rate on the first dialog with no dumps or input, under several settings, muted and behind other windows |
| [install\_mod.ps1](#install_modps1) | Installs (or removes) a GT5 game mod that comes as a zip of PDIPFS files, such as the GT5 Master Mod |
| [install\_pkg.ps1](#install_pkgps1) | Installs GT5 game updates and DLC from their .pkg files, for the port, by itself (no RPCS3) |
| [joblist.py](#joblistpy) | List GPUSyncArray jobs from gmem.py dumps: joblist.py \<lists.bin\> \<lists ea\> \<jobs.bin\> \<jobs ea\> \<list ea\> \[--find ea\] |
| [jobs\_plan.ps1](#jobs_planps1) | The build's job counts when the lifted PPU files have a job pool of their own (GT5\_HEAVY\_JOBS, opt-in; GT5\\CMakeLists.txt). Prints "\<jobs\> \<heavy\>" |
| [jobsegs.py](#jobsegspy) | State of each GPUSyncArray job's command segment in a running gt5.exe: jobsegs.py \<list ea, hex\> |
| [jobtime.py](#jobtimepy) | Audio job timing from a run with SPU\_ORDER set: jobtime.py \<err log\> \[from sec\] \[to sec\] |
| [kcalls.py](#kcallspy) | Which win32u and ntdll calls a prof.ps1 capture sits in, for its busiest renderer thread: kcalls.py \<prof.txt\> \[--tid n\] |
| [keep\_times.py](#keep_timespy) | A re-lift that writes a file again with the same text gives it back its old time. |
| [labelcmds.py](#labelcmdspy) | Find RSX semaphore commands that write given labels, in dumps saved by gmem.py: labelcmds.py \<file\> \<ea, hex\> \[low hex\] \[high hex\] |
| [lap\_lines.py](#lap_linespy) | The laps the game kept for the lap comparison (GT5\_LAP\_LINES, src/gt5\_lapline.cpp): what is there, and one more from a friend. |
| [lastwaits.py](#lastwaitspy) | Each thread's last lwcond wait, from a run with PS3\_LWC\_BT=0: lastwaits.py \<err log\> \[tid ...\] |
| [lift\_spu\_jobs.py](#lift_spu_jobspy) | Lift every captured raw SPU image and regenerate src/gen/spu\_jobs.c. |
| [lift\_stamp.py](#lift_stamppy) | Fingerprint of everything the generated code is made from, so an update knows when to re-lift. |
| [linux\_check.py](#linux_checkpy) | The kinds of Linux build break seen so far, found without a Linux PC, a compiler or the game. |
| [linux\_settings\_gen.py](#linux_settings_genpy) | The table of the Linux settings program (GT5/linux/settings\_menu.py), made from the one list of the settings (GT5/config/settings.toml, settings\_gen.py) as the ... |
| [liveplay.ps1](#liveplayps1) | Start the game muted and behind other windows for driving by hand with gp.py: liveplay.ps1 -Tag lp -Seconds 1800 Frames land in analysis\\frames\_\<Tag\> |
| [livery\_car.py](#livery_carpy) | A car that can wear a livery, made on the player's PC from the player's own disc. |
| [look\_spirv.py](#look_spirvpy) | The Vulkan renderer's shaders for the finished picture as SPIR-V words. GT5/src/menu/gt5\_look\_spirv.h from the shader text in gt5\_look\_dx12.cpp |
| [mainstack.ps1](#mainstackps1) | Short muted run, sampling the main thread: mainstack.ps1 -Tag ms -Blocks 1 \[-At 45\] \[-Seconds 65\] |
| [master\_mod.ps1](#master_modps1) | The GT5 Master Mod (by Nenkai and ddm, https://gt5mm.gt-mod.site/) in one step. The launcher's Help \> Master Mod runs it; by hand |
| [methodfind.py](#methodfindpy) | Tally arguments of an RSX method in a gmem.py dump: methodfind.py \<file\> \<ea hex\> \<method hex\> \[method hex ...\] |
| [mod\_profile.py](#mod_profilepy) | Mod profiles and the race code: which of the mods that are on change a race, as one short code two players compare before a LAN race, and named sets of mods to ... |
| [mod\_tool.py](#mod_toolpy) | The mods in GT5/mods: what each one does on this copy of the game, and mods as zip files to share. |
| [mods.py](#modspy) | Collect the game-code mods in GT5/mods into the lifter's --insn-patches file and their switches. |
| [mods\_table.py](#mods_tablepy) | The list of the mods in docs/MODS-AND-SAVES.md, made from the texts on the launcher's cards. |
| [move\_install.ps1](#move_installps1) | Runs move\_install.py with the port's own Python, for the launcher (Help \> Move the install...). |
| [move\_install.py](#move_installpy) | Move the whole install to another folder or drive, in two steps the player decides on one by one. |
| [moviecmp.py](#moviecmppy) | Are the pictures the game decoded the same as an independent decode of the same stream? |
| [moviefind.py](#moviefindpy) | Find a displayed frame in the movie stream by an independent decode: moviefind.py \<stream\> \<shot.png\> \<out.png\> \[x0 y0 x1 y1\] |
| [moviefull.ps1](#moviefullps1) | Whole movie with no input, muted and behind other windows: moviefull.ps1 -Tag mf -Seconds 460 |
| [moviemem.ps1](#moviememps1) | Muted movie run, then read guest memory from outside at set times: moviemem.ps1 -Tag mm -At 90,120 -Seconds 130 -Args2 @("x=\*628C06C0","dump x,32") |
| [moviesnap.ps1](#moviesnapps1) | Muted run with movies on, snapshots of every guest thread's stack and guest memory |
| [native\_by\_name.py](#native_by_namepy) | Which native is registered under a script name? native\_by\_name.py WaitAdvertiseEnd ... |
| [native\_name.py](#native_namepy) | What script-visible name is a native function registered under? native\_name.py 00747C28 ... |
| [ntwaits.py](#ntwaitspy) | Which ntdll calls a prof.ps1 capture sits in, per thread: ntwaits.py \<prof.txt\> \[--threads N\] \[--log err\] |
| [opdrefs.py](#opdrefspy) | Where a function's address is stored: opdrefs.py \<hex addr\>... lists OPDs naming it and the vtable slots naming each OPD. |
| [open\_roof.py](#open_roofpy) | Open roofs: lets a convertible drive with its roof down. |
| [own\_folder.ps1](#own_folderps1) | An install folder that was copied or moved by hand: what names the folder it came from names this one again. . GT5\\scripts\\own\_folder.ps1 |
| [padsim.py](#padsimpy) | Feed made-up DualSense reports through the real parser and check what the game receives. |
| [pamfscan.py](#pamfscanpy) | Walk a dumped PAMF section stream (DMUX\_DUMP): pamfscan.py \<file\> \[--every n\] |
| [pc\_check.py](#pc_checkpy) | Does every processor of this PC give the same answer? |
| [peek.ps1](#peekps1) | Read a running gt5.exe from outside: the guest registers of a spinning host thread, and guest memory. peek.ps1 -Thread 38916 -Ea 0x60000000,64 |
| [pgo\_linux.sh](#pgo_linuxsh) | Profile-guided build of the Linux game (clang), optional |
| [ppm2png.py](#ppm2pngpy) | Convert frame dumps to PNG and report how much of each is non-black: ppm2png.py \<dir\> |
| [ppu\_cold.py](#ppu_coldpy) | Headers that mark the lifted PPU functions no profile saw run as optnone (GT5\_PPU\_HOT\_LIST, opt-in). |
| [ppu\_hot\_list.py](#ppu_hot_listpy) | Make ppu\_hot.txt: which functions of the game a race keeps busy, for ppu\_opt.py to place side by side. |
| [ppu\_native\_patch.py](#ppu_native_patchpy) | Switch native functions in for lifted PPU functions at build time (no re-lift). |
| [ppu\_opt.cpp](#ppu_optcpp) | Scripts/ppu\_opt.py as a program. The same text, byte for byte, in seconds instead of minutes. |
| [ppu\_opt.py](#ppu_optpy) | Rewrite the lifted game code so the compiler can keep the game's registers in the PC's own (GT5\_PPU\_FAST). |
| [ppu\_opt\_check.py](#ppu_opt_checkpy) | Is scripts/ppu\_opt.cpp still the same as the Python files it follows? (for developers) |
| [probe\_chunk.ps1](#probe_chunkps1) | Compile the largest lifted chunk alone and report its time and peak memory, to size -j. |
| [prof.ps1](#profps1) | Sampling profiler for a running gt5.exe: prof.ps1 -At 130 -Seconds 10 -Out logs\\prof\_a.txt Suspends each thread briefly, records where it is, and writes "tid ... |
| [proflines.py](#proflinespy) | Hot source lines of one thread in a prof.ps1 capture: proflines.py \<prof.txt\> \<host tid\> \[--top N\] \[--context K\] |
| [profsym.py](#profsympy) | Name a prof.ps1 capture: profsym.py \<prof.txt\> \[--threads N\] \[--top M\] \[--log \<run .err\>\] |
| [psp\_cars.py](#psp_carspy) | The cars brought over from a PSP (the game's garage for Arcade Mode), and into GT Mode with them. |
| [race\_maker.py](#race_makerpy) | Races of your own for GT5's A-Spec career, made from a small race description. |
| [racefps.py](#racefpspy) | Frame rate against draw load in a run's race: racefps.py \<err log\> ... \[--last n\] |
| [raceprof.ps1](#raceprofps1) | A race test with a CPU profile of its middle: raceprof.ps1 -Tag x \[-Env @{...}\] \[-ProfSeconds 25\] Starts racerun.ps1 hidden (muted, behind windows), waits ... |
| [racerun.ps1](#racerunps1) | One full test: run gt5.exe, follow its screen to a race with screendrive.py, sample it with prof.ps1. |
| [racesample.ps1](#racesampleps1) | Start a race test, wait for the race, then sample guest threads: racesample.ps1 -Tag x -Tids 18,28 \[-Wait 15\] |
| [rawview.py](#rawviewpy) | Turn raw guest frame dumps into PNGs: rawview.py \<file\> \<out.png\> \<w\> \<h\> \<rgba\|argb\|y\> \[--stride n\] \[--scale n\] |
| [rebuild.ps1](#rebuildps1) | Rebuild gt5.exe, optionally re-lifting first: rebuild.ps1 \[-Lift\] \[-Jobs 10\] |
| [relift.ps1](#reliftps1) | One command for a full lift: functions, PPU C++, setjmp patch, NID table, SPU images. Run from anywhere; generated/ and spu/ are rebuilt wholesale. |
| [relift.sh](#reliftsh) | Linux version of relift.ps1: one command for a full lift (functions, PPU C++, setjmp patch, NID table, SPU images), made from your own GT5/input/EBOOT.elf. |
| [renderer\_parity.py](#renderer_paritypy) | Every launcher / F1 setting against the three ways the game draws (DirectX 12, Vulkan on Windows, Vulkan on Linux) |
| [ringlog.py](#ringlogpy) | Read an AUDIO\_RINGLOG file: ringlog.py \<file\> \[--port n\] \[--from sec\] \[--to sec\] \[--dump a,b\] |
| [route.py](#routepy) | Scripted menu routes for a live session, each step checked only by timing: route.py \<name\> \[name ...\] |
| [rpcs3\_mods.py](#rpcs3_modspy) | Turn RPCS3 game patches (patch.yml) into the port's mods (GT5/mods), where they fit. |
| [rsxwhere.py](#rsxwherepy) | What the RSX thread is doing right now, sampled: rsxwhere.py \[samples\] \[gap seconds\] |
| [run.ps1](#runps1) | Run gt5.exe for a fixed time and keep its output. -Window opens the D3D12 window; otherwise it runs headless and its window is never shown. |
| [save\_backup.py](#save_backuppy) | Backups of the game's save, as zip files in GT5/save\_backups. |
| [save\_edit.py](#save_editpy) | Show and change the credits, the A-Spec and B-Spec levels, the licences, the garage, the gifts and the names of the B-Spec drivers in GT5's save. |
| [save\_import.py](#save_importpy) | Bring a GT5 save over from RPCS3, or out of a zip. |
| [save\_look.py](#save_lookpy) | The saves of this install at a glance, for the launcher's Save page: only read, so the game may be running. |
| [save\_profiles.py](#save_profilespy) | Save profiles: several saves side by side ("Main", "Testing", ...), one of them in the game at a time. |
| [save\_sync.py](#save_syncpy) | One save on several PCs, through a folder they share (OneDrive, Dropbox, Syncthing, a network drive). |
| [save\_tracker.py](#save_trackerpy) | Your car collection and your progress, read from the save: nothing is changed, so the game may be running. |
| [scan\_computed.py](#scan_computedpy) | List lifted `bctr`s that are computed jumps inside a function, not tail calls. |
| [screendrive.py](#screendrivepy) | Follow gt5.exe's screen and press pad buttons when the expected menu is up. |
| [seasonal.py](#seasonalpy) | GT5's Seasonal Events again, offline: packs of races written from the rules the original seasonal events had (2010-2014, online only, gone since the servers ... |
| [seasonal\_page.py](#seasonal_pagepy) | Events of your own on GT Mode's real Seasonal Events page, offline |
| [seasonal\_page\_script.py](#seasonal_page_scriptpy) | GT Mode's Seasonal Events page without the game's servers, for a game without the GT5 Master Mod (whose own page reads the same folder already). |
| [setjmp\_patch.py](#setjmp_patchpy) | Make guest setjmp/longjmp transfer control instead of returning. |
| [settings\_check.py](#settings_checkpy) | Fails (exit 1) when the settings and the code have drifted apart. |
| [settings\_gen.py](#settings_genpy) | Makes every copy of the settings from the one list, GT5/config/settings.toml, and its texts, GT5/config/settings\_text.txt. |
| [settings\_inventory.py](#settings_inventorypy) | Every switch of GT5 Recomp (an environment variable: PS3\_\*, LD\_\*, GT5\_\*, PAD\_\*, ...), where the code reads it and where a player can see it. |
| [shaderdiff.py](#shaderdiffpy) | Why does a shader miss the disk cache? shaderdiff.py \<minutes\> \[count\] |
| [shaderkeys.py](#shaderkeyspy) | The made-ahead lists by program (rsx\_shader\_prep.inc): look at them, merge players' lists, make the one that ships with the port. |
| [shadowinfo.py](#shadowinfopy) | What draws into the shadow map in a capture: shadowinfo.py \<csv\> \[frame\] |
| [sheet.py](#sheetpy) | Contact sheet of frame dumps: sheet.py \<dir\> \<out.png\> \[--every N\] \[--from K\] \[--max M\] \[--cols C\] |
| [show\_jmp.py](#show_jmppy) | Dump the setjmp/longjmp region and every bl into the entry points it finds. |
| [showfn.py](#showfnpy) | Print lifted functions by address, without the noise: showfn.py 00010230 000105A8 \[--max N\] |
| [smaa\_spirv.py](#smaa_spirvpy) | GT5/src/aa/gt5\_smaa\_spirv.h from GT5/src/aa/smaa\_vk.hlsl and third\_party/smaa/SMAA.hlsl |
| [spu\_jobs\_from\_eboot.py](#spu_jobs_from_ebootpy) | Find GT5's SPU job images in this copy's EBOOT, for lift\_spu\_jobs.py to compile. |
| [spu\_more\_entries.py](#spu_more_entriespy) | Translate a few SPU jobs once more, with the functions scripts/spu\_more\_entries.txt names. |
| [spu\_native\_patch.py](#spu_native_patchpy) | Switch hand-written native functions in for lifted SPU functions, and take a lifted job image's branches to its own entries directly, at build time (no ... |
| [spuregs.py](#spuregspy) | SPU state of a running gt5.exe, from outside: spuregs.py \[--name "spurs pm"\] \[--reg a,b,c\] \[--ls hexaddr,hexlen\] |
| [stacksnap.ps1](#stacksnapps1) | Short muted run with snapshots of every guest thread's stack: stacksnap.ps1 -Tag ss -At 35 -Seconds 60 -Blocks 1 |
| [stacksum.py](#stacksumpy) | Add up host call stacks of a running gt5.exe: stacksum.py \[samples\] \[gap s\] \[--name text\] |
| [steam\_add.py](#steam_addpy) | Puts the port into Steam's list of games, with its own pictures, and takes it out again. |
| [stress.ps1](#stressps1) | Run the route to a race several times and report which runs got there. |
| [strs.py](#strspy) | Print strings from the ELF that match regexes, with their guest address (rodata maps file off + 0x10000). |
| [test\_linux\_check.py](#test_linux_checkpy) | Tests for linux\_check.py: small made-up dev and runtime trees, each with one kind of Linux build break seen before (the generated name table asking for a ... |
| [test\_linux\_settings.py](#test_linux_settingspy) | Tests for the Linux settings program (GT5/linux/settings\_menu.py) and its table's generator (linux\_settings\_gen.py) |
| [test\_ppu\_native\_shift.py](#test_ppu_native_shiftpy) | Do the hooks of src/native/ppu\_natives.txt land where they should in a copy of the game whose code lies a little off? |
| [test\_spu\_job\_pointers.py](#test_spu_job_pointerspy) | Does every function pointer the SPU jobs build lead to translated code? |
| [test\_add\_texpack.py](#test_add_texpackpy) | Tests for add\_texpack.py (setup.sh --textures): made-up packs in a folder of its own, deleted at the end. |
| [test\_chat\_link.py](#test_chat_linkpy) | test\_chat\_link.py \<test\_chat\_link program\> \[more arguments for it\]: a chat server on this PC for linux/test\_chat\_link.cpp. |
| [test\_disc\_copies.py](#test_disc_copiespy) | disc\_copies.py on a made-up folder: copies go; updates, mods, changed files and links stay. Exit 0 = all right. |
| [test\_engine\_swap.py](#test_engine_swappy) | Engine swaps in a terminal (engine\_swap.py, "bash GT5/play.sh swap"): finding cars, the mod it writes, changing and taking out, what it says without lists. |
| [test\_linux\_addons.py](#test_linux_addonspy) | Tests for game\_version.py's add-ons: the GT5 Sound mod and the Master Mod's Debug Cam (setup.sh --sound-mod, --debug-cam). |
| [test\_mod\_list.py](#test_mod_listpy) | The shared mods' list (mod\_tool.py index-entry and index-check): every kind of entry, and what is refused. Exit 0 = all right. |
| [texpack.ps1](#texpackps1) | The HD pack maker, liveries and theme packs of the launcher's Mods page. |
| [threadtable.py](#threadtablepy) | Replay a run's log to see who holds PPU thread slots: threadtable.py \<err log\> |
| [timeline\_report.py](#timeline_reportpy) | Draws the \[tl\] lines of a log (src/gt5\_timeline.cpp) again: who held a frame up. |
| [tintgrab.py](#tintgrabpy) | Grab tinted scene surfaces from a LD\_SHADER\_TINT run: tintgrab.py \<surf dir\> \<count\> \[gap s\] |
| [tintmap.py](#tintmappy) | Name the shaders in a LD\_SHADER\_TINT capture: tintmap.py \<tag\> \[--out sheet.png\] |
| [triage.py](#triagepy) | Summarise a run's stderr: triage.py logs/\<tag\>.err \[--tail N\] |
| [update\_estimate.py](#update_estimatepy) | How long an update (or the build of a first install) takes on this PC, and a record of how long it did take, so the next estimate is this PC's own. |
| [update\_exe.ps1](#update_exeps1) | Makes GT5\\input\\EBOOT.elf match the game update installed in GT5\\hdd0. setup.ps1 and update.ps1 run it before the game code is generated |
| [version\_addrs.py](#version_addrspy) | Find, in this copy's EBOOT.elf, the few addresses the lift needs that differ between GT5 releases. |
| [version\_change.ps1](#version_changeps1) | A change of the game's version that can always be taken back. |
| [vertical.ps1](#verticalps1) | Runs vertical.py with the port's own Python, for the launcher (Vertical video). vertical.ps1 -Video "\<file.mp4\>" \[-Hud on\|off\] \[-Out "\<file.mp4\>"\] |
| [vertical.py](#verticalpy) | A video of the game as a tall one for phones, 1080 x 1920 (the launcher's Vertical video, through vertical.ps1). |
| [volview.py](#volviewpy) | Check layouts of dumped 3D textures: volview.py \<dir\> \[out.png\] |
| [wdsum.py](#wdsumpy) | Condense the last WATCHDOG sample of a log: wdsum.py \<err log\> \[width\] |
| [windowback.ps1](#windowbackps1) | Send gt5.exe's visible windows to the back of the desktop without taking focus. |
| [wordfind.py](#wordfindpy) | Find big-endian words in a dump saved by gmem.py: wordfind.py \<file\> \<ea of first byte, hex\> \<value, hex\> \[mask, hex\] |
| [yuvview.py](#yuvviewpy) | Contact sheet of raw I420 dumps from VDEC\_DUMP: yuvview.py \<dir\> \<out.png\> \[--every n\] \[--cols n\] |
| [ahead.ps1](#aheadps1) | The part of a first install that needs no compiler, done while GT5-Installer.bat still downloads the compiler tools (10 to 30 minutes in which the PC had ... |
| [check-my-pc.ps1](#check-my-pcps1) | What to expect from GT5 Recomp on this PC, before installing anything. |
| [get-ffmpeg.ps1](#get-ffmpegps1) | Gets FFmpeg, which plays the game's movies, into the ffmpeg folder of this install. setup.ps1 and update.ps1 run it; nothing has to be done by hand. |
| [get-git.ps1](#get-gitps1) | Gets Git for the port's scripts when the PC has none, into tools\\git of this folder. setup.ps1, update.ps1 and the add\_\*.ps1 scripts run it |
| [get-python.ps1](#get-pythonps1) | Gets the Python the port's tools run on, into tools\\python of this folder. setup.ps1 and GT5-Installer.bat run it; nothing has to be installed by hand. |
| [get-toolchain.ps1](#get-toolchainps1) | Gets the compiler tools that build GT5 Recomp WITHOUT Visual Studio, all in one folder you choose, on any drive, so nothing big has to go on C:. |
| [pc-check.ps1](#pc-checkps1) | Keeps the install, the build and the game off processors that calculate wrongly. |
| [setup.ps1](#setupps1) | Set up and build GT5 Recomp with one command. Run it from the gt5-recomp folder |
| [update.ps1](#updateps1) | Update this GT5 Recomp install to the newest version, or switch to any other version (older too). Run it in PowerShell from the folder you cloned |

## comment_guard.py

[.github/scripts/comment\_guard.py](../../.github/scripts/comment_guard.py), 290 lines

Takes "paste this command" malware out of comments (.github/workflows/comment-guard.yml runs it).

Throwaway accounts answer problem reports with an invented "same problem here" and a disguised command that downloads a program from another website and runs it. For a post by anyone who isn't part of the project this script 1. replaces the command with a note (the rest of the text stays), 2. hides the comment as spam, 3. writes one warning below it, which also reaches those who got the comment by e-mail. A command inside a quote ("\> ...") is only taken out: people quote such comments to warn others.

What counts is in find(): a command that both downloads and runs, or one that hides what it does, or a download with a password. Commands that only use this project's own main branch or releases are left alone.

- [`plain(text)`](../../.github/scripts/comment_guard.py#L64): The text as a shell would read it: no invisible characters, no escapes or joined quotes inside words.
- [`is_trap(text)`](../../.github/scripts/comment_guard.py#L73): True when one command (a line, or a block of code) downloads and runs, or hides what it does.
- [`find(body)`](../../.github/scripts/comment_guard.py#L87): Returns (text without its traps, how many were outside quotes, how many inside).
- [`call(method, url, data=None)`](../../.github/scripts/comment_guard.py#L130)
- [`graphql(query, **variables)`](../../.github/scripts/comment_guard.py#L140)
- [`act(post, force=False)`](../../.github/scripts/comment_guard.py#L147): post: kind (comment, review, issue, pull, discussion, answer), id, node, who, assoc, body, number / thread, root.
- [`comment_post(c)`](../../.github/scripts/comment_guard.py#L203)
- [`issue_post(i)`](../../.github/scripts/comment_guard.py#L208)
- [`from_event()`](../../.github/scripts/comment_guard.py#L213)
- [`sweep(hours)`](../../.github/scripts/comment_guard.py#L230)
- [`main(a)`](../../.github/scripts/comment_guard.py#L264)

## gen_lang.py

[GT5/lang/gen\_lang.py](../../GT5/lang/gen_lang.py), 267 lines

The in-game menu's translations.

GT5/lang/\<code\>.txt holds one language: lines "English\<TAB\>translation" (UTF-8, '\#' starts a comment line, \\n is a new line inside a text). The English side is the text exactly as the menu has it, so a text that changes in English simply shows in English until its translation is updated. The game reads src/menu/gt5\_lang\_data.h, which this script writes from them. Chinese stays where it is (the zh columns in the sources). Not here: the names and values of the settings (GT5/config/settings\_text.txt, scripts/settings\_gen.py) and the launcher's texts (share\_docs/launcher/app/Texts.cs, every language beside the other).

- [`first(*paths)`](../../GT5/lang/gen_lang.py#L20)
- [`tokens(src, csharp)`](../../GT5/lang/gen_lang.py#L41): String literals (decoded, adjacent C ones joined) and single punctuation/word tokens; comments dropped.
- [`menu_strings()`](../../GT5/lang/gen_lang.py#L96): English texts of the menu: a literal followed by its Chinese one ("en", "zh"), in every menu source.
- [`esc(s)`](../../GT5/lang/gen_lang.py#L110)
- [`unesc(s)`](../../GT5/lang/gen_lang.py#L114)
- [`all_english()`](../../GT5/lang/gen_lang.py#L124)
- [`read_lang(code)`](../../GT5/lang/gen_lang.py#L133)
- [`cmd_extract()`](../../GT5/lang/gen_lang.py#L154)
- [`cmd_check()`](../../GT5/lang/gen_lang.py#L165)
- [`c_lit(s)`](../../GT5/lang/gen_lang.py#L183)
- [`cmd_prune()`](../../GT5/lang/gen_lang.py#L196)
- [`cmd_header()`](../../GT5/lang/gen_lang.py#L206)
- [`cmd_merge(code)`](../../GT5/lang/gen_lang.py#L228): \<code\>.todo ("number\<TAB\>translation", numbers of strings\_en.txt) -\> added to \<code\>.txt.

## settings_menu.py

[GT5/linux/settings\_menu.py](../../GT5/linux/settings_menu.py), 1393 lines

The settings of GT5 Recomp on Linux and the Steam Deck, in a terminal: the launcher's and the F1 menu's rows.

bash GT5/play.sh settings (or: python3 GT5/linux/settings\_menu.py) python3 GT5/linux/settings\_menu.py --list every row, its value and its name in settings.sh python3 GT5/linux/settings\_menu.py --get GT5\_SPEED python3 GT5/linux/settings\_menu.py --set GT5\_SPEED=60 (--set NAME= : as it comes) python3 GT5/linux/settings\_menu.py --deck on\|off the Steam Deck settings (GT5\_PRESET=deck) python3 GT5/linux/settings\_menu.py --first \[new\] setup.sh: the resolution this graphics card starts with python3 GT5/linux/settings\_menu.py --plain numbered menus instead of the full-screen one

Settings: `GT5_DETAIL`, `GT5_LAUNCHER_LANG`, `GT5_LOOK_FILE`, `GT5_LOOK_LUT`, `GT5_MENU_LANG`, `GT5_PRESET`, `LD_AA`, `LD_ANISO`, `LD_REFLECTIONS`, `LD_RES_FIRST`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_CAR_NO_SHADOW`, `PS3_DETAIL_DIST`, `PS3_LANG`, `PS3_SHADOW_CASCADES`, `PS3_SHADOW_DIST`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`

- [`system_language(env=None)`](../../GT5/linux/settings_menu.py#L44): The system's language as a value of PS3\_LANG: what the game takes with none chosen (cellSysutil.c, sysutil\_locale\_code).
- [`Texts.__init__(self, table, lang)`](../../GT5/linux/settings_menu.py#L68)
- [`Texts.of(self, name)`](../../GT5/linux/settings_menu.py#L74)
- [`Texts.word(self, english)`](../../GT5/linux/settings_menu.py#L77)
- [`shell_word(s)`](../../GT5/linux/settings_menu.py#L90): The value of one shell word (quotes, backslashes; a \# after blanks starts a comment). None when the text is more than one word or something this file can't read back (a $ to expand, a command).
- [`shell_quote(v)`](../../GT5/linux/settings_menu.py#L130)
- [`shell_depth(line)`](../../GT5/linux/settings_menu.py#L140): How many blocks (if, for, while, until, case, { ... }) a line opens, less those it closes.
- [`SettingsFile.__init__(self, path)`](../../GT5/linux/settings_menu.py#L160)
- [`SettingsFile.reload(self)`](../../GT5/linux/settings_menu.py#L164): The file as it is now. Bytes that are not UTF-8 (a line from a Windows settings.bat, an editor's Latin-1) are kept as they are and written back unchanged.
- [`SettingsFile._parse(self, line)`](../../GT5/linux/settings_menu.py#L179): ("set", key, value) / ("unset", key, None) / None (a line of the player's own).
- [`SettingsFile.get(self, key)`](../../GT5/linux/settings_menu.py#L191): (state, value): ("set", v), ("unset", "") or (None, "") when the file doesn't name it. The last line wins, as when the shell reads the file.
- [`SettingsFile.put(self, key, line)`](../../GT5/linux/settings_menu.py#L201): Every line of the key becomes this one, in its place; without one it goes to the end. None: they are removed. Never only some of them: with one in each half of a player's own if ... else ...
- [`SettingsFile.save(self)`](../../GT5/linux/settings_menu.py#L224): Written whole to a new file, then put in its place: a crash or a power cut leaves the old file or the new one, never half of one. A link (settings.sh kept elsewhere) stays a link; the file's permissions stay.
- [`read_text(path)`](../../GT5/linux/settings_menu.py#L248)
- [`is_steam_deck(root='/sys/devices/virtual/dmi/id')`](../../GT5/linux/settings_menu.py#L256)
- [`started_with_deck(gt5_dir)`](../../GT5/linux/settings_menu.py#L264): The last start was bash GT5/play.sh deck, which turns the Steam Deck settings on whatever settings.sh says (and each start made the same way does again): play.sh's note at the top of logs/play.err says so.
- [`build_options(gt5_dir)`](../../GT5/linux/settings_menu.py#L270): What setup.sh built in (GT5/build-linux/CMakeCache.txt), as play.sh reads it.
- [`lan_addresses()`](../../GT5/linux/settings_menu.py#L277)
- [`controllers(text=None)`](../../GT5/linux/settings_menu.py#L292): (the wheel's name, a pad's name, a PlayStation controller is there) from /proc/bus/input/devices; "" for none. What is a wheel goes by the game's own rule (wheel\_host\_win.c, score)
- [`files(folder, end)`](../../GT5/linux/settings_menu.py#L316)
- [`Pc.__init__(self, **known)`](../../GT5/linux/settings_menu.py#L328)
- [`Pc.__getattr__(self, name)`](../../GT5/linux/settings_menu.py#L331)
- [`one_of(v, listed)`](../../GT5/linux/settings_menu.py#L340): v is one of "a\|b\|c".
- [`unset(v)`](../../GT5/linux/settings_menu.py#L345)
- [`Pick.__init__(self, name, sets, means=None)`](../../GT5/linux/settings_menu.py#L352)
- [`Model.__init__(self, gt5_dir, table=None, options=None, pc=None, deck_arg=None)`](../../GT5/linux/settings_menu.py#L362)
- [`Model.language(self)`](../../GT5/linux/settings_menu.py#L376)
- [`Model.deck_file(self)`](../../GT5/linux/settings_menu.py#L380): what is set
- [`Model.deck_on(self)`](../../GT5/linux/settings_menu.py#L383): The Steam Deck block counts: GT5\_PRESET=deck in settings.sh, or the last start was play.sh deck ("off" there wins over that).
- [`Model.base(self, key)`](../../GT5/linux/settings_menu.py#L388): (value, source) without a line of the file: the Steam Deck block's, play.sh's, or nothing (the game's own).
- [`Model.value(self, key)`](../../GT5/linux/settings_menu.py#L398): (value, source): source is "file", "deck", "play.sh" or "game".
- [`Model.now(self, key)`](../../GT5/linux/settings_menu.py#L407): The value as the rows know it: what older versions wrote is what it is called now.
- [`Model.put(self, key, value)`](../../GT5/linux/settings_menu.py#L414): One line of the file: the value there is without one takes the line out; nothing over play.sh's = unset.
- [`Model.write(self, sets)`](../../GT5/linux/settings_menu.py#L429): The file is read again first, so that a line changed meanwhile (an editor, setup.sh --deck) stays.
- [`Model.triple(self)`](../../GT5/linux/settings_menu.py#L437): Three screens side by side, as one desktop: wider than any single one is.
- [`Model.holds(self, word)`](../../GT5/linux/settings_menu.py#L441)
- [`Model.there(self, when)`](../../GT5/linux/settings_menu.py#L449)
- [`Model.shown_rows(self, page)`](../../GT5/linux/settings_menu.py#L452)
- [`Model.size(self)`](../../GT5/linux/settings_menu.py#L457): a choice's values
- [`Model.picks(self, row)`](../../GT5/linux/settings_menu.py#L461)
- [`Model.resolutions(self, key)`](../../GT5/linux/settings_menu.py#L487)
- [`Model.rates(self, key)`](../../GT5/linux/settings_menu.py#L496)
- [`Model.languages(self, key)`](../../GT5/linux/settings_menu.py#L507)
- [`Model.controllers(self, key)`](../../GT5/linux/settings_menu.py#L513)
- [`Model.own_step(self)`](../../GT5/linux/settings_menu.py#L523): Quality's step of this graphics card when nothing is chosen, by its own memory (gt5\_auto.cpp has the rule).
- [`Model.of_quality(self, key)`](../../GT5/linux/settings_menu.py#L530): What the card's own step gives a switch; None: Quality has nothing to do with it.
- [`Model.measured(self)`](../../GT5/linux/settings_menu.py#L537): The numbers of the last races, in OWN's order; None: no race yet.
- [`Model.by_itself(self, key)`](../../GT5/linux/settings_menu.py#L546): What a switch that isn't set comes to: what the races showed, before the first one what the card starts with (for the resolution a number), for the others Quality's.
- [`Model.in_force(self, pick)`](../../GT5/linux/settings_menu.py#L560): the one in force
- [`Model.at(self, row, picks)`](../../GT5/linux/settings_menu.py#L563): The place of the value in force; -1: none of them.
- [`Model.by_shadows(self)`](../../GT5/linux/settings_menu.py#L579): The scenery's shadows come with Ultra shadows when nobody chose (gt5\_envshadow.cpp).
- [`Model.is_on(self, row)`](../../GT5/linux/settings_menu.py#L584)
- [`Model.number(self, row)`](../../GT5/linux/settings_menu.py#L590)
- [`Model.shown(self, row)`](../../GT5/linux/settings_menu.py#L596): The value as the row says it.
- [`Model.choose(self, row, pick)`](../../GT5/linux/settings_menu.py#L613): a change
- [`Model.turn(self, row, on)`](../../GT5/linux/settings_menu.py#L621)
- [`Model.write_number(self, row, x)`](../../GT5/linux/settings_menu.py#L627)
- [`Model.step(self, row, d)`](../../GT5/linux/settings_menu.py#L631): Left or right on a row. False: nothing to change.
- [`Model.undo(self, row)`](../../GT5/linux/settings_menu.py#L647): As it comes: no line of the player's for any switch the row writes.
- [`Pad.__init__(self, paths=None)`](../../GT5/linux/settings_menu.py#L675)
- [`Pad.button_codes(fd)`](../../GT5/linux/settings_menu.py#L686): The key code of each button number, or None when the driver doesn't say.
- [`Pad.buttons(cls, codes)`](../../GT5/linux/settings_menu.py#L698): Button number -\> menu key, from the codes (FIXED when there are none, or no A / cross among them).
- [`Pad.event(self, data, bmap=None)`](../../GT5/linux/settings_menu.py#L704)
- [`Pad.poll(self)`](../../GT5/linux/settings_menu.py#L721)
- [`Pad.close(self)`](../../GT5/linux/settings_menu.py#L736)
- [`width(s)`](../../GT5/linux/settings_menu.py#L746)
- [`clip(s, w)`](../../GT5/linux/settings_menu.py#L750)
- [`Page.__init__(self, model, page)`](../../GT5/linux/settings_menu.py#L764)
- [`Page.again(self)`](../../GT5/linux/settings_menu.py#L768)
- [`Page.row(self)`](../../GT5/linux/settings_menu.py#L773)
- [`Page.move(self, d)`](../../GT5/linux/settings_menu.py#L776)
- [`Page.lines(self)`](../../GT5/linux/settings_menu.py#L779): \[(group, None) or (None, row's place)\]: the rows with their groups' names between them.
- [`typed_number(row, typed)`](../../GT5/linux/settings_menu.py#L790): A typed number; None: it isn't one.
- [`typed_text(row, v)`](../../GT5/linux/settings_menu.py#L799)
- [`CursesMenu.__init__(self, model, curses_mod, pad=None)`](../../GT5/linux/settings_menu.py#L810)
- [`CursesMenu.run(self, scr)`](../../GT5/linux/settings_menu.py#L815)
- [`CursesMenu.key(self, scr)`](../../GT5/linux/settings_menu.py#L853)
- [`CursesMenu.put(self, scr, y, x, s, attr=0)`](../../GT5/linux/settings_menu.py#L867)
- [`CursesMenu.frame(self, scr, *title)`](../../GT5/linux/settings_menu.py#L882)
- [`CursesMenu.draw_pages(self, scr)`](../../GT5/linux/settings_menu.py#L889)
- [`CursesMenu.draw_page(self, scr, page)`](../../GT5/linux/settings_menu.py#L895)
- [`CursesMenu.change(self, scr, row)`](../../GT5/linux/settings_menu.py#L913)
- [`CursesMenu.ask(self, scr, row, cur)`](../../GT5/linux/settings_menu.py#L947): A line typed in; None on Esc.
- [`PlainMenu.__init__(self, model, inp=input, out=print)`](../../GT5/linux/settings_menu.py#L994)
- [`PlainMenu.ask(self, prompt='> ')`](../../GT5/linux/settings_menu.py#L997): A line typed in; None: Esc or the end of the input.
- [`PlainMenu.pick(self, title, lines, prompt='> ')`](../../GT5/linux/settings_menu.py#L1005): The place of the line chosen; None: back.
- [`PlainMenu.run(self)`](../../GT5/linux/settings_menu.py#L1016)
- [`PlainMenu.change(self, row)`](../../GT5/linux/settings_menu.py#L1030)
- [`gpu_tier(name, mb=0)`](../../GT5/linux/settings_menu.py#L1051): 0 built into the processor or very old ... 4 high end, from the card's name: the launcher's TuneRules.GpuTier (test\_linux\_settings.py holds the two together). -1: nothing known about it.
- [`card_index(name, mb=0)`](../../GT5/linux/settings_menu.py#L1188): TuneRules.CardIndex: the card's place in that list, or by its class; 0: nothing known.
- [`first_lines(card, w, h)`](../../GT5/linux/settings_menu.py#L1201): The launcher's TuneRules.FirstLines for (name, MB): the lines the card surely has time for, no more than the screen has a use for. The start of Resolution on Automatic.
- [`slow_processor(root='/')`](../../GT5/linux/settings_menu.py#L1217): Four cores or fewer, or six or fewer threads: Automatic detail is on from the start (a rough TuneRules.CpuTier).
- [`run_text(*cmd)`](../../GT5/linux/settings_menu.py#L1225)
- [`this_card(root='/')`](../../GT5/linux/settings_menu.py#L1232): (name, MB of its own or 0) of the card games run on: NVIDIA's driver, else Vulkan's list, else lspci.
- [`this_screen(root='/')`](../../GT5/linux/settings_menu.py#L1254): (width, height) of the screen: the main one by xrandr, else the lowest connected (0, 0: not known).
- [`this_rate(root='/')`](../../GT5/linux/settings_menu.py#L1268): The pictures a second of the main screen by xrandr, 0: not known.
- [`first_start(model, new, slow=None)`](../../GT5/linux/settings_menu.py#L1278): setup.sh after a build: how many lines this graphics card starts with (the launcher's Care.First); on a new install with weak graphics also fewer things to draw and no anti-aliasing.
- [`main(argv=None)`](../../GT5/linux/settings_menu.py#L1300)

## abroute.ps1

[GT5/scripts/abroute.ps1](../../GT5/scripts/abroute.ps1), 16 lines

Same route under several settings, muted and behind other windows: abroute.ps1 -Prefix ab -Seconds 300 -Configs @(@{A="1"}, @{B="1"}) Prints when each run reached the race, then frame rate against draw count (fpscmp.py) for all of them.

## activity.ps1

[GT5/scripts/activity.ps1](../../GT5/scripts/activity.ps1), 10 lines

Short muted run, sampling guest thread stacks: activity.ps1 -Tag ac -At 35 -Seconds 75 -Blocks 1 \[-Tids 15,16,...\]

## adcgrep.py

[GT5/scripts/adcgrep.py](../../GT5/scripts/adcgrep.py), 20 lines

Find a symbol across dumped scripts and show the symbols around it: adcgrep.py \<word\> \[width\]

## adcstr.py

[GT5/scripts/adcstr.py](../../GT5/scripts/adcstr.py), 25 lines

Print a dumped script's symbol strings: adcstr.py \<name part\> \[start\] \[length\]

## add_dlss.ps1

[GT5/scripts/add\_dlss.ps1](../../GT5/scripts/add_dlss.ps1), 165 lines

NVIDIA DLSS for this PC's game, on a PC with an NVIDIA RTX card. setup.ps1 adds it after the first build when the installer showed its licence by the Install button; update.ps1 builds its plug-in again after each update when it is there; the launcher's Display page can add or remove it too (its Add button carries the same licence line). The game works the same without it; with it, the anti-aliasing choices "DLSS" and "DLAA" can be picked and, on an RTX 40 series card or newer, "NVIDIA DLSS Frame Generation" as the frame generator.

- [`Test-SdkFiles()`](../../GT5/scripts/add_dlss.ps1#L82)

## add_esrgan.ps1

[GT5/scripts/add\_esrgan.ps1](../../GT5/scripts/add_esrgan.ps1), 140 lines

Real-ESRGAN for the launcher's HD pack maker (Mods page, "Upscaler"). The pack maker works without it (its built-in upscaler needs nothing); with it, the colour of the colour textures can come from Real-ESRGAN instead, on the graphics card through Vulkan. Alpha, normal maps and textures the game reads by texel always go the built-in way.

- [`Test-Copy([string]$folder)`](../../GT5/scripts/add_esrgan.ps1#L51)

## add_fsr.ps1

[GT5/scripts/add\_fsr.ps1](../../GT5/scripts/add_fsr.ps1), 178 lines

AMD FSR for this PC's game: FSR 3 frame generation and, with Direct3D 12, FSR's anti-aliasing and upscaling. setup.ps1 (so the installer) adds it after the first build and update.ps1 builds its plug-in again after each update; the launcher's Display page can add or remove it too. The game works the same without it; with it, "AMD FSR 3" can be picked as the frame generator and the FSR modes as anti-aliasing. It runs on any graphics card that can run the game with Direct3D 12 (AMD, NVIDIA, Intel), and frame generation with Vulkan on any card whose Vulkan driver has what AMD's frame generator needs.

- [`Test-SdkFiles()`](../../GT5/scripts/add_fsr.ps1#L96)

## add_texpack.ps1

[GT5/scripts/add\_texpack.ps1](../../GT5/scripts/add_texpack.ps1), 45 lines, tried by [test\_add\_texpack.py](../../GT5/scripts/tests/test_add_texpack.py)

A texture pack from a zip, into GT5\\textures\\replace\\\<name\> (the launcher's Mods page: Install a texture pack). The game reads every picture in textures\\replace and the folders in it, by the names it dumps them with (PS3\_TEX\_DUMP=1 writes them to textures\\dump); a pack moved to textures\\off is kept but not used. DirectX 12 and Vulkan. (On Linux: add\_texpack.py.) powershell -ExecutionPolicy Bypass -File add\_texpack.ps1 \<pack.zip\> \[-Gt5 \<GT5 folder\>\]

- [`Fail([string]$m)`](../../GT5/scripts/add_texpack.ps1#L9)

## add_texpack.py

[GT5/scripts/add\_texpack.py](../../GT5/scripts/add_texpack.py), 266 lines, tried by [test\_add\_texpack.py](../../GT5/scripts/tests/test_add_texpack.py)

A texture pack into GT5/textures/replace, on Linux (setup.sh --textures calls it; on Windows: add\_texpack.ps1).

bash setup.sh --textures \<zip or folder\> puts it in bash setup.sh --textures off keeps every pack in GT5/textures/off, out of use (on: back again) bash setup.sh --textures list what is there

What it takes: a pack as it is shared (a zip, or its unpacked folder), or the textures folder of another install of the port, with all the packs that are in use there. Only the pictures (.dds, .png) and the packs' own notes (.txt) go in. A zip is a stranger's file: names that lead out of the folder and links are refused, and the space is looked at first. Everything is unpacked in a folder the game doesn't read and moved into place at the end, so a copy that is cut short leaves nothing in use.

- [`say(s='')`](../../GT5/scripts/add_texpack.py#L34)
- [`gb(n)`](../../GT5/scripts/add_texpack.py#L38)
- [`child(folder, name)`](../../GT5/scripts/add_texpack.py#L42): The folder's entry of this name whatever its capitals ("" = none).
- [`parts_of(name)`](../../GT5/scripts/add_texpack.py#L53): A zip entry's name as its parts, or None when this won't write it.
- [`read_zip(z)`](../../GT5/scripts/add_texpack.py#L61): \[(parts, size, entry)\] of the files this takes.
- [`read_folder(top)`](../../GT5/scripts/add_texpack.py#L78)
- [`packs_in(files, name, top_name)`](../../GT5/scripts/add_texpack.py#L90): {pack: \[(parts in it, size, from)\]}: a textures folder gives the packs in its replace folder, anything else is one pack.
- [`clean(name)`](../../GT5/scripts/add_texpack.py#L117)
- [`add(tex, path)`](../../GT5/scripts/add_texpack.py#L121)
- [`made_before(pack)`](../../GT5/scripts/add_texpack.py#L195)
- [`entries(folder)`](../../GT5/scripts/add_texpack.py#L203)
- [`switch(tex, on)`](../../GT5/scripts/add_texpack.py#L210): Every pack from replace to off, or back. A move inside one folder: nothing is copied.
- [`show(tex)`](../../GT5/scripts/add_texpack.py#L229)
- [`main()`](../../GT5/scripts/add_texpack.py#L239)

## add_vulkan.ps1

[GT5/scripts/add\_vulkan.ps1](../../GT5/scripts/add_vulkan.ps1), 255 lines

The Vulkan renderer in this PC's gt5.exe. setup.ps1 (so the installer) and update.ps1 run it with -Prepare before they build the game, so the game is built with both renderers from the start and the launcher only switches between them. DirectX 12 stays the default and keeps working whatever happens here: when this can't be done, the game is built with DirectX 12 alone and the launcher doesn't list Vulkan.

- [`Get-CacheVulkan()`](../../GT5/scripts/add_vulkan.ps1#L56): Vulkan on or off in the build folder's cache, for its next configure. The cache is edited and build.ninja deleted, so build.cmd configures again (keeping everything already compiled that doesn't change). No cache yet
- [`Set-CacheVulkan([bool]$on)`](../../GT5/scripts/add_vulkan.ps1#L62)
- [`Test-PrefixDone()`](../../GT5/scripts/add_vulkan.ps1#L75): The libraries are all in deps\\vulkan\\prefix (the headers are copied last, so their being there means the rest is too; the other files are checked as well).
- [`Fail([string]$msg, [string]$words)`](../../GT5/scripts/add_vulkan.ps1#L80): A failure: Vulkan off for the next build, so the game still builds with DirectX 12.
- [`Invoke-PlugInAgain([string]$Script, [string[]]$ArgList, [string]$Log)`](../../GT5/scripts/add_vulkan.ps1#L230): The DLSS and FSR 3 plug-ins, when they are in, were built before the Vulkan headers were here, so without their Vulkan part: each is built again now

## add_xess.ps1

[GT5/scripts/add\_xess.ps1](../../GT5/scripts/add_xess.ps1), 156 lines

Intel XeSS for this PC's game: upscaling and anti-aliasing with Direct3D 12, on any graphics card that can run the game with it. The launcher runs this when XeSS is picked as Upscaling; update.ps1 builds the plug-in again after an update where XeSS is in. The game works the same without it.

- [`Test-SdkFiles()`](../../GT5/scripts/add_xess.ps1#L82)

## addon_common.ps1

[GT5/scripts/addon\_common.ps1](../../GT5/scripts/addon_common.ps1), 201 lines

What the add scripts (add\_vulkan.ps1, add\_fsr.ps1, add\_dlss.ps1, add\_xess.ps1) share, and the one progress format they all print. They dot-source it; setup.ps1 and update.ps1 dot-source it for Invoke-AddOn, which runs an add script with its full text going to GT5\\logs and only the progress lines passed on.

Progress. Besides their full text (for the log), the add scripts print lines of this one form on standard output, and nothing else that starts with GT5\_ADD:

GT5\_ADD \<phase\> \<percent\> \<words\>

- [`Send-Add([string]$phase, $pct, [string]$words)`](../../GT5/scripts/addon_common.ps1#L31): One progress line (see above). $pct: a number 0-100, or -1 / $null for "not known".
- [`Stop-AddOn([int]$code, [string]$msg, [string]$words = '')`](../../GT5/scripts/addon_common.ps1#L39): The end of an add script: the last words for the log, the last progress line, the exit code. Without -NoPause (someone ran it by hand in a console) it waits for Enter so the window can be read.
- [`Initialize-AddOn([string]$gt5, [bool]$noPause, [bool]$needGit = $true)`](../../GT5/scripts/addon_common.ps1#L54): Git for this script: trusted on drives that don't record file owners
- [`Remove-Tree([string]$path)`](../../GT5/scripts/addon_common.ps1#L74): A folder and everything in it, git's read-only files too. cmd's rmdir: Remove-Item took minutes for the thousands of small files of a source checkout on a slow drive.
- [`Test-GameRunning([string]$build)`](../../GT5/scripts/addon_common.ps1#L81): This install's game is running (its exe is in GT5\\build).
- [`Import-CompilerEnv([string]$scripts)`](../../GT5/scripts/addon_common.ps1#L87): The compiler and tools build.cmd uses (Visual Studio's, or get-toolchain.ps1's portable ones), into this process's environment. False when build.cmd can't set them up; its own reason is then in the output.
- [`Invoke-GitQuiet()`](../../GT5/scripts/addon_common.ps1#L100): git with what it says shown, except "warning: refs/tags/... is not a commit!" (said each time a release tag that is a tag object is named: it means nothing here).
- [`Get-MissingSdkFiles([string]$sdk, [string[]]$need)`](../../GT5/scripts/addon_common.ps1#L110): After a fetch of the right release: the files of $need that aren't there. When some are missing, git is asked once to write the checked-out files again (it fetches any it lacks) before the list is made.
- [`Stop-BadSdk([string]$name, [string]$have, [string]$want, [string[]]$missing)`](../../GT5/scripts/addon_common.ps1#L121): The message for an SDK fetch that isn't right: the wrong release, or files still missing after the retry.
- [`Invoke-Fetch([string[]]$gitArgs, [string]$dir, [double]$expectMB, [double]$pct0, [double]$pct1, ...)`](../../GT5/scripts/addon_common.ps1#L131): A git download, with progress from the size of the folder it fills ($expectMB: about how big it ends up) mapped onto $pct0..$pct1 of the whole run. git's own text goes to the log afterwards. Returns git's exit code.
- [`Invoke-Counted([scriptblock]$run, [string]$phase, [double]$pct0, [double]$pct1, [string]$words)`](../../GT5/scripts/addon_common.ps1#L155): A build whose output counts its steps ("\[12/240\] ..." from ninja, or the game's own build by time: GT5\_BUILD, see build\_run.ps1)
- [`Test-RtxCard()`](../../GT5/scripts/addon_common.ps1#L173): An NVIDIA RTX graphics card (DLSS needs one; GTX cards can't run it). The same test as the launcher's and the installer's. GT5\_INSTALL\_NORTX=1 (testing, as in GT5-Installer.bat): as if there were none.
- [`Invoke-AddOn([string]$Script, [string[]]$ArgList = @()`](../../GT5/scripts/addon_common.ps1#L183): Runs an add script with no window and nothing to answer. Its whole text goes to GT5\\logs\\\<Log\>.log; only its GT5\_ADD progress lines are passed on (the installer's and the update window's progress).

## audioab.ps1

[GT5/scripts/audioab.ps1](../../GT5/scripts/audioab.ps1), 18 lines

Short runs comparing audio settings: audioab.ps1 -Prefix ab -Seconds 50 -Count 3 -Env @{AUDIO\_EXTRA\_LEAD="0"} Prints the silent % of each 5 s of mixed audio. Runs stay muted and behind other windows.

## audiochannels.py

[GT5/scripts/audiochannels.py](../../GT5/scripts/audiochannels.py), 128 lines

Which channel of a surround capture carries what (no ears needed):

audiochannels.py \<file.f32\> \[--ch 8\] \[--order pc\|ps3\] \[--from \<s\>\] \[--to \<s\>\]

The file: AUDIO\_WAV from a run with PS3\_AUDIO\_CHANNELS=6 or 8 (the PC's order, --order pc, the default: FL FR FC LFE BL BR SL SR, or FL FR FC LFE SL SR for 6), or AUDIO\_WAV8 (the game's own eight-channel port before any mixing, the PS3's order: --order ps3, L R C LFE Ls Rs Lb Rb). Raw float32, 48 kHz, interleaved.

- [`arg(name, default)`](../../GT5/scripts/audiochannels.py#L30)
- [`main()`](../../GT5/scripts/audiochannels.py#L34)

## audiocheck.py

[GT5/scripts/audiocheck.py](../../GT5/scripts/audiocheck.py), 44 lines

Look for clicks and clipping in a captured run: audiocheck.py \<f32\> \<from sec\> \<to sec\> \[--out spectrogram.png\]

Prints, per second, how often samples sit at full scale and how often the signal jumps further between two samples than sound normally can. Assumes interleaved float at 48 kHz.

## audiocmd.ps1

[GT5/scripts/audiocmd.ps1](../../GT5/scripts/audiocmd.ps1), 12 lines

Short muted run, saving the sound command area several times: audiocmd.ps1 -Tag ac -Blocks 1 \[-At 45\] \[-Seconds 70\]

## audiojob.ps1

[GT5/scripts/audiojob.ps1](../../GT5/scripts/audiojob.ps1), 15 lines

Short muted run, dumping the sound job lists: audiojob.ps1 -Tag aj -Blocks 1 \[-At 38\] \[-Seconds 62\]

## audiolevel.py

[GT5/scripts/audiolevel.py](../../GT5/scripts/audiolevel.py), 58 lines

Levels of an AUDIO\_WAV capture: audiolevel.py \<file.f32\> \[--ch 2\|6\|8\] \[--wav out.wav\] \[--rate 48000\]

Prints RMS and peak per 5 seconds, so a muted run can still show whether the game made sound, and optionally writes a 16-bit WAV to listen to later. --ch: channels a frame (2 unless the run had PS3\_AUDIO\_CHANNELS=6 or 8: the log line "\[audio\] AUDIO\_WAV: 8 channels, FL FR FC LFE BL BR SL SR" says so). With more than 2 it also prints each channel's RMS; audiochannels.py says more about which channel carries what.

In the log: `[audio]`

## audiolive.ps1

[GT5/scripts/audiolive.ps1](../../GT5/scripts/audiolive.ps1), 11 lines

Short muted run that looks at the audio threads while it plays: audiolive.ps1 -Tag al \[-At 35\] \[-Seconds 60\] \[-Env @{}\]

## audiomem.ps1

[GT5/scripts/audiomem.ps1](../../GT5/scripts/audiomem.ps1), 10 lines

Short muted run, dumping the sound library's state: audiomem.ps1 -Tag am -At 35 -Seconds 62 -Blocks 1

## audiopeak.ps1

[GT5/scripts/audiopeak.ps1](../../GT5/scripts/audiopeak.ps1), 64 lines

The Windows peak meter for gt5.exe's own audio session: audiopeak.ps1 -At 60 -Seconds 15 Reads what actually reaches the output device from this process, ignoring other apps.

## audioprobe.ps1

[GT5/scripts/audioprobe.ps1](../../GT5/scripts/audioprobe.ps1), 9 lines

Short muted run with audioprobe.py alongside: audioprobe.ps1 -Tag ap -Blocks 1 \[-Wait 10\] \[-Sec 30\] \[-Seconds 55\]

## audioprobe.py

[GT5/scripts/audioprobe.py](../../GT5/scripts/audioprobe.py), 114 lines

Per-second activity of the sound buffers in a running gt5.exe: audioprobe.py --sec 20 \[--wait 12\] --out f

Polls from outside: any voice-level meter above zero, nonzero samples in the mix buffers, and in the port ring.

- [`arg(n, d=None)`](../../GT5/scripts/audioprobe.py#L25)
- [`read(addr, n)`](../../GT5/scripts/audioprobe.py#L35)

## audiorms.py

[GT5/scripts/audiorms.py](../../GT5/scripts/audiorms.py), 14 lines

RMS and peak of a captured mix per N seconds: audiorms.py \<f32\> \[--step 5\]

## audiowatch.ps1

[GT5/scripts/audiowatch.ps1](../../GT5/scripts/audiowatch.ps1), 9 lines

Short muted run, logging changes to the sound library's records: audiowatch.ps1 -Tag aw -Blocks 1 \[-Wait 10\] \[-Sec 25\] \[-Seconds 50\]

## autodrive.ps1

[GT5/scripts/autodrive.ps1](../../GT5/scripts/autodrive.ps1), 27 lines

Drive a fresh gt5.exe through PAD\_FILE, with generous waits, to Arcade's pre-race screen and, with -Race, on into the race with the accelerator held: autodrive.ps1 \[-Scale 1.0\] \[-Race\] Start run.ps1 with PAD\_FILE=logs\\pad.txt first.

## build_run.ps1

[GT5/scripts/build\_run.ps1](../../GT5/scripts/build_run.ps1), 187 lines

Runs the build for build.cmd (inside its Visual Studio environment) and recovers from a crashed or damaged compile, which heavy parallel builds do now and then, especially on some 13th/14th-gen Intel CPUs: a compiler crash leaves no object and is simply redone; a damaged object (the link then fails with undefined "llvm." symbols) is deleted so it gets compiled again. Each retry halves the jobs. build\_run.ps1 -Jobs \<n\> \[targets...\] (the whole output also goes to build\\last\_build.log; 0: as many as this PC can)

- [`Select-BuildLines()`](../../GT5/scripts/build_run.ps1#L16)
- [`Read-Plan([int]$j, [string]$t)`](../../GT5/scripts/build_run.ps1#L61)
- [`Send-Part([string]$what, [double]$pct)`](../../GT5/scripts/build_run.ps1#L83)
- [`Get-BuildPart([string]$l)`](../../GT5/scripts/build_run.ps1#L88)
- [`Get-BuildJobs()`](../../GT5/scripts/build_run.ps1#L109): How many compilers at once: one per thread, as far as the memory goes. A compiler takes about 0.4 GB for a file of the game's code and 1 GB for the biggest SPU job, of which there is one
- [`Invoke-Build([int]$j)`](../../GT5/scripts/build_run.ps1#L119)
- [`Remove-DamagedObjects()`](../../GT5/scripts/build_run.ps1#L137): Objects the linker found calling "llvm.\*" (compiler-internal names): written damaged, so delete them.
- [`Exit-Built()`](../../GT5/scripts/build_run.ps1#L159): After a good build: Microsoft's Visual C++ runtime files beside gt5.exe from the compiler's own redistributable, so the game starts on a PC without (or with an old) Visual C++ Redistributable

## car_example.py

[GT5/scripts/car\_example.py](../../GT5/scripts/car_example.py), 404 lines

The example of an own car: a small made-up coupe, drawn by this script and nothing else. It stands for no real car.

car\_example.py \<where to write body.glb\> \[--axles 2.50\] \[--wheel 0.295\] \[--width 1.63\] \[--height 1.27\]

The four sizes in metres fit it to another donor car: distance between the axles, radius of the wheels, width and height of the body.

It shows what a body.glb for the port looks like: axes, sizes, the names of the materials, a picture on a part. glTF axes: +Z front, +Y up, metres, the ground at y = 0, the middle between the axles at z = 0. Its wheels (radius 0.30 m, axles 2.50 m apart) come from the game.

- [`sub(a, b)`](../../GT5/scripts/car_example.py#L31)
- [`cross(a, b)`](../../GT5/scripts/car_example.py#L35)
- [`unit(v)`](../../GT5/scripts/car_example.py#L39)
- [`smooth(a, b, x)`](../../GT5/scripts/car_example.py#L44)
- [`line(points, x)`](../../GT5/scripts/car_example.py#L49): A soft line through points (x, y), sorted by x.
- [`grid(rows, what, ring=False, out=0.0, uv=None)`](../../GT5/scripts/car_example.py#L59): A surface of rows x columns points, outside = towards the reader when rows go up and columns go right. what(i, j) names the material of a field (None: open). Normals are the soft ones of the whole surface.
- [`flat(name, points, uv=None)`](../../GT5/scripts/car_example.py#L92): A flat piece with straight edges, its corners counter-clockwise seen from outside.
- [`low(z)`](../../GT5/scripts/car_example.py#L110): The lower edge of the sides: the sill, and round the wheels the arch.
- [`side(z)`](../../GT5/scripts/car_example.py#L119): Half a slice from the lower edge up and over to the middle: (x, y) points.
- [`stations()`](../../GT5/scripts/car_example.py#L131)
- [`rounded(z)`](../../GT5/scripts/car_example.py#L144): The last centimetres before both ends turn in.
- [`lower_body()`](../../GT5/scripts/car_example.py#L150)
- [`cabin()`](../../GT5/scripts/car_example.py#L184)
- [`lamp(name, x, y, z, r, front, ring='Chrome', deep=0.05)`](../../GT5/scripts/car_example.py#L228)
- [`bar(name, y, z, high, deep, half, front, turn=0.1)`](../../GT5/scripts/car_example.py#L239): A bumper: a bent bar across the car.
- [`details()`](../../GT5/scripts/car_example.py#L256)
- [`fitted(axles, wheel, width, height)`](../../GT5/scripts/car_example.py#L292): Turns a place and a normal of the car above into those of a car of another size. The arches stay round.
- [`png(w, h, pixel)`](../../GT5/scripts/car_example.py#L314)
- [`grille(x, y)`](../../GT5/scripts/car_example.py#L320)
- [`number(x, y)`](../../GT5/scripts/car_example.py#L327)
- [`write(path, **sizes)`](../../GT5/scripts/car_example.py#L337)

## car_goals.py

[GT5/scripts/car\_goals.py](../../GT5/scripts/car_goals.py), 248 lines

Goals for the garage, each with a prize.

..\\venv\\Scripts\\python.exe scripts\\car\_goals.py show ..\\venv\\Scripts\\python.exe scripts\\car\_goals.py claim ID

The goals are rules (GOALS below: a model, a maker's country, a year, a weight ...), and which cars they mean comes from the game's own lists each time: the labels and numbers it wrote to GT5\\mods\\car\_codes.txt, the names, makers, years, power and weight of GT5\\mods\\car\_facts.txt, all of them (db\\system.db knows the maker of only 236 cars on 1.00). A car counts once however many of it are in the garage, and so do a car and its other versions (the standard and the premium one, a race version, a special colour): "rx7\_r\_91" and "rx7\_r\_91\_std".

- [`base(label)`](../../GT5/scripts/car_goals.py#L58): The car without its version: rx7\_r\_91\_std -\> rx7\_r\_91, gtr\_black\_12\_t\_ac -\> gtr\_black\_12.
- [`year_of(label)`](../../GT5/scripts/car_goals.py#L64)
- [`lists(gt5, title)`](../../GT5/scripts/car_goals.py#L69): (title id, \[{"label", "name", "maker", "year", "power", "weight", "have", "give"}\]): the game's cars, one for all versions of it.
- [`data_rows(gt5, tid)`](../../GT5/scripts/car_goals.py#L116): The game's own list of cars (its premium ones on 1.00).
- [`slug(maker)`](../../GT5/scripts/car_goals.py#L131)
- [`fits(kind, rule)`](../../GT5/scripts/car_goals.py#L135)
- [`goals(gt5, title)`](../../GT5/scripts/car_goals.py#L155)
- [`show(gt5, title)`](../../GT5/scripts/car_goals.py#L183)
- [`claim(gt5, title, gid, force)`](../../GT5/scripts/car_goals.py#L188)
- [`words(r)`](../../GT5/scripts/car_goals.py#L210)
- [`main(argv=None)`](../../GT5/scripts/car_goals.py#L218)

## car_model.py

[GT5/scripts/car\_model.py](../../GT5/scripts/car_model.py), 2161 lines

A car model of the player's own, made into the game's car model files.

car\_model.py build \<mod folder\> --code \<model code\> --donor \<label or model code\> --out \<folder\> \[--files \<folder\>\] \[--wheels \<axles,front track,rear track\>\] car\_model.py check \<a car model file of the game\> reads it, writes it again and says whether it is the same car\_model.py info \<body.glb\> what the converter sees in a model

`build` reads \<mod folder\>\\body.glb and writes \<out\>\\car\\race\\\<code\> and \<out\>\\car\\hq\\\<code\>. It ends with 0, or with 1 and one plain line that says what is wrong. The same input gives the same output. \<out\>\\body.txt gets the body's sizes for the game's list of cars.

- [`Model.__init__(self, data, name='the file')`](../../GT5/scripts/car_model.py#L32)
- [`Model.u32(self, a, n=None)`](../../GT5/scripts/car_model.py#L53): numbers
- [`Model.u16(self, a)`](../../GT5/scripts/car_model.py#L58)
- [`Model.floats(self, a, n)`](../../GT5/scripts/car_model.py#L61)
- [`Model.text(self, a)`](../../GT5/scripts/car_model.py#L64)
- [`Model._p(self, a)`](../../GT5/scripts/car_model.py#L68): addresses
- [`Model._block(self, a, size, name)`](../../GT5/scripts/car_model.py#L74)
- [`Model._text(self, a)`](../../GT5/scripts/car_model.py#L80)
- [`Model._list(self, a, count, size, name, each=None)`](../../GT5/scripts/car_model.py#L85): An address of a list of `count` records of `size` bytes.
- [`Model._names(self, a, count, name)`](../../GT5/scripts/car_model.py#L96)
- [`Model._walk(self)`](../../GT5/scripts/car_model.py#L99)
- [`Model._vertex_format(self, a)`](../../GT5/scripts/car_model.py#L169)
- [`Model._part(self, a)`](../../GT5/scripts/car_model.py#L176)
- [`Model._packed(self, e)`](../../GT5/scripts/car_model.py#L194): Triangles in the packed form that the console's side processors unpack.
- [`Model._twelve(self, b)`](../../GT5/scripts/car_model.py#L215)
- [`Model._level(self, a)`](../../GT5/scripts/car_model.py#L219)
- [`Model._six(self, q)`](../../GT5/scripts/car_model.py#L224)
- [`Model._segment(self, g)`](../../GT5/scripts/car_model.py#L228)
- [`Model._materials(self, m)`](../../GT5/scripts/car_model.py#L238)
- [`Model._textures(self, t)`](../../GT5/scripts/car_model.py#L267)
- [`Model._programs(self, t)`](../../GT5/scripts/car_model.py#L288)
- [`Model._params(self, v)`](../../GT5/scripts/car_model.py#L340)
- [`Model._list88(self, a)`](../../GT5/scripts/car_model.py#L351)
- [`New.__init__(self, data=b'', align=16, graphics=False)`](../../GT5/scripts/car_model.py#L362)
- [`join(model, keep, new=(), moved=None, drop=None)`](../../GT5/scripts/car_model.py#L370): Writes a file again. `keep`: pieces (start, end) of the old file in their order; `new`: New pieces, put at the end of their part; `moved`: {where an address stands in the old file
- [`check_pieces(m)`](../../GT5/scripts/car_model.py#L440): Is every packed part of a finished file (a Model) whole? The jobs on the game's side processors believe what a piece's head says and have nothing that stops them
- [`_list_fits(d, at, tris, corners)`](../../GT5/scripts/car_model.py#L451): Does a packed list of triangles name as many corners as the game will take from it, and only some that are there? See open\_roof.read\_list.
- [`_pieces(m)`](../../GT5/scripts/car_model.py#L466)
- [`words(name)`](../../GT5/scripts/car_model.py#L533): FrontLeft\_Wheel.001 -\> \['front', 'left', 'wheel', '001'\]
- [`is_wheel(name)`](../../GT5/scripts/car_model.py#L549)
- [`kind_of(name, see_through, metal, rough)`](../../GT5/scripts/car_model.py#L556)
- [`number(v, least, most, default)`](../../GT5/scripts/car_model.py#L575): A number of the file, or the default when it is none.
- [`Glb.__init__(self, data)`](../../GT5/scripts/car_model.py#L586)
- [`Glb.items(self, name, kind, of=None)`](../../GT5/scripts/car_model.py#L619)
- [`Glb.item(self, name, i)`](../../GT5/scripts/car_model.py#L623)
- [`Glb.view(self, i)`](../../GT5/scripts/car_model.py#L629)
- [`Glb.count(self, i)`](../../GT5/scripts/car_model.py#L636): How many entries an accessor says it has; nothing is read.
- [`Glb.read(self, i, parts)`](../../GT5/scripts/car_model.py#L643): An accessor as a flat list of numbers and how many entries it has.
- [`wheel_boxes(g, i, at, left)`](../../GT5/scripts/car_model.py#L669): Where a piece with wheels is, in the game's axes: \[(lowest corner, highest corner)\], one for each wheel in it. Nothing: it can't be told. left: how many points may still be read for this, in all.
- [`box_of(P)`](../../GT5/scripts/car_model.py#L697)
- [`stand_of(boxes)`](../../GT5/scripts/car_model.py#L701): How a model stands on its own four wheels, from the boxes of all their pieces: the distance between the axles, the front and the rear track, and the place on the ground in the middle between them. None
- [`times(a, b)`](../../GT5/scripts/car_model.py#L729): Two 4 x 4 matrices, a's rows by b's columns, both kept by columns as in the file.
- [`place_of(node)`](../../GT5/scripts/car_model.py#L734)
- [`Material.__init__(self, name='', kind='matt')`](../../GT5/scripts/car_model.py#L747)
- [`Material.shown(self)`](../../GT5/scripts/car_model.py#L752)
- [`read_body(data)`](../../GT5/scripts/car_model.py#L756): The triangles of a body, by material, in the game's axes (front = -z), the pictures (bytes of the PNG or JPEG files), the number of triangles, that of the wheels, and how it stands on those (stand\_of).
- [`_read_body(g)`](../../GT5/scripts/car_model.py#L765)
- [`triangles_of(g, p, mode, at, mat)`](../../GT5/scripts/car_model.py#L891)
- [`unit(v)`](../../GT5/scripts/car_model.py#L954)
- [`check_size(mats)`](../../GT5/scripts/car_model.py#L959): Is it as big as a car, does it stand where a car stands? The model's own axes in the words: front +Z, ground y = 0.
- [`Picture.__init__(self, data, name)`](../../GT5/scripts/car_model.py#L988)
- [`Picture._size(d)`](../../GT5/scripts/car_model.py#L1003)
- [`Picture._plain_png(d)`](../../GT5/scripts/car_model.py#L1022): Only the parts that make the picture: colour notes would change the colours, and only in some readers.
- [`Picture.levels(self, w, h)`](../../GT5/scripts/car_model.py#L1034): The picture w x h large and each half of it down to 1 x 1, the largest first.
- [`Picture._gdi(self, sizes)`](../../GT5/scripts/car_model.py#L1045)
- [`Picture._pillow(self, sizes)`](../../GT5/scripts/car_model.py#L1119)
- [`Picture._own(self, sizes)`](../../GT5/scripts/car_model.py#L1130)
- [`half(w, h, px)`](../../GT5/scripts/car_model.py#L1149)
- [`read_png(d)`](../../GT5/scripts/car_model.py#L1163)
- [`dxt(w, h, px, alpha=None)`](../../GT5/scripts/car_model.py#L1229): DXT1, or DXT5 with one strength for the whole picture (alpha 0-255) or the picture's own (alpha = -1).
- [`alpha_block(a)`](../../GT5/scripts/car_model.py#L1284)
- [`to_screen(v)`](../../GT5/scripts/car_model.py#L1295): Light (0-1) as the number a picture holds.
- [`tinted(px, colour)`](../../GT5/scripts/car_model.py#L1301): The picture times a colour (in light, as glTF says).
- [`Texture.__init__(self, w, h, form, levels)`](../../GT5/scripts/car_model.py#L1328)
- [`Texture.cut(self, top)`](../../GT5/scripts/car_model.py#L1331)
- [`plain_picture(w, h, colour)`](../../GT5/scripts/car_model.py#L1338)
- [`ramp_bytes(colour)`](../../GT5/scripts/car_model.py#L1342): The 64 x 4 picture that colours the paint: row 1, a little darker where the surface turns away; the other rows are white.
- [`paint_only(ramp)`](../../GT5/scripts/car_model.py#L1352): A car's own colour picture with row 1, the paint, kept and the others white: many cars colour their seats or their roof with those.
- [`Part.__init__(self, kind, group, points, step, second=True)`](../../GT5/scripts/car_model.py#L1363)
- [`Group.__init__(self, kind, material=None)`](../../GT5/scripts/car_model.py#L1381)
- [`Group.cell(self, m)`](../../GT5/scripts/car_model.py#L1385)
- [`pack_normal(n)`](../../GT5/scripts/car_model.py#L1392)
- [`group_body(mats, down)`](../../GT5/scripts/car_model.py#L1396): The model's materials sorted into what is drawn in one go; places moved down to where the donor's ground is.
- [`shift_of(t, k, r)`](../../GT5/scripts/car_model.py#L1420): The whole number that brings the three places of a triangle between -1 and 1, or None when they are too far apart.
- [`repeats(g, k)`](../../GT5/scripts/car_model.py#L1428)
- [`corners(g, down, lo, hi, step, out_by=0.0)`](../../GT5/scripts/car_model.py#L1435): The triangles of a group as the bytes of their corners.
- [`pieces_of(tris)`](../../GT5/scripts/car_model.py#L1461): No more than 65,000 corners a part.
- [`power(n, most)`](../../GT5/scripts/car_model.py#L1467)
- [`textures_of(g, pictures, cache)`](../../GT5/scripts/car_model.py#L1474): What the materials of a group need: colour with mirroring, the selection picture of paint and glass, the glowing one of headlights.
- [`draws(parts, how)`](../../GT5/scripts/car_model.py#L1529)
- [`switch(what, cases)`](../../GT5/scripts/car_model.py#L1533): A piece of a draw script: one of several ways, by a number of the car; as the game's own files write it.
- [`drawn_by(script)`](../../GT5/scripts/car_model.py#L1549): The numbers of the parts a draw script names, whichever way its switches go.
- [`box_points(lo, hi)`](../../GT5/scripts/car_model.py#L1565)
- [`Donor.__init__(self, m, base)`](../../GT5/scripts/car_model.py#L1571)
- [`Donor.wheels(self)`](../../GT5/scripts/car_model.py#L1610): The far tyres, one by one: {(right, rear): (numbers of its corners, lowest corner, highest corner)}
- [`Donor.stand(self, place)`](../../GT5/scripts/car_model.py#L1621): Put them where the car's wheels are: distance between the axles, front track, rear track in metres; None: as the donor has it.
- [`places(stand, given=None)`](../../GT5/scripts/car_model.py#L1636): (distance between the axles, front track, rear track): car.txt's where it has them, else the model's own wheels', else None for the donor's.
- [`given_of(text)`](../../GT5/scripts/car_model.py#L1641): "2.500,1.420,-" from the command line, metres; -: not given.
- [`build_file(base, donor, body, code)`](../../GT5/scripts/car_model.py#L1654): One finished file. body: what prepare() made.
- [`check_script(s, a, z)`](../../GT5/scripts/car_model.py#L1976): The wheels' piece of a draw script of the base starts and ends where it should (another file would be a surprise).
- [`prepare(data, donor, colours=None, given=None)`](../../GT5/scripts/car_model.py#L1982): body.glb as the pieces both files are built from. given: axles and tracks as car.txt has them (places).
- [`model_of(folder, kind, code)`](../../GT5/scripts/car_model.py#L2015)
- [`too_big(data, kind)`](../../GT5/scripts/car_model.py#L2024): Is a finished file more than the game has room for? -\> None, or (does it help to make the pictures smaller, the line for the player)
- [`build(mod, code, donor, out, files='mods_dump', colours=None, facts=None, given=None)`](../../GT5/scripts/car_model.py#L2039)
- [`code_of(label, facts)`](../../GT5/scripts/car_model.py#L2082): A car's model code by its label, from the list the game writes for the launcher (mods\\car\_facts.txt).
- [`main(argv)`](../../GT5/scripts/car_model.py#L2095)
- [`run(argv, what=None, sentence='The model could not be converted.')`](../../GT5/scripts/car_model.py#L2140): main(), and whatever goes wrong ends in one plain line: the last one, the only one the player sees. The kind of an error stands before it.

## car_picture.py

[GT5/scripts/car\_picture.py](../../GT5/scripts/car_picture.py), 151 lines

The small picture of an own car for the menus, drawn from its body.glb when its folder has no thumb.png.

car\_picture.py \<body.glb\> \<where to write the PNG\> \[\<the donor's car/race file\> \<the file of the car the converter builds on\> \[\<axles,tracks\>\]\]

192 x 108, see-through round the car, seen from the front left like the game's own. The wheels stand where the car's stand (car\_model.py's --wheels, its own, the donor's); without the two files there are none. The body is read by car\_model.py. Needs nothing but Python.

- [`wheels_of(donor, base, place)`](../../GT5/scripts/car_picture.py#L27): (x of the outer side, height of the middle, z, radius, width) of the four wheels, the ground at 0.
- [`wheel(x, y, z, r, w)`](../../GT5/scripts/car_picture.py#L35): A tyre and its rim as (colour, spot, triangles).
- [`draw(things)`](../../GT5/scripts/car_picture.py#L51): things: (colour, spot, triangles, picture or None). The picture's bytes, R G B A.
- [`png(px)`](../../GT5/scripts/car_picture.py#L118)
- [`main(argv)`](../../GT5/scripts/car_picture.py#L124)

## car_share.py

[GT5/scripts/car\_share.py](../../GT5/scripts/car_share.py), 708 lines

Send a car from your garage to a friend, and put the cars friends send you into your garage.

Run it with the install's own Python, from the GT5 folder, with the game closed:

..\\venv\\Scripts\\python.exe scripts\\car\_share.py list ..\\venv\\Scripts\\python.exe scripts\\car\_share.py upload 3 (share: you keep the car) ..\\venv\\Scripts\\python.exe scripts\\car\_share.py upload 3 --give (give: the car leaves your garage) ..\\venv\\Scripts\\python.exe scripts\\car\_share.py download ABCDEF ..\\venv\\Scripts\\python.exe scripts\\car\_share.py export 3 my\_car.gt5car \[--give\] ..\\venv\\Scripts\\python.exe scripts\\car\_share.py import my\_car.gt5car

- [`cp_span(blob)`](../../GT5/scripts/car_share.py#L102): Where the car's data is in a carparameter blob: (start, length, version), or None in another shape.
- [`cp_fields(blob)`](../../GT5/scripts/car_share.py#L155): The known numbers of a carparameter blob: {garage\_id, code, colour, odometer, version}, or None.
- [`cp_with_id(blob, garage_id)`](../../GT5/scripts/car_share.py#L166): The blob with the car's garage number changed, nothing else.
- [`car_ok(row)`](../../GT5/scripts/car_share.py#L174): Why this garage row can't be sent, or "": its carparameter in the known shape, agreeing with the row.
- [`release_of(raw)`](../../GT5/scripts/car_share.py#L194): ------------------------------------------------------------------ the save
- [`read_save(a)`](../../GT5/scripts/car_share.py#L198): (title id, the GAME copy's bytes, number places, its rows {id: row}, view of the garage).
- [`usrdir(a, tid)`](../../GT5/scripts/car_share.py#L210)
- [`set_pictures_aside(a, tid, garage_id)`](../../GT5/scripts/car_share.py#L214): The game's pictures of the car with this garage number (USRDIR\\car\\\<L\|M\|S\>\\\<user\>\\\<id, hex\>.png) become .removed: the game draws them again for whatever car has that number now.
- [`summary_of(row)`](../../GT5/scripts/car_share.py#L234)
- [`fingerprint(cols, garage_id)`](../../GT5/scripts/car_share.py#L242): The same car gives the same fingerprint in any garage: its columns, blobs with the garage number at 0.
- [`pack_car(tid, release, row, kind)`](../../GT5/scripts/car_share.py#L257): The .gt5car file's bytes and its car.json (as a dict) for one garage row.
- [`unpack_car(data)`](../../GT5/scripts/car_share.py#L288): car.json of a .gt5car file, checked, with its columns as the database takes them (blobs as bytes).
- [`write_file(path, data)`](../../GT5/scripts/car_share.py#L333)
- [`read_car_file(path)`](../../GT5/scripts/car_share.py#L348)
- [`cars_dir(a)`](../../GT5/scripts/car_share.py#L356)
- [`safe_name(text)`](../../GT5/scripts/car_share.py#L360)
- [`add_car(a, info)`](../../GT5/scripts/car_share.py#L365): Put the car of a checked car.json into the garage (both copies of a 2.xx save). Returns edit()'s answer.
- [`remove_car(a, gid, blob)`](../../GT5/scripts/car_share.py#L428): Take the car that was just packed out of the garage (the same data, or nothing changes).
- [`received(a)`](../../GT5/scripts/car_share.py#L456): {give id: when} of the given cars this PC took (GT5\\cars\\received.txt).
- [`note_received(a, info)`](../../GT5/scripts/car_share.py#L469)
- [`keep_given(a, data, info, code)`](../../GT5/scripts/car_share.py#L478): The sender's own copy of a given car (GT5\\cars\\given): the car is never only on the server.
- [`pick_row(a, gid, give)`](../../GT5/scripts/car_share.py#L486)
- [`cmd_list(a)`](../../GT5/scripts/car_share.py#L508): ------------------------------------------------------------------ commands
- [`cmd_export(a)`](../../GT5/scripts/car_share.py#L525)
- [`cmd_info(a)`](../../GT5/scripts/car_share.py#L539)
- [`cmd_import(a)`](../../GT5/scripts/car_share.py#L545)
- [`server(a)`](../../GT5/scripts/car_share.py#L552)
- [`http(a, method, path, body=None, ctype='application/octet-stream')`](../../GT5/scripts/car_share.py#L556)
- [`code_of(text)`](../../GT5/scripts/car_share.py#L577)
- [`cmd_upload(a)`](../../GT5/scripts/car_share.py#L584)
- [`fetch(a, code)`](../../GT5/scripts/car_share.py#L610)
- [`cmd_fetch(a)`](../../GT5/scripts/car_share.py#L617)
- [`cmd_download(a)`](../../GT5/scripts/car_share.py#L625)
- [`main(argv=None)`](../../GT5/scripts/car_share.py#L656)

## career_card.py

[GT5/scripts/career\_card.py](../../GT5/scripts/career_card.py), 174 lines

What the career card shows, read from the save: nothing is changed, so the game may be running.

Run it with the install's own Python, from the GT5 folder:

..\\venv\\Scripts\\python.exe scripts\\career\_card.py read ..\\venv\\Scripts\\python.exe scripts\\career\_card.py picture --id 12

Commands: read A-Spec and B-Spec level, wins, golds, cars, the distance on the cars' odometers and up to 24 cars to choose from, the favourite first (with --json also its picture). picture One car's picture (--json: as base64; else --out FILE.png).

Options: --gt5 DIR The GT5 folder (default: the one this script is in). --title-id ID Which save, when there is more than one release's (e.g. BCES00569). --id N picture: the car's number in the garage. --out FILE picture: where to write it. --json One line of JSON instead of sentences (the launcher's window).

- [`car_drawn(png)`](../../GT5/scripts/career_card.py#L47): Whether a picture out of the garage shows a car: the game leaves the row at the top nearly clear, or of one colour. An early version of the port saved a few with whatever lay in that memory before.
- [`picture_of(gt5, tid, garage_id)`](../../GT5/scripts/career_card.py#L68): The PNG the game drew of the car with this garage number, or None.
- [`b64(png)`](../../GT5/scripts/career_card.py#L95)
- [`cmd_read(a)`](../../GT5/scripts/career_card.py#L99)
- [`cmd_picture(a)`](../../GT5/scripts/career_card.py#L131)
- [`main()`](../../GT5/scripts/career_card.py#L142)

## career_cup.py

[GT5/scripts/career\_cup.py](../../GT5/scripts/career_cup.py), 488 lines

Championships of one's own: a name, a car, the rivals' cars, up to twelve races, points; to drive, to keep and to share.

- [`number(v, lo, hi, usual)`](../../GT5/scripts/career_cup.py#L52): ------------------------------------------------------------------ what a championship is
- [`label(v)`](../../GT5/scripts/career_cup.py#L56)
- [`among(v, those, usual)`](../../GT5/scripts/career_cup.py#L60)
- [`clean(name, most=32)`](../../GT5/scripts/career_cup.py#L64): A name out of a code or a file: one line, no signs of XML, no halves of letters, nothing that can't be seen or turns the writing round.
- [`whole(o)`](../../GT5/scripts/career_cup.py#L70): Only what is known, within its limits: codes come from anybody.
- [`encode(c)`](../../GT5/scripts/career_cup.py#L89): The code: the championship as a short list, packed, with a check over it.
- [`pack(short, prefix, version)`](../../GT5/scripts/career_cup.py#L96)
- [`unpack(text, prefix, version)`](../../GT5/scripts/career_cup.py#L102): The list in a code; ValueError and its like when it isn't whole.
- [`decode(text)`](../../GT5/scripts/career_cup.py#L114)
- [`places(gt5)`](../../GT5/scripts/career_cup.py#L126): ------------------------------------------------------------------ the list
- [`kept(gt5)`](../../GT5/scripts/career_cup.py#L130): {number: championship}, those that can be read.
- [`keep(gt5, c, n=0)`](../../GT5/scripts/career_cup.py#L144)
- [`missing(c, w)`](../../GT5/scripts/career_cup.py#L151): What this release of the game doesn't have of it.
- [`sort_of(w, l)`](../../GT5/scripts/career_cup.py#L158): A car for the road or one for the circuit: they don't mix.
- [`near(w, car, n)`](../../GT5/scripts/career_cup.py#L163): The n cars whose strength is closest, of the same sort.
- [`short_name(w, car)`](../../GT5/scripts/career_cup.py#L170): "NSX": the car without its year and what stands in brackets.
- [`title(w, car, r)`](../../GT5/scripts/career_cup.py#L177)
- [`idea(w, seed)`](../../GT5/scripts/career_cup.py#L181)
- [`week(w, many=3)`](../../GT5/scripts/career_cup.py#L196): \[(seed, championship)\]: some for this week.
- [`build(w, c, gen)`](../../GT5/scripts/career_cup.py#L203): The state of a championship before its first race, in the shape of a season (career\_season\_rules.py).
- [`drove(state, w, step, pos, order=None, ms=0)`](../../GT5/scripts/career_cup.py#L245): A race of it is over; pos 0: without the player. Returns what is to be said of it.
- [`follow(gt5, state, w)`](../../GT5/scripts/career_cup.py#L273)
- [`row(w, n, c)`](../../GT5/scripts/career_cup.py#L281): ------------------------------------------------------------------ what the launcher shows
- [`show(gt5, w, state, lang)`](../../GT5/scripts/career_cup.py#L291)
- [`going(state, w, lang)`](../../GT5/scripts/career_cup.py#L302): The one that is driven.
- [`one(gt5, a)`](../../GT5/scripts/career_cup.py#L313)
- [`start_of(path)`](../../GT5/scripts/career_cup.py#L320): The text of a file somebody sent: it may be anything, of any size.
- [`read(arg)`](../../GT5/scripts/career_cup.py#L329): A code, or a file that has one in it or is one of keep's.
- [`put_away(gt5, state)`](../../GT5/scripts/career_cup.py#L343)
- [`best(gt5, state, write=True)`](../../GT5/scripts/career_cup.py#L350): A championship that was driven to its end: the place in the list, when it is better than the one there.
- [`act(a)`](../../GT5/scripts/career_cup.py#L362)
- [`text(r)`](../../GT5/scripts/career_cup.py#L462)
- [`main(argv=None)`](../../GT5/scripts/career_cup.py#L476)

## career_licence.py

[GT5/scripts/career\_licence.py](../../GT5/scripts/career_licence.py), 516 lines

Licence tests and missions of one's own: a car, a track, a time or a place for each medal; to drive, to keep and to share.

..\\venv\\Scripts\\python.exe scripts\\career\_licence.py show ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py keep FILE \[--id N\] the licence of a file (JSON as "show" gives it under "whole") into the list ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py start N\|--seed N its tests into the game; those of another one leave it ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py off no tests in the game ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py code N GT5L-..., to send to somebody ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py export N FILE the same as a small file ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py open CODE\|FILE somebody else's, into the list ..\\venv\\Scripts\\python.exe scripts\\career\_licence.py drop N

- [`whole(o)`](../../GT5/scripts/career_licence.py#L76): Only what is known, within its limits: codes come from anybody.
- [`sign(t)`](../../GT5/scripts/career_licence.py#L97): What a test is, in short: a time or a place belongs to it as long as nothing of this changes, in whatever licence it stands.
- [`aims(s, t, best=None)`](../../GT5/scripts/career_licence.py#L103): (gold, silver, bronze, its maker's time) in milliseconds, or the last places that are worth them; 0: none.
- [`medal(t, aim, best)`](../../GT5/scripts/career_licence.py#L111): What the best of a test is worth, as gt5\_career.h: medal has it for one try. "set": the player's own time is what the medals follow from.
- [`encode(s, best)`](../../GT5/scripts/career_licence.py#L124): The code: the licence as a short list, packed, with a check over it. Its times are the ones that were driven.
- [`decode(text)`](../../GT5/scripts/career_licence.py#L141)
- [`read(arg)`](../../GT5/scripts/career_licence.py#L162): A code, or a file that has one in it or is one of keep's.
- [`places(gt5)`](../../GT5/scripts/career_licence.py#L177): ------------------------------------------------------------------ the list
- [`numbers(gt5)`](../../GT5/scripts/career_licence.py#L181)
- [`kept(gt5)`](../../GT5/scripts/career_licence.py#L185): {number: {"set", "best": {sign: {"ms" or "pos"}}, "gen": the number its tests had in the game last, "signs": which tests those were}}, or {"trouble": "newer" (a later version of the port wrote it) or "unread"}
- [`store(gt5, n, rec)`](../../GT5/scripts/career_licence.py#L209)
- [`add(gt5, s)`](../../GT5/scripts/career_licence.py#L213)
- [`settle(gt5, have)`](../../GT5/scripts/career_licence.py#L220): What was driven since the last look: the best of each test into the list. The same log may be read as often as one likes.
- [`missing(t, w)`](../../GT5/scripts/career_licence.py#L240): What this release of the game doesn't have of a test.
- [`idea(w, seed)`](../../GT5/scripts/career_licence.py#L246): Six tests with one car, from one rival to a full field. They ask for places only: a time has to be driven by somebody first.
- [`week(w, many=3)`](../../GT5/scripts/career_licence.py#L268)
- [`field(w, t)`](../../GT5/scripts/career_licence.py#L274): \[(driver, car, colour, skill)\] of the others, the quickest first. Drawn from what the test is: everybody meets the same ones.
- [`race_file(w, s, t, best, gen, step)`](../../GT5/scripts/career_licence.py#L290)
- [`clock(ms)`](../../GT5/scripts/career_licence.py#L313)
- [`say_lines(s, t, best, step, lang)`](../../GT5/scripts/career_licence.py#L317): The lines of say.txt for a test. {0} is what was driven, put in by the game.
- [`files(w, rec, gen, lang)`](../../GT5/scripts/career_licence.py#L342): {name: text} of what the game reads. A test whose car or track isn't in this game is left out; the others keep their numbers.
- [`new_number(gt5, have)`](../../GT5/scripts/career_licence.py#L355): A number of its own whenever other tests go into the game: the log knows them by it.
- [`into_game(gt5, w, have, n, lang)`](../../GT5/scripts/career_licence.py#L363)
- [`test_row(w, s, t, best)`](../../GT5/scripts/career_licence.py#L378): ------------------------------------------------------------------ what the launcher shows
- [`row(w, n, rec, on=0)`](../../GT5/scripts/career_licence.py#L387)
- [`show(gt5, w, have, on)`](../../GT5/scripts/career_licence.py#L400)
- [`act(a)`](../../GT5/scripts/career_licence.py#L408)
- [`text(r)`](../../GT5/scripts/career_licence.py#L490)
- [`main(argv=None)`](../../GT5/scripts/career_licence.py#L504)

## career_race.py

[GT5/scripts/career\_race.py](../../GT5/scripts/career_race.py), 710 lines

Races that follow one another in GT Mode: rivals, a run with one car, the Nurburgring in traffic.

..\\venv\\Scripts\\python.exe scripts\\career\_race.py rivals show\|on\|off\|new\|claim \[N\] ..\\venv\\Scripts\\python.exe scripts\\career\_race.py run show\|on\|off\|new --car ID ..\\venv\\Scripts\\python.exe scripts\\career\_race.py traffic show\|on\|off\|set \[--cars light\|medium\|heavy\] \[--time day\|evening\|night\]

- [`patient(do, path)`](../../GT5/scripts/career_race.py#L66): What do() gives; None when the file isn't there. A file another program holds for a moment (a virus scanner, a sync program, the game) is tried again. Held for longer, that is said
- [`text_of(path)`](../../GT5/scripts/career_race.py#L80)
- [`alone(gt5)`](../../GT5/scripts/career_race.py#L86): One script at a time on the career's files: each of them reads events.txt, changes its own line and writes the whole. The system lets go of the lock by itself when a script ends, however it ends.
- [`folder(gt5)`](../../GT5/scripts/career_race.py#L117): ------------------------------------------------------------------ the log, by the same rules as gt5\_career.h
- [`count(x)`](../../GT5/scripts/career_race.py#L121): Whether a word of a file is a number as the port writes them.
- [`entries(gt5)`](../../GT5/scripts/career_race.py#L126): \[{"at", "kind", "gen", "step", "end", "pos", "cars", "ms", "ai", "session", "order", "fault"}\] of results.txt.
- [`won(e)`](../../GT5/scripts/career_race.py#L141)
- [`follow(kind, gen, steps, log, session=0)`](../../GT5/scripts/career_race.py#L145): What the log says of one ladder or run: {"next" (0 = none left), "won": {step}, "best": the longest row of wins}. session: the running game's, whose race begun and not ended is lost
- [`load(gt5, kind)`](../../GT5/scripts/career_race.py#L177): ------------------------------------------------------------------ what is on
- [`save(gt5, kind, state)`](../../GT5/scripts/career_race.py#L185)
- [`kinds_on(gt5)`](../../GT5/scripts/career_race.py#L189): {kind: (gen, races)} of events.txt; of a season also the race that is next.
- [`switch(gt5, kind, gen=0, steps=0, *more)`](../../GT5/scripts/career_race.py#L199)
- [`strength(c)`](../../GT5/scripts/career_race.py#L214): ------------------------------------------------------------------ the cars
- [`car_list(gt5, title, prizes=False)`](../../GT5/scripts/career_race.py#L218): The cars with power and weight, weakest first; prizes: only the ones a coupon can give.
- [`near(cars, want, most=1.12, least=8)`](../../GT5/scripts/career_race.py#L235): The cars about as strong as `want`: within `most`, else the `least` nearest.
- [`known_tracks(gt5, title, wanted)`](../../GT5/scripts/career_race.py#L241)
- [`event(name, track, laps, cars, count, skill, prize, mark, time='12:00', rules=None, ...)`](../../GT5/scripts/career_race.py#L247): One \<event\> as text. entries: the grid's own \<entry\> blocks instead of a field the game draws from `cars`. race, options
- [`entry(player, car='', at=None, speed=0, driver=None, group=0, colour=None, wait=0)`](../../GT5/scripts/career_race.py#L284): driver: (name, how well it brakes, how well it corners) of one of our own; without it the game draws one, with entry\_generate's skill.
- [`short(name)`](../../GT5/scripts/career_race.py#L304): As the game writes its drivers, "N.Vance": its lists cut a name after nine letters.
- [`mark(kind, gen, step, practice=False)`](../../GT5/scripts/career_race.py#L310): How the port knows the race again: the times of its weather, which stays as it is all race (gt5\_career.h: pack()).
- [`write_events(gt5, kind, events)`](../../GT5/scripts/career_race.py#L321)
- [`next_gen(gt5, kind)`](../../GT5/scripts/career_race.py#L329): A number of its own for each ladder or run: the log knows them apart by it.
- [`named(gt5, title, labels)`](../../GT5/scripts/career_race.py#L339): {label: name}: the game's own names where they are known, else the label made readable.
- [`lang_of(lang)`](../../GT5/scripts/career_race.py#L346)
- [`write_say(gt5, kind, lang)`](../../GT5/scripts/career_race.py#L350): What is said before a race and after it, for the game to show: "race \<tab\> start\|won\|lost \<tab\> name \<tab\> line".
- [`likes(p, facts)`](../../GT5/scripts/career_race.py#L376): Whether a car is one of those a rival likes.
- [`make_rivals(gt5, title, seed=None)`](../../GT5/scripts/career_race.py#L382)
- [`prize_id(s, n, kind='rival')`](../../GT5/scripts/career_race.py#L414): A rival's car, or a run's, in the save's own list of what was given (save\_edit.py).
- [`tries(gt5, kind, gen)`](../../GT5/scripts/career_race.py#L419): {race: {"starts": how often it was begun up to the first win, "ms": the quickest win}}
- [`show_rivals(gt5, title, lang='')`](../../GT5/scripts/career_race.py#L433)
- [`claim(gt5, title, n, force)`](../../GT5/scripts/career_race.py#L457)
- [`claim_run(gt5, title, force)`](../../GT5/scripts/career_race.py#L466)
- [`give(gt5, title, label, force, prize)`](../../GT5/scripts/career_race.py#L475): A car as a prize: in the save once under this name (save\_edit.py).
- [`garage(gt5, title)`](../../GT5/scripts/career_race.py#L487): ------------------------------------------------------------------ a run with one car
- [`make_run(gt5, title, car_id, seed=None)`](../../GT5/scripts/career_race.py#L500)
- [`keep_run(gt5, state)`](../../GT5/scripts/career_race.py#L540): Which car each run was driven with, for the list of the best ones.
- [`show_run(gt5, title, lang='')`](../../GT5/scripts/career_race.py#L551)
- [`make_traffic(gt5, title, amount, time, seed=None)`](../../GT5/scripts/career_race.py#L579): ------------------------------------------------------------------ traffic
- [`show_traffic(gt5, title, lang='')`](../../GT5/scripts/career_race.py#L603)
- [`act(a)`](../../GT5/scripts/career_race.py#L618)
- [`words(kind, r)`](../../GT5/scripts/career_race.py#L660)
- [`main(argv=None)`](../../GT5/scripts/career_race.py#L674)

## career_rivals.py

[GT5/scripts/career\_rivals.py](../../GT5/scripts/career_rivals.py), 170 lines

The twelve rivals of career\_race.py: who they are, how they drive, what they drive and what they say. Data only.

A rival: name, track, laps, what a win pays; how well it brakes and corners against the skill of its place in the ladder; the cars it likes (makers, years, driven wheels; car\_race.py takes one of them as strong as its place asks for, or any other car where there is none); three lines: before the race, beaten, and when it wins.

## career_season.py

[GT5/scripts/career\_season.py](../../GT5/scripts/career_season.py), 554 lines

A racing career of its own: seasons, a table, teams, sponsors and rivals who remember the player.

- [`world(gt5, title=None)`](../../GT5/scripts/career_season.py#L41): ------------------------------------------------------------------ this install
- [`Trouble.__init__(self, why, missing=())`](../../GT5/scripts/career_season.py#L59)
- [`read(path)`](../../GT5/scripts/career_season.py#L64): The state in a file, None without the file. ValueError: it isn't one.
- [`load(gt5, kind, w, work)`](../../GT5/scripts/career_season.py#L81): The career that is going on, None without one, Trouble when it can't go on. work(state): all that is done with it whatever the command is; a state it fails on is as damaged as one that is no JSON.
- [`names(gt5, cars, tracks)`](../../GT5/scripts/career_season.py#L114)
- [`save(gt5, state, kind=KIND)`](../../GT5/scripts/career_season.py#L120)
- [`resting(gt5, kind)`](../../GT5/scripts/career_season.py#L131): A career in trouble leaves the game's list; this file remembers that it was in it, for when it can go on.
- [`rest(gt5, kind)`](../../GT5/scripts/career_season.py#L136)
- [`off(gt5, kind)`](../../GT5/scripts/career_season.py#L142): Out of the game's list, whatever the career's own files look like.
- [`is_on(gt5, kind)`](../../GT5/scripts/career_season.py#L148)
- [`new_number(gt5, kind=KIND)`](../../GT5/scripts/career_season.py#L152): The log knows the seasons apart by it (career\_race.py: next\_gen).
- [`race_file(state, w, x, kind, practice=False)`](../../GT5/scripts/career_season.py#L158): ------------------------------------------------------------------ the races as the game reads them (also a championship's: career\_cup.py)
- [`race_files(kind, state, w, lang)`](../../GT5/scripts/career_season.py#L176): {name: text}: every race still to come, its practice, how the table stands and what is said: the game goes on alone from race to race.
- [`write_races(gt5, kind, state, w, lang)`](../../GT5/scripts/career_season.py#L200)
- [`write_files(gt5, kind, files)`](../../GT5/scripts/career_season.py#L204): What the game reads of a kind: these files and no other race.
- [`finished(gt5, kind, gen)`](../../GT5/scripts/career_season.py#L216): {race: its first finish} of the log.
- [`follow(gt5, state, w)`](../../GT5/scripts/career_season.py#L225): What was driven since the last look. True: something was.
- [`car_row(w, c)`](../../GT5/scripts/career_season.py#L236): ------------------------------------------------------------------ what the launcher shows
- [`news_line(w, lang, item)`](../../GT5/scripts/career_season.py#L247)
- [`wish_line(s, lang)`](../../GT5/scripts/career_season.py#L265)
- [`sponsor_row(s, lang)`](../../GT5/scripts/career_season.py#L270)
- [`seat_row(w, s)`](../../GT5/scripts/career_season.py#L274)
- [`race_row(state, w, x)`](../../GT5/scripts/career_season.py#L282)
- [`next_row(state, w, x, lang)`](../../GT5/scripts/career_season.py#L290)
- [`slip_row(state, w, lang)`](../../GT5/scripts/career_season.py#L306)
- [`table_rows(state, w, rows)`](../../GT5/scripts/career_season.py#L320): The table, the first first; n: 0 the player, else the driver's number.
- [`show(gt5, title, state, w, lang)`](../../GT5/scripts/career_season.py#L331)
- [`prize_name(state, year)`](../../GT5/scripts/career_season.py#L364): ------------------------------------------------------------------ the commands
- [`claim(gt5, title, state, w, year, force)`](../../GT5/scripts/career_season.py#L368): The car a title was won with, for the real garage; where no gift can hold it, one of its class that a gift can.
- [`put_away(gt5, kind)`](../../GT5/scripts/career_season.py#L381): What there is of a career goes to career\\\<kind\>\\old as it is, and the files made from it go.
- [`is_there(gt5, kind)`](../../GT5/scripts/career_season.py#L395)
- [`cannot(t)`](../../GT5/scripts/career_season.py#L399): The answer to a command that needs a career that can go on.
- [`number(a)`](../../GT5/scripts/career_season.py#L405)
- [`act(a)`](../../GT5/scripts/career_season.py#L411)
- [`text(r)`](../../GT5/scripts/career_season.py#L498): For somebody without the launcher.
- [`main(argv=None)`](../../GT5/scripts/career_season.py#L513)
- [`run(ap, argv, doing, saying)`](../../GT5/scripts/career_season.py#L524): What the season's and the championship's commands have in common.

## career_season_data.py

[GT5/scripts/career\_season\_data.py](../../GT5/scripts/career_season_data.py), 106 lines

What the racing career (career\_season\_rules.py) is made of: the classes, the tracks, the drivers, the teams and the sponsors. Data only. All people, teams and sponsors are invented.

## career_season_rules.py

[GT5/scripts/career\_season\_rules.py](../../GT5/scripts/career_season_rules.py), 1032 lines

The rules of the racing career, without a file, without the game and without the launcher (career\_season.py has those).

A career is one plain dict (what state.json holds). Every draw comes from the career's own number and from what it is for (draw() below), so a career is another one for every player and the same one when it is repeated, whatever is asked first.

begin() the first small car, and the first season with it plan() what the races still to come look like: who stands where, who says what settle() a race was finished: points, money, the car, the people, the sponsors, and what happens until the next one sit\_out() a race without the player choose() after the last race: one of the offers for the next season buy, sell, repair, ride, sign, answer: what can be done between two races

- [`Fail.__init__(self, text, why='error')`](../../GT5/scripts/career_season_rules.py#L32)
- [`World.__init__(self, cars, tracks, colours=None)`](../../GT5/scripts/career_season_rules.py#L41)
- [`World.strength(self, label)`](../../GT5/scripts/career_season_rules.py#L46)
- [`World.fits(self, kind, label)`](../../GT5/scripts/career_season_rules.py#L50): Whether a car may start in a class.
- [`World.worth(self, kind, label)`](../../GT5/scripts/career_season_rules.py#L66): What it costs here as good as new: the game's own prices span too much for a small purse.
- [`World.home(self, label)`](../../GT5/scripts/career_season_rules.py#L74): The class a car belongs to: the first one it may start in.
- [`price(world, car)`](../../GT5/scripts/career_season_rules.py#L79): A used car: its worth, less for its distance and for its state.
- [`draw(state, *what)`](../../GT5/scripts/career_season_rules.py#L86): ------------------------------------------------------------------ draws
- [`mid(v, lo, hi)`](../../GT5/scripts/career_season_rules.py#L90)
- [`colour(world, label, r)`](../../GT5/scripts/career_season_rules.py#L94)
- [`first_cars(world, seed)`](../../GT5/scripts/career_season_rules.py#L100): Three old small cars to choose from, of three makers.
- [`person(i)`](../../GT5/scripts/career_season_rules.py#L116)
- [`begin(world, seed, first=0, rivals='auto', length='normal')`](../../GT5/scripts/career_season_rules.py#L120)
- [`own_car(state)`](../../GT5/scripts/career_season_rules.py#L133): ------------------------------------------------------------------ a season
- [`drives(state, rnd)`](../../GT5/scripts/career_season_rules.py#L137): The car the player has in a race: the guest race's, the team's or their own.
- [`laps(track, kind, length)`](../../GT5/scripts/career_season_rules.py#L142)
- [`calendar(state, world, kind)`](../../GT5/scripts/career_season_rules.py#L148): The tracks of a season: the last one is a great one, no place twice, rain once at most.
- [`centre(state, world, kind)`](../../GT5/scripts/career_season_rules.py#L174): What the field is built around: half the class, half the player's car.
- [`allowed(state, world, label)`](../../GT5/scripts/career_season_rules.py#L185): Whether a car may start this season: one of the class that doesn't leave the field standing.
- [`level(state)`](../../GT5/scripts/career_season_rules.py#L190)
- [`likes(d, car)`](../../GT5/scripts/career_season_rules.py#L194)
- [`pick_car(world, kind, want, r, taken, liked=None)`](../../GT5/scripts/career_season_rules.py#L199): A car of a class about as strong as `want`; one that is liked, and that nobody has yet, where there is one.
- [`share(state, d, team)`](../../GT5/scripts/career_season_rules.py#L210): What a driver's car is worth against the middle of the field: talent finds money, and so does a team.
- [`entry(state, world, kind, d, want, r, taken, team='')`](../../GT5/scripts/career_season_rules.py#L215)
- [`field(state, kind)`](../../GT5/scripts/career_season_rules.py#L224): The eleven of a season: those who know the player best come along, the rest as their talent suits the class.
- [`seats(state, kind, who)`](../../GT5/scripts/career_season_rules.py#L235): The teams of a class and who of the field drives for them, the best for the best; the player's own team has a seat less.
- [`season(state, world)`](../../GT5/scripts/career_season_rules.py#L254): A new season in state\["class"\], with state\["seat"\] or the player's own car.
- [`race(state, kind, track, step, win)`](../../GT5/scripts/career_season_rules.py#L300)
- [`guest(state, world, kind, step, who)`](../../GT5/scripts/career_season_rules.py#L307): The race in the middle: a team lends a car of another class. No points, good money, other people.
- [`grid_of(state, rnd)`](../../GT5/scripts/career_season_rules.py#L323)
- [`tell(state, what, *args)`](../../GT5/scripts/career_season_rules.py#L327): What happened, newest first.
- [`skill(state, kind, d)`](../../GT5/scripts/career_season_rules.py#L334): What the cars were chosen for (base) is in the cars; what was learned since is in the drivers.
- [`pace(state, world, kind, e)`](../../GT5/scripts/career_season_rules.py#L340): How fast a driver with a car is: a car a tenth stronger is worth about sixteen points of skill.
- [`start_place(state, rnd, r)`](../../GT5/scripts/career_season_rules.py#L345): Where the player starts: about where they finish of late, a little further back; a worn car costs places.
- [`left(state)`](../../GT5/scripts/career_season_rules.py#L357): The races that still count for the table.
- [`table(state)`](../../GT5/scripts/career_season_rules.py#L362): \[{"d", "points", "wins", "last"}\], the first first. last: the place in the race before.
- [`place_of(rows, d)`](../../GT5/scripts/career_season_rules.py#L380)
- [`foil(state, rnd, r)`](../../GT5/scripts/career_season_rules.py#L384): Who speaks before a race, and about what: (number of the entry, the reason).
- [`plan(state, world)`](../../GT5/scripts/career_season_rules.py#L424): Fills in the races still to come. Called after every change; what has been driven stays as it was.
- [`simulate(state, world, rnd, pos)`](../../GT5/scripts/career_season_rules.py#L441): The others in the order they come in, the player at `pos` (0: not there).
- [`prizes(rnd)`](../../GT5/scripts/career_season_rules.py#L450): What each place of a race pays.
- [`whole(order, rnd, state)`](../../GT5/scripts/career_season_rules.py#L455): The order the game wrote down, if it is one of these entries.
- [`current(state)`](../../GT5/scripts/career_season_rules.py#L461)
- [`settle(state, world, step, pos, order=None, ms=0, hits=0, more=False)`](../../GT5/scripts/career_season_rules.py#L465): The race `step` was finished on `pos`. Returns what it brought. more: the next one was driven too, as it was planned before this one.
- [`sit_out(state, world)`](../../GT5/scripts/career_season_rules.py#L512): The next race without the player.
- [`learn(state, pos)`](../../GT5/scripts/career_season_rules.py#L527): How strong the others are, when it is to suit the player: around the third place.
- [`remember(state, x, hits)`](../../GT5/scripts/career_season_rules.py#L533): What the eleven think of it.
- [`after(state, x)`](../../GT5/scripts/career_season_rules.py#L559): What the driver of the day says after the race: (entry, when, line).
- [`onward(state, world, replan=True)`](../../GT5/scripts/career_season_rules.py#L572): ------------------------------------------------------------------ between two races
- [`happen(state, world)`](../../GT5/scripts/career_season_rules.py#L585): The people go on living: somebody changes teams, a car that was sold turns up again, a team calls.
- [`release(state, e)`](../../GT5/scripts/career_season_rules.py#L632): The car a driver had from the player goes its own way again.
- [`market(state, world)`](../../GT5/scripts/career_season_rules.py#L640): Six used cars, other ones after every race.
- [`buy(state, world, n)`](../../GT5/scripts/career_season_rules.py#L664): ------------------------------------------------------------------ what the player does
- [`add_car(state, world, c)`](../../GT5/scripts/career_season_rules.py#L679)
- [`find(state, i)`](../../GT5/scripts/career_season_rules.py#L691)
- [`sale(world, c)`](../../GT5/scripts/career_season_rules.py#L698)
- [`may_sell(state, world, c)`](../../GT5/scripts/career_season_rules.py#L702): The car the season is driven with stays, unless there is another one for it.
- [`sell(state, world, i)`](../../GT5/scripts/career_season_rules.py#L707)
- [`repair_cost(world, c)`](../../GT5/scripts/career_season_rules.py#L723)
- [`repair(state, world, i)`](../../GT5/scripts/career_season_rules.py#L727)
- [`ride(state, world, i)`](../../GT5/scripts/career_season_rules.py#L737)
- [`offers(state, world)`](../../GT5/scripts/career_season_rules.py#L746): Three sponsors who would like to, as long as there is a place for one.
- [`sign(state, world, n)`](../../GT5/scripts/career_season_rules.py#L786)
- [`wished(state, world, x)`](../../GT5/scripts/career_season_rules.py#L793): What the race did for the sponsors; those whose wish is met pay and are done.
- [`seat(state, world, kind, team, r, years=0)`](../../GT5/scripts/career_season_rules.py#L831): ------------------------------------------------------------------ the teams
- [`take_seat(state, s)`](../../GT5/scripts/career_season_rules.py#L848): The player is in; who sat there looks for another place and doesn't forget it.
- [`answer(state, world, yes)`](../../GT5/scripts/career_season_rules.py#L861): A team called in the middle of the season.
- [`finish(state, world)`](../../GT5/scripts/career_season_rules.py#L873): ------------------------------------------------------------------ after the last race
- [`choices(state, world)`](../../GT5/scripts/career_season_rules.py#L918): The offers for the next season, the highest class first. There is always one that costs nothing.
- [`choose(state, world, n)`](../../GT5/scripts/career_season_rules.py#L965)
- [`lost(state, world)`](../../GT5/scripts/career_season_rules.py#L991): The cars and tracks still needed that this install doesn't have: another release of the game, a car of a mod that was taken out.
- [`prune(state, world)`](../../GT5/scripts/career_season_rules.py#L1002): Used cars that aren't in this game leave the market: nobody has paid for them.
- [`newer(state)`](../../GT5/scripts/career_season_rules.py#L1010): Written by a later version of the port: it can hold what this one doesn't know.
- [`upgrade(state)`](../../GT5/scripts/career_season_rules.py#L1019): A career of an older version as this one has it; None: it can't be read.

## career_season_words.py

[GT5/scripts/career\_season\_words.py](../../GT5/scripts/career_season_words.py), 200 lines

Every word of the racing career: what the drivers say, what the sponsors wish, what happened. Each text in the order of LANGS: en, zh, es, pt-br, fr, it, de, ru. Short, plain, and so written that it fits whoever speaks and whoever is spoken to (nothing says he or she); a number stands behind a colon or alone, so no language needs a plural of its own.

- [`col(lang)`](../../GT5/scripts/career_season_words.py#L181)
- [`of(row, lang, *args)`](../../GT5/scripts/career_season_words.py#L185)
- [`money(n, lang)`](../../GT5/scripts/career_season_words.py#L192)
- [`says(when, voice, pick, lang)`](../../GT5/scripts/career_season_words.py#L196): One line of a driver; pick: any number, the same one gives the same line.

## career_tool.py

[GT5/scripts/career\_tool.py](../../GT5/scripts/career_tool.py), 529 lines

The career outside the game: the used car lot (which cars it has today and on the next days), moving the game's day on, New Game+ (a new career that keeps the garage) and a shuffled career (an events mod made from a seed).

Run it with the install's own Python, from the GT5 folder, with the game closed:

..\\venv\\Scripts\\python.exe scripts\\career\_tool.py used-cars ..\\venv\\Scripts\\python.exe scripts\\career\_tool.py used-cars --days 30 --look-for skyline,nsx ..\\venv\\Scripts\\python.exe scripts\\career\_tool.py next-day --days 1 ..\\venv\\Scripts\\python.exe scripts\\career\_tool.py new-game-plus ..\\venv\\Scripts\\python.exe scripts\\career\_tool.py shuffle --seed 1234

- [`_f32(x)`](../../GT5/scripts/career_tool.py#L78): ---------------------------------------------------------------- the game's random numbers
- [`_crc_steps(v)`](../../GT5/scripts/career_tool.py#L82): The game's CRC-32 of a word's four bytes, low byte first, from 0, no final xor (EBOOT 1.00 0x00BE5F90).
- [`_unit(x)`](../../GT5/scripts/career_tool.py#L87): The game's word -\> float from 0 to 1 (EBOOT 1.00 0x00BDA4C0).
- [`get_value(lo, hi, seed)`](../../GT5/scripts/career_tool.py#L98): pdistd::MRandom::GetValue(lo, hi, seed) of Europe 1.00, in single precision as the game does it.
- [`MT.__init__(self, seed)`](../../GT5/scripts/career_tool.py#L109)
- [`MT.next(self)`](../../GT5/scripts/career_tool.py#L115)
- [`mac_seed(name=None, lan_ip=None)`](../../GT5/scripts/career_tool.py#L131): The sum of the port's network address bytes (runtime libs/network/cellNetCtl.c).
- [`clean_name(n)`](../../GT5/scripts/career_tool.py#L146): As the port cleans an online ID (np\_psnr.c): letters, digits, - and \_, 16 at most; None when not a valid one.
- [`settings_value(gt5, key)`](../../GT5/scripts/career_tool.py#L152): A setting's value from GT5\\settings.bat (set "KEY=value"), or None.
- [`used_car(rows, ver, seed_x)`](../../GT5/scripts/career_tool.py#L165): (table row, kilometres, price) of the car with this number, as the game draws it.
- [`lot_rows(gt5, tid)`](../../GT5/scripts/career_tool.py#L193)
- [`nice(label)`](../../GT5/scripts/career_tool.py#L217): A car's label as words ("s15\_silvia\_specs\_aero\_99" -\> "s15 silvia specs aero '99").
- [`cmd_used_cars(a)`](../../GT5/scripts/career_tool.py#L225)
- [`cmd_next_day(a)`](../../GT5/scripts/career_tool.py#L272)
- [`look_new_game(a)`](../../GT5/scripts/career_tool.py#L302): What a new career starts over and what it keeps, counted; nothing is written.
- [`cmd_new_game_plus(a)`](../../GT5/scripts/career_tool.py#L323)
- [`shuffled(rows, seed, bspec=False)`](../../GT5/scripts/career_tool.py#L384): {place: the event file in it} as src\\gt5\_modevents.cpp shuffles a list of (place, file, level, races, championship).
- [`shuffle_on(gt5)`](../../GT5/scripts/career_tool.py#L402): The seed of the shuffled career that is there, or None.
- [`look_shuffle(a)`](../../GT5/scripts/career_tool.py#L411): Where each A-Spec event would be with this seed; no list when this game's places are not the ones known here.
- [`cmd_shuffle(a)`](../../GT5/scripts/career_tool.py#L427)
- [`main()`](../../GT5/scripts/career_tool.py#L490)

## carfps.py

[GT5/scripts/carfps.py](../../GT5/scripts/carfps.py), 67 lines

Frame rate on the car screen under one setting, by fixed timings rather than by reading the screen: carfps.py \<tag\> \[NAME=VALUE ...\]

Starts the game muted and behind other windows, presses through to car select, waits, prints the \[fps\] and \[drain\] lines from there and saves a picture, then stops the game.

- [`orange(pic, box)`](../../GT5/scripts/carfps.py#L29)
- [`gp(*args)`](../../GT5/scripts/carfps.py#L34)

## copy_vcrt.ps1

[GT5/scripts/copy\_vcrt.ps1](../../GT5/scripts/copy_vcrt.ps1), 194 lines

Puts Microsoft's Visual C++ runtime files beside gt5.exe after a good build (build\_run.ps1 runs it): msvcp140.dll, vcruntime140.dll and vcruntime140\_1.dll, plus any other of Microsoft's msvcp140\_\*/vcruntime140\_\*/concrt140 files that gt5.exe or a gt5\_upscale\_\*.dll plug-in names in its import table (none today).

Why: the game is built with the DLL runtime (/MD), so Windows has to find these files. A PC that never installed Microsoft's Visual C++ 2015-2022 Redistributable (get-toolchain.ps1 builds without Visual Studio, which would have installed it) can't start the game at all ("was not found", 0xC0000135), and a PC with an older one (msvcp140 below 14.40) risks a crash in the first std::mutex lock, as the game is compiled with newer MSVC headers. Windows looks in the exe's own folder first, so copies there settle both.

- [`Get-Ver([string]$s)`](../../GT5/scripts/copy_vcrt.ps1#L42): "14.44.35207" -\> 14.44.35207 (major.minor.build), else $null.
- [`Get-FileVer([string]$p)`](../../GT5/scripts/copy_vcrt.ps1#L47): A file's own version (major.minor.build), else $null.
- [`Get-Imports([string]$file)`](../../GT5/scripts/copy_vcrt.ps1#L54): The DLL names a PE file imports (its import and delay-load tables), lower case; none when it can't be read. Only the headers and the name strings are read, so a 300 MB exe costs nothing.
- [`Write-Vcrt([string]$m)`](../../GT5/scripts/copy_vcrt.ps1#L98)
- [`Invoke-CopyVcrt()`](../../GT5/scripts/copy_vcrt.ps1#L100)

## course_tracks.py

[GT5/scripts/course\_tracks.py](../../GT5/scripts/course_tracks.py), 1816 lines

List, share and edit the tracks made in GT5's Course Maker.

Run it with the install's own Python, from the GT5 folder:

..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py list ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py export 1 my\_track.zip ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py import my\_track.zip ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py set-title 1 "Sunday Loop" ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py read 1 track.json ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py write 1 track.json ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py circuits ..\\venv\\Scripts\\python.exe scripts\\course\_tracks.py circuit silverstone 1

- [`_crc_table()`](../../GT5/scripts/course_tracks.py#L98)
- [`_crc(c, data)`](../../GT5/scripts/course_tracks.py#L111)
- [`_mulx(x, poly)`](../../GT5/scripts/course_tracks.py#L117)
- [`key_stream(key)`](../../GT5/scripts/course_tracks.py#L129): One period (17\*19\*23\*29 bytes) of the key stream for this key.
- [`xcrypt(data, offset, key)`](../../GT5/scripts/course_tracks.py#L148): Encrypt or decrypt (the same XOR). offset = where data starts in the file.
- [`key_from_eboot(path)`](../../GT5/scripts/course_tracks.py#L159): Read the save key and the title id from a decrypted EBOOT.elf. The EBOOT has a small table {key\*, "XXXX-00000", "XXXX00000", "GT.VOL", ...}; it is found through the "GT.VOL" string.
- [`unpack_time(v)`](../../GT5/scripts/course_tracks.py#L218): The game's packed date: years since 1970 (6 bits), month 4, day 5, hour 5, minute 6, second 6.
- [`pack_time(t)`](../../GT5/scripts/course_tracks.py#L224)
- [`unframe(plain)`](../../GT5/scripts/course_tracks.py#L233): The archive around the track: 0x0E, u32 size, two tag bytes, u32 n, n bytes of track, end byte.
- [`frame(payload, fr=None)`](../../GT5/scripts/course_tracks.py#L246)
- [`_Reader.__init__(self, b)`](../../GT5/scripts/course_tracks.py#L253)
- [`_Reader.u32(self)`](../../GT5/scripts/course_tracks.py#L256)
- [`_Reader.u64(self)`](../../GT5/scripts/course_tracks.py#L261)
- [`_Reader.f32(self, n=None)`](../../GT5/scripts/course_tracks.py#L266)
- [`_Reader.count(self, item_size)`](../../GT5/scripts/course_tracks.py#L275)
- [`_Reader.text(self)`](../../GT5/scripts/course_tracks.py#L281)
- [`parse_pathway(buf)`](../../GT5/scripts/course_tracks.py#L288)
- [`_pad4(n)`](../../GT5/scripts/course_tracks.py#L329)
- [`game_buffer_size(pw)`](../../GT5/scripts/course_tracks.py#L333): The buffer size the game itself uses when it saves a track (the end is zero-filled).
- [`build_pathway(pw)`](../../GT5/scripts/course_tracks.py#L343)
- [`check_pathway(pw)`](../../GT5/scripts/course_tracks.py#L418): Refuse tracks the game would not load or that point outside their own road.
- [`start_in_first_piece(pw)`](../../GT5/scripts/course_tracks.py#L437): Join a loop's pieces up to the start line into one when the line lies behind the first. The game lays a path once round the road, from the line to the end of the first piece and on, and puts the cars on the grid by it.
- [`f32r(v)`](../../GT5/scripts/course_tracks.py#L462)
- [`list_values(pw)`](../../GT5/scripts/course_tracks.py#L466): What the game's track list shows: length, height difference, longest straight, corners.
- [`_clamp01(v)`](../../GT5/scripts/course_tracks.py#L497)
- [`centre_line(pw)`](../../GT5/scripts/course_tracks.py#L501)
- [`render_thumb(points, closed, w, h)`](../../GT5/scripts/course_tracks.py#L505): The picture as w\*h RGBA bytes (straight alpha).
- [`png_bytes(w, h, rgba)`](../../GT5/scripts/course_tracks.py#L564)
- [`track_thumbs(pw)`](../../GT5/scripts/course_tracks.py#L577): {"L": png bytes, "M": png bytes} drawn from the track's centre line.
- [`decode_track(raw, key)`](../../GT5/scripts/course_tracks.py#L583): Encrypted or plain .pwy bytes -\> (frame, pathway).
- [`encode_track(fr, pw, key)`](../../GT5/scripts/course_tracks.py#L591)
- [`db_time_now()`](../../GT5/scripts/course_tracks.py#L600)
- [`db_time_from_packed(t)`](../../GT5/scripts/course_tracks.py#L604)
- [`SystemDb.__init__(self, path, key)`](../../GT5/scripts/course_tracks.py#L613)
- [`SystemDb._copy(self)`](../../GT5/scripts/course_tracks.py#L631)
- [`SystemDb.rows(self)`](../../GT5/scripts/course_tracks.py#L638)
- [`SystemDb.columns(self)`](../../GT5/scripts/course_tracks.py#L653): The track list's columns: 2.xx has five more, online\_race among them.
- [`SystemDb.change(self, fn)`](../../GT5/scripts/course_tracks.py#L665): Run fn(connection) on a copy, check it, and keep the new SQLite bytes (not yet saved).
- [`SystemDb.save(self, stamp)`](../../GT5/scripts/course_tracks.py#L686)
- [`Save.__init__(self, folder, title_id=None, eboot=None, lock=False)`](../../GT5/scripts/course_tracks.py#L700)
- [`Save.db(self)`](../../GT5/scripts/course_tracks.py#L755)
- [`Save.track_path(self, slot)`](../../GT5/scripts/course_tracks.py#L760)
- [`Save.thumb_path(self, slot, size)`](../../GT5/scripts/course_tracks.py#L763)
- [`Save.game_names(slot)`](../../GT5/scripts/course_tracks.py#L767)
- [`Save.row_for(self, slot, rows=None)`](../../GT5/scripts/course_tracks.py#L772)
- [`Save.read_track(self, slot)`](../../GT5/scripts/course_tracks.py#L779)
- [`slot_of_name(name)`](../../GT5/scripts/course_tracks.py#L791)
- [`parse_slot(text)`](../../GT5/scripts/course_tracks.py#L796)
- [`stamp_now()`](../../GT5/scripts/course_tracks.py#L803)
- [`write_file(path, data)`](../../GT5/scripts/course_tracks.py#L807): Write through a temporary file so a cut-off write never leaves half a file.
- [`keep_backup(path, stamp)`](../../GT5/scripts/course_tracks.py#L821): Copy path to path.backup-\<stamp\> (a new name even within the same second) and delete the oldest copies of that file beyond KEEP\_BACKUPS. Returns the copy's name.
- [`write_all(files, db, stamp)`](../../GT5/scripts/course_tracks.py#L845): Write the files \[(path, data, keep a copy of the old one)\] and then the track list's staged change (db, or None), all or nothing: if a write fails, the files already written are put back and the list is left as it was.
- [`lock_save(usrdir)`](../../GT5/scripts/course_tracks.py#L885)
- [`game_running()`](../../GT5/scripts/course_tracks.py#L918)
- [`must_not_run(args)`](../../GT5/scripts/course_tracks.py#L930)
- [`cmd_list(args)`](../../GT5/scripts/course_tracks.py#L937): ------------------------------------------------------------------ commands
- [`track_entry(save, slot, row)`](../../GT5/scripts/course_tracks.py#L963)
- [`cmd_export(args)`](../../GT5/scripts/course_tracks.py#L985)
- [`genre_for(save, pw)`](../../GT5/scripts/course_tracks.py#L1057)
- [`read_zip(path)`](../../GT5/scripts/course_tracks.py#L1079)
- [`clean_text(s, max_bytes=None, max_chars=None)`](../../GT5/scripts/course_tracks.py#L1112): Text from a file for the game's list: valid UTF-8, no control characters, cut to the limit.
- [`png_size(data)`](../../GT5/scripts/course_tracks.py#L1124): (width, height) of a PNG picture, None when it isn't one.
- [`cmd_import(args)`](../../GT5/scripts/course_tracks.py#L1131)
- [`stage_row(save, slot, values)`](../../GT5/scripts/course_tracks.py#L1209): Change the list entry of a slot in memory, if the list has one (write\_all saves it after the files). Returns the changed list, or None when the list has no entry for the slot.
- [`joins(save, db)`](../../GT5/scripts/course_tracks.py#L1225): Whether this save is of a game version that needs start\_in\_first\_piece.
- [`track_data(save, fr, pw)`](../../GT5/scripts/course_tracks.py#L1230): The track file's bytes, checked to read back.
- [`cmd_set_title(args)`](../../GT5/scripts/course_tracks.py#L1237)
- [`cmd_read(args)`](../../GT5/scripts/course_tracks.py#L1254)
- [`cmd_write(args)`](../../GT5/scripts/course_tracks.py#L1264)
- [`circuit_folders(extra=None)`](../../GT5/scripts/course_tracks.py#L1327)
- [`load_circuit(path)`](../../GT5/scripts/course_tracks.py#L1338)
- [`all_circuits(extra=None)`](../../GT5/scripts/course_tracks.py#L1368)
- [`find_circuit(name, extra=None)`](../../GT5/scripts/course_tracks.py#L1381)
- [`_wrap(m, L)`](../../GT5/scripts/course_tracks.py#L1394)
- [`_centre_cum(rows)`](../../GT5/scripts/course_tracks.py#L1399)
- [`_row_at(rows, cum, m, closed=True)`](../../GT5/scripts/course_tracks.py#L1406)
- [`_smooth_off(x)`](../../GT5/scripts/course_tracks.py#L1420): 1 at 0, falling to 0 at 1 and staying there, flat at both ends.
- [`circuit_start_area(base)`](../../GT5/scripts/course_tracks.py#L1429): The base's start area: its kind-9 zone (the start/finish unit: grid, gantry, pits and the guardrails along them), from row 0, with the start line where the game puts it.
- [`circuit_road(c, base)`](../../GT5/scripts/course_tracks.py#L1451): The circuit on a copy of base (a loop). The base's start area (rows 0..K) stays exactly as it is
- [`_turn(T, p)`](../../GT5/scripts/course_tracks.py#L1663)
- [`circuit_zones(base, Lb, Z1, Ln)`](../../GT5/scripts/course_tracks.py#L1668): The base's zones and section bounds on the new road: the start area's as they are (its rows are the base's), the rest stretched from the end of the start area, and each kind-10 zone (a section boundary unit) put back to ...
- [`cmd_circuits(args)`](../../GT5/scripts/course_tracks.py#L1704)
- [`cmd_circuit(args)`](../../GT5/scripts/course_tracks.py#L1711)
- [`main(argv=None)`](../../GT5/scripts/course_tracks.py#L1751)

## cpu_level.ps1

[GT5/scripts/cpu\_level.ps1](../../GT5/scripts/cpu_level.ps1), 58 lines

Prints the processor level the game code is built for on this PC (GT5\_CPU in GT5\\CMakeLists.txt): avx2 AVX2, FMA, BMI1, BMI2, MOVBE, LZCNT, POPCNT: Intel 2013 (Haswell) and later Core, AMD 2015 and later avx-fma AVX and FMA without AVX2: AMD FX Piledriver / Steamroller avx AVX without FMA: Intel 2nd / 3rd generation Core (Sandy / Ivy Bridge), AMD FX Bulldozer sse42 SSE4.2 and POPCNT without AVX: Intel Pentium / Celeron before 2020, Atom, 1st generation Core old none of these (no SSE4.2): the game can't run here It asks the compiler that builds the game (clang-cl -march=native lists what this processor and this Windows both support), so nothing is downloaded and no code of its own is run. Without a compiler it asks Windows, which can't tell FMA: AVX then means avx. Called by build.cmd and setup.ps1; writes nothing but a temporary empty file.

## cpusample.ps1

[GT5/scripts/cpusample.ps1](../../GT5/scripts/cpusample.ps1), 23 lines

Per-thread CPU over a window of a running gt5.exe: cpusample.ps1 -At 50 -Window 5 -Log \<run .err file\> Prints each busy host thread's share of one core, with its guest thread id where the log names it.

## cubemips.py

[GT5/scripts/cubemips.py](../../GT5/scripts/cubemips.py), 40 lines

Do the reflection cube's mip rows change? cubemips.py \<surface dump dir\>

Reads the half-float 128x255 cube faces from each LD\_SURF\_DUMP frame and prints, for each face, the brightness of the main image and of its mip rows, and whether they changed since the frame before. A row that never changes while the main image does is a stale mip chain.

- [`read(f)`](../../GT5/scripts/cubemips.py#L19)

## dbg_adc.py

[GT5/scripts/dbg\_adc.py](../../GT5/scripts/dbg_adc.py), 47 lines

Temporary: dump each Adhoc script to analysis/adc/ as func\_00B866DC loads it.

func\_00B26FA8 is the stream read (r4 = buffer, returns the count). Undo with dbg\_trace.py --clean.

- [`patch(chunk, edit)`](../../GT5/scripts/dbg_adc.py#L19)
- [`path_probe(raw)`](../../GT5/scripts/dbg_adc.py#L28)
- [`read_probe(raw)`](../../GT5/scripts/dbg_adc.py#L34)

## dbg_modlist.py

[GT5/scripts/dbg\_modlist.py](../../GT5/scripts/dbg_modlist.py), 19 lines

Temporary: trace the walk of the script module list in func\_00B835A4 (chunk 030).

## dbg_native.py

[GT5/scripts/dbg\_native.py](../../GT5/scripts/dbg_native.py), 28 lines

Temporary: log script function and native calls by name. Undo with dbg\_trace.py --clean.

func\_00B7B954 is the native dispatcher (r3 = the callable), func\_00B15B70 calls a script function (r4 = the callable). A callable's name is the std::string at \*(obj+0xC)+4, the same read func\_00B01DF4 does.

## dbg_throw.py

[GT5/scripts/dbg\_throw.py](../../GT5/scripts/dbg_throw.py), 21 lines

Temporary: log each C++ throw (func\_00D20138 = \_\_cxa\_throw). Undo with dbg\_trace.py --clean.

## dbg_trace.py

[GT5/scripts/dbg\_trace.py](../../GT5/scripts/dbg_trace.py), 61 lines

Temporary call trace of lifted functions: prints r3/r4 after every call inside them.

dbg\_trace.py 0001285C 00D397F8 ... insert the probes (entry also shows strings and the first words of the r3 object) dbg\_trace.py --clean put the patched chunks back

Originals go in analysis/dbg\_orig/ so --clean needs no re-lift.

## demosheet.py

[GT5/scripts/demosheet.py](../../GT5/scripts/demosheet.py), 53 lines

Skip to the attract demo and keep small pictures of it: demosheet.py \<name\> \[count\] \[gap s\] \[start s\]

Presses through the dialog and movie, waits for the demo, then saves \<count\> half-size frames from the running game and a contact sheet at analysis rames\_lq\\\<name\>\_sheet.png.

- [`gp(*a)`](../../GT5/scripts/demosheet.py#L26)

## disc_copies.ps1

[GT5/scripts/disc\_copies.ps1](../../GT5/scripts/disc_copies.ps1), 10 lines, tried by [test\_disc\_copies.py](../../GT5/scripts/tests/test_disc_copies.py)

Runs disc\_copies.py with the port's own Python, for the launcher (? \> Folders \> Free up space).

## disc_copies.py

[GT5/scripts/disc\_copies.py](../../GT5/scripts/disc_copies.py), 177 lines, tried by [test\_disc\_copies.py](../../GT5/scripts/tests/test_disc_copies.py)

What an install holds that the port no longer needs: first of all the game's second copy of itself (GT5/hdd0/game/\<ID\>/USRDIR/PDIPFS), up to 8 GB.

A PS3 reads a disc slowly, so the game copied each file it read to the hard disk. The port doesn't do that any more (src/gt5\_disccopy.cpp); this takes away what older versions copied.

disc\_copies.py look how much there is disc\_copies.py delete delete the second copy disc\_copies.py delete \<word\> updates the game updates downloaded for a change of version (downloads/game-updates) mod the Master Mod's downloaded zip (downloads/mods) package the disc's own update package (vfs/PS3\_GAME/INSDIR/DATA000.PKG), which the game never opens launchers launchers of earlier versions Updates and the mod stay as they are in the game; their files are downloaded again when one changes the version or installs the mod anew.

- [`folders(game)`](../../GT5/scripts/disc_copies.py#L28)
- [`listed(usr)`](../../GT5/scripts/disc_copies.py#L39): What the port's own lists say a mod put there.
- [`copies(usr)`](../../GT5/scripts/disc_copies.py#L51): (file, mark, bytes) of each copy.
- [`plain(folder, pattern)`](../../GT5/scripts/disc_copies.py#L80): (file, bytes) of the files of these names right in this folder; no folders, no links.
- [`inside(folder, base)`](../../GT5/scripts/disc_copies.py#L93): A link on the way would lead out of the install, into the player's own copy of the disc for instance.
- [`needed(gt5)`](../../GT5/scripts/disc_copies.py#L99): The zips that installed mods still need: an older version didn't keep the mod's add-ons (its debug camera).
- [`more(gt5, disc)`](../../GT5/scripts/disc_copies.py#L116): What else there is: word -\> files.
- [`delete(files)`](../../GT5/scripts/disc_copies.py#L129)
- [`main(args)`](../../GT5/scripts/disc_copies.py#L141)

## downloads_table.py

[GT5/scripts/downloads\_table.py](../../GT5/scripts/downloads_table.py), 258 lines

The table of what the install and its add-ons download, made from the scripts themselves.

python GT5/scripts/downloads\_table.py print the table (Markdown) python GT5/scripts/downloads\_table.py --write put it into docs/SAFETY.md, between its two marker lines python GT5/scripts/downloads\_table.py --check exit 1 when docs/SAFETY.md holds another table than the scripts give

- [`path_of(name, where)`](../../GT5/scripts/downloads_table.py#L43)
- [`link_of(name, where, line)`](../../GT5/scripts/downloads_table.py#L47): A link from docs/SAFETY.md to the script's line (GitHub shows \#L\<n\> as that line).
- [`read(path)`](../../GT5/scripts/downloads_table.py#L54)
- [`line_at(text, pos)`](../../GT5/scripts/downloads_table.py#L59)
- [`blocks(text)`](../../GT5/scripts/downloads_table.py#L63): The @{ ... } hashtables of a PowerShell script: (start offset, body), braces inside quotes skipped.
- [`fields(text, start, body)`](../../GT5/scripts/downloads_table.py#L92): Key -\> (value, line) for the fields this tool knows, in one block (nested blocks are read on their own).
- [`host(url)`](../../GT5/scripts/downloads_table.py#L105)
- [`size_of(f)`](../../GT5/scripts/downloads_table.py#L115)
- [`rows()`](../../GT5/scripts/downloads_table.py#L123): (part, version, from, size, checked by, pinned at) for every pinned download.
- [`table()`](../../GT5/scripts/downloads_table.py#L224)
- [`main()`](../../GT5/scripts/downloads_table.py#L230)

## drawcounts.py

[GT5/scripts/drawcounts.py](../../GT5/scripts/drawcounts.py), 21 lines

Draws per frame from a RSX\_DRAW\_CSV log, runs of equal counts collapsed: drawcounts.py \<csv\>

## drawframe.py

[GT5/scripts/drawframe.py](../../GT5/scripts/drawframe.py), 13 lines

Show one frame's draws from a RSX\_DRAW\_CSV log: drawframe.py \<csv\> \<frame\>

## drawgroups.py

[GT5/scripts/drawgroups.py](../../GT5/scripts/drawgroups.py), 29 lines

One captured frame's draws grouped by pipeline: drawgroups.py \<csv\> \[--frame N\] \[--surf 0x1980000\] \[--top K\]

Shows, per pso: draw count, vertices, target and the texture units bound by the largest draw.

- [`arg(n, d)`](../../GT5/scripts/drawgroups.py#L10)

## drawshader.py

[GT5/scripts/drawshader.py](../../GT5/scripts/drawshader.py), 41 lines

Print the shader of a capture's biggest scene draw: drawshader.py \<tag\> \[--surf 0x1980000\] \[--rank 0\] \[--match text\]

Needs racerun.ps1 -Capture. With --match, only draws whose texture list contains the text count.

- [`arg(n, d)`](../../GT5/scripts/drawshader.py#L17)

## drive.ps1

[GT5/scripts/drive.ps1](../../GT5/scripts/drive.ps1), 16 lines

Drive a running gt5.exe by hand: send a press through PAD\_FILE, wait, show the newest frame. drive.ps1 -Press 0x4000 \[-Polls 5\] \[-Wait 6\] \[-Dir analysis\\frames\_live\] Masks: Cross 0x4000, Circle 0x2000, Square 0x8000, Triangle 0x1000, Start 0x0008, Up 0x0010, Right 0x0020, Down 0x0040, Left 0x0080.

## dxt1view.py

[GT5/scripts/dxt1view.py](../../GT5/scripts/dxt1view.py), 15 lines

Show a raw DXT1 level as an image, from each block's first colour: dxt1view.py \<raw\> \<w\> \<h\> \<out.png\> \[--be\]

## encode_replays.ps1

[GT5/scripts/encode\_replays.ps1](../../GT5/scripts/encode_replays.ps1), 243 lines

A recording's pictures (the folders of PNG frames the in-game video recorder makes, GT5\_REC\_KEY) into a video file, with the FFmpeg this install already has.

Since v0.1.203 the game writes the .mp4 itself while it records, when it finds FFmpeg (the install has it). This script is for the recordings made as pictures: no FFmpeg found, GT5\_REC\_CODEC=png in settings.bat, or recordings from v0.1.202. -List shows both kinds.

Run it from the GT5 folder, with the game closed:

powershell -ExecutionPolicy Bypass -File scripts\\encode\_replays.ps1 -List powershell -ExecutionPolicy Bypass -File scripts\\encode\_replays.ps1 -All powershell -ExecutionPolicy Bypass -File scripts\\encode\_replays.ps1 -Session 2026-12-07\_18-30-05 powershell -ExecutionPolicy Bypass -File scripts\\encode\_replays.ps1 -Session 2026-12-07\_18-30-05 -DeleteFrames

- [`Get-Sessions([string]$dir)`](../../GT5/scripts/encode_replays.ps1#L79)
- [`Read-Info([string]$dir)`](../../GT5/scripts/encode_replays.ps1#L116)
- [`Test-Encoder([string]$exe, [string]$name)`](../../GT5/scripts/encode_replays.ps1#L139)
- [`Encode-One($sess, [string]$tag)`](../../GT5/scripts/encode_replays.ps1#L146)

## engine_swap.py

[GT5/scripts/engine\_swap.py](../../GT5/scripts/engine_swap.py), 465 lines, tried by [test\_engine\_swap.py](../../GT5/scripts/tests/test_engine_swap.py)

Any car's engine in any other car, in a terminal: what the launcher's Engine swaps window does, for Linux and the Steam Deck.

bash GT5/play.sh swap ideas, your swaps, and a question for the car bash GT5/play.sh swap "500 f 68" enzo the Enzo's engine and gearbox in the Fiat 500 (any part of a name) bash GT5/play.sh swap list your swaps bash GT5/play.sh swap out "500 f" that car as it was ("out all": every car) bash GT5/play.sh swap find skyline the cars with that in their name

--own-gearbox and --own-sound let the car keep its gearbox or its sound.

- [`num(s)`](../../GT5/scripts/engine_swap.py#L39)
- [`nice(label)`](../../GT5/scripts/engine_swap.py#L46): "\_500\_f\_68" -\> "500 F '68", while the game's own name isn't known (Cars.cs, Nice).
- [`plain(s)`](../../GT5/scripts/engine_swap.py#L60): For comparing: small letters without accents.
- [`bare(s)`](../../GT5/scripts/engine_swap.py#L65)
- [`Car.__init__(self, label, full='', maker='', ps=0.0, kgfm=0.0, rpm=0.0, kg=0.0, drive='', size='', ...)`](../../GT5/scripts/engine_swap.py#L70)
- [`rows(path)`](../../GT5/scripts/engine_swap.py#L79)
- [`read_cars(gt5)`](../../GT5/scripts/engine_swap.py#L87): label -\> Car, by name, from the lists in GT5/mods (Cars.cs, List). {}: there are none.
- [`matches(cars, typed)`](../../GT5/scripts/engine_swap.py#L104): The cars with every word of what was typed in their name, at the start of its words if there are such cars; those that have it just as it was typed first. One alone when it is the whole name.
- [`kilos(c)`](../../GT5/scripts/engine_swap.py#L123)
- [`with_engine(a, b, field)`](../../GT5/scripts/engine_swap.py#L133): a's weight, or how much of it is on the front wheels, with b's engine. None: as it was, or nobody knows.
- [`quote(s)`](../../GT5/scripts/engine_swap.py#L152)
- [`text_of(o, deep=0)`](../../GT5/scripts/engine_swap.py#L156): The file as one reads it: a line for each car.
- [`Mod.__init__(self, gt5)`](../../GT5/scripts/engine_swap.py#L168)
- [`Mod.of(self, label)`](../../GT5/scripts/engine_swap.py#L183)
- [`Mod.get(self, label, field)`](../../GT5/scripts/engine_swap.py#L187)
- [`Mod.set(self, label, field, value)`](../../GT5/scripts/engine_swap.py#L191)
- [`Mod.swapped(self)`](../../GT5/scripts/engine_swap.py#L202)
- [`Mod.put(self, cars, car, engine)`](../../GT5/scripts/engine_swap.py#L205): This engine and its gearbox in this car. A weight somebody typed stays.
- [`Mod.save(self)`](../../GT5/scripts/engine_swap.py#L215)
- [`Mod._save(self)`](../../GT5/scripts/engine_swap.py#L221)
- [`Mod.switch_on(self, default)`](../../GT5/scripts/engine_swap.py#L240): Someone who swaps an engine wants it in the game: a switch that says otherwise in settings.sh goes.
- [`n0(v)`](../../GT5/scripts/engine_swap.py#L260)
- [`name_of(cars, label)`](../../GT5/scripts/engine_swap.py#L264)
- [`line_of(cars, mod, label)`](../../GT5/scripts/engine_swap.py#L268)
- [`said(cars, mod, label)`](../../GT5/scripts/engine_swap.py#L273): What a swap changes, in two lines.
- [`ideas(gt5, cars, mod)`](../../GT5/scripts/engine_swap.py#L289)
- [`ask(question)`](../../GT5/scripts/engine_swap.py#L299)
- [`pick(cars, typed, question, asking, without='')`](../../GT5/scripts/engine_swap.py#L307): One car from a part of its name; asks on while there are several. None: nothing typed.
- [`make(cars, mod, car, engine, own_gearbox=False, own_sound=False)`](../../GT5/scripts/engine_swap.py#L336)
- [`one_swap(cars, mod, car)`](../../GT5/scripts/engine_swap.py#L346): A swap that is there: what it does, and what can be done with it.
- [`out(cars, mod, labels)`](../../GT5/scripts/engine_swap.py#L373)
- [`talk(gt5, cars, mod)`](../../GT5/scripts/engine_swap.py#L380)
- [`main(argv=None)`](../../GT5/scripts/engine_swap.py#L411)

## fencewatch.py

[GT5/scripts/fencewatch.py](../../GT5/scripts/fencewatch.py), 32 lines

Readable timeline of the frame fence in a running gt5.exe: fencewatch.py \<gwatch output\> \[--every s\]

Folds gwatch.py lines into a per-interval row: put, get, list index, fence flag, the job heads and the ring labels. Rows repeat only when something changed.

## fetch_file.ps1

[GT5/scripts/fetch\_file.ps1](../../GT5/scripts/fetch_file.ps1), 73 lines

A download that goes on where it stopped, for get-git.ps1, get-python.ps1, get-ffmpeg.ps1 and get-toolchain.ps1. They dot-source it and call Get-File. GT5-Installer.bat runs before this file is on the PC and has its own copy.

- [`Invoke-Curl([string[]]$a)`](../../GT5/scripts/fetch_file.ps1#L6): One run of curl.exe: its exit code, and the server's answer (200, 206, 404; 000: none). It shows only its errors; get-toolchain.ps1 has its own, with curl's bar.
- [`Invoke-WebFile([string]$url, [string]$file)`](../../GT5/scripts/fetch_file.ps1#L12): Windows' own download, always from the start.
- [`Write-Fetch([string]$t)`](../../GT5/scripts/fetch_file.ps1#L16)
- [`Get-FileSize([string]$f)`](../../GT5/scripts/fetch_file.ps1#L24)
- [`Get-File([string]$url, [string]$file, [string]$sha)`](../../GT5/scripts/fetch_file.ps1#L25)
- [`Get-Rest([string]$url, [string]$file)`](../../GT5/scripts/fetch_file.ps1#L37): The rest of $file, or all of it. True when curl or Windows says it is whole.

## fifofind.py

[GT5/scripts/fifofind.py](../../GT5/scripts/fifofind.py), 62 lines

Walk RSX commands in a saved FIFO dump and list label writes: fifofind.py \<file\> \<io of first byte, hex\>

Prints each semaphore offset (0x1D6C and friends) and release with its value, jumps and calls, and the last position it could decode.

## filter_functions.py

[GT5/scripts/filter\_functions.py](../../GT5/scripts/filter_functions.py), 42 lines

Keep only find\_functions.py results that start in executable sections.

The ELF has one RX segment holding both code and .rodata, so the heuristic passes also "find" functions in .rodata. The section headers say where code really ends.

python filter\_functions.py input/EBOOT.elf analysis/functions.json analysis/functions\_code.json

- [`start(f)`](../../GT5/scripts/filter_functions.py#L33)

## find_setjmp.py

[GT5/scripts/find\_setjmp.py](../../GT5/scripts/find_setjmp.py), 82 lines

Locate the guest libc setjmp/longjmp and their call sites by instruction shape.

setjmp saves r13-r31 to \[r3+d\] and returns 0; longjmp loads them back and returns r4. Neither has a symbol in a retail ELF, so the register runs are the signature.

python find\_setjmp.py input/EBOOT.elf \[code\_end\]

- [`fields(w)`](../../GT5/scripts/find_setjmp.py#L19)
- [`scan(want_op)`](../../GT5/scripts/find_setjmp.py#L23)
- [`callers(target)`](../../GT5/scripts/find_setjmp.py#L42)
- [`func_start(addr)`](../../GT5/scripts/find_setjmp.py#L54): Walk back to the previous blr/b/bctr -- good enough for small leaf routines.
- [`dump(addr, count)`](../../GT5/scripts/find_setjmp.py#L65)

## fix_game_files.ps1

[GT5/scripts/fix\_game\_files.ps1](../../GT5/scripts/fix_game_files.ps1), 63 lines

Checks the game's data in GT5\\vfs\\PS3\_GAME before a build or a run, and puts split files back together. A PS3 dump made to a FAT32 USB drive splits every file over 4 GB into pieces named \<file\>.66600, \<file\>.66601, ... GT5's GT.VOL (about 12 GB, all the game's data) is one of them. The game only opens GT.VOL itself, so with the pieces it finds nothing and shows a black screen (\#12). setup.ps1 and build\_run.ps1 run this. Exit codes: 0 fine (or nothing to check), 2 GT.VOL missing.

## fix_spu_access.ps1

[GT5/scripts/fix\_spu\_access.ps1](../../GT5/scripts/fix_spu_access.ps1), 36 lines

Gives GT5\\spu (the compiled SPU code) this install's normal permissions again when it has a closed list. The SPU step used to make it with Python's tempfile.mkdtemp, which on Python 3.12.4 and newer allows only SYSTEM, Administrators and the folder's owner. Made from an Administrator window, a normal window then can't read it, and the build stops with "GetFileAttributesEx(...spu/sources.cmake): Access is denied". build\_run.ps1 and relift.ps1 run this first; it does nothing when the folder is fine.

- [`Test-Readable()`](../../GT5/scripts/fix_spu_access.ps1#L9)

## fnat.py

[GT5/scripts/fnat.py](../../GT5/scripts/fnat.py), 34 lines

Which lifted function holds a return address, and who calls a function: fnat.py 008FA0BC \[--callers 008F9DE8\]

## fpscmp.py

[GT5/scripts/fpscmp.py](../../GT5/scripts/fpscmp.py), 31 lines

Frame rate against draw count over a run, for comparing builds: fpscmp.py \<tag\> \[\<tag\> ...\] \[--from n\]

Prints fps/draws for each 5 s of the run, and the mean fps of the scenes with many draws.

## framekeep.py

[GT5/scripts/framekeep.py](../../GT5/scripts/framekeep.py), 15 lines

Keep only the newest frame dumps of a running game: framekeep.py \<dir\> \<seconds\>

## ftblocks.py

[GT5/scripts/ftblocks.py](../../GT5/scripts/ftblocks.py), 24 lines

Real frame rate across a LD\_FRAME\_TRACE run: ftblocks.py \<err log\>

A real frame is one with draws. Prints each 300-frame trace block's real frames per second and how uneven they were.

## ftsum.py

[GT5/scripts/ftsum.py](../../GT5/scripts/ftsum.py), 32 lines

Summarize a LD\_FRAME\_TRACE run: ftsum.py \<err log\> \[--tail n\]

Groups the last trace block's frames by length and shows what each group spent its time on, then prints a stretch of frames in order, because a repeating pattern (fast, fast, slow) points at something the game does on a cycle.

## game_version.ps1

[GT5/scripts/game\_version.ps1](../../GT5/scripts/game_version.ps1), 292 lines

Takes the game to the version you choose: the disc's 1.00 or any official update up to 2.17 (the Master Mod needs exactly 2.11). The launcher's Help \> Game version runs it; by hand: powershell -ExecutionPolicy Bypass -File GT5\\scripts\\game\_version.ps1 -To 2.11 \[-Gt5 \<GT5 folder\>\] powershell -ExecutionPolicy Bypass -File GT5\\scripts\\game\_version.ps1 -Show

The updates come from Sony's own update server, the same packages a PS3 gets. gt5\_updates.txt beside this script pins each one (address, size and SHA-1, as Sony's update list gives them, read 23 Nov 2026): a download is used only when it is exactly that file, so the plain-HTTP address can't be used to slip anything else in. They're kept in \<install\>\\downloads\\game-updates and used again for the next change.

- [`Say([string]$s, [string]$c = "Gray")`](../../GT5/scripts/game_version.ps1#L28)
- [`Fail([string]$s)`](../../GT5/scripts/game_version.ps1#L29)
- [`Read-Sfo([string]$path)`](../../GT5/scripts/game_version.ps1#L31)
- [`Norm-Ver([string]$v)`](../../GT5/scripts/game_version.ps1#L49)
- [`Show-Ver([string]$v)`](../../GT5/scripts/game_version.ps1#L54)
- [`Have-Pkg($r)`](../../GT5/scripts/game_version.ps1#L80): Bytes still to download to reach a version from here (the packages already kept count as there).
- [`Needed([string]$to)`](../../GT5/scripts/game_version.ps1#L81)
- [`Invoke-Change([string]$what)`](../../GT5/scripts/game_version.ps1#L110)
- [`Remove-PageScript()`](../../GT5/scripts/game_version.ps1#L133): The Seasonal Events page's script (seasonal\_page.py setup) is made from one version's own and fits no other.
- [`Test-Pkg([string]$path, $r)`](../../GT5/scripts/game_version.ps1#L143): A package is the listed file when its size is the listed size, the SHA-1 of all but its last 32 bytes is the listed SHA-1, and those last 32 bytes are that SHA-1 followed by zeros (the package's own footer).
- [`Restore-Disc-Exe()`](../../GT5/scripts/game_version.ps1#L238)
- [`Undo([string]$why)`](../../GT5/scripts/game_version.ps1#L258)

## game_version.py

[GT5/scripts/game\_version.py](../../GT5/scripts/game_version.py), 1066 lines

Game updates and the GT5 Master Mod for the Linux build (setup.sh runs it):

bash setup.sh --game-version 2.11 Sony's official updates up to that one, then the build bash setup.sh --master-mod update 2.11 if needed, the newest Master Mod, then the build bash setup.sh --remove-mod the game's own files back bash setup.sh --sound-mod \<its .zip\> the GT5 Sound mod over the Master Mod (then: on, off; no build) bash setup.sh --debug-cam the Master Mod's Debug Cam add-on (off: --debug-cam off; no build)

By itself, without the build after it:

python game\_version.py show python game\_version.py to \<version\> python game\_version.py master-mod \[\<the mod's .zip\>\] python game\_version.py remove-mod python game\_version.py sound-mod \<the mod's .zip\>\|on\|off python game\_version.py debug-cam on\|off python game\_version.py exe the installed update's executable into GT5/input, if it's still the disc's

- [`say(s='')`](../../GT5/scripts/game_version.py#L70)
- [`shown(v)`](../../GT5/scripts/game_version.py#L74)
- [`norm(v)`](../../GT5/scripts/game_version.py#L78)
- [`read_sfo(path)`](../../GT5/scripts/game_version.py#L83)
- [`sha1(path)`](../../GT5/scripts/game_version.py#L105)
- [`Game.__init__(self, gt5)`](../../GT5/scripts/game_version.py#L114)
- [`Game.version(self)`](../../GT5/scripts/game_version.py#L138)
- [`Game.mod(self)`](../../GT5/scripts/game_version.py#L142): The installed mod's name ("" = none).
- [`Game.mod_cut_short(self)`](../../GT5/scripts/game_version.py#L153): The mod's install or its removal was stopped before its end.
- [`Game.list_lines(self, name)`](../../GT5/scripts/game_version.py#L161): The lines of mod\_installed.txt or addon\_installed.txt, \[\] when it isn't there.
- [`Game.addon(self)`](../../GT5/scripts/game_version.py#L169): (the add-on that is on, "" = none; whether it is only half on)
- [`Game.is_disc_elf(self)`](../../GT5/scripts/game_version.py#L179)
- [`Game.unlock(self, *args)`](../../GT5/scripts/game_version.py#L182): Runs ps3\_unlock.py, shows its progress, returns (exit code, why it failed, skipped).
- [`undo(g)`](../../GT5/scripts/game_version.py#L208)
- [`download(url, dst, size=0, done=0, total=0)`](../../GT5/scripts/game_version.py#L250): To dst + ".part", going on where an earlier try stopped. size: what it has to be (0 = what the server says).
- [`pkg_is_listed(path, row)`](../../GT5/scripts/game_version.py#L290): The size, the SHA-1 of all but the last 32 bytes, and those 32 bytes (that SHA-1, then zeros).
- [`room(path, need, what)`](../../GT5/scripts/game_version.py#L307)
- [`unlock_exe(g, keep_for_undo=False)`](../../GT5/scripts/game_version.py#L314): The installed update's EBOOT.BIN, unlocked, becomes GT5/input/EBOOT.elf. The disc's is kept beside it.
- [`cmd_exe(g)`](../../GT5/scripts/game_version.py#L334): After update data was copied in by hand: the disc's executable with it stops before the main menu.
- [`cmd_to(g, to)`](../../GT5/scripts/game_version.py#L341)
- [`keep_save(g, why, anyway=False)`](../../GT5/scripts/game_version.py#L398): The save as it is now, as a zip in GT5/save\_backups. When it can't be made, nothing is changed either (install\_mod.ps1 too).
- [`put_in(g, src, dst)`](../../GT5/scripts/game_version.py#L421): One file put in place (src: an open file, or bytes): written beside PDIPFS, on the disk, then swapped in, so the file there is the old one or the new one and never a part of it.
- [`drop(path)`](../../GT5/scripts/game_version.py#L436)
- [`same_file(a, b)`](../../GT5/scripts/game_version.py#L443)
- [`mark_list(g, path, what)`](../../GT5/scripts/game_version.py#L458): The list's "unfinished:" line: "on", "off", or "" when the change is done.
- [`take_out(g, listname, keepname, along='')`](../../GT5/scripts/game_version.py#L468): Puts back what a mod (or its add-on) replaced and deletes what it added, from its list.
- [`remove_mod(g)`](../../GT5/scripts/game_version.py#L524)
- [`cmd_remove_mod(g)`](../../GT5/scripts/game_version.py#L529)
- [`newest_master_mod(g)`](../../GT5/scripts/game_version.py#L538): (file name, address) of the zip for this game's ID on the mod's own download page, or None.
- [`zip_ok(path)`](../../GT5/scripts/game_version.py#L554)
- [`is_link(info)`](../../GT5/scripts/game_version.py#L562)
- [`zip_top(names)`](../../GT5/scripts/game_version.py#L566): The path above the PDIPFS folder nearest the top of the zip ("" or "x/y/"), None without one.
- [`zip_addons(names, top)`](../../GT5/scripts/game_version.py#L572): The add-ons in a mod's zip: {name: {file: entry}}, from the folders beside the mod's PDIPFS that have a PDIPFS of their own. One with a name this won't write, or a link, is left out.
- [`keep_addon(g, z, name, files, mod)`](../../GT5/scripts/game_version.py#L587): A zip's add-on into USRDIR/mod\_addons/\<name\>: its PDIPFS files, and last from.txt, which names the mod it goes over.
- [`install_mod(g, path)`](../../GT5/scripts/game_version.py#L600)
- [`check_fits(g, mod)`](../../GT5/scripts/game_version.py#L712): An add-on goes on only while the game is still at the update its mod was made for: with a newer update's files in between, the game closes a few seconds after it starts.
- [`from_the_mods_zip(g, name, mod)`](../../GT5/scripts/game_version.py#L724): For a mod installed without its add-ons: they come from its own zip, which has to be the one that is installed.
- [`cap(s)`](../../GT5/scripts/game_version.py#L754)
- [`turn_off(g)`](../../GT5/scripts/game_version.py#L758)
- [`turn_on(g, name)`](../../GT5/scripts/game_version.py#L762)
- [`cmd_addon(g, name, what)`](../../GT5/scripts/game_version.py#L839)
- [`cmd_sound_mod(g, path)`](../../GT5/scripts/game_version.py#L868): The Sound mod's zip as it is downloaded: the part for this game is kept as an add-on of the Master Mod, and turned on.
- [`cmd_master_mod(g, path='')`](../../GT5/scripts/game_version.py#L973)
- [`cmd_show(g)`](../../GT5/scripts/game_version.py#L1012)
- [`main()`](../../GT5/scripts/game_version.py#L1021)

## ghostrace.py

[GT5/scripts/ghostrace.py](../../GT5/scripts/ghostrace.py), 187 lines, tried by [test\_ghostrace.cpp](../../GT5/linux/test_ghostrace.cpp)

The laps "Race the ghosts" shows (GT5\_GHOST\_RACE): files in GT5\\ghostrace, one for each ghost lap.

Run it with the install's own Python, from the GT5 folder:

..\\venv\\Scripts\\python.exe scripts\\ghostrace.py list ..\\venv\\Scripts\\python.exe scripts\\ghostrace.py add slot 3 ..\\venv\\Scripts\\python.exe scripts\\ghostrace.py add file my\_lap.gt5ghost ..\\venv\\Scripts\\python.exe scripts\\ghostrace.py add code ABCDEF ..\\venv\\Scripts\\python.exe scripts\\ghostrace.py remove 700-1a2b3c4d

- [`one_line(text, most=48)`](../../GT5/scripts/ghostrace.py#L45): A header's value: one line, at most that many bytes.
- [`lap_file(info, plain)`](../../GT5/scripts/ghostrace.py#L51): (id, the lap file's bytes) of an opened ghost.
- [`read_head(path)`](../../GT5/scripts/ghostrace.py#L65): The header of a lap file as a dict, or None.
- [`laps(folder)`](../../GT5/scripts/ghostrace.py#L85): The laps in the folder, by track, the fastest first.
- [`cmd_list(args)`](../../GT5/scripts/ghostrace.py#L108)
- [`cmd_add(args)`](../../GT5/scripts/ghostrace.py#L113)
- [`cmd_remove(args)`](../../GT5/scripts/ghostrace.py#L143)
- [`main(argv=None)`](../../GT5/scripts/ghostrace.py#L155)

## ghosts.py

[GT5/scripts/ghosts.py](../../GT5/scripts/ghosts.py), 701 lines

List, share and add GT5 ghost laps (the one-lap ghosts Time Trial saves).

Run it with the install's own Python, from the GT5 folder:

..\\venv\\Scripts\\python.exe scripts\\ghosts.py list ..\\venv\\Scripts\\python.exe scripts\\ghosts.py export 3 my\_lap.gt5ghost ..\\venv\\Scripts\\python.exe scripts\\ghosts.py import my\_lap.gt5ghost ..\\venv\\Scripts\\python.exe scripts\\ghosts.py upload 3 ..\\venv\\Scripts\\python.exe scripts\\ghosts.py download ABCDEF

- [`course_title(label, reverse, own_name='')`](../../GT5/scripts/ghosts.py#L111)
- [`lap_text(ms)`](../../GT5/scripts/ghosts.py#L123)
- [`date_text(jd_seconds)`](../../GT5/scripts/ghosts.py#L130): The replay list keeps times as Julian day x 86400; "" for a time before 2001 (an unset clock).
- [`open_save(args)`](../../GT5/scripts/ghosts.py#L140): The save, with the key from this install's EBOOT when the release's key is not built in.
- [`query(save, sql, params=())`](../../GT5/scripts/ghosts.py#L150): Rows of one SELECT on the save's system.db, as dicts.
- [`ghost_rows(save)`](../../GT5/scripts/ghosts.py#L178)
- [`local_path(save, game_name)`](../../GT5/scripts/ghosts.py#L182): /APP\_DATA/replay/replay0003.dat -\> the file in the save's USRDIR (None for anything else).
- [`names(save)`](../../GT5/scripts/ghosts.py#L188): Course and car names from the game's own tables in system.db.
- [`helped_laps()`](../../GT5/scripts/ghosts.py#L199): {time in ms: the courses} of the laps the game marked in GT5/laps/laps.txt: a changed or own car (changed=1) or the autopilot (ai=1).
- [`helped(row, laps)`](../../GT5/scripts/ghosts.py#L215)
- [`describe(row, courses, cars)`](../../GT5/scripts/ghosts.py#L223)
- [`head_of(plain)`](../../GT5/scripts/ghosts.py#L237): (course code, \[car codes\]) from a replay's own header, or None when it isn't laid out as 1.xx and 2.xx write it.
- [`belongs(info, plain)`](../../GT5/scripts/ghosts.py#L251): False when the lap in the file was driven on another track or in another car than the file's list says.
- [`game_of(plain)`](../../GT5/scripts/ghosts.py#L257): The game version a replay was written by ("GT5\_JP3009"), from its header.
- [`this_game(save, eboot)`](../../GT5/scripts/ghosts.py#L265): The game version this install's game writes and reads: from its EBOOT, else from a replay in the save.
- [`read_sfo(path)`](../../GT5/scripts/ghosts.py#L289)
- [`app_version(save)`](../../GT5/scripts/ghosts.py#L306): The game update the save's game folder has (APP\_VER), else the disc's, else "".
- [`pack_ghost(save, slot, args)`](../../GT5/scripts/ghosts.py#L322): (.gt5ghost bytes, its description) for the ghost in this slot.
- [`unpack_ghost(data)`](../../GT5/scripts/ghosts.py#L364): Check a .gt5ghost file from anywhere; (description, unencrypted replay) or Fail.
- [`clean_row(row)`](../../GT5/scripts/ghosts.py#L397): The row values from a file, with types and lengths the game's list expects.
- [`cmd_list(args)`](../../GT5/scripts/ghosts.py#L414): ------------------------------------------------------------------ commands
- [`cmd_courses(args)`](../../GT5/scripts/ghosts.py#L433): The save's courses by code: {"\<code\>": {"label", "reverse", "name"}}. The launcher's Laps to Discord window names a lap's course with it (the game writes the code in GT5/laps/laps.txt).
- [`parse_slot(text)`](../../GT5/scripts/ghosts.py#L446)
- [`write_file(path, data)`](../../GT5/scripts/ghosts.py#L453)
- [`summary(info)`](../../GT5/scripts/ghosts.py#L461)
- [`cmd_export(args)`](../../GT5/scripts/ghosts.py#L466)
- [`cmd_info(args)`](../../GT5/scripts/ghosts.py#L475)
- [`add_ghost(save, args, info, plain)`](../../GT5/scripts/ghosts.py#L486): Put the lap into the save as a new ghost; returns the slot.
- [`cmd_import(args)`](../../GT5/scripts/ghosts.py#L554)
- [`cmd_remove(args)`](../../GT5/scripts/ghosts.py#L566): Take one ghost out of the game's list: its row goes (the list first), then its file is set aside as replayNNNN.dat.removed. Full race replays are not touched.
- [`server(args)`](../../GT5/scripts/ghosts.py#L599): ------------------------------------------------------------------ share codes
- [`http(args, method, path, body=None)`](../../GT5/scripts/ghosts.py#L603)
- [`cmd_upload(args)`](../../GT5/scripts/ghosts.py#L624)
- [`fetch(args, code)`](../../GT5/scripts/ghosts.py#L641)
- [`cmd_fetch(args)`](../../GT5/scripts/ghosts.py#L651)
- [`cmd_download(args)`](../../GT5/scripts/ghosts.py#L658)
- [`main(argv=None)`](../../GT5/scripts/ghosts.py#L667)

## gmem.py

[GT5/scripts/gmem.py](../../GT5/scripts/gmem.py), 92 lines

Read guest memory of a running gt5.exe by pointer chains: gmem.py "name=\*186E860" "dump name+0,256" ...

A step `x=*EXPR` reads a big-endian u32 at EXPR into x. `dump EXPR,LEN` prints LEN bytes as 32-bit words. `save EXPR,LEN,PATH` writes them to a file. EXPR is hex numbers and names joined with + or -. Names not set are an error.

- [`read(addr, n)`](../../GT5/scripts/gmem.py#L26)
- [`ev(e)`](../../GT5/scripts/gmem.py#L62)

## gp.py

[GT5/scripts/gp.py](../../GT5/scripts/gp.py), 118 lines

Drive a running test game by hand and look at it: gp.py \<button\>\[\*n\] ... \[--wait s\] \[--snap name\] \[--tag lp\] \[--full\]

gp.py cross --wait 3 --snap gtlife press Cross, wait 3 s, save analysis\\frames\_\<tag\>\\\<name\>.png gp.py right\*2 cross press Right twice, then Cross gp.py --snap now just look gp.py --state is it alive, frame rate, last log lines

Buttons: cross circle square triangle start select up down left right l1 r1 l2 r2. Works with liveplay.ps1, which starts the game and removes old frame dumps. The picture is cropped to the 1280x720 screen and halved unless --full.

- [`opt(name, default=None)`](../../GT5/scripts/gp.py#L32)
- [`read_ppm(path)`](../../GT5/scripts/gp.py#L56)
- [`newest()`](../../GT5/scripts/gp.py#L73)

## gsample.py

[GT5/scripts/gsample.py](../../GT5/scripts/gsample.py), 116 lines

Sample guest call stacks of chosen threads from a live gt5.exe: gsample.py --tid 18,28 \[--n 2000\] \[--ms 2\] \[--depth 5\]

Finds the contexts once, like gstack.py, then only re-reads r1 and the back chain, so it can sample fast enough to see short waits. Prints each thread's most common stacks.

- [`arg(n, d=None)`](../../GT5/scripts/gsample.py#L26)
- [`read(addr, n)`](../../GT5/scripts/gsample.py#L35)

## gstack.py

[GT5/scripts/gstack.py](../../GT5/scripts/gstack.py), 113 lines

Guest call stacks of a running gt5.exe, read from outside: gstack.py \[--depth N\] \[--tid a,b\] \[--mem ea,len ...\]

Finds guest address 0 by the Wws\_Job signature and each ppu\_context by its TOC and stack pointer, then walks the PowerPC back chain (saved lr at sp+0x10). Thread numbers are the TLS ordinal (r13), which is what `sys_ppu_thread_create` order gives.

- [`arg(n, d=None)`](../../GT5/scripts/gstack.py#L25)
- [`read(addr, n)`](../../GT5/scripts/gstack.py#L33)
- [`regions()`](../../GT5/scripts/gstack.py#L46)
- [`g64(ea)`](../../GT5/scripts/gstack.py#L85)

## gvar.py

[GT5/scripts/gvar.py](../../GT5/scripts/gvar.py), 88 lines

Read host variables of a running gt5.exe by symbol name: gvar.py s\_fifo\_getoff s\_stop\_ea:8 \[--watch n gap\]

Each name may carry a byte count after a colon (default 4). Needs the variable's object file built with /Z7. Prints the address once and the value as hex dwords; --watch repeats it, to tell a frozen value from a moving one.

- [`module_base()`](../../GT5/scripts/gvar.py#L48)

## gwatch.py

[GT5/scripts/gwatch.py](../../GT5/scripts/gwatch.py), 93 lines

Log changes to guest memory of a running gt5.exe, polled from outside: gwatch.py --out file --sec 30 \[--wait 12\] EA,LEN \[EA,LEN ...\] (hex). Word-sized changes, big endian.

- [`arg(n, d=None)`](../../GT5/scripts/gwatch.py#L22)
- [`read(addr, n)`](../../GT5/scripts/gwatch.py#L32)

## handbook.py

[GT5/scripts/handbook.py](../../GT5/scripts/handbook.py), 530 lines

The handbook for modders: every source file of the port and every function in it, made from the source's own comments.

python scripts/handbook.py make \[--out \<folder\>\] \[--runtime \<ps3recomp\>\] writes the pages (default: docs/handbook) python scripts/handbook.py check \[--runtime \<ps3recomp\>\] what is missing or no longer true; exit 1

The pages are never written by hand and never kept in the developer's tree: export\_share.py makes them out of what it has just put together, so they can't be old. By hand is only docs/handbook/README.md, the way into it; check looks up every file, function and setting named there, and that every source file says at its top what it is for.

Works in the shared repository and in the developer's tree (there the list in export\_share.py says what is shared).

- [`shared_files(root)`](../../GT5/scripts/handbook.py#L56): {path in the shared repository: path here}
- [`source_files(files)`](../../GT5/scripts/handbook.py#L84)
- [`page_of(path, pages=PAGES)`](../../GT5/scripts/handbook.py#L88)
- [`read(path)`](../../GT5/scripts/handbook.py#L93)
- [`same_length(m)`](../../GT5/scripts/handbook.py#L104)
- [`braces(text, sharp=False)`](../../GT5/scripts/handbook.py#L108): C, C++, C\#: \[(name, line, arguments, start of its header)\] of every function with a body, in order.
- [`header(head, sharp)`](../../GT5/scripts/handbook.py#L138): What stands before a brace: ("in", name) namespace or class, ("fn", name, arguments, where its line starts), ("body", "").
- [`after(h, i)`](../../GT5/scripts/handbook.py#L176): What follows the bracket that opens at i.
- [`comment_before(lines, n)`](../../GT5/scripts/handbook.py#L186): The comment that ends on the line above line n (1-based), its text; attributes and templates between are passed over.
- [`clean(lines)`](../../GT5/scripts/handbook.py#L209)
- [`top_comment(path, text)`](../../GT5/scripts/handbook.py#L222): What the file says about itself: the first comment (or docstring) before any code.
- [`functions(path, text)`](../../GT5/scripts/handbook.py#L260): \[(name, line, arguments, what it does)\]
- [`words(s, most)`](../../GT5/scripts/handbook.py#L302): The first sentence or two of a comment, as many as fit.
- [`md(s)`](../../GT5/scripts/handbook.py#L316): Text that Markdown leaves as it is; what stands in `these` stays code.
- [`first_part(top, most=900)`](../../GT5/scripts/handbook.py#L322): The file's own words without its name in front: whole paragraphs, as many as fit.
- [`anchor(name)`](../../GT5/scripts/handbook.py#L340)
- [`Book.__init__(self, root, runtime=None)`](../../GT5/scripts/handbook.py#L345)
- [`Book.settings(self)`](../../GT5/scripts/handbook.py#L362)
- [`Book.add(self, path, real, page, runtime=False)`](../../GT5/scripts/handbook.py#L374)
- [`Book.test_of(self, path)`](../../GT5/scripts/handbook.py#L380)
- [`Book.pages(self)`](../../GT5/scripts/handbook.py#L387): {file name: text} of every page but the guide.
- [`Book.link(self, path, line=0)`](../../GT5/scripts/handbook.py#L399)
- [`Book.page(self, title, about, units)`](../../GT5/scripts/handbook.py#L402)
- [`Book.table(self, title, about, head, get)`](../../GT5/scripts/handbook.py#L430)
- [`Book.settings_page(self)`](../../GT5/scripts/handbook.py#L440)
- [`Book.words_page(self)`](../../GT5/scripts/handbook.py#L443)
- [`Book.check(self, guide=None)`](../../GT5/scripts/handbook.py#L447): What isn't so, one line each.
- [`Book.described(self)`](../../GT5/scripts/handbook.py#L494)
- [`main(argv=None)`](../../GT5/scripts/handbook.py#L503)

## hle_coverage.py

[GT5/scripts/hle\_coverage.py](../../GT5/scripts/hle_coverage.py), 30 lines

Which of the title's firmware imports have an HLE handler in the generated table?

python hle\_coverage.py analysis/EBOOT.imports.json src/gen/ppu\_hle\_nids.cpp

## hoststack.py

[GT5/scripts/hoststack.py](../../GT5/scripts/hoststack.py), 166 lines

Host call stacks of a running gt5.exe, from outside: hoststack.py \[--depth N\] \[--name text\] \[--all\]

Suspends each thread for a moment and walks it with dbghelp, naming frames in gt5.exe with llvm-symbolizer. By default prints only named threads; --all prints everything, --name keeps threads whose description contains the text.

- [`opt(name, default=None)`](../../GT5/scripts/hoststack.py#L16)
- [`source(addr)`](../../GT5/scripts/hoststack.py#L87): Function and line in gt5.exe, which dbghelp only names by the nearest public symbol.
- [`sym(addr)`](../../GT5/scripts/hoststack.py#L96)

## idlefps.ps1

[GT5/scripts/idlefps.ps1](../../GT5/scripts/idlefps.ps1), 16 lines

Frame rate on the first dialog with no dumps or input, under several settings, muted and behind other windows: idlefps.ps1 -Seconds 40 -Configs @(@{}, @{ PS3\_THROTTLE = "4" })

## install_mod.ps1

[GT5/scripts/install\_mod.ps1](../../GT5/scripts/install_mod.ps1), 671 lines

Installs (or removes) a GT5 game mod that comes as a zip of PDIPFS files, such as the GT5 Master Mod: powershell -ExecutionPolicy Bypass -File GT5\\scripts\\install\_mod.ps1 \<mod.zip\> \[-Gt5 \<GT5 folder\>\] powershell -ExecutionPolicy Bypass -File GT5\\scripts\\install\_mod.ps1 -Remove \[-Gt5 \<GT5 folder\>\] powershell -ExecutionPolicy Bypass -File GT5\\scripts\\install\_mod.ps1 -Addon \<name\> \[-Zip \<mod.zip\>\] \[-Off\] (The launcher's Help page has a button for it; the Mods page has the add-on's tick.)

Such a mod is a PDIPFS folder whose files go over the game's own update data, here GT5\\hdd0\\game\\\<title ID\>\\USRDIR\\PDIPFS (on a PS3 or in RPCS3: dev\_hdd0\\game\\\<title ID\>\\USRDIR\\PDIPFS). This copies them there straight from the zip. Nothing in the zip is run, and nothing else in it is used.

- [`Say([string]$s, [string]$c = "Gray")`](../../GT5/scripts/install_mod.ps1#L48)
- [`Fail([string]$s)`](../../GT5/scripts/install_mod.ps1#L49)
- [`Same([byte[]]$a, [byte[]]$b)`](../../GT5/scripts/install_mod.ps1#L50)
- [`Read-Sfo([string]$path)`](../../GT5/scripts/install_mod.ps1#L55)
- [`Game-Ver([string]$dir)`](../../GT5/scripts/install_mod.ps1#L72)
- [`Mod-GameVer([string]$usr)`](../../GT5/scripts/install_mod.ps1#L79): The game update the installed mod was made for: its list's "game:" line (written since \#170), else the update in the mod's name (the Master Mod's zips: GT5\_2.11\_Master\_Mod\_...). "" when neither says.
- [`Check-ModFits($g, [string]$usr, [string]$modLine)`](../../GT5/scripts/install_mod.ps1#L90): An add-on goes on only while the game is still at the update its mod was made for. A newer update over the Master Mod, then the GT5 Sound mod on top, ran the 2.17 executable with the mod's 2.11 file list
- [`Backup-Save([string]$why)`](../../GT5/scripts/install_mod.ps1#L101): The save as it is now, kept as a zip in GT5\\save\_backups before a mod goes on or comes off (a save made with a mod may not load without it). save\_backup.py does it and keeps the newest 10 of these.
- [`Keep-Save([string]$why, [bool]$anyway = $false)`](../../GT5/scripts/install_mod.ps1#L116): $anyway: a mod that was cut short comes out all the same, as the game doesn't start with half a mod.
- [`At([string]$dir, [string]$rel)`](../../GT5/scripts/install_mod.ps1#L135)
- [`Drop-File([string]$p)`](../../GT5/scripts/install_mod.ps1#L137): Thousands of files at a time: \[IO.File\], as a cmdlet for each takes many times longer. Gone already is as good.
- [`Drop-Files([string]$pd, $rels)`](../../GT5/scripts/install_mod.ps1#L142)
- [`Swap-File($from, [string]$dst, [string]$usr)`](../../GT5/scripts/install_mod.ps1#L152): One file put in place ($from: a path, a zip's entry or the lines of a list): written beside PDIPFS, on the disk, then swapped in, so the file there is the old one or the new one and never a part of it.
- [`Add-Files([string]$pd, $rels, $src, [int]$total)`](../../GT5/scripts/install_mod.ps1#L176): The files a mod or an add-on adds, written ($src: { rel = path or zip entry }). Those of the last seconds may not be on the disk yet
- [`Read-List([string]$list)`](../../GT5/scripts/install_mod.ps1#L195): mod\_installed.txt or addon\_installed.txt: the files it added and those it replaced, the game's list of files first.
- [`Mark-List([string]$list, [string]$what, [string]$usr)`](../../GT5/scripts/install_mod.ps1#L207): The list's "unfinished:" line ("on", "off", or "" when the change is done).
- [`Put-Back([string]$rel, [string]$keep, [string]$pd, [string]$usr)`](../../GT5/scripts/install_mod.ps1#L217)
- [`First-Lost($rels, [string]$keep)`](../../GT5/scripts/install_mod.ps1#L223)
- [`Half-On([string]$usr)`](../../GT5/scripts/install_mod.ps1#L229): An add-on that is only half on: its list says so, or (a version before that line was there: both copied and deleted from the top of the list) the first or the last file it added is missing.
- [`Remove-Addon([string]$usr)`](../../GT5/scripts/install_mod.ps1#L239): Puts back the mod's own files an add-on replaced and deletes what it added, from its list. Returns the number of files handled, -1 when no add-on is on.
- [`Remove-Mod([string]$usr)`](../../GT5/scripts/install_mod.ps1#L261): Puts back what a mod replaced and deletes what it added, from its list, with the add-on that is over it. Returns the number of files handled.
- [`Zip-Addons($entries, [string]$parent)`](../../GT5/scripts/install_mod.ps1#L299): The add-ons in a mod's zip: { name = { rel = entry } }, from the folders beside the mod's PDIPFS ($parent: the path above it in the zip, "" at the top) that have a PDIPFS of their own.
- [`Keep-Addon([string]$usr, [string]$name, $files, [string]$modLine)`](../../GT5/scripts/install_mod.ps1#L318): Writes a zip's add-on into USRDIR\\mod\_addons\\\<name\>: its PDIPFS files, and from.txt naming the mod it belongs to.
- [`Bytes($entry)`](../../GT5/scripts/install_mod.ps1#L548)

## install_pkg.ps1

[GT5/scripts/install\_pkg.ps1](../../GT5/scripts/install_pkg.ps1), 256 lines

Installs GT5 game updates and DLC from their .pkg files, for the port, by itself (no RPCS3): powershell -ExecutionPolicy Bypass -File GT5\\scripts\\install\_pkg.ps1 \<file.pkg or folder\> \[more ...\] \[-Gt5 \<GT5 folder\>\] (The launcher's Help page has a button for it.)

1. Each package is unpacked straight into GT5\\hdd0\\game\\\<title ID\> by ps3\_unlock.py (the port's own tool), the way a PS3 installs it. Its own checksum is checked before anything is written. Updates go in version order (1.05, 1.06 ... 2.17): each one goes on top of the one before it; ones that are installed already are skipped. 2. update\_exe.ps1 unlocks the newest update's EBOOT.BIN into GT5\\input\\EBOOT.elf. Then setup.bat (or setup.ps1) generates and builds the game for that version once (about an hour).

- [`Say([string]$s, [string]$c = "Gray")`](../../GT5/scripts/install_pkg.ps1#L30)
- [`Fail([string]$s)`](../../GT5/scripts/install_pkg.ps1#L31)
- [`Read-Sfo([string]$path)`](../../GT5/scripts/install_pkg.ps1#L75)
- [`Installed-Ver([string]$title)`](../../GT5/scripts/install_pkg.ps1#L93)
- [`Show-Untried([string]$v)`](../../GT5/scripts/install_pkg.ps1#L146)
- [`Elf-Sha()`](../../GT5/scripts/install_pkg.ps1#L160)
- [`Invoke-Change([string]$what)`](../../GT5/scripts/install_pkg.ps1#L168)

## joblist.py

[GT5/scripts/joblist.py](../../GT5/scripts/joblist.py), 42 lines

List GPUSyncArray jobs from gmem.py dumps: joblist.py \<lists.bin\> \<lists ea\> \<jobs.bin\> \<jobs ea\> \<list ea\> \[--find ea\]

Each entry is {u16 size, u16 valid, u32 job}. Prints index, job address and the segment each job writes (the job's first pointer into the command area 0x61xxxxxx). --find names the job holding a given address.

## jobs_plan.ps1

[GT5/scripts/jobs\_plan.ps1](../../GT5/scripts/jobs_plan.ps1), 36 lines

The build's job counts when the lifted PPU files have a job pool of their own (GT5\_HEAVY\_JOBS, opt-in; GT5\\CMakeLists.txt). Prints "\<jobs\> \<heavy\>": ninja's job count and the pool's depth.

-Heavy auto from this PC's memory and threads (the default) -Heavy \<n\> the pool's depth as given; the job count from memory as below

A lifted PPU file takes about $HeavyGB of memory to compile, any other file about $LightGB; the build keeps $ReserveGB for Windows and what is open beside it. The pool gets as many lifted files as fit next to two other jobs; the other jobs fill what memory is left, up to one per thread. GT5\_JOBS still sets the job count outright. The two sizes are first figures (GT5\_HEAVY\_GB, GT5\_LIGHT\_GB change them): measure them on a real build with overhaul\\install\\tools\\mem\_watch.ps1 before turning this on for players.

- [`Get-Number([string]$v, [double]$otherwise)`](../../GT5/scripts/jobs_plan.ps1#L14)

## jobsegs.py

[GT5/scripts/jobsegs.py](../../GT5/scripts/jobsegs.py), 51 lines

State of each GPUSyncArray job's command segment in a running gt5.exe: jobsegs.py \<list ea, hex\>

A job's segment starts with a jump to itself until the job has finished. Prints runs of parked and done jobs, then each done segment's way out (the last jump in it) when --walk is given.

## jobtime.py

[GT5/scripts/jobtime.py](../../GT5/scripts/jobtime.py), 49 lines

Audio job timing from a run with SPU\_ORDER set: jobtime.py \<err log\> \[from sec\] \[to sec\]

Per notify on the sound guard: time until the job's event (job), and from that event to the next notify (PPU). Times are host microseconds, seconds count from the first logged line.

- [`show(name, v)`](../../GT5/scripts/jobtime.py#L36)

## kcalls.py

[GT5/scripts/kcalls.py](../../GT5/scripts/kcalls.py), 73 lines

Which win32u and ntdll calls a prof.ps1 capture sits in, for its busiest renderer thread: kcalls.py \<prof.txt\> \[--tid n\]

win32u.dll is mostly thin kernel-call stubs (NtGdiDdDDI\* is the D3D kernel interface), so naming the export names the kernel call. Prints each thread's share of samples per call; a thread is picked by its nvwgf driver samples.

- [`exports(path)`](../../GT5/scripts/kcalls.py#L12)
- [`name(table, rva)`](../../GT5/scripts/kcalls.py#L44)

## keep_times.py

[GT5/scripts/keep\_times.py](../../GT5/scripts/keep_times.py), 148 lines

A re-lift that writes a file again with the same text gives it back its old time.

The re-lift (relift.ps1) writes the PPU chunks only when they change, but most of what else it makes is written every time: the SPU job files (all 86 of them), the SPU programs, src/gen/spu\_jobs.c, the HLE table, the two setjmp chunks. Each rewrite gives a file a new time, and the build then compiles it again although its text is the one it compiled before: an update that re-lifts recompiled every SPU file even when only one PPU chunk had changed. This keeps the old time of every file whose text is the same as before the re-lift, so the build does exactly what it would have done had the re-lift not touched it. A file whose text changed, or a new file, keeps its new time and is compiled.

- [`sha1(path)`](../../GT5/scripts/keep_times.py#L35)
- [`files()`](../../GT5/scripts/keep_times.py#L43)
- [`log_mark()`](../../GT5/scripts/keep_times.py#L60): The build log's size and time: changed when a build ran.
- [`load()`](../../GT5/scripts/keep_times.py#L69)
- [`save()`](../../GT5/scripts/keep_times.py#L77)
- [`restore()`](../../GT5/scripts/keep_times.py#L101)
- [`main()`](../../GT5/scripts/keep_times.py#L134)

## labelcmds.py

[GT5/scripts/labelcmds.py](../../GT5/scripts/labelcmds.py), 33 lines

Find RSX semaphore commands that write given labels, in dumps saved by gmem.py: labelcmds.py \<file\> \<ea, hex\> \[low hex\] \[high hex\]

Looks for method 0x1D6C (offset) with a following 0x1D70/0x1D74 release, in any command header shape, and prints the address, label offset and value. Reports only offsets in low..high (default 0x480..0x4F0).

## lap_lines.py

[GT5/scripts/lap\_lines.py](../../GT5/scripts/lap_lines.py), 169 lines

The laps the game kept for the lap comparison (GT5\_LAP\_LINES, src/gt5\_lapline.cpp): what is there, and one more from a friend.

python lap\_lines.py list \[--json\] python lap\_lines.py add \<file.lap\> \[--json\] python lap\_lines.py drift \[--json\] the best drift run of every track (GT5\_HUD\_DRIFT, src/menu/gt5\_drift\_ui.cpp)

They are files in laps/lines/\<track\>-\<car\>/: a ghost's name begins with g, a friend's with f. The names of the tracks and cars come from the game's own list in the save, which is only read.

- [`Fail.__init__(self, why, text)`](../../GT5/scripts/lap_lines.py#L30)
- [`head(data)`](../../GT5/scripts/lap_lines.py#L35): What a lap's file says about itself; None: it isn't one, or isn't whole.
- [`names(gt5)`](../../GT5/scripts/lap_lines.py#L47): Tracks and cars by their numbers: ({number: name}, {number: name}); empty ones where there is no save yet.
- [`saved_names(gt5)`](../../GT5/scripts/lap_lines.py#L58)
- [`laps(gt5)`](../../GT5/scripts/lap_lines.py#L68)
- [`listed(gt5)`](../../GT5/scripts/lap_lines.py#L79)
- [`add(gt5, file)`](../../GT5/scripts/lap_lines.py#L92)
- [`drift(gt5)`](../../GT5/scripts/lap_lines.py#L123): laps/drift.txt: a track's number and its best run, a line each. The best first.
- [`main(argv=None)`](../../GT5/scripts/lap_lines.py#L135)

## lastwaits.py

[GT5/scripts/lastwaits.py](../../GT5/scripts/lastwaits.py), 19 lines

Each thread's last lwcond wait, from a run with PS3\_LWC\_BT=0: lastwaits.py \<err log\> \[tid ...\]

## lift_spu_jobs.py

[GT5/scripts/lift\_spu\_jobs.py](../../GT5/scripts/lift_spu_jobs.py), 275 lines

Lift every captured raw SPU image and regenerate src/gen/spu\_jobs.c.

GT5's job binaries and its Wws\_Job policy module are raw code+data blobs, not the ELFs build\_spu\_workloads.py discovers. Capture them first, then lift and rebuild:

run.ps1 -Env @{SPU\_DUMP\_MISS="...\\analysis\\spu\_miss"} python scripts/lift\_spu\_jobs.py

The dump name carries the fingerprint the runtime computed, which is the value to register. Run again after each round: a job only dumps once it gets dispatched, and earlier jobs have to work for later ones to be reached.

The Wws\_Job policy module streams a second family of jobs into LS 0x4000 from the EBOOT's own data. Those are found by scanning the EBOOT (wws\_jobs below) and registered as overlays, so they run compiled instead of through the interpreter.

- [`new_opts(image)`](../../GT5/scripts/lift_spu_jobs.py#L70): (options for find\_spu\_functions.py, for spu\_lifter.py): FIND\_NEW and LIFT\_NEW, none for an image natives.txt names.
- [`native_opts(image)`](../../GT5/scripts/lift_spu_jobs.py#L77): --frozen-funcs / --keep-entries for one image, from natives.txt.
- [`static_entries(image, blob=None)`](../../GT5/scripts/lift_spu_jobs.py#L105)
- [`known_names()`](../../GT5/scripts/lift_spu_jobs.py#L122): A Wws job image is named after its address in the EBOOT (w\<address\>), and that address differs between releases: the game updates keep some of the disc's images byte for byte, somewhere else.
- [`name_jobs(jobs)`](../../GT5/scripts/lift_spu_jobs.py#L132): (name, ea, entry, code, blob) for each Wws job: the listed name of its bytes, else w\<its address\>.
- [`run(*args)`](../../GT5/scripts/lift_spu_jobs.py#L148)
- [`lift(blob, fp)`](../../GT5/scripts/lift_spu_jobs.py#L156)
- [`wws_jobs()`](../../GT5/scripts/lift_spu_jobs.py#L172): Every Wws job in the EBOOT, as (ea, entry offset, code size, blob).
- [`lift_wws(job)`](../../GT5/scripts/lift_spu_jobs.py#L190)
- [`main()`](../../GT5/scripts/lift_spu_jobs.py#L208)

## lift_stamp.py

[GT5/scripts/lift\_stamp.py](../../GT5/scripts/lift_stamp.py), 71 lines

Fingerprint of everything the generated code is made from, so an update knows when to re-lift.

python scripts/lift\_stamp.py prints the current fingerprint python scripts/lift\_stamp.py --write records it as the fingerprint of the last lift (relift.ps1 does) python scripts/lift\_stamp.py --check exit 0 when the last lift is still current, 1 when a re-lift is due

The fingerprint covers the lift tools in ps3recomp/tools, the GT5 lift scripts, the game-code mods and this copy's EBOOT.elf. A mod that only writes data ("data", no "patches") is left out: the game writes it into memory at start-up (src/gt5\_moddata.cpp), so adding, changing or removing one needs no re-lift. Runtime-only changes (graphics, sound, input) leave it alone: those need a rebuild, not a re-lift.

- [`code_mod(path)`](../../GT5/scripts/lift_stamp.py#L25): True unless the mod.json reads and has no game-code patches (a data-only mod).
- [`inputs()`](../../GT5/scripts/lift_stamp.py#L33)
- [`fingerprint()`](../../GT5/scripts/lift_stamp.py#L41)
- [`main()`](../../GT5/scripts/lift_stamp.py#L52)

## linux_check.py

[GT5/scripts/linux\_check.py](../../GT5/scripts/linux_check.py), 1010 lines

The kinds of Linux build break seen so far, found without a Linux PC, a compiler or the game.

The Linux build (GT5/linux/CMakeLists.txt, setup.sh) is compiled only on players' PCs, so a release has gone out three times with a Linux build that stopped at the link (GitHub \#97, \#112, v0.1.248). Each break was of a kind a script can see in the sources. This one reads the dev tree and the runtime (ps3recomp with GT5's changes) and looks for:

- [`read(path)`](../../GT5/scripts/linux_check.py#L57)
- [`rel(path, root)`](../../GT5/scripts/linux_check.py#L62)
- [`blank(src)`](../../GT5/scripts/linux_check.py#L69): Comments and string / character literals replaced by spaces; line breaks kept, so line numbers stay.
- [`blank_comments(src)`](../../GT5/scripts/linux_check.py#L74): Only the comments replaced by spaces (string literals kept: an \#include's "name").
- [`_Expr.__init__(self, text, val)`](../../GT5/scripts/linux_check.py#L99)
- [`_Expr.peek(self)`](../../GT5/scripts/linux_check.py#L110)
- [`_Expr.take(self)`](../../GT5/scripts/linux_check.py#L113)
- [`_Expr.run(self)`](../../GT5/scripts/linux_check.py#L117)
- [`_Expr.cond(self)`](../../GT5/scripts/linux_check.py#L123)
- [`_Expr.orr(self)`](../../GT5/scripts/linux_check.py#L134)
- [`_Expr.andd(self)`](../../GT5/scripts/linux_check.py#L142)
- [`_Expr.bit(self)`](../../GT5/scripts/linux_check.py#L150)
- [`_Expr.cmp(self)`](../../GT5/scripts/linux_check.py#L158)
- [`_Expr.add(self)`](../../GT5/scripts/linux_check.py#L169)
- [`_Expr.mul(self)`](../../GT5/scripts/linux_check.py#L177)
- [`_Expr.unary(self)`](../../GT5/scripts/linux_check.py#L188)
- [`_macro_val(defs, plat, name, is_defined)`](../../GT5/scripts/linux_check.py#L236)
- [`_merge(states)`](../../GT5/scripts/linux_check.py#L256)
- [`_define_value(body)`](../../GT5/scripts/linux_check.py#L269)
- [`regions(path)`](../../GT5/scripts/linux_check.py#L279): \[(windows, linux)\] per line (1-based; index 0 unused): False only where that platform certainly leaves it out.
- [`lines_on(path)`](../../GT5/scripts/linux_check.py#L368)
- [`on_linux(path, line)`](../../GT5/scripts/linux_check.py#L374)
- [`on_windows(path, line)`](../../GT5/scripts/linux_check.py#L379)
- [`line_of(text, pos)`](../../GT5/scripts/linux_check.py#L384)
- [`find_runtime(given=None)`](../../GT5/scripts/linux_check.py#L391)
- [`walk(root, sub, exts)`](../../GT5/scripts/linux_check.py#L400)
- [`runtime_sources(rt)`](../../GT5/scripts/linux_check.py#L415): The runtime's .c / .cpp files each build compiles: {path: (windows, linux)}. As the runtime's CMakeLists.txt globs them (libs/\<dir\>/\*\*/\*.c, runtime/diag, runtime/\*\*, less tests, the PPU scaffold and spu\_dispatch\_mt.c) ...
- [`cmake_names(text)`](../../GT5/scripts/linux_check.py#L445): src/ files a CMake file names outside comments and message() / option() descriptions.
- [`gt5_sources()`](../../GT5/scripts/linux_check.py#L456): GT5's own .c / .cpp files each build compiles: {path: (windows, linux)}. Linux
- [`hle_pattern(rt)`](../../GT5/scripts/linux_check.py#L481)
- [`hle_files(rt)`](../../GT5/scripts/linux_check.py#L492)
- [`defs_in(path, text_blank, pattern)`](../../GT5/scripts/linux_check.py#L501): \[(name, line)\] of definitions matching pattern in comment-blanked text.
- [`scopes(path, b)`](../../GT5/scripts/linux_check.py#L516): Per line (1-based): (depth, internal, namespace). depth = braces open at the line's start that are neither extern "C" nor a namespace's (0 = file scope)
- [`qual(ns, name)`](../../GT5/scripts/linux_check.py#L559)
- [`all_defs(paths, active_on)`](../../GT5/scripts/linux_check.py#L563): {name: \[(path, line)\]} of non-static definitions at file scope, outside anonymous namespaces, on lines `active_on` (PLAT\_WIN / PLAT\_LIN) compiles: the functions other files can call.
- [`check_table(rt, lin_files, say)`](../../GT5/scripts/linux_check.py#L587)
- [`check_winonly(all_files, say, verbose)`](../../GT5/scripts/linux_check.py#L622)
- [`relp(p)`](../../GT5/scripts/linux_check.py#L726)
- [`ps_list(text, var)`](../../GT5/scripts/linux_check.py#L740)
- [`check_lists(say)`](../../GT5/scripts/linux_check.py#L745)
- [`check_headers(all_files, rt, say)`](../../GT5/scripts/linux_check.py#L812)
- [`check_settings(rt, say)`](../../GT5/scripts/linux_check.py#L855)
- [`lift_tools(rt)`](../../GT5/scripts/linux_check.py#L874): {file: sha1} of what lift\_stamp.py counts, less this copy's game and mods: any change makes every player's PC translate the whole game again (10 minutes and more), also a test script that only happens to lie in tools/.
- [`check_lift(rt, say)`](../../GT5/scripts/linux_check.py#L884): What the lift is made with is what the last release had (GT5/scripts/lift\_tools.txt; linux\_check.py --write-lift when it is meant to change).
- [`check_menu(rt, say)`](../../GT5/scripts/linux_check.py#L905): The rows the in-game menu hides on Linux (rsx\_vulkan\_backend.c, k\_vk\_menu\_hidden) against what the Linux build does with each setting (linux\_settings\_gen's verdicts)
- [`run(rt, only=CHECKS, verbose=False, out=print, dev=None)`](../../GT5/scripts/linux_check.py#L939): The findings, as lines. dev: another dev tree than this script's (the tests' made-up trees).
- [`main(argv=None)`](../../GT5/scripts/linux_check.py#L979)

## linux_settings_gen.py

[GT5/scripts/linux\_settings\_gen.py](../../GT5/scripts/linux_settings_gen.py), 294 lines

The table of the Linux settings program (GT5/linux/settings\_menu.py), made from the one list of the settings (GT5/config/settings.toml, settings\_gen.py) as the launcher's and the F1 menu's rows are.

python GT5/scripts/linux\_settings\_gen.py \[--runtime DIR\] write GT5/linux/settings\_pages.json python GT5/scripts/linux\_settings\_gen.py --check \[--runtime DIR\] change nothing; exit 1 when the file is not what today's sources make

A row, or a value of one, that can't do anything in the Linux build is left out: by its `when` (Windows, DirectX 12, HDR, DLSS and FSR), and by what the game's code does with its key (settings\_inventory.py, renderer\_parity.py, OVERRIDES). Also in the table: what GT5/play.sh starts with, and its Steam Deck block. No dates, paths or anything from this PC, so the same sources always make the same file (linux\_check.py's "settings" check, flow.py).

Settings: `GT5_DETAIL`, `GT5_FSR_UP_VERSION`, `GT5_GHOST_RACE`, `GT5_HUD_DELTA`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_OVERTAKE`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_STYLE`, `GT5_HUD_RADAR_X`, `GT5_HUD_RADAR_Y`, `GT5_HUD_SECTORS`, `GT5_LAN`, `GT5_LAN_IP`, `GT5_LAN_PASSWORD`, `GT5_LAN_PEERS`, `GT5_LAUNCHER_LANG`, `GT5_LAUNCH_WINDOW`, `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_FILE`, `GT5_LOOK_GRAIN`, `GT5_LOOK_LUT`, `GT5_LOOK_LUT_MIX`, `GT5_LOOK_PIXELS`, `GT5_LOOK_SHARPEN`, `GT5_LOOK_VIGNETTE`, `GT5_LOOK_WARM`, `GT5_MENU_STYLE`, `GT5_MUSIC_DIR`, `GT5_PRESET`, `GT5_RENDERER`, `LD_AA`, `PAD_DS_HAPTICS`, `PAD_DS_TRIGGERS`, `PAD_XB_TRIGGERS`, `PS3_MOUSE_STEER`, `PS3_MOUSE_STEER_CENTER`, `PS3_MOUSE_STEER_SENS`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_BUTTON_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_SHIFTER_DEVICE`, `PS3_WHEEL_THROTTLE_DEVICE`

- [`read(path)`](../../GT5/scripts/linux_settings_gen.py#L87)
- [`play_sh()`](../../GT5/scripts/linux_settings_gen.py#L94): (the values play.sh exports before it reads settings.sh, its Steam Deck block's values).
- [`verdict(key, v)`](../../GT5/scripts/linux_settings_gen.py#L115): (linux, reason) from renderer\_parity's verdict, with OVERRIDES.
- [`here(when)`](../../GT5/scripts/linux_settings_gen.py#L132): What is left of a `when` on Linux; None: never.
- [`pair(s)`](../../GT5/scripts/linux_settings_gen.py#L145)
- [`values(gen, reg, s, does)`](../../GT5/scripts/linux_settings_gen.py#L150): A row's values: its name, the switches it writes, and each set of switches that means it.
- [`names(gen, reg, text)`](../../GT5/scripts/linux_settings_gen.py#L174)
- [`build(rt=None)`](../../GT5/scripts/linux_settings_gen.py#L181)
- [`dumps(table)`](../../GT5/scripts/linux_settings_gen.py#L246): One row a line: a change shows as the rows it changes.
- [`check(rt=None)`](../../GT5/scripts/linux_settings_gen.py#L262): "" when GT5/linux/settings\_pages.json is what the sources make now, else a few words on what differs.
- [`main(argv=None)`](../../GT5/scripts/linux_settings_gen.py#L276)

## liveplay.ps1

[GT5/scripts/liveplay.ps1](../../GT5/scripts/liveplay.ps1), 13 lines

Start the game muted and behind other windows for driving by hand with gp.py: liveplay.ps1 -Tag lp -Seconds 1800 Frames land in analysis\\frames\_\<Tag\>; only the newest few .ppm dumps are kept. Saves go to the normal hdd0.

## livery_car.py

[GT5/scripts/livery\_car.py](../../GT5/scripts/livery_car.py), 754 lines

A car that can wear a livery, made on the player's PC from the player's own disc.

livery\_car.py \<model code\> \[--gt5 DIR\] \[--json\]

The game has written the car's race file to liveries\\.cars\\\<code\>\\race before (gt5\_volread.cpp, GT5\_CAR\_FILES). This script reads it and writes beside it: body what the launcher's livery editor shows: the outside as triangles, and where each point lies in the livery's picture model the same car file, able to wear a livery. The game takes it in place of its own once it lies in liveries\\.worn (gt5\_modfiles.cpp) car.txt the name of the livery's picture: textures\\replace\\\<name\>.dds

- [`word(d, a)`](../../GT5/scripts/livery_car.py#L50)
- [`back(v)`](../../GT5/scripts/livery_car.py#L55)
- [`Order.__init__(self, d, a, at)`](../../GT5/scripts/livery_car.py#L67)
- [`Order.reads(self)`](../../GT5/scripts/livery_car.py#L77): \[(number of the source, the register's places it reads)\]
- [`places(r, half, parts)`](../../GT5/scripts/livery_car.py#L86): A register as its halves: a whole one covers two of the half ones.
- [`orders(code)`](../../GT5/scripts/livery_car.py#L93)
- [`carried(code)`](../../GT5/scripts/livery_car.py#L103): What a program for corners hands on as it is, times and plus a fixed number: {output: \[(which input, its part, times, plus) or None, for x y z w\]}
- [`with_livery(code, unit, livery)`](../../GT5/scripts/livery_car.py#L167): (the program with the livery in it, after which 16 bytes something was put in, how many registers it needs), None: not one that shows paint.
- [`Car.__init__(self, m)`](../../GT5/scripts/livery_car.py#L228)
- [`Car.record(self, k, variant=0)`](../../GT5/scripts/livery_car.py#L242)
- [`Car.bindings(self, r)`](../../GT5/scripts/livery_car.py#L245)
- [`Car.picture(self, s)`](../../GT5/scripts/livery_car.py#L249): (width, height, kind, where, levels, which byte is alpha, red, green, blue) of what a sampler reads; None: the game gives it while it runs.
- [`Car.held(self, s)`](../../GT5/scripts/livery_car.py#L262): 1: beyond the left and right edge of the picture its edge goes on, 2: beyond the upper and lower one; else the picture starts again.
- [`Car.look(self, k, v)`](../../GT5/scripts/livery_car.py#L267)
- [`Car._paint(self)`](../../GT5/scripts/livery_car.py#L272): The materials that are the car's paint: they wear dirt, and they change with the car's colour. A race car has one colour: there it is what has a paint's reflection or a printed skin.
- [`Car.programs(self, s)`](../../GT5/scripts/livery_car.py#L293): The records of the programs of a shader.
- [`Car.reads(self, p, name=None)`](../../GT5/scripts/livery_car.py#L300): {name: number of its place} of the pictures a program reads.
- [`Car.own_places(self, k, picture)`](../../GT5/scripts/livery_car.py#L308): Where a corner of this material keeps its place in one of its pictures: (name of the numbers, (which, times, plus) across, the same down).
- [`small_picture(code, w=SIDE)`](../../GT5/scripts/livery_car.py#L333): Black, nothing covered; which of two equal colours a point takes spells the car's number. All its levels.
- [`picture_name(data, form, w, h)`](../../GT5/scripts/livery_car.py#L345): The port's name for a picture (libs/video/rsx\_texpack.c, rsx\_texpack\_hash).
- [`wearing(car, code)`](../../GT5/scripts/livery_car.py#L368): The car's file, able to wear a livery.
- [`numbers(piece, rest, name)`](../../GT5/scripts/livery_car.py#L485): The values of all corners of a piece: a list of tuples, None: it has none of that name.
- [`level(d, pic, big)`](../../GT5/scripts/livery_car.py#L505): The first level of a picture that isn't `big`: (width, height, kind, its bytes)
- [`middle(d, pic)`](../../GT5/scripts/livery_car.py#L520): The mean colour of a picture, roughly: from a small one of its levels. -\> red, green, blue, alpha; 0 to 255
- [`ramp_colour(d, pic)`](../../GT5/scripts/livery_car.py#L541): The paint's colour out of the picture that colours it by the angle: the row the paint takes, from the middle on.
- [`first(script)`](../../GT5/scripts/livery_car.py#L553): The parts a car as it is delivered shows: of a choice (exhaust, wing, skirts) the first; and all the others.
- [`body(car, donor)`](../../GT5/scripts/livery_car.py#L567): The bytes of the editor's file.
- [`put(path, data)`](../../GT5/scripts/livery_car.py#L692)
- [`make(gt5, code)`](../../GT5/scripts/livery_car.py#L698)
- [`main(argv)`](../../GT5/scripts/livery_car.py#L731)

## look_spirv.py

[GT5/scripts/look\_spirv.py](../../GT5/scripts/look_spirv.py), 107 lines

The Vulkan renderer's shaders for the finished picture as SPIR-V words. GT5/src/menu/gt5\_look\_spirv.h from the shader text in gt5\_look\_dx12.cpp: the colour look's vertex and pixel shader, for gt5\_look\_vk.cpp. One text for both renderers: only where its numbers come from is another. GT5/src/menu/gt5\_photo\_spirv.h from the text at the top of gt5\_photo\_vk.cpp: Photo Mode's compute shader. Run after a change of one; needs dxc and spirv-val from the Vulkan SDK (VULKAN\_SDK, or --sdk). --check: compare only.

python GT5/scripts/look\_spirv.py \[--sdk C:/VulkanSDK/1.4.363.0\] \[--check\]

In the log: `[end]`

- [`shader(text, name)`](../../GT5/scripts/look_spirv.py#L29): The C string `name`: its lines, one after the other.
- [`compile_one(sdk, hlsl, stage, tmp)`](../../GT5/scripts/look_spirv.py#L41)
- [`words(name, w)`](../../GT5/scripts/look_spirv.py#L55)
- [`look(sdk, tmp)`](../../GT5/scripts/look_spirv.py#L59)
- [`photo(sdk, tmp)`](../../GT5/scripts/look_spirv.py#L74)
- [`main()`](../../GT5/scripts/look_spirv.py#L82)

## mainstack.ps1

[GT5/scripts/mainstack.ps1](../../GT5/scripts/mainstack.ps1), 10 lines

Short muted run, sampling the main thread: mainstack.ps1 -Tag ms -Blocks 1 \[-At 45\] \[-Seconds 65\]

## master_mod.ps1

[GT5/scripts/master\_mod.ps1](../../GT5/scripts/master_mod.ps1), 191 lines

The GT5 Master Mod (by Nenkai and ddm, https://gt5mm.gt-mod.site/) in one step. The launcher's Help \> Master Mod runs it; by hand: powershell -ExecutionPolicy Bypass -File GT5\\scripts\\master\_mod.ps1 -Get the newest version, downloaded and installed powershell -ExecutionPolicy Bypass -File GT5\\scripts\\master\_mod.ps1 -Show what's installed, and the newest version powershell -ExecutionPolicy Bypass -File GT5\\scripts\\master\_mod.ps1 -Remove the game's own files back

- [`Say([string]$s, [string]$c = "Gray")`](../../GT5/scripts/master_mod.ps1#L21)
- [`Fail([string]$s)`](../../GT5/scripts/master_mod.ps1#L22)
- [`Read-Sfo([string]$path)`](../../GT5/scripts/master_mod.ps1#L29)
- [`Find-Newest()`](../../GT5/scripts/master_mod.ps1#L78)
- [`Zip-Ok([string]$p)`](../../GT5/scripts/master_mod.ps1#L130)

## methodfind.py

[GT5/scripts/methodfind.py](../../GT5/scripts/methodfind.py), 21 lines

Tally arguments of an RSX method in a gmem.py dump: methodfind.py \<file\> \<ea hex\> \<method hex\> \[method hex ...\]

Scans for one-argument headers of each method (a cheap pattern; it can catch look-alike data) and counts values.

## mod_profile.py

[GT5/scripts/mod\_profile.py](../../GT5/scripts/mod_profile.py), 562 lines

Mod profiles and the race code: which of the mods that are on change a race, as one short code two players compare before a LAN race, and named sets of mods to switch between.

python scripts/mod\_profile.py code \[--json\] the race code of the mods that are on now python scripts/mod\_profile.py compare "\<a friend's code or list\>" \[--json\] python scripts/mod\_profile.py list \[--json\] the saved profiles python scripts/mod\_profile.py save "\<name\>" \[--json\] the mods that are on now, kept under that name python scripts/mod\_profile.py use "\<name\>" \[--json\] that profile's mods on, every other mod off python scripts/mod\_profile.py delete "\<name\>" \[--json\]

Settings: `GT5_MOD_`

- [`Refused.__init__(self, why, text)`](../../GT5/scripts/mod_profile.py#L63)
- [`switch_of(name)`](../../GT5/scripts/mod_profile.py#L70)
- [`settings_file(gt5, given=None)`](../../GT5/scripts/mod_profile.py#L74)
- [`read_settings(path)`](../../GT5/scripts/mod_profile.py#L84): {KEY: value} of a settings.bat (set "K=V") or settings.sh (export K=V); later lines win.
- [`installed(gt5)`](../../GT5/scripts/mod_profile.py#L107): The mods in GT5/mods in the mods' order: \[{folder, name, m (mod.json), dir}\] (unreadable ones left out).
- [`on_now(mods, settings, given_on)`](../../GT5/scripts/mod_profile.py#L127): The folders of the mods that are on: given\_on (from --on), else each mod's switch, else its "default".
- [`HashCache.__init__(self, gt5)`](../../GT5/scripts/mod_profile.py#L144)
- [`HashCache.sha(self, p)`](../../GT5/scripts/mod_profile.py#L154)
- [`HashCache.save(self)`](../../GT5/scripts/mod_profile.py#L166)
- [`file_list(folder, cache, limit=50000)`](../../GT5/scripts/mod_profile.py#L175): \[(path the game knows it by, SHA-256)\] of a mod's files folder, as src/gt5\_modfiles.cpp keys the paths.
- [`has_cars(m)`](../../GT5/scripts/mod_profile.py#L193)
- [`race_parts(x, eb, cache)`](../../GT5/scripts/mod_profile.py#L199): What one mod changes in a race, as plain data to hash; None when nothing (see the top of this file).
- [`digest(obj)`](../../GT5/scripts/mod_profile.py#L233)
- [`touches(parts)`](../../GT5/scripts/mod_profile.py#L238): {kind: set of things} a mod's race parts change, to find two mods that change the same thing.
- [`short(code_hex)`](../../GT5/scripts/mod_profile.py#L253): The first 40 bits of a hex digest as 8 characters of ALPHABET, "XXXX-XXXX".
- [`race_code(gt5, on_folders, mods=None)`](../../GT5/scripts/mod_profile.py#L260): The race code of these mods: {code, mods: \[{folder, name, version, hash, parts}\], wins: \[\[a, b\]\], text}.
- [`compare(mine, theirs_text)`](../../GT5/scripts/mod_profile.py#L294): A friend's code or "GT5 mods for racing" text against mine (race\_code's answer).
- [`profiles_path(gt5)`](../../GT5/scripts/mod_profile.py#L324)
- [`read_profiles(gt5)`](../../GT5/scripts/mod_profile.py#L328)
- [`write_profiles(gt5, profiles)`](../../GT5/scripts/mod_profile.py#L344)
- [`clean_name(name)`](../../GT5/scripts/mod_profile.py#L352)
- [`find_profile(profiles, name)`](../../GT5/scripts/mod_profile.py#L361)
- [`listing(gt5, on_folders)`](../../GT5/scripts/mod_profile.py#L368)
- [`save_profile(gt5, name, on_folders)`](../../GT5/scripts/mod_profile.py#L381)
- [`delete_profile(gt5, name)`](../../GT5/scripts/mod_profile.py#L398)
- [`write_order(gt5, first)`](../../GT5/scripts/mod_profile.py#L408): GT5/mods/order.txt with `first` at the top, then the other mods in their order now; False when unchanged.
- [`write_switches(path, switches)`](../../GT5/scripts/mod_profile.py#L424): The GT5\_MOD\_ lines of a settings.bat or settings.sh set to these values (changed in place, else added).
- [`use_profile(gt5, name, settings_path, write_settings)`](../../GT5/scripts/mod_profile.py#L447)
- [`main()`](../../GT5/scripts/mod_profile.py#L474)

## mod_tool.py

[GT5/scripts/mod\_tool.py](../../GT5/scripts/mod_tool.py), 1013 lines

The mods in GT5/mods: what each one does on this copy of the game, and mods as zip files to share.

python scripts/mod\_tool.py status every mod: what it changes, whether it fits this game python scripts/mod\_tool.py check \<mod.zip \| folder\> would this mod install, and what would it do here python scripts/mod\_tool.py install \<mod.zip \| folder\> check it, then put it in GT5/mods/\<name\> python scripts/mod\_tool.py export \<name\> \<out.zip\> a mod of yours as a zip someone else can install python scripts/mod\_tool.py index-entry \<mod.zip\> --url \<https link to the zip\> its entry for mods-index.json python scripts/mod\_tool.py index-check \<mods-index.json\> \[\<mod.zip\>...\] the index, and each zip against it

Settings: `GT5_MOD_`

- [`Refused.__init__(self, why, text)`](../../GT5/scripts/mod_tool.py#L65)
- [`Eboot.__init__(self, path)`](../../GT5/scripts/mod_tool.py#L72)
- [`Eboot.word(self, addr)`](../../GT5/scripts/mod_tool.py#L85): The instruction word at addr, as scripts/mods.py reads it (file bytes only).
- [`Eboot.find(self, words)`](../../GT5/scripts/mod_tool.py#L92)
- [`Eboot.data(self, addr, n)`](../../GT5/scripts/mod_tool.py#L103): n bytes as the game finds them once the EBOOT is loaded (zeros past a segment's file part), or None.
- [`load_eboot(gt5)`](../../GT5/scripts/mod_tool.py#L113)
- [`nonempty_lists(part)`](../../GT5/scripts/mod_tool.py#L121)
- [`check_code(name, m, eb)`](../../GT5/scripts/mod_tool.py#L125): The "patches" part against this EBOOT, as scripts/mods.py does it. -\> (state, detail, \[(addr, orig, new)\]): none \| unknown \| other \| ok \| error.
- [`read_writes(lst)`](../../GT5/scripts/mod_tool.py#L173): One "data" list -\> \[(addr, orig bytes, new bytes)\], or None when it can't be read (gt5\_moddata.cpp's rules).
- [`data_lists(m)`](../../GT5/scripts/mod_tool.py#L195): The "data" part's lists of writes, or None when one can't be read.
- [`check_data(m, eb)`](../../GT5/scripts/mod_tool.py#L208): The "data" part. -\> (state, detail, \[(addr, orig, new)\]): none \| unknown \| other \| ok \| error.
- [`data_on_top(m, eb, written)`](../../GT5/scripts/mod_tool.py#L224): A mod made on top of mods before it (src/gt5\_moddata.cpp): its first list whose every "orig" is what the EBOOT holds once their writes are in (written: {addr: (byte, folder)}). -\> (writes, {folders under it}) or None.
- [`car_fields(m)`](../../GT5/scripts/mod_tool.py#L248): {(car label, field)} of the "cars" part ("\*" = every car), as src/gt5\_carstats.cpp tells them apart.
- [`event_fields(m)`](../../GT5/scripts/mod_tool.py#L263): {(event file, tag)} of the "events" part ("\*" = every event file), as src/gt5\_modevents.cpp keys them.
- [`file_paths(folder, limit=50000)`](../../GT5/scripts/mod_tool.py#L282): The paths a mod's files folder replaces, as src/gt5\_modfiles.cpp keys them (lower case, '/').
- [`check_cars(m)`](../../GT5/scripts/mod_tool.py#L297)
- [`check_events(m)`](../../GT5/scripts/mod_tool.py#L306)
- [`built_in(gt5, name, patches)`](../../GT5/scripts/mod_tool.py#L315): Was the game's code last lifted with these patches of this mod (analysis/insn\_patches.json)? A copy of the game that was built somewhere else has no such list: then, does its gt5.exe know the mod's switch at all.
- [`has_files(folder)`](../../GT5/scripts/mod_tool.py#L335): Does the mod's folder hold a files folder with a file in it (src/gt5\_modfiles.cpp: they replace the game's)?
- [`describe(name, m, eb, gt5, files=False, own_car=False, rules=False)`](../../GT5/scripts/mod_tool.py#L343): What one mod.json does on this copy of the game (files: its folder has a files folder; own\_car: it has a car.txt, docs/OWN-CAR.md; rules: it has a rules.txt, docs/RACE-RULES.md).
- [`mod_order(mods_dir, folders)`](../../GT5/scripts/mod_tool.py#L379): The folders in the mods' order, as src/gt5\_modjson.h's mod\_folders() reads it: the ones GT5/mods/order.txt names (one a line, '\#' lines skipped, names compared in any case), then the others in name order.
- [`apply_data_order(mods, eb)`](../../GT5/scripts/mod_tool.py#L400): The "data" parts in the mods' order (src/gt5\_moddata.cpp): a mod that writes bytes a mod before it writes is left out whole (its conflict says so)
- [`conflict_what(kind, items)`](../../GT5/scripts/mod_tool.py#L424): A few words for the first thing two mods both change.
- [`find_clashes(mods)`](../../GT5/scripts/mod_tool.py#L434): Mods (in the mods' order) that change the same thing. Each gets the other's name in "clashes" and an entry in "conflicts" per kind with who wins
- [`public(r)`](../../GT5/scripts/mod_tool.py#L461)
- [`status(gt5)`](../../GT5/scripts/mod_tool.py#L465)
- [`plain_name(name)`](../../GT5/scripts/mod_tool.py#L501): A file name that stays in the mod's own folder on Windows: no folder, no drive or stream
- [`extra_ok(name, size)`](../../GT5/scripts/mod_tool.py#L512): A file beside mod.json that goes along: a text file, a picture or an own car's model, of a sane size.
- [`unpack(z, info)`](../../GT5/scripts/mod_tool.py#L524): One file of a zip, and never more of it than the zip says it is: a small zip can hold a file of many GB.
- [`read_package(src)`](../../GT5/scripts/mod_tool.py#L535): -\> (mod.json's bytes, {file name: bytes} of what goes along, \[names left out\]).
- [`check_package(src, gt5, rename=None)`](../../GT5/scripts/mod_tool.py#L593): Read and check a mod. -\> (name, what it does here, mod.json bytes, extras, left out).
- [`check_sha256(src, want)`](../../GT5/scripts/mod_tool.py#L622): --sha256: the zip must be this very file (the launcher's mod list names it), before anything is read from it.
- [`install(src, gt5, replace=False)`](../../GT5/scripts/mod_tool.py#L638)
- [`export(folder, out, gt5, rename=None)`](../../GT5/scripts/mod_tool.py#L666)
- [`file_sha256(path)`](../../GT5/scripts/mod_tool.py#L716)
- [`eboots_of(m)`](../../GT5/scripts/mod_tool.py#L724): The EBOOT SHA-1s a mod's code and data lists are for: \["\*"\] when one is for every copy, \[\] when it has neither (car values and events fit every copy).
- [`livery_of(path)`](../../GT5/scripts/mod_tool.py#L735): What a livery file (launcher/app/PaintShare.cs) says of itself: "GT5P", 1, a CRC-32, then deflated a length and its livery.json.
- [`livery_entry(src, url, page)`](../../GT5/scripts/mod_tool.py#L760)
- [`index_entry(src, gt5, url, page='', releases='')`](../../GT5/scripts/mod_tool.py#L772): The index entry for a mod zip, from its mod.json and the zip's own bytes, or for a livery file.
- [`index_problems(index)`](../../GT5/scripts/mod_tool.py#L798): What is wrong with a mods-index.json (parsed): a list of sentences, empty when nothing is.
- [`index_check(index_file, zips, gt5)`](../../GT5/scripts/mod_tool.py#L855): The index's problems, then each zip against the entry of its mod's name.
- [`words(r)`](../../GT5/scripts/mod_tool.py#L902)
- [`main()`](../../GT5/scripts/mod_tool.py#L929)

## mods.py

[GT5/scripts/mods.py](../../GT5/scripts/mods.py), 193 lines

Collect the game-code mods in GT5/mods into the lifter's --insn-patches file and their switches.

python scripts/mods.py (relift.ps1 runs it before the lifter)

A mod is a folder GT5/mods/\<name\>/ with a mod.json:

{ "name": "unlock-fps", "description": "What it does, in a sentence.", "default": false, "patches": { "\<SHA-1 of the decrypted EBOOT.elf it was written for\>": \[ {"addr": "0x008CFFB4", "orig": "0x8089001C", "new": "0x38800000", "note": "why"} \] } }

In the log: `[mods]`

- [`eboot_words(path)`](../../GT5/scripts/mods.py#L48): vaddr -\> 32-bit word reader for the ELF's loadable segments.
- [`main()`](../../GT5/scripts/mods.py#L79)

## mods_table.py

[GT5/scripts/mods\_table.py](../../GT5/scripts/mods_table.py), 69 lines

The list of the mods in docs/MODS-AND-SAVES.md, made from the texts on the launcher's cards.

python GT5/scripts/mods\_table.py print the list (Markdown) python GT5/scripts/mods\_table.py --write put it into the page, between its two marker lines python GT5/scripts/mods\_table.py --check exit 1 when the page holds another list than the cards give

Cards nobody sees aren't in it: the ranked races' (Has = Ranked), as long as League.cs has no address for them.

Works in a clone of the published repository and in the development tree. Standard library only.

- [`read(path)`](../../GT5/scripts/mods_table.py#L22)
- [`table()`](../../GT5/scripts/mods_table.py#L27)
- [`main()`](../../GT5/scripts/mods_table.py#L44)

## move_install.ps1

[GT5/scripts/move\_install.ps1](../../GT5/scripts/move_install.ps1), 14 lines

Runs move\_install.py with the port's own Python, for the launcher (Help \> Move the install...). move\_install.ps1 -What copy -To "\<the new folder\>" or -What delete-old

## move_install.py

[GT5/scripts/move\_install.py](../../GT5/scripts/move_install.py), 485 lines

Move the whole install to another folder or drive, in two steps the player decides on one by one.

python GT5/scripts/move\_install.py check \<new folder\> may it go there? (nothing is changed) python GT5/scripts/move\_install.py copy \<new folder\> copy it there and check every file; the old folder stays python GT5/scripts/move\_install.py clean \<new folder\> take away what a copy left that was stopped (\<new folder\>.moving) python GT5/scripts/move\_install.py old run in the new place: is the old folder still there? python GT5/scripts/move\_install.py delete-old run in the new place: delete the old folder --json: "check" and "old" answer in one line of JSON (the launcher's window reads it).

- [`Stop.__init__(self, why, text)`](../../GT5/scripts/move_install.py#L48)
- [`say(phase, pct, words='')`](../../GT5/scripts/move_install.py#L53)
- [`is_link(st)`](../../GT5/scripts/move_install.py#L58): A junction or a symbolic link (an online-only file of OneDrive is neither: it is a file).
- [`link_target(p)`](../../GT5/scripts/move_install.py#L63)
- [`walk(root, seen=lambda n: None)`](../../GT5/scripts/move_install.py#L68): (\[folders\], {file: (size, time)}, {link: where it leads}) of a folder, all as paths below it with "/". Links aren't followed.
- [`inside(path, root)`](../../GT5/scripts/move_install.py#L90)
- [`file_system(folder)`](../../GT5/scripts/move_install.py#L95): "NTFS", "FAT32" ... and whether it is a network drive (Windows; else "", False).
- [`exists_above(p)`](../../GT5/scripts/move_install.py#L107)
- [`check(new, root, files=None)`](../../GT5/scripts/move_install.py#L114): Everything that can be known before a byte is copied. -\> {to, need, free, files}; Stop says what is wrong.
- [`Reader.__init__(self)`](../../GT5/scripts/move_install.py#L163)
- [`Reader.digest(self, path, done)`](../../GT5/scripts/move_install.py#L178)
- [`copy_file(src, dst, done)`](../../GT5/scripts/move_install.py#L205)
- [`make_link(target, at, was_dir=True)`](../../GT5/scripts/move_install.py#L216)
- [`remove_tree(root, tick=lambda n: None, last='')`](../../GT5/scripts/move_install.py#L224): A folder with everything in it. A link goes as a link. last: a file of it that goes after all others. -\> \[what couldn't be removed\]
- [`renamed(data, old, new)`](../../GT5/scripts/move_install.py#L255): A text file's bytes with the old folder's name replaced by the new one's: with \\ and with /, whatever the case, and only as a whole folder name (...\\GT5 isn't in ...\\GT5-old).
- [`rename(a, b)`](../../GT5/scripts/move_install.py#L263)
- [`clean(new)`](../../GT5/scripts/move_install.py#L273): What a stopped copy left: only a folder that says it is one.
- [`copy(new, root)`](../../GT5/scripts/move_install.py#L286)
- [`old_of(root)`](../../GT5/scripts/move_install.py#L377): What the new place knows of the old one: {old, there, size, when}; {} when this install wasn't moved.
- [`delete_old(root)`](../../GT5/scripts/move_install.py#L395)
- [`main()`](../../GT5/scripts/move_install.py#L430)

## moviecmp.py

[GT5/scripts/moviecmp.py](../../GT5/scripts/moviecmp.py), 43 lines

Are the pictures the game decoded the same as an independent decode of the same stream? moviecmp.py \<stream from DMUX\_DUMP\> \<dir from VDEC\_DUMP\> (FFmpeg demuxes and decodes the stream itself)

## moviefind.py

[GT5/scripts/moviefind.py](../../GT5/scripts/moviefind.py), 42 lines

Find a displayed frame in the movie stream by an independent decode: moviefind.py \<stream\> \<shot.png\> \<out.png\> \[x0 y0 x1 y1\]

The box is where the picture sits in the shot. Writes the shot and the best matching movie frame side by side.

## moviefull.ps1

[GT5/scripts/moviefull.ps1](../../GT5/scripts/moviefull.ps1), 10 lines

Whole movie with no input, muted and behind other windows: moviefull.ps1 -Tag mf -Seconds 460

## moviemem.ps1

[GT5/scripts/moviemem.ps1](../../GT5/scripts/moviemem.ps1), 19 lines

Muted movie run, then read guest memory from outside at set times: moviemem.ps1 -Tag mm -At 90,120 -Seconds 130 -Args2 @("x=\*628C06C0","dump x,32")

## moviesnap.ps1

[GT5/scripts/moviesnap.ps1](../../GT5/scripts/moviesnap.ps1), 17 lines

Muted run with movies on, snapshots of every guest thread's stack and guest memory: moviesnap.ps1 -Tag ms -At 45 -Seconds 80 -Trace "cellDmux,cellVdec" -Mem @("dump 628C0000,64")

## native_by_name.py

[GT5/scripts/native\_by\_name.py](../../GT5/scripts/native_by_name.py), 63 lines

Which native is registered under a script name? native\_by\_name.py WaitAdvertiseEnd ...

Finds the string, the TOC slots pointing at it, the lifted code loading them, and every OPD loaded nearby, since registration passes the name and the OPD together.

- [`u32(va)`](../../GT5/scripts/native_by_name.py#L19)

## native_name.py

[GT5/scripts/native\_name.py](../../GT5/scripts/native_name.py), 72 lines

What script-visible name is a native function registered under? native\_name.py 00747C28 ...

Finds the OPD for the code address, the TOC slots holding that OPD, and the lifted code that loads those slots, then prints the strings loaded just before each one.

- [`u32(va)`](../../GT5/scripts/native_name.py#L19)
- [`cstr(va)`](../../GT5/scripts/native_name.py#L26)
- [`lines(path)`](../../GT5/scripts/native_name.py#L42)

## ntwaits.py

[GT5/scripts/ntwaits.py](../../GT5/scripts/ntwaits.py), 81 lines

Which ntdll calls a prof.ps1 capture sits in, per thread: ntwaits.py \<prof.txt\> \[--threads N\] \[--log err\]

Names come from ntdll's export table, so internal functions show as the nearest export before them.

- [`exports(path)`](../../GT5/scripts/ntwaits.py#L11)
- [`arg(name, default)`](../../GT5/scripts/ntwaits.py#L43)
- [`name(rva)`](../../GT5/scripts/ntwaits.py#L51)

## opdrefs.py

[GT5/scripts/opdrefs.py](../../GT5/scripts/opdrefs.py), 26 lines

Where a function's address is stored: opdrefs.py \<hex addr\>... lists OPDs naming it and the vtable slots naming each OPD.

- [`find_all(b)`](../../GT5/scripts/opdrefs.py#L12)

## open_roof.py

[GT5/scripts/open\_roof.py](../../GT5/scripts/open_roof.py), 1281 lines

Open roofs: lets a convertible drive with its roof down.

open\_roof.py make \<mod folder\> \[--code 00110019\] \[--files mods\_dump\] makes the open cars, all or one open\_roof.py list the cars it knows

- [`pieces_of(m, part)`](../../GT5/scripts/open_roof.py#L44): The heads of a part's pieces; None for a part that isn't packed.
- [`bits_of(data, width, count)`](../../GT5/scripts/open_roof.py#L53)
- [`read_list(d, at, tris)`](../../GT5/scripts/open_roof.py#L58): A packed list of triangles.
- [`write_list(tris, points)`](../../GT5/scripts/open_roof.py#L78): The same, the other way round: neighbours follow each other wherever that is possible.
- [`scale_of(m)`](../../GT5/scripts/open_roof.py#L138): What turns the packed positions into metres: the same three numbers and starts in the whole file.
- [`layout(m, part)`](../../GT5/scripts/open_roof.py#L151): What a corner of this part holds: \[(name, place in a corner, how many numbers, their kind)\], and the bytes of a corner.
- [`Piece.__init__(self, m, part, at=None)`](../../GT5/scripts/open_roof.py#L164)
- [`Piece.rest(self)`](../../GT5/scripts/open_roof.py#L212): The corners without the position (packed), or whole.
- [`Piece.find(self, name)`](../../GT5/scripts/open_roof.py#L216): (place of a value in a corner of rest(), how many numbers, their kind)
- [`read_part(m, part)`](../../GT5/scripts/open_roof.py#L229)
- [`read_script(m, model, far=False)`](../../GT5/scripts/open_roof.py#L241): \[('draw', part, group), ('choice', number, \[cases\]), ('other', order)\]. far: also a choice by how far away the car is, as number 'far'
- [`drawn(script, group=None, always=False)`](../../GT5/scripts/open_roof.py#L308)
- [`as_it_comes(script)`](../../GT5/scripts/open_roof.py#L319): What is drawn of a car without tuning parts: the first of every choice.
- [`groups(script)`](../../GT5/scripts/open_roof.py#L330)
- [`write_script(script, group, other)`](../../GT5/scripts/open_roof.py#L341): A script again, every part replaced by other\[part\] (a list; empty: not drawn).
- [`most_pieces(script, count)`](../../GT5/scripts/open_roof.py#L354): How many packed pieces one run of a script can draw: (solid, see-through).
- [`thin(piece, grid)`](../../GT5/scripts/open_roof.py#L372): Corners closer together than `grid` metres become one, where they face the same way and take their colour from the same place.
- [`samples(p, tri, step)`](../../GT5/scripts/open_roof.py#L418): Points on a triangle, no further apart than about `step`.
- [`Near.__init__(self, size)`](../../GT5/scripts/open_roof.py#L432)
- [`Near.add(self, pieces)`](../../GT5/scripts/open_roof.py#L436)
- [`Near.share(self, p, tri)`](../../GT5/scripts/open_roof.py#L447): How much of a triangle lies near: 0..1.
- [`Along.__init__(self, size, above, back=True)`](../../GT5/scripts/open_roof.py#L456)
- [`Along.add(self, pieces)`](../../GT5/scripts/open_roof.py#L460)
- [`Along.share(self, p, tri)`](../../GT5/scripts/open_roof.py#L471)
- [`cross(p, tri)`](../../GT5/scripts/open_roof.py#L480)
- [`facing(p, tri)`](../../GT5/scripts/open_roof.py#L486)
- [`area(p, tri)`](../../GT5/scripts/open_roof.py#L492)
- [`joined(key, lists)`](../../GT5/scripts/open_roof.py#L497): What hangs together, corner to corner: a function that names the panel of a corner.
- [`panels(parts, model)`](../../GT5/scripts/open_roof.py#L514): What the view from inside shows, `model`, out of the open car's parts {part: pieces}: {part: \[the corners of each piece\]}. What hangs together is a panel, and it is taken as a whole
- [`is_paint(m, part)`](../../GT5/scripts/open_roof.py#L556)
- [`Writer.__init__(self, m)`](../../GT5/scripts/open_roof.py#L566)
- [`Writer.put16(self, a, v)`](../../GT5/scripts/open_roof.py#L572)
- [`Writer.put32(self, a, v)`](../../GT5/scripts/open_roof.py#L575)
- [`Writer.add(self, data=b'', align=16, graphics=False)`](../../GT5/scripts/open_roof.py#L578)
- [`Writer.store(self, data, align=16)`](../../GT5/scripts/open_roof.py#L583): Bytes without addresses, all in one piece.
- [`Writer.longer(self, start, size, more)`](../../GT5/scripts/open_roof.py#L590): A list with records added: `more` holds (bytes, addresses in them). The last step: later changes to the old list are lost.
- [`Writer.point(self, a, to)`](../../GT5/scripts/open_roof.py#L603): An address of the old file goes somewhere else; also one that was empty.
- [`Writer.finish(self)`](../../GT5/scripts/open_roof.py#L608)
- [`half(data, w, h, form)`](../../GT5/scripts/open_roof.py#L637): A packed picture (DXT1 0x86, DXT5 0x88) at half its width and height; None if it has see-through points DXT1 has no room for.
- [`halve_pictures(w, most)`](../../GT5/scripts/open_roof.py#L665): The biggest pictures lose their finest level until the graphics part is small enough; one that has only one level is made again at half its size.
- [`head_of(m, at, points)`](../../GT5/scripts/open_roof.py#L729): The head of a piece with one list of triangles, for the corners of the piece at `at` (of its lists, one for each distance, the nearest). `points`: how many corners it has by now, some may have been left out.
- [`part_of(w, m, part, own, streams, first)`](../../GT5/scripts/open_roof.py#L766): A part that shows some triangles of another one: its corners, its material, a list of its own. -\> its number
- [`put_roof(w, m, cuts, off, fixed, kits, group)`](../../GT5/scripts/open_roof.py#L805): Some tuning parts are a hard top: with one of them the far body has its roof as before. -\> how many there are
- [`put_lid(w, m, cuts, off, fixed, high, roof, group)`](../../GT5/scripts/open_roof.py#L823): The far body's hole gets a dark lid: the roof's own triangles pressed flat, in the colour of the dark windows; and what still stands above it (the windscreen) gets a back.
- [`study(race, m)`](../../GT5/scripts/open_roof.py#L990)
- [`open_car(race, hq, car, grid, say=None)`](../../GT5/scripts/open_roof.py#L1063): One file for races out of the garage's open model.
- [`make(code, files, say=None)`](../../GT5/scripts/open_roof.py#L1218): The finished file of one car, as fine as it fits.
- [`main(argv)`](../../GT5/scripts/open_roof.py#L1243)

## own_folder.ps1

[GT5/scripts/own\_folder.ps1](../../GT5/scripts/own_folder.ps1), 85 lines

An install folder that was copied or moved by hand: what names the folder it came from names this one again. . GT5\\scripts\\own\_folder.ps1; $ok = Repair-OwnFolder \<the install folder\> setup.ps1, update.ps1 and move\_install.ps1 call it; the launcher does the same at its start (app\\Moved.cs, OwnFolder: change both). $true: Python's environment (venv) starts from a Python that is there. Nothing is said, and nothing is written where nothing is to be put right. venv\\pyvenv.cfg the Python the environment was made from (tools\\python went along) and its own folder GT5\\settings.bat a folder inside the old install .gt5\\toolchain-path.txt the compiler tools in tools\\toolchain

- [`Repair-OwnFolder([string]$base)`](../../GT5/scripts/own_folder.ps1#L9): An install folder that was copied or moved by hand: what names the folder it came from names this one again. . GT5\\scripts\\own\_folder.ps1
- [`Update-CfgLine([string]$text, [string]$key, [string]$value)`](../../GT5/scripts/own_folder.ps1#L39)
- [`Update-OldPath([string]$text, [string]$old, [string]$base)`](../../GT5/scripts/own_folder.ps1#L43): The old folder's name as a whole one, with \\ or /, in any letter case. A path that is there in the old folder but not in this one stays.
- [`Repair-OldPaths([string]$base, [string]$old)`](../../GT5/scripts/own_folder.ps1#L54)
- [`Set-OwnFile([string]$file, [string]$text)`](../../GT5/scripts/own_folder.ps1#L76): Whole or not at all: next to it first, then in its place.

## padsim.py

[GT5/scripts/padsim.py](../../GT5/scripts/padsim.py), 121 lines

Feed made-up DualSense reports through the real parser and check what the game receives.

Starts a muted test run behind other windows on test\_save, with PAD\_NO\_DUALSENSE so the real pad stays out of it, and holds each report for a while. PAD\_TRACE lines in logs/padsim.err show the payload cellPadGetData handed the game. Nothing is sent to a controller.

- [`report(kind, lx=128, ly=128, rx=128, ry=128, l2=0, r2=0, b0=8, b1=0)`](../../GT5/scripts/padsim.py#L23)
- [`put(rep)`](../../GT5/scripts/padsim.py#L57)
- [`lines()`](../../GT5/scripts/padsim.py#L64)
- [`main()`](../../GT5/scripts/padsim.py#L78)

## pamfscan.py

[GT5/scripts/pamfscan.py](../../GT5/scripts/pamfscan.py), 58 lines

Walk a dumped PAMF section stream (DMUX\_DUMP): pamfscan.py \<file\> \[--every n\]

Per n MB: video and audio PES bytes so far, the last PTS of each, and how far video leads audio.

## pc_check.py

[GT5/scripts/pc\_check.py](../../GT5/scripts/pc_check.py), 580 lines

Does every processor of this PC give the same answer?

The port is built on the player's PC: git fetches and unpacks the code, Python tools turn the game's code into C++, then a compiler turns that into gt5.exe. All of it assumes the processor calculates correctly. Some do not: a processor core that has become unstable gives a wrong answer now and then, which shows up as git saying a download is damaged ("inflate: data stream error", "bad object"), a tool stopping with an error that makes no sense, a compiler crash, or a game that misbehaves. Seen on Intel's 13th and 14th generation desktop processors.

- [`lcg(x)`](../../GT5/scripts/pc_check.py#L105)
- [`git_files(mb)`](../../GT5/scripts/pc_check.py#L116): mb megabytes of files like the ones a fetch brings (code and text with repeats, some binary), the same on every PC: the blobs' contents in order.
- [`find_git()`](../../GT5/scripts/pc_check.py#L164)
- [`setup_git(tmp, mb)`](../../GT5/scripts/pc_check.py#L171): A bare repository in tmp holding the generated files as one pack, stored whole (no compression, no deltas: the runs do all the compressing), and the list of their names for pack-objects. None when git isn't here.
- [`c_source(nfunc=60)`](../../GT5/scripts/pc_check.py#L202): A fixed C source with no headers (the compiler runs here without the Windows SDK's include paths).
- [`find_clang()`](../../GT5/scripts/pc_check.py#L243): The clang-cl the build uses: get-toolchain.ps1's (GT5\_TOOLCHAIN, .gt5\\toolchain-path.txt, toolchain next to the install), else a Visual Studio's. None when there is none yet.
- [`setup_compile(tmp)`](../../GT5/scripts/pc_check.py#L271)
- [`find_lift_job()`](../../GT5/scripts/pc_check.py#L289): One of the lift's SPU jobs with the function list the lift made for it, or None.
- [`setup_lift(tmp, synthetic, loops)`](../../GT5/scripts/pc_check.py#L311)
- [`cores(n)`](../../GT5/scripts/pc_check.py#L324): The logical processors 0..n-1 by physical core: \[\[0, 1\], \[2, 3\], ..., \[16\], \[17\], ...\]. One processor a core when the layout can't be read.
- [`free_memory_mb()`](../../GT5/scripts/pc_check.py#L370)
- [`processor_name()`](../../GT5/scripts/pc_check.py#L388)
- [`digest(folder)`](../../GT5/scripts/pc_check.py#L398)
- [`batches(core_list, together, shift)`](../../GT5/scripts/pc_check.py#L407): Groups of whole cores, up to `together` logical processors each (a core alone when it has more), starting `shift` cores along, so each round has different neighbours when not all run at once.
- [`main()`](../../GT5/scripts/pc_check.py#L424)

## peek.ps1

[GT5/scripts/peek.ps1](../../GT5/scripts/peek.ps1), 140 lines

Read a running gt5.exe from outside: the guest registers of a spinning host thread, and guest memory. peek.ps1 -Thread 38916 -Ea 0x60000000,64 (Thread: host thread id, from profsym.py; Ea: address,bytes pairs) Finds the ppu\_context by looking for the guest TOC in the memory a host register points at.

- [`BE32($b, $o)`](../../GT5/scripts/peek.ps1#L106)

## pgo_linux.sh

[GT5/scripts/pgo\_linux.sh](../../GT5/scripts/pgo_linux.sh), 119 lines

Profile-guided build of the Linux game (clang), optional: compile once with counters, play, compile again using the counts, so hot code is laid out together and branches go the way they usually go. Covers the lifted PPU and SPU code and the runtime alike. From AlexWooz's PR \#44 (Steam Deck, US 2.17, race paused on the starting grid: 107.4 ms a frame with the normal build, 92.5 ms with this one), with zarif98's llvm-profdata-N lookup (\#44).

- [`have()`](../../GT5/scripts/pgo_linux.sh#L22)
- [`stop()`](../../GT5/scripts/pgo_linux.sh#L23)
- [`need_profdata()`](../../GT5/scripts/pgo_linux.sh#L34)
- [`opt()`](../../GT5/scripts/pgo_linux.sh#L38)
- [`cfg()`](../../GT5/scripts/pgo_linux.sh#L39)
- [`put()`](../../GT5/scripts/pgo_linux.sh#L47)
- [`keep_release()`](../../GT5/scripts/pgo_linux.sh#L53)
- [`drop_record_lines()`](../../GT5/scripts/pgo_linux.sh#L62)
- [`no_blanks()`](../../GT5/scripts/pgo_linux.sh#L66)

## ppm2png.py

[GT5/scripts/ppm2png.py](../../GT5/scripts/ppm2png.py), 39 lines

Convert frame dumps to PNG and report how much of each is non-black: ppm2png.py \<dir\>

- [`read_ppm(path)`](../../GT5/scripts/ppm2png.py#L9)
- [`write_png(path, w, h, rgb)`](../../GT5/scripts/ppm2png.py#L23)

## ppu_cold.py

[GT5/scripts/ppu\_cold.py](../../GT5/scripts/ppu_cold.py), 81 lines

Headers that mark the lifted PPU functions no profile saw run as optnone (GT5\_PPU\_HOT\_LIST, opt-in).

python ppu\_cold.py \<hot list\>\[;\<hot list\>...\] \<generated dir\> \<out dir\>

- [`write_if_changed(path, text)`](../../GT5/scripts/ppu_cold.py#L24)
- [`main()`](../../GT5/scripts/ppu_cold.py#L37)

## ppu_hot_list.py

[GT5/scripts/ppu\_hot\_list.py](../../GT5/scripts/ppu_hot_list.py), 85 lines

Make ppu\_hot.txt: which functions of the game a race keeps busy, for ppu\_opt.py to place side by side.

ppu\_hot\_list.py \<profile.json\> \<generated folder of the same game version\> \[output\] \[--also \<pairs.json\> \<folder\>\]...

The profile is {"leaf": {"func\_XXXXXXXX": samples}, "pair": \[\[callee, caller, thread, samples\], ...\]}, as the sampling profiler's script writes it. Functions are told by their machine code (ppu\_opt.Busy), so the list holds nothing of the game and serves its other versions too. Three groups, by time per byte: the first half of all samples, up to four fifths, the rest.

--also: another version of the game that was compiled anew, so that its machine code differs: {"address here": "address there"} for the functions that are the same source. They get their own lines, with the same group.

- [`functions(gdir)`](../../GT5/scripts/ppu_hot_list.py#L24): (the reader of this folder's machine code, {function: where the next one starts})
- [`main()`](../../GT5/scripts/ppu_hot_list.py#L35)

## ppu_native_patch.py

[GT5/scripts/ppu\_native\_patch.py](../../GT5/scripts/ppu_native_patch.py), 415 lines

Switch native functions in for lifted PPU functions at build time (no re-lift).

ppu\_native\_patch.py \<lifted ppu\_recomp\_NNN.cpp\> \<patched copy\> \<ppu\_natives.txt\> ppu\_native\_patch.py --where \<ppu\_natives.txt\> \<generated folder\> (CMake: the files that get a copy) ppu\_native\_patch.py --pin \<generated folder\> \<ADDR8\>... (list lines for these functions) ppu\_native\_patch.py --elf \<EBOOT.elf\> \<ADDR8\>:\<N\>... (guest-code pins, see below) ppu\_native\_patch.py --near \<EBOOT.elf\> \<ADDR8\>:\<N\>... (the same for a copy that lies a little off)

GT5/src/native/ppu\_natives.txt lists the functions, one a line:

\<ADDR8\> leaf \<sha1\> \<ADDR8\> hook:\<name\> \<sha1\> \<ADDR8\> wrap:\<name\> \<sha1\> \<ADDR8\> hook:\<name\> elf:\<N\>:\<sha1\> \<ADDR8\> wrap:\<name\> elf:\<N\>:\<sha1\> \<ADDR8\> hook:\<name\> near:\<N\>:\<sha1\> \<ADDR8\> wrap:\<name\> near:\<N\>:\<sha1\>

In the log: `[ppu-native]`

- [`write_if_changed(dst, text)`](../../GT5/scripts/ppu_native_patch.py#L67): Write the copy only when its text changed, and whole: a new file beside it, then renamed over it. The copy unchanged keeps its time, so the build (restat) leaves its object alone
- [`elf_for(gdir)`](../../GT5/scripts/ppu_native_patch.py#L95): The executable a lift was made from: GT5/input/EBOOT.elf beside GT5/generated.
- [`elf_segments(path)`](../../GT5/scripts/ppu_native_patch.py#L100): The loaded parts of a 64-bit big-endian ELF: \[(address, bytes)\]; \[\] when there is no such file.
- [`elf_sha1(path, addr, n)`](../../GT5/scripts/ppu_native_patch.py#L120): SHA-1 of n instruction words from addr in the ELF, or None when they are not in it.
- [`near_places(path, addr, n, sha, reach=NEAR_BYTES)`](../../GT5/scripts/ppu_native_patch.py#L128): Where within `reach` bytes of addr the n words with this near: hash stand, in the ELF's code.
- [`near_sha1(path, addr, n)`](../../GT5/scripts/ppu_native_patch.py#L141): The near: hash of n words at addr, or None when they are not in the ELF.
- [`placed(lines, elf)`](../../GT5/scripts/ppu_native_patch.py#L150): The lines with every near: one at the address its words have in this executable. Left out
- [`unpinned(gen, ftext, addr, pin, elf)`](../../GT5/scripts/ppu_native_patch.py#L169): None when the function is the one the line was made for; else why not.
- [`by_address(lines)`](../../GT5/scripts/ppu_native_patch.py#L183): The lines grouped by address, in the order the addresses first appear: \[(addr, \[(kind, pin), ...\])\].
- [`load_gen(listing)`](../../GT5/scripts/ppu_native_patch.py#L194)
- [`read_list(listing)`](../../GT5/scripts/ppu_native_patch.py#L204)
- [`hook_text(text, src, listing)`](../../GT5/scripts/ppu_native_patch.py#L220): The text of a lifted file with its hooks and wraps in, for scripts/ppu\_opt.py (which has no use for leaves).
- [`patch(src, dst, listing)`](../../GT5/scripts/ppu_native_patch.py#L226)
- [`patch_text(text, src, listing, lines)`](../../GT5/scripts/ppu_native_patch.py#L236): (the patched text, the addresses done, those left out and why). src names the lift, for its executable.
- [`where(listing, gdir)`](../../GT5/scripts/ppu_native_patch.py#L315)
- [`elf_pins(elf, specs)`](../../GT5/scripts/ppu_native_patch.py#L360): `<ADDR8> elf:<N>:<sha1>` for each \<ADDR8\>:\<N\> (N: the function's instruction words, to its last blr).
- [`near_pins(elf, specs)`](../../GT5/scripts/ppu_native_patch.py#L369): `<ADDR8> near:<N>:<sha1>` for each \<ADDR8\>:\<N\>; refused when the words are not the only such ones near there.
- [`pin(gdir, addrs)`](../../GT5/scripts/ppu_native_patch.py#L379)
- [`main()`](../../GT5/scripts/ppu_native_patch.py#L397)

## ppu_opt.cpp

[GT5/scripts/ppu\_opt.cpp](../../GT5/scripts/ppu_opt.cpp), 1367 lines

Scripts/ppu\_opt.py as a program. The same text, byte for byte, in seconds instead of minutes.

ppu\_opt \<generated folder\> \<output folder\> \[--natives ppu\_natives.txt\] \[--hot ppu\_hot.txt\] \[--jobs N\] ppu\_opt --lines \<file\> (test: what the line reader says about every line of a file)

What the step does and why is said in ppu\_opt.py, which stays the reference: a change is made there first. This file follows it function by function, under the same names. cmake/ppu\_fast.cmake builds and runs this one only while the Python files it follows are the ones named here (SHA-1, carriage returns left out), and runs ppu\_opt.py itself when they are not, and when this program ends with anything but 0. So a change in the Python files alone is never wrong, only slow; scripts/ppu\_opt\_check.py says whether both agree and writes the new sums.

In the log: `[ppu-opt]`

- [`unknown(string why)`](../../GT5/scripts/ppu_opt.cpp#L53)
- [`digit(char c)`](../../GT5/scripts/ppu_opt.cpp#L56): ---------------------------------------------------------------- small text tools
- [`hexu(char c)`](../../GT5/scripts/ppu_opt.cpp#L57)
- [`hexa(char c)`](../../GT5/scripts/ppu_opt.cpp#L58)
- [`word(char c)`](../../GT5/scripts/ppu_opt.cpp#L59)
- [`space(char c)`](../../GT5/scripts/ppu_opt.cpp#L60)
- [`strip(sv s)`](../../GT5/scripts/ppu_opt.cpp#L61)
- [`has(sv s, sv x)`](../../GT5/scripts/ppu_opt.cpp#L66)
- [`ends(sv s, sv x)`](../../GT5/scripts/ppu_opt.cpp#L67)
- [`starts(sv s, sv x)`](../../GT5/scripts/ppu_opt.cpp#L68)
- [`Rd::lit(sv x)`](../../GT5/scripts/ppu_opt.cpp#L73)
- [`Rd::opt(sv x)`](../../GT5/scripts/ppu_opt.cpp#L74)
- [`Rd::run(F f, sv* out)`](../../GT5/scripts/ppu_opt.cpp#L75)
- [`Rd::dec(sv* o)`](../../GT5/scripts/ppu_opt.cpp#L76)
- [`Rd::hexU(sv* o)`](../../GT5/scripts/ppu_opt.cpp#L77)
- [`Rd::hex8(sv* o)`](../../GT5/scripts/ppu_opt.cpp#L78)
- [`Rd::end()`](../../GT5/scripts/ppu_opt.cpp#L79)
- [`hexval(sv x)`](../../GT5/scripts/ppu_opt.cpp#L81)
- [`decval(sv x)`](../../GT5/scripts/ppu_opt.cpp#L82)
- [`hexsigned(sv x)`](../../GT5/scripts/ppu_opt.cpp#L83): -?0x\[0-9A-F\]+
- [`num(string& o, long v)`](../../GT5/scripts/ppu_opt.cpp#L89)
- [`hex8(string& o, u32 v)`](../../GT5/scripts/ppu_opt.cpp#L90)
- [`B(int i)`](../../GT5/scripts/ppu_opt.cpp#L94)
- [`R(int a, int z)`](../../GT5/scripts/ppu_opt.cpp#L95)
- [`M::operator==(const M& o)`](../../GT5/scripts/ppu_opt.cpp#L104): a: read for sure; b: might be read (S bits up in the Python script)
- [`M::operator|=(const M& o)`](../../GT5/scripts/ppu_opt.cpp#L104): a: read for sure; b: might be read (S bits up in the Python script)
- [`might(u128 m)`](../../GT5/scripts/ppu_opt.cpp#L105)
- [`passed(const M& m)`](../../GT5/scripts/ppu_opt.cpp#L106)
- [`both(const M& m)`](../../GT5/scripts/ppu_opt.cpp#L107)
- [`mk(u128 a, u128 b)`](../../GT5/scripts/ppu_opt.cpp#L108)
- [`next_ref(sv l, size_t from, Ref& r)`](../../GT5/scripts/ppu_opt.cpp#L114): REG: (&?)ctx-\>(gpr\|fpr\|vr)\\\[(\\d+)\\\]\|ctx-\>(xer\|ctr\|cr)\\b
- [`free_ctx(sv l)`](../../GT5/scripts/ppu_opt.cpp#L137): FREE: \\bctx\\b(?!-\>)
- [`next_cruse(sv l, size_t from, size_t& at, size_t& end, int& n)`](../../GT5/scripts/ppu_opt.cpp#L147): CRUSE: \\(\\(ctx-\>cr \>\> (\\d+)\\) & 1\\)
- [`cmp_tail(sv l, size_t p, int& sh)`](../../GT5/scripts/ppu_opt.cpp#L155)
- [`cmp(sv l, Cmp& c)`](../../GT5/scripts/ppu_opt.cpp#L163): CMP
- [`sc(sv l, Sc& c)`](../../GT5/scripts/ppu_opt.cpp#L178): SC
- [`crmask(sv l0, u128& use, u128& d)`](../../GT5/scripts/ppu_opt.cpp#L190)
- [`xz(sv l)`](../../GT5/scripts/ppu_opt.cpp#L232): XZ: vxor v,x,x (zero; x is not read). The register's digits, or empty.
- [`star_ptr(sv p, sv names)`](../../GT5/scripts/ppu_opt.cpp#L242): `\* ?[...] ?= ?\(uint(?:32|64)_t\*\)$` with one of these names
- [`vmx_word(sv p)`](../../GT5/scripts/ppu_opt.cpp#L251): `vmx_\w+$`
- [`vd(sv p)`](../../GT5/scripts/ppu_opt.cpp#L255): VD
- [`vs(sv p)`](../../GT5/scripts/ppu_opt.cpp#L264)
- [`vx(sv p)`](../../GT5/scripts/ppu_opt.cpp#L265): `vmx_\w+\([^()]*, $`
- [`vw(sv p)`](../../GT5/scripts/ppu_opt.cpp#L269)
- [`wr(sv r)`](../../GT5/scripts/ppu_opt.cpp#L270): WR: 0 none, 1 '=', 2 the others
- [`eff(sv l)`](../../GT5/scripts/ppu_opt.cpp#L278)
- [`tramp(Rd& r, sv* fn)`](../../GT5/scripts/ppu_opt.cpp#L336)
- [`swparse(sv l, std::vector<Case>& out)`](../../GT5/scripts/ppu_opt.cpp#L337): SWT, SWC
- [`hle(sv l)`](../../GT5/scripts/ppu_opt.cpp#L355): HLE
- [`label(sv l, sv* n)`](../../GT5/scripts/ppu_opt.cpp#L363)
- [`call(sv l, u32* fn, bool* ind)`](../../GT5/scripts/ppu_opt.cpp#L364): CALL, ICALL
- [`ifgo(sv l, sv* cond, sv* lab)`](../../GT5/scripts/ppu_opt.cpp#L370): IFGO
- [`iftail(sv l, sv* cond, u32* fn)`](../../GT5/scripts/ppu_opt.cpp#L376): IFTAIL
- [`ifret(sv l, sv* cond)`](../../GT5/scripts/ppu_opt.cpp#L384)
- [`parse(Fn& f, sv body, bool opaque)`](../../GT5/scripts/ppu_opt.cpp#L386)
- [`Store::keep(string x)`](../../GT5/scripts/ppu_opt.cpp#L439)
- [`crpass(Fn& f, Store& st)`](../../GT5/scripts/ppu_opt.cpp#L442): ---------------------------------------------------------------- CR: compares become locals
- [`stops(Kind k)`](../../GT5/scripts/ppu_opt.cpp#L494): ---------------------------------------------------------------- effects of blocks
- [`r1(sv l, int64_t* v)`](../../GT5/scripts/ppu_opt.cpp#L496): R1.match or R1P.search
- [`two_nums(sv l, sv a, sv b, sv c, sv* x, sv* y)`](../../GT5/scripts/ppu_opt.cpp#L503)
- [`summary(const Fn& f)`](../../GT5/scripts/ppu_opt.cpp#L504)
- [`Game::find(u32 a)`](../../GT5/scripts/ppu_opt.cpp#L536)
- [`live(const Game& G, const Sum& f, u128 exitset, std::vector<M>& lin)`](../../GT5/scripts/ppu_opt.cpp#L539): Registers read later, at the top of each block (both kinds): live\_ in the Python script.
- [`Queue::Queue(int n)`](../../GT5/scripts/ppu_opt.cpp#L566)
- [`Queue::add(int i)`](../../GT5/scripts/ppu_opt.cpp#L567)
- [`Queue::take()`](../../GT5/scripts/ppu_opt.cpp#L568)
- [`analyse(Game& G)`](../../GT5/scripts/ppu_opt.cpp#L570)
- [`low(u128 m)`](../../GT5/scripts/ppu_opt.cpp#L666): ---------------------------------------------------------------- the new text
- [`bits(u128 m, F f)`](../../GT5/scripts/ppu_opt.cpp#L667)
- [`nm(string& o, int b)`](../../GT5/scripts/ppu_opt.cpp#L668)
- [`cx(string& o, int b)`](../../GT5/scripts/ppu_opt.cpp#L671)
- [`ren(string& o, sv l)`](../../GT5/scripts/ppu_opt.cpp#L674)
- [`flush(string& o, u128 m)`](../../GT5/scripts/ppu_opt.cpp#L684)
- [`fetch(string& o, u128 m)`](../../GT5/scripts/ppu_opt.cpp#L685)
- [`emit(const Fn& f, const Sum& sm, const Game& G, int self, F out)`](../../GT5/scripts/ppu_opt.cpp#L688)
- [`wordstart(sv s, size_t p)`](../../GT5/scripts/ppu_opt.cpp#L808): ---------------------------------------------------------------- PLAIN: what changes in every line of text
- [`replace_all(string& s, sv a, sv b)`](../../GT5/scripts/ppu_opt.cpp#L809)
- [`larx(string& s, sv rd, sv to)`](../../GT5/scripts/ppu_opt.cpp#L811): `(\S+) = vm_readNN\(ea\); ctx->reserve_addr = \(uint32_t\)ea; ctx->reserve_value = \1;`
- [`vs_loop(string& s, sv tail, sv fn)`](../../GT5/scripts/ppu_opt.cpp#L821): stvlx, stvrx
- [`scan(sv l)`](../../GT5/scripts/ppu_opt.cpp#L830): which of the forms below a line can hold
- [`void_func(sv l, size_t* paren)`](../../GT5/scripts/ppu_opt.cpp#L848): ^(?:static \|extern )?(?:"C" )?void \\w\*func\_\[0-9A-F\]{8}\\w\* then `(`
- [`plain(string& s, int f)`](../../GT5/scripts/ppu_opt.cpp#L854)
- [`hex(const u8* p, int n)`](../../GT5/scripts/ppu_opt.cpp#L930): ---------------------------------------------------------------- SHA-1 (RFC 3174), BLAKE2b (RFC 7693)
- [`sha1(const void* data, size_t n)`](../../GT5/scripts/ppu_opt.cpp#L931)
- [`blake2b6(const void* data, size_t n)`](../../GT5/scripts/ppu_opt.cpp#L951): digest\_size=6
- [`open(const fs::path& p, bool w)`](../../GT5/scripts/ppu_opt.cpp#L973): ---------------------------------------------------------------- files
- [`load(const fs::path& p, string& s)`](../../GT5/scripts/ppu_opt.cpp#L980)
- [`must(const fs::path& p)`](../../GT5/scripts/ppu_opt.cpp#L985)
- [`lf(string& s)`](../../GT5/scripts/ppu_opt.cpp#L986)
- [`put(const fs::path& p, const string& s)`](../../GT5/scripts/ppu_opt.cpp#L988): Written only when changed, whole: the build leaves the object of an unchanged file alone.
- [`be(const char* p, int n)`](../../GT5/scripts/ppu_opt.cpp#L997)
- [`segments(const string& d, bool code)`](../../GT5/scripts/ppu_opt.cpp#L998): elf\_segments, and the ones Busy looks at
- [`read_list(const fs::path& p)`](../../GT5/scripts/ppu_opt.cpp#L1013)
- [`Elf::Elf(const fs::path& p)`](../../GT5/scripts/ppu_opt.cpp#L1037)
- [`Elf::sha(u32 a, int n)`](../../GT5/scripts/ppu_opt.cpp#L1038)
- [`Elf::loose(sv w, size_t at, int n)`](../../GT5/scripts/ppu_opt.cpp#L1039): how far a b or bl goes is left out
- [`Elf::near(u32 a, int n)`](../../GT5/scripts/ppu_opt.cpp#L1043)
- [`Elf::places(u32 a, int n, const string& sha)`](../../GT5/scripts/ppu_opt.cpp#L1044)
- [`placed(const std::vector<Hook>& l, const Elf& e)`](../../GT5/scripts/ppu_opt.cpp#L1051)
- [`by_address(const std::vector<Hook>& l)`](../../GT5/scripts/ppu_opt.cpp#L1059)
- [`hook_text(string& s, const std::vector<Group>& groups, const Elf& elf)`](../../GT5/scripts/ppu_opt.cpp#L1064): where every `void func_X(ppu_context* ctx) {` line is
- [`no_so(string& s)`](../../GT5/scripts/ppu_opt.cpp#L1100): The text without XER's overflow summary (no\_so); a line that does more with XER than the carry: the Python script's case
- [`jumps_in(sv s)`](../../GT5/scripts/ppu_opt.cpp#L1124)
- [`read_file(File& f, const std::vector<Group>& groups, const Elf& elf, const std::set<u32>& jumps)`](../../GT5/scripts/ppu_opt.cpp#L1125)
- [`lines(string& o, sv t, string& buf)`](../../GT5/scripts/ppu_opt.cpp#L1145): Every line of `t` through PLAIN, onto o; whether one calls setjmp or its kin.
- [`write_file(File& f, const Game& G, const std::vector<int>& index, const fs::path& out, ...)`](../../GT5/scripts/ppu_opt.cpp#L1155)
- [`busy_find(const fs::path& hot, const string& elf, const std::vector<u32>& at, size_t& listed)`](../../GT5/scripts/ppu_opt.cpp#L1234): The functions a race keeps busy: class Busy.
- [`jump_routines(const fs::path& gdir)`](../../GT5/scripts/ppu_opt.cpp#L1260)
- [`header(const fs::path& gdir, const fs::path& out, const std::set<u32>& jumps, bool vscr)`](../../GT5/scripts/ppu_opt.cpp#L1268)
- [`parallel(int n, int jobs, F f)`](../../GT5/scripts/ppu_opt.cpp#L1287)
- [`rewrite(const fs::path& gdir, const fs::path& out, const fs::path& natives, const fs::path& hot, ...)`](../../GT5/scripts/ppu_opt.cpp#L1295)
- [`test_lines(const fs::path& p)`](../../GT5/scripts/ppu_opt.cpp#L1329): scripts/tests/test\_ppu\_opt.py compares these with the Python script's
- [`wmain(int argc, wchar_t** argv)`](../../GT5/scripts/ppu_opt.cpp#L1343)

## ppu_opt.py

[GT5/scripts/ppu\_opt.py](../../GT5/scripts/ppu_opt.py), 1049 lines

Rewrite the lifted game code so the compiler can keep the game's registers in the PC's own (GT5\_PPU\_FAST).

ppu\_opt.py \<generated folder\> \<output folder\> \[--natives ppu\_natives.txt\] \[--jobs N\] \[--check-mfcr\]

The lifter turns each PowerPC function into a C++ function whose every register is a field of ppu\_context, and every call goes out with all of them in memory. This step reads that text as it stands (no re-lift, and the pins of src/native/ppu\_natives.txt stay valid) and writes a copy in which

In the log: `[ppu-opt]`

- [`might(m)`](../../GT5/scripts/ppu_opt.py#L62)
- [`passed(m)`](../../GT5/scripts/ppu_opt.py#L63)
- [`both(m)`](../../GT5/scripts/ppu_opt.py#L64)
- [`rules(so)`](../../GT5/scripts/ppu_opt.py#L65): The masks of a call. so: XER's overflow summary is kept (see no\_so), so XER goes in and out of every function; else XER is only the carry, which no call hands over.
- [`no_so(s)`](../../GT5/scripts/ppu_opt.py#L83): The text without SO, or None when some line does more with XER than the carry.
- [`bit(m)`](../../GT5/scripts/ppu_opt.py#L108)
- [`crmask(l)`](../../GT5/scripts/ppu_opt.py#L112): (use, full def) of CR fields of a line that names ctx-\>cr.
- [`eff(l)`](../../GT5/scripts/ppu_opt.py#L147): (use, def, maywrite): registers a plain line reads, surely writes, may write.
- [`swparse(l)`](../../GT5/scripts/ppu_opt.py#L198)
- [`parse(a, lines, opaque=False)`](../../GT5/scripts/ppu_opt.py#L207)
- [`crpass(f)`](../../GT5/scripts/ppu_opt.py#L272): Branches on a field every reaching compare of which is of one kind test that compare's operands. Dead CR writes are dropped later, in emit(). Returns the locals to declare.
- [`blockeff(f)`](../../GT5/scripts/ppu_opt.py#L332): per block: (use, def, wr) of its lines (terminator's condition included)
- [`events(f, csok)`](../../GT5/scripts/ppu_opt.py#L346): per block, in order: (registers that may change, known restores of the entry value, change of r1 or None)
- [`summary(f)`](../../GT5/scripts/ppu_opt.py#L371)
- [`live_(B, e, p, ref, exitset, mod)`](../../GT5/scripts/ppu_opt.py#L381): Registers read later, at the top of each block (both kinds). B: (kind, argument, successors) per block. A jump into another function needs what that one reads and what this one's caller reads.
- [`analyse(F, log=print)`](../../GT5/scripts/ppu_opt.py#L408): F: {addr: Sum}. Fills ref, mod, retl (see the head of the file).
- [`names(m)`](../../GT5/scripts/ppu_opt.py#L538)
- [`nm(b)`](../../GT5/scripts/ppu_opt.py#L545)
- [`cx(b)`](../../GT5/scripts/ppu_opt.py#L546)
- [`ty(b)`](../../GT5/scripts/ppu_opt.py#L547)
- [`bits(m)`](../../GT5/scripts/ppu_opt.py#L548)
- [`ren(l)`](../../GT5/scripts/ppu_opt.py#L553)
- [`flush(m)`](../../GT5/scripts/ppu_opt.py#L560)
- [`fetch(m)`](../../GT5/scripts/ppu_opt.py#L561)
- [`emit(f, Z, crdec, tail=True)`](../../GT5/scripts/ppu_opt.py#L562): New body lines of f.
- [`script(name)`](../../GT5/scripts/ppu_opt.py#L709)
- [`Busy.__init__(self, gdir)`](../../GT5/scripts/ppu_opt.py#L722)
- [`Busy.code(self, a, end)`](../../GT5/scripts/ppu_opt.py#L742)
- [`Busy.key(w)`](../../GT5/scripts/ppu_opt.py#L749)
- [`Busy.find(self, starts)`](../../GT5/scripts/ppu_opt.py#L764): {address: group} of these functions (sorted starts; the last one's end is not known: left out). Code that the game has many copies of (a few words, mostly) says nothing about which one is busy: left out too.
- [`jump_routines(gdir)`](../../GT5/scripts/ppu_opt.py#L777): The game's own setjmp and longjmp: what version\_addrs.py found, else Europe 01.00's (as setjmp\_patch.py).
- [`read_file(path, natives, jumps, so)`](../../GT5/scripts/ppu_opt.py#L790): (text with its hooks in, {key: Fn}, the hooked addresses). A hooked function's own text has key address \| 1.
- [`no_poll(m)`](../../GT5/scripts/ppu_opt.py#L821)
- [`write_file(path, s, fs, Z, strict, jumps, busy)`](../../GT5/scripts/ppu_opt.py#L858)
- [`put(path, s)`](../../GT5/scripts/ppu_opt.py#L886): Written only when changed, whole: the build leaves the object of an unchanged file alone.
- [`worker(conn, files, out, natives, jumps, strict, so)`](../../GT5/scripts/ppu_opt.py#L900)
- [`got(conn)`](../../GT5/scripts/ppu_opt.py#L931)
- [`header(gdir, out, jumps, vscr)`](../../GT5/scripts/ppu_opt.py#L938)
- [`as_lifted(gdir, out, natives)`](../../GT5/scripts/ppu_opt.py#L954): The game code as the lifter wrote it, hooks in: what is built when this step meets something it does not know.
- [`main()`](../../GT5/scripts/ppu_opt.py#L964)
- [`rewrite(gdir, out, natives, jobs, strict, so=False)`](../../GT5/scripts/ppu_opt.py#L994)

## ppu_opt_check.py

[GT5/scripts/ppu\_opt\_check.py](../../GT5/scripts/ppu_opt_check.py), 153 lines

Is scripts/ppu\_opt.cpp still the same as the Python files it follows? (for developers)

python ppu\_opt\_check.py says whether the sums in its head are those of the files python ppu\_opt\_check.py --write writes them (after the comparison below, not before) python ppu\_opt\_check.py --compare \<program\> \<generated folder\> \[--natives ppu\_natives.txt\] \[--reference \<folder\>\] runs both on a lifted game and compares every file they write; --reference: a folder ppu\_opt.py wrote already python ppu\_opt\_check.py --lines \<program\> \<generated folder\> \[--change N\] what both read out of every different line of a lifted game (and of N altered ones for each), side by side

- [`sums()`](../../GT5/scripts/ppu_opt_check.py#L28)
- [`compare(tool, gen, natives, ref)`](../../GT5/scripts/ppu_opt_check.py#L32)
- [`line_py(P, l)`](../../GT5/scripts/ppu_opt_check.py#L47): What test\_lines in ppu\_opt.cpp prints for a line.
- [`lines(tool, gen, change)`](../../GT5/scripts/ppu_opt_check.py#L66)
- [`main()`](../../GT5/scripts/ppu_opt_check.py#L127)

## probe_chunk.ps1

[GT5/scripts/probe\_chunk.ps1](../../GT5/scripts/probe_chunk.ps1), 23 lines

Compile the largest lifted chunk alone and report its time and peak memory, to size -j.

## prof.ps1

[GT5/scripts/prof.ps1](../../GT5/scripts/prof.ps1), 75 lines

Sampling profiler for a running gt5.exe: prof.ps1 -At 130 -Seconds 10 -Out logs\\prof\_a.txt Suspends each thread briefly, records where it is, and writes "tid module rva count" lines for profsym.py to name. -At is seconds since the process started.

## proflines.py

[GT5/scripts/proflines.py](../../GT5/scripts/proflines.py), 41 lines

Hot source lines of one thread in a prof.ps1 capture: proflines.py \<prof.txt\> \<host tid\> \[--top N\] \[--context K\]

- [`arg(n, d)`](../../GT5/scripts/proflines.py#L15)

## profsym.py

[GT5/scripts/profsym.py](../../GT5/scripts/profsym.py), 82 lines

Name a prof.ps1 capture: profsym.py \<prof.txt\> \[--threads N\] \[--top M\] \[--log \<run .err\>\]

Prints the busiest functions overall, then the top functions for each busy thread, with the guest thread id where the run's log gives one.

- [`arg(name, default)`](../../GT5/scripts/profsym.py#L19)
- [`label(mod, rva)`](../../GT5/scripts/profsym.py#L53)

## psp_cars.py

[GT5/scripts/psp\_cars.py](../../GT5/scripts/psp_cars.py), 214 lines

The cars brought over from a PSP (the game's garage for Arcade Mode), and into GT Mode with them.

psp\_cars.py list the cars in it, and which were moved already psp\_cars.py move --cars 1041:3,872:0 a Special Car Coupon in Gifts for each of them, in the car's own colour psp\_cars.py move --all ... for every car not moved yet, as many as Gifts and the garage have room for psp\_cars.py arcade --all --max 200 tick the cars for Arcade Mode, up to that many Options: --gt5 DIR, --title-id, --json, --force (gt5.exe running).

- [`psp_rows(d)`](../../GT5/scripts/psp_cars.py#L41)
- [`moved(d)`](../../GT5/scripts/psp_cars.py#L50)
- [`room(d, raw, spans)`](../../GT5/scripts/psp_cars.py#L54): How many cars Gifts and the garage can still take: a car's coupon that is still in Gifts needs a place in both.
- [`labels(gt5)`](../../GT5/scripts/psp_cars.py#L63)
- [`cars_of(text)`](../../GT5/scripts/psp_cars.py#L67): '1041:3,872:0' -\> \[(1041, 3), (872, 0)\]
- [`cmd_list(a)`](../../GT5/scripts/psp_cars.py#L79)
- [`cmd_move(a)`](../../GT5/scripts/psp_cars.py#L99)
- [`cmd_arcade(a)`](../../GT5/scripts/psp_cars.py#L148)
- [`main()`](../../GT5/scripts/psp_cars.py#L184)

## race_maker.py

[GT5/scripts/race\_maker.py](../../GT5/scripts/race_maker.py), 1297 lines

Races of your own for GT5's A-Spec career, made from a small race description.

Run it with the install's own Python, from the GT5 folder, with the game closed:

..\\venv\\Scripts\\python.exe scripts\\race\_maker.py tracks ..\\venv\\Scripts\\python.exe scripts\\race\_maker.py places ..\\venv\\Scripts\\python.exe scripts\\race\_maker.py check my-race.gt5race ..\\venv\\Scripts\\python.exe scripts\\race\_maker.py install my-race.gt5race --place 106 ..\\venv\\Scripts\\python.exe scripts\\race\_maker.py code my-race.gt5race ..\\venv\\Scripts\\python.exe scripts\\race\_maker.py open GT5R-... --out friend.gt5race

- [`Fail.__init__(self, text, why='race')`](../../GT5/scripts/race_maker.py#L207)
- [`_int(v, name, lo, hi)`](../../GT5/scripts/race_maker.py#L213): ------------------------------------------------------------------ the race description
- [`_bool(v, name)`](../../GT5/scripts/race_maker.py#L226)
- [`_text(v, name, most)`](../../GT5/scripts/race_maker.py#L232)
- [`_labels(v, name, most)`](../../GT5/scripts/race_maker.py#L245)
- [`_part(obj, key)`](../../GT5/scripts/race_maker.py#L261)
- [`normalize(obj)`](../../GT5/scripts/race_maker.py#L273): A race description (dict) checked and with every field filled in. Fail says what is wrong.
- [`compact(desc)`](../../GT5/scripts/race_maker.py#L362): The description without the fields that have their default (what the share code carries).
- [`load_text(text)`](../../GT5/scripts/race_maker.py#L376): A race from the text of a .gt5race file or a share code.
- [`load_arg(arg)`](../../GT5/scripts/race_maker.py#L388): A race from a file name or a share code given on the command line.
- [`race_json(desc)`](../../GT5/scripts/race_maker.py#L400)
- [`b32(data)`](../../GT5/scripts/race_maker.py#L419)
- [`unb32(text)`](../../GT5/scripts/race_maker.py#L432)
- [`encode(desc)`](../../GT5/scripts/race_maker.py#L447)
- [`decode(code)`](../../GT5/scripts/race_maker.py#L454)
- [`prize_table(prize)`](../../GT5/scripts/race_maker.py#L480): 16 amounts, 1st place first: the ones given, the rest from the first along PRIZE\_CURVE (rounded to 10 credits); never more for a place than for the place before it.
- [`exp_table(race)`](../../GT5/scripts/race_maker.py#L492)
- [`weather_values(w)`](../../GT5/scripts/race_maker.py#L497): (no\_precipitation, prec\_rain\_only, random, no\_schedule, value0..3) as the game's own events have them: dry as every dry race; changing as the career's wet races (suzuka\_wet in r404, r610)
- [`player_pos(grid, count)`](../../GT5/scripts/race_maker.py#L508)
- [`event_lines(desc, race, mode, version)`](../../GT5/scripts/race_maker.py#L512): The \<event\> of one race. mode "career" (an A-Spec place) or "mygame" (Master Mod's My Game list).
- [`event_file(desc, races, mode='career', championship=False, version='01.00')`](../../GT5/scripts/race_maker.py#L588): The bytes of one event file: the given races of the description, in the layout of the game's own files.
- [`gt5_dir(a)`](../../GT5/scripts/race_maker.py#L600): ------------------------------------------------------------------ this install: tracks, cars, places, version
- [`game_info(gt5)`](../../GT5/scripts/race_maker.py#L609): (title id, version "01.00" / "02.11" ..., the Master Mod's name or "", the save's USRDIR or None). Another mod of PDIPFS files (a Sound mod, a zip of one's own) gives "": My Game is the Master Mod's.
- [`track_label(map_, name)`](../../GT5/scripts/race_maker.py#L622): The label an event file names a course by: the map when it is a version of the course (suzuka\_wet, sarthe2009\_daynight), else the course's name (sarthe2009 for the map sarthe).
- [`track_name(label)`](../../GT5/scripts/race_maker.py#L628)
- [`tracks_from_rows(rows)`](../../GT5/scripts/race_maker.py#L642): Track list from t\_course\_data rows (dicts).
- [`course_rows(gt5, title=None)`](../../GT5/scripts/race_maker.py#L671): The rows of t\_course\_data in the save's db\\system.db (dicts), or \[\] when it can't be read.
- [`tracks(gt5, title=None)`](../../GT5/scripts/race_maker.py#L692): (tracks, where from): the save's own course table, else the built-in 1.00 list.
- [`cars(gt5)`](../../GT5/scripts/race_maker.py#L702): (cars, where from): \[{"label", "power", "weight", "drive"}\] from mods\\car\_specs.txt, else labels only.
- [`car_facts(gt5)`](../../GT5/scripts/race_maker.py#L733): {label: {FACTS}} from mods\\car\_facts.txt, which the game writes from the player's own disc (gt5\_carstats.cpp: write\_facts): every car by its name, its maker and its figures. {} when it isn't there.
- [`car_names(gt5, title=None)`](../../GT5/scripts/race_maker.py#L752): {label: (the game's own name, its maker)} from mods\\car\_facts.txt; without it from db\\system.db (236 cars on 1.00), tied to the labels by mods\\car\_codes.txt. {} when none of them is there
- [`cars_by_rule(car_list, max_power=0, drive='', min_power=0, max_weight=0, limit=MAX_CARS)`](../../GT5/scripts/race_maker.py#L779): Opponents that fit: the strongest first under the power limit (the cars nearest the limit make a race).
- [`dump_places(gt5)`](../../GT5/scripts/race_maker.py#L788): The places from GT5\\mods\_dump (the game's own gamelist.xml, when the player dumped it), else None.
- [`places(gt5)`](../../GT5/scripts/race_maker.py#L816): (places, where from). A place: {"place", "file", "level", "races", "championship", "size", "tracks"}.
- [`save_rows(gt5, title)`](../../GT5/scripts/race_maker.py#L825): {place: number of result rows} from the save's t\_aspec\_race, or None when the save can't be read.
- [`problems(desc, track_list=None, car_list=None, version='01.00')`](../../GT5/scripts/race_maker.py#L841): (problems that stop it, notes) for this install's tracks and cars.
- [`slug(name)`](../../GT5/scripts/race_maker.py#L880): ------------------------------------------------------------------ files
- [`write_file(path, data)`](../../GT5/scripts/race_maker.py#L888)
- [`game_running()`](../../GT5/scripts/race_maker.py#L904)
- [`mod_files(mod_dir)`](../../GT5/scripts/race_maker.py#L912)
- [`race_mods(gt5)`](../../GT5/scripts/race_maker.py#L922): {folder: mod.json} of the mods made by this tool (they carry "custom\_race").
- [`install(gt5, desc, place_no, title=None, replace=False, force=False, pack=None)`](../../GT5/scripts/race_maker.py#L943): Write GT5\\mods\\race-\<name\>: mod.json and files\\textdata\\gt5\\aspec\_race\\r\<file\>.xml. -\> result dict.
- [`mygame_dir(usr)`](../../GT5/scripts/race_maker.py#L1021): ---- Master Mod My Game (2.11)
- [`mygame_record(usr)`](../../GT5/scripts/race_maker.py#L1025)
- [`mygame_install(gt5, desc, force=False, pack=None)`](../../GT5/scripts/race_maker.py#L1033)
- [`mygame_remove(usr, who)`](../../GT5/scripts/race_maker.py#L1069)
- [`cmd_tracks(a)`](../../GT5/scripts/race_maker.py#L1106): ------------------------------------------------------------------ commands
- [`cmd_cars(a)`](../../GT5/scripts/race_maker.py#L1116)
- [`cmd_places(a)`](../../GT5/scripts/race_maker.py#L1127)
- [`cmd_check(a)`](../../GT5/scripts/race_maker.py#L1148)
- [`cmd_code(a)`](../../GT5/scripts/race_maker.py#L1164)
- [`cmd_open(a)`](../../GT5/scripts/race_maker.py#L1170)
- [`cmd_xml(a)`](../../GT5/scripts/race_maker.py#L1179)
- [`cmd_install(a)`](../../GT5/scripts/race_maker.py#L1194)
- [`cmd_mygame(a)`](../../GT5/scripts/race_maker.py#L1202)
- [`cmd_list(a)`](../../GT5/scripts/race_maker.py#L1208)
- [`cmd_remove(a)`](../../GT5/scripts/race_maker.py#L1229)
- [`main(argv=None)`](../../GT5/scripts/race_maker.py#L1255)

## racefps.py

[GT5/scripts/racefps.py](../../GT5/scripts/racefps.py), 36 lines

Frame rate against draw load in a run's race: racefps.py \<err log\> ... \[--last n\]

Takes the last n windows of each log (default 30, about 150 s), so a menu before the race doesn't count. Prints the median frame rate per band of draws per flip, and overall.

- [`rows(path)`](../../GT5/scripts/racefps.py#L16)

## raceprof.ps1

[GT5/scripts/raceprof.ps1](../../GT5/scripts/raceprof.ps1), 28 lines

A race test with a CPU profile of its middle: raceprof.ps1 -Tag x \[-Env @{...}\] \[-ProfSeconds 25\] Starts racerun.ps1 hidden (muted, behind windows), waits until screendrive says "accelerate", lets the race settle, samples every thread with prof.ps1 into logs\\prof\_\<Tag\>.txt, then waits for the run to end.

## racerun.ps1

[GT5/scripts/racerun.ps1](../../GT5/scripts/racerun.ps1), 40 lines

One full test: run gt5.exe, follow its screen to a race with screendrive.py, sample it with prof.ps1. racerun.ps1 -Tag p2 \[-Seconds 900\] \[-EndAfter 120\] \[-Env @{...}\] Frames land in %LOCALAPPDATA%\\Temp\\gt5\_frames\_\<Tag\>, samples in logs\\prof\_\<Tag\>\_car.txt and \_race.txt, the route in logs\\\<Tag\>.drive. -Capture car\|race\|both writes logs\\\<Tag\>.csv (RSX\_DRAW\_CSV) and analysis\\surf\_\<Tag\> (LD\_SURF\_DUMP) at that point.

Settings: `PS3_ASPECT`, `PS3_WINDOW_SIZE`

## racesample.ps1

[GT5/scripts/racesample.ps1](../../GT5/scripts/racesample.ps1), 14 lines

Start a race test, wait for the race, then sample guest threads: racesample.ps1 -Tag x -Tids 18,28 \[-Wait 15\]

## rawview.py

[GT5/scripts/rawview.py](../../GT5/scripts/rawview.py), 24 lines

Turn raw guest frame dumps into PNGs: rawview.py \<file\> \<out.png\> \<w\> \<h\> \<rgba\|argb\|y\> \[--stride n\] \[--scale n\]

## rebuild.ps1

[GT5/scripts/rebuild.ps1](../../GT5/scripts/rebuild.ps1), 24 lines

Rebuild gt5.exe, optionally re-lifting first: rebuild.ps1 \[-Lift\] \[-Jobs 10\]

## relift.ps1

[GT5/scripts/relift.ps1](../../GT5/scripts/relift.ps1), 99 lines

One command for a full lift: functions, PPU C++, setjmp patch, NID table, SPU images. Run from anywhere; generated/ and spu/ are rebuilt wholesale.

- [`Run($label, [string[]]$a)`](../../GT5/scripts/relift.ps1#L10)

## relift.sh

[GT5/scripts/relift.sh](../../GT5/scripts/relift.sh), 68 lines

Linux version of relift.ps1: one command for a full lift (functions, PPU C++, setjmp patch, NID table, SPU images), made from your own GT5/input/EBOOT.elf. setup.sh runs it when the game code is missing or out of date; GT5/generated, GT5/spu and GT5/src/gen are rebuilt wholesale. bash GT5/scripts/relift.sh

- [`run()`](../../GT5/scripts/relift.sh#L14)

## renderer_parity.py

[GT5/scripts/renderer\_parity.py](../../GT5/scripts/renderer_parity.py), 584 lines

Every launcher / F1 setting against the three ways the game draws (DirectX 12, Vulkan on Windows, Vulkan on Linux): has it, shown greyed (or hidden) with a few words, or silently ignored.

Settings: `GT5_AUTO_DETAIL`, `GT5_BSPEC_LIGHT`, `GT5_CAR_DIRT`, `GT5_CAR_MARKS`, `GT5_DIRT_LIMIT`, `GT5_HARDCORE`, `GT5_HARD_MODE`, `GT5_HEAVY_TRACKS`, `GT5_HUD_DELTA`, `GT5_HUD_INPUTS`, `GT5_HUD_RADAR`, `GT5_PSP_CARS`, `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_REVS_VOLUME`, `GT5_ROUND_TREES`, `GT5_SPEED`, `GT5_STD_COCKPIT`, `GT5_WET`, `PS3_CHASE_DIST`, `PS3_CHASE_HEIGHT`, `PS3_CHASE_MOVE`, `PS3_DAYLIGHT`, `PS3_HEADLIGHTS`, `PS3_HEADLIGHT_POWER`, `PS3_SHADOW_FAR_RATE`, `PS3_SHADOW_RATE`

- [`eval_cond(expr, p)`](../../GT5/scripts/renderer_parity.py#L102): 1, 0, or None (depends on a macro this script does not know: counted as compiled).
- [`regions(path)`](../../GT5/scripts/renderer_parity.py#L137): For each line (1-based list): (compiled on win, compiled on linux), each True / False.
- [`cmake_src(path)`](../../GT5/scripts/renderer_parity.py#L198): (every src/ file the CMake file names, {file: option} for those named only inside `if(<OPTION>)` of an option() that is OFF unless asked, {option: default ON/OFF}).
- [`build_lists(rt)`](../../GT5/scripts/renderer_parity.py#L227)
- [`compiled_in(at, lists, rt)`](../../GT5/scripts/renderer_parity.py#L243): (windows exe, linux exe) for a read's file ('runtime/libs/video/x.c:12' or 'dev/GT5/src/x.cpp:3').
- [`full_path(at, rt)`](../../GT5/scripts/renderer_parity.py#L273)
- [`line_platforms(at, lists, rt)`](../../GT5/scripts/renderer_parity.py#L282)
- [`wrap_files(kind='wrap')`](../../GT5/scripts/renderer_parity.py#L299): {file: \[names\]}: GT5/src files defining gt5\_pre\_\<name\> for a `wrap:<name>` line (kind "wrap"), or gt5\_hook\_\<name\> for a `hook:<name>` line
- [`consumers(k)`](../../GT5/scripts/renderer_parity.py#L323)
- [`verdicts(key, k, lists, rt, wraps)`](../../GT5/scripts/renderer_parity.py#L328)
- [`page_of(k)`](../../GT5/scripts/renderer_parity.py#L411)
- [`label_of(k)`](../../GT5/scripts/renderer_parity.py#L417)
- [`first(lst)`](../../GT5/scripts/renderer_parity.py#L424)
- [`write(keys, lists, rt, wraps, out, meta)`](../../GT5/scripts/renderer_parity.py#L428)
- [`main()`](../../GT5/scripts/renderer_parity.py#L553)

## ringlog.py

[GT5/scripts/ringlog.py](../../GT5/scripts/ringlog.py), 55 lines

Read an AUDIO\_RINGLOG file: ringlog.py \<file\> \[--port n\] \[--from sec\] \[--to sec\] \[--dump a,b\]

Prints the writer's lead over the read cursor, the time between blocks, and every run of blocks read while empty. --dump prints the raw lines around those times (seconds from start).

- [`arg(n, d=None)`](../../GT5/scripts/ringlog.py#L10)

## route.py

[GT5/scripts/route.py](../../GT5/scripts/route.py), 44 lines

Scripted menu routes for a live session, each step checked only by timing: route.py \<name\> \[name ...\]

home from a fresh boot through the dialog and movie to My Home sunday from My Home into the first Sunday Cup race's grid screen bspec from My Home into the first B-Spec Sunday Cup race, started rain from My Home to driving a Practice free run at High Speed Ring in the rain photo from that free run through its replay to Photo Mode, and take a shot

- [`step(button, wait, polls=None)`](../../GT5/scripts/route.py#L19)

## rpcs3_mods.py

[GT5/scripts/rpcs3\_mods.py](../../GT5/scripts/rpcs3_mods.py), 660 lines

Turn RPCS3 game patches (patch.yml) into the port's mods (GT5/mods), where they fit.

python scripts/rpcs3\_mods.py \<patch.yml\> list the patches for this copy python scripts/rpcs3\_mods.py \<patch.yml\> --json the same list as JSON (the launcher's Mods page) python scripts/rpcs3\_mods.py \<patch.yml\> --add "Disable Dithering" \[--add "..."\]

RPCS3 patches are listed per game executable under "PPU-\<hash\>"; this works out that hash for the EBOOT the port was lifted from (GT5/input/EBOOT.elf, the same one relift.ps1 and mods.py read), so only the patches written for exactly this release and update are offered.

Settings: `GT5_MOD_`

- [`Elf.__init__(self, path, functions=None)`](../../GT5/scripts/rpcs3_mods.py#L51)
- [`Elf.seg(self, addr)`](../../GT5/scripts/rpcs3_mods.py#L92)
- [`Elf.byte(self, addr)`](../../GT5/scripts/rpcs3_mods.py#L98): The byte the game loads at addr (0 past the file's part of the segment), or None outside them.
- [`Elf.code_word(self, addr)`](../../GT5/scripts/rpcs3_mods.py#L106)
- [`Elf.is_code(self, addr)`](../../GT5/scripts/rpcs3_mods.py#L112): In the game's code (where an instruction is), as opposed to data the game loaded.
- [`Elf.is_lifted(self, addr)`](../../GT5/scripts/rpcs3_mods.py#L119): In a function the lifter turned into C++ (code the port runs).
- [`Elf.is_lifted_between(self, addr, i)`](../../GT5/scripts/rpcs3_mods.py#L128): In code between two listed functions (after number i) that the lifter turned into C++ all the same
- [`Elf.targets_between(self, s)`](../../GT5/scripts/rpcs3_mods.py#L143): Where the listed functions of a segment branch to outside every listed function, in order.
- [`read_elf(path)`](../../GT5/scripts/rpcs3_mods.py#L163): The ELF's file SHA-1, RPCS3's PPU hash, and a reader for code words (kept for other scripts).
- [`parse_anchors(lines)`](../../GT5/scripts/rpcs3_mods.py#L169): {anchor: {"ops": \[...\], "text": "..."}}: the shared write lists and notes patches refer to with `- [ load, *name ]` and `Notes: *name`.
- [`anchor_blocks(lines)`](../../GT5/scripts/rpcs3_mods.py#L192): ({anchor: its block's lines}, {anchor: scalar text}): the anchors patches use for their Configurable Values (a block, `Name: &anchor` and the lines under it) and the values inside them (`Value: &anchor 3.5`).
- [`parse_values(vlines, scalars)`](../../GT5/scripts/rpcs3_mods.py#L213): \[{"name", "type", "value", "min", "max", "allowed": \[\[label, value\]\]}\] from a Configurable Values block.
- [`parse_patches(path, ppu)`](../../GT5/scripts/rpcs3_mods.py#L247): {patch name: {"author", "notes", "ops": \[(op, addr\_text, value\_text)\]}} for one PPU hash, with `load` writes replaced by the anchor's own (moved by the load's offset, if any).
- [`number(text)`](../../GT5/scripts/rpcs3_mods.py#L318)
- [`encode(op, text)`](../../GT5/scripts/rpcs3_mods.py#L337): The bytes a data write puts in place, or None for a value this can't read.
- [`pick(values, chosen)`](../../GT5/scripts/rpcs3_mods.py#L359): {value name: the text written for it}: the chosen value (a number, or one of the allowed labels), else the patch's default.
- [`check_value(v, text)`](../../GT5/scripts/rpcs3_mods.py#L373): None when text is a value the patch allows for v, else why not.
- [`no_good_here(name)`](../../GT5/scripts/rpcs3_mods.py#L410): The reason a patch that fits is still left out (NO\_GOOD\_HERE), or None.
- [`notes_of(name, p)`](../../GT5/scripts/rpcs3_mods.py#L415): RPCS3's notes for a patch, with this port's note (PORT\_NOTES) after them.
- [`convert(patch, elf, chosen=None)`](../../GT5/scripts/rpcs3_mods.py#L421): (instruction swaps \[(addr, orig, new)\], data runs \[(addr, orig bytes, new bytes)\], None) when the patch fits; (None, None, reason) when it doesn't. chosen: {configurable value name: value}, the rest at their defaults.
- [`taken(mods_dir, sha1, skip)`](../../GT5/scripts/rpcs3_mods.py#L503): ({instruction address: mod name}, {data byte address: mod name}) already changed by the mods in mods\_dir for this EBOOT.
- [`slug(name)`](../../GT5/scripts/rpcs3_mods.py#L524)
- [`current_values(mod_json)`](../../GT5/scripts/rpcs3_mods.py#L529): {value name: value} an added mod was made with.
- [`main()`](../../GT5/scripts/rpcs3_mods.py#L538)

## rsxwhere.py

[GT5/scripts/rsxwhere.py](../../GT5/scripts/rsxwhere.py), 27 lines

What the RSX thread is doing right now, sampled: rsxwhere.py \[samples\] \[gap seconds\]

Runs hoststack.py several times and tallies the top frames of the thread running vblank\_ticker.

## run.ps1

[GT5/scripts/run.ps1](../../GT5/scripts/run.ps1), 55 lines

Run gt5.exe for a fixed time and keep its output. -Window opens the D3D12 window; otherwise it runs headless and its window is never shown. -Env sets extra variables, e.g. -Env @{PS3\_ARGV="boot\_from=x"}. For the test rig (scripts\\rig\\rig.py): -Root runs another install's GT5 folder (its build, input, vfs, dev\_flash; saves still default to \<root\>\\test\_save), -PidFile writes the game's process id as soon as it starts, -EnvFile takes the extra variables from a JSON object (applied after -Env), -LogDir puts \<Tag\>.out / .err elsewhere.

## save_backup.py

[GT5/scripts/save\_backup.py](../../GT5/scripts/save_backup.py), 400 lines

Backups of the game's save, as zip files in GT5/save\_backups.

python scripts/save\_backup.py backup \[--name "Before the 24 hours"\] \[--reason "before the Master Mod"\] \[--auto\] python scripts/save\_backup.py list python scripts/save\_backup.py restore \<a backup's zip\> python scripts/save\_backup.py delete \<a backup's zip\>

The save is in two places, and a backup holds both, so they always match: GT5/gamedata/dev\_hdd0/home/00000001/savedata/\<title\>-GAME (and -BKUP) the save file the game shows on its screen GT5/hdd0/game/\<title\>/USRDIR/db, replay, car, pace, course, ... the garage, replays, ghosts, tracks The game's own data in USRDIR (PDIPFS..., a mod's lists, the update's EBOOT.BIN, the DLC vouchers in vou) is not part of the save and is left out and left alone.

- [`Fail.__init__(self, why, text)`](../../GT5/scripts/save_backup.py#L46)
- [`skip_child(name)`](../../GT5/scripts/save_backup.py#L51): In USRDIR: the game's own data and the tools' own files, not the save.
- [`game_child(name)`](../../GT5/scripts/save_backup.py#L58): A child of USRDIR itself that is the game's, shared by every save: the update's executable (EBOOT.BIN, which update\_exe.ps1 makes the game from), the DLC vouchers (vou) and the add-on list (addon\_installed.txt, which ...
- [`tree_size(p)`](../../GT5/scripts/save_backup.py#L67)
- [`save_parts(gt5)`](../../GT5/scripts/save_backup.py#L71): -\> (\[(name in the zip, path)\], \[left out\]): every part of the save that is there.
- [`zip_info(z, f, name)`](../../GT5/scripts/save_backup.py#L96): What the zip z says about the file f as name. A zip only knows the years 1980 to 2107: another date (a save copied from a PS3 or RPCS3 can have 1970) goes in as the nearest it has.
- [`zip_add(z, f, name)`](../../GT5/scripts/save_backup.py#L112)
- [`backup_dir(gt5)`](../../GT5/scripts/save_backup.py#L117)
- [`backup(gt5, reason='', auto=False, keep=None, name='', sync=False, whole=True)`](../../GT5/scripts/save_backup.py#L121): name: the player's own word for it, in the note only: the file's name stays its date. sync: save\_sync.py's. whole=False: what there is, also when the game's own save isn't among it.
- [`note_name(note)`](../../GT5/scripts/save_backup.py#L173): The name in a backup's note as the lists show it: the zip can be somebody else's, with anything in it.
- [`read_note(path)`](../../GT5/scripts/save_backup.py#L180)
- [`listing(gt5)`](../../GT5/scripts/save_backup.py#L191)
- [`game_running()`](../../GT5/scripts/save_backup.py#L205)
- [`target_of(gt5, name)`](../../GT5/scripts/save_backup.py#L217): A part's name in the zip -\> where it lives, or None for a name that isn't a save part.
- [`game_part(name)`](../../GT5/scripts/save_backup.py#L230): A part's name in an older backup's note that is one of the game's own files (game\_child): left as it is.
- [`restore(gt5, src)`](../../GT5/scripts/save_backup.py#L236)
- [`delete(gt5, name)`](../../GT5/scripts/save_backup.py#L347): One of the backups in save\_backups, by its zip; anything else stays where it is.
- [`main()`](../../GT5/scripts/save_backup.py#L359)

## save_edit.py

[GT5/scripts/save\_edit.py](../../GT5/scripts/save_edit.py), 1426 lines

Show and change the credits, the A-Spec and B-Spec levels, the licences, the garage, the gifts and the names of the B-Spec drivers in GT5's save.

Run it with the install's own Python, from the GT5 folder, with the game closed:

..\\venv\\Scripts\\python.exe scripts\\save\_edit.py show ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py set --credits 500000 ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py set --aspec-level 20 --bspec-level 20 ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py licences ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py set-licences --set B=gold --set A-3=silver ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py drivers ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py name-drivers --name "1=M. Silva" ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py garage ..\\venv\\Scripts\\python.exe scripts\\save\_edit.py add-car --label s14\_silvia\_qs\_aero\_96

In the log: `[horn]`, `[keep-paint]`

- [`level_floor(level)`](../../GT5/scripts/save_edit.py#L127): The fewest experience points a level needs. GT5 asks 500 for level 1 and 1.28 times the step before for each next one, rounded: 34,634,713 in all for level 40.
- [`level_for(points)`](../../GT5/scripts/save_edit.py#L138): The level a number of experience points gives, 0 to LEVEL\_MAX.
- [`fit_levels(want, before)`](../../GT5/scripts/save_edit.py#L146): A level set without its points gets the fewest points it needs (when the save's own points don't fit it); points set without a level get the level they give. Both set: both kept as asked.
- [`Fail.__init__(self, why, text)`](../../GT5/scripts/save_edit.py#L164)
- [`_index(b, p)`](../../GT5/scripts/save_edit.py#L173)
- [`_names(b, off)`](../../GT5/scripts/save_edit.py#L182)
- [`_walk(b, p, tab, spans, path, depth=0)`](../../GT5/scripts/save_edit.py#L192): One value at p: returns (a key for it when it can be one, the place after it). Plain numbers are noted in spans as path -\> (place of the kind byte, kind); so are blocks of bytes (kind 6).
- [`read_file(path)`](../../GT5/scripts/save_edit.py#L238): The file's bytes and, for the first block, where each plain number is: path -\> (offset in the file of the number itself, kind). A block of bytes (kind 6) has the offset of its length.
- [`parse(raw)`](../../GT5/scripts/save_edit.py#L244): read\_file for bytes already read.
- [`values(raw, spans)`](../../GT5/scripts/save_edit.py#L268)
- [`save_folders(gt5, title_id=None)`](../../GT5/scripts/save_edit.py#L278)
- [`write_file(path, data)`](../../GT5/scripts/save_edit.py#L301)
- [`cmd_show(a)`](../../GT5/scripts/save_edit.py#L321)
- [`cmd_set(a)`](../../GT5/scripts/save_edit.py#L331)
- [`db_block(raw)`](../../GT5/scripts/save_edit.py#L406): The second block as (where its SQLite bytes start in the file, how many there are, its table of names).
- [`with_db(raw, db)`](../../GT5/scripts/save_edit.py#L427): The file with another database in its second block: the header's size of block 2 and the block's own offset and length follow it; the header's other words, block 1 and the block's table of names stay as they are.
- [`Db.__init__(self, data)`](../../GT5/scripts/save_edit.py#L446)
- [`Db.cols(self, table)`](../../GT5/scripts/save_edit.py#L454)
- [`Db.rows(self, sql, args=())`](../../GT5/scripts/save_edit.py#L457)
- [`Db.done(self)`](../../GT5/scripts/save_edit.py#L462): Commit, let SQLite check the whole file, and hand back its bytes.
- [`Db.close(self)`](../../GT5/scripts/save_edit.py#L481)
- [`_decode(b, p, tab, depth=0)`](../../GT5/scripts/save_edit.py#L488): One value of the block format as Python (maps as dicts, lists, blobs as bytes): (value, place after it).
- [`car_data(blob)`](../../GT5/scripts/save_edit.py#L529): What is known of a car's carparameter column: the block format again, {version, data}, data 640 bytes with the car's code (its row in the car database) at +0x84 and its colour number at +0x90. None in another shape.
- [`_day(v)`](../../GT5/scripts/save_edit.py#L548): A database time as yyyy-mm-dd; '' when it is not a date after 1971 (early saves of the port have 1970).
- [`_num(raw, spans, path, default=None)`](../../GT5/scripts/save_edit.py#L557)
- [`view(raw, spans, d)`](../../GT5/scripts/save_edit.py#L564): The garage and the gifts of one copy of the save, as the launcher's window shows them.
- [`keeps_paint(d)`](../../GT5/scripts/save_edit.py#L591)
- [`_keep_paint_off(d)`](../../GT5/scripts/save_edit.py#L596): Take the keep-paint trigger out for a change of this tool's own; True when it was there (put it back after).
- [`open_copy(path)`](../../GT5/scripts/save_edit.py#L604): (bytes, number places of block 1, its database open in SQLite) of one copy of the save.
- [`game_cars(gt5, tid)`](../../GT5/scripts/save_edit.py#L626): The cars the game gives, {label: "gift" \| "used"}, and its coupon item (id, type, category), read from the save's db\\system.db with course\_tracks.py's key
- [`cmd_garage(a)`](../../GT5/scripts/save_edit.py#L660)
- [`cmd_cars(a)`](../../GT5/scripts/save_edit.py#L679)
- [`with_numbers(raw, spans, numbers)`](../../GT5/scripts/save_edit.py#L687): The file with these plain numbers of block 1 changed in place (path -\> value).
- [`car_colours(gt5)`](../../GT5/scripts/save_edit.py#L703): {car\_code: \[(colour, name), ...\]} from GT5\\mods\\car\_colours.txt, or None when the game hasn't written it.
- [`_car_data_at(blob)`](../../GT5/scripts/save_edit.py#L720): Where the 640-byte data of a carparameter blob starts in the blob (its colour is +0x90 from there), or -1.
- [`_garage_car(d, cid)`](../../GT5/scripts/save_edit.py#L735)
- [`cmd_colours(a)`](../../GT5/scripts/save_edit.py#L742)
- [`cmd_set_colour(a)`](../../GT5/scripts/save_edit.py#L766)
- [`edit(a, change, said, keep='')`](../../GT5/scripts/save_edit.py#L809): Back the whole save up, then change the game's copy and the -BKUP copy (2.xx) of the save with change(d, raw, spans, own): it changes the open database d, or raises Fail when it can't be done on that copy.
- [`_gifts_room(d, raw, spans, n)`](../../GT5/scripts/save_edit.py#L871)
- [`_insert(d, row)`](../../GT5/scripts/save_edit.py#L878)
- [`prizes(d)`](../../GT5/scripts/save_edit.py#L890): {id: {"label", "credits"}} of an open save.
- [`prizes_in(gt5, title)`](../../GT5/scripts/save_edit.py#L895): The same of the save in the game; a save that can't be read has none (claiming one looks again).
- [`_note_prize(d, own, prize, label, credits)`](../../GT5/scripts/save_edit.py#L907)
- [`give_credits(a, n, prize)`](../../GT5/scripts/save_edit.py#L914): n credits as a prize: all of them or none.
- [`cmd_add_car(a, prize='')`](../../GT5/scripts/save_edit.py#L928)
- [`cmd_remove_car(a)`](../../GT5/scripts/save_edit.py#L960)
- [`_gift(d, gid)`](../../GT5/scripts/save_edit.py#L1006)
- [`cmd_add_paint(a)`](../../GT5/scripts/save_edit.py#L1011)
- [`id_list(text)`](../../GT5/scripts/save_edit.py#L1043): "3", "3,7" or "3,7-900" as a sorted list of numbers.
- [`cmd_remove_gift(a)`](../../GT5/scripts/save_edit.py#L1055)
- [`cmd_keep_paint(a)`](../../GT5/scripts/save_edit.py#L1086): \[keep-paint\] --on / --off; neither: say whether it is on.
- [`game_horn(gt5, tid)`](../../GT5/scripts/save_edit.py#L1110): The game's horn item (gameitem\_id, type, category) from the save's db\\system.db (as game\_cars reads it).
- [`cmd_add_horn(a)`](../../GT5/scripts/save_edit.py#L1129): \[horn\] --horn N \[--count K\]: horn item No.N in Gifts; the game fits it on the car you drive (Gifts \> the item).
- [`licence_rows(d)`](../../GT5/scripts/save_edit.py#L1167): {(licence 0-5, test 0-9): its row}, every one of the 60; Fail when the save does not have them as expected.
- [`licence_view(rows)`](../../GT5/scripts/save_edit.py#L1181)
- [`cmd_licences(a)`](../../GT5/scripts/save_edit.py#L1194)
- [`licence_wants(sets)`](../../GT5/scripts/save_edit.py#L1211): The --set options as {(licence, test): result}; a later one wins.
- [`cmd_set_licences(a)`](../../GT5/scripts/save_edit.py#L1229)
- [`driver_rows(raw, spans)`](../../GT5/scripts/save_edit.py#L1282): \[(place 1.., name, offset in the file of the name)\] of the drivers in the team.
- [`driver_view(rows)`](../../GT5/scripts/save_edit.py#L1308)
- [`cmd_drivers(a)`](../../GT5/scripts/save_edit.py#L1312)
- [`cmd_name_drivers(a)`](../../GT5/scripts/save_edit.py#L1319)
- [`main()`](../../GT5/scripts/save_edit.py#L1380)

## save_import.py

[GT5/scripts/save\_import.py](../../GT5/scripts/save_import.py), 628 lines

Bring a GT5 save over from RPCS3, or out of a zip.

python scripts/save\_import.py find RPCS3 folders with a GT5 save in the usual places of this PC python scripts/save\_import.py look \<folder\> the GT5 saves in one: RPCS3's folder, its dev\_hdd0, or a copy of a save (a folder \<title\>-GAME, or the one it is in), a copy of this port, a backup of its save, or a zip with any of these at any depth python scripts/save\_import.py bring \<folder\> --title BCES00569 \[--user 00000001\] \[--name "From RPCS3"\] --json: one line of JSON instead of sentences (the launcher's window reads it).

- [`save_version(path)`](../../GT5/scripts/save_import.py#L70): -\> "1.00", "2.xx", "2.11" (that one or later), "mod" (the Master Mod's) or "" (not a save this port knows).
- [`progress(path)`](../../GT5/scripts/save_import.py#L86): The save's credits and levels, so the player knows it again; {} when they can't be read.
- [`vfs_hdd0(rpcs3)`](../../GT5/scripts/save_import.py#L97): RPCS3's own setting for where dev\_hdd0 is (config/vfs.yml, or vfs.yml in older versions); None = beside it.
- [`hdd0_of(folder)`](../../GT5/scripts/save_import.py#L115): The dev\_hdd0 a chosen folder belongs to, or None: the folder itself, one in it, or one it lies in.
- [`saves_in(folder)`](../../GT5/scripts/save_import.py#L128): \[{user, title, dir, hdd0}\] of the GT5 saves in a chosen folder.
- [`game_of(s)`](../../GT5/scripts/save_import.py#L153): The game's folder beside a save: in RPCS3's dev\_hdd0; a copy of this port has it in hdd0 instead.
- [`parts_of(s)`](../../GT5/scripts/save_import.py#L160): \[(name in a backup or a profile, path)\] of one save and \[folders left out as too big\]: save\_parts for RPCS3's folders. There the save folders of every game lie together: only this title's.
- [`zip_bits(name)`](../../GT5/scripts/save_import.py#L184): A name in a zip as its parts. Fail for one that leads out of the folder it is unpacked into.
- [`plain(bits)`](../../GT5/scripts/save_import.py#L194): Every part is a name a folder here can have as it stands.
- [`zip_saves(names)`](../../GT5/scripts/save_import.py#L199): {a file's parts: ...} of a zip -\> \[(where the save folders lie, title, user, where the game's folder is, PARAM.SFO)\].
- [`unpack(path, to)`](../../GT5/scripts/save_import.py#L226): The saves of a zip, each below a folder of its own in `to` the way RPCS3 has them; -\> those folders.
- [`tidy()`](../../GT5/scripts/save_import.py#L299): What an import that was ended while it unpacked left behind, once it is a day old.
- [`saves_of(folder)`](../../GT5/scripts/save_import.py#L315): The GT5 saves in a chosen folder or zip, for as long as they are needed.
- [`here(gt5)`](../../GT5/scripts/save_import.py#L326): ------------------------------------------------------------------ does it fit
- [`fits(kind, title, rpcs3_version, h)`](../../GT5/scripts/save_import.py#L336)
- [`played(f)`](../../GT5/scripts/save_import.py#L352): When the save was written, "" when the file's date can't be one (before 1980: lost on the way here).
- [`describe(folder, gt5)`](../../GT5/scripts/save_import.py#L361)
- [`rows(saves, h, gt5=None)`](../../GT5/scripts/save_import.py#L372): gt5: also with what is in each save, pictures included (save\_look.py).
- [`places()`](../../GT5/scripts/save_import.py#L397): ------------------------------------------------------------------ the usual places
- [`find(gt5, seconds=6.0, tops=None)`](../../GT5/scripts/save_import.py#L413): RPCS3's folders with a GT5 save in them, looked for in the usual places only, two folders deep, a few seconds at most. RPCS3 has no fixed place on Windows: what isn't found is chosen by hand.
- [`digest(path)`](../../GT5/scripts/save_import.py#L462): ------------------------------------------------------------------ bring it over
- [`copy_checked(src, dst)`](../../GT5/scripts/save_import.py#L470): One file, read once and written, then the copy read back from the drive.
- [`files_of(parts)`](../../GT5/scripts/save_import.py#L484): {name in a backup or a profile: (path, size, time)}: every file of the save as it is at this moment.
- [`bring(folder, gt5, title, user='', name='', anyway=False)`](../../GT5/scripts/save_import.py#L495)
- [`bring_one(saves, folder, gt5, title, user, name, anyway)`](../../GT5/scripts/save_import.py#L500)
- [`main()`](../../GT5/scripts/save_import.py#L579)

## save_look.py

[GT5/scripts/save\_look.py](../../GT5/scripts/save_look.py), 294 lines

The saves of this install at a glance, for the launcher's Save page: only read, so the game may be running.

python scripts/save\_look.py profiles each profile (save\_profiles.py): levels, credits, cars, wins, last played python scripts/save\_look.py backups the same of each backup zip (save\_backup.py) --gt5 DIR the GT5 folder (default: the one this script is in) --json one line of JSON instead of sentences, with the pictures (base64)

Each entry of the two lists gets a "look": title, aspec, bspec, credits, races, wins (A-Spec), golds, day, garage, km, played, mod, face, cars cars: the one that is driven, then those driven most: id, name, name\_jp, maker, year, pp, driving, code, colour, picture face: the profile picture that was chosen in the game (USRDIR\\photo), "" when there is none A save that can't be read has {"why": ...} there and nothing else.

- [`Folder.__init__(self, parts)`](../../GT5/scripts/save_look.py#L50)
- [`Folder._at(self, name)`](../../GT5/scripts/save_look.py#L53)
- [`Folder.read(self, name)`](../../GT5/scripts/save_look.py#L61)
- [`Folder.when(self, name)`](../../GT5/scripts/save_look.py#L65)
- [`Folder.names(self, below)`](../../GT5/scripts/save_look.py#L68)
- [`Folder.titles(self)`](../../GT5/scripts/save_look.py#L72)
- [`Zip.__init__(self, z)`](../../GT5/scripts/save_look.py#L78)
- [`Zip.read(self, name)`](../../GT5/scripts/save_look.py#L82)
- [`Zip.when(self, name)`](../../GT5/scripts/save_look.py#L86)
- [`Zip.names(self, below)`](../../GT5/scripts/save_look.py#L90)
- [`Zip.titles(self)`](../../GT5/scripts/save_look.py#L93)
- [`key_of(gt5, title)`](../../GT5/scripts/save_look.py#L101)
- [`car_picture(gt5, src, title, garage_id, sizes=('L', 'M'))`](../../GT5/scripts/save_look.py#L114): The PNG the game drew of a car in the garage, or None (career\_card.picture\_of, wherever the save lies).
- [`face_of(src, title, photo)`](../../GT5/scripts/save_look.py#L128): The profile picture: photo\<number\>.jpg, square.
- [`look(src, title)`](../../GT5/scripts/save_look.py#L137): What a save says of itself. "photo" is the profile picture's number; the pictures themselves aren't in it.
- [`day(t)`](../../GT5/scripts/save_look.py#L168): "" for a date that can't be one: lost on the way here (a zip's 1980, a copy's 1970).
- [`b64(data)`](../../GT5/scripts/save_look.py#L177)
- [`pictures(gt5, src, r, cars, sizes=('L', 'M'))`](../../GT5/scripts/save_look.py#L181): The pictures into a look: of the first so many cars, and of the player.
- [`why(e)`](../../GT5/scripts/save_look.py#L189)
- [`pick(titles, title)`](../../GT5/scripts/save_look.py#L193): Saves of two releases side by side: the one of the game that is here.
- [`title_here(gt5)`](../../GT5/scripts/save_look.py#L198)
- [`glance(gt5, src, title, cars=FEW, sizes=('L', 'M'))`](../../GT5/scripts/save_look.py#L206): A save with its pictures, or why there is nothing to see. (save\_import.py asks for those it could bring over.)
- [`cmd_profiles(a)`](../../GT5/scripts/save_look.py#L215): ------------------------------------------------------------------ the two lists
- [`cmd_backups(a)`](../../GT5/scripts/save_look.py#L230)
- [`line(x)`](../../GT5/scripts/save_look.py#L259)
- [`main()`](../../GT5/scripts/save_look.py#L267)

## save_profiles.py

[GT5/scripts/save\_profiles.py](../../GT5/scripts/save_profiles.py), 774 lines

Save profiles: several saves side by side ("Main", "Testing", ...), one of them in the game at a time.

python scripts/save\_profiles.py list python scripts/save\_profiles.py new "Testing" a profile with no save yet (the game starts a new one in it) python scripts/save\_profiles.py copy "Testing" a profile that starts as a copy of the save in the game now python scripts/save\_profiles.py rename p2 "Cheats" python scripts/save\_profiles.py delete p2 backed up to GT5/save\_backups first python scripts/save\_profiles.py switch p2 p2's save goes into the game, the current one is put aside python scripts/save\_profiles.py fresh "New game" new and switch in one: the game starts over, the save is kept python scripts/save\_profiles.py repair finishes a switch that a crash or a power cut stopped --json: one line of JSON instead of sentences (the launcher reads it).

- [`pdir(gt5)`](../../GT5/scripts/save_profiles.py#L60): ------------------------------------------------------------------ small helpers
- [`now_stamp()`](../../GT5/scripts/save_profiles.py#L64)
- [`write_whole(path, obj)`](../../GT5/scripts/save_profiles.py#L68): The file is either the old one or the new one, never half written.
- [`read_json(path)`](../../GT5/scripts/save_profiles.py#L88)
- [`remove(p)`](../../GT5/scripts/save_profiles.py#L97)
- [`clean_name(name)`](../../GT5/scripts/save_profiles.py#L105)
- [`tree_size(p)`](../../GT5/scripts/save_profiles.py#L110)
- [`lock(gt5)`](../../GT5/scripts/save_profiles.py#L120): One profile command at a time, and none while a tool (Course Maker, Tracks, Ghosts) changes the save.
- [`read_state(gt5)`](../../GT5/scripts/save_profiles.py#L152): profiles.json, checked: {"active": id, "names": {id: name}, "made": {id: stamp}} or None when there is none.
- [`save_state(gt5, st)`](../../GT5/scripts/save_profiles.py#L170)
- [`next_id(gt5, st)`](../../GT5/scripts/save_profiles.py#L175)
- [`ensure_state(gt5)`](../../GT5/scripts/save_profiles.py#L189): The state, made with the save in the game as "Main" the first time a profile is made.
- [`unique_name(st, base)`](../../GT5/scripts/save_profiles.py#L207)
- [`check_name(st, name, but=None)`](../../GT5/scripts/save_profiles.py#L217)
- [`live_parts(gt5)`](../../GT5/scripts/save_profiles.py#L228): \[(name, path)\] of the save in the game (save\_backup's parts), and the folders left out as too big.
- [`stored_parts(gt5, pid)`](../../GT5/scripts/save_profiles.py#L233): \[(name, path)\] of a profile kept aside in save\_profiles/\<pid\>: the same names a backup zip uses.
- [`stored_path(gt5, pid, name)`](../../GT5/scripts/save_profiles.py#L250)
- [`rel(gt5, p)`](../../GT5/scripts/save_profiles.py#L254)
- [`ab(gt5, r)`](../../GT5/scripts/save_profiles.py#L259)
- [`same_drive(gt5, paths)`](../../GT5/scripts/save_profiles.py#L263): A switch is only renames: every place must be on the drive of the GT5 folder.
- [`journal_path(gt5)`](../../GT5/scripts/save_profiles.py#L282): ------------------------------------------------------------------ the journal
- [`step(gt5, src, dst, kept)`](../../GT5/scripts/save_profiles.py#L286): One rename of the list. -\> True when it was done now. Something already at dst is moved aside, never lost.
- [`run_journal(gt5, j)`](../../GT5/scripts/save_profiles.py#L303): Do (forward) or undo (back) the journal's renames from where it stopped; writes the count after each one.
- [`finish_journal(gt5, j)`](../../GT5/scripts/save_profiles.py#L327): The journal's switch done (or undone): the state names the profile in the game, the journal goes. One of save\_sync.py's ("what": "sync", another PC's save coming in) is the same renames with no profile in them.
- [`repair(gt5, quiet_if_none=True)`](../../GT5/scripts/save_profiles.py#L345): A switch a crash stopped: finished. Also tidies what a crash in copy or delete left.
- [`tidy(folder)`](../../GT5/scripts/save_profiles.py#L396): Empty folders left in a profile's folder once its save went into the game.
- [`newest(p)`](../../GT5/scripts/save_profiles.py#L406)
- [`game_files_aside(gt5)`](../../GT5/scripts/save_profiles.py#L415): \[(title, path)\]: the game's own files (save\_backup.game\_child) that an older version put aside in a profile.
- [`bring_back(gt5)`](../../GT5/scripts/save_profiles.py#L429): Older versions moved the update's EBOOT.BIN, the DLC vouchers and the add-on list with the save, so after a switch to a new profile the game had none.
- [`describe(gt5)`](../../GT5/scripts/save_profiles.py#L473): ------------------------------------------------------------------ the commands
- [`cmd_new(gt5, name)`](../../GT5/scripts/save_profiles.py#L495)
- [`cmd_copy(gt5, name)`](../../GT5/scripts/save_profiles.py#L507)
- [`cmd_rename(gt5, pid, name)`](../../GT5/scripts/save_profiles.py#L547)
- [`zip_profile(gt5, pid, name)`](../../GT5/scripts/save_profiles.py#L560): A profile kept aside, as a backup zip save\_backup.py's restore takes (same names, same note).
- [`cmd_delete(gt5, pid)`](../../GT5/scripts/save_profiles.py#L603)
- [`cmd_switch(gt5, pid)`](../../GT5/scripts/save_profiles.py#L630)
- [`cmd_fresh(gt5, name)`](../../GT5/scripts/save_profiles.py#L688): Start the game over (the launcher's Game page): a new empty profile, switched to at once. The save in the game is put aside in its own profile. A switch that can't be done takes the new profile back off the list.
- [`main()`](../../GT5/scripts/save_profiles.py#L708)

## save_sync.py

[GT5/scripts/save\_sync.py](../../GT5/scripts/save_sync.py), 1055 lines

One save on several PCs, through a folder they share (OneDrive, Dropbox, Syncthing, a network drive).

Settings: `GT5_DASHBOARD`, `GT5_DASHBOARD_PORT`, `GT5_HUD_WIDE`, `GT5_MENU_FILL`, `GT5_MUSIC`, `GT5_MUSIC_DIR`, `GT5_MUTE_BACKGROUND`, `GT5_TELEMETRY`, `GT5_VOLUME`, `PS3_AUDIO_CHANNELS`, `PS3_COCKPIT_FOV`, `PS3_HEADTRACK`, `PS3_OUTSIDE_FOV`, `PS3_USER_NAME`

- [`home(gt5)`](../../GT5/scripts/save_sync.py#L75): ------------------------------------------------------------------ what is remembered here
- [`state(gt5)`](../../GT5/scripts/save_sync.py#L79)
- [`keep(gt5, s)`](../../GT5/scripts/save_sync.py#L88)
- [`pc_name()`](../../GT5/scripts/save_sync.py#L93)
- [`title_of(gt5)`](../../GT5/scripts/save_sync.py#L98)
- [`place(s, gt5)`](../../GT5/scripts/save_sync.py#L105)
- [`answers(f, seconds=8.0, other=None)`](../../GT5/scripts/save_sync.py#L109): f() on a thread of its own: a network drive that is gone can keep a question for minutes.
- [`locked(gt5, wait=120.0)`](../../GT5/scripts/save_sync.py#L125): One tool at a time on this save. The one beside the game may still be at it when the launcher asks: that is waited for.
- [`unlock()`](../../GT5/scripts/save_sync.py#L143): The locks go with the process otherwise, and "after" lives as long as the game.
- [`sha(path, to=None)`](../../GT5/scripts/save_sync.py#L157): A file's sum; to: it is copied there in the same go.
- [`print_of(sums)`](../../GT5/scripts/save_sync.py#L176): One number for a whole save: its files' names and sums. Dates don't count.
- [`here_now(gt5)`](../../GT5/scripts/save_sync.py#L184): -\> (print or "" with no save, parts left out as too big)
- [`main_file(gt5)`](../../GT5/scripts/save_sync.py#L192)
- [`about(f)`](../../GT5/scripts/save_sync.py#L197): What the player knows a save by: when it was written, its credits and levels.
- [`shared_keys(gt5)`](../../GT5/scripts/save_sync.py#L206): The settings that go along: the pages and groups named above, from the one list of the settings.
- [`menu(gt5)`](../../GT5/scripts/save_sync.py#L225): linux/settings\_menu.py's own reader and writer of settings.sh.
- [`settings_here(gt5)`](../../GT5/scripts/save_sync.py#L235): Those the player's file names. One it doesn't name is what this version of the port starts with: that says nothing.
- [`settings_in(gt5, base, theirs)`](../../GT5/scripts/save_sync.py#L246): The other PC's settings, except those changed here since the last time (base; None: never yet).
- [`There.__init__(self, folder)`](../../GT5/scripts/save_sync.py#L261)
- [`There.whole(self, r)`](../../GT5/scripts/save_sync.py#L281): Its zip has arrived, as far as its size says.
- [`There.playing(self, me)`](../../GT5/scripts/save_sync.py#L288): Another PC with the game open, by what it said in the last quarter of an hour.
- [`full(e, there)`](../../GT5/scripts/save_sync.py#L296)
- [`pack(gt5, dst, name)`](../../GT5/scripts/save_sync.py#L302): The save here as a backup zip. -\> (its record's part about the save, the parts left out).
- [`check(path, sums)`](../../GT5/scripts/save_sync.py#L329): Every file of the zip, read back.
- [`remove(p)`](../../GT5/scripts/save_sync.py#L344)
- [`tidy(gt5, s, t)`](../../GT5/scripts/save_sync.py#L349): What a stop in the middle left: here all of it is a copy of something, in the shared folder only what this PC began.
- [`record(gt5, s, t, now, more, data=None)`](../../GT5/scripts/save_sync.py#L364): A new state in the shared folder. more: other states it comes after. data: the state whose zip it is (nothing is copied).
- [`done(gt5, s, r)`](../../GT5/scripts/save_sync.py#L423): Save and state are the same now.
- [`prune(folder)`](../../GT5/scripts/save_sync.py#L434): The newest few stay, and whatever nothing comes after. A record goes before its zip: one without a zip would be waited for.
- [`fetch(gt5, t, r)`](../../GT5/scripts/save_sync.py#L447): A state's zip, copied here and checked against its record. -\> (where, its note)
- [`unpack(gt5, src, note, skip)`](../../GT5/scripts/save_sync.py#L468): The zip's parts, each file checked and on the drive, in a folder beside the save. -\> \[(where it is, where it goes)\]
- [`bring(gt5, s, t, r, name=None)`](../../GT5/scripts/save_sync.py#L510): Another PC's state becomes the save here. name: the save as it was is kept as a backup of that name for good, else as one of the few automatic ones.
- [`choice(r, mine=False)`](../../GT5/scripts/save_sync.py#L565): ------------------------------------------------------------------ what has to be done
- [`paused(gt5, s)`](../../GT5/scripts/save_sync.py#L571): Another profile than the one that is synced is in the game: nothing may come or go.
- [`made(st)`](../../GT5/scripts/save_sync.py#L577): When the profile in the game was made: a deleted one's number is given out again.
- [`look(gt5, s)`](../../GT5/scripts/save_sync.py#L582): -\> (what to do, There, print of the save here, the state it is about or \[the states to choose from\])
- [`sync(gt5, before=False)`](../../GT5/scripts/save_sync.py#L608)
- [`step(gt5, s, before)`](../../GT5/scripts/save_sync.py#L616)
- [`take(gt5, which)`](../../GT5/scripts/save_sync.py#L659): The answer to "ask". The others go to save\_backups here first; the new state has all of them in its past.
- [`aside(gt5, t, r)`](../../GT5/scripts/save_sync.py#L695): A state nobody goes on with, as a backup of this PC's own list.
- [`places()`](../../GT5/scripts/save_sync.py#L716): The shared folders this PC has already: \[(name, folder)\].
- [`turn_on(gt5, folder)`](../../GT5/scripts/save_sync.py#L736)
- [`turn_off(gt5)`](../../GT5/scripts/save_sync.py#L764)
- [`turn_settings(gt5, on)`](../../GT5/scripts/save_sync.py#L774)
- [`status(gt5)`](../../GT5/scripts/save_sync.py#L787)
- [`Game.__init__(self, gt5, pid=0)`](../../GT5/scripts/save_sync.py#L799)
- [`Game.find(self)`](../../GT5/scripts/save_sync.py#L802)
- [`Game.close(self)`](../../GT5/scripts/save_sync.py#L830)
- [`Game.alive(self, seconds)`](../../GT5/scripts/save_sync.py#L835): Waits so long at most; False once it is gone.
- [`open_here(gt5)`](../../GT5/scripts/save_sync.py#L849): This install's game is open.
- [`after(gt5, pid=0, start=90.0, every=2.0, beat=BEAT)`](../../GT5/scripts/save_sync.py#L865): Says every few minutes that the game is open here, and syncs once it has closed.
- [`words(c)`](../../GT5/scripts/save_sync.py#L901): ------------------------------------------------------------------ asked without the launcher
- [`pick(title, lines)`](../../GT5/scripts/save_sync.py#L912): One of the lines, in the terminal or in a window; None: no answer, or nobody to ask.
- [`before(gt5)`](../../GT5/scripts/save_sync.py#L934): -\> 3: the player wants to wait, 4: the save isn't whole yet, else the game may start, whatever is wrong with the folder.
- [`folder_asked()`](../../GT5/scripts/save_sync.py#L956)
- [`setup(gt5)`](../../GT5/scripts/save_sync.py#L968)
- [`said(r)`](../../GT5/scripts/save_sync.py#L1002)
- [`main(argv=None)`](../../GT5/scripts/save_sync.py#L1010)

## save_tracker.py

[GT5/scripts/save\_tracker.py](../../GT5/scripts/save_tracker.py), 631 lines

Your car collection and your progress, read from the save: nothing is changed, so the game may be running.

Run it with the install's own Python, from the GT5 folder:

..\\venv\\Scripts\\python.exe scripts\\save\_tracker.py cars ..\\venv\\Scripts\\python.exe scripts\\save\_tracker.py cars --missing --find "skyline gt-r" ..\\venv\\Scripts\\python.exe scripts\\save\_tracker.py progress

Settings: `GT5_CAR_LIST`

- [`nice(label)`](../../GT5/scripts/save_tracker.py#L87): A car's label in words, as career\_tool.py writes it, without the "xx" of a car with no year.
- [`maker_name(label)`](../../GT5/scripts/save_tracker.py#L95)
- [`system_db(gt5, tid)`](../../GT5/scripts/save_tracker.py#L101): db\\system.db of this install, open in SQLite (se.Db).
- [`car_codes(gt5)`](../../GT5/scripts/save_tracker.py#L116): {label: number} from GT5\\mods\\car\_codes.txt, {} when it is not there (or can't be read).
- [`has_cols(d, table, cols)`](../../GT5/scripts/save_tracker.py#L132)
- [`prize_way(r)`](../../GT5/scripts/save_tracker.py#L139): A row of t\_event\_present as a way to get its car (or its gift list): {"how": "prize", "kind": ..., ...}.
- [`way_text(w)`](../../GT5/scripts/save_tracker.py#L174): A way to get a car, in words (the launcher writes its own, in the player's language).
- [`lot_days(gt5, tid, raw, spans, ver, rows, days)`](../../GT5/scripts/save_tracker.py#L220): {label: the first day (0 = today) of the next days it is in the used car lot, with its km, price, sold}.
- [`collection(a)`](../../GT5/scripts/save_tracker.py#L241): The cars command's answer: {"cars": \[...\], counts}, and the text.
- [`cmd_cars(a)`](../../GT5/scripts/save_tracker.py#L398)
- [`medals(results)`](../../GT5/scripts/save_tracker.py#L422): {gold, silver, bronze, other, none} of a list of results (-1 none; 0, 1, 2 the medals; more: a place after the podium, in races).
- [`progress(a)`](../../GT5/scripts/save_tracker.py#L433)
- [`trophy_text(t)`](../../GT5/scripts/save_tracker.py#L560)
- [`cmd_progress(a)`](../../GT5/scripts/save_tracker.py#L588)
- [`main()`](../../GT5/scripts/save_tracker.py#L595)

## scan_computed.py

[GT5/scripts/scan\_computed.py](../../GT5/scripts/scan_computed.py), 36 lines

List lifted `bctr`s that are computed jumps inside a function, not tail calls.

A tail call through an OPD reloads r2 first. One that doesn't is either a jump through a label table the lifter couldn't see, or a tail call through a plain code pointer.

## screendrive.py

[GT5/scripts/screendrive.py](../../GT5/scripts/screendrive.py), 389 lines

Follow gt5.exe's screen and press pad buttons when the expected menu is up.

screendrive.py --dir \<LD\_FRAME\_DUMP dir\> --pad logs/pad.txt \[--race\] \[--log file\] screendrive.py --check \<dir of old PNG frames\> shows which frames match each step screendrive.py --make-refs \<analysis dir\> cuts scripts/refs/\*.png from a good run

Each step waits for a crop of the screen to match its reference, presses, and moves on once the screen has left that state. Run with LD\_FRAME\_DUMP\_MS so frames keep coming in slow scenes. Dumps are read and deleted, keeping a PNG per step and one every --keep seconds, so a run leaves a record without filling the disk.

- [`thumb(img)`](../../GT5/scripts/screendrive.py#L45)
- [`orange(img, box)`](../../GT5/scripts/screendrive.py#L53)
- [`diff(img, step)`](../../GT5/scripts/screendrive.py#L59)
- [`make_refs(analysis)`](../../GT5/scripts/screendrive.py#L71)
- [`read_ppm(path)`](../../GT5/scripts/screendrive.py#L78)
- [`newest(dirname)`](../../GT5/scripts/screendrive.py#L95): The newest complete frame; older dumps are deleted.
- [`unsqueeze(img, widen, content_w=0)`](../../GT5/scripts/screendrive.py#L111): A run wider than 16:9 (PS3\_ASPECT, PS3\_WINDOW\_SIZE) has the game draw a wider picture with its menus as a 16:9 block in the middle. Cut that block out at 1280x720 so the references still match.
- [`stop_test_game()`](../../GT5/scripts/screendrive.py#L128): Stop only the test build (GT5uild\\gt5.exe here); a gt5.exe from anywhere else is the player's own game.
- [`press(pad, mask, polls)`](../../GT5/scripts/screendrive.py#L136)
- [`drive(a)`](../../GT5/scripts/screendrive.py#L141)
- [`check(dirname)`](../../GT5/scripts/screendrive.py#L344)

## seasonal.py

[GT5/scripts/seasonal.py](../../GT5/scripts/seasonal.py), 772 lines

GT5's Seasonal Events again, offline: packs of races written from the rules the original seasonal events had (2010-2014, online only, gone since the servers closed), one pack a week on a rota, your results kept on this PC, the pack's prize car as a gift in the save.

..\\venv\\Scripts\\python.exe scripts\\seasonal.py list ..\\venv\\Scripts\\python.exe scripts\\seasonal.py week ..\\venv\\Scripts\\python.exe scripts\\seasonal.py install classic-muscle-500 ..\\venv\\Scripts\\python.exe scripts\\seasonal.py results ..\\venv\\Scripts\\python.exe scripts\\seasonal.py mark classic-muscle-500 2 won ..\\venv\\Scripts\\python.exe scripts\\seasonal.py claim classic-muscle-500 ..\\venv\\Scripts\\python.exe scripts\\seasonal.py remove classic-muscle-500 ..\\venv\\Scripts\\python.exe scripts\\seasonal.py build my-pack.txt \[--out my-pack.json\]

- [`_word(v, key, line)`](../../GT5/scripts/seasonal.py#L92): ------------------------------------------------------------------ the pack's text
- [`_pairs(v, key, line)`](../../GT5/scripts/seasonal.py#L104): "max\_pp 500, tyres sports\_medium" -\> {"max\_pp": 500, "tyres": "sports\_medium"}; lists stay lists.
- [`parse(text)`](../../GT5/scripts/seasonal.py#L123): A pack's text -\> the pack (dict), checked through race\_maker's own checks.
- [`check(pack)`](../../GT5/scripts/seasonal.py#L177): A pack (from parse, or its JSON) checked: -\> the pack with "race" (race\_maker's normalized description).
- [`to_text(p)`](../../GT5/scripts/seasonal.py#L209): A pack back to its text (the launcher's 'save as a pack' and the round trip of the tests).
- [`pack_dir(gt5)`](../../GT5/scripts/seasonal.py#L244): ------------------------------------------------------------------ the packs here, the rota
- [`has_page(gt5)`](../../GT5/scripts/seasonal.py#L248): The game's own Seasonal Events page reads a folder: 2.x with the Master Mod.
- [`load_packs(gt5)`](../../GT5/scripts/seasonal.py#L254): {id: pack} of GT5\\seasonal\\\*.txt, with the page's own where the game has it, and \[(file, problem)\] for the ones that can't be read.
- [`week_of(day)`](../../GT5/scripts/seasonal.py#L280)
- [`week_pack(packs, day)`](../../GT5/scripts/seasonal.py#L284): (pack id, the week's Monday, the next Monday) of the rota for that day; None without packs.
- [`get_pack(gt5, pid)`](../../GT5/scripts/seasonal.py#L294)
- [`results_path(gt5)`](../../GT5/scripts/seasonal.py#L305): ------------------------------------------------------------------ results on this PC
- [`load_results(gt5)`](../../GT5/scripts/seasonal.py#L309)
- [`save_results(gt5, r)`](../../GT5/scripts/seasonal.py#L319)
- [`place_results(gt5, title)`](../../GT5/scripts/seasonal.py#L323): {place: {race: result}} of the save's t\_aspec\_race (result -1 = not done), or None.
- [`page_results(gt5, title)`](../../GT5/scripts/seasonal.py#L341): {event id: result} of the save's t\_seasonal\_event (the events of the game's own page; 0 = won), or {}.
- [`aspec_level(gt5, title)`](../../GT5/scripts/seasonal.py#L356)
- [`laps(gt5)`](../../GT5/scripts/seasonal.py#L366): \[(utc time text, ms, course code)\] of GT5\\laps\\laps.txt (the game writes it with GT5\_LAP\_POST).
- [`course_codes(gt5, title)`](../../GT5/scripts/seasonal.py#L385): {course code: (label, reverse)} from the save's course table.
- [`plan_places(n, place_list, level, taken)`](../../GT5/scripts/seasonal.py#L395): Group sizes for n races over the free, non-championship places open at this level: the fewest places, the lowest levels first. -\> \[place, ...\] (their race counts add up to n) or None.
- [`of_pack(pk, pid, others=())`](../../GT5/scripts/seasonal.py#L423): A race mod's "pack" belongs to pack pid: pid itself (one place) or pid-1, pid-2 ... (several places); not another pack's own id that happens to look like that (packs "gt" and "gt-500").
- [`install(gt5, pid, places_wanted=None, title=None, force=False)`](../../GT5/scripts/seasonal.py#L430)
- [`take_out(gt5, pid, others)`](../../GT5/scripts/seasonal.py#L507): A pack's race mods and My Game files. -\> what went.
- [`remove(gt5, pid, force=False, keep_results=False)`](../../GT5/scripts/seasonal.py#L522): Take a pack out: off the page, its mods, My Game files. -\> what went.
- [`status(gt5, title=None)`](../../GT5/scripts/seasonal.py#L536): Every pack put in: per race won or not, and the best lap on its track since the install.
- [`lap_text(ms)`](../../GT5/scripts/seasonal.py#L574)
- [`gt5_dir(a)`](../../GT5/scripts/seasonal.py#L582): ------------------------------------------------------------------ commands
- [`pack_summary(p, this_week='')`](../../GT5/scripts/seasonal.py#L586)
- [`cmd_list(a)`](../../GT5/scripts/seasonal.py#L596)
- [`cmd_week(a)`](../../GT5/scripts/seasonal.py#L609)
- [`cmd_show(a)`](../../GT5/scripts/seasonal.py#L622)
- [`cmd_build(a)`](../../GT5/scripts/seasonal.py#L641)
- [`cmd_install(a)`](../../GT5/scripts/seasonal.py#L650)
- [`cmd_remove(a)`](../../GT5/scripts/seasonal.py#L657)
- [`cmd_results(a)`](../../GT5/scripts/seasonal.py#L664)
- [`cmd_mark(a)`](../../GT5/scripts/seasonal.py#L678)
- [`cmd_claim(a)`](../../GT5/scripts/seasonal.py#L695)
- [`main(argv=None)`](../../GT5/scripts/seasonal.py#L725)

## seasonal_page.py

[GT5/scripts/seasonal\_page.py](../../GT5/scripts/seasonal_page.py), 506 lines

Events of your own on GT Mode's real Seasonal Events page, offline: a card per event with its picture and text, the races, prize money, trophies and stars kept in the save, a prize car for winning every race.

..\\venv\\Scripts\\python.exe scripts\\seasonal\_page.py add track-day-1 ..\\venv\\Scripts\\python.exe scripts\\seasonal\_page.py list ..\\venv\\Scripts\\python.exe scripts\\seasonal\_page.py remove track-day-1 ..\\venv\\Scripts\\python.exe scripts\\seasonal\_page.py setup

Settings: `GT5_MODS_STREAM`

- [`parse(text)`](../../GT5/scripts/seasonal_page.py#L78): A pack's text -\> (seasonal.py's pack, this page's own lines). seasonal.py reads and checks everything else.
- [`pack_file(gt5, name)`](../../GT5/scripts/seasonal_page.py#L106)
- [`read_picture(folder, name, what)`](../../GT5/scripts/seasonal_page.py#L117)
- [`plain_picture(w, h, title='')`](../../GT5/scripts/seasonal_page.py#L147): A dark picture with a red and white kerb along the bottom, and the title when there is one.
- [`race_id(number, race)`](../../GT5/scripts/seasonal_page.py#L195): The game's number for an event's race (its results in the save are kept under it).
- [`langs(text, tags)`](../../GT5/scripts/seasonal_page.py#L200)
- [`races_file(pack, page, number, version, test)`](../../GT5/scripts/seasonal_page.py#L204): event\_\<number\>.xml: one \<GameParameter\> per race, in race\_maker.py's layout, with its number, name and text.
- [`card(e, full)`](../../GT5/scripts/seasonal_page.py#L235): One event of event\_list.xml. full: the pictures by their whole path (the game's own page knows only that).
- [`folder(gt5)`](../../GT5/scripts/seasonal_page.py#L251): (USRDIR\\event\\gt5, the title, the game's version, the Master Mod's name or "").
- [`record(d)`](../../GT5/scripts/seasonal_page.py#L261)
- [`write_all(d, rec, full)`](../../GT5/scripts/seasonal_page.py#L271): event\_list.xml from the record. Somebody else's list is kept beside it, and comes back with the last event gone.
- [`number_for(pid, wanted, rec)`](../../GT5/scripts/seasonal_page.py#L290): The pack's event number: the one it has, its own line's, or one from its name (the same on every PC).
- [`prize_of(gt5, tid, car)`](../../GT5/scripts/seasonal_page.py#L306): The Special Car Coupon for that car, as the game's own list of gifts has it (None: it can't be read), and a note or None.
- [`mod_dir(gt5)`](../../GT5/scripts/seasonal_page.py#L320): ------------------------------------------------------------------ the page's script (a game without the Master Mod)
- [`script_state(gt5, tid, version, mm)`](../../GT5/scripts/seasonal_page.py#L324): "" when the page reads the folder, else what to do. Our script over the Master Mod's own would undo the mod's.
- [`dump_script(gt5)`](../../GT5/scripts/seasonal_page.py#L340): The game's own gtmode.adc, written by the game itself (GT5\_MODS\_FETCH) at a start.
- [`setup(gt5, script=None, off=False, force=False)`](../../GT5/scripts/seasonal_page.py#L356)
- [`add(gt5, name, test=False, force=False)`](../../GT5/scripts/seasonal_page.py#L387): ------------------------------------------------------------------ add, remove, list
- [`drop_files(d, n)`](../../GT5/scripts/seasonal_page.py#L429)
- [`take_off(gt5, pid)`](../../GT5/scripts/seasonal_page.py#L436): A pack off the page. -\> \[its title\], or \[\] when it isn't on it.
- [`remove(gt5, pid, force=False)`](../../GT5/scripts/seasonal_page.py#L451)
- [`show(gt5)`](../../GT5/scripts/seasonal_page.py#L460)
- [`main(argv=None)`](../../GT5/scripts/seasonal_page.py#L471)

## seasonal_page_script.py

[GT5/scripts/seasonal\_page\_script.py](../../GT5/scripts/seasonal_page_script.py), 149 lines

GT Mode's Seasonal Events page without the game's servers, for a game without the GT5 Master Mod (whose own page reads the same folder already). seasonal\_page.py setup uses this; by hand:

seasonal\_page\_script.py \<gtmode.adc of your own game\> \<the changed gtmode.adc to write\>

Three small changes in the page's script, made on the player's own copy (nothing of the game is in this file, and the changed script stays on the player's PC: it is the game's): 1. the flag in GT Mode opens the page without a sign-in, 2. the list of events is USRDIR/event/gt5/event\_list.xml, 3. an event's races are USRDIR/event/gt5/event\_\<id\>.xml. The number of steps in each function stays the same, so every jump in it still goes where it went. A script that is not as expected (another release, a mod of its own) is refused and nothing is written. Tried on North America 2.11 only.

- [`number(b, i)`](../../GT5/scripts/seasonal_page_script.py#L27)
- [`packed(v)`](../../GT5/scripts/seasonal_page_script.py#L35)
- [`Script.__init__(self, data)`](../../GT5/scripts/seasonal_page_script.py#L42)
- [`Script.name(self, text, new=False)`](../../GT5/scripts/seasonal_page_script.py#L56)
- [`Script.bytes(self)`](../../GT5/scripts/seasonal_page_script.py#L63)
- [`Script.var(self, slot, *parts)`](../../GT5/scripts/seasonal_page_script.py#L67): the steps, without the line number in front of each
- [`Script.to(self, slot, part)`](../../GT5/scripts/seasonal_page_script.py#L68)
- [`Script.attr(self, part)`](../../GT5/scripts/seasonal_page_script.py#L69)
- [`Script.attr_to(self, part)`](../../GT5/scripts/seasonal_page_script.py#L70)
- [`Script.text(self, t, new=False)`](../../GT5/scripts/seasonal_page_script.py#L71)
- [`Script.op(self, o)`](../../GT5/scripts/seasonal_page_script.py#L72)
- [`Script.un(self, o)`](../../GT5/scripts/seasonal_page_script.py#L73)
- [`u(op, v)`](../../GT5/scripts/seasonal_page_script.py#L76)
- [`find(s, steps, what)`](../../GT5/scripts/seasonal_page_script.py#L84)
- [`put(s, old, new, what)`](../../GT5/scripts/seasonal_page_script.py#L91)
- [`change(data)`](../../GT5/scripts/seasonal_page_script.py#L97)

## setjmp_patch.py

[GT5/scripts/setjmp\_patch.py](../../GT5/scripts/setjmp_patch.py), 189 lines

Make guest setjmp/longjmp transfer control instead of returning.

Adapted from the GT5 Prologue port (sp00nznet/GT5P). ppu\_lifter emits longjmp's final `blr` as `return;`, so the lifted longjmp restores the guest register file and then returns to its own caller rather than to the setjmp site.

Two edits, both in generated/:

\* every call site of the guest setjmp gets a real host setjmp wrapped around it, so the landing point is a live frame on the host stack; \* the guest longjmp keeps its original body -- which is what restores the guest registers -- and then fires the host longjmp.

Run after every re-lift; generated/ is rebuilt wholesale.

GT5 addresses, found by scripts/find\_setjmp.py and show\_jmp.py: both routines open with addi r3,r3,15; setjmp has 2 bl callers, longjmp has 3.

python scripts/setjmp\_patch.py

- [`call_re()`](../../GT5/scripts/setjmp_patch.py#L84)
- [`find_stubs(chunks)`](../../GT5/scripts/setjmp_patch.py#L89): TOC stubs in front of setjmp: tiny functions saving r2 and tail-branching to it.
- [`patch_call_sites(text)`](../../GT5/scripts/setjmp_patch.py#L100): Put a host setjmp in the frame that calls the guest setjmp. setjmp has to appear lexically in the frame that will be jumped back into, so this cannot live behind a helper -- it is expanded at each site.
- [`guard_callers(text, names)`](../../GT5/scripts/setjmp_patch.py#L116): Restore the buffer stack depth when a setjmp-calling function returns. Without this a buffer stays armed after its frame is gone, and a later longjmp would jump into a dead frame.
- [`main()`](../../GT5/scripts/setjmp_patch.py#L139)

## settings_check.py

[GT5/scripts/settings\_check.py](../../GT5/scripts/settings_check.py), 101 lines

Fails (exit 1) when the settings and the code have drifted apart.

1. A switch is in the code (read by the game or the runtime, the launcher, play.bat, the build scripts) but in neither GT5/config/settings.toml nor GT5/config/settings\_known.txt. Fix: put it in settings.toml (place = "none" when no player needs it) or, for a tester's switch, in settings\_known.txt. 2. A key in settings\_known.txt or settings.toml is no longer found anywhere: take it out. 3. A key is in both files: settings.toml wins, take it out of settings\_known.txt. 4. A file made from settings.toml is out of step with it (settings\_gen.py --check).

- [`read_known(path=KNOWN)`](../../GT5/scripts/settings_check.py#L28)
- [`write_known(found, reg_keys, path=KNOWN)`](../../GT5/scripts/settings_check.py#L41)
- [`main()`](../../GT5/scripts/settings_check.py#L55)

## settings_gen.py

[GT5/scripts/settings\_gen.py](../../GT5/scripts/settings_gen.py), 500 lines

Makes every copy of the settings from the one list, GT5/config/settings.toml, and its texts, GT5/config/settings\_text.txt.

python GT5/scripts/settings\_gen.py \[--runtime DIR\] write the files below python GT5/scripts/settings\_gen.py --check \[--runtime DIR\] change nothing; exit 1 when one isn't what the list makes

share\_docs/launcher/app/SettingsTable.cs the launcher's rows GT5/src/menu/gt5\_menu\_list.h the F1 menu's rows share\_docs/docs/SETTINGS.md its tables, between the two marks runtime/settings/gt5\_settings\_table.h the game's list of keys (in the runtime's tree)

What the fields of the list mean stands at its top. Needs Python 3.11 or newer (tomllib).

- [`need(cond, msg)`](../../GT5/scripts/settings_gen.py#L44)
- [`load_texts(path=TEXTS)`](../../GT5/scripts/settings_gen.py#L51): English text -\> its eight columns.
- [`split_when(text, where)`](../../GT5/scripts/settings_gen.py#L65)
- [`value_of(v, in_menu, where)`](../../GT5/scripts/settings_gen.py#L75): A value of the list, however it was written, with all its fields.
- [`load(path=REGISTRY, texts=TEXTS)`](../../GT5/scripts/settings_gen.py#L89): The list, checked, each setting with every field filled in; its rows in the order of the file.
- [`rows(reg, f1)`](../../GT5/scripts/settings_gen.py#L174): The rows of a menu in its order: the three pages, then All group by group, then the parts of a row.
- [`columns(reg, text)`](../../GT5/scripts/settings_gen.py#L185): Its eight columns, "" where it is as in English.
- [`num(x)`](../../GT5/scripts/settings_gen.py#L192)
- [`lit(s)`](../../GT5/scripts/settings_gen.py#L196)
- [`launcher_table(reg)`](../../GT5/scripts/settings_gen.py#L202)
- [`c_lit(s)`](../../GT5/scripts/settings_gen.py#L292)
- [`menu_list(reg)`](../../GT5/scripts/settings_gen.py#L296)
- [`runtime_table(reg)`](../../GT5/scripts/settings_gen.py#L342)
- [`doc_values(s)`](../../GT5/scripts/settings_gen.py#L387): What a setting takes, for the third column.
- [`doc_tables(reg)`](../../GT5/scripts/settings_gen.py#L418): The menus' rows page by page, then what no menu has.
- [`doc_file(reg)`](../../GT5/scripts/settings_gen.py#L441)
- [`outputs(reg, runtime=None)`](../../GT5/scripts/settings_gen.py#L451): path -\> text, for everything the list makes.
- [`run(reg, write=True, runtime=None)`](../../GT5/scripts/settings_gen.py#L459): Writes the files that differ; returns their names.
- [`main()`](../../GT5/scripts/settings_gen.py#L478)

## settings_inventory.py

[GT5/scripts/settings\_inventory.py](../../GT5/scripts/settings_inventory.py), 853 lines

Every switch of GT5 Recomp (an environment variable: PS3\_\*, LD\_\*, GT5\_\*, PAD\_\*, ...), where the code reads it and where a player can see it.

Settings: `GT5_FREECAM`, `GT5_HUD_HIDDEN`, `LD_FRAMEGEN_MULT`

- [`read(path)`](../../GT5/scripts/settings_inventory.py#L67)
- [`rel(path, root, tag)`](../../GT5/scripts/settings_inventory.py#L72)
- [`strip_comments(src)`](../../GT5/scripts/settings_inventory.py#L79): C/C++/C\# source with comments blanked (line numbers kept), strings left as they are.
- [`unquote(lit)`](../../GT5/scripts/settings_inventory.py#L103)
- [`Tok.__init__(self, k, v, line)`](../../GT5/scripts/settings_inventory.py#L125)
- [`Tok.__eq__(self, other)`](../../GT5/scripts/settings_inventory.py#L128)
- [`Tok.__repr__(self)`](../../GT5/scripts/settings_inventory.py#L131)
- [`tokens(src, join_c_strings)`](../../GT5/scripts/settings_inventory.py#L135): Tokens of C, C++ or C\#: S = string (decoded), W = word or number (a.b kept as one), P = one character.
- [`group(toks, i)`](../../GT5/scripts/settings_inventory.py#L164): toks\[i\] opens a bracket: (elements split at top-level commas, each a list of tokens, the index after it).
- [`strval(elem)`](../../GT5/scripts/settings_inventory.py#L186): An element that is one string (or "a" + "b"): its text; NULL / null: None; else the tokens as text.
- [`num(elem)`](../../GT5/scripts/settings_inventory.py#L197)
- [`preprocess(src)`](../../GT5/scripts/settings_inventory.py#L209)
- [`renderer_of(relpath)`](../../GT5/scripts/settings_inventory.py#L255)
- [`role_of(relpath)`](../../GT5/scripts/settings_inventory.py#L266): ui: the menu's own reads (to show a row); registry: the settings registry; else a consumer.
- [`code_files(root, subdirs)`](../../GT5/scripts/settings_inventory.py#L275)
- [`parse_of(fn, window)`](../../GT5/scripts/settings_inventory.py#L292)
- [`default_of(fn, arg, window)`](../../GT5/scripts/settings_inventory.py#L309)
- [`scan_code(files, root, tag, keys)`](../../GT5/scripts/settings_inventory.py#L318)
- [`new_key()`](../../GT5/scripts/settings_inventory.py#L361)
- [`scan_launcher(folder, keys, tag_root)`](../../GT5/scripts/settings_inventory.py#L368): The rows are the ones in settings.toml (settings\_gen.py writes the launcher's table from it); the code is read for every other use of a switch and for the launcher's own environment.
- [`string_array(src, name)`](../../GT5/scripts/settings_inventory.py#L394)
- [`menu_choice_arrays(toks)`](../../GT5/scripts/settings_inventory.py#L406)
- [`menu_defs(path, root, tag)`](../../GT5/scripts/settings_inventory.py#L423)
- [`scan_menu(rt_root, dev_root, keys)`](../../GT5/scripts/settings_inventory.py#L448): The registry's table (made from GT5/config/settings.toml, whose names and places the rows get).
- [`readme_keys(text)`](../../GT5/scripts/settings_inventory.py#L488)
- [`scan_readme(path, keys, tag)`](../../GT5/scripts/settings_inventory.py#L502)
- [`scan_playbat(path, keys, tag)`](../../GT5/scripts/settings_inventory.py#L525)
- [`scan_shell(path, keys, tag)`](../../GT5/scripts/settings_inventory.py#L544)
- [`scan_scripts(paths, root, keys)`](../../GT5/scripts/settings_inventory.py#L560): $env:X (PowerShell), %X% (cmd), ${X} / $X (sh), $ENV{X} (CMake): "read" or "write" (an assignment).
- [`read_lang(path)`](../../GT5/scripts/settings_inventory.py#L579)
- [`needs_translation(text)`](../../GT5/scripts/settings_inventory.py#L594)
- [`check_translations(keys, langs)`](../../GT5/scripts/settings_inventory.py#L599)
- [`consumers_of(k)`](../../GT5/scripts/settings_inventory.py#L625): Code that acts on the value: reader calls outside the menu's drawing and the registry, then keys named in a table of a file that acts on settings (indirect), then scripts that read it.
- [`summarize(key, k)`](../../GT5/scripts/settings_inventory.py#L635)
- [`md_escape(s)`](../../GT5/scripts/settings_inventory.py#L661)
- [`first(lst, n=1)`](../../GT5/scripts/settings_inventory.py#L665)
- [`write_md(keys, out, meta)`](../../GT5/scripts/settings_inventory.py#L669)
- [`find_runtime(given=None)`](../../GT5/scripts/settings_inventory.py#L759)
- [`main()`](../../GT5/scripts/settings_inventory.py#L767)
- [`collect(runtime=None, playbat=None)`](../../GT5/scripts/settings_inventory.py#L784): Every switch: {key: facts}, the README's wildcard rows, and where the facts came from.

## shaderdiff.py

[GT5/scripts/shaderdiff.py](../../GT5/scripts/shaderdiff.py), 67 lines

Why does a shader miss the disk cache? shaderdiff.py \<minutes\> \[count\]

Takes files written in the last \<minutes\>, finds the older file whose HLSL is closest, and prints the lines that differ. If the same text comes back with small changes, something run-specific has got into the text.

- [`source(path)`](../../GT5/scripts/shaderdiff.py#L22)

## shaderkeys.py

[GT5/scripts/shaderkeys.py](../../GT5/scripts/shaderkeys.py), 281 lines

The made-ahead lists by program (rsx\_shader\_prep.inc): look at them, merge players' lists, make the one that ships with the port.

A record names one pipeline by its two programs' keys (hashes of their own bytes) and every input of their translation; it holds no game code or data. A player's game writes them to GT5\\scratch\\shader\_keys\\shader\_keys.lst; the old launcher's "Save logs for a report" wrote the same records as base64 text (gt5-shader-keys.txt), which this reads too.

- [`fnv1a(data, h=FNV_OFF)`](../../GT5/scripts/shaderkeys.py#L54)
- [`from_v1(b)`](../../GT5/scripts/shaderkeys.py#L60): A version-1 record (496 bytes) as version 2: any settings, no release (as the game reads it).
- [`valid(b)`](../../GT5/scripts/shaderkeys.py#L75)
- [`read_records(path)`](../../GT5/scripts/shaderkeys.py#L82): Records (version 2, converted from version 1 when need be) from a binary list or the launcher's base64 text; (records, damaged, version-1 count).
- [`rec_id(b)`](../../GT5/scripts/shaderkeys.py#L120)
- [`fields(b)`](../../GT5/scripts/shaderkeys.py#L124)
- [`release_of(b)`](../../GT5/scripts/shaderkeys.py#L138)
- [`release_name(rel)`](../../GT5/scripts/shaderkeys.py#L143)
- [`parse_releases(args)`](../../GT5/scripts/shaderkeys.py#L148)
- [`merge(paths, releases=None, strict=False, min_version=VERSION)`](../../GT5/scripts/shaderkeys.py#L156)
- [`cmd_stats(a)`](../../GT5/scripts/shaderkeys.py#L186)
- [`cmd_releases(a)`](../../GT5/scripts/shaderkeys.py#L219)
- [`write_list(path, recs)`](../../GT5/scripts/shaderkeys.py#L226)
- [`drop_words(d)`](../../GT5/scripts/shaderkeys.py#L235)
- [`cmd_merge(a)`](../../GT5/scripts/shaderkeys.py#L239)
- [`cmd_ship(a)`](../../GT5/scripts/shaderkeys.py#L245)
- [`cmd_text(a)`](../../GT5/scripts/shaderkeys.py#L253)
- [`main()`](../../GT5/scripts/shaderkeys.py#L261)

## shadowinfo.py

[GT5/scripts/shadowinfo.py](../../GT5/scripts/shadowinfo.py), 22 lines

What draws into the shadow map in a capture: shadowinfo.py \<csv\> \[frame\]

## sheet.py

[GT5/scripts/sheet.py](../../GT5/scripts/sheet.py), 19 lines

Contact sheet of frame dumps: sheet.py \<dir\> \<out.png\> \[--every N\] \[--from K\] \[--max M\] \[--cols C\]

- [`arg(n, d)`](../../GT5/scripts/sheet.py#L4)

## show_jmp.py

[GT5/scripts/show\_jmp.py](../../GT5/scripts/show_jmp.py), 41 lines

Dump the setjmp/longjmp region and every bl into the entry points it finds.

- [`callers(target)`](../../GT5/scripts/show_jmp.py#L26)

## showfn.py

[GT5/scripts/showfn.py](../../GT5/scripts/showfn.py), 36 lines

Print lifted functions by address, without the noise: showfn.py 00010230 000105A8 \[--max N\]

## smaa_spirv.py

[GT5/scripts/smaa\_spirv.py](../../GT5/scripts/smaa_spirv.py), 78 lines

GT5/src/aa/gt5\_smaa\_spirv.h from GT5/src/aa/smaa\_vk.hlsl and third\_party/smaa/SMAA.hlsl: SMAA's three compute passes as SPIR-V words, for the Vulkan renderer (gt5\_smaa\_vk.cpp). Run after a change of either; needs dxc and spirv-val from the Vulkan SDK (VULKAN\_SDK, or --sdk). --check: compile and compare only (1 when the header is not what the sources make).

python GT5/scripts/smaa\_spirv.py \[--sdk C:/VulkanSDK/1.4.363.0\] \[--smaa \<folder of SMAA.hlsl\>\] \[--check\]

- [`source_hash(smaa)`](../../GT5/scripts/smaa_spirv.py#L23)
- [`compile_pass(sdk, smaa, name, out, own)`](../../GT5/scripts/smaa_spirv.py#L31)
- [`main()`](../../GT5/scripts/smaa_spirv.py#L44)

## spu_jobs_from_eboot.py

[GT5/scripts/spu\_jobs\_from\_eboot.py](../../GT5/scripts/spu_jobs_from_eboot.py), 258 lines

Find GT5's SPU job images in this copy's EBOOT, for lift\_spu\_jobs.py to compile.

GT5 hands most of its SPU work (physics, sound, graphics set-up) to SPURS as raw job images stored inside EBOOT.elf. Each one is written to analysis/spu\_miss under the name the runtime would have dumped it with, the fingerprint the runtime registers it by (FNV-1a of its bytes). lift\_spu\_jobs.py then lifts them to C, and the build compiles them in.

- [`job_entry_header(b)`](../../GT5/scripts/spu_jobs_from_eboot.py#L70): The 32 bytes after the identifier of a SPURS job binary: two entry stubs (the same instruction word, each followed by a relative branch), then 16 zero bytes. A policy module has its own code there.
- [`fingerprint(blob)`](../../GT5/scripts/spu_jobs_from_eboot.py#L77): The runtime's fingerprint of an image (spu\_workload.c spu\_workload\_fingerprint: FNV-1a 64).
- [`loaded_segments(data)`](../../GT5/scripts/spu_jobs_from_eboot.py#L85): (file offset, address, size) of each loaded segment with bytes in the file.
- [`candidates(data, segs)`](../../GT5/scripts/spu_jobs_from_eboot.py#L97): Every SPURS job binary / policy module start: {address: (file offset, "job" \| "pm")}.
- [`references(data, segs, addrs)`](../../GT5/scripts/spu_jobs_from_eboot.py#L111): {address: (sizes stated next to it, times it is pointed at at all)} over the loaded segments.
- [`listed_size(data, o, known)`](../../GT5/scripts/spu_jobs_from_eboot.py#L131): The size the known list has for the image at this file offset, or None.
- [`sizes_from_table(data, segs, cands, jobs, listed)`](../../GT5/scripts/spu_jobs_from_eboot.py#L139): Sizes of job binaries the game states away from their address: {address: size}. The sound library's jobs (two or three, one after the other in the EBOOT) have only their address in its job table
- [`main()`](../../GT5/scripts/spu_jobs_from_eboot.py#L177)

## spu_more_entries.py

[GT5/scripts/spu\_more\_entries.py](../../GT5/scripts/spu_more_entries.py), 109 lines

Translate a few SPU jobs once more, with the functions scripts/spu\_more\_entries.txt names.

python GT5/scripts/spu\_more\_entries.py CMake runs it before every configuration; nothing to do is a matter of milliseconds

spu\_static\_entries.txt is part of the fingerprint (lift\_stamp.py) that says whether the game has to be translated again: a line more there, and every PC translates all of it at the next update. These functions are a small part of nine jobs. So they have a list of their own, and only the jobs in it are translated again, after the translation that is there. spu/jobs/\<job\>\_more.txt says what was done and to which files: a new translation of the game makes the files new, and this runs again.

Whatever goes wrong, the job stays as it was (the interpreter then runs those functions, as before) and the build goes on.

- [`wanted()`](../../GT5/scripts/spu_more_entries.py#L30)
- [`mark(name, addrs, folder)`](../../GT5/scripts/spu_more_entries.py#L39)
- [`put_in(files, folder)`](../../GT5/scripts/spu_more_entries.py#L46): All of a job's files or none: a file that is held (a virus scanner) must not leave new code beside old.
- [`main()`](../../GT5/scripts/spu_more_entries.py#L60)

## spu_native_patch.py

[GT5/scripts/spu\_native\_patch.py](../../GT5/scripts/spu_native_patch.py), 1704 lines

Switch hand-written native functions in for lifted SPU functions, and take a lifted job image's branches to its own entries directly, at build time (no re-lift).

spu\_native\_patch.py \<lifted spu\_recomp.c\> \<patched copy\> \<image\> \[\<natives list\>...\] \[--direct-bi \<spu\_jobs.c\>\] \[--dead-stores\] \[--return-stores \<spu\_jumps.txt\> \<folder with the programs\> \[--poison\]\]

GT5/src/native/natives.txt lists the replacements, one a line:

\<image\> \<address\> \<native symbol or -\> \<source file\> \[pure\] \[hooked\]

In the log: `[spu-native]`

- [`image_info(jobs_c, image)`](../../GT5/scripts/spu_native_patch.py#L94): (image id, kind, lsa, size, policy module) from src/gen/spu\_jobs.c, or None when the image gets no direct branches. The policy module is the image registered with its entry at 0xA00 (the WWS job manager).
- [`transform_irq_fallback(text)`](../../GT5/scripts/spu_native_patch.py#L114): static2\_spu: the lift's resolved branches that go to the dispatcher whenever an interrupt's registers are saved (`ctx->pc = K; if (ctx->irq_saved) {`) do so only where the dispatcher's interrupt-return check acts
- [`transform_fill_loops(text)`](../../GT5/scripts/spu_native_patch.py#L203): The car job w018CAD00 clears its block of 1280 bytes a word at a time, each pass waiting for the quadword the pass before stored: 4 % of a job. All passes but the last are done at once (gt5\_fill\_words)
- [`_loop(at, *lines)`](../../GT5/scripts/spu_native_patch.py#L239): the pattern of a label (its address as the group `at`) and the lines behind it; `lines[0]` gets the group `body`
- [`_add_helper(text, helper)`](../../GT5/scripts/spu_native_patch.py#L245): the C text in front of the image's first function (behind the includes), or None
- [`transform_divisions(text)`](../../GT5/scripts/spu_native_patch.py#L301): The clean-up job w01642000 (2.01 on: w017AD080) divides 18 times a job by GCC's 64-bit routine, 61 passes each: 9 % of a job. All passes but the last two are done in two host registers
- [`_is_put_wait(text, name)`](../../GT5/scripts/spu_native_patch.py#L366): is this function the SDK's "transfer and wait": r3 lsa, r4 ea, r5 size, r6 tag, r7 command, interrupts off meanwhile?
- [`transform_put_words(text)`](../../GT5/scripts/spu_native_patch.py#L383): The clean-up job w01642000 (2.01 on: w017AD080) copies a block of 4 KB to main memory with a thousand PUTs of four bytes, each through a stack slot and each waited for: 30 % of a job.
- [`transform_irq_tests(text)`](../../GT5/scripts/spu_native_patch.py#L434): The lift tests for a pending interrupt at every label. An interrupt comes whenever another processor's write or the clock brings it, so where exactly a straight piece of code takes it says nothing, but every label with ...
- [`_wl_body(text)`](../../GT5/scripts/spu_native_patch.py#L517): the statements \[name set or None, the rest\] of a loop's text, or \_No
- [`_wl_loop(body, cond, op, name)`](../../GT5/scripts/spu_native_patch.py#L546): the C function that does all passes but the last of this loop, and its call; or \_No
- [`transform_word_loops(text, why=None)`](../../GT5/scripts/spu_native_patch.py#L748): A loop of one block that writes words into quadwords runs all its passes but the last in a copy of itself where such a write is a 4-byte store (gt5\_wl\_stw) and not a quadword loaded, changed and stored, and a word ...
- [`transform_direct_bi(text, image, info)`](../../GT5/scripts/spu_native_patch.py#L795)
- [`_close(s, i, a, b)`](../../GT5/scripts/spu_native_patch.py#L929)
- [`_Func.__init__(self, s, i, end)`](../../GT5/scripts/spu_native_patch.py#L946)
- [`_Func.new(self)`](../../GT5/scripts/spu_native_patch.py#L958)
- [`_Func.skip(self)`](../../GT5/scripts/spu_native_patch.py#L962)
- [`_Func.term(self, what)`](../../GT5/scripts/spu_native_patch.py#L969)
- [`_Func.stmt(self)`](../../GT5/scripts/spu_native_patch.py#L973)
- [`_Func.expr(self, t, i)`](../../GT5/scripts/spu_native_patch.py#L1068)
- [`transform_dead_stores(text, image)`](../../GT5/scripts/spu_native_patch.py#L1083): (text without the register stores nothing reads, how many there were, how many went, functions not understood)
- [`_RFunc.site(self, i)`](../../GT5/scripts/spu_native_patch.py#L1208)
- [`_RFunc.stmt(self)`](../../GT5/scripts/spu_native_patch.py#L1216)
- [`_RFunc.term(self, what)`](../../GT5/scripts/spu_native_patch.py#L1260)
- [`_RFunc.expr(self, t, i)`](../../GT5/scripts/spu_native_patch.py#L1265)
- [`_places(funcs)`](../../GT5/scripts/spu_native_patch.py#L1283): a short name for the set of addresses that have a function of their own in a lifted text
- [`_jump_facts(image, listing, programs, text)`](../../GT5/scripts/spu_native_patch.py#L1289): What src/native/spu\_jumps.txt knows about this program (programs/\<image\>.bin, found by its content; another version of the game may have it under another name) as it was lifted into these functions, or None: {"words"
- [`_program(text, image)`](../../GT5/scripts/spu_native_patch.py#L1342): the lifted functions of an image: name -\> \_RFunc
- [`_return_stores(funcs, facts)`](../../GT5/scripts/spu_native_patch.py#L1353): (per function: registers it reads itself, those and the ones it leaves alone on some way to its return, registers read after its return; and the stores nobody reads: (start, end, register))
- [`transform_return_stores(text, image, facts, poison=False)`](../../GT5/scripts/spu_native_patch.py#L1524): (text, stores left out). transform\_dead\_stores has to take a jump or call through a register and every return for a reader of all registers.
- [`transform_job_call(text)`](../../GT5/scripts/spu_native_patch.py#L1545): The WWS job manager calls its jobs at one place (`bisl r0,r5` at 0x327C, back at 0x3280). Just before, its registers are kept (spu\_job\_call\_save), and where it runs on, that is over (spu\_job\_call\_done)
- [`_or_as_it_was(transform, text, done, nothing=0)`](../../GT5/scripts/spu_native_patch.py#L1557): a transform that only makes the code faster: when it trips over a text it does not know, the text stays as it was
- [`main()`](../../GT5/scripts/spu_native_patch.py#L1566)
- [`write_if_changed(dst, text)`](../../GT5/scripts/spu_native_patch.py#L1672): Write the copy only when its text changed, and whole: a new file beside it, then renamed over it. The copy unchanged keeps its time, so the build (restat) leaves its object alone

## spuregs.py

[GT5/scripts/spuregs.py](../../GT5/scripts/spuregs.py), 109 lines

SPU state of a running gt5.exe, from outside: spuregs.py \[--name "spurs pm"\] \[--reg a,b,c\] \[--ls hexaddr,hexlen\]

Finds each host thread's spu\_context by scanning its stack for a pointer whose `ls` field points at its own ls\_store, then prints image, pc, link register and the MFC staging registers.

- [`opt(name, default=None)`](../../GT5/scripts/spuregs.py#L15)
- [`read(addr, n)`](../../GT5/scripts/spuregs.py#L48)

## stacksnap.ps1

[GT5/scripts/stacksnap.ps1](../../GT5/scripts/stacksnap.ps1), 12 lines

Short muted run with snapshots of every guest thread's stack: stacksnap.ps1 -Tag ss -At 35 -Seconds 60 -Blocks 1

## stacksum.py

[GT5/scripts/stacksum.py](../../GT5/scripts/stacksum.py), 42 lines

Add up host call stacks of a running gt5.exe: stacksum.py \[samples\] \[gap s\] \[--name text\]

Runs hoststack.py repeatedly and, for each kind of thread, counts where it was: the ntdll leaf it sat in and the first frame above ntdll. Shows whether "ntdll time" is idle waiting or contention on a lock.

## steam_add.py

[GT5/scripts/steam\_add.py](../../GT5/scripts/steam_add.py), 419 lines

Puts the port into Steam's list of games, with its own pictures, and takes it out again.

python steam\_add.py add\|remove\|status \[--steam \<Steam's folder\>\] \[--json\]

On Windows the launcher goes in; on Linux the game (play.sh), through distrobox when this runs in such a box.

Steam keeps the games of other shops in userdata/\<account\>/config/shortcuts.vdf, one file for every account of this PC, and their pictures in config/grid beside it. Every other entry stays byte for byte as it is (checked before the file is written; only the number in front of an entry moves when one before it goes). The file before is kept beside it as shortcuts.gt5-backup.vdf. Steam reads the file when it starts and writes it from memory while it runs, so nothing is done while it runs.

- [`Fail.__init__(self, why, text)`](../../GT5/scripts/steam_add.py#L32)
- [`Entry.__init__(self, at, key, body)`](../../GT5/scripts/steam_add.py#L44)
- [`Entry.get(self, name, other='')`](../../GT5/scripts/steam_add.py#L47)
- [`word(d, i)`](../../GT5/scripts/steam_add.py#L51)
- [`fields(d, i, has)`](../../GT5/scripts/steam_add.py#L56): The fields from i on to the end of this level: where it ends. has: name -\> (type, first byte, after the last, value).
- [`read(d)`](../../GT5/scripts/steam_add.py#L78): The entries, and where the next one would go. Nothing but a whole list counts: Fail.
- [`made(app, me)`](../../GT5/scripts/steam_add.py#L101): A new entry as Steam writes one, without its number.
- [`number(e)`](../../GT5/scripts/steam_add.py#L111): The number Steam knows an entry by, and its pictures: written in it, or (older ones) made from its program and name.
- [`with_us(d, me, icon)`](../../GT5/scripts/steam_add.py#L116): The file with this install in it: (bytes, its number). icon(number): where its icon will be.
- [`without_us(d, me)`](../../GT5/scripts/steam_add.py#L142): The file without it: (bytes, the numbers it had).
- [`same(was, now, me)`](../../GT5/scripts/steam_add.py#L158): Everything but this install's entry is as it was (one from a folder that is gone may have become it).
- [`plain(p)`](../../GT5/scripts/steam_add.py#L166): ------------------------------------------------------------------ this install
- [`here(root)`](../../GT5/scripts/steam_add.py#L170): What goes into the list, and how it is known again: "is" this install, "was" one whose folder is gone.
- [`on_linux(gt5, box, home, there)`](../../GT5/scripts/steam_add.py#L188): The game itself. In a distrobox (box: its name) Steam, outside, has to go through distrobox-enter; /run/host is the outside.
- [`starts(e)`](../../GT5/scripts/steam_add.py#L201): The play.sh an entry starts, however the player wrote it down.
- [`steams(given=None)`](../../GT5/scripts/steam_add.py#L208): The folders of Steam on this PC. (Not Flatpak's or Snap's on Linux: they can't start a program outside their box.)
- [`accounts(folders)`](../../GT5/scripts/steam_add.py#L230)
- [`in_proc(proc)`](../../GT5/scripts/steam_add.py#L235)
- [`running(folders)`](../../GT5/scripts/steam_add.py#L243)
- [`put(path, data)`](../../GT5/scripts/steam_add.py#L278): The whole file or none of it.
- [`bytes_of(path)`](../../GT5/scripts/steam_add.py#L295)
- [`pictures(root)`](../../GT5/scripts/steam_add.py#L302)
- [`pictures_in(grid, app, pics)`](../../GT5/scripts/steam_add.py#L310): Ours, where the player has none of their own. What was put there.
- [`pictures_out(paths, pics)`](../../GT5/scripts/steam_add.py#L328)
- [`write(f, was, now, me)`](../../GT5/scripts/steam_add.py#L336)
- [`change(root, folders, add, me=None)`](../../GT5/scripts/steam_add.py#L346)
- [`one(config, me, pics, add)`](../../GT5/scripts/steam_add.py#L366): One account's list and pictures.
- [`status(root, folders, me=None)`](../../GT5/scripts/steam_add.py#L383): state: none (no Steam, or no account), off, part (not in every account's list), on.
- [`main(argv=None)`](../../GT5/scripts/steam_add.py#L395)

## stress.ps1

[GT5/scripts/stress.ps1](../../GT5/scripts/stress.ps1), 17 lines

Run the route to a race several times and report which runs got there. stress.ps1 -Prefix s -Count 5 \[-Seconds 260\] A run that hasn't reached the race by -Seconds counts as stuck; its logs stay as logs\\\<Prefix\>\<n\>.\*

## strs.py

[GT5/scripts/strs.py](../../GT5/scripts/strs.py), 19 lines

Print strings from the ELF that match regexes, with their guest address (rodata maps file off + 0x10000).

## test_linux_check.py

[GT5/scripts/test\_linux\_check.py](../../GT5/scripts/test_linux_check.py), 300 lines

Tests for linux\_check.py: small made-up dev and runtime trees, each with one kind of Linux build break seen before (the generated name table asking for a Windows-only cell\* helper, as \#112 and v0.1.248; a new src file in neither the Linux list nor $notOnLinux, as \#97; a Windows header where Linux compiles it), and the same tree mended.

python GT5/scripts/test\_linux\_check.py

- [`write(root, rel, text)`](../../GT5/scripts/test_linux_check.py#L100)
- [`Tree.__init__(self, base)`](../../GT5/scripts/test_linux_check.py#L111)
- [`Tree.run(self, *only)`](../../GT5/scripts/test_linux_check.py#L131)
- [`LinuxCheckTest.setUp(self)`](../../GT5/scripts/test_linux_check.py#L136)
- [`LinuxCheckTest.tearDown(self)`](../../GT5/scripts/test_linux_check.py#L141)
- [`LinuxCheckTest.test_clean_tree_passes(self)`](../../GT5/scripts/test_linux_check.py#L145)
- [`LinuxCheckTest.test_v0248_cellpad_helper_is_caught(self)`](../../GT5/scripts/test_linux_check.py#L149)
- [`LinuxCheckTest.test_linux_stand_in_mends_it(self)`](../../GT5/scripts/test_linux_check.py#L156)
- [`LinuxCheckTest.test_static_helper_is_not_registered(self)`](../../GT5/scripts/test_linux_check.py#L160)
- [`LinuxCheckTest.test_definition_elsewhere_in_linux_build_counts(self)`](../../GT5/scripts/test_linux_check.py#L164)
- [`LinuxCheckTest.test_name_only_in_a_comment_is_still_registered(self)`](../../GT5/scripts/test_linux_check.py#L169)
- [`LinuxCheckTest.test_windows_only_function_called_on_linux(self)`](../../GT5/scripts/test_linux_check.py#L177)
- [`LinuxCheckTest.test_call_inside_ifdef_win32_is_fine(self)`](../../GT5/scripts/test_linux_check.py#L184)
- [`LinuxCheckTest.test_same_named_static_helper_is_not_a_call(self)`](../../GT5/scripts/test_linux_check.py#L190)
- [`LinuxCheckTest.test_namespaced_cpp_function_is_not_the_c_one(self)`](../../GT5/scripts/test_linux_check.py#L196)
- [`LinuxCheckTest.test_new_src_file_in_neither_list(self)`](../../GT5/scripts/test_linux_check.py#L209)
- [`LinuxCheckTest.test_lists_disagree(self)`](../../GT5/scripts/test_linux_check.py#L216)
- [`LinuxCheckTest.test_linux_file_missing_from_export(self)`](../../GT5/scripts/test_linux_check.py#L221)
- [`LinuxCheckTest.test_named_source_that_does_not_exist(self)`](../../GT5/scripts/test_linux_check.py#L231)
- [`LinuxCheckTest.test_unguarded_windows_header(self)`](../../GT5/scripts/test_linux_check.py#L238)
- [`LinuxCheckTest.test_windows_header_reached_through_a_header(self)`](../../GT5/scripts/test_linux_check.py#L244)
- [`LinuxCheckTest.test_backend_macro_pattern_is_fine(self)`](../../GT5/scripts/test_linux_check.py#L251)
- [`PreprocessorTest.regions(self, text)`](../../GT5/scripts/test_linux_check.py#L257)
- [`PreprocessorTest.test_platform_branches(self)`](../../GT5/scripts/test_linux_check.py#L261)
- [`PreprocessorTest.test_unknown_switch_is_either_way(self)`](../../GT5/scripts/test_linux_check.py#L267)
- [`PreprocessorTest.test_three_valued_and_or(self)`](../../GT5/scripts/test_linux_check.py#L272)
- [`PreprocessorTest.test_macro_defined_per_platform(self)`](../../GT5/scripts/test_linux_check.py#L277)
- [`PreprocessorTest.test_ifndef_and_undef(self)`](../../GT5/scripts/test_linux_check.py#L282)
- [`PreprocessorTest.test_nested_and_continuation(self)`](../../GT5/scripts/test_linux_check.py#L287)
- [`PreprocessorTest.test_values_compared(self)`](../../GT5/scripts/test_linux_check.py#L292)

## test_linux_settings.py

[GT5/scripts/test\_linux\_settings.py](../../GT5/scripts/test_linux_settings.py), 906 lines

Tests for the Linux settings program (GT5/linux/settings\_menu.py) and its table's generator (linux\_settings\_gen.py): GT5/settings.sh read and written as bash reads it, the rows and their values, play.sh's and the Steam Deck block's values, setup.sh's lines, the numbered and the full-screen menus (with a stand-in for curses, so they run where Python has no curses), controller events. Runs in a scratch folder; reads the real settings\_pages.json.

python GT5/scripts/test\_linux\_settings.py

Settings: `GT5_DETAIL`, `GT5_HUD_RADAR`, `GT5_LAN`, `GT5_LAN_PEERS`, `GT5_LAUNCHER_LANG`, `GT5_LAUNCH_WINDOW`, `GT5_LOOK`, `GT5_MUSIC`, `GT5_MUSIC_DIR`, `GT5_MUSIC_RACE_DIR`, `GT5_PHOTO_DIR`, `GT5_PRESET`, `GT5_SPEED`, `GT5_SPOTTER`, `GT5_TELEMETRY_ADDR`, `LD_AA`, `LD_ANISO`, `LD_FRAMEGEN`, `LD_FRAMEGEN_MULT`, `LD_PRESENT_SYNC`, `LD_RES_FIRST`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_ASPECT`, `PS3_CAR_DETAIL`, `PS3_CAR_NO_SHADOW`, `PS3_KEYS`, `PS3_LANG`, `PS3_PAD_STEER`, `PS3_SHADOW_CASCADES`, `PS3_SHADOW_DIST`, `PS3_SKIP_INTRO`, `PS3_TILT_STEER`, `PS3_TRACK_SHADOWS`, `PS3_USER_NAME`, `PS3_VIDEO_MODE`, `PS3_WINDOW_SIZE`

- [`a_pc(**kw)`](../../GT5/scripts/test_linux_settings.py#L32)
- [`Scratch.setUp(self)`](../../GT5/scripts/test_linux_settings.py#L38)
- [`Scratch.tearDown(self)`](../../GT5/scripts/test_linux_settings.py#L43)
- [`Scratch.file(self)`](../../GT5/scripts/test_linux_settings.py#L46)
- [`Scratch.reload(self, build=True, **kw)`](../../GT5/scripts/test_linux_settings.py#L53)
- [`Scratch.pick(self, id, name, m=None)`](../../GT5/scripts/test_linux_settings.py#L56): The value of that name chosen in a row.
- [`Scratch.says(self, id, m=None)`](../../GT5/scripts/test_linux_settings.py#L61)
- [`Scratch.names(self, id, m=None)`](../../GT5/scripts/test_linux_settings.py#L65)
- [`Scratch.ids(self, page, m=None)`](../../GT5/scripts/test_linux_settings.py#L69)
- [`FirstTest.test_cards_as_the_launcher_sees_them(self)`](../../GT5/scripts/test_linux_settings.py#L77)
- [`FirstTest.test_weak_cards_as_in_the_launcher(self)`](../../GT5/scripts/test_linux_settings.py#L87)
- [`FirstTest.test_lines(self)`](../../GT5/scripts/test_linux_settings.py#L100)
- [`FirstTest.test_a_new_install(self)`](../../GT5/scripts/test_linux_settings.py#L109)
- [`FirstTest.test_a_new_install_on_a_weak_pc(self)`](../../GT5/scripts/test_linux_settings.py#L116)
- [`FirstTest.test_an_install_there_is(self)`](../../GT5/scripts/test_linux_settings.py#L124)
- [`FirstTest.test_the_processor(self)`](../../GT5/scripts/test_linux_settings.py#L132)
- [`FirstTest.test_a_deck_is_left_alone(self)`](../../GT5/scripts/test_linux_settings.py#L141)
- [`FirstTest.test_the_screen(self)`](../../GT5/scripts/test_linux_settings.py#L146)
- [`FirstTest.test_the_rate(self)`](../../GT5/scripts/test_linux_settings.py#L161)
- [`FirstTest.test_the_card(self)`](../../GT5/scripts/test_linux_settings.py#L172)
- [`RowsTest.test_pages(self)`](../../GT5/scripts/test_linux_settings.py#L186)
- [`RowsTest.test_a_build_without_the_detail_settings(self)`](../../GT5/scripts/test_linux_settings.py#L195)
- [`RowsTest.test_rows_that_come_with_something(self)`](../../GT5/scripts/test_linux_settings.py#L201)
- [`RowsTest.test_nothing_set(self)`](../../GT5/scripts/test_linux_settings.py#L228)
- [`RowsTest.test_the_resolution_says_what_is_drawn(self)`](../../GT5/scripts/test_linux_settings.py#L237)
- [`RowsTest.test_quality(self)`](../../GT5/scripts/test_linux_settings.py#L252)
- [`RowsTest.test_one_part_of_it(self)`](../../GT5/scripts/test_linux_settings.py#L264)
- [`RowsTest.test_scenery_shadows(self)`](../../GT5/scripts/test_linux_settings.py#L270)
- [`RowsTest.test_frame_rate(self)`](../../GT5/scripts/test_linux_settings.py#L282)
- [`RowsTest.test_a_value_of_the_players_own(self)`](../../GT5/scripts/test_linux_settings.py#L291)
- [`RowsTest.test_language(self)`](../../GT5/scripts/test_linux_settings.py#L301)
- [`RowsTest.test_numbers_and_switches(self)`](../../GT5/scripts/test_linux_settings.py#L313)
- [`RowsTest.test_the_players_own_files(self)`](../../GT5/scripts/test_linux_settings.py#L329)
- [`RowsTest.test_every_value_can_be_chosen(self)`](../../GT5/scripts/test_linux_settings.py#L342)
- [`RowsTest.test_controllers(self)`](../../GT5/scripts/test_linux_settings.py#L352)
- [`FileTest.test_values_bash_reads_back(self)`](../../GT5/scripts/test_linux_settings.py#L365)
- [`FileTest.test_own_lines_stay(self)`](../../GT5/scripts/test_linux_settings.py#L380)
- [`FileTest.test_a_players_own_if(self)`](../../GT5/scripts/test_linux_settings.py#L390)
- [`FileTest.test_last_line_wins_and_every_line_is_changed(self)`](../../GT5/scripts/test_linux_settings.py#L405)
- [`FileTest.test_play_sh_values(self)`](../../GT5/scripts/test_linux_settings.py#L413)
- [`FileTest.test_what_play_sh_starts_with_is_the_lists(self)`](../../GT5/scripts/test_linux_settings.py#L426)
- [`FileSafetyTest.write_bytes(self, data)`](../../GT5/scripts/test_linux_settings.py#L437)
- [`FileSafetyTest.read_bytes(self)`](../../GT5/scripts/test_linux_settings.py#L441)
- [`FileSafetyTest.test_not_utf8_bytes_kept(self)`](../../GT5/scripts/test_linux_settings.py#L445)
- [`FileSafetyTest.test_bom_and_crlf(self)`](../../GT5/scripts/test_linux_settings.py#L454)
- [`FileSafetyTest.test_tilde_path_reaches_the_home_folder(self)`](../../GT5/scripts/test_linux_settings.py#L461)
- [`FileSafetyTest.test_change_made_elsewhere_is_kept(self)`](../../GT5/scripts/test_linux_settings.py#L474)
- [`FileSafetyTest.test_typed(self)`](../../GT5/scripts/test_linux_settings.py#L482)
- [`DeckTest.turn(self, on, m=None)`](../../GT5/scripts/test_linux_settings.py#L490)
- [`DeckTest.test_the_row(self)`](../../GT5/scripts/test_linux_settings.py#L493)
- [`DeckTest.test_block_values_and_own_wins(self)`](../../GT5/scripts/test_linux_settings.py#L502)
- [`DeckTest.test_the_block_in_bash(self)`](../../GT5/scripts/test_linux_settings.py#L516): play.sh's own lines with a settings.sh: what the program shows is what the game gets.
- [`DeckTest.test_block_matches_the_table(self)`](../../GT5/scripts/test_linux_settings.py#L543)
- [`DeckTest.test_setup_sh_deck_line(self)`](../../GT5/scripts/test_linux_settings.py#L550)
- [`DeckTest.test_play_sh_deck(self)`](../../GT5/scripts/test_linux_settings.py#L564)
- [`DeckTest.test_deck_detected(self)`](../../GT5/scripts/test_linux_settings.py#L591)
- [`TableTest.test_words_in_every_language(self)`](../../GT5/scripts/test_linux_settings.py#L601): Every name has as many words as languages at most, and no row or page is the English one where the list has another.
- [`TableTest.test_rows_are_the_lists(self)`](../../GT5/scripts/test_linux_settings.py#L614)
- [`TableTest.test_system_language(self)`](../../GT5/scripts/test_linux_settings.py#L623)
- [`TableTest.test_what_is_left_out(self)`](../../GT5/scripts/test_linux_settings.py#L629)
- [`PadTest.ev(self, value, typ, num)`](../../GT5/scripts/test_linux_settings.py#L636)
- [`PadTest.test_events(self)`](../../GT5/scripts/test_linux_settings.py#L639)
- [`PadTest.test_buttons_by_what_the_driver_says(self)`](../../GT5/scripts/test_linux_settings.py#L651)
- [`PlainMenuTest.run_with(self, *answers)`](../../GT5/scripts/test_linux_settings.py#L675): The numbered menus with these lines typed (an exception is raised); what they showed.
- [`PlainMenuTest.number(self, page, id)`](../../GT5/scripts/test_linux_settings.py#L688)
- [`PlainMenuTest.test_pick(self)`](../../GT5/scripts/test_linux_settings.py#L691)
- [`PlainMenuTest.test_turn_and_number(self)`](../../GT5/scripts/test_linux_settings.py#L696)
- [`PlainMenuTest.test_end_of_input_and_esc_keep(self)`](../../GT5/scripts/test_linux_settings.py#L702)
- [`FakeCurses.curs_set(self, n)`](../../GT5/scripts/test_linux_settings.py#L714)
- [`FakeCurses.beep(self)`](../../GT5/scripts/test_linux_settings.py#L717)
- [`FakeScreen.__init__(self, keys, h=30, w=100)`](../../GT5/scripts/test_linux_settings.py#L722)
- [`FakeScreen.getmaxyx(self)`](../../GT5/scripts/test_linux_settings.py#L726)
- [`FakeScreen.erase(self)`](../../GT5/scripts/test_linux_settings.py#L729)
- [`FakeScreen.addstr(self, y, x, s, attr=0)`](../../GT5/scripts/test_linux_settings.py#L732)
- [`FakeScreen.refresh(self)`](../../GT5/scripts/test_linux_settings.py#L737)
- [`FakeScreen.getch(self)`](../../GT5/scripts/test_linux_settings.py#L740)
- [`FakeScreen.get_wch(self)`](../../GT5/scripts/test_linux_settings.py#L743)
- [`FakeScreen.keypad(self, on)`](../../GT5/scripts/test_linux_settings.py#L747)
- [`FakeScreen.timeout(self, ms)`](../../GT5/scripts/test_linux_settings.py#L750)
- [`FakeScreen.move(self, y, x)`](../../GT5/scripts/test_linux_settings.py#L753)
- [`CursesMenuTest.run_keys(self, keys, h=30, w=100, scr=None, pad=None)`](../../GT5/scripts/test_linux_settings.py#L758)
- [`CursesMenuTest.to(self, page, id)`](../../GT5/scripts/test_linux_settings.py#L763)
- [`CursesMenuTest.test_change_and_undo(self)`](../../GT5/scripts/test_linux_settings.py#L767)
- [`CursesMenuTest.test_list_and_typed(self)`](../../GT5/scripts/test_linux_settings.py#L775)
- [`CursesMenuTest.test_the_row_stays_chosen_when_others_come(self)`](../../GT5/scripts/test_linux_settings.py#L785)
- [`CursesMenuTest.test_every_page_in_every_language(self)`](../../GT5/scripts/test_linux_settings.py#L794): Nothing is cut off at 80 columns; a small terminal draws without a crash.
- [`CursesMenuTest.test_typing_with_a_controller_connected(self)`](../../GT5/scripts/test_linux_settings.py#L816)
- [`CursesMenuTest.test_terminal_that_cannot_show_the_letters(self)`](../../GT5/scripts/test_linux_settings.py#L841)
- [`CommandLineTest.run_cli(self, *args, **kw)`](../../GT5/scripts/test_linux_settings.py#L855)
- [`CommandLineTest.test_set_get_list_deck(self)`](../../GT5/scripts/test_linux_settings.py#L860)
- [`CommandLineTest.test_terminal_curses_cannot_drive(self)`](../../GT5/scripts/test_linux_settings.py#L875)
- [`CommandLineTest.test_plain_menu_without_a_terminal(self)`](../../GT5/scripts/test_linux_settings.py#L898)

## test_ppu_native_shift.py

[GT5/scripts/test\_ppu\_native\_shift.py](../../GT5/scripts/test_ppu_native_shift.py), 214 lines

Do the hooks of src/native/ppu\_natives.txt land where they should in a copy of the game whose code lies a little off?

python GT5/scripts/test\_ppu\_native\_shift.py \<Europe 2.11's EBOOT.elf\> \[other releases' EBOOT.elf ...\]

The game's files are not in the repository: name the executables you have. Nothing is written.

- [`check(ok, what)`](../../GT5/scripts/test_ppu_native_shift.py#L38)
- [`signed(v, bits)`](../../GT5/scripts/test_ppu_native_shift.py#L46)
- [`words_of(path)`](../../GT5/scripts/test_ppu_native_shift.py#L50)
- [`branches(base, w)`](../../GT5/scripts/test_ppu_native_shift.py#L58): \[(index, target index, how many bits, the bits that stay)\] of the code's relative branches.
- [`shifted(base, w, jumps, out_at, in_at)`](../../GT5/scripts/test_ppu_native_shift.py#L75): A copy with the word at out\_at gone and one more before in\_at; and where an address of the old one is now.
- [`as_file(name, base, w)`](../../GT5/scripts/test_ppu_native_shift.py#L90)
- [`Lift.__init__(self, gen, pins)`](../../GT5/scripts/test_ppu_native_shift.py#L100)
- [`Lift.fn_sha1(self, ftext)`](../../GT5/scripts/test_ppu_native_shift.py#L103)
- [`fits(line, elf)`](../../GT5/scripts/test_ppu_native_shift.py#L107)
- [`starts(path, lines)`](../../GT5/scripts/test_ppu_native_shift.py#L113): Every hook this executable has must be on a function's first instruction: the build looks for a function of that name and says nothing when there is none (v1.7.0's saved races stood one instruction too far).
- [`main(paths)`](../../GT5/scripts/test_ppu_native_shift.py#L131)

## test_spu_job_pointers.py

[GT5/scripts/test\_spu\_job\_pointers.py](../../GT5/scripts/test_spu_job_pointers.py), 85 lines

Does every function pointer the SPU jobs build lead to translated code?

python GT5/scripts/test\_spu\_job\_pointers.py \<EBOOT.elf\> \<folder of the translated jobs: GT5/spu/jobs\>

The game's files are not in the repository: name an executable and the jobs translated from it. Nothing is written.

A job puts the address of a function together as `ila $rX, <offset> ; a $rY, $rX, <code base>` and calls it later through a table. Nothing in the job branches there, so find\_spu\_functions.py doesn't see the function, and the any-address form has a hole there as well. The interpreter then runs it, some eight times slower; only "\[spu-static\] ... no lifted entry" in the log says so. What this finds goes into spu\_more\_entries.txt. Of the addresses made that way those count that nothing falls into and that start with code. Exit 0: every one has a function of its own.

In the log: `[spu-static]`

- [`pointers(blob)`](../../GT5/scripts/test_spu_job_pointers.py#L27)
- [`main()`](../../GT5/scripts/test_spu_job_pointers.py#L60)

## test_add_texpack.py

[GT5/scripts/tests/test\_add\_texpack.py](../../GT5/scripts/tests/test_add_texpack.py), 216 lines

Tests for add\_texpack.py (setup.sh --textures): made-up packs in a folder of its own, deleted at the end.

python test\_add\_texpack.py \[--work DIR\] Prints "ok \<name\>" or "FAIL \<name\> (why)"; the last line is "\<n\> failed"; the exit code is the number of failures.

- [`expect(name, why)`](../../GT5/scripts/tests/test_add_texpack.py#L17): why: "" or None = it is as it should be.
- [`put(path, data=b'x' * 100)`](../../GT5/scripts/tests/test_add_texpack.py#L24)
- [`zipped(files, links=(), locked=False)`](../../GT5/scripts/tests/test_add_texpack.py#L30)
- [`lied(data, name, real)`](../../GT5/scripts/tests/test_add_texpack.py#L48)
- [`files(top)`](../../GT5/scripts/tests/test_add_texpack.py#L57)
- [`main()`](../../GT5/scripts/tests/test_add_texpack.py#L61)
- [`tests(work)`](../../GT5/scripts/tests/test_add_texpack.py#L74)

## test_chat_link.py

[GT5/scripts/tests/test\_chat\_link.py](../../GT5/scripts/tests/test_chat_link.py), 151 lines

test\_chat\_link.py \<test\_chat\_link program\> \[more arguments for it\]: a chat server on this PC for linux/test\_chat\_link.cpp.

It speaks as much of a chat server's language as the port hears, over TLS with a certificate made here and signed by nobody, and does what the program's lines ask ("DO ..."). It looks at what the port sends too, and that no name is in the port's log. Needs openssl.

- [`check(ok, what)`](../../GT5/scripts/tests/test_chat_link.py#L18)
- [`Server.__init__(self, folder)`](../../GT5/scripts/tests/test_chat_link.py#L25)
- [`Server.serve(self)`](../../GT5/scripts/tests/test_chat_link.py#L38)
- [`Server.talk(self, t)`](../../GT5/scripts/tests/test_chat_link.py#L52)
- [`Server.send(t, s)`](../../GT5/scripts/tests/test_chat_link.py#L83)
- [`Server.line(self, who, what)`](../../GT5/scripts/tests/test_chat_link.py#L86)
- [`Server.do(self, what)`](../../GT5/scripts/tests/test_chat_link.py#L89)
- [`main()`](../../GT5/scripts/tests/test_chat_link.py#L116)

## test_disc_copies.py

[GT5/scripts/tests/test\_disc\_copies.py](../../GT5/scripts/tests/test_disc_copies.py), 137 lines

disc\_copies.py on a made-up folder: copies go; updates, mods, changed files and links stay. Exit 0 = all right.

- [`check(what, good)`](../../GT5/scripts/tests/test_disc_copies.py#L13)
- [`run(root, *what)`](../../GT5/scripts/tests/test_disc_copies.py#L19)
- [`main()`](../../GT5/scripts/tests/test_disc_copies.py#L24)

## test_engine_swap.py

[GT5/scripts/tests/test\_engine\_swap.py](../../GT5/scripts/tests/test_engine_swap.py), 211 lines

Engine swaps in a terminal (engine\_swap.py, "bash GT5/play.sh swap"): finding cars, the mod it writes, changing and taking out, what it says without lists. On Windows the launcher's own code is compiled too: the same weights, and the same file letter for letter. Exit 0 = all right. python test\_engine\_swap.py \[\<a real GT5/mods/car\_facts.txt\>\]

- [`check(what, good)`](../../GT5/scripts/tests/test_engine_swap.py#L25)
- [`fact(label, full, maker, ps, kgfm, rpm, kg, drive, size, breath, front)`](../../GT5/scripts/tests/test_engine_swap.py#L31)
- [`run(gt5, *words, typed=None)`](../../GT5/scripts/tests/test_engine_swap.py#L51): (what it ended with, what it said)
- [`launcher_says(top, cars, mod)`](../../GT5/scripts/tests/test_engine_swap.py#L68): The launcher's own Kilos, With (ModCars.cs) and Json (ModFile.cs), compiled as they stand: {(car, engine): (weight, front)}, and the mod's text. None without the compiler or the source.
- [`main()`](../../GT5/scripts/tests/test_engine_swap.py#L98)

## test_linux_addons.py

[GT5/scripts/tests/test\_linux\_addons.py](../../GT5/scripts/tests/test_linux_addons.py), 427 lines

Tests for game\_version.py's add-ons: the GT5 Sound mod and the Master Mod's Debug Cam (setup.sh --sound-mod, --debug-cam).

A made-up game with a tiny made-up mod, two add-ons and a Sound mod zip, all in a folder of its own that is deleted at the end. In this game K/4D names a table and the table names every file with its checksum, so "the game would find all it asks for" can be checked after every step. Nothing real is read or written, and nothing goes out to the internet.

- [`expect(name, why)`](../../GT5/scripts/tests/test_linux_addons.py#L30): why: "" or None = it is as it should be.
- [`world(table, base, files)`](../../GT5/scripts/tests/test_linux_addons.py#L38)
- [`whole(usr)`](../../GT5/scripts/tests/test_linux_addons.py#L53)
- [`put(path, data)`](../../GT5/scripts/tests/test_linux_addons.py#L70)
- [`sfo(path, keys)`](../../GT5/scripts/tests/test_linux_addons.py#L76)
- [`zipped(files, links=())`](../../GT5/scripts/tests/test_linux_addons.py#L89)
- [`master(w, original=GAME)`](../../GT5/scripts/tests/test_linux_addons.py#L101)
- [`part(extra=None, links=())`](../../GT5/scripts/tests/test_linux_addons.py#L109)
- [`sound(inner, over, title=ID)`](../../GT5/scripts/tests/test_linux_addons.py#L113)
- [`lied(data, name, real)`](../../GT5/scripts/tests/test_linux_addons.py#L118): The zip with this entry's size given as less than it unpacks to.
- [`usr_of(top)`](../../GT5/scripts/tests/test_linux_addons.py#L131)
- [`run(top, *args)`](../../GT5/scripts/tests/test_linux_addons.py#L135): The command as setup.sh gives it -\> (exit code, what it said).
- [`tree(top, but=())`](../../GT5/scripts/tests/test_linux_addons.py#L147): Every file under the made-up install -\> its contents' sum; the lists without their date.
- [`differs(a, b)`](../../GT5/scripts/tests/test_linux_addons.py#L163)
- [`main()`](../../GT5/scripts/tests/test_linux_addons.py#L168)
- [`tests(work)`](../../GT5/scripts/tests/test_linux_addons.py#L181)

## test_mod_list.py

[GT5/scripts/tests/test\_mod\_list.py](../../GT5/scripts/tests/test_mod_list.py), 113 lines

The shared mods' list (mod\_tool.py index-entry and index-check): every kind of entry, and what is refused. Exit 0 = all right.

- [`check(what, good)`](../../GT5/scripts/tests/test_mod_list.py#L20)
- [`livery(text, tail=b'\x00\x00\x00\x00', version=1)`](../../GT5/scripts/tests/test_mod_list.py#L26)
- [`main()`](../../GT5/scripts/tests/test_mod_list.py#L33)

## texpack.ps1

[GT5/scripts/texpack.ps1](../../GT5/scripts/texpack.ps1), 65 lines

The HD pack maker, liveries and theme packs of the launcher's Mods page. It builds GT5TexPack.exe (launcher\\GT5TexPack.cs) with the C\# compiler that comes with Windows when the exe is missing or older than its source (nothing is downloaded), then runs it with the arguments given here. Everything it reads is this PC's own: the textures the game saved (GT5\\textures\\dump), the player's pictures and zips.

## threadtable.py

[GT5/scripts/threadtable.py](../../GT5/scripts/threadtable.py), 38 lines

Replay a run's log to see who holds PPU thread slots: threadtable.py \<err log\>

Follows create, exit, return and join lines per thread id and prints what each id is at the end of the log.

## timeline_report.py

[GT5/scripts/timeline\_report.py](../../GT5/scripts/timeline_report.py), 189 lines

Draws the \[tl\] lines of a log (src/gt5\_timeline.cpp) again: who held a frame up.

python scripts/timeline\_report.py logs/play.err \[--ms 0.25\] \[--strips\]

For each recording: what the drawing, the SPU jobs and the game's own thread did at the same time; for each place where the drawing stood still, how long, and which job ended just before it went on; the same for the game's thread; and per program, how long its jobs ran while the drawing or the game's thread waited. --strips adds one line per thread and frame, a character for every --ms.

In the log: `[tl]`

- [`recordings(path)`](../../GT5/scripts/timeline_report.py#L19): \[(first line, {name: \[(start ms, end ms, mark, list, rest)\]}, {letter: address})\]
- [`union(spans)`](../../GT5/scripts/timeline_report.py#L50)
- [`overlap(spans, a, b)`](../../GT5/scripts/timeline_report.py#L60)
- [`report(rec, step, strips)`](../../GT5/scripts/timeline_report.py#L64)
- [`main()`](../../GT5/scripts/timeline_report.py#L172)

## tintgrab.py

[GT5/scripts/tintgrab.py](../../GT5/scripts/tintgrab.py), 63 lines

Grab tinted scene surfaces from a LD\_SHADER\_TINT run: tintgrab.py \<surf dir\> \<count\> \[gap s\]

Opens the LD\_SURF\_DUMP gate, waits for the dump, closes it, and saves each scene surface as analysis\\frames\_lq\\tint\_\<n\>.png at half size. tintgrab.py --key \<surf ppm\> \<x\> \<y\> \<err log\> names the shader at a point given in that half-size picture.

- [`read_ppm(path)`](../../GT5/scripts/tintgrab.py#L21)

## tintmap.py

[GT5/scripts/tintmap.py](../../GT5/scripts/tintmap.py), 60 lines

Name the shaders in a LD\_SHADER\_TINT capture: tintmap.py \<tag\> \[--out sheet.png\]

Reads the scene surface dump, buckets its pixels by colour, maps colours to pipeline keys through the \[tint\] log lines, and prints each key's share of the picture with where it sits.

- [`read_ppm(p)`](../../GT5/scripts/tintmap.py#L22)

## triage.py

[GT5/scripts/triage.py](../../GT5/scripts/triage.py), 29 lines

Summarise a run's stderr: triage.py logs/\<tag\>.err \[--tail N\]

Drops the per-frame and register-dump noise, and counts each repeated message once with its numbers masked, in first-seen order.

## update_estimate.py

[GT5/scripts/update\_estimate.py](../../GT5/scripts/update_estimate.py), 544 lines

How long an update (or the build of a first install) takes on this PC, and a record of how long it did take, so the next estimate is this PC's own.

- [`bench()`](../../GT5/scripts/update_estimate.py#L68): A short single-thread loop: seconds (best of three).
- [`load()`](../../GT5/scripts/update_estimate.py#L80)
- [`store(d)`](../../GT5/scripts/update_estimate.py#L89)
- [`group(path)`](../../GT5/scripts/update_estimate.py#L100): The kind of a build step from its output path (ninja\_times.py's groups).
- [`lean(anew=False)`](../../GT5/scripts/update_estimate.py#L128): Is the game's code compiled without debug information? What this build folder was set up with; one that is not there yet, or whose code is all made anew: yes.
- [`cost(g, is_lean)`](../../GT5/scripts/update_estimate.py#L139): Reference seconds of one step of this kind.
- [`git_changed(a, b)`](../../GT5/scripts/update_estimate.py#L144)
- [`git_show(rev, path)`](../../GT5/scripts/update_estimate.py#L154)
- [`changed_lines(a, b, path)`](../../GT5/scripts/update_estimate.py#L164): Lines (not comments) a list gained or lost between two versions.
- [`patch_files(text)`](../../GT5/scripts/update_estimate.py#L179): {file: its part of the patch} of a git diff.
- [`work(changed, a, b, relift)`](../../GT5/scripts/update_estimate.py#L195): Reference compile seconds this update rebuilds, and the words for what it is.
- [`own_speed(st)`](../../GT5/scripts/update_estimate.py#L263): (reference seconds per second of this PC's build, link seconds) from the builds recorded here, or None.
- [`median(st, stage)`](../../GT5/scripts/update_estimate.py#L273)
- [`pc_facts(is_lean=True)`](../../GT5/scripts/update_estimate.py#L278): (cores, threads, jobs): jobs as scripts/build\_run.ps1 sets them (GT5\_JOBS, else one per thread as far as the memory goes: Get-BuildJobs there).
- [`figure(args)`](../../GT5/scripts/update_estimate.py#L309): (seconds in all, translating, building, finishing and shaders, the words for how, for what).
- [`estimate(args)`](../../GT5/scripts/update_estimate.py#L356)
- [`has(rev, tag)`](../../GT5/scripts/update_estimate.py#L367): True when the version `tag` is in `rev`'s history (None: no such tag here).
- [`translates(a, b)`](../../GT5/scripts/update_estimate.py#L377): True when what the game's code is translated with differs between two versions (lift\_stamp.py's list: the lift scripts, and ps3recomp's tools as the patch and its base commit make them).
- [`rewrites(a, b)`](../../GT5/scripts/update_estimate.py#L398): Is the converted code written anew (scripts/ppu\_opt.py) or built against another ppu\_fast.h? All of it is compiled again then, without converting the game again.
- [`big(args)`](../../GT5/scripts/update_estimate.py#L411)
- [`plan(args, lines)`](../../GT5/scripts/update_estimate.py#L427): What each step of a build takes, linking gt5.exe beside files compiled many at a time: seconds of the whole build's time on the development PC, or by the last build here when there was one. Only their shares count.
- [`record(stage, secs)`](../../GT5/scripts/update_estimate.py#L450)
- [`ninja_time(mt)`](../../GT5/scripts/update_estimate.py#L459): A .ninja\_log mtime as Unix seconds (Windows: ninja keeps 100 ns units from 2001).
- [`record_build(bdir, secs)`](../../GT5/scripts/update_estimate.py#L466): The steps the build just ran (.ninja\_log entries whose output is newer than the build's start), their reference seconds and the time they took. By the outputs' times, so a log ninja compacted still reads right.
- [`main()`](../../GT5/scripts/update_estimate.py#L516)

## update_exe.ps1

[GT5/scripts/update\_exe.ps1](../../GT5/scripts/update_exe.ps1), 183 lines

Makes GT5\\input\\EBOOT.elf match the game update installed in GT5\\hdd0. setup.ps1 and update.ps1 run it before the game code is generated: powershell -ExecutionPolicy Bypass -File GT5\\scripts\\update\_exe.ps1 \[-Gt5 \<GT5 folder\>\]

GT5 reads updated files from the hard disk whatever its own version, so the disc's 01.00 executable with an update's data runs the update's newer scripts, which call code 01.00 doesn't have: the game stops before the main menu with a black screen (13 Nov 2026, US 2.11 with the Master Mod). An update is installed when GT5\\hdd0\\game\\\<title ID\> holds its PARAM.SFO (APP\_VER newer than 01.00) or its EBOOT.BIN; the disc version writes neither there.

- [`Read-Sfo([string]$path)`](../../GT5/scripts/update_exe.ps1#L37)
- [`App-Ver([string]$dir)`](../../GT5/scripts/update_exe.ps1#L55)
- [`Is-Newer([string]$v)`](../../GT5/scripts/update_exe.ps1#L60)

## version_addrs.py

[GT5/scripts/version\_addrs.py](../../GT5/scripts/version_addrs.py), 192 lines

Find, in this copy's EBOOT.elf, the few addresses the lift needs that differ between GT5 releases.

python scripts/version\_addrs.py \[input/EBOOT.elf\]

Writes analysis/version.json (read by relift.ps1 and setjmp\_patch.py) and analysis/label\_jumps.json (the lifter's --label-jumps file). Nothing here is tied to one release's addresses; each value is found by what the code looks like:

- [`load(path)`](../../GT5/scripts/version_addrs.py#L55)
- [`find(words, base, sig, mask=None)`](../../GT5/scripts/version_addrs.py#L86)
- [`label_tables(d, data, lo, hi)`](../../GT5/scripts/version_addrs.py#L96): Runs of 32-bit words in the data segments that all point at instructions in \[lo, hi).
- [`stored_labels(words, base, disp, lo, hi)`](../../GT5/scripts/version_addrs.py#L116): The case labels when the game stores them with code instead of copying a data table (2.17). The dispatch reads its label from T(rA), with rA = the table's base plus 4 \* the case number.
- [`main()`](../../GT5/scripts/version_addrs.py#L144)

## version_change.ps1

[GT5/scripts/version\_change.ps1](../../GT5/scripts/version_change.ps1), 439 lines

A change of the game's version that can always be taken back. The game is built on this PC for one version of the game, so a version that can't be built used to leave an executable and data no build fits: the version that worked a minute before was gone too (12 Dec 2026, \#144). From the first file a change touches until the game is built for the new version, what it replaces is kept, and there is a note in .gt5\\version-change.txt. A build that fails or is cancelled, or a PC that goes off half way, then costs nothing: the version before comes back as it was.

- [`Say([string]$s, [string]$c = "Gray")`](../../GT5/scripts/version_change.ps1#L46)
- [`Read-Note()`](../../GT5/scripts/version_change.ps1#L50): "key value" lines, the last one "end". Written beside itself first and flushed, so there is always a whole one.
- [`Write-Note([hashtable]$h)`](../../GT5/scripts/version_change.ps1#L64)
- [`Get-OwnerText([int]$id)`](../../GT5/scripts/version_change.ps1#L76)
- [`Test-OtherAtIt([hashtable]$h)`](../../GT5/scripts/version_change.ps1#L81): Another window (setup.bat by hand, say) is working on this change right now.
- [`Move-Path([string]$from, [string]$to, [int]$tries = 20)`](../../GT5/scripts/version_change.ps1#L90): A program that was just ended (the compiler, after Cancel) can hold a file for a moment: tried for a while.
- [`Test-Path2([string]$p)`](../../GT5/scripts/version_change.ps1#L104)
- [`Clear-ReadOnly([string]$dir)`](../../GT5/scripts/version_change.ps1#L105)
- [`Remove-Tree([string]$p)`](../../GT5/scripts/version_change.ps1#L112): A folder with everything in it. .NET's Delete takes a link inside it (a folder moved to another drive) as a link.
- [`Remove-OneFile([string]$p)`](../../GT5/scripts/version_change.ps1#L122)
- [`Read-Sfo([string]$path)`](../../GT5/scripts/version_change.ps1#L128)
- [`Get-GameVersion([string]$id)`](../../GT5/scripts/version_change.ps1#L147): The version as people write it: 1.00 ... 2.17, or 2.xx for an update whose data came without its PARAM.SFO.
- [`Get-Title()`](../../GT5/scripts/version_change.ps1#L153)
- [`Get-Mods()`](../../GT5/scripts/version_change.ps1#L159)
- [`Remove-Kept([hashtable]$h)`](../../GT5/scripts/version_change.ps1#L162): The kept things and the note go. What can't go now (a file in use) goes with the next change, or when the launcher starts.
- [`Undo-Packages()`](../../GT5/scripts/version_change.ps1#L171): What the packages replaced goes back over the game's data, what they added goes (ps3\_unlock.py's undo.txt).
- [`Remove-NewObjects([long]$since)`](../../GT5/scripts/version_change.ps1#L207): The objects compiled from the other version's code look newer than the code that is back, so the next build would take them for its own: everything the build folder's subfolders got since the code was put aside goes.
- [`Invoke-Back([hashtable]$h)`](../../GT5/scripts/version_change.ps1#L219)
- [`Invoke-Commit([hashtable]$h)`](../../GT5/scripts/version_change.ps1#L300)
- [`Backup-Save([string]$why)`](../../GT5/scripts/version_change.ps1#L333): The save as it is now, a zip in GT5\\save\_backups, before the version changes (as install\_mod.ps1 makes one before a mod)

## vertical.ps1

[GT5/scripts/vertical.ps1](../../GT5/scripts/vertical.ps1), 12 lines

Runs vertical.py with the port's own Python, for the launcher (Vertical video). vertical.ps1 -Video "\<file.mp4\>" \[-Hud on\|off\] \[-Out "\<file.mp4\>"\]

## vertical.py

[GT5/scripts/vertical.py](../../GT5/scripts/vertical.py), 202 lines

A video of the game as a tall one for phones, 1080 x 1920 (the launcher's Vertical video, through vertical.ps1).

python vertical.py make \<video.mp4\> \[--hud on\|off\|auto\] \[--out \<file.mp4\>\]

The middle of the picture, where the player's car is, fills the width; speed and gear are in it. In a band above it: position, lap and the times, cut out of the picture's corners where GT5 draws them (gt5\_hud\_layout.cpp). --hud off leaves the band out; auto asks settings.bat whether they are where GT5 has them. The rest is the same picture, dark and out of focus.

Made with the install's FFmpeg into screenshots\\vertical; the sound is copied. The graphics card's encoder where there is one, else the processor (GT5\_REC\_CODEC as for the recorder: cpu, nvenc, amf, qsv). Prints "GT5\_ADD convert \<percent\>" for the launcher.

Settings: `GT5_HUD_HIDDEN`, `GT5_HUD_LAYOUT`, `GT5_HUD_THEME`, `GT5_HUD_WIDE`

- [`ffmpeg()`](../../GT5/scripts/vertical.py#L34)
- [`run(args)`](../../GT5/scripts/vertical.py#L47)
- [`about(ff, video)`](../../GT5/scripts/vertical.py#L51): (width, height, seconds, pictures a second) from what FFmpeg says about the file.
- [`picture(ff, video, w, h, seconds)`](../../GT5/scripts/vertical.py#L62): The game's picture in the video's (x, y, w, h): where the window is not 16:9 and what lies outside of that is black in every sample, the 16:9 part of it.
- [`settings()`](../../GT5/scripts/vertical.py#L84)
- [`band(hud, s)`](../../GT5/scripts/vertical.py#L97): Whether position, lap and times are to be cut out.
- [`graph(rect, hud, wide)`](../../GT5/scripts/vertical.py#L104): FFmpeg's filter graph. wide: how far GT5's pieces go out on a picture wider than 16:9 ("", "half", "1").
- [`encoder(ff)`](../../GT5/scripts/vertical.py#L126): The first encoder that works here, with its options.
- [`make(video, hud='auto', out=None, say=print)`](../../GT5/scripts/vertical.py#L142)
- [`main()`](../../GT5/scripts/vertical.py#L185)

## volview.py

[GT5/scripts/volview.py](../../GT5/scripts/volview.py), 116 lines

Check layouts of dumped 3D textures: volview.py \<dir\> \[out.png\]

For A8R8G8B8 dumps, tries 3D Morton orders and plain slices, scores each by how smooth neighbouring texels are, and saves a sheet of slices in the best one. For DXT dumps, decodes slices stored one after another (D3D) and VTC's 4-slice groups (blocks interleaved in z), and scores those the same way.

- [`morton3(w, h, d)`](../../GT5/scripts/volview.py#L17): Offsets of each (z,y,x) with x,y,z bits interleaved, exhausted axes skipped: x first.
- [`score(a)`](../../GT5/scripts/volview.py#L40): Mean absolute difference between neighbours along each axis; smaller is smoother.
- [`dxt_colors(c0, c1)`](../../GT5/scripts/volview.py#L46)
- [`dxt_block(data, off, bytes_per)`](../../GT5/scripts/volview.py#L56)
- [`dxt_volume(data, w, h, d, bytes_per, order)`](../../GT5/scripts/volview.py#L68)
- [`sheet(vol, path)`](../../GT5/scripts/volview.py#L84)

## wdsum.py

[GT5/scripts/wdsum.py](../../GT5/scripts/wdsum.py), 19 lines

Condense the last WATCHDOG sample of a log: wdsum.py \<err log\> \[width\]

## windowback.ps1

[GT5/scripts/windowback.ps1](../../GT5/scripts/windowback.ps1), 34 lines

Send gt5.exe's visible windows to the back of the desktop without taking focus.

## wordfind.py

[GT5/scripts/wordfind.py](../../GT5/scripts/wordfind.py), 13 lines

Find big-endian words in a dump saved by gmem.py: wordfind.py \<file\> \<ea of first byte, hex\> \<value, hex\> \[mask, hex\]

## yuvview.py

[GT5/scripts/yuvview.py](../../GT5/scripts/yuvview.py), 35 lines

Contact sheet of raw I420 dumps from VDEC\_DUMP: yuvview.py \<dir\> \<out.png\> \[--every n\] \[--cols n\]

## ahead.ps1

[ahead.ps1](../../ahead.ps1), 69 lines

The part of a first install that needs no compiler, done while GT5-Installer.bat still downloads the compiler tools (10 to 30 minutes in which the PC had nothing to do): the game is copied, and its code converted (setup.ps1 -Convert). The installer starts this without a window, right after the port's own Python is there, and comes back to it in its own steps 4 to 6: they wait for what is under way here and do themselves whatever this didn't get done. So nothing here is ever a stop, and nothing here talks to the player. powershell -ExecutionPolicy Bypass -File ahead.ps1 -Base \<install folder\> \[-Src \<PS3\_GAME to copy\>\] -Parent \<process id\> What it leaves in .gt5\\ahead: copy.pid (robocopy's process), copied.txt and converted.txt (the exit code, once that part has ended), setup.log (what setup.ps1 said).

- [`Write-Mark([string]$name, [string]$text)`](../../ahead.ps1#L19)
- [`Get-Arg([string]$p)`](../../ahead.ps1#L21): A path as one argument: a backslash before the closing quote would escape it.
- [`Start-Quiet([string]$exe, [string]$arguments, [string]$log)`](../../ahead.ps1#L22)
- [`Stop-All()`](../../ahead.ps1#L28)

## check-my-pc.ps1

[check-my-pc.ps1](../../check-my-pc.ps1), 403 lines

What to expect from GT5 Recomp on this PC, before installing anything.

Right-click \> Run with PowerShell, or: powershell -ExecutionPolicy Bypass -File check-my-pc.ps1

Reads the processor, the graphics card and its driver date, the memory, the free space on each drive, the Windows version and the screen, and says in plain words what to expect in races and where to start with the settings. The expectations come from players' reports (docs\\WILL-IT-RUN.md); the processor and graphics card are judged by the same rules as the launcher's first start (launcher\\app\\FirstStart.cs, TuneRules), and the install time by the installer's own estimate (GT5-Installer.bat, Get-InstallMinutes). All of it is a rough guess.

It installs nothing, changes nothing, needs no administrator rights and uses no network. Windows PowerShell 5.1.

- [`Test-Re([string]$s, [string]$re)`](../../check-my-pc.ps1#L21)
- [`Get-Re([string]$s, [string]$re)`](../../check-my-pc.ps1#L22)
- [`Say([string]$s = "", [string]$c = "Gray")`](../../check-my-pc.ps1#L23)
- [`Get-Digit([string]$s)`](../../check-my-pc.ps1#L24)
- [`Get-CpuIndex([string]$name, [int]$mhz)`](../../check-my-pc.ps1#L30): How fast one core of this processor runs the game, an i5-9400F = 100, from its name; the clock only for a name it doesn't know.
- [`Get-CpuTier([int]$idx, [int]$co, [int]$th, [bool]$avx2)`](../../check-my-pc.ps1#L94): 0 very light work only ... 4 plenty. Threads count too: the game keeps about six busy.
- [`Get-GpuTier([string]$name, [int]$mb)`](../../check-my-pc.ps1#L107): 0 integrated or very old ... 4 high end, from the name; the card's own memory where the name says nothing.
- [`Get-Cim([string]$class)`](../../check-my-pc.ps1#L167): Call it inside @(...): one object comes back unrolled, and a CimInstance alone has no .Count.
- [`Get-CpuFeatures()`](../../check-my-pc.ps1#L175): AVX2 and SSE4.2 as the installer asks Windows for them (GT5-Installer.bat, Get-PcProblem). An older Windows that doesn't know the entries answers no to all of them: then the processor is given the benefit of the doubt.
- [`Get-VramMb($vc)`](../../check-my-pc.ps1#L197)
- [`Get-DriverDate($vc)`](../../check-my-pc.ps1#L216)
- [`Get-InstallMinutes([int]$cores, [int]$threads, [double]$ramBytes)`](../../check-my-pc.ps1#L225): The installer's own estimate of its work on this PC, in minutes (GT5-Installer.bat, Get-InstallMinutes): the development PC's times scaled by a short single-thread loop and shared among the cores. Downloads come on top.

## get-ffmpeg.ps1

[get-ffmpeg.ps1](../../get-ffmpeg.ps1), 61 lines

Gets FFmpeg, which plays the game's movies, into the ffmpeg folder of this install. setup.ps1 and update.ps1 run it; nothing has to be done by hand. powershell -ExecutionPolicy Bypass -File get-ffmpeg.ps1

What it fetches: one fixed release of BtbN's FFmpeg builds for Windows (the LGPL build with its shared libraries, about 75 MB), a month-end build (those are kept for about two years; the daily ones only for weeks), checked against the SHA-256 below. It is unpacked under the folder name GT5\\CMakeLists.txt looks for, so an install made with the rolling "latest" build before this keeps working as it is.

- [`Stop-Here([string]$m)`](../../get-ffmpeg.ps1#L23)
- [`Test-There()`](../../get-ffmpeg.ps1#L24)

## get-git.ps1

[get-git.ps1](../../get-git.ps1), 53 lines

Gets Git for the port's scripts when the PC has none, into tools\\git of this folder. setup.ps1, update.ps1 and the add\_\*.ps1 scripts run it; GT5-Installer.bat does the same before the code is downloaded. Nothing has to be installed by hand. powershell -ExecutionPolicy Bypass -File get-git.ps1

What it fetches: MinGit, the official portable build of Git for Windows (github.com/git-for-windows, about 40 MB, 90 MB unpacked). It isn't installed: nothing goes in Windows, no administrator rights, PATH is left alone. setup.ps1, update.ps1 (and so the launcher's Update button), add\_vulkan.ps1 and add\_dlss.ps1 use tools\\git\\cmd\\git.exe when the PC has no Git of its own; delete tools\\git to remove it. The download is checked against the SHA-256 below, and git.exe must carry the signature of Git for Windows' maintainer. The same pin is in GT5-Installer.bat ($GitPin).

- [`Stop-Here([string]$m)`](../../get-git.ps1#L20)
- [`Get-Ver([string]$p)`](../../get-git.ps1#L21)

## get-python.ps1

[get-python.ps1](../../get-python.ps1), 56 lines

Gets the Python the port's tools run on, into tools\\python of this folder. setup.ps1 and GT5-Installer.bat run it; nothing has to be installed by hand. powershell -ExecutionPolicy Bypass -File get-python.ps1

Why its own copy: the tools that turn the game's code into C++ are Python programs, and they are tested on one Python version. A PC's own Python can be older, newer, a pre-release or broken (one install stopped with an error from inside Python itself), and installing one changes the PC. This copy is python.org's own build of that one version, in this folder only: nothing is installed in Windows, no administrator rights, PATH is left alone; delete tools\\python to remove it.

- [`Stop-Here([string]$m)`](../../get-python.ps1#L22)
- [`Test-Signed([string]$p)`](../../get-python.ps1#L23)
- [`Get-Ver([string]$p)`](../../get-python.ps1#L27)

## get-toolchain.ps1

[get-toolchain.ps1](../../get-toolchain.ps1), 293 lines

Gets the compiler tools that build GT5 Recomp WITHOUT Visual Studio, all in one folder you choose, on any drive, so nothing big has to go on C:. Run it from the gt5-recomp folder: powershell -ExecutionPolicy Bypass -File get-toolchain.ps1 \[-Path \<folder\>\] Without -Path it asks, suggesting a "toolchain" folder next to the gt5-recomp folder. GT5\\scripts\\build.cmd (and so setup.ps1) uses these tools when it finds no Visual Studio with the Clang tools; Visual Studio, when it's there, stays the first choice. No administrator rights needed, nothing is installed in Windows: to remove the tools, delete the folder.

- [`Ok([string]$m)`](../../get-toolchain.ps1#L51)
- [`Stop-Here([string]$m)`](../../get-toolchain.ps1#L52)
- [`Get-Bytes([string]$p)`](../../get-toolchain.ps1#L53)
- [`Get-SizeMB([string]$p)`](../../get-toolchain.ps1#L54)
- [`Invoke-Curl([string[]]$a)`](../../get-toolchain.ps1#L145): With curl's bar, whose figures the installer's window reads. Going on part way, curl first says 100 %, before it knows the size: that figure is left out.
- [`Get-Pinned([string]$key)`](../../get-toolchain.ps1#L158)
- [`New-Part([string]$name)`](../../get-toolchain.ps1#L169): Unpacks into \<name\>.part and renames it when complete, so a folder that's there is a finished one.

## pc-check.ps1

[pc-check.ps1](../../pc-check.ps1), 182 lines

Keeps the install, the build and the game off processors that calculate wrongly. Dot-sourced by setup.ps1, update.ps1, GT5-Installer.bat and GT5\\scripts\\build\_run.ps1; by hand: powershell -ExecutionPolicy Bypass -File pc-check.ps1 (runs the check and prints the result) powershell -ExecutionPolicy Bypass -File pc-check.ps1 -Save (runs it afresh and keeps the result, as the launcher's "Check again" does)

- [`Get-PcCheckPc()`](../../pc-check.ps1#L24)
- [`Read-PcCheck()`](../../pc-check.ps1#L31)
- [`Set-ProcessorsLeftOut()`](../../pc-check.ps1#L50)
- [`Get-LeftOutNote()`](../../pc-check.ps1#L66)
- [`Use-KnownGoodProcessors()`](../../pc-check.ps1#L79)
- [`Use-GoodProcessors()`](../../pc-check.ps1#L91)
- [`Test-WrongCalculation()`](../../pc-check.ps1#L150)

## setup.ps1

[setup.ps1](../../setup.ps1), 526 lines

Set up and build GT5 Recomp with one command. Run it from the gt5-recomp folder: powershell -ExecutionPolicy Bypass -File setup.ps1 Run it as often as you like. It does whatever is still to do: fetches and patches ps3recomp, makes the Python environment, downloads FFmpeg (optional: the movies), then checks your game files and says exactly what's missing or wrong. When everything is in place it generates the game code and builds gt5.exe with both renderers, DirectX 12 and Vulkan (the first time takes 30 to 60 minutes), then adds AMD FSR 3 and, on a PC with an NVIDIA RTX card whose installer showed NVIDIA's licence, NVIDIA DLSS. Then play with GT5Launcher.exe or GT5\\play.bat. -NoBuild stops after the checks. To update later, use update.ps1. -Convert: only what needs no compiler, up to the game's code converted.

- [`Ok([string]$m)`](../../setup.ps1#L43)
- [`Todo([string]$m, [string]$fix)`](../../setup.ps1#L44)
- [`Stop-Setup([string]$m)`](../../setup.ps1#L49)
- [`Invoke-VersionChange([string]$what)`](../../setup.ps1#L59)
- [`Undo-VersionChange()`](../../setup.ps1#L64)
- [`Read-Sfo([string]$path)`](../../setup.ps1#L70): PARAM.SFO's values by key (APP\_VER, TITLE\_ID, ...), or $null when it isn't one.
- [`Get-PcProblem()`](../../setup.ps1#L101): The game code is built for this PC's processor (GT5\\scripts\\build.cmd, GT5\_CPU): any with SSE4.2 (Intel 2008, AMD 2011 and later); one with AVX2 runs it fastest. One without SSE4.2 can't run it.
- [`Get-PyVer([string]$p)`](../../setup.ps1#L145)
- [`Test-VenvIsOwn()`](../../setup.ps1#L146)
- [`Test-VsFolder([string]$p)`](../../setup.ps1#L201): A usable Visual Studio has both clang-cl and vcvars64.bat (build.cmd calls it)
- [`Find-Toolchain()`](../../setup.ps1#L215): The same tools without Visual Studio, where build.cmd looks: the folder get-toolchain.ps1 recorded, else tools\\toolchain, else "toolchain" next to this folder.
- [`Unlock-Exe([string]$from)`](../../setup.ps1#L302): The game's executable is locked as it comes on the disc (EBOOT.BIN). The port's own tool unlocks it (scripts\\ps3\_unlock.py: no RPCS3)
- [`Get-AboutText([int]$secs, [string]$otherwise)`](../../setup.ps1#L422)
- [`Test-VulkanInBuild()`](../../setup.ps1#L469)

## update.ps1

[update.ps1](../../update.ps1), 1196 lines

Update this GT5 Recomp install to the newest version, or switch to any other version (older too). Run it in PowerShell from the folder you cloned: powershell -ExecutionPolicy Bypass -File update.ps1 newest release (of your update channel) powershell -ExecutionPolicy Bypass -File update.ps1 -List list the versions powershell -ExecutionPolicy Bypass -File update.ps1 -Version v0.1.0 switch to that version powershell -ExecutionPolicy Bypass -File update.ps1 -Channel weekly follow another update channel (stable, weekly or test) and switch to its version powershell -ExecutionPolicy Bypass -File update.ps1 -Back back to the version this install had before (in seconds while its build is kept) powershell -ExecutionPolicy Bypass -File update.ps1 -Dev newest changes not yet released powershell -ExecutionPolicy Bypass -File update.ps1 -Test the test build

- [`Write-EditsLog()`](../../update.ps1#L68): Git: the PC's own, else the port's own portable copy in tools\\git (get-git.ps1; nothing installed in Windows). What this PC changed in the port's own files, for a problem report.
- [`Write-RuntimeEditsLog()`](../../update.ps1#L77): The same for ps3recomp, whose files are its commit's with .gt5\\applied.patch in: an index of its own holds just that.
- [`Finish([int]$code)`](../../update.ps1#L101): Started from the launcher: open it again at the end; after a failure, wait so the message can be read.
- [`Fail([string]$m)`](../../update.ps1#L108)
- [`Invoke-VersionChange([string]$what)`](../../update.ps1#L113)
- [`Warn([string]$m)`](../../update.ps1#L118)
- [`Test-Git()`](../../update.ps1#L122): No Git on this PC and none in this folder (installed on a PC that has its own, then copied to another): the portable copy is fetched now, as setup.ps1 does.
- [`Repair-MovedVenv()`](../../update.ps1#L134): This folder was moved or copied (to an SSD, another drive): its Python environment still names the Python it was made from at the old place, and doesn't start there any more (or would use the other copy's).
- [`Describe()`](../../update.ps1#L150)
- [`Read-Base([string]$file)`](../../update.ps1#L168)
- [`Test-OtherCpuBuild()`](../../update.ps1#L176): The game's last start on this PC stopped because it was built for a processor with more than this one has (a copy moved here from another PC)
- [`Get-MyChannel()`](../../update.ps1#L201)
- [`Read-Channels()`](../../update.ps1#L211): GT5\_UPDATE\_CHANNELS\_FILE: a channels.json on this PC instead of the published one (tests only).
- [`Get-ChannelTag($chans, [string]$name)`](../../update.ps1#L221)
- [`Test-Pulled($chans, [string]$tag)`](../../update.ps1#L230): A release taken back (channels.json "pulled"): an install on it may go to an older one.
- [`ConvertTo-Ver([string]$t)`](../../update.ps1#L234)
- [`Test-TagHere([string]$tag)`](../../update.ps1#L239)
- [`Get-NewestTag()`](../../update.ps1#L244)
- [`Get-ElfHash()`](../../update.ps1#L259)
- [`Get-ModsHash()`](../../update.ps1#L265): The game-code mods (a mod.json that has "patches", as scripts\\lift\_stamp.py counts them) are built into the game.
- [`Get-ExeStamp([string]$f)`](../../update.ps1#L281)
- [`Read-Info([string]$f)`](../../update.ps1#L286)
- [`Write-Info([string]$f, [hashtable]$h)`](../../update.ps1#L294)
- [`Get-LiveBuild([string]$commit)`](../../update.ps1#L299): The build in place, when .gt5\\built.txt still describes it as a build of $commit: its description, else $null.
- [`Test-KeptBuildCurrent()`](../../update.ps1#L307): After a build was put back: it is this version's and still fits the game executable and mods (then an update with nothing new says "Already on", although the converted code on disk is the other version's).
- [`Test-LiveBuildLikely()`](../../update.ps1#L314): An install updated from a version without built.txt: the build in place counts as one of the version being left when no update was left unfinished, it was built on this PC's processor, and it is newer than the game ...
- [`Get-KeptBuild()`](../../update.ps1#L330): The kept build as .gt5\\previous.txt describes it, when gt5.previous.exe is still that file: its description, else $null.
- [`Save-KeptBuild()`](../../update.ps1#L339)
- [`Save-BuiltInfo()`](../../update.ps1#L374): After a successful build: what the build in place is.
- [`Restore-KeptBuild([string]$toCommit)`](../../update.ps1#L382): Going to the version of the kept build, after the switch of this folder: the two builds change places (renames). $true when done; $false = build it as any update does (the reason is said).
- [`Get-FirstLine([string]$f)`](../../update.ps1#L438): .git is hidden, and Explorer leaves hidden folders out of a copy ("select all, copy"). The files are all there, only git knows nothing of them any more.
- [`Get-LostVersions()`](../../update.ps1#L439)
- [`Restore-GitData([string]$dir, [string]$url, [string[]]$names, [switch]$Fill)`](../../update.ps1#L450): Fetches git's data for the files in $dir, which stay as they are, and says which commit they are
- [`Show-GitFolders()`](../../update.ps1#L496): In sight, git's folders go along with the next copy.
- [`Get-BigMinutes([string]$fromRev, [string]$toRev)`](../../update.ps1#L506): Some updates convert and build the whole game again (channels.json "big", or what the code is converted with changed: GT5\\scripts\\update\_estimate.py big). The minutes such an update takes on this PC, 0 for any other one.
- [`Show-BigNotice([int]$mins)`](../../update.ps1#L517)
- [`Resolve-PrevCommit()`](../../update.ps1#L527): The commit of the version this update started from, handed over by update.ps1 itself (-PrevCommit), or found from its name.
- [`Invoke-Fetch([string[]]$GitArgs)`](../../update.ps1#L575)
- [`Test-VulkanInBuild()`](../../update.ps1#L1117)
