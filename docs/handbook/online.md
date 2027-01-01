# Playing together

LAN and online rooms, parties, chat, Discord. 12 files, 282 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_chat.cpp](#gt5_chatcpp) | GT5\_CHAT=1 (off by default): the chat of the player's stream on Twitch votes on what happens to them in a race. |
| [gt5\_chat.h](#gt5_chath) | GT5\_CHAT=1: the chat of the player's stream votes on what happens to them in a race. See gt5\_chat.cpp. |
| [gt5\_chat\_net.h](#gt5_chat_neth) | One encrypted connection to a server (TLS 1.2 or later, its certificate checked), for gt5\_chat.cpp. Windows: its own TLS (Schannel, secur32.dll). Linux |
| [gt5\_chat\_votes.h](#gt5_chat_votesh) | The votes of a stream's chat: which line is one, and the rounds. Nothing of the game and nothing of the network in here (linux/test\_chat.cpp tries it). |
| [gt5\_director\_plan.h](#gt5_director_planh) | A replay shown like a race on television: which car is in the picture, from where, and when that changes. Only the decisions: no game in here. |
| [gt5\_discord.cpp](#gt5_discordcpp) | Discord Rich Presence: the game on the player's own Discord profile ("Playing ...", with what they are doing). |
| [gt5\_memroom.cpp](#gt5_memroomcpp) | The sizes of the game's two big memories (23 Dec 2026). |
| [gt5\_memroom.h](#gt5_memroomh) | See gt5\_memroom.cpp |
| [gt5\_party.cpp](#gt5_partycpp) | Tag, Hide and seek, and Cat and mouse in LAN rooms and online parties (GT5\_PARTY=tag, hide or cat). The rules: gt5\_party.h. The channel between the copies |
| [gt5\_party.h](#gt5_partyh) | The rules of the party games in LAN rooms and online parties (GT5\_PARTY), with nothing of the game in them (linux/test\_party.cpp). |
| [gt5\_room.cpp](#gt5_roomcpp) | The copies of a LAN room or an online party talk to each other: for the party games (gt5\_party.cpp), and for players' cards (GT5\_ROOM\_CARD) |
| [gt5\_room.h](#gt5_roomh) | What the copies of the port in one LAN room or online party tell each other besides the game's own packets |

## gt5_chat.cpp

[GT5/src/gt5\_chat.cpp](../../GT5/src/gt5_chat.cpp), 420 lines, tried by [test\_chat.cpp](../../GT5/linux/test_chat.cpp)

GT5\_CHAT=1 (off by default): the chat of the player's stream on Twitch votes on what happens to them in a race. Three words are up for 90 seconds, the one with the most votes is what the next 30 seconds are like:

power 30 % more torque camera the view turned to the side slow 30 % less hud nothing drawn over the race heavy 300 kg more mirror the world and the steering the other way round

GT5\_CHAT\_CHANNEL: the name of the channel. Its chat is read as anybody can read it who isn't signed in: no account, no password, and nothing is ever written to it. What a line says is looked at for a vote and forgotten; who voted is kept as a number for that round only (gt5\_chat\_votes.h). No line, no viewer's name and no channel's name goes to the log.

Settings: `GT5_CHAT`, `GT5_CHAT_CHANNEL`, `GT5_HUD_THEME`, `GT5_LAN`, `LD_FRAMEGEN`

In the log: `[chat]`

- [`server()`](../../GT5/src/gt5_chat.cpp#L59)
- [`port()`](../../GT5/src/gt5_chat.cpp#L60)
- [`server()`](../../GT5/src/gt5_chat.cpp#L62)
- [`port()`](../../GT5/src/gt5_chat.cpp#L63)
- [`now_s()`](../../GT5/src/gt5_chat.cpp#L88)
- [`flag(volatile long* f, long v)`](../../GT5/src/gt5_chat.cpp#L98)
- [`put_on()`](../../GT5/src/gt5_chat.cpp#L110): Under s\_m: what the chat has chosen and what the rules say, on the car and the picture.
- [`apply(int e)`](../../GT5/src/gt5_chat.cpp#L123): Under s\_m. e: the effect the game should have from now on, -1 none.
- [`can_now(const Gt5ChatRace& r)`](../../GT5/src/gt5_chat.cpp#L131)
- [`hear(const std::string& line, const std::string& channel, chat::Link& link, bool* again)`](../../GT5/src/gt5_chat.cpp#L155)
- [`listen(const std::string& channel, unsigned gen, chat::Link& link)`](../../GT5/src/gt5_chat.cpp#L183): Until the connection is over, or another channel or none is wanted.
- [`chat_thread()`](../../GT5/src/gt5_chat.cpp#L212)
- [`refresh()`](../../GT5/src/gt5_chat.cpp#L264)
- [`setting_changed(const char* key, const char*, const char*, void*)`](../../GT5/src/gt5_chat.cpp#L286)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_chat.cpp#L293)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_chat.cpp#L294)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_chat.cpp#L295)
- [`gt5_chat_start(void)`](../../GT5/src/gt5_chat.cpp#L299)
- [`gt5_chat_wanted(void)`](../../GT5/src/gt5_chat.cpp#L310)
- [`gt5_chat_update(const Gt5CarState* st, const Gt5ChatRace* r)`](../../GT5/src/gt5_chat.cpp#L312)
- [`gt5_chat_frame(void)`](../../GT5/src/gt5_chat.cpp#L337)
- [`gt5_chat_read(Gt5ChatShow* out)`](../../GT5/src/gt5_chat.cpp#L344)
- [`gt5_chat_car_changed(uint32_t ms)`](../../GT5/src/gt5_chat.cpp#L358)
- [`gt5_effects_rules(const Gt5ChatRace* r, float power, float kilos, float turn, int mirror, int nohud)`](../../GT5/src/gt5_chat.cpp#L364)
- [`gt5_chat_view_turn(void)`](../../GT5/src/gt5_chat.cpp#L383)
- [`gt5_hook_engine_torque(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t r5, uint64_t)`](../../GT5/src/gt5_chat.cpp#L386): What an engine (r3) gives (r5: whose, 0 or a place of the caller's when it is only asked): the torque in f1.
- [`gt5_hook_car_mass(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_chat.cpp#L398): The car's mass and the body's (r3: the car), as they have just been written.

## gt5_chat.h

[GT5/src/gt5\_chat.h](../../GT5/src/gt5_chat.h), 37 lines, tried by [test\_chat.cpp](../../GT5/linux/test_chat.cpp)

GT5\_CHAT=1: the chat of the player's stream votes on what happens to them in a race. See gt5\_chat.cpp.

## gt5_chat_net.h

[GT5/src/gt5\_chat\_net.h](../../GT5/src/gt5_chat_net.h), 434 lines

One encrypted connection to a server (TLS 1.2 or later, its certificate checked), for gt5\_chat.cpp. Windows: its own TLS (Schannel, secur32.dll). Linux: the system's OpenSSL (libssl 3 or 1.1), looked for when it is wanted. GT5\_CHAT\_TEST (linux/test\_chat\_link.cpp only): takes a certificate nobody has signed when asked to. GT5\_CHAT\_OPENSSL: OpenSSL on Windows too.

- [`chat::Link::~Link()`](../../GT5/src/gt5_chat_net.h#L53)
- [`chat::Link::why()`](../../GT5/src/gt5_chat_net.h#L56): what went wrong, for the log
- [`chat::Link::open(const char* host, int port)`](../../GT5/src/gt5_chat_net.h#L59): Connects and says hello; at most about 10 seconds a step.
- [`chat::Link::busy()`](../../GT5/src/gt5_chat_net.h#L77)
- [`chat::Link::busy()`](../../GT5/src/gt5_chat_net.h#L81)
- [`chat::Link::fail(const char* what, long code = 0)`](../../GT5/src/gt5_chat_net.h#L86)
- [`chat::Link::wait(bool to_write, int ms)`](../../GT5/src/gt5_chat_net.h#L94): Is there something to read (or room to write) within ms? The socket never waits by itself.
- [`chat::Link::dial(const char* host, int port)`](../../GT5/src/gt5_chat_net.h#L105)
- [`chat::Link::shut()`](../../GT5/src/gt5_chat_net.h#L142)
- [`chat::Link::put(const char* p, size_t n)`](../../GT5/src/gt5_chat_net.h#L154): All of it, plain, within ten seconds.
- [`chat::Link::take(int ms)`](../../GT5/src/gt5_chat_net.h#L169): What has come, plain, at the end of in\_. 1, 0 (nothing within ms), -1.
- [`chat::Link::sec()`](../../GT5/src/gt5_chat_net.h#L187)
- [`chat::Link::lib()`](../../GT5/src/gt5_chat_net.h#L218)
- [`chat::Link::again(int r, int ms)`](../../GT5/src/gt5_chat_net.h#L243): 1: go on; 0: nothing within ms; -1: over. r: what the call gave.
- [`Link::hello(const char* host)`](../../GT5/src/gt5_chat_net.h#L255)
- [`Link::write(const std::string& s)`](../../GT5/src/gt5_chat_net.h#L310)
- [`Link::read(std::string& out, int ms)`](../../GT5/src/gt5_chat_net.h#L327)
- [`Link::close()`](../../GT5/src/gt5_chat_net.h#L359)
- [`Link::hello(const char* host)`](../../GT5/src/gt5_chat_net.h#L370)
- [`Link::write(const std::string& s)`](../../GT5/src/gt5_chat_net.h#L398)
- [`Link::read(std::string& out, int ms)`](../../GT5/src/gt5_chat_net.h#L409)
- [`Link::close()`](../../GT5/src/gt5_chat_net.h#L422)

## gt5_chat_votes.h

[GT5/src/gt5\_chat\_votes.h](../../GT5/src/gt5_chat_votes.h), 219 lines

The votes of a stream's chat: which line is one, and the rounds. Nothing of the game and nothing of the network in here (linux/test\_chat.cpp tries it). gt5\_chat.cpp puts it to use.

Two minutes a round: 90 seconds of voting between three things, then the one with the most votes for 30 seconds. The clock only runs while the player drives. A viewer has one vote a round and may change it. Who voted is kept as a number made from the name and a random one that is new with every round: nothing of a name stays.

- [`chat::word(int e)`](../../GT5/src/gt5_chat_votes.h#L21): What a viewer types. In English for everybody: a chat is.
- [`chat::low(char c)`](../../GT5/src/gt5_chat_votes.h#L33)
- [`chat::channel_name(std::string_view s)`](../../GT5/src/gt5_chat_votes.h#L36): The channel as the player wrote it (its name, with a \# or an @, the address of its page) -\> its name, "" = that is none.
- [`chat::parse(std::string_view s, std::string_view channel)`](../../GT5/src/gt5_chat_votes.h#L56): One line of the server's, without its end.
- [`chat::vote_of(std::string_view s, const int choice[kChoices])`](../../GT5/src/gt5_chat_votes.h#L90): What was said -\> which of the choices it votes for, -1 = none. The word or the number and nothing else, as often as they like, with or without a "!" before it
- [`chat::Rounds::Rounds(uint64_t seed)`](../../GT5/src/gt5_chat_votes.h#L123)
- [`chat::Rounds::reset()`](../../GT5/src/gt5_chat_votes.h#L126): A race begins: from the start again.
- [`chat::Rounds::drive(double s, unsigned can)`](../../GT5/src/gt5_chat_votes.h#L134): s: seconds driven since the last call. can: the effects that can be had now (bits). -\> true when `effect` changed.
- [`chat::Rounds::vote(std::string_view who, int c)`](../../GT5/src/gt5_chat_votes.h#L147): who voted for choice c (vote\_of).
- [`chat::Rounds::show()`](../../GT5/src/gt5_chat_votes.h#L163)
- [`chat::Rounds::number(std::string_view who)`](../../GT5/src/gt5_chat_votes.h#L168)
- [`chat::Rounds::begin(unsigned can)`](../../GT5/src/gt5_chat_votes.h#L177)
- [`chat::Rounds::decide(unsigned can)`](../../GT5/src/gt5_chat_votes.h#L194)

## gt5_director_plan.h

[GT5/src/gt5\_director\_plan.h](../../GT5/src/gt5_director_plan.h), 1225 lines

A replay shown like a race on television: which car is in the picture, from where, and when that changes. Only the decisions: no game in here. It is fed with where every car was (gt5\_director.cpp reads that from the replay's file) and with the road's surface, and answers for every step of the replay which shot it is and, for a camera of our own, where that stands. linux/test\_director.cpp feeds it whole made-up races.

- [`director::operator+(V3 a, V3 b)`](../../GT5/src/gt5_director_plan.h#L41)
- [`director::operator-(V3 a, V3 b)`](../../GT5/src/gt5_director_plan.h#L42)
- [`director::operator*(V3 a, float f)`](../../GT5/src/gt5_director_plan.h#L43)
- [`director::dot(V3 a, V3 b)`](../../GT5/src/gt5_director_plan.h#L44)
- [`director::size(V3 a)`](../../GT5/src/gt5_director_plan.h#L45)
- [`director::turn_of(V3 d)`](../../GT5/src/gt5_director_plan.h#L46): to the left, from +X
- [`director::rise_of(V3 d)`](../../GT5/src/gt5_director_plan.h#L47)
- [`director::cubic(float a, float b, float c, float d, float f)`](../../GT5/src/gt5_director_plan.h#L49): through b and c
- [`director::Cars::begin(int cars, int player, int each = 3)`](../../GT5/src/gt5_director_plan.h#L65)
- [`director::Cars::add(int frame, int car, bool there, const float place[3], const float turn[4])`](../../GT5/src/gt5_director_plan.h#L67): Every step's cars, in order. The place and the turn as the game has them.
- [`director::Cars::frames()`](../../GT5/src/gt5_director_plan.h#L91)
- [`director::Cars::clampk(int k)`](../../GT5/src/gt5_director_plan.h#L92)
- [`director::Cars::at(int k, int i)`](../../GT5/src/gt5_director_plan.h#L93)
- [`director::Cars::good(int k, int i)`](../../GT5/src/gt5_director_plan.h#L94)
- [`director::Cars::raw(int k, int i)`](../../GT5/src/gt5_director_plan.h#L95)
- [`director::Cars::place(float frame, int i)`](../../GT5/src/gt5_director_plan.h#L96)
- [`director::Cars::axes(float frame, int i)`](../../GT5/src/gt5_director_plan.h#L104)
- [`director::Cars::speed(int k, int i)`](../../GT5/src/gt5_director_plan.h#L118)
- [`director::Cars::sift()`](../../GT5/src/gt5_director_plan.h#L122): A car that is somewhere else from one step to the next: the game puts one back on the road that got stuck beside it. Such a stretch isn't there for us.
- [`director::Road::make(const Cars& c, const Surface* surface)`](../../GT5/src/gt5_director_plan.h#L151)
- [`director::Road::sides()`](../../GT5/src/gt5_director_plan.h#L259)
- [`director::Road::mark(float px, float py)`](../../GT5/src/gt5_director_plan.h#L305)
- [`director::Road::is_open(float px, float py)`](../../GT5/src/gt5_director_plan.h#L312)
- [`director::Road::under(float px, float py, float pz, float* h)`](../../GT5/src/gt5_director_plan.h#L320): The ground under a place; false: none that hangs together with the road.
- [`director::Road::sees(V3 a, V3 b)`](../../GT5/src/gt5_director_plan.h#L322): Nothing of the ground, and no end of it, between two places.
- [`director::Road::bend(float s)`](../../GT5/src/gt5_director_plan.h#L335)
- [`director::what_name(int w)`](../../GT5/src/gt5_director_plan.h#L340)
- [`director::Story::at(int t, int i)`](../../GT5/src/gt5_director_plan.h#L354)
- [`director::Story::tell(const Cars& c, const Road& r)`](../../GT5/src/gt5_director_plan.h#L356)
- [`director::Story::progress(const Cars& c, const Road& r)`](../../GT5/src/gt5_director_plan.h#L371)
- [`director::Story::runs(int t, int i, float least = 5.0f)`](../../GT5/src/gt5_director_plan.h#L408)
- [`director::Story::passes()`](../../GT5/src/gt5_director_plan.h#L412): One car behind another for a second and a half, then ahead of it for as long, both of them racing. What changes to and fro in between is one pass, and counts from when it stayed.
- [`director::Story::spins(const Cars& c, const Road& r)`](../../GT5/src/gt5_director_plan.h#L440)
- [`director::Story::ends(const Cars& c)`](../../GT5/src/gt5_director_plan.h#L462)
- [`director::Story::add(int t, int i, float w, int what_, int with_ = -1)`](../../GT5/src/gt5_director_plan.h#L483)
- [`director::Story::value(const Cars& c, const Road& r)`](../../GT5/src/gt5_director_plan.h#L493)
- [`director::kind_name(int k)`](../../GT5/src/gt5_director_plan.h#L555)
- [`director::project(const View& w, V3 q, float* px, float* py, float* depth)`](../../GT5/src/gt5_director_plan.h#L569): Where a point lies in the picture: -1 .. 1 across and up, and how far ahead of the camera.
- [`director::Plan::make(const Surface* surface)`](../../GT5/src/gt5_director_plan.h#L601): After cars.add() for the whole recording. surface: may be missing. false: nothing to plan with; the game's cameras stay.
- [`director::Plan::at(float frame)`](../../GT5/src/gt5_director_plan.h#L616)
- [`director::Plan::view(const Shot& s, float frame, View* out)`](../../GT5/src/gt5_director_plan.h#L623)
- [`director::Plan::cut()`](../../GT5/src/gt5_director_plan.h#L636)
- [`director::Plan::soft(std::vector<float>& v, float sigma)`](../../GT5/src/gt5_director_plan.h#L745)
- [`director::Plan::sg(float seconds)`](../../GT5/src/gt5_director_plan.h#L761): in samples
- [`director::Plan::leg(const Shot& sh, Leg* l)`](../../GT5/src/gt5_director_plan.h#L763)
- [`director::Plan::height(float s, float n, float pz, bool* have)`](../../GT5/src/gt5_director_plan.h#L802)
- [`director::Plan::look(const Leg& l, std::vector<V3>& p, std::vector<V3>& q, float ease, std::vector<View>* out)`](../../GT5/src/gt5_director_plan.h#L816): Turned to look from p at the points q, evenly; and as much of it in the picture as `need` says (half angles, up and across).
- [`director::Plan::across(const View& w, V3 q)`](../../GT5/src/gt5_director_plan.h#L828): how much of the half picture's height q needs, as a tangent
- [`director::Plan::zoom(const Leg& l, std::vector<View>& w, float least, float most, float room, float with_far)`](../../GT5/src/gt5_director_plan.h#L836)
- [`director::Plan::film(const Shot& sh, const Leg& l, const Try& t, std::vector<View>* out)`](../../GT5/src/gt5_director_plan.h#L856)
- [`director::Plan::wrong(const Shot& sh, const std::vector<View>& w, int in, int out, int k0, float* pair, ...)`](../../GT5/src/gt5_director_plan.h#L962)
- [`director::Plan::ahead_of(const Shot& sh)`](../../GT5/src/gt5_director_plan.h#L1031)
- [`director::Plan::spots(const Leg& l, uint32_t salt, std::vector<Try>* out)`](../../GT5/src/gt5_director_plan.h#L1042): Places beside the road that see the cars all through a shot: for each camera that stands the best three, well apart.
- [`director::Plan::taste(int kind, int what)`](../../GT5/src/gt5_director_plan.h#L1101)
- [`director::Plan::angles()`](../../GT5/src/gt5_director_plan.h#L1120)
- [`director::Plan::chance(uint32_t v)`](../../GT5/src/gt5_director_plan.h#L1195): the same every time
- [`director::Plan::clash(const Shot& a, const Cand& x, const Shot& b, const Cand& y)`](../../GT5/src/gt5_director_plan.h#L1200)
- [`director::Plan::stale(const A& all, const B& best, size_t q, size_t p, int kind)`](../../GT5/src/gt5_director_plan.h#L1212)

## gt5_discord.cpp

[GT5/src/gt5\_discord.cpp](../../GT5/src/gt5_discord.cpp), 348 lines

Discord Rich Presence: the game on the player's own Discord profile ("Playing ...", with what they are doing).

GT5\_DISCORD\_APP the application id (digits) of a Discord application: the player's own, made at discord.com/developers/applications (its name is what Discord shows after "Playing"). unset = off: nothing here runs and no pipe is opened GT5\_DISCORD\_PIPE test switch: the one pipe to talk to, in place of Discord's own (discord\_test.cpp)

Settings: `GT5_DISCORD_APP`

In the log: `[discord]`

- [`Activity::operator==(const Activity& o)`](../../GT5/src/gt5_discord.cpp#L52)
- [`describe(bool driving, const Gt5CarState& st)`](../../GT5/src/gt5_discord.cpp#L56): The two lines for the car's data as it is now. driving: gt5\_car\_state\_read gave a state this moment.
- [`json_text(const std::string& s)`](../../GT5/src/gt5_discord.cpp#L78)
- [`activity_json(const Activity& a, unsigned long pid, long long start, unsigned nonce)`](../../GT5/src/gt5_discord.cpp#L97): The SET\_ACTIVITY command. start: when the game started, seconds since 1970 (Discord counts up from it).
- [`id_ok(const char* s)`](../../GT5/src/gt5_discord.cpp#L109): An application id is a number of 15 to 22 digits.
- [`close_code(const std::string& j)`](../../GT5/src/gt5_discord.cpp#L118): The number after "code": in a closing message (4000 = the application id isn't one Discord knows).
- [`ms_now()`](../../GT5/src/gt5_discord.cpp#L136)
- [`Pipe::is_open()`](../../GT5/src/gt5_discord.cpp#L144)
- [`Pipe::close()`](../../GT5/src/gt5_discord.cpp#L145)
- [`Pipe::open(const char* name)`](../../GT5/src/gt5_discord.cpp#L150)
- [`Pipe::put(const void* p, size_t n)`](../../GT5/src/gt5_discord.cpp#L156)
- [`Pipe::send(uint32_t op, const std::string& json)`](../../GT5/src/gt5_discord.cpp#L167)
- [`Pipe::waiting()`](../../GT5/src/gt5_discord.cpp#L182): Bytes waiting to be read; -1 = the other end is gone.
- [`Pipe::get(void* p, size_t n, int timeout_ms)`](../../GT5/src/gt5_discord.cpp#L188)
- [`Pipe::recv(uint32_t* op, std::string* json, int wait_ms)`](../../GT5/src/gt5_discord.cpp#L210): One message. 1 = read, 0 = nothing there yet (only with wait\_ms 0), -1 = the pipe is gone or what came is not a message (the pipe is closed then).
- [`connect(Pipe& pipe, const char* app, const char* only_pipe)`](../../GT5/src/gt5_discord.cpp#L241): Finds Discord's pipe and greets it. true = Discord answered READY.
- [`worker(std::string app, std::string only_pipe)`](../../GT5/src/gt5_discord.cpp#L266)
- [`gt5_discord_wanted(void)`](../../GT5/src/gt5_discord.cpp#L324): 1: GT5\_DISCORD\_APP names an application id (gt5\_telemetry.cpp asks, to switch the car's data on).
- [`gt5_discord_start(void)`](../../GT5/src/gt5_discord.cpp#L331): Once, when the game is loaded (gt5\_cockpit.cpp's start-up hook, after gt5\_telemetry\_start).

## gt5_memroom.cpp

[GT5/src/gt5\_memroom.cpp](../../GT5/src/gt5_memroom.cpp), 152 lines, tried by [test\_memroom.cpp](../../GT5/linux/test_memroom.cpp)

The sizes of the game's two big memories (23 Dec 2026).

The console had 256 MB of main memory and 256 MB of graphics memory, and the game shares out all of it: in an ordinary race with 12 cars 182 MB of its heap were taken and 244 of the 256 MB for graphics. When the heap is full the game waits for memory without an end, a freeze without a word; when graphics memory is full it goes on with address 0.

In the log: `[memory]`

- [`heap_word()`](../../GT5/src/gt5_memroom.cpp#L54): The word: 0x10000000, one that differs, then (2.xx: after a 0) 0x01234567, 0x89ABCDEF, 0x4000.
- [`set_sizes()`](../../GT5/src/gt5_memroom.cpp#L66)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_memroom.cpp#L95)
- [`config_place(uint32_t toc)`](../../GT5/src/gt5_memroom.cpp#L100): What the game notes of the graphics side: {graphics memory's address, the fixed size, the size it was told, ..}.
- [`gt5_hook_mem_config(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memroom.cpp#L117): The game's graphics start-up is done, its table isn't filled yet.
- [`gt5_memroom_heap()`](../../GT5/src/gt5_memroom.cpp#L129)
- [`gt5_memroom_graphics()`](../../GT5/src/gt5_memroom.cpp#L130)
- [`gt5_pre_mem_jumps(ppu_context* ctx)`](../../GT5/src/gt5_memroom.cpp#L134): r3 the commands' writer {.., +8 where it stands}, r4 words, r5 the offset the first jump leads to, -1: the game found none. It lies r29 words behind r30, where the writer stands
- [`gt5_hook_mem_jumps(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_memroom.cpp#L151)

## gt5_memroom.h

[GT5/src/gt5\_memroom.h](../../GT5/src/gt5_memroom.h), 6 lines, tried by [test\_memroom.cpp](../../GT5/linux/test_memroom.cpp)

See gt5\_memroom.cpp

## gt5_party.cpp

[GT5/src/gt5\_party.cpp](../../GT5/src/gt5_party.cpp), 221 lines, tried by [test\_party.cpp](../../GT5/linux/test_party.cpp)

Tag, Hide and seek, and Cat and mouse in LAN rooms and online parties (GT5\_PARTY=tag, hide or cat). The rules: gt5\_party.h. The channel between the copies: gt5\_room.cpp. What the player sees: menu/gt5\_party\_ui.cpp.

Where the cars are: each copy sends its own (gt5\_telemetry.cpp's read of the player's car, the radar's) under its player's ID, ten times a second to one copy only, the judge, which runs the rules for all and says four times a second how it stands. So nobody has to find out which car on his track is whose, and everybody sees the same result. The judge is the room's owner; when he doesn't play along, the one with the lowest address. The judge's game counts, whatever the others have chosen. Who has chosen nothing plays what the room's owner has chosen, as long as he is in his room (GT5\_PARTY=off: not).

Log: "\[party\] ..." when a game starts and which copy judges.

Settings: `GT5_LAN`, `GT5_PARTY`

In the log: `[party]`

- [`ms_of(double t)`](../../GT5/src/gt5_party.cpp#L58)
- [`own_place(double t, Place* p)`](../../GT5/src/gt5_party.cpp#L60)
- [`show(const State* s, const char* me, double t)`](../../GT5/src/gt5_party.cpp#L77)
- [`blind(bool on)`](../../GT5/src/gt5_party.cpp#L88)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_party.cpp#L93)
- [`loaded()`](../../GT5/src/gt5_party.cpp#L105)
- [`gt5_party_wanted(void)`](../../GT5/src/gt5_party.cpp#L118)
- [`gt5_party_listens(void)`](../../GT5/src/gt5_party.cpp#L123)
- [`gt5_party_blind(void)`](../../GT5/src/gt5_party.cpp#L124)
- [`gt5_party_view(party::View* out)`](../../GT5/src/gt5_party.cpp#L126)
- [`gt5_party_run(double t, const room::Here& h)`](../../GT5/src/gt5_party.cpp#L135): From the room's thread, again and again.
- [`gt5_party_packet(int type, room::In& in, uint32_t ip, const char* me, double t)`](../../GT5/src/gt5_party.cpp#L205)

## gt5_party.h

[GT5/src/gt5\_party.h](../../GT5/src/gt5_party.h), 438 lines, tried by [test\_party.cpp](../../GT5/linux/test_party.cpp)

The rules of the party games in LAN rooms and online parties (GT5\_PARTY), with nothing of the game in them (linux/test\_party.cpp). One copy, the judge, runs them for everybody: the room's owner when he plays along, else the one with the lowest address (gt5\_party.cpp). The others send it where their car is, and show what it says.

Tag: one is it; touching another car passes it on. 5 minutes; who was free for longest wins. Hide and seek: a minute to hide, 5 minutes to be found; who comes within 10 metres of a hidden car has found it, and the found one seeks too. Who hid for longest wins. No radar and no course map while it goes on. Cat and mouse: two cars, 90 seconds; the car behind scores while it is close, the one in front while it is away. Then the places change. More than two in the room: those who drove least are next.

- [`party::put_place(room::Out& o, const Place& p)`](../../GT5/src/gt5_party.h#L59)
- [`party::get_place(room::In& in, Place& p)`](../../GT5/src/gt5_party.h#L67)
- [`party::put_state(room::Out& o, const State& s, uint32_t ms)`](../../GT5/src/gt5_party.h#L79)
- [`party::get_state(room::In& in, State& s, uint32_t* ms)`](../../GT5/src/gt5_party.h#L89)
- [`party::Clock::mine(double now, uint32_t their_ms, double round_trip)`](../../GT5/src/gt5_party.h#L112): when, by our clock, the other wrote it
- [`party::at_time(const Car& c, double dt)`](../../GT5/src/gt5_party.h#L124)
- [`party::dist2(const Car& a, const Car& b)`](../../GT5/src/gt5_party.h#L132)
- [`party::touch(const Car& a, const Car& b)`](../../GT5/src/gt5_party.h#L135): Two cars' outlines, seen from above, touch.
- [`party::Judge::start(uint8_t game, uint32_t seed)`](../../GT5/src/gt5_party.h#L154)
- [`party::Judge::join(uint32_t id, const char* name)`](../../GT5/src/gt5_party.h#L164)
- [`party::Judge::leave(uint32_t id)`](../../GT5/src/gt5_party.h#L175)
- [`party::Judge::only(const std::vector<uint32_t>& ids)`](../../GT5/src/gt5_party.h#L176)
- [`party::Judge::place(uint32_t id, const Place& p, double when)`](../../GT5/src/gt5_party.h#L178)
- [`party::Judge::step(double now)`](../../GT5/src/gt5_party.h#L183)
- [`party::Judge::by(uint32_t id)`](../../GT5/src/gt5_party.h#L240)
- [`party::Judge::row_of(const Player* q)`](../../GT5/src/gt5_party.h#L241)
- [`party::Judge::roll(uint32_t n)`](../../GT5/src/gt5_party.h#L242)
- [`party::Judge::any_here()`](../../GT5/src/gt5_party.h#L243)
- [`party::Judge::late()`](../../GT5/src/gt5_party.h#L244)
- [`party::Judge::phase(Phase ph, int seconds)`](../../GT5/src/gt5_party.h#L245)
- [`party::Judge::news(What w, const Player* a, const Player* b)`](../../GT5/src/gt5_party.h#L246)
- [`party::Judge::tidy(double now)`](../../GT5/src/gt5_party.h#L248): who is gone leaves the list, between the rounds
- [`party::Judge::ready()`](../../GT5/src/gt5_party.h#L258)
- [`party::Judge::roles()`](../../GT5/src/gt5_party.h#L268): The roles stand during the countdown already; one who leaves then is replaced.
- [`party::Judge::go()`](../../GT5/src/gt5_party.h#L294)
- [`party::Judge::over()`](../../GT5/src/gt5_party.h#L301)
- [`party::Judge::tag(double now, double dt)`](../../GT5/src/gt5_party.h#L313)
- [`party::Judge::seek(double now, double dt)`](../../GT5/src/gt5_party.h#L343)
- [`party::Judge::cat(double now, double dt)`](../../GT5/src/gt5_party.h#L369)
- [`party::Judge::behind(const Car& l, const Car& c)`](../../GT5/src/gt5_party.h#L411): How far the car behind is, along the way the one in front came.
- [`party::Judge::gap_of(float m)`](../../GT5/src/gt5_party.h#L426)
- [`party::Judge::fill()`](../../GT5/src/gt5_party.h#L428)

## gt5_room.cpp

[GT5/src/gt5\_room.cpp](../../GT5/src/gt5_room.cpp), 807 lines, tried by [test\_room.cpp](../../GT5/linux/test_room.cpp)

The copies of a LAN room or an online party talk to each other: for the party games (gt5\_party.cpp), and for players' cards (GT5\_ROOM\_CARD): the picture, levels, licence, flag and line of text on a player's "Basic Info", which GT5's servers gave and nobody gives any more.

Settings: `GT5_LAN`, `GT5_ROOM_CARD`

In the log: `[room]`

- [`now_s()`](../../GT5/src/gt5_room.cpp#L76)
- [`lan_on()`](../../GT5/src/gt5_room.cpp#L101)
- [`slurp(const std::string& path, size_t max)`](../../GT5/src/gt5_room.cpp#L103)
- [`beside_settings(const char* what)`](../../GT5/src/gt5_room.cpp#L121)
- [`pc_country()`](../../GT5/src/gt5_room.cpp#L129): The country this PC is set to, two small letters; "" when it doesn't say.
- [`save_path()`](../../GT5/src/gt5_room.cpp#L148)
- [`file_time(const std::string& p)`](../../GT5/src/gt5_room.cpp#L154)
- [`read_mine()`](../../GT5/src/gt5_room.cpp#L160)
- [`pic_name(uint32_t pic)`](../../GT5/src/gt5_room.cpp#L190)
- [`find_dir()`](../../GT5/src/gt5_room.cpp#L192)
- [`write_pic(uint32_t pic, const uint8_t* points)`](../../GT5/src/gt5_room.cpp#L212)
- [`seat(uint32_t ip)`](../../GT5/src/gt5_room.cpp#L227)
- [`own_ip()`](../../GT5/src/gt5_room.cpp#L233)
- [`room_here(bool* own)`](../../GT5/src/gt5_room.cpp#L242): Whose room this player is in: an address, 0 none or not known; own: it is their own. In a room without a line to anybody it is their own, unless one other player had a room when they went in
- [`talks()`](../../GT5/src/gt5_room.cpp#L263)
- [`say_hello(uint32_t ip)`](../../GT5/src/gt5_room.cpp#L265)
- [`took_hello(const room::Hello& h, uint32_t ip, double t)`](../../GT5/src/gt5_room.cpp#L280)
- [`took_ask(uint32_t pic, uint64_t missing, uint32_t ip, double t)`](../../GT5/src/gt5_room.cpp#L310): Pieces the other side still needs, a few for each time it asks.
- [`took_piece(uint32_t pic, uint32_t index, const uint8_t* p, int n, uint32_t ip)`](../../GT5/src/gt5_room.cpp#L333)
- [`ask_for_pictures(double t)`](../../GT5/src/gt5_room.cpp#L350): Asks for what is missing of the pictures. One that doesn't come is asked for less and less often.
- [`took(const uint8_t* b, int n, uint32_t ip, double t)`](../../GT5/src/gt5_room.cpp#L369)
- [`wanted()`](../../GT5/src/gt5_room.cpp#L403): nothing chosen: only listens whether the room's owner has a game
- [`party(double t)`](../../GT5/src/gt5_room.cpp#L405)
- [`loop()`](../../GT5/src/gt5_room.cpp#L425)
- [`ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_room.cpp#L472)
- [`rd(uint32_t ea)`](../../GT5/src/gt5_room.cpp#L474)
- [`wr(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_room.cpp#L482)
- [`script_text(uint32_t obj, int max)`](../../GT5/src/gt5_room.cpp#L489): A script text: the characters' address is at +0x14 of its object. Up to max characters, "" when it isn't one.
- [`calls_there()`](../../GT5/src/gt5_room.cpp#L507)
- [`Frame::Frame(ppu_context* ctx, uint32_t size)`](../../GT5/src/gt5_room.cpp#L533)
- [`Frame::~Frame()`](../../GT5/src/gt5_room.cpp#L544)
- [`Frame::call(uint32_t fn, uint32_t a3 = 0, uint32_t a4 = 0, uint32_t a5 = 0)`](../../GT5/src/gt5_room.cpp#L545)
- [`answers()`](../../GT5/src/gt5_room.cpp#L561)
- [`card_of(const char* name, Card* out)`](../../GT5/src/gt5_room.cpp#L578): The card of this player, ours too; the picture's file is there when pic isn't 0.
- [`put_text(uint32_t at, uint32_t chars, const char* s)`](../../GT5/src/gt5_room.cpp#L596): the game's std::string at at; a long one's characters at chars
- [`give_text(Frame& f, uint32_t to, uint32_t scratch, const char* s)`](../../GT5/src/gt5_room.cpp#L606): A script text of s into the slot at to.
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_room.cpp#L624)
- [`loaded()`](../../GT5/src/gt5_room.cpp#L626)
- [`gt5_room_found(void)`](../../GT5/src/gt5_room.cpp#L639): For the in-game menu: this version of the game can show cards.
- [`gt5_room_send(const void* p, int len, uint32_t ip)`](../../GT5/src/gt5_room.cpp#L646)
- [`gt5_room_wake(void)`](../../GT5/src/gt5_room.cpp#L648)
- [`gt5_pre_user_profile_ask(ppu_context* ctx)`](../../GT5/src/gt5_room.cpp#L659): UserProfile2.requestUserProfile(\<user id\>, ...): the game's own request goes its way (to nowhere); which one it is, is noted.
- [`gt5_hook_user_profile_ask(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_room.cpp#L668)
- [`gt5_pre_grim_ready(ppu_context* ctx)`](../../GT5/src/gt5_room.cpp#L686): Grim2.isInitialize2(): only the wait for a request asks it, right after the request was made.
- [`gt5_hook_grim_ready(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_room.cpp#L704)
- [`gt5_pre_http_done(ppu_context* ctx)`](../../GT5/src/gt5_room.cpp#L707): A request's isDone().
- [`gt5_hook_http_done(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_room.cpp#L725)
- [`gt5_pre_user_profile_decode(ppu_context* ctx)`](../../GT5/src/gt5_room.cpp#L728): UserProfile2.decodeUserProfile(request): the map from the card instead of from the server's answer.
- [`gt5_hook_user_profile_decode(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_room.cpp#L792)
- [`gt5_pre_photo_path(ppu_context* ctx)`](../../GT5/src/gt5_room.cpp#L795): Photo.getImagePath(\<photo id\>): a card's picture is a file of ours.
- [`gt5_hook_photo_path(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_room.cpp#L806)

## gt5_room.h

[GT5/src/gt5\_room.h](../../GT5/src/gt5_room.h), 443 lines, tried by [test\_room.cpp](../../GT5/linux/test_room.cpp)

What the copies of the port in one LAN room or online party tell each other besides the game's own packets: the players' cards (GT5\_ROOM\_CARD) and the party games (GT5\_PARTY, gt5\_party.h). Here: the packets, the save's and the picture's readers, with nothing of the game in them (linux/test\_room.cpp). The channel, the thread and the game's side: gt5\_room.cpp.

Whatever arrives comes from another PC: every length is checked, a text is cut to clean UTF-8 without control characters, and a picture travels as plain 16-bit points; the file the game opens is written here (png), never one that somebody sent.

- [`room::Out::u8(uint32_t v)`](../../GT5/src/gt5_room.h#L58)
- [`room::Out::u16(uint32_t v)`](../../GT5/src/gt5_room.h#L59)
- [`room::Out::u32(uint32_t v)`](../../GT5/src/gt5_room.h#L60)
- [`room::Out::u64(uint64_t v)`](../../GT5/src/gt5_room.h#L61)
- [`room::Out::f32(float v)`](../../GT5/src/gt5_room.h#L62)
- [`room::Out::raw(const void* p, int len)`](../../GT5/src/gt5_room.h#L63)
- [`room::Out::str(const char* s, int max)`](../../GT5/src/gt5_room.h#L64)
- [`room::Out::head(Type t)`](../../GT5/src/gt5_room.h#L65)
- [`room::In::In(const void* p, int len)`](../../GT5/src/gt5_room.h#L72)
- [`room::In::u8()`](../../GT5/src/gt5_room.h#L73)
- [`room::In::u16()`](../../GT5/src/gt5_room.h#L74)
- [`room::In::u32()`](../../GT5/src/gt5_room.h#L75)
- [`room::In::u64()`](../../GT5/src/gt5_room.h#L76)
- [`room::In::f32()`](../../GT5/src/gt5_room.h#L77)
- [`room::In::str(char* out, int max)`](../../GT5/src/gt5_room.h#L79): At most max bytes into out\[max + 1\]; a longer one is not one of ours.
- [`room::In::type()`](../../GT5/src/gt5_room.h#L88)
- [`room::good_name(const char* s)`](../../GT5/src/gt5_room.h#L94): An online ID as the PS3 takes it: 3 to 16 of A-Z a-z 0-9 - \_ (LAN play's end "-12" with it).
- [`room::clean_text(char* out, const char* s, int max)`](../../GT5/src/gt5_room.h#L106): Whole characters of clean UTF-8, one line, at most max bytes (out has max + 1). '%' goes too: the game's scripts format texts.
- [`room::line_of(const std::string& text, const char* key)`](../../GT5/src/gt5_room.h#L124): The value of a line "key=..." of a small text file, "" without one.
- [`room::good_flag(const char* s)`](../../GT5/src/gt5_room.h#L141)
- [`room::put_hello(Out& o, const Hello& h)`](../../GT5/src/gt5_room.h#L149)
- [`room::get_hello(In& in, Hello& h)`](../../GT5/src/gt5_room.h#L163)
- [`room::pic_number(const uint8_t* p, int n)`](../../GT5/src/gt5_room.h#L194)
- [`room::Arriving::start(uint32_t number)`](../../GT5/src/gt5_room.h#L206)
- [`room::Arriving::take(uint32_t number, uint32_t index, const uint8_t* p, int n)`](../../GT5/src/gt5_room.h#L208): 1: that was the last piece and the picture is what its number says; -1: it isn't (all of it again)
- [`room::put_ask(Out& o, uint32_t pic, uint64_t missing)`](../../GT5/src/gt5_room.h#L222)
- [`room::put_piece(Out& o, uint32_t pic, int index, const uint8_t* all)`](../../GT5/src/gt5_room.h#L223)
- [`room::read_bmp(const std::vector<uint8_t>& f, std::vector<uint8_t>& out)`](../../GT5/src/gt5_room.h#L230): The player's picture as the launcher left it (player\\card.bmp: 24-bit, 192 x 108): its points, 5-6-5. False: not such a file.
- [`room::make_png(const uint8_t* p565)`](../../GT5/src/gt5_room.h#L251): A .png of those points, for the game to open (stored, not packed: 62 KB).
- [`room::Save::open(const std::vector<uint8_t>& f)`](../../GT5/src/gt5_room.h#L303)
- [`room::Save::find(const char* path)`](../../GT5/src/gt5_room.h#L323): Where the value of path ("user\_profile/aspec\_lv"; a list's items by number) starts, 0 when there is none.
- [`room::Save::number(const char* path, long long* v)`](../../GT5/src/gt5_room.h#L324)
- [`room::Save::blob(const char* path, size_t* len)`](../../GT5/src/gt5_room.h#L336)
- [`room::Save::be(const uint8_t* p)`](../../GT5/src/gt5_room.h#L344)
- [`room::Save::width(int t)`](../../GT5/src/gt5_room.h#L346)
- [`room::Save::index(size_t& p, size_t& v)`](../../GT5/src/gt5_room.h#L347)
- [`room::Save::skip(size_t& p, int& guard)`](../../GT5/src/gt5_room.h#L356): past one value
- [`room::Save::walk(size_t& p, const char* path, int& guard)`](../../GT5/src/gt5_room.h#L377): p: at a value; to the one path leads to
- [`room::card_from_save(const std::vector<uint8_t>& f, Card& c)`](../../GT5/src/gt5_room.h#L408): What the player has done, from the save. False: not a save this reads (the card then shows the rest).
