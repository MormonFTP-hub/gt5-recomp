# Sound and music

Engine sounds, music, the voices. 8 files, 166 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_engineer.h](#gt5_engineerh) | The race engineer's head: what is worth saying, when, and the words. |
| [gt5\_enginesound.cpp](#gt5_enginesoundcpp) | Engines that sound like what they do (GT5\_ENGINE\_SOUND=1; the mod "Engine sounds"). |
| [gt5\_enginesound\_dsp.h](#gt5_enginesound_dsph) | The filters and small generators that work on an engine's voices in the sound mixer, 256 samples at 48 kHz at a time. |
| [gt5\_enginesound\_rules.h](#gt5_enginesound_rulesh) | What an engine should sound like right now: from what kind of engine it is (cylinders, layout, aspiration, power, exhaust stage) and what it does (revs, load ... |
| [gt5\_flatsound.h](#gt5_flatsoundh) | The sound of a flat spot: a dull knock each time it meets the road, so the faster the car, the quicker the rhythm. |
| [gt5\_music.cpp](#gt5_musiccpp) | Your own music per situation (GT5\_MUSIC=1): tells the runtime's music player (ps3recomp libs/codec/music\_host.c) which of the game's music choices starts, so ... |
| [gt5\_spotter.cpp](#gt5_spottercpp) | A spotter: a car on the left, on the right, on both sides, and clear again, from the radar's data |
| [gt5\_spotter\_ui.h](#gt5_spotter_uih) | What the spotter and the race engineer show instead of saying it (gt5\_spotter.cpp). Part of gt5\_menu\_ui.cpp. |

## gt5_engineer.h

[GT5/src/gt5\_engineer.h](../../GT5/src/gt5_engineer.h), 454 lines, tried by [test\_engineer.cpp](../../GT5/linux/test_engineer.cpp)

The race engineer's head: what is worth saying, when, and the words. No game and no sound in here, so a small test program can drive whole races through it (GT5/linux/test\_engineer.cpp). gt5\_spotter.cpp gives it a look at the race twenty times a second and speaks what comes back; one voice says the spotter's calls and these.

GT5\_ENGINEER "" = off, important = laps to go, fuel, tyres, place, finish; talkative = also lap times and the gaps to the cars around

One sentence at a time, the most important first. None starts while the player brakes, within 0.8 s after, or (from the second lap on) where the last lap braked within the next three seconds of road; one that has waited 10 s only waits for the brakes. What has lost its worth by then is dropped.

- [`gt5eng::fmt(const char* f, int n)`](../../GT5/src/gt5_engineer.h#L66)
- [`gt5eng::fmt(const char* f, const std::string& s)`](../../GT5/src/gt5_engineer.h#L67)
- [`gt5eng::tenths(uint32_t t, int lang)`](../../GT5/src/gt5_engineer.h#L70): Tenths of a second as the language writes them: 23.4, or 23,4.
- [`gt5eng::lap_time(uint32_t ms, int lang)`](../../GT5/src/gt5_engineer.h#L77)
- [`gt5eng::digits(uint32_t ms)`](../../GT5/src/gt5_engineer.h#L93)
- [`gt5eng::text(const Line& l, int lang, bool read = false)`](../../GT5/src/gt5_engineer.h#L101): read: for the eyes, a lap time in digits; else for the voice.
- [`gt5eng::spotter_text(int call, int lang)`](../../GT5/src/gt5_engineer.h#L148): The spotter's calls in the same voice: 0 clear, 1 left, 2 right, 3 both.
- [`gt5eng::Trails::clear()`](../../GT5/src/gt5_engineer.h#L162)
- [`gt5eng::Trails::add(double t, const Look& k)`](../../GT5/src/gt5_engineer.h#L164)
- [`gt5eng::Trails::gap(double now, const Look& k, int led, int chaser)`](../../GT5/src/gt5_engineer.h#L183): How long ago the car `led` was where `chaser` is now, seconds; below 0: not in the last minute.
- [`gt5eng::Trails::heading(const Trail& r, float* way)`](../../GT5/src/gt5_engineer.h#L212)
- [`gt5eng::Engineer::reset()`](../../GT5/src/gt5_engineer.h#L227)
- [`gt5eng::Engineer::step(const Look& k, int level, bool quiet, Line* out)`](../../GT5/src/gt5_engineer.h#L247): One look. quiet: something speaks now, or the spotter is about to. true: say `out` now.
- [`gt5eng::Engineer::cut(const Line& l, double t)`](../../GT5/src/gt5_engineer.h#L296): The sentence was cut off by the spotter: the important ones once more.
- [`gt5eng::Engineer::per_lap()`](../../GT5/src/gt5_engineer.h#L298)
- [`gt5eng::Engineer::gap_now(int which)`](../../GT5/src/gt5_engineer.h#L299)
- [`gt5eng::Engineer::need(int say)`](../../GT5/src/gt5_engineer.h#L304)
- [`gt5eng::Engineer::want(double t, int say, int n, uint32_t ms, double keep)`](../../GT5/src/gt5_engineer.h#L306)
- [`gt5eng::Engineer::road(const Look& k)`](../../GT5/src/gt5_engineer.h#L316)
- [`gt5eng::Engineer::calm(const Look& k, double waited)`](../../GT5/src/gt5_engineer.h#L323)
- [`gt5eng::Engineer::laps(const Look& k)`](../../GT5/src/gt5_engineer.h#L335)
- [`gt5eng::Engineer::fuel(const Look& k)`](../../GT5/src/gt5_engineer.h#L374)
- [`gt5eng::Engineer::places(const Look& k)`](../../GT5/src/gt5_engineer.h#L390)
- [`gt5eng::Engineer::tyres(const Look& k)`](../../GT5/src/gt5_engineer.h#L400)
- [`gt5eng::Engineer::gaps(const Look& k)`](../../GT5/src/gt5_engineer.h#L420)

## gt5_enginesound.cpp

[GT5/src/gt5\_enginesound.cpp](../../GT5/src/gt5_enginesound.cpp), 549 lines

Engines that sound like what they do (GT5\_ENGINE\_SOUND=1; the mod "Engine sounds").

The game plays a few loops per engine, pitched by the revs, the same with the throttle open or shut; the exhaust's falls silent without load. Here each of an engine's voices goes through filters of our own inside the game's mixer, where its samples are complete and before the game pans them: colour and level by load, the unevenness of the cylinders, firing pulses where a sample has none, bangs of tuned exhausts, the turbo. Place, distance, pan, reverb, volume and pause stay the game's. No sound of its own reaches the PC any other way, so PS3\_MUTE holds.

Settings: `GT5_ENGINE_SOUND`

In the log: `[engine]`

- [`gt5_engine_sound_voice(unsigned, unsigned char*)`](../../GT5/src/gt5_enginesound.cpp#L24)
- [`gt5_hook_car_sound(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_enginesound.cpp#L25)
- [`gt5_hook_sound_source(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_enginesound.cpp#L26)
- [`gt5_enginesound_found(void)`](../../GT5/src/gt5_enginesound.cpp#L27)
- [`guest(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L70)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L71)
- [`rd8s(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L77)
- [`rd16s(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L78)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L79)
- [`wrf(uint32_t a, float f)`](../../GT5/src/gt5_enginesound.cpp#L86)
- [`read_kinds()`](../../GT5/src/gt5_enginesound.cpp#L98)
- [`hash(uint32_t a)`](../../GT5/src/gt5_enginesound.cpp#L172)
- [`set_source(uint32_t obj, int car, Role role)`](../../GT5/src/gt5_enginesound.cpp#L174)
- [`find_source(uint32_t obj, int* car, Role* role)`](../../GT5/src/gt5_enginesound.cpp#L192)
- [`source_parts(uint32_t handle, int car, Role role)`](../../GT5/src/gt5_enginesound.cpp#L213)
- [`car_slot(uint32_t obj)`](../../GT5/src/gt5_enginesound.cpp#L229)
- [`read_setting()`](../../GT5/src/gt5_enginesound.cpp#L259)
- [`gt5_hook_car_sound(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_enginesound.cpp#L279): After CarSoundImpl's step for one car: r3 the car's sound.
- [`gt5_hook_sound_source(ppu_context*, uint64_t, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_enginesound.cpp#L348): After a source's place, volume and pitch went to its generator.
- [`cycles_now()`](../../GT5/src/gt5_enginesound.cpp#L406)
- [`next_block(Mix& m)`](../../GT5/src/gt5_enginesound.cpp#L408)
- [`swap_in(const unsigned char* p, float* x)`](../../GT5/src/gt5_enginesound.cpp#L441)
- [`swap_out(const float* x, unsigned char* p)`](../../GT5/src/gt5_enginesound.cpp#L451)
- [`gt5_engine_sound_voice(unsigned n, unsigned char* samples)`](../../GT5/src/gt5_enginesound.cpp#L465): One voice's 256 samples (native/native\_voicefx.c), in the order of the voices' numbers.
- [`gt5_enginesound_found(void)`](../../GT5/src/gt5_enginesound.cpp#L522): For the menu and the launcher: whether this copy of the game has all it takes.
- [`loaded()`](../../GT5/src/gt5_enginesound.cpp#L525)
- [`AtStart::AtStart()`](../../GT5/src/gt5_enginesound.cpp#L546)

## gt5_enginesound_dsp.h

[GT5/src/gt5\_enginesound\_dsp.h](../../GT5/src/gt5_enginesound_dsp.h), 492 lines

The filters and small generators that work on an engine's voices in the sound mixer, 256 samples at 48 kHz at a time. gt5\_enginesound\_rules.h says what they should do. Nothing of the game in here: the test program uses it as it is.

CarDsp makes, once per car and block, what all its voices share: the crank's phase, the loudness of each firing, the pulses, pops and turbo sounds, all at level 1. VoiceDsp then works on one voice: everything it adds is scaled by the voice's own level, so distance, volume and pan stay the game's, and a silent voice stays silent. Every number walks to its target in steps of a sample: no clicks at a jump.

- [`esnd::Rand::next()`](../../GT5/src/gt5_enginesound_dsp.h#L23)
- [`esnd::Rand::bi()`](../../GT5/src/gt5_enginesound_dsp.h#L30): -1..1
- [`esnd::Rand::uni()`](../../GT5/src/gt5_enginesound_dsp.h#L31): 0..1
- [`esnd::Reson::set(float hz, float q)`](../../GT5/src/gt5_enginesound_dsp.h#L37)
- [`esnd::Reson::band(float x)`](../../GT5/src/gt5_enginesound_dsp.h#L45)
- [`esnd::Reson::still()`](../../GT5/src/gt5_enginesound_dsp.h#L54)
- [`esnd::pole(float hz)`](../../GT5/src/gt5_enginesound_dsp.h#L57): one-pole low-pass, step per sample
- [`esnd::decay(float seconds)`](../../GT5/src/gt5_enginesound_dsp.h#L58)
- [`esnd::wrap(float a)`](../../GT5/src/gt5_enginesound_dsp.h#L60)
- [`esnd::Glide::to(float target, float share)`](../../GT5/src/gt5_enginesound_dsp.h#L64)
- [`esnd::Glide::snap(float v)`](../../GT5/src/gt5_enginesound_dsp.h#L65)
- [`esnd::Glide::next()`](../../GT5/src/gt5_enginesound_dsp.h#L66)
- [`esnd::CarDsp::start(uint32_t seed)`](../../GT5/src/gt5_enginesound_dsp.h#L85)
- [`esnd::CarDsp::block(const Tone& tone, const Targets& want, unsigned need)`](../../GT5/src/gt5_enginesound_dsp.h#L108)
- [`esnd::CarDsp::bang(float level)`](../../GT5/src/gt5_enginesound_dsp.h#L199)
- [`esnd::CarDsp::make_bangs()`](../../GT5/src/gt5_enginesound_dsp.h#L208)
- [`esnd::CarDsp::make_airs()`](../../GT5/src/gt5_enginesound_dsp.h#L226)
- [`esnd::CarDsp::sine(float turns)`](../../GT5/src/gt5_enginesound_dsp.h#L261): a parabola pair, 0.1 % off
- [`esnd::CarDsp::sine2(float turns)`](../../GT5/src/gt5_enginesound_dsp.h#L267)
- [`esnd::CarDsp::tones(float nf)`](../../GT5/src/gt5_enginesound_dsp.h#L273)
- [`esnd::VoiceDsp::start()`](../../GT5/src/gt5_enginesound_dsp.h#L315)
- [`esnd::VoiceDsp::run(float* x, CarDsp& car, bool exhaust, Detail detail, float wet, const Tone& tone)`](../../GT5/src/gt5_enginesound_dsp.h#L321): x: the voice's 256 samples, any scale. wet: 1 on, 0 on its way out.
- [`esnd::VoiceDsp::dry()`](../../GT5/src/gt5_enginesound_dsp.h#L419)
- [`esnd::VoiceDsp::filter(const float* x, float* out)`](../../GT5/src/gt5_enginesound_dsp.h#L421)
- [`esnd::VoiceDsp::sum4(__m128 v)`](../../GT5/src/gt5_enginesound_dsp.h#L458)
- [`esnd::VoiceDsp::measure(const float* x, const CarDsp& car, float& e, float& i1, float& q1, float& i2, float& q2)`](../../GT5/src/gt5_enginesound_dsp.h#L463)

## gt5_enginesound_rules.h

[GT5/src/gt5\_enginesound\_rules.h](../../GT5/src/gt5_enginesound_rules.h), 282 lines

What an engine should sound like right now: from what kind of engine it is (cylinders, layout, aspiration, power, exhaust stage) and what it does (revs, load, throttle, torque) to the numbers gt5\_enginesound\_dsp.h works with. Nothing of the game in here: the test program uses it as it is.

The aim is a believable car, not a loud one: a small engine on a stock exhaust never bangs, a stock turbo only whispers.

- [`esnd::clampf(float x, float lo, float hi)`](../../GT5/src/gt5_enginesound_rules.h#L14)
- [`esnd::lerpf(float a, float b, float t)`](../../GT5/src/gt5_enginesound_rules.h#L15)
- [`esnd::smooth(float lo, float hi, float x)`](../../GT5/src/gt5_enginesound_rules.h#L16)
- [`esnd::db(float d)`](../../GT5/src/gt5_enginesound_rules.h#L21)
- [`esnd::read_kind(const char* cylinders, const char* aspiration, float ps, float redline)`](../../GT5/src/gt5_enginesound_rules.h#L36): "L4", "V8", "Boxer6", "Rotor2" (also written Rotar2, Roter3), "W16"; "NA", "TURBO", "SuperCharger".
- [`esnd::make_tone(const Kind& k, int stage, bool turbo_kit, uint32_t seed)`](../../GT5/src/gt5_enginesound_rules.h#L74): stage: the exhaust fitted (0 stock .. 3 racing). seed: any number of the car's own, so that two cars of a kind differ a little.
- [`esnd::exhaust_floor(const Tone& t, float rpm)`](../../GT5/src/gt5_enginesound_rules.h#L183): The least the exhaust is heard with (the game's sqrt(load) scale): the game lets it fall silent without load, so lifting off left the engine's sample alone. A real one mutters on.
- [`esnd::Rules::tick(const Tone& t, const Tick& in, float exhaust_level, float dt)`](../../GT5/src/gt5_enginesound_rules.h#L195): dt: seconds since the last tick. exhaust\_level: the sqrt(load) the game plays the exhaust with, floor included.
- [`esnd::Rules::now()`](../../GT5/src/gt5_enginesound_rules.h#L274)

## gt5_flatsound.h

[GT5/src/gt5\_flatsound.h](../../GT5/src/gt5_flatsound.h), 42 lines

The sound of a flat spot: a dull knock each time it meets the road, so the faster the car, the quicker the rhythm. Added to the finished sound on the mixing thread (cellAudio\_set\_add). No game in here (GT5/linux/test\_tyres.cpp).

- [`tyre::FlatSound::add(float* out, unsigned frames, bool on)`](../../GT5/src/gt5_flatsound.h#L15): frames of stereo, added to what is there. on: somebody still says how the wheels turn (not a pause).

## gt5_music.cpp

[GT5/src/gt5\_music.cpp](../../GT5/src/gt5_music.cpp), 1147 lines

Your own music per situation (GT5\_MUSIC=1): tells the runtime's music player (ps3recomp libs/codec/music\_host.c) which of the game's music choices starts, so menus, races, slideshows and the screens before and after a race can each play a folder of their own, and the race finish one more.

Settings: `GT5_MUSIC`, `GT5_MUSIC_DEALER_DIR`, `GT5_MUSIC_DEALER_KEEP`, `GT5_MUSIC_FINISH_AT`, `GT5_MUSIC_GTAUTO_DIR`, `GT5_MUSIC_GTAUTO_KEEP`, `GT5_MUSIC_POSTRACE_DIR`, `GT5_MUSIC_RACE_DIR`, `GT5_MUSIC_REWARD_DIR`, `GT5_MUSIC_REWARD_KEEP`, `GT5_MUSIC_TUNING_DIR`, `GT5_MUSIC_TUNING_KEEP`, `GT5_MUSIC_USEDCAR_DIR`, `GT5_MUSIC_USEDCAR_KEEP`

In the log: `[music]`

- [`music_on()`](../../GT5/src/gt5_music.cpp#L213)
- [`finish_at_line()`](../../GT5/src/gt5_music.cpp#L226): \[finishmusic\] GT5\_MUSIC\_FINISH\_AT=line: the finish folder starts as the car goes over the line (the race's lap counter passes the race's laps) instead of at the results screen. Anything else (unset included)
- [`shop_code(const char* code)`](../../GT5/src/gt5_music.cpp#L280)
- [`shop_cfg(bool* any)`](../../GT5/src/gt5_music.cpp#L294): Read once, on the game's script thread (where the music hooks run).
- [`shops_any()`](../../GT5/src/gt5_music.cpp#L312)
- [`shops_describe()`](../../GT5/src/gt5_music.cpp#L320): The settings, once in the log (only when one is set).
- [`watch_for(double fsecs)`](../../GT5/src/gt5_music.cpp#L347)
- [`hold_wait_ms(double fsecs)`](../../GT5/src/gt5_music.cpp#L363): \[shops2\] How long a held fade of the player's menu music lets it play on before it fades out and waits (ms of music). No shop set to keep the music
- [`race_probe(void)`](../../GT5/src/gt5_music.cpp#L373): The race as gt5\_telemetry.cpp last read it (any thread; it takes the telemetry's own lock).
- [`fanfare_race_on()`](../../GT5/src/gt5_music.cpp#L577): \[bspec\] The race the fanfare finished is still on: a race view was drawn in the last 2 s (the results are drawn over the race). Not known (no race camera found)
- [`flow_sit(const char* code)`](../../GT5/src/gt5_music.cpp#L584): \[flow\] What the game's own music that starts now is for: nothing was chosen in its options, so it names no choice.
- [`own_music_starts(const char* what, bool may_skip)`](../../GT5/src/gt5_music.cpp#L598): \[finish2\] The game's own music (another MMusic than the player's) starts while the finish folder plays: left out while the race still reads finished
- [`own_music_seen(const char* what)`](../../GT5/src/gt5_music.cpp#L620): The game starts its own music (not the player's): in a race (the probe sees the player's car) that is race music, for the "after a race" choice below (the game names no group for its own music).
- [`be32(uint32_t ea)`](../../GT5/src/gt5_music.cpp#L644)
- [`game_song()`](../../GT5/src/gt5_music.cpp#L650): The song that plays, when the scripts wait to hear of its end; else 0.
- [`game_skip_ask()`](../../GT5/src/gt5_music.cpp#L657): Asked by a key, a pad's or a wheel's button (any thread): 1 = it will be done.
- [`game_music_seen(ppu_context* ctx)`](../../GT5/src/gt5_music.cpp#L663)
- [`hold_drop()`](../../GT5/src/gt5_music.cpp#L689): \[bspec\] The held fade (gt5\_pre\_music\_fadeout) was not the finish's: the runtime stops the music as the game's fade would have.
- [`shop_music(const char* code)`](../../GT5/src/gt5_music.cpp#L699): \[shops\] The game starts music of its own (fadeinDirect, `code`) while the player's music stream is still open (s\_own\_live). 1 = it is a shop's with a setting and is left out
- [`shop_without_own(const char* code)`](../../GT5/src/gt5_music.cpp#L749): \[shops\] The settings need the player's own music: said once when one is set and the shop's music comes without it (GT5\_MUSIC unset, or the menus set to the game's own music in its options).
- [`guest_str(uint32_t ea, char* out, size_t size)`](../../GT5/src/gt5_music.cpp#L764): A guest string for the log (up to 31 bytes; "?" when it isn't one).
- [`gt5_music_library_wanted(void)`](../../GT5/src/gt5_music.cpp#L782): \[shops3\] gt5\_modfiles.cpp, as the game has loaded sound\_gt/library/bgm.lib (its bytes, read only, on the game's file thread). The file, all little-endian
- [`gt5_music_library_seen(const unsigned char* p, uint64_t size)`](../../GT5/src/gt5_music.cpp#L784)
- [`gt5_music_wanted(void)`](../../GT5/src/gt5_music.cpp#L842): gt5\_telemetry.cpp: 1 = read the car's data (the finish folder needs the race's state; the after-race folder whether the game's own music starts in a race).
- [`gt5_pre_music_play(ppu_context* ctx)`](../../GT5/src/gt5_music.cpp#L854): Before MMusic::play(this r3, const char\* name r4): 0 = the game's play always runs.
- [`gt5_pre_music_fadeout(ppu_context* ctx)`](../../GT5/src/gt5_music.cpp#L956): \[finish2\] Before MMusic::fadeout(this r3, float seconds f1): the game fading the player's music out while the race is finished (at the finish line) hands the finish to the runtime, and the game's fade is left out (1).
- [`gt5_hook_music_fadeout(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)`](../../GT5/src/gt5_music.cpp#L998)
- [`gt5_pre_music_fadein(ppu_context* ctx)`](../../GT5/src/gt5_music.cpp#L1005): \[finish2\] Before MMusic::fadeinDirect(this r3, const char\* code r4, float seconds f1): how SoundUtil starts the game's own music (\_\_BGMFadeinGroup), its finish fanfare too. Returns nothing its caller uses.
- [`gt5_hook_music_fadein(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)`](../../GT5/src/gt5_music.cpp#L1056)
- [`gt5_hook_music_play(ppu_context* ctx, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6)`](../../GT5/src/gt5_music.cpp#L1062): After it: \[shops\] out of MMusic::play again.
- [`gt5_music_tick(void)`](../../GT5/src/gt5_music.cpp#L1069): \[gameskip\] Once a pass of the game's vblank thread (gt5\_ticks.cpp).
- [`gt5_music_next_song(void)`](../../GT5/src/gt5_music.cpp#L1094): \[musicnext\] The key was pressed (the window's thread): the folder that plays goes on with its next song, or the game's own list does. 0: no song that can be skipped.
- [`gt5_music_prev_song(void)`](../../GT5/src/gt5_music.cpp#L1099): \[musicprev\] (Keroppi, 16 Dec) Shift with that key, or GT5\_MUSIC\_PREV\_KEY: the song before, as a wheel's songprev=.
- [`gt5_music_path_watch(void)`](../../GT5/src/gt5_music.cpp#L1106): \[shops2\] gt5\_modfiles.cpp's hook on the game's path lookup (any thread): nonzero while a held fade of the player's menu music watches for a kept screen loading; only then does the hook pass the paths on.
- [`gt5_music_path_seen(const char* path)`](../../GT5/src/gt5_music.cpp#L1116): \[shops2\] A path the game looks up while a held fade watches (lower case, '/' between parts, as gt5\_modfiles.cpp makes them).

## gt5_spotter.cpp

[GT5/src/gt5\_spotter.cpp](../../GT5/src/gt5_spotter.cpp), 653 lines

A spotter: a car on the left, on the right, on both sides, and clear again, from the radar's data (gt5\_telemetry.cpp: where the race's other cars are around the player's).

GT5\_SPOTTER "" = off (as always) light = a light at the edge of the picture on the side the car is on (menu/gt5\_spotter\_ui.h): no sound beep = soft notes: two going up on the side the car is on, two going down for clear voice = "car left", "car right", "three wide", "clear", spoken by a Windows voice (Settings \> Time & language \> Speech; the PC's own voices, read at run time: no sound files). Linux: notes. GT5\_SPOTTER\_VOLUME 0-100, unset = 40: its own volume (the game's volume doesn't change it) GT5\_VOICE which of the PC's voices speaks, by its name; unset = the first one for the language

Settings: `GT5_ENGINEER`, `GT5_ENGINEER_VOICE`, `GT5_SPOTTER`, `GT5_SPOTTER_VOLUME`, `GT5_VOICE`, `PS3_LANG`, `PS3_MUTE`

In the log: `[engineer]`, `[spotter]`

- [`now_s()`](../../GT5/src/gt5_spotter.cpp#L87)
- [`note(std::vector<int16_t>& pcm, float hz, int at, float l, float r, float vol)`](../../GT5/src/gt5_spotter.cpp#L99): A soft wooden note at `at` ms: a sine that dies away, with a little of its fourth harmonic at the start. l, r: how much of it on each side; vol 0..1.
- [`muted()`](../../GT5/src/gt5_spotter.cpp#L114): PS3\_MUTE=1 (a test nobody should hear: cellAudio.c) silences the voice and the beeps too; what would be said goes to the log.
- [`make_beep(Call c, float vol, std::vector<int16_t>& pcm)`](../../GT5/src/gt5_spotter.cpp#L116)
- [`play_pcm(const std::vector<int16_t>& pcm)`](../../GT5/src/gt5_spotter.cpp#L130)
- [`play_beep(Call c, int volume)`](../../GT5/src/gt5_spotter.cpp#L144)
- [`pick_voice(const wchar_t* const* langs, const wchar_t* name)`](../../GT5/src/gt5_spotter.cpp#L167): A voice for one of the languages ("Language=" names them in hex): the one called `name` if there is one, else the first.
- [`voice_ready(int lang)`](../../GT5/src/gt5_spotter.cpp#L199)
- [`radio(const std::vector<int16_t>& in, float vol, float pan, std::vector<int16_t>& out)`](../../GT5/src/gt5_spotter.cpp#L237): What the voice said, as over a radio: a band from 330 to 3200 Hz, the quiet parts brought up, all of it equally loud whatever voice it is, the set's soft click before and after. pan -1 .. 1
- [`speak_into(const wchar_t* text, std::vector<int16_t>& pcm)`](../../GT5/src/gt5_spotter.cpp#L283)
- [`speak(const char* text, int volume, float pan)`](../../GT5/src/gt5_spotter.cpp#L310)
- [`say(Call c, int volume, int lang)`](../../GT5/src/gt5_spotter.cpp#L322)
- [`voice_warm(int lang)`](../../GT5/src/gt5_spotter.cpp#L327)
- [`say_line(const gt5eng::Line& l, int volume, int lang)`](../../GT5/src/gt5_spotter.cpp#L334): \[engineer\] A sentence. false: no voice here.
- [`speaking()`](../../GT5/src/gt5_spotter.cpp#L335)
- [`play_beep(Call c, int volume)`](../../GT5/src/gt5_spotter.cpp#L340)
- [`say(Call c, int volume, int)`](../../GT5/src/gt5_spotter.cpp#L362): Linux: notes (no voices to read at run time here)
- [`voice_warm(int)`](../../GT5/src/gt5_spotter.cpp#L363)
- [`say_line(const gt5eng::Line&, int, int)`](../../GT5/src/gt5_spotter.cpp#L364)
- [`speaking()`](../../GT5/src/gt5_spotter.cpp#L365)
- [`announce(Call c)`](../../GT5/src/gt5_spotter.cpp#L368)
- [`beside(const Gt5Radar& rd, const Side& was)`](../../GT5/src/gt5_spotter.cpp#L383)
- [`Spotter::quiet()`](../../GT5/src/gt5_spotter.cpp#L409)
- [`Spotter::step(bool here)`](../../GT5/src/gt5_spotter.cpp#L410)
- [`card(const std::string& text, bool act)`](../../GT5/src/gt5_spotter.cpp#L446)
- [`card_off()`](../../GT5/src/gt5_spotter.cpp#L454)
- [`Talk::reset()`](../../GT5/src/gt5_spotter.cpp#L464)
- [`Talk::step(bool here, bool taken, bool cut)`](../../GT5/src/gt5_spotter.cpp#L467): taken: the spotter speaks, or a car is beside; cut: it has just spoken over a sentence.
- [`loop()`](../../GT5/src/gt5_spotter.cpp#L521)
- [`menu_language()`](../../GT5/src/gt5_spotter.cpp#L549): The menus' language as a column of gt5\_engineer.h's words; one they don't have is English.
- [`refresh()`](../../GT5/src/gt5_spotter.cpp#L570)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_spotter.cpp#L608)
- [`changed_heard(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_spotter.cpp#L611): Chosen in the menu, or another voice or volume: heard once, on the left (the spotter's thread makes every call).
- [`gt5_spotter_wanted(void)`](../../GT5/src/gt5_spotter.cpp#L620): For gt5\_telemetry.cpp: the radar's data is wanted while the spotter is on, the race while the engineer is.
- [`gt5_engineer_wanted(void)`](../../GT5/src/gt5_spotter.cpp#L621)
- [`gt5_engineer_found(void)`](../../GT5/src/gt5_spotter.cpp#L622): the menu's row is there only where it works
- [`gt5_spotter_start(void)`](../../GT5/src/gt5_spotter.cpp#L625): Once, when the game is loaded (gt5\_telemetry\_start, after the radar was looked for).
- [`gt5_spotter_light(float* left, float* right)`](../../GT5/src/gt5_spotter.cpp#L636): For the drawing (menu/gt5\_spotter\_ui.h). The lights: 0 they are off; left and right 0 (no car there) .. 1 (about to touch).
- [`gt5_engineer_card(char* text, size_t cap, float* age, float* stay, int* act)`](../../GT5/src/gt5_spotter.cpp#L643): The engineer's sentence while it is to be read: how long it is there already and how long it stays, seconds. 0: none.

## gt5_spotter_ui.h

[GT5/src/menu/gt5\_spotter\_ui.h](../../GT5/src/menu/gt5_spotter_ui.h), 89 lines

What the spotter and the race engineer show instead of saying it (gt5\_spotter.cpp). Part of gt5\_menu\_ui.cpp.

The spotter's lights (GT5\_SPOTTER=light): a bar of light at the edge of the picture on the side a car is on, amber, red when the two are about to touch; it comes and goes softly. The engineer's sentences (GT5\_ENGINEER, unless they are only heard): a card at the right, low enough to leave the list of drivers alone, for as long as it takes to read.

- [`ui_calls_due()`](../../GT5/src/menu/gt5_spotter_ui.h#L15): Anything to draw now?
- [`spotter_lights()`](../../GT5/src/menu/gt5_spotter_ui.h#L24)
- [`engineer_card()`](../../GT5/src/menu/gt5_spotter_ui.h#L54)
- [`ui_build_calls()`](../../GT5/src/menu/gt5_spotter_ui.h#L84)
