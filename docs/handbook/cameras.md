# Cameras and the cockpit

Free camera, field of view, wide screens, mirrors, the windows. 15 files, 293 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_chaseswing.cpp](#gt5_chaseswingcpp) | How closely the chase view turns with the car (PS3\_CHASE\_MOVE; the row "Chase camera movement"). The game's own movement unless chosen. |
| [gt5\_cockpit.cpp](#gt5_cockpitcpp) | Cockpit view: a wider (or narrower) field of view, and the driver's eye moved in the seat. |
| [gt5\_dryglass.cpp](#gt5_dryglasscpp) | The water on a car's windows, worked out ten times a second while the windows are dry. |
| [gt5\_fineglass.cpp](#gt5_fineglasscpp) | The water on a car's windows, drawn finer. |
| [gt5\_freecam.cpp](#gt5_freecamcpp) | Free camera: in a race or a replay, the view leaves the game's camera and flies where the player steers it |
| [gt5\_headtrack.cpp](#gt5_headtrackcpp) | Head tracking for the cockpit view: the player's own head turns and moves the driver's. |
| [gt5\_mirror.cpp](#gt5_mirrorcpp) | The rear-view mirrors on slow processors: PS3\_NO\_MIRROR=1 leaves out the cockpit view's mirrors and (v0.1.215) the bumper view's mirror. Research |
| [gt5\_paused\_view.h](#gt5_paused_viewh) | Field of view and Chase camera distance show at once while the F1 menu has paused the race. |
| [gt5\_splitbots.cpp](#gt5_splitbotscpp) | Opponents in Arcade Mode's 2P Split Screen (GT5\_SPLIT\_BOTS=N, 1 to 14; off as delivered). |
| [gt5\_splitbots.h](#gt5_splitbotsh) | The change to the game's own script behind "Split screen opponents" (gt5\_splitbots.cpp). |
| [gt5\_stdcockpit.cpp](#gt5_stdcockpitcpp) | Standard cars with the cockpit of their premium relative (GT5\_STD\_COCKPIT=1; the row "Standard car cockpits"). Written from the game's code and its files |
| [gt5\_stdcockpit\_mirrors.h](#gt5_stdcockpit_mirrorsh) | Made by wip\_v0102/deck1221/wish2/mirrors/gen\_std\_mirrors.py from measurements of 2.11's own files: don't edit by hand. |
| [gt5\_stdcockpit\_pairs.h](#gt5_stdcockpit_pairsh) | Made by wip\_v0102/deck1221/wish2/gen\_std\_pairs.py from measurements of 2.11's own files: don't edit by hand. |
| [gt5\_steadyview.h](#gt5_steadyviewh) | PS3\_COCKPIT\_STEADY (1 low, 2 medium, 3 high): bumps, kerbs and hits move the car around the driver's eye instead of the eye with the car (Jaquarous-Brown ... |
| [gt5\_widescreen.cpp](#gt5_widescreencpp) | Ultrawide (wider than 16:9): GT5's own view setup, given the wider shape. |

## gt5_chaseswing.cpp

[GT5/src/gt5\_chaseswing.cpp](../../GT5/src/gt5_chaseswing.cpp), 138 lines

How closely the chase view turns with the car (PS3\_CHASE\_MOVE; the row "Chase camera movement"). The game's own movement unless chosen. Written from the game's code; NOT seen in a race yet.

Settings: `PS3_CHASE_MOVE`

In the log: `[chasecam]`

- [`rd32(uint32_t a)`](../../GT5/src/gt5_chaseswing.cpp#L44)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_chaseswing.cpp#L45)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_chaseswing.cpp#L50)
- [`bits(float f)`](../../GT5/src/gt5_chaseswing.cpp#L51)
- [`guest(uint64_t a)`](../../GT5/src/gt5_chaseswing.cpp#L52)
- [`loaded()`](../../GT5/src/gt5_chaseswing.cpp#L54)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_chaseswing.cpp#L73)
- [`read_settings()`](../../GT5/src/gt5_chaseswing.cpp#L75)
- [`gt5_chaseswing_found(void)`](../../GT5/src/gt5_chaseswing.cpp#L91): For the menu: whether this copy of the game can have it.
- [`gt5_pre_chase_follow(ppu_context* ctx)`](../../GT5/src/gt5_chaseswing.cpp#L95): src/native/ppu\_natives.txt, wrap:chase\_follow. Before the game's step of the chase view's direction (r3 the camera's part: its turning speed at +0x24): the spring this step works with.
- [`gt5_hook_chase_follow(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_chaseswing.cpp#L133): And after it: the game's own number back.

## gt5_cockpit.cpp

[GT5/src/gt5\_cockpit.cpp](../../GT5/src/gt5_cockpit.cpp), 1413 lines

Cockpit view: a wider (or narrower) field of view, and the driver's eye moved in the seat.

Settings: `GT5_ORBIT_CAM`, `PS3_CHASE_DIST`, `PS3_CHASE_HEIGHT`, `PS3_COCKPIT_FOV`, `PS3_COCKPIT_HEAD`, `PS3_COCKPIT_HEIGHT`, `PS3_COCKPIT_LEVEL`, `PS3_COCKPIT_LOOK`, `PS3_COCKPIT_SEAT`, `PS3_COCKPIT_STEADY`, `PS3_HEADTRACK`, `PS3_OUTSIDE_FOV`

In the log: `[chasecam]`, `[cockpit]`, `[cockpit-probe]`, `[orbit]`, `[outfov-probe]`

- [`player_steer()`](../../GT5/src/gt5_cockpit.cpp#L152)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_cockpit.cpp#L168)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_cockpit.cpp#L175)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_cockpit.cpp#L181)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_cockpit.cpp#L189)
- [`setting_number(const char* name, float lo, float hi)`](../../GT5/src/gt5_cockpit.cpp#L196)
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_cockpit.cpp#L204): The first aligned word at or after `from` holding `value`, or 0.
- [`has_code(const uint32_t* words, int n)`](../../GT5/src/gt5_cockpit.cpp#L215)
- [`find_apply_opd(const char* kName)`](../../GT5/src/gt5_cockpit.cpp#L227): A camera class's vtable entry for apply(), by its type name ("N8GTCamera11InCarCameraE"): the function descriptor's guest address, or 0.
- [`looks_like_apply(uint32_t code)`](../../GT5/src/gt5_cockpit.cpp#L254): A camera apply() as GT5 compiles it: opens a stack frame, makes calls, returns, and is short.
- [`eye_read(uint32_t st, Eye& e)`](../../GT5/src/gt5_cockpit.cpp#L275)
- [`eye_write(uint32_t st, const Eye& e)`](../../GT5/src/gt5_cockpit.cpp#L281)
- [`dot3(const float* a, const float* b)`](../../GT5/src/gt5_cockpit.cpp#L287)
- [`cross3(const float* a, const float* b, float* out)`](../../GT5/src/gt5_cockpit.cpp#L289)
- [`norm3(float* v)`](../../GT5/src/gt5_cockpit.cpp#L296)
- [`eye_sane(const Eye& e)`](../../GT5/src/gt5_cockpit.cpp#L304)
- [`eye_square(Eye& e, const float* want_right)`](../../GT5/src/gt5_cockpit.cpp#L315): Right and up again from "back" and a wanted right: square to each other, length 1, so that right x up = back as in the game's own matrices. False (nothing changed) when they can't be.
- [`eye_roll(const Eye& e)`](../../GT5/src/gt5_cockpit.cpp#L329): GT5's world has y up. The sideways tilt (roll) and the nose up/down (pitch), in degrees.
- [`eye_pitch(const Eye& e)`](../../GT5/src/gt5_cockpit.cpp#L330)
- [`probe_add(ProbeStage& p, const Eye& e, int n)`](../../GT5/src/gt5_cockpit.cpp#L345)
- [`probe_frame(uint32_t st, const Eye& pre, const Eye& game, const Eye& used)`](../../GT5/src/gt5_cockpit.cpp#L354)
- [`incar_apply(ppu_context* ctx)`](../../GT5/src/gt5_cockpit.cpp#L385)
- [`cockpit_refresh()`](../../GT5/src/gt5_cockpit.cpp#L530): Reads the three settings and, the first time one of them is set, points the descriptor at the wrapper (one aligned word of guest memory: a camera update on another thread sees the old or the new one).
- [`cockpit_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_cockpit.cpp#L583)
- [`mount_kind(int32_t mount)`](../../GT5/src/gt5_cockpit.cpp#L605): The kind of a mount by the game's table, or -1 when it isn't there.
- [`find_mount_table()`](../../GT5/src/gt5_cockpit.cpp#L615): The game's table of camera mounts, {mount, kind} x 16, starting {0,0} {26,1} {1,3} {6,5} in every release looked at (Europe 1.00, 2.11 and 2.17, Asia 1.00 and 2.01). False when it isn't found once.
- [`parse_onboard_update(uint32_t code)`](../../GT5/src/gt5_cockpit.cpp#L637): Is this CameraOnboard's per-tick update? It copies the chosen state twice (memcpy, r5 = 0x330); next to the first: lwz r4,ACTIVE(rX); mulli r4,r4,0x330; addi r4,r4,STATES; addi r0,rY,OUT
- [`find_onboard_update_opd()`](../../GT5/src/gt5_cockpit.cpp#L671): CameraOnboard's vtable entry for the update: the function descriptor's guest address, or 0.
- [`outside_fix(uint32_t st, float extra)`](../../GT5/src/gt5_cockpit.cpp#L706): One copy of the chosen view's state: an outside view gets the extra degrees. A copy the game didn't build again since the last tick (it still holds what was written here) is left as it is.
- [`outside_probe(uint32_t self)`](../../GT5/src/gt5_cockpit.cpp#L726): GT5\_OUTFOV\_PROBE: a line each time a CameraOnboard's chosen view changes (at most 200).
- [`orbit_axis(double v)`](../../GT5/src/gt5_cockpit.cpp#L806): One half axis of the stick past the dead zone: -1 .. +1.
- [`orbit_follow(double now, double want, double dt)`](../../GT5/src/gt5_cockpit.cpp#L815): An angle dt seconds on toward the one wanted; exactly 0 once back within a tenth of a degree of it.
- [`orbit_wrap(double a)`](../../GT5/src/gt5_cockpit.cpp#L823): An angle within half a turn: views a whole turn apart are the same view.
- [`orbit_want(double ang, double s, double now)`](../../GT5/src/gt5_cockpit.cpp#L828): \[orbit3\] The turn for a stick that points to ang (0 ahead, + right, half a turn = pulled back), pushed s (0..1) of its way, from the turn now
- [`orbit_rot(const double k[3], double ang, double v[3])`](../../GT5/src/gt5_cockpit.cpp#L838): v turned by ang radians about the unit axis k (right hand).
- [`orbit_turn(const float in[16], const float car[3], double yaw, double pitch, float out[16], ...)`](../../GT5/src/gt5_cockpit.cpp#L850): The eye (16 floats: rows right, up, back, position, each x y z w) turned as one piece about car
- [`look_turn(const float in[16], double yaw, float out[16])`](../../GT5/src/gt5_cockpit.cpp#L887): \[look\] The eye turned in place, about its own up row through its position (a head turning): yaw radians, + turns the view left. The up row and the position stay. false (out untouched): not numbers, or no up row.
- [`orbit_clock()`](../../GT5/src/gt5_cockpit.cpp#L925)
- [`orbit_step()`](../../GT5/src/gt5_cockpit.cpp#L934): The angles toward the stick's, once per camera update (its two copies, and a split screen's two onboards, share a step taken within 4 ms).
- [`orbit_put(uint32_t st, const float m[16], uint32_t raw[16])`](../../GT5/src/gt5_cockpit.cpp#L978)
- [`orbit_copy(uint32_t st)`](../../GT5/src/gt5_cockpit.cpp#L990): One copy (st): turned by the angles now when it is the chase view's, turned in place by the angle across when it is another race view's (\[look\]), else left as the game made it.
- [`orbit_update(uint32_t self)`](../../GT5/src/gt5_cockpit.cpp#L1060): After the game's update of a CameraOnboard (self): both copies of the chosen view's state.
- [`orbit_refresh()`](../../GT5/src/gt5_cockpit.cpp#L1075): Reads GT5\_ORBIT\_CAM and, the first time it is on, points the update's descriptor at the wrapper (as outside\_refresh does; the wrapper then stays, and with both off only runs the game's update).
- [`turn_wrap()`](../../GT5/src/gt5_cockpit.cpp#L1102)
- [`orbit_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_cockpit.cpp#L1109)
- [`onboard_update(ppu_context* ctx)`](../../GT5/src/gt5_cockpit.cpp#L1111)
- [`outside_refresh()`](../../GT5/src/gt5_cockpit.cpp#L1131): Reads PS3\_OUTSIDE\_FOV and, the first time it is set, points the descriptor at the wrapper (which then stays; at zero it only runs the game's update).
- [`outside_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_cockpit.cpp#L1154)
- [`chase_share(const char* key)`](../../GT5/src/gt5_cockpit.cpp#L1178): A share of the car's own, from a percent setting: unset, 0 or not a number = 1 (the game's); else 25..300 %.
- [`chase_read()`](../../GT5/src/gt5_cockpit.cpp#L1187): Reads both settings again when the registry has changed (one load of a global when it hasn't). Called from the hook, on the thread that runs the race camera.
- [`chase_start()`](../../GT5/src/gt5_cockpit.cpp#L1201): At load: which of the hooked functions this executable has (for the menu and the log).
- [`chase_fix(uint32_t st, int32_t mount)`](../../GT5/src/gt5_cockpit.cpp#L1230): After the game copied a car's numbers for a view into a camera state (st): the chase view's height and distance scaled.
- [`outside_find()`](../../GT5/src/gt5_cockpit.cpp#L1253)
- [`gt5_cockpit_apply()`](../../GT5/src/gt5_cockpit.cpp#L1272)
- [`gt5_outside_fov_found(void)`](../../GT5/src/gt5_cockpit.cpp#L1317): For the in-game menu: whether the outside views' field of view can be changed in this executable.
- [`gt5_orbit_found(void)`](../../GT5/src/gt5_cockpit.cpp#L1320): \[orbit\] For the in-game menu: whether the chase view can be turned with the right stick in this executable.
- [`gt5_cockpit_nomirror_wrap(void)`](../../GT5/src/gt5_cockpit.cpp#L1326): \[bumper\] For gt5\_mirror.cpp, the first time PS3\_NO\_MIRROR is on: points the race camera's update at the wrapper (which then stays, as for PS3\_OUTSIDE\_FOV), and from then on the wrapper calls race\_mirror\_onboard\_enter ...
- [`gt5_cockpit_steady_found(void)`](../../GT5/src/gt5_cockpit.cpp#L1340): For the in-game menu: whether the cockpit view's head movement and level horizon can be set.
- [`step_note(uint32_t self, uint32_t st, int32_t mount)`](../../GT5/src/gt5_cockpit.cpp#L1355): before chase\_fix: the car's own numbers are still there
- [`gt5_paused_view_due(void)`](../../GT5/src/gt5_cockpit.cpp#L1372): Whether the player changed a setting since the race was paused: asked for each view the scene wants, so no more than two loads while driving.
- [`gt5_paused_view_apply(int is_view, float m[16])`](../../GT5/src/gt5_cockpit.cpp#L1377): Then for a view (is\_view) or a projection the scene got: 1 = changed.
- [`gt5_hook_chase_mount(ppu_context*, uint64_t r3, uint64_t r4, uint64_t r5, uint64_t)`](../../GT5/src/gt5_cockpit.cpp#L1400): \[chasecam\] The build-time hook (src/native/ppu\_natives.txt, hook:chase\_mount)
- [`gt5_view_turn_found(void)`](../../GT5/src/gt5_cockpit.cpp#L1407): \[chat\]
- [`gt5_view_turn_wanted(void)`](../../GT5/src/gt5_cockpit.cpp#L1408)
- [`gt5_chasecam_found(void)`](../../GT5/src/gt5_cockpit.cpp#L1412): For the in-game menu: whether the chase view's distance and height can be set (the build's hook is on the function it was made for, or the hook has already run).

## gt5_dryglass.cpp

[GT5/src/gt5\_dryglass.cpp](../../GT5/src/gt5_dryglass.cpp), 91 lines

The water on a car's windows, worked out ten times a second while the windows are dry.

For the car whose windows show rain, the game starts four jobs a picture (its name for them: windowUpdate), one a window: each reads that window's grid of water, 512 KB for the windscreen, moves the drops, and writes the grid back. It does so in a dry race too: zeros read and written, 2 to 4 ms of a worker thread's time a picture on a fast PC, and nothing comes of it.

Each job also says how much water its window has, and the game draws none when that is next to nothing. While it is so for all four, the jobs now run once in a tenth of a second instead of once a picture, with the time that has passed. So the first drops of a shower show up to a tenth of a second later; with them every picture has its jobs again.

GT5\_DRY\_GLASS=0 the jobs run for every picture, as before

In the log: `[dry-glass]`

- [`on()`](../../GT5/src/gt5_dryglass.cpp#L33)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_dryglass.cpp#L44)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_dryglass.cpp#L45)
- [`in_ram(uint32_t a, uint32_t n)`](../../GT5/src/gt5_dryglass.cpp#L46)
- [`leave_out(ppu_context* ctx)`](../../GT5/src/gt5_dryglass.cpp#L54): True: this picture does without the jobs. Else ctx's f1, the time they are given, may be longer than one picture's.
- [`gt5_pre_window_water(ppu_context* ctx)`](../../GT5/src/gt5_dryglass.cpp#L79): "Move the water on the windows": r3 -\> the windows' object, f1 the time since the last picture (src/native/ppu\_natives.txt, wrap:window\_water). The game's thread that draws calls it once a picture.
- [`gt5_hook_window_water(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_dryglass.cpp#L90)

## gt5_fineglass.cpp

[GT5/src/gt5\_fineglass.cpp](../../GT5/src/gt5_fineglass.cpp), 368 lines

The water on a car's windows, drawn finer.

GT5 keeps the water on a window as a grid of heights, 256x48 to 512x128 cells for a windscreen, moves it once a picture and colours it cell by cell: one texel a cell (the job "windowRender", native\_w01603480.c). On a screen of today a cell is 4 to 6 pixels wide, so a drop of two cells is two squares.

Settings: `GT5_FINE_GLASS`

In the log: `[fine-glass]`

- [`gt5_fineglass_found(void)`](../../GT5/src/gt5_fineglass.cpp#L25): The job's own function is in this build (GT5/CMakeLists.txt, where native\_w01603480.c is added): else nothing calls what is here.
- [`be32(const uint8_t* p)`](../../GT5/src/gt5_fineglass.cpp#L59)
- [`bef(const uint8_t* p)`](../../GT5/src/gt5_fineglass.cpp#L60)
- [`Work::~Work()`](../../GT5/src/gt5_fineglass.cpp#L68)
- [`Work::take(uint32_t w, uint32_t hh)`](../../GT5/src/gt5_fineglass.cpp#L69)
- [`turn(const float q[4], float m[3][3])`](../../GT5/src/gt5_fineglass.cpp#L92): The matrix of a unit quaternion as the game makes it (native\_w01603480.c, 0x5FC0).
- [`basis(const Job& j, uint32_t y, const float* cw, const uint32_t* off, float* out, ...)`](../../GT5/src/gt5_fineglass.cpp#L103): One row's window shape: for each column the three directions and the place, each the mix of four matrices. out\[12\]\[stride\].
- [`spline(float t, float v[4], float d[4])`](../../GT5/src/gt5_fineglass.cpp#L136): cubic B-spline: the value's and the slope's weights
- [`inv_len(__m256 s)`](../../GT5/src/gt5_fineglass.cpp#L143): 1 / sqrt to 12 bits: a sixtieth of a texel of the table below
- [`eight(const Job& j, __m256 h4, __m256 nx, __m256 ny, const __m256* B, const __m256* V)`](../../GT5/src/gt5_fineglass.cpp#L146): The colours of eight points: thickness (h4: four heights' sum), slopes, the window's directions there (B) and the way to the eye (V).
- [`draw(const Job& j, Work& W, uint32_t k, uint8_t* out)`](../../GT5/src/gt5_fineglass.cpp#L194): The picture k times as fine in both directions. False: something isn't as expected, there is none.
- [`heights(const uint8_t* s, uint32_t w, uint32_t h, Work& W)`](../../GT5/src/gt5_fineglass.cpp#L266): The heights, with their rim; which blocks have water in reach. False: dry.
- [`gt5_fineglass_on(void)`](../../GT5/src/gt5_fineglass.cpp#L306): Asked by native\_w01603480.c at every call; the job threads may all ask at once, and the worst is that two of them read the setting.
- [`gt5_fineglass_rows(const uint8_t* ls, const uint32_t* r)`](../../GT5/src/gt5_fineglass.cpp#L317): The job is about to colour some rows (native\_w01603480.c, 0x6378): r = the words the function gets in r3 to r12.

## gt5_freecam.cpp

[GT5/src/gt5\_freecam.cpp](../../GT5/src/gt5_freecam.cpp), 960 lines

Free camera: in a race or a replay, the view leaves the game's camera and flies where the player steers it (asked for on 24 Nov 2026: GT5's Photo Mode isn't offered in Arcade).

Off until the player switches it on (GT5\_FREECAM\_KEY, F6 unless set; or the F1 menu's All \> Camera), and until then nothing here touches the game. Switched on, it starts exactly where the game's camera is, and the game gets no input while it is on (gt5\_menu.cpp holds the controller at rest, as for the menu), so the car doesn't drive off. It works while GT5 is paused too, so a race or a replay can be paused and looked around. The input (keys, mouse, controller) comes from the in-game menu's window code (gt5\_menu.cpp), which calls the functions at the bottom of this file; a build without the menu has no way to switch it on.

In the log: `[freecam]`, `[freecam-probe]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_freecam.cpp#L124)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_freecam.cpp#L130)
- [`rd_mat(uint32_t ea, float m[16])`](../../GT5/src/gt5_freecam.cpp#L135)
- [`wr_mat(uint32_t ea, const float m[16])`](../../GT5/src/gt5_freecam.cpp#L142)
- [`guest_ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_freecam.cpp#L150)
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_freecam.cpp#L152)
- [`find_vtable()`](../../GT5/src/gt5_freecam.cpp#L164): The adapter's vtable ({0, type information, virtual functions...}), or 0.
- [`virtual_calls(uint32_t code, uint32_t* out, int cap)`](../../GT5/src/gt5_freecam.cpp#L188): The vtable offsets of the virtual calls a function makes, in order ("lwz rD, off(rB)" and, within three instructions, "lwz r0, 0(rD)": the descriptor's code word), whatever the registers. n = how many found.
- [`calls_are(uint32_t code, const uint32_t* want, int n)`](../../GT5/src/gt5_freecam.cpp#L206)
- [`now_s()`](../../GT5/src/gt5_freecam.cpp#L217)
- [`Lock::Lock()`](../../GT5/src/gt5_freecam.cpp#L226)
- [`Lock::~Lock()`](../../GT5/src/gt5_freecam.cpp#L227)
- [`adapter_of(uint32_t self)`](../../GT5/src/gt5_freecam.cpp#L246): under the lock
- [`axes(double yaw, double pitch, double roll, double r[3], double u[3], double b[3])`](../../GT5/src/gt5_freecam.cpp#L307): The eye's rows from yaw, pitch and roll: forward f, right r, up u, back = -f. Yaw 0 looks along -z, yaw turns left about +y, pitch looks up, roll turns the picture about the forward axis.
- [`pose_from_view(const float v[16])`](../../GT5/src/gt5_freecam.cpp#L322): The game's view taken apart: where the eye is and how it is turned. false: not an eye's view.
- [`view_from_pose(float v[16])`](../../GT5/src/gt5_freecam.cpp#L345)
- [`eye_of(const float v[16], double p[3])`](../../GT5/src/gt5_freecam.cpp#L366): The eye's position in the world from a view (row-vector convention: translation in the last row).
- [`same_camera(const float a[16], const float b[16])`](../../GT5/src/gt5_freecam.cpp#L374): Two views of one camera: eyes within 3 m (a frame apart at any speed GT5 has) and looking the same way.
- [`fov_of(const float p[16])`](../../GT5/src/gt5_freecam.cpp#L384)
- [`stick(int v, double dead)`](../../GT5/src/gt5_freecam.cpp#L390): 0..255 -\> -1..1 past the dead zone
- [`clamp1(double v)`](../../GT5/src/gt5_freecam.cpp#L400)
- [`trigger(int v)`](../../GT5/src/gt5_freecam.cpp#L402): 0..255 -\> 0..1 past a small dead zone (a resting trigger reads a little)
- [`lens_take(double now)`](../../GT5/src/gt5_freecam.cpp#L410): \[photo\] The lens point for this frame: taken up by the first view or projection asked for after kStepS, kept for the rest of the frame (under the lock).
- [`ride(const float game[16], double now, bool go)`](../../GT5/src/gt5_freecam.cpp#L423): \[ride\] The game's camera moved and turned from its last step to this one: the free camera with it (under the lock).
- [`glide(double is, double to, double dt, double low)`](../../GT5/src/gt5_freecam.cpp#L450): most of the way in a tenth of a second
- [`step(double now, const float game[16])`](../../GT5/src/gt5_freecam.cpp#L458): One step of flying, up to now (under the lock). \[photo\] A step that changes where the camera is, where it looks or its zoom is counted (gt5\_freecam\_moves). \[campath\] A camera path that plays drives it instead.
- [`fly(double now, double dt)`](../../GT5/src/gt5_freecam.cpp#L486): The keys, the mouse and the controller (under the lock).
- [`wrap()`](../../GT5/src/gt5_freecam.cpp#L554)
- [`status_class(uint32_t self)`](../../GT5/src/gt5_freecam.cpp#L562): the status behind an adapter, by its type name (the probe)
- [`second_tick(double now)`](../../GT5/src/gt5_freecam.cpp#L580): Once a second (under the lock): the counts roll over, the probe's lines, and the free camera lets go when the race view it draws for has gone (the race or replay ended).
- [`arming_check(double now)`](../../GT5/src/gt5_freecam.cpp#L604): The free camera was asked for: it takes the race view's adapter that the game asked most since then, and starts from that adapter's last view and field of view (under the lock).
- [`wrapper(ppu_context* ctx)`](../../GT5/src/gt5_freecam.cpp#L630)
- [`freecam_loaded()`](../../GT5/src/gt5_freecam.cpp#L753)
- [`gt5_freecam_on(void)`](../../GT5/src/gt5_freecam.cpp#L797): 1 on (or about to be: it starts at the next picture), 0 off. Also where it lets go when no race view has been asked for in a while (asked for away from a race, or the race ended with nothing else drawn since).
- [`gt5_race_view_age_ms(void)`](../../GT5/src/gt5_freecam.cpp#L816): \[raceview\] Milliseconds since GT5 last asked for a race view (a race, a replay, the 0-400 m mode, their pause and the screen before a race start: everything drawn with the race camera)
- [`gt5_freecam_set(int on)`](../../GT5/src/gt5_freecam.cpp#L826): Switch on or off. Returns 1 on, 0 off, -1 there is no free camera in this executable.
- [`gt5_freecam_toggle(void)`](../../GT5/src/gt5_freecam.cpp#L848)
- [`gt5_freecam_state(void)`](../../GT5/src/gt5_freecam.cpp#L851): 0 off, 1 starting (it takes the game's camera at the next picture of a race view), 2 on.
- [`gt5_freecam_found(void)`](../../GT5/src/gt5_freecam.cpp#L854): There is a free camera in this executable (the menu shows its rows only then).
- [`gt5_freecam_lens(double ox_m, double oy_m, double focus_m, double jx, double jy)`](../../GT5/src/gt5_freecam.cpp#L859): \[photo\] Photo Mode's lens point (src/menu/gt5\_photo.cpp): the eye moved by ox, oy metres along the camera's right and up, the plane focus\_m metres ahead kept in place, and the picture moved by jx, jy (the screen's -1..1 ...
- [`gt5_freecam_lens_taken(void)`](../../GT5/src/gt5_freecam.cpp#L867): \[photo\] 1: the game has begun a picture with the last one given.
- [`gt5_freecam_moves(void)`](../../GT5/src/gt5_freecam.cpp#L874): \[photo\] How many steps so far moved, turned or zoomed the camera (or started it): a photo starts again when this changes. Any thread.
- [`gt5_freecam_pose(double pose[7])`](../../GT5/src/gt5_freecam.cpp#L877): \[photo\] \[campath\] Where the camera is: x, y, z (the world's metres), yaw, pitch, roll (radians), field of view (degrees). 1 while it is on, 0 (and nothing written) otherwise. Any thread except a camera path's driver.
- [`gt5_freecam_car_away(void)`](../../GT5/src/gt5_freecam.cpp#L890): \[campath\] fn is asked once a frame while the camera is on, under the free camera's lock (it must not call these functions): returning 1 with a pose, it places the camera there and the keys wait; 0, the keys fly it.
- [`gt5_freecam_driver(int (*fn)(double now_s, double pose[7]))`](../../GT5/src/gt5_freecam.cpp#L903)
- [`gt5_freecam_keys(unsigned keys)`](../../GT5/src/gt5_freecam.cpp#L910): Held keys: 1 forward, 2 back, 4 left, 8 right, 16 up, 32 down, 64 faster, 128 slower, \[photo\] 256 tilt left, 512 tilt right.
- [`gt5_freecam_mouse(int dx, int dy)`](../../GT5/src/gt5_freecam.cpp#L912): Mouse movement in pixels (right, down), mouse wheel notches (away from the player = zoom in).
- [`gt5_freecam_wheel(int notches)`](../../GT5/src/gt5_freecam.cpp#L913)
- [`gt5_freecam_follow(int on)`](../../GT5/src/gt5_freecam.cpp#L916): \[ride\] Going along with the game's camera: 1 on, 0 off, -1 the other way round. Returns how it is now; off with every new start of the free camera.
- [`gt5_freecam_reset(void)`](../../GT5/src/gt5_freecam.cpp#L924): The field of view back to the game's, the horizon level.
- [`gt5_freecam_pad(int connected, unsigned buttons, int lx, int ly, int rx, int ry, int l2, int r2)`](../../GT5/src/gt5_freecam.cpp#L926): The controller, as the menu's feed has it (CELL\_PAD\_CTRL\_\* buttons, sticks 0..255 with 128 at rest).
- [`gt5_pad_steer(void)`](../../GT5/src/gt5_freecam.cpp#L935): \[clook\] The controller's left stick across, -1 (left) .. +1 (right), for the cockpit view's look into turns (gt5\_cockpit.cpp); 0 with no controller or while the menu has it.
- [`gt5_pad_right_stick(float* x, float* y)`](../../GT5/src/gt5_freecam.cpp#L946): \[orbit\] The controller's right stick for the orbit camera (gt5\_cockpit.cpp): x -1 (left) .. +1 (right), y -1 (up) .. +1 (down), as a PS3 pad reports it.

## gt5_headtrack.cpp

[GT5/src/gt5\_headtrack.cpp](../../GT5/src/gt5_headtrack.cpp), 245 lines

Head tracking for the cockpit view: the player's own head turns and moves the driver's.

PS3\_HEADTRACK 1 = listen on this PC only (127.0.0.1): OpenTrack, AITrack, FaceTrackNoIR or TrackIR through OpenTrack, running on the same PC 2 = listen on the network too: a phone app that sends to this PC directly unset / 0 = off: nothing here runs and no port is opened PS3\_HEADTRACK\_PORT the UDP port; unset = 4242, OpenTrack's own default

What is listened for is OpenTrack's "UDP over network" output: one datagram per sample, 48 bytes, six little-endian doubles: x, y, z in centimetres, then yaw, pitch, roll in degrees. Here x is to the right, y up, z back (away from the windscreen), yaw to the right, pitch up, roll to the right, as flight simulators take them; a direction that comes out backwards is turned round in the tracker (OpenTrack: Options \> Output, the Invert boxes).

Settings: `PS3_HEADTRACK`, `PS3_HEADTRACK_PORT`

In the log: `[headtrack]`

- [`ms_now()`](../../GT5/src/gt5_headtrack.cpp#L69)
- [`clampd(double v, double lo, double hi)`](../../GT5/src/gt5_headtrack.cpp#L75)
- [`parse(const unsigned char* p, int n, double* out)`](../../GT5/src/gt5_headtrack.cpp#L78): Six little-endian doubles, whatever this machine's byte order.
- [`open_socket(int mode, int port)`](../../GT5/src/gt5_headtrack.cpp#L92)
- [`listener()`](../../GT5/src/gt5_headtrack.cpp#L116)
- [`refresh()`](../../GT5/src/gt5_headtrack.cpp#L170)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_headtrack.cpp#L181)
- [`gt5_headtrack_start(void)`](../../GT5/src/gt5_headtrack.cpp#L186): Called once by gt5\_cockpit.cpp when the game is loaded (one start-up hook for both files).
- [`gt5_headtrack_on(void)`](../../GT5/src/gt5_headtrack.cpp#L194): For gt5\_cockpit.cpp: whether head tracking is switched on (the cockpit camera is then wrapped).
- [`gt5_headtrack_pose(float* out)`](../../GT5/src/gt5_headtrack.cpp#L203): For gt5\_cockpit.cpp, once per update of the cockpit view: the head's pose, already eased. out\[0..2\] = right, up, back in metres; out\[3..5\] = turn to the left, up, tilt to the right, in radians.

## gt5_mirror.cpp

[GT5/src/gt5\_mirror.cpp](../../GT5/src/gt5_mirror.cpp), 340 lines

The rear-view mirrors on slow processors: PS3\_NO\_MIRROR=1 leaves out the cockpit view's mirrors and (v0.1.215) the bumper view's mirror. Research: wip\_v0102\\wants1207\\mirror211\\. Written from the game's code alone: not seen working in a race yet.

Settings: `PS3_NO_MIRROR`

In the log: `[mirror]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_mirror.cpp#L103)
- [`obj_ptr(uint32_t ea)`](../../GT5/src/gt5_mirror.cpp#L105): A guest object pointer worth reading through (the game's heap is at 0x60000000.. in this port).
- [`find_nodisp(uint32_t* test_at)`](../../GT5/src/gt5_mirror.cpp#L124): The race camera's view-flag switch: lbz r0,D(r3); cmpwi cr7,r0,0; bne cr7,..; ori rA,rS,0x14, with an ori rB,rS,4 (the same flags without 0x10) 4..11 words before. Exactly one in the executable, or 0.
- [`find_car_mirrors(uint32_t* view_off)`](../../GT5/src/gt5_mirror.cpp#L153): The shape in the head comment; exactly one function, or 0.
- [`mirror_refresh()`](../../GT5/src/gt5_mirror.cpp#L181)
- [`mirror_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_mirror.cpp#L226)
- [`car_mirrors_loaded()`](../../GT5/src/gt5_mirror.cpp#L228)
- [`gt5_pre_car_mirrors(ppu_context* ctx)`](../../GT5/src/gt5_mirror.cpp#L248): The build-time wrap of the car's mirror drawing (src/native/ppu\_natives.txt, wrap:car\_mirrors), asked before every call: non-zero = the drawing is left out. r3 = the car (its CarGraphics), r4 = the drawing context.
- [`gt5_hook_car_mirrors(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_mirror.cpp#L265)
- [`gt5_pre_car_mirror_simple(ppu_context* ctx)`](../../GT5/src/gt5_mirror.cpp#L279): The second mirror drawing (src/native/ppu\_natives.txt, wrap:car\_mirror\_simple: 00304FB8 Europe 1.00, 002C6328 Europe 2.11), the one the car's pre-render takes when the car's byte +8 or its mirror object is unset.
- [`gt5_hook_car_mirror_simple(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_mirror.cpp#L296)
- [`gt5_pre_mirror_pass(ppu_context*)`](../../GT5/src/gt5_mirror.cpp#L300): Kept so that an older src/native/ppu\_natives.txt (wrap:mirror\_pass, v0.1.190-191) still links. It does nothing: the planar pass is the game's.
- [`gt5_hook_mirror_pass(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_mirror.cpp#L301)
- [`race_mirror_onboard_enter(uint32_t cam)`](../../GT5/src/gt5_mirror.cpp#L306): \[bumper\] gt5\_cockpit.cpp's wrapper of the race camera's update calls this first, with the camera (r3). The camera is alive here (it is its own update), so this is the only place its byte is written.
- [`race_mirror_onboard_leave(uint32_t, int)`](../../GT5/src/gt5_mirror.cpp#L335): Nothing to do after the update: the byte is held while the switch is on.
- [`gt5_mirror_found(void)`](../../GT5/src/gt5_mirror.cpp#L339): For the in-game menu: whether PS3\_NO\_MIRROR can act in this executable (the cockpit view's mirrors, the bumper view's mirror, or both).

## gt5_paused_view.h

[GT5/src/gt5\_paused\_view.h](../../GT5/src/gt5_paused_view.h), 54 lines, tried by [test\_paused\_view.cpp](../../GT5/linux/test_paused_view.cpp)

Field of view and Chase camera distance show at once while the F1 menu has paused the race.

GT5 works the race camera out once a step of the race, so a paused race keeps the camera it had. But the paused picture is drawn anew each time, and asks for the camera's view and projection again (gt5\_freecam.cpp: the wrappers of the race camera's four functions). There, and only until the race goes on, what the player just changed is put on top: the field of view into the projection, the camera's way back and up into the view. The next step of the race has it in the game's own numbers.

A view is the inverse of the eye's matrix (row vectors, the world's metres, y up), a projection has the field of view in its first two diagonal entries. No game memory here: gt5\_cockpit.cpp fills it in, linux/test\_paused\_view.cpp tests it.

- [`gt5_paused_view::projection(float m[16], float extra_now)`](../../GT5/src/gt5_paused_view.h#L23): A projection the scene got, with the player's extra degrees as they are now. false: another camera's, or nothing to change.
- [`gt5_paused_view::view(float m[16], float back_now, float up_now)`](../../GT5/src/gt5_paused_view.h#L34): A view the scene got, with the shares as they are now.

## gt5_splitbots.cpp

[GT5/src/gt5\_splitbots.cpp](../../GT5/src/gt5_splitbots.cpp), 86 lines, tried by [test\_splitbots.cpp](../../GT5/linux/test_splitbots.cpp)

Opponents in Arcade Mode's 2P Split Screen (GT5\_SPLIT\_BOTS=N, 1 to 14; off as delivered).

The game's script makes that race with two entries and nothing to fill it up. With the setting on at the start of the game, a changed copy of the player's own script is used (what is changed and why: gt5\_splitbots.h): gt5\_modfiles.cpp loads the script once with the game's own load function, writes the copy to gt5own in the game's data folder, and answers the game with that place when it opens the script. With the setting off the folder is removed and the game opens its own.

The number can change while the game runs: the script asks for it at every split race (gt5\_onemake.cpp, which already sees the two fields it goes through). Turning it on for the first time needs a restart, because the script is read once.

Settings: `GT5_SPLIT_BOTS`

In the log: `[split-bots]`

- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_splitbots.cpp#L32)
- [`loaded()`](../../GT5/src/gt5_splitbots.cpp#L38)
- [`gt5_splitbots_found(void)`](../../GT5/src/gt5_splitbots.cpp#L52): The F1 menu's row: the version of the game has the hooks.
- [`gt5_splitbots_wanted(void)`](../../GT5/src/gt5_splitbots.cpp#L58)
- [`gt5_splitbots_script(const unsigned char* d, uint64_t size, std::vector<uint8_t>* out)`](../../GT5/src/gt5_splitbots.cpp#L61): The changed script; false: the player's own stays.
- [`gt5_splitbots_ready()`](../../GT5/src/gt5_splitbots.cpp#L71): The copy is in its place (gt5\_modfiles.cpp).
- [`gt5_splitbots_answer(uint32_t entry_num, uint32_t* out)`](../../GT5/src/gt5_splitbots.cpp#L80): gt5\_onemake.cpp, after the script wrote generate\_type: entry\_num, when it is the split race's question, with the answer in its place.

## gt5_splitbots.h

[GT5/src/gt5\_splitbots.h](../../GT5/src/gt5_splitbots.h), 401 lines, tried by [test\_splitbots.cpp](../../GT5/linux/test_splitbots.cpp)

The change to the game's own script behind "Split screen opponents" (gt5\_splitbots.cpp).

2P Split Screen makes its race in one function of scripts/gt5/util/GameParameterUtilImpl.adc: two entries, one per player, and nobody else. The rest of the game is ready for more: every entry without a player gets a driver of the game's, as in the events whose opponents are fixed. Two things are changed here, in a copy of the player's own script:

createSplitBattle after the two players: ask gt5\_onemake.cpp how many opponents (see kMark), let the game choose cars that suit player 1's, as Arcade Mode does, and add an entry for each. The players start behind them. setupRaceOperator the number of pictures was the number of entries. In a split race it is two.

- [`splitbots::answer(uint32_t entry_num, int now, uint32_t* out)`](../../GT5/src/gt5_splitbots.h#L36): What the script finds in entry\_num after it wrote generate\_type (above): `now` opponents where it had put its own number in.
- [`splitbots::Script::read(const uint8_t* d, size_t size)`](../../GT5/src/gt5_splitbots.h#L59)
- [`splitbots::Script::only(const char* name)`](../../GT5/src/gt5_splitbots.h#L78): nullptr: none, or more than one
- [`splitbots::Script::name(const std::string& s)`](../../GT5/src/gt5_splitbots.h#L86): a name's number; a new one goes to the end of the list
- [`splitbots::Script::put_var(std::vector<uint8_t>& o, uint32_t v)`](../../GT5/src/gt5_splitbots.h#L96)
- [`splitbots::Script::put32(std::vector<uint8_t>& o, uint32_t v)`](../../GT5/src/gt5_splitbots.h#L103)
- [`splitbots::Script::change(size_t at, size_t end, std::vector<uint8_t> with)`](../../GT5/src/gt5_splitbots.h#L106): Bytes \[at, end) of the script become these. In any order; they may not lap over each other.
- [`splitbots::Script::bytes()`](../../GT5/src/gt5_splitbots.h#L108)
- [`splitbots::Script::u32_at(size_t p)`](../../GT5/src/gt5_splitbots.h#L123)
- [`splitbots::Script::u8()`](../../GT5/src/gt5_splitbots.h#L129)
- [`splitbots::Script::u32()`](../../GT5/src/gt5_splitbots.h#L131)
- [`splitbots::Script::var()`](../../GT5/src/gt5_splitbots.h#L132)
- [`splitbots::Script::sym()`](../../GT5/src/gt5_splitbots.h#L141)
- [`splitbots::Script::syms()`](../../GT5/src/gt5_splitbots.h#L142)
- [`splitbots::Script::frame(const std::string& label, int depth)`](../../GT5/src/gt5_splitbots.h#L151)
- [`splitbots::Steps::Steps(Script& s, const Func& f)`](../../GT5/src/gt5_splitbots.h#L203)
- [`splitbots::Steps::local(uint32_t slot, const char* n)`](../../GT5/src/gt5_splitbots.h#L214)
- [`splitbots::Steps::to(uint32_t slot, const char* n)`](../../GT5/src/gt5_splitbots.h#L215): what is on the stack goes there
- [`splitbots::Steps::other(std::vector<std::string> path)`](../../GT5/src/gt5_splitbots.h#L216): something named outside the function
- [`splitbots::Steps::attr(const char* n)`](../../GT5/src/gt5_splitbots.h#L225)
- [`splitbots::Steps::attr_to(const char* n)`](../../GT5/src/gt5_splitbots.h#L226)
- [`splitbots::Steps::number(uint32_t v)`](../../GT5/src/gt5_splitbots.h#L227)
- [`splitbots::Steps::call(uint32_t n)`](../../GT5/src/gt5_splitbots.h#L228)
- [`splitbots::Steps::does(const char* what)`](../../GT5/src/gt5_splitbots.h#L229)
- [`splitbots::Steps::plain(uint8_t o)`](../../GT5/src/gt5_splitbots.h#L230)
- [`splitbots::Steps::empty_list()`](../../GT5/src/gt5_splitbots.h#L231)
- [`splitbots::Steps::one_more(uint32_t slot, const char* n)`](../../GT5/src/gt5_splitbots.h#L232)
- [`splitbots::Steps::leave(uint32_t locals)`](../../GT5/src/gt5_splitbots.h#L233)
- [`splitbots::Steps::jump(uint8_t how)`](../../GT5/src/gt5_splitbots.h#L234)
- [`splitbots::Steps::lands(size_t j, uint32_t first)`](../../GT5/src/gt5_splitbots.h#L235): the jump goes to the step after this one
- [`splitbots::Steps::goes(size_t j, uint32_t step)`](../../GT5/src/gt5_splitbots.h#L236)
- [`splitbots::Steps::count()`](../../GT5/src/gt5_splitbots.h#L238)
- [`splitbots::Steps::outside()`](../../GT5/src/gt5_splitbots.h#L239)
- [`splitbots::Steps::bytes()`](../../GT5/src/gt5_splitbots.h#L240)
- [`splitbots::Steps::op(uint8_t o)`](../../GT5/src/gt5_splitbots.h#L242)
- [`splitbots::Steps::u(uint32_t v)`](../../GT5/src/gt5_splitbots.h#L244)
- [`splitbots::Steps::list(const std::vector<std::string>& v)`](../../GT5/src/gt5_splitbots.h#L245)
- [`splitbots::is(const Step& s, uint8_t op, const char* last = nullptr)`](../../GT5/src/gt5_splitbots.h#L254)
- [`splitbots::add_opponents(Script& s, int bots)`](../../GT5/src/gt5_splitbots.h#L257): The race: two players, then the opponents. nullptr when done, else why not.
- [`splitbots::two_pictures(Script& s)`](../../GT5/src/gt5_splitbots.h#L352): Two pictures in a split race, however many cars there are.
- [`splitbots::change(const uint8_t* d, size_t size, int bots, std::vector<uint8_t>* out)`](../../GT5/src/gt5_splitbots.h#L390): The whole change. nullptr when done, else why the script stays as it is.

## gt5_stdcockpit.cpp

[GT5/src/gt5\_stdcockpit.cpp](../../GT5/src/gt5_stdcockpit.cpp), 793 lines

Standard cars with the cockpit of their premium relative (GT5\_STD\_COCKPIT=1; the row "Standard car cockpits"). Written from the game's code and its files; what was looked at in the game: see "Seen in 2.11" below.

Settings: `GT5_STD_COCKPIT`

In the log: `[std-cockpit]`

- [`rd16(uint32_t a)`](../../GT5/src/gt5_stdcockpit.cpp#L102)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_stdcockpit.cpp#L103)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_stdcockpit.cpp#L104)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_stdcockpit.cpp#L105)
- [`wrf(uint32_t a, float f)`](../../GT5/src/gt5_stdcockpit.cpp#L110)
- [`guest(uint64_t a, uint32_t n)`](../../GT5/src/gt5_stdcockpit.cpp#L111)
- [`first(const char* key, int most = 48)`](../../GT5/src/gt5_stdcockpit.cpp#L114): True the first time in this session for this text (at most 48 of them; `most`: fewer, for what a dealer's list of cars brings many of).
- [`cabin_asked(const char* code)`](../../GT5/src/gt5_stdcockpit.cpp#L130)
- [`cabin_was_asked(const char* code)`](../../GT5/src/gt5_stdcockpit.cpp#L137)
- [`cabin_swapped(const char* code)`](../../GT5/src/gt5_stdcockpit.cpp#L147): Whether one of the last four cabins swapped was for this car.
- [`pair_of(const char* code, size_t n)`](../../GT5/src/gt5_stdcockpit.cpp#L155): The pair of a model code (n characters), or null. The list is sorted by code.
- [`turn_mul(const float* a, const float* b, float* out)`](../../GT5/src/gt5_stdcockpit.cpp#L178): a, then b in a's own axes (the game's 0x00B30CE0).
- [`turn_axis(float* q, int axis, float angle)`](../../GT5/src/gt5_stdcockpit.cpp#L184)
- [`joint_in(const Joint& parent, const Joint& j)`](../../GT5/src/gt5_stdcockpit.cpp#L190)
- [`cabin_joints(uint32_t model, uint32_t n, float steer, Joint* out, int* wheel)`](../../GT5/src/gt5_stdcockpit.cpp#L205): The model's joints in the car, all in their rest place, the steering wheel's turned by `steer` (radians, within the joint's own limits). Joint record
- [`captured_steer(uint32_t car, float* angle)`](../../GT5/src/gt5_stdcockpit.cpp#L246): The steering wheel's angle in the captured car this picture is drawn from: what its own function for it
- [`LoweredList::drop(uint32_t sp)`](../../GT5/src/gt5_stdcockpit.cpp#L272)
- [`LoweredList::full()`](../../GT5/src/gt5_stdcockpit.cpp#L273)
- [`LoweredList::add(uint32_t frame, uint32_t sp)`](../../GT5/src/gt5_stdcockpit.cpp#L274)
- [`LoweredList::end(uint32_t r1)`](../../GT5/src/gt5_stdcockpit.cpp#L276): The caller's stack pointer when the call that ends ran on a frame of ours, else 0.
- [`check_sum(uint32_t at, uint32_t n, uint32_t sum)`](../../GT5/src/gt5_stdcockpit.cpp#L292): CRC-32, to be continued
- [`list_read(uint32_t at, uint32_t bytes, uint32_t tris, uint16_t (*out)[3])`](../../GT5/src/gt5_stdcockpit.cpp#L305)
- [`list_bytes(uint32_t bits, uint32_t tris)`](../../GT5/src/gt5_stdcockpit.cpp#L330)
- [`list_write(uint32_t at, uint32_t bits, const uint16_t (*t)[3], uint32_t tris)`](../../GT5/src/gt5_stdcockpit.cpp#L332): Every triangle with three points of its own. The memory is 0 before.
- [`Room::take(uint32_t n)`](../../GT5/src/gt5_stdcockpit.cpp#L346)
- [`housing_part(uint32_t part, const StdHousing& h, const StdShell& s, uint32_t out, Room* room, ...)`](../../GT5/src/gt5_stdcockpit.cpp#L361): A part of the body with nothing but one side's housing: `part` (kPartLen bytes) becomes a copy of the shell's part with a shape of its own. The shape uses the file's points and has its own triangle list.
- [`housings_make(uint32_t model, const StdMirrors& m, uint32_t mem, uint32_t* table, uint32_t tris[2])`](../../GT5/src/gt5_stdcockpit.cpp#L418): The body's spare model gets a script that draws the housings, each side set behind its glass. All of it stands in `mem` (kOwnBytes) before the file's record of that model and then its list of parts are changed.
- [`glass_sum(uint32_t cabin, uint32_t* sum)`](../../GT5/src/gt5_stdcockpit.cpp#L475): The check sum of the cabin's two glasses (their scripts): which of the list's cabins it is, or another one (a mod may bring its own).
- [`glass_listed(uint32_t sum)`](../../GT5/src/gt5_stdcockpit.cpp#L487)
- [`glass_away(uint32_t cabin)`](../../GT5/src/gt5_stdcockpit.cpp#L492)
- [`cockpit_part(uint32_t model)`](../../GT5/src/gt5_stdcockpit.cpp#L498): The body's own model for the cockpit view: a premium car's has something in it.
- [`two_files(uint32_t cabin, uint32_t model)`](../../GT5/src/gt5_stdcockpit.cpp#L507): A number for the two files as they lie there: their places, their heads, the cabin's glasses and whether the body has a cockpit part.
- [`left_alone(uint64_t h)`](../../GT5/src/gt5_stdcockpit.cpp#L526)
- [`leave_alone(uint64_t h)`](../../GT5/src/gt5_stdcockpit.cpp#L531)
- [`housed(uint32_t cabin, uint32_t model)`](../../GT5/src/gt5_stdcockpit.cpp#L534): Whether the spare model of this body, seen from this cabin, holds its mirrors' housings; made at the first picture from the cockpit.
- [`how_text(char h)`](../../GT5/src/gt5_stdcockpit.cpp#L594)
- [`loaded()`](../../GT5/src/gt5_stdcockpit.cpp#L596)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_stdcockpit.cpp#L616)
- [`gt5_stdcockpit_found(void)`](../../GT5/src/gt5_stdcockpit.cpp#L621): For the menu: whether this copy of the game can have it.
- [`gt5_stdcockpit_on(void)`](../../GT5/src/gt5_stdcockpit.cpp#L626)
- [`gt5_stdcockpit_alias(const char* key, char* out, size_t cap)`](../../GT5/src/gt5_stdcockpit.cpp#L630): gt5\_modfiles.cpp's path lookup hook (the game holds its device list's lock there: a look-up in a fixed list, no file work): 1 and the path to use for `key` (normalised: "car/interior/00030002"), or 0 = as the game asked.
- [`gt5_hook_car_info(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_stdcockpit.cpp#L661): src/native/ppu\_natives.txt, hook:car\_info: runs after the game's function that hands out a car's info file in memory (r3 on entry the car's holder of it; the result the info, 0 while it is not loaded).
- [`gt5_pre_cabin_joints(ppu_context* ctx)`](../../GT5/src/gt5_stdcockpit.cpp#L710): src/native/ppu\_natives.txt, wrap:cabin\_joints: the function that works out a model's joint matrices for a car (r3 the model, r4 the car's table of joints or 0; r31 the car, in both its callers).
- [`gt5_hook_cabin_joints(ppu_context* ctx, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_stdcockpit.cpp#L747)
- [`not_taken(const char* why)`](../../GT5/src/gt5_stdcockpit.cpp#L755): src/native/ppu\_natives.txt, wrap:model\_draw: the function that draws one model of a file (r3 the file, r4 the model's number, r5 what the car keeps with the file, r6 flags).
- [`gt5_pre_model_draw(ppu_context* ctx)`](../../GT5/src/gt5_stdcockpit.cpp#L769): They are told by the caller's own words: r6 comes from +0xC of its view, whose +4 is the car as it is drawn and whose byte +8 says "from the cockpit".
- [`gt5_hook_model_draw(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_stdcockpit.cpp#L792)

## gt5_stdcockpit_mirrors.h

[GT5/src/gt5\_stdcockpit\_mirrors.h](../../GT5/src/gt5_stdcockpit_mirrors.h), 143 lines

Made by wip\_v0102/deck1221/wish2/mirrors/gen\_std\_mirrors.py from measurements of 2.11's own files: don't edit by hand. The piece of a body's shell that holds a door mirror's housing: how many triangles, the bytes of its triangle list and their check sum (CRC-32), and which of its triangles are the left and the right housing (from, to; one behind the last).

## gt5_stdcockpit_pairs.h

[GT5/src/gt5\_stdcockpit\_pairs.h](../../GT5/src/gt5_stdcockpit_pairs.h), 327 lines

Made by wip\_v0102/deck1221/wish2/gen\_std\_pairs.py from measurements of 2.11's own files: don't edit by hand. The premium cars whose interior a standard car gets: model code, label, the driver's eye (metres, in the car), the steering wheel's place, its tilt (sine, cosine) and its radius where the hands hold it.

## gt5_steadyview.h

[GT5/src/gt5\_steadyview.h](../../GT5/src/gt5_steadyview.h), 71 lines, tried by [test\_steadyview.cpp](../../GT5/linux/test_steadyview.cpp)

PS3\_COCKPIT\_STEADY (1 low, 2 medium, 3 high): bumps, kerbs and hits move the car around the driver's eye instead of the eye with the car (Jaquarous-Brown, GitHub discussion 213). gt5\_cockpit.cpp runs it on the cockpit view's matrix after the game's own.

The view keeps the car's direction left and right at once: a lag there would make the car harder to place. The nose going up and down, the lean and the eye's height each lose their quick part: d = (d + change) \* exp(-dt / T) is a high-pass filter, so a hill, a banked turn or a long braking comes through after about T, and a bump mostly doesn't. The quick part taken out never passes a limit, so the dashboard stays where the driver looks. The height's change is measured against the slope of the road so far, over the distance driven and not over time: a picture that comes late would otherwise look like a bump on every hill.

- [`steady_amount(int level)`](../../GT5/src/gt5_steadyview.h#L23)
- [`steady_soft(float d, float most)`](../../GT5/src/gt5_steadyview.h#L30): Never past `most`, and straight through while it is small.
- [`steady_keep(float d, float most)`](../../GT5/src/gt5_steadyview.h#L31)
- [`steady_step(SteadyView& s, float r[4][3], float dt, const SteadyAmount& a)`](../../GT5/src/gt5_steadyview.h#L34): r: right, up, back, position (world, y up; metres). dt: seconds since the last call for this view. False: left as it was.

## gt5_widescreen.cpp

[GT5/src/gt5\_widescreen.cpp](../../GT5/src/gt5_widescreen.cpp), 492 lines

Ultrawide (wider than 16:9): GT5's own view setup, given the wider shape.

GT5 draws for the shape of the TV. At start-up it reads the PS3's TV setting and hands its view setup a shape constant (16:9, or 4:3 for an old TV). The 3D cameras widen their view to that shape, keeping the height (Hor+), and the 2D layer (HUD, menus) keeps its 16:9 layout centred in it. The picture stays 1280x720, squeezed sideways, ready to be stretched by the TV. So a wider screen needs only those constants changed; the renderer then shows the picture across the wider window (display\_aspect.c, rsx\_live\_draw.c).

In the log: `[widescreen]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_widescreen.cpp#L81)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_widescreen.cpp#L88)
- [`simm(uint32_t w)`](../../GT5/src/gt5_widescreen.cpp#L94)
- [`bl_target(uint32_t ea, uint32_t* delta)`](../../GT5/src/gt5_widescreen.cpp#L97): The function a bl at ea calls (through a cross-TOC stub: std r2,40(r1); addis; addi; b), and the TOC change.
- [`lfs_at(uint32_t ea)`](../../GT5/src/gt5_widescreen.cpp#L117)
- [`slot_at(uint32_t ea)`](../../GT5/src/gt5_widescreen.cpp#L140): A pick's slot: \[lis rY,h;\] lfs fX,...
- [`bc_target(uint32_t ea, uint32_t bo, uint32_t bi)`](../../GT5/src/gt5_widescreen.cpp#L150)
- [`b_target(uint32_t ea)`](../../GT5/src/gt5_widescreen.cpp#L157): b forward (no link): its target, else 0
- [`resolve(const Load* l, const uint32_t* want, int n)`](../../GT5/src/gt5_widescreen.cpp#L169)
- [`find_shape_constants()`](../../GT5/src/gt5_widescreen.cpp#L203)
- [`font_program(const rsx_dispatch* rsx)`](../../GT5/src/gt5_widescreen.cpp#L364): The font's vertex program: an ADD reading c\[133\] (position - box) and a MUL by c\[134\] whose vector result goes to output o\[9\] (TEXCOORD2). NV40 transform program words as rsx\_vp\_decompiler.c reads them
- [`list_mask(rsx_dispatch* rsx)`](../../GT5/src/gt5_widescreen.cpp#L394): Text inside a list that scrolls has a second box, c\[131\] = left, top, 1 / width, -1 / height
- [`text_clip_hook(rsx_dispatch* rsx)`](../../GT5/src/gt5_widescreen.cpp#L417)
- [`text_clip_install(float aspect)`](../../GT5/src/gt5_widescreen.cpp#L444)
- [`gt5_widescreen_apply()`](../../GT5/src/gt5_widescreen.cpp#L459)
- [`gt5_widescreen_found(void)`](../../GT5/src/gt5_widescreen.cpp#L491): Whether a shape wider than 16:9 can be given to the game here (the constants were found), whatever the player picked. For gt5\_features.cpp, after the start-up.
