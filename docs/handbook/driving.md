# Driving and controllers

Pads, wheels, vibration, grip, driving aids, the car data for other programs. 18 files, 285 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_autopilot.cpp](#gt5_autopilotcpp) | The game's AI drives the player's car, on and off at any moment of a race (Giovana 575's request, 17 Dec 2026). Off at every start unless GT5\_AUTOPILOT=1 |
| [gt5\_driven.h](#gt5_drivenh) | Does the player drive? The rule of the F1 menu's pause and of the port's own displays (pedals, radar, sector times, cards, spotter), on its own for ... |
| [gt5\_grip.cpp](#gt5_gripcpp) | Tyre grip (wants \#37, "you are driving on ice"): GT5\_GRIP\_COMFORT, GT5\_GRIP\_SPORTS and GT5\_GRIP\_RACING, each a percent |
| [gt5\_gt7.h](#gt5_gt7h) | The player's car in Gran Turismo 7's "Simulator Interface" packet, for programs made for GT7 (dashboards, SimHub's GT7 game, motion and shaker programs). |
| [gt5\_hardcore.cpp](#gt5_hardcorecpp) | The hardcore career (GT5\_HARDCORE, the mod "Hardcore career"). Off: nothing is touched. |
| [gt5\_hardcore.h](#gt5_hardcoreh) | The changes of the hardcore career (gt5\_hardcore.cpp), made in the bytes of a file as it was loaded and always at the same length. |
| [gt5\_hardmode.cpp](#gt5_hardmodecpp) | Opponents that fight (GT5\_HARD\_MODE: 1 Hard, 2 Brutal; the mod "Hard mode"). Off: nothing is touched. |
| [gt5\_hardmode.h](#gt5_hardmodeh) | The numbers of Hard mode, apart from the game so that a test can run them. |
| [gt5\_moves.cpp](#gt5_movescpp) | What moves in a race, step by step, for the renderer (libs/video/rsx\_moves.h in the runtime). |
| [gt5\_moves.h](#gt5_movesh) | What moves in a race, step by step, for the renderer: gt5\_highfps.cpp calls these at its wrappers' places. |
| [gt5\_padmap.cpp](#gt5_padmapcpp) | The controller's driving buttons: which buttons GT5 accelerates, brakes and shifts with, and when it is driving. cellPad.c (PAD\_TRIGGERS) uses both |
| [gt5\_padtime.cpp](#gt5_padtimecpp) | The controller is read closer to the moment the race uses it: less delay between hand and car. |
| [gt5\_padtime.h](#gt5_padtimeh) | When the controller is read: the rule of gt5\_padtime.cpp on its own, for linux/test\_padtime.cpp. |
| [gt5\_stepblend.cpp](#gt5_stepblendcpp) | What a race shows from its newest step only, above 60 pictures a second: the things at the course (cones, boards) and the needles and bars of the race display. |
| [gt5\_telemetry.cpp](#gt5_telemetrycpp) | The player's car, read from the game once per update of its driver |
| [gt5\_telemetry.h](#gt5_telemetryh) | The player's car as gt5\_telemetry.cpp reads it from the game, for the UDP output there and for the in-game menu's pedal display and lap time difference ... |
| [gt5\_vibration.cpp](#gt5_vibrationcpp) | The game's own limit on long vibration: log lines about it (GitHub \#69), and the setting "Long vibration" (GT5\_VIBRATION\_STEADY=1), which keeps it at full ... |
| [gt5\_vibration.h](#gt5_vibrationh) | What the log says about the game's vibration: see gt5\_vibration.cpp. No game memory in here. |

## gt5_autopilot.cpp

[GT5/src/gt5\_autopilot.cpp](../../GT5/src/gt5_autopilot.cpp), 378 lines

The game's AI drives the player's car, on and off at any moment of a race (Giovana 575's request, 17 Dec 2026). Off at every start unless GT5\_AUTOPILOT=1; setAuto is hooked when it is first switched on.

The same bytes say whether the player drives at all (gt5\_driven.h), for the F1 menu's pause and the port's own displays: the first getter below is wrapped from the start for that.

Settings: `GT5_AUTOPILOT`, `GT5_LAN`

In the log: `[autopilot]`

- [`now_s()`](../../GT5/src/gt5_autopilot.cpp#L96)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_autopilot.cpp#L101)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_autopilot.cpp#L102)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_autopilot.cpp#L107)
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_autopilot.cpp#L113)
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_autopilot.cpp#L115)
- [`driver_of(uint32_t self, double now)`](../../GT5/src/gt5_autopilot.cpp#L124): s\_mx held
- [`set_auto(ppu_context* ctx, uint32_t self, int on)`](../../GT5/src/gt5_autopilot.cpp#L144): The game's setAuto(on) on this driver, as a call from the function whose place our wrapper has taken: a frame of our own under the caller's, and the registers that function must keep put back.
- [`step(ppu_context* ctx, uint32_t self)`](../../GT5/src/gt5_autopilot.cpp#L161): Once each update of a player's driver, with a car.
- [`getter_hook(ppu_context* ctx)`](../../GT5/src/gt5_autopilot.cpp#L218)
- [`set_hook(ppu_context* ctx)`](../../GT5/src/gt5_autopilot.cpp#L233): The game's own setAuto calls (ours go straight to the function).
- [`wrap()`](../../GT5/src/gt5_autopilot.cpp#L250)
- [`driven()`](../../GT5/src/gt5_autopilot.cpp#L259): The F1 menu asks as it opens, and goes on asking while it is open.
- [`find_all()`](../../GT5/src/gt5_autopilot.cpp#L273)
- [`gt5_race_shown(void)`](../../GT5/src/gt5_autopilot.cpp#L332): The port's own displays have their place on the screen: the race display is there and the player has had the car. Not known in this executable, or a replay: as soon as the race display is there.
- [`gt5_race_hands(void)`](../../GT5/src/gt5_autopilot.cpp#L341): The player has the car, or the autopilot they switched on: 1 yes, 0 no, -1 not known in this executable. Any thread.
- [`gt5_drivers_here(void)`](../../GT5/src/gt5_autopilot.cpp#L349): How many players drive on this PC right now: two with split screen (gt5\_courselive.cpp asks before it changes the track).
- [`gt5_autopilot_found(void)`](../../GT5/src/gt5_autopilot.cpp#L358)
- [`gt5_autopilot_lan(void)`](../../GT5/src/gt5_autopilot.cpp#L359): LAN play: not there
- [`gt5_autopilot_on(void)`](../../GT5/src/gt5_autopilot.cpp#L360)
- [`gt5_autopilot_set(int on)`](../../GT5/src/gt5_autopilot.cpp#L363): 1 on, 0 off, -1 not possible (LAN play, or not in this executable).
- [`gt5_autopilot_state(void)`](../../GT5/src/gt5_autopilot.cpp#L372): 0 off, 1 on but not driving (no race, the start, the pits, a replay), 2 the AI drives the player's car.

## gt5_driven.h

[GT5/src/gt5\_driven.h](../../GT5/src/gt5_driven.h), 54 lines, tried by [test\_driven.cpp](../../GT5/linux/test_driven.cpp)

Does the player drive? The rule of the F1 menu's pause and of the port's own displays (pedals, radar, sector times, cards, spotter), on its own for linux/test\_driven.cpp. gt5\_autopilot.cpp feeds it with every update of a player's driver object.

The race display comes up with the cameras before a race already, and the car moves behind the page before that one. What tells the three apart is the driver object: until the go the game holds the car or its AI has it, in the pits and after the finish too.

hands the controller has the car now, or the autopilot the player switched on: the menu may pause the race show hands, once in this race: the displays are there, and stay through a pit stop

Two players on one screen have a driver each: one of them is enough.

- [`gt5_driven::update(uint32_t self, double now, bool mine, bool display)`](../../GT5/src/gt5_driven.h#L28): An update of the driver `self`. mine: neither held nor driven by the game's AI. display: the race display is on the screen.
- [`gt5_driven::hands(double now)`](../../GT5/src/gt5_driven.h#L43)
- [`gt5_driven::show(double now)`](../../GT5/src/gt5_driven.h#L48)

## gt5_grip.cpp

[GT5/src/gt5\_grip.cpp](../../GT5/src/gt5_grip.cpp), 152 lines

Tyre grip (wants \#37, "you are driving on ice"): GT5\_GRIP\_COMFORT, GT5\_GRIP\_SPORTS and GT5\_GRIP\_RACING, each a percent (50..200; unset or 100 = the game's own) of the grip level of that family of tyres. Read at start.

The game's tyre compounds are rows of its car database's TIRECOMPOUND table (125-byte rows, 77 of them in Europe 1.00), each shared by every car on that compound, AI cars included. Byte +1 rises with the compound's grip (Comfort Hard / Medium / Soft 100 / 110 / 120, Sports Hard / Medium / Soft 130 / 140 / 150, Sports Super Soft 155, Racing Hard / Medium / Soft 160 / 170 / 180, Racing Super Soft 185; F1 slicks 202..219; rain, dirt and snow lower): that it is the level the tyre physics reads is likely, not proven. The rows are changed as the game hands them out, by gt5\_carstats.cpp's two row hooks, as a car-stats mod would change them; the game's files are not touched.

Settings: `GT5_GRIP_COMFORT`, `GT5_GRIP_RACING`, `GT5_GRIP_SPORTS`, `GT5_LAN`

In the log: `[grip]`

- [`guest_ok(uint32_t ea)`](../../GT5/src/gt5_grip.cpp#L62)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_grip.cpp#L63)
- [`env_on(const char* k)`](../../GT5/src/gt5_grip.cpp#L69)
- [`read_pct(const char* key)`](../../GT5/src/gt5_grip.cpp#L76): A family's percent: unset, 100 or not a number = 0 (the game's); else 50..200.
- [`gt5_grip_rows(const char** labels, int* pct, const char** keys, int max)`](../../GT5/src/gt5_grip.cpp#L94): For gt5\_carstats.cpp, once at load: the compound rows to change (their labels), each with its percent and setting. 0: none (no setting on, or this run can't have them: LAN play, ghost sharing, no race-entry wrap).
- [`gt5_grip_now(void)`](../../GT5/src/gt5_grip.cpp#L126): For gt5\_carstats.cpp: whether a compound row read now takes the settings (the race last entered is not a trial).
- [`gt5_grip_race_enter(ppu_context* ctx)`](../../GT5/src/gt5_grip.cpp#L129): From gt5\_racecars.cpp's gt5\_pre\_race\_enter (a car about to enter a race; r3 = Organizer::Impl).

## gt5_gt7.h

[GT5/src/gt5\_gt7.h](../../GT5/src/gt5_gt7.h), 147 lines

The player's car in Gran Turismo 7's "Simulator Interface" packet, for programs made for GT7 (dashboards, SimHub's GT7 game, motion and shaker programs). Used by gt5\_telemetry.cpp with GT5\_TELEMETRY=gt7; kept apart, with no game or runtime code in it, so that a small test program can build packets too.

The layout and the packet encryption are as the GT7 community documented them (sources in the tracker job's notes and docs/FAQ.md); this code is written here. A program sends one byte to UDP port 33739 ("A", "B" or "\~": which packet it wants); the packets then go to its address, port 33740, encrypted with Salsa20 (key: the first 32 bytes of the text below, nonce: a word of the packet itself). What GT5 doesn't have is zero.

- [`gt7::rotl(uint32_t v, int n)`](../../GT5/src/gt5_gt7.h#L18)
- [`gt7::rd32(const unsigned char* p)`](../../GT5/src/gt5_gt7.h#L19)
- [`gt7::wr32(unsigned char* p, uint32_t v)`](../../GT5/src/gt5_gt7.h#L20)
- [`gt7::wr16(unsigned char* p, int v)`](../../GT5/src/gt5_gt7.h#L21)
- [`gt7::wrf(unsigned char* p, float f)`](../../GT5/src/gt5_gt7.h#L22)
- [`gt7::salsa20_xor(const unsigned char key[32], const unsigned char nonce[8], unsigned char* data, int n)`](../../GT5/src/gt5_gt7.h#L25): Salsa20/20 (D. J. Bernstein's specification), 32-byte key, 8-byte nonce, block counter from 0: xors n bytes.
- [`gt7::home_sender(uint32_t a)`](../../GT5/src/gt5_gt7.h#L59): A heartbeat sender gt5\_telemetry.cpp answers without GT5\_TELEMETRY\_ANY=1: an address of the player's own networks, ranges the internet doesn't route, so a forged heartbeat can't turn the game into a sender of 344-byte ...
- [`gt7::size_for(int beat)`](../../GT5/src/gt5_gt7.h#L66): The packet the heartbeat byte asks for: 'A' (and anything else), 'B' or '\~'. Its size and the word its nonce mixes in.
- [`gt7::mix_for(int size)`](../../GT5/src/gt5_gt7.h#L67)
- [`gt7::seal(unsigned char* p, int size, uint32_t seed)`](../../GT5/src/gt5_gt7.h#L70): Encrypts a filled packet in place: seed goes at 0x40 of what is sent.
- [`gt7::build(const Car& c, int size, uint32_t packet_id, uint32_t seed, unsigned char* p)`](../../GT5/src/gt5_gt7.h#L99): Fills and seals one packet of size SIZE\_A, SIZE\_B or SIZE\_T; returns its size.

## gt5_hardcore.cpp

[GT5/src/gt5\_hardcore.cpp](../../GT5/src/gt5_hardcore.cpp), 42 lines

The hardcore career (GT5\_HARDCORE, the mod "Hardcore career"). Off: nothing is touched.

One switch, three rules, each kept by the game itself, because gt5\_modfiles.cpp hands its own files here as they were loaded and gt5\_hardcore.h changes them in the game's memory: - A-Spec races: TCS, ASM, active steering, driving line and skid recovery are fixed off, as in the races that have their own rules. ABS stays the player's choice. - No Restart in the pause menu of a race. Leaving the race is still there. - A car sells for nothing: the garage says that it cannot be sold and offers to remove it. The autopilot does not take the wheel either (gt5\_autopilot.cpp).

Settings: `GT5_HARDCORE`

In the log: `[hardcore]`

- [`gt5_hardcore_wanted(void)`](../../GT5/src/gt5_hardcore.cpp#L27)
- [`gt5_hardcore_found(void)`](../../GT5/src/gt5_hardcore.cpp#L28)
- [`gt5_hardcore_apply(const char* key, unsigned char* buf, uint64_t size)`](../../GT5/src/gt5_hardcore.cpp#L31): A file of the game lies at buf (its path in small letters): what the rules need is changed there.

## gt5_hardcore.h

[GT5/src/gt5\_hardcore.h](../../GT5/src/gt5_hardcore.h), 181 lines

The changes of the hardcore career (gt5\_hardcore.cpp), made in the bytes of a file as it was loaded and always at the same length. No game and nothing of a game in here, so the test runs it as it is.

An event's file: each \<constraint\> says what the driver may use, -1 = the player's own choice. Set here: no TCS, no ASM, no active steering, no driving line, no skid recovery (simulation 1). ABS and the tyre rules stay.

- [`hardcore::event(char* p, size_t n)`](../../GT5/src/gt5_hardcore.h#L26): The numbers changed.
- [`hardcore::Script::Script(uint8_t* p, size_t n)`](../../GT5/src/gt5_hardcore.h#L52)
- [`hardcore::Script::ok()`](../../GT5/src/gt5_hardcore.h#L66)
- [`hardcore::Script::code()`](../../GT5/src/gt5_hardcore.h#L67)
- [`hardcore::Script::size()`](../../GT5/src/gt5_hardcore.h#L68)
- [`hardcore::Script::name(const char* s)`](../../GT5/src/gt5_hardcore.h#L69)
- [`hardcore::Script::op(size_t o, uint8_t op)`](../../GT5/src/gt5_hardcore.h#L74)
- [`hardcore::Script::is(size_t o, uint8_t what, int name)`](../../GT5/src/gt5_hardcore.h#L76): The instruction at o, with this name: where the next one starts, 0 = it is another one.
- [`hardcore::Script::word(size_t o)`](../../GT5/src/gt5_hardcore.h#L87)
- [`hardcore::Script::word(size_t o, uint32_t v)`](../../GT5/src/gt5_hardcore.h#L88)
- [`hardcore::Script::put(size_t o, uint32_t line, uint8_t what, int name, size_t room)`](../../GT5/src/gt5_hardcore.h#L90): Writes an instruction with the source line of the one that was there and its name's number in `room` bytes.
- [`hardcore::Script::least(int name)`](../../GT5/src/gt5_hardcore.h#L100)
- [`hardcore::Script::same(const std::string& a, const char* b)`](../../GT5/src/gt5_hardcore.h#L102)
- [`hardcore::Script::path(uint8_t what)`](../../GT5/src/gt5_hardcore.h#L109)
- [`hardcore::Script::number(size_t* o, uint32_t* v)`](../../GT5/src/gt5_hardcore.h#L110)
- [`hardcore::no_restart(uint8_t* p, size_t n)`](../../GT5/src/gt5_hardcore.h#L127): race\_event.adc. How many places were changed (1, or 0: not the code this knows).
- [`hardcore::no_sale(uint8_t* p, size_t n)`](../../GT5/src/gt5_hardcore.h#L152): gtmode.adc. How many places were changed (the garage's list and the car's own page: 2).
- [`hardcore::file(const std::string& key, uint8_t* p, size_t n)`](../../GT5/src/gt5_hardcore.h#L172): A file of the game as it was loaded: what was changed in it, -1 = a file this has nothing to do with.

## gt5_hardmode.cpp

[GT5/src/gt5\_hardmode.cpp](../../GT5/src/gt5_hardmode.cpp), 358 lines

Opponents that fight (GT5\_HARD\_MODE: 1 Hard, 2 Brutal; the mod "Hard mode"). Off: nothing is touched.

What the game does: when a race is set up, its script makes a car and a driver for each opponent, puts on the tyres the event allows and hands both to the race's entry list (RaceOperator.makeReservation), which copies them. The career's opponents nearly all drive at the most skill there is already (ai\_skill 100), so skill alone changes little: they lose by their cars and by the room they leave.

Settings: `GT5_HARD_MODE`

In the log: `[hard]`

- [`match_forget()`](../../GT5/src/gt5_hardmode.cpp#L74)
- [`guest(uint64_t a)`](../../GT5/src/gt5_hardmode.cpp#L82)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_hardmode.cpp#L83)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_hardmode.cpp#L85)
- [`watts(uint32_t engine)`](../../GT5/src/gt5_hardmode.cpp#L88): The most an engine gives, in watts: its curve is {how many, -\> the speeds in rad/s, -\> the torque at each in Nm}. 0: it doesn't read.
- [`kilos(uint32_t phys)`](../../GT5/src/gt5_hardmode.cpp#L104): A car's weight with its fuel, kg. Where it lies the game's own function says (as gt5\_chat.cpp). 0: not known.
- [`lifted(uint32_t code)`](../../GT5/src/gt5_hardmode.cpp#L120)
- [`toc_near(uint32_t code)`](../../GT5/src/gt5_hardmode.cpp#L128): The r2 a function without a descriptor of its own runs with: the one its neighbours on both sides have.
- [`loaded()`](../../GT5/src/gt5_hardmode.cpp#L147)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_hardmode.cpp#L168)
- [`call(ppu_context* ctx, Lifted fn)`](../../GT5/src/gt5_hardmode.cpp#L170)
- [`softer(ppu_context* ctx, uint32_t car, int step, int least, int* was, int* now)`](../../GT5/src/gt5_hardmode.cpp#L183): One or two compounds softer. Answers the grade in front before and after, for the log.
- [`player_in(ppu_context* ctx, uint32_t list, uint32_t car, int level)`](../../GT5/src/gt5_hardmode.cpp#L210): The race's list: {-\> its entries, how many}, 0xD8 bytes each: +17 the player's, +60 and +B0 its car twice, +98 its driver (all releases).
- [`gt5_hardmode_found(void)`](../../GT5/src/gt5_hardmode.cpp#L233)
- [`gt5_hook_event_game_mode(ppu_context*, uint64_t r3, uint64_t, uint64_t r5, uint64_t)`](../../GT5/src/gt5_hardmode.cpp#L239): The script asked an event for its game mode (r5 0) or set it: r3 the handle of the answer, a whole number.
- [`gt5_event_mode(void)`](../../GT5/src/gt5_hardmode.cpp#L247): For gt5\_tyres.cpp and gt5\_rewind.cpp: 0 a single race, 4 a career race, any other a licence test, a special event, a trial ...; -1 not known.
- [`gt5_hard_engine(uint32_t engine, uint32_t state)`](../../GT5/src/gt5_hardmode.cpp#L250): How much more the engine gives whose state this is (gt5\_chat.cpp, hook:engine\_torque; the race's own threads).
- [`gt5_hard_online(void)`](../../GT5/src/gt5_hardmode.cpp#L265): A race with other people is being set up (gt5\_rain.cpp): nothing of the last one against the computer stays. The game keeps its cars where the last ones were.
- [`gt5_hard_wanted(void)`](../../GT5/src/gt5_hardmode.cpp#L272): The race's data is wanted (gt5\_telemetry.cpp).
- [`gt5_hard_update(const uint32_t* phys, int n, uint32_t mine)`](../../GT5/src/gt5_hardmode.cpp#L275): At every update of the player's car in a race against the computer: the cars' physics states, the player's among them.
- [`gt5_pre_race_reserve(ppu_context* ctx)`](../../GT5/src/gt5_hardmode.cpp#L313): Before an entry is copied into the race's list: r4 the online ID, r6 target, r7 the car, r8 four drivers, r9 the main one.
- [`gt5_hook_race_reserve(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_hardmode.cpp#L357)

## gt5_hardmode.h

[GT5/src/gt5\_hardmode.h](../../GT5/src/gt5_hardmode.h), 80 lines

The numbers of Hard mode, apart from the game so that a test can run them.

- [`gt5hard::get16(const unsigned char* p)`](../../GT5/src/gt5_hardmode.h#L13)
- [`gt5hard::put16(unsigned char* p, int v)`](../../GT5/src/gt5_hardmode.h#L14)
- [`gt5hard::computer(const unsigned char* driver)`](../../GT5/src/gt5_hardmode.h#L16)
- [`gt5hard::tyre(int grade, int step, int least = 0)`](../../GT5/src/gt5_hardmode.h#L19): The grade of tyre to put on instead of this one: so many softer, and at least this one.
- [`gt5hard::least(int players, int level)`](../../GT5/src/gt5_hardmode.h#L28): The hardest tyres an opponent drives with when the player has these: the same on Brutal, one grade harder on Hard. 0: any (the player's aren't known, or are for rain, dirt or snow).
- [`gt5hard::car(unsigned char* data, int level)`](../../GT5/src/gt5_hardmode.h#L36): Power and weight. false: this car has them already.
- [`gt5hard::driver(unsigned char* data, int level, bool has_rough)`](../../GT5/src/gt5_hardmode.h#L46)
- [`gt5hard::match(const float* pw, int n, float mine, int level, float* best)`](../../GT5/src/gt5_hardmode.h#L63)

## gt5_moves.cpp

[GT5/src/gt5\_moves.cpp](../../GT5/src/gt5_moves.cpp), 258 lines, tried by [test\_moves.cpp](../../GT5/linux/test_moves.cpp)

What moves in a race, step by step, for the renderer (libs/video/rsx\_moves.h in the runtime).

GT5's race thread hands a state over 59.94 times a second; the drawing thread shows what lies between the last two. Here the same states are handed to the renderer as well, the moment the race thread hands them over and without the drawing thread: each camera, each car, each of its wheels, as a rotation and a place. So the renderer can bring a finished picture's draws to another moment by itself. Off until somebody asks (rsx\_moves\_want, or RSX\_MOVES=1): one load in each of the places below then.

In the log: `[moves]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_moves.cpp#L46)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_moves.cpp#L47)
- [`guest_ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_moves.cpp#L48)
- [`Lock::Lock()`](../../GT5/src/gt5_moves.cpp#L62)
- [`Lock::~Lock()`](../../GT5/src/gt5_moves.cpp#L63)
- [`learn(uint32_t id, uint8_t kind, uint32_t older, uint32_t newer, uint32_t n_older, ...)`](../../GT5/src/gt5_moves.cpp#L79): Two states of a thing and their numbers.
- [`rd_pose(uint32_t ea, gt5hf::Pose* p)`](../../GT5/src/gt5_moves.cpp#L110)
- [`put(rsx_move* m, uint32_t id, uint8_t kind, uint8_t part, const gt5hf::Pose& p, bool cut, ...)`](../../GT5/src/gt5_moves.cpp#L118)
- [`look_at_spin(const gt5hf::Pose& a, const gt5hf::Pose& b, double should)`](../../GT5/src/gt5_moves.cpp#L131): How far a wheel turned about its own x axis from one state to the next, against what its speed says.
- [`gt5_moves_on(void)`](../../GT5/src/gt5_moves.cpp#L154)
- [`gt5_moves_step(uint32_t now0, uint32_t now1, double t_us, double period_us)`](../../GT5/src/gt5_moves.cpp#L158): The race's thread has just handed a state over
- [`gt5_moves_car(uint32_t car, uint32_t status, uint32_t n_older, uint32_t n_newer)`](../../GT5/src/gt5_moves.cpp#L220): The drawing thread: a car's blended status has just been set up. older, newer: its two states; wheels: each one's older state.
- [`gt5_moves_camera(uint32_t status, uint32_t n_older, uint32_t n_newer)`](../../GT5/src/gt5_moves.cpp#L235): ... and a camera's is about to be used.
- [`gt5_moves_end(uint32_t n_older, uint32_t n_newer)`](../../GT5/src/gt5_moves.cpp#L244): A picture is finished on the drawing thread: its flip request comes next. n: the numbers of the two states it was made from.

## gt5_moves.h

[GT5/src/gt5\_moves.h](../../GT5/src/gt5_moves.h), 11 lines, tried by [test\_moves.cpp](../../GT5/linux/test_moves.cpp)

What moves in a race, step by step, for the renderer: gt5\_highfps.cpp calls these at its wrappers' places.

## gt5_padmap.cpp

[GT5/src/gt5\_padmap.cpp](../../GT5/src/gt5_padmap.cpp), 1066 lines

The controller's driving buttons: which buttons GT5 accelerates, brakes and shifts with, and when it is driving. cellPad.c (PAD\_TRIGGERS) uses both: while GT5 drives, a controller's right trigger feeds the pressure of the button GT5 accelerates with and the left trigger that of the brake button, and the bumpers shift; at every other moment the controller is as on a PS3 pad.

In the log: `[benchmark]`, `[horn]`, `[pad]`, `[pad-dump]`, `[pad-out]`, `[padsteer]`, `[replay-log]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_padmap.cpp#L135)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_padmap.cpp#L142)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_padmap.cpp#L149)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_padmap.cpp#L151)
- [`guest_ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_padmap.cpp#L158): An address the game's heap or image could hold (the guest's user memory), with len bytes after it.
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_padmap.cpp#L164): The first aligned word at or after `from` holding `value`, or 0.
- [`has_code(const uint32_t* words, int n)`](../../GT5/src/gt5_padmap.cpp#L175)
- [`find_vtable(const char* name)`](../../GT5/src/gt5_padmap.cpp#L187): A class's vtable by its C++ type name, or 0. The type information object is {its own vtable, name, ...}; the class's vtable {0, type information, virtual functions...}.
- [`find_update_opd()`](../../GT5/src/gt5_padmap.cpp#L212): InputPort's vtable entry for update() (its third function): the function descriptor's address, or 0.
- [`looks_like_update(uint32_t code)`](../../GT5/src/gt5_padmap.cpp#L229): update() as GT5 compiles it: a stack frame, this-\>assignment read (lwz rN,4(rM)) and the next vtable function called (lwz r11,0xC(r9) ... bctrl), all near the top.
- [`bl_target(uint32_t at)`](../../GT5/src/gt5_padmap.cpp#L253): A bl's target, through one cross-TOC stub (std r2,40(r1); addis r2; addi r2; b target).
- [`find_pause_getter()`](../../GT5/src/gt5_padmap.cpp#L272): The getter, by its instructions (EU 1.00 0x3FFD90 onward; the same code in all four releases here, with or without the nop after its first call): lwz r3,P(r3); li r29,0; cmpwi cr7,r3,0; clrldi r3,r3,32; beq cr7
- [`status_note(uint32_t self)`](../../GT5/src/gt5_padmap.cpp#L316)
- [`status_wrap(ppu_context* ctx)`](../../GT5/src/gt5_padmap.cpp#L326)
- [`status_wraps(std::integer_sequence<int, I...>)`](../../GT5/src/gt5_padmap.cpp#L338)
- [`count_refs(const uint32_t* opd, int n, unsigned* refs)`](../../GT5/src/gt5_padmap.cpp#L346): How often each of the n descriptors (at most 64) is named anywhere in the image: once = by its own table only.
- [`hook_race_status()`](../../GT5/src/gt5_padmap.cpp#L359): Wraps DirectRaceStatus's functions that read this+4 and have a descriptor of their own (no other table or code refers to it, so only calls on this class land in the wrapper). Returns how many.
- [`replay_seen(int k)`](../../GT5/src/gt5_padmap.cpp#L400)
- [`replay_wrap(ppu_context* ctx)`](../../GT5/src/gt5_padmap.cpp#L419)
- [`replay_wraps(std::integer_sequence<int, I...>)`](../../GT5/src/gt5_padmap.cpp#L431)
- [`hook_replay_status()`](../../GT5/src/gt5_padmap.cpp#L438)
- [`race_pause_state()`](../../GT5/src/gt5_padmap.cpp#L473): The race's pause now: 1 paused, 0 running, -1 not known (no getter, X not seen in this race, or X not looking like the race engine).
- [`press_bit(uint8_t ch)`](../../GT5/src/gt5_padmap.cpp#L491): The CELL\_PAD\_CTRL\_\* bit of an analog pressure channel / of a button channel, 0 = none.
- [`button_bit(uint8_t ch)`](../../GT5/src/gt5_padmap.cpp#L497)
- [`bit_name(uint16_t b)`](../../GT5/src/gt5_padmap.cpp#L508)
- [`Map::operator!=(const Map& o)`](../../GT5/src/gt5_padmap.cpp#L533)
- [`full_pressure(uint16_t bit, uint32_t cls, unsigned scaled)`](../../GT5/src/gt5_padmap.cpp#L539): The pressure at which the game reads a job fully on a button. GT5 (0x52F080 in Europe 1.00) scales the pressure of the d-pad, the face buttons, L1 and R1 per job (throttle x 4, brake x 200 / 65)
- [`vec(uint32_t v, uint32_t stride, uint32_t max, uint32_t* begin, uint32_t* n)`](../../GT5/src/gt5_padmap.cpp#L545): A vector {-, begin, end, capacity} at v, of `stride`-byte elements, at most `max` of them.
- [`parse(uint32_t cfg, uint32_t mode, uint32_t cls, Map* m)`](../../GT5/src/gt5_padmap.cpp#L557): The assignment's buttons for one mode and controller class. false: it isn't laid out as expected.
- [`pad_class(uint32_t type)`](../../GT5/src/gt5_padmap.cpp#L616)
- [`find_pad_types()`](../../GT5/src/gt5_padmap.cpp#L629): InputPort's pad class, in every release here (Europe 1.00 0x52DCD4, 2.11 0x48B81C): addi rT, rType, -both; cmplwi cr7, rT, both\_max; bgt cr7, ...; lis r0, 0x2492; ori r0, r0, 0x4925 (the last two: the divide by 7).
- [`port_of(uint32_t self, unsigned long long now)`](../../GT5/src/gt5_padmap.cpp#L662)
- [`player_port(unsigned long long now)`](../../GT5/src/gt5_padmap.cpp#L676): The player's port: a pad on it, seen in the last second, the lowest object. nullptr: none.
- [`note(uint32_t self, uint32_t mode, uint32_t input)`](../../GT5/src/gt5_padmap.cpp#L693): Before the game's update: what it is about to read, handed to cellPad.
- [`dump_caller(uint32_t self, const ppu_context* ctx, unsigned long long now)`](../../GT5/src/gt5_padmap.cpp#L834)
- [`dump(uint32_t self, uint32_t mode, uint32_t input, uint32_t out, uint32_t lr, ...)`](../../GT5/src/gt5_padmap.cpp#L847)
- [`trace(uint32_t self, uint32_t mode, uint32_t out)`](../../GT5/src/gt5_padmap.cpp#L873): After it: what the game made of the player's pad (PAD\_TRACE=2).
- [`horn_note(uint32_t self, uint32_t mode, uint32_t input, uint32_t out)`](../../GT5/src/gt5_padmap.cpp#L907): \[horn\] The horn stayed on until L3 was pressed again for a player who steers by tilting (Desturno, 16 Dec 2026). The game keeps nothing here
- [`inputport_update(ppu_context* ctx)`](../../GT5/src/gt5_padmap.cpp#L920)
- [`inputport_feedback(ppu_context* ctx)`](../../GT5/src/gt5_padmap.cpp#L948)
- [`hook_feedback()`](../../GT5/src/gt5_padmap.cpp#L972): Its end, the same in every release here (Europe 1.00, 2.11 and 2.17, Asia 1.00 and 2.01): lbz r0,0(r28); lbz r5,1(r28); each kept to 255; sth r0,2(r29); sth r5,4(r29)
- [`gt5_padmap_apply()`](../../GT5/src/gt5_padmap.cpp#L996)
- [`gt5_pad_right_stick_used(void)`](../../GT5/src/gt5_padmap.cpp#L1057): \[orbit\] Which halves of the controller's right stick the game reads for the player's car right now, for the orbit camera (gt5\_cockpit.cpp): bit 0 across, bit 1 up and down

## gt5_padtime.cpp

[GT5/src/gt5\_padtime.cpp](../../GT5/src/gt5_padtime.cpp), 82 lines, tried by [test\_padtime.cpp](../../GT5/linux/test_padtime.cpp)

The controller is read closer to the moment the race uses it: less delay between hand and car.

GT5 reads the controllers and the wheel in a thread of their own: it waits for the screen's refresh, sleeps 12 ms and reads. The next refresh, 16.7 ms after the last one, moves the race on by one step with what was read, by then 4.7 ms old. The 12 ms left a PS3 time enough: its six ports and a wheel took a while, and its thread woke up late. Here a read takes a fraction of a millisecond, so the sleep ends that much later: as close to the refresh as this PC's own lateness allows (measured at every read, 1.5 ms at best), and never earlier than the game does it. A read that comes too late for its refresh would be used one refresh later, so the worst of the last seconds decides, not the average.

Settings: `GT5_PAD_LATE`

In the log: `[pad-time]`

- [`sleep_time(uint32_t lr, uint64_t usec)`](../../GT5/src/gt5_padtime.cpp#L36)
- [`loaded()`](../../GT5/src/gt5_padtime.cpp#L58)
- [`gt5_padtime_find(void)`](../../GT5/src/gt5_padtime.cpp#L69)

## gt5_padtime.h

[GT5/src/gt5\_padtime.h](../../GT5/src/gt5_padtime.h), 39 lines, tried by [test\_padtime.cpp](../../GT5/linux/test_padtime.cpp)

When the controller is read: the rule of gt5\_padtime.cpp on its own, for linux/test\_padtime.cpp.

- [`gt5_padtime_rule::ask(uint64_t now, uint32_t to_beat, uint64_t own, uint64_t read_at)`](../../GT5/src/gt5_padtime.h#L19): now: any clock; to\_beat: until the next refresh, 0 = not known; own: the sleep the game asks for; read\_at: when the last read of the controllers ended (the clock of `now`), 0 = never.

## gt5_stepblend.cpp

[GT5/src/gt5\_stepblend.cpp](../../GT5/src/gt5_stepblend.cpp), 403 lines, tried by [test\_stepblend.cpp](../../GT5/linux/test_stepblend.cpp)

What a race shows from its newest step only, above 60 pictures a second: the things at the course (cones, boards) and the needles and bars of the race display. Cars and cameras GT5 blends between two of its 60 steps itself (gt5\_highfps.cpp gives it the right fraction); these it takes as the last step left them, so a cone hit by a car goes on in 60 steps a second next to a car that moves smoothly, and the needle of the rev counter too.

Both are kept here as each step leaves them, by the step's number in the game's ring of five (the same numbers the cars' states have; the game never writes one the drawing holds), and a picture gets them between the same two steps, with the same fraction, as the cars.

In the log: `[frame-rate]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_stepblend.cpp#L72)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_stepblend.cpp#L78)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_stepblend.cpp#L83)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_stepblend.cpp#L90)
- [`guest_ok(uint32_t ea, uint32_t size)`](../../GT5/src/gt5_stepblend.cpp#L96)
- [`run(void (*fn)(ppu_context*), ppu_context* ctx)`](../../GT5/src/gt5_stepblend.cpp#L98)
- [`pair(Pair* p)`](../../GT5/src/gt5_stepblend.cpp#L116)
- [`write_things(ppu_context* ctx)`](../../GT5/src/gt5_stepblend.cpp#L159): The race's thread: a step has written its list (r3 = the renderer, r4 = the arguments: the exchange object at +0x30).
- [`draw_things(ppu_context* ctx)`](../../GT5/src/gt5_stepblend.cpp#L195): The drawing: the list's things, one after the other, for one pass (r3 = the part of it that draws).
- [`be_f(const unsigned char* p)`](../../GT5/src/gt5_stepblend.cpp#L224)
- [`get_thing(ppu_context* ctx)`](../../GT5/src/gt5_stepblend.cpp#L235): Thing i (r4) of the list, its answer at r5: the model, and the addresses of its rotation (+4) and place (+8).
- [`block(uint32_t state, int copy, int player)`](../../GT5/src/gt5_stepblend.cpp#L267)
- [`gt5_pre_hud_publish(ppu_context* ctx)`](../../GT5/src/gt5_stepblend.cpp#L272): The race's thread: the state is about to be handed over (r3 = it; +1 which copy was written, +3 how many players' windows).
- [`gt5_hook_hud_publish(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_stepblend.cpp#L287): nothing to do after it
- [`gt5_stepblend_hud(uint32_t state)`](../../GT5/src/gt5_stepblend.cpp#L290): The drawing thread: the race display is about to be brought up to date from this state (its own copy: +0).
- [`gt5_stepblend_find(gt5_stepblend_places* out)`](../../GT5/src/gt5_stepblend.cpp#L309): Reads the executable only. Bit 0: the things at the course, bit 1: the race display's blocks.
- [`gt5_stepblend_start(void)`](../../GT5/src/gt5_stepblend.cpp#L376): Called by gt5\_highfps.cpp when pictures above 60 are put in for the first time.

## gt5_telemetry.cpp

[GT5/src/gt5\_telemetry.cpp](../../GT5/src/gt5_telemetry.cpp), 2845 lines

The player's car, read from the game once per update of its driver: for other programs (dashboards, rev lights, bass shakers) over UDP, and for the in-game menu's pedal display and lap time difference. GT5 has no such feed of its own (GT6 and later do).

Settings: `GT5_AUTO_DETAIL`, `GT5_BSPEC_LIGHT`, `GT5_BUMPS`, `GT5_HARD_MODE`, `GT5_HEAVY_TRACKS`, `GT5_HUD_DELTA`, `GT5_HUD_DRIFT`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_RADAR`, `GT5_HUD_SECTORS`, `GT5_LAP_POST`, `GT5_TELEMETRY`, `GT5_TELEMETRY_ADDR`, `GT5_TELEMETRY_ANY`, `PAD_DS_HAPTICS`, `PAD_DS_TRIGGERS`, `PAD_XB_TRIGGERS`, `PS3_KEYS_STEER`

In the log: `[bumps]`, `[engineer]`, `[laps]`, `[radar]`, `[telemetry]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L202)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L208)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L214)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_telemetry.cpp#L215)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L220)
- [`plausible(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L230): A heap/object pointer worth following (the flat VM commits a page on first touch, so a read never faults, but a wrong pointer must still never be trusted).
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_telemetry.cpp#L231)
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_telemetry.cpp#L233)
- [`name_char(unsigned char c)`](../../GT5/src/gt5_telemetry.cpp#L244)
- [`find_vtable(const char* kName)`](../../GT5/src/gt5_telemetry.cpp#L249): A class's primary vtable by RTTI name ("N9GTVehicle9CarObjectE"): {0, typeinfo, functions...}; 0 if none.
- [`slot_opd(uint32_t vt, int slot)`](../../GT5/src/gt5_telemetry.cpp#L269)
- [`slot_code(uint32_t vt, int slot)`](../../GT5/src/gt5_telemetry.cpp#L270)
- [`branch_target(uint32_t ea, uint32_t w)`](../../GT5/src/gt5_telemetry.cpp#L276): I-form b / bl
- [`follow_stub(uint32_t t)`](../../GT5/src/gt5_telemetry.cpp#L284): 1.00/2.01 cross-module stub: std r2,0x28(r1); addis r2,r2,X; addi r2,r2,Y; b target.
- [`uses_disp(uint32_t code, uint16_t disp, int depth)`](../../GT5/src/gt5_telemetry.cpp#L294): Does the function at `code` (and, depth \> 0, the first function each of its bl's reaches) load from -- or addi -- displacement `disp`? Stops at a blr/tail branch that no earlier forward conditional branch jumps past.
- [`entry_times(uint32_t ea, uint32_t* past)`](../../GT5/src/gt5_telemetry.cpp#L323): What the game does to get from R to entry r4: times its size. A compiler makes that one mulli, or, where the size is the difference of two powers of two (Asia 2.01: 0x600), two shifts and a subf. 0
- [`first_bl(uint32_t code)`](../../GT5/src/gt5_telemetry.cpp#L350)
- [`drain_trampolines(ppu_context* ctx)`](../../GT5/src/gt5_telemetry.cpp#L367)
- [`now_seconds()`](../../GT5/src/gt5_telemetry.cpp#L376)
- [`now_ms()`](../../GT5/src/gt5_telemetry.cpp#L381)
- [`Track::new_car(uint32_t v)`](../../GT5/src/gt5_telemetry.cpp#L517)
- [`Track::new_drive()`](../../GT5/src/gt5_telemetry.cpp#L525): another race, or this one started again
- [`finite_in(float v, float lo, float hi)`](../../GT5/src/gt5_telemetry.cpp#L536)
- [`soft(float* v, float lo, float hi, int which)`](../../GT5/src/gt5_telemetry.cpp#L539)
- [`read_car(uint32_t driver, Gt5CarState* st, uint32_t* vehicle_out, int* why)`](../../GT5/src/gt5_telemetry.cpp#L555)
- [`read_wheels(uint32_t car, Gt5CarState* st, float* road_out)`](../../GT5/src/gt5_telemetry.cpp#L647): \[dstrig\] The wheels' slip. The blocks count once the road's speed under the four wheels has agreed with the car's speed for a while
- [`read_corners(uint32_t car, float speed_ms, float* out)`](../../GT5/src/gt5_telemetry.cpp#L699): \[dshaptics\] More of the same four blocks, for the controller's vibration (ds\_haptics.h): out is 6 x 4 floats, front left, front right, rear left, rear right; the last four are +0xc5 as it is.
- [`read_slipstream(uint32_t car)`](../../GT5/src/gt5_telemetry.cpp#L738): \[happarts\] How much of the air the cars ahead keep off this one: 0, about 1 right behind one. From the game's code
- [`bumps_take(const Gt5CarState& st, double now, const float* corners, int pct)`](../../GT5/src/gt5_telemetry.cpp#L763): Under s\_mx. corners: read\_corners' numbers, or null.
- [`tyres_found()`](../../GT5/src/gt5_telemetry.cpp#L784): \[dash\] The tyres as the race display shows them.
- [`read_tyres(uint32_t car, Gt5CarState* st)`](../../GT5/src/gt5_telemetry.cpp#L791)
- [`live_tyres(uint32_t car, Gt5CarState* st)`](../../GT5/src/gt5_telemetry.cpp#L809): \[tyres\] GT5\_TYRES: gt5\_tyres.cpp is told which car is the player's, and what it knows of its tyres goes out with the rest.
- [`read_race(uint32_t vehicle, Gt5CarState* st)`](../../GT5/src/gt5_telemetry.cpp#L829)
- [`lap_write(LapLine l)`](../../GT5/src/gt5_telemetry.cpp#L925)
- [`lap_note(uint32_t lap_ms, double metres, const Gt5CarState* st, bool ai)`](../../GT5/src/gt5_telemetry.cpp#L972): Under s\_mx, as the line is crossed: the values are copied and written elsewhere.
- [`derive(uint32_t vehicle, double now, Gt5CarState* st)`](../../GT5/src/gt5_telemetry.cpp#L987): Steering as -1 left .. +1 right, forward acceleration, the distance driven and the lap time difference: what the game doesn't keep as a plain number, worked out from one update to the next. Under s\_mx.
- [`only_ghosts(uint32_t r, int n)`](../../GT5/src/gt5_telemetry.cpp#L1154): \[radar-ghost\] The race parameter's data d = \[R + 4\] (gt5\_grip.cpp and gt5\_racecars.cpp, all five releases): d + 4 the race type (s16: 1 a time trial, 2 a drift trial), d + 0x48 online
- [`ghost_entry(uint32_t arr, int i)`](../../GT5/src/gt5_telemetry.cpp#L1167)
- [`find_ghost_entry()`](../../GT5/src/gt5_telemetry.cpp#L1171)
- [`radar_phys(uint32_t car)`](../../GT5/src/gt5_telemetry.cpp#L1193): A race entry's car -\> its physics block, 0 unless every step checks out (any class whose embedded car status is a DirectCarStatus, as the player's).
- [`radar_pose(uint32_t p, Pose* o)`](../../GT5/src/gt5_telemetry.cpp#L1204)
- [`find_radar()`](../../GT5/src/gt5_telemetry.cpp#L1220)
- [`radar_none(int why)`](../../GT5/src/gt5_telemetry.cpp#L1260)
- [`radar_dead(const char* what)`](../../GT5/src/gt5_telemetry.cpp#L1270)
- [`radar_checks(uint32_t pp, const Pose& me, const float F[2], double now, float speed)`](../../GT5/src/gt5_telemetry.cpp#L1278): The checks the code can't settle, on the player's own car (see the top of this part). F: the front as used now.
- [`radar_take(uint32_t vehicle, double now, float speed)`](../../GT5/src/gt5_telemetry.cpp#L1369): Under s\_mx, after a good update of the player's car.
- [`find_wear()`](../../GT5/src/gt5_telemetry.cpp#L1453)
- [`view_take(uint32_t vehicle, double now, const Gt5CarState& st)`](../../GT5/src/gt5_telemetry.cpp#L1467): Under s\_mx, after a good update of the player's car in which read\_race found its lap and place.
- [`lap_car(uint32_t vehicle, Gt5LapCar* c)`](../../GT5/src/gt5_telemetry.cpp#L1522): A car of the race as its physics block has it; false: it doesn't read.
- [`laps_take(uint32_t vehicle, const Gt5CarState& st)`](../../GT5/src/gt5_telemetry.cpp#L1541): Under s\_mx, after derive.
- [`car_number(uint32_t car)`](../../GT5/src/gt5_telemetry.cpp#L1571): A race car's number in the car database: its own parameter (+8), whose data has it at +0x88. 0: not one.
- [`pass_take(uint32_t vehicle, double now, const Gt5CarState& st, bool clips)`](../../GT5/src/gt5_telemetry.cpp#L1582): Under s\_mx, after a good update of the player's car in which read\_race found the order (GT5T\_POSITION). clips: also for the race's highlights (gt5\_highlights.cpp), which want the finish too.
- [`chat_take(uint32_t vehicle, const Gt5CarState& st, double now)`](../../GT5/src/gt5_telemetry.cpp#L1615): \[chat\] \[rules\] The race the player's car is in, for gt5\_chat.cpp and gt5\_rules.cpp. Online until the race's own data says it isn't.
- [`hard_take(uint32_t vehicle, const Gt5CarState& st)`](../../GT5/src/gt5_telemetry.cpp#L1655): \[hard\] The cars of a race against the computer, for gt5\_hardmode.cpp.
- [`snapshot(uint32_t driver)`](../../GT5/src/gt5_telemetry.cpp#L1668)
- [`driver_hook(ppu_context* ctx)`](../../GT5/src/gt5_telemetry.cpp#L1744)
- [`org_hook(ppu_context* ctx)`](../../GT5/src/gt5_telemetry.cpp#L1751)
- [`org_thunk_hook(ppu_context* ctx)`](../../GT5/src/gt5_telemetry.cpp#L1759)
- [`note_org(uint32_t self)`](../../GT5/src/gt5_telemetry.cpp#L1770): \[radar-org\] The same Organizer from its per-vblank update (vtable slot 10, which runs the race tick): on 2.11 nothing passes slot 22's descriptor during a race, so the race data never came (Desturno, US 2.11, v0.1.193).
- [`check(uint32_t vt, const Field& f, int depth = 1)`](../../GT5/src/gt5_telemetry.cpp#L1778)
- [`find_all()`](../../GT5/src/gt5_telemetry.cpp#L1780)
- [`put32(unsigned char* p, uint32_t v)`](../../GT5/src/gt5_telemetry.cpp#L1915)
- [`putf(unsigned char* p, float f)`](../../GT5/src/gt5_telemetry.cpp#L1919)
- [`body_bounce(BodyBounce& b, const Gt5CarState& st, float* travel_mm, float* speed_mms)`](../../GT5/src/gt5_telemetry.cpp#L1935)
- [`build_dirt(const Gt5CarState& st, double session_s, int top_gear, BodyBounce& bounce, ...)`](../../GT5/src/gt5_telemetry.cpp#L1959): The DiRT Rally / DiRT Rally 2.0 "extradata 3" packet: 66 floats. What the game doesn't give stays zero (the car's place on the track and which way it points, tyres). Suspension travel and speed (17..20, 21..24)
- [`build_outgauge(const Gt5CarState& st, double session_s, unsigned char* out)`](../../GT5/src/gt5_telemetry.cpp#L2001): Live for Speed's OutGauge packet, 92 bytes.
- [`gt7_car(const Gt5CarState& st, BodyBounce& bounce, const gt5bumps::Out* strong)`](../../GT5/src/gt5_telemetry.cpp#L2034): \[gt7\] The car in Gran Turismo 7's terms (gt5\_gt7.h): what GT5 doesn't have stays zero there.
- [`Gt7Out::send(tm_socket s, const gt7::Car& car, double now)`](../../GT5/src/gt5_telemetry.cpp#L2072): To each program whose last heartbeat is less than 30 s old, port 33740.
- [`parse_addr(const char* text, int default_port, sockaddr_in* out, char* shown, size_t shown_cap)`](../../GT5/src/gt5_telemetry.cpp#L2094): "address" or "address:port" (IPv4). Returns false when it can't be read.
- [`sender()`](../../GT5/src/gt5_telemetry.cpp#L2114)
- [`refresh()`](../../GT5/src/gt5_telemetry.cpp#L2294)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_telemetry.cpp#L2429)
- [`league_take()`](../../GT5/src/gt5_telemetry.cpp#L2432): \[league\] Every car of an online race for gt5\_league.cpp, from the Organizer's update: that goes on after the player's own finish.
- [`gt5_telemetry_org_seen(uint32_t self)`](../../GT5/src/gt5_telemetry.cpp#L2503): \[radar-org\] gt5\_ticks.cpp's wrap of the Organizer's per-vblank update: the Organizer it runs on.
- [`gt5_race_look(Gt5CarState* out, uint32_t times[2])`](../../GT5/src/gt5_telemetry.cpp#L2513): \[career\] The race of the Organizer seen last, for the car the player drove last: its lap, order and end, and the times its parameters keep for the weather (+0xA8, eight bytes, on all five releases).
- [`gt5_race_order(int* order, uint64_t* car, int max)`](../../GT5/src/gt5_telemetry.cpp#L2532): \[career\] That race's cars from the first to the last, as numbers in its own list, and which car each of that list is (its number in the game's own list of cars, 0 = not known). How many there are; 0: not to be read.
- [`gt5_race_wheels(double* t, float grip[4], float load[4], float vel[3])`](../../GT5/src/gt5_telemetry.cpp#L2554): \[career\] The player's car on the road: how the ground under each wheel holds (1 a road), what rests on it (N), and how the car moves (m/s, \[1\] is up), t: when that was read. 0: not driving, or it can't be read here; 1
- [`gt5_race_cars(void)`](../../GT5/src/gt5_telemetry.cpp#L2568): \[autorate\] How many cars the race of the Organizer seen last has, ghosts too; 0 = not known. Any thread.
- [`lap_save(void* to)`](../../GT5/src/gt5_telemetry.cpp#L2581)
- [`lap_load(const void* from)`](../../GT5/src/gt5_telemetry.cpp#L2591)
- [`gt5_telemetry_org(void)`](../../GT5/src/gt5_telemetry.cpp#L2604): the Organizer seen last
- [`gt5_telemetry_places(float* xyz, int max)`](../../GT5/src/gt5_telemetry.cpp#L2606): Where the cars of the race stand now, by their entries: x, y, z in metres. How many, 0: not known here. (gt5\_rewind.cpp's test)
- [`gt5_telemetry_start(void)`](../../GT5/src/gt5_telemetry.cpp#L2623)
- [`gt5_telemetry_race_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2664): \[passcard\] whether the race's order can be read in this executable, and the numbers of the cars that are in the race so far.
- [`gt5_telemetry_race_cars(uint32_t organizer, uint64_t* car, int max)`](../../GT5/src/gt5_telemetry.cpp#L2665)
- [`gt5_bumps_shake(void)`](../../GT5/src/gt5_telemetry.cpp#L2678): \[bumps\] 0..1: what the bumps, kerbs, gears and hits of now add to the vibration (gt5\_vibration.cpp); 0 with GT5\_BUMPS=100.
- [`gt5_bumps_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2683): the car can be read in this executable
- [`gt5_telemetry_refresh_wants(void)`](../../GT5/src/gt5_telemetry.cpp#L2686): \[spotter\] gt5\_spotter.cpp (or \[ghosts\] gt5\_ghostrace.cpp) switched: whether the radar's data is read follows.
- [`gt5_telemetry_refresh_soon(void)`](../../GT5/src/gt5_telemetry.cpp#L2687): \[career\] the same from a thread of the game's
- [`gt5_telemetry_frame(void)`](../../GT5/src/gt5_telemetry.cpp#L2691): \[guard\] Once a picture on the window's thread, where the menu's changes of a setting call refresh() too: a wheel's thread asked whether the car stands.
- [`gt5_telemetry_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2701)
- [`gt5_radar_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2704)
- [`gt5_radar_read(Gt5Radar* out, float range_m)`](../../GT5/src/gt5_telemetry.cpp#L2706)
- [`gt5_radar_world(Gt5RadarWorld* out)`](../../GT5/src/gt5_telemetry.cpp#L2733): \[rig-world\] The last radar update in world terms (see gt5\_telemetry.h).
- [`gt5_race_view_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2744): \[engineer\] the race data can be read in this executable; the last look at it.
- [`gt5_race_view_read(Gt5RaceView* out)`](../../GT5/src/gt5_telemetry.cpp#L2745)
- [`gt5_race_field_found(void)`](../../GT5/src/gt5_telemetry.cpp#L2755): \[rival\] Every car of the race. From the game's race step only, which is also what makes and drops the race.
- [`gt5_race_field(Gt5RaceField* out)`](../../GT5/src/gt5_telemetry.cpp#L2756)
- [`gt5_lap_record_words(uint32_t* out, int n, int* clock_word)`](../../GT5/src/gt5_telemetry.cpp#L2798): \[finish5\] The player's lap record as last found (gt5\_music.cpp watches it on a race's final lap): up to n of its words as the game keeps them (big-endian values, read now), never past its race entry
- [`gt5_race_course(void)`](../../GT5/src/gt5_telemetry.cpp#L2810): The course of the race that goes on: its code's number (gt5\_party.cpp: are two cars on the same one?). 0 not known.
- [`gt5_car_state_fresh(void)`](../../GT5/src/gt5_telemetry.cpp#L2816)
- [`gt5_telemetry_steer_hint(float right)`](../../GT5/src/gt5_telemetry.cpp#L2823)
- [`gt5_car_state_read(Gt5CarState* out)`](../../GT5/src/gt5_telemetry.cpp#L2829)

## gt5_telemetry.h

[GT5/src/gt5\_telemetry.h](../../GT5/src/gt5_telemetry.h), 197 lines

The player's car as gt5\_telemetry.cpp reads it from the game, for the UDP output there and for the in-game menu's pedal display and lap time difference (gt5\_menu\_ui.cpp).

## gt5_vibration.cpp

[GT5/src/gt5\_vibration.cpp](../../GT5/src/gt5_vibration.cpp), 230 lines

The game's own limit on long vibration: log lines about it (GitHub \#69), and the setting "Long vibration" (GT5\_VIBRATION\_STEADY=1), which keeps it at full strength. The game's own way unless chosen.

Settings: `GT5_VIBRATION_STEADY`

In the log: `[vibration]`

- [`steady()`](../../GT5/src/gt5_vibration.cpp#L71)
- [`word(uint32_t ea)`](../../GT5/src/gt5_vibration.cpp#L81)
- [`say(int player, uint32_t car, const char* text)`](../../GT5/src/gt5_vibration.cpp#L83)
- [`hand_on(ppu_context* ctx)`](../../GT5/src/gt5_vibration.cpp#L96)
- [`find_count()`](../../GT5/src/gt5_vibration.cpp#L139): The limiter: a comparison with 450, near it comparisons with 420 and 300, and `li rX,300` with `sth rX,N(r3)` behind it.
- [`find_option()`](../../GT5/src/gt5_vibration.cpp#L167): The option: lbzx rA,rB,rC; cmpwi rA,0; bne +16; sth rA,..; lwz; sth rA,..; bl. rB or rC is the table: lis + addi (2.11, 2.17), or a load through r2 (1.00, 2.01), r2 as the function's descriptor names it.
- [`loaded()`](../../GT5/src/gt5_vibration.cpp#L192)
- [`gt5_vibration_reached(void)`](../../GT5/src/gt5_vibration.cpp#L226): From gt5\_padmap.cpp: a car's feedback has come to a controller's port, so the car in hand is a player's.
- [`gt5_vibration_found(void)`](../../GT5/src/gt5_vibration.cpp#L229): The menu's row "Long vibration" is there only where it works.

## gt5_vibration.h

[GT5/src/gt5\_vibration.h](../../GT5/src/gt5_vibration.h), 71 lines

What the log says about the game's vibration: see gt5\_vibration.cpp. No game memory in here.

- [`gt5_vib::Tracker::step(bool reached, unsigned level, unsigned count, unsigned strength, char* out, size_t cap)`](../../GT5/src/gt5_vibration.h#L17): reached: the feedback came to the controller's port. level: what is sent, count and strength: the limiter's.
