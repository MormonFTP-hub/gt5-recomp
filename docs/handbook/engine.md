# Speed, time, memory and starting up

The frame rate, waiting, threads, what happens before the first picture, the logs. 100 files, 1548 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gather\_fast.h](#gather_fasth) | Big-endian indices to vertex references, 8 (16-bit) or 4 (32-bit) at a time, until a block holds the restart value or fewer than a block remain. |
| [test\_gather.c](#test_gatherc) | ld\_gather\_fast + the scalar finish, against the scalar loop alone |
| [test\_remap.c](#test_remapc) | rsx\_vertex\_remap\_build against a plain reference: random draws, compact and scattered index runs, one base or several, repeats, sizes from 2 to 100k. |
| [gt5\_arrayguard.cpp](#gt5_arrayguardcpp) | Impossible script list sizes (wants1207 ttcrash): the Arcade Time Trial abort on 2.11 + Master Mod. |
| [gt5\_auto.cpp](#gt5_autocpp) | What nobody chose and goes by earlier races, set in one place; not set and "auto" mean the same |
| [gt5\_auto.h](#gt5_autoh) | What is on Automatic and goes by how earlier races ran: resolution, shadows, reflections in the cars' paint, exact screen pixels, detail distance, texture ... |
| [gt5\_auto\_api.h](#gt5_auto_apih) | gt5\_auto.cpp for gt5\_extradetail.cpp, all on the refresh thread. |
| [gt5\_autorate.cpp](#gt5_autoratecpp) | Frame rate on Automatic (GT5\_SPEED not set, or "auto"), which everybody has who never chose a rate |
| [gt5\_autorate.h](#gt5_autorateh) | Frame rate on Automatic (gt5\_autorate.cpp). |
| [gt5\_bent.h](#gt5_benth) | A car that has hit something: a wheel points a little elsewhere, the engine gives less (gt5\_damage.cpp, for the games before 2.01, which have nothing like it). |
| [gt5\_busy.cpp](#gt5_busycpp) | What the busy threads do while the processor holds the frame rate back, in the log. |
| [gt5\_busy.h](#gt5_busyh) | gt5\_threadstats.cpp's question to gt5\_busy.cpp. |
| [gt5\_carworkers.cpp](#gt5_carworkerscpp) | More workers for the car jobs (22 Dec 2026). |
| [gt5\_classes.cpp](#gt5_classescpp) | GT5\_CLASSES=1 (off by default), from the next race: fast and slow cars in one race are counted class by class (Burit0). |
| [gt5\_classes.h](#gt5_classesh) | GT5\_CLASSES: a race of fast and slow cars counted class by class (Burit0). Here: which cars make a class, and the places in them |
| [gt5\_cmdpool.cpp](#gt5_cmdpoolcpp) | Room for the drawing commands of a picture (23 Dec 2026). |
| [gt5\_cmdpool.h](#gt5_cmdpoolh) | The memory for a picture's drawing commands (gt5\_cmdpool.cpp). Both from the refresh thread. |
| [gt5\_convert.h](#gt5_converth) | What is made out of a player's files while the game runs: cars of their own (gt5\_owncar.cpp), open roofs (gt5\_openroof.cpp). |
| [gt5\_cpuguard.c](#gt5_cpuguardc) | Does this processor have what this gt5 was built for (GT5\_CPU, CMakeLists.txt)? |
| [gt5\_cpuline.cpp](#gt5_cpulinecpp) | The PC's processor as Windows tells it to a program without administrator rights (see gt5\_cpuline.h for what it can and can't tell) |
| [gt5\_cpuline.h](#gt5_cpulineh) | The PC's processor as Windows tells it to a program without administrator rights |
| [gt5\_cpus.cpp](#gt5_cpuscpp) | Processors this PC's check found calculating wrongly: the game keeps off them. |
| [gt5\_damage.cpp](#gt5_damagecpp) | Damage: dents and loose parts (GT5\_DAMAGE: 1 more, 2 a lot) and damage that slows the car (GT5\_DAMAGE\_CAR: light, strong). |
| [gt5\_damage.h](#gt5_damageh) | The numbers of gt5\_damage.cpp, by themselves so that linux/test\_damage.cpp can go over them. |
| [gt5\_debug.cpp](#gt5_debugcpp) | Debug helpers used by scripts/dbg\_trace.py probes. |
| [gt5\_director.cpp](#gt5_directorcpp) | Replays like on television (GT5\_DIRECTOR): while a replay plays, the port chooses who is in the picture and from where. |
| [gt5\_director\_file.h](#gt5_director_fileh) | A replay's file of the game, found and read outside the game, for the replay director (gt5\_director.cpp). |
| [gt5\_disccopy.cpp](#gt5_disccopycpp) | The game's second copy of itself. |
| [gt5\_disccopy.h](#gt5_disccopyh) | The mark that says "everything is on the hard disk" (gt5\_disccopy.cpp; test\_disccopy.cpp). |
| [gt5\_drivers.cpp](#gt5_driverscpp) | The pose of a driver nobody sees, ten times a second instead of in every picture. |
| [gt5\_ehcatch.cpp](#gt5_ehcatchcpp) | The guest's own script-exception catches, delivered (wants1207 ttcrash, fixes1207 ttcrash2). |
| [gt5\_features.cpp](#gt5_featurescpp) | Which of GT5 Recomp's features work with the game version that is loaded (overhaul 13, "releases"). Nothing here changes what a feature does |
| [gt5\_features.h](#gt5_featuresh) | Which of GT5 Recomp's features work with the game version that is loaded (gt5\_features.cpp). |
| [gt5\_find.cpp](#gt5_findcpp) | The searches in the game's executable (see gt5\_find.h). |
| [gt5\_find.h](#gt5_findh) | The searches GT5\\src makes in the game's executable, in one place (overhaul 13, "releases"). |
| [gt5\_fma\_fix.h](#gt5_fma_fixh) | The fused multiply-add of a build without FMA (GT5\_CPU=avx, sse42), as the FMA instruction gives it. Force-included |
| [gt5\_framerate.cpp](#gt5_frameratecpp) | Frame rate: the game's own 30 fps screens run at 60, and the 60 / 30 setting gets GT5's half-rate switch. |
| [gt5\_governor.cpp](#gt5_governorcpp) | GT5 automatic detail ("the detail governor", lowend60 ledger D1) |
| [gt5\_guestcopy.cpp](#gt5_guestcopycpp) | The game's own memcpy. |
| [gt5\_highfps.cpp](#gt5_highfpscpp) | Frame rate above 60 (GT5\_SPEED = 120, 144, 165, 240, "display", "max", or Automatic, the screen's own: gt5\_autorate.cpp) |
| [gt5\_highfps.h](#gt5_highfpsh) | Frame rate above 60 (gt5\_highfps.cpp): the arithmetic by itself, for GT5\\linux\\test\_highfps.cpp. |
| [gt5\_idlerate.cpp](#gt5_idleratecpp) | Less work for the processor where nobody would see the difference |
| [gt5\_idlerate.h](#gt5_idlerateh) | The decisions of gt5\_idlerate.cpp as plain functions with nothing of the game behind them, so a small test program can check them alone. |
| [gt5\_inflate.h](#gt5_inflateh) | Unpacks a deflate stream (RFC 1951) from memory to memory, for gt5\_unpack.cpp and linux/test\_unpack.cpp. |
| [gt5\_jobwait.cpp](#gt5_jobwaitcpp) | The game's waits for a single SPU job, without a busy thread and with the jobs done sooner. |
| [gt5\_league.cpp](#gt5_leaguecpp) | A ranked race of the league (the launcher's Online \> Races) in the game |
| [gt5\_league.h](#gt5_leagueh) | A ranked race as this PC sees it: who finished where, who touched whom and how hard, how far each car drove in company, and the seconds around a hard contact. |
| [gt5\_lists.h](#gt5_listsh) | Mods/pictures.pak: the game's own small pictures as they are on the player's disc, for the launcher's windows (share\_docs/launcher/app/GamePics.cs reads them). |
| [gt5\_listwait.cpp](#gt5_listwaitcpp) | The game's wait for its SPU job list, without a busy thread. |
| [gt5\_loadwait.cpp](#gt5_loadwaitcpp) | Waiting time: loads, logos and page changes that waited for a PS3's disc, not for the work. |
| [gt5\_longjmp.cpp](#gt5_longjmpcpp) | Setjmp/longjmp for the recompiled build. Adapted from the GT5 Prologue port. |
| [gt5\_memwatch.cpp](#gt5_memwatchcpp) | How full the game's memories are, and a net under them (23 Dec 2026). |
| [gt5\_memwatch.h](#gt5_memwatchh) | See gt5\_memwatch.cpp |
| [gt5\_modelfirst.cpp](#gt5_modelfirstcpp) | The jobs the next picture waits for go first (23 Dec 2026). |
| [gt5\_nearparts.cpp](#gt5_nearpartscpp) | GT5\_NEAR\_PARTS (on unless 0): on the tracks left over from earlier games nothing near the car is left out. |
| [gt5\_nearparts.h](#gt5_nearpartsh) | The work of gt5\_nearparts.cpp on a track in the game's memory, apart from the game (also in linux/test\_nearparts.cpp). |
| [gt5\_onegame.c](#gt5_onegamec) | One game per install: what a start does when another gt5 still runs on the same files. |
| [gt5\_openroof.cpp](#gt5_openroofcpp) | Open roofs: convertibles the game races with their roof on, though its garage has them open. |
| [gt5\_openroof.h](#gt5_openroofh) | Open roofs: which cars, and what is made of them already. gt5\_openroof.cpp has the moment and the notice. |
| [gt5\_owncore.cpp](#gt5_owncorecpp) | A processor core of its own for the drawing thread. |
| [gt5\_owncore.h](#gt5_owncoreh) | A processor core of its own for the thread that draws ("rsx walker"); see gt5\_owncore.cpp. |
| [gt5\_poolmarks.cpp](#gt5_poolmarkscpp) | The memory for a picture's drawing commands, without the reservation marks of earlier pictures. |
| [gt5\_purecall.cpp](#gt5_purecallcpp) | A method of an object that is only half there. |
| [gt5\_reflectturns.h](#gt5_reflectturnsh) | Which of the six faces of the cars' reflections are drawn in this picture. Rules only: no game, no clock, no settings |
| [gt5\_rewind.cpp](#gt5_rewindcpp) | GT5\_REWIND=1 (off by default): hold a button in a race and it runs backwards, let go and drive on from there. |
| [gt5\_rewind.h](#gt5_rewindh) | A race that runs backwards while a button is held (GT5\_REWIND, gt5\_rewind.cpp), for the rest of the port. |
| [gt5\_rewind\_core.h](#gt5_rewind_coreh) | A race's past, kept in a ring, and how it goes back into the game (GT5\_REWIND). Nothing of the game in it |
| [gt5\_rewind\_game.h](#gt5_rewind_gameh) | Where a race lies in the game's memory, for the two that keep it: gt5\_rewind.cpp (the last seconds) and gt5\_racesave.cpp (a file). |
| [gt5\_rewind\_heap.h](#gt5_rewind_heaph) | The game's main heap, read from outside, and the walk along pointers that finds a race's blocks (GT5\_REWIND). Nothing of the game in it; Mem gives the words |
| [gt5\_rigscene.h](#gt5_rigsceneh) | Scenes that come out the same twice, for the test robot (scripts/rig/night.py). Tests only (GT5\_RIG=1): nothing here for players. |
| [gt5\_rigstate.cpp](#gt5_rigstatecpp) | The test rig's state feed (GT5\_RIG=1, Windows; tests only, nothing for players). |
| [gt5\_ringwait.cpp](#gt5_ringwaitcpp) | The car program's wait for room in its output ring, without a busy core. |
| [gt5\_rival.cpp](#gt5_rivalcpp) | The opponents get drivers of our own (GT5\_RIVAL: relaxed, normal, strong; off as delivered). Off: nothing is touched. |
| [gt5\_rival\_driver.h](#gt5_rival_driverh) | Drivers of our own for the game's opponents (gt5\_rival.cpp). They get what every car does now and give each of theirs a pedal and a wheel |
| [gt5\_rival\_people.h](#gt5_rival_peopleh) | Who the opponents are (gt5\_rival.cpp): how each of them drives. The twelve of the rivals' ladder (scripts/ career\_rivals.py) have a character of their own |
| [gt5\_rules.cpp](#gt5_rulescpp) | Race rules from mods: mods/\<name\>/rules.txt says what happens in a race and when (gt5\_rules.h has the language, docs/RACE-RULES.md is for whoever writes one). |
| [gt5\_rules.h](#gt5_rulesh) | Rules of its own that a mod brings along (mods/\<name\>/rules.txt): what happens in a race, and when. |
| [gt5\_sessionwait.cpp](#gt5_sessionwaitcpp) | A race that starts while the one before it is still being put away. |
| [gt5\_shutter.cpp](#gt5_shuttercpp) | A photo's shutter time in a race that stands still (src/menu/gt5\_photo.cpp; what it does and why nothing of the race moves on: gt5\_shutter.h). |
| [gt5\_shutter.h](#gt5_shutterh) | A photo's shutter time (src/menu/gt5\_photo.cpp): the arithmetic, without the game, so that linux/test\_shutter.cpp can check it. |
| [gt5\_skin.h](#gt5_skinh) | Sharper pictures for the cars that came from the older games: a small picture is drawn again at two or four times its size. |
| [gt5\_skin\_bc7.h](#gt5_skin_bc7h) | Pictures packed for the graphics card: BC7, only its mode 6 (one pair of colours with alpha a block, sixteen steps between them). |
| [gt5\_skin\_file.h](#gt5_skin_fileh) | The new pictures of a car on the player's disk: one file a car, in textures/made. Free of the game and of Windows. |
| [gt5\_skin\_lines.h](#gt5_skin_linesh) | Thin lines (panel gaps, door shuts, trim): part of gt5\_skin.h. |
| [gt5\_specdb\_rows.h](#gt5_specdb_rowsh) | One row of a car database table (a SpecDB .dbt file, as gt5\_volread.cpp hands it over), decoded the way the game decodes it. |
| [gt5\_squeeze.cpp](#gt5_squeezecpp) | Windows runs the whole game on two processors and lets the others sleep. |
| [gt5\_squeeze.h](#gt5_squeezeh) | Windows runs the whole game on two processors and lets the others sleep; see gt5\_squeeze.cpp. |
| [gt5\_stillpicture.cpp](#gt5_stillpicturecpp) | The 3D picture stands still: GT5's own half-pixel shift is left out. |
| [gt5\_stillpicture.h](#gt5_stillpictureh) | See gt5\_stillpicture.cpp |
| [gt5\_threadstats.cpp](#gt5_threadstatscpp) | Thread load: how busy each kind of thread was, written to the log (play.err) every 5 seconds: |
| [gt5\_ticks.cpp](#gt5_tickscpp) | GT5 simulation-tick log, catch-up and tick-thread priority, applied at run time (built into gt5: CMakeLists.txt). |
| [gt5\_triple.cpp](#gt5_triplecpp) | Triple screens: each of three screens around the player shows its own direction, as three windows of a car do. |
| [gt5\_triple.h](#gt5_tripleh) | Three screens around the player (gt5\_triple.cpp). Everything answers "no" while they aren't on. |
| [gt5\_tyre\_road.h](#gt5_tyre_roadh) | The rubber on the road (GT5\_TYRES, gt5\_tyres.cpp): a map of half metre squares, found by their place in the world, so it works on every track. |
| [gt5\_tyres.cpp](#gt5_tyrescpp) | GT5\_TYRES=1 (off as it comes): the tyres live. They heat up and cool down, have a window they work best in, wear by the work they do, get flat where they ... |
| [gt5\_tyres.h](#gt5_tyresh) | GT5\_TYRES=1: tyres that heat up, wear, lock flat and pick up marbles, on a road that gets rubber. See gt5\_tyres.cpp. |
| [gt5\_unpack.cpp](#gt5_unpackcpp) | The game's packed files and textures, unpacked by the PC at once. |
| [gt5\_volread.cpp](#gt5_volreadcpp) | Volume reader: finds the shader programs in the game's files before the game draws them, by reading the game's model files with the game's OWN file code. |
| [gt5\_wet.cpp](#gt5_wetcpp) | "Wet road" (GT5\_WET, on unless 0): rain leaves a wet road, puddles, a drying line and a grey sky on every track |
| [gt5\_wet\_rule.h](#gt5_wet_ruleh) | "Wet road" (GT5\_WET): the parts without a game around them. gt5\_wet.cpp uses them, linux/test\_wet.cpp checks them. |

## gather_fast.h

[GT5/patches/gather\_fast.h](../../GT5/patches/gather_fast.h), 35 lines

Big-endian indices to vertex references, 8 (16-bit) or 4 (32-bit) at a time, until a block holds the restart value or fewer than a block remain. Returns how many were done; the caller does the rest one at a time, so a restart is always handled by the ordinary path.

- [`ld_gather_fast(const u8* src, u32 count, int is_u32, int restart_enabled, u32 restart_value, ...)`](../../GT5/patches/gather_fast.h#L4): Big-endian indices to vertex references, 8 (16-bit) or 4 (32-bit) at a time, until a block holds the restart value or fewer than a block remain. Returns how many were done

## test_gather.c

[GT5/patches/test\_gather.c](../../GT5/patches/test_gather.c), 55 lines

ld\_gather\_fast + the scalar finish, against the scalar loop alone: random index buffers of both widths, with and without restart values sprinkled in, all lengths. Refs and cut positions must match.

- [`rnd(void)`](../../GT5/patches/test_gather.c#L12)
- [`one(const u8* src, u32 i, int is_u32, int re, u32 rv, u32 base, out_t* o)`](../../GT5/patches/test_gather.c#L15)
- [`main(void)`](../../GT5/patches/test_gather.c#L22)

## test_remap.c

[GT5/patches/test\_remap.c](../../GT5/patches/test_remap.c), 63 lines

rsx\_vertex\_remap\_build against a plain reference: random draws, compact and scattered index runs, one base or several, repeats, sizes from 2 to 100k. The unique order, the unique count and every occurrence's slot must match first-seen order exactly.

- [`rnd(void)`](../../GT5/patches/test_remap.c#L10)
- [`main(void)`](../../GT5/patches/test_remap.c#L12)

## gt5_arrayguard.cpp

[GT5/src/gt5\_arrayguard.cpp](../../GT5/src/gt5_arrayguard.cpp), 281 lines

Impossible script list sizes (wants1207 ttcrash): the Arcade Time Trial abort on 2.11 + Master Mod.

Settings: `GT5_ARRAY_GUARD`

In the log: `[array-guard]`

- [`ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_arrayguard.cpp#L83): A guest address worth reading through: aligned, inside the guest's user space. The game's own heap (script objects, the lists) is at 0x60000000..0x7FFFFFFF in this port
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_arrayguard.cpp#L90)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_arrayguard.cpp#L98): Reads a guest word only where guest memory can be; 0 elsewhere.
- [`on()`](../../GT5/src/gt5_arrayguard.cpp#L100)
- [`rel()`](../../GT5/src/gt5_arrayguard.cpp#L110): Which release is loaded: the one whose Array.\_\_init\_\_ has its `bl resize` just before init\_ret.
- [`cstr(uint32_t ea, char* out, size_t cap, uint32_t max = 120)`](../../GT5/src/gt5_arrayguard.cpp#L125): A guest C string (printable ASCII only), at most max chars.
- [`type_name(uint32_t obj, char* out, size_t cap, uint32_t* vptr_out)`](../../GT5/src/gt5_arrayguard.cpp#L140): The type name of a guest C++ object (Itanium ABI: typeinfo at vptr - 4, its name at typeinfo + 4).
- [`script_trace(const ppu_context* ctx, const Rel& R, char* out, size_t cap)`](../../GT5/src/gt5_arrayguard.cpp#L156): The script frames on the VM's frame list, newest first, as the game's own trace prints them ("%s:%d;", 2.11 0x009DA30C): an HCodeFrame f has the code object at f+8 and its instruction pointer at f+0xC
- [`gt5_pre_array_resize(ppu_context* ctx)`](../../GT5/src/gt5_arrayguard.cpp#L206): The build-time wrap of the script VM's list resize (this r3, n r4): asked before every run.
- [`gt5_hook_array_resize(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_arrayguard.cpp#L252)
- [`no_room(ppu_context* ctx, const char* what)`](../../GT5/src/gt5_arrayguard.cpp#L261): Lists of bits (a player's crash as a race started, \#266; US 1.00, 31 Dec 2026): a part of the game that ranks up to N things by their strength
- [`gt5_pre_bits_clear(ppu_context* ctx)`](../../GT5/src/gt5_arrayguard.cpp#L274)
- [`gt5_pre_bits_and(ppu_context* ctx)`](../../GT5/src/gt5_arrayguard.cpp#L275)
- [`gt5_hook_bits_clear(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_arrayguard.cpp#L276)
- [`gt5_hook_bits_and(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_arrayguard.cpp#L277)
- [`gt5_array_guard_on(void)`](../../GT5/src/gt5_arrayguard.cpp#L280): For the in-game menu / logs: whether the guard is on.

## gt5_auto.cpp

[GT5/src/gt5\_auto.cpp](../../GT5/src/gt5_auto.cpp), 395 lines, tried by [test\_auto.cpp](../../GT5/linux/test_auto.cpp)

What nobody chose and goes by earlier races, set in one place; not set and "auto" mean the same: resolution (LD\_RES\_TARGET), shadows (LD\_SHADOWS), reflections (LD\_REFLECTIONS), detail distance (PS3\_DETAIL\_DIST), exact screen pixels (LD\_RES\_FILL), texture filtering (LD\_ANISO), smoke (GT5\_SMOKE\_FULL) and more samples than pixels in a race (LD\_FINER; Resolution not chosen either, no DLSS, FSR or XeSS). The rule, two sentences of it, is in gt5\_auto.h.

once a second gt5\_extradetail.cpp measures: pictures shown, the card, the busiest thread, the memory for drawing commands a track loads the rule decides; one \[auto\] line in the log says what holds from now on, and why. Nothing here moves in a race between sessions scratch/measured\_pc.txt, for one card

Settings: `GT5_AUTO_DETAIL`, `GT5_DETAIL`, `GT5_RENDERER`, `GT5_SMOKE_FULL`, `LD_AA`, `LD_ANISO`, `LD_DLSS_SCALE`, `LD_FILL`, `LD_FINER`, `LD_FRAMEGEN`, `LD_REFLECTIONS`, `LD_RES_FILL`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_CAR_DETAIL`, `PS3_DETAIL_DIST`, `PS3_RACE_CARS`, `PS3_SHADOW_REACH`, `PS3_TRACK_SHADOWS`, `PS3_VIDEO_MODE`, `PS3_WORLD_DETAIL`, `PS3_WORLD_ROUGHEST`

In the log: `[auto]`

- [`loading(ppu_context* ctx)`](../../GT5/src/gt5_auto.cpp#L92)
- [`loaded()`](../../GT5/src/gt5_auto.cpp#L102)
- [`hash(uint32_t h, const char* p)`](../../GT5/src/gt5_auto.cpp#L116)
- [`setup_now()`](../../GT5/src/gt5_auto.cpp#L119): The settings a picture's cost depends on.
- [`options()`](../../GT5/src/gt5_auto.cpp#L136): What is left to the rule; the player's own word for the rest, at once.
- [`apply()`](../../GT5/src/gt5_auto.cpp#L191)
- [`first_look()`](../../GT5/src/gt5_auto.cpp#L207): before the renderer's first picture, as far as it goes
- [`recall()`](../../GT5/src/gt5_auto.cpp#L221)
- [`keep()`](../../GT5/src/gt5_auto.cpp#L226): Written on a thread of its own: this one gives the game its beat.
- [`settings()`](../../GT5/src/gt5_auto.cpp#L254): The card and the settings, when they have changed; the window's height, which has no setting.
- [`tell()`](../../GT5/src/gt5_auto.cpp#L284): gt5.exe --prepare-shaders: no renderer's pictures and no beat, one thread. What the next start begins with on this card, from the same file by the same rule; nothing is written.
- [`track_loads()`](../../GT5/src/gt5_auto.cpp#L299)
- [`gt5_auto_distance(void)`](../../GT5/src/gt5_auto.cpp#L320)
- [`gt5_auto_second(bool race, float of60, float full, float card, float thread, float pool)`](../../GT5/src/gt5_auto.cpp#L322)
- [`gt5_auto_beat(void)`](../../GT5/src/gt5_auto.cpp#L337): At every vertical blank. 0 when nothing here is on Automatic.
- [`gt5_auto_find(void)`](../../GT5/src/gt5_auto.cpp#L364)
- [`gt5_auto_scenery(void)`](../../GT5/src/gt5_auto.cpp#L376): Car reflections on Automatic: 1 = the whole track in them now (gt5\_envshadow.cpp). Any thread.
- [`gt5_auto_in_use(const char* key, char* out, size_t n)`](../../GT5/src/gt5_auto.cpp#L380): The value nobody chose, as the setting would have it ("ultra", "2"): what holds now, after what the races took down. 0: `key` isn't left to the rule, or nothing has been decided yet. Any thread.

## gt5_auto.h

[GT5/src/gt5\_auto.h](../../GT5/src/gt5_auto.h), 272 lines, tried by [test\_auto.cpp](../../GT5/linux/test_auto.cpp)

What is on Automatic and goes by how earlier races ran: resolution, shadows, reflections in the cars' paint, exact screen pixels, detail distance, texture filtering, smoke, more samples than pixels. The rule of gt5\_auto.cpp on its own, for linux/test\_auto.cpp. In two sentences:

The picture starts at what suits the graphics card; it gets less only after races that didn't hold 60 pictures a second, and gets that back when there is time for it at 60. More than that is drawn only while the PC shows the screen's full rate with time to spare.

So a rate above 60 never costs any of the picture, and no extra costs any of the rate. Decided while a track loads; only the samples beyond the window's pixels also go in the middle of a race, when a track turns out too much for them (relieve()).

- [`gt5_auto_measure::tenths::add(float share)`](../../GT5/src/gt5_auto.h#L33)
- [`gt5_auto_measure::tenths::busiest()`](../../GT5/src/gt5_auto.h#L34): in the busiest tenth of them; below 0: not known
- [`gt5_auto_measure::second(float of60, float full, float card_worked, float busiest, float commands)`](../../GT5/src/gt5_auto.h#L43): of60, full: the pictures shown, 1 = 60 a second, 1 = the screen's rate. The others: shares of the second, below 0 = not known.
- [`gt5_auto_measure::enough()`](../../GT5/src/gt5_auto.h#L53)
- [`gt5_auto_rule::plan::operator==(const plan& o)`](../../GT5/src/gt5_auto.h#L66)
- [`gt5_auto_rule::options::any()`](../../GT5/src/gt5_auto.h#L74)
- [`gt5_auto_rule::factor(int distance)`](../../GT5/src/gt5_auto.h#L76)
- [`gt5_auto_rule::class_of(unsigned own_mb, bool shared)`](../../GT5/src/gt5_auto.h#L85)
- [`gt5_auto_rule::ladder(plan (&out)[kRungs], int* base)`](../../GT5/src/gt5_auto.h#L95): Every plan there is for this PC, the least first. base: the last one that belongs to the start; what comes after it is extra.
- [`gt5_auto_rule::within(const plan& a, const plan& b)`](../../GT5/src/gt5_auto.h#L135)
- [`gt5_auto_rule::rung_of(const plan (&l)[kRungs], int n, const plan& q)`](../../GT5/src/gt5_auto.h#L140)
- [`gt5_auto_rule::start(int klass, int lines)`](../../GT5/src/gt5_auto.h#L142): The start: what belongs to this card, with as many lines as the launcher guessed for it.
- [`gt5_auto_rule::cost(const plan& q)`](../../GT5/src/gt5_auto.h#L156): What a picture costs the card, against 1080 lines with High shadows. Three quarters go by the number of pixels, the rest by the points shadows and reflections are drawn with.
- [`gt5_auto_rule::lines(const plan& q)`](../../GT5/src/gt5_auto.h#L163)
- [`gt5_auto_rule::finer(const plan& q)`](../../GT5/src/gt5_auto.h#L164): only on top of the window's own lines
- [`gt5_auto_rule::exact(const plan& q)`](../../GT5/src/gt5_auto.h#L165): it makes a difference
- [`gt5_auto_rule::load()`](../../GT5/src/gt5_auto.h#L169): Returns true when the plan changed.
- [`gt5_auto_rule::relieve(float of60, float card_worked)`](../../GT5/src/gt5_auto.h#L212): A second of it. true: the 3D view has fewer samples from here. The Nuerburgring's GP course needs twice what an oval does
- [`gt5_auto_rule::other_setup()`](../../GT5/src/gt5_auto.h#L229): Other settings: what was too much may fit now.
- [`gt5_auto_rule::write(char* b, size_t size, uint32_t card, uint32_t setup)`](../../GT5/src/gt5_auto.h#L232)
- [`gt5_auto_rule::read(const char* b, uint32_t card, uint32_t setup)`](../../GT5/src/gt5_auto.h#L239): Takes what is there (a file of the builds before has the plan alone); false: another card's, or no such file.
- [`gt5_auto_rule::say(const char* s)`](../../GT5/src/gt5_auto.h#L268)
- [`gt5_auto_rule::go(const plan& q, const char* s)`](../../GT5/src/gt5_auto.h#L270)

## gt5_auto_api.h

[GT5/src/gt5\_auto\_api.h](../../GT5/src/gt5_auto_api.h), 15 lines

gt5\_auto.cpp for gt5\_extradetail.cpp, all on the refresh thread.

## gt5_autorate.cpp

[GT5/src/gt5\_autorate.cpp](../../GT5/src/gt5_autorate.cpp), 182 lines, tried by [test\_autorate.cpp](../../GT5/linux/test_autorate.cpp)

Frame rate on Automatic (GT5\_SPEED not set, or "auto"), which everybody has who never chose a rate: the screen's own rate, from the first picture on, in races, replays and menus. A PC that doesn't reach it draws as many as it can, and gt5\_highfps.cpp keeps the movement even. Nothing is measured and nothing is kept.

In the log: `[frame-rate]`

- [`gt5_autorate_battery(const char* folder =)`](../../GT5/src/gt5_autorate.cpp#L46): 1 when a laptop runs on its battery, 0 when not or when there is none. For the test: a folder in place of Linux's own.
- [`on_battery()`](../../GT5/src/gt5_autorate.cpp#L77): The battery, asked on a thread of its own: on Linux the question can go to the laptop's own controller and take milliseconds, and this is the thread that gives the game its beat.
- [`keep_time(bool automatic)`](../../GT5/src/gt5_autorate.cpp#L94)
- [`gt5_autorate_beat(void)`](../../GT5/src/gt5_autorate.cpp#L156): At every vblank beat.

## gt5_autorate.h

[GT5/src/gt5\_autorate.h](../../GT5/src/gt5_autorate.h), 5 lines, tried by [test\_autorate.cpp](../../GT5/linux/test_autorate.cpp)

Frame rate on Automatic (gt5\_autorate.cpp).

## gt5_bent.h

[GT5/src/gt5\_bent.h](../../GT5/src/gt5_bent.h), 123 lines

A car that has hit something: a wheel points a little elsewhere, the engine gives less (gt5\_damage.cpp, for the games before 2.01, which have nothing like it). Plain numbers without the game, so that linux/test\_damage.cpp can drive cars into walls.

- [`gt5bent::level(int how)`](../../GT5/src/gt5_bent.h#L17)
- [`gt5bent::clamp(float v, float lo, float hi)`](../../GT5/src/gt5_bent.h#L22)
- [`gt5bent::Car::whole()`](../../GT5/src/gt5_bent.h#L41)
- [`gt5bent::Car::hurt()`](../../GT5/src/gt5_bent.h#L42)
- [`gt5bent::Car::still(int how)`](../../GT5/src/gt5_bent.h#L44): It goes away gently, over the last three seconds.
- [`gt5bent::Car::toe(int i, float v, int how)`](../../GT5/src/gt5_bent.h#L46): How far wheel i points elsewhere at that speed. A car that hardly rolls isn't pushed about by it.
- [`gt5bent::Car::power(int how)`](../../GT5/src/gt5_bent.h#L47)
- [`gt5bent::Car::hit(const In& n, int how)`](../../GT5/src/gt5_bent.h#L49)
- [`gt5bent::Car::further(const In& n)`](../../GT5/src/gt5_bent.h#L79): Further on than it can have driven: it was put there.
- [`gt5bent::Car::step(const In& n, int how)`](../../GT5/src/gt5_bent.h#L85)

## gt5_busy.cpp

[GT5/src/gt5\_busy.cpp](../../GT5/src/gt5_busy.cpp), 954 lines, tried by [test\_busy.cpp](../../GT5/linux/test_busy.cpp)

What the busy threads do while the processor holds the frame rate back, in the log.

In the log: `[busy]`

- [`Table::clear()`](../../GT5/src/gt5_busy.cpp#L81)
- [`Table::add(uint64_t key)`](../../GT5/src/gt5_busy.cpp#L82)
- [`Table::take_top(Count* out)`](../../GT5/src/gt5_busy.cpp#L91): the biggest, taken out
- [`function_start(uintptr_t pc)`](../../GT5/src/gt5_busy.cpp#L109)
- [`module_of(uintptr_t pc)`](../../GT5/src/gt5_busy.cpp#L133)
- [`own_module()`](../../GT5/src/gt5_busy.cpp#L139)
- [`export_before(uintptr_t m, uintptr_t pc, const char** name)`](../../GT5/src/gt5_busy.cpp#L141): The library's own table of names: the nearest name at or before pc, and where it starts. 0: none.
- [`library_function(uintptr_t m, uintptr_t pc, const char** name)`](../../GT5/src/gt5_busy.cpp#L162): The start of the library function pc is in: a named one, or one of its own (then \*name stays NULL). 0: not known.
- [`module_name(uintptr_t m, char* out, size_t n)`](../../GT5/src/gt5_busy.cpp#L169)
- [`function_start(uintptr_t pc)`](../../GT5/src/gt5_busy.cpp#L180)
- [`module_of(uintptr_t pc)`](../../GT5/src/gt5_busy.cpp#L186)
- [`own_module()`](../../GT5/src/gt5_busy.cpp#L191)
- [`picked_function(uintptr_t f)`](../../GT5/src/gt5_busy.cpp#L198): The functions a C library has in several versions and picks one of by the processor: dladdr doesn't know the versions' names
- [`library_function(uintptr_t, uintptr_t pc, const char** name)`](../../GT5/src/gt5_busy.cpp#L213)
- [`build_id(dl_phdr_info* i, size_t, void* out)`](../../GT5/src/gt5_busy.cpp#L225): The C library's build, for looking up afterwards what "libc+1A2B0" is.
- [`module_name(uintptr_t m, char* out, size_t n)`](../../GT5/src/gt5_busy.cpp#L245)
- [`key_of(uintptr_t pc)`](../../GT5/src/gt5_busy.cpp#L255)
- [`name_of(uint64_t key, char* out, size_t n)`](../../GT5/src/gt5_busy.cpp#L275)
- [`unwind(CONTEXT* c, size_t have, uintptr_t* chain)`](../../GT5/src/gt5_busy.cpp#L304)
- [`unwind(const uintptr_t* stack, uintptr_t* chain)`](../../GT5/src/gt5_busy.cpp#L330)
- [`add_job(uint32_t job, bool asleep, uintptr_t pc, const uintptr_t* chain)`](../../GT5/src/gt5_busy.cpp#L354)
- [`short_name(const char* s, char* out, size_t n)`](../../GT5/src/gt5_busy.cpp#L367): "gt5\_w01599C80\_spu\_func\_00018F04\_sv" -\> "w01599C80:00018F04"
- [`say_jobs(unsigned looks)`](../../GT5/src/gt5_busy.cpp#L375): A line for each of the jobs that ran in the most looks.
- [`say_draw_waits(unsigned looks)`](../../GT5/src/gt5_busy.cpp#L456): Where the drawing thread was asleep: the function that waited and up to three that called it, the most frequent first.
- [`pc_now(HANDLE h, bool* asleep, uintptr_t* chain)`](../../GT5/src/gt5_busy.cpp#L504)
- [`now_s()`](../../GT5/src/gt5_busy.cpp#L533)
- [`nap(int ms)`](../../GT5/src/gt5_busy.cpp#L540)
- [`on_look(int, siginfo_t*, void* uc)`](../../GT5/src/gt5_busy.cpp#L545)
- [`now_s()`](../../GT5/src/gt5_busy.cpp#L556)
- [`nap(int ms)`](../../GT5/src/gt5_busy.cpp#L562)
- [`pc_now(int tid, bool* asleep, uintptr_t* chain)`](../../GT5/src/gt5_busy.cpp#L564): A thread that sleeps is left alone: the signal would end its wait early.
- [`guest64(uint32_t a)`](../../GT5/src/gt5_busy.cpp#L610)
- [`add_callers(const ppu_thread_info* t)`](../../GT5/src/gt5_busy.cpp#L619): The places the thread's calls return to, through the frames on the game's own stack: a frame's first word is the frame before it, whose third word keeps the return address. Each place counts once a look.
- [`find_thread(const char* name)`](../../GT5/src/gt5_busy.cpp#L640): "ppu \<guest name\>"; the system may have cut it
- [`put(char* line, size_t size, const char* head, Table& t, unsigned looks, int most, ...)`](../../GT5/src/gt5_busy.cpp#L651): programs: a second line, with the sum for each SPU program: its converted and its native functions.
- [`put_places(char* line, size_t size, unsigned looks)`](../../GT5/src/gt5_busy.cpp#L710): The drawing thread's busiest places, by function and distance from its start.
- [`waits_now()`](../../GT5/src/gt5_busy.cpp#L729)
- [`say_waits(const Waits& a, double s)`](../../GT5/src/gt5_busy.cpp#L737)
- [`look(const char* what, const unsigned long* tid, int n, double used, const ppu_thread_info* t)`](../../GT5/src/gt5_busy.cpp#L749): what: the start of the line; one thread, or several of a kind looked at in turn. game: its frames are the game's own.
- [`load_look(LPVOID)`](../../GT5/src/gt5_busy.cpp#L843): While a race loads one thread of the game does most of the work (reading, unpacking, putting the data in place) and nothing else is at its limit, so gt5\_busy\_period doesn't look. This finds that thread and does.
- [`gt5_busy_load(void)`](../../GT5/src/gt5_busy.cpp#L875)
- [`gt5_busy_period(const gt5_busy_thread* th, int n, double whole, unsigned long cores, double up_s)`](../../GT5/src/gt5_busy.cpp#L887)
- [`gt5_busy_period(const gt5_busy_thread*, int, double, unsigned long, double)`](../../GT5/src/gt5_busy.cpp#L951)
- [`gt5_busy_load(void)`](../../GT5/src/gt5_busy.cpp#L952)

## gt5_busy.h

[GT5/src/gt5\_busy.h](../../GT5/src/gt5_busy.h), 17 lines, tried by [test\_busy.cpp](../../GT5/linux/test_busy.cpp)

gt5\_threadstats.cpp's question to gt5\_busy.cpp.

## gt5_carworkers.cpp

[GT5/src/gt5\_carworkers.cpp](../../GT5/src/gt5_carworkers.cpp), 126 lines

More workers for the car jobs (22 Dec 2026).

The jobs that prepare every car part for the graphics side ("GPUSyncArray", some 700 a frame in a full race) run on the PlayStation's SPUs less one: 4 of them. The game takes the number from its SPU manager once, at start-up, and sizes everything by it: the job list's worker limit, the output rings (one per worker, the game's struct has room for six) and each ring's label. The port has seven worker threads, so in the car part of a frame three of them slept while the drawing waited for car jobs (player recordings: 27.6 fps on a Steam Deck, drawing busy 38 % of that time).

In the log: `[car-workers]`

- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_carworkers.cpp#L42)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_carworkers.cpp#L47)
- [`logical_processors()`](../../GT5/src/gt5_carworkers.cpp#L53)
- [`getter(ppu_context* ctx)`](../../GT5/src/gt5_carworkers.cpp#L66)
- [`find_all()`](../../GT5/src/gt5_carworkers.cpp#L85)

## gt5_classes.cpp

[GT5/src/gt5\_classes.cpp](../../GT5/src/gt5_classes.cpp), 164 lines, tried by [test\_classes.cpp](../../GT5/linux/test_classes.cpp)

GT5\_CLASSES=1 (off by default), from the next race: fast and slow cars in one race are counted class by class (Burit0).

Classes A, B and C are made from the race's own cars, by power for weight (gt5\_classes.h: split), out of the list of cars the game writes from the player's disc (mods\\car\_facts.txt): the standard car's numbers, not the tuned one's. Cars much alike: no classes, and nothing is shown. The running order names the cars with their class before them (gt5\_passcard.cpp), a small plate says the player's place in the class, and once the player has finished, a card says the first three of each. The race itself, its results page, its prizes and the save stay the game's.

Log: "\[classes\] ..." once for every race.

Settings: `GT5_CLASSES`

In the log: `[classes]`

- [`read_facts()`](../../GT5/src/gt5_classes.cpp#L43): label, number, name, name without maker, maker, year, level, price, PS, kgfm, rev limit, kg, ...
- [`read_setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_classes.cpp#L66)
- [`take_result(const int* order, int n, int me)`](../../GT5/src/gt5_classes.cpp#L73): The first three of each class and the player, in the race's order as it stands.
- [`gt5_classes_start(void)`](../../GT5/src/gt5_classes.cpp#L92)
- [`gt5_classes_wanted(void)`](../../GT5/src/gt5_classes.cpp#L100)
- [`gt5_classes_letter(uint32_t slot)`](../../GT5/src/gt5_classes.cpp#L102)
- [`gt5_classes_field(const uint64_t* car, int n)`](../../GT5/src/gt5_classes.cpp#L107)
- [`gt5_classes_update(const int* order, int n, int me, int finished)`](../../GT5/src/gt5_classes.cpp#L134)
- [`gt5_classes_read(Gt5ClassView* out)`](../../GT5/src/gt5_classes.cpp#L155)

## gt5_classes.h

[GT5/src/gt5\_classes.h](../../GT5/src/gt5_classes.h), 96 lines, tried by [test\_classes.cpp](../../GT5/linux/test_classes.cpp)

GT5\_CLASSES: a race of fast and slow cars counted class by class (Burit0). Here: which cars make a class, and the places in them (no game needed: linux/test\_classes.cpp). The rest is gt5\_classes.cpp, the drawing gt5\_menu\_ui.cpp.

- [`classes::split(const float* pace, int n, int* cls)`](../../GT5/src/gt5_classes.h#L40): pace: power for weight of each car, 0 not known. cls: 0 = the fastest class, -1 = pace not known. How many classes; 1 = none.
- [`classes::place(const int* cls, const int* order, int n, int me, int* of)`](../../GT5/src/gt5_classes.h#L77): The place of entry `me` among its class, 1-based; \*of: how many are in it. 0: no class, or that isn't an order.

## gt5_cmdpool.cpp

[GT5/src/gt5\_cmdpool.cpp](../../GT5/src/gt5_cmdpool.cpp), 144 lines, tried by [test\_cmdpool.cpp](../../GT5/linux/test_cmdpool.cpp)

Room for the drawing commands of a picture (23 Dec 2026).

The game keeps two pools of 9,088 KB, one a picture in turn. The SPU jobs that prepare the models take their memory for drawing commands from it: at least 16 KB each, a car close to the camera some 220 KB. That was enough for what the PlayStation could draw. With a larger detail distance the port draws more and finer cars, and a full field on the screen needs more. A job that got no memory ran into its emergency stop: the program ended on the console, and here its lane, the picture and the game stood still for good (KDBNR78, v1.0.2: 46 cars a picture, detail distance x 1.6).

In the log: `[cmd-pool]`, `[job-stop]`

- [`be(const unsigned char* p)`](../../GT5/src/gt5_cmdpool.cpp#L41)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_cmdpool.cpp#L42)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_cmdpool.cpp#L43)
- [`is_pool(uint32_t ea)`](../../GT5/src/gt5_cmdpool.cpp#L50): The pool at ea: its first line says so itself.
- [`search()`](../../GT5/src/gt5_cmdpool.cpp#L56): A little of the game's heap at every beat, until both pools are known.
- [`give_up(spu_context* ctx, uint32_t)`](../../GT5/src/gt5_cmdpool.cpp#L71): The job's place in the commands: among its parameters {the pool, x, y, z, the place, ..}, in every version. Only the jobs that use the pool have an emergency stop (1).
- [`find_all()`](../../GT5/src/gt5_cmdpool.cpp#L93)
- [`gt5_cmdpool_share()`](../../GT5/src/gt5_cmdpool.cpp#L120)
- [`gt5_cmdpool_beat()`](../../GT5/src/gt5_cmdpool.cpp#L122)

## gt5_cmdpool.h

[GT5/src/gt5\_cmdpool.h](../../GT5/src/gt5_cmdpool.h), 6 lines, tried by [test\_cmdpool.cpp](../../GT5/linux/test_cmdpool.cpp)

The memory for a picture's drawing commands (gt5\_cmdpool.cpp). Both from the refresh thread.

## gt5_convert.h

[GT5/src/gt5\_convert.h](../../GT5/src/gt5_convert.h), 180 lines, tried by [test\_convert.cpp](../../GT5/linux/test_convert.cpp)

What is made out of a player's files while the game runs: cars of their own (gt5\_owncar.cpp), open roofs (gt5\_openroof.cpp).

A script of GT5\\scripts does it, with the install's own Python: without a window, after everything else on the PC, and it ends with the game. Everything stands in one queue, so there is never more than one of them, whoever asks.

- [`gt5convert::read_file(const std::filesystem::path& p, std::vector<uint8_t>* o)`](../../GT5/src/gt5_convert.h#L28)
- [`gt5convert::text_of(const std::filesystem::path& p)`](../../GT5/src/gt5_convert.h#L43)
- [`gt5convert::write_whole(const std::filesystem::path& p, const void* d, size_t n)`](../../GT5/src/gt5_convert.h#L45): there in one piece or not at all
- [`gt5convert::stamp_of(const std::vector<uint8_t>& b, const std::string& more)`](../../GT5/src/gt5_convert.h#L64): Of what something was made: the same again only when this is the same.
- [`gt5convert::python_path()`](../../GT5/src/gt5_convert.h#L74): The install's own Python.
- [`gt5convert::for_good(int r)`](../../GT5/src/gt5_convert.h#L90)
- [`gt5convert::python(const std::vector<std::filesystem::path>& args, const std::filesystem::path& said, ...)`](../../GT5/src/gt5_convert.h#L91)
- [`gt5convert::add(std::function<void()> job)`](../../GT5/src/gt5_convert.h#L157): Done one after the other, in the order it came, on a thread that is there while there is something to do.

## gt5_cpuguard.c

[GT5/src/gt5\_cpuguard.c](../../GT5/src/gt5_cpuguard.c), 355 lines

Does this processor have what this gt5 was built for (GT5\_CPU, CMakeLists.txt)?

The game code is compiled for one processor level (avx2, avx-fma, avx, sse42); on a processor without one of its instructions it used to stop at once with "illegal instruction" and no word. This file asks the processor (cpuid) and the system (xgetbv: does it keep the AVX registers?) first, and when something is missing says so in plain words and ends the game before any of that code has run.

Settings: `GT5_LAUNCHER_LANG`, `GT5_MENU_LANG`

In the log: `[cpu]`

- [`gt5_cpuid(unsigned leaf, unsigned sub, unsigned r[4])`](../../GT5/src/gt5_cpuguard.c#L68): what the processor has
- [`gt5_xgetbv0(void)`](../../GT5/src/gt5_cpuguard.c#L79): XCR0, only where cpuid says the system has turned XSAVE on (else xgetbv is itself illegal)
- [`gt5_cpu_features(void)`](../../GT5/src/gt5_cpuguard.c#L90): The GT5\_CPU\_\* bits this processor and this system support.
- [`gt5_cpu_needs(int level)`](../../GT5/src/gt5_cpuguard.c#L124): What a level's code uses (CMakeLists.txt's flags; the runtime's -msse4.1 at every level).
- [`gt5_cpu_names(unsigned m, char* out, size_t n)`](../../GT5/src/gt5_cpuguard.c#L133): the names of the bits in m, in order, space separated
- [`gt5_cpu_verdict(int level, unsigned have)`](../../GT5/src/gt5_cpuguard.c#L146): The check, without its side effects: 0 when the processor has everything level needs, else 1 when the game can be built again for it (it has at least what sse42 needs), 2 when it can't run the game at all.
- [`gt5_probe_ssse3(void)`](../../GT5/src/gt5_cpuguard.c#L160)
- [`gt5_probe_sse41(void)`](../../GT5/src/gt5_cpuguard.c#L161)
- [`gt5_probe_sse42(void)`](../../GT5/src/gt5_cpuguard.c#L162)
- [`gt5_probe_popcnt(void)`](../../GT5/src/gt5_cpuguard.c#L168)
- [`gt5_probe_avx(void)`](../../GT5/src/gt5_cpuguard.c#L169): a ymm op: faults also when the system doesn't keep the YMM registers
- [`gt5_probe_fma(void)`](../../GT5/src/gt5_cpuguard.c#L174)
- [`gt5_probe_avx2(void)`](../../GT5/src/gt5_cpuguard.c#L175): integer ymm
- [`gt5_probe_bmi1(void)`](../../GT5/src/gt5_cpuguard.c#L180)
- [`gt5_probe_bmi2(void)`](../../GT5/src/gt5_cpuguard.c#L181)
- [`gt5_probe_movbe(void)`](../../GT5/src/gt5_cpuguard.c#L187)
- [`gt5_probe_lzcnt(void)`](../../GT5/src/gt5_cpuguard.c#L194): never faults: without LZCNT its bytes run as BSR, which gives 0 here
- [`gt5_cpu_try(int (*fn)(void))`](../../GT5/src/gt5_cpuguard.c#L206)
- [`gt5_cpu_sigill(int sig)`](../../GT5/src/gt5_cpuguard.c#L215)
- [`gt5_cpu_try(int (*fn)(void))`](../../GT5/src/gt5_cpuguard.c#L216)
- [`gt5_cpu_probe(unsigned missing)`](../../GT5/src/gt5_cpuguard.c#L230): The features of `missing` that run here.
- [`gt5_cpu_decide(int level, unsigned* have, unsigned (*probe)(unsigned), unsigned* carried)`](../../GT5/src/gt5_cpuguard.c#L239): The decision: CPUID's set, then what the probe lets through of what the level still lacks (\*carried). The probe is a parameter so the test can stand in for it.
- [`gt5_cpu_env(const char* name, char* buf, DWORD n)`](../../GT5/src/gt5_cpuguard.c#L255)
- [`gt5_cpu_env(const char* name, char* buf, size_t n)`](../../GT5/src/gt5_cpuguard.c#L262)
- [`gt5_cpu_box(int level, int what)`](../../GT5/src/gt5_cpuguard.c#L272)
- [`gt5_cpu_guard_run(void)`](../../GT5/src/gt5_cpuguard.c#L302): The guard itself. Returns 0 (the CRT's initializer contract) or doesn't return.

## gt5_cpuline.cpp

[GT5/src/gt5\_cpuline.cpp](../../GT5/src/gt5_cpuline.cpp), 284 lines

The PC's processor as Windows tells it to a program without administrator rights (see gt5\_cpuline.h for what it can and can't tell): for the in-game menu's readout, and a log line.

\[cpu\] whole PC 54 % busy, the game 38 % of all 16 processors, clock 4.1 GHz on average (base 3.2), thermal zone 28 C, unchanged so far (an ACPI zone, likely not a processor sensor)

Log (play.err): every 30 s while Run cooler (GT5\_COOL) is on, so its testers can send what it did; GT5\_CPU\_LOG=\<seconds\> (5 to 600) for the line at any level, e.g. for a before-and-after with Run cooler off; GT5\_CPU\_LOG=0 none. The menu (F1, its readout): one more line, one look a second while it is on the screen, also only while one of the two is on. Nothing runs otherwise: the thread starts at the first ask and waits on an event while nobody wants numbers.

Settings: `GT5_COOL`, `GT5_CPU_LOG`

In the log: `[cpu]`

- [`Pdh::load()`](../../GT5/src/gt5_cpuline.cpp#L60)
- [`Pdh::start()`](../../GT5/src/gt5_cpuline.cpp#L75)
- [`Pdh::stop()`](../../GT5/src/gt5_cpuline.cpp#L96)
- [`Pdh::one(PDH_HCOUNTER c, double* out)`](../../GT5/src/gt5_cpuline.cpp#L103): One counter's value; false when Windows has none (yet).
- [`Pdh::each(PDH_HCOUNTER c, bool highest, double* out)`](../../GT5/src/gt5_cpuline.cpp#L114): Every instance of a wildcard counter: the highest (or lowest) value and how many there are.
- [`now_ms()`](../../GT5/src/gt5_cpuline.cpp#L143)
- [`ft64(const FILETIME& f)`](../../GT5/src/gt5_cpuline.cpp#L144)
- [`log_period_s()`](../../GT5/src/gt5_cpuline.cpp#L147): Seconds between log lines, 0 = none.
- [`sampler()`](../../GT5/src/gt5_cpuline.cpp#L154)
- [`start()`](../../GT5/src/gt5_cpuline.cpp#L236)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_cpuline.cpp#L247)
- [`loaded()`](../../GT5/src/gt5_cpuline.cpp#L252)
- [`gt5_cpuline_get(cpuline::Numbers* out)`](../../GT5/src/gt5_cpuline.cpp#L265)

## gt5_cpuline.h

[GT5/src/gt5\_cpuline.h](../../GT5/src/gt5_cpuline.h), 82 lines

The PC's processor as Windows tells it to a program without administrator rights: the whole PC's use, the game's share, the average clock, and the warmest ACPI thermal zone where the PC has one. The sampler is gt5\_cpuline.cpp (Windows); this header holds the parts without Windows calls, so a small test program can check them, and the type the in-game menu reads.

In the log: `[cpu]`

- [`cpuline::zone_celsius(double tenths_kelvin)`](../../GT5/src/gt5_cpuline.h#L30): A zone's "High Precision Temperature" is in tenths of a kelvin.
- [`cpuline::ZoneWatch::see(float c)`](../../GT5/src/gt5_cpuline.h#L36)
- [`cpuline::share_pct(unsigned long long cpu_100ns, unsigned long long wall_100ns, int cpus)`](../../GT5/src/gt5_cpuline.h#L45): The game's share of all processors from its process time (100 ns units) over the wall time (100 ns units).
- [`cpuline::log_text(const Numbers& v, char* out, int cap)`](../../GT5/src/gt5_cpuline.h#L53): The log line's words after "\[cpu\] ", without the newline. Returns the length written.

## gt5_cpus.cpp

[GT5/src/gt5\_cpus.cpp](../../GT5/src/gt5_cpus.cpp), 202 lines

Processors this PC's check found calculating wrongly: the game keeps off them.

The install's processor check (pc-check.ps1 with GT5\\scripts\\pc\_check.py; the installer, setup and updates run it) gives the same small jobs to every logical processor and compares the answers. The processors that gave a different answer are written to .gt5\\pc-check.json in the install folder, with the processor's name and how many logical processors it has: {"bad": \[0, 1\], "logical": 32, "processor": "Intel(R) Core(TM) i9-14900KF", "found": "2026-12-10", "when": "..."} The build tools keep off them (pc-check.ps1), and so does the launcher with everything it starts. This keeps gt5.exe itself off them however it was started (play.bat by hand, a shortcut of its own): before main, so before the game's first thread, the process's processor set leaves them out, and every thread inherits it.

In the log: `[cpu]`

- [`read_record(char* buf, size_t cap)`](../../GT5/src/gt5_cpus.cpp#L30): The record's text (at most 64 KB), or false when there is none.
- [`find_value(const char* js, const char* key)`](../../GT5/src/gt5_cpus.cpp#L62): The value after "key": in a small JSON object (no nesting is needed here), or NULL.
- [`read_string(const char* p, char* out, size_t cap)`](../../GT5/src/gt5_cpus.cpp#L77): A string value, plain characters only (the processor's name, a date); "" when it is not a string.
- [`trim(char* s)`](../../GT5/src/gt5_cpus.cpp#L89)
- [`list_text(uint64_t bad, char* out, size_t cap)`](../../GT5/src/gt5_cpus.cpp#L98): "0", "0 and 1", "0, 1 and 4"
- [`popcount64(uint64_t v)`](../../GT5/src/gt5_cpus.cpp#L109)
- [`keep_off_bad_processors()`](../../GT5/src/gt5_cpus.cpp#L116)

## gt5_damage.cpp

[GT5/src/gt5\_damage.cpp](../../GT5/src/gt5_damage.cpp), 282 lines, tried by [test\_damage.cpp](../../GT5/linux/test_damage.cpp)

Damage: dents and loose parts (GT5\_DAMAGE: 1 more, 2 a lot) and damage that slows the car (GT5\_DAMAGE\_CAR: light, strong).

Settings: `GT5_DAMAGE`, `GT5_DAMAGE_CAR`, `GT5_LAN`

In the log: `[damage]`

- [`where()`](../../GT5/src/gt5_damage.cpp#L48)
- [`wanted()`](../../GT5/src/gt5_damage.cpp#L58)
- [`suffering()`](../../GT5/src/gt5_damage.cpp#L63)
- [`dents()`](../../GT5/src/gt5_damage.cpp#L73): The game writes its numbers once as it starts, before the first car: from then on they are there to be changed.
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_damage.cpp#L85)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_damage.cpp#L88)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_damage.cpp#L89)
- [`plain(uint32_t ea)`](../../GT5/src/gt5_damage.cpp#L90)
- [`now_ms()`](../../GT5/src/gt5_damage.cpp#L105)
- [`own_found()`](../../GT5/src/gt5_damage.cpp#L107)
- [`of(uint32_t p, bool make)`](../../GT5/src/gt5_damage.cpp#L113)
- [`none()`](../../GT5/src/gt5_damage.cpp#L126)
- [`say(const Mine& m, gt5bent::What what, bool mine)`](../../GT5/src/gt5_damage.cpp#L128)
- [`keep(void* to)`](../../GT5/src/gt5_damage.cpp#L145)
- [`put_back(const void* from)`](../../GT5/src/gt5_damage.cpp#L146)
- [`moves(void* kept, uint32_t (*to)(uint32_t))`](../../GT5/src/gt5_damage.cpp#L147)
- [`car_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_damage.cpp#L155)
- [`loaded()`](../../GT5/src/gt5_damage.cpp#L156)
- [`gt5_pre_part_hang(ppu_context* ctx)`](../../GT5/src/gt5_damage.cpp#L169): wrap:part\_hang in src/native/ppu\_natives.txt: a part is about to be hung on a car.
- [`gt5_hook_part_hang(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_damage.cpp#L181)
- [`gt5_damage_race(uint8_t* d)`](../../GT5/src/gt5_damage.cpp#L184): From gt5\_rain.cpp's gt5\_pre\_race\_live: a race is about to be set up from these numbers (type at +4: 0 a race, 1 .. 4 trials; +0x48 online).
- [`gt5_damage_before(uint32_t ctx)`](../../GT5/src/gt5_damage.cpp#L209): From gt5\_tyres.cpp's two hooks (r3: a car's step context, +8 its physics state, +16 where its wheels touch) and gt5\_chat.cpp's one. before
- [`gt5_damage_bend(uint32_t ctx)`](../../GT5/src/gt5_damage.cpp#L222): after the grip is set up, the forces come next: a bent wheel points elsewhere.
- [`gt5_damage_step(uint32_t ctx)`](../../GT5/src/gt5_damage.cpp#L239)
- [`gt5_damage_engine(uint32_t state)`](../../GT5/src/gt5_damage.cpp#L266)
- [`gt5_damage_wants_me(void)`](../../GT5/src/gt5_damage.cpp#L273)
- [`gt5_damage_take(uint32_t phys)`](../../GT5/src/gt5_damage.cpp#L274)
- [`gt5_damage_found(void)`](../../GT5/src/gt5_damage.cpp#L280)
- [`gt5_damage_car_found(void)`](../../GT5/src/gt5_damage.cpp#L281)

## gt5_damage.h

[GT5/src/gt5\_damage.h](../../GT5/src/gt5_damage.h), 69 lines, tried by [test\_damage.cpp](../../GT5/linux/test_damage.cpp)

The numbers of gt5\_damage.cpp, by themselves so that linux/test\_damage.cpp can go over them.

- [`gt5dmg::level(int n)`](../../GT5/src/gt5_damage.h#L23)
- [`gt5dmg::number(int n, uint32_t at)`](../../GT5/src/gt5_damage.h#L25)
- [`gt5dmg::rdf(const uint8_t* p)`](../../GT5/src/gt5_damage.h#L39)
- [`gt5dmg::wrf(uint8_t* p, float f)`](../../GT5/src/gt5_damage.h#L40)
- [`gt5dmg::ours(const uint8_t* p)`](../../GT5/src/gt5_damage.h#L43): Are these the dents' numbers, as the game or this file wrote them? (Another build of the game could keep something else there.)
- [`gt5dmg::put(uint8_t* p, int n)`](../../GT5/src/gt5_damage.h#L52)
- [`gt5dmg::held(int n, bool door, Hold games)`](../../GT5/src/gt5_damage.h#L56)
- [`gt5dmg::suffers(uint32_t word, int how)`](../../GT5/src/gt5_damage.h#L66)

## gt5_debug.cpp

[GT5/src/gt5\_debug.cpp](../../GT5/src/gt5_debug.cpp), 270 lines

Debug helpers used by scripts/dbg\_trace.py probes.

In the log: `[aud]`, `[heap-hist]`, `[heap-oom]`, `[heap-top]`, `[nat]`, `[throw]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_debug.cpp#L8)
- [`printable(uint32_t ea)`](../../GT5/src/gt5_debug.cpp#L15)
- [`gt5_dbgstr(uint64_t a)`](../../GT5/src/gt5_debug.cpp#L29): A guest char\*, or the text of a guest std::string (cap at +0x18, SSO buffer or pointer at +4), or "" when ea is neither.
- [`gt5_dbgobj(const char* fn, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t lr, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L43): A function entry: arguments, their text, and the first words of the r3 object.
- [`gt5_adc_path(uint64_t path)`](../../GT5/src/gt5_debug.cpp#L61)
- [`gt5_dump_adc(uint64_t buf, uint64_t got, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L66)
- [`gt5_log_native(uint64_t obj, uint64_t r4, uint64_t r5, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L85): scripts/dbg\_native.py: first calls raw, to learn the method object's layout.
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_debug.cpp#L105): Any text reachable from a guest pointer within two hops, to find a symbol's layout.
- [`deep(uint32_t v, int depth, int* left)`](../../GT5/src/gt5_debug.cpp#L106)
- [`gt5_dbgdeep(const char* tag, uint64_t a, uint64_t b, uint64_t c, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L117)
- [`gt5_log_call(const char* kind, uint64_t fn, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L135)
- [`gt5_log_throw(uint64_t obj, uint64_t ti, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L151): scripts/dbg\_throw.py: the type thrown, from its typeinfo name, and any text in the object.
- [`gt5_log_sql(uint64_t stmt, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L162): The SQL of a sqlite3\_stmt: Vdbe keeps zSql somewhere in its first few hundred bytes.
- [`rd16u(uint32_t ea)`](../../GT5/src/gt5_debug.cpp#L183): Why the game's heap said no: walk its sorted table of used page runs (8 KB pages) and report the gaps.
- [`gt5_heap_oom(uint64_t lr, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L184)
- [`gt5_heap_big(uint64_t pages, uint64_t align, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L236)
- [`gt5_log_bgm(const char* what, uint64_t self, uint64_t r3, uint64_t tid)`](../../GT5/src/gt5_debug.cpp#L244): The music reader thread: its file, the open result, and how far it read.
- [`gt5_log_aud(uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6, uint64_t r7, uint64_t self)`](../../GT5/src/gt5_debug.cpp#L260): Audio thread 19: each completion event, and the job list state it indexes with it.

## gt5_director.cpp

[GT5/src/gt5\_director.cpp](../../GT5/src/gt5_director.cpp), 421 lines, tried by [test\_director.cpp](../../GT5/linux/test_director.cpp)

Replays like on television (GT5\_DIRECTOR): while a replay plays, the port chooses who is in the picture and from where. What it chooses is worked out in gt5\_director\_plan.h; here is only how that gets into the game.

Settings: `GT5_DIRECTOR`

In the log: `[director]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_director.cpp#L77)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_director.cpp#L78)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_director.cpp#L79)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_director.cpp#L80)
- [`wr3(uint32_t ea, V3 v)`](../../GT5/src/gt5_director.cpp#L81)
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_director.cpp#L82)
- [`now_s()`](../../GT5/src/gt5_director.cpp#L83)
- [`of_plan(V3 v)`](../../GT5/src/gt5_director.cpp#L84): the plan's z is up, the game's y
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_director.cpp#L94)
- [`work(std::shared_ptr<Job> j)`](../../GT5/src/gt5_director.cpp#L109)
- [`take_road(Job* j)`](../../GT5/src/gt5_director.cpp#L151): A copy of the road's surface, taken on the race's thread.
- [`ask(uint32_t w, int car)`](../../GT5/src/gt5_director.cpp#L181): what the script's setCameraTarget does
- [`show_too(uint32_t unit, int was, int car)`](../../GT5/src/gt5_director.cpp#L192): the race display changes with the camera, unless it shows another car than the camera did
- [`write_view(uint32_t st, const Shot& sh, const View& v, bool cut)`](../../GT5/src/gt5_director.cpp#L200)
- [`compare(const Plan& P, const Gt5ReplayNow& r)`](../../GT5/src/gt5_director.cpp#L222): Do the recording and the game say the same? Once, when the cars drive: where the state of the race has the place of our first car, and how far from where the plan has it by the clock (in steps).
- [`leave(uint32_t self)`](../../GT5/src/gt5_director.cpp#L247): the game's picture again, and that is another one
- [`over()`](../../GT5/src/gt5_director.cpp#L254)
- [`direct(uint32_t self, int car)`](../../GT5/src/gt5_director.cpp#L261)
- [`camera_step(ppu_context* ctx)`](../../GT5/src/gt5_director.cpp#L339): r3 the camera, r5 the car in the picture
- [`road_step(ppu_context* ctx)`](../../GT5/src/gt5_director.cpp#L358): r4 what holds the road's surface
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_director.cpp#L364)
- [`take(Hook* h, const char* type, int slot, Lifted fn)`](../../GT5/src/gt5_director.cpp#L374)
- [`find_key()`](../../GT5/src/gt5_director.cpp#L386): {key, title id, title id, "GT.VOL"} in the executable; the key: {its name, its four numbers}.
- [`loaded()`](../../GT5/src/gt5_director.cpp#L405)
- [`gt5_director_found(void)`](../../GT5/src/gt5_director.cpp#L420)

## gt5_director_file.h

[GT5/src/gt5\_director\_file.h](../../GT5/src/gt5_director_file.h), 126 lines

A replay's file of the game, found and read outside the game, for the replay director (gt5\_director.cpp).

The game reads a replay piece by piece from USRDIR\\replay\\\*.dat; only its head is in memory as a whole. Those files are XORed with a repeating stream made from a name and four numbers in the game's executable (scripts/course\_tracks.py has the same).

- [`director::key_stream(const SaveKey& key)`](../../GT5/src/gt5_director_file.h#L23)
- [`director::head_differs(const std::filesystem::path& p, const std::vector<uint8_t>& stream, ...)`](../../GT5/src/gt5_director_file.h#L44): How many of the head's bytes are others than in memory; the file's length in \*size. Far off: not readable.
- [`director::read_all(const std::filesystem::path& p, const std::vector<uint8_t>& stream, ...)`](../../GT5/src/gt5_director_file.h#L62)
- [`director::find_file(const std::filesystem::path& game, const std::vector<uint8_t>& stream, ...)`](../../GT5/src/gt5_director_file.h#L82): The replay whose head this is, in any game folder below `game` (hdd0\\game).
- [`director::read_cars(const std::vector<uint8_t>& d, int me, Cars* c, const char** why)`](../../GT5/src/gt5_director_file.h#L100): All cars of a recording. false: it can't be read, or holds nothing.

## gt5_disccopy.cpp

[GT5/src/gt5\_disccopy.cpp](../../GT5/src/gt5_disccopy.cpp), 45 lines, tried by [test\_disccopy.cpp](../../GT5/linux/test_disccopy.cpp)

The game's second copy of itself.

A PS3 reads a Blu-ray slowly, so the game writes each file it reads from the disc to the hard disk as well and reads it there from then on; later versions also ask at the start whether to copy the rest at once. Here the disc's files lie on a drive already: the copies only cost up to 8 GB and writing while you play.

The game's own limit for those copies (its option "stop installation" sets it to 0) is asked for each file it opens: "hook:disc\_copy", r5 -\> the file's size and dates, answer 1 = copy it. The answer becomes 0. Copies made before are read as before, and the update's own files are not copies. The question at the start is left out by the mark the game sets when all is copied: USRDIR\\installed00.dat.

GT5\_DISC\_COPY=1: copies as on the PS3, and the question too where the mark was never made.

Settings: `GT5_DISC_COPY`

In the log: `[disc-copy]`

- [`as_ps3()`](../../GT5/src/gt5_disccopy.cpp#L27)
- [`marks()`](../../GT5/src/gt5_disccopy.cpp#L28)
- [`gt5_hook_disc_copy(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_disccopy.cpp#L38)

## gt5_disccopy.h

[GT5/src/gt5\_disccopy.h](../../GT5/src/gt5_disccopy.h), 31 lines, tried by [test\_disccopy.cpp](../../GT5/linux/test_disccopy.cpp)

The mark that says "everything is on the hard disk" (gt5\_disccopy.cpp; test\_disccopy.cpp).

- [`gt5_disccopy_mark(const std::filesystem::path& games)`](../../GT5/src/gt5_disccopy.h#L9): In the data folder of each game below `games` (hdd0\\game\\\<title\>\\USRDIR): the mark, and the folder PDIPFS that the first copy would have made (mods with streamed files look for it). How many marks were made.

## gt5_drivers.cpp

[GT5/src/gt5\_drivers.cpp](../../GT5/src/gt5_drivers.cpp), 360 lines

The pose of a driver nobody sees, ten times a second instead of in every picture.

GT5 works out the pose of every car's driver (head, arms, hands on the wheel) in every picture: a job of 0.13 to 0.19 ms a car (computeBrain; players' logs, 2.11, 12 and 16 cars) and, before it, some fifty questions to the car on the thread that draws. The figure itself is drawn only where it is large enough and in the picture, a mirror, a reflection or a shadow: each pass tests that with the car's place in this picture before anything of the figure is touched.

The pose is only there for the drawing: the job writes to memory of the figure's own, which nothing but its drawing reads. So a figure that no pass has let through its test for two seconds gets a new pose ten times a second. Left out is the whole call, as if the car had no driver to move in this picture.

In the log: `[drivers]`

- [`on()`](../../GT5/src/gt5_drivers.cpp#L56)
- [`now()`](../../GT5/src/gt5_drivers.cpp#L67)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_drivers.cpp#L76)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_drivers.cpp#L77)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_drivers.cpp#L78)
- [`wrf(uint32_t a, double v)`](../../GT5/src/gt5_drivers.cpp#L79)
- [`in_ram(uint32_t a, uint32_t n)`](../../GT5/src/gt5_drivers.cpp#L80)
- [`all_from_now(const char* why)`](../../GT5/src/gt5_drivers.cpp#L83)
- [`layout()`](../../GT5/src/gt5_drivers.cpp#L93)
- [`status_vt()`](../../GT5/src/gt5_drivers.cpp#L117)
- [`blended(uint32_t status)`](../../GT5/src/gt5_drivers.cpp#L132): From the status a car's driver has in this picture: at +0x18 what the pose is made from: the older state's address at +4, the newer's at +8, how far it is from one to the other at +0x10. A state
- [`place_of(uint32_t status, Place* o)`](../../GT5/src/gt5_drivers.cpp#L133)
- [`same_body(const Place& a, const Place& b)`](../../GT5/src/gt5_drivers.cpp#L158): the head keeps its place in the car, or this isn't what it is taken for
- [`move(uint32_t pose, const Place& from, const Place& to)`](../../GT5/src/gt5_drivers.cpp#L166): A pose's matrices: four columns of four floats, the fourth the place. From `from` to `to`, as a rigid whole.
- [`place(uint32_t obj)`](../../GT5/src/gt5_drivers.cpp#L200)
- [`find(uint32_t obj)`](../../GT5/src/gt5_drivers.cpp#L202)
- [`forget(Figure& f)`](../../GT5/src/gt5_drivers.cpp#L211)
- [`take(uint32_t obj, double t)`](../../GT5/src/gt5_drivers.cpp#L218): a place for a new one: free, or not called for in five seconds
- [`newest(uint32_t obj, int person)`](../../GT5/src/gt5_drivers.cpp#L234)
- [`leave_out(uint32_t obj, uint32_t first, uint32_t second)`](../../GT5/src/gt5_drivers.cpp#L236)
- [`look(Figure& f, const Layout& l, uint32_t obj, int i, int n)`](../../GT5/src/gt5_drivers.cpp#L266): The pose before the one that has just been asked for is finished (the game waited for it): where is its first matrix, seen from the body it was made for?
- [`gt5_pre_driver_pose(ppu_context* ctx)`](../../GT5/src/gt5_drivers.cpp#L292): "The driver's pose for this picture": r3 -\> CarDriverRenderObj, r4, r5 what the one who drives and the other one do, either may be missing (src/native/ppu\_natives.txt, wrap:driver\_pose).
- [`gt5_hook_driver_pose(ppu_context*, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_drivers.cpp#L311): It has run: each person who had somebody to follow has a new pose under way, in the buffer that is the newest now.
- [`gt5_pre_driver_place(ppu_context* ctx)`](../../GT5/src/gt5_drivers.cpp#L331): "The place of a person that is about to be drawn" (wrap:driver\_place): GTPilot::SkinModel asks for it in every pass, straight after its tests for the size and the picture's edges.
- [`gt5_hook_driver_place(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_drivers.cpp#L359)

## gt5_ehcatch.cpp

[GT5/src/gt5\_ehcatch.cpp](../../GT5/src/gt5_ehcatch.cpp), 751 lines

The guest's own script-exception catches, delivered (wants1207 ttcrash, fixes1207 ttcrash2).

In the log: `[ehcatch]`, `[exit-chain]`, `[script-error]`

- [`top(int ri)`](../../GT5/src/gt5_ehcatch.cpp#L181): Japan 2.11 has 2.11's script VM where kRel's 2.11 has it, but this loop a little further back (gt5\_find.h).
- [`on()`](../../GT5/src/gt5_ehcatch.cpp#L189)
- [`ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_ehcatch.cpp#L200): A guest address worth reading through, the same bound as gt5\_arrayguard.cpp: the game's heap is 0x60000000-0x7FFFFFFF, the guest stacks 0xD0000000+; 0x00010000..0xF0000000 covers both.
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_ehcatch.cpp#L207)
- [`rd32_ok(uint32_t ea)`](../../GT5/src/gt5_ehcatch.cpp#L214)
- [`wr32_ok(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_ehcatch.cpp#L216)
- [`cstr(uint32_t ea, char* out, uint32_t cap)`](../../GT5/src/gt5_ehcatch.cpp#L224): A guest C string (printable ASCII only), at most cap-1 chars; empty on anything else.
- [`rel()`](../../GT5/src/gt5_ehcatch.cpp#L240): Which release is loaded: the one whose hThread::execute prologue, caught interpreter call and landing pad dispatch all carry their words (the same idea as gt5\_arrayguard.cpp's rel()).
- [`bl_target(uint32_t ea)`](../../GT5/src/gt5_ehcatch.cpp#L256): The target of a "bl" at ea, 0 if the word there is not one.
- [`top_ok(int ri)`](../../GT5/src/gt5_ehcatch.cpp#L270)
- [`own_ok(const Rel& R)`](../../GT5/src/gt5_ehcatch.cpp#L287): \[ehtop\] execute's own throw site and its cleanup pad in this release: "bl \_\_cxa\_throw" before own\_ret, and the pad's "cmpwi cr7,r27,0; stw r25,0(r24)".
- [`gcall(ppu_context* ctx, uint32_t target, uint64_t a3, uint64_t a4, uint64_t a5)`](../../GT5/src/gt5_ehcatch.cpp#L329): Call one of the game's own functions through the registry with r3-r5 set; its result in r3. The guest keeps its callee-saved registers and sp across the call by its own save trampolines.
- [`saved_lo(uint32_t ea)`](../../GT5/src/gt5_ehcatch.cpp#L346): The landing pad's tail after the finalize, the guest's own words below: the output store, the two releases and the waiter-slot exchange.
- [`tail0_regs(ppu_context* ctx, const Rel& R, uint32_t r24, uint32_t r25, uint32_t r26, uint32_t r27)`](../../GT5/src/gt5_ehcatch.cpp#L350): The 2.11/2.17 tail with the run's r24-r27 given: \[r24\] = r25; rel\_a(r27); exchange \[r26+0x1C\] \<- r27; rel\_b(old).
- [`tail_emulate(ppu_context* ctx, uint32_t spF, const Rel& R)`](../../GT5/src/gt5_ehcatch.cpp#L360)
- [`note_on()`](../../GT5/src/gt5_ehcatch.cpp#L382)
- [`note_rel_missing()`](../../GT5/src/gt5_ehcatch.cpp#L390)
- [`arm_run(ppu_context* ctx, uint32_t fn, int kind, uint32_t want_lr)`](../../GT5/src/gt5_ehcatch.cpp#L404): Arms one call of fn (kind kArmRun: hThread::execute; kArmTop: the top loop's step) in the caller's host frame
- [`gt5_pre_ehcatch_arm(ppu_context* ctx)`](../../GT5/src/gt5_ehcatch.cpp#L476): The arm: the wrapped hThread::execute's pre hook.
- [`gt5_pre_ehcatch_top(ppu_context* ctx)`](../../GT5/src/gt5_ehcatch.cpp#L485): \[ehtop\] The wrapped top-loop step's pre hook: arms the step when the loop's caught call makes it.
- [`gt5_pre_ehcatch_throw(ppu_context* ctx)`](../../GT5/src/gt5_ehcatch.cpp#L496): The delivery: the wrapped raise's pre hook (\_\_cxa\_throw calls it after building the header; the header is what the game's own exception getter reads).
- [`gt5_hook_ehcatch_arm(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_ehcatch.cpp#L701): The wrapper always references the post hooks; neither has anything to do.
- [`gt5_hook_ehcatch_throw(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_ehcatch.cpp#L702)
- [`gt5_hook_ehcatch_top(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_ehcatch.cpp#L703)
- [`gt5_eh_catch_on(void)`](../../GT5/src/gt5_ehcatch.cpp#L706): For the in-game menu / logs: whether catching is on.
- [`gt5_pre_script_error(ppu_context* ctx)`](../../GT5/src/gt5_ehcatch.cpp#L716): \[script-error\] The game's script error helper (2.11 0x009C3048, 2.17 0x009C518C: kind r3 "FatalError" / "TypeError", source file r4, line r5, format r6, message r7), which builds the exception and throws it.
- [`gt5_hook_script_error(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_ehcatch.cpp#L750)

## gt5_features.cpp

[GT5/src/gt5\_features.cpp](../../GT5/src/gt5_features.cpp), 577 lines

Which of GT5 Recomp's features work with the game version that is loaded (overhaul 13, "releases"). Nothing here changes what a feature does: it asks each feature's own code what it found.

Settings: `GT5_ARRAY_GUARD`, `GT5_AUTO_DETAIL`, `GT5_BACKGROUND`, `GT5_BSPEC_LIGHT`, `GT5_BUMPS`, `GT5_BUTTON_SYMBOLS`, `GT5_CHAT`, `GT5_CLASSES`, `GT5_COOL`, `GT5_DAMAGE`, `GT5_DAMAGE_CAR`, `GT5_DASHBOARD`, `GT5_DIRECTOR`, `GT5_ENDURANCE`, `GT5_ENGINEER`, `GT5_ENGINE_SOUND`, `GT5_HARDCORE`, `GT5_HARD_MODE`, `GT5_HIGHLIGHTS`, `GT5_HUD_METER`, `GT5_HUD_OVERTAKE`, `GT5_HUD_RADAR`, `GT5_HUD_WIDE`, `GT5_LAN`, `GT5_LAP_LINES`, `GT5_MENU_FPS`, `GT5_MUSIC_FINISH_DIR`, `GT5_ONEMAKE_FIX`, `GT5_ORBIT_CAM`, `GT5_PARTY`, `GT5_RACE_LAPS`, `GT5_RACE_SAVE`, `GT5_RAIN`, `GT5_REVS`, `GT5_REWIND`, `GT5_RIVAL`, `GT5_ROOM_CARD`, `GT5_ROUND_TREES`, `GT5_SPLIT_BOTS`, `GT5_SPOTTER`, `GT5_STD_COCKPIT`, `GT5_TELEMETRY`, `GT5_WET`, `PS3_ASPECT`, `PS3_CAR_DETAIL`, `PS3_CAR_NO_REFLECT`, `PS3_CAR_NO_SHADOW`, `PS3_CAR_SHADOW_ROUGH`, `PS3_DAYLIGHT`, `PS3_DRAW_DIST`, `PS3_ENVMAP_RATE`, `PS3_HEADLIGHTS`, `PS3_NO_CROWD`, `PS3_NO_INTERIOR`, `PS3_NO_MIRROR`, `PS3_NO_WINDOW_FX`, `PS3_OUTSIDE_FOV`, `PS3_RACE_CARS`, `PS3_SHADOW_FAR_RATE`, `PS3_SHADOW_RATE`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`, `PS3_WHEEL_FEEL`, `PS3_WORLD_DETAIL`

In the log: `[features]`

- [`hooks(std::initializer_list<const char*> names)`](../../GT5/src/gt5_features.cpp#L118): Whether the build-time hooks named are all in this build.
- [`pull_found(int found, const char** why)`](../../GT5/src/gt5_features.cpp#L129)
- [`pull_hook(bool built, const char** why)`](../../GT5/src/gt5_features.cpp#L130)
- [`ensure_rows()`](../../GT5/src/gt5_features.cpp#L330): under g\_mu
- [`row_of(const char* id)`](../../GT5/src/gt5_features.cpp#L344): under g\_mu
- [`set_key(const Row& r, bool* on)`](../../GT5/src/gt5_features.cpp#L353): The first of the row's switches that is set to something other than "" / "0" / "off"; "" when none. A fix is on unless its switch is "0".
- [`logs_dir()`](../../GT5/src/gt5_features.cpp#L383): GT5\\logs, beside settings.bat (the launcher's P.Logs); else ..\\logs from the executable.
- [`wide(const std::string& u)`](../../GT5/src/gt5_features.cpp#L410)
- [`title_known()`](../../GT5/src/gt5_features.cpp#L421): Whether the runtime has read the game's ID yet: cellGame answers BLES00000 until it has read PARAM.SFO.
- [`write_file()`](../../GT5/src/gt5_features.cpp#L428): Written to a new file, then put in place of the old one, so the launcher never reads half a file.
- [`say(const Row& r)`](../../GT5/src/gt5_features.cpp#L471): under g\_mu
- [`hooks_unused()`](../../GT5/src/gt5_features.cpp#L487): Two and twelve minutes after the first race has begun: the hooks the game has never come through. A feature that does nothing because of its hook shows here, and nowhere else.
- [`features_late()`](../../GT5/src/gt5_features.cpp#L502)
- [`features_loaded()`](../../GT5/src/gt5_features.cpp#L534)
- [`gt5_feature(const char* id, int state, const char* reason)`](../../GT5/src/gt5_features.cpp#L544)
- [`gt5_feature_state(const char* id)`](../../GT5/src/gt5_features.cpp#L569)

## gt5_features.h

[GT5/src/gt5\_features.h](../../GT5/src/gt5_features.h), 25 lines

Which of GT5 Recomp's features work with the game version that is loaded (gt5\_features.cpp).

In the log: `[features]`

## gt5_find.cpp

[GT5/src/gt5\_find.cpp](../../GT5/src/gt5_find.cpp), 380 lines

The searches in the game's executable (see gt5\_find.h).

In the log: `[find]`

- [`be(uint32_t raw)`](../../GT5/src/gt5_find.cpp#L19)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_find.cpp#L21)
- [`s16(uint32_t w)`](../../GT5/src/gt5_find.cpp#L28)
- [`read_segments()`](../../GT5/src/gt5_find.cpp#L35): The ELF header and program headers, as the loader left them at 0x10000 (the first segment is loaded from file offset 0). Anything that doesn't read as one: the whole image range for both.
- [`read_release()`](../../GT5/src/gt5_find.cpp#L70)
- [`name_char(unsigned char c)`](../../GT5/src/gt5_find.cpp#L97)
- [`read_tocs()`](../../GT5/src/gt5_find.cpp#L105)
- [`gt5_find_segments(void)`](../../GT5/src/gt5_find.cpp#L123)
- [`gt5_find_release(void)`](../../GT5/src/gt5_find.cpp#L129)
- [`gt5_find_release_name(void)`](../../GT5/src/gt5_find.cpp#L135)
- [`gt5_find_rd32(uint32_t ea)`](../../GT5/src/gt5_find.cpp#L148)
- [`gt5_find_in_code(uint32_t ea)`](../../GT5/src/gt5_find.cpp#L153)
- [`gt5_find_in_image(uint32_t ea)`](../../GT5/src/gt5_find.cpp#L159)
- [`gt5_find_pattern_all(const uint32_t* words, const uint32_t* masks, int n, uint32_t* out, int cap)`](../../GT5/src/gt5_find.cpp#L164)
- [`gt5_find_pattern(const uint32_t* words, const uint32_t* masks, int n, uint32_t from)`](../../GT5/src/gt5_find.cpp#L194)
- [`gt5_find_string(const char* str, uint32_t from)`](../../GT5/src/gt5_find.cpp#L206)
- [`gt5_find_word(uint32_t value, uint32_t from, uint32_t hi)`](../../GT5/src/gt5_find.cpp#L220)
- [`gt5_find_tocs(uint32_t* out, int cap)`](../../GT5/src/gt5_find.cpp#L233)
- [`gt5_find_refs(uint32_t target, uint32_t* out, int cap)`](../../GT5/src/gt5_find.cpp#L241)
- [`gt5_find_vtables(const char* type_name, uint32_t* out, int cap)`](../../GT5/src/gt5_find.cpp#L284)
- [`gt5_find_vtable(const char* type_name)`](../../GT5/src/gt5_find.cpp#L301)
- [`gt5_find_slot_opd(uint32_t vtable, int slot)`](../../GT5/src/gt5_find.cpp#L307)
- [`gt5_find_opd_code(uint32_t opd)`](../../GT5/src/gt5_find.cpp#L314)
- [`gt5_find_opd_toc(uint32_t opd)`](../../GT5/src/gt5_find.cpp#L321)
- [`gt5_find_call_target(uint32_t ea)`](../../GT5/src/gt5_find.cpp#L326)
- [`gt5_find_call_toc(uint32_t ea, uint32_t toc)`](../../GT5/src/gt5_find.cpp#L345)
- [`gt5_find_blr(uint32_t ea, int max_words)`](../../GT5/src/gt5_find.cpp#L358)
- [`gt5_find_expect(const char* what, uint32_t found, uint32_t eu100, uint32_t r211)`](../../GT5/src/gt5_find.cpp#L365)

## gt5_find.h

[GT5/src/gt5\_find.h](../../GT5/src/gt5_find.h), 104 lines

The searches GT5\\src makes in the game's executable, in one place (overhaul 13, "releases").

Every GT5 release's executable sits in guest memory at its own addresses, so a feature that names a fixed address works on one release only. The files here that work on all five releases at hand (Europe 1.00, Asia 1.00, Asia 2.01, Europe/US 2.11, Europe 2.17) find what they need instead, and several of them hand-roll the same four searches. This is one copy of them, for new code and for conversions; the working features keep their own copies (moving them is not worth the risk of changing what they do).

In the log: `[find]`

## gt5_fma_fix.h

[GT5/src/gt5\_fma\_fix.h](../../GT5/src/gt5_fma_fix.h), 262 lines

The fused multiply-add of a build without FMA (GT5\_CPU=avx, sse42), as the FMA instruction gives it. Force-included (CMakeLists.txt: /FI, -include) into the game code of those levels only: the lifted PPU and SPU code, the natives and the SPU interpreter; the avx2 and avx-fma builds never see this file.

- [`gt5_fma_u(double x)`](../../GT5/src/gt5_fma_fix.h#L42)
- [`gt5_fma_d(unsigned long long u)`](../../GT5/src/gt5_fma_fix.h#L43)
- [`gt5_fmaf_u(float x)`](../../GT5/src/gt5_fma_fix.h#L44)
- [`gt5_fmaf_f(unsigned u)`](../../GT5/src/gt5_fma_fix.h#L45)
- [`gt5_fma_daz(double x)`](../../GT5/src/gt5_fma_fix.h#L48): double
- [`gt5_fma_lib(double a, double b, double c, unsigned m)`](../../GT5/src/gt5_fma_fix.h#L65): the library's fma with MXCSR m less DAZ and FTZ
- [`gt5_fma_whole(double a, double b, double c, unsigned m, double* out)`](../../GT5/src/gt5_fma_fix.h#L128): a\*b + c for normal a and b, c normal or zero, and a result well inside the normal range: the exact sum in 128 bits (what falls off below stays as a set lowest bit), rounded once as MXCSR says. 0: not such a case.
- [`gt5_fma_fixed(double a, double b, double c)`](../../GT5/src/gt5_fma_fix.h#L172)
- [`gt5_fmaf_daz(float x)`](../../GT5/src/gt5_fma_fix.h#L187): float
- [`gt5_fmaf_lib(float a, float b, float c, unsigned m)`](../../GT5/src/gt5_fma_fix.h#L199)
- [`gt5_fmaf_fixed(float a, float b, float c)`](../../GT5/src/gt5_fma_fix.h#L241)
- [`gt5_fma_fixed(float a, float b, float c)`](../../GT5/src/gt5_fma_fix.h#L255): fma(float, float, float) in C++ is the float one, as \<cmath\>'s overload is; std::fma names these too

## gt5_framerate.cpp

[GT5/src/gt5\_framerate.cpp](../../GT5/src/gt5_framerate.cpp), 252 lines, tried by [test\_framerate.cpp](../../GT5/linux/test_framerate.cpp)

Frame rate: the game's own 30 fps screens run at 60, and the 60 / 30 setting gets GT5's half-rate switch.

Settings: `GT5_GAME_30FPS`

In the log: `[frame-rate]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_framerate.cpp#L72)
- [`low(uint32_t w)`](../../GT5/src/gt5_framerate.cpp#L79)
- [`find_app()`](../../GT5/src/gt5_framerate.cpp#L81)
- [`to_60()`](../../GT5/src/gt5_framerate.cpp#L123): 2 to 4 refreshes a picture become 1; what it was, else 0. Only a word the game just wrote is changed, by the thread that wrote it or at the beat: both write the same 1.
- [`then_60(void (*fn)(ppu_context*), ppu_context* ctx, bool race)`](../../GT5/src/gt5_framerate.cpp#L140): One of the game's functions that set the number, and 60 again before the frame pacer reads it.
- [`set_interval(ppu_context* ctx)`](../../GT5/src/gt5_framerate.cpp#L155): the game's script: reads the number, and sets it when it gives one
- [`draw_step(ppu_context* ctx)`](../../GT5/src/gt5_framerate.cpp#L161): the race, once a picture
- [`beat()`](../../GT5/src/gt5_framerate.cpp#L170): At every vblank beat (the runtime's ticker thread). A line per screen that asks: the first time, and again after two seconds without.
- [`wrap(uint32_t opd, void (**fn)(ppu_context*), void (*wrapper)(ppu_context*))`](../../GT5/src/gt5_framerate.cpp#L200): The descriptor's own address stands in for the function, so every call through it lands in the wrapper.
- [`find_draw_step()`](../../GT5/src/gt5_framerate.cpp#L210): The descriptor of the race's draw step, 0 unless the Organizer is the only class that has it.
- [`loaded()`](../../GT5/src/gt5_framerate.cpp#L219)
- [`gt5_framerate_app(void)`](../../GT5/src/gt5_framerate.cpp#L235): \[highfps\] The application object, 0 = not made yet or not found.
- [`gt5_framerate_find_app(void)`](../../GT5/src/gt5_framerate.cpp#L243): The application object's global, for the check in GT5\\linux\\test\_framerate.cpp.

## gt5_governor.cpp

[GT5/src/gt5\_governor.cpp](../../GT5/src/gt5_governor.cpp), 1297 lines, tried by [test\_governor.cpp](../../GT5/linux/test_governor.cpp)

GT5 automatic detail ("the detail governor", lowend60 ledger D1): while the player drives, the least visible detail is held down one step at a time when the PC can't keep up, and given back slowly when it can (built into gt5: CMakeLists.txt). Design and reasons: wip\_v0102\\lowend60\\designs\\governor\\DESIGN.md; what can go wrong: RISKS.md there; what changed when it went into the tree: APPLIED.md there.

Settings: `GT5_AUTO_DETAIL`, `GT5_HEAVY_TRACKS`, `GT5_HEAVY_TRACK_LIST`, `PS3_CAR_DETAIL`, `PS3_CAR_NO_SHADOW`, `PS3_CAR_SHADOW_NEAR`, `PS3_CAR_SHADOW_ROUGH`, `PS3_SHADOW_CASCADES`, `PS3_SHADOW_DIST`, `PS3_SHADOW_FAR_RATE`, `PS3_SHADOW_RATE`, `PS3_WORLD_ROUGHEST`

In the log: `[gov]`, `[gov-log]`, `[heavy]`

- [`same(const Caps& a, const Caps& b)`](../../GT5/src/gt5_governor.cpp#L217)
- [`line(const char* fmt, ...)`](../../GT5/src/gt5_governor.cpp#L299)
- [`process_cpu_s()`](../../GT5/src/gt5_governor.cpp#L312)
- [`processors()`](../../GT5/src/gt5_governor.cpp#L327)
- [`usable(const Step& s)`](../../GT5/src/gt5_governor.cpp#L348): The step as this executable and this frame rate can hold it down: what can't act here stays "not held down".
- [`drawn(const Step& u)`](../../GT5/src/gt5_governor.cpp#L363): What is drawn with this step over the player's settings: lever by lever, the lower detail of the two.
- [`pos_of(int step)`](../../GT5/src/gt5_governor.cpp#L385): The position of a step: the last one in use at or above it.
- [`build_list()`](../../GT5/src/gt5_governor.cpp#L396): The steps in use: from the ceiling to the floor, leaving out every step that changes nothing over the one before it here (the player's setting is lower already, the lever isn't in this executable, the 30 fps game).
- [`heavy_floor()`](../../GT5/src/gt5_governor.cpp#L412): The step a race on a listed track is held at, at least (0 = none now).
- [`heavy_min_pos()`](../../GT5/src/gt5_governor.cpp#L414): The first position in use at or below it: automatic detail's steps up stop there.
- [`heavy_name(int code, char* buf, size_t cap)`](../../GT5/src/gt5_governor.cpp#L422)
- [`heavy_list()`](../../GT5/src/gt5_governor.cpp#L433): GT5\_HEAVY\_TRACK\_LIST: names of kHeavy and codes (c066, g001), commas or spaces between; unset or nothing usable in it: the built-in list.
- [`hand_over()`](../../GT5/src/gt5_governor.cpp#L478): The drawn values turned into caps for the files (a cap only where it is lower than the player's), handed over only when something changed. The files read them on every render call.
- [`set_target()`](../../GT5/src/gt5_governor.cpp#L519): What to aim at now. Not capped: the player's own, at once.
- [`slide(float cur, float to, float dt)`](../../GT5/src/gt5_governor.cpp#L528)
- [`ramp(float dt)`](../../GT5/src/gt5_governor.cpp#L538): Every pass: car detail and shadow distance slide toward the aim
- [`push(const Win& w)`](../../GT5/src/gt5_governor.cpp#L554)
- [`ratio_of(int n)`](../../GT5/src/gt5_governor.cpp#L561): Over the newest n windows: frames against what the beat allows, passes against beats, cars drawn a frame, the worst half second.
- [`clock_of(int n)`](../../GT5/src/gt5_governor.cpp#L567)
- [`load_of(int n)`](../../GT5/src/gt5_governor.cpp#L573)
- [`worst_of(int n)`](../../GT5/src/gt5_governor.cpp#L579)
- [`cpu_text(char* out, size_t cap)`](../../GT5/src/gt5_governor.cpp#L586)
- [`default_start()`](../../GT5/src/gt5_governor.cpp#L598): On a small processor the first race of a session starts with simpler cars and smaller shadows, and gets all of it back after 40 seconds at the full rate.
- [`race_over(const char* why)`](../../GT5/src/gt5_governor.cpp#L605)
- [`race_begin()`](../../GT5/src/gt5_governor.cpp#L635)
- [`went_on(double now_us)`](../../GT5/src/gt5_governor.cpp#L678): Driving again after a stop: the same race (a pause) goes on where it was; another car is another race.
- [`stopped(double now_us)`](../../GT5/src/gt5_governor.cpp#L709): Not driving (a pause, the F1 menu, a replay, Photo Mode, B-Spec, the end of the race, menus): no verdict; after kReleaseAfter the picture is the player's own; after kRaceOverAfter the race is over.
- [`step_down(int n, double now, float r1, float c1)`](../../GT5/src/gt5_governor.cpp#L726)
- [`step_up(double now, bool lighter, float load, double wait)`](../../GT5/src/gt5_governor.cpp#L761)
- [`check_streak(double now)`](../../GT5/src/gt5_governor.cpp#L781): After kStreak steps down in a run, kStreakLook seconds on: did they win anything? If not, the processor isn't what holds the frames back (the graphics card, a shader being built, a disk)
- [`learn()`](../../GT5/src/gt5_governor.cpp#L809): The next race starts where this one's first kLearnAt seconds said: the deepest step a step down reached in them; with no step down, one step above where this one started.
- [`decide()`](../../GT5/src/gt5_governor.cpp#L821)
- [`heavy_update()`](../../GT5/src/gt5_governor.cpp#L878): \[heavy\] Whether the race driven now is on a listed track: the last track whose files the game opened. A line each time the track changes.
- [`window_done(const Win& w, bool held_most, double now_us)`](../../GT5/src/gt5_governor.cpp#L906)
- [`screen_share(double beat_us)`](../../GT5/src/gt5_governor.cpp#L937): A screen of 50 or 30 Hz with vertical sync on shows no more than that, whatever the PC does: 0.83, 0.5 of what the beat allows. 1 = all of it.
- [`window_start(double now_us)`](../../GT5/src/gt5_governor.cpp#L946)
- [`clampi(int v, int lo, int hi)`](../../GT5/src/gt5_governor.cpp#L956)
- [`read_settings()`](../../GT5/src/gt5_governor.cpp#L958)
- [`usable_now()`](../../GT5/src/gt5_governor.cpp#L1016): Something to do here: a step that lowers something, or (lighter detail on heavy tracks) the track's detail.
- [`attach()`](../../GT5/src/gt5_governor.cpp#L1019): Once, the first pass with the setting on (every finder has run by then): what this executable has, and the steps.
- [`go_live(double now_us)`](../../GT5/src/gt5_governor.cpp#L1047): On (at start, or when switched on again): the wrappers in, the caps read, the counting from here.
- [`switch_off()`](../../GT5/src/gt5_governor.cpp#L1086): The setting went off (or nothing is left to lower): the race's summary, and the picture back to the player's own at once; the render calls stop reading the caps.
- [`gov_setting_changed(const char* key, const char*, const char* new_v, void*)`](../../GT5/src/gt5_governor.cpp#L1097)
- [`gt5_governor_loaded()`](../../GT5/src/gt5_governor.cpp#L1107)
- [`see_stops(double now_us, bool window_ends)`](../../GT5/src/gt5_governor.cpp#L1128)
- [`gt5_governor_pass(double now_us, double beat_us, int held)`](../../GT5/src/gt5_governor.cpp#L1146): gt5\_ticks.cpp's org\_update, once per vblank pass on the thread that runs the race, after the game's update (and after tick\_auto), only once GT5\_AUTO\_DETAIL has been on
- [`gt5_governor_step(void)`](../../GT5/src/gt5_governor.cpp#L1244): gt5\_auto.cpp, any thread: the step automatic detail was at a moment ago, 0 = nothing is held down.
- [`gt5_governor_wanted(void)`](../../GT5/src/gt5_governor.cpp#L1247): gt5\_telemetry.cpp (its refresh): 1 = read the car's data, automatic detail needs to know when the player drives.
- [`gt5_governor_found(void)`](../../GT5/src/gt5_governor.cpp#L1254): For the in-game menu: whether automatic detail can do anything in this executable (a lever it uses, and the car's data to tell when the player drives).
- [`gt5_heavy_found(void)`](../../GT5/src/gt5_governor.cpp#L1261): \[heavy\] For the launcher's feature list: automatic detail's levers and the path hook that tells the track.
- [`gt5_heavy_path_watch(void)`](../../GT5/src/gt5_governor.cpp#L1268): \[heavy\] gt5\_modfiles.cpp's hook on the game's path lookup (any thread, the game's device list locked: no allocation, no file work): nonzero while lighter detail on heavy tracks is on.
- [`gt5_heavy_path_seen(const char* p, size_t max)`](../../GT5/src/gt5_governor.cpp#L1275): \[heavy\] A path the game looks up, as it wrote it (max: the bytes readable from p). A track's file is crs/\<c or g\>\<3 digits\> followed by '.' or a folder: that code is the track the game loaded last.

## gt5_guestcopy.cpp

[GT5/src/gt5\_guestcopy.cpp](../../GT5/src/gt5_guestcopy.cpp), 125 lines, tried by [test\_guestcopy.cpp](../../GT5/linux/test_guestcopy.cpp)

The game's own memcpy.

The game copies memory with a loop of 8-byte stores (its C library's memcpy, the same 369 instructions in every release). A store to a line an SPU has once reserved cannot be a plain store here: it takes the line's lock, tells whoever reserved it, and lets go again. The game keeps a snapshot of its graphics state (7 KB) for each part of its drawing commands, in memory whose lines were nearly all reserved at some time, so one snapshot took 896 such steps: in a race about a quarter of what the main thread did on a 7600X3D and on an i5-9400F (JohnnyGusta's logs, test build 46), after the drawing thread has finished and before the SPUs can start on the next picture.

- [`on()`](../../GT5/src/gt5_guestcopy.cpp#L31)
- [`flags_of(uint32_t to, uint32_t n)`](../../GT5/src/gt5_guestcopy.cpp#L37): of the pages of \[to, to + n)
- [`tell(uint32_t ea)`](../../GT5/src/gt5_guestcopy.cpp#L45)
- [`copy_lines(uint32_t to, const uint8_t* from, uint32_t n)`](../../GT5/src/gt5_guestcopy.cpp#L48): Up to 64 lines, some of them reserved at some time.
- [`copy_any(uint32_t to, const uint8_t* from, uint32_t n)`](../../GT5/src/gt5_guestcopy.cpp#L80): n bytes, whatever lines of theirs are reserved.
- [`gt5_guest_write(uint32_t to, const void* from, uint32_t n)`](../../GT5/src/gt5_guestcopy.cpp#L93): The port's own bytes into the game's memory as the game itself would store them (gt5\_rewind.cpp).
- [`gt5_pre_guest_memcpy(ppu_context* ctx)`](../../GT5/src/gt5_guestcopy.cpp#L96): wrap:guest\_memcpy in src/native/ppu\_natives.txt: 1 = done, 0 = the game's own loop.
- [`gt5_hook_guest_memcpy(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_guestcopy.cpp#L124)

## gt5_highfps.cpp

[GT5/src/gt5\_highfps.cpp](../../GT5/src/gt5_highfps.cpp), 815 lines, tried by [test\_highfps.cpp](../../GT5/linux/test_highfps.cpp)

Frame rate above 60 (GT5\_SPEED = 120, 144, 165, 240, "display", "max", or Automatic, the screen's own: gt5\_autorate.cpp): the race drawn more often than it is worked out, and the menus as well. At 60 or 30 nothing below is in the game's way: the wrappers go in the first time the setting may be above 60.

Settings: `GT5_SPEED`

In the log: `[frame-rate]`, `[high-rate]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_highfps.cpp#L114)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_highfps.cpp#L120)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_highfps.cpp#L125)
- [`wrf(uint32_t ea, double v)`](../../GT5/src/gt5_highfps.cpp#L132)
- [`guest_ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_highfps.cpp#L139)
- [`run(void (*fn)(ppu_context*), ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L148)
- [`Lock::Lock(std::atomic_flag& x)`](../../GT5/src/gt5_highfps.cpp#L160)
- [`Lock::~Lock()`](../../GT5/src/gt5_highfps.cpp#L161)
- [`gt5_highfps_step_begin(uint32_t org)`](../../GT5/src/gt5_highfps.cpp#L192): The race's thread: around the game's hand-over function (Organizer::Impl, slot 0x3C). gt5\_ticks.cpp's extra passes call the game's function themselves and put these around it.
- [`gt5_highfps_step_end(uint32_t org)`](../../GT5/src/gt5_highfps.cpp#L199)
- [`org_step(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L215)
- [`app_close()`](../../GT5/src/gt5_highfps.cpp#L235): Back as it was. What the game itself wrote in between stays.
- [`app_open(uint32_t app)`](../../GT5/src/gt5_highfps.cpp#L246)
- [`say_menu(double now, double interval)`](../../GT5/src/gt5_highfps.cpp#L278)
- [`say(double now, double interval)`](../../GT5/src/gt5_highfps.cpp#L291)
- [`take_states(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L311): A picture's start (slot 0x40): the pacer has let go. The game takes the two states and works out its fraction; then the fraction and the time passed are put right.
- [`org_take(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L355)
- [`wait_until(double t)`](../../GT5/src/gt5_highfps.cpp#L362)
- [`off(std::atomic<bool>& which = s_on)`](../../GT5/src/gt5_highfps.cpp#L372)
- [`next_start(std::atomic<bool>& which, double now, double interval, bool goal, uint32_t app)`](../../GT5/src/gt5_highfps.cpp#L381): The next picture is one of ours: wait for its place, then the pacer may not.
- [`org_end(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L396): A picture's end (slot 0x38): is the next one one of ours, and when does it start?
- [`gone()`](../../GT5/src/gt5_highfps.cpp#L435): It went away between a picture's end and the next one's start, so nobody put the pacer back.
- [`screen(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L446): The menu's screens that count pictures, where gt5\_menuclock.cpp isn't in: 60 a second while one is drawn.
- [`rd_pose(uint32_t ea, gt5hf::Pose* p)`](../../GT5/src/gt5_highfps.cpp#L456)
- [`jumps(uint32_t obj, uint32_t older, uint32_t newer)`](../../GT5/src/gt5_highfps.cpp#L461)
- [`same_state(uint32_t older_at, uint32_t newer_at)`](../../GT5/src/gt5_highfps.cpp#L470)
- [`car(ppu_context* ctx)`](../../GT5/src/gt5_highfps.cpp#L478): A car's blended status has just been set up for this picture: the older state at +16 and the newer at +20, and the same for its four wheels (+0x20, 28 bytes each) and suspensions (+0x90, 20 bytes each), older at +4 ...
- [`say_above()`](../../GT5/src/gt5_highfps.cpp#L499): Said once, when it is asked for: the wrappers can be in long before, for a photo or the renderer's moves.
- [`put_in()`](../../GT5/src/gt5_highfps.cpp#L509)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_highfps.cpp#L520)
- [`loaded()`](../../GT5/src/gt5_highfps.cpp#L522)
- [`slot_like(uint32_t vt, uint32_t end, const uint32_t (&w)[N], const uint32_t (&m)[N], ...)`](../../GT5/src/gt5_highfps.cpp#L563): The slot (byte offset from the first function) below `end` whose code reads like this; its descriptor, 0 if there isn't one or there are two.
- [`how_many(const uint32_t (&w)[N], uint32_t* at, const uint32_t (*m)[N] = nullptr)`](../../GT5/src/gt5_highfps.cpp#L580)
- [`own(uint32_t opd)`](../../GT5/src/gt5_highfps.cpp#L591): A descriptor that only this class uses (a wrapper on a shared one would be called for other objects too).
- [`gt5_highfps_camera(uint32_t status)`](../../GT5/src/gt5_highfps.cpp#L602): The race's view is about to be made from this camera status (gt5\_freecam.cpp, before the game's own function): the older state's address at +4, the newer's at +8.
- [`gt5_highfps_driver(uint32_t status)`](../../GT5/src/gt5_highfps.cpp#L614): A driver's pose is about to be made from this blended status (gt5\_drivers.cpp, before the game's own function): the older state's address at +4, the newer's at +8.
- [`gt5_highfps_menu_begin(void)`](../../GT5/src/gt5_highfps.cpp#L623): The menus' object at a picture's start: the pacer has let go.
- [`gt5_highfps_menu_end(int may)`](../../GT5/src/gt5_highfps.cpp#L627): ... and at its end. may: what the menus count in pictures is made right. Where a race view is drawn the race's own end (above) decides, before or after this one.
- [`gt5_highfps_late(void)`](../../GT5/src/gt5_highfps.cpp#L649): The race that is on fell behind real time, so it is drawn at 60 from then on: its speed then, 100 = real time; 0 = it keeps time. hold: a new race begins (or none is on); 1 = at 60 from its start. Any thread.
- [`gt5_highfps_hold(int at60)`](../../GT5/src/gt5_highfps.cpp#L650)
- [`gt5_highfps_picture(double* start, double* before)`](../../GT5/src/gt5_highfps.cpp#L653): 1 for a picture of more than 60 a second whose start and the one before it are known, in microseconds.
- [`gt5_highfps_screen(void)`](../../GT5/src/gt5_highfps.cpp#L664): A menu's screen that counts pictures is drawn (the menus stay at 60): 60 a second for the next half second, also with a race behind it.
- [`gt5_highfps_interval(int before)`](../../GT5/src/gt5_highfps.cpp#L674): The game's script reads or sets the refreshes a picture (gt5\_framerate.cpp: 1 before its function, 0 after it), on any thread. Between a picture's end and the next one's start our 0 is there
- [`gt5_highfps_use(void)`](../../GT5/src/gt5_highfps.cpp#L693): gt5\_shutter.cpp needs the wrappers, whatever the frame rate: in from now on. 0: not in this executable.
- [`gt5_highfps_race(void)`](../../GT5/src/gt5_highfps.cpp#L704): For gt5\_stepblend.cpp: the race's Organizer (any thread), and the exchange object whose two states, with its fraction, this picture of the race is drawn between (the drawing thread)
- [`gt5_highfps_pair(void)`](../../GT5/src/gt5_highfps.cpp#L705)
- [`gt5_highfps_serial(void)`](../../GT5/src/gt5_highfps.cpp#L711): The number of this picture while more than 60 are drawn, else 0.
- [`gt5_highfps_beat(void)`](../../GT5/src/gt5_highfps.cpp#L720): At every vertical blank (gt5\_framerate.cpp's beat): half a second without a picture of the race. Without this the menus after it would run without any pace.
- [`gt5_highfps_screens(uint32_t out[3])`](../../GT5/src/gt5_highfps.cpp#L732): The menu's screens that count pictures, by what their code looks like, whatever the version: the showroom's drawing (mflr / bl / stdu / addi r5,r6,r7 of three locals), the paint room's
- [`gt5_highfps_find(gt5_highfps_places* out, const char** missing)`](../../GT5/src/gt5_highfps.cpp#L749): Every place, or 0 and the name of the first one that isn't as expected. Reads the executable only.

## gt5_highfps.h

[GT5/src/gt5\_highfps.h](../../GT5/src/gt5_highfps.h), 222 lines, tried by [test\_highfps.cpp](../../GT5/linux/test_highfps.cpp)

Frame rate above 60 (gt5\_highfps.cpp): the arithmetic by itself, for GT5\\linux\\test\_highfps.cpp.

Times are microseconds of the performance counter (cellGcm\_clock\_us). GT5's race makes a state every beat (59.94 a second) and hands it over at the start of the next pass; a picture shows a place between two of them: places = older \* (1 - a) + newer \* a Slots when the next picture starts: the chosen distance after the one before, whatever drawing it took Even which moment it shows, when the PC doesn't reach the chosen distance Behind whether the race still keeps real time beside all that drawing Track when each state was handed over, on the beat's own time fraction a, for a picture's start time Jumps two states that don't belong to one movement (a car put back on the track, a camera that looks back): nothing in between is shown

- [`gt5hf::Slots::reset()`](../../GT5/src/gt5_highfps.h#L28)
- [`gt5hf::Slots::next(double now, double interval)`](../../GT5/src/gt5_highfps.h#L30): The next one: later than `now` = wait until then; else it starts now. interval \<= 1: no waiting at all.
- [`gt5hf::Even::reset()`](../../GT5/src/gt5_highfps.h#L51)
- [`gt5hf::Even::next(double start)`](../../GT5/src/gt5_highfps.h#L52)
- [`gt5hf::Behind::step(double now, double period, bool high)`](../../GT5/src/gt5_highfps.h#L74): A step at `now`. high: more than 60 pictures a second are drawn. true: the race has fallen behind.
- [`gt5hf::Track::add(uint32_t state, double t)`](../../GT5/src/gt5_highfps.h#L99)
- [`gt5hf::Track::find(uint32_t state, Pass* out)`](../../GT5/src/gt5_highfps.h#L107)
- [`gt5hf::fraction(const Track::Pass& p, double at, double period)`](../../GT5/src/gt5_highfps.h#L122): How far a picture that starts at `at` is from the older state (0) to the newer one (1), which was handed over at p.t. above 1: the next state is late or there is none (the race stands still)
- [`gt5hf::between(const Pose& a, const Pose& b, double t)`](../../GT5/src/gt5_highfps.h#L134): Where a thing is between two states: a line, and the shorter way round. t: 0 = a, 1 = b, a little below 0 = before a.
- [`gt5hf::Jumps::jump(uint32_t obj, const Pose& a, const Pose& b)`](../../GT5/src/gt5_highfps.h#L156)
- [`gt5hf::Jumps::same(const Pose& x, const Pose& y)`](../../GT5/src/gt5_highfps.h#L197)
- [`gt5hf::Gate::step(double now, bool can)`](../../GT5/src/gt5_highfps.h#L213)

## gt5_idlerate.cpp

[GT5/src/gt5\_idlerate.cpp](../../GT5/src/gt5_idlerate.cpp), 217 lines, tried by [test\_idlerate.cpp](../../GT5/linux/test_idlerate.cpp)

Less work for the processor where nobody would see the difference (job "cool", 17 Dec 2026: players with 90-99 C processors and fans at full speed in menus and with the game behind other windows). GT5\_MENU\_FPS menus and the race's pause screen at 30 fps: the game's own half rate (as Frame rate 30: real speed, a third less work), after a second on such a screen; back to 60 the moment a race runs. "" follows Run cooler (GT5\_COOL 1 and up = on), "30" on, "60" off. GT5\_BACKGROUND the game's window behind other windows (or minimized) and no pad or key for 10 s: the 30 fps game and watch mode (lower priority; nothing is drawn while minimized, as already). "" follows Run cooler, "1" on, "0" off. Never during a race on the screen (a replay aside): "no pad or key" can't see a wheel or mouse steering, so a race driven with a wheel would have looked like nobody playing. Both off by default

Settings: `GT5_BACKGROUND`, `GT5_COOL`, `GT5_MENU_FPS`

In the log: `[background]`, `[idle]`

- [`now_ms()`](../../GT5/src/gt5_idlerate.cpp#L74)
- [`setting_is(const char* key, char* buf, size_t cap)`](../../GT5/src/gt5_idlerate.cpp#L80)
- [`wants(bool* menu, bool* bg)`](../../GT5/src/gt5_idlerate.cpp#L87)
- [`anything_wanted()`](../../GT5/src/gt5_idlerate.cpp#L97)
- [`window_in_front()`](../../GT5/src/gt5_idlerate.cpp#L105): 1 a window of this process is in front, 0 another one is, -1 can't tell (between two windows taking the focus).
- [`set_idle(bool on, long long t, const char* why)`](../../GT5/src/gt5_idlerate.cpp#L119)
- [`set_bg(bool on, long long t, const char* why)`](../../GT5/src/gt5_idlerate.cpp#L128)
- [`watcher()`](../../GT5/src/gt5_idlerate.cpp#L138)
- [`start_if_wanted()`](../../GT5/src/gt5_idlerate.cpp#L195)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_idlerate.cpp#L200)
- [`loaded()`](../../GT5/src/gt5_idlerate.cpp#L202)
- [`gt5_idlerate_menu_found(void)`](../../GT5/src/gt5_idlerate.cpp#L216): For the in-game menu and features.txt: menus at 30 need the 30 fps switch; telling a menu needs the race camera (without it only the pause screen counts, still "works"). 1 works, 0 not on this build.

## gt5_idlerate.h

[GT5/src/gt5\_idlerate.h](../../GT5/src/gt5_idlerate.h), 153 lines, tried by [test\_idlerate.cpp](../../GT5/linux/test_idlerate.cpp)

The decisions of gt5\_idlerate.cpp as plain functions with nothing of the game behind them, so a small test program can check them alone. Header-only C++, no Windows.

- [`idlerate::screen_of(int pause_state, long long view_age_ms, int replay)`](../../GT5/src/gt5_idlerate.h#L27)
- [`idlerate::menu_cap_wanted(const char* menu_fps, int cool)`](../../GT5/src/gt5_idlerate.h#L38): GT5\_MENU\_FPS: "" follows Run cooler (on from level 1), "30" on, "60" off; anything else is taken as "".
- [`idlerate::background_wanted(const char* bg, int cool)`](../../GT5/src/gt5_idlerate.h#L46): GT5\_BACKGROUND: "" follows Run cooler (on from level 1), "1" on, "0" off; anything else is taken as "".
- [`idlerate::Busy::last_second(long long now)`](../../GT5/src/gt5_idlerate.h#L66): The bytes read within the last second, this look's included.
- [`idlerate::Busy::update(long long now, unsigned long long fs, unsigned vdec, unsigned net)`](../../GT5/src/gt5_idlerate.h#L74)
- [`idlerate::Hold::step(bool cond, long long now, long long need)`](../../GT5/src/gt5_idlerate.h#L95)
- [`idlerate::Decider::step(const Inputs& in)`](../../GT5/src/gt5_idlerate.h#L127)

## gt5_inflate.h

[GT5/src/gt5\_inflate.h](../../GT5/src/gt5_inflate.h), 193 lines

Unpacks a deflate stream (RFC 1951) from memory to memory, for gt5\_unpack.cpp and linux/test\_unpack.cpp. Never reads outside of \[src, src + n) nor writes outside of \[dst, dst + room); anything that isn't a sound stream is refused.

- [`gt5_inflate::turned(uint32_t code, int bits)`](../../GT5/src/gt5_inflate.h#L16)
- [`gt5_inflate::table(uint32_t* t, size_t size, int bits, const uint8_t* lens, int n, bool one, W what)`](../../GT5/src/gt5_inflate.h#L23): size: entries in t. one: a single code, or none, may stand alone. what: the entry's kind and value for a symbol.
- [`gt5_inflate::run(const uint8_t* src, size_t n, uint8_t* dst, size_t room, size_t* used = nullptr)`](../../GT5/src/gt5_inflate.h#L59): The bytes made, or -1. used: how many of src's bytes the stream took.

## gt5_jobwait.cpp

[GT5/src/gt5\_jobwait.cpp](../../GT5/src/gt5_jobwait.cpp), 367 lines, tried by [test\_jobwait.cpp](../../GT5/linux/test_jobwait.cpp)

The game's waits for a single SPU job, without a busy thread and with the jobs done sooner.

The game hands single jobs (particles, skid marks, smoke, the cars' joints, replay data, 3D sound) to four job lists, its "managers". One function waits for one of them: Europe 1.00 0x00BF3BF8 (r3 = the job's handle) asks in a loop without a pause; the 2.xx releases (2.11: 0x00AA85F0, r3 = the manager's queue, r4 = the job's ticket) sleep 100 us between two questions, which Windows can't, so sys\_timer\_usleep keeps the processor busy for them. In Europe 1.00 above 140 frames a second the main thread spends more than half of each picture in there, for the particles of the picture before.

Settings: `GT5_JOB_WAIT`

In the log: `[job-wait]`

- [`be16(uint32_t a)`](../../GT5/src/gt5_jobwait.cpp#L58)
- [`be32(uint32_t a)`](../../GT5/src/gt5_jobwait.cpp#L59)
- [`breathe()`](../../GT5/src/gt5_jobwait.cpp#L61)
- [`by_handle(uint32_t h)`](../../GT5/src/gt5_jobwait.cpp#L73): 1.00
- [`by_ticket(uint32_t queue, uint32_t t)`](../../GT5/src/gt5_jobwait.cpp#L83): 2.xx
- [`reached(uint32_t at, uint32_t step)`](../../GT5/src/gt5_jobwait.cpp#L93)
- [`ask(const Job& j, Place* p)`](../../GT5/src/gt5_jobwait.cpp#L101)
- [`written(void* p)`](../../GT5/src/gt5_jobwait.cpp#L132): An SPU has written to the line; it holds the line's lock.
- [`line_of(uint32_t at)`](../../GT5/src/gt5_jobwait.cpp#L142)
- [`sleep_until(uint32_t at, uint32_t step)`](../../GT5/src/gt5_jobwait.cpp#L166)
- [`mode()`](../../GT5/src/gt5_jobwait.cpp#L194): GT5\_JOB\_WAIT: 0 off, 1 on, 2 on and checked
- [`first_too()`](../../GT5/src/gt5_jobwait.cpp#L205): the list waited for goes first: what cellSpurs.c does with the same switch
- [`in_turns()`](../../GT5/src/gt5_jobwait.cpp#L210): PS3\_AB\_WHAT names one of the two
- [`say()`](../../GT5/src/gt5_jobwait.cpp#L215)
- [`count()`](../../GT5/src/gt5_jobwait.cpp#L233)
- [`compare(const ppu_context* ctx, const Job& j, const Place& p)`](../../GT5/src/gt5_jobwait.cpp#L258)
- [`before_the_game_asks(const ppu_context* ctx, Look look)`](../../GT5/src/gt5_jobwait.cpp#L289)
- [`after_the_game_asked()`](../../GT5/src/gt5_jobwait.cpp#L336)
- [`gt5_pre_job_handle_wait(ppu_context* ctx)`](../../GT5/src/gt5_jobwait.cpp#L354)
- [`gt5_hook_job_handle_wait(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_jobwait.cpp#L359)
- [`gt5_pre_job_ticket_wait(ppu_context* ctx)`](../../GT5/src/gt5_jobwait.cpp#L361)
- [`gt5_hook_job_ticket_wait(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_jobwait.cpp#L366)

## gt5_league.cpp

[GT5/src/gt5\_league.cpp](../../GT5/src/gt5_league.cpp), 214 lines, tried by [test\_league.cpp](../../GT5/linux/test_league.cpp)

A ranked race of the league (the launcher's Online \> Races) in the game: the room gets the race's settings, the race is watched, and its result is written for the launcher, which signs and sends it. The measuring: gt5\_league.h.

Settings: `GT5_LAN`

In the log: `[league]`

- [`utc_ms()`](../../GT5/src/gt5_league.cpp#L52)
- [`now_s()`](../../GT5/src/gt5_league.cpp#L57)
- [`lan()`](../../GT5/src/gt5_league.cpp#L62)
- [`slurp(const char* path, size_t most)`](../../GT5/src/gt5_league.cpp#L64)
- [`folder(const char* d)`](../../GT5/src/gt5_league.cpp#L75)
- [`write(const std::string& path, const std::string& text)`](../../GT5/src/gt5_league.cpp#L83)
- [`write_whole(const std::string& path, const std::string& text)`](../../GT5/src/gt5_league.cpp#L91): Whole or not at all: the launcher may look at any moment.
- [`look()`](../../GT5/src/gt5_league.cpp#L101): race.txt again when it changed. Under s\_mx.
- [`loaded()`](../../GT5/src/gt5_league.cpp#L130): The first look is made as the game starts: gt5\_modfiles.cpp asks for the room's file then.
- [`gt5_league_wanted(void)`](../../GT5/src/gt5_league.cpp#L144): Whether a race of the league is on (gt5\_telemetry.cpp, gt5\_room.cpp). Any thread.
- [`gt5_league_room_file()`](../../GT5/src/gt5_league.cpp#L147): gt5\_modfiles.cpp: the file with the room's settings, "" without a race; and whether the game may have it now.
- [`gt5_league_update(league::In& in)`](../../GT5/src/gt5_league.cpp#L156): The race as it is right now, on its own thread: no file, nothing that waits.
- [`gt5_league_packet(room::In& in)`](../../GT5/src/gt5_league.cpp#L167): Another copy's word (gt5\_room.cpp's thread).
- [`gt5_league_run(double t)`](../../GT5/src/gt5_league.cpp#L176): Some thirty times a second on gt5\_room.cpp's thread.

## gt5_league.h

[GT5/src/gt5\_league.h](../../GT5/src/gt5_league.h), 762 lines, tried by [test\_league.cpp](../../GT5/linux/test_league.cpp)

A ranked race as this PC sees it: who finished where, who touched whom and how hard, how far each car drove in company, and the seconds around a hard contact. No game in here (linux/test\_league.cpp); the game's side is gt5\_league.cpp.

The launcher writes league/race.txt before the race (League.cs) and sends the report this makes, signed. The service (league/src/rules.js) takes what most of the PCs of the room say. Nothing in a report names a person: cars are seats, 1 to 16.

- [`league::good_word(const std::string& s, size_t max)`](../../GT5/src/gt5_league.h#L39)
- [`league::read_race(const std::string& text)`](../../GT5/src/gt5_league.h#L46)
- [`league::room_xml(const Race& r)`](../../GT5/src/gt5_league.h#L90): Written like the game's own event files (scripts/race\_maker.py), with the numbers its own maker of an online race has.
- [`league::race_number(const Race& r)`](../../GT5/src/gt5_league.h#L132)
- [`league::put_word(O& o, const Word& w)`](../../GT5/src/gt5_league.h#L140): O: room::Out, I: room::In (gt5\_room.h).
- [`league::get_word(I& in, Word& w)`](../../GT5/src/gt5_league.h#L147)
- [`league::base64(const uint8_t* b, size_t n)`](../../GT5/src/gt5_league.h#L188)
- [`league::Flow::add(const float* p, float vx, float vy)`](../../GT5/src/gt5_league.h#L203)
- [`league::Flow::way(const float* p, float vx, float vy, float out[2])`](../../GT5/src/gt5_league.h#L213): The way of the others at p who drove about where (vx, vy) points; false: nobody did.
- [`league::Flow::against(const float* p, float vx, float vy)`](../../GT5/src/gt5_league.h#L229): 1: everybody drove the other way here. -1: this way. 0: not known.
- [`league::Flow::eighth(float x, float y)`](../../GT5/src/gt5_league.h#L244)
- [`league::Flow::key(const float* p, int e)`](../../GT5/src/gt5_league.h#L245)
- [`league::Judge::start(const Race& r)`](../../GT5/src/gt5_league.h#L258)
- [`league::Judge::race()`](../../GT5/src/gt5_league.h#L259)
- [`league::Judge::number()`](../../GT5/src/gt5_league.h#L260)
- [`league::Judge::state()`](../../GT5/src/gt5_league.h#L261)
- [`league::Judge::finished()`](../../GT5/src/gt5_league.h#L262)
- [`league::Judge::heard(const Word& w, double t)`](../../GT5/src/gt5_league.h#L264)
- [`league::Judge::word(Word& w)`](../../GT5/src/gt5_league.h#L274): Our own word, for the others. false: nothing to say.
- [`league::Judge::update(const In& in)`](../../GT5/src/gt5_league.h#L287)
- [`league::Judge::idle(double t)`](../../GT5/src/gt5_league.h#L318): No race on this PC right now.
- [`league::Judge::report()`](../../GT5/src/gt5_league.h#L325): The report the launcher signs and sends (league/src/worker.js: POST /api/result). "" before the race is over.
- [`league::Judge::hits()`](../../GT5/src/gt5_league.h#L364)
- [`league::Judge::off()`](../../GT5/src/gt5_league.h#L365)
- [`league::Judge::wrong()`](../../GT5/src/gt5_league.h#L366)
- [`league::Judge::seat_of(int entry)`](../../GT5/src/gt5_league.h#L368): Which seat an entry of the race has, 0 not known.
- [`league::Judge::byte(float v)`](../../GT5/src/gt5_league.h#L409)
- [`league::Judge::clear()`](../../GT5/src/gt5_league.h#L411)
- [`league::Judge::take(int i, const Car& now, double t)`](../../GT5/src/gt5_league.h#L420)
- [`league::Judge::speed(const One& c, double t, double ago, double over, float out[2])`](../../GT5/src/gt5_league.h#L447): The mean speed between ago + over and ago seconds before t; false: not that much is known.
- [`league::Judge::at(const One& c, double t)`](../../GT5/src/gt5_league.h#L460)
- [`league::Judge::listen()`](../../GT5/src/gt5_league.h#L467)
- [`league::Judge::seats(int out[kCars])`](../../GT5/src/gt5_league.h#L483): Every seat its car: the closest pairs first.
- [`league::Judge::somebody_said()`](../../GT5/src/gt5_league.h#L507)
- [`league::Judge::over(int i)`](../../GT5/src/gt5_league.h#L508)
- [`league::Judge::total(int i)`](../../GT5/src/gt5_league.h#L514)
- [`league::Judge::best(int i)`](../../GT5/src/gt5_league.h#L523)
- [`league::Judge::done_laps(int i)`](../../GT5/src/gt5_league.h#L531)
- [`league::Judge::slowest_racing_lap()`](../../GT5/src/gt5_league.h#L534): Driving in circles behind the others earns nothing: laps slower than 115 % of the middle one don't count as company.
- [`league::Judge::company()`](../../GT5/src/gt5_league.h#L543)
- [`league::Judge::road(const In& in)`](../../GT5/src/gt5_league.h#L560): Beside the road with all four wheels, and the wrong way round.
- [`league::Judge::touch(const Car& a, const Car& b, float n[2])`](../../GT5/src/gt5_league.h#L578): Two outlines from above: how deep they are in each other along the direction where it is least, from a to b. \< 0: apart.
- [`league::Judge::touches(const In& in)`](../../GT5/src/gt5_league.h#L593)
- [`league::Judge::fault(const One& m, const One& o, double t)`](../../GT5/src/gt5_league.h#L636): How much of a contact was the player's doing, 0 to 1. Told from where both cars were and went in the second before it
- [`league::Judge::film()`](../../GT5/src/gt5_league.h#L688): Ten pictures a second of where everybody is.
- [`league::Judge::clips(bool now = false)`](../../GT5/src/gt5_league.h#L709): The clip of a contact: 8 seconds before it and 4 after. The seats are written into it last (with\_seats).
- [`league::Judge::with_seats(const Hit& h, const int* seat)`](../../GT5/src/gt5_league.h#L733)
- [`league::Judge::best_hits()`](../../GT5/src/gt5_league.h#L741): At most 40, the hardest ones, in their order.
- [`league::Judge::finish()`](../../GT5/src/gt5_league.h#L752)

## gt5_lists.h

[GT5/src/gt5\_lists.h](../../GT5/src/gt5_lists.h), 71 lines

Mods/pictures.pak: the game's own small pictures as they are on the player's disc, for the launcher's windows (share\_docs/launcher/app/GamePics.cs reads them). Written by the game on the player's PC (gt5\_volread.cpp); nothing of it is ever in a release. "car/\<label\>\_\<colour\>" a photo of each car in each of its colours, 192x108 "map/\<track\>" a map of each track, 192x108 "photo/\<track\>" a photo of each track, 680x320 "text/events" the names of the A-Spec events, UTF-8: a line each, one column a language Layout: "G5PK", u32 the number of pictures, u32 the size of the list (both little-endian), the pictures one after another, and at the end the list: "\# \<which game files they are from\>", then "\<name\>\\t\<where\>\\t\<size\>" a line.

- [`Gt5PicturePak::open(const char* path, const std::string& from)`](../../GT5/src/gt5_lists.h#L23)
- [`Gt5PicturePak::add(const std::string& name, const void* data, uint32_t size)`](../../GT5/src/gt5_lists.h#L32)
- [`Gt5PicturePak::close()`](../../GT5/src/gt5_lists.h#L40)
- [`Gt5PicturePak::from_of(const char* path)`](../../GT5/src/gt5_lists.h#L52): Which game files a pack is from; "" when it isn't there or was cut short.

## gt5_listwait.cpp

[GT5/src/gt5\_listwait.cpp](../../GT5/src/gt5_listwait.cpp), 223 lines, tried by [test\_listwait.cpp](../../GT5/linux/test_listwait.cpp)

The game's wait for its SPU job list, without a busy thread.

Each frame the game's main thread waits until the SPUs are through with the frame's job list. It asks "is list \<n\> finished?" and sleeps 100 us until it is (Europe 2.11: 0x00B95248 around 0x00B99444, sys\_timer\_usleep(100)). In a slow race that is 13 to 15 of 24 ms (JohnnyGusta's log, test build 43). Windows cannot sleep for 100 us (its shortest sleep is some 500), so sys\_timer\_usleep keeps the processor busy until the time is up: about 0.6 of a core for nothing.

Here the first such sleep after a "not finished" lasts until the SPUs have finished the list. They write their progress into one memory line, and every SPU write to a line the port watches reaches spu\_coh\_wake\_watches (spu\_coherency.c).

In the log: `[list-wait]`

- [`be16(uint32_t a)`](../../GT5/src/gt5_listwait.cpp#L48)
- [`be32(uint32_t a)`](../../GT5/src/gt5_listwait.cpp#L49)
- [`work_of(uint32_t at)`](../../GT5/src/gt5_listwait.cpp#L71)
- [`finished(uint32_t at, uint32_t end)`](../../GT5/src/gt5_listwait.cpp#L76)
- [`written(void* p)`](../../GT5/src/gt5_listwait.cpp#L84): An SPU has written to the line; it holds the line's lock.
- [`line_of(uint32_t at)`](../../GT5/src/gt5_listwait.cpp#L92)
- [`breathe()`](../../GT5/src/gt5_listwait.cpp#L114)
- [`count(bool by_spu, bool late)`](../../GT5/src/gt5_listwait.cpp#L127): late: the list was finished when the time limit ended the wait, so no write of the SPUs' had said so. That should never happen; if it does again and again, the thread sleeps as before.
- [`sleep_until(uint32_t at, uint32_t end)`](../../GT5/src/gt5_listwait.cpp#L147): Sleep until the SPUs have made it so, 2 ms at the most. False: not possible now.
- [`wait_for_work(uint32_t at)`](../../GT5/src/gt5_listwait.cpp#L164): The list is finished, its workload is still open: asked for, or an SPU in it.
- [`wait_for_list(uint64_t)`](../../GT5/src/gt5_listwait.cpp#L182): sys\_timer\_usleep for less than a millisecond: 1 when the wait is over, 0 to sleep as before.
- [`on()`](../../GT5/src/gt5_listwait.cpp#L192)
- [`gt5_hook_list_finished(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_listwait.cpp#L208): "Is list r4 of r3 finished?" (src/native/ppu\_natives.txt, hook:list\_finished)

## gt5_loadwait.cpp

[GT5/src/gt5\_loadwait.cpp](../../GT5/src/gt5_loadwait.cpp), 1153 lines, tried by [test\_loadwait.cpp](../../GT5/linux/test_loadwait.cpp)

Waiting time: loads, logos and page changes that waited for a PS3's disc, not for the work.

Settings: `GT5_FAST_LOAD`, `GT5_LOGOS`, `GT5_PAGE_SPEED`

In the log: `[load]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_loadwait.cpp#L101)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_loadwait.cpp#L107)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_loadwait.cpp#L112)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_loadwait.cpp#L119)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_loadwait.cpp#L125)
- [`object(uint32_t ea)`](../../GT5/src/gt5_loadwait.cpp#L126)
- [`low(uint32_t w)`](../../GT5/src/gt5_loadwait.cpp#L127)
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L129)
- [`now_s()`](../../GT5/src/gt5_loadwait.cpp#L138)
- [`switches()`](../../GT5/src/gt5_loadwait.cpp#L152)
- [`fast_now()`](../../GT5/src/gt5_loadwait.cpp#L171)
- [`beat_faster(int times, unsigned hold_ms)`](../../GT5/src/gt5_loadwait.cpp#L172)
- [`cpu_times(double* all, double* sys)`](../../GT5/src/gt5_loadwait.cpp#L200): A load that waits for the system (page faults, its locks) shows here: much of its processor time is in the system.
- [`LoadPace::from(double t, unsigned b, unsigned long long r)`](../../GT5/src/gt5_loadwait.cpp#L227)
- [`LoadPace::look(int least, int most, double t, unsigned b, unsigned long long r, unsigned refresh_us)`](../../GT5/src/gt5_loadwait.cpp#L228)
- [`load_begin()`](../../GT5/src/gt5_loadwait.cpp#L259)
- [`load_end()`](../../GT5/src/gt5_loadwait.cpp#L282)
- [`poll_said(int k, bool ready)`](../../GT5/src/gt5_loadwait.cpp#L316)
- [`sleep_len(uint64_t usec)`](../../GT5/src/gt5_loadwait.cpp#L344): A guest thread is about to sleep for usec (a millisecond or more): how long it shall be.
- [`native(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L374)
- [`wait_beats(const ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L431): The beats that wait(s) would take: 0 = no number, or none to shorten.
- [`ask_game(int k, ppu_context* ctx, uint32_t sp, uint32_t out, uint32_t self)`](../../GT5/src/gt5_loadwait.cpp#L440): One call of a script function in the caller's place: its own frame below the script's, `out` = where the answer goes.
- [`wait_native(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L452)
- [`Finder::code(uint32_t a)`](../../GT5/src/gt5_loadwait.cpp#L518)
- [`Finder::opd(uint32_t a)`](../../GT5/src/gt5_loadwait.cpp#L519)
- [`Finder::toc_of(uint32_t ea)`](../../GT5/src/gt5_loadwait.cpp#L521): the table the code around ea uses: both neighbours must agree
- [`Finder::run()`](../../GT5/src/gt5_loadwait.cpp#L543)
- [`Finder::pick(int k, int by)`](../../GT5/src/gt5_loadwait.cpp#L605): A name can be registered on more than one class: the one next to its class's own unmistakable name.
- [`find_natives()`](../../GT5/src/gt5_loadwait.cpp#L618)
- [`waits_found()`](../../GT5/src/gt5_loadwait.cpp#L633)
- [`logo_cut(uint32_t self)`](../../GT5/src/gt5_loadwait.cpp#L647): The logos are a list of steps {what, hundredths of a second}: 0 end, 1 next picture, 2 fade in, 3 hold, 4 fade out, 5 nothing. Goes to the last fade-out from wherever the list is, at the brightness on screen.
- [`logo_step(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L670)
- [`logo_wait(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L685)
- [`transition_of(uint32_t context)`](../../GT5/src/gt5_loadwait.cpp#L756)
- [`state_of(uint32_t context)`](../../GT5/src/gt5_loadwait.cpp#L761)
- [`class_name(uint32_t vptr)`](../../GT5/src/gt5_loadwait.cpp#L766): by the class's type information; "?" when that isn't one
- [`hands_off()`](../../GT5/src/gt5_loadwait.cpp#L781): Why a page change keeps the game's own pace now; nullptr: it needn't. Not with a race on the screen (a replay and the screen before a start count as one) and not while a LAN room or an online party talks.
- [`change_over(Change& c)`](../../GT5/src/gt5_loadwait.cpp#L790)
- [`change_turns(Change& c, uint32_t tr, uint32_t state)`](../../GT5/src/gt5_loadwait.cpp#L800)
- [`look_begin()`](../../GT5/src/gt5_loadwait.cpp#L849): false: the other thread is at it
- [`look_end()`](../../GT5/src/gt5_loadwait.cpp#L850)
- [`change_look()`](../../GT5/src/gt5_loadwait.cpp#L851): between the two
- [`page_pass(int held)`](../../GT5/src/gt5_loadwait.cpp#L868): Once a beat, on the beat's own thread. True while the faster beat runs because the old page is gone and the next one hasn't begun: 5 s at most. A race load behind its loading screen has its own pace (\[fastload\])
- [`context_seen(uint32_t context, uint32_t tr, bool own)`](../../GT5/src/gt5_loadwait.cpp#L895): An actor of this context is stepped: is it the context to follow?
- [`context_unknown()`](../../GT5/src/gt5_loadwait.cpp#L906): every context has a transition from the start: this would be another layout
- [`actor_step(int i, ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L913)
- [`step_wrap(ppu_context* ctx)`](../../GT5/src/gt5_loadwait.cpp#L948)
- [`fill(void (**t)(ppu_context*), Seq<I...>)`](../../GT5/src/gt5_loadwait.cpp#L952)
- [`find_pages()`](../../GT5/src/gt5_loadwait.cpp#L954)
- [`find_logos()`](../../GT5/src/gt5_loadwait.cpp#L979)
- [`lifted(const uint32_t* opd, void (**fn)(ppu_context*), int n)`](../../GT5/src/gt5_loadwait.cpp#L988): The lifted functions of n descriptors, in one pass over the table; false unless all are there.
- [`wrap(uint32_t opd, void (*fn)(ppu_context*))`](../../GT5/src/gt5_loadwait.cpp#L998)
- [`known()`](../../GT5/src/gt5_loadwait.cpp#L1051)
- [`take_known()`](../../GT5/src/gt5_loadwait.cpp#L1063)
- [`loaded()`](../../GT5/src/gt5_loadwait.cpp#L1078)
- [`gt5_logos_found(void)`](../../GT5/src/gt5_loadwait.cpp#L1115): Can the start-up logos be cut here (the F1 menu shows their row then)?
- [`gt5_loadwait_pass(int held)`](../../GT5/src/gt5_loadwait.cpp#L1118): One vblank pass of the Organizer (gt5\_ticks.cpp); held = menus or a transition: no race is stepped in it.
- [`gt5_loadwait_test_pace(int first, int least, int most, double t, unsigned beats, unsigned long long read_us)`](../../GT5/src/gt5_loadwait.cpp#L1129): For the check in GT5\\linux\\test\_loadwait.cpp.
- [`gt5_loadwait_test_find(uint32_t* natives, uint32_t* logos, uint32_t* steps, int* n_steps)`](../../GT5/src/gt5_loadwait.cpp#L1135)
- [`gt5_loadwait_test_known(uint32_t* natives, uint32_t* logos, uint32_t* steps, int* n_steps)`](../../GT5/src/gt5_loadwait.cpp#L1144)

## gt5_longjmp.cpp

[GT5/src/gt5\_longjmp.cpp](../../GT5/src/gt5_longjmp.cpp), 142 lines

Setjmp/longjmp for the recompiled build. Adapted from the GT5 Prologue port.

func\_00D00D74 and func\_00D00E98 are the PS3 libc setjmp and longjmp: the first saves r1, r2, r13-r31, LR, CR and the callee-saved FPRs into a 16-byte-aligned buffer, the second loads them all back. On hardware longjmp ends in `blr` \*after\* restoring LR from the buffer, so the branch goes to the setjmp call site, not to longjmp's own caller.

A static recompiler cannot express that. ppu\_lifter emits longjmp's `blr` as a plain `return;`, so the lifted longjmp restores every guest register and then returns to whoever called it, now running with the register values that were live at the setjmp. Prologue's LZ decoder aborts a decompression this way, and this binary has the same call shape (2 setjmp sites, 3 longjmp sites).

In the log: `[ppu]`, `[setjmp]`

- [`gt5_jmp_key(uint32_t ea)`](../../GT5/src/gt5_longjmp.cpp#L70): The guest rounds the buffer pointer up to 16 in both setjmp and longjmp (addi r3,r3,15 / rldicr r3,r3,0,59), so key on the same value.
- [`gt5_jmp_restore_depth(void)`](../../GT5/src/gt5_longjmp.cpp#L73): GT5\_LONGJMP\_DEPTH=0: do not put the indirect-call count back (the old behaviour).
- [`gt5_jmp_push(uint32_t buf_ea)`](../../GT5/src/gt5_longjmp.cpp#L80)
- [`gt5_jmp_depth(void)`](../../GT5/src/gt5_longjmp.cpp#L93)
- [`gt5_jmp_unwind(int depth)`](../../GT5/src/gt5_longjmp.cpp#L94)
- [`gt5_jmp_note(const gt5_jmp& e, int depth_now, bool restore)`](../../GT5/src/gt5_longjmp.cpp#L98): A few lines for the log: the first longjmps, then one every 2,000, with how many indirect calls each one leaves behind and the thread's count afterwards.
- [`gt5_jmp_fire(uint32_t buf_ea, int value)`](../../GT5/src/gt5_longjmp.cpp#L115): Returns only if no live buffer matches, in which case the caller falls back to the old behaviour and returns normally.
- [`gt5_jmp_host(gt5_jmp* e)`](../../GT5/src/gt5_longjmp.cpp#L141): The call-site patch cannot see the layout of gt5\_jmp, so hand it the jmp\_buf. setjmp still expands lexically at the call site, which is the part that matters -- this only locates the storage.

## gt5_memwatch.cpp

[GT5/src/gt5\_memwatch.cpp](../../GT5/src/gt5_memwatch.cpp), 661 lines, tried by [test\_memwatch.cpp](../../GT5/linux/test_memwatch.cpp)

How full the game's memories are, and a net under them (23 Dec 2026).

The game shares its memory out by hand: one main heap, graphics memory, and in both of them pieces for each scene (the cars, the drivers, the course) that have a small heap of their own inside. All sizes were made to measure for the console. When one is too small, the main heap waits without an end and the others answer "address 0", which most of the callers never look at: the next thing written lands at the start of the memory and runs over the program.

WATCH. The allocators are the game's own; after each of them runs, the heap it worked on is noted here. A thread of the port looks at the noted ones once a second and adds up their lists. The log gets one \[memory\] line when things have settled after a load, and one when the main heap or graphics memory passes 85 %.

In the log: `[memory]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_memwatch.cpp#L47)
- [`mb(uint64_t n)`](../../GT5/src/gt5_memwatch.cpp#L48)
- [`in_ram(uint32_t ea)`](../../GT5/src/gt5_memwatch.cpp#L49)
- [`number(const char* name, int unset)`](../../GT5/src/gt5_memwatch.cpp#L51)
- [`on()`](../../GT5/src/gt5_memwatch.cpp#L56)
- [`net()`](../../GT5/src/gt5_memwatch.cpp#L57)
- [`quick(uint32_t ea)`](../../GT5/src/gt5_memwatch.cpp#L79)
- [`met(uint32_t ea, Kind kind, const ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L82)
- [`gone(uint32_t ea)`](../../GT5/src/gt5_memwatch.cpp#L111)
- [`sum_scene(uint32_t h)`](../../GT5/src/gt5_memwatch.cpp#L121): {+4 start, +8 end}; a piece: {before, end, -1 when used, ..}
- [`sum_lists(uint32_t h)`](../../GT5/src/gt5_memwatch.cpp#L136): {+4 free pieces, +8 used ones}; a piece: {+8 next, +20 address, +24 size}
- [`sum_main(uint32_t mgr)`](../../GT5/src/gt5_memwatch.cpp#L151): pieces of 8 KB: a table of {first, last, list}, in pages of 512
- [`caller(const ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L173): Return addresses: the caller, then up the chain of stack frames. Right after a function came back: it kept its return address in its caller's frame (every function hooked here has a frame of its own).
- [`callers(const ppu_context* ctx, uint32_t* out, int cap)`](../../GT5/src/gt5_memwatch.cpp#L178)
- [`write_callers(const ppu_context* ctx, char* out, size_t cap)`](../../GT5/src/gt5_memwatch.cpp#L191)
- [`gt5_memwatch_looks(uint32_t pc)`](../../GT5/src/gt5_memwatch.cpp#L206): Does the code behind a call look whether the answer (r3) is 0, before it uses it? 1 yes, 0 no, 2 it hands the answer to its own caller.
- [`caller_looks(const ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L266)
- [`calls()`](../../GT5/src/gt5_memwatch.cpp#L291)
- [`last_piece(uint32_t size, uint32_t align)`](../../GT5/src/gt5_memwatch.cpp#L310)
- [`say_full(const ppu_context* ctx, const char* what, uint32_t heap, const Sum& s, uint32_t size, ...)`](../../GT5/src/gt5_memwatch.cpp#L324)
- [`scene_full(ppu_context* ctx, uint32_t heap, uint32_t size, uint32_t align, bool gfx)`](../../GT5/src/gt5_memwatch.cpp#L335): A scene's heap said no.
- [`give_back(const Lent& l)`](../../GT5/src/gt5_memwatch.cpp#L383)
- [`freed(uint32_t heap, uint32_t piece, bool gfx)`](../../GT5/src/gt5_memwatch.cpp#L391): piece: one of the net's? Then it goes back where it came from.
- [`ended(uint32_t heap, bool gfx)`](../../GT5/src/gt5_memwatch.cpp#L405): The heap goes away with all that is in it; so do the net's pieces of it.
- [`line(const char* when)`](../../GT5/src/gt5_memwatch.cpp#L425)
- [`look()`](../../GT5/src/gt5_memwatch.cpp#L445)
- [`start()`](../../GT5/src/gt5_memwatch.cpp#L492)
- [`gt5_memwatch_look()`](../../GT5/src/gt5_memwatch.cpp#L502)
- [`gt5_memwatch_own(uint32_t size, uint32_t align)`](../../GT5/src/gt5_memwatch.cpp#L503)
- [`gt5_memwatch_largest()`](../../GT5/src/gt5_memwatch.cpp#L504)
- [`gt5_memwatch_gfx_largest()`](../../GT5/src/gt5_memwatch.cpp#L510)
- [`gt5_memwatch_gfx_heap(uint32_t heap, uint32_t* used, uint32_t* largest)`](../../GT5/src/gt5_memwatch.cpp#L516)
- [`gt5_memwatch_scene_of(uint32_t ea)`](../../GT5/src/gt5_memwatch.cpp#L522)
- [`gt5_memwatch_for_scene(uint32_t heap, uint32_t size, uint32_t align, uint32_t spare)`](../../GT5/src/gt5_memwatch.cpp#L535)
- [`gt5_memwatch_numbers(gt5_memwatch_state* s)`](../../GT5/src/gt5_memwatch.cpp#L554)
- [`gt5_main_heap(void)`](../../GT5/src/gt5_memwatch.cpp#L564): its manager, 0: not seen yet (gt5\_rewind.cpp)
- [`gt5_hook_mem_main(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L565)
- [`gt5_hook_mem_scene(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L579): A scene's heap: r3 the heap, r4 size, r5 alignment -\> r3.
- [`gt5_pre_mem_scene_free(ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L585)
- [`gt5_hook_mem_scene_free(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L589)
- [`gt5_pre_mem_scene_end(ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L592)
- [`gt5_hook_mem_scene_end(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L593)
- [`gt5_hook_mem_gfx(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L595): The same for a scene's graphics heap.
- [`gt5_pre_mem_gfx_free(ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L601)
- [`gt5_hook_mem_gfx_free(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L605)
- [`gt5_pre_mem_gfx_end(ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L606)
- [`gt5_hook_mem_gfx_end(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L607)
- [`gt5_hook_mem_list(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L610): A piece from one of the graphics side's address lists: r3 the list -\> r3 a record {.. +20 address}. Four lists use it; the one with addresses from 0xC0000000 on is graphics memory.
- [`gt5_hook_mem_graphics(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L617): Graphics memory: r3 size, r4 alignment -\> r3 address.
- [`gt5_pre_mem_pair(ppu_context* ctx)`](../../GT5/src/gt5_memwatch.cpp#L630)
- [`gt5_hook_mem_pair(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memwatch.cpp#L653): Made: {main memory's object, its counter, graphics memory's object, its counter}; the heap lies at +8 of each.

## gt5_memwatch.h

[GT5/src/gt5\_memwatch.h](../../GT5/src/gt5_memwatch.h), 22 lines, tried by [test\_memwatch.cpp](../../GT5/linux/test_memwatch.cpp)

See gt5\_memwatch.cpp

## gt5_modelfirst.cpp

[GT5/src/gt5\_modelfirst.cpp](../../GT5/src/gt5_modelfirst.cpp), 59 lines

The jobs the next picture waits for go first (23 Dec 2026).

While one picture is drawn, the game already prepares the next: its thread fills the job list "MdlSetJobArray" (the poses and the parts to draw of every car and object), the visibility test ("feArray") waits for the last of those jobs, the car jobs ("GPUSyncArray") wait for the visibility test, and the drawing goes in step with the car jobs. The game gives that first list the worst priority of its seven (7; the car jobs have 3 and 4). On the PlayStation the car jobs had four of the five SPUs. Here they have six of the seven workers, so for most of a picture one worker was left for the list that decides when the next picture can start: in players' recordings the car jobs of the next picture began 4 to 15 ms after the last picture was finished, on a Steam Deck in every frame.

Settings: `GT5_MODEL_FIRST`

In the log: `[model-first]`

- [`logical_processors()`](../../GT5/src/gt5_modelfirst.cpp#L32)
- [`set_rule()`](../../GT5/src/gt5_modelfirst.cpp#L45)

## gt5_nearparts.cpp

[GT5/src/gt5\_nearparts.cpp](../../GT5/src/gt5_nearparts.cpp), 151 lines, tried by [test\_nearparts.cpp](../../GT5/linux/test_nearparts.cpp)

GT5\_NEAR\_PARTS (on unless 0): on the tracks left over from earlier games nothing near the car is left out.

What of a track is drawn, the game looks up in a list: the track has some viewpoints, each with the numbers of the parts to be seen from there, and the nearest one to the camera counts. The disc still has the tracks of earlier games, and mods like the Master Mod open them. Their lists were never finished: a viewpoint every 100 to 200 metres, so a wall comes up when the next one counts; parts that no viewpoint names; and on a few the numbers of another make of the track. When such a track is in the memory (hook:course\_ready), each viewpoint gets the parts within 250 m of it as well, in memory of the port's own. Nothing is taken away but numbers of parts that don't exist.

In the log: `[near-parts]`, `[old-shadows]`

- [`Guest::ok(uint32_t ea, uint32_t bytes)`](../../GT5/src/gt5_nearparts.cpp#L32)
- [`Guest::rd32(uint32_t ea)`](../../GT5/src/gt5_nearparts.cpp#L33)
- [`Guest::rd8(uint32_t ea)`](../../GT5/src/gt5_nearparts.cpp#L34)
- [`Guest::rd16(uint32_t ea)`](../../GT5/src/gt5_nearparts.cpp#L35)
- [`Guest::rdf(uint32_t ea)`](../../GT5/src/gt5_nearparts.cpp#L36)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_nearparts.cpp#L38)
- [`wr16(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_nearparts.cpp#L39)
- [`sum(uint32_t lo, uint32_t hi)`](../../GT5/src/gt5_nearparts.cpp#L47): What lies there, in one number: a later track at the same address whose own lists lie where ours were isn't done yet.
- [`put(const Guest& m, uint32_t heap, const nearparts::Result& r, uint32_t* lo)`](../../GT5/src/gt5_nearparts.cpp#L55): A track's list of viewpoints with what its viewpoints get, in memory of the port's own. -\> what it takes (bytes), 0: no room, or nothing to change
- [`shadows(const Guest& m, uint32_t course, uint32_t heap)`](../../GT5/src/gt5_nearparts.cpp#L73): What stands upright throws a shadow: marks for its parts, a list for the pass in its pieces' scripts.
- [`course_ready(uint32_t course)`](../../GT5/src/gt5_nearparts.cpp#L100)
- [`gt5_hook_model_ready(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_nearparts.cpp#L136): hook:model\_ready: a model (a track's, a car's, any) has its addresses now.
- [`gt5_nearparts_found(void)`](../../GT5/src/gt5_nearparts.cpp#L147)
- [`gt5_hook_course_ready(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_nearparts.cpp#L150): hook:course\_ready (src/native/ppu\_natives.txt): a track's file is in the memory and has its addresses; r3 the track.

## gt5_nearparts.h

[GT5/src/gt5\_nearparts.h](../../GT5/src/gt5_nearparts.h), 111 lines, tried by [test\_nearparts.cpp](../../GT5/linux/test_nearparts.cpp)

The work of gt5\_nearparts.cpp on a track in the game's memory, apart from the game (also in linux/test\_nearparts.cpp).

A track is a list of addresses: +4 its model ("MDL3": +10 how many parts, +30 their table, 48 bytes each: +12 corners of the part's box, +14 their address), +28 what is drawn from where ("Vls1": +20 the viewpoints, +30 how many, 32 bytes each: x, z, +8 how many parts, +10 their numbers).

- [`nearparts::Result::bytes()`](../../GT5/src/gt5_nearparts.h#L22)
- [`nearparts::earlier(const Mem& m, uint32_t course)`](../../GT5/src/gt5_nearparts.h#L32): Is it a track of an earlier game? Of the disc's 184 tracks exactly those have a list at +10 and hardly a part that throws a shadow: 19 at most, the finished ones with that list 44 and more.
- [`nearparts::look(const Mem& m, uint32_t course, bool all_parts, Result* out, uint32_t which = 0x28, ...)`](../../GT5/src/gt5_nearparts.h#L47): Mem: ok(ea, bytes), rd32(ea), rd16(ea), rdf(ea). For the list at +34 (what throws a shadow on the cars, where there is one)

## gt5_onegame.c

[GT5/src/gt5\_onegame.c](../../GT5/src/gt5_onegame.c), 403 lines, tried by [test\_onegame.c](../../GT5/linux/test_onegame.c)

One game per install: what a start does when another gt5 still runs on the same files.

Two games on one hdd1 wait for each other: at its start the game deletes hdd1/cache/\<title\>/game\*.db and tries again until it is gone, which it never is while the other game has it open. That is a black window for ever, and it is what a player gets who presses Play again while an old gt5.exe hangs without a window (24 Dec 2026).

Settings: `GT5_LAUNCHER_LANG`, `GT5_MENU_LANG`, `PS3_LANG`

In the log: `[one]`

- [`one_env(const wchar_t* name, wchar_t* b, DWORD n)`](../../GT5/src/gt5_onegame.c#L68)
- [`one_on(const wchar_t* name)`](../../GT5/src/gt5_onegame.c#L74)
- [`one_lang(void)`](../../GT5/src/gt5_onegame.c#L79): English, Chinese, Spanish, Portuguese, French, Italian, German, Russian: rsx\_null\_backend.c's order
- [`one_started(HANDLE p)`](../../GT5/src/gt5_onegame.c#L108): when a process was made, in 100 ns; 0: not known
- [`one_program(HANDLE p, wchar_t* b, DWORD n)`](../../GT5/src/gt5_onegame.c#L114): the full path of a process's program
- [`one_take(const wchar_t* path)`](../../GT5/src/gt5_onegame.c#L120): 1: the file is ours now; 0: another game has it; -1: no such place, or it can't be known: start as ever.
- [`one_other(const wchar_t* path, DWORD* pid)`](../../GT5/src/gt5_onegame.c#L144): The game that has the file, as a handle that keeps its id its own; NULL unless its start time and its program's full path are both the file's. Nothing but what this returns is ever ended or brought to the front.
- [`one_window(HWND w, LPARAM a)`](../../GT5/src/gt5_onegame.c#L169)
- [`one_front(DWORD pid)`](../../GT5/src/gt5_onegame.c#L179): Its window, brought to the front when it answers within 2 s.
- [`one_box(const wchar_t* text, UINT kind)`](../../GT5/src/gt5_onegame.c#L189)
- [`one_say(const char* what, DWORD pid)`](../../GT5/src/gt5_onegame.c#L193)
- [`one_game(int hidden)`](../../GT5/src/gt5_onegame.c#L202): 0: go on; GT5\_ONE\_EXIT: this start is over.
- [`one_run(void)`](../../GT5/src/gt5_onegame.c#L262)
- [`one_started(long pid)`](../../GT5/src/gt5_onegame.c#L272): when a process was made, in ticks since the start of the PC; 0: not known
- [`one_program(long pid, char* b, size_t n)`](../../GT5/src/gt5_onegame.c#L286): the full path of a process's program
- [`one_take(const char* path)`](../../GT5/src/gt5_onegame.c#L297)
- [`one_other(const char* path, unsigned long long* made, char* exe)`](../../GT5/src/gt5_onegame.c#L310): What the file says: the id, and with "made" and "exe" the rest.
- [`one_end(const char* path)`](../../GT5/src/gt5_onegame.c#L331): gt5 --end-other: ends the game that has the file. The pidfd stays that one process however its number is used later.
- [`one_run(int argc, char** argv)`](../../GT5/src/gt5_onegame.c#L359)

## gt5_openroof.cpp

[GT5/src/gt5\_openroof.cpp](../../GT5/src/gt5_openroof.cpp), 71 lines, tried by [test\_openroof.cpp](../../GT5/linux/test_openroof.cpp)

Open roofs: convertibles the game races with their roof on, though its garage has them open.

GT5\_OPEN\_ROOFS=\<numbers of car models\> (the launcher's Mods page). A race reads car/race/\<number\>, the car with its roof on; the garage shows car/hq/\<number\>, open and too big for a race. scripts/open\_roof.py makes one race file out of the two. That takes a minute or two a car, about 250 MB and those two files, so it is done beside the game, once (gt5\_convert.h); the car has it from the next start.

Settings: `GT5_OPEN_ROOFS`

In the log: `[openroof]`

- [`env_on(const char* n)`](../../GT5/src/gt5_openroof.cpp#L24)
- [`cars()`](../../GT5/src/gt5_openroof.cpp#L26)
- [`make_all(const std::vector<openroof::Job>& all)`](../../GT5/src/gt5_openroof.cpp#L43)
- [`gt5_openroof_on()`](../../GT5/src/gt5_openroof.cpp#L54)
- [`gt5_openroof_make(const std::string& release, const openroof::Load& load, const openroof::Taken& taken, ...)`](../../GT5/src/gt5_openroof.cpp#L57): Once, before the game has any of these files. release: which one the game is. theirs: the finished files, by the path the game asks for.
- [`gt5_openroof_ready()`](../../GT5/src/gt5_openroof.cpp#L67): The finished files are where the game finds them: now the others are made, after the player's own cars (gt5\_owncar\_ready).

## gt5_openroof.h

[GT5/src/gt5\_openroof.h](../../GT5/src/gt5_openroof.h), 97 lines, tried by [test\_openroof.cpp](../../GT5/linux/test_openroof.cpp)

Open roofs: which cars, and what is made of them already. gt5\_openroof.cpp has the moment and the notice.

GT5\\openroofs\\\<number\>: files\\car\\race\\\<number\>, and made.txt (what it was made from) or why.txt (why it could not be, and in its last line what from: it is not tried again until that changes; an empty last line: the next start tries again).

In the log: `[openroof]`

- [`openroof::chosen(const char* v, std::vector<std::string>* other)`](../../GT5/src/gt5_openroof.h#L25): GT5\_OPEN\_ROOFS: their numbers, with commas or spaces. Each once; what isn't one of them goes into `other`.
- [`openroof::made(const std::filesystem::path& own, const std::string& code)`](../../GT5/src/gt5_openroof.h#L43)
- [`openroof::sort_out(const std::filesystem::path& dir, const std::vector<std::string>& cars, ...)`](../../GT5/src/gt5_openroof.h#L47): What is there goes into `theirs`, by the path the game asks for; what isn't gets the game's own two files laid out and comes back as a job. of: the script and the release of the game. only\_look
- [`openroof::make(const std::filesystem::path& dir, const Job& j, const std::filesystem::path& py, ...)`](../../GT5/src/gt5_openroof.h#L74): One car, now. true: its file is there.

## gt5_owncore.cpp

[GT5/src/gt5\_owncore.cpp](../../GT5/src/gt5_owncore.cpp), 317 lines, tried by [test\_owncore.cpp](../../GT5/linux/test_owncore.cpp)

A processor core of its own for the drawing thread.

One thread turns the game's drawing commands into the renderer's (the "rsx walker" of the \[threads\] line). On a fast PC it is what a full race waits for. A core's two logical processors share its caches and arithmetic, so an SPU job that lands on the other half of that core slows it by a third or more: a made-up race frame took 8.7 ms with SPU-like work on four cores and 6.1 ms with the core to itself, and the SPU-like work lost about 5 % at most.

So the game's busy threads (SPU jobs, game threads, shader builders, the recording thread) are kept off one core, and the drawing thread is put on it. Threads of the graphics driver, sound and Windows are left alone.

In the log: `[own-core]`

- [`gt5_owncore_pick(const gt5_owncore_cpu* c, int n, int* fast_cores)`](../../GT5/src/gt5_owncore.cpp#L27)
- [`gt5_owncore_begin(gt5_owncore_measure* m, int preset)`](../../GT5/src/gt5_owncore.cpp#L55)
- [`gt5_owncore_result(const gt5_owncore_measure* m, double* mean, double* error)`](../../GT5/src/gt5_owncore.cpp#L61)
- [`gt5_owncore_step(gt5_owncore_measure* m, double fps, double walker_used)`](../../GT5/src/gt5_owncore.cpp#L71)
- [`allowed()`](../../GT5/src/gt5_owncore.cpp#L136)
- [`read_cpus(gt5_owncore_cpu* out, uint64_t mask)`](../../GT5/src/gt5_owncore.cpp#L143)
- [`place(unsigned long tid, uint64_t mask, uint64_t)`](../../GT5/src/gt5_owncore.cpp#L170)
- [`allowed()`](../../GT5/src/gt5_owncore.cpp#L180)
- [`read_number(int cpu, const char* what, int otherwise)`](../../GT5/src/gt5_owncore.cpp#L191)
- [`read_cpus(gt5_owncore_cpu* out, uint64_t mask)`](../../GT5/src/gt5_owncore.cpp#L201)
- [`place(unsigned long tid, uint64_t mask, uint64_t all)`](../../GT5/src/gt5_owncore.cpp#L215)
- [`stays_off(const char* kind)`](../../GT5/src/gt5_owncore.cpp#L228)
- [`name_cpus(uint64_t mask, char* s, size_t size)`](../../GT5/src/gt5_owncore.cpp#L235)
- [`gt5_owncore_away(void)`](../../GT5/src/gt5_owncore.cpp#L247)
- [`gt5_owncore_chosen(void)`](../../GT5/src/gt5_owncore.cpp#L248)
- [`gt5_owncore_cpus(gt5_owncore_cpu* out, uint64_t* mask)`](../../GT5/src/gt5_owncore.cpp#L249)
- [`gt5_owncore_period(const gt5_owncore_thread* t, int n, double walker_used, double seconds)`](../../GT5/src/gt5_owncore.cpp#L251)
- [`gt5_owncore_period(const gt5_owncore_thread*, int, double, double)`](../../GT5/src/gt5_owncore.cpp#L315)

## gt5_owncore.h

[GT5/src/gt5\_owncore.h](../../GT5/src/gt5_owncore.h), 40 lines, tried by [test\_owncore.cpp](../../GT5/linux/test_owncore.cpp)

A processor core of its own for the thread that draws ("rsx walker"); see gt5\_owncore.cpp.

## gt5_poolmarks.cpp

[GT5/src/gt5\_poolmarks.cpp](../../GT5/src/gt5_poolmarks.cpp), 65 lines

The memory for a picture's drawing commands, without the reservation marks of earlier pictures.

A line (128 bytes) of the console's memory that an SPU has reserved is marked for good in the port: a store of the game's main thread to it takes the line's lock, tells whoever holds a reservation, and lets go again, some 20 ns instead of less than one. That is right for the few lines the threads talk through. But the game has two pools for the drawing commands, one a picture in turn, and in time nearly all of their lines were reserved once by some job. The main thread writes a snapshot of its drawing state there for each model list, much of it word by word and byte by byte.

In the log: `[pool-marks]`

- [`on()`](../../GT5/src/gt5_poolmarks.cpp#L28)
- [`gt5_pre_pool_start(ppu_context* ctx)`](../../GT5/src/gt5_poolmarks.cpp#L43): "Start this pool anew": r3 its memory, r4 its size (src/native/ppu\_natives.txt, wrap:pool\_start). The game's thread that draws calls it, once a picture. Its own work comes after this.
- [`gt5_hook_pool_start(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_poolmarks.cpp#L64)

## gt5_purecall.cpp

[GT5/src/gt5\_purecall.cpp](../../GT5/src/gt5_purecall.cpp), 69 lines, tried by [test\_purecall.cpp](../../GT5/linux/test_purecall.cpp)

A method of an object that is only half there.

While an object is made or destroyed, a method that only the finished object has leads to one function of the game's C++ library, which ends the game ("pure virtual method called"). LeshaSche's game (Europe 2.11 with the Master Mod, 22 Dec 2026) ended that way after an hour and a half: the sound driver, once a frame, finished a sound whose effect another of the game's threads was just destroying. The console's threads never meet there; on a PC with 36 processors they can.

The object has nothing to do at that moment, so here such a call does nothing: it is noted in the log (the object, its table of methods, who called) and the game goes on. A game that asks for ever in a tight loop is ended after all, with the game's own message. GT5\_PURE\_CALL=0: always the game's own way.

In the log: `[pure-call]`

- [`ok(uint32_t ea)`](../../GT5/src/gt5_purecall.cpp#L26)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_purecall.cpp#L27)
- [`gt5_pre_pure_call(ppu_context* ctx)`](../../GT5/src/gt5_purecall.cpp#L41): wrap:pure\_call in src/native/ppu\_natives.txt: 1 = done, 0 = the game's own function, which ends the game.
- [`gt5_hook_pure_call(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_purecall.cpp#L68)

## gt5_reflectturns.h

[GT5/src/gt5\_reflectturns.h](../../GT5/src/gt5_reflectturns.h), 101 lines, tried by [test\_reflectturns.cpp](../../GT5/linux/test_reflectturns.cpp)

Which of the six faces of the cars' reflections are drawn in this picture. Rules only: no game, no clock, no settings (gt5\_envshadow.cpp \[turns\] has those; linux/test\_reflectturns.cpp drives it through made-up races).

- [`gt5_reflect_turns::rounds(int i)`](../../GT5/src/gt5_reflectturns.h#L33)
- [`gt5_reflect_turns::fit(double pictures)`](../../GT5/src/gt5_reflectturns.h#L44): pictures: how many a round may take
- [`gt5_reflect_turns::run(double t, const float pos[3], int rate = 1, unsigned picture = 0)`](../../GT5/src/gt5_reflectturns.h#L58): One run of the pass at t seconds with the cube at pos. rate: PS3\_ENVMAP\_RATE, every so many sixtieths of a second a whole cube (1: as good as it gets, 30 a second). picture: its number if there is one, else 0.
- [`gt5_reflect_turns::far_from(const double a[3], const double b[3])`](../../GT5/src/gt5_reflectturns.h#L92)

## gt5_rewind.cpp

[GT5/src/gt5\_rewind.cpp](../../GT5/src/gt5_rewind.cpp), 581 lines, tried by [test\_rewind.cpp](../../GT5/linux/test_rewind.cpp)

GT5\_REWIND=1 (off by default): hold a button in a race and it runs backwards, let go and drive on from there.

Settings: `GT5_REWIND`

In the log: `[rewind]`, `[rewind-test]`

- [`now_us()`](../../GT5/src/gt5_rewind.cpp#L58): linux/test\_rewind\_race.cpp
- [`now_us()`](../../GT5/src/gt5_rewind.cpp#L60)
- [`now_ms()`](../../GT5/src/gt5_rewind.cpp#L62)
- [`button()`](../../GT5/src/gt5_rewind.cpp#L70)
- [`parts()`](../../GT5/src/gt5_rewind.cpp#L79)
- [`Cost::add(double us)`](../../GT5/src/gt5_rewind.cpp#L82)
- [`Cost::mean()`](../../GT5/src/gt5_rewind.cpp#L82)
- [`live(const Block& b)`](../../GT5/src/gt5_rewind.cpp#L109)
- [`look_up()`](../../GT5/src/gt5_rewind.cpp#L121): The race's pieces as they are now; new ones join the ring. false: something isn't as expected.
- [`check_links()`](../../GT5/src/gt5_rewind.cpp#L165): Before anything is written: a piece the game has freed and given to somebody else meanwhile looks the same from outside. It is the race's as long as the one that led to it still does.
- [`keep(uint32_t clock)`](../../GT5/src/gt5_rewind.cpp#L181)
- [`put_back()`](../../GT5/src/gt5_rewind.cpp#L189)
- [`seconds(uint32_t ticks)`](../../GT5/src/gt5_rewind.cpp#L208)
- [`sum_up()`](../../GT5/src/gt5_rewind.cpp#L210)
- [`new_race(uint32_t R)`](../../GT5/src/gt5_rewind.cpp#L217)
- [`settings()`](../../GT5/src/gt5_rewind.cpp#L236)
- [`whole()`](../../GT5/src/gt5_rewind.cpp#L265)
- [`places()`](../../GT5/src/gt5_rewind.cpp#L276)
- [`compare(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, ...)`](../../GT5/src/gt5_rewind.cpp#L282)
- [`test_step(uint32_t clock)`](../../GT5/src/gt5_rewind.cpp#L328): true: this step is the test's.
- [`day_of(uint32_t R)`](../../GT5/src/gt5_rewind.cpp#L358): Once, when the game's program is in memory: the table of the heap's sizes (a search through all of it, not for a race). The hour of the day goes back as well
- [`day_save(void* to)`](../../GT5/src/gt5_rewind.cpp#L364)
- [`day_load(const void* from)`](../../GT5/src/gt5_rewind.cpp#L372)
- [`find_all()`](../../GT5/src/gt5_rewind.cpp#L379)
- [`said_back(uint32_t clock)`](../../GT5/src/gt5_rewind.cpp#L390)
- [`before(uint32_t R)`](../../GT5/src/gt5_rewind.cpp#L408)
- [`after(uint32_t R)`](../../GT5/src/gt5_rewind.cpp#L489)
- [`gt5_pre_race_step(ppu_context* ctx)`](../../GT5/src/gt5_rewind.cpp#L505)
- [`gt5_hook_race_step(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_rewind.cpp#L512)
- [`gt5_rewind_part(const char* name, uint32_t size, void (*save)(void* to), void (*load)(const void* from))`](../../GT5/src/gt5_rewind.cpp#L518)
- [`gt5_rewind_part_moves(const char* name, void (*moves)(void* kept, uint32_t (*to)(uint32_t ea)))`](../../GT5/src/gt5_rewind.cpp#L524)
- [`gt5rw::heap_sizes()`](../../GT5/src/gt5_rewind.cpp#L530)
- [`gt5rw::parts_now()`](../../GT5/src/gt5_rewind.cpp#L531)
- [`gt5rw::part_back(const PartBytes& b, uint32_t (*to)(uint32_t ea))`](../../GT5/src/gt5_rewind.cpp#L541)
- [`gt5_rewind_jump(uint32_t R, int standing)`](../../GT5/src/gt5_rewind.cpp#L553)
- [`gt5_rewound_now(void)`](../../GT5/src/gt5_rewind.cpp#L564)
- [`gt5_rewind_going(void)`](../../GT5/src/gt5_rewind.cpp#L565)
- [`gt5_rewind_again(void)`](../../GT5/src/gt5_rewind.cpp#L566)
- [`gt5_rewind_here(void)`](../../GT5/src/gt5_rewind.cpp#L567)
- [`gt5_rewind_found(void)`](../../GT5/src/gt5_rewind.cpp#L568)
- [`gt5_rewind_button(int from, int held)`](../../GT5/src/gt5_rewind.cpp#L569)
- [`gt5_rewind_session(int started)`](../../GT5/src/gt5_rewind.cpp#L574)

## gt5_rewind.h

[GT5/src/gt5\_rewind.h](../../GT5/src/gt5_rewind.h), 33 lines, tried by [test\_rewind.cpp](../../GT5/linux/test_rewind.cpp)

A race that runs backwards while a button is held (GT5\_REWIND, gt5\_rewind.cpp), for the rest of the port.

## gt5_rewind_core.h

[GT5/src/gt5\_rewind\_core.h](../../GT5/src/gt5_rewind_core.h), 369 lines

A race's past, kept in a ring, and how it goes back into the game (GT5\_REWIND). Nothing of the game in it: gt5\_rewind.cpp has the addresses, GT5/linux/test\_rewind.cpp runs this alone.

Ring pieces of memory ("blocks") as they were. One whole copy of the newest state; for each older one only the words that were different: {group of 64 words, mask, the old words}. Back = the last difference goes into the copy. The oldest fall off when the time or the memory is used up. put writes the copy to the game: only words that differ, and not those that aren't the race's to put back: locks, words another thread writes, pointers to something that isn't in the blocks. Hand what to do at a step of the race: the button, the standstill after it, when nothing is allowed.

All words are as the game has them (big endian); one thread only.

- [`gt5rw::swap32(uint32_t v)`](../../GT5/src/gt5_rewind_core.h#L30)
- [`gt5rw::differ(const void* a, const void* b, uint32_t n)`](../../GT5/src/gt5_rewind_core.h#L33): Which of n (64 at most) words differ.
- [`gt5rw::lowest(uint64_t m)`](../../GT5/src/gt5_rewind_core.h#L45)
- [`gt5rw::count(uint64_t m)`](../../GT5/src/gt5_rewind_core.h#L46)
- [`gt5rw::Ring::space(const Space& sp)`](../../GT5/src/gt5_rewind_core.h#L61)
- [`gt5rw::Ring::start(size_t max_bytes, uint32_t max_n, const Space& sp)`](../../GT5/src/gt5_rewind_core.h#L64)
- [`gt5rw::Ring::~Ring()`](../../GT5/src/gt5_rewind_core.h#L78)
- [`gt5rw::Ring::clear()`](../../GT5/src/gt5_rewind_core.h#L79): the blocks too
- [`gt5rw::Ring::forget()`](../../GT5/src/gt5_rewind_core.h#L84): the past, not the blocks nor what is known of their words
- [`gt5rw::Ring::release()`](../../GT5/src/gt5_rewind_core.h#L89)
- [`gt5rw::Ring::add(uint32_t ea, uint32_t bytes, int part = -1)`](../../GT5/src/gt5_rewind_core.h#L92): Another block, now or later. What is older than its first take doesn't know it: it stays then as it was at that take.
- [`gt5rw::Ring::find(uint32_t ea)`](../../GT5/src/gt5_rewind_core.h#L107): the block with this address in it, or -1
- [`gt5rw::Ring::blocks()`](../../GT5/src/gt5_rewind_core.h#L114)
- [`gt5rw::Ring::blocks()`](../../GT5/src/gt5_rewind_core.h#L115)
- [`gt5rw::Ring::never(uint32_t ea, uint32_t bytes)`](../../GT5/src/gt5_rewind_core.h#L116): these words are never put back (a lock)
- [`gt5rw::Ring::never_put(int block, uint32_t word)`](../../GT5/src/gt5_rewind_core.h#L125)
- [`gt5rw::Ring::take(uint32_t tick, Live&& live)`](../../GT5/src/gt5_rewind_core.h#L128): Keep the present. live(block) -\> its bytes now (nullptr: it has ended).
- [`gt5rw::Ring::back()`](../../GT5/src/gt5_rewind_core.h#L157): One state back. false: that was the oldest.
- [`gt5rw::Ring::put(Live&& live, Write&& write)`](../../GT5/src/gt5_rewind_core.h#L174): The state the ring stands at, into the game. live as above; write(block, offset, bytes, n).
- [`gt5rw::Ring::idle_begin(Live&& live)`](../../GT5/src/gt5_rewind_core.h#L210): Between two steps nobody but other threads writes: what changes from idle\_begin to idle\_end is theirs and is never put back.
- [`gt5rw::Ring::idle_end(Live&& live, Found&& found)`](../../GT5/src/gt5_rewind_core.h#L219)
- [`gt5rw::Ring::have()`](../../GT5/src/gt5_rewind_core.h#L239)
- [`gt5rw::Ring::states()`](../../GT5/src/gt5_rewind_core.h#L240)
- [`gt5rw::Ring::steps_back()`](../../GT5/src/gt5_rewind_core.h#L241)
- [`gt5rw::Ring::tick()`](../../GT5/src/gt5_rewind_core.h#L242): of the state it stands at
- [`gt5rw::Ring::oldest()`](../../GT5/src/gt5_rewind_core.h#L243)
- [`gt5rw::Ring::bytes_used()`](../../GT5/src/gt5_rewind_core.h#L244)
- [`gt5rw::Ring::bytes_room()`](../../GT5/src/gt5_rewind_core.h#L245)
- [`gt5rw::Ring::bytes_state()`](../../GT5/src/gt5_rewind_core.h#L246)
- [`gt5rw::Ring::dropped()`](../../GT5/src/gt5_rewind_core.h#L247)
- [`gt5rw::Ring::kept(const Block& b)`](../../GT5/src/gt5_rewind_core.h#L248)
- [`gt5rw::Ring::each_group(const Block& b, F&& f)`](../../GT5/src/gt5_rewind_core.h#L253)
- [`gt5rw::Ring::pointer(uint32_t v)`](../../GT5/src/gt5_rewind_core.h#L258)
- [`gt5rw::Ring::program(uint32_t v)`](../../GT5/src/gt5_rewind_core.h#L259)
- [`gt5rw::Ring::note_data(uint32_t g, const uint8_t* p, uint64_t m)`](../../GT5/src/gt5_rewind_core.h#L260): a word that once held something else is no pointer
- [`gt5rw::Ring::outside(uint32_t was, uint32_t is)`](../../GT5/src/gt5_rewind_core.h#L271): Today's pointer stays: one of the two leads into the heap and what was there then isn't one of the blocks.
- [`gt5rw::Ring::list_end(const uint32_t* kept, uint32_t word, uint32_t was)`](../../GT5/src/gt5_rewind_core.h#L279): {begin, end, room's end} of a list that was full: the last two lead just behind its piece, to whatever lies there.
- [`gt5rw::Ring::push(uint32_t tick)`](../../GT5/src/gt5_rewind_core.h#L287)
- [`gt5rw::Ring::drop()`](../../GT5/src/gt5_rewind_core.h#L301)
- [`gt5rw::Hand::step(bool allowed, bool hands, bool button, bool have, uint32_t steps_back)`](../../GT5/src/gt5_rewind_core.h#L328): allowed: the race may be wound back at all. hands: the player has the car; after a pause that is known again only a moment later, so the past is kept that long, and only then is it a pit stop or the finish.
- [`gt5rw::why_not(const Facts& f)`](../../GT5/src/gt5_rewind_core.h#L356): nullptr: yes, or why not.

## gt5_rewind_game.h

[GT5/src/gt5\_rewind\_game.h](../../GT5/src/gt5_rewind_game.h), 182 lines

Where a race lies in the game's memory, for the two that keep it: gt5\_rewind.cpp (the last seconds) and gt5\_racesave.cpp (a file). The walk along pointers is gt5\_rewind\_heap.h's; here are the addresses and the names it goes by.

Settings: `GT5_LAN`

- [`gt5rw::Mem::ok(uint32_t ea, uint32_t n)`](../../GT5/src/gt5_rewind_game.h#L55)
- [`gt5rw::Mem::rd32(uint32_t ea)`](../../GT5/src/gt5_rewind_game.h#L56)
- [`gt5rw::Mem::rd16(uint32_t ea)`](../../GT5/src/gt5_rewind_game.h#L57)
- [`gt5rw::Mem::rd8(uint32_t ea)`](../../GT5/src/gt5_rewind_game.h#L58)
- [`gt5rw::rd32(uint32_t ea)`](../../GT5/src/gt5_rewind_game.h#L61)
- [`gt5rw::here()`](../../GT5/src/gt5_rewind_game.h#L64): The release this is, if a race can be read in it.
- [`gt5rw::words_of(const std::string& t)`](../../GT5/src/gt5_rewind_game.h#L76)
- [`gt5rw::follow_path(const std::string& path, uint32_t R, uint32_t cars, uint32_t drivers)`](../../GT5/src/gt5_rewind_game.h#L89): "R+A28+4" -\> what the pointer there leads to.
- [`gt5rw::walk_race(const char* by, Heap<Mem>* heap, uint32_t R, Walk<Mem>* w, ...)`](../../GT5/src/gt5_rewind_game.h#L105): From the race's three roots along pointers. false: something isn't where it should be, and the log says what (by: "\[rewind\]"). heap.sizes and heap.manager are set. Paths taken in besides (add) come last
- [`gt5rw::lan()`](../../GT5/src/gt5_rewind_game.h#L146)
- [`gt5rw::facts_of(uint32_t R)`](../../GT5/src/gt5_rewind_game.h#L153): What decides whether this race may be wound back or saved.

## gt5_rewind_heap.h

[GT5/src/gt5\_rewind\_heap.h](../../GT5/src/gt5_rewind_heap.h), 210 lines

The game's main heap, read from outside, and the walk along pointers that finds a race's blocks (GT5\_REWIND). Nothing of the game in it; Mem gives the words: rd32(ea), rd16(ea), rd8(ea), ok(ea, bytes). GT5/linux/test\_rewind.cpp runs it on a made-up heap.

The heap (the same in every release; gt5\_memwatch.cpp reads the same tables): pages of 8 KB. A table of runs {first page, last page, what}: what 0 = one big piece, otherwise a page cut into equal ones: {+8 the page, +12 its class (u16), +16 where the bits are, one for each FREE piece, +20 how many pieces}. The sizes by class are a table of 88 u16 in the program.

- [`gt5rw::Heap::find_sizes(const Mem& m, uint32_t lo, uint32_t hi)`](../../GT5/src/gt5_rewind_heap.h#L27): The table of sizes in \[lo, hi): 4, 8, 12, .. C4, then growing to 1FF8 or so. 0: not there, or twice.
- [`gt5rw::Heap::base()`](../../GT5/src/gt5_rewind_heap.h#L45)
- [`gt5rw::Heap::piece(uint32_t ea)`](../../GT5/src/gt5_rewind_heap.h#L48): The piece this address lies in. bytes 0: none.
- [`gt5rw::Walk::class_of(uint32_t ea)`](../../GT5/src/gt5_rewind_heap.h#L106): The class of an object at ea, "" = none.
- [`gt5rw::Walk::rule(const std::string& name)`](../../GT5/src/gt5_rewind_heap.h#L124)
- [`gt5rw::Walk::begin_of(const Piece& p, uint32_t ea)`](../../GT5/src/gt5_rewind_heap.h#L133): Where in its piece an object begins. The heap gives out addresses that are a multiple of 16 or 8 if the size asked for is one, and a piece that isn't has the object up to 12 bytes in: another place each time.
- [`gt5rw::Walk::path(int i)`](../../GT5/src/gt5_rewind_heap.h#L143): "R+23C+424": a place in an object counts from where the object begins ("-4": before it).
- [`gt5rw::Walk::at(uint32_t piece_ea)`](../../GT5/src/gt5_rewind_heap.h#L153)
- [`gt5rw::Walk::enter(uint32_t ea, int follow, int from, uint32_t off, const char* root)`](../../GT5/src/gt5_rewind_heap.h#L156): One address: what it leads to goes on the list. follow: how far on from a nameless one.
- [`gt5rw::Walk::run()`](../../GT5/src/gt5_rewind_heap.h#L197): after the roots

## gt5_rigscene.h

[GT5/src/gt5\_rigscene.h](../../GT5/src/gt5_rigscene.h), 140 lines, tried by [test\_rigscene.cpp](../../GT5/linux/test_rigscene.cpp)

Scenes that come out the same twice, for the test robot (scripts/rig/night.py). Tests only (GT5\_RIG=1): nothing here for players. Without the game, so linux/test\_rigscene.cpp can drive it; gt5\_rigstate.cpp joins it to the game.

- [`rigscene::parse(const char* s)`](../../GT5/src/gt5_rigscene.h#L32): One line, without its line end. A line that doesn't start with @ is none of ours (NONE).
- [`rigscene::Hold::ask(const Cmd& c)`](../../GT5/src/gt5_rigscene.h#L77)
- [`rigscene::Hold::pass(bool race, uint32_t clock_ms)`](../../GT5/src/gt5_rigscene.h#L85): The race's clock now (ms; before its start 0), or no race with a clock. True: leave this tick out.
- [`rigscene::Hold::holding()`](../../GT5/src/gt5_rigscene.h#L99)
- [`rigscene::Hold::at_ms()`](../../GT5/src/gt5_rigscene.h#L100)
- [`rigscene::Hold::set(bool h, uint32_t ms)`](../../GT5/src/gt5_rigscene.h#L102)
- [`rigscene::Seeds::set(uint32_t base)`](../../GT5/src/gt5_rigscene.h#L112)
- [`rigscene::Seeds::base()`](../../GT5/src/gt5_rigscene.h#L120)
- [`rigscene::Seeds::next(uint32_t site)`](../../GT5/src/gt5_rigscene.h#L121)
- [`rigscene::Seeds::mix(uint32_t h)`](../../GT5/src/gt5_rigscene.h#L132)

## gt5_rigstate.cpp

[GT5/src/gt5\_rigstate.cpp](../../GT5/src/gt5_rigstate.cpp), 1663 lines

The test rig's state feed (GT5\_RIG=1, Windows; tests only, nothing for players).

What the game is doing, from its own memory, for GT5\\scripts\\rig\\rig.py, which drives a test run through the menus into a race without looking at pictures. Off unless GT5\_RIG=1: then nothing here runs, nothing is wrapped, and the three places that call in (gt5\_ticks.cpp's Organizer update, gt5\_modfiles.cpp's path hook, gt5\_telemetry.cpp's list of who wants the car data) each pay one load of a flag.

In the log: `[rig]`, `[rig-probe]`

- [`place_drive(double, double pose[7])`](../../GT5/src/gt5_rigstate.cpp#L120): The free camera asks once a frame, under its own lock.
- [`scene_line(const char* line)`](../../GT5/src/gt5_rigstate.cpp#L128)
- [`rig_set_poll()`](../../GT5/src/gt5_rigstate.cpp#L165): GT5\_RIG\_SET=\<file\>: settings changed while the game runs, "KEY=VALUE" a line, each new line once. Not stored anywhere: for two pictures of the same paused frame with one setting different (rig.py's step set:KEY=VALUE).
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_rigstate.cpp#L328)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_rigstate.cpp#L334)
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_rigstate.cpp#L339)
- [`committed(uint32_t ea)`](../../GT5/src/gt5_rigstate.cpp#L348)
- [`readable(uint32_t ea, uint32_t n)`](../../GT5/src/gt5_rigstate.cpp#L365): n bytes at ea can be read without committing anything (n \<= 4096).
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_rigstate.cpp#L372): A pointer worth following: aligned, and 0x140 bytes there readable (the most the search reads of one object).
- [`has_vptr(uint32_t obj)`](../../GT5/src/gt5_rigstate.cpp#L373)
- [`s16(uint32_t x)`](../../GT5/src/gt5_rigstate.cpp#L375)
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_rigstate.cpp#L384)
- [`class_of(uint32_t vptr)`](../../GT5/src/gt5_rigstate.cpp#L394): The class name of an object's vptr (Itanium: vptr-4 = typeinfo, typeinfo+4 = the mangled name), "" if none.
- [`strings_of(const char* name)`](../../GT5/src/gt5_rigstate.cpp#L415): Every "\\0name\\0" in the image: the start of the name.
- [`find_tocs()`](../../GT5/src/gt5_rigstate.cpp#L430): Table-of-contents bases: the second word of function descriptors {code, toc}, kept when 20 or more share it.
- [`writes(uint32_t x)`](../../GT5/src/gt5_rigstate.cpp#L442): The GPR an instruction writes (common integer forms), -1 if none.
- [`volatile_reg(int r)`](../../GT5/src/gt5_rigstate.cpp#L466)
- [`value_of(int reg, uint32_t at, uint32_t toc, int depth = 0)`](../../GT5/src/gt5_rigstate.cpp#L470): The constant `reg` holds just before the instruction at `at`, followed back through lis / addi / ori / mr and a load from the TOC `toc`; 0 when it can't be told.
- [`bl_target(uint32_t ea, uint32_t x)`](../../GT5/src/gt5_rigstate.cpp#L508)
- [`find_registration(const char* name)`](../../GT5/src/gt5_rigstate.cpp#L522): The descriptor registered under `name` with r4 = the name, r5 = the descriptor, then a call (the define function). Only registrations whose call goes to `define` when that is given.
- [`focus_field(uint32_t getter)`](../../GT5/src/gt5_rigstate.cpp#L572): The field getFocusWidget reads: a function the getter's glue calls that does "mr r31,r3" and then "lwz r3,D(r31)" (1.00: 0x00606910 reads +0x218).
- [`find_vptr(const char* name)`](../../GT5/src/gt5_rigstate.cpp#L589): A class's primary vtable as objects point at it (the first function slot), by its RTTI name; 0 if none or two.
- [`name_char(unsigned char c)`](../../GT5/src/gt5_rigstate.cpp#L625)
- [`name_at(uint32_t ea, char* out, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L628): A name of 1..47 characters with a NUL after it, at ea.
- [`sym_text_at(uint32_t sym, uint32_t chars, char* out, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L642): A symbol's characters at +chars: inline, or, for a long name, where the word there points (the old probe's strings: names under 16 characters inline, "getFocusedWidget" / "free\_cursor\_mode" one pointer away).
- [`sym_text(uint32_t sym, char* out, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L649)
- [`own_name(uint32_t obj, char* out, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L650)
- [`class_name(uint32_t obj, char* out, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L654)
- [`is_window(uint32_t ea)`](../../GT5/src/gt5_rigstate.cpp#L660)
- [`layout_of(const char* nm, bool exact_case_differs)`](../../GT5/src/gt5_rigstate.cpp#L664): Under s\_mx (all below are). The page layout loaded lately that a name is, case aside ("boot/bootroot" for "BootRoot"); exact = the name's letters must differ in case from the file's (a script name, not a file name).
- [`layouts_text()`](../../GT5/src/gt5_rigstate.cpp#L673)
- [`name_candidates(uint32_t win)`](../../GT5/src/gt5_rigstate.cpp#L681): For the log: the window's first words that lead to a name, as "+0x18 -\> "BootRoot" (+8)" (at most 12).
- [`find_name_place(uint32_t win, uint32_t* off, uint32_t* chars, char* nm, size_t cap, const char** layout)`](../../GT5/src/gt5_rigstate.cpp#L703): The window's own name among its first words: a symbol that reads as a page layout loaded lately. A name whose letters differ in case from the file's ("BootRoot") is taken before one that is the file's name itself.
- [`find_class_place(uint32_t win, char* cls, size_t cap)`](../../GT5/src/gt5_rigstate.cpp#L721): The window's class, named "MRootWindow", one word and then one more away (for the log line; names don't need it).
- [`names_settled()`](../../GT5/src/gt5_rigstate.cpp#L738)
- [`names_try(uint32_t win)`](../../GT5/src/gt5_rigstate.cpp#L749): One window tried: true if names are settled now. As on Europe 1.00, the window's own name and its class's name reading the usual way settle it at once (that can come before the page's layout is loaded)
- [`names_failed(uint32_t win, const char* when)`](../../GT5/src/gt5_rigstate.cpp#L790): A try that didn't settle names: the first ones are said with what the window has (its words that lead to names show where the name is if the search missed it); tried again at the next page call or page layout.
- [`check_names(uint32_t win, const char* when)`](../../GT5/src/gt5_rigstate.cpp#L808)
- [`window_name(uint32_t win, char* out, size_t cap, const char* when)`](../../GT5/src/gt5_rigstate.cpp#L815)
- [`hops_text(const Hops& h)`](../../GT5/src/gt5_rigstate.cpp#L831)
- [`follow(uint32_t a0, const Hops& h)`](../../GT5/src/gt5_rigstate.cpp#L842)
- [`window_of(uint32_t a0)`](../../GT5/src/gt5_rigstate.cpp#L852)
- [`words_text(uint32_t ea, uint32_t n)`](../../GT5/src/gt5_rigstate.cpp#L902)
- [`bytes_text(uint32_t ea, uint32_t n)`](../../GT5/src/gt5_rigstate.cpp#L914)
- [`ident_text(uint32_t obj)`](../../GT5/src/gt5_rigstate.cpp#L930): An object as the probe shows it: its C++ class, its own name and its script class's name (the +0x18 / +0x0C rule).
- [`probe_object(const char* what, uint32_t obj)`](../../GT5/src/gt5_rigstate.cpp#L941)
- [`probe_holder(uint32_t a0)`](../../GT5/src/gt5_rigstate.cpp#L956): Where an array argument leads: its words, then for each word that points at readable memory, that memory's words and the objects found there.
- [`context_key(uint32_t self)`](../../GT5/src/gt5_rigstate.cpp#L998)
- [`context_for(uint32_t key)`](../../GT5/src/gt5_rigstate.cpp#L1007)
- [`name_page(Page& pg)`](../../GT5/src/gt5_rigstate.cpp#L1020)
- [`stack_text(const Ctx& c)`](../../GT5/src/gt5_rigstate.cpp#L1027)
- [`rename_pages()`](../../GT5/src/gt5_rigstate.cpp#L1038): Names have just settled: the pages named "?\<address\>" so far are named now.
- [`resolve(Page& pg, int ci, const char* when)`](../../GT5/src/gt5_rigstate.cpp#L1057): A page whose window wasn't found at its call, looked for again: after the call returns, then by the writer for 5 s (a page may be made after its call). True if it was found now.
- [`probe_missing(Page& pg, const char* when)`](../../GT5/src/gt5_rigstate.cpp#L1080)
- [`page_call(int kind, ppu_context* ctx)`](../../GT5/src/gt5_rigstate.cpp#L1092): Before the game's function runs; returns argv\[0\] (0 none).
- [`page_after(uint32_t a0)`](../../GT5/src/gt5_rigstate.cpp#L1170): After the game's function: a start / push / insert whose window wasn't found yet is looked for again.
- [`page_wrap(ppu_context* ctx)`](../../GT5/src/gt5_rigstate.cpp#L1178)
- [`find_pages()`](../../GT5/src/gt5_rigstate.cpp#L1189)
- [`copy_text(char* dst, size_t cap, const char* src)`](../../GT5/src/gt5_rigstate.cpp#L1261)
- [`writer()`](../../GT5/src/gt5_rigstate.cpp#L1269)
- [`on()`](../../GT5/src/gt5_rigstate.cpp#L1524)
- [`gt5_rig_wanted(void)`](../../GT5/src/gt5_rigstate.cpp#L1537)
- [`gt5_rig_loaded(void)`](../../GT5/src/gt5_rigstate.cpp#L1541): gt5\_ticks.cpp's gt5\_ticks\_apply (image loaded, no guest code run yet) calls this first: the page functions are wrapped now, before the game registers them, and the feed starts. Off: returns at once.
- [`gt5_rig_pass(int held)`](../../GT5/src/gt5_rigstate.cpp#L1566): gt5\_ticks.cpp: each pass of the Organizer's per-vblank update (held = a tick entry holds it).
- [`gt5_rig_stands(int held)`](../../GT5/src/gt5_rigstate.cpp#L1575): gt5\_ticks.cpp, before each tick (held = a menu or a transition holds the Organizer): 1 = leave it out, the race stands (gt5\_rigscene.h). The clock is counted here
- [`gt5_rig_seed(uint32_t site, uint32_t* seed)`](../../GT5/src/gt5_rigstate.cpp#L1599): The game starts a random number from its clock (gt5\_ticks.cpp's gt5\_pre\_random\_seed; site = where in its code): ours instead?
- [`gt5_rig_path_watch(void)`](../../GT5/src/gt5_rigstate.cpp#L1607): gt5\_modfiles.cpp's path hook asks this first (one load when the rig is off).
- [`gt5_rig_path_seen(const char* path)`](../../GT5/src/gt5_rigstate.cpp#L1611): Every path the game looks up: "projects/\<set\>/\<project\>/..." names the project being loaded, and ".../\<project\>/gpb/\<name\>.gpb" a page layout (loaded as a page is made: gttop/gttoproot is the top menu's).

## gt5_ringwait.cpp

[GT5/src/gt5\_ringwait.cpp](../../GT5/src/gt5_ringwait.cpp), 172 lines, tried by [test\_ringwait.cpp](../../GT5/linux/test_ringwait.cpp)

The car program's wait for room in its output ring, without a busy core.

The game's per-batch geometry program (SPU image w018CAD00) writes what it makes into a ring, one ring for each SPU. The drawing thread writes a word in memory (the ring's label) as it gets through it. When the drawing thread is behind, the ring is full: the program then reads its timer 2,400 times, reads the label again, and so on until there is room. On a PS3 those reads take some 10 us; here one is a question to Windows, so a round takes 60 us or more. On an i5-9400F that was a fifth of all the SPU work (JohnnyGusta's log, test build 46), and the program noticed the room up to a round late while the drawing thread was already waiting for its next piece.

In the log: `[ring-wait]`

- [`room(uint32_t get, uint32_t put, uint32_t need, uint32_t wrapped)`](../../GT5/src/gt5_ringwait.cpp#L65): The program's own condition (0x4590 to 0x4614). `need` is where its piece ends, `wrapped` 0 or, when the piece no longer fits before the end of the ring, where it ends at the ring's start.
- [`plenty(uint32_t get, uint32_t put, uint32_t need, uint32_t wrapped, uint32_t spare)`](../../GT5/src/gt5_ringwait.cpp#L71): Worth a wake: room, and `spare` bytes more, or nothing left in the ring.
- [`released(uint32_t ea, uint32_t value)`](../../GT5/src/gt5_ringwait.cpp#L77)
- [`wanted(uint32_t ea, uint32_t value)`](../../GT5/src/gt5_ringwait.cpp#L89)
- [`report(Clock::time_point t0, Clock::time_point t1)`](../../GT5/src/gt5_ringwait.cpp#L105)
- [`on()`](../../GT5/src/gt5_ringwait.cpp#L117): asked at the first wait: the settings file may come after this file's start
- [`wait_for_room(spu_context* ctx, uint32_t label, uint32_t put, uint32_t size, uint32_t base, uint32_t end)`](../../GT5/src/gt5_ringwait.cpp#L128): put: where the program's next piece goes; size: its bytes; base, end: the ring. All as the program reads them.

## gt5_rival.cpp

[GT5/src/gt5\_rival.cpp](../../GT5/src/gt5_rival.cpp), 725 lines, tried by [test\_rival.cpp](../../GT5/linux/test_rival.cpp)

The opponents get drivers of our own (GT5\_RIVAL: relaxed, normal, strong; off as delivered). Off: nothing is touched.

The game's race step asks for each car, sixty times a second, who drives it and what that driver does: throttle, brake, steering. Both questions go through GTPilot::InputInterface (its functions 2 and 4), and for a car of the computer's the answer comes from its AIDriver (function 2). Here the game's driver goes on working as always, and its answer is put aside for ours (gt5\_rival\_driver.h). The car, its tyres and its engine, gears, pit stops, the start and what comes after the finish stay the game's.

Settings: `GT5_LAN`, `GT5_RIVAL`

In the log: `[rival]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_rival.cpp#L74)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_rival.cpp#L75)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_rival.cpp#L76)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_rival.cpp#L77)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_rival.cpp#L78)
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_rival.cpp#L79)
- [`finite_in(float v, float lo, float hi)`](../../GT5/src/gt5_rival.cpp#L80): false for a NaN
- [`now_s()`](../../GT5/src/gt5_rival.cpp#L81)
- [`mapped(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_rival.cpp#L84): That memory is there: what the game's pointers name is, but these are read before anybody knows that they are right.
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_rival.cpp#L118)
- [`Key::operator==(const Key& o)`](../../GT5/src/gt5_rival.cpp#L130)
- [`work_out(std::shared_ptr<Road> r)`](../../GT5/src/gt5_rival.cpp#L145)
- [`say_once(const char* what)`](../../GT5/src/gt5_rival.cpp#L221)
- [`driver_of(int i)`](../../GT5/src/gt5_rival.cpp#L228): the game's driver of car i
- [`record_of(uint32_t driver)`](../../GT5/src/gt5_rival.cpp#L238): The driver's record hangs on the driver at +0x24 (1.00) or +0x2C (2.xx): +8 its kind in the top four bits (1 = the computer's), +0xC the name, +0x5F brakes, +0x60 corners in percent, +0x66 the skill in all, one more.
- [`report()`](../../GT5/src/gt5_rival.cpp#L250)
- [`forget(bool all)`](../../GT5/src/gt5_rival.cpp#L260)
- [`look_for_road()`](../../GT5/src/gt5_rival.cpp#L271): The game's blocks of the road and of the lines are copied; the rest happens beside the game.
- [`begin()`](../../GT5/src/gt5_rival.cpp#L325)
- [`count_ways()`](../../GT5/src/gt5_rival.cpp#L360): Laps from the road itself: the game counts them at the finish line, which isn't where the road's metres begin.
- [`gather()`](../../GT5/src/gt5_rival.cpp#L382): What every car does now, out of its physics block: +0x10 the place (x, y, height), +0x1C its three axes, +0x7CC the speed.
- [`trace_line()`](../../GT5/src/gt5_rival.cpp#L458)
- [`race_for_us()`](../../GT5/src/gt5_rival.cpp#L472)
- [`same_race()`](../../GT5/src/gt5_rival.cpp#L482): After a gap in the steps: is it still the race it was? A pause is none of our drivers' business.
- [`tick(uint32_t self)`](../../GT5/src/gt5_rival.cpp#L492): Before the first car of a step is asked for.
- [`keep(void* to)`](../../GT5/src/gt5_rival.cpp#L584)
- [`put_back(const void* from)`](../../GT5/src/gt5_rival.cpp#L597)
- [`who_hook(ppu_context* ctx)`](../../GT5/src/gt5_rival.cpp#L610): r3 InputInterface, r4 car: 0 a controller, 1 the computer, 2 something else
- [`ai_hook(ppu_context* ctx)`](../../GT5/src/gt5_rival.cpp#L633): r3 AIDriver, r4 the answer
- [`watch_wheel(const Seat& q, float steer)`](../../GT5/src/gt5_rival.cpp#L641): How the game's own steering of a car goes with how that car turns: the sum of both, for all cars it drives itself.
- [`in_hook(ppu_context* ctx)`](../../GT5/src/gt5_rival.cpp#L655): r3 InputInterface, r4 car, r5 the answer
- [`wrap()`](../../GT5/src/gt5_rival.cpp#L682)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_rival.cpp#L689)
- [`loaded()`](../../GT5/src/gt5_rival.cpp#L698)
- [`gt5_rival_start(void)`](../../GT5/src/gt5_rival.cpp#L723): gt5\_telemetry.cpp, once it knows what it can read
- [`gt5_rival_found(void)`](../../GT5/src/gt5_rival.cpp#L724)

## gt5_rival_driver.h

[GT5/src/gt5\_rival\_driver.h](../../GT5/src/gt5_rival_driver.h), 981 lines

Drivers of our own for the game's opponents (gt5\_rival.cpp). They get what every car does now and give each of theirs a pedal and a wheel; how the cars then move is the game's business (or the test's). No game in here.

- [`rival::knob(int i, float d)`](../../GT5/src/gt5_rival_driver.h#L22)
- [`rival::Rng::next()`](../../GT5/src/gt5_rival_driver.h#L70)
- [`rival::Rng::unit()`](../../GT5/src/gt5_rival_driver.h#L71)
- [`rival::plan_at(int i)`](../../GT5/src/gt5_rival_driver.h#L75): up to 320 m
- [`rival::Field::begin(const Track* track, int n, const Person* who, const float* grip0, uint32_t seed)`](../../GT5/src/gt5_rival_driver.h#L165)
- [`rival::Field::save(Kept* k)`](../../GT5/src/gt5_rival_driver.h#L187)
- [`rival::Field::load(const Kept& k, const Track* track)`](../../GT5/src/gt5_rival_driver.h#L193)
- [`rival::Field::look(int i, const CarNow& c, float dt)`](../../GT5/src/gt5_rival_driver.h#L200)
- [`rival::Field::stands(const Driver& o)`](../../GT5/src/gt5_rival_driver.h#L232): A car that stands is nobody to follow and to pass: it is something in the road, seen from far away. The way by: the gap that costs the least, between everything that stands there. false
- [`rival::Field::half_across(const CarNow& c, const Driver& o)`](../../GT5/src/gt5_rival_driver.h#L233): how far it reaches to the side
- [`rival::Field::look_for_gap(int i, const CarNow* c, float want)`](../../GT5/src/gt5_rival_driver.h#L234)
- [`rival::Field::mix3(const float* g, float v)`](../../GT5/src/gt5_rival_driver.h#L272)
- [`rival::Field::mix2(const float* g, float v)`](../../GT5/src/gt5_rival_driver.h#L273)
- [`rival::Field::learn(int i, const CarNow& c, float dt)`](../../GT5/src/gt5_rival_driver.h#L276)
- [`rival::Field::nerve(const Driver& a)`](../../GT5/src/gt5_rival_driver.h#L313): how much of its grip it uses
- [`rival::Field::edge_lo(float s, float half)`](../../GT5/src/gt5_rival_driver.h#L320)
- [`rival::Field::edge_hi(float s, float half)`](../../GT5/src/gt5_rival_driver.h#L321)
- [`rival::Field::bend(float s, float* in, int* id)`](../../GT5/src/gt5_rival_driver.h#L322): the bend this place lies in or comes to
- [`rival::Field::room_between(const CarNow& me, const CarNow& o, const Driver& a, int j)`](../../GT5/src/gt5_rival_driver.h#L334)
- [`rival::Field::whose(int i, int j, float* in, int* dir)`](../../GT5/src/gt5_rival_driver.h#L343): Two side by side come to a bend: it belongs to the one on the inside if its front is past the other's rear wheels, else to the other. Near the bend it stays as it is. Returns the owner; \*in and \*dir: the bend.
- [`rival::Field::line_between(int i, int j, int side, const CarNow* c, bool always, Keep* k)`](../../GT5/src/gt5_rival_driver.h#L360)
- [`rival::Field::line_at(const Keep& k, float s, float half_i, float half_j)`](../../GT5/src/gt5_rival_driver.h#L381)
- [`rival::Field::set_mode(Driver& a, Mode m, int target, int side)`](../../GT5/src/gt5_rival_driver.h#L392)
- [`rival::Field::room_beside(const Driver& o, float o_half, int side, float dist)`](../../GT5/src/gt5_rival_driver.h#L399): The least room beside car j on that side over the next dist metres, for a car half as wide as half.
- [`rival::Field::gap_then(const Driver& a, const Driver& o, float x, float gap, float straight, float slow, ...)`](../../GT5/src/gt5_rival_driver.h#L413): Metres from this car's middle to the other's where the next bend begins, if it goes for it now. Cars behind each other stay the same time apart, not the same metres: a gap at full speed is a third of it in a hairpin. x
- [`rival::Field::later_by(const Driver& a, bool inside, float brake_from)`](../../GT5/src/gt5_rival_driver.h#L420)
- [`rival::Field::decide(int i, const CarNow* c, float dt)`](../../GT5/src/gt5_rival_driver.h#L422)
- [`rival::Field::plan(int i, const CarNow* c)`](../../GT5/src/gt5_rival_driver.h#L695)
- [`rival::Field::best_way(const Driver& a, float from, float slope, float reach, const float* lo, const float* hi, ...)`](../../GT5/src/gt5_rival_driver.h#L790): The gentlest way inside lo..hi that begins as the last one goes on (from, slope) and tends to aim within about reach metres: the least sum of its bends squared, a small set of equations with two neighbours on each side.
- [`rival::Field::mean_bend(float s, float h)`](../../GT5/src/gt5_rival_driver.h#L841)
- [`rival::Field::most_bend(float s, float h)`](../../GT5/src/gt5_rival_driver.h#L848): the tightest bend from there to the plan's next place
- [`rival::Field::node_slope(const Driver& a, int q)`](../../GT5/src/gt5_rival_driver.h#L854)
- [`rival::Field::way_at(const Driver& a, float x, float* dn)`](../../GT5/src/gt5_rival_driver.h#L861): where the plan is beside the line x metres on, and how it leans there
- [`rival::Field::plan_place(float x)`](../../GT5/src/gt5_rival_driver.h#L869)
- [`rival::Field::planned(const Driver& a, const float* p, float x)`](../../GT5/src/gt5_rival_driver.h#L870)
- [`rival::Field::drive(int i, const CarNow& me, float dt)`](../../GT5/src/gt5_rival_driver.h#L878)
- [`rival::Field::step(float dt, const CarNow* c, CarOut* out)`](../../GT5/src/gt5_rival_driver.h#L947)

## gt5_rival_people.h

[GT5/src/gt5\_rival\_people.h](../../GT5/src/gt5_rival_people.h), 72 lines

Who the opponents are (gt5\_rival.cpp): how each of them drives. The twelve of the rivals' ladder (scripts/ career\_rivals.py) have a character of their own; everybody else gets one from the name, the same in every race. No game in here.

- [`rival::hash_of(const char* s, uint32_t h = 2166136261u)`](../../GT5/src/gt5_rival_people.h#L11)
- [`rival::ladder_person(int step)`](../../GT5/src/gt5_rival_people.h#L18): pace brave attack defend steady smooth patience temper early
- [`rival::person_of(uint32_t h)`](../../GT5/src/gt5_rival_people.h#L37)
- [`rival::skill_of(int overall, int brakes, int corners)`](../../GT5/src/gt5_rival_people.h#L50): What the race's own numbers for a driver ask (percent, 0 = 100), and what the player chose.
- [`rival::tune_of(int level)`](../../GT5/src/gt5_rival_people.h#L55)
- [`rival::bend_to(Person* p, int level)`](../../GT5/src/gt5_rival_people.h#L56)
- [`rival::loose_ground(uint32_t course)`](../../GT5/src/gt5_rival_people.h#L63): The tracks of gravel and snow, by the number of their course code: these drivers know tarmac only.

## gt5_rules.cpp

[GT5/src/gt5\_rules.cpp](../../GT5/src/gt5_rules.cpp), 429 lines, tried by [test\_rules.cpp](../../GT5/linux/test_rules.cpp)

Race rules from mods: mods/\<name\>/rules.txt says what happens in a race and when (gt5\_rules.h has the language, docs/RACE-RULES.md is for whoever writes one). A mod with such a file is switched as every other (GT5\_MOD\_\<NAME\>, else its "default").

They run in races, time trials and drift trials the player drives alone at this PC: not in LAN play, parties, replays, career races and licence tests of the port. What changes the car (power, weight) works in races only, and a lap with it counts as one with a changed car. That and what turns the picture goes through gt5\_chat.cpp, which has the hooks for it.

mods/\<name\>/rules.txt read again as soon as it is saved, in the middle of a race too: the rules then begin anew mods/\<name\>/texts.txt its words in other languages, a line each: English \| Chinese \| Spanish \| Portuguese \| French \| Italian \| German \| Russian rules/\<name\>.txt what a "keep" has kept

Settings: `GT5_LAN`, `GT5_LAUNCHER_LANG`, `GT5_MENU_LANG`, `PS3_LANG`

In the log: `[rules]`

- [`now_s()`](../../GT5/src/gt5_rules.cpp#L76)
- [`time_of(const fs::path& p)`](../../GT5/src/gt5_rules.cpp#L78)
- [`language()`](../../GT5/src/gt5_rules.cpp#L85): its place in a line of texts.txt
- [`trimmed(const std::string& s)`](../../GT5/src/gt5_rules.cpp#L95)
- [`texts_of(const fs::path& p, int lang)`](../../GT5/src/gt5_rules.cpp#L101)
- [`kept_path(const Mod& m)`](../../GT5/src/gt5_rules.cpp#L127)
- [`kept_read(Mod& m)`](../../GT5/src/gt5_rules.cpp#L129)
- [`kept_take(Mod& m)`](../../GT5/src/gt5_rules.cpp#L146): The numbers a race begins with: from the file, else what the mod says.
- [`kept_write()`](../../GT5/src/gt5_rules.cpp#L157): What this race has changed of it, into the file, by a thread of its own. (Not from a race that was wound back: it sets no records.)
- [`read(const Mod& m)`](../../GT5/src/gt5_rules.cpp#L196)
- [`wants()`](../../GT5/src/gt5_rules.cpp#L207)
- [`cut(std::string* s, size_t most)`](../../GT5/src/gt5_rules.cpp#L216): Letters of two or more bytes stay whole.
- [`off(const Gt5ChatRace* r)`](../../GT5/src/gt5_rules.cpp#L223)
- [`part_save(void* to)`](../../GT5/src/gt5_rules.cpp#L229)
- [`part_load(const void* from)`](../../GT5/src/gt5_rules.cpp#L230)
- [`gt5_rules_start(void)`](../../GT5/src/gt5_rules.cpp#L241)
- [`gt5_rules_wanted(void)`](../../GT5/src/gt5_rules.cpp#L271)
- [`gt5_rules_reads_cars(void)`](../../GT5/src/gt5_rules.cpp#L272)
- [`gt5_rules_reads_tyres(void)`](../../GT5/src/gt5_rules.cpp#L273)
- [`gt5_rules_update(const Gt5CarState* st, const Gt5ChatRace* r, const Gt5RulesLook* l)`](../../GT5/src/gt5_rules.cpp#L275)
- [`gt5_rules_frame(void)`](../../GT5/src/gt5_rules.cpp#L369)
- [`gt5_rules_read(Gt5RulesShow* out)`](../../GT5/src/gt5_rules.cpp#L406)

## gt5_rules.h

[GT5/src/gt5\_rules.h](../../GT5/src/gt5_rules.h), 642 lines, tried by [test\_rules.cpp](../../GT5/linux/test_rules.cpp)

Rules of its own that a mod brings along (mods/\<name\>/rules.txt): what happens in a race, and when. The language and what runs it, with nothing of the game in here (linux/test\_rules.cpp tries it); gt5\_rules.cpp puts it to use. For whoever writes one: docs/RACE-RULES.md.

let armed = 0 \# a number of the mod's own, new in every race; keep instead of let: kept from race to race show "Below 100" low if armed \# a line over the race start \# the race begins say "Stay above 100 km/h" when speed \> 100 \# each time it becomes true armed = 1 when armed and speed \< 100 for 2 \# .. and stays true for two seconds power 20 for 6 every 10 \# seconds always \# at each step; dt = the seconds since the last one if lap \> 2 score = score + dt else score = 0

- [`rules::sound_number(double x)`](../../GT5/src/gt5_rules.h#L53)
- [`rules::Program::good()`](../../GT5/src/gt5_rules.h#L88)
- [`rules::Parser::Parser(std::string_view text, const std::function<std::string(const std::string&)>& tr)`](../../GT5/src/gt5_rules.h#L94)
- [`rules::Parser::fail(const std::string& what)`](../../GT5/src/gt5_rules.h#L120)
- [`rules::Parser::letter(char c)`](../../GT5/src/gt5_rules.h#L125)
- [`rules::Parser::digit(char c)`](../../GT5/src/gt5_rules.h#L126)
- [`rules::Parser::space()`](../../GT5/src/gt5_rules.h#L127)
- [`rules::Parser::peek()`](../../GT5/src/gt5_rules.h#L128)
- [`rules::Parser::word(const char* w)`](../../GT5/src/gt5_rules.h#L135)
- [`rules::Parser::sign(const char* w)`](../../GT5/src/gt5_rules.h#L136)
- [`rules::Parser::ended()`](../../GT5/src/gt5_rules.h#L137)
- [`rules::Parser::end()`](../../GT5/src/gt5_rules.h#L138)
- [`rules::Parser::depth(std::string_view l)`](../../GT5/src/gt5_rules.h#L141): How far a line is moved in; -1 = nothing on it.
- [`rules::Parser::apart(std::string_view a, std::string_view b)`](../../GT5/src/gt5_rules.h#L149): letters to change to make one of the other
- [`rules::Parser::unknown(std::string_view n)`](../../GT5/src/gt5_rules.h#L165)
- [`rules::Parser::put(Op op, int a = -1, int b = -1, double n = 0.0)`](../../GT5/src/gt5_rules.h#L175)
- [`rules::Parser::number()`](../../GT5/src/gt5_rules.h#L184)
- [`rules::Parser::primary()`](../../GT5/src/gt5_rules.h#L203)
- [`rules::Parser::primary_()`](../../GT5/src/gt5_rules.h#L210)
- [`rules::Parser::both(int a, Op op, int b)`](../../GT5/src/gt5_rules.h#L238)
- [`rules::Parser::product()`](../../GT5/src/gt5_rules.h#L239)
- [`rules::Parser::sum()`](../../GT5/src/gt5_rules.h#L240)
- [`rules::Parser::compare()`](../../GT5/src/gt5_rules.h#L241)
- [`rules::Parser::all_of()`](../../GT5/src/gt5_rules.h#L249)
- [`rules::Parser::either()`](../../GT5/src/gt5_rules.h#L250)
- [`rules::Parser::time()`](../../GT5/src/gt5_rules.h#L253): "for 5": the seconds; -1 = it isn't there, -2 = it is wrong
- [`rules::Parser::quoted(std::string* out)`](../../GT5/src/gt5_rules.h#L256): The words between " and ", with {numbers} in them.
- [`rules::Parser::split(const std::string& t)`](../../GT5/src/gt5_rules.h#L268)
- [`rules::Parser::words()`](../../GT5/src/gt5_rules.h#L298)
- [`rules::Parser::step(std::vector<Step>* to, int in)`](../../GT5/src/gt5_rules.h#L315)
- [`rules::Parser::next_word(int in, const char* w)`](../../GT5/src/gt5_rules.h#L369): The next line with something on it begins with w and is moved in as far as this one. Goes to it (line\_ is then the one before it).
- [`rules::Parser::inner(std::vector<Step>* to, int in)`](../../GT5/src/gt5_rules.h#L384): What stands below a line that is moved in by `in`: all lines further in than that, the same distance each.
- [`rules::Parser::variable(bool keep)`](../../GT5/src/gt5_rules.h#L404)
- [`rules::Parser::all()`](../../GT5/src/gt5_rules.h#L426)
- [`rules::read(std::string_view text, const std::function<std::string(const std::string&)>& tr = nullptr)`](../../GT5/src/gt5_rules.h#L473)
- [`rules::Race::Race(const Program& p, State& s, const Values& v)`](../../GT5/src/gt5_rules.h#L481)
- [`rules::Race::value(int i)`](../../GT5/src/gt5_rules.h#L484)
- [`rules::Race::number(double x, int digits)`](../../GT5/src/gt5_rules.h#L527)
- [`rules::Race::words(int i)`](../../GT5/src/gt5_rules.h#L542)
- [`rules::Race::begin(const double* kept, uint32_t seed)`](../../GT5/src/gt5_rules.h#L551): A race begins: everything new but what is kept (kept: a number for each name, as many as there are).
- [`rules::Race::drive(std::vector<Said>* said)`](../../GT5/src/gt5_rules.h#L561): One step of the race.
- [`rules::Race::effect(Effect* e)`](../../GT5/src/gt5_rules.h#L597): What the car and the picture have now, on top of what e has.
- [`rules::Race::show(size_t i, std::string* name, std::string* num)`](../../GT5/src/gt5_rules.h#L608): Line i over the race: its name and its number. false = not now.
- [`rules::Race::steps(const std::vector<Step>& l, std::vector<Said>* said)`](../../GT5/src/gt5_rules.h#L622)

## gt5_sessionwait.cpp

[GT5/src/gt5\_sessionwait.cpp](../../GT5/src/gt5_sessionwait.cpp), 81 lines

A race that starts while the one before it is still being put away.

The start grid drives a small demonstration of its own; Start ends that one and begins the race. The game's scripts call endSession, which waits until the race's own thread says "no session", and startSession right after it. The race's thread says so first and lets go of the start lock a moment later (Europe 1.00: 0x00405664, then 0x0016E078). A startSession in between finds the lock taken, does nothing and answers "started": the page of the race comes, no race is under it, and the picture stays black. On the console the race's thread went first and was never held up there. On a busy PC it can be, for longer than the scripts need to get to the start. The same holds for a replay that begins again.

In the log: `[session]`

- [`ok(uint32_t ea)`](../../GT5/src/gt5_sessionwait.cpp#L39)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_sessionwait.cpp#L40)
- [`here()`](../../GT5/src/gt5_sessionwait.cpp#L46)
- [`gt5_pre_session_start(ppu_context* ctx)`](../../GT5/src/gt5_sessionwait.cpp#L59): Before the game's startSession (r3 -\> the Organizer's handle).
- [`gt5_hook_session_start(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_sessionwait.cpp#L76)
- [`gt5_pre_session_end(ppu_context*)`](../../GT5/src/gt5_sessionwait.cpp#L79): Before the game's endSession.
- [`gt5_hook_session_end(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_sessionwait.cpp#L80)

## gt5_shutter.cpp

[GT5/src/gt5\_shutter.cpp](../../GT5/src/gt5_shutter.cpp), 185 lines, tried by [test\_shutter.cpp](../../GT5/linux/test_shutter.cpp)

A photo's shutter time in a race that stands still (src/menu/gt5\_photo.cpp; what it does and why nothing of the race moves on: gt5\_shutter.h).

gt5\_highfps.cpp wraps the two places it needs: where the drawing thread takes the two states a picture is drawn between (the fraction is written there), and where a car's blended states are set up for the picture (from there: where the cars are and how far their last step took them). gt5\_freecam.cpp asks how far the camera goes along with the car. All of a picture is drawn at the one moment that was asked for when it began. Until Photo Mode opens this is one look at a flag in each place.

In the log: `[shutter]`

- [`Lock::Lock()`](../../GT5/src/gt5_shutter.cpp#L28)
- [`Lock::~Lock()`](../../GT5/src/gt5_shutter.cpp#L29)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_shutter.cpp#L41)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_shutter.cpp#L47)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_shutter.cpp#L54)
- [`guest_ok(uint32_t ea, uint32_t size)`](../../GT5/src/gt5_shutter.cpp#L61)
- [`now_ms()`](../../GT5/src/gt5_shutter.cpp#L62)
- [`cars(gt5shutter::Car* out, int* moving)`](../../GT5/src/gt5_shutter.cpp#L65): The cars of the last second; moving: how many of them made a step that is one.
- [`gt5_shutter_open(int on)`](../../GT5/src/gt5_shutter.cpp#L83)
- [`gt5_shutter_can(void)`](../../GT5/src/gt5_shutter.cpp#L97): 1: the race stands still, and something in it was moving.
- [`gt5_shutter_set(double steps, int with_car)`](../../GT5/src/gt5_shutter.cpp#L100): The next pictures' moment, in steps of the race before (-) or after the one it stands at; with\_car: the camera goes along with the car it looks at. 0: as ever.
- [`gt5_shutter_take(uint32_t meter)`](../../GT5/src/gt5_shutter.cpp#L111): A picture begins: the game has taken its two states. meter: the exchange object of the race's steps; 0: none (a menu step has the race).
- [`gt5_shutter_now(void)`](../../GT5/src/gt5_shutter.cpp#L135): This picture's fraction is a moment of the shutter's: from before the older state to after the newer one. The drawing thread.
- [`gt5_shutter_car(uint32_t self, uint32_t status)`](../../GT5/src/gt5_shutter.cpp#L143): A car's states for this picture: status + 16 the older one's address, + 20 the newer one's (a rotation, then where it is). 1: the two are no movement (it was put somewhere else), so it has to be drawn at the newer one.
- [`gt5_shutter_eye(const double eye[3], const double dir[3], double fov, double moved[3])`](../../GT5/src/gt5_shutter.cpp#L165): The camera at `eye`, looking along `dir`, its picture `fov` degrees high: how far it is to be moved for this picture's moment (metres).

## gt5_shutter.h

[GT5/src/gt5\_shutter.h](../../GT5/src/gt5_shutter.h), 96 lines, tried by [test\_shutter.cpp](../../GT5/linux/test_shutter.cpp)

A photo's shutter time (src/menu/gt5\_photo.cpp): the arithmetic, without the game, so that linux/test\_shutter.cpp can check it. gt5\_shutter.cpp joins it to the game.

A photo is the average of many pictures of a race that stands still. GT5 keeps the last two states of everything that moves and draws it between them, at a fraction: 0 the older, 1 the newer one. In a pause the two stay what they were. So for a shutter that is open for a while each of the photo's pictures is drawn at a moment of its own in that time: half of it before the moment the race stands at, half after. In between it is the race's own last step, outside of it the same movement goes on in a straight line, at most kMost / 2 steps (1/30 s) far: at 1.5 g that is 8 mm beside the real way. Nothing of the race moves on, so the next photo of the same place is the same one.

- [`gt5shutter::steps_of(int part)`](../../GT5/src/gt5_shutter.h#L26)
- [`gt5shutter::pictures(int part, unsigned samples, unsigned times)`](../../GT5/src/gt5_shutter.h#L30): Enough pictures that a streak doesn't come apart into copies, `samples` at least. times: of a larger photo, whose points lie closer and have moments between each other's (below).
- [`gt5shutter::common(unsigned a, unsigned b)`](../../GT5/src/gt5_shutter.h#L38)
- [`gt5shutter::spread(unsigned k, unsigned n)`](../../GT5/src/gt5_shutter.h#L40): k of 0..n-1 in an order in which every beginning is spread evenly: each number once.
- [`gt5shutter::moment(unsigned k, unsigned n, unsigned at = 0, unsigned all = 1)`](../../GT5/src/gt5_shutter.h#L49): Picture k of n: its moment, -0.5..0.5 of the shutter's time. A larger photo takes its points one after the other, each with n pictures: point `at` of `all` has its moments shifted within the n-th.
- [`gt5shutter::Stand::see(uint32_t n, uint32_t o, double now_ms)`](../../GT5/src/gt5_shutter.h#L61)
- [`gt5shutter::length(const double v[3])`](../../GT5/src/gt5_shutter.h#L69)
- [`gt5shutter::moves(const Car& c)`](../../GT5/src/gt5_shutter.h#L72)
- [`gt5shutter::looked_at(const Car* cars, int n, const double eye[3], const double dir[3], double fov)`](../../GT5/src/gt5_shutter.h#L76): The car the photo is of: the one the camera looks at. In the picture (half its height's angle, and wider: `fov` degrees), nearest to the middle, as an angle from the car's side; of several in the middle the nearest. -1

## gt5_skin.h

[GT5/src/gt5\_skin.h](../../GT5/src/gt5_skin.h), 469 lines, tried by [test\_skin.cpp](../../GT5/linux/test_skin.cpp)

Sharper pictures for the cars that came from the older games: a small picture is drawn again at two or four times its size.

The rules, and why nothing can appear that was not there: 1. The old pictures were drawn without soft borders, so a nearly straight line climbs in steps of a whole point. At the old size the steps are first made into soft borders along the line. This tells only where a border runs; a point keeps at least half of itself, so no border moves by more than half a point. Where the picture is busy (lamps, letters, mesh) it is left alone. 2. The new picture is then drawn from the two colours that meet at a border. Both are averages of the nine old points around the new one, so no colour leaves what stood there. Shading that runs over several points stays soft. 3. Thin lines have a way of their own (gt5\_skin\_lines.h).

- [`skin::Plane::Plane()`](../../GT5/src/gt5_skin.h#L27)
- [`skin::Plane::Plane(int W, int H)`](../../GT5/src/gt5_skin.h#L28)
- [`skin::Plane::row(int y)`](../../GT5/src/gt5_skin.h#L29)
- [`skin::Plane::row(int y)`](../../GT5/src/gt5_skin.h#L30)
- [`skin::Plane::border()`](../../GT5/src/gt5_skin.h#L31)
- [`skin::blur121(Plane& p, Plane& t)`](../../GT5/src/gt5_skin.h#L57)
- [`skin::Way::Way(int w, int h)`](../../GT5/src/gt5_skin.h#L66): which way the borders run: along (cc, cs, ss: the products of the direction's parts), how clearly one way (0..1), how strong
- [`skin::find_way(const std::vector<Plane>& u, const std::vector<float>& weight, int blurs, Way& o)`](../../GT5/src/gt5_skin.h#L68)
- [`skin::min_max3(const Plane& s, Plane& lo, Plane& hi)`](../../GT5/src/gt5_skin.h#L98)
- [`skin::busy_of(const std::vector<Plane>& s, const std::vector<float>& weight, const Way& way, ...)`](../../GT5/src/gt5_skin.h#L113): Small letters, mesh, lamps (1) and borders (0): along a row or a column a border only goes up or only down, whatever its slope; letters go up and down all the time. One thin line does so once.
- [`skin::soften(std::vector<Plane>& u, std::vector<Plane>& where, const std::vector<float>& weight, ...)`](../../GT5/src/gt5_skin.h#L134)
- [`skin::steps_of(const std::vector<Plane>& s, const std::vector<float>& weight, const Options& o, ...)`](../../GT5/src/gt5_skin.h#L188): where the old picture has a step from one point to the next (1), and where it is shading that runs over several (0)
- [`skin::draw(const std::vector<Plane>& U, const std::vector<Plane>& Where, ...)`](../../GT5/src/gt5_skin.h#L215): `c0`..`c0 + n`: parts that change together (the three colours, or the paint mask alone); each such group has its own two colours at a border
- [`skin::levels_of(const Plane& u)`](../../GT5/src/gt5_skin.h#L284)
- [`skin::tint(Plane& r, Plane& g, Plane& b)`](../../GT5/src/gt5_skin.h#L299): next to a strong border the old packing shifts the tint of a point or two (a cyan rim beside red). They get the tint of the calm area behind them, where that is nearly their own colour; how light they are stays
- [`skin::put_back(uint8_t* d, int W, int S, const Plane& old, const Plane& busy, const Options& o)`](../../GT5/src/gt5_skin.h#L316): In small letters, mesh and lamps every old point says something. Made small again the new picture must be the old one there: what is missing is put back, softly.
- [`skin::thin_holes(uint8_t* d, int W, int H, int S, const Plane& old)`](../../GT5/src/gt5_skin.h#L335): A gap of one empty point in a mask (up to 0.25: there the game leaves the place out). Between two points the game blends, so the gap was seen half as wide, with soft sides.
- [`skin::same_gaps(uint8_t* d, int W, int S, const Plane& old)`](../../GT5/src/gt5_skin.h#L350): The game leaves out what lies at or under a limit (64 or 76). A gap barely deep enough lost a few steps when it was softened, and was a row of dashes then.
- [`skin::undot(Plane& p, const Options& o)`](../../GT5/src/gt5_skin.h#L389): The older games' half-tone along a border: a row of points that are by turns lighter and darker, with the light colour on this side of it and the dark one on that side. They become what they stood for.
- [`skin::redraw(std::vector<Picture>& in, int S, const Options& o = Options())`](../../GT5/src/gt5_skin.h#L407)

## gt5_skin_bc7.h

[GT5/src/gt5\_skin\_bc7.h](../../GT5/src/gt5_skin_bc7.h), 80 lines

Pictures packed for the graphics card: BC7, only its mode 6 (one pair of colours with alpha a block, sixteen steps between them). That fits what gt5\_skin.h draws: at four times the size a block of 4 x 4 points is one old point, so it holds one colour or one border. A mask is kept exact in one thing: many parts of a car are drawn wherever it is more than 0 (others from a quarter on), so what is empty comes out as 0 and what isn't as more. Colour and mask share their lowest bit in a block: left to itself, an odd colour would fill the hole.

- [`skin::bc7_block(const uint8_t* rgba, int stride, uint8_t* out)`](../../GT5/src/gt5_skin_bc7.h#L13): 16 bytes
- [`skin::bc7_size(int w, int h)`](../../GT5/src/gt5_skin_bc7.h#L48)
- [`skin::bc7(const uint8_t* rgba, int w, int h, uint8_t* out)`](../../GT5/src/gt5_skin_bc7.h#L49)
- [`skin::halve(const uint8_t* s, int w, int h, uint8_t* o, bool holes)`](../../GT5/src/gt5_skin_bc7.h#L60): One step smaller. In a mask with holes (`holes`) a point is a hole when most of its four are, and otherwise the middle of those that are not

## gt5_skin_file.h

[GT5/src/gt5\_skin\_file.h](../../GT5/src/gt5_skin_file.h), 197 lines

The new pictures of a car on the player's disk: one file a car, in textures/made. Free of the game and of Windows.

0 "GT5SKIN1" 8 u32 method (kMethod: made another way = not there), u32 scale, u32 pictures, u32 0 24 u64 the car's name (from its old pictures), u64 length of the whole file, u64 check of everything behind the first 64 bytes, u64 check of the first 48 bytes 64 a picture each, 32 bytes: u64 name of the old picture (rsx\_texpack\_hash), u32 old width, u32 old height, u32 versions, u32 0, u64 where .. BC7, largest version first Numbers as the PC has them. A file that is cut short, damaged or made another way counts as not there. It is written under another name and gets its own only when it is whole.

- [`skin::check_of(const uint8_t* p, size_t n)`](../../GT5/src/gt5_skin_file.h#L29)
- [`skin::head_of(NewCar& c, const std::vector<size_t>& sizes)`](../../GT5/src/gt5_skin_file.h#L41): the head of a file made of these pictures; `at` of each is filled in. sizes: the bytes of each
- [`skin::seal(std::vector<uint8_t>& whole)`](../../GT5/src/gt5_skin_file.h#L58): head and pictures together
- [`skin::prove(const std::vector<uint8_t>& f, NewCar& c, size_t (*bytes_for)(int, int, int), ...)`](../../GT5/src/gt5_skin_file.h#L67): Reads a file's head and proves the whole file. bytes\_for(w, h, scale): what a picture of that size takes.
- [`skin::Shelf::open(const std::filesystem::path& d)`](../../GT5/src/gt5_skin_file.h#L97): what a stop in the middle left behind goes
- [`skin::Shelf::path_of(uint64_t name, int scale)`](../../GT5/src/gt5_skin_file.h#L104)
- [`skin::Shelf::find(uint64_t name, int least, NewCar& c, std::filesystem::path& where, ...)`](../../GT5/src/gt5_skin_file.h#L111): The car's file if it is there and whole; `least` 4: only at four times the size. One that is not whole goes.
- [`skin::Shelf::room(uint64_t bytes)`](../../GT5/src/gt5_skin_file.h#L124)
- [`skin::Shelf::keep(const std::vector<uint8_t>& f, uint64_t name, int scale, std::filesystem::path& where)`](../../GT5/src/gt5_skin_file.h#L132): Makes place for it, writes it, gives it its name. false: nothing of it stays.
- [`skin::Shelf::ours(const std::filesystem::path& p, const char* tail)`](../../GT5/src/gt5_skin_file.h#L150)
- [`skin::Shelf::read(const std::filesystem::path& p, std::vector<uint8_t>& f)`](../../GT5/src/gt5_skin_file.h#L161)
- [`skin::Shelf::used(const std::filesystem::path& p)`](../../GT5/src/gt5_skin_file.h#L173)
- [`skin::Shelf::make_place(uint64_t more)`](../../GT5/src/gt5_skin_file.h#L174): the ones not seen for the longest time go first

## gt5_skin_lines.h

[GT5/src/gt5\_skin\_lines.h](../../GT5/src/gt5_skin_lines.h), 396 lines

Thin lines (panel gaps, door shuts, trim): part of gt5\_skin.h.

A line one point wide can't be made finer by looking at borders: half of it is lost where it climbs from one row to the next. So the lines are lifted out of the picture, each is followed from point to point, pulled straight like a string (no point of it leaves the old point it stands on), and drawn again at the new size with the width and the strength it had. What is short or crowded (letters, badges, mesh) is not taken for a line and stays in the picture.

- [`skin::grow(const Plane& s, Plane& o, bool most)`](../../GT5/src/gt5_skin_lines.h#L19): the biggest (smallest) of the nine around
- [`skin::thin(std::vector<uint8_t>& m, int w, int h)`](../../GT5/src/gt5_skin_lines.h#L31): a mark one point thin (Zhang and Suen's way: take away border points as long as nothing comes apart)
- [`skin::level_pieces(const std::vector<int>& v, int mw, int least)`](../../GT5/src/gt5_skin_lines.h#L53): the pieces of a line that run exactly level or upright: from, to. They have no steps to take out, so they keep their row, and what hangs on their ends (another line, the end of a stripe) must not pull them away.
- [`skin::pull(std::vector<float>& x, std::vector<float>& y, const std::vector<float>& ox, ...)`](../../GT5/src/gt5_skin_lines.h#L74): a string pulled straight inside its band: the place between points `s` further on both sides, as long as it stays with the points it had
- [`skin::lift(std::vector<Plane>& u, const std::vector<float>& weight, const Options& o, float sign, ...)`](../../GT5/src/gt5_skin_lines.h#L99): lifts the lines out of u, up to one and a half points wide; sign 1: darker than what is around, -1: lighter. later: parts (the masks) that get a turn of their own: a line only they have is left for it
- [`skin::draw_lines(const std::vector<uint8_t*>& part, const std::vector<Plane>& lo, ...)`](../../GT5/src/gt5_skin_lines.h#L375): draws them into the new picture, S times the old one's size no new colour: a point stays between the darkest and the lightest old ones around it (lo, hi: at the old size)

## gt5_specdb_rows.h

[GT5/src/gt5\_specdb\_rows.h](../../GT5/src/gt5_specdb_rows.h), 153 lines

One row of a car database table (a SpecDB .dbt file, as gt5\_volread.cpp hands it over), decoded the way the game decodes it. gt5\_carstats.cpp uses it for rows the game has not asked for yet: an engine swap's donor engine and the car list with figures (mods\\car\_specs.txt) the launcher's Engine swap window reads.

- [`gt5specdb::be32(const uint8_t* p)`](../../GT5/src/gt5_specdb_rows.h#L23)
- [`gt5specdb::Dbt::open(const uint8_t* p, uint64_t size)`](../../GT5/src/gt5_specdb_rows.h#L34): Takes a copy of the file. false: not a table this can read.
- [`gt5specdb::Dbt::id_at(uint32_t i)`](../../GT5/src/gt5_specdb_rows.h#L63)
- [`gt5specdb::Dbt::index_of(uint32_t id)`](../../GT5/src/gt5_specdb_rows.h#L66): The index of a row ID (the IDs are sorted, as the game's binary search needs), -1 none.
- [`gt5specdb::Dbt::symbol(uint32_t v, uint8_t* sym, uint32_t* used)`](../../GT5/src/gt5_specdb_rows.h#L79): One symbol from the low bits of v (0x5369D0 / 0x536900): the symbol and how many bits it used.
- [`gt5specdb::Dbt::row_at(uint32_t i, std::vector<uint8_t>* out)`](../../GT5/src/gt5_specdb_rows.h#L91): Row number i into out (len bytes). false: the row writes nothing (its first symbol says so) or is broken.
- [`gt5specdb::Dbt::row(uint32_t id, std::vector<uint8_t>* out)`](../../GT5/src/gt5_specdb_rows.h#L145)

## gt5_squeeze.cpp

[GT5/src/gt5\_squeeze.cpp](../../GT5/src/gt5_squeeze.cpp), 311 lines, tried by [test\_squeeze.cpp](../../GT5/linux/test_squeeze.cpp)

Windows runs the whole game on two processors and lets the others sleep.

To save power Windows puts cores to sleep ("parks" them) and wakes them when the awake ones are full. On one player's PC (12 processors) it didn't: replays ran at 8 to 20 fps for a minute or for good, all threads of the game together used exactly two processors, and only changing the power plan in Windows helped. The drawing thread, which has processors of its own (gt5\_owncore.cpp), ran on them all the same: a thread tied to a sleeping core wakes it.

The same PC started a race on 2 processors, then 25 s on 4, before Windows woke the rest.

Settings: `GT5_UNPARK`

In the log: `[parked]`

- [`gt5_squeeze_rule(const double* busy, int n, double game, double top, double fps)`](../../GT5/src/gt5_squeeze.cpp#L33)
- [`gt5_squeeze_asleep(int parked, int n, double game, double top, double fps)`](../../GT5/src/gt5_squeeze.cpp#L47)
- [`gt5_squeeze_helped(double before, double fps)`](../../GT5/src/gt5_squeeze.cpp#L54)
- [`gt5_squeeze_step(gt5_squeeze_state* s, int squeezed)`](../../GT5/src/gt5_squeeze.cpp#L56)
- [`gt5_squeeze_place(const gt5_owncore_cpu* c, const double* busy, int n, int k)`](../../GT5/src/gt5_squeeze.cpp#L74)
- [`now_ns(void)`](../../GT5/src/gt5_squeeze.cpp#L119)
- [`used(Thread* t, double seconds)`](../../GT5/src/gt5_squeeze.cpp#L128): % of a core this thread used since the last look at it (0 at the first).
- [`look(double* busy, uint64_t mask, int* parked)`](../../GT5/src/gt5_squeeze.cpp#L143): % busy of every processor since the last call; \*parked: how many Windows says are asleep. 0 = not known.
- [`tie(unsigned long tid, uint64_t mask)`](../../GT5/src/gt5_squeeze.cpp#L175)
- [`gt5_squeeze_active(void)`](../../GT5/src/gt5_squeeze.cpp#L185)
- [`gt5_squeeze_holds(unsigned long tid)`](../../GT5/src/gt5_squeeze.cpp#L186)
- [`gt5_squeeze_uses(uint64_t cpus)`](../../GT5/src/gt5_squeeze.cpp#L192)
- [`gt5_squeeze_threads(const gt5_owncore_thread* t, int n)`](../../GT5/src/gt5_squeeze.cpp#L194)
- [`gt5_squeeze_second(void)`](../../GT5/src/gt5_squeeze.cpp#L212)
- [`gt5_squeeze_threads(const gt5_owncore_thread*, int)`](../../GT5/src/gt5_squeeze.cpp#L305)
- [`gt5_squeeze_second(void)`](../../GT5/src/gt5_squeeze.cpp#L306)
- [`gt5_squeeze_holds(unsigned long)`](../../GT5/src/gt5_squeeze.cpp#L307)
- [`gt5_squeeze_active(void)`](../../GT5/src/gt5_squeeze.cpp#L308)
- [`gt5_squeeze_uses(uint64_t)`](../../GT5/src/gt5_squeeze.cpp#L309)

## gt5_squeeze.h

[GT5/src/gt5\_squeeze.h](../../GT5/src/gt5_squeeze.h), 31 lines, tried by [test\_squeeze.cpp](../../GT5/linux/test_squeeze.cpp)

Windows runs the whole game on two processors and lets the others sleep; see gt5\_squeeze.cpp.

## gt5_stillpicture.cpp

[GT5/src/gt5\_stillpicture.cpp](../../GT5/src/gt5_stillpicture.cpp), 85 lines, tried by [test\_stillpicture.cpp](../../GT5/linux/test_stillpicture.cpp)

The 3D picture stands still: GT5's own half-pixel shift is left out.

On a PS3 GT5 moves the whole 3D picture by half of one of its own pixels across and half a line down in every other picture ("TemporalAA" in its settings), so that a television and the eye blend two pictures into a smoother one. It does so whenever the last 60 pictures each took less than 17.5 ms, in a race as well as in a paused one, and stops as soon as one takes longer. On a PC this is a picture that trembles 30 times a second: by half a pixel at 720p, by a pixel and a half at 4K, where the game's pixel is three of the screen's. A photo put together from several pictures gets doubled edges, and DLSS, FSR and XeSS, which move the picture by amounts of their own, get one that has moved already.

Settings: `GT5_PICTURE_SHIFT`

In the log: `[still-picture]`

- [`loaded()`](../../GT5/src/gt5_stillpicture.cpp#L28)
- [`gt5_stillpicture_find(void)`](../../GT5/src/gt5_stillpicture.cpp#L42): The address of the count: addi r9,r9,1 / cmpwi cr7,r9,59 / stw r9,0x1A8(rX) / bgt cr7 / b with rX from the table of pointers (1.00, 2.01: lwz r10,D(r2), three words before) or by its address
- [`gt5_stillpicture_pass(void)`](../../GT5/src/gt5_stillpicture.cpp#L72): Once a refresh of the screen (gt5\_ticks.cpp): the count needs 60 pictures.

## gt5_stillpicture.h

[GT5/src/gt5\_stillpicture.h](../../GT5/src/gt5_stillpicture.h), 7 lines, tried by [test\_stillpicture.cpp](../../GT5/linux/test_stillpicture.cpp)

See gt5\_stillpicture.cpp

## gt5_threadstats.cpp

[GT5/src/gt5\_threadstats.cpp](../../GT5/src/gt5_threadstats.cpp), 581 lines, tried by [test\_threadstats.cpp](../../GT5/linux/test_threadstats.cpp)

Thread load: how busy each kind of thread was, written to the log (play.err) every 5 seconds:

\[threads\] 5 s, 100 = one core busy: ppu main 87 \| spu jobs 152 (6, top 61) \| rsx walker 64 \| ... \| whole game 369 of 1600, busiest thread: ppu main 87

Settings: `PS3_THREAD_STATS`

In the log: `[chip]`, `[huge-mem]`, `[threads]`

- [`kind_of(unsigned long tid, const char* name)`](../../GT5/src/gt5_threadstats.cpp#L87)
- [`add(Sum* sums, int* nsums, const char* label, double v, double sys, double queued = 0.0)`](../../GT5/src/gt5_threadstats.cpp#L95)
- [`note_busy(const char* name, const char* kind, unsigned long tid, double v)`](../../GT5/src/gt5_threadstats.cpp#L114)
- [`note_all(const char* kind, const char* name, unsigned long tid, double v)`](../../GT5/src/gt5_threadstats.cpp#L135)
- [`print_line(Sum* sums, int nsums, double whole, unsigned long seconds, unsigned long cores, ...)`](../../GT5/src/gt5_threadstats.cpp#L147)
- [`ft64(const FILETIME& f)`](../../GT5/src/gt5_threadstats.cpp#L197)
- [`kind_of(DWORD tid, HANDLE h, get_desc_fn get_desc, char (&name)[64])`](../../GT5/src/gt5_threadstats.cpp#L199)
- [`stats_thread(LPVOID arg)`](../../GT5/src/gt5_threadstats.cpp#L212)
- [`queued_ns(int tid)`](../../GT5/src/gt5_threadstats.cpp#L331): "ran waited slices", in ns. 0 where the system doesn't keep it.
- [`now_s()`](../../GT5/src/gt5_threadstats.cpp#L346)
- [`read_thread(int tid, char* name, size_t name_size, uint64_t* used, uint64_t* in_sys)`](../../GT5/src/gt5_threadstats.cpp#L354): A thread's name and the time it used so far: "tid (name) state ..." with the times in fields 14 and 15.
- [`huge_line(double minutes)`](../../GT5/src/gt5_threadstats.cpp#L375): How much of the guest's memory lies on 2 MB pages (runtime/platform/huge\_mem.h): one line, a minute and five minutes in.
- [`read_num(const char* path, double* v)`](../../GT5/src/gt5_threadstats.cpp#L403)
- [`chip_find(int cpus)`](../../GT5/src/gt5_threadstats.cpp#L413)
- [`chip_look()`](../../GT5/src/gt5_threadstats.cpp#L439)
- [`chip_line()`](../../GT5/src/gt5_threadstats.cpp#L459)
- [`stats_thread(void* arg)`](../../GT5/src/gt5_threadstats.cpp#L474)
- [`gt5_threadstats_start()`](../../GT5/src/gt5_threadstats.cpp#L560)

## gt5_ticks.cpp

[GT5/src/gt5\_ticks.cpp](../../GT5/src/gt5_ticks.cpp), 623 lines

GT5 simulation-tick log, catch-up and tick-thread priority, applied at run time (built into gt5: CMakeLists.txt). With nothing set the game's update is called as always, passes are counted (\[race-clock\], the freeze watch), loads and page changes get their faster beats (gt5\_loadwait.cpp), and the tick thread is raised while more than 60 pictures a second are drawn, or while the race runs slower than real time (GT5\_TICK\_PRIO=3). Linux: since test build 65 (race loads were faster there before too). Kind: hand-written code in GT5\\src, gt5\_cockpit.cpp style. No mod, no re-lift: it repoints ONE function descriptor (GTFramework::Organizer::Impl's vtable slot 0x28) at a host wrapper, like the cockpit hook.

Settings: `GT5_TICK_PRIO`

In the log: `[race-clock]`, `[ticks]`, `[ticks-ab]`

- [`gt5_governor_pass(double, double, int)`](../../GT5/src/gt5_ticks.cpp#L90)
- [`gt5_rig_loaded(void)`](../../GT5/src/gt5_ticks.cpp#L98)
- [`gt5_rig_pass(int)`](../../GT5/src/gt5_ticks.cpp#L99)
- [`gt5_rig_stands(int)`](../../GT5/src/gt5_ticks.cpp#L100)
- [`gt5_rig_seed(uint32_t, uint32_t*)`](../../GT5/src/gt5_ticks.cpp#L101)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_ticks.cpp#L152)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_ticks.cpp#L159)
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_ticks.cpp#L165)
- [`find_vtable(const char* name, size_t len_with_zero)`](../../GT5/src/gt5_ticks.cpp#L177): The class's primary vtable (address of its first virtual function), or 0. {0, typeinfo, functions...}
- [`holder_field(uint32_t code)`](../../GT5/src/gt5_ticks.cpp#L201): slot 0x3C opens with: addis rA,rB,hi ; ... lwz r0,lo(rA) ; ... cmpwi cr7,r0,0 ; bne cr7 (return early when a tick entry holds the Organizer). Returns hi\<\<16 + lo, or 0 when the code doesn't look like that.
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_ticks.cpp#L230)
- [`call_guest(ppu_context* ctx, void (*fn)(ppu_context*), uint32_t toc, uint32_t self, double dt)`](../../GT5/src/gt5_ticks.cpp#L240): Call a lifted guest function as the game's vtable call would: r3 = this, f1 = dt, r2 = its TOC.
- [`now_us()`](../../GT5/src/gt5_ticks.cpp#L253)
- [`cyc_now(unsigned long long* thr, unsigned long long* wall)`](../../GT5/src/gt5_ticks.cpp#L267)
- [`on_core_text(char* out, size_t cap, unsigned long long thr, unsigned long long wall)`](../../GT5/src/gt5_ticks.cpp#L279)
- [`tick_auto(double t0, double t1, double beat)`](../../GT5/src/gt5_ticks.cpp#L307): One second at a time: passes against the beat and the share of the time spent inside the update. Behind (under 0.97x) with the update taking over half the time, two seconds running: raise.
- [`tick_prio_apply()`](../../GT5/src/gt5_ticks.cpp#L338)
- [`tick_seg_note(double t0, double t1, unsigned ticks, unsigned long long cthr, unsigned long long cwall)`](../../GT5/src/gt5_ticks.cpp#L378): \[ticks-ab\]: one line per A/B segment (PS3\_AB\_PERIOD), the halves of the race clock under the switch tested.
- [`race_clock(double t0, double t1, unsigned ticks, double beat)`](../../GT5/src/gt5_ticks.cpp#L411): \[race-clock\] The race's speed against real time, a minute of racing at a time: said for the first one, then only when it is slow (eight lines at most).
- [`org_update(ppu_context* ctx)`](../../GT5/src/gt5_ticks.cpp#L433)
- [`ticks_refresh()`](../../GT5/src/gt5_ticks.cpp#L533)
- [`ticks_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_ticks.cpp#L555)
- [`gt5_ticks_apply()`](../../GT5/src/gt5_ticks.cpp#L557)
- [`gt5_ticks_wrap_for_telemetry(void)`](../../GT5/src/gt5_ticks.cpp#L592): \[radar-org\] gt5\_telemetry.cpp: keep the Organizer's update wrapped, so each pass hands it the Organizer (also before gt5\_ticks\_apply has run: it wraps then).
- [`gt5_ticks_wrap_for_governor(void)`](../../GT5/src/gt5_ticks.cpp#L599): \[gov\] gt5\_governor.cpp, when GT5\_AUTO\_DETAIL is on at load or switched on: keep the update wrapped and call the governor from each pass from now on (it returns at once while the setting is off again).
- [`gt5_pre_random_seed(ppu_context* ctx)`](../../GT5/src/gt5_ticks.cpp#L607): \[rig\] wrap:random\_seed in src/native/ppu\_natives.txt: "a number from the clock to start a random number with", the one place in the game where chance comes in. Tests only (GT5\_RIG\_SEED, @seed)
- [`gt5_hook_random_seed(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_ticks.cpp#L614)
- [`gt5_ticks_wrap_for_rig(void)`](../../GT5/src/gt5_ticks.cpp#L618): \[rig\] gt5\_rigstate.cpp, when GT5\_RIG=1 (from gt5\_rig\_loaded, at load): keep the update wrapped and hand each pass to the rig's tick counter.

## gt5_triple.cpp

[GT5/src/gt5\_triple.cpp](../../GT5/src/gt5_triple.cpp), 145 lines, tried by [test\_triple.cpp](../../GT5/linux/test_triple.cpp)

Triple screens: each of three screens around the player shows its own direction, as three windows of a car do.

PS3\_TRIPLE=1 three screens side by side, one wide desktop or a window over three (runtime libs/video/display\_aspect.c says whether they are there; without them nothing here does anything). From the next start. PS3\_TRIPLE\_WIDTH one screen's picture across, centimetres (60: a 27" screen) PS3\_TRIPLE\_DISTANCE eye to the middle screen, centimetres (65) PS3\_TRIPLE\_ANGLE how far the side screens are turned towards the player, degrees (45) PS3\_TRIPLE\_BEZEL from one picture to the next, both frames together, millimetres (20). Where the graphics driver corrects for the frames itself, its correction counts and this doesn't. These four at once.

Settings: `PS3_TRIPLE_ANGLE`, `PS3_TRIPLE_BEZEL`, `PS3_TRIPLE_DISTANCE`, `PS3_TRIPLE_WIDTH`

In the log: `[triple]`

- [`gt5_triple_on(void)`](../../GT5/src/gt5_triple.cpp#L44)
- [`number(const char* key, double unset, double lo, double hi)`](../../GT5/src/gt5_triple.cpp#L60): A number of the player's, kept to what a desk can have.
- [`refresh()`](../../GT5/src/gt5_triple.cpp#L67)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_triple.cpp#L87)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_triple.cpp#L89)
- [`wr(uint32_t ea, float f)`](../../GT5/src/gt5_triple.cpp#L90)
- [`loaded()`](../../GT5/src/gt5_triple.cpp#L92)
- [`gt5_triple_later(int on)`](../../GT5/src/gt5_triple.cpp#L106)
- [`gt5_triple_widen(float m[16], float middle[16])`](../../GT5/src/gt5_triple.cpp#L108)
- [`gt5_hook_cam_projection(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_triple.cpp#L134): src/native/ppu\_natives.txt (hook:cam\_projection): the race camera made a projection; r3 the result, r4 the camera.

## gt5_triple.h

[GT5/src/gt5\_triple.h](../../GT5/src/gt5_triple.h), 15 lines, tried by [test\_triple.cpp](../../GT5/linux/test_triple.cpp)

Three screens around the player (gt5\_triple.cpp). Everything answers "no" while they aren't on.

## gt5_tyre_road.h

[GT5/src/gt5\_tyre\_road.h](../../GT5/src/gt5_tyre_road.h), 105 lines

The rubber on the road (GT5\_TYRES, gt5\_tyres.cpp): a map of half metre squares, found by their place in the world, so it works on every track. No game in here (test: GT5/linux/test\_tyres.cpp).

Tyres that work leave rubber where they roll: the line gets grip as the race goes on. What they tear off lands beside it as marbles, and stays there because nobody drives over it. Water washes both away.

- [`tyre::Road::clear()`](../../GT5/src/gt5_tyre_road.h#L15)
- [`tyre::Road::at(const float p[3], float* rubber, float* marbles)`](../../GT5/src/gt5_tyre_road.h#L24): How much lies at a place (metres, z up): 0 .. 1 each.
- [`tyre::Road::roll(const float a[3], const float b[3], float work, float water)`](../../GT5/src/gt5_tyre_road.h#L32): A tyre rolled from a to b and did so much work on the way (newton metres for a newton of its usual load); water 0 .. 1.
- [`tyre::Road::used()`](../../GT5/src/gt5_tyre_road.h#L55)
- [`tyre::Road::from(uint16_t v)`](../../GT5/src/gt5_tyre_road.h#L62)
- [`tyre::Road::to(float v)`](../../GT5/src/gt5_tyre_road.h#L63)
- [`tyre::Road::key(float x, float y, float z)`](../../GT5/src/gt5_tyre_road.h#L65): 14 bits across, 14 along, 4 for the height in steps of 5 m (a bridge over the road under it). Two places 8 km apart are one: no track is that wide.
- [`tyre::Road::mix(uint32_t k)`](../../GT5/src/gt5_tyre_road.h#L72)
- [`tyre::Road::find(uint32_t k)`](../../GT5/src/gt5_tyre_road.h#L73)
- [`tyre::Road::make(uint32_t k)`](../../GT5/src/gt5_tyre_road.h#L83)
- [`tyre::Road::noise()`](../../GT5/src/gt5_tyre_road.h#L97)

## gt5_tyres.cpp

[GT5/src/gt5\_tyres.cpp](../../GT5/src/gt5_tyres.cpp), 531 lines, tried by [test\_tyres.cpp](../../GT5/linux/test_tyres.cpp)

GT5\_TYRES=1 (off as it comes): the tyres live. They heat up and cool down, have a window they work best in, wear by the work they do, get flat where they stood, pick up marbles beside the line, and the road takes rubber as the race goes on. For the player and the others alike. What a tyre goes through is in gt5\_tyre\_model.h, the road in gt5\_tyre\_road.h; this file joins both to the game. And with PS3\_WHEEL\_FEEL=tyres it tells the wheel how the front tyres are (runtime: libs/hardware/wheel\_feel.h), whether GT5\_TYRES is on or not.

Settings: `GT5_LAN`, `GT5_TYRES`, `GT5_TYRE_WEAR`

In the log: `[tyres]`

- [`guest_ok(uint32_t ea)`](../../GT5/src/gt5_tyres.cpp#L52)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_tyres.cpp#L53)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_tyres.cpp#L54)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_tyres.cpp#L55)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_tyres.cpp#L56)
- [`in(float v, float lo, float hi)`](../../GT5/src/gt5_tyres.cpp#L57)
- [`now_ms()`](../../GT5/src/gt5_tyres.cpp#L58)
- [`sound_add(float* stereo, unsigned frames)`](../../GT5/src/gt5_tyres.cpp#L110)
- [`wheel_at(uint32_t p, int i)`](../../GT5/src/gt5_tyres.cpp#L117)
- [`tyre_of(uint32_t s, int i, uint32_t surface, bool* road)`](../../GT5/src/gt5_tyres.cpp#L120): The tyre on a wheel, on the surface it stands on: its block in the car's specification, and whether that surface is a road.
- [`peak_of(uint32_t t)`](../../GT5/src/gt5_tyres.cpp#L128): The slip angle its side force is highest at (the curve of the block: a count, x and y).
- [`slot_of(uint32_t p, bool make)`](../../GT5/src/gt5_tyres.cpp#L141)
- [`usual_of(Slot& c, uint32_t s)`](../../GT5/src/gt5_tyres.cpp#L157): The newtons on a wheel at rest: half of what the game keeps for its axle.
- [`played_back(uint32_t p)`](../../GT5/src/gt5_tyres.cpp#L165)
- [`race_wears(uint32_t p)`](../../GT5/src/gt5_tyres.cpp#L166): P+8 has 64 bits; the game looks at the low word
- [`new_tyre(Slot& c, uint32_t s, int i, float outside)`](../../GT5/src/gt5_tyres.cpp#L168)
- [`starts_over()`](../../GT5/src/gt5_tyres.cpp#L183): Every car that drives got new tyres in the same moment: the race starts over, on a road without the rubber of the last one.
- [`show(const Slot& c)`](../../GT5/src/gt5_tyres.cpp#L194)
- [`flat_spots(const Slot& c, const float* turns, float speed)`](../../GT5/src/gt5_tyres.cpp#L208): The player's flat spots: a shake for the controller and a rhythm to hear.
- [`step(Slot& c, uint32_t ctx, uint32_t p, uint32_t s)`](../../GT5/src/gt5_tyres.cpp#L230): A step of one car's tyres, after the game's own.
- [`at_the_wheel(uint32_t p)`](../../GT5/src/gt5_tyres.cpp#L310): Whether this car is the one the wheel turns: the player's by gt5\_telemetry.cpp; where it can't tell, the first one that is driven with a wheel, until that one is gone for half a second.
- [`feel(const Slot* c, uint32_t p, uint32_t s)`](../../GT5/src/gt5_tyres.cpp#L323): The front tyres for the steering force (PS3\_WHEEL\_FEEL=tyres): the car somebody drives with a wheel.
- [`follow()`](../../GT5/src/gt5_tyres.cpp#L353)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_tyres.cpp#L365)
- [`keep(void* to)`](../../GT5/src/gt5_tyres.cpp#L374)
- [`put_back(const void* from)`](../../GT5/src/gt5_tyres.cpp#L385)
- [`moves(void* kept, uint32_t (*to)(uint32_t))`](../../GT5/src/gt5_tyres.cpp#L393): A saved race goes on in another session (gt5\_racesave.cpp), where its cars lie elsewhere.
- [`grip_done(uint32_t ctx)`](../../GT5/src/gt5_tyres.cpp#L401): The grip set-up of a car is done.
- [`step_done(uint32_t ctx)`](../../GT5/src/gt5_tyres.cpp#L425): The game's own step of temperature and wear is done for this car.
- [`gt5_hook_tyre_grip(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_tyres.cpp#L454): r3: the car's step context.
- [`gt5_hook_tyre_step(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_tyres.cpp#L460)
- [`gt5_tyres_race_enter(ppu_context* ctx)`](../../GT5/src/gt5_tyres.cpp#L468): A car is about to enter a race (gt5\_racecars.cpp; r3 = Organizer::Impl): whether this race takes them (gt5\_grip.cpp has the fields).
- [`gt5_tyres_found(void)`](../../GT5/src/gt5_tyres.cpp#L494)
- [`gt5_tyrefeel_found(void)`](../../GT5/src/gt5_tyres.cpp#L500)
- [`gt5_tyres_wanted(void)`](../../GT5/src/gt5_tyres.cpp#L501)
- [`gt5_tyres_now(void)`](../../GT5/src/gt5_tyres.cpp#L502)
- [`gt5_tyres_take(uint32_t phys)`](../../GT5/src/gt5_tyres.cpp#L503)
- [`gt5_tyres_read(Gt5TyreShow* out)`](../../GT5/src/gt5_tyres.cpp#L508)
- [`gt5_tyres_shake(void)`](../../GT5/src/gt5_tyres.cpp#L516)
- [`gt5_tyres_start(void)`](../../GT5/src/gt5_tyres.cpp#L521)

## gt5_tyres.h

[GT5/src/gt5\_tyres.h](../../GT5/src/gt5_tyres.h), 31 lines, tried by [test\_tyres.cpp](../../GT5/linux/test_tyres.cpp)

GT5\_TYRES=1: tyres that heat up, wear, lock flat and pick up marbles, on a road that gets rubber. See gt5\_tyres.cpp.

## gt5_unpack.cpp

[GT5/src/gt5\_unpack.cpp](../../GT5/src/gt5_unpack.cpp), 133 lines, tried by [test\_unpack.cpp](../../GT5/linux/test_unpack.cpp)

The game's packed files and textures, unpacked by the PC at once.

Settings: `GT5_UNPACK`

In the log: `[unpack]`

- [`rd(uint32_t ea)`](../../GT5/src/gt5_unpack.cpp#L36)
- [`le(const uint8_t* p)`](../../GT5/src/gt5_unpack.cpp#L37)
- [`room(uint32_t ea, uint64_t n)`](../../GT5/src/gt5_unpack.cpp#L39): The game's own memory and the card's; never the runtime's or an SPU's.
- [`now_s()`](../../GT5/src/gt5_unpack.cpp#L41)
- [`batch(double t)`](../../GT5/src/gt5_unpack.cpp#L48): the one before is over: a line about it
- [`on()`](../../GT5/src/gt5_unpack.cpp#L60)
- [`unpack(uint32_t src, uint64_t n, uint32_t dst, uint64_t size, bool header)`](../../GT5/src/gt5_unpack.cpp#L64): src: n bytes at most. size: the room there is, 0 = as much as the header says. A header's size has to come out exactly; without one the stream's own end is the proof. False: nothing is known about dst then.
- [`start(ppu_context* ctx, uint32_t block_at)`](../../GT5/src/gt5_unpack.cpp#L95): r3 the job (its block is at block\_at behind the pointer at +4, and at +4 of that stands where its word is: 0xFFFDFAAC while it runs), r4 where to, r5 the room there
- [`gt5_pre_unpack_start(ppu_context* ctx)`](../../GT5/src/gt5_unpack.cpp#L115): 1.00 and 2.01; 2.11 and 2.17.
- [`gt5_hook_unpack_start(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_unpack.cpp#L116)
- [`gt5_pre_unpack_start_2(ppu_context* ctx)`](../../GT5/src/gt5_unpack.cpp#L117)
- [`gt5_hook_unpack_start_2(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_unpack.cpp#L118)
- [`gt5_pre_unpack_file(ppu_context* ctx)`](../../GT5/src/gt5_unpack.cpp#L121): r3 the routine's own notes (nothing but its first word is looked at when it is let go), r4 where to, r5 the packed bytes, r6 1 = with the header. How many packed bytes there are it doesn't say: they end by themselves.
- [`gt5_hook_unpack_file(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_unpack.cpp#L132)

## gt5_volread.cpp

[GT5/src/gt5\_volread.cpp](../../GT5/src/gt5_volread.cpp), 1720 lines, tried by [test\_volread.cpp](../../GT5/linux/test_volread.cpp)

Volume reader: finds the shader programs in the game's files before the game draws them, by reading the game's model files with the game's OWN file code. Nothing of the volume's format, key or index is known here: the game's code lists, opens, decrypts and unpacks; this only asks it to, and hands the unpacked bytes to the shader side (libs/video/rsx\_shader\_prep.inc): - \[found\] every program of every shader container in them, by the containers' own structure, with no list (rsx\_shader\_prep\_take\_shds, libs/video/rsx\_shader\_found.inc): kept in \<prep dir\>\\found.bin, made by gt5.exe --prepare-shaders before the next start; - the listed programs (a shipped list), when the lists name programs not known yet (GT5\_VOLREAD=1 only).

In the log: `[carstats]`, `[collect]`, `[land]`, `[lists]`, `[livery]`, `[shader-prep]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L140)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_volread.cpp#L141)
- [`rd64(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L142)
- [`galloc(uint32_t n)`](../../GT5/src/gt5_volread.cpp#L143)
- [`gfree(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L144)
- [`now_s()`](../../GT5/src/gt5_volread.cpp#L146)
- [`nap(unsigned ms)`](../../GT5/src/gt5_volread.cpp#L147)
- [`simm(uint32_t w)`](../../GT5/src/gt5_volread.cpp#L163)
- [`bl_target(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L166): The function a bl at ea calls, through a cross-TOC stub (std r2,40(r1); addis; addi; b) if it is one.
- [`bl_raw(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L181): The branch's own target (the stub itself when it goes through one).
- [`bl_toc_delta(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L188): The TOC change of a call: 0 for a direct one, the stub's addis/addi sum for one through a cross-TOC stub.
- [`collect_sites()`](../../GT5/src/gt5_volread.cpp#L200)
- [`func_of(uint32_t ea)`](../../GT5/src/gt5_volread.cpp#L221): The lifted function holding ea (0 if none).
- [`stores_code(uint32_t a, uint32_t b, int32_t code)`](../../GT5/src/gt5_volread.cpp#L228): Exactly one 'li rK,code; stw rK,0x84(r3)' in \[a, b) and no other store to +0x84 of r3.
- [`cmp_r3_zero(uint32_t a, uint32_t b)`](../../GT5/src/gt5_volread.cpp#L245)
- [`stores_at_r3(uint32_t fn, uint32_t toc, uint32_t value)`](../../GT5/src/gt5_volread.cpp#L252): The first 64 instructions of fn store `value` at 0(r3): lwz rT,d(r2) (toc), lis / addi / ori tracked.
- [`descriptor_toc(uint32_t code)`](../../GT5/src/gt5_volread.cpp#L273): The descriptors {code, toc} of a function in the data (toc 4-aligned in the image's upper half): 0 if none or they do not agree.
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_volread.cpp#L288): The vtable (the word holding the type information; its slots follow) of the class with this type name; 0 unless exactly one.
- [`find_vtable(const char* name, int* count)`](../../GT5/src/gt5_volread.cpp#L294)
- [`find_fail(const char* what)`](../../GT5/src/gt5_volread.cpp#L318)
- [`find_functions()`](../../GT5/src/gt5_volread.cpp#L325)
- [`submit_wrap(ppu_context* ctx)`](../../GT5/src/gt5_volread.cpp#L451)
- [`wrap_submit()`](../../GT5/src/gt5_volread.cpp#L462)
- [`call(uint32_t code, uint64_t a0 = 0, uint64_t a1 = 0, uint64_t a2 = 0, uint64_t a3 = 0, ...)`](../../GT5/src/gt5_volread.cpp#L478)
- [`reader_object(uint32_t obj)`](../../GT5/src/gt5_volread.cpp#L527)
- [`open_wrap(ppu_context* ctx)`](../../GT5/src/gt5_volread.cpp#L531)
- [`install_wrap(ppu_context* ctx)`](../../GT5/src/gt5_volread.cpp#L545)
- [`has_vcall(uint32_t code, uint32_t off)`](../../GT5/src/gt5_volread.cpp#L560): A virtual call through vtable offset off (lwz rX, off(rY); ... bctrl) in the first 2 KB of code.
- [`find_install_hooks()`](../../GT5/src/gt5_volread.cpp#L570)
- [`wrap_install_hooks()`](../../GT5/src/gt5_volread.cpp#L605)
- [`put_path(const std::string& p)`](../../GT5/src/gt5_volread.cpp#L613)
- [`list_dir(const std::string& dir, std::vector<Ent>& out)`](../../GT5/src/gt5_volread.cpp#L624): One directory as the game lists it: 0 = listed, else the request's status (4: the volume's index is not read yet), -1 = not opened.
- [`ends_with(const std::string& s, const char* e)`](../../GT5/src/gt5_volread.cpp#L667)
- [`file_stat(const std::filesystem::path& p, unsigned long long* len, unsigned long long* ft)`](../../GT5/src/gt5_volread.cpp#L674): A file's size and the time of its last change, as Windows counts it on every system (100 ns since 1601, UTC). false: none, or a folder.
- [`files_line()`](../../GT5/src/gt5_volread.cpp#L695): "files \<EBOOT.elf size\> \<its time\> \<GT.VOL size\> \<its time\> \<mods\>", in the GT5 folder (the current one)
- [`collect_exit(int code)`](../../GT5/src/gt5_volread.cpp#L738): The whole process ends here (the game's threads with it): stderr and stdout are unbuffered, the store and the done-list are written as they go.
- [`game_reading()`](../../GT5/src/gt5_volread.cpp#L749): The game using its file layer right now (its own loads go first; play only). With the request wrapper: a request of the game's
- [`read_file(const std::string& path, const Ent& e)`](../../GT5/src/gt5_volread.cpp#L775)
- [`player_driving()`](../../GT5/src/gt5_volread.cpp#L829): A player driving: a race engine drives a car and is not paused (cellPad\_race\_pause\_state() == 0) AND the controller or the keys were used within the last 3 s (play only, GT5\_VOLREAD=1).
- [`fnv64(const std::string& s)`](../../GT5/src/gt5_volread.cpp#L837)
- [`collect_head()`](../../GT5/src/gt5_volread.cpp#L843)
- [`write_collected(const char* what)`](../../GT5/src/gt5_volread.cpp#L850): collected.txt: the head, the files line, and what the pass did (for the log reader). Written last.
- [`delete_tree(const std::string& dir)`](../../GT5/src/gt5_volread.cpp#L859)
- [`collect_progress(size_t done, size_t total, bool force)`](../../GT5/src/gt5_volread.cpp#L881): "GT5\_FILES \<done\> \<total\>" on stdout: the launcher's / installer's / update window's progress bar.
- [`reader_thread(ppu_context* ctx)`](../../GT5/src/gt5_volread.cpp#L891)
- [`starter(LPVOID)`](../../GT5/src/gt5_volread.cpp#L1118): The guest reader thread, once the runtime runs guest threads (the shader-prep thread has read its lists by then).
- [`Done::say()`](../../GT5/src/gt5_volread.cpp#L1173)
- [`Done::wait(unsigned ms)`](../../GT5/src/gt5_volread.cpp#L1174): \~0: as long as it takes
- [`db_load(const std::string& path, const Ent& e, uint32_t cap, uint32_t* data, uint32_t* size)`](../../GT5/src/gt5_volread.cpp#L1184)
- [`specdb_files()`](../../GT5/src/gt5_volread.cpp#L1211): Every file of the database, handed to s\_db\_got. nullptr, or why nothing was read.
- [`pictures_there(const char* from)`](../../GT5/src/gt5_volread.cpp#L1255)
- [`pictures_wait(double* last)`](../../GT5/src/gt5_volread.cpp#L1263): In play: the game's own loads and a player who drives go first. A race on screen counts too: where the game's pause isn't known the player can't be told to drive.
- [`event_names()`](../../GT5/src/gt5_volread.cpp#L1278): The names of the A-Spec events as the game shows them, in the launcher's languages: "\<event file\>\\t\<name\>\\t..." a line, the first line the languages. They stand in the career's text files (one a language)
- [`write_pictures()`](../../GT5/src/gt5_volread.cpp#L1321)
- [`land_path(const LandFile& l)`](../../GT5/src/gt5_volread.cpp#L1371)
- [`lands_there()`](../../GT5/src/gt5_volread.cpp#L1373)
- [`write_lands()`](../../GT5/src/gt5_volread.cpp#L1379)
- [`write_cars(const char* which)`](../../GT5/src/gt5_volread.cpp#L1432): \[livery\] The models of these cars. nullptr, or why none could be read.
- [`launcher_first(const char* why)`](../../GT5/src/gt5_volread.cpp#L1502): Before the database: the pass that wants these models only ends here. why: what is missing already, or nullptr.
- [`launcher_after(const char* why)`](../../GT5/src/gt5_volread.cpp#L1512): After it: the pictures and the lands, and the end of the pass without a window.
- [`pictures_there(const char*)`](../../GT5/src/gt5_volread.cpp#L1521): nothing asks for them here: they are never missing
- [`launcher_first(const char*)`](../../GT5/src/gt5_volread.cpp#L1522)
- [`launcher_after(const char*)`](../../GT5/src/gt5_volread.cpp#L1523)
- [`specdb_thread(ppu_context* ctx)`](../../GT5/src/gt5_volread.cpp#L1526)
- [`specdb_read(void (*got)(const char*, const unsigned char*, unsigned), unsigned wait_ms)`](../../GT5/src/gt5_volread.cpp#L1553): 0: read (or still being read after wait\_ms: the rest arrives as it is read); below 0: not read this session.
- [`collect_watchdog(LPVOID)`](../../GT5/src/gt5_volread.cpp#L1591): The collect pass's clock: whatever happens in the game, the pass ends.
- [`collect_loaded()`](../../GT5/src/gt5_volread.cpp#L1600): The collect pass, at load (the game's code has not run yet).
- [`volread_loaded()`](../../GT5/src/gt5_volread.cpp#L1649)
- [`volread_loaded()`](../../GT5/src/gt5_volread.cpp#L1667)
- [`gt5_volread_specdb_more(int on)`](../../GT5/src/gt5_volread.cpp#L1681): gt5\_carstats.cpp: the car database's files (see specdb\_read).
- [`gt5_volread_pictures_there(const char* from)`](../../GT5/src/gt5_volread.cpp#L1683): \[lists\] mods\\pictures.pak is there and made from these game files (from: gt5\_volread\_files\_line's; "" any).
- [`gt5_volread_specdb(void (*got)(const char*, const unsigned char*, unsigned), unsigned wait_ms)`](../../GT5/src/gt5_volread.cpp#L1685)
- [`gt5_volread_files_line(char* out, size_t cap)`](../../GT5/src/gt5_volread.cpp#L1693): \[carlist\] gt5\_carstats.cpp: which game files the car database comes from, as files\_line() gives them
- [`gt5_volread_same_files(const char* line)`](../../GT5/src/gt5_volread.cpp#L1708): \[livery\] gt5\_modfiles.cpp: what was made from the game files of this line fits this game. 1 also where nothing can be told. On Windows it is the line itself.

## gt5_wet.cpp

[GT5/src/gt5\_wet.cpp](../../GT5/src/gt5_wet.cpp), 491 lines, tried by [test\_wet.cpp](../../GT5/linux/test_wet.cpp)

"Wet road" (GT5\_WET, on unless 0): rain leaves a wet road, puddles, a drying line and a grey sky on every track

GT5 works out how much water lies on the road on every track, for the tyres: on the driven line and beside it, by the rain, the air and the cars. To be seen it is only on the few tracks that were built wet. With GT5\_RAIN it rains on the others too, onto a road that looked dry. Here the game's own numbers become what is seen; nothing is worked out a second time, and nothing goes back: grip, lap times, replays and other players are as they were.

Settings: `GT5_WET`

In the log: `[wet]`

- [`now_us()`](../../GT5/src/gt5_wet.cpp#L51)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_wet.cpp#L52)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_wet.cpp#L53)
- [`wrf(uint32_t a, float v)`](../../GT5/src/gt5_wet.cpp#L54)
- [`guest(uint64_t a)`](../../GT5/src/gt5_wet.cpp#L55)
- [`sane(float v, float lo, float hi)`](../../GT5/src/gt5_wet.cpp#L56)
- [`test_weather(Weather* w)`](../../GT5/src/gt5_wet.cpp#L72): Testers: GT5\_WET\_TEST=\<line\>,\<beside it\>,\<rain 0..12\>,\<clouds 0..1\>: this much whatever the game says. To be seen only.
- [`weather_numbers(uint32_t w, bool* recorded = nullptr)`](../../GT5/src/gt5_wet.cpp#L81): The weather hands out eight numbers by the last but one of its methods: the race's own weather keeps them in itself, a replay's in what was recorded.
- [`Seen::operator==(const Seen& o)`](../../GT5/src/gt5_wet.cpp#L107)
- [`take_ground(uint32_t run)`](../../GT5/src/gt5_wet.cpp#L118)
- [`dump(const std::vector<uint8_t>& m)`](../../GT5/src/gt5_wet.cpp#L160): Testers: GT5\_WET\_DUMP=1: wet\_map.ppm in the port's folder, the map as it is (red low ground, green the line, blue hard ground).
- [`map_thread()`](../../GT5/src/gt5_wet.cpp#L171)
- [`arm()`](../../GT5/src/gt5_wet.cpp#L244)
- [`nothing()`](../../GT5/src/gt5_wet.cpp#L264)
- [`tell_log(const Water& w, const Weather& g)`](../../GT5/src/gt5_wet.cpp#L275)
- [`setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_wet.cpp#L287)
- [`loaded()`](../../GT5/src/gt5_wet.cpp#L293)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_wet.cpp#L299)
- [`gt5_wet_found(void)`](../../GT5/src/gt5_wet.cpp#L308)
- [`gt5_wet_wanted(void)`](../../GT5/src/gt5_wet.cpp#L310): gt5\_carlod.cpp, gt5\_freecam.cpp: the track's per-view call and the camera are needed.
- [`gt5_wet_line(void)`](../../GT5/src/gt5_wet.cpp#L314)
- [`gt5_wet_race(int may_rain, float water)`](../../GT5/src/gt5_wet.cpp#L317): gt5\_rain.cpp: a race starts, and this is whether it may rain in it.
- [`gt5_wet_course(uint32_t param, uint32_t lod, float* cover)`](../../GT5/src/gt5_wet.cpp#L330): gt5\_daylight.cpp, before every view of the track is prepared, on the thread that draws: 0 = the road stays as it is, 1 = it is wet here, or may be soon. \*cover: the clouds, 0..1.
- [`gt5_wet_camera(float x, float z)`](../../GT5/src/gt5_wet.cpp#L378): gt5\_daylight.cpp: the race view's camera, where it stands on the map.
- [`gt5_wet_frame(void)`](../../GT5/src/gt5_wet.cpp#L392): Once a picture on the window's thread. 1: whether the track's per-view call is needed has changed.
- [`gt5_wet_second(int race, float full, float card)`](../../GT5/src/gt5_wet.cpp#L410): gt5\_extradetail.cpp, once a second in a race, as gt5\_daylight\_second(): a card that can't keep up draws the water more plainly from the next track on.
- [`gt5_pre_road_water(ppu_context* ctx)`](../../GT5/src/gt5_wet.cpp#L422): wrap:road\_water: r3 the water (a word that leads to it: line, its warmth, beside it, its warmth), r4 the weather, f1 seconds.
- [`gt5_hook_road_water(ppu_context*, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_wet.cpp#L437)
- [`gt5_hook_ground_search(ppu_context*, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_wet.cpp#L481): hook:ground\_search: r3 the searcher (+4 the track's ground), r4 where (x, y up, z).

## gt5_wet_rule.h

[GT5/src/gt5\_wet\_rule.h](../../GT5/src/gt5_wet_rule.h), 357 lines

"Wet road" (GT5\_WET): the parts without a game around them. gt5\_wet.cpp uses them, linux/test\_wet.cpp checks them. The look itself is in the runtime's libs/video/rsx\_wet.h.

Water from the game's own water and weather to what is shown: how wet the line and the rest look, how full the puddles are, how many clouds there are Ground from the triangles the wheels roll on to where water would stand: a square a metre, worked out in tiles of 64 Line where the wheels have rolled, all race

- [`gt5wet::clamp01(float v)`](../../GT5/src/gt5_wet_rule.h#L21)
- [`gt5wet::Water::look(float w)`](../../GT5/src/gt5_wet_rule.h#L41): A quarter of the most water there can be already looks wet; the last half makes hardly a difference.
- [`gt5wet::Water::step(const Weather& w, float dt, bool may_rain)`](../../GT5/src/gt5_wet_rule.h#L45): dt: seconds of the race. may\_rain: this race has weather, the sky may show it before the first drop. true: it began anew (another race, a restart).
- [`gt5wet::be32(const uint8_t* p)`](../../GT5/src/gt5_wet_rule.h#L85)
- [`gt5wet::bef(const uint8_t* p)`](../../GT5/src/gt5_wet_rule.h#L86)
- [`gt5wet::hard_of(uint32_t kind)`](../../GT5/src/gt5_wet_rule.h#L90): The game's kinds of ground: 0 tarmac, 1 kerb, 2 green, 3 sand, 4 gravel, 5 dirt, 6 water, 7 stone, 8 wood, 9 pavement, 10-12 kerbs, 13 pebbles, 14 beach, 15 snow.
- [`gt5wet::mesh_of(const uint8_t* pt, size_t npt, const uint8_t* tr, size_t ntr, const uint32_t kind[256], ...)`](../../GT5/src/gt5_wet_rule.h#L98): As they lie in the game's memory: points of 12 bytes, triangles of 16 (the first three words' upper 24 bits are its points, the lowest byte of the first its surface). Triangles that can't be are left out
- [`gt5wet::tile_at(float v)`](../../GT5/src/gt5_wet_rule.h#L128)
- [`gt5wet::wrap(int v, int n)`](../../GT5/src/gt5_wet_rule.h#L129)
- [`gt5wet::key_of(int tx, int tz)`](../../GT5/src/gt5_wet_rule.h#L130)
- [`gt5wet::Ground::take(std::vector<Point>&& p, std::vector<Tri>&& t)`](../../GT5/src/gt5_wet_rule.h#L135)
- [`gt5wet::Ground::clear()`](../../GT5/src/gt5_wet_rule.h#L150)
- [`gt5wet::Ground::known()`](../../GT5/src/gt5_wet_rule.h#L151)
- [`gt5wet::Ground::triangles()`](../../GT5/src/gt5_wet_rule.h#L152)
- [`gt5wet::Ground::tiles()`](../../GT5/src/gt5_wet_rule.h#L153)
- [`gt5wet::Ground::middle()`](../../GT5/src/gt5_wet_rule.h#L154)
- [`gt5wet::Ground::spread()`](../../GT5/src/gt5_wet_rule.h#L155)
- [`gt5wet::Ground::tile(int tx, int tz)`](../../GT5/src/gt5_wet_rule.h#L157)
- [`gt5wet::Ground::heights(int tx, int tz, Work* w)`](../../GT5/src/gt5_wet_rule.h#L174): Heights at the middles of the squares; the highest where two roads cross.
- [`gt5wet::Ground::hollow(const Work& w, int x, int z)`](../../GT5/src/gt5_wet_rule.h#L202): How much the ground is a hollow here, in centimetres, less what runs off a slope. kNone: no ground, or only its rim.
- [`gt5wet::Ground::learn()`](../../GT5/src/gt5_wet_rule.h#L227): On every course the lowest seventh of its hard ground gets the same number, so none is all puddles and none has none. But a centimetre and a half is a puddle anywhere.
- [`gt5wet::Ground::make(int tx, int tz, Tile* t)`](../../GT5/src/gt5_wet_rule.h#L249)
- [`gt5wet::Line::Line()`](../../GT5/src/gt5_wet_rule.h#L281)
- [`gt5wet::Line::clear()`](../../GT5/src/gt5_wet_rule.h#L283)
- [`gt5wet::Line::rolled()`](../../GT5/src/gt5_wet_rule.h#L284)
- [`gt5wet::Line::wheel(float x, float z, double now)`](../../GT5/src/gt5_wet_rule.h#L288): A wheel is here, now (seconds, any clock). It counts once for the half metre it is on, however often it is asked for there: a car that stands dries nothing.
- [`gt5wet::Line::tile(int tx, int tz)`](../../GT5/src/gt5_wet_rule.h#L306)
- [`gt5wet::Line::add(int x, int z, int v)`](../../GT5/src/gt5_wet_rule.h#L317)
- [`gt5wet::middle_for(float v)`](../../GT5/src/gt5_wet_rule.h#L334): The middle of the map for a camera at v: on a tile's edge, so that whole tiles come and go.
- [`gt5wet::fill_map(uint8_t* m, int mx, int mz, Ground* g, const Line& l)`](../../GT5/src/gt5_wet_rule.h#L337): Three of the four bytes of every square of the map round (mx, mz); the fourth, the noise, stays.
