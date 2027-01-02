# Races, career and what mods change

Cars' numbers, events, the career, replays, ghosts, saves, mods' files. 42 files, 876 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_carahead.cpp](#gt5_caraheadcpp) | A ring for each picture's car jobs, and car jobs of the next picture while this one is still being drawn. |
| [gt5\_career.cpp](#gt5_careercpp) | The career races: rivals to beat one after the other, a run of ten races with one car, the Nurburgring in traffic, the races of a season ... |
| [gt5\_career.h](#gt5_careerh) | The career races (gt5\_career.cpp): which race is next, what a race's mark says, when a race began and how it ended. |
| [gt5\_carstats.cpp](#gt5_carstatscpp) | Car stats: the "cars" part of GT5/mods/\<name\>/mod.json changes a car's numbers in the game's car database (the SpecDB, /specdb/\<folder\> in the game's volume) ... |
| [gt5\_courselive.cpp](#gt5_courselivecpp) | The player's Course Maker track, changed while the game runs (29 Dec 2026). |
| [gt5\_courselive.h](#gt5_courseliveh) | A Course Maker road as GT5's own file has it, read and checked before the game gets to see it, and where on it a car is. Plain arithmetic, no game |
| [gt5\_courseroom.cpp](#gt5_courseroomcpp) | A track is loaded again: the new one isn't begun before the old one has left the memory (23 Dec 2026). |
| [gt5\_endurance.cpp](#gt5_endurancecpp) | Shorter endurance races: GT5\_ENDURANCE=\<minutes\> is the longest an endurance race of the career (A-Spec and B-Spec) may last; not set = the game's own length. |
| [gt5\_ghostlap.h](#gt5_ghostlaph) | A ghost lap as "Race the ghosts" uses it (gt5\_ghostrace.cpp): read from a lap file, asked for its place at a lap time, compared with where the player is. |
| [gt5\_ghostrace.cpp](#gt5_ghostracecpp) | "Race the ghosts" (GT5\_GHOST\_RACE=1): up to seven ghost laps drive along with the player. |
| [gt5\_ghostrace.h](#gt5_ghostraceh) | "Race the ghosts" (GT5\_GHOST\_RACE): up to seven ghost laps at once on the track the player drives. |
| [gt5\_lobbycar.cpp](#gt5_lobbycarcpp) | A car for the lobby when the save has no current car |
| [gt5\_moddata.cpp](#gt5_moddatacpp) | Data mods: the "data" part of GT5/mods/\<name\>/mod.json, written into the game's memory once the EBOOT is loaded and before any game code runs, the way RPCS3 ... |
| [gt5\_modevents.cpp](#gt5_modeventscpp) | Event changes: a mod's "events" part changes numbers in the game's event files as the game loads them |
| [gt5\_modfiles.cpp](#gt5_modfilescpp) | Mod files: GT5/mods/\<name\>/files/\<path\> is handed to the game in place of the file of that path in the game's own volume, as the game reads it. |
| [gt5\_modjson.h](#gt5_modjsonh) | What the mods in GT5/mods share at run time: a small JSON reader for mod.json (written by our scripts or by hand), reading a file whole, hex bytes, whether a ... |
| [gt5\_newrace.h](#gt5_newraceh) | Whether the race the player drives is another one than a moment ago, or this one from the start. Told from the lap and its clock, looked at with every update |
| [gt5\_onemake.cpp](#gt5_onemakecpp) | One Make Race left off where it cannot work: Arcade \> Time Trial / Drift Trial with the One Make Race box ticked (a player's report on Europe 2.11 + Master ... |
| [gt5\_owncar.cpp](#gt5_owncarcpp) | Cars of the player's own: a folder in GT5\\mods with a car.txt is a car of the game, beside the game's. |
| [gt5\_owncar.h](#gt5_owncarh) | A car of the player's own as a car of the game: the rules, without the game (gt5\_owncar.cpp has the game's side). |
| [gt5\_owncar\_pic.h](#gt5_owncar_pich) | The small pictures of an own car (gt5\_owncar.cpp): a PNG made into a picture of the game. |
| [gt5\_owncar\_save.h](#gt5_owncar_saveh) | Own cars (gt5\_owncar.h) and the save: on the disk an own car is always its donor. |
| [gt5\_pspcars.cpp](#gt5_pspcarscpp) | GT5\_PSP\_CARS: how many of the PSP's cars Arcade Mode takes. Not set: the game's own 50. |
| [gt5\_racecars.cpp](#gt5_racecarscpp) | Race size (detail\\race\\NOTES.md item 1): PS3\_RACE\_CARS=N (2..16) gives races at most N cars, for slow PCs. Written from the game's code and event files alone |
| [gt5\_raceroom.cpp](#gt5_raceroomcpp) | A race's share of the memory (23 Dec 2026). |
| [gt5\_racerules.h](#gt5_racerulesh) | The rules mods bring along for a race (mods/\<name\>/rules.txt), as the rest of the port sees them: gt5\_rules.cpp. |
| [gt5\_racesave.cpp](#gt5_racesavecpp) | GT5\_RACE\_SAVE=1 (off by default): put a race aside in the middle of it, and go on with it another day. |
| [gt5\_racesave.h](#gt5_racesaveh) | A race put aside and taken up again another day (GT5\_RACE\_SAVE, gt5\_racesave.cpp), for the rest of the port. |
| [gt5\_racesave\_core.h](#gt5_racesave_coreh) | A race put aside in a file and taken up again in another session (GT5\_RACE\_SAVE). Nothing of the game in it |
| [gt5\_replay\_read.h](#gt5_replay_readh) | The cars' way in a replay file of the game (an opened file that starts with "RPLY"), read outside the game. |
| [gt5\_replayend.cpp](#gt5_replayendcpp) | A replay whose recording can't be read any further. |
| [gt5\_replayend.h](#gt5_replayendh) | The replay that plays, as its own step sees it (gt5\_replayend.cpp). Asked on the race's thread; used by gt5\_director.cpp. |
| [gt5\_rival\_track.h](#gt5_rival_trackh) | The road as an own driver needs it (gt5\_rival.cpp): the line the game gives its drivers, how far the road goes to both sides of it, a line of our own between ... |
| [gt5\_savever.cpp](#gt5_savevercpp) | A save from a later version of the game than the 1.00 code that runs it (Day\_dreamer1217, Discord \#bug-reports, 11 Dec 2026). |
| [gt5\_showcar.cpp](#gt5_showcarcpp) | A car on show in the menus comes to life: the right trigger starts its engine and revs it, and its lamps are on while it runs (pop-up headlights come up by ... |
| [gt5\_showcar.h](#gt5_showcarh) | The car on show in the menus: its engine and its lamps (gt5\_showcar.cpp). |
| [gt5\_skin\_model.h](#gt5_skin_modelh) | The small pictures of a car from the older games, out of its model file (MDL3) as it lies on the disc |
| [gt5\_skincar.cpp](#gt5_skincarcpp) | Sharper pictures for the cars that came from the older games ("standard" cars), made on this PC from the car the game has just loaded. |
| [gt5\_skincar.h](#gt5_skincarh) | What a PC gets of the sharper pictures (gt5\_skincar.cpp), as a plain function a test can ask alone. |
| [gt5\_timeline.cpp](#gt5_timelinecpp) | A few frames of a slow race, step by step, in the log. |
| [gt5\_timeline.h](#gt5_timelineh) | gt5\_busy.cpp's question to gt5\_timeline.cpp. |
| [gt5\_tyre\_model.h](#gt5_tyre_modelh) | What a tyre goes through (GT5\_TYRES, gt5\_tyres.cpp): heat, pressure, wear, flat spots, marbles. |

## gt5_carahead.cpp

[GT5/src/gt5\_carahead.cpp](../../GT5/src/gt5_carahead.cpp), 631 lines, tried by [test\_carahead.c](../../GT5/linux/test_carahead.c)

A ring for each picture's car jobs, and car jobs of the next picture while this one is still being drawn.

The car jobs' list ("GPUSyncArray") exists twice, one for each of two pictures in turn. The game puts waits into it (2.xx) or waits itself before it starts it (1.00): nearly nothing of picture N runs before N-1 is drawn. Two reasons: both pictures write into the same 4 MB of output rings, and between the car jobs stand 15 to 60 small ones that change things in place which the drawing of N-1 still reads (constants inside the shaders, textures, commands). A car job itself writes three things only: its part of a ring, its ring's record, and the place left for it in its own picture's commands.

Settings: `GT5_CAR_AHEAD`

In the log: `[car-ahead]`

- [`be16(uint32_t a)`](../../GT5/src/gt5_carahead.cpp#L69)
- [`be32(uint32_t a)`](../../GT5/src/gt5_carahead.cpp#L70)
- [`be64(uint32_t a)`](../../GT5/src/gt5_carahead.cpp#L71)
- [`put16(uint32_t a, uint32_t v)`](../../GT5/src/gt5_carahead.cpp#L72)
- [`put32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_carahead.cpp#L73)
- [`guest(uint32_t a)`](../../GT5/src/gt5_carahead.cpp#L75)
- [`read_mode()`](../../GT5/src/gt5_carahead.cpp#L77)
- [`mode()`](../../GT5/src/gt5_carahead.cpp#L84)
- [`record(uint32_t a, uint32_t w)`](../../GT5/src/gt5_carahead.cpp#L97)
- [`has_room(const Rec& c)`](../../GT5/src/gt5_carahead.cpp#L109): The game takes space at `next` when the drawing's mark is behind it or beyond the piece, else at the start.
- [`show(uint32_t next)`](../../GT5/src/gt5_carahead.cpp#L129)
- [`next_of(uint64_t v)`](../../GT5/src/gt5_carahead.cpp#L130)
- [`add(unsigned long long* p, unsigned long long n = 1)`](../../GT5/src/gt5_carahead.cpp#L138)
- [`new_list(uint32_t array, uint32_t base)`](../../GT5/src/gt5_carahead.cpp#L140)
- [`entry(uint32_t base, uint32_t i)`](../../GT5/src/gt5_carahead.cpp#L149)
- [`wait_open(uint32_t arg)`](../../GT5/src/gt5_carahead.cpp#L154)
- [`drawn_wait(uint32_t base, uint32_t i, uint32_t kind)`](../../GT5/src/gt5_carahead.cpp#L157): A wait for the graphics side: kind 5, or kind 2 (this part's jobs are done) with one behind it. The gate at the list's start is a kind 2 alone. 0 no, 1 or 2 its length, -1 not all there yet.
- [`car_job(uint32_t array, uint32_t head)`](../../GT5/src/gt5_carahead.cpp#L165): Is this a car job of the picture whose list it is? Its header (program, input list) and the block it was made in name the ring's records.
- [`armed(uint32_t head)`](../../GT5/src/gt5_carahead.cpp#L166)
- [`look(uint32_t array, uint32_t base, uint32_t i, uint32_t* next, int* stop)`](../../GT5/src/gt5_carahead.cpp#L175): The first entry from i on that may be taken now: its place, or -1. \*next: where to go on the next time.
- [`our_header(uint32_t h)`](../../GT5/src/gt5_carahead.cpp#L198)
- [`lane_lock(Lane* l)`](../../GT5/src/gt5_carahead.cpp#L222)
- [`lane_unlock(Lane* l)`](../../GT5/src/gt5_carahead.cpp#L223)
- [`sum(uint32_t from, uint32_t to)`](../../GT5/src/gt5_carahead.cpp#L225)
- [`fault(const char* what, uint32_t array, uint32_t w, uint32_t from, uint32_t to)`](../../GT5/src/gt5_carahead.cpp#L237)
- [`written(uint32_t array, uint32_t w)`](../../GT5/src/gt5_carahead.cpp#L244): What worker w has written into the ring since the last time. Asked at its next claim: its jobs so far are done.
- [`own_next_round(const Lane* l, uint32_t r, const Part& p)`](../../GT5/src/gt5_carahead.cpp#L274): The label is written first and this is told after it: a worker that stood waiting for room may be writing over the part already, as the game allows. Only its own piece since its last claim can be that
- [`released(uint32_t ea, uint32_t value)`](../../GT5/src/gt5_carahead.cpp#L281): The graphics side has read up to `value`; the start of the piece: the picture is drawn.
- [`say()`](../../GT5/src/gt5_carahead.cpp#L306)
- [`forget_line(spu_context* c)`](../../GT5/src/gt5_carahead.cpp#L332): As the program's own claim leaves it for its caller: r3 the entry (and its neighbour), r4 its place, r5 the array
- [`hand_over(spu_context* c, uint32_t h, uint32_t array, uint32_t base, uint32_t i, uint64_t raw)`](../../GT5/src/gt5_carahead.cpp#L333)
- [`drop_reservation(spu_context* c)`](../../GT5/src/gt5_carahead.cpp#L346): The reservation the program's own claim would have replaced and used up.
- [`hold(uint32_t row, uint32_t spu, uint32_t i)`](../../GT5/src/gt5_carahead.cpp#L359): Takes entry i in array: this SPU's progress number is the lowest entry it holds.
- [`take_ahead(spu_context* c, uint32_t h, uint32_t array, uint32_t base, uint32_t spu, uint32_t from)`](../../GT5/src/gt5_carahead.cpp#L364)
- [`gt5_car_claim(spu_context* c)`](../../GT5/src/gt5_carahead.cpp#L393): The job manager's claim, asked first (native/native\_j75BFE68A.c). r52 the list's header, r54 twice the SPU's number. 1: the registers hold a job. 0: the program's own claim goes on, from the start.
- [`ahead_now(uint32_t h, uint32_t* mark)`](../../GT5/src/gt5_carahead.cpp#L460): Without the lock, for the scheduler (cellSpurs.c): how many jobs could be taken ahead now, kWorkers at the most. \*mark: where it looks.
- [`ring_bytes()`](../../GT5/src/gt5_carahead.cpp#L488)
- [`first_call(uint32_t fn)`](../../GT5/src/gt5_carahead.cpp#L495): The first call in the function: "aligned memory from the game's heap" (r3 0x80, r4 the size).
- [`gt5_pre_car_rings(ppu_context* ctx)`](../../GT5/src/gt5_carahead.cpp#L504): "Make the ring records of one picture": r3 the set, r4 SPURS, r5 the workers, r6 its own memory, r7 the ring, r8 the ring's size. Called twice, with the same ring.
- [`gt5_hook_car_rings(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t)`](../../GT5/src/gt5_carahead.cpp#L544)
- [`gt5_pre_car_wait_drawn(ppu_context* ctx)`](../../GT5/src/gt5_carahead.cpp#L549): The main thread is about to wait until the picture before is drawn (r3 which one); the next picture's commands are built, its list is full. In its caller: r28 the object with the three pictures' places.
- [`gt5_hook_car_wait_drawn(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t)`](../../GT5/src/gt5_carahead.cpp#L579)
- [`gt5_pre_car_rings_reset(ppu_context* ctx)`](../../GT5/src/gt5_carahead.cpp#L583): "Put the ring records to their start" (r3 the set, r4 the workers), inside the list's start. Announced: it was done, and jobs have moved them since; the game's function gets a copy.
- [`gt5_hook_car_rings_reset(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t)`](../../GT5/src/gt5_carahead.cpp#L591)
- [`gt5_pre_car_list_start(ppu_context*)`](../../GT5/src/gt5_carahead.cpp#L596): "Start the list": from its end on everything in it may run. The game's start first waits for the list before and, while that is still the active one, until no worker is in the workload at all.
- [`gt5_hook_car_list_start(ppu_context*, uint32_t, uint32_t, uint32_t, uint32_t)`](../../GT5/src/gt5_carahead.cpp#L618)
- [`gt5_car_ahead_counts(unsigned long long out[11])`](../../GT5/src/gt5_carahead.cpp#L629)
- [`gt5_car_ahead_stopped(void)`](../../GT5/src/gt5_carahead.cpp#L630)

## gt5_career.cpp

[GT5/src/gt5\_career.cpp](../../GT5/src/gt5_career.cpp), 261 lines, tried by [test\_career.cpp](../../GT5/linux/test_career.cpp)

The career races: rivals to beat one after the other, a run of ten races with one car, the Nurburgring in traffic, the races of a season (scripts\\career\_season.py) and of a championship of one's own, the tests of a licence (scripts\\career\_licence.py).

They stand behind the game's own races of the first A-Spec event (Sunday Cup, textdata\\gt5\\aspec\_race\\r101.xml, open from level 0). scripts\\career\_race.py writes them, one \<event\> a file (career\\\<kind\>\\\<step\>.xml), and says in career\\events.txt which kinds are on. As the game loads that event, the next race of each kind goes in behind its own (gt5\_modfiles.cpp hands the longer text over, in memory asked of the game). The page shows as many races as the text has; a result of a race its table has no row for is not kept (its SQL is an UPDATE), so the game's own races, medals and prizes stay as they are.

In the log: `[career]`

- [`session()`](../../GT5/src/gt5_career.cpp#L56)
- [`slurp(const std::string& path, size_t most)`](../../GT5/src/gt5_career.cpp#L62)
- [`write_line(const std::string& line)`](../../GT5/src/gt5_career.cpp#L74)
- [`stamp()`](../../GT5/src/gt5_career.cpp#L87)
- [`card(bool before, const std::string& t, unsigned ms)`](../../GT5/src/gt5_career.cpp#L102): A card of its own: \\1 before the race, \\2 after it (ui\_build\_notices).
- [`file_of(const career::Mark& m, const char* name)`](../../GT5/src/gt5_career.cpp#L109)
- [`say_table(const career::Mark& m, const career::Board& b, const career::Board::Race& r, ...)`](../../GT5/src/gt5_career.cpp#L112): After a season's race: how the table stands now, large, and over it who has something to say.
- [`say(const career::Mark& m, const char* when, unsigned ms)`](../../GT5/src/gt5_career.cpp#L133): What the rival says, or how the run stands (career\\\<kind\>\\say.txt).
- [`gt5_career_wanted(void)`](../../GT5/src/gt5_career.cpp#L141): Whether the race's status has to be read (gt5\_telemetry.cpp asks as it starts, and again once a race of ours was handed over).
- [`gt5_career_there(void)`](../../GT5/src/gt5_career.cpp#L148): Whether there is anything at all (gt5\_modfiles.cpp asks at each file the game loads whole).
- [`gt5_career_races()`](../../GT5/src/gt5_career.cpp#L155): The races to put behind the game's own, now.
- [`gt5_career_race(void)`](../../GT5/src/gt5_career.cpp#L187)
- [`gt5_career_poll(void)`](../../GT5/src/gt5_career.cpp#L190): Once an update of the race, on its thread.

## gt5_career.h

[GT5/src/gt5\_career.h](../../GT5/src/gt5_career.h), 428 lines, tried by [test\_career.cpp](../../GT5/linux/test_career.cpp)

The career races (gt5\_career.cpp): which race is next, what a race's mark says, when a race began and how it ended. No game and no files in here, so the test runs it as it is; scripts\\career\_race.py reads the same log by the same rules.

- [`career::is_season(int kind)`](../../GT5/src/gt5_career.h#L17)
- [`career::name_of(int kind)`](../../GT5/src/gt5_career.h#L18)
- [`career::kind_of(const std::string& s)`](../../GT5/src/gt5_career.h#L23)
- [`career::pack(const Mark& m)`](../../GT5/src/gt5_career.h#L42)
- [`career::key(const Mark& m)`](../../GT5/src/gt5_career.h#L48)
- [`career::unpack(uint32_t a, uint32_t b, Mark* m)`](../../GT5/src/gt5_career.h#L52)
- [`career::say(const std::string& text, int step, const char* when)`](../../GT5/src/gt5_career.h#L70): career\\\<kind\>\\say.txt (career\_race.py: write\_say): "race \<tab\> start\|won\|lost \<tab\> name \<tab\> line", in the player's language. What is said then, a name in a line of its own over it; "": nothing.
- [`career::split(const std::string& s, const char* at)`](../../GT5/src/gt5_career.h#L93)
- [`career::series(const std::string& text)`](../../GT5/src/gt5_career.h#L107)
- [`career::numbers(const std::string& s, const char* at)`](../../GT5/src/gt5_career.h#L127)
- [`career::entry(const std::string& line, Entry* e)`](../../GT5/src/gt5_career.h#L133)
- [`career::next(const Series& s, const std::string& results, long long session)`](../../GT5/src/gt5_career.h#L157): The race that is next, 0 = none is left. rivals the first one not beaten yet run one after the other: a win goes on, anything else starts at the first again. A race left half-way or started again is lost
- [`career::races(const Series& s, const std::string& results, long long session)`](../../GT5/src/gt5_career.h#L194): The races that stand in the list now: that one, and of a licence all.
- [`career::Board::race(int step)`](../../GT5/src/gt5_career.h#L210)
- [`career::Board::last(int step)`](../../GT5/src/gt5_career.h#L211)
- [`career::board(const std::string& text)`](../../GT5/src/gt5_career.h#L213)
- [`career::entries_of(const int* order, const uint64_t* car, int n, const Board::Race& r)`](../../GT5/src/gt5_career.h#L233): The game's order of a race (numbers in its own list of cars) as entries of ours: by the cars, should its list not be in our order. Entries with the same car keep the order of the list. Empty
- [`career::standing(const Board& b, const Series& s, const std::string& results, int entry_no)`](../../GT5/src/gt5_career.h#L253)
- [`career::said_after(const Board& b, const Board::Race& r, const std::vector<int>& order, int my_place, ...)`](../../GT5/src/gt5_career.h#L284): Which of the lines is said after a season's race (say.txt): the season's end, the win, or whether who speaks was beaten.
- [`career::filled(std::string t, int a, int b)`](../../GT5/src/gt5_career.h#L293): "Points: {0} Table: {1}" with its numbers.
- [`career::goal(const std::string& text, int step)`](../../GT5/src/gt5_career.h#L308)
- [`career::medal(const Goal& g, int pos, unsigned ms, const char* fault)`](../../GT5/src/gt5_career.h#L324): What a test that was driven to its end is worth, as the lines of say.txt are called. fault: the rule that was broken, "" = none. "maker": gold, and quicker than who made the test. "first"
- [`career::broken(const Goal& g, const char* fault, bool rewound)`](../../GT5/src/gt5_career.h#L334): A race that was wound back (gt5\_rewind.h) sets no records, and a test's time is one: it makes the medals and goes to others. A place counts.
- [`career::clock(unsigned ms)`](../../GT5/src/gt5_career.h#L336)
- [`career::with_text(std::string t, const std::string& what)`](../../GT5/src/gt5_career.h#L343)
- [`career::Watch::pause()`](../../GT5/src/gt5_career.h#L355): the race runs backwards: nothing is driven now, and what comes next is no jump
- [`career::Watch::look(const Goal& g, double now, const float grip[4], const float load[4], const float* vel)`](../../GT5/src/gt5_career.h#L356)
- [`career::Drive::look(uint32_t m, const Look& l)`](../../GT5/src/gt5_career.h#L391)
- [`career::with(const char* own, size_t n, const std::string& more)`](../../GT5/src/gt5_career.h#L418): The game's own list of races with ours behind its own; "" = it isn't one.

## gt5_carstats.cpp

[GT5/src/gt5\_carstats.cpp](../../GT5/src/gt5_carstats.cpp), 1623 lines

Car stats: the "cars" part of GT5/mods/\<name\>/mod.json changes a car's numbers in the game's car database (the SpecDB, /specdb/\<folder\> in the game's volume) as the game reads them, so the car drives, and its spec sheet reads, with the new ones. Nothing in the game's files changes: with the mod off the car is as it always was.

"cars": {"\_500\_f\_68": {"weight": 450, "power": "x1.5"}, "m3\_04": {"CHASSIS+6:u16": 1400}}

Settings: `GT5_CAR_LIST`, `GT5_LAN`, `PS3_USER_NAME`

In the log: `[carcolours]`, `[carlist]`, `[carstats]`, `[lists]`, `[mods]`

- [`gt5_ppu_hook_note(const char* name, unsigned addr, int how)`](../../GT5/src/gt5_carstats.cpp#L139)
- [`gt5_ppu_hook_list(char* out, size_t cap)`](../../GT5/src/gt5_carstats.cpp#L146): The names of the hooks and wraps built in, in one line.
- [`gt5_ppu_hook_unused(char* out, size_t cap)`](../../GT5/src/gt5_carstats.cpp#L158): Those of them the game hasn't called yet, in one line; how many.
- [`gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how)`](../../GT5/src/gt5_carstats.cpp#L174): 1 when the hook or wrap \<name\> is built in, with its address and how it was pinned (0 the lifted text, 1 the game's code); 0 when it is not.
- [`be32(const unsigned char* p)`](../../GT5/src/gt5_carstats.cpp#L189)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_carstats.cpp#L190)
- [`upper(std::string s)`](../../GT5/src/gt5_carstats.cpp#L192)
- [`type_name(Type t)`](../../GT5/src/gt5_carstats.cpp#L199)
- [`type_size(Type t)`](../../GT5/src/gt5_carstats.cpp#L204)
- [`by_car(Kind k)`](../../GT5/src/gt5_carstats.cpp#L223): the value is a car label
- [`every_gearbox(Kind k)`](../../GT5/src/gt5_carstats.cpp#L224): each of the car's GEAR rows
- [`table_key(const unsigned char* p, uint64_t size)`](../../GT5/src/gt5_carstats.cpp#L267): A table's key: its row count, row length and row IDs (the head of the .dbt; the game reads its IDs from there too).
- [`parse_value(const JVal& v, char* op, double* out)`](../../GT5/src/gt5_carstats.cpp#L280)
- [`parse_field(const std::string& f, Change* c)`](../../GT5/src/gt5_carstats.cpp#L295): A name from kNamed, or "\<table\>+\<offset\>:\<type\>".
- [`read_mods()`](../../GT5/src/gt5_carstats.cpp#L317)
- [`grip_add()`](../../GT5/src/gt5_carstats.cpp#L363)
- [`is_grip(const Change& c)`](../../GT5/src/gt5_carstats.cpp#L382)
- [`take_labels(Table& t, const unsigned char* p, unsigned size)`](../../GT5/src/gt5_carstats.cpp#L385)
- [`write_labels()`](../../GT5/src/gt5_carstats.cpp#L408): mods\\car\_labels.txt: every car label of this game, for writing a mod.
- [`write_codes()`](../../GT5/src/gt5_carstats.cpp#L431)
- [`row_of(const Table& t, const std::string& car)`](../../GT5/src/gt5_carstats.cpp#L451): A car's own row in a table: "\<prefix\>\_\<car\>\_a", "\<prefix\>\_\<car\>", or the label as it is.
- [`rows_for(const Table& t, const Change& c, const std::string& car)`](../../GT5/src/gt5_carstats.cpp#L464): The rows of a table a change is for: the car's own row; for the final drive and the Max Speed range each of the car's gearboxes (the one it comes with, "\_a", and the tuning shop's close, super-close and customizable ...
- [`car_row(const char* table, const std::string& car, std::vector<uint8_t>* out)`](../../GT5/src/gt5_carstats.cpp#L480): A car's stock row of a table, decoded here from the table's file (the tables in g\_src). false: none.
- [`u16_at(const std::vector<uint8_t>& r, size_t o)`](../../GT5/src/gt5_carstats.cpp#L489)
- [`engine_figure(const std::vector<uint8_t>& r, bool power)`](../../GT5/src/gt5_carstats.cpp#L492): An engine row's figure: +28 PS / +30 kgfm x 100, or from its torque curve where the figure is 0 (some race cars).
- [`write_specs()`](../../GT5/src/gt5_carstats.cpp#L510): mods\\car\_specs.txt: every car's stock figures, for the launcher's Engine swap window (before / after). Only the layouts the named fields know (ENGINE 116, CHASSIS 68 bytes); other layouts give 0 (the window shows "?").
- [`model_code(uint32_t n)`](../../GT5/src/gt5_carstats.cpp#L543): string n of UnistrDB.sdb, "" when it is no model's
- [`write_sounds()`](../../GT5/src/gt5_carstats.cpp#L550)
- [`take_donor(const Change& c, const std::string& table)`](../../GT5/src/gt5_carstats.cpp#L576): engine / engine\_sound: the other car's ENGINE row, decoded now (the game may never ask for it). false: left out.
- [`db_text(uint32_t n)`](../../GT5/src/gt5_carstats.cpp#L598): \[carcolours\] Any string n of UnistrDB.sdb (the colours' names have spaces): tabs and new lines made spaces. "" none.
- [`only_from(const char* path)`](../../GT5/src/gt5_carstats.cpp#L618): \[carlist\] A list this game's database gives nothing for: only the line that says which files it was made from, so the next start doesn't read the database for it again. One with rows in it stays.
- [`write_colours()`](../../GT5/src/gt5_carstats.cpp#L630): \[carcolours\] mods\\car\_colours.txt (GT5\_CAR\_LIST=1), for the launcher's car colour window (scripts\\save\_edit.py set-colour): each car's colours from its VARIATION rows. Seen on Europe 1.00
- [`write_facts()`](../../GT5/src/gt5_carstats.cpp#L681): \[lists\] mods\\car\_facts.txt: what a car is, for every window of the launcher that names one
- [`take_gearbox(const Change& c, uint32_t id)`](../../GT5/src/gt5_carstats.cpp#L768): gearbox: the other car's gearbox of the same kind as the row `id` of this one. false: it has none.
- [`finish()`](../../GT5/src/gt5_carstats.cpp#L785): Every file read: tie the changes to rows (under the write lock).
- [`got_file(const char* path, const unsigned char* p, unsigned size)`](../../GT5/src/gt5_carstats.cpp#L912)
- [`read_db()`](../../GT5/src/gt5_carstats.cpp#L957): The database, once: the first row the game reads waits for it.
- [`table_name(uint32_t data, uint32_t count, uint32_t len)`](../../GT5/src/gt5_carstats.cpp#L976): Which table starts at data ("" not one of the database's, or not known yet).
- [`get(uint32_t a, Type t)`](../../GT5/src/gt5_carstats.cpp#L995)
- [`put(uint32_t a, Type t, double v)`](../../GT5/src/gt5_carstats.cpp#L1010)
- [`apply_op(const Change& c, double was)`](../../GT5/src/gt5_carstats.cpp#L1025)
- [`one_as(const Change& c, uint32_t out, uint32_t off, Type t, F now_of, double* was_out)`](../../GT5/src/gt5_carstats.cpp#L1032): One column: now\_of(what is there) written once to this copy. Returns the value now there.
- [`one(const Change& c, uint32_t out, uint32_t off, Type t, double* was_out)`](../../GT5/src/gt5_carstats.cpp#L1047): One column: the change applied once to this copy.
- [`setup_wrapped()`](../../GT5/src/gt5_carstats.cpp#L1067)
- [`curve_points(uint32_t out)`](../../GT5/src/gt5_carstats.cpp#L1073)
- [`scale_curve(uint32_t out, double f, EngineRow* e)`](../../GT5/src/gt5_carstats.cpp#L1076): The curve times f, every point; where the strongest is too much for its 16 bits, all are written divided.
- [`most_f(uint32_t out, const EngineRow& e)`](../../GT5/src/gt5_carstats.cpp#L1095): The most f can be for this row: its strongest point, and the PS figure (+28) where the row has one.
- [`remember_curve(uint32_t out, EngineRow* e)`](../../GT5/src/gt5_carstats.cpp#L1110): The divided curve is remembered with its factor. Two engines whose points came out alike but not their factors: this one is divided a little more, until its points are its own.
- [`curve_over(uint32_t car)`](../../GT5/src/gt5_carstats.cpp#L1136): The factor of a car's data (its curve at +0xD8, how many points at +0xBF): 0 when it is none of ours. The set-up itself fills a last point that is 0 with the one before it, in the car's data.
- [`given_already(uint32_t out, uint32_t len, uint32_t id)`](../../GT5/src/gt5_carstats.cpp#L1156)
- [`curve_figure(uint32_t out, bool power)`](../../GT5/src/gt5_carstats.cpp#L1164): The engine's figure from its torque curve: the most torque (kgfm), or the most torque x rpm / 716.2 (PS).
- [`apply(const Change& c, uint32_t out, uint32_t len, EngineRow* e)`](../../GT5/src/gt5_carstats.cpp#L1178): e: the engine row this is part of (ENGINE rows of the layout the named fields know), else nullptr.
- [`give_gearbox(const Change& c, uint32_t out, uint32_t len, uint32_t id)`](../../GT5/src/gt5_carstats.cpp#L1349): The other car's gearbox, every time the game hands the car's own out (the changes after it then apply to it).
- [`row_hook(ppu_context* ctx, uint32_t table, uint32_t key, uint32_t out, bool by_index)`](../../GT5/src/gt5_carstats.cpp#L1364)
- [`tag_name()`](../../GT5/src/gt5_carstats.cpp#L1417): In LAN play (and online parties, which play over it) a player whose cars have changed stats shows it
- [`hooks_said()`](../../GT5/src/gt5_carstats.cpp#L1442): At load, when a car-stats mod is on: whether the game's two row functions have their hooks in this build
- [`from_line()`](../../GT5/src/gt5_carstats.cpp#L1461): \[carlist\] The line g\_from holds for this start ("" when it can't be told: then the lists are always written again). A mod's files can replace the game's own (gt5\_modfiles.cpp), the database's perhaps too
- [`carlist_current(const char** why)`](../../GT5/src/gt5_carstats.cpp#L1472): \[carlist\] The lists and the pictures are this game's already: they end (the pictures' list: starts) with this start's g\_from line (the same executable, disc volume and installed game mods as when they were written).
- [`carstats_loaded()`](../../GT5/src/gt5_carstats.cpp#L1492)
- [`gt5_carlists_begin(void)`](../../GT5/src/gt5_carstats.cpp#L1525): \[lists\] The pass without a window (gt5\_volread.cpp, GT5\_LISTS=1): no mod and no car, only the lists. begin, then every file of the database, then nullptr.
- [`gt5_carlists_file(const char* path, const unsigned char* p, unsigned size)`](../../GT5/src/gt5_carstats.cpp#L1533)
- [`gt5_hook_specdb_row_id(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_carstats.cpp#L1536): A row handed out by row ID (r3 table, r4 row ID, r5 the caller's buffer; result: the row's length, 0 = no such row).
- [`gt5_hook_specdb_row_index(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_carstats.cpp#L1542): A row handed out by index (r3 table, r4 index, r5 the caller's buffer).
- [`gt5_hook_turbo_setup(ppu_context*, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_carstats.cpp#L1553): \[turbo\] A car's turbo goes into its driving data (r3 the car's parts and settings, r4 the driving data, r5 the TURBINEKIT row of the part it has). Every car has such a part
- [`gt5_pre_engine_setup(ppu_context* ctx)`](../../GT5/src/gt5_carstats.cpp#L1591): \[bigcurve\] The engine's set-up (r3 the engine it fills, r4 the car's data): a car whose curve was written divided has the factor on its power ratio (+0x108, permille, 0 = 1000) while the set-up runs, and not after.
- [`gt5_hook_engine_setup(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_carstats.cpp#L1605)
- [`gt5_cars_mod_changes(void)`](../../GT5/src/gt5_carstats.cpp#L1622): \[lapfile\] For gt5\_telemetry.cpp's lap file: 1 when a mod that is on changes the cars beyond a price or an engine's sound (an engine swap, power, weight, any table field), on whichever car.

## gt5_courselive.cpp

[GT5/src/gt5\_courselive.cpp](../../GT5/src/gt5_courselive.cpp), 894 lines, tried by [test\_courselive.cpp](../../GT5/linux/test_courselive.cpp)

The player's Course Maker track, changed while the game runs (29 Dec 2026). The track editor (coursemaker\\) and the game talk through small files in GT5\\coursemaker\\live\\ (wip notes: LIVE\_PROTOCOL.md):

editor.txt the editor, once a second: alive=\<unix seconds\>. Older than 5 s, or not there: nothing here does anything, and one look a second at whether the folder is there is all it costs. track.pwy the editor's road, as the game's own files have it inside (gt5\_courselive.h) want.txt what the editor wants with it: seq, do=show\|drive\|make\|state, at, view game.txt our answer, up to five times a second: the last seq done, what the game is doing, where the car is

In the log: `[live]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_courselive.cpp#L67)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_courselive.cpp#L68)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_courselive.cpp#L69)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_courselive.cpp#L70)
- [`heap(uint32_t ea)`](../../GT5/src/gt5_courselive.cpp#L71)
- [`seconds()`](../../GT5/src/gt5_courselive.cpp#L72)
- [`look(uint32_t org, Now* o)`](../../GT5/src/gt5_courselive.cpp#L116)
- [`sheet_on(const gt5live::Road& r)`](../../GT5/src/gt5_courselive.cpp#L169)
- [`slurp(const char* name, size_t most, std::string* o)`](../../GT5/src/gt5_courselive.cpp#L196)
- [`put(const char* name, const std::string& s)`](../../GT5/src/gt5_courselive.cpp#L207)
- [`org_call(uint32_t fn, uint64_t a1 = 0, uint64_t a2 = 0, uint64_t a3 = 0, uint64_t a4 = 0, ...)`](../../GT5/src/gt5_courselive.cpp#L232)
- [`stage_call(uint32_t fn, uint32_t stage)`](../../GT5/src/gt5_courselive.cpp#L236)
- [`said(const char* step)`](../../GT5/src/gt5_courselive.cpp#L238)
- [`until(double most, F so)`](../../GT5/src/gt5_courselive.cpp#L246): Until it is so, looking every 2 ms. false: it took longer than that many seconds.
- [`scenery(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L263)
- [`tried()`](../../GT5/src/gt5_courselive.cpp#L315): Two things that have not been seen working in the game yet, so they are only there when asked for: GT5\_LIVE\_TRY=1 the new course is built beside the drive (shorter pause), 2 the game's own road maker (do=make), 3 both.
- [`beside()`](../../GT5/src/gt5_courselive.cpp#L316)
- [`shared(uint32_t at)`](../../GT5/src/gt5_courselive.cpp#L319): A thing the course holds together with others: its address and, behind it, the address of its counter.
- [`count_up(uint32_t counter)`](../../GT5/src/gt5_courselive.cpp#L326)
- [`twin(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L334): The second course holds everything the first one does. The builder then puts new things in the place of those it makes, as it does in the first; what the first one holds stays alive.
- [`change_places(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L386): The two change what the builder made.
- [`let_go()`](../../GT5/src/gt5_courselive.cpp#L404): The second course lets go of all it has: after a change that is the old road's things, and they end here.
- [`drop_road(uint32_t road)`](../../GT5/src/gt5_courselive.cpp#L415): The game ends a road through its counter object; one that says only which road it is does for that.
- [`build(const Now& n, uint32_t course, uint32_t* kept)`](../../GT5/src/gt5_courselive.cpp#L425): The road, by the game's reader and builder, into this course; kept: the road that course was made of before.
- [`ready_map()`](../../GT5/src/gt5_courselive.cpp#L446): The map in the race draws the track as a band. When its page opens (menu::MCourseMapFace.begin, 0x3EFA4) it makes that band of the course's line, once
- [`place(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L491): The car to where it was, or to where the editor points: the race's own code does it at its next step.
- [`may(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L517)
- [`make(const Now& n)`](../../GT5/src/gt5_courselive.cpp#L530): A road by the game's own road maker, with the wishes of its Course Maker's page (projects/gt5/race\_course\_edit, generate\_course). It only looks at the course for what the scenery has, so the drive goes on meanwhile.
- [`run()`](../../GT5/src/gt5_courselive.cpp#L568)
- [`worker(ppu_context*)`](../../GT5/src/gt5_courselive.cpp#L668)
- [`picture(uint32_t org)`](../../GT5/src/gt5_courselive.cpp#L717): Once a picture of a race, on the game's main thread. The first time the editor is there the thread is made.
- [`take(const std::string& t, long long seq)`](../../GT5/src/gt5_courselive.cpp#L742)
- [`state()`](../../GT5/src/gt5_courselive.cpp#L783)
- [`files()`](../../GT5/src/gt5_courselive.cpp#L828)
- [`loaded()`](../../GT5/src/gt5_courselive.cpp#L855)
- [`gt5_courselive_session(int started)`](../../GT5/src/gt5_courselive.cpp#L867): gt5\_sessionwait.cpp: the game is about to end a session (0), or has started one (1).
- [`gt5_courselive_sheet(Gt5RoadSheet* o)`](../../GT5/src/gt5_courselive.cpp#L883): gt5\_telemetry.cpp: the track editor is open and wants to know where the car is.
- [`gt5_courselive_wanted(void)`](../../GT5/src/gt5_courselive.cpp#L893)

## gt5_courselive.h

[GT5/src/gt5\_courselive.h](../../GT5/src/gt5_courselive.h), 314 lines, tried by [test\_courselive.cpp](../../GT5/linux/test_courselive.cpp)

A Course Maker road as GT5's own file has it, read and checked before the game gets to see it, and where on it a car is. Plain arithmetic, no game: GT5\\linux\\test\_courselive.cpp.

The game's course builder trusts its road: with some it never comes back, with others it writes past its tables. A road that comes while the game runs (gt5\_courselive.cpp) goes through check() first; what it says no to never reaches the game.

- [`gt5live::Road::loop()`](../../GT5/src/gt5_courselive.h#L45)
- [`gt5live::Reader::Reader(const uint8_t* d, size_t n)`](../../GT5/src/gt5_courselive.h#L56)
- [`gt5live::Reader::ok()`](../../GT5/src/gt5_courselive.h#L58)
- [`gt5live::Reader::at()`](../../GT5/src/gt5_courselive.h#L59)
- [`gt5live::Reader::u32()`](../../GT5/src/gt5_courselive.h#L60)
- [`gt5live::Reader::u64()`](../../GT5/src/gt5_courselive.h#L67)
- [`gt5live::Reader::f32()`](../../GT5/src/gt5_courselive.h#L68)
- [`gt5live::Reader::text()`](../../GT5/src/gt5_courselive.h#L69)
- [`gt5live::Reader::room(uint32_t count, size_t each)`](../../GT5/src/gt5_courselive.h#L76)
- [`gt5live::finite(float v)`](../../GT5/src/gt5_courselive.h#L84)
- [`gt5live::apart(const Point& a, const Point& b)`](../../GT5/src/gt5_courselive.h#L85)
- [`gt5live::read(const uint8_t* d, size_t n, Road* o)`](../../GT5/src/gt5_courselive.h#L91)
- [`gt5live::check(const Road& o)`](../../GT5/src/gt5_courselive.h#L139): What the game's builder needs to be true (FORMAT.md, "Editing rules", each seen in the game).
- [`gt5live::fits(const Road& o, const std::vector<Kind>& kinds, size_t rails)`](../../GT5/src/gt5_courselive.h#L195)
- [`gt5live::along(const Road& o, float x, float z, float near_m = -1.0f)`](../../GT5/src/gt5_courselive.h#L212)
- [`gt5live::place(const Road& o, float m)`](../../GT5/src/gt5_courselive.h#L247): The place that many metres along the road.
- [`gt5live::value(const std::string& s, const char* key)`](../../GT5/src/gt5_courselive.h#L261)
- [`gt5live::number(const std::string& v, float lo, float hi, float other)`](../../GT5/src/gt5_courselive.h#L273): A number inside its bounds, or what it is otherwise.
- [`gt5live::wish(const std::string& t)`](../../GT5/src/gt5_courselive.h#L287)

## gt5_courseroom.cpp

[GT5/src/gt5\_courseroom.cpp](../../GT5/src/gt5_courseroom.cpp), 395 lines, tried by [test\_courseroom.cpp](../../GT5/linux/test_courseroom.cpp)

A track is loaded again: the new one isn't begun before the old one has left the memory (23 Dec 2026).

In the log: `[course]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_courseroom.cpp#L67)
- [`object(uint32_t ea)`](../../GT5/src/gt5_courseroom.cpp#L73)
- [`in_heap(uint32_t ea)`](../../GT5/src/gt5_courseroom.cpp#L75): In the game's heap, and there: the heap has 512 MB of addresses and gets its blocks of 1 MB, each shown to the graphics side, when it needs them.
- [`look(const Pieces& p, uint32_t lo, uint32_t hi)`](../../GT5/src/gt5_courseroom.cpp#L82)
- [`memory_of(uint32_t course, uint32_t* lo, uint32_t* hi)`](../../GT5/src/gt5_courseroom.cpp#L104): The part of the memory this track is to go into: the track's object starts with pointers to what it uses, and the one to the memory leads to {its low end, .., the class, its low end, its high end, its first block = the ...
- [`others(uint32_t lo, uint32_t hi)`](../../GT5/src/gt5_courseroom.cpp#L120): Another track's pieces in there, and no room for as many beside them: their size, 0 = none.
- [`waits()`](../../GT5/src/gt5_courseroom.cpp#L135): GT5\_COURSE\_WAIT: 2 all of it, 1 only where a track is put together, 0 nothing (tests)
- [`seconds()`](../../GT5/src/gt5_courseroom.cpp#L153)
- [`asked(uint32_t course, uint32_t which)`](../../GT5/src/gt5_courseroom.cpp#L155): One of the course's own answers, as the renderer has just asked for them.
- [`gt5_pre_course_update(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L162)
- [`gt5_hook_course_update(ppu_context*, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L179)
- [`gt5_pre_course_build(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L198): The track is put together: r3 its object, or a pointer to it (1.00).
- [`gt5_hook_course_build(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L220)
- [`gt5_pre_course_pieces(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L223): Its pieces: r3 where they are kept account of, r5 the memory, r6 its size.
- [`gt5_hook_course_pieces(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L238)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_courseroom.cpp#L252)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_courseroom.cpp#L259)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_courseroom.cpp#L264)
- [`bend(uint32_t rows, uint32_t from, uint32_t to)`](../../GT5/src/gt5_courseroom.cpp#L272): How far the road's middle goes from the straight way between two rows, seen from above.
- [`strip_pre(ppu_context* ctx, const RoadAt& at)`](../../GT5/src/gt5_courseroom.cpp#L284)
- [`strip_post(uint32_t part, const RoadAt& at)`](../../GT5/src/gt5_courseroom.cpp#L307): The path once more, from the road's rows; into the game's own memory for it, which has room for a point for each row and one more.
- [`gt5_pre_course_strip(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L389)
- [`gt5_hook_course_strip(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L390)
- [`gt5_pre_course_strip1(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L391)
- [`gt5_hook_course_strip1(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L392)
- [`gt5_pre_course_strip2(ppu_context* ctx)`](../../GT5/src/gt5_courseroom.cpp#L393)
- [`gt5_hook_course_strip2(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_courseroom.cpp#L394)

## gt5_endurance.cpp

[GT5/src/gt5\_endurance.cpp](../../GT5/src/gt5_endurance.cpp), 197 lines, tried by [test\_endurance.cpp](../../GT5/linux/test_endurance.cpp)

Shorter endurance races: GT5\_ENDURANCE=\<minutes\> is the longest an endurance race of the career (A-Spec and B-Spec) may last; not set = the game's own length. The launcher's and the F1 menu's row offers 240, 120, 60 and 30.

The game reads a race from its event file (textdata/gt5/aspec\_race\|bspec\_race/r\<number\>.xml) every time the player opens the event, so a change counts from the next event opened. gt5\_modfiles.cpp hands the file over right after the game's own load, before the game's script reads it; it is rewritten in the game's buffer at the same size (gt5\_eventtext.h), and nothing of the game's files changes.

Settings: `GT5_ENDURANCE`

In the log: `[endurance]`

- [`asked()`](../../GT5/src/gt5_endurance.cpp#L59): GT5\_ENDURANCE in minutes, 0 = the game's own length
- [`lap_seconds(std::string_view course)`](../../GT5/src/gt5_endurance.cpp#L68): Seconds a lap for the cars such a race is driven with, pit stops shared out over the laps. The four tracks of the game's own endurance races by laps; any other (a mod's, an update's) counts as 110.
- [`number(std::string_view s, double* v)`](../../GT5/src/gt5_endurance.cpp#L78)
- [`career_file(const char* key)`](../../GT5/src/gt5_endurance.cpp#L87): The career's event files: textdata/gt5/aspec\_race/r\<number\>.xml, and bspec\_race.
- [`race_of(std::string_view event)`](../../GT5/src/gt5_endurance.cpp#L95)
- [`events_of(std::string_view s, F f)`](../../GT5/src/gt5_endurance.cpp#L108): Each \<event\>...\</event\> of the text, in order.
- [`gt5_endurance_wanted(void)`](../../GT5/src/gt5_endurance.cpp#L122): Is there anything to do here at all (gt5\_modfiles.cpp asks at every file the game loads).
- [`gt5_endurance_found(void)`](../../GT5/src/gt5_endurance.cpp#L125): Does this build see the game's file loads (the F1 menu shows the row then; every release has the hook)?
- [`gt5_endurance_events(const char* key, const unsigned char* buf, uint64_t size)`](../../GT5/src/gt5_endurance.cpp#L129): The endurance races of the event file `key` as the game loaded it, before a mod's numbers: bit n = its nth event. 0 when the setting is not set, the file is no event of the career or has none.
- [`gt5_endurance_apply(const char* key, unsigned char* buf, uint64_t size, uint64_t events)`](../../GT5/src/gt5_endurance.cpp#L142): Shortens those events in the game's buffer (after a mod's numbers: the setting is the most a race may last). Returns how many races were made shorter.

## gt5_ghostlap.h

[GT5/src/gt5\_ghostlap.h](../../GT5/src/gt5_ghostlap.h), 272 lines

A ghost lap as "Race the ghosts" uses it (gt5\_ghostrace.cpp): read from a lap file, asked for its place at a lap time, compared with where the player is. And the camera's arithmetic for drawing it. Nothing of the game and no state here: GT5/linux/test\_ghostrace.cpp runs all of it.

A lap file (GT5\\ghostrace\\\*.lap, written by scripts/ghosts.py): the line "GT5LAP 1", lines "name=value" (course, time, name, car), an empty line, then the replay itself as the game writes it, opened.

- [`gt5ghost::lap_from_replay(const uint8_t* d, size_t n, uint32_t want, std::vector<Sample>* out, std::string* why)`](../../GT5/src/gt5_ghostlap.h#L37): The lap inside a replay: the stretch in which one car's lap clock runs from the line on without a break. Of several the one that lasts nearest to `want`; with want 0 the longest.
- [`gt5ghost::lap_from_file(const uint8_t* d, size_t n, Lap* o)`](../../GT5/src/gt5_ghostlap.h#L83)
- [`gt5ghost::lap_at(const Lap& l, double ms, size_t* i, Sample* o)`](../../GT5/src/gt5_ghostlap.h#L107): Where the lap's car is at a lap time. \*i: where it was found last. false: before the lap or after it.
- [`gt5ghost::lap_passed(const Lap& l, const float p[3], double ms, size_t* i, float off_m, double* passed)`](../../GT5/src/gt5_ghostlap.h#L133): The lap time at which the lap's car passed the place p, for a player who is there at `ms`. \*i as above, SIZE\_MAX: look everywhere. false: the player isn't on that lap's way (off\_m: how far away that may be).
- [`gt5ghost::Clock::read(double now_s, double lap_ms, double lap_at_s)`](../../GT5/src/gt5_ghostlap.h#L167)
- [`gt5ghost::Camera::set(const float v[16], const float p[16])`](../../GT5/src/gt5_ghostlap.h#L190)
- [`gt5ghost::Camera::shape()`](../../GT5/src/gt5_ghostlap.h#L203): width over height of the picture it is for
- [`gt5ghost::Camera::see(const double p[3], double o[3])`](../../GT5/src/gt5_ghostlap.h#L205): o: right, up, away from the eye, in metres.
- [`gt5ghost::Camera::screen(const double s[3], float xy[2])`](../../GT5/src/gt5_ghostlap.h#L213): 0..1 across and down the picture; s\[2\] \> 0.
- [`gt5ghost::turn(const float q[4], const double v[3], double o[3])`](../../GT5/src/gt5_ghostlap.h#L220)
- [`gt5ghost::cut_near(const double in[][3], int n, double near_m, double out[][3])`](../../GT5/src/gt5_ghostlap.h#L230): A face in front of the eye: cut off what is nearer than `near_m`. in: n corners as Camera::see gives them; out: room for n + 1.
- [`gt5ghost::shape()`](../../GT5/src/gt5_ghostlap.h#L252)

## gt5_ghostrace.cpp

[GT5/src/gt5\_ghostrace.cpp](../../GT5/src/gt5_ghostrace.cpp), 323 lines, tried by [test\_ghostrace.cpp](../../GT5/linux/test_ghostrace.cpp)

"Race the ghosts" (GT5\_GHOST\_RACE=1): up to seven ghost laps drive along with the player.

The game itself can show two ghosts, the player's own best lap and one that was loaded, and only in Time Trial: it has three places for a ghost's lap (GTRaceReplay::GhostReplayControl) and a race has room for two such entries. This one asks nothing of the game. The laps are files in GT5\\ghostrace (scripts/ghosts.py puts them there from the save, a .gt5ghost file or a share code), read here with a reader of our own (gt5\_replay\_read.h), and the cars are drawn over the finished picture by the port's own displays. Nothing in the game's memory is written, and nothing can be touched or slowed down by a ghost. So it works in every mode with a lap clock: Time Trial, practice, a race.

Settings: `GT5_GHOST_RACE`

In the log: `[ghosts]`

- [`now_s()`](../../GT5/src/gt5_ghostrace.cpp#L52)
- [`read_file(const std::filesystem::path& p, size_t most, std::vector<uint8_t>* o)`](../../GT5/src/gt5_ghostrace.cpp#L68)
- [`read_laps(uint64_t course, std::vector<Known>* known, Laps* out)`](../../GT5/src/gt5_ghostrace.cpp#L85): All files are looked into, but only laps of this track are read whole; the seven fastest stay.
- [`loader()`](../../GT5/src/gt5_ghostrace.cpp#L134)
- [`ask(uint64_t course)`](../../GT5/src/gt5_ghostrace.cpp#L157): under s\_mx
- [`picture_done()`](../../GT5/src/gt5_ghostrace.cpp#L189): The picture is made: which of the cameras asked for was the race's? The one asked most often, as gt5\_freecam.cpp picks it; the last picture's if it still does its share.
- [`setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_ghostrace.cpp#L203)
- [`gt5_ghostrace_start(void)`](../../GT5/src/gt5_ghostrace.cpp#L221)
- [`gt5_ghostrace_wanted(void)`](../../GT5/src/gt5_ghostrace.cpp#L227)
- [`gt5_ghostrace_beyond_latin(void)`](../../GT5/src/gt5_ghostrace.cpp#L228)
- [`gt5_ghostrace_car(double now, double lap_ms, int lap, uint64_t course, const float p[3])`](../../GT5/src/gt5_ghostrace.cpp#L230)
- [`gt5_ghostrace_camera(uint32_t self, int is_view, const float m[16])`](../../GT5/src/gt5_ghostrace.cpp#L252)
- [`gt5_ghostrace_read(Gt5GhostPicture* out)`](../../GT5/src/gt5_ghostrace.cpp#L275)

## gt5_ghostrace.h

[GT5/src/gt5\_ghostrace.h](../../GT5/src/gt5_ghostrace.h), 35 lines, tried by [test\_ghostrace.cpp](../../GT5/linux/test_ghostrace.cpp)

"Race the ghosts" (GT5\_GHOST\_RACE): up to seven ghost laps at once on the track the player drives. gt5\_ghostrace.cpp reads the laps and knows where each car is; menu/gt5\_ghostrace\_ui.cpp draws them.

## gt5_lobbycar.cpp

[GT5/src/gt5\_lobbycar.cpp](../../GT5/src/gt5_lobbycar.cpp), 180 lines

A car for the lobby when the save has no current car (LAN play and online parties; two players' crashes, 3 and 16 Dec 2026, on Europe and North America 2.11 + Master Mod).

Settings: `GT5_LAN`, `GT5_LOBBY_CAR`

In the log: `[lobby-car]`

- [`ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_lobbycar.cpp#L58)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_lobbycar.cpp#L63)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_lobbycar.cpp#L71)
- [`bl_to(uint32_t at, uint32_t target)`](../../GT5/src/gt5_lobbycar.cpp#L77)
- [`rel()`](../../GT5/src/gt5_lobbycar.cpp#L85)
- [`on()`](../../GT5/src/gt5_lobbycar.cpp#L105)
- [`gcall(ppu_context* ctx, uint32_t target, uint64_t a3, uint64_t a4)`](../../GT5/src/gt5_lobbycar.cpp#L116)
- [`empty_car(uint32_t car)`](../../GT5/src/gt5_lobbycar.cpp#L124): no car code yet
- [`gt5_pre_car_copy(ppu_context* ctx)`](../../GT5/src/gt5_lobbycar.cpp#L134): Answers 1 when the empty car got a rental car (the game's deepCopy, which would throw, is left out: it hands back no value of its own), 0 for every other call.
- [`gt5_hook_car_copy(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_lobbycar.cpp#L179)

## gt5_moddata.cpp

[GT5/src/gt5\_moddata.cpp](../../GT5/src/gt5_moddata.cpp), 170 lines

Data mods: the "data" part of GT5/mods/\<name\>/mod.json, written into the game's memory once the EBOOT is loaded and before any game code runs, the way RPCS3 writes a game patch. scripts/rpcs3\_mods.py makes these from RPCS3's patch list (constants, tables and text the game reads); a mod can also be written by hand:

"data": {"\<EBOOT file SHA-1\>": \[{"addr": "0x01234560", "orig": "3F800000", "new": "40000000"}, ...\]}

In the log: `[mods]`

- [`read_list(const JVal& list, std::vector<Write>* out)`](../../GT5/src/gt5_moddata.cpp#L44): One list of writes, or false when it can't be read.
- [`loaded_bytes(uint64_t addr, size_t n)`](../../GT5/src/gt5_moddata.cpp#L79): n bytes at addr as the EBOOT loaded them (the bytes an earlier mod wrote over are read from what it found there).
- [`overlap(const std::vector<Write>& list)`](../../GT5/src/gt5_moddata.cpp#L89): The mod before this one that wrote some of the same bytes, or nullptr.
- [`apply_mod(const std::filesystem::path& json_path, const std::string& folder)`](../../GT5/src/gt5_moddata.cpp#L97)
- [`moddata_loaded()`](../../GT5/src/gt5_moddata.cpp#L150)

## gt5_modevents.cpp

[GT5/src/gt5\_modevents.cpp](../../GT5/src/gt5_modevents.cpp), 564 lines

Event changes: a mod's "events" part changes numbers in the game's event files as the game loads them: the prize money, the experience, the number of laps, the opponents' skill and any other number an event file holds. Nothing in the game's files changes: with the mod off an event is as it always was.

GT5\\mods\\my-events\\mod.json {"name": "my-events", "description": "Twice the prize money, longer races.", "default": false, "events": {"\*": {"prize": "x2", "laps": "x2"}, "aspec\_race/r101": {"prize": 50000}}}

Settings: `GT5_EVENTS_LOG`, `GT5_HARD_MODE`, `GT5_RACE_LAPS`

In the log: `[events]`

- [`small(const std::string& w)`](../../GT5/src/gt5_modevents.cpp#L96): \[start\] The words are kept in small letters here (settings\_check.py takes every string of capitals and underscores in the code for a setting) and written to the file in capitals, as the game has them.
- [`capitals(const std::string& w)`](../../GT5/src/gt5_modevents.cpp#L103)
- [`start_word(const JVal& v)`](../../GT5/src/gt5_modevents.cpp#L111): \[start\] The start a "start" field asks for, in small letters ("" = not one this knows).
- [`start_changeable(const std::string& s)`](../../GT5/src/gt5_modevents.cpp#L123): \[start\] A start of a race the field may change (the file's word, small letters): on the grid or rolling (not a pit, rally, standing, free start...).
- [`parse_op(const JVal& v, Op* op)`](../../GT5/src/gt5_modevents.cpp#L128)
- [`setting_laps(Op* op)`](../../GT5/src/gt5_modevents.cpp#L145): \[laps\] What GT5\_RACE\_LAPS asks for; false: nothing (not set, or no such value).
- [`tag_name_ok(const std::string& s)`](../../GT5/src/gt5_modevents.cpp#L156)
- [`add_field(Fields* f, const std::string& file, const std::string& tag, const Op& op, ...)`](../../GT5/src/gt5_modevents.cpp#L168): \[order\] The first mod in the mods' order (gt5\_modjson.h, the launcher's Mods page) with a field of a file keeps it; another mod's change to the same field of the same file is left out (logged).
- [`collect()`](../../GT5/src/gt5_modevents.cpp#L181)
- [`hard_prize()`](../../GT5/src/gt5_modevents.cpp#L279): \[hard\] What the prizes are multiplied by (1: hard mode and the hardcore career are off, or not in this release of the game).
- [`apply(const std::string& tag, const Op& op, long long old)`](../../GT5/src/gt5_modevents.cpp#L287): The new number for one \<tag value="old" /\>.
- [`fit(std::string& out, size_t n, const std::string& id)`](../../GT5/src/gt5_modevents.cpp#L302): Back to the size the game knows (gt5\_eventtext.h). False when there is no room (said once for the file).
- [`shuffle_list(const std::string& id, unsigned char* buf, size_t n, uint64_t seed)`](../../GT5/src/gt5_modevents.cpp#L318): \[shuffle\] The list of a folder's events (textdata/gt5/\<aspec\_race\|bspec\_race\>/gamelist.xml), one line per place in the menus: \<game id="103" file\_id="107" level="1" event\_count="3" is\_championship="1"/\>.
- [`gt5_modevents_apply(const char* key, unsigned char* buf, uint64_t size)`](../../GT5/src/gt5_modevents.cpp#L393): The event file `key` (the game's path, normalised: lower case, '/' separators, no leading '/') as the game just loaded it, `size` bytes at `buf`: rewritten in place at the same size when a mod changes it.
- [`gt5_modevents_wanted(void)`](../../GT5/src/gt5_modevents.cpp#L535): Is there anything to change in an event file: a mod's events part, \[laps\] the setting or \[hard\] the prizes (a menu can change both).
- [`gt5_hard_prizes(std::string races)`](../../GT5/src/gt5_modevents.cpp#L544): \[hard\] The career's own races (rivals, the one-car run, traffic: gt5\_career.cpp) stand behind an event's own after all of the above, with prizes of their own: the harder opponents are in them too, so they pay more too.
- [`gt5_modevents_count(void)`](../../GT5/src/gt5_modevents.cpp#L559): How many event changes the mods that are on bring (0: none).

## gt5_modfiles.cpp

[GT5/src/gt5\_modfiles.cpp](../../GT5/src/gt5_modfiles.cpp), 1550 lines

Mod files: GT5/mods/\<name\>/files/\<path\> is handed to the game in place of the file of that path in the game's own volume, as the game reads it. Nothing in the game's files changes: with the mod off the game reads its own file.

GT5\\mods\\my-events\\mod.json {"name": "my-events", "description": "...", "default": false} GT5\\mods\\my-events\\files\\specdb\\GT5\_JP3009\\GENERIC\_CAR.dbt

Settings: `GT5_MODS_DUMP`, `GT5_MODS_FETCH`, `GT5_MODS_LOG`, `GT5_MODS_STREAM`, `GT5_SOUND_ORIGINAL`

In the log: `[livery]`, `[modfiles]`, `[owncar]`, `[sound-original]`, `[split-bots]`, `[swapsound]`

- [`pin_ok(const Pin& p)`](../../GT5/src/gt5_modfiles.cpp#L178)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_modfiles.cpp#L226)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_modfiles.cpp#L227)
- [`wr64(uint32_t a, uint64_t v)`](../../GT5/src/gt5_modfiles.cpp#L228)
- [`normalise(const char* s, size_t max, bool lower = true)`](../../GT5/src/gt5_modfiles.cpp#L232): A path as the table knows it: no leading '/', runs of '/' as one, '\\' as '/', ASCII lower case. "" = not a path of the volume (another device's, or one that climbs out).
- [`open_rb(const std::filesystem::path& p)`](../../GT5/src/gt5_modfiles.cpp#L267)
- [`plain(const std::filesystem::path& p, std::string* out)`](../../GT5/src/gt5_modfiles.cpp#L277): A path below a files folder as plain text; false when a name has a character the game's paths never have.
- [`guest_path(uint64_t ea, bool lower = true)`](../../GT5/src/gt5_modfiles.cpp#L288): A guest path (a C string in the game's memory) as the table knows it.
- [`freeze_note_path(uint64_t ea)`](../../GT5/src/gt5_modfiles.cpp#L296): \[freeze\] The path the game asks for, as it wrote it, into the freeze report's list of the last 8 files. A copy into a stack buffer, no allocation: this runs on every path lookup, with the game's device list locked.
- [`list_note(const std::string& key, uint64_t path_ea, uint8_t how)`](../../GT5/src/gt5_modfiles.cpp#L320): Noted from the game's hooks: a lock, a look-up, a string copy for a new path. No file work here (the alias hook runs with the game's device list locked); list\_writer() writes the file.
- [`list_write()`](../../GT5/src/gt5_modfiles.cpp#L337): paths.txt written whole (into paths.txt.tmp, then put in its place); false when it could not be.
- [`list_writer()`](../../GT5/src/gt5_modfiles.cpp#L376): A host thread of its own, made once: paths.txt again every 2 s while the list grows.
- [`mirror()`](../../GT5/src/gt5_modfiles.cpp#L397): Part 2. The files the game streams or opens piece by piece (models, textures, sounds) never reach its load function, but every path it opens first passes its path lookup (the alias resolver), which may answer with ...
- [`snd_key(const char* folder, uint32_t id)`](../../GT5/src/gt5_modfiles.cpp#L459)
- [`sound_mod_on()`](../../GT5/src/gt5_modfiles.cpp#L467): The GT5 Sound mod: 1 on in a data folder of the game's, 0 not, -1 no data folder.
- [`sound_originals(bool alias)`](../../GT5/src/gt5_modfiles.cpp#L490)
- [`liveries_on(bool alias)`](../../GT5/src/gt5_modfiles.cpp#L571): \[livery\] The cars that wear a livery made in the launcher. liveries\\.cars\\worn.txt: the line of the game's files these came from (gt5\_volread\_files\_line), then a car's number a line.
- [`collect()`](../../GT5/src/gt5_modfiles.cpp#L619)
- [`is_texts(const std::string& key)`](../../GT5/src/gt5_modfiles.cpp#L727)
- [`find(uint64_t path_ea, std::string* key)`](../../GT5/src/gt5_modfiles.cpp#L728)
- [`call(const ppu_context* from, void (*fn)(ppu_context*), uint32_t code, uint32_t toc, ...)`](../../GT5/src/gt5_modfiles.cpp#L754): A function of the game called from here, on the calling thread: a copy of its registers with a frame of its own below the caller's, the game's function, its pending tail calls. The caller's registers are not touched.
- [`read_into(const File& f, uint32_t ea)`](../../GT5/src/gt5_modfiles.cpp#L776)
- [`longer(const ppu_context* ctx, const Release* rel, uint32_t result, ...)`](../../GT5/src/gt5_modfiles.cpp#L790): A loaded file with more in it: only for a load whose memory the game's allocator gave. The result gets a new piece of it, the old one is freed as the caller would. with: the whole new file, "" to leave it.
- [`career_races(const ppu_context* ctx, const Release* rel, const std::string& key, uint32_t result)`](../../GT5/src/gt5_modfiles.cpp#L811): \[career\] The first A-Spec event with the career races behind its own (gt5\_career.cpp).
- [`load_whole(const ppu_context* ctx, const Release* rel, uint32_t mem, const std::string& path, ...)`](../../GT5/src/gt5_modfiles.cpp#L820): A whole file as the game has it now, with the game's own load, on this thread. mem: 0x400 bytes of the game's, laid out as in fetch\_all.
- [`own_texts(const ppu_context* ctx, uint64_t path_ea)`](../../GT5/src/gt5_modfiles.cpp#L839): \[owncar\] A page's texts, with the makers and the descriptions of the player's own cars. The game asks for the size of such a file, makes room for that much and loads it there
- [`hardcore_rules(const std::string& key, uint32_t result)`](../../GT5/src/gt5_modfiles.cpp#L868): \[hardcore\] The file whose load ended with this result: its bytes as they are now.
- [`say_once(const std::string& key, const char* fmt, const char* a, unsigned long long n, ...)`](../../GT5/src/gt5_modfiles.cpp#L876)
- [`dump(const std::string& key, uint64_t path_ea, uint32_t buf, uint64_t size)`](../../GT5/src/gt5_modfiles.cpp#L886): GT5\_MODS\_DUMP=1: what the game got for this path, once per start.
- [`fetch_all(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L911): GT5\_MODS\_FETCH=\<path\>;\<path\>... with GT5\_MODS\_DUMP=1: the game's own load is asked for each of these files, so the dump has them, whole and unpacked, without playing up to the place the game needs them
- [`keep_originals(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L968): \[sndorig\] With the Sound mod off: the game's own engine sound files of the numbers asked for, loaded through the game's load function (as fetch\_all) and written to GT5\\sounds\_original.
- [`sounds_there(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L1032): \[swapsound\] A car's sound is two files of its engine's number: carsound/engine/\<number\>, heard in the car, and carsound/\<folder\>/ \<number\>, the exhaust. The folder is the car's own state
- [`sound_instead(const std::string& key)`](../../GT5/src/gt5_modfiles.cpp#L1067): The file to take for this one, "" when it is there itself, or nothing is known of it.
- [`own_folders(F f)`](../../GT5/src/gt5_modfiles.cpp#L1094): gt5own in every data folder of the game's
- [`split_script(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L1106): Once, right after the game's first own load, on that thread (as fetch\_all).
- [`is_own_key(const std::string& key)`](../../GT5/src/gt5_modfiles.cpp#L1153): \[owncar\] The game is about to load its first file of the car database or the dealership: the player's own cars are put into them now. On this thread, with the game's own load (as fetch\_all)
- [`own_cars(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L1157)
- [`modfiles_loaded()`](../../GT5/src/gt5_modfiles.cpp#L1223): Once the game is loaded and before it runs: the mods' files are read and set out (mirror()) here, not at the game's first path lookup, where it holds its device list's lock.
- [`gt5_modfiles_sound(unsigned id)`](../../GT5/src/gt5_modfiles.cpp#L1233): \[swapsound\] gt5\_carstats.cpp: a car gets the engine with this sound. Looked for at the game's next load, on its thread.
- [`gt5_modfiles_count(void)`](../../GT5/src/gt5_modfiles.cpp#L1243): How many mod files replace the game's own (gt5\_carstats.cpp: the "-mod" name in LAN play).
- [`gt5_pre_modfile_load(ppu_context* ctx)`](../../GT5/src/gt5_modfiles.cpp#L1250): Before the game's load: 1 = the mod's file is in place and the result written (the game's load must not run).
- [`gt5_hook_modfile_load(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)`](../../GT5/src/gt5_modfiles.cpp#L1345): After the game's load ran (a path no mod has): GT5\_MODS\_DUMP=1 keeps a copy of what the game got, and a mod's "events" part changes the numbers of an event file where it lies (gt5\_modevents.cpp).
- [`gt5_hook_modfile_alias(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_modfiles.cpp#L1384): After the game's path lookup (r3 the path, r4 a buffer of r5 bytes; it answers the buffer when one of the game's own aliases applied, else 0)
- [`gt5_hook_modfile_stat(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_modfiles.cpp#L1500): After the game's stat: a mod's file is there, with its own size and not packed.
- [`gt5_modfiles_fetch(ppu_context* ctx, const char* path, void (*got)(void*, const unsigned char*, size_t), ...)`](../../GT5/src/gt5_modfiles.cpp#L1518): A file of the volume for a part of ours (gt5\_showcar.cpp), through the game's own load function on the thread of the game's that ctx is: a mod's file where one replaces it, else the game's, unpacked.

## gt5_modjson.h

[GT5/src/gt5\_modjson.h](../../GT5/src/gt5_modjson.h), 275 lines

What the mods in GT5/mods share at run time: a small JSON reader for mod.json (written by our scripts or by hand), reading a file whole, hex bytes, whether a mod is on (GT5\_MOD\_\<NAME\>: 1 on, 0 off, else its "default") and the mods' order (mod\_folders: which one wins when two change the same thing). Used by gt5\_moddata.cpp ("data"), gt5\_carstats.cpp ("cars"), gt5\_modevents.cpp ("events"), gt5\_modfiles.cpp (a files folder).

Settings: `GT5_MOD_`

- [`gt5mod::JKV::JKV(std::string k, JVal v)`](../../GT5/src/gt5_modjson.h#L39)
- [`JVal::get(const char* key)`](../../GT5/src/gt5_modjson.h#L42)
- [`gt5mod::Reader::ws()`](../../GT5/src/gt5_modjson.h#L54)
- [`gt5mod::Reader::lit(const char* t)`](../../GT5/src/gt5_modjson.h#L59)
- [`gt5mod::Reader::hexval(char h)`](../../GT5/src/gt5_modjson.h#L66)
- [`gt5mod::Reader::str()`](../../GT5/src/gt5_modjson.h#L73)
- [`gt5mod::Reader::val(int depth)`](../../GT5/src/gt5_modjson.h#L110)
- [`gt5mod::read_file(const std::filesystem::path& path, std::string* out)`](../../GT5/src/gt5_modjson.h#L162)
- [`gt5mod::read_json(const std::filesystem::path& path, JVal* doc)`](../../GT5/src/gt5_modjson.h#L179): mod.json read whole (a UTF-8 BOM, as PowerShell and some editors write, is skipped); false when it can't be read.
- [`gt5mod::parse_hex(const std::string& s, std::vector<uint8_t>* out)`](../../GT5/src/gt5_modjson.h#L189)
- [`gt5mod::mod_on(const std::string& name, const JVal& doc, std::string* env)`](../../GT5/src/gt5_modjson.h#L204): On when GT5\_MOD\_\<NAME\> (the name, '-' as '\_', in capitals) is 1, off when 0, else as its "default" says.
- [`gt5mod::name_of(const std::filesystem::path& p)`](../../GT5/src/gt5_modjson.h#L217): \[hunt\] A mod folder's name as text (UTF-8). path::string() throws std::system\_error on Windows for a letter outside the ANSI code page ("No mapping for the Unicode character ..."), so one mod folder copied in by hand ...
- [`gt5mod::same_name(const std::string& a, const std::string& b)`](../../GT5/src/gt5_modjson.h#L223)
- [`gt5mod::mod_folders()`](../../GT5/src/gt5_modjson.h#L238): The mod folders in GT5/mods (relative to the working folder, the GT5 folder), in the player's order: first the folders GT5/mods/order.txt names

## gt5_newrace.h

[GT5/src/gt5\_newrace.h](../../GT5/src/gt5_newrace.h), 27 lines

Whether the race the player drives is another one than a moment ago, or this one from the start. Told from the lap and its clock, looked at with every update: gt5\_chat.cpp and gt5\_rules.cpp.

- [`Gt5NewRace::look(double now, int l, uint32_t t, bool finished)`](../../GT5/src/gt5_newrace.h#L15): The clock starts again at every line, just before the lap counts or just after (1.00).
- [`Gt5NewRace::moved(int l, uint32_t t)`](../../GT5/src/gt5_newrace.h#L25): the race was wound back: still the same one

## gt5_onemake.cpp

[GT5/src/gt5\_onemake.cpp](../../GT5/src/gt5_onemake.cpp), 231 lines

One Make Race left off where it cannot work: Arcade \> Time Trial / Drift Trial with the One Make Race box ticked (a player's report on Europe 2.11 + Master Mod, 8 Dec 2026; Europe 1.00 has the same script code). Research: wip\_v0102\\tt1208 (script disassembly adc211\\, tools fix\\tools\\). Written from the game's code alone: not seen in a race yet.

Settings: `GT5_ONEMAKE_FIX`

In the log: `[one-make]`

- [`ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_onemake.cpp#L107): A guest address worth reading through: aligned, inside the guest's user space (the game's heap is at 0x60000000..0x7FFFFFFF in this port; see gt5\_arrayguard.cpp).
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_onemake.cpp#L114)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_onemake.cpp#L121)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_onemake.cpp#L127)
- [`on()`](../../GT5/src/gt5_onemake.cpp#L129)
- [`rel()`](../../GT5/src/gt5_onemake.cpp#L140): Which release is loaded: the one whose two accessors have their field loads and stores where this table says, and whose holder function is `lwz r3,0xC(r3); blr`.
- [`holder_type_ok(uint32_t vptr)`](../../GT5/src/gt5_onemake.cpp#L161)
- [`entry_generate(uint32_t handle, const Rel& R)`](../../GT5/src/gt5_onemake.cpp#L175): The GTGame::EntryGenerate behind the accessor's script object (r4 points at the object's slot), followed the way the game's own code follows it
- [`gt5_pre_onemake_type(ppu_context* ctx)`](../../GT5/src/gt5_onemake.cpp#L193): Before the accessor runs: for a write, note the field as it is.
- [`gt5_hook_onemake_type(ppu_context*, uint64_t, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_onemake.cpp#L211): After it ran: a ONE\_MAKE written into an entry list with no number of cars goes back to what it was.

## gt5_owncar.cpp

[GT5/src/gt5\_owncar.cpp](../../GT5/src/gt5_owncar.cpp), 399 lines, tried by [test\_owncar.cpp](../../GT5/linux/test_owncar.cpp)

Cars of the player's own: a folder in GT5\\mods with a car.txt is a car of the game, beside the game's.

gt5\_owncar.h has the rules for the car database, gt5\_owncar\_save.h those for the save; this is what they need from the PC and the game: which folders are cars, the numbers they had (GT5\\owncars\\known.txt), and the moment. gt5\_modfiles.cpp is the way in: at the first file of the car database (or of the dealership) that the game loads, it asks gt5\_owncar\_make() for the changed files, and from then on the game gets those in place of its own; a file of an own car that isn't there (its model, its pictures) is the donor's (gt5\_owncar\_path); the pages' texts get the makers and descriptions (gt5\_owncar\_texts). The save goes through save\_look(). A maker of the player's own goes into the lists of the game's program too (find\_program, put\_makers): the game asks those, not the tables.

Settings: `GT5_LAN`

In the log: `[owncar]`

- [`env_on(const char* n)`](../../GT5/src/gt5_owncar.cpp#L68)
- [`look_for_cars()`](../../GT5/src/gt5_owncar.cpp#L71): The folders that are cars and are on, and the cars known from before.
- [`write_known()`](../../GT5/src/gt5_owncar.cpp#L107)
- [`picture_of(const std::string& folder, const std::filesystem::path& p, owncar::Picture* o)`](../../GT5/src/gt5_owncar.cpp#L120)
- [`body_of(const Car& c, Bytes* glb)`](../../GT5/src/gt5_owncar.cpp#L132): What a car's model files are made from: its body.glb, or the example's script and sizes. false: it has none; empty: it can't be read.
- [`body_lengths(Car* c)`](../../GT5/src/gt5_owncar.cpp#L144): The lengths its body has, when its files are made from that one (scripts/car\_model.py wrote them).
- [`pictures_and_files(const std::string& release, const Load& load, const owncar::Built& made, ...)`](../../GT5/src/gt5_owncar.cpp#L158): Everything of a car's folder that isn't car.txt.
- [`make_models(std::vector<Model> all)`](../../GT5/src/gt5_owncar.cpp#L250): One after the other, on a thread of its own, while the player plays.
- [`save_look(const char* dir_name, const char* folder, int saving, ps3_savedata_file* out, int room)`](../../GT5/src/gt5_owncar.cpp#L288): The save (ps3\_savedata\_look): the disk never has an own car's number.
- [`gt5_owncar_is(uint64_t car)`](../../GT5/src/gt5_owncar.cpp#L330): Cars of the player's own, or some known from before: the game's files may have to change. 1: a car of the player's own, by its number. Laps in it are no times for others.
- [`gt5_owncar_on()`](../../GT5/src/gt5_owncar.cpp#L332)
- [`gt5_owncar_make(const std::string& dir, const std::function<bool(const std::string&, ...)`](../../GT5/src/gt5_owncar.cpp#L341): Once, before the game has any of these files. dir: "specdb/\<folder\>/", as the game writes it. load: a file as the game has it now. The changed files, by their path in small letters; none: the game stays as it is.
- [`gt5_owncar_ready()`](../../GT5/src/gt5_owncar.cpp#L383): The changed files are where the game finds them.
- [`gt5_owncar_path(const std::string& path)`](../../GT5/src/gt5_owncar.cpp#L394): A path the game asks for, as it writes it: the donor's in its place, "" when it is no own car's.
- [`gt5_owncar_texts_wanted()`](../../GT5/src/gt5_owncar.cpp#L396)
- [`gt5_owncar_texts(const unsigned char* d, uint64_t size)`](../../GT5/src/gt5_owncar.cpp#L398): A page's texts (.rt2) with the own cars' in them; empty: as they are.

## gt5_owncar.h

[GT5/src/gt5\_owncar.h](../../GT5/src/gt5_owncar.h), 1057 lines, tried by [test\_owncar.cpp](../../GT5/linux/test_owncar.cpp)

A car of the player's own as a car of the game: the rules, without the game (gt5\_owncar.cpp has the game's side).

A folder in GT5\\mods with a car.txt is a car. It starts from a car of the game, its donor, and gets rows of its own in the car database: new rows behind the game's, never one of the game's changed. The tables come from the player's own game each time it starts (plain, updated, with another mod's tables), so nothing of the game's is kept or shared.

car.txt -\> Spec -\> give\_numbers() -\> build(): the tables, the dealership's list and one script, with the cars in them

In the log: `[owncar]`

- [`owncar::be16(const uint8_t* p)`](../../GT5/src/gt5_owncar.h#L40)
- [`owncar::be32(const uint8_t* p)`](../../GT5/src/gt5_owncar.h#L41)
- [`owncar::le32(const uint8_t* p)`](../../GT5/src/gt5_owncar.h#L42)
- [`owncar::w16(uint8_t* p, uint32_t v)`](../../GT5/src/gt5_owncar.h#L43)
- [`owncar::w32(uint8_t* p, uint32_t v)`](../../GT5/src/gt5_owncar.h#L44)
- [`owncar::add32(Bytes& b, uint32_t v)`](../../GT5/src/gt5_owncar.h#L45)
- [`owncar::hash_of(const std::string& s)`](../../GT5/src/gt5_owncar.h#L46)
- [`owncar::Rows::read(const Bytes& f)`](../../GT5/src/gt5_owncar.h#L54)
- [`owncar::Rows::at(uint32_t id)`](../../GT5/src/gt5_owncar.h#L67)
- [`owncar::Rows::get(uint32_t id)`](../../GT5/src/gt5_owncar.h#L72)
- [`owncar::Rows::add(uint32_t id, Bytes b)`](../../GT5/src/gt5_owncar.h#L73)
- [`owncar::Rows::write()`](../../GT5/src/gt5_owncar.h#L78): rows as they are, not packed: flags 8, as the mod that does the same writes them
- [`owncar::Labels::before(const std::string& a, const std::string& b)`](../../GT5/src/gt5_owncar.h#L94)
- [`owncar::Labels::read(const Bytes& f)`](../../GT5/src/gt5_owncar.h#L98)
- [`owncar::Labels::get(const std::string& s)`](../../GT5/src/gt5_owncar.h#L115)
- [`owncar::Labels::of(uint32_t id)`](../../GT5/src/gt5_owncar.h#L116)
- [`owncar::Labels::add(const std::string& s, uint32_t id)`](../../GT5/src/gt5_owncar.h#L117)
- [`owncar::Labels::write()`](../../GT5/src/gt5_owncar.h#L121)
- [`owncar::Strings::read(const Bytes& f)`](../../GT5/src/gt5_owncar.h#L145)
- [`owncar::Strings::add(const std::string& v)`](../../GT5/src/gt5_owncar.h#L163)
- [`owncar::Strings::write()`](../../GT5/src/gt5_owncar.h#L170)
- [`owncar::Parts::read(const Bytes& i, const Bytes& d)`](../../GT5/src/gt5_owncar.h#L197)
- [`owncar::Parts::write(Bytes* i, Bytes* d)`](../../GT5/src/gt5_owncar.h#L214)
- [`owncar::more_texts(const uint8_t* f, size_t size, const std::map<std::string, std::map<std::string, ...)`](../../GT5/src/gt5_owncar.h#L240): More lines for the pages of a .rt2: page -\> (key, text). "" when the file has none of these pages, or isn't one. The lines of a page lie together and sorted, so such a page is written anew behind everything else.
- [`owncar::trim(const std::string& s)`](../../GT5/src/gt5_owncar.h#L293)
- [`owncar::low(std::string s)`](../../GT5/src/gt5_owncar.h#L300)
- [`owncar::plain_id(const std::string& s)`](../../GT5/src/gt5_owncar.h#L301): letters, digits and \_, at most 24
- [`owncar::four_sizes(const std::string& v)`](../../GT5/src/gt5_owncar.h#L314): "1.84 0.234 1.40 1.40", metres; anything else is nothing
- [`owncar::length_of(const std::string& k)`](../../GT5/src/gt5_owncar.h#L327)
- [`owncar::is_figure(const std::string& k)`](../../GT5/src/gt5_owncar.h#L334)
- [`owncar::read_spec(const std::string& file, const std::string& folder)`](../../GT5/src/gt5_owncar.h#L342)
- [`owncar::figure(const std::string& key, const std::string& v, double was, double* out)`](../../GT5/src/gt5_owncar.h#L383): "980", "x1.2", "+50", "-50", with a unit behind it. false: not a figure.
- [`owncar::held(double v, double lo, double hi)`](../../GT5/src/gt5_owncar.h#L415)
- [`owncar::of_curve(const Bytes& e, bool power)`](../../GT5/src/gt5_owncar.h#L418): The most power (PS) or torque (kgfm) of an engine row's curve.
- [`owncar::put_figure(const std::string& k, const std::string& v, const CarRows& r)`](../../GT5/src/gt5_owncar.h#L432): One figure of car.txt into the car's own rows. The places are those of the car editor (gt5\_carstats.cpp). nullptr, or why not.
- [`owncar::put_curve(const std::string& v, Bytes& e)`](../../GT5/src/gt5_owncar.h#L493): "1000:12.5, 3000:18, 6500:16.2": rpm and torque, with "Nm" at the end or in kgfm. Up to 24 points, in rising order.
- [`owncar::read_register(const std::string& text)`](../../GT5/src/gt5_owncar.h#L550)
- [`owncar::write_register(const Register& r)`](../../GT5/src/gt5_owncar.h#L568)
- [`owncar::taken_by_mods(uint32_t code)`](../../GT5/src/gt5_owncar.h#L575)
- [`owncar::give_numbers(std::vector<Car>& cars, Register& reg, const std::function<bool(uint32_t)>& in_game)`](../../GT5/src/gt5_owncar.h#L578): The number of each car: the one it had, else one from its id, the same on every PC. in\_game: numbers the game has.
- [`owncar::add_quiet(std::vector<Car>& cars, const Register& reg)`](../../GT5/src/gt5_owncar.h#L604): The cars known from before whose mod isn't on.
- [`owncar::country_of(const std::string& s)`](../../GT5/src/gt5_owncar.h#L618): GENERIC\_CAR +38; 0: not known
- [`owncar::Program::makers()`](../../GT5/src/gt5_owncar.h#L636)
- [`owncar::Program::tuners()`](../../GT5/src/gt5_owncar.h#L637)
- [`owncar::find_program(const uint8_t* mem, Program* p)`](../../GT5/src/gt5_owncar.h#L642): Looks for them in the program as it is in memory (mem + an address of the game). false: not there as expected, p is empty then.
- [`owncar::program_room(const Program& p, size_t makers)`](../../GT5/src/gt5_owncar.h#L675)
- [`owncar::put_makers(uint8_t* mem, const Program& p, const std::vector<Maker>& own)`](../../GT5/src/gt5_owncar.h#L679): The longer lists into p.room. The game may look into them at the same time: what it knows stays where it was in the list, and the new length comes last. false: nothing is changed.
- [`owncar::list_number_at(const Bytes& script, uint32_t* now)`](../../GT5/src/gt5_owncar.h#L714): Where the number of the dealership's list lies in the game's script: the last "TABLE\_VERSION = number" before the list's table is named for the first time.
- [`owncar::insert_before(Bytes& xml, const char* end, const std::string& more)`](../../GT5/src/gt5_owncar.h#L730)
- [`owncar::Builder::Builder(std::string dir, Load load)`](../../GT5/src/gt5_owncar.h#L742)
- [`owncar::Builder::table(const char* n)`](../../GT5/src/gt5_owncar.h#L746): read once
- [`owncar::Builder::t(const char* n)`](../../GT5/src/gt5_owncar.h#L755)
- [`owncar::Builder::strings(const std::string& n)`](../../GT5/src/gt5_owncar.h#L756)
- [`owncar::Builder::load(const std::string& p, Bytes* o)`](../../GT5/src/gt5_owncar.h#L765)
- [`owncar::Builder::write(Built* o)`](../../GT5/src/gt5_owncar.h#L767)
- [`owncar::languages()`](../../GT5/src/gt5_owncar.h#L780)
- [`owncar::build(std::vector<Car>& cars, const std::string& dir, const Load& load, const Program& prog)`](../../GT5/src/gt5_owncar.h#L788): Every table, list and script with the cars in it. cars: with their numbers (give\_numbers); one that can't be made is taken out. prog: what the game's program knows of makers.
- [`owncar::renamed(const std::string& path, const std::string& from, const std::string& to)`](../../GT5/src/gt5_owncar.h#L1020): The path with a name in it changed for another; "" when it isn't in it. A part of the path is the name, or the name and \_nn or .something.
- [`owncar::donors_path(const std::string& path, const std::vector<Car>& cars)`](../../GT5/src/gt5_owncar.h#L1038): A path with an own car's label or model code in it, with the donor's instead; "" when it has none.
- [`owncar::owns_path(const std::string& path, const Car& c)`](../../GT5/src/gt5_owncar.h#L1049): The other way, for a file that somebody made for the donor: as the own car's. Small letters.

## gt5_owncar_pic.h

[GT5/src/gt5\_owncar\_pic.h](../../GT5/src/gt5_owncar_pic.h), 226 lines

The small pictures of an own car (gt5\_owncar.cpp): a PNG made into a picture of the game.

thumb.png the car in the dealership's and Arcade's lists: car/thumbnail\_M/\<label\> and \<label\>\_\<colour\>, 192 x 108 badge.png its maker: piece/tunner\_logo\_{S,M,L}/\<maker\>.img, 100 x 56, 192 x 108, 384 x 216

The game's file ("TXS3", big-endian): 0x100 bytes that say what it is, then the picture in 4 x 4 blocks (DXT5, as in a .dds), 3 more bytes. Any size of PNG goes in: it is fitted whole, what stays free at the sides is clear. Tests: linux/test\_owncar.cpp.

- [`owncar::read_png(const Bytes& f, Picture* o, const char** why)`](../../GT5/src/gt5_owncar_pic.h#L21): false: \*why says what is wrong with the file. Everything a paint program writes but interlaced ones.
- [`owncar::fitted(const Picture& s, int w, int h)`](../../GT5/src/gt5_owncar_pic.h#L86): The whole picture in w x h, in the middle, its shape kept.
- [`owncar::dxt5(const uint8_t px[64], uint8_t o[16])`](../../GT5/src/gt5_owncar_pic.h#L113): 16 pixels -\> 16 bytes: two solidities and an index of 3 bits each, two colours of 5:6:5 and an index of 2 bits each.
- [`owncar::game_picture(const Picture& p, bool car)`](../../GT5/src/gt5_owncar_pic.h#L168): The file as the game has them. car: a car's picture, else a badge's (another way of filtering, as in the game's own).
- [`owncar::plain_badge(const std::string& maker)`](../../GT5/src/gt5_owncar_pic.h#L189): A maker without a badge.png: its first letters on a plain plate.

## gt5_owncar_save.h

[GT5/src/gt5\_owncar\_save.h](../../GT5/src/gt5_owncar_save.h), 537 lines, tried by [test\_owncar\_save.cpp](../../GT5/linux/test_owncar_save.cpp)

Own cars (gt5\_owncar.h) and the save: on the disk an own car is always its donor.

A save that names a car the game doesn't have is no good on a PS3, on another PC, or once the mod is gone. So a number of ours never stays in it: to\_disk() makes every own car the donor's and notes in a table of ours which ones they are, to\_game() makes them own cars again when the mod is on. Without the mod, or in the unchanged game, it is the donor's car and everything on it works.

- [`owncar::Sql::get()`](../../GT5/src/gt5_owncar_save.h#L52): nullptr: this system has none
- [`owncar::Sql::load()`](../../GT5/src/gt5_owncar_save.h#L57)
- [`owncar::Db::~Db()`](../../GT5/src/gt5_owncar_save.h#L76)
- [`owncar::Db::open(const std::string& path)`](../../GT5/src/gt5_owncar_save.h#L78)
- [`owncar::Db::shut()`](../../GT5/src/gt5_owncar_save.h#L79)
- [`owncar::Db::V::V(long long v)`](../../GT5/src/gt5_owncar_save.h#L82)
- [`owncar::Db::V::V(int v)`](../../GT5/src/gt5_owncar_save.h#L83)
- [`owncar::Db::V::V(uint32_t v)`](../../GT5/src/gt5_owncar_save.h#L84)
- [`owncar::Db::V::V(const std::string& v)`](../../GT5/src/gt5_owncar_save.h#L85)
- [`owncar::Db::V::V(const Bytes& v)`](../../GT5/src/gt5_owncar_save.h#L86)
- [`owncar::Db::Row::Row(const Sql* q, void* st)`](../../GT5/src/gt5_owncar_save.h#L89)
- [`owncar::Db::Row::number(int i)`](../../GT5/src/gt5_owncar_save.h#L91)
- [`owncar::Db::Row::blob(int i)`](../../GT5/src/gt5_owncar_save.h#L92)
- [`owncar::Db::Row::text(int i)`](../../GT5/src/gt5_owncar_save.h#L93)
- [`owncar::Db::run(const std::string& what, const std::vector<V>& with)`](../../GT5/src/gt5_owncar_save.h#L97)
- [`owncar::Walker::walk(const uint8_t* b, size_t n, std::vector<Item>* out)`](../../GT5/src/gt5_owncar_save.h#L125)
- [`owncar::Walker::Walker(const uint8_t* b, size_t n, std::vector<Item>* o)`](../../GT5/src/gt5_owncar_save.h#L146)
- [`owncar::Walker::need(size_t p, size_t k)`](../../GT5/src/gt5_owncar_save.h#L148)
- [`owncar::Walker::index(size_t& p)`](../../GT5/src/gt5_owncar_save.h#L149): 7 bits a byte, more to come where the top bit is set
- [`owncar::Walker::value(size_t& p, const std::string& path, int depth, bool note)`](../../GT5/src/gt5_owncar_save.h#L161): what it says when it is a key
- [`owncar::layout_of(const Bytes& f)`](../../GT5/src/gt5_owncar_save.h#L207)
- [`owncar::with_db(const Bytes& f, const Layout& l, const Bytes& db)`](../../GT5/src/gt5_owncar_save.h#L222)
- [`owncar::car_in(const uint8_t* d, size_t n)`](../../GT5/src/gt5_owncar_save.h#L239)
- [`owncar::other_car(uint8_t* d, uint32_t code, const uint32_t* from, const uint32_t* to)`](../../GT5/src/gt5_owncar_save.h#L240): from, to: kPlaceCount rows each
- [`owncar::data_in(const Bytes& column)`](../../GT5/src/gt5_owncar_save.h#L246): where the 640 bytes begin in a carparameter column; 0: not as expected
- [`owncar::is_list(const std::string& path)`](../../GT5/src/gt5_owncar_save.h#L253): numbers of the tree that are cars
- [`owncar::number_at(const Bytes& f, const Item& i)`](../../GT5/src/gt5_owncar_save.h#L258)
- [`owncar::put_number(Bytes& f, const Item& i, unsigned long long v)`](../../GT5/src/gt5_owncar_save.h#L259)
- [`owncar::rows_text(const uint32_t* r)`](../../GT5/src/gt5_owncar_save.h#L267)
- [`owncar::rows_of(const Car& c, uint32_t* own, uint32_t* donor)`](../../GT5/src/gt5_owncar_save.h#L268)
- [`owncar::rows_read(const std::string& s, uint32_t* r)`](../../GT5/src/gt5_owncar_save.h#L269)
- [`owncar::Saver::Saver(const std::vector<Car>& cars, std::string tmp)`](../../GT5/src/gt5_owncar_save.h#L274)
- [`owncar::Saver::to_disk(Bytes& f, bool* changed)`](../../GT5/src/gt5_owncar_save.h#L282): What the game wrote -\> what goes on the disk. true and changed unset: it is right as it is.
- [`owncar::Saver::to_game(Bytes& f, bool* changed)`](../../GT5/src/gt5_owncar_save.h#L284): What is on the disk -\> what the game gets.
- [`owncar::Saver::by_code(unsigned long long n)`](../../GT5/src/gt5_owncar_save.h#L286)
- [`owncar::Saver::by_id(const std::string& s)`](../../GT5/src/gt5_owncar_save.h#L288)
- [`owncar::Saver::no(const std::string& w)`](../../GT5/src/gt5_owncar_save.h#L289)
- [`owncar::Saver::go(Bytes& f, bool disk, bool* changed)`](../../GT5/src/gt5_owncar_save.h#L291)
- [`owncar::Saver::in_db(const Bytes& db, Bytes* now, bool* changed, const std::function<bool(Db&, bool*)>& work)`](../../GT5/src/gt5_owncar_save.h#L314): The database in a file for SQLite, the work, SQLite's own check of it, and back.
- [`owncar::Saver::write_file(const std::string& p, const Bytes& b)`](../../GT5/src/gt5_owncar_save.h#L346)
- [`owncar::Saver::read_file(const std::string& p, Bytes* b)`](../../GT5/src/gt5_owncar_save.h#L347)
- [`owncar::Saver::has_table(Db& d)`](../../GT5/src/gt5_owncar_save.h#L358)
- [`owncar::Saver::marks(Db& d, std::vector<Mark>* m)`](../../GT5/src/gt5_owncar_save.h#L359)
- [`owncar::Saver::sheets(Db& d)`](../../GT5/src/gt5_owncar_save.h#L367): the columns with a car's 640 bytes: one, in the later releases three
- [`owncar::Saver::mark_of(const Car& c)`](../../GT5/src/gt5_owncar_save.h#L373)
- [`owncar::Saver::disk_(Bytes& f, const std::vector<Item>& tree, const Bytes& db, Bytes* now, bool* tree_changed, ...)`](../../GT5/src/gt5_owncar_save.h#L382)
- [`owncar::Saver::game_(Bytes& f, const std::vector<Item>& tree, const Bytes& db, Bytes* now, bool* tree_changed, ...)`](../../GT5/src/gt5_owncar_save.h#L441)
- [`owncar::Saver::here(const Bytes& f, const std::vector<Item>& tree, const Mark& m)`](../../GT5/src/gt5_owncar_save.h#L486): The place of the tree a mark speaks of, if the donor's car is still in it.
- [`owncar::Saver::same_row(Db& d, const Mark& m, bool* is)`](../../GT5/src/gt5_owncar_save.h#L495): the same car as then: the garage gives a sold car's number out again
- [`owncar::Saver::same(const std::vector<Mark>& a, const std::vector<Mark>& b)`](../../GT5/src/gt5_owncar_save.h#L500)
- [`owncar::Saver::turn(Db& d, long long id, const Car& c, const std::vector<std::string>& sheet, bool disk, ...)`](../../GT5/src/gt5_owncar_save.h#L510): One car of the garage: the donor's (disk) or its own again.

## gt5_pspcars.cpp

[GT5/src/gt5\_pspcars.cpp](../../GT5/src/gt5_pspcars.cpp), 146 lines, tried by [test\_pspcars.cpp](../../GT5/linux/test_pspcars.cpp)

GT5\_PSP\_CARS: how many of the PSP's cars Arcade Mode takes. Not set: the game's own 50.

Every car the PSP has is in the save (t\_import\_garage, a row each). Arcade Mode lists the ones ticked in the options' PSP page, and that page stops ticking at ImportGarage.getFavoriteMax(), a script function of one number (scripts/gt5/global\_status/ImportGarage.ad line 706, the same in 1.00 and 2.11). Nothing else knows the number: the tick is a column of the row, the lists are script arrays as long as the answer of the database, and they are shown by the finder that also shows Arcade Mode's thousand cars and the page's own list of all PSP cars. The page's head ("12 / 50") and its message ask the same function. Leaving the page makes a small picture of each ticked car that has none yet, so the first time after many takes as many seconds.

Settings: `GT5_PSP_CARS`

In the log: `[pspcars]`

- [`Script::number_of(uint8_t b)`](../../GT5/src/gt5_pspcars.cpp#L44): One byte of a number; true when it was the last.
- [`Script::put(uint8_t* p, uint32_t v)`](../../GT5/src/gt5_pspcars.cpp#L51): the same number as the file has it
- [`Script::back(uint32_t k)`](../../GT5/src/gt5_pspcars.cpp#L58)
- [`Script::here()`](../../GT5/src/gt5_pspcars.cpp#L61): The code so far ends with the function's head and its first instruction, up to the number: 14 \<name\> 01 0C \<file\> 00 no parameters, nothing captured, four words 2 instructions \<line\> 0C
- [`Script::byte(uint8_t& b)`](../../GT5/src/gt5_pspcars.cpp#L75)
- [`wanted()`](../../GT5/src/gt5_pspcars.cpp#L119)
- [`gt5_pspcars_found(void)`](../../GT5/src/gt5_pspcars.cpp#L127)
- [`gt5_hook_script_read(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_pspcars.cpp#L130): r3 the reader, r4 where to, r5 how many; the answer: how many it read.

## gt5_racecars.cpp

[GT5/src/gt5\_racecars.cpp](../../GT5/src/gt5_racecars.cpp), 476 lines

Race size (detail\\race\\NOTES.md item 1): PS3\_RACE\_CARS=N (2..16) gives races at most N cars, for slow PCs. Written from the game's code and event files alone: never seen working in a race when it was released (v0.1.186); every "\[I\]" below is unverified.

Settings: `GT5_LAN`, `PS3_NO_INTERIOR`, `PS3_RACE_CARS`

In the log: `[race-cars]`, `[race-probe]`

- [`guest_ok(uint32_t ea)`](../../GT5/src/gt5_racecars.cpp#L101): A guest pointer worth reading through. The game's own heap is at 0x60000000..0x7FFFFFFF in this port
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_racecars.cpp#L106)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_racecars.cpp#L108)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_racecars.cpp#L113)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_racecars.cpp#L120)
- [`probe_field(uint64_t handle, uint32_t off)`](../../GT5/src/gt5_racecars.cpp#L148): GT5\_RACE\_PROBE: the field a setter just stored. (Until v0.1.189 it was capped here: see the head comment.)
- [`call_target(uint32_t ea)`](../../GT5/src/gt5_racecars.cpp#L161): The target of "bl" at ea (0 if it isn't one); a TOC-switching stub (std r2,0x28(r1); addis r2; addi r2; b X) is followed to X.
- [`read_settings()`](../../GT5/src/gt5_racecars.cpp#L183)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_racecars.cpp#L204)
- [`find_interior_reader()`](../../GT5/src/gt5_racecars.cpp#L215): \[releases\] The interior reader by its instructions: lwz r9,0xA6C(rN); addi r9,r9,0xA24\|0xA2C\|0xA20; (one); lwz r0,0(r9).
- [`race_cars_loaded()`](../../GT5/src/gt5_racecars.cpp#L236)
- [`find_num(const std::string& s, size_t from, size_t to, const char* tag, Num* out)`](../../GT5/src/gt5_racecars.cpp#L272)
- [`race_cars_events_apply(const char* key, unsigned char* buf, uint64_t size)`](../../GT5/src/gt5_racecars.cpp#L292): The event file `key` as the game just loaded it (same contract as gt5\_modevents\_apply: rewritten in place at the same size; returns the number of numbers changed).
- [`gt5_hook_race_racers_set(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racecars.cpp#L356): RaceParameter racers\_max setter (r3 handle, r4 the value; the game has already capped it at 32 and stored it). Log only since v0.1.190, as the next two.
- [`gt5_hook_race_entry_set(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racecars.cpp#L362): RaceParameter entry\_max setter.
- [`gt5_hook_race_defaults(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racecars.cpp#L368): RaceParameter defaults (16 / 16). Also the unpack's reset path (version mismatch at 0x003F4494) \[I\].
- [`gt5_hook_race_course_max(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racecars.cpp#L377): Course database: a course's max entry (r3 the course; result a byte in r3). Two callers: setCourseCode
- [`gt5_hook_race_entry_max_probe(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racecars.cpp#L395): Probe: getEntryMax's inputs and answer, once per change.
- [`gt5_pre_race_enter(ppu_context* ctx)`](../../GT5/src/gt5_racecars.cpp#L414): \[interior\] Before a car is entered into the race (Organizer::Impl r3): the "no interior" bit for this call. Every way out says so once in the log, so a player's log after one race tells which it was.
- [`gt5_hook_race_enter(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)`](../../GT5/src/gt5_racecars.cpp#L454): After it: the word back as it was (only when it still holds what was written). And the probe: each car entered into the race
- [`race_cars_wanted(void)`](../../GT5/src/gt5_racecars.cpp#L472): For gt5\_modfiles.cpp: whether the event files are to be looked at (PS3\_RACE\_CARS set, not LAN play).
- [`gt5_interior_found(void)`](../../GT5/src/gt5_racecars.cpp#L475): For the in-game menu: whether PS3\_NO\_INTERIOR can act in this executable.

## gt5_raceroom.cpp

[GT5/src/gt5\_raceroom.cpp](../../GT5/src/gt5_raceroom.cpp), 242 lines

A race's share of the memory (23 Dec 2026).

Every race, replay, time trial and licence test gets its memory by a plan: one amount for all of it, a fixed part of that for each car, the rest for the course and everything else, and the same again for graphics memory. With 12 cars the course's rest was 40 MB, of which 0.06 were free, and a car had 4.02 MB whatever it was made of. Here:

- the course's rest gets 45 to 195 MB more, as long as the main heap keeps 100 MB in one piece beside it, and 100 to 220 MB more of graphics memory while 40 stay: for all models of a track at once and, but for the largest, all of its textures (gt5\_scenery.cpp); - a car gets half as much again in both, for cars from mods with more or finer parts.

In the log: `[memory]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_raceroom.cpp#L38)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_raceroom.cpp#L39)
- [`mb(uint64_t n)`](../../GT5/src/gt5_raceroom.cpp#L40)
- [`on()`](../../GT5/src/gt5_raceroom.cpp#L45)
- [`place()`](../../GT5/src/gt5_raceroom.cpp#L62)
- [`race_vtable()`](../../GT5/src/gt5_raceroom.cpp#L71)
- [`own_of(const Raised* t, uint32_t v)`](../../GT5/src/gt5_raceroom.cpp#L85)
- [`note(Raised* t, uint32_t now, uint32_t own)`](../../GT5/src/gt5_raceroom.cpp#L86)
- [`put_back()`](../../GT5/src/gt5_raceroom.cpp#L93)
- [`raise(ppu_context* ctx, int set, uint32_t cars)`](../../GT5/src/gt5_raceroom.cpp#L96): set: the register with the amount for all of it (0: the plan's own), the next one a car's. cars: 0 not known here.
- [`takes_all(uint32_t lr)`](../../GT5/src/gt5_raceroom.cpp#L154): Is this the course's question how much it can take? Its next step is "- 0x90".
- [`caller(const ppu_context* ctx)`](../../GT5/src/gt5_raceroom.cpp#L161): see gt5\_memwatch.cpp
- [`tell(ppu_context* ctx, bool gfx, uint32_t more, uint32_t used, std::atomic<uint32_t>& gave_, ...)`](../../GT5/src/gt5_raceroom.cpp#L168): used: what lies in the course's heap already: its files, and another track if one is there. files: the same when the last one asked.
- [`gt5_pre_race_plan(ppu_context* ctx)`](../../GT5/src/gt5_raceroom.cpp#L199): The race's memory is shared out. r4 cars, r5 the amount for all, r6 a car's; the second one (a race made again): r4 the amount, r5 a car's.
- [`gt5_hook_race_plan(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_raceroom.cpp#L200)
- [`gt5_pre_race_plan_again(ppu_context* ctx)`](../../GT5/src/gt5_raceroom.cpp#L201)
- [`gt5_hook_race_plan_again(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_raceroom.cpp#L202)
- [`own_heap(uint32_t h)`](../../GT5/src/gt5_raceroom.cpp#L204): "The largest free piece" of a scene's heap, and of its graphics heap -\> r3
- [`gt5_hook_mem_largest(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_raceroom.cpp#L205)
- [`gt5_hook_mem_gfx_largest(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_raceroom.cpp#L215)
- [`gt5_raceroom_gfx_short(void)`](../../GT5/src/gt5_raceroom.cpp#L226): Would a second track find too little graphics memory beside the one that is there? (gt5\_courseroom.cpp waits for that one to go then.)
- [`gt5_raceroom_textures()`](../../GT5/src/gt5_raceroom.cpp#L233)
- [`gt5_raceroom_heap(uint32_t heap)`](../../GT5/src/gt5_raceroom.cpp#L234)
- [`gt5_raceroom_ended(uint32_t heap)`](../../GT5/src/gt5_raceroom.cpp#L235)

## gt5_racerules.h

[GT5/src/gt5\_racerules.h](../../GT5/src/gt5_racerules.h), 37 lines

The rules mods bring along for a race (mods/\<name\>/rules.txt), as the rest of the port sees them: gt5\_rules.cpp.

## gt5_racesave.cpp

[GT5/src/gt5\_racesave.cpp](../../GT5/src/gt5_racesave.cpp), 910 lines, tried by [test\_racesave.cpp](../../GT5/linux/test_racesave.cpp)

GT5\_RACE\_SAVE=1 (off by default): put a race aside in the middle of it, and go on with it another day.

"Save this race" writes the race's own pieces of the game's memory (those gt5\_rewind.cpp winds back: gt5\_rewind\_game.h finds them) into a file. "Go on with the saved race" waits for the player to start that race again in the game's own menus: the game sets up track, cars and weather as ever; only its opponents, which a single race draws by lot, are given to it as they were (wrap:race\_entry, each car as the bytes it enters with). A second after the player has the car every word that moved is put in between two steps, or none (gt5\_racesave\_core.h, plan).

When the graphics stop for good in the middle of a race (the driver was reset, the card hung), the race is saved before the game closes, and the next start waits for it by itself.

Settings: `GT5_RACE_SAVE`

In the log: `[racesave]`, `[racesave-test]`

- [`where()`](../../GT5/src/gt5_racesave.cpp#L95)
- [`found()`](../../GT5/src/gt5_racesave.cpp#L104)
- [`hex(uint32_t v)`](../../GT5/src/gt5_racesave.cpp#L106)
- [`in_R(uint32_t off)`](../../GT5/src/gt5_racesave.cpp#L107)
- [`in_cars(uint32_t off)`](../../GT5/src/gt5_racesave.cpp#L109): A part of the car control by its place in 1.00: in 2.xx everything from +1C on lies 4 bytes further back, from +80 on 8.
- [`sheet_of()`](../../GT5/src/gt5_racesave.cpp#L110)
- [`in_manager()`](../../GT5/src/gt5_racesave.cpp#L113): What is kept in the manager: its drivers, who of them drives, a bit for each, one thing more.
- [`known_nameless(const std::string& p)`](../../GT5/src/gt5_racesave.cpp#L117): Pieces without a class that are known to be the race's: a stale word in a driver leads to all sorts of things.
- [`mode_of(const std::string& path, const std::string& name)`](../../GT5/src/gt5_racesave.cpp#L136)
- [`held(const std::string& p, Mode m)`](../../GT5/src/gt5_racesave.cpp#L144): Kept still while the race stands: everything that is the race's, also the small lists nobody has named; not what a stray word in a driver leads to.
- [`spots()`](../../GT5/src/gt5_racesave.cpp#L149)
- [`must()`](../../GT5/src/gt5_racesave.cpp#L156)
- [`first_paths()`](../../GT5/src/gt5_racesave.cpp#L163): In this order, parents before children. (The end of one car's list is where the next car's begins.)
- [`game_id()`](../../GT5/src/gt5_racesave.cpp#L178)
- [`build_id()`](../../GT5/src/gt5_racesave.cpp#L187): linux/test\_racesave.cpp
- [`build_id()`](../../GT5/src/gt5_racesave.cpp#L189): the program file's own stamp: another build, another race
- [`build_id()`](../../GT5/src/gt5_racesave.cpp#L198)
- [`now_us()`](../../GT5/src/gt5_racesave.cpp#L209)
- [`slot_of_kind(int mode)`](../../GT5/src/gt5_racesave.cpp#L210)
- [`test()`](../../GT5/src/gt5_racesave.cpp#L253)
- [`live(const Watched& p)`](../../GT5/src/gt5_racesave.cpp#L275)
- [`refresh(bool first)`](../../GT5/src/gt5_racesave.cpp#L287): The race's pieces as they are now; what was known of one that is still there stays known.
- [`look_all()`](../../GT5/src/gt5_racesave.cpp#L326)
- [`leads_all()`](../../GT5/src/gt5_racesave.cpp#L332)
- [`forget()`](../../GT5/src/gt5_racesave.cpp#L338)
- [`other_numbers(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)`](../../GT5/src/gt5_racesave.cpp#L350)
- [`same_cars(const Save& s)`](../../GT5/src/gt5_racesave.cpp#L353): The opponents of the race that runs are those of this save: from it, or the very race it was saved in.
- [`notice(const char* en, const char* zh, unsigned ms = 4000)`](../../GT5/src/gt5_racesave.cpp#L364)
- [`player_of(const std::vector<Watched>& v)`](../../GT5/src/gt5_racesave.cpp#L367): which entry the human drives
- [`collect(const char** why)`](../../GT5/src/gt5_racesave.cpp#L381): Everything the file holds. Between two steps, s\_mx held. nullptr: why not is said.
- [`save_now()`](../../GT5/src/gt5_racesave.cpp#L434): on a thread of its own
- [`load_now()`](../../GT5/src/gt5_racesave.cpp#L486): Each kind's own file; the one of a stop where there is no such file, and alone at the start after the stop.
- [`start_thread(void (*fn)())`](../../GT5/src/gt5_racesave.cpp#L522)
- [`save_at_a_stop()`](../../GT5/src/gt5_racesave.cpp#L531)
- [`check_links()`](../../GT5/src/gt5_racesave.cpp#L546): A list the race made anew: where the old one was may be somebody else's by now. A piece nothing in the race leads to any more isn't touched.
- [`today(uint32_t was)`](../../GT5/src/gt5_racesave.cpp#L563)
- [`put_in(bool first)`](../../GT5/src/gt5_racesave.cpp#L574): The words into the game, all of them; while the race stands, what its last step changed back again; then what the port itself kept of that race. false: the race isn't there any more, nothing was written.
- [`places(std::vector<float>* v)`](../../GT5/src/gt5_racesave.cpp#L605)
- [`track_write(uint32_t clock)`](../../GT5/src/gt5_racesave.cpp#L613)
- [`track_read(uint32_t from)`](../../GT5/src/gt5_racesave.cpp#L625)
- [`track_compare(uint32_t clock, int player)`](../../GT5/src/gt5_racesave.cpp#L636)
- [`go_in(const std::shared_ptr<const Save>& s)`](../../GT5/src/gt5_racesave.cpp#L657)
- [`settings()`](../../GT5/src/gt5_racesave.cpp#L688)
- [`before(uint32_t R)`](../../GT5/src/gt5_racesave.cpp#L702)
- [`after(uint32_t R)`](../../GT5/src/gt5_racesave.cpp#L761)
- [`bytes_at(uint32_t ea, uint32_t n)`](../../GT5/src/gt5_racesave.cpp#L780)
- [`entry(uint32_t org, uint32_t slot, uint32_t rec)`](../../GT5/src/gt5_racesave.cpp#L782)
- [`gt5_racesave_before(uint32_t R)`](../../GT5/src/gt5_racesave.cpp#L840)
- [`gt5_racesave_after(uint32_t R)`](../../GT5/src/gt5_racesave.cpp#L841)
- [`gt5_racesave_session(int started)`](../../GT5/src/gt5_racesave.cpp#L843): The game puts a race away (0), or starts the one that stands on the grid (1): that is still the race that was made ready, and watched since.
- [`gt5_pre_race_entry(ppu_context* ctx)`](../../GT5/src/gt5_racesave.cpp#L853): wrap:race\_entry: a car enters the race that is being loaded. r3 the Organizer, r4 its number, r5 -\> {.., +8 the car and its drivers as bytes, +C how many, +10 the names, +14 how many, ..}, all of them the list's own ...
- [`gt5_hook_race_entry(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_racesave.cpp#L854)
- [`gt5_racesave_reserve(uint32_t op, int mine)`](../../GT5/src/gt5_racesave.cpp#L857): A car goes onto the race's list (gt5\_hardmode.cpp, wrap:race\_reserve): op the list's owner, mine: it is the player's.
- [`gt5_racesave_weather(uint8_t* d)`](../../GT5/src/gt5_racesave.cpp#L873): The race's numbers as it starts (gt5\_rain.cpp, wrap:race\_live): the saved race had this weather.
- [`gt5_racesave_found(void)`](../../GT5/src/gt5_racesave.cpp#L885)
- [`gt5_racesave_here(void)`](../../GT5/src/gt5_racesave.cpp#L886)
- [`gt5_racesave_there(void)`](../../GT5/src/gt5_racesave.cpp#L887)
- [`gt5_racesave_waiting(void)`](../../GT5/src/gt5_racesave.cpp#L896)
- [`gt5_racesave_save(void)`](../../GT5/src/gt5_racesave.cpp#L897)
- [`gt5_racesave_go(void)`](../../GT5/src/gt5_racesave.cpp#L898)

## gt5_racesave.h

[GT5/src/gt5\_racesave.h](../../GT5/src/gt5_racesave.h), 22 lines, tried by [test\_racesave.cpp](../../GT5/linux/test_racesave.cpp)

A race put aside and taken up again another day (GT5\_RACE\_SAVE, gt5\_racesave.cpp), for the rest of the port.

## gt5_racesave_core.h

[GT5/src/gt5\_racesave\_core.h](../../GT5/src/gt5_racesave_core.h), 484 lines

A race put aside in a file and taken up again in another session (GT5\_RACE\_SAVE). Nothing of the game in it: gt5\_racesave.cpp has the addresses, GT5/linux/test\_racesave.cpp runs this with a made-up race.

Watched a piece of the race: its words when the player got the car, and what is known of each since: did it move, was it ever plainly a number, is it a lock or another thread's. Save what goes into the file; to\_bytes, from\_bytes (length, checksum, build: a file that isn't whole is none). plan a saved race and the race of today, which the game has set up alike: every word that has to change, or why not. Nothing is written before all of it is known. write\_whole beside the old file, read again, then in its place.

The game's words are kept as the game has them (big endian); one thread at a time.

- [`gt5rs::Watched::count()`](../../GT5/src/gt5_racesave_core.h#L64)
- [`gt5rs::Watched::bit(const std::vector<uint64_t>& m, uint32_t w)`](../../GT5/src/gt5_racesave_core.h#L65)
- [`gt5rs::Space::pointer(uint32_t v)`](../../GT5/src/gt5_racesave_core.h#L71)
- [`gt5rs::Space::program(uint32_t v)`](../../GT5/src/gt5_racesave_core.h#L72)
- [`gt5rs::each_group(uint32_t words, F&& f)`](../../GT5/src/gt5_racesave_core.h#L75)
- [`gt5rs::note_numbers(Watched& p, const uint8_t* now, const Space& sp, uint32_t g, uint32_t w, uint64_t m)`](../../GT5/src/gt5_racesave_core.h#L77)
- [`gt5rs::begin(Watched& p, const uint8_t* now, const Space& sp, bool late)`](../../GT5/src/gt5_racesave_core.h#L88): The race is under way, the player has the car: the words from which "moved" counts.
- [`gt5rs::look(Watched& p, const uint8_t* now, const Space& sp)`](../../GT5/src/gt5_racesave_core.h#L100)
- [`gt5rs::leads_now(Watched& p, const uint8_t* now, const Space& sp, Alive&& alive)`](../../GT5/src/gt5_racesave_core.h#L109): A random number may look like an address, and a word that was -1 may hold one now: what counts is whether something lies there. alive(address).
- [`gt5rs::others(Watched& p, const uint32_t* before, const uint8_t* now)`](../../GT5/src/gt5_racesave_core.h#L120): What changed between two steps of the race is another thread's.
- [`gt5rs::hold_still(const Watched& p, const uint32_t* was, const uint8_t* now, const Space& sp, Alive&& alive, ...)`](../../GT5/src/gt5_racesave_core.h#L132): The race made a step and is to be again where it was: what that step changed goes back, but for what isn't the race's (skip) and pointers to what is no more. alive(address)
- [`gt5rs::never(Watched& p, uint32_t off, uint32_t bytes)`](../../GT5/src/gt5_racesave_core.h#L147)
- [`gt5rs::sum_of(const uint8_t* p, size_t n)`](../../GT5/src/gt5_racesave_core.h#L169)
- [`gt5rs::Out::raw(const void* p, size_t n)`](../../GT5/src/gt5_racesave_core.h#L179)
- [`gt5rs::Out::u32(uint32_t v)`](../../GT5/src/gt5_racesave_core.h#L180)
- [`gt5rs::Out::u64(uint64_t v)`](../../GT5/src/gt5_racesave_core.h#L181)
- [`gt5rs::Out::list(const std::vector<T>& v)`](../../GT5/src/gt5_racesave_core.h#L182)
- [`gt5rs::Out::text(const std::string& s)`](../../GT5/src/gt5_racesave_core.h#L183)
- [`gt5rs::In::raw(void* to, size_t n)`](../../GT5/src/gt5_racesave_core.h#L187)
- [`gt5rs::In::u32()`](../../GT5/src/gt5_racesave_core.h#L188)
- [`gt5rs::In::u64()`](../../GT5/src/gt5_racesave_core.h#L189)
- [`gt5rs::In::many(size_t each)`](../../GT5/src/gt5_racesave_core.h#L190)
- [`gt5rs::In::list(std::vector<T>* v)`](../../GT5/src/gt5_racesave_core.h#L191)
- [`gt5rs::In::text()`](../../GT5/src/gt5_racesave_core.h#L192)
- [`gt5rs::to_bytes(const Save& s)`](../../GT5/src/gt5_racesave_core.h#L195)
- [`gt5rs::text_of(Bad b)`](../../GT5/src/gt5_racesave_core.h#L219)
- [`gt5rs::from_bytes(const std::vector<uint8_t>& b, const std::string& game, const std::string& build, Save* s)`](../../GT5/src/gt5_racesave_core.h#L224)
- [`gt5rs::read_whole(const std::string& path, std::vector<uint8_t>* b, size_t most = 64u << 20)`](../../GT5/src/gt5_racesave_core.h#L259)
- [`gt5rs::write_whole(const std::string& dir, const std::string& name, const std::vector<uint8_t>& b)`](../../GT5/src/gt5_racesave_core.h#L274): The old file stays whole until the new one is on the disk and has been read again.
- [`gt5rs::other_setup(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const Span* drawn, ...)`](../../GT5/src/gt5_racesave_core.h#L307): The words of the race's numbers that differ, but for those the game draws anew each time (drawn) and addresses.
- [`gt5rs::Plan::add(uint32_t ea, uint32_t big_endian)`](../../GT5/src/gt5_racesave_core.h#L330)
- [`gt5rs::text_of(Why w)`](../../GT5/src/gt5_racesave_core.h#L344)
- [`gt5rs::needed(const Watched& p, const std::vector<std::string>& must)`](../../GT5/src/gt5_racesave_core.h#L360): A path that has to be there, or the saved race can't go in.
- [`gt5rs::shift(const Watched& p, const Watched& q)`](../../GT5/src/gt5_racesave_core.h#L369): How much further in today's piece (q) everything lies than in the saved one.
- [`gt5rs::add_bits(const Watched& o, const std::vector<uint64_t>& from, const Watched& p, ...)`](../../GT5/src/gt5_racesave_core.h#L371): A word's bit in the saved piece becomes the same word's bit in today's.
- [`gt5rs::plan(const Save& s, const std::vector<Watched>& now, const Space& sp, ...)`](../../GT5/src/gt5_racesave_core.h#L383): live(piece) -\> today's bytes of it, or nullptr.

## gt5_replay_read.h

[GT5/src/gt5\_replay\_read.h](../../GT5/src/gt5_replay_read.h), 479 lines, tried by [test\_replay\_read.cpp](../../GT5/linux/test_replay_read.cpp)

The cars' way in a replay file of the game (an opened file that starts with "RPLY"), read outside the game.

A replay is one stream of bits: the whole state of every car once, then for every 1/59.94 of a second only what changed, in steps that grow and shrink with how much changes. Nothing of it can be skipped, so every field has to be walked over; kept are only the place, the turning and the speed of the cars, how far the front wheels are turned, and the lap times. The order and the widths were read from the game's own reader and are checked against it by GT5/linux/test\_replay\_read.cpp.

- [`gt5_replay::Bits::set(const uint8_t* d, size_t n)`](../../GT5/src/gt5_replay_read.h#L30)
- [`gt5_replay::Bits::get(int n)`](../../GT5/src/gt5_replay_read.h#L32)
- [`gt5_replay::Bits::skip(uint64_t n)`](../../GT5/src/gt5_replay_read.h#L43)
- [`gt5_replay::Bits::bit()`](../../GT5/src/gt5_replay_read.h#L44)
- [`gt5_replay::Bits::real()`](../../GT5/src/gt5_replay_read.h#L45)
- [`gt5_replay::Bits::over()`](../../GT5/src/gt5_replay_read.h#L46)
- [`gt5_replay::Bits::at()`](../../GT5/src/gt5_replay_read.h#L47)
- [`gt5_replay::Bits::size()`](../../GT5/src/gt5_replay_read.h#L48)
- [`gt5_replay::Cut::cut(double v, double rest)`](../../GT5/src/gt5_replay_read.h#L58): v is the exact result, rounded to a double; rest: what that left out
- [`gt5_replay::Cut::sum(double a, double b)`](../../GT5/src/gt5_replay_read.h#L68)
- [`gt5_replay::Cut::add(float a, float b)`](../../GT5/src/gt5_replay_read.h#L69)
- [`gt5_replay::Cut::mul(float a, float b)`](../../GT5/src/gt5_replay_read.h#L70): 48 bits: exact
- [`gt5_replay::Cut::mad(float a, float b, float c)`](../../GT5/src/gt5_replay_read.h#L71)
- [`gt5_replay::Cut::apart(float a, float b)`](../../GT5/src/gt5_replay_read.h#L72)
- [`gt5_replay::Step::adapt(float& scale, float q, float least, float most, float shrink, float grow)`](../../GT5/src/gt5_replay_read.h#L78)
- [`gt5_replay::Reader::open(const uint8_t* d, size_t n)`](../../GT5/src/gt5_replay_read.h#L103)
- [`gt5_replay::Reader::frame()`](../../GT5/src/gt5_replay_read.h#L121)
- [`gt5_replay::Reader::cars()`](../../GT5/src/gt5_replay_read.h#L122)
- [`gt5_replay::Reader::car(int i)`](../../GT5/src/gt5_replay_read.h#L123)
- [`gt5_replay::Reader::entry(int i)`](../../GT5/src/gt5_replay_read.h#L124)
- [`gt5_replay::Reader::why()`](../../GT5/src/gt5_replay_read.h#L125)
- [`gt5_replay::Reader::bits_at()`](../../GT5/src/gt5_replay_read.h#L126)
- [`gt5_replay::Reader::bits_all()`](../../GT5/src/gt5_replay_read.h#L127)
- [`gt5_replay::Reader::file_kind()`](../../GT5/src/gt5_replay_read.h#L128)
- [`gt5_replay::Reader::race_kind()`](../../GT5/src/gt5_replay_read.h#L129)
- [`gt5_replay::Reader::entry_kind()`](../../GT5/src/gt5_replay_read.h#L130)
- [`gt5_replay::Reader::car_kind()`](../../GT5/src/gt5_replay_read.h#L131)
- [`gt5_replay::Reader::no(const char* w)`](../../GT5/src/gt5_replay_read.h#L133)
- [`gt5_replay::Reader::u32(size_t o)`](../../GT5/src/gt5_replay_read.h#L135)
- [`gt5_replay::Reader::align()`](../../GT5/src/gt5_replay_read.h#L137): A whole frame begins at a byte: its first bit did already, or some empty ones and another first bit follow.
- [`Reader::raceState()`](../../GT5/src/gt5_replay_read.h#L156)
- [`Reader::racePlace()`](../../GT5/src/gt5_replay_read.h#L167)
- [`Reader::raceKey()`](../../GT5/src/gt5_replay_read.h#L168)
- [`Reader::raceStep()`](../../GT5/src/gt5_replay_read.h#L179)
- [`Reader::entryAll(Entry& e)`](../../GT5/src/gt5_replay_read.h#L192)
- [`Reader::entryStep(Entry& e)`](../../GT5/src/gt5_replay_read.h#L209)
- [`Reader::poseAll(Pose& p)`](../../GT5/src/gt5_replay_read.h#L225)
- [`Reader::poseStep(Pose& p, float* vs, float* ss)`](../../GT5/src/gt5_replay_read.h#L232)
- [`Reader::poseStepSpu(Pose& p, float* vs, float* ss)`](../../GT5/src/gt5_replay_read.h#L277): The same bits, the SPU's arithmetic: in this order, a product and a sum in one.
- [`Reader::carBody(Car& c)`](../../GT5/src/gt5_replay_read.h#L321)
- [`Reader::carParts(Car&)`](../../GT5/src/gt5_replay_read.h#L346)
- [`Reader::carFlags()`](../../GT5/src/gt5_replay_read.h#L351)
- [`Reader::carPads()`](../../GT5/src/gt5_replay_read.h#L352)
- [`Reader::carMarks()`](../../GT5/src/gt5_replay_read.h#L353)
- [`Reader::carKey(Car& c)`](../../GT5/src/gt5_replay_read.h#L362)
- [`Reader::carStep(Car& c)`](../../GT5/src/gt5_replay_read.h#L406)
- [`Reader::next()`](../../GT5/src/gt5_replay_read.h#L444)

## gt5_replayend.cpp

[GT5/src/gt5\_replayend.cpp](../../GT5/src/gt5_replayend.cpp), 192 lines, tried by [test\_replayend.cpp](../../GT5/linux/test_replayend.cpp)

A replay whose recording can't be read any further.

A replay is a recording of what every car did, one entry for each 60th of a second. When an entry makes no sense, the game's own step (Europe 1.00: 0x0028B448) sets the replay's time past its end, so that it is over, and answers with no state of the race. That alone ends badly: the failed read has already written nonsense into the state the cars are drawn from, and until the replay is taken away the step is asked again, picture after picture, reads on from the middle of the broken entry and sooner or later "succeeds". Writes to address 0x34 follow and the game ends itself, or the next replay stays black. So the state is kept before every step of a replay (up to 464 KB, 60 times a second) and put back when the read fails, and that play isn't read any further: the last good picture stands until the menu comes.

In the log: `[replay]`

- [`ok(uint32_t ea)`](../../GT5/src/gt5_replayend.cpp#L47)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_replayend.cpp#L48)
- [`here()`](../../GT5/src/gt5_replayend.cpp#L54)
- [`now_us()`](../../GT5/src/gt5_replayend.cpp#L63)
- [`now_ms()`](../../GT5/src/gt5_replayend.cpp#L64)
- [`said_rounding(bool plays)`](../../GT5/src/gt5_replayend.cpp#L87): A recording is only played as it was made when both are worked out with the same rounding: 0x1F80 is the usual one.
- [`said_cost()`](../../GT5/src/gt5_replayend.cpp#L102): a play is over
- [`gt5_pre_replay_step(ppu_context* ctx)`](../../GT5/src/gt5_replayend.cpp#L115): wrap:replay\_step in src/native/ppu\_natives.txt: r3 the race's recorder, r4 the state of the race; -\> the state from now on.
- [`gt5_hook_replay_step(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_replayend.cpp#L155)
- [`gt5_replay_now(Gt5ReplayNow* out)`](../../GT5/src/gt5_replayend.cpp#L177): The clock stands before the last word of what is kept, as the step left it; the picture is made from the step it names and the next one.

## gt5_replayend.h

[GT5/src/gt5\_replayend.h](../../GT5/src/gt5_replayend.h), 13 lines, tried by [test\_replayend.cpp](../../GT5/linux/test_replayend.cpp)

The replay that plays, as its own step sees it (gt5\_replayend.cpp). Asked on the race's thread; used by gt5\_director.cpp.

## gt5_rival_track.h

[GT5/src/gt5\_rival\_track.h](../../GT5/src/gt5_rival_track.h), 729 lines

The road as an own driver needs it (gt5\_rival.cpp): the line the game gives its drivers, how far the road goes to both sides of it, a line of our own between those edges and how it bends. No game in here: it is fed with the two blocks the game keeps of a track (the road surface and the drivers' lines), from its memory or, in the test, from a file.

The plane is the one the cars' physics uses: X, Y and Z up, metres, seen from above angles grow to the left. A place on the road is (s, n): metres along the base line and metres to the left of it.

- [`rival::clampf(float v, float lo, float hi)`](../../GT5/src/gt5_rival_track.h#L19)
- [`rival::wrap_angle(float a)`](../../GT5/src/gt5_rival_track.h#L20)
- [`rival::Block::has(uint32_t o, uint32_t n)`](../../GT5/src/gt5_rival_track.h#L31)
- [`rival::Block::be32(uint32_t o)`](../../GT5/src/gt5_rival_track.h#L32)
- [`rival::Block::le32(uint32_t o)`](../../GT5/src/gt5_rival_track.h#L33)
- [`rival::Block::f(uint32_t w)`](../../GT5/src/gt5_rival_track.h#L34)
- [`rival::Block::bef(uint32_t o)`](../../GT5/src/gt5_rival_track.h#L35)
- [`rival::Block::lef(uint32_t o)`](../../GT5/src/gt5_rival_track.h#L36)
- [`rival::Surface::read(const Block& b)`](../../GT5/src/gt5_rival_track.h#L55)
- [`rival::Surface::index()`](../../GT5/src/gt5_rival_track.h#L78)
- [`rival::Surface::box(size_t t, int* gx0, int* gy0, int* gx1, int* gy1)`](../../GT5/src/gt5_rival_track.h#L107)
- [`rival::Surface::at(float x, float y, float z, float* h, float near_z = 3.0f)`](../../GT5/src/gt5_rival_track.h#L117): What lies at (x, y) closest to the height z: the ground's kind, -1 for nothing within 3 m; its height goes to \*h.
- [`rival::read_line(const Block& b, int which, bool in_memory, std::vector<Piece>* out)`](../../GT5/src/gt5_rival_track.h#L140): The drivers' lines: "ADLN" with the number of lines at +0x14 and their table at +0x18; a line is its number of pieces, 0x40 bytes on the pieces, 64 bytes each and little endian.
- [`rival::lines_size(uint32_t ea, Read read)`](../../GT5/src/gt5_rival_track.h#L168): How many bytes of the game's memory the lines take, from their block's start; 0: it isn't one. read: a word of memory at an address.
- [`rival::lines_block(uint32_t held, Read read)`](../../GT5/src/gt5_rival_track.h#L189): Where the lines' block begins, from what a driver holds: the block itself, or the game's keeper of the lines (+4), which has their set at +4
- [`rival::Track::wrap(int i)`](../../GT5/src/gt5_rival_track.h#L222)
- [`rival::Track::wrap_s(float s)`](../../GT5/src/gt5_rival_track.h#L223)
- [`rival::Track::ahead(float from, float to)`](../../GT5/src/gt5_rival_track.h#L224)
- [`rival::Track::at(const std::vector<float>& a, float s)`](../../GT5/src/gt5_rival_track.h#L225)
- [`rival::Track::locate(float px_, float py_, int* hint, float* s, float* nn, float far = 60.0f)`](../../GT5/src/gt5_rival_track.h#L235): Where (px, py) is: near the place \*hint (-1: anywhere). False: farther than far from the line.
- [`rival::Track::way(float s, int near_, float* dx, float* dy)`](../../GT5/src/gt5_rival_track.h#L267): the road's direction at s, seen from the place near it
- [`rival::Track::place(float s, float nn, float* px_, float* py_)`](../../GT5/src/gt5_rival_track.h#L272)
- [`rival::Track::build(const std::vector<Piece>& pc, const std::vector<std::vector<Piece>>& others, ...)`](../../GT5/src/gt5_rival_track.h#L284): others: the drivers' other lines, only for what they run on.
- [`rival::Track::soft_edges()`](../../GT5/src/gt5_rival_track.h#L320)
- [`rival::Track::find_calm()`](../../GT5/src/gt5_rival_track.h#L334)
- [`rival::Track::find_bends()`](../../GT5/src/gt5_rival_track.h#L343)
- [`rival::Track::usable()`](../../GT5/src/gt5_rival_track.h#L378): A line that leaves the ground, or a road too narrow to race on, is left to the game's own drivers.
- [`rival::Track::rebase()`](../../GT5/src/gt5_rival_track.h#L385)
- [`rival::Track::sample(const std::vector<Piece>& pc)`](../../GT5/src/gt5_rival_track.h#L405): The base line every ds metres.
- [`rival::Track::directions()`](../../GT5/src/gt5_rival_track.h#L476)
- [`rival::Track::edges(const Surface& sf, bool learn)`](../../GT5/src/gt5_rival_track.h#L492): How far the road goes to both sides: walked outwards in steps of half a metre.
- [`rival::Track::make_line(float half)`](../../GT5/src/gt5_rival_track.h#L640): Our own line: between the edges the way that bends least, coarse steps first.
- [`rival::Track::bend_of(const std::vector<float>& w, std::vector<float>* out)`](../../GT5/src/gt5_rival_track.h#L711): How a way n(s) bends, evened out over some 12 m.

## gt5_savever.cpp

[GT5/src/gt5\_savever.cpp](../../GT5/src/gt5_savever.cpp), 127 lines

A save from a later version of the game than the 1.00 code that runs it (Day\_dreamer1217, Discord \#bug-reports, 11 Dec 2026).

In the log: `[null-call]`, `[save]`

- [`be32(const unsigned char* p)`](../../GT5/src/gt5_savever.cpp#L52)
- [`has(const unsigned char* b, size_t n, const char* text)`](../../GT5/src/gt5_savever.cpp#L57)
- [`database(const std::vector<unsigned char>& f, size_t* at, size_t* len)`](../../GT5/src/gt5_savever.cpp#L64): The save's database (its second block) when the file is laid out as a GT5.0 is; empty when it is not.
- [`check()`](../../GT5/src/gt5_savever.cpp#L76)
- [`loaded()`](../../GT5/src/gt5_savever.cpp#L115)

## gt5_showcar.cpp

[GT5/src/gt5\_showcar.cpp](../../GT5/src/gt5_showcar.cpp), 1251 lines, tried by [test\_showcar.cpp](../../GT5/linux/test_showcar.cpp)

A car on show in the menus comes to life: the right trigger starts its engine and revs it, and its lamps are on while it runs (pop-up headlights come up by themselves). At the dealerships, the used car dealer and the car's page in the garage. GT5\_REVS=1 (off by default; launcher and F1: Sound page).

Settings: `GT5_MUTE_BACKGROUND`, `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_REVS_VOLUME`, `GT5_VOLUME`, `PS3_MUTE`

In the log: `[revs]`

- [`nap(int ms)`](../../GT5/src/gt5_showcar.cpp#L93)
- [`now_ms()`](../../GT5/src/gt5_showcar.cpp#L94)
- [`rev_u32(const uint8_t* p)`](../../GT5/src/gt5_showcar.cpp#L101)
- [`rev_u16(const uint8_t* p)`](../../GT5/src/gt5_showcar.cpp#L102)
- [`rev_loops(const std::vector<uint8_t>& b)`](../../GT5/src/gt5_showcar.cpp#L105): The recordings of an .esgx, by rpm. Empty: not one this understands.
- [`RevLayer::set(std::vector<RevLoop> l)`](../../GT5/src/gt5_showcar.cpp#L161)
- [`RevLayer::loudness()`](../../GT5/src/gt5_showcar.cpp#L167)
- [`RevLayer::next(double rpm)`](../../GT5/src/gt5_showcar.cpp#L178): one sample; neighbours in rpm fade into each other
- [`RevSend::next(double shake, uint64_t ms)`](../../GT5/src/gt5_showcar.cpp#L215)
- [`RevSend::engine(double part, float pedal, bool cut, bool stop, uint64_t ms)`](../../GT5/src/gt5_showcar.cpp#L222): part: how far the rpm are from a little over idle to the limit. cut: the limiter holds the engine now.
- [`RevStart::loud(const std::vector<float>& v, size_t a, size_t b)`](../../GT5/src/gt5_showcar.cpp#L248)
- [`RevStart::set(std::vector<float> v)`](../../GT5/src/gt5_showcar.cpp#L256)
- [`RevStart::even()`](../../GT5/src/gt5_showcar.cpp#L280): for a sound that isn't an engine: by its loudest tenth of a second
- [`RevEngine::set(std::vector<RevLoop> e, std::vector<RevLoop> x, double limit)`](../../GT5/src/gt5_showcar.cpp#L303)
- [`RevEngine::set_motor(std::vector<RevLoop> e, std::vector<RevLoop> x, double limit)`](../../GT5/src/gt5_showcar.cpp#L319): As set, for an electric car: only the motor's own recordings.
- [`RevEngine::start()`](../../GT5/src/gt5_showcar.cpp#L328)
- [`RevEngine::play_motor(float* out, int n, float asked, bool stop)`](../../GT5/src/gt5_showcar.cpp#L339): An electric car: what it plays as it is switched on, then its motor, which follows the trigger. Held, the motor comes in early.
- [`RevEngine::play(float* out, int n, float asked, bool stop)`](../../GT5/src/gt5_showcar.cpp#L371): n samples, -1..1. asked: the trigger, 0..1. stop: it dies away.
- [`rev_cars(const std::string& text)`](../../GT5/src/gt5_showcar.cpp#L431): The lines of mods/car\_sounds.txt: model, engine sound number, rev limit, label; a tab between them.
- [`rev_cars_listed()`](../../GT5/src/gt5_showcar.cpp#L447)
- [`rev_be32(const std::vector<uint8_t>& b, uint64_t at)`](../../GT5/src/gt5_showcar.cpp#L464)
- [`rev_text(const std::vector<uint8_t>& b, uint64_t at)`](../../GT5/src/gt5_showcar.cpp#L466): A string of the database's: its length in two bytes, then the text, with a zero at its end or without.
- [`rev_labels(const std::vector<uint8_t>& b)`](../../GT5/src/gt5_showcar.cpp#L476): A table's labels ("GTID", how many, then a place and a row number each).
- [`rev_list(const std::vector<uint8_t> (&f)[kRevFiles])`](../../GT5/src/gt5_showcar.cpp#L487)
- [`rev_got(void* to, const unsigned char* p, size_t n)`](../../GT5/src/gt5_showcar.cpp#L536)
- [`rev_job(ppu_context* ctx)`](../../GT5/src/gt5_showcar.cpp#L538)
- [`load_thread(ppu_context* ctx)`](../../GT5/src/gt5_showcar.cpp#L547)
- [`rev_ask(const std::string (&path)[kRevFiles])`](../../GT5/src/gt5_showcar.cpp#L558)
- [`rev_car(const RevCars& cars, const char* model)`](../../GT5/src/gt5_showcar.cpp#L593)
- [`rev_electric(const RevCar& car)`](../../GT5/src/gt5_showcar.cpp#L602)
- [`rev_sgd(const std::vector<uint8_t>& b)`](../../GT5/src/gt5_showcar.cpp#L610): The recording of a start: an "SGXD" whose sound is AC3.
- [`rev_build(const RevCar& car, const char* model, RevEngine* eng)`](../../GT5/src/gt5_showcar.cpp#L623): What came of the job into \*eng. false: nothing to play for this car.
- [`rev_mute()`](../../GT5/src/gt5_showcar.cpp#L642): PS3\_MUTE (tests): what goes to the device are zeros and nothing else, as in cellAudio.c.
- [`rev_front()`](../../GT5/src/gt5_showcar.cpp#L649): The game's window has the keyboard (GT5\_MUTE\_BACKGROUND), asked as cellAudio.c does.
- [`rev_level()`](../../GT5/src/gt5_showcar.cpp#L666): How loud, from the settings as they are now: the game's own volume goes by its square (cellAudio.c, audio\_apply\_volume).
- [`rev_part(const float* mono, float level, float* loud, short* out)`](../../GT5/src/gt5_showcar.cpp#L679): One part for the device, 16 bits, the same left and right. loud: what the part before ended with.
- [`RevOut::there()`](../../GT5/src/gt5_showcar.cpp#L701)
- [`RevOut::open()`](../../GT5/src/gt5_showcar.cpp#L702)
- [`RevOut::close()`](../../GT5/src/gt5_showcar.cpp#L727)
- [`RevOut::gone()`](../../GT5/src/gt5_showcar.cpp#L735)
- [`RevOut::part()`](../../GT5/src/gt5_showcar.cpp#L736)
- [`RevOut::send()`](../../GT5/src/gt5_showcar.cpp#L741)
- [`RevOut::wait()`](../../GT5/src/gt5_showcar.cpp#L746): until a part has been played
- [`RevOut::there()`](../../GT5/src/gt5_showcar.cpp#L752)
- [`RevOut::open()`](../../GT5/src/gt5_showcar.cpp#L753)
- [`RevOut::close()`](../../GT5/src/gt5_showcar.cpp#L771)
- [`RevOut::gone()`](../../GT5/src/gt5_showcar.cpp#L776): it never comes back by itself
- [`RevOut::part()`](../../GT5/src/gt5_showcar.cpp#L777): SDL queues without end
- [`RevOut::send()`](../../GT5/src/gt5_showcar.cpp#L778)
- [`RevOut::wait()`](../../GT5/src/gt5_showcar.cpp#L779)
- [`RevOut::said(const char* why)`](../../GT5/src/gt5_showcar.cpp#L781)
- [`rev_thread()`](../../GT5/src/gt5_showcar.cpp#L788)
- [`engine_runs()`](../../GT5/src/gt5_showcar.cpp#L913)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_showcar.cpp#L927)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_showcar.cpp#L928)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_showcar.cpp#L929)
- [`wid_ok(uint32_t p)`](../../GT5/src/gt5_showcar.cpp#L932): A pointer to a widget: in the game's heap (what other kinds of widgets keep in the same places, floats for instance, isn't).
- [`widget_class(uint32_t w)`](../../GT5/src/gt5_showcar.cpp#L935): The type name of a widget's class (vtable\[-1\] = type info, its second word = the name), "" if it has none.
- [`is(uint32_t w, const char* cls)`](../../GT5/src/gt5_showcar.cpp#L945)
- [`shown(uint32_t w)`](../../GT5/src/gt5_showcar.cpp#L946)
- [`holds(uint32_t w)`](../../GT5/src/gt5_showcar.cpp#L947)
- [`at(uint32_t w, float x, float y, float wide, float high)`](../../GT5/src/gt5_showcar.cpp#L951): Is the box of a widget that lies on the page itself, or on a group over all of it, this one? In pixels; the game has it in those, or in parts of the group's (sizes up to 1, the place then too). A width or height of 0
- [`each(uint32_t group, int* left, F f)`](../../GT5/src/gt5_showcar.cpp#L960): What a group holds, one after the other, while \*left lasts and as long as it is this group's.
- [`is_call(uint32_t w)`](../../GT5/src/gt5_showcar.cpp#L971): bl
- [`argument(uint32_t ref, uint32_t reg, uint32_t toc)`](../../GT5/src/gt5_showcar.cpp#L974): What the call that the instruction at ref prepares gets in r\<reg\>: an address made there (lis, addi), or a word of the table toc.
- [`command_function(uint32_t code)`](../../GT5/src/gt5_showcar.cpp#L990): The command function: scene in r3 (its interpreter lies at +0x40), the text in r4.
- [`scene_method(uint32_t opd, SceneCall* out)`](../../GT5/src/gt5_showcar.cpp#L1009): The script's method behind that descriptor: one of the 3D view's (it names the class), and in it the call that hands the command on.
- [`find_scene_call(SceneCall* out)`](../../GT5/src/gt5_showcar.cpp#L1042): From the name the method has for the menus' scripts to its descriptor: the next argument where both are handed over, made there (2.11, 2.17) or taken from the program's table (1.00, Asia 2.01).
- [`scene_command(ppu_context* ctx, uint32_t face, const char* text)`](../../GT5/src/gt5_showcar.cpp#L1065): One command for the view's scene. The text is copied by the game; it lies in a frame of our own, clear of what the caller may keep under its stack pointer.
- [`car_on_show(ppu_context* ctx, uint32_t face, const char* car)`](../../GT5/src/gt5_showcar.cpp#L1093): A car is on show in the view `face`, called `car` in its scene ("" = the one that is there): the right trigger revs it, and its lamps are on while the engine runs. A command at most every 40 ms
- [`dealer_page(ppu_context* ctx, uint32_t page)`](../../GT5/src/gt5_showcar.cpp#L1113): The dealerships: the list of cars, or one car, in a 3D view. The makes are on this page as well: both of those are faded out then.
- [`used_page(ppu_context* ctx, uint32_t page)`](../../GT5/src/gt5_showcar.cpp#L1133): The used car dealer: the list of cars and the chosen car are one page, faded over each other. The car stands in the page's 3D view, which is hidden with the list; its specs are a table 980 wide.
- [`own_car_page(ppu_context* ctx, uint32_t page)`](../../GT5/src/gt5_showcar.cpp#L1154): One of the player's own cars (Garage, a car's page): the car in a 3D view, its figures on the right in a list 460 wide, a dark strip with the buttons 136 high at the bottom. A page of its own
- [`page_log(uint32_t page)`](../../GT5/src/gt5_showcar.cpp#L1170): GT5\_REVS\_LOG=1: a page with a 3D view in it that isn't one of those three, once for each set of widgets: what lies on it and in the groups over all of it, class and box.
- [`gt5_showcar_wanted(void)`](../../GT5/src/gt5_showcar.cpp#L1196)
- [`gt5_showcar_found(void)`](../../GT5/src/gt5_showcar.cpp#L1197)
- [`gt5_showcar_start(uint32_t opacity, uint32_t vis_word, uint32_t vis_bit)`](../../GT5/src/gt5_showcar.cpp#L1200): What gt5\_hud.cpp found in this executable, once at the start. 1: the pages have to be handed over.
- [`gt5_showcar_page(ppu_context* ctx, uint32_t page)`](../../GT5/src/gt5_showcar.cpp#L1223): A page is drawn (the drawing thread).
- [`gt5_showcar_path_seen(const char* path)`](../../GT5/src/gt5_showcar.cpp#L1240): Every path the game looks up (gt5\_modfiles.cpp: the game holds its device list's lock, so a copy at most).

## gt5_showcar.h

[GT5/src/gt5\_showcar.h](../../GT5/src/gt5_showcar.h), 20 lines, tried by [test\_showcar.cpp](../../GT5/linux/test_showcar.cpp)

The car on show in the menus: its engine and its lamps (gt5\_showcar.cpp).

## gt5_skin_model.h

[GT5/src/gt5\_skin\_model.h](../../GT5/src/gt5_skin_model.h), 139 lines

The small pictures of a car from the older games, out of its model file (MDL3) as it lies on the disc: which there are, where, what they are called for the renderers, and which belong together. Free of the game and of Windows. Every number of the file is checked before it is used.

Such a picture is known by its name in the file ("/ps3tex/": all of the older games' cars have it, none of the new ones), and has no smaller versions. The format is written down in wip\_v0102/deck1221/sixty/own3d/DESIGN.md.

- [`skin::Bytes::has(uint64_t at, uint64_t len)`](../../GT5/src/gt5_skin_model.h#L28)
- [`skin::Bytes::u32(uint64_t at)`](../../GT5/src/gt5_skin_model.h#L29)
- [`skin::Bytes::u16(uint64_t at)`](../../GT5/src/gt5_skin_model.h#L30)
- [`skin::Bytes::says(uint64_t at, const char* what)`](../../GT5/src/gt5_skin_model.h#L31): the text at `at` holds it
- [`skin::read_car(const uint8_t* file, size_t size, Car& car)`](../../GT5/src/gt5_skin_model.h#L41): false: not a car of the older games (or nothing in it to make sharper). Quick: the loading threads ask it for every file.
- [`skin::open_old(const uint8_t* s, int format, int w, int h, Picture& out)`](../../GT5/src/gt5_skin_model.h#L92): DXT1 and DXT5 into 8 bits a part. parts 3: it has no see-through point
- [`skin::levels_for(int w, int h, int scale)`](../../GT5/src/gt5_skin_model.h#L125): How many versions a new picture is kept in: its own size, the old one's, and two smaller ones, so that a car far away doesn't flicker.
- [`skin::bytes_for(int w, int h, int scale)`](../../GT5/src/gt5_skin_model.h#L131)

## gt5_skincar.cpp

[GT5/src/gt5\_skincar.cpp](../../GT5/src/gt5_skincar.cpp), 276 lines

Sharper pictures for the cars that came from the older games ("standard" cars), made on this PC from the car the game has just loaded. Nothing of the game is shipped: without the player's own disc there is nothing to draw them from.

How it goes. Every packed file comes past gt5\_unpack.cpp whole; a car of that kind is known by the names of its pictures (gt5\_skin\_model.h). Its small pictures are copied, and the loading goes on. One thread of the lowest priority looks for the car on the disk (textures/made, gt5\_skin\_file.h); one that is not there is drawn anew at two or four times the size (gt5\_skin.h: what it does and why it can't invent anything), packed for the card, written, and given to the renderers (the runtime's rsx\_texmade.h), which draw it from then on. Until then, and wherever anything fails, the game's own pictures are drawn.

Settings: `GT5_DETAIL`, `GT5_SHARP_CARS`, `GT5_UNPACK`, `LD_TEX_DETAIL`

In the log: `[skincar]`

- [`now_s()`](../../GT5/src/gt5_skincar.cpp#L72)
- [`choice()`](../../GT5/src/gt5_skincar.cpp#L74): once, when the first such car comes: the renderer has said by then which card it is
- [`give(const std::filesystem::path& file, const skin::NewCar& c)`](../../GT5/src/gt5_skincar.cpp#L95)
- [`names(Want& w)`](../../GT5/src/gt5_skincar.cpp#L102)
- [`look()`](../../GT5/src/gt5_skincar.cpp#L112): The newly come ones: what lies on the disk is given at once.
- [`breath()`](../../GT5/src/gt5_skincar.cpp#L135): Every few milliseconds while a car is drawn.
- [`make(Want& w)`](../../GT5/src/gt5_skincar.cpp#L144)
- [`job()`](../../GT5/src/gt5_skincar.cpp#L202)
- [`gt5_skincar_found(void)`](../../GT5/src/gt5_skincar.cpp#L240): the menu's row
- [`seen(const uint8_t* file, size_t size)`](../../GT5/src/gt5_skincar.cpp#L252): From gt5\_unpack.cpp, on the thread that loads: a file as it lies on the disc.
- [`gt5_skincar_seen(const uint8_t* file, size_t size)`](../../GT5/src/gt5_skincar.cpp#L272)

## gt5_skincar.h

[GT5/src/gt5\_skincar.h](../../GT5/src/gt5_skincar.h), 29 lines

What a PC gets of the sharper pictures (gt5\_skincar.cpp), as a plain function a test can ask alone.

- [`skincar::choose(const char* setting, bool low, unsigned mb, bool shared, unsigned threads)`](../../GT5/src/gt5_skincar.h#L14): setting: GT5\_SHARP\_CARS ("" by itself, "0" off, "2", "4"). low: the picture settings are at Low. mb, shared: the card (rsx\_card\_known).

## gt5_timeline.cpp

[GT5/src/gt5\_timeline.cpp](../../GT5/src/gt5_timeline.cpp), 191 lines, tried by [test\_timeline.cpp](../../GT5/linux/test_timeline.cpp)

A few frames of a slow race, step by step, in the log.

The game's thread waits for SPU jobs, those wait for reports of the drawing, and the drawing waits for commands that SPU jobs write. When no thread is busy all the time, a frame is as long as the longest way through all of them, and no count of who is busy shows that way. This does: 80 ms of the runtime's timeline (ps3emu/ps3\_ftrace.h), written so that scripts/timeline\_report.py can draw it again:

In the log: `[tl]`

- [`Letters::put(char* out, size_t n, uint32_t x)`](../../GT5/src/gt5_timeline.cpp#L44)
- [`Row::Row(FILE* file, const char* n)`](../../GT5/src/gt5_timeline.cpp#L59)
- [`Row::~Row()`](../../GT5/src/gt5_timeline.cpp#L60)
- [`Row::end()`](../../GT5/src/gt5_timeline.cpp#L61)
- [`Row::add(const char* head, uint64_t t0, uint64_t t1, const char* tail)`](../../GT5/src/gt5_timeline.cpp#L66): ns from the start
- [`gt5_timeline(unsigned thread_id, double fps, FILE* out)`](../../GT5/src/gt5_timeline.cpp#L79)
- [`gt5_timeline(unsigned, double, FILE*)`](../../GT5/src/gt5_timeline.cpp#L189)

## gt5_timeline.h

[GT5/src/gt5\_timeline.h](../../GT5/src/gt5_timeline.h), 8 lines, tried by [test\_timeline.cpp](../../GT5/linux/test_timeline.cpp)

gt5\_busy.cpp's question to gt5\_timeline.cpp.

## gt5_tyre_model.h

[GT5/src/gt5\_tyre\_model.h](../../GT5/src/gt5_tyre_model.h), 242 lines

What a tyre goes through (GT5\_TYRES, gt5\_tyres.cpp): heat, pressure, wear, flat spots, marbles. One wheel, no game in here, so a test can drive it (GT5/linux/test\_tyres.cpp).

Three strips of tread (inside, middle, outside), the carcass under them, the air in it. All amounts are for one newton of the load the wheel usually carries, so a kart and a Le Mans car go by the same numbers.

- [`tyre::clamp(float v, float lo, float hi)`](../../GT5/src/gt5_tyre_model.h#L28)
- [`tyre::gone(float x)`](../../GT5/src/gt5_tyre_model.h#L30): How much of the way to where it is going something is after so many time constants: 1 - e^-x, near enough, for any x from 0 up.
- [`tyre::ramp(float v, float a, float b)`](../../GT5/src/gt5_tyre_model.h#L31)
- [`tyre::compound(float mu, float wear)`](../../GT5/src/gt5_tyre_model.h#L46)
- [`tyre::Wheel::fresh(const Compound& c, float degrees, float outside)`](../../GT5/src/gt5_tyre_model.h#L102): New tyres, as warm as given.
- [`tyre::Wheel::tread()`](../../GT5/src/gt5_tyre_model.h#L115)
- [`tyre::Wheel::wear()`](../../GT5/src/gt5_tyre_model.h#L116)
- [`tyre::Wheel::flat()`](../../GT5/src/gt5_tyre_model.h#L118): The deepest flat spot, mm.
- [`tyre::Wheel::flat_at(float t)`](../../GT5/src/gt5_tyre_model.h#L120): How much less the wheel stands up on the road where it touches now, mm, at any point of the turn: for the shake.
- [`tyre::Wheel::warmth(const Compound& c, float t, float water)`](../../GT5/src/gt5_tyre_model.h#L129): What the warmth of a strip leaves of the grip.
- [`tyre::Wheel::left(float w)`](../../GT5/src/gt5_tyre_model.h#L139): What the wear leaves of it.
- [`tyre::Wheel::step(const Compound& c, const In& n)`](../../GT5/src/gt5_tyre_model.h#L141)
- [`tyre::Wheel::gauge(const Compound& c)`](../../GT5/src/gt5_tyre_model.h#L229): On the scale of the game's own tyre gauge: up to 80 cold, 120 just right, 150 too hot.
- [`tyre::Wheel::gauge_of(const Compound& c, float degrees)`](../../GT5/src/gt5_tyre_model.h#L233)
