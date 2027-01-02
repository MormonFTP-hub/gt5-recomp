# Menus and the race display

The port's own F1 menu, the race display, texts, the way through the game's menus. 72 files, 1159 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_dashboard.cpp](#gt5_dashboardcpp) | The car's data on a phone: a page the game itself hands out in the home network (gt5\_dashboard\_page.h). |
| [gt5\_dashboard\_page.h](#gt5_dashboard_pageh) | The phone dashboard's page (gt5\_dashboard.cpp sends it as it is). One file with everything in it: it loads nothing. %VIDEO% is where gt5\_black\_video.h's goes |
| [gt5\_eventtext.h](#gt5_eventtexth) | The text of a race event file (textdata/gt5/\<folder\>/\<file\>.xml) as the game holds it in its own buffer |
| [gt5\_glyph\_art.h](#gt5_glyph_arth) | Button symbols drawn in code (gt5\_glyphs.cpp): an Xbox-style controller's buttons and keyboard key caps, painted into an RGBA picture at any size. |
| [gt5\_glyphs.cpp](#gt5_glyphscpp) | Button symbols: an Xbox pad's or the keyboard's symbols in GT5's own menus and button bars, in place of the PlayStation ones. |
| [gt5\_hud.cpp](#gt5_hudcpp) | The game's own race display: which speedometer it shows, its pieces out at the edges of a wide picture, and (\[hudlay\]) each piece moved, sized, faded or hidden ... |
| [gt5\_hud\_layout.cpp](#gt5_hud_layoutcpp) | The race display's pieces as the player has placed them (see gt5\_hud\_layout.h). |
| [gt5\_hud\_layout.h](#gt5_hud_layouth) | The race display's pieces as the player has placed them: GT5's own (gt5\_hud.cpp moves them) and the port's own (gt5\_menu\_ui.cpp draws them). |
| [gt5\_lapline.cpp](#gt5_laplinecpp) | gt5\_lapline.cpp -- the line of every clean lap, for the launcher's lap comparison (app/LapCompare.cs, scripts/lap\_lines.py). |
| [gt5\_lapline.h](#gt5_laplineh) | gt5\_lapline.cpp: the line of every clean lap (GT5\_LAP\_LINES), for the launcher's lap comparison. |
| [gt5\_menuclock.cpp](#gt5_menuclockcpp) | The menus' own clock: nothing in GT5's menus depends on how many pictures are drawn a second. GT5\_MENU\_CLOCK=0 |
| [gt5\_menuclock.h](#gt5_menuclockh) | What GT5's menus count in pictures, made to count time (gt5\_menuclock.cpp): the arithmetic by itself, for GT5\\linux\\test\_menuclock.cpp. |
| [gt5\_menufill.cpp](#gt5_menufillcpp) | The menus out to the edges of a picture wider than 16:9 (\[menufill\]). GT5\_MENU\_FILL=0: in the 16:9 middle, as the game has them. |
| [gt5\_menufill.h](#gt5_menufillh) | Between gt5\_hud.cpp, which finds the drawing of a page and the widgets' fields, and gt5\_menufill.cpp, which takes the menus out to the edges of a picture wider ... |
| [gt5\_moments.h](#gt5_momentsh) | Which moments of a race are worth a clip (GT5\_HIGHLIGHTS). Only the rules: no game, no video (linux/test\_moments.cpp builds it alone). |
| [gt5\_names.cpp](#gt5_namescpp) | See gt5\_names.h. Nothing is kept in memory, so it costs nothing until a line is written. |
| [gt5\_names.h](#gt5_namesh) | Names of this program's own functions, for the log. |
| [gt5\_passcard.cpp](#gt5_passcardcpp) | The car the player has just overtaken: its maker and name on a small card for four seconds (Giovana 575). |
| [gt5\_passcard.h](#gt5_passcardh) | GT5\_HUD\_OVERTAKE: when the player overtakes a car, its maker and name for a few seconds. Here |
| [gt5\_units.cpp](#gt5_unitscpp) | Speed, power and torque in the unit the player picks. |
| [gt5\_binds.c](#gt5_bindsc) | PS3\_KEYS, PS3\_WHEEL\_BUTTONS and PS3\_WHEEL\_PEDALS as text (see gt5\_binds.h). |
| [gt5\_binds.h](#gt5_bindsh) | gt5\_binds - the text of the key and wheel maps, for the menu's "press a button to bind" screens. |
| [gt5\_camera\_path.cpp](#gt5_camera_pathcpp) | A camera path for the free camera, a small replay director (asked for on 17 Dec 2026). UTF-8. |
| [gt5\_camera\_path.h](#gt5_camera_pathh) | A camera path for the free camera: points the player set, and where the camera is between them at any moment. |
| [gt5\_cover.cpp](#gt5_covercpp) | The picture on the launcher's first page (gt5\_cover.h). |
| [gt5\_cover.h](#gt5_coverh) | The picture on the launcher's first page: out of a replay, the pages before and after a race, the demo before the title or Photo Mode, a new one every five ... |
| [gt5\_drift.h](#gt5_drifth) | The drift display's arithmetic (GT5\_HUD\_DRIFT, drawn by gt5\_drift\_ui.cpp) |
| [gt5\_drift\_ui.cpp](#gt5_drift_uicpp) | The drift display (GT5\_HUD\_DRIFT): the drift angle and the port's own drift points, over the game while the player drives, beside the mirror (a piece of the ... |
| [gt5\_ghostrace\_ui.cpp](#gt5_ghostrace_uicpp) | "Race the ghosts" (GT5\_GHOST\_RACE): the ghost laps' cars over the finished picture, each with its name and how far it is ahead or behind, and a short table of ... |
| [gt5\_hud\_edit\_ui.h](#gt5_hud_edit_uih) | The race display as the player places it, on the menu's side (included by gt5\_menu\_ui.cpp after its own helpers, in namespace gt5m; UTF-8) |
| [gt5\_lang\_data.h](#gt5_lang_datah) | The in-game menu's translations, written by GT5/lang/gen\_lang.py from GT5/lang/\<code\>.txt. Don't edit: change the .txt and run "python gen\_lang.py header". |
| [gt5\_look.cpp](#gt5_lookcpp) | The colour look without a renderer: the settings as the shader's numbers, the colour table on its way to the card, and the same arithmetic on the processor ... |
| [gt5\_look\_dx12.cpp](#gt5_look_dx12cpp) | The colour look (gt5\_look\_dx12.h): the back buffer is copied to a texture of its own size and drawn back through a small pixel shader. |
| [gt5\_look\_dx12.h](#gt5_look_dx12h) | The colour look: one pass over the finished picture (Direct3D 12), before the in-game menu is laid over it. |
| [gt5\_look\_files.cpp](#gt5_look_filescpp) | The colour look's settings and files (job wlook, 17 Dec; ReShade-like looks asked for on Discord) |
| [gt5\_look\_files.h](#gt5_look_filesh) | The colour look's settings and the files in GT5\\looks (gt5\_look\_files.cpp): the saved looks (.txt) and the colour tables (.cube). |
| [gt5\_look\_grades.h](#gt5_look_gradesh) | The named looks (GT5\_LOOK) as numbers: a colour table like a .cube file's is made of one when it is chosen. |
| [gt5\_look\_spirv.h](#gt5_look_spirvh) | The colour look's shaders as SPIR-V, written by GT5/scripts/look\_spirv.py from gt5\_look\_dx12.cpp. Not edited by hand. Source: 453f26a9bc106666 |
| [gt5\_look\_vk.cpp](#gt5_look_vkcpp) | The colour look's pass with Vulkan (see gt5\_look\_vk.h). |
| [gt5\_look\_vk.h](#gt5_look_vkh) | The colour look on the Vulkan renderer: what gt5\_look\_dx12.h's record() is for Direct3D 12, with the same shader (scripts/look\_spirv.py). |
| [gt5\_menu.cpp](#gt5_menucpp) | The in-game settings menu, the part every renderer shares: window messages, the controller, fonts, sizes, the window's mode, saving. |
| [gt5\_menu\_dx12.cpp](#gt5_menu_dx12cpp) | The in-game settings menu drawn with Direct3D 12 (the API in gt5\_menu.h). |
| [gt5\_menu\_internal.h](#gt5_menu_internalh) | Shared between gt5\_menu.cpp (window, input, sizes), gt5\_menu\_ui.cpp (what is on screen) and the renderers' files (gt5\_menu\_dx12.cpp, gt5\_menu\_vk.cpp). |
| [gt5\_menu\_list.h](#gt5_menu_listh) | Made by GT5/scripts/settings\_gen.py from GT5/config/settings.toml. Change that file, not this one. Included by gt5\_menu\_rows.cpp. Languages |
| [gt5\_menu\_rows.cpp](#gt5_menu_rowscpp) | See gt5\_menu\_rows.h. The launcher's app/Rows.cs does the same for its pages: a change of a rule here is one there. UTF-8. |
| [gt5\_menu\_rows.h](#gt5_menu_rowsh) | The rows of the F1 menu: which are there now, what they say, what a press does. |
| [gt5\_menu\_sdl.cpp](#gt5_menu_sdlcpp) | The in-game menu on Linux: its window calls over SDL2 (gt5\_menu\_win.h), and the window's SDL events as the messages gt5\_menu.cpp understands. |
| [gt5\_menu\_ui.cpp](#gt5_menu_uicpp) | What the F1 menu puts on the screen. UTF-8. |
| [gt5\_menu\_vk.cpp](#gt5_menu_vkcpp) | The in-game settings menu drawn with Vulkan (the API in gt5\_menu\_vk.h). |
| [gt5\_menu\_win.h](#gt5_menu_winh) | The window calls the in-game menu makes, on Windows and everywhere else. |
| [gt5\_menustyle.cpp](#gt5_menustylecpp) | Other colours for the game's menus. GT5\_MENU\_STYLE: bright, night, classic; empty = the game's own. |
| [gt5\_menustyle.h](#gt5_menustyleh) | Other colours for the game's menus (GT5\_MENU\_STYLE): a colour table for the look's pass (gt5\_look\_dx12.h) that is in use while the game shows its menus. |
| [gt5\_party\_ui.cpp](#gt5_party_uicpp) | The party games' panel (GT5\_PARTY): the game and its clock, what one is just now, who leads, and the last piece of news. |
| [gt5\_photo.cpp](#gt5_photocpp) | Photo Mode in the free camera, in any race or replay, Arcade included |
| [gt5\_photo.h](#gt5_photoh) | Photo Mode in the free camera (gt5\_photo.cpp) and \[campath\] the free camera's camera path (gt5\_camera\_path.cpp): what the menu's files call. |
| [gt5\_photo\_dx12.cpp](#gt5_photo_dx12cpp) | Photo Mode's work on the finished picture (see gt5\_photo\_dx12.h). UTF-8. |
| [gt5\_photo\_dx12.h](#gt5_photo_dx12h) | Photo Mode's work on the finished picture (Direct3D 12) |
| [gt5\_photo\_file.cpp](#gt5_photo_filecpp) | \[plook\] a framed copy of a picture (see gt5\_photo\_file.h). UTF-8. |
| [gt5\_photo\_file.h](#gt5_photo_fileh) | \[plook\] a framed copy of any picture (a crop to another shape, a border, a caption), always as a file of its own beside the original, which is never changed |
| [gt5\_photo\_gpu.h](#gt5_photo_gpuh) | What Photo Mode (gt5\_photo.cpp) asks of a renderer with a finished picture, for both of them (gt5\_photo\_dx12.cpp, gt5\_photo\_vk.cpp). |
| [gt5\_photo\_spirv.h](#gt5_photo_spirvh) | Photo Mode's shader as SPIR-V, written by GT5/scripts/look\_spirv.py from gt5\_photo\_vk.cpp. Not edited by hand. Source: ca69308644b10407 |
| [gt5\_photo\_vk.cpp](#gt5_photo_vkcpp) | Photo Mode's work on the finished picture with Vulkan (see gt5\_photo\_vk.h). |
| [gt5\_photo\_vk.h](#gt5_photo_vkh) | Photo Mode's work on the finished picture with Vulkan: what gt5\_photo\_dx12.h is for Direct3D 12. |
| [gt5\_png.cpp](#gt5_pngcpp) | PNG files (see gt5\_png.h). |
| [gt5\_png.h](#gt5_pngh) | A picture as a PNG file, 8 or 16 bits a colour: screenshots, photos and their framed copies, the same on every system. |
| [gt5\_shortcuts.h](#gt5_shortcutsh) | The port's own actions on a controller: Select held, then a button (GT5\_PAD\_SHORTCUTS; KDBNR78, 30 Dec 2026). |
| [gt5\_shot\_dx12.cpp](#gt5_shot_dx12cpp) | The screenshot key (see gt5\_shot\_dx12.h). |
| [gt5\_shot\_dx12.h](#gt5_shot_dx12h) | The screenshot key: the finished picture (Direct3D 12) as a PNG file. |
| [gt5\_shot\_file.cpp](#gt5_shot_filecpp) | A screenshot's file (see gt5\_shot\_file.h). |
| [gt5\_shot\_file.h](#gt5_shot_fileh) | A screenshot's file: its name, the PNG, the framed copy and the word in the corner. |
| [gt5\_shot\_vk.cpp](#gt5_shot_vkcpp) | The screenshot key with Vulkan (see gt5\_shot\_vk.h). |
| [gt5\_shot\_vk.h](#gt5_shot_vkh) | The screenshot key on the Vulkan renderer: the finished picture out of the swap chain's image, at the window's size, before the port's menu and notices are ... |

## gt5_dashboard.cpp

[GT5/src/gt5\_dashboard.cpp](../../GT5/src/gt5_dashboard.cpp), 474 lines, tried by [test\_dashboard.cpp](../../GT5/linux/test_dashboard.cpp)

The car's data on a phone: a page the game itself hands out in the home network (gt5\_dashboard\_page.h).

GT5\_DASHBOARD 1 = on. Unset: no thread, no socket, nothing of the car is read for it. GT5\_DASHBOARD\_PORT the port, 5505 unless set

What it answers, and nothing else: GET / the page. It loads nothing from anywhere. GET /s the car as gt5\_telemetry.cpp reads it, 30 times a second (server-sent events), for as long as the page is open Nothing can be set or sent to the game through it, and no file of this PC can be asked for: there are only these two answers.

Who is answered: addresses of the home network (10.x, 172.16-31.x, 192.168.x), of a cable without one (169.254.x) and this PC. The address asked for must be a number too: a page on the internet that lets its own name point here (DNS rebinding) gets nothing, and without a permission from here a browser shows no other page what comes back.

Settings: `GT5_DASHBOARD`, `GT5_DASHBOARD_PORT`, `GT5_UNIT_SPEED`

In the log: `[dashboard]`

- [`now_s()`](../../GT5/src/gt5_dashboard.cpp#L88)
- [`home(uint32_t a)`](../../GT5/src/gt5_dashboard.cpp#L95): Of the home network, or this PC (host byte order).
- [`host_ok(std::string h)`](../../GT5/src/gt5_dashboard.cpp#L102): "192.168.1.5" or "192.168.1.5:5505" or localhost: what a request's Host may be.
- [`header(const std::string& req, const char* name, bool* two)`](../../GT5/src/gt5_dashboard.cpp#L117): The value of a header of the request, without the blanks around it. two: it is there more than once.
- [`answer(const char* status, const char* type, const std::string& body)`](../../GT5/src/gt5_dashboard.cpp#L138)
- [`car_json(const Gt5CarState& st)`](../../GT5/src/gt5_dashboard.cpp#L151): The car in as few letters as it takes (the page's got()). What the game doesn't have in this race isn't there.
- [`drop(Phone& p)`](../../GT5/src/gt5_dashboard.cpp#L193)
- [`push(Phone& p, double now)`](../../GT5/src/gt5_dashboard.cpp#L196): Sends what fits now. false: the phone is gone.
- [`page()`](../../GT5/src/gt5_dashboard.cpp#L210)
- [`asked(Phone& p, int live_now)`](../../GT5/src/gt5_dashboard.cpp#L220)
- [`no_waiting(dsock s)`](../../GT5/src/gt5_dashboard.cpp#L245)
- [`open_port(int port, int* why)`](../../GT5/src/gt5_dashboard.cpp#L255)
- [`addresses()`](../../GT5/src/gt5_dashboard.cpp#L281): This PC's addresses in the home network, 192.168.x first (the others are often a virtual machine's or a VPN's).
- [`serve()`](../../GT5/src/gt5_dashboard.cpp#L314): false: Windows has no network to give
- [`run()`](../../GT5/src/gt5_dashboard.cpp#L431)
- [`refresh(bool from_player)`](../../GT5/src/gt5_dashboard.cpp#L440)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_dashboard.cpp#L456)
- [`gt5_dashboard_wanted(void)`](../../GT5/src/gt5_dashboard.cpp#L465): 1 while it is on (gt5\_telemetry.cpp asks, to read the car and its tyres).
- [`gt5_dashboard_start(void)`](../../GT5/src/gt5_dashboard.cpp#L468): Once, when the game is loaded (gt5\_telemetry\_start).

## gt5_dashboard_page.h

[GT5/src/gt5\_dashboard\_page.h](../../GT5/src/gt5_dashboard_page.h), 145 lines

The phone dashboard's page (gt5\_dashboard.cpp sends it as it is). One file with everything in it: it loads nothing. %VIDEO% is where gt5\_black\_video.h's goes: a phone keeps its screen on while one plays.

## gt5_eventtext.h

[GT5/src/gt5\_eventtext.h](../../GT5/src/gt5_eventtext.h), 53 lines

The text of a race event file (textdata/gt5/\<folder\>/\<file\>.xml) as the game holds it in its own buffer: what the files that change numbers in it share (gt5\_modevents.cpp, gt5\_endurance.cpp).

- [`gt5event::blank(char c)`](../../GT5/src/gt5_eventtext.h#L11)
- [`gt5event::fit(std::string& out, size_t n)`](../../GT5/src/gt5_eventtext.h#L15): Back to the size the game knows (n): spaces come out of (or go into) the indentation of the lines. Returns how many bytes too long the text still is (0: it fits; else `out` is as it was).
- [`gt5event::value(std::string_view s, const char* tag, Value* out, const char* attribute =)`](../../GT5/src/gt5_eventtext.h#L41)

## gt5_glyph_art.h

[GT5/src/gt5\_glyph\_art.h](../../GT5/src/gt5_glyph_art.h), 46 lines

Button symbols drawn in code (gt5\_glyphs.cpp): an Xbox-style controller's buttons and keyboard key caps, painted into an RGBA picture at any size. No pictures from anywhere, no font files: discs, rounded shapes and a small stroke font of our own (capitals, digits, a few signs and key symbols).

Plain C, no dependencies beyond the C library.

## gt5_glyphs.cpp

[GT5/src/gt5\_glyphs.cpp](../../GT5/src/gt5_glyphs.cpp), 999 lines

Button symbols: an Xbox pad's or the keyboard's symbols in GT5's own menus and button bars, in place of the PlayStation ones. GT5\_BUTTON\_SYMBOLS (Controls page and the launcher): "" as in the game (the default: nothing here runs), "xbox", "keys" (the keys bound now, PS3\_KEYS), "auto" (the device used last; a PlayStation controller gets the game's own).

How GT5 draws them: each symbol is a small texture of its own (or a cell of a bigger picture) that its UI samples like any other picture; the help bars' face buttons are 36x36 A8R8G8B8 pictures (Project Tourline 5 found them on US 1.04; the table below has ours by content). Its text has no button symbols of its own.

Settings: `GT5_BUTTON_SYMBOLS`

In the log: `[glyphs]`

- [`hash_run(const uint8_t* p, uint32_t n, uint64_t seed)`](../../GT5/src/gt5_glyphs.cpp#L179)
- [`shape_of(const rsx_dsp_texture& t, Shape& s)`](../../GT5/src/gt5_glyphs.cpp#L207)
- [`tex_hash(const rsx_dsp_texture& t, const Shape& s, const uint8_t* src)`](../../GT5/src/gt5_glyphs.cpp#L239)
- [`quick_sig(const uint8_t* src, uint32_t bytes)`](../../GT5/src/gt5_glyphs.cpp#L253): A cheap look at the top level: 16 words spread over it.
- [`guest(const rsx_dsp_texture& t, uint32_t bytes)`](../../GT5/src/gt5_glyphs.cpp#L265)
- [`rgb565(uint32_t c, int* r, int* g, int* b)`](../../GT5/src/gt5_glyphs.cpp#L280)
- [`bc_block(uint32_t base, const uint8_t* b, uint8_t out[16][4])`](../../GT5/src/gt5_glyphs.cpp#L287): One 4x4 block of DXT1/3/5 to RGBA texels (the resource's channels).
- [`to565(const uint8_t* c)`](../../GT5/src/gt5_glyphs.cpp#L319)
- [`bc_encode(uint32_t base, const uint8_t px[16][4], uint8_t* out)`](../../GT5/src/gt5_glyphs.cpp#L326): One 4x4 block of RGBA (the resource's channels) to DXT1/3/5. Flat art: the colour line through the two visible texels furthest apart; alpha by its own range (DXT5), 4 bits (DXT3) or a cut at half (DXT1).
- [`texel_at(const rsx_tex_level& lv, uint32_t x, uint32_t y)`](../../GT5/src/gt5_glyphs.cpp#L391): Byte offset of texel x, y of a level.
- [`texel_get(uint32_t base, const uint8_t* s, uint8_t d[4])`](../../GT5/src/gt5_glyphs.cpp#L398): Uncompressed texel \<-\> the resource's RGBA (what rsx\_texture\_decode makes of it).
- [`texel_put(uint32_t base, uint8_t* s, const uint8_t d[4])`](../../GT5/src/gt5_glyphs.cpp#L420)
- [`remap_sel(uint32_t remap, uint32_t fmt, uint8_t sel[4])`](../../GT5/src/gt5_glyphs.cpp#L444): The remap: sel\[c\] = the resource channel (0-3 = R,G,B,A) or RSX\_REMAP\_ZERO / ONE for each shown channel, in R, G, B, A order.
- [`shown_from(const uint8_t res[4], const uint8_t sel[4], uint8_t out[4])`](../../GT5/src/gt5_glyphs.cpp#L451)
- [`res_from(const uint8_t shown[4], const uint8_t sel[4], uint8_t res[4])`](../../GT5/src/gt5_glyphs.cpp#L456): res holds the old texel
- [`level_get(const uint8_t* base_ptr, uint32_t base, const rsx_tex_level& lv, Img& im)`](../../GT5/src/gt5_glyphs.cpp#L464): The resource's RGBA of a level (no remap).
- [`level_put(uint8_t* base_ptr, uint32_t base, const rsx_tex_level& lv, const Img& im, ...)`](../../GT5/src/gt5_glyphs.cpp#L488): A level back into the texture's format: only the texels chg marks (a DXT block when one of its texels is).
- [`half_mask(const std::vector<uint8_t>& m, int w, int h, int nw, int nh)`](../../GT5/src/gt5_glyphs.cpp#L516): The texels of the next level down that take something from a changed one.
- [`half(const Img& s, int w, int h)`](../../GT5/src/gt5_glyphs.cpp#L529): Half size, alpha-weighted box filter.
- [`bleed(Img& im, const std::vector<uint8_t>& chg)`](../../GT5/src/gt5_glyphs.cpp#L553): Clear texels take the colour of their visible neighbours, so filtering at the symbol's edge doesn't pull in black.
- [`bit_index(uint16_t bit)`](../../GT5/src/gt5_glyphs.cpp#L584)
- [`symbol_for(uint16_t bit, const char** key)`](../../GT5/src/gt5_glyphs.cpp#L591): The symbol for a button in the style in force: GT5G\_\* (GT5G\_NONE = keep the game's) and the key's name.
- [`style_name(int s)`](../../GT5/src/gt5_glyphs.cpp#L620)
- [`refresh()`](../../GT5/src/gt5_glyphs.cpp#L623): Reads the setting and cellPad's answers when any of them may have changed; true when the pictures change.
- [`build(const Entry& e, const rsx_dsp_texture& t, const Shape& s)`](../../GT5/src/gt5_glyphs.cpp#L660): The picture for an entry in the look wanted now, from the game's own bytes; empty when nothing changes.
- [`write_texture(uint8_t* dst, const uint8_t* src, const Shape& s)`](../../GT5/src/gt5_glyphs.cpp#L768): Only the texture's own bytes: a pitched top level's rows, not the gaps between them (another picture's).
- [`log_texture(const rsx_dsp_texture& t, uint64_t hash)`](../../GT5/src/gt5_glyphs.cpp#L781)
- [`help_tall(uint32_t w, uint32_t h)`](../../GT5/src/gt5_glyphs.cpp#L797): \[glyph-new\] (\#69) The help bars' symbols are 36 texels tall (Cross, Circle, Square, Triangle above), and the Dealership car screen's "Switch Scene" (the d-pad up/down) and "Demo" (START) pictures are not in the table
- [`note_unlisted(const rsx_dsp_texture& t, uint64_t hash)`](../../GT5/src/gt5_glyphs.cpp#L798)
- [`handle(const rsx_dsp_texture& t)`](../../GT5/src/gt5_glyphs.cpp#L810)
- [`size_listed(uint32_t wh)`](../../GT5/src/gt5_glyphs.cpp#L872)
- [`draw_hook(const rsx_dispatch* rsx)`](../../GT5/src/gt5_glyphs.cpp#L878)
- [`add_entry(uint64_t hash, uint32_t w, uint32_t h, const char* what, const Cell* cells, int n)`](../../GT5/src/gt5_glyphs.cpp#L900)
- [`load_table_file(const char* path)`](../../GT5/src/gt5_glyphs.cpp#L915): GT5\_GLYPH\_TABLE lines: "\<hash\> \<w\>x\<h\> \<button\>\[@x,y,w,h\[/x,y,w,h\]\] ..." ('\#' starts a comment; the second box: a key cap's).
- [`install()`](../../GT5/src/gt5_glyphs.cpp#L950)
- [`setting_changed(const char*, const char*, const char* now, void*)`](../../GT5/src/gt5_glyphs.cpp#L959)
- [`glyphs_start()`](../../GT5/src/gt5_glyphs.cpp#L964)
- [`gt5_glyphs_test_start(void)`](../../GT5/src/gt5_glyphs.cpp#L986): For tests (glyph1/tools/glyph\_test.cpp): the module's start and its hook, without a game.
- [`gt5_glyphs_test_add(uint64_t hash, unsigned w, unsigned h, unsigned bit, int x, int y, int cw, int ch)`](../../GT5/src/gt5_glyphs.cpp#L987)
- [`gt5_glyphs_test_hash(const rsx_dsp_texture* t)`](../../GT5/src/gt5_glyphs.cpp#L992)

## gt5_hud.cpp

[GT5/src/gt5\_hud.cpp](../../GT5/src/gt5_hud.cpp), 1026 lines

The game's own race display: which speedometer it shows, its pieces out at the edges of a wide picture, and (\[hudlay\]) each piece moved, sized, faded or hidden as the player placed it.

Settings: `GT5_HUD_METER`, `GT5_HUD_WIDE`, `GT5_REVS`

In the log: `[hud]`, `[hudlay]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_hud.cpp#L103)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_hud.cpp#L110)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_hud.cpp#L116)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_hud.cpp#L124)
- [`flags_or(uint32_t ea, uint32_t bits)`](../../GT5/src/gt5_hud.cpp#L132): A flag word the game changes with lwarx / stwcx.: set or clear bits in one go (the bits as the game has them).
- [`flags_and(uint32_t ea, uint32_t bits)`](../../GT5/src/gt5_hud.cpp#L133)
- [`simm(uint32_t w)`](../../GT5/src/gt5_hud.cpp#L135)
- [`ptr_ok(uint32_t p)`](../../GT5/src/gt5_hud.cpp#L138): A pointer the game could hold (its image or its heap, 0x60000000 and up on GT5).
- [`lifted(uint32_t code)`](../../GT5/src/gt5_hud.cpp#L140)
- [`run(ppu_context* ctx, Lifted fn)`](../../GT5/src/gt5_hud.cpp#L147)
- [`view_kind(ppu_context* ctx)`](../../GT5/src/gt5_hud.cpp#L173)
- [`calls_slot(uint32_t ea, uint32_t at)`](../../GT5/src/gt5_hud.cpp#L189): Is the call whose bctrl is at ea one of the table's slot `at`?
- [`find_meter()`](../../GT5/src/gt5_hud.cpp#L202): The function: lwz r9,0x14(r3) / lwz r0,0x164(r9) / cmplwi cr7,r0,5, the same on every release. Who asks: 1.00 cmpwi r3,1 / beq / bgt / cmpwi r3,0 right after the call
- [`meter_refresh()`](../../GT5/src/gt5_hud.cpp#L237)
- [`add_target(int root, const char* child, int side, int piece)`](../../GT5/src/gt5_hud.cpp#L282)
- [`make_targets()`](../../GT5/src/gt5_hud.cpp#L301)
- [`fields_match(const Fields& f)`](../../GT5/src/gt5_hud.cpp#L339): The setters' code. Size: addi rX,r3,\<dirty word\> next to stfs f1,\<scale\>(r3) and, a few words on, the dirty bit set (1.00: oris rX,rY,0x40; 2.xx: ori rX,rY,1), for scale\_x and scale\_y and center\_x. Opacity
- [`find_fields()`](../../GT5/src/gt5_hud.cpp#L368)
- [`call_ui(ppu_context* ctx, Lifted fn, uint32_t toc, uint32_t self, uint32_t arg)`](../../GT5/src/gt5_hud.cpp#L410)
- [`follow(float now, float* base, float out, bool was_put, bool same_widget)`](../../GT5/src/gt5_hud.cpp#L420): A value the game keeps changing or not: base is the game's, out what was put there; when the widget holds neither (another widget, or the game set it itself) what it holds is the game's from now on.
- [`apply(Target& t, uint32_t widget, float shift, const Gt5HudEdit* e)`](../../GT5/src/gt5_hud.cpp#L426): One target: the edges' shift (canvas points), and the player's piece (e = nullptr: none).
- [`beyond()`](../../GT5/src/gt5_hud.cpp#L515): How far the canvas goes on to each side of the 16:9 middle.
- [`find_place(uint32_t left, uint32_t right)`](../../GT5/src/gt5_hud.cpp#L523): Where a widget keeps its place and its parent differs by release. The place: the first four numbers that are 0, 0, 1920, 1080 in both of the widgets that fill the whole canvas.
- [`find_above(uint32_t row, const uint32_t* child, int n)`](../../GT5/src/gt5_hud.cpp#L540): Fills s\_above. The parent: the one word that holds the row in every child of the row.
- [`still_moved()`](../../GT5/src/gt5_hud.cpp#L559): Whether the race display is still there with its pieces moved (a race that ended left its widgets' memory to others).
- [`now_ms()`](../../GT5/src/gt5_hud.cpp#L567)
- [`page_draw(ppu_context* ctx)`](../../GT5/src/gt5_hud.cpp#L572): A page's drawing (mRootWindow's virtual function: self, render context). With the top bit of its flags set, what it holds is cut to its own box, 1920 wide
- [`place_pieces(ppu_context* ctx, uint32_t self)`](../../GT5/src/gt5_hud.cpp#L584)
- [`find_rows()`](../../GT5/src/gt5_hud.cpp#L656)
- [`row_shown(uint32_t label)`](../../GT5/src/gt5_hud.cpp#L671)
- [`rows_before()`](../../GT5/src/gt5_hud.cpp#L674): Before the game fills the display in: a label out of sight is about to get its driver's name (a new race's, too).
- [`rows_after(ppu_context* ctx, uint32_t self)`](../../GT5/src/gt5_hud.cpp#L681)
- [`face_update(ppu_context* ctx)`](../../GT5/src/gt5_hud.cpp#L722)
- [`find_update()`](../../GT5/src/gt5_hud.cpp#L747): The slot of the update: the one function that reads the object's kind (byte 9) and takes 2 and 3 apart. Its first load from r3 is the implementation object.
- [`find_page_draw()`](../../GT5/src/gt5_hud.cpp#L779): A page's drawing. The drawing of a widget that holds others (mComposite) starts mflr r0 / a register save / stdu / ld r0,flags(r3) / two mr / cmpdi cr7,r0,0; a page's (mRootWindow, the same slot) calls that one first.
- [`name_or_tail(const char* name)`](../../GT5/src/gt5_hud.cpp#L799): A widget's name as the executable has it somewhere, if need be as the end of a longer word: 2.xx never asks for "gear" itself (the gear is part of "Indicator" there), but has "reversegear".
- [`toc_with(uint32_t ea, uint32_t value)`](../../GT5/src/gt5_hud.cpp#L809): The TOC whose slot named by `lwz rX,d(r2)` at ea holds value, 0 if there is none.
- [`root_needed(int r)`](../../GT5/src/gt5_hud.cpp#L824): Where the object keeps its widgets. The code that fills it in does, for each: the name into r4 (from the TOC, or with lis / addi), a call of the game's search for a widget by name, its answer stored (stw r3,at(rX)).
- [`find_places()`](../../GT5/src/gt5_hud.cpp#L825)
- [`find_wide()`](../../GT5/src/gt5_hud.cpp#L883): Finds all of it; what is missing, or nullptr.
- [`wrap_page()`](../../GT5/src/gt5_hud.cpp#L906)
- [`wrap_face()`](../../GT5/src/gt5_hud.cpp#L908)
- [`showcar_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_hud.cpp#L917): GT5\_REVS (gt5\_showcar.cpp) looks at the pages as they are drawn.
- [`menus_start()`](../../GT5/src/gt5_hud.cpp#L920): The menus out to the edges of a wide picture: gt5\_menufill.cpp draws the pages with what was found here.
- [`wide_refresh()`](../../GT5/src/gt5_hud.cpp#L934)
- [`layout_refresh()`](../../GT5/src/gt5_hud.cpp#L953): \[hudlay\] What is in force changed (the theme, the player's own, the in-game menu's page).
- [`meter_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_hud.cpp#L968)
- [`wide_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_hud.cpp#L969)
- [`gt5_hud_each_picture(void)`](../../GT5/src/gt5_hud.cpp#L975): Pictures above 60: the race display's update goes through face\_update from now on (gt5\_stepblend.cpp). Before or after gt5\_hud\_start, whichever file starts first.
- [`gt5_hud_on_screen(void)`](../../GT5/src/gt5_hud.cpp#L982): Is the game's race display on the screen? The menus before and after a race have the cars driving behind them (the player's too, by itself)
- [`gt5_hud_rows_found(void)`](../../GT5/src/gt5_hud.cpp#L992): 1.00: the rows of the running order can be written (gt5\_passcard.cpp asks as it starts, before or after gt5\_hud\_start).
- [`gt5_hud_found(void)`](../../GT5/src/gt5_hud.cpp#L996): What was found (gt5\_features.cpp, the F1 menu): bit 0 = the speedometer, bit 1 = the pieces at the edges, bit 2 = \[hudlay\] the pieces can be moved, bit 3 = ... and sized, faded and hidden.
- [`gt5_hud_pieces_seen(int ever)`](../../GT5/src/gt5_hud.cpp#L1004): \[hudlay\] The layout's pieces of the game's whose widget was there at the last update of the race display (bit = piece index), and those seen at any update since the start (the menu greys the others).
- [`gt5_hud_pieces_reach(void)`](../../GT5/src/gt5_hud.cpp#L1008): \[hudlay\] The layout's pieces of the game's that this executable lets us reach (bit = piece index); 0 when the race display itself isn't found. The menu offers only these.
- [`gt5_hud_start(void)`](../../GT5/src/gt5_hud.cpp#L1011): Called once when the executable is loaded (gt5\_cockpit.cpp).

## gt5_hud_layout.cpp

[GT5/src/gt5\_hud\_layout.cpp](../../GT5/src/gt5_hud_layout.cpp), 516 lines

The race display's pieces as the player has placed them (see gt5\_hud\_layout.h).

GT5\_HUD\_THEME "" = as the game (also "gt5") clean = no list of drivers, G bar, pedal row piece or boost; the lap time in the middle fainter corner = the round dials and the digital speed in the bottom right corner photo = everything hidden (the F7 key hides the game's menus too) widecentre = the pieces at the sides 160 points nearer the middle, the round dials a little smaller other = GT5\\hud\\\<name\>.txt, a theme of the player's (the menu's "Save as a theme" writes one) GT5\_HUD\_LAYOUT the player's own changes on top of the theme, one piece after another: piece:across,down,size,opacity\[,hide\] or piece:hide, separated by ";" (the menu writes it)

Settings: `GT5_HUD_LAYOUT`, `GT5_HUD_LAYOUT_WAS`, `GT5_HUD_THEME`

In the log: `[hudlay]`

- [`tell()`](../../GT5/src/gt5_hud_layout.cpp#L110)
- [`clampi(int v, int lo, int hi)`](../../GT5/src/gt5_hud_layout.cpp#L116)
- [`fix(Gt5HudEdit* e)`](../../GT5/src/gt5_hud_layout.cpp#L118)
- [`id_ok(const char* s)`](../../GT5/src/gt5_hud_layout.cpp#L128): A theme's id as a file name: letters, digits, space, - \_ . only, not starting with a dot.
- [`scan_files()`](../../GT5/src/gt5_hud_layout.cpp#L136)
- [`read_text(const char* path, std::string* out)`](../../GT5/src/gt5_hud_layout.cpp#L155)
- [`combine()`](../../GT5/src/gt5_hud_layout.cpp#L168): Under s\_mx: what is in force from the theme and the player's own.
- [`load_theme()`](../../GT5/src/gt5_hud_layout.cpp#L174)
- [`load_own()`](../../GT5/src/gt5_hud_layout.cpp#L204)
- [`write_own_locked(char* out, int cap)`](../../GT5/src/gt5_hud_layout.cpp#L221): Under s\_mx: GT5\_HUD\_LAYOUT from s\_own.
- [`store_own()`](../../GT5/src/gt5_hud_layout.cpp#L226)
- [`theme_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_hud_layout.cpp#L238)
- [`own_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_hud_layout.cpp#L239)
- [`gt5_hudlay_count(void)`](../../GT5/src/gt5_hud_layout.cpp#L246)
- [`gt5_hudlay_info(int i)`](../../GT5/src/gt5_hud_layout.cpp#L247)
- [`gt5_hudlay_find(const char* key)`](../../GT5/src/gt5_hud_layout.cpp#L248)
- [`gt5_hudlay_gen(void)`](../../GT5/src/gt5_hud_layout.cpp#L254)
- [`gt5_hudlay_get(int i, Gt5HudEdit* out)`](../../GT5/src/gt5_hud_layout.cpp#L255)
- [`gt5_hudlay_is_plain(const Gt5HudEdit* e)`](../../GT5/src/gt5_hud_layout.cpp#L260)
- [`gt5_hudlay_any(int kind)`](../../GT5/src/gt5_hud_layout.cpp#L264)
- [`gt5_hudlay_hide(const char* key, int on)`](../../GT5/src/gt5_hud_layout.cpp#L271)
- [`gt5_hudlay_shown(int i, Gt5HudEdit* out)`](../../GT5/src/gt5_hud_layout.cpp#L282)
- [`gt5_hudlay_own(int i)`](../../GT5/src/gt5_hud_layout.cpp#L288)
- [`gt5_hudlay_edit(int i, const Gt5HudEdit* e)`](../../GT5/src/gt5_hud_layout.cpp#L294)
- [`gt5_hudlay_reset(int i)`](../../GT5/src/gt5_hud_layout.cpp#L309)
- [`gt5_hudlay_can_undo(void)`](../../GT5/src/gt5_hud_layout.cpp#L324)
- [`gt5_hudlay_undo(void)`](../../GT5/src/gt5_hud_layout.cpp#L332): The places before the last "all back", and those of now in their stead: a second call changes them again.
- [`gt5_hudlay_listen(void (*fn)(void))`](../../GT5/src/gt5_hud_layout.cpp#L345)
- [`gt5_hudlay_folder(void)`](../../GT5/src/gt5_hud_layout.cpp#L351)
- [`gt5_hudlay_theme_count(void)`](../../GT5/src/gt5_hud_layout.cpp#L353)
- [`gt5_hudlay_theme_id(int i)`](../../GT5/src/gt5_hud_layout.cpp#L359)
- [`gt5_hudlay_theme_name(int i)`](../../GT5/src/gt5_hud_layout.cpp#L365)
- [`gt5_hudlay_theme_current(void)`](../../GT5/src/gt5_hud_layout.cpp#L369)
- [`gt5_hudlay_save_theme(const char* name)`](../../GT5/src/gt5_hud_layout.cpp#L381)
- [`gt5_hudlay_start(void)`](../../GT5/src/gt5_hud_layout.cpp#L416)
- [`gt5_hudlay_parse(const char* text, Gt5HudEdit* edits, unsigned char* set, int n)`](../../GT5/src/gt5_hud_layout.cpp#L433): Lines or ";"-separated entries: "piece = a, b, c, d\[, hide\]", "piece: ...", "piece = hide". Returns how many pieces were named.
- [`gt5_hudlay_write(const Gt5HudEdit* edits, const unsigned char* set, int n, char* out, int cap)`](../../GT5/src/gt5_hud_layout.cpp#L481)
- [`gt5_hudlay_write_file(const Gt5HudEdit* edits, int n, const char* name, char* out, int cap)`](../../GT5/src/gt5_hud_layout.cpp#L498)

## gt5_hud_layout.h

[GT5/src/gt5\_hud\_layout.h](../../GT5/src/gt5_hud_layout.h), 76 lines

The race display's pieces as the player has placed them: GT5's own (gt5\_hud.cpp moves them) and the port's own (gt5\_menu\_ui.cpp draws them). Themes (GT5\_HUD\_THEME: a built-in one or a text file in GT5\\hud) and the player's own changes on top (GT5\_HUD\_LAYOUT, written by the in-game menu's Race display page). Portable: no Windows, no game memory (the unit test builds it alone).

## gt5_lapline.cpp

[GT5/src/gt5\_lapline.cpp](../../GT5/src/gt5_lapline.cpp), 389 lines, tried by [test\_lapline.cpp](../../GT5/linux/test_lapline.cpp)

gt5\_lapline.cpp -- the line of every clean lap, for the launcher's lap comparison (app/LapCompare.cs, scripts/lap\_lines.py).

GT5\_LAP\_LINES 1 = a lap the player drives from the line to the line is kept: time, speed, pedals, gear, steering and place, every 5 metres. Off by default; applies live, from the next line on.

Not kept: a lap the autopilot had a hand in, a replay's, one that was begun anew or stopped for long. The ghost of a time trial (your own or the one of a friend's code) is kept too, once it has gone all the way round before you: it starts with your lap, so your lap's clock is its own.

Settings: `GT5_LAP_LINES`

In the log: `[laps]`

- [`Lap::clear()`](../../GT5/src/gt5_lapline.cpp#L52)
- [`crc(const std::string& s)`](../../GT5/src/gt5_lapline.cpp#L57): ------------------------------------------------------------------ the file
- [`add(std::string& s, T v)`](../../GT5/src/gt5_lapline.cpp#L66): (every PC this runs on is little endian)
- [`in(float v, float k, int lo, int hi)`](../../GT5/src/gt5_lapline.cpp#L67)
- [`file_of(const Done& d, uint64_t when)`](../../GT5/src/gt5_lapline.cpp#L69)
- [`ms_of(const std::string& name, bool* ghost)`](../../GT5/src/gt5_lapline.cpp#L90): "\<g if a ghost\>\<ms\>-\<when\>.lap": 0 = not a lap's file.
- [`keep(const Done& d)`](../../GT5/src/gt5_lapline.cpp#L99)
- [`keep_later(Done&& d)`](../../GT5/src/gt5_lapline.cpp#L142)
- [`between(const Sample& a, const Sample& b, double f)`](../../GT5/src/gt5_lapline.cpp#L148): ------------------------------------------------------------------ from one update to the next
- [`points(Lap& l, const Sample& a, const Sample& b, double end)`](../../GT5/src/gt5_lapline.cpp#L160): The points between two updates, up to `end` metres.
- [`flat(const float* a, const float* b)`](../../GT5/src/gt5_lapline.cpp#L171)
- [`Line::set(const float* p, const float* before, const float* after)`](../../GT5/src/gt5_lapline.cpp#L177)
- [`Line::past(const float* p)`](../../GT5/src/gt5_lapline.cpp#L185)
- [`Line::crossed(const float* a, const float* b)`](../../GT5/src/gt5_lapline.cpp#L187): Crossed between two updates: how far between them (0..1), or -1.
- [`to_the_line(const Line& line, const Sample& last, double speed, Sample* e)`](../../GT5/src/gt5_lapline.cpp#L209): The last update before the line, where nothing comes after it: the bit that was left, at the speed it had (m/s). false: it wasn't at the line.
- [`ghost_done(Ghost& g, const Sample& s, double f)`](../../GT5/src/gt5_lapline.cpp#L230): Over the line, `f` of the way from its last update to `s`.
- [`ghost(Ghost& g, const Gt5LapCar& c, const Gt5LapNow& n)`](../../GT5/src/gt5_lapline.cpp#L252)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_lapline.cpp#L294)
- [`gt5_lapline_wanted(void)`](../../GT5/src/gt5_lapline.cpp#L302)
- [`gt5_lapline_start(void)`](../../GT5/src/gt5_lapline.cpp#L304)
- [`gt5_lapline_update(const Gt5LapNow* now)`](../../GT5/src/gt5_lapline.cpp#L310)

## gt5_lapline.h

[GT5/src/gt5\_lapline.h](../../GT5/src/gt5_lapline.h), 35 lines, tried by [test\_lapline.cpp](../../GT5/linux/test_lapline.cpp)

gt5\_lapline.cpp: the line of every clean lap (GT5\_LAP\_LINES), for the launcher's lap comparison.

## gt5_menuclock.cpp

[GT5/src/gt5\_menuclock.cpp](../../GT5/src/gt5_menuclock.cpp), 524 lines, tried by [test\_menuclock.cpp](../../GT5/linux/test_menuclock.cpp)

The menus' own clock: nothing in GT5's menus depends on how many pictures are drawn a second. GT5\_MENU\_CLOCK=0: as the game has it (then the menus aren't drawn above 60 either).

GT5's races step by time already (gt5\_highfps.cpp), and so does most of its menus: the scripts wait for a time, the animations are given the time since the last picture. A few things count pictures instead, sixty to the second: on a PC that reaches 40 they are slow, at 120 they would run twice as fast. Here each of them gets the time or the number of beats (refreshes, 59.94 a second) that the picture covers. At 60 pictures a second that is one, and everything is what the game does by itself: the numbers in its code are its own then, and nothing is called more or less often.

Settings: `GT5_MENU_CLOCK`

In the log: `[menu-clock]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_menuclock.cpp#L148)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_menuclock.cpp#L154)
- [`rd64(uint32_t ea)`](../../GT5/src/gt5_menuclock.cpp#L159)
- [`bits(float f)`](../../GT5/src/gt5_menuclock.cpp#L160)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_menuclock.cpp#L166)
- [`wrf(uint32_t ea, double v)`](../../GT5/src/gt5_menuclock.cpp#L173)
- [`guest_ok(uint32_t ea, uint32_t len)`](../../GT5/src/gt5_menuclock.cpp#L174)
- [`run(int which, ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L186)
- [`Call::Call(const ppu_context* c)`](../../GT5/src/gt5_menuclock.cpp#L200)
- [`Call::put(ppu_context* c)`](../../GT5/src/gt5_menuclock.cpp#L205)
- [`times(int which, ppu_context* ctx, int n)`](../../GT5/src/gt5_menuclock.cpp#L212)
- [`wanted()`](../../GT5/src/gt5_menuclock.cpp#L225): GT5\_MENU\_CLOCK, live
- [`numbers(const gt5mc::Picture& p, bool on)`](../../GT5/src/gt5_menuclock.cpp#L244)
- [`say(const gt5mc::Picture& p)`](../../GT5/src/gt5_menuclock.cpp#L257): Now and then a line for the log, when pictures covered more than a beat.
- [`begin(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L273)
- [`end(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L297)
- [`one()`](../../GT5/src/gt5_menuclock.cpp#L303)
- [`lists(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L308): The update context's step: its two time steps have just been written, seconds and "refreshes a picture".
- [`room(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L317)
- [`car_read(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L339): A car's step is two calls, "read" and "step 1/60 s". The race's thread makes its own through here as they are.
- [`car_step(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L343)
- [`film_keeps(uint32_t film)`](../../GT5/src/gt5_menuclock.cpp#L366): The graphics card reads a picture's textures until the end of the NEXT picture: the game hands a picture's commands over at the start of the next one and waits for them at its end.
- [`film(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L381)
- [`card(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L395)
- [`chase(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L397)
- [`text(ppu_context* ctx)`](../../GT5/src/gt5_menuclock.cpp#L410): The cursor shows in 15 of 30 pictures. Its count goes on by one inside, and from 29 to 0; here by the beats. (The newer releases count only in the first of two passes over a picture: what hasn't gone on isn't touched.)
- [`loaded()`](../../GT5/src/gt5_menuclock.cpp#L426)
- [`own(uint32_t opd)`](../../GT5/src/gt5_menuclock.cpp#L458): A descriptor that only this class uses (a wrapper on a shared one would be called for other objects too).
- [`place(const Number& n, int column, uint32_t back)`](../../GT5/src/gt5_menuclock.cpp#L466): Where a number is in a release (a column of kNumbers), its code `back` bytes further back; 0 = isn't what it should be.
- [`gt5_menuclock_ready(const char** why)`](../../GT5/src/gt5_menuclock.cpp#L485): gt5\_highfps.cpp asks once at the start, whichever of the two comes first. 2: the menus can be drawn at any rate. 1: they can't, but their screens say when they are drawn (gt5\_highfps\_screen, gt5\_highfps\_menu\_end). 0
- [`gt5_menuclock_find(gt5_menuclock_places* out, const char** missing)`](../../GT5/src/gt5_menuclock.cpp#L497): Every place, or 0 and the name of the first one that isn't as expected. Reads the executable only.

## gt5_menuclock.h

[GT5/src/gt5\_menuclock.h](../../GT5/src/gt5_menuclock.h), 98 lines, tried by [test\_menuclock.cpp](../../GT5/linux/test_menuclock.cpp)

What GT5's menus count in pictures, made to count time (gt5\_menuclock.cpp): the arithmetic by itself, for GT5\\linux\\test\_menuclock.cpp.

The unit is the beat, one refresh of the PS3's screen (1/59.94 s): at 60 pictures a second every picture covers one.

- [`gt5mc::Clock::slow(uint64_t refreshes)`](../../GT5/src/gt5_menuclock.h#L24)
- [`gt5mc::Clock::fast(uint64_t refreshes, double beats)`](../../GT5/src/gt5_menuclock.h#L38): Above 60: the distance between this picture's start and the last one's, in beats.
- [`gt5mc::Clock::as_it_is(uint64_t refreshes)`](../../GT5/src/gt5_menuclock.h#L50): Loads run on faster beats (gt5\_loadwait.cpp): one step a picture, as the game has it.
- [`gt5mc::Clock::know(uint64_t refreshes)`](../../GT5/src/gt5_menuclock.h#L57)
- [`gt5mc::moves(const Picture& p)`](../../GT5/src/gt5_menuclock.h#L75): A spring made for 1/60 s is stepped that often and not more coarsely: longer steps could make it swing up.
- [`gt5mc::number(Kind kind, double v, const Picture& p, bool* at60 = nullptr)`](../../GT5/src/gt5_menuclock.h#L78): The number for this picture. At 60 a second (time 1) every one of them is the game's own; `at60` = it is that exactly.
- [`gt5mc::part_of(double v, const Picture& p, int n)`](../../GT5/src/gt5_menuclock.h#L92): The same for an easing whose part is a field of an object, stepped `n` times in this picture.

## gt5_menufill.cpp

[GT5/src/gt5\_menufill.cpp](../../GT5/src/gt5_menufill.cpp), 2300 lines, tried by [test\_menufill.cpp](../../GT5/linux/test_menufill.cpp)

The menus out to the edges of a picture wider than 16:9 (\[menufill\]). GT5\_MENU\_FILL=0: in the 16:9 middle, as the game has them. By Corrosion37 (pull request 227), who found what each menu is made of and where it should go; reworked for pictures above 60 a second, for being switched while the game runs, and for the other releases.

Settings: `GT5_MENU_FILL`, `GT5_SONG_CARD`

In the log: `[menufill]`, `[song]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_menufill.cpp#L78)
- [`bits(float f)`](../../GT5/src/gt5_menufill.cpp#L85)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_menufill.cpp#L92)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_menufill.cpp#L100)
- [`swap(uint32_t ea, float from, float to)`](../../GT5/src/gt5_menufill.cpp#L107): Puts `to` there if `from` still is (the game's scripts write from another thread).
- [`flags_or(uint32_t ea, uint32_t b)`](../../GT5/src/gt5_menufill.cpp#L113)
- [`flags_and(uint32_t ea, uint32_t b)`](../../GT5/src/gt5_menufill.cpp#L114)
- [`simm(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L116)
- [`wid_ok(uint32_t p)`](../../GT5/src/gt5_menufill.cpp#L119): A pointer to a widget: in the game's heap (what other kinds of widgets keep in the same places, floats for instance, isn't).
- [`run(ppu_context* ctx, Lifted fn)`](../../GT5/src/gt5_menufill.cpp#L121)
- [`now_ms()`](../../GT5/src/gt5_menufill.cpp#L131)
- [`kind_by_name(uint32_t vt)`](../../GT5/src/gt5_menufill.cpp#L156)
- [`kind(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L176)
- [`shown(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L185)
- [`holds(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L186)
- [`in_parts(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L187)
- [`Held::It::check()`](../../GT5/src/gt5_menufill.cpp#L198)
- [`Held::It::operator*()`](../../GT5/src/gt5_menufill.cpp#L199)
- [`Held::It::operator++()`](../../GT5/src/gt5_menufill.cpp#L200)
- [`Held::It::operator!=(End)`](../../GT5/src/gt5_menufill.cpp#L201)
- [`Held::begin()`](../../GT5/src/gt5_menufill.cpp#L203)
- [`Held::end()`](../../GT5/src/gt5_menufill.cpp#L209)
- [`first_in(uint32_t group)`](../../GT5/src/gt5_menufill.cpp#L213): The first thing in a group, 0 = nothing.
- [`box(uint32_t w, float gw = kWide, float gh = kHigh)`](../../GT5/src/gt5_menufill.cpp#L223): A widget's box in pixels; gw x gh: the size of the group it is in.
- [`near(float a, float b, float d = 2.0f)`](../../GT5/src/gt5_menufill.cpp#L235): (never with what isn't a number)
- [`is(const Box& b, float x, float y, float w, float h)`](../../GT5/src/gt5_menufill.cpp#L236)
- [`whole(const Box& b)`](../../GT5/src/gt5_menufill.cpp#L237): over all of the middle
- [`beyond()`](../../GT5/src/gt5_menufill.cpp#L276): How far the canvas goes on to each side of the 16:9 middle.
- [`place(uint32_t w, What f)`](../../GT5/src/gt5_menufill.cpp#L282)
- [`read(uint32_t w, What f)`](../../GT5/src/gt5_menufill.cpp#L296)
- [`is_ours(const Kept& k, float now)`](../../GT5/src/gt5_menufill.cpp#L299): Is `now` what was put there? An x comes back a little different when the game turned the box into other units and back.
- [`kept(uint32_t w, What f)`](../../GT5/src/gt5_menufill.cpp#L301)
- [`game(uint32_t w, What f)`](../../GT5/src/gt5_menufill.cpp#L315): What the game has there, whether it was changed here or not.
- [`ask(uint32_t w, What f)`](../../GT5/src/gt5_menufill.cpp#L322)
- [`want(uint32_t w, What f, float v, bool once = false)`](../../GT5/src/gt5_menufill.cpp#L346)
- [`shift(uint32_t w, float d)`](../../GT5/src/gt5_menufill.cpp#L355): Draws a widget and all it holds d further right.
- [`shift_buttons(uint32_t w, float d)`](../../GT5/src/gt5_menufill.cpp#L361)
- [`away(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L367): not to be seen (its visible flag is the game's)
- [`was_shifted(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L369)
- [`write(uint32_t w, What f, float from, float to)`](../../GT5/src/gt5_menufill.cpp#L371)
- [`still_here(const Kept& k)`](../../GT5/src/gt5_menufill.cpp#L385): Is it still a widget of this page?
- [`put_back(const Kept& k)`](../../GT5/src/gt5_menufill.cpp#L397)
- [`settle()`](../../GT5/src/gt5_menufill.cpp#L404): Writes what this drawing asked for, and gives back what it didn't.
- [`first_time(int what)`](../../GT5/src/gt5_menufill.cpp#L434): One line in the log for each thing seen.
- [`uncut(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L459)
- [`plain(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L467): the game doesn't size it
- [`wider(uint32_t w, float by, float round_x = 0.5f)`](../../GT5/src/gt5_menufill.cpp#L469)
- [`to_edges(uint32_t w, const Box& b)`](../../GT5/src/gt5_menufill.cpp#L476): Out to both edges of the picture, wherever it is in the middle (b: its box there).
- [`larger(uint32_t w, float by, float round_x, float round_y)`](../../GT5/src/gt5_menufill.cpp#L484): Larger both ways, so that what is in it keeps its shape.
- [`side_out(uint32_t w, int right, float wide)`](../../GT5/src/gt5_menufill.cpp#L493): A picture `wide` wide, out to the picture's edge on one side (1: the right one), its other end where it was.
- [`strips(uint32_t group, const Box& g, int depth)`](../../GT5/src/gt5_menufill.cpp#L502): The strips: a plain colour or a picture as wide as the middle and up to 400 high, in the page or in a group of it, but in nothing that scrolls.
- [`has(uint32_t group, Kind k, int depth, int* left)`](../../GT5/src/gt5_menufill.cpp#L581)
- [`page_picture()`](../../GT5/src/gt5_menufill.cpp#L588)
- [`shows_row(uint32_t w, const Box& g, int* left)`](../../GT5/src/gt5_menufill.cpp#L604): Is the status row all that `w`, a group over the whole middle, shows?
- [`status_row()`](../../GT5/src/gt5_menufill.cpp#L619): The status row at the top right of the menus (levels, credits, car, clock), to the right edge: the box it is in (24 further left in Seasonal Events).
- [`song_card()`](../../GT5/src/gt5_menufill.cpp#L632): \[song\] The card is on (GT5\_SONG\_CARD): only then the pages are looked through for the places it stands beside.
- [`big_over(uint32_t w, float o, int* left, int depth = 0, float y = 0.0f, float gw = kWide, ...)`](../../GT5/src/gt5_menufill.cpp#L652): w, in a group at y and gw x gh (many boxes are parts of their group's: the home button's picture is "1 x 1"), o solid.
- [`over_is(float o)`](../../GT5/src/gt5_menufill.cpp#L666)
- [`note_over()`](../../GT5/src/gt5_menufill.cpp#L673)
- [`note_since()`](../../GT5/src/gt5_menufill.cpp#L685): Called for every page. One that comes a second time since the row was drawn: a whole picture went by without the row.
- [`note_gauges()`](../../GT5/src/gt5_menufill.cpp#L699)
- [`note_replay()`](../../GT5/src/gt5_menufill.cpp#L726)
- [`loading_page(float* black)`](../../GT5/src/gt5_menufill.cpp#L759): The game's short loading picture between two menus: a page with little but its sign, 256 x 160 in the middle, on a black ground. black: how solid that is.
- [`note_row()`](../../GT5/src/gt5_menufill.cpp#L773)
- [`labels_wide()`](../../GT5/src/gt5_menufill.cpp#L830): A button's label may stand out at the edge as the button does.
- [`home_sides()`](../../GT5/src/gt5_menufill.cpp#L838): GT Life ("my home"): two columns on the left, 96 and 280 wide and as high as the picture.
- [`buttons_middle()`](../../GT5/src/gt5_menufill.cpp#L860): GT Life's buttons ("Select", "Back"): a box 90 high at the bottom, in the middle of what the columns leave free. With those out at the edge it goes to the middle of the picture.
- [`corners_out()`](../../GT5/src/gt5_menufill.cpp#L879): GT Auto: a picture in the top left corner and one in the bottom right, on the page itself.
- [`tabs_out(uint32_t group, float gw, float gh, int depth, int* left)`](../../GT5/src/gt5_menufill.cpp#L901): The choice of a course (Practice): a row of tabs as wide as the middle, with a picture before the first tab and one after the last that end at its edges. True
- [`series_page()`](../../GT5/src/gt5_menufill.cpp#L933): The choice of a series (A-Spec): a photo over the whole middle, then a group over it with the red panels
- [`special_event()`](../../GT5/src/gt5_menufill.cpp#L986): The special events: a backdrop made of two halves, and over it the chosen event's photo, over the whole middle; it fades in and out. It is enlarged both ways, like the series' photo (the heads are near its top).
- [`event_shade()`](../../GT5/src/gt5_menufill.cpp#L1000): An event's page (Sunday Cup): behind the races along the bottom lies a dark layer, not quite as wide as the middle, under a picture strip as high as it (a pattern, which goes out to the edges): the layer goes with it.
- [`before_race()`](../../GT5/src/gt5_menufill.cpp#L1022): Before a race: the course's map (768 x 432) and the texts about course and race on the left, the starting grid on the right, over the 3D picture. Arcade Mode's time trial and drift trial have the same with other groups
- [`own_x(uint32_t w, float gw)`](../../GT5/src/gt5_menufill.cpp#L1050): A replay: on the left the tyres' and the map's panels (444 wide), on the right the drivers' (444 wide too), along the top a row 120 high with position, lap and times, along the bottom one with buttons.
- [`replay_page()`](../../GT5/src/gt5_menufill.cpp#L1052)
- [`license_page()`](../../GT5/src/gt5_menufill.cpp#L1109): The licence tests: a book over the whole picture. A colour bar (121 wide, a black one 60 wide beside it) behind the photo on the left, and the shade behind the tests along the bottom (2457 wide), start at the middle's ...
- [`manual_page()`](../../GT5/src/gt5_menufill.cpp#L1152): The manual: a grey picture behind the whole page, and over it a light colour from the narrow column (home\_sides) to the middle's right end; the news have it from the second column on. Both go on to the edges
- [`sheet_ends()`](../../GT5/src/gt5_menufill.cpp#L1179): A car's settings: a sheet with its figures on the right (598 x 444), with the edges of the sheets underneath along its foot. These go on for up to 71 past the middle's end, where the page cuts them off
- [`settings_page()`](../../GT5/src/gt5_menufill.cpp#L1206): The same page of a car's settings as a whole: three boxes over each other, as wide as the middle. One is the ground
- [`custom_events()`](../../GT5/src/gt5_menufill.cpp#L1259): Arcade Mode's custom events (the Master Mod's My Game): a list of large cards, one in the middle and its neighbours beside it, over a row of small ones as wide as the middle.
- [`tabs_to_edges(uint32_t bar)`](../../GT5/src/gt5_menufill.cpp#L1279): Seasonal Events: a backdrop over the whole middle, over it the list of events (a box of cards 864 high as wide as the middle, a scroll bar with a tab at each end over it, the title in the top left corner), and the page ...
- [`seasonal_event(uint32_t page_of_it)`](../../GT5/src/gt5_menufill.cpp#L1289)
- [`seasonal_page()`](../../GT5/src/gt5_menufill.cpp#L1315)
- [`under_head(uint32_t w, float high)`](../../GT5/src/gt5_menufill.cpp#L1354): The windows a part is set up in (gears, suspension, power limiter ...), pages of their own over that one
- [`metal_wide(uint32_t metal, uint32_t tint)`](../../GT5/src/gt5_menufill.cpp#L1359): (larger both ways: its holes stay round, its top where it was)
- [`setup_window()`](../../GT5/src/gt5_menufill.cpp#L1364)
- [`settings_sheet()`](../../GT5/src/gt5_menufill.cpp#L1380): The settings sheet, a page of its own over that one: a metal ground from under the head to the bottom, with a tint, and on the right a sheet of paper with the parts fitted (648 x 824), which goes on past the middle's ...
- [`dealer_page()`](../../GT5/src/gt5_menufill.cpp#L1422): The dealerships: what stands on the left goes to the picture's left edge. The page's title; with one car shown its name and colour (a row 72 high) and the times of day (a list 516 wide)
- [`tuning_page()`](../../GT5/src/gt5_menufill.cpp#L1474): The Tuning Shop: a dark photo over the whole middle, coloured tabs (134 wide) and the title, upright, along the left end, thin marks in the four corners (100 x 540 each).
- [`arcade_page()`](../../GT5/src/gt5_menufill.cpp#L1517)
- [`arcade_backdrop()`](../../GT5/src/gt5_menufill.cpp#L1564): Is a whole picture all that this page holds, and is it drawn along with Arcade Mode's top?
- [`title_page()`](../../GT5/src/gt5_menufill.cpp#L1576): The title menu (the "5" with the copyright lines beside it, the modes to choose along the bottom): the "5" and the lines, in a group of their own
- [`panel_page()`](../../GT5/src/gt5_menufill.cpp#L1613): The pages behind GT Life's round buttons (My Drivers): over GT Life lies a box with a dark texture as a whole picture, a strip 108 high along the top and one 136 high along the bottom. True
- [`album_page()`](../../GT5/src/gt5_menufill.cpp#L1633): The photo album, one photo over the whole screen: the game fits it into the wide shape within a picture 1920 wide, so it has to be widened like the picture, from the first photo on.
- [`places_page()`](../../GT5/src/gt5_menufill.cpp#L1652): Photo Travel's list of places: a page of its own over the picture, with a box 520 x 816 (title, list, foot) and a dark shade 400 wide behind it. Both go to the left edge.
- [`between_screens()`](../../GT5/src/gt5_menufill.cpp#L1670): Photo Travel, from one screen to the next: a black layer and over it a picture, 2000 x 1080 (it can glide 80 to the left), in a group 2000 wide, which is in one that fades in and out. The picture is a photo
- [`photo_page()`](../../GT5/src/gt5_menufill.cpp#L1701): Photo Mode: a metal plate round the viewfinder, in four pictures: one on each side, as high as the picture, and two between them above and below.
- [`scene_narrow()`](../../GT5/src/gt5_menufill.cpp#L1774): Photo Mode's 3D picture. A 3D view's box is taken as parts of 1920, and those of the whole wide picture: it is drawn wider than its box, which is right where the camera is given the wide shape.
- [`framed_view()`](../../GT5/src/gt5_menufill.cpp#L1797): Speed Test: a frame, a whole picture with a hole, over a 3D view (1248 x 702 at the top left) that reaches the edge of a wide picture by itself. The frame is widened
- [`slid(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L1824): A panel the game slides off the 16:9 middle ("remove on-screen data") stops just beyond it, which a wide picture still shows once the page isn't cut
- [`label(uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L1838): A button's label (GT Life, a car's settings): a list with a bubble and an arrow of 28 x 28. Over a button out at the edge it is wholly beside the middle, and that is where the script put it (viewport)
- [`push_slid(uint32_t group, float gx, float gw, int depth, int64_t now, int* left)`](../../GT5/src/gt5_menufill.cpp#L1848)
- [`look(bool race)`](../../GT5/src/gt5_menufill.cpp#L1892): Looks a page through and asks for all it needs.
- [`put_aside(Aside* a, uint32_t w)`](../../GT5/src/gt5_menufill.cpp#L1944)
- [`bring_back(Aside* a)`](../../GT5/src/gt5_menufill.cpp#L1953)
- [`fill_sides(ppu_context* ctx, uint32_t page, uint32_t photo, Aside* behind)`](../../GT5/src/gt5_menufill.cpp#L1966)
- [`viewport(ppu_context* ctx)`](../../GT5/src/gt5_menufill.cpp#L2008): GT Life's label asks for the picture's place and size: r3 = where the answer goes, a script value that holds an object with x, y, width and height.
- [`find_native(const char* name)`](../../GT5/src/gt5_menufill.cpp#L2038): The descriptor of a script function by its name: where it is made known, r4 = the name, r5 = the descriptor.
- [`lifted(uint32_t code)`](../../GT5/src/gt5_menufill.cpp#L2070)
- [`log_cost(double us)`](../../GT5/src/gt5_menufill.cpp#L2080)
- [`refresh()`](../../GT5/src/gt5_menufill.cpp#L2108)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_menufill.cpp#L2117)
- [`song_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_menufill.cpp#L2119): \[song\] The card follows the menus' status row, the gauges and a replay's data at every shape of the picture.
- [`gt5_pre_menu_nav_cut(ppu_context* ctx)`](../../GT5/src/gt5_menufill.cpp#L2136): "Cut what may take the focus to this box" (wrap:menu\_nav\_cut in src/native/ppu\_natives.txt)
- [`gt5_hook_menu_nav_cut(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_menufill.cpp#L2156)
- [`gt5_menufill_found(void)`](../../GT5/src/gt5_menufill.cpp#L2159): 1: the menus of this executable can go out to the edges.
- [`gt5_menu_status_row(float* left, float* solid)`](../../GT5/src/gt5_menufill.cpp#L2163): \[song\] The menus' status row was drawn in the last moments: where it begins, in pixels of the 1080 high canvas from the middle of the picture, and how solid it is there (0 to 1), with what lies over it.
- [`gt5_race_gauges(void)`](../../GT5/src/gt5_menufill.cpp#L2173): \[song\] How solid the race display's gauges are (0 to 1); 1 where they were never found.
- [`gt5_replay_panel(float* right, float* solid)`](../../GT5/src/gt5_menufill.cpp#L2181): \[song\] A replay's data at the left is drawn: where it ends, in pixels of the 1080 high canvas from the middle of the picture, and how solid it is. (It may have slid out of the picture.)
- [`gt5_menu_loading(float* black)`](../../GT5/src/gt5_menufill.cpp#L2191): \[song\] The loading picture between two menus is on the screen; black: how solid its ground is (0 to 1).
- [`gt5_menufill_draw(ppu_context* ctx, bool race)`](../../GT5/src/gt5_menufill.cpp#L2199)
- [`gt5_menufill_start(const Gt5MenuFillWidget* w, void (*draw)(ppu_context*), void (*wrap)(void), ...)`](../../GT5/src/gt5_menufill.cpp#L2269)

## gt5_menufill.h

[GT5/src/gt5\_menufill.h](../../GT5/src/gt5_menufill.h), 25 lines, tried by [test\_menufill.cpp](../../GT5/linux/test_menufill.cpp)

Between gt5\_hud.cpp, which finds the drawing of a page and the widgets' fields, and gt5\_menufill.cpp, which takes the menus out to the edges of a picture wider than 16:9.

## gt5_moments.h

[GT5/src/gt5\_moments.h](../../GT5/src/gt5_moments.h), 301 lines, tried by [test\_moments.cpp](../../GT5/linux/test_moments.cpp)

Which moments of a race are worth a clip (GT5\_HIGHLIGHTS). Only the rules: no game, no video (linux/test\_moments.cpp builds it alone). The game's side is gt5\_highlights.cpp.

overtake a car that was ahead for a while stays behind (gt5\_passcard.h's rule) fight a car within nine metres for six seconds contact the car's speed changes faster than tyres can do it: another car close by, or a wall corner the race's fastest: the highest lowest speed in a bend taken with 0.8 g and more finish the line, and the eight seconds before it

Every time here is the recording's own (seconds): what the in-game menu holds up isn't in it. Moments that touch become one clip, named after the best of them.

- [`moments::kind_name(int k)`](../../GT5/src/gt5_moments.h#L25)
- [`moments::Watch::state()`](../../GT5/src/gt5_moments.h#L67)
- [`moments::Watch::restarted()`](../../GT5/src/gt5_moments.h#L68): the race before this one was begun again (true for one feed)
- [`moments::Watch::pending()`](../../GT5/src/gt5_moments.h#L69): a clip whose end hasn't come yet
- [`moments::Watch::length()`](../../GT5/src/gt5_moments.h#L70)
- [`moments::Watch::another(const Now& n)`](../../GT5/src/gt5_moments.h#L72): Over, and the car's laps are those of a race that has begun since.
- [`moments::Watch::feed(const Now& n, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L75): One update of the player's car in a race against others. Clips that are complete go into out.
- [`moments::Watch::tick(double t, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L115): Also without news from the car: clips whose time has come.
- [`moments::Watch::stop_here(std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L121): No more pictures from here on (another recording begins): what is being put together ends now.
- [`moments::Watch::gone(std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L127): The race is gone (a menu, the replay). On its last lap near the end, it was finished: the game's word for it never came.
- [`moments::Watch::broken(double a, double b, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L160)
- [`moments::Watch::add(Clip c, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L168)
- [`moments::Watch::overtake(const Now& n, bool end, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L194)
- [`moments::Watch::fight(const Now& n, bool end, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L202)
- [`moments::Watch::contact(const Now& n, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L225)
- [`moments::Watch::corner(const Now& n, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L246)
- [`moments::Watch::finish(uint32_t total_ms, double t, std::vector<Clip>& out)`](../../GT5/src/gt5_moments.h#L269): The game says "finished" with the results, some seconds after the line. The line: where the last lap began and what it took.
- [`moments::place_for(const Clip* kept, int n, const Clip& c)`](../../GT5/src/gt5_moments.h#L284): Where c would go among n kept clips: an index to replace, n = one more, -1 = nowhere.
- [`moments::twice(const Clip& corner, const Clip& other)`](../../GT5/src/gt5_moments.h#L294): The same scene twice: the corner clip goes when more than half of it is in another.

## gt5_names.cpp

[GT5/src/gt5\_names.cpp](../../GT5/src/gt5_names.cpp), 225 lines

See gt5\_names.h. Nothing is kept in memory, so it costs nothing until a line is written.

- [`sorted(const uint64_t* at, int n)`](../../GT5/src/gt5_names.cpp#L22)
- [`program_in(const char* s, size_t len, char* out)`](../../GT5/src/gt5_names.cpp#L30): "gt5\_w018CAD00\_spu\_func\_0000CD30", "native\_w018CAD00.c.obj", "native\_cad00.c": the SPU program's name in it.
- [`plain(const char* s, size_t len, char* out)`](../../GT5/src/gt5_names.cpp#L48): "?name@@YAXXZ" and "\_ZN4spam4nameEv": the name part; anything else as it is.
- [`with_file(const char* file, char* out)`](../../GT5/src/gt5_names.cpp#L77): The native SPU functions (src/native/wgen\_\<program\>.c) have the same names in every program: "w018CAD00:wg\_04030".
- [`offer(uint64_t a, const char* s, size_t len, const char* file, int n, char (*out)[64], ...)`](../../GT5/src/gt5_names.cpp#L87): The first address from a on; the ones after it take over what it has at the end.
- [`gt5_names(const uint64_t* at, int n, char (*out)[64], char (*program)[12], uint64_t* start)`](../../GT5/src/gt5_names.cpp#L101)
- [`gt5_names(const uint64_t*, int n, char (*out)[64], char (*program)[12], uint64_t*)`](../../GT5/src/gt5_names.cpp#L219)

## gt5_names.h

[GT5/src/gt5\_names.h](../../GT5/src/gt5_names.h), 12 lines

Names of this program's own functions, for the log.

## gt5_passcard.cpp

[GT5/src/gt5\_passcard.cpp](../../GT5/src/gt5_passcard.cpp), 450 lines, tried by [test\_passcard.cpp](../../GT5/linux/test_passcard.cpp)

The car the player has just overtaken: its maker and name on a small card for four seconds (Giovana 575).

GT5\_HUD\_OVERTAKE=1 (off by default), from the next race: the names are read as the cars enter a race, so nothing is looked up while driving.

Settings: `GT5_CLASSES`, `GT5_HUD_NAMES`, `GT5_HUD_OVERTAKE`

In the log: `[passcard]`

- [`now_s()`](../../GT5/src/gt5_passcard.cpp#L90)
- [`bl_target(uint32_t ea)`](../../GT5/src/gt5_passcard.cpp#L98)
- [`registered(uint32_t ea)`](../../GT5/src/gt5_passcard.cpp#L105)
- [`find_name(uint32_t text)`](../../GT5/src/gt5_passcard.cpp#L112): 0x70: the full name, 0x78: the short one
- [`find_maker()`](../../GT5/src/gt5_passcard.cpp#L136)
- [`toc_of(uint32_t f, bool* stub)`](../../GT5/src/gt5_passcard.cpp#L155): The TOC a function runs with, from the stub others reach it through: std r2,40(r1) ; addis r2,r2,X ; addi r2,r2,Y ; b f. The one TOC of this executable that is (another one) + X \* 65536 + Y. 0 with \*stub false
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_passcard.cpp#L178)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_passcard.cpp#L185)
- [`ask(ppu_context* ctx, uint64_t number)`](../../GT5/src/gt5_passcard.cpp#L192): The game's answers for one car, on the game's thread, in a frame of our own under the caller's.
- [`put_up(const Car& c, int place, double t)`](../../GT5/src/gt5_passcard.cpp#L231): under s\_mx
- [`column()`](../../GT5/src/gt5_passcard.cpp#L240): \[classes\] "A: " before it
- [`places(const std::string& s, size_t upto = std::string::npos)`](../../GT5/src/gt5_passcard.cpp#L241)
- [`fitted(std::string s)`](../../GT5/src/gt5_passcard.cpp#L250)
- [`briefs(const uint64_t* car, int n)`](../../GT5/src/gt5_passcard.cpp#L269)
- [`read_rows(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_passcard.cpp#L288)
- [`read_setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_passcard.cpp#L293)
- [`gt5_passcard_start(void)`](../../GT5/src/gt5_passcard.cpp#L303): Called by gt5\_telemetry.cpp when the game is loaded, after it has looked for the race's order.
- [`gt5_passcard_race_enter(ppu_context* ctx, uint32_t organizer)`](../../GT5/src/gt5_passcard.cpp#L337): gt5\_racecars.cpp's gt5\_hook\_race\_enter: a car has entered a race (r3 was the Organizer). Its name, and those of any car entered before that isn't known yet. ctx is as the game's function left it; the result in r3 stays.
- [`gt5_passcard_rows(void)`](../../GT5/src/gt5_passcard.cpp#L367): The running order names the cars: is it wanted, can it be had, and the name for a row (32 bytes; false: the driver's stays).
- [`gt5_passcard_rows_found(void)`](../../GT5/src/gt5_passcard.cpp#L368)
- [`gt5_passcard_name(uint32_t slot, char out[32])`](../../GT5/src/gt5_passcard.cpp#L369)
- [`gt5_passcard_row(uint32_t slot, char out[32])`](../../GT5/src/gt5_passcard.cpp#L383)
- [`gt5_pre_row_name(ppu_context* ctx)`](../../GT5/src/gt5_passcard.cpp#L395): The race display's state is given a car's driver's name: r3 the state, r4 the car, r5 the name. 1: written here.
- [`gt5_hook_row_name(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_passcard.cpp#L405)
- [`gt5_passcard_found(void)`](../../GT5/src/gt5_passcard.cpp#L407)
- [`gt5_passcard_wanted(void)`](../../GT5/src/gt5_passcard.cpp#L408)
- [`gt5_passcard_beyond_latin(void)`](../../GT5/src/gt5_passcard.cpp#L409)
- [`gt5_passcard_update(double t, const int* order, int n, int me, const float* away_m, const uint64_t* car)`](../../GT5/src/gt5_passcard.cpp#L411)
- [`gt5_passcard_read(Gt5PassCard* out)`](../../GT5/src/gt5_passcard.cpp#L428)

## gt5_passcard.h

[GT5/src/gt5\_passcard.h](../../GT5/src/gt5_passcard.h), 115 lines, tried by [test\_passcard.cpp](../../GT5/linux/test_passcard.cpp)

GT5\_HUD\_OVERTAKE: when the player overtakes a car, its maker and name for a few seconds. Here: when a change of places counts as an overtake (Rule, no game needed: linux/test\_passcard.cpp) and the makers' names. The game's side is gt5\_passcard.cpp, the drawing gt5\_menu\_ui.cpp.

- [`passcard::Rule::reset(int count, int mine)`](../../GT5/src/gt5_passcard.h#L44)
- [`passcard::Rule::feed(double t, const int* order, int count, int mine, const float* away_m)`](../../GT5/src/gt5_passcard.h#L50): The entry the player has overtaken now, or -1. One a call: two at once come one after the other.
- [`passcard::maker_name(int id)`](../../GT5/src/gt5_passcard.h#L89): The makers by the game's own numbers (its list of tuners, the same in all five releases: wip\_v0102\\deck1221\\w50\\passcard\_static.py), written as people write them. "" none.
- [`passcard::beyond_latin(const char* s)`](../../GT5/src/gt5_passcard.h#L106): Letters the menu's own font may not have (it has Latin): any character from U+0250 on.

## gt5_units.cpp

[GT5/src/gt5\_units.cpp](../../GT5/src/gt5_units.cpp), 395 lines

Speed, power and torque in the unit the player picks.

GT5\_UNIT\_SPEED kmh, mph unset = the game's choice (its Options \> Units) GT5\_UNIT\_POWER hp, ps, cv, ch, kw unset = the game's choice GT5\_UNIT\_TORQUE ftlb, kgfm, nm unset = the game's choice All follow the settings registry, so the in-game menu changes them while the game runs (a page that is already open keeps its text until it is opened again). Unset, nothing here touches the game.

Settings: `GT5_UNIT_POWER`, `GT5_UNIT_SPEED`, `GT5_UNIT_TORQUE`

In the log: `[units]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_units.cpp#L64)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_units.cpp#L71)
- [`simm(uint32_t w)`](../../GT5/src/gt5_units.cpp#L77)
- [`lifted(uint32_t code)`](../../GT5/src/gt5_units.cpp#L79)
- [`run(ppu_context* ctx, Lifted fn)`](../../GT5/src/gt5_units.cpp#L86)
- [`power_name(uint32_t code)`](../../GT5/src/gt5_units.cpp#L145)
- [`torque_name(uint32_t code)`](../../GT5/src/gt5_units.cpp#L146)
- [`name_units()`](../../GT5/src/gt5_units.cpp#L148): under s\_mu
- [`take_back()`](../../GT5/src/gt5_units.cpp#L156): under s\_mu (a value that is no longer the player's was put there by the game: it stays)
- [`put()`](../../GT5/src/gt5_units.cpp#L165): under s\_mu, after take\_back
- [`run_units(ppu_context* ctx, Lifted game)`](../../GT5/src/gt5_units.cpp#L193): The game's function, with the game's own units in the object, then the player's.
- [`set_system(ppu_context* ctx)`](../../GT5/src/gt5_units.cpp#L206)
- [`set_distance(ppu_context* ctx)`](../../GT5/src/gt5_units.cpp#L207)
- [`refresh(bool at_start)`](../../GT5/src/gt5_units.cpp#L209)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_units.cpp#L241)
- [`is_text(uint32_t ea, const char* text, const char* start =)`](../../GT5/src/gt5_units.cpp#L245)
- [`find_list(const char* const* text, int n, const char* start =)`](../../GT5/src/gt5_units.cpp#L253): The one list in the game's data whose words point at these texts.
- [`held(uint32_t ea, uint32_t reg, uint32_t toc, int back)`](../../GT5/src/gt5_units.cpp#L268): What a register holds before ea, looking a few instructions back: lis / addi, or a load from the TOC.
- [`object_in(uint32_t opd)`](../../GT5/src/gt5_units.cpp#L285): The object, from SetUnitOfVelocity: it asks its argument for a number (a virtual call, bctrl) and stores it, the distance's code, at +4.
- [`calls_with(uint32_t opd, uint32_t object)`](../../GT5/src/gt5_units.cpp#L303): SetUnitSystemByLanguage calls the object's own function: r3 = the object.
- [`find_calls(uint32_t from, uint32_t toc)`](../../GT5/src/gt5_units.cpp#L313): The script functions are registered one after the other: r4 = the name, r5 = the descriptor, then a call. The registers are followed from one of the two names to the other.
- [`find_object()`](../../GT5/src/gt5_units.cpp#L338)
- [`find_units()`](../../GT5/src/gt5_units.cpp#L358)
- [`units_loaded()`](../../GT5/src/gt5_units.cpp#L369)
- [`gt5_units_found(void)`](../../GT5/src/gt5_units.cpp#L383): Whether this executable has what the three settings need (gt5\_features.cpp, the F1 menu).
- [`gt5_units_own(int* speed, int* power)`](../../GT5/src/gt5_units.cpp#L385): The game's own speed (0 km/h, 1 mph) and power (0 PS, 1 hp, 2 kW), under what the player picked; 0 = it has none yet.

## gt5_binds.c

[GT5/src/menu/gt5\_binds.c](../../GT5/src/menu/gt5_binds.c), 390 lines

PS3\_KEYS, PS3\_WHEEL\_BUTTONS and PS3\_WHEEL\_PEDALS as text (see gt5\_binds.h).

The keyboard half follows the launcher's KeyBinds class (app/KeyBinds.cs) and the names cellPad.c's kb\_vk takes; the wheel half follows wheel\_host\_win.c's build\_map. UTF-8.

- [`ieq(const char* a, const char* b)`](../../GT5/src/menu/gt5_binds.c#L14)
- [`gt5_kb_button(int b)`](../../GT5/src/menu/gt5_binds.c#L75)
- [`gt5_kb_action_label(int b, int zh)`](../../GT5/src/menu/gt5_binds.c#L76)
- [`gt5_kb_button_label(int b, int zh)`](../../GT5/src/menu/gt5_binds.c#L81)
- [`made_name(int kind, int n)`](../../GT5/src/menu/gt5_binds.c#L88): Made names live here so a returned pointer stays good.
- [`gt5_kb_canon(const char* name)`](../../GT5/src/menu/gt5_binds.c#L106)
- [`gt5_kb_vk(const char* name)`](../../GT5/src/menu/gt5_binds.c#L126)
- [`gt5_kb_key_from_vk(int vk, long long lparam)`](../../GT5/src/menu/gt5_binds.c#L137)
- [`gt5_kb_pretty(const char* k)`](../../GT5/src/menu/gt5_binds.c#L152)
- [`gt5_kb_count(const gt5_keymap* m, int b)`](../../GT5/src/menu/gt5_binds.c#L164)
- [`kb_has(const gt5_keymap* m, int b, const char* key)`](../../GT5/src/menu/gt5_binds.c#L170)
- [`kb_remove(gt5_keymap* m, int b, const char* key)`](../../GT5/src/menu/gt5_binds.c#L175)
- [`kb_add(gt5_keymap* m, int b, const char* key)`](../../GT5/src/menu/gt5_binds.c#L184)
- [`gt5_kb_clear(gt5_keymap* m, int b)`](../../GT5/src/menu/gt5_binds.c#L190)
- [`gt5_kb_defaults(gt5_keymap* m)`](../../GT5/src/menu/gt5_binds.c#L192)
- [`gt5_kb_parse(const char* s, gt5_keymap* m)`](../../GT5/src/menu/gt5_binds.c#L198)
- [`gt5_kb_format(const gt5_keymap* m, char* buf, size_t cap)`](../../GT5/src/menu/gt5_binds.c#L244)
- [`gt5_kb_bind(gt5_keymap* m, int b, const char* key, int add)`](../../GT5/src/menu/gt5_binds.c#L264)
- [`gt5_wheel_button(int i)`](../../GT5/src/menu/gt5_binds.c#L301)
- [`gt5_wheel_button_label(int i, int zh)`](../../GT5/src/menu/gt5_binds.c#L302)
- [`gt5_wheel_axis(int a)`](../../GT5/src/menu/gt5_binds.c#L307)
- [`gt5_wheel_pedal_label(int p, int zh)`](../../GT5/src/menu/gt5_binds.c#L308)
- [`gt5_wheel_parse(const char* buttons, const char* pedals, gt5_wheelmap* m)`](../../GT5/src/menu/gt5_binds.c#L314)
- [`gt5_wheel_format_buttons(const gt5_wheelmap* m, char* buf, size_t cap)`](../../GT5/src/menu/gt5_binds.c#L358)
- [`gt5_wheel_format_pedals(const gt5_wheelmap* m, char* buf, size_t cap)`](../../GT5/src/menu/gt5_binds.c#L374)

## gt5_binds.h

[GT5/src/menu/gt5\_binds.h](../../GT5/src/menu/gt5_binds.h), 82 lines

gt5\_binds - the text of the key and wheel maps, for the menu's "press a button to bind" screens.

PS3\_KEYS "button:key\[/key...\]" pairs split by commas, as cellPad.c (kb\_init) reads it and the launcher's KeyBinds class writes it: only the buttons that differ from the defaults are written, so with nothing changed it stays empty. PS3\_WHEEL\_BUTTONS "name=N" pairs split by commas, N the wheel's button counted from 1 (0 = none), as wheel\_host\_win.c (build\_map) reads it. PS3\_WHEEL\_PEDALS "throttle=AXIS,brake=AXIS,clutch=AXIS", AXIS one of X Y Z RX RY RZ S0 S1 or none, with "inv" after it for a pedal that reads backwards.

Plain C, no dependencies. Key names are the game's own spellings.

## gt5_camera_path.cpp

[GT5/src/menu/gt5\_camera\_path.cpp](../../GT5/src/menu/gt5_camera_path.cpp), 266 lines

A camera path for the free camera, a small replay director (asked for on 17 Dec 2026). UTF-8.

The player, in the free camera (F6): K adds the camera's place (and its turn and zoom) to the path, Shift+K adds a point the path cuts to instead of moving there, Backspace takes the last point away again and Shift+Backspace starts a new path (the old one is kept as a file of its own). L plays the path from its start, or stops it; Shift+L plays it and records it with the video recorder (F10's, gt5\_rec\_dx12.cpp), which stops at the path's end. While a path plays the camera follows it and the keys that fly it wait.

Settings: `GT5_CAMERA_PATH`, `GT5_CAMERA_PATH_SECS`

In the log: `[campath]`

- [`gt5m::wide(const char* s)`](../../GT5/src/menu/gt5_camera_path.cpp#L66)
- [`gt5m::narrow(const std::wstring& w)`](../../GT5/src/menu/gt5_camera_path.cpp#L75)
- [`gt5m::say(const char* en, const char* zh, const char* more)`](../../GT5/src/menu/gt5_camera_path.cpp#L84)
- [`gt5m::drive(double now, double pose[7])`](../../GT5/src/menu/gt5_camera_path.cpp#L93): The free camera asks once a frame (its thread, under its own lock: nothing here calls back into it).
- [`gt5m::save_path()`](../../GT5/src/menu/gt5_camera_path.cpp#L107): under c.lk
- [`gt5m::follow_setting()`](../../GT5/src/menu/gt5_camera_path.cpp#L120): GT5\_CAMERA\_PATH read; a new name loads its file (window or render thread).
- [`gt5m::hook()`](../../GT5/src/menu/gt5_camera_path.cpp#L154)
- [`gt5m::campath_key(unsigned vk, bool repeat, bool shift)`](../../GT5/src/menu/gt5_camera_path.cpp#L163)
- [`gt5m::campath_frame()`](../../GT5/src/menu/gt5_camera_path.cpp#L250)

## gt5_camera_path.h

[GT5/src/menu/gt5\_camera\_path.h](../../GT5/src/menu/gt5_camera_path.h), 183 lines

A camera path for the free camera: points the player set, and where the camera is between them at any moment. Nothing of Windows or the game here (gt5\_camera\_path.cpp plays it; a small test program checks this part, wants1217\\wphoto\\tools).

- [`gt5campath::clampd(double v, double lo, double hi)`](../../GT5/src/menu/gt5_camera_path.h#L37)
- [`gt5campath::near_angle(double a, double b)`](../../GT5/src/menu/gt5_camera_path.h#L41): The angle b moved by whole turns to within half a turn of a. \[hunt\] In one step: a file's angle may be up to 1e7 degrees (parse takes that), and a turn at a time was some 30000 steps for each point of it, every frame.
- [`gt5campath::Path::length()`](../../GT5/src/menu/gt5_camera_path.h#L51): The whole path's length in seconds.
- [`gt5campath::Path::at(double t, double out[7])`](../../GT5/src/menu/gt5_camera_path.h#L59): Where the camera is t seconds after the start (clamped to the path). false: no points.
- [`gt5campath::Path::text()`](../../GT5/src/menu/gt5_camera_path.h#L85): The text of the file.
- [`gt5campath::Path::parse(const char* text, int* bad = nullptr)`](../../GT5/src/menu/gt5_camera_path.h#L100): Read from the text of a file. Lines it can't read are skipped (count in \*bad). false: no point at all.
- [`gt5campath::Path::copy(const double* a, double* out)`](../../GT5/src/menu/gt5_camera_path.h#L137)
- [`gt5campath::Path::values(size_t a, size_t b, std::vector<double>* v)`](../../GT5/src/menu/gt5_camera_path.h#L141): The values of one point as the curve uses them: angles unwrapped against the point before, zoom as a log.
- [`gt5campath::Path::part(size_t a, size_t b, double t0, double t, double out[7])`](../../GT5/src/menu/gt5_camera_path.h#L156): Points a..b (no cut between them), the first at time t0: the camera at time t.

## gt5_cover.cpp

[GT5/src/menu/gt5\_cover.cpp](../../GT5/src/menu/gt5_cover.cpp), 220 lines, tried by [test\_cover.cpp](../../GT5/linux/test_cover.cpp)

The picture on the launcher's first page (gt5\_cover.h).

After some seconds of a replay (the demo before the title is one), of the pages before and after a race or of Photo Mode the renderer is asked for a picture. Never in a race the player drives: the mirror is in the 3D picture, and it stayed for all who watch no replays (\#229). Which of the two it is the renderer tells: the game puts a picture on those pages together in several steps (libs/video/rsx\_picture\_steps.h), a driven race's in one. It comes on one of the renderer's threads, which only copies it; making it smaller, looking at it and writing it happen on a thread of the lowest priority. A picture that is dark or nearly all one colour (a tunnel, a fade) isn't kept and the last one stays: another try half a minute later. After one that is kept the next comes five minutes later at the earliest; twelve tries a session.

In the log: `[cover]`

- [`gt5m::smaller(const std::vector<uint8_t>& rgba, unsigned w, unsigned h, float shape, Picture* out)`](../../GT5/src/menu/gt5_cover.cpp#L52): The mean of the pixels each new one covers, by their shares; rows of red, green, blue, unused come in.
- [`gt5m::worth_it(const Picture& p, double* light, double* spread)`](../../GT5/src/menu/gt5_cover.cpp#L99): Light enough, and not one plain surface.
- [`gt5m::write_jpeg(const wchar_t* file, const Picture& p)`](../../GT5/src/menu/gt5_cover.cpp#L112)
- [`gt5m::work(std::vector<uint8_t> rgba, unsigned w, unsigned h, float shape)`](../../GT5/src/menu/gt5_cover.cpp#L145)
- [`gt5m::take(const unsigned char* rgba, unsigned w, unsigned h, unsigned pitch, unsigned frame_w, ...)`](../../GT5/src/menu/gt5_cover.cpp#L164): On a renderer's thread.
- [`gt5m::cover_frame(bool free, bool photo)`](../../GT5/src/menu/gt5_cover.cpp#L180)
- [`gt5m::cover_frame(bool, bool)`](../../GT5/src/menu/gt5_cover.cpp#L217)

## gt5_cover.h

[GT5/src/menu/gt5\_cover.h](../../GT5/src/menu/gt5_cover.h), 12 lines, tried by [test\_cover.cpp](../../GT5/linux/test_cover.cpp)

The picture on the launcher's first page: out of a replay, the pages before and after a race, the demo before the title or Photo Mode, a new one every five minutes at most; the game's own 3D picture without its display (runtime/libs/video/rsx\_cover.h), 1600 wide, as scratch\\launcher.jpg.

## gt5_drift.h

[GT5/src/menu/gt5\_drift.h](../../GT5/src/menu/gt5_drift.h), 90 lines

The drift display's arithmetic (GT5\_HUD\_DRIFT, drawn by gt5\_drift\_ui.cpp): the angle between where the player's car points and where it goes, and the port's own drift points. No game reading and no drawing here, so tools\\drift\_test.cpp checks it on its own. Job wlook, item 42 of the 17 Dec list.

- [`gt5drift::angle_deg(const float v[2], const float f[2], const float r[2])`](../../GT5/src/menu/gt5_drift.h#L27): The drift angle in degrees, -180..180: + = the car moves to the right of where it points. v: the car's velocity over the ground (world x, y), f and r: its front and its right (unit, level, the same frame). 0 below 1 m/s.
- [`gt5drift::times(const Score& s)`](../../GT5/src/menu/gt5_drift.h#L47)
- [`gt5drift::step(Score& s, float angle, float speed, float dt, double now)`](../../GT5/src/menu/gt5_drift.h#L50): One step: the angle in degrees (-180..180), speed in m/s, dt seconds since the last step, now in seconds.

## gt5_drift_ui.cpp

[GT5/src/menu/gt5\_drift\_ui.cpp](../../GT5/src/menu/gt5_drift_ui.cpp), 251 lines

The drift display (GT5\_HUD\_DRIFT): the drift angle and the port's own drift points, over the game while the player drives, beside the mirror (a piece of the HUD layout: "drift"). Off unless switched on; not drawn with the HUD hidden or the menu open. While nothing drifts it stands back.

The best run of every track is kept in laps\\drift.txt (from the GT5 folder), one line a track: its number and the points. The launcher shows them (Live.cs).

Settings: `GT5_HUD_DRIFT`

In the log: `[drift]`

- [`gt5m::DS(float v)`](../../GT5/src/menu/gt5_drift_ui.cpp#L42)
- [`gt5m::DT(const char* en, const char* zh)`](../../GT5/src/menu/gt5_drift_ui.cpp#L45): As gt5\_menu\_ui.cpp's T(): Chinese, or the English looked up in the language's table (GT5/lang/\<code\>.txt).
- [`gt5m::bests_read()`](../../GT5/src/menu/gt5_drift_ui.cpp#L82)
- [`gt5m::bests_write()`](../../GT5/src/menu/gt5_drift_ui.cpp#L94): Written beside it first: a full disk or a stop in the middle leaves the old one.
- [`gt5m::track(double now)`](../../GT5/src/menu/gt5_drift_ui.cpp#L105): The best run belongs to the track; on one that isn't known it is this drive's.
- [`gt5m::refresh()`](../../GT5/src/menu/gt5_drift_ui.cpp#L118)
- [`gt5m::points_text(char* out, size_t n, float v)`](../../GT5/src/menu/gt5_drift_ui.cpp#L132): "12 345": the points with a thin gap every three digits, no decimals.
- [`gt5m::drift_hud_on()`](../../GT5/src/menu/gt5_drift_ui.cpp#L147)
- [`gt5m::ui_build_drift()`](../../GT5/src/menu/gt5_drift_ui.cpp#L153)

## gt5_ghostrace_ui.cpp

[GT5/src/menu/gt5\_ghostrace\_ui.cpp](../../GT5/src/menu/gt5_ghostrace_ui.cpp), 231 lines

"Race the ghosts" (GT5\_GHOST\_RACE): the ghost laps' cars over the finished picture, each with its name and how far it is ahead or behind, and a short table of all of them. What is where: gt5\_ghostrace.cpp.

A ghost is a plain see-through car in a colour of its own (gt5\_ghostlap.h, shape): the game's car models aren't used. It fades where it would cover the player's car, and with the distance: nothing hides it behind a hill. Not drawn with the HUD hidden or the menu open. Only the table is drawn while the picture's camera isn't known or isn't for the whole screen (two players: each has half of it).

In the log: `[ghosts]`

- [`gt5m::GS(float v)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L22)
- [`gt5m::smooth(float x, float from, float to)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L23)
- [`gt5m::colour(int n, float light, float a)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L27)
- [`gt5m::gap_text(char* o, size_t n, double s)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L34)
- [`gt5m::lap_text(char* o, size_t n, double ms, int tenths)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L35)
- [`gt5m::piece(const Pen& e, const double (*v)[3], int n, ImVec2* p, int* pn, float* up)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L45)
- [`gt5m::car(ImDrawList* dl, const gt5ghost::Camera& cam, const Gt5GhostCar& g, float W, float H, ...)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L78): One ghost's car. a: how strong. \*top: the middle of its roof on the screen; false: not in front of the eye.
- [`gt5m::cut_name(char* o, size_t n, const char* name, float width)`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L127): The longest beginning of a name that fits.
- [`gt5m::ui_build_ghosts()`](../../GT5/src/menu/gt5_ghostrace_ui.cpp#L136)

## gt5_hud_edit_ui.h

[GT5/src/menu/gt5\_hud\_edit\_ui.h](../../GT5/src/menu/gt5_hud_edit_ui.h), 685 lines

The race display as the player places it, on the menu's side (included by gt5\_menu\_ui.cpp after its own helpers, in namespace gt5m; UTF-8): - the port's own pieces (pedals, lap time difference, radar, sector times, fuel per lap) where the layout puts them, at its size and opacity, or left out (port\_place, PortFade); - sector times and fuel per lap (ui\_build\_laps), worked out from gt5\_telemetry.cpp's lap distance, lap times and fuel; - "Move HUD parts" (SUB\_HUD): an outline over the picture for every piece, the picked one in red, and a small list beside it. GT5's own pieces are moved by gt5\_hud.cpp when the race display updates; the outlines are where they will be (read off a 16:9 picture, so about): GT5's pause screen, which the menu opens in a race, may hide the display itself meanwhile.

Settings: `GT5_HUD_RADAR`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_X`, `GT5_HUD_RADAR_Y`, `GT5_HUD_WIDE`

- [`hud_u()`](../../GT5/src/menu/gt5_hud_edit_ui.h#L21): Window pixels a point of the game's 1080-high canvas is.
- [`port_place(const char* key)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L23)
- [`PortFade::PortFade(ImDrawList* d, float alpha)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L43)
- [`PortFade::~PortFade()`](../../GT5/src/menu/gt5_hud_edit_ui.h#L44)
- [`wide_shift()`](../../GT5/src/menu/gt5_hud_edit_ui.h#L55)
- [`kept_on(float x, float y, float w, float h, float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L66): The boxes the port's pieces take (window pixels), as they are drawn. pedals: bottom right; delta: top centre, under the lap time; drift: beside the mirror; sectors and fuel: bottom left, above GT5's digital row.
- [`inputs_box(const PortPlace& p, float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L71)
- [`delta_px(const PortPlace& p)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L77)
- [`delta_box(const PortPlace& p, float W, float H, const char* text)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L78)
- [`drift_box_at(const PortPlace& p, float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L87): The drift display: beside the mirror, on the right, where it hides nothing of the road.
- [`laps_px(const PortPlace& p)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L92)
- [`laps_box(const PortPlace& p, float W, float H, const char* sample, bool low)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L95): low: the lower of the two lines at the left, just above GT5's digital row; the other one above it.
- [`tread_box(const PortPlace& p, float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L106): The tyres of GT5\_TYRES: at the right, above GT5's digital row.
- [`class_box(const PortPlace& p, float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L113): \[classes\] The player's class and place in it: under GT5's own position and lap.
- [`radar_look_now()`](../../GT5/src/menu/gt5_hud_edit_ui.h#L120): The radar as the settings have it now (gt5\_menu.cpp reads the same for drawing it).
- [`radar_placed(const RadarLook& look, const PortPlace& p, float W, float H, ImVec2* c, float* R)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L139): The radar's middle and radius with the layout's place and size on top (kept on the picture).
- [`lap_watch(const Gt5CarState& st)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L170)
- [`sector_text(uint32_t ms, char* out, size_t cap)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L229)
- [`drift_box(float W, float H)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L240): \[drift\] For gt5\_drift\_ui.cpp: the box, and its size and opacity. False: it is left out.
- [`drift_placed(float* k, float* alpha)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L241)
- [`ui_build_tyres(const Gt5TyreShow& t)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L252): \[tyres\] The player's four tyres as they lie under the car: the warmth of the tread's inside, middle and outside in the colours of the game's own gauge (blue cold, white right, red hot), beside it what is left of it ...
- [`ui_build_laps(bool sectors, bool fuel)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L297): \[hudlay\] Sector times (bottom left) and fuel per lap (bottom left), while the player drives; GT5\_HUD\_SECTORS, GT5\_HUD\_FUEL. The lap's numbers are followed whenever either is on.
- [`piece_label(int i)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L371): The pieces' names in the menu's language (gt5\_hud\_layout.cpp has them in English, for the logs and the files).
- [`piece_ok(int i)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L407): Can this piece change here? GT5's own: when gt5\_hud.cpp found the race display; the port's own: always.
- [`piece_sizes(int i)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L412)
- [`wide_side(const char* key)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L419): GT5\_HUD\_WIDE's push toward the edges for a piece of the game's (window pixels): -1 left, +1 right, 0 none.
- [`parent_piece(const Gt5HudPieceInfo* in)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L428): A piece of the game's: the one it sits in (the times for the list of drivers, the digital row for its parts), or -1.
- [`through(const Gt5HudPieceInfo* in, const Gt5HudEdit& e, float side_shift, float b[4])`](../../GT5/src/menu/gt5_hud_edit_ui.h#L439): Canvas box (points) through one piece's place and size: scaled about its point, then moved.
- [`piece_box(int i, ImRect* out)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L450): Where piece i is drawn now, in window pixels; false when that isn't known (no box read for it).
- [`edit_put(int i, Gt5HudEdit e)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L492)
- [`hud_outlines()`](../../GT5/src/menu/gt5_hud_edit_ui.h#L498): The outlines over the picture: every piece with a known box, the picked one in red and named.
- [`hud_keys_move(const PadEdges& pad)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L528): The arrows and the d-pad (after Enter on Position), the right stick (always): the picked piece moves; L2/R2 or Shift faster.
- [`hud_mouse(const ImRect& panel)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L562): The mouse over the picture (not over the panel): a click picks the piece under it and drags it; the wheel sizes it.
- [`hud_edit_screen(const PadEdges& pad, const Keys& k)`](../../GT5/src/menu/gt5_hud_edit_ui.h#L608): The screen itself (ui\_build draws it in the menu's place while ui.sub == SUB\_HUD): a small list at the side away from the picked piece. A piece is picked in its first line, with L1/R1 or by clicking it

## gt5_lang_data.h

[GT5/src/menu/gt5\_lang\_data.h](../../GT5/src/menu/gt5_lang_data.h), 1678 lines

The in-game menu's translations, written by GT5/lang/gen\_lang.py from GT5/lang/\<code\>.txt. Don't edit: change the .txt and run "python gen\_lang.py header". UTF-8.

## gt5_look.cpp

[GT5/src/menu/gt5\_look.cpp](../../GT5/src/menu/gt5_look.cpp), 218 lines

The colour look without a renderer: the settings as the shader's numbers, the colour table on its way to the card, and the same arithmetic on the processor, for the tests. The pass itself: gt5\_look\_dx12.cpp, gt5\_look\_vk.cpp.

- [`gt5look::wang(uint32_t h)`](../../GT5/src/menu/gt5_look.cpp#L24)
- [`gt5look::grade_of(const char* name)`](../../GT5/src/menu/gt5_look.cpp#L36)
- [`gt5look::grade_colour(const Grade& g, const float in[3], float out[3])`](../../GT5/src/menu/gt5_look.cpp#L42)
- [`gt5look::grade_table(const Grade& g, std::vector<float>* rgb, unsigned* n)`](../../GT5/src/menu/gt5_look.cpp#L59)
- [`gt5look::from_settings(double colour_pct, double contrast_pct, double bright, double warmth, Params* out)`](../../GT5/src/menu/gt5_look.cpp#L73)
- [`gt5look::model(const Params& p, const float in[3], float out[3])`](../../GT5/src/menu/gt5_look.cpp#L90)
- [`gt5look::pixels_from_setting(const char* rows, Params* p)`](../../GT5/src/menu/gt5_look.cpp#L103)
- [`gt5look::block_size(const Params& p, unsigned height)`](../../GT5/src/menu/gt5_look.cpp#L111)
- [`gt5look::block_source(unsigned block, unsigned x, unsigned y, unsigned w, unsigned h, unsigned* sx, unsigned* sy)`](../../GT5/src/menu/gt5_look.cpp#L118)
- [`gt5look::block_colour(unsigned block, unsigned x, unsigned y, const float c[3], float out[3])`](../../GT5/src/menu/gt5_look.cpp#L126)
- [`gt5look::lut_set(const float* rgb, unsigned n)`](../../GT5/src/menu/gt5_look.cpp#L138)
- [`gt5look::lut_take(unsigned have, std::vector<float>* rgb, unsigned* n, unsigned* gen)`](../../GT5/src/menu/gt5_look.cpp#L147)
- [`gt5look::lut_size()`](../../GT5/src/menu/gt5_look.cpp#L157)
- [`gt5look::sharpen_model(const Params& p, const float c[3], const float nb[4][3], float out[3])`](../../GT5/src/menu/gt5_look.cpp#L163)
- [`gt5look::lut_model(const float* lut, unsigned n, float mix, const float in[3], float out[3])`](../../GT5/src/menu/gt5_look.cpp#L178)
- [`gt5look::vignette_model(const Params& p, unsigned x, unsigned y, unsigned w, unsigned h)`](../../GT5/src/menu/gt5_look.cpp#L202)
- [`gt5look::grain_model(const Params& p, unsigned x, unsigned y, unsigned frame)`](../../GT5/src/menu/gt5_look.cpp#L210)

## gt5_look_dx12.cpp

[GT5/src/menu/gt5\_look\_dx12.cpp](../../GT5/src/menu/gt5_look_dx12.cpp), 955 lines

The colour look (gt5\_look\_dx12.h): the back buffer is copied to a texture of its own size and drawn back through a small pixel shader. One copy and one triangle a frame, and only while a look is chosen. \[looks2\] (job wlook, 17 Dec): film grain, a vignette, sharpening and the player's own .cube colour table in the same pass (the table a small 3D texture, sent to the card when it changes). UTF-8.

In the log: `[look]`

- [`gt5look::typeless_of(DXGI_FORMAT f)`](../../GT5/src/menu/gt5_look_dx12.cpp#L216)
- [`gt5look::fail(const char* why)`](../../GT5/src/menu/gt5_look_dx12.cpp#L230)
- [`gt5look::trans(D3D12_RESOURCE_BARRIER* b, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L236)
- [`gt5look::view_cpu(unsigned i)`](../../GT5/src/menu/gt5_look_dx12.cpp#L246)
- [`gt5look::lut_view(unsigned t)`](../../GT5/src/menu/gt5_look_dx12.cpp#L254): The colour table's view in table pair t: the table, or the one texel in its place (the shader doesn't read it then).
- [`gt5look::make_pso(ID3DBlob* ps, DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_look_dx12.cpp#L264)
- [`gt5look::test_black()`](../../GT5/src/menu/gt5_look_dx12.cpp#L284): GT5\_LOOK\_TEST\_BLACK, for tests: the first so many kinds of shader draw black; 9 = nothing arrives in the look's own picture.
- [`gt5look::kind_ready(int k, DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_look_dx12.cpp#L290)
- [`gt5look::kind_for(const Params& p, DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_look_dx12.cpp#L312): \[look-check\] The kind of shader for these settings, its pipeline made; -1 = none left, and the look is off in this run.
- [`gt5look::old_tick()`](../../GT5/src/menu/gt5_look_dx12.cpp#L325)
- [`gt5look::old_free(int from)`](../../GT5/src/menu/gt5_look_dx12.cpp#L331): a free place at or after from, -1 = none
- [`gt5look::old_put(int k, ID3D12Resource* r)`](../../GT5/src/menu/gt5_look_dx12.cpp#L337)
- [`gt5look::copy_for(const D3D12_RESOURCE_DESC& bb, DXGI_FORMAT view)`](../../GT5/src/menu/gt5_look_dx12.cpp#L344): False with nothing said: try again next frame. False after fail(): never in this run.
- [`gt5look::lut_update(ID3D12GraphicsCommandList* l)`](../../GT5/src/menu/gt5_look_dx12.cpp#L385): \[looks2\] A colour table set since the last frame goes to the card on this list: a new 3D texture filled from an upload buffer, both kept until no list in flight can read the old one. False: try again next frame.
- [`gt5look::view_gpu(unsigned i)`](../../GT5/src/menu/gt5_look_dx12.cpp#L470)
- [`gt5look::pass(ID3D12GraphicsCommandList* l, ID3D12PipelineState* pso, unsigned from, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L478): Everything for a triangle over the whole of rtv, w x h, which reads the picture in view `from`.
- [`gt5look::look_constants(ID3D12GraphicsCommandList* l, const Params& p, unsigned w, unsigned h)`](../../GT5/src/menu/gt5_look_dx12.cpp#L493)
- [`gt5look::ck_format(DXGI_FORMAT f)`](../../GT5/src/menu/gt5_look_dx12.cpp#L507)
- [`gt5look::ck_copy(ID3D12GraphicsCommandList* l, ID3D12Resource* from, int part)`](../../GT5/src/menu/gt5_look_dx12.cpp#L513): Part 0..2 of the buffer: CK\_ROWS runs of CK\_WIDE pixels all over the picture (in the COPY\_SOURCE state).
- [`gt5look::ck_due(int kind, const Params& p, unsigned w, unsigned h, DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_look_dx12.cpp#L531): Whether this frame is one to look at; its buffer is there then.
- [`gt5look::ck_read()`](../../GT5/src/menu/gt5_look_dx12.cpp#L555): The one that was sent, when the card is through with it.
- [`gt5look::init(ID3D12Device* dev)`](../../GT5/src/menu/gt5_look_dx12.cpp#L644)
- [`gt5look::shut_one()`](../../GT5/src/menu/gt5_look_dx12.cpp#L713)
- [`gt5look::shutdown()`](../../GT5/src/menu/gt5_look_dx12.cpp#L733)
- [`gt5look::presenter_thread()`](../../GT5/src/menu/gt5_look_dx12.cpp#L740)
- [`gt5look::record(ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L742)
- [`gt5look::own_rtv(int which)`](../../GT5/src/menu/gt5_look_dx12.cpp#L787)
- [`gt5look::own_ready(DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_look_dx12.cpp#L794)
- [`gt5look::own_picture(unsigned w, unsigned h, DXGI_FORMAT fmt, ID3D12Resource** pic, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L813)
- [`gt5look::own_look(ID3D12GraphicsCommandList* l, const Params& p, ID3D12Resource** pic, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L868)
- [`gt5look::own_show(ID3D12GraphicsCommandList* l, ID3D12Resource* pic, D3D12_RESOURCE_STATES state, ...)`](../../GT5/src/menu/gt5_look_dx12.cpp#L910)
- [`gt5look::own_sent(ID3D12Fence* fence, UINT64 value)`](../../GT5/src/menu/gt5_look_dx12.cpp#L939): \[look-check\]
- [`gt5look::own_file()`](../../GT5/src/menu/gt5_look_dx12.cpp#L949)
- [`gt5look::usable()`](../../GT5/src/menu/gt5_look_dx12.cpp#L951)

## gt5_look_dx12.h

[GT5/src/menu/gt5\_look\_dx12.h](../../GT5/src/menu/gt5_look_dx12.h), 96 lines

The colour look: one pass over the finished picture (Direct3D 12), before the in-game menu is laid over it. Off unless the player asks for a look (GT5\_LOOK and the GT5\_LOOK\_\* settings, read by gt5\_look\_files.cpp for gt5\_menu.cpp). Used by gt5\_menu\_dx12.cpp only; nothing here knows the menu.

## gt5_look_files.cpp

[GT5/src/menu/gt5\_look\_files.cpp](../../GT5/src/menu/gt5_look_files.cpp), 352 lines

The colour look's settings and files (job wlook, 17 Dec; ReShade-like looks asked for on Discord): gt5\_menu.cpp asks read\_settings() each time the settings change, and the result goes to the look's pass (gt5\_look\_dx12.cpp, DirectX 12). Everything here is off unless set; off = the picture as before.

Settings: `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_FILE`, `GT5_LOOK_GRAIN`, `GT5_LOOK_LUT`, `GT5_LOOK_LUT_MIX`, `GT5_LOOK_PIXELS`, `GT5_LOOK_SHARPEN`, `GT5_LOOK_VIGNETTE`, `GT5_LOOK_WARM`, `GT5_MENU_STYLE`

In the log: `[look]`

- [`fopen_s(FILE** f, const char* path, const char* mode)`](../../GT5/src/menu/gt5_look_files.cpp#L43)
- [`gt5look::name_ok(const char* n)`](../../GT5/src/menu/gt5_look_files.cpp#L73)
- [`gt5look::num(const char* v, double if_unset)`](../../GT5/src/menu/gt5_look_files.cpp#L81)
- [`gt5look::read_file(const std::string& path, std::string* out, size_t cap)`](../../GT5/src/menu/gt5_look_files.cpp#L89)
- [`gt5look::load_look_file(const char* name)`](../../GT5/src/menu/gt5_look_files.cpp#L105): A look file's lines: KEY=VALUE (or set "KEY=VALUE", as settings.bat has them), \# or REM for notes.
- [`gt5look::get(int i)`](../../GT5/src/menu/gt5_look_files.cpp#L148): The value in force: the saved look's line when one is chosen and has it, else the setting.
- [`gt5look::load_lut(const std::string& name)`](../../GT5/src/menu/gt5_look_files.cpp#L157)
- [`gt5look::send_lut(int style, const Grade* g, float mix)`](../../GT5/src/menu/gt5_look_files.cpp#L184): The table the picture goes through, to the renderer if it hasn't got it: the player's own, else the named look's; in the menus a style's with that one in it. Returns how much of it counts.
- [`gt5look::looks_dir()`](../../GT5/src/menu/gt5_look_files.cpp#L208)
- [`gt5look::parse_cube(const char* text, size_t len, std::vector<float>* rgb, unsigned* n_out, std::string* why)`](../../GT5/src/menu/gt5_look_files.cpp#L216)
- [`gt5look::read_settings(Params* out, bool menus)`](../../GT5/src/menu/gt5_look_files.cpp#L276)
- [`gt5look::list_files(const char* ext, char (*names)[64], int max)`](../../GT5/src/menu/gt5_look_files.cpp#L307)

## gt5_look_files.h

[GT5/src/menu/gt5\_look\_files.h](../../GT5/src/menu/gt5_look_files.h), 27 lines

The colour look's settings and the files in GT5\\looks (gt5\_look\_files.cpp): the saved looks (.txt) and the colour tables (.cube). For gt5\_menu.cpp and the menu's rows (gt5\_menu\_wlook.cpp).

## gt5_look_grades.h

[GT5/src/menu/gt5\_look\_grades.h](../../GT5/src/menu/gt5_look_grades.h), 45 lines

The named looks (GT5\_LOOK) as numbers: a colour table like a .cube file's is made of one when it is chosen. The launcher shows them on a picture of the player's own with the same numbers.

## gt5_look_spirv.h

[GT5/src/menu/gt5\_look\_spirv.h](../../GT5/src/menu/gt5_look_spirv.h), 135 lines

The colour look's shaders as SPIR-V, written by GT5/scripts/look\_spirv.py from gt5\_look\_dx12.cpp. Not edited by hand. Source: 453f26a9bc106666

## gt5_look_vk.cpp

[GT5/src/menu/gt5\_look\_vk.cpp](../../GT5/src/menu/gt5_look_vk.cpp), 381 lines

The colour look's pass with Vulkan (see gt5\_look\_vk.h).

The finished picture is copied out of the swap chain's image and drawn back into it through the look's shader, before the screenshot, the recording and the menu. One copy and one triangle, only while a look is chosen: nothing is made before that.

In the log: `[look]`

- [`gt5lookvk::fail(const char* what)`](../../GT5/src/menu/gt5_look_vk.cpp#L66)
- [`gt5lookvk::memory(const VkMemoryRequirements& mr, VkMemoryPropertyFlags want, VkDeviceMemory* mem)`](../../GT5/src/menu/gt5_look_vk.cpp#L73)
- [`gt5lookvk::drop(Img* i)`](../../GT5/src/menu/gt5_look_vk.cpp#L83)
- [`gt5lookvk::drop(Buf* b)`](../../GT5/src/menu/gt5_look_vk.cpp#L90)
- [`gt5lookvk::make_view(VkImage img, VkImageViewType type, VkFormat fmt)`](../../GT5/src/menu/gt5_look_vk.cpp#L97)
- [`gt5lookvk::make_image(Img* i, VkImageType type, VkFormat fmt, uint32_t w, uint32_t h, uint32_t d)`](../../GT5/src/menu/gt5_look_vk.cpp#L105)
- [`gt5lookvk::barrier(VkCommandBuffer cb, VkImage img, VkImageLayout a, VkImageLayout b, ...)`](../../GT5/src/menu/gt5_look_vk.cpp#L119)
- [`gt5lookvk::module(const unsigned* code, size_t size)`](../../GT5/src/menu/gt5_look_vk.cpp#L129)
- [`gt5lookvk::common()`](../../GT5/src/menu/gt5_look_vk.cpp#L140): What doesn't depend on the window: once.
- [`gt5lookvk::pipeline()`](../../GT5/src/menu/gt5_look_vk.cpp#L168): The pass and its pipeline for the window's format.
- [`gt5lookvk::window(uint32_t i)`](../../GT5/src/menu/gt5_look_vk.cpp#L206)
- [`gt5lookvk::half(float v)`](../../GT5/src/menu/gt5_look_vk.cpp#L217): 0 .. 1
- [`gt5lookvk::table(VkCommandBuffer cb)`](../../GT5/src/menu/gt5_look_vk.cpp#L229): \[looks2\] A colour table set since the last frame goes to the card in this command buffer. The one before stays until no command buffer can still read it, and a third waits that long.
- [`gt5lookvk::name_pictures()`](../../GT5/src/menu/gt5_look_vk.cpp#L274): A set that names the pictures of now. False: every set may still be read: the next frame.
- [`gt5lookvk::window_drop(bool format_too)`](../../GT5/src/menu/gt5_look_vk.cpp#L293)
- [`gt5lookvk::init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa)`](../../GT5/src/menu/gt5_look_vk.cpp#L311)
- [`gt5lookvk::swapchain(VkFormat fmt, uint32_t w, uint32_t h, uint32_t count, const VkImage* images, ...)`](../../GT5/src/menu/gt5_look_vk.cpp#L322)
- [`gt5lookvk::frames()`](../../GT5/src/menu/gt5_look_vk.cpp#L333)
- [`gt5lookvk::record(VkCommandBuffer cb, uint32_t i, const gt5look::Params& p)`](../../GT5/src/menu/gt5_look_vk.cpp#L335)
- [`gt5lookvk::shutdown()`](../../GT5/src/menu/gt5_look_vk.cpp#L367)

## gt5_look_vk.h

[GT5/src/menu/gt5\_look\_vk.h](../../GT5/src/menu/gt5_look_vk.h), 28 lines

The colour look on the Vulkan renderer: what gt5\_look\_dx12.h's record() is for Direct3D 12, with the same shader (scripts/look\_spirv.py). Used by gt5\_menu\_vk.cpp only, on whichever thread presents (one at a time).

## gt5_menu.cpp

[GT5/src/menu/gt5\_menu.cpp](../../GT5/src/menu/gt5_menu.cpp), 2629 lines

The in-game settings menu, the part every renderer shares: window messages, the controller, fonts, sizes, the window's mode, saving. What is drawn is in gt5\_menu\_ui.cpp; the drawing itself in one file per renderer (gt5\_menu\_dx12.cpp, gt5\_menu\_vk.cpp); the API is in gt5\_menu.h and gt5\_menu\_vk.h. UTF-8.

Settings: `GT5_AUTOPILOT_KEY`, `GT5_CURSOR_HIDE`, `GT5_FREECAM`, `GT5_FREECAM_KEY`, `GT5_HUD_DELTA`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_KEY`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_KEEP`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_STYLE`, `GT5_HUD_RADAR_X`, `GT5_HUD_RADAR_Y`, `GT5_HUD_SECTORS`, `GT5_HUD_THEME`, `GT5_HUD_TYRES`, `GT5_LAUNCHER_LANG`, `GT5_LAUNCH_WINDOW`, `GT5_MENU_KEY`, `GT5_MENU_LANG`, `GT5_MENU_PAD`, `GT5_MENU_SCALE`, `GT5_MENU_STYLE`, `GT5_MUSIC_NEXT_KEY`, `GT5_MUSIC_NONSTOP_VOLUME`, `GT5_MUSIC_PREV_KEY`, `GT5_OSD`, `GT5_PAD_SHORTCUTS`, `GT5_RADAR_KEY`, `GT5_RADAR_WAS`, `GT5_REC_KEY`, `GT5_REWIND`, `GT5_REWIND_KEY`, `GT5_REWIND_PAD`, `GT5_SHOT_DIR`, `GT5_SHOT_KEY`, `GT5_SPOTTER`, `GT5_SPOTTER_KEY`, `GT5_SPOTTER_WAS`, `GT5_TYRES`, `LD_ANISO`, `LD_REFLECTIONS`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_DETAIL_DIST`, `PS3_HEADLIGHT_POWER`, `PS3_KEYS`, `PS3_LANG`, `PS3_MONITOR`, `PS3_WINDOW_SIZE`

In the log: `[autopilot]`, `[look]`, `[menu]`, `[music]`, `[rec]`, `[rewind]`, `[shortcuts]`, `[shot]`, `[win]`

- [`gt5m::cursor_set(bool arrow)`](../../GT5/src/menu/gt5_menu.cpp#L106): The pointer over the picture: the arrow, or none.
- [`gt5m::times_on(bool on)`](../../GT5/src/menu/gt5_menu.cpp#L260)
- [`gt5m::update_captured()`](../../GT5/src/menu/gt5_menu.cpp#L270)
- [`gt5m::key_in_game_map(const char* name)`](../../GT5/src/menu/gt5_menu.cpp#L288): \[hudoff\] Is this key one the player drives with (PS3\_KEYS, as the Keyboard page writes it)? Whole names only: "F7" is not in "F70".
- [`gt5m::look_say()`](../../GT5/src/menu/gt5_menu.cpp#L303): \[look\] one line in the log when the colour look goes on or off
- [`gt5m::look_not_here()`](../../GT5/src/menu/gt5_menu.cpp#L312): \[look\] A look chosen where it can't be drawn (Direct3D 12 drawing the menu itself, a Vulkan window it can't write to, or none of its shaders works here)
- [`gt5m::read_look()`](../../GT5/src/menu/gt5_menu.cpp#L320): \[look\] the colour look the settings ask for, in the menus with their style (\[menustyle\])
- [`gt5m::menus_or_race()`](../../GT5/src/menu/gt5_menu.cpp#L329): \[menustyle\] From the menus into a race or back: the menus' style goes or comes.
- [`gt5m::refresh_settings()`](../../GT5/src/menu/gt5_menu.cpp#L339)
- [`gt5m::map_font(const wchar_t* name, FontFile* f)`](../../GT5/src/menu/gt5_menu.cpp#L566)
- [`gt5m::unmap_font(FontFile* f)`](../../GT5/src/menu/gt5_menu.cpp#L588)
- [`gt5m::map_first(FontFile* f, const wchar_t* const* names, int n, int* which)`](../../GT5/src/menu/gt5_menu.cpp#L595)
- [`gt5m::unmap_font(FontFile* f)`](../../GT5/src/menu/gt5_menu.cpp#L601)
- [`gt5m::add_font(const FontFile& f, const char* name, ImFont* merge_into)`](../../GT5/src/menu/gt5_menu.cpp#L603)
- [`gt5m::fonts_init()`](../../GT5/src/menu/gt5_menu.cpp#L613)
- [`gt5m::add_to_both(const FontFile& f, const char* name)`](../../GT5/src/menu/gt5_menu.cpp#L627)
- [`gt5m::fonts_fallback()`](../../GT5/src/menu/gt5_menu.cpp#L632)
- [`gt5m::vk_to_key(WPARAM vk, LPARAM lp)`](../../GT5/src/menu/gt5_menu.cpp#L653)
- [`gt5m::mods_event(ImGuiIO& io)`](../../GT5/src/menu/gt5_menu.cpp#L687)
- [`gt5m::side_screen(float width)`](../../GT5/src/menu/gt5_menu.cpp#L695): \[triple\] Three screens side by side in one window: how much of its width is left of the middle one. 0: one screen.
- [`gt5m::mouse_pos_event(ImGuiIO& io, LPARAM lp)`](../../GT5/src/menu/gt5_menu.cpp#L703): The menu is laid out in the window's pixels: the mouse's position is the menu's. \[triple\] In the middle one of three screens, from its left edge.
- [`gt5m::answer_up(unsigned short pad)`](../../GT5/src/menu/gt5_menu.cpp#L716): \[win\] The game reads the keyboard by polling (cellPad.c), so what answered the menu (Enter on No, a click, a controller's button) must be up before the game gets the input back. \[quickback\] That one key only
- [`gt5m::answer_with(int vk, bool mouse, unsigned short pad)`](../../GT5/src/menu/gt5_menu.cpp#L730): What was pressed last in the menu, a key, the mouse or a controller's buttons: one of them, the others may be the gas.
- [`gt5m::input_back(unsigned short pad, ULONGLONG now)`](../../GT5/src/menu/gt5_menu.cpp#L736)
- [`gt5m::fc_key_bit(WPARAM vk)`](../../GT5/src/menu/gt5_menu.cpp#L790)
- [`gt5m::fc_in_front()`](../../GT5/src/menu/gt5_menu.cpp#L807)
- [`gt5m::fc_clip(bool on)`](../../GT5/src/menu/gt5_menu.cpp#L810): The cursor kept inside the window while the mouse looks (renewed now and then: Windows drops a clip).
- [`gt5m::fc_mouse_move(LPARAM lp)`](../../GT5/src/menu/gt5_menu.cpp#L833): A mouse movement: with the window in front the cursor is hidden and put back in the middle each time, so the mouse can turn the camera as far as it likes; behind (nothing to centre), from the last position.
- [`gt5m::shot_ask()`](../../GT5/src/menu/gt5_menu.cpp#L858)
- [`gt5m::song_key(bool back)`](../../GT5/src/menu/gt5_menu.cpp#L866): \[musicnext\] The song keys.
- [`gt5m::rec_toggle(bool by_limit)`](../../GT5/src/menu/gt5_menu.cpp#L879): The key only asks too, as the screenshot's does: the renderer's file takes it up with the next picture it sends to the window (gt5\_menu\_dx12.cpp), which starts or stops the recording (gt5\_rec\_dx12.cpp) and says how it ...
- [`gt5m::fc_switch()`](../../GT5/src/menu/gt5_menu.cpp#L887): The player's key: on or off, and a few words in the corner either way.
- [`gt5m::fc_follow()`](../../GT5/src/menu/gt5_menu.cpp#L908): \[ride\] F, or the controller's Square: it goes along with the game's own view, or stands on its own.
- [`gt5m::hud_over_menu()`](../../GT5/src/menu/gt5_menu.cpp#L921)
- [`gt5m::hud_switch(bool hidden)`](../../GT5/src/menu/gt5_menu.cpp#L925)
- [`gt5m::ap_switch(bool on)`](../../GT5/src/menu/gt5_menu.cpp#L942): A few words in the corner either way; they stay longer than the HUD's, as the car then does what it wants.
- [`gt5m::setting_switch(const char* key, const char* was_key, const char* first)`](../../GT5/src/menu/gt5_menu.cpp#L959): On again means the way it was chosen before (near cars only, beeps), kept in a setting of its own, or the first way there is.
- [`gt5m::radar_switch()`](../../GT5/src/menu/gt5_menu.cpp#L969)
- [`gt5m::spotter_switch()`](../../GT5/src/menu/gt5_menu.cpp#L975)
- [`gt5m::lights_step(int dir)`](../../GT5/src/menu/gt5_menu.cpp#L982)
- [`gt5m::shortcut_do(int act)`](../../GT5/src/menu/gt5_menu.cpp#L998)
- [`gt5m::fc_frame()`](../../GT5/src/menu/gt5_menu.cpp#L1019): Each frame, on the window's thread: the cursor let go when the free camera is off (or the menu has the mouse, or the window isn't in front), and a word when it couldn't start.
- [`gt5m::rewind_let_go()`](../../GT5/src/menu/gt5_menu.cpp#L1040): \[rewind\] the key
- [`gt5m::set_open(bool open)`](../../GT5/src/menu/gt5_menu.cpp#L1042)
- [`gt5m::window_apply(bool mode_changed, bool)`](../../GT5/src/menu/gt5_menu.cpp#L1077)
- [`gt5m::adjust_rect_dpi(RECT* r, DWORD style, DWORD ex, UINT dpi)`](../../GT5/src/menu/gt5_menu.cpp#L1088): \[win\] The frame round a window at its monitor's scaling (the process is per-monitor DPI aware).
- [`gt5m::chosen_monitor()`](../../GT5/src/menu/gt5_menu.cpp#L1096): \[mon\] The monitor PS3\_MONITOR names (n: \\\\.\\DISPLAY\<n\>), the main one when it names none that is there.
- [`gt5m::window_to_monitor()`](../../GT5/src/menu/gt5_menu.cpp#L1112): The window goes to another monitor as it is: full screen there, or with its size in the middle.
- [`gt5m::window_apply(bool mode_changed, bool monitor_changed)`](../../GT5/src/menu/gt5_menu.cpp#L1137)
- [`gt5m::on_window_setting(const char* key, const char* old_v, const char* new_v, void*)`](../../GT5/src/menu/gt5_menu.cpp#L1215)
- [`gt5m::on_any_setting(const char*, const char*, const char*, void*)`](../../GT5/src/menu/gt5_menu.cpp#L1231): Any change to any setting, from the menu or from anywhere else, on whatever thread: written to settings.bat half a second after the last one, by the window's thread.
- [`gt5m::save_start()`](../../GT5/src/menu/gt5_menu.cpp#L1237)
- [`gt5m::save_if_due()`](../../GT5/src/menu/gt5_menu.cpp#L1245)
- [`gt5m::window_dpi()`](../../GT5/src/menu/gt5_menu.cpp#L1269)
- [`gt5m::window_dpi()`](../../GT5/src/menu/gt5_menu.cpp#L1271)
- [`gt5m::client_refresh()`](../../GT5/src/menu/gt5_menu.cpp#L1280): The client area, when nothing has said yet (start-up) or a message was missed.
- [`gt5m::text_px()`](../../GT5/src/menu/gt5_menu.cpp#L1288): The size of what lies over a race (the menu's own sizes follow the picture's height: gt5\_menu\_ui.cpp M()): 22 at 100 % scaling, times the monitor's scaling and GT5\_MENU\_SCALE, less in a window too small for it.
- [`gt5m::pad_to_imgui(ImGuiIO& io, PadEdges* edges)`](../../GT5/src/menu/gt5_menu.cpp#L1301)
- [`gt5m::hint_alpha()`](../../GT5/src/menu/gt5_menu.cpp#L1350): \[win\] GT5\_MENU\_HINT: the first start of an install shows which key opens the menu in a corner for three seconds, from three seconds after the first frame (past the boot screens' first black), and never again ("shown" is ...
- [`gt5m::cursor_frame()`](../../GT5/src/menu/gt5_menu.cpp#L1389): \[curhide\] \#185: the pointer has stood still for GT5\_CURSOR\_HIDE seconds over the game's picture with the menu shut. Windows sends WM\_SETCURSOR only when the mouse moves, so one is sent now
- [`gt5m::ask_look()`](../../GT5/src/menu/gt5_menu.cpp#L1410): \[ask\] A message of the PS3's own system (ps3\_ask.h), which that drew over the game: asked where the quit question is, with the same keys. A question of ours that is open is answered first.
- [`gt5m::ms_since(const LARGE_INTEGER& from)`](../../GT5/src/menu/gt5_menu.cpp#L1424): Builds the frame's draw data. false: nothing to show.
- [`gt5m::ready_due(bool driving)`](../../GT5/src/menu/gt5_menu.cpp#L1433): What the menu writes with is made while the game starts: its fonts, the renderer's pipeline, each letter at its size. So the first F1 over a race costs what every other does.
- [`gt5m::notices_now()`](../../GT5/src/menu/gt5_menu.cpp#L1448): What the notices say now, as one number (their time runs out in there too).
- [`gt5m::build_frame(bool held)`](../../GT5/src/menu/gt5_menu.cpp#L1460)
- [`gt5m::now_s()`](../../GT5/src/menu/gt5_menu.cpp#L1629)
- [`gt5m::strong_font()`](../../GT5/src/menu/gt5_menu.cpp#L1635)
- [`gt5m::picture_shape()`](../../GT5/src/menu/gt5_menu.cpp#L1636)
- [`gt5m::request_close()`](../../GT5/src/menu/gt5_menu.cpp#L1642)
- [`gt5m::quit_ask()`](../../GT5/src/menu/gt5_menu.cpp#L1646): \[win\] "Quit the game?": asked over the game or the menu; Yes posts GT5\_MENU\_QUIT\_MSG to the window (rsx\_null\_backend.c ends the game cleanly), No goes back to where the player was.
- [`gt5m::quit_answer(bool yes)`](../../GT5/src/menu/gt5_menu.cpp#L1661)
- [`gt5m::ask_answer(int button)`](../../GT5/src/menu/gt5_menu.cpp#L1669)
- [`gt5m::quit_close()`](../../GT5/src/menu/gt5_menu.cpp#L1677)
- [`gt5m::pad_connected()`](../../GT5/src/menu/gt5_menu.cpp#L1693)
- [`gt5m::notices_get(char out[][192], int max)`](../../GT5/src/menu/gt5_menu.cpp#L1701)
- [`gt5m::gt5_menu_shown(unsigned)`](../../GT5/src/menu/gt5_menu.cpp#L1720)
- [`gt5m::times_get(float* ms, int max)`](../../GT5/src/menu/gt5_menu.cpp#L1730)
- [`gt5m::stats_get(gt5_menu_stats* out)`](../../GT5/src/menu/gt5_menu.cpp#L1739)
- [`gt5m::wheel_get(gt5_menu_wheel* out)`](../../GT5/src/menu/gt5_menu.cpp#L1747)
- [`gt5m::bind_begin(int kind, int row, bool add)`](../../GT5/src/menu/gt5_menu.cpp#L1754)
- [`gt5m::bind_cancel()`](../../GT5/src/menu/gt5_menu.cpp#L1762)
- [`gt5m::pc_busy()`](../../GT5/src/menu/gt5_menu.cpp#L1766)
- [`gt5m::system_language()`](../../GT5/src/menu/gt5_menu.cpp#L1793)
- [`gt5m::row_facts_files()`](../../GT5/src/menu/gt5_menu.cpp#L1801)
- [`gt5m::screens_look(RowFacts* f)`](../../GT5/src/menu/gt5_menu.cpp#L1811)
- [`gt5m::row_facts(RowFacts* f)`](../../GT5/src/menu/gt5_menu.cpp#L1845)
- [`gt5m::row_session(const char* key, bool on)`](../../GT5/src/menu/gt5_menu.cpp#L1897)
- [`gt5m::core_begin(HWND hwnd, unsigned w, unsigned h, const char* version, const char* title)`](../../GT5/src/menu/gt5_menu.cpp#L1910)
- [`gt5m::core_context()`](../../GT5/src/menu/gt5_menu.cpp#L1921)
- [`gt5m::core_context_abort()`](../../GT5/src/menu/gt5_menu.cpp#L1934)
- [`gt5m::core_finish(void (*renderer_new_frame)(), const char* what)`](../../GT5/src/menu/gt5_menu.cpp#L1941)
- [`gt5m::core_inited()`](../../GT5/src/menu/gt5_menu.cpp#L1959)
- [`gt5m::core_look_available(bool yes)`](../../GT5/src/menu/gt5_menu.cpp#L1962): \[look\]
- [`gt5m::core_look_ok()`](../../GT5/src/menu/gt5_menu.cpp#L1963)
- [`gt5m::core_look(gt5look::Params* out)`](../../GT5/src/menu/gt5_menu.cpp#L1964)
- [`gt5m::core_shot_wanted()`](../../GT5/src/menu/gt5_menu.cpp#L1971): \[shot\]
- [`gt5m::core_shot_taken()`](../../GT5/src/menu/gt5_menu.cpp#L1972)
- [`gt5m::core_shot_folder_utf8(char* out, size_t n)`](../../GT5/src/menu/gt5_menu.cpp#L1973)
- [`gt5m::core_shot_folder(wchar_t* out, size_t n)`](../../GT5/src/menu/gt5_menu.cpp#L1979)
- [`gt5m::core_shot_path()`](../../GT5/src/menu/gt5_menu.cpp#L1988): Windows' wide letters, Linux' bytes as they are
- [`gt5m::core_shot_no_driver()`](../../GT5/src/menu/gt5_menu.cpp#L1999): Vulkan: the window's pictures can't be copied
- [`gt5m::core_shot_done(const char* name)`](../../GT5/src/menu/gt5_menu.cpp#L2004): any thread
- [`gt5m::rec_wide_to_utf8(const wchar_t* w, char* out, size_t n)`](../../GT5/src/menu/gt5_menu.cpp#L2014)
- [`gt5m::core_rec_wanted()`](../../GT5/src/menu/gt5_menu.cpp#L2021)
- [`gt5m::core_rec_taken()`](../../GT5/src/menu/gt5_menu.cpp#L2022)
- [`gt5m::core_rec_held()`](../../GT5/src/menu/gt5_menu.cpp#L2026): The menu itself is never in the video (its picture is taken before the menu is laid over it), but the game's own pause screen behind it was: the menu pauses the race.
- [`gt5m::core_rec_set_on(bool on)`](../../GT5/src/menu/gt5_menu.cpp#L2033)
- [`gt5m::rec_switch(bool on)`](../../GT5/src/menu/gt5_menu.cpp#L2040): \[campath\] The camera path records what it plays (gt5\_camera\_path.cpp): the record key's wish, on or off, unless it is that already or a wish is still waiting.
- [`gt5m::rec_is_on()`](../../GT5/src/menu/gt5_menu.cpp#L2041)
- [`gt5m::rec_key()`](../../GT5/src/menu/gt5_menu.cpp#L2042)
- [`gt5m::core_rec_folder(wchar_t* out, size_t n)`](../../GT5/src/menu/gt5_menu.cpp#L2048)
- [`gt5m::core_rec_fps()`](../../GT5/src/menu/gt5_menu.cpp#L2058)
- [`gt5m::core_rec_started(const wchar_t* folder, unsigned fps, bool video)`](../../GT5/src/menu/gt5_menu.cpp#L2064)
- [`gt5m::core_rec_stopped(const wchar_t* folder, unsigned frames, unsigned dropped, unsigned failed, double seconds, ...)`](../../GT5/src/menu/gt5_menu.cpp#L2079)
- [`gt5m::core_rec_failed_folder()`](../../GT5/src/menu/gt5_menu.cpp#L2093)
- [`gt5m::core_keep()`](../../GT5/src/menu/gt5_menu.cpp#L2100)
- [`gt5m::core_box(unsigned w, unsigned h, int box[4])`](../../GT5/src/menu/gt5_menu.cpp#L2106)
- [`gt5m::core_build_frame(bool held)`](../../GT5/src/menu/gt5_menu.cpp#L2130)
- [`gt5m::core_set_size(unsigned w, unsigned h)`](../../GT5/src/menu/gt5_menu.cpp#L2170)
- [`gt5m::core_shutdown_begin()`](../../GT5/src/menu/gt5_menu.cpp#L2176)
- [`gt5m::core_shutdown_end()`](../../GT5/src/menu/gt5_menu.cpp#L2184)
- [`gt5_menu_is_open(void)`](../../GT5/src/menu/gt5_menu.cpp#L2198)
- [`gt5_menu_ask_quit(void)`](../../GT5/src/menu/gt5_menu.cpp#L2200)
- [`gt5_menu_set_open(int open)`](../../GT5/src/menu/gt5_menu.cpp#L2211)
- [`gt5_menu_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, LRESULT* result)`](../../GT5/src/menu/gt5_menu.cpp#L2213)
- [`gt5_menu_shortcuts(int port, unsigned short buttons, unsigned short* hide, unsigned short* press)`](../../GT5/src/menu/gt5_menu.cpp#L2482): \[shortcuts\] The controllers' buttons, before the game has them: which it doesn't get, and which it gets besides. cellPad.c, each time it has read them.
- [`gt5_menu_wheel_rewind(int held)`](../../GT5/src/menu/gt5_menu.cpp#L2502): \[rewind\]
- [`gt5_menu_feed_pad(const gt5_menu_pad* pad)`](../../GT5/src/menu/gt5_menu.cpp#L2504)
- [`gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms)`](../../GT5/src/menu/gt5_menu.cpp#L2547)
- [`gt5_menu_feed_wheel(const gt5_menu_wheel* wheel)`](../../GT5/src/menu/gt5_menu.cpp#L2566)
- [`gt5_menu_stats_clear(gt5_menu_stats* st)`](../../GT5/src/menu/gt5_menu.cpp#L2575)
- [`gt5_menu_set_stats(const gt5_menu_stats* st)`](../../GT5/src/menu/gt5_menu.cpp#L2583)
- [`gt5_menu_test_keep(int on)`](../../GT5/src/menu/gt5_menu.cpp#L2593)
- [`gt5_menu_test_goto(int page, int sub)`](../../GT5/src/menu/gt5_menu.cpp#L2594)
- [`gt5_menu_test_bind_row(int row)`](../../GT5/src/menu/gt5_menu.cpp#L2598)
- [`gt5_menu_test_page(void)`](../../GT5/src/menu/gt5_menu.cpp#L2604)
- [`gt5_menu_test_focus(const char* id)`](../../GT5/src/menu/gt5_menu.cpp#L2605)
- [`gt5_menu_test_info_get(gt5_menu_test_info* out)`](../../GT5/src/menu/gt5_menu.cpp#L2612)

## gt5_menu_dx12.cpp

[GT5/src/menu/gt5\_menu\_dx12.cpp](../../GT5/src/menu/gt5_menu_dx12.cpp), 600 lines

The in-game settings menu drawn with Direct3D 12 (the API in gt5\_menu.h). The window, the input, the sizes and what is drawn are shared with the Vulkan renderer (gt5\_menu.cpp, gt5\_menu\_ui.cpp); this file has only the drawing. Dear ImGui's Direct3D 12 renderer backend (imgui\_impl\_dx12) is used as it is. UTF-8.

In the log: `[menu]`

- [`gt5m::srv_cpu(unsigned slot)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L60)
- [`gt5m::srv_gpu(unsigned slot)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L66)
- [`gt5m::srv_alloc(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* cpu, ...)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L73): Slot 0 is the overlay's; Dear ImGui's textures (the font atlas) take the others.
- [`gt5m::srv_free(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L79)
- [`gt5m::list_begin()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L86)
- [`gt5m::list_end()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L97)
- [`gt5m::wait_gpu()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L107): Everything executed on the queue so far, the renderer's lists included, has run.
- [`gt5m::barrier(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L117)
- [`gt5m::overlay_create()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L128)
- [`gt5m::composite_create()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L160)
- [`gt5m::composite_record(ID3D12GraphicsCommandList* l, D3D12_CPU_DESCRIPTOR_HANDLE rtv)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L213)
- [`gt5m::dx12_new_frame()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L232)
- [`gt5_menu_init(const gt5_menu_init_info* info)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L241)
- [`gt5_menu_shutdown(void)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L299)
- [`gt5_menu_set_frame_size(unsigned w, unsigned h)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L330)
- [`gt5_menu_frame(void)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L346)
- [`gt5_menu_overlay_visible(void)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L380): \[look\] Also true while a colour look is on with nothing of the menu to show: the renderer then calls gt5\_menu\_overlay\_blit, which is where the look is drawn.
- [`gt5_menu_overlay_plain(void)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L387)
- [`gt5_menu_overlay_composite(ID3D12GraphicsCommandList* list, D3D12_CPU_DESCRIPTOR_HANDLE rtv)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L395)
- [`gt5_menu_look_on(void)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L406)
- [`gt5_menu_fg_look(ID3D12GraphicsCommandList* list, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L407)
- [`gt5_menu_fg_look_sent(ID3D12Fence* fence, UINT64 value)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L420)
- [`rec_now()`](../../GT5/src/menu/gt5_menu_dx12.cpp#L430): \[rec\] gt5\_rec\_key.h: whether a recording runs, after its key's wish was taken up.
- [`gt5_menu_capture(ID3D12GraphicsCommandList* list, ID3D12Resource* src, unsigned w, unsigned h)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L434)
- [`gt5_menu_capture_sent(ID3D12Fence* fence, UINT64 value)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L468)
- [`overlay_blit(ID3D12Resource* back_buffer, D3D12_CPU_DESCRIPTOR_HANDLE rtv, ID3D12Resource* window, ...)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L490): \[own\] back\_buffer: the picture everything here reads and draws on. window: the window's buffer it is drawn into at the end (the picture is gt5look's own then), or null: back\_buffer is that one itself.
- [`gt5_menu_overlay_blit(ID3D12Resource* back_buffer, D3D12_CPU_DESCRIPTOR_HANDLE rtv)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L574)
- [`gt5_menu_own_picture(unsigned w, unsigned h, ID3D12Resource** pic, D3D12_CPU_DESCRIPTOR_HANDLE* rtv)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L579)
- [`gt5_menu_overlay_blit_to(ID3D12Resource* pic, D3D12_CPU_DESCRIPTOR_HANDLE rtv, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L585)
- [`gt5_menu_frame_direct(ID3D12GraphicsCommandList* list, D3D12_CPU_DESCRIPTOR_HANDLE rtv)`](../../GT5/src/menu/gt5_menu_dx12.cpp#L591)

## gt5_menu_internal.h

[GT5/src/menu/gt5\_menu\_internal.h](../../GT5/src/menu/gt5_menu_internal.h), 197 lines

Shared between gt5\_menu.cpp (window, input, sizes), gt5\_menu\_ui.cpp (what is on screen) and the renderers' files (gt5\_menu\_dx12.cpp, gt5\_menu\_vk.cpp). Not part of the menu's API.

## gt5_menu_list.h

[GT5/src/menu/gt5\_menu\_list.h](../../GT5/src/menu/gt5_menu_list.h), 989 lines

Made by GT5/scripts/settings\_gen.py from GT5/config/settings.toml. Change that file, not this one. Included by gt5\_menu\_rows.cpp. Languages: en, zh, es, pt-br, fr, it, de, ru; 0: as in English.

Settings: `GT5_AUTOPILOT`, `GT5_BUMPS`, `GT5_BUTTON_SYMBOLS`, `GT5_CAR_DIRT`, `GT5_CAR_MARKS`, `GT5_CHAT`, `GT5_CLASSES`, `GT5_DAMAGE`, `GT5_DAMAGE_CAR`, `GT5_DASHBOARD`, `GT5_DIRECTOR`, `GT5_DIRT_LIMIT`, `GT5_ENDURANCE`, `GT5_ENGINEER`, `GT5_ENGINEER_VOICE`, `GT5_ENGINE_SOUND`, `GT5_FINE_GLASS`, `GT5_FREECAM`, `GT5_GHOST_RACE`, `GT5_HARDCORE`, `GT5_HARD_MODE`, `GT5_HEAVY_TRACKS`, `GT5_HIGHLIGHTS`, `GT5_HUD_DELTA`, `GT5_HUD_DRIFT`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_METER`, `GT5_HUD_NAMES`, `GT5_HUD_OVERTAKE`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_KEEP`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_STYLE`, `GT5_HUD_SECTORS`, `GT5_HUD_THEME`, `GT5_HUD_TYRES`, `GT5_HUD_WIDE`, `GT5_LAP_LINES`, `GT5_LAUNCH_WINDOW`, `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_SHARPEN`, `GT5_LOOK_WARM`, `GT5_MENU_FILL`, `GT5_MENU_PAD`, `GT5_MENU_SCALE`, `GT5_MENU_STYLE`, `GT5_MUSIC`, `GT5_MUSIC_NONSTOP`, `GT5_MUSIC_NONSTOP_VOLUME`, `GT5_MUSIC_SHUFFLE`, `GT5_MUTE_BACKGROUND`, `GT5_ORBIT_CAM`, `GT5_OSD`, `GT5_PAD_SHORTCUTS`, `GT5_PARTY`, `GT5_PHOTO_APERTURE`, `GT5_PHOTO_BORDER`, `GT5_PHOTO_CROP`, `GT5_PSP_CARS`, `GT5_RACE_LAPS`, `GT5_RACE_SAVE`, `GT5_RAIN`, `GT5_RENDERER`, `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_REVS_VOLUME`, `GT5_REWIND`, `GT5_REWIND_PAD`, `GT5_RIVAL`, `GT5_ROOM_CARD`, `GT5_ROUND_TREES`, `GT5_SHARP_CARS`, `GT5_SONG_CARD`, `GT5_SPEED`, `GT5_SPLIT_BOTS`, `GT5_SPOTTER`, `GT5_SPOTTER_VOLUME`, `GT5_STD_COCKPIT`, `GT5_TELEMETRY`, `GT5_TYRES`, `GT5_TYRE_WEAR`, `GT5_VIBRATION_STEADY`, `GT5_VOLUME`, `GT5_WET`, `LD_AA`, `LD_ANISO`, `LD_DLSS_PRESET`, `LD_GRAIN`, `LD_HDR`, `LD_HDR_PAPER`, `LD_PRESENT_SYNC`, `LD_REFLECTIONS`, `LD_RES_TARGET`, `LD_SHADOWS`, `LD_TEX_DETAIL`, `PAD_BACKGROUND`, `PAD_CURSOR_CLIP`, `PAD_DS_HAPTICS`, `PAD_DS_TRIGGERS`, `PAD_HAP_ENGINE`, `PAD_HAP_GEARS`, `PAD_HAP_HITS`, `PAD_HAP_KERBS`, `PAD_HAP_ROAD`, `PAD_HAP_SLIPSTREAM`, `PAD_HAP_TYRES`, `PAD_RUMBLE_STRENGTH`, `PAD_TRIGGERS`, `PAD_XB_TRIGGERS`, `PS3_AUDIO_CHANNELS`, `PS3_CAR_DETAIL`, `PS3_CAR_NO_SHADOW`, `PS3_CHASE_DIST`, `PS3_CHASE_HEIGHT`, `PS3_CHASE_MOVE`, `PS3_COCKPIT_FOV`, `PS3_COCKPIT_HEAD`, `PS3_COCKPIT_HEIGHT`, `PS3_COCKPIT_LEVEL`, `PS3_COCKPIT_LOOK`, `PS3_COCKPIT_SEAT`, `PS3_COCKPIT_STEADY`, `PS3_DAYLIGHT`, `PS3_DETAIL_DIST`, `PS3_DRAW_DIST`, `PS3_HEADLIGHTS`, `PS3_HEADLIGHT_POWER`, `PS3_HEADTRACK`, `PS3_KEYS_STEER`, `PS3_KEYS_STEER_SENS`, `PS3_LANG`, `PS3_LIGHT_SHADOWS`, `PS3_MONITOR`, `PS3_MOUSE_STEER`, `PS3_MOUSE_STEER_CENTER`, `PS3_MOUSE_STEER_SENS`, `PS3_NO_CROWD`, `PS3_NO_MIRROR`, `PS3_NO_WINDOW_FX`, `PS3_NP_COUNTRY`, `PS3_OUTSIDE_FOV`, `PS3_PAD_STEER`, `PS3_PAD_STEER_LOCK`, `PS3_RACE_CARS`, `PS3_SKIP_INTRO`, `PS3_SUN_GLARE`, `PS3_TILT_STEER`, `PS3_TILT_STEER_ANGLE`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`, `PS3_TRIPLE_ANGLE`, `PS3_TRIPLE_BEZEL`, `PS3_TRIPLE_DISTANCE`, `PS3_TRIPLE_WIDTH`, `PS3_WHEEL`, `PS3_WHEEL_FEEL`, `PS3_WHEEL_FFB`, `PS3_WHEEL_FFB_INVERT`, `PS3_WHEEL_MODEL`, `PS3_WHEEL_PEDAL_DEADZONE`, `PS3_WHEEL_RANGE`, `PS3_WORLD_DETAIL`, `RSX_SCENE`

## gt5_menu_rows.cpp

[GT5/src/menu/gt5\_menu\_rows.cpp](../../GT5/src/menu/gt5_menu_rows.cpp), 577 lines, tried by [test\_menu\_rows.cpp](../../GT5/linux/test_menu_rows.cpp)

See gt5\_menu\_rows.h. The launcher's app/Rows.cs does the same for its pages: a change of a rule here is one there. UTF-8.

Settings: `GT5_AUTOPILOT`, `GT5_FREECAM`, `GT5_LAUNCHER_LANG`, `GT5_LOOK_FILE`, `GT5_LOOK_LUT`, `GT5_MENU_LANG`, `LD_AA`, `LD_AA_PLAIN`, `LD_HDR`, `LD_SHADOWS`, `PS3_KEYS`, `PS3_LANG`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_BUTTON_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_SHIFTER_DEVICE`, `PS3_WHEEL_THROTTLE_DEVICE`

- [`gt5m::ieq(const std::string& a, const char* b)`](../../GT5/src/menu/gt5_menu_rows.cpp#L22)
- [`gt5m::one_of(const std::string& v, const std::string& list)`](../../GT5/src/menu/gt5_menu_rows.cpp#L30): v is one of "a\|b\|c".
- [`gt5m::first(const std::string& list)`](../../GT5/src/menu/gt5_menu_rows.cpp#L40)
- [`gt5m::pairs(const char* text)`](../../GT5/src/menu/gt5_menu_rows.cpp#L42)
- [`gt5m::Look::Look(const RowFacts& facts)`](../../GT5/src/menu/gt5_menu_rows.cpp#L61)
- [`gt5m::Look::get(const std::string& key)`](../../GT5/src/menu/gt5_menu_rows.cpp#L62)
- [`gt5m::Look::there(const char* when)`](../../GT5/src/menu/gt5_menu_rows.cpp#L79)
- [`gt5m::Look::in(const RowPick& p)`](../../GT5/src/menu/gt5_menu_rows.cpp#L99)
- [`gt5m::can(const char* key, const std::string& value)`](../../GT5/src/menu/gt5_menu_rows.cpp#L107): The renderer in use can do this value of the setting.
- [`gt5m::key_here(const char* key)`](../../GT5/src/menu/gt5_menu_rows.cpp#L115)
- [`Look::holds(const std::string& w)`](../../GT5/src/menu/gt5_menu_rows.cpp#L121)
- [`gt5m::in_lang(const char* const name[LANGS], int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L144)
- [`gt5m::word(Word w, int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L145)
- [`gt5m::listed(const ListRow& r, const ListValue& v, int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L147)
- [`gt5m::single(const std::string& name, const char* key, const std::string& value, const std::string& is)`](../../GT5/src/menu/gt5_menu_rows.cpp#L161)
- [`gt5m::quality_row()`](../../GT5/src/menu/gt5_menu_rows.cpp#L171)
- [`gt5m::own_step(const RowFacts& f)`](../../GT5/src/menu/gt5_menu_rows.cpp#L172)
- [`gt5m::unset(const std::string& v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L173)
- [`gt5m::of_quality(const RowFacts& f, const std::string& key, std::string* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L175): What the graphics card's own step gives a switch that isn't set. false: Quality has nothing to do with it.
- [`gt5m::in_use(const RowFacts& f, const std::string& key)`](../../GT5/src/menu/gt5_menu_rows.cpp#L181)
- [`gt5m::quality_at(Look& k, const std::vector<RowPick>& picks)`](../../GT5/src/menu/gt5_menu_rows.cpp#L186)
- [`gt5m::resolutions(Look& k, const char* key, std::vector<RowPick>* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L215)
- [`gt5m::rates(Look& k, const char* key, std::vector<RowPick>* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L235)
- [`gt5m::monitors(Look& k, const char* key, std::vector<RowPick>* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L256)
- [`gt5m::languages(Look& k, const char* key, std::vector<RowPick>* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L272)
- [`gt5m::controllers(Look& k, const char* key, std::vector<RowPick>* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L283)
- [`gt5m::ultra_shadows(Look& k)`](../../GT5/src/menu/gt5_menu_rows.cpp#L292): The scenery's shadows come with Ultra shadows when nobody chose (gt5\_envshadow.cpp).
- [`gt5m::picks_of(Look& k, const ListRow& r)`](../../GT5/src/menu/gt5_menu_rows.cpp#L301)
- [`gt5m::at_of(Look& k, const ListRow& r, const std::vector<RowPick>& picks)`](../../GT5/src/menu/gt5_menu_rows.cpp#L373)
- [`gt5m::number_of(Look& k, const ListRow& r)`](../../GT5/src/menu/gt5_menu_rows.cpp#L392)
- [`gt5m::def(const std::string& key)`](../../GT5/src/menu/gt5_menu_rows.cpp#L408)
- [`gt5m::keys_of(const RowView& v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L414): The switches a row writes.
- [`gt5m::as_it_comes(Look& k, const ListRow& r, const RowView& v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L422): What the row's switches are when nobody chose anything.
- [`gt5m::waits(const ListRow& r, const RowView& v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L440): The keys whose change waits for the next start. The map screens' rows have their own.
- [`gt5m::view_in(Look& k, const ListRow& r, RowView* v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L454)
- [`gt5m::put(const std::string& key, const std::string& value)`](../../GT5/src/menu/gt5_menu_rows.cpp#L479)
- [`gt5m::upscaler(const std::string& aa)`](../../GT5/src/menu/gt5_menu_rows.cpp#L485): Upscaling and Anti-aliasing are one switch of the game's: an upscaler puts the player's anti-aliasing aside, Off brings it back.
- [`gt5m::upscaling_pick(const std::string& to)`](../../GT5/src/menu/gt5_menu_rows.cpp#L486)
- [`gt5m::rows_count()`](../../GT5/src/menu/gt5_menu_rows.cpp#L502)
- [`gt5m::row_by_id(const char* id)`](../../GT5/src/menu/gt5_menu_rows.cpp#L503)
- [`gt5m::row_opens(const RowView& v, int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L508)
- [`gt5m::group_name(int g, int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L509)
- [`gt5m::place_name(int p, int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L510)
- [`gt5m::word_custom(int lang)`](../../GT5/src/menu/gt5_menu_rows.cpp#L515)
- [`gt5m::number_text(const ListRow& r, double v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L517)
- [`gt5m::row_view(const ListRow& r, const RowFacts& f, RowView* out)`](../../GT5/src/menu/gt5_menu_rows.cpp#L528)
- [`gt5m::rows_now(const RowFacts& f)`](../../GT5/src/menu/gt5_menu_rows.cpp#L533)
- [`gt5m::row_next(const RowView& v, int dir)`](../../GT5/src/menu/gt5_menu_rows.cpp#L542)
- [`gt5m::row_pick(const RowView& v, int pick)`](../../GT5/src/menu/gt5_menu_rows.cpp#L552)
- [`gt5m::row_reset(const RowView& v)`](../../GT5/src/menu/gt5_menu_rows.cpp#L558)
- [`gt5m::row_step_number(const RowView& v, int dir, int steps)`](../../GT5/src/menu/gt5_menu_rows.cpp#L563)

## gt5_menu_rows.h

[GT5/src/menu/gt5\_menu\_rows.h](../../GT5/src/menu/gt5_menu_rows.h), 95 lines, tried by [test\_menu\_rows.cpp](../../GT5/linux/test_menu_rows.cpp)

The rows of the F1 menu: which are there now, what they say, what a press does. The list itself is GT5/config/settings.toml, through gt5\_menu\_list.h (made by scripts/settings\_gen.py). Nothing here draws; GT5/linux/test\_menu\_rows.cpp runs it alone.

## gt5_menu_sdl.cpp

[GT5/src/menu/gt5\_menu\_sdl.cpp](../../GT5/src/menu/gt5_menu_sdl.cpp), 424 lines, tried by [test\_menu\_sdl.cpp](../../GT5/linux/test_menu_sdl.cpp)

The in-game menu on Linux: its window calls over SDL2 (gt5\_menu\_win.h), and the window's SDL events as the messages gt5\_menu.cpp understands. The Vulkan renderer (rsx\_vulkan\_backend.c) hands every event of its window to gt5\_menu\_sdl\_event first, as the window procedure does on Windows; everything about the menu itself is the same code.

Also here: which of the system's fonts it is drawn with (fontconfig, found at run time), and short answers for the parts only Direct3D 12 has so far: the camera path and the video recorder.

Everything runs on the window's thread, but GetAsyncKeyState, which the controller's thread asks too. UTF-8.

In the log: `[menu]`, `[quit]`, `[win]`

- [`win(HWND w)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L32)
- [`vk_of(SDL_Scancode sc)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L58)
- [`held(int vk)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L70)
- [`send(UINT msg, WPARAM wp, LPARAM lp)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L92)
- [`cursor_ask()`](../../GT5/src/menu/gt5_menu_sdl.cpp#L98): Who has the pointer: the menu's arrow, the free camera's nothing, or nobody (then it is shown).
- [`be32(const unsigned char* p)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L103): A file Dear ImGui's rasteriser (stb\_truetype) can read: TrueType or OpenType outlines, not a web font, not one with variable CFF2 outlines only. It stops the program on anything else, so it is looked at first.
- [`font_ok(const unsigned char* d, size_t n, int face)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L104)
- [`font_file(const char* path, int face, void** data, size_t* size)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L125)
- [`font_match(const char* pattern, char* path, size_t cap, int* face)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L154): The best match of the system's own font list, through libfontconfig.so.1 (every desktop and SteamOS has it).
- [`gt5mw::GetKeyState(int vk)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L207)
- [`gt5mw::GetAsyncKeyState(int vk)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L208)
- [`gt5mw::GetForegroundWindow()`](../../GT5/src/menu/gt5_menu_sdl.cpp#L209)
- [`gt5mw::GetClientRect(HWND w, RECT* r)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L210)
- [`gt5mw::ClientToScreen(HWND, POINT*)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L220): Places are the window's everywhere here: "the screen" is the window.
- [`gt5mw::GetCursorPos(POINT* p)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L221)
- [`gt5mw::SetCursorPos(int, int)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L222): SDL's relative mode has no place to go back to
- [`gt5mw::WindowFromPoint(POINT)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L223)
- [`gt5mw::ClipCursor(const RECT* r)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L224)
- [`gt5mw::SetCapture(HWND)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L231)
- [`gt5mw::GetCapture()`](../../GT5/src/menu/gt5_menu_sdl.cpp#L232)
- [`gt5mw::ReleaseCapture()`](../../GT5/src/menu/gt5_menu_sdl.cpp#L233)
- [`gt5mw::show_cursor(bool on)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L234)
- [`gt5mw::PostMessageW(HWND w, UINT msg, WPARAM, LPARAM)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L236)
- [`gt5mw::window_dpi(HWND w)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L254): The screen's own dots per inch, as large text as Windows would recommend for it: 96 for a screen that doesn't say, or says less, at most twice that (a Steam Deck's 215 on seven inches).
- [`gt5mw::window_mode(HWND w, const char* mode, unsigned width, unsigned height, bool mode_changed)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L264): The window's mode and size, as GT5\_LAUNCH\_WINDOW and PS3\_WINDOW\_SIZE have them now (0 x 0: no size asked for). The renderer hears of the new size as an event (rsx\_vulkan\_backend.c, vk\_window\_resized).
- [`gt5mw::screen_mode(HWND w, int* width, int* height, int* hz)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L280)
- [`gt5mw::font_open(int which, void** data, size_t* size, int* face)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L289)
- [`gt5mw::font_close(void* data, size_t size)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L325)
- [`gt5_menu_sdl_event(const void* sdl_event)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L339): One event of the game's window: 1 = the menu took it, the caller does nothing with it.
- [`gt5_menu_sdl_ask_quit(void)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L411): Esc with the menu closed, or the window's X: 1 when the overlay asks "Quit the game?" now (its Yes ends the game).
- [`gt5m::campath_key(unsigned, bool, bool)`](../../GT5/src/menu/gt5_menu_sdl.cpp#L419)
- [`gt5m::campath_frame()`](../../GT5/src/menu/gt5_menu_sdl.cpp#L420)

## gt5_menu_ui.cpp

[GT5/src/menu/gt5\_menu\_ui.cpp](../../GT5/src/menu/gt5_menu_ui.cpp), 2262 lines

What the F1 menu puts on the screen. UTF-8.

The menu: the left half of the picture, four tabs, one list. A row is a name and a value between two arrows; the rows are GT5/config/settings.toml's (gt5\_menu\_rows.cpp says which are there and what a press does). The key map, the wheel map and the HUD editor are the same list with other lines in it. Everything is drawn here with Dear ImGui's draw list and moved by lead(): no widgets of Dear ImGui's, so mouse, keyboard and controller do the same everywhere.

Also here: the question before the game quits, the PS3's own messages, the FPS counter, the notices, and what is drawn over a race (pedals, lap time difference, the overtaken car's card, the radar; sector times and fuel in gt5\_hud\_edit\_ui.h).

Settings: `GT5_HUD_WIDE`, `GT5_MENU_KEY`, `GT5_MENU_PAD`, `GT5_MUSIC_NONSTOP_VOLUME`, `GT5_RENDERER`, `GT5_SHOT_KEY`, `GT5_SONG_CARD`, `PS3_HEADLIGHT_POWER`, `PS3_KEYS`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_BUTTON_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE`, `PS3_WHEEL_MODEL`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_SHIFTER_DEVICE`, `PS3_WHEEL_THROTTLE_DEVICE`

In the log: `[menu]`

- [`gt5m::c32(const ImVec4& c, float alpha = 1.0f)`](../../GT5/src/menu/gt5_menu_ui.cpp#L64)
- [`gt5m::TR(const char* en)`](../../GT5/src/menu/gt5_menu_ui.cpp#L68): Languages other than English and Chinese: the English text looked up in gt5\_lang\_data.h (GT5/lang/\<code\>.txt). A text with no translation shows in English.
- [`gt5m::T(const char* en, const char* zh)`](../../GT5/src/menu/gt5_menu_ui.cpp#L81)
- [`gt5m::S(float v)`](../../GT5/src/menu/gt5_menu_ui.cpp#L85): Two sizes. S: what lies over a race, by the monitor's scaling (gt5\_menu.cpp text\_px). M: the menu, the questions, the counter and the notices, in points of a picture 1080 high, so they look the same on every screen.
- [`gt5m::M(float v)`](../../GT5/src/menu/gt5_menu_ui.cpp#L86)
- [`gt5m::base_px()`](../../GT5/src/menu/gt5_menu_ui.cpp#L92)
- [`gt5m::small_px()`](../../GT5/src/menu/gt5_menu_ui.cpp#L93)
- [`gt5m::clampf(float v, float lo, float hi)`](../../GT5/src/menu/gt5_menu_ui.cpp#L95)
- [`gt5m::rect_out(float* out, const ImVec2& a, const ImVec2& b)`](../../GT5/src/menu/gt5_menu_ui.cpp#L96)
- [`gt5m::plain()`](../../GT5/src/menu/gt5_menu_ui.cpp#L100)
- [`gt5m::strong()`](../../GT5/src/menu/gt5_menu_ui.cpp#L101)
- [`gt5m::wide_of(ImFont* f, float px, const char* t)`](../../GT5/src/menu/gt5_menu_ui.cpp#L102)
- [`gt5m::fitted(ImFont* f, float* px, const char* text, float room, char* buf, size_t cap, bool ours)`](../../GT5/src/menu/gt5_menu_ui.cpp#L106): The text as it fits: a little smaller, and if that isn't enough cut after a whole character, with "...". Cuts are counted: the picture test wants none.
- [`gt5m::put(ImDrawList* dl, ImFont* f, float px, float x, float y, ImU32 col, const char* text, ...)`](../../GT5/src/menu/gt5_menu_ui.cpp#L130): At height y (its middle); where: 0 from x on, 1 around x, 2 up to x. Returns its width.
- [`gt5m::chevron(ImDrawList* dl, float x, float y, float r, int dir, ImU32 col)`](../../GT5/src/menu/gt5_menu_ui.cpp#L139)
- [`gt5m::round_arrow(ImDrawList* dl, float x, float y, float r, ImU32 col)`](../../GT5/src/menu/gt5_menu_ui.cpp#L145): Take it back: an arrow that goes round, against the clock.
- [`gt5m::small_clock(ImDrawList* dl, float x, float y, float r, ImU32 col)`](../../GT5/src/menu/gt5_menu_ui.cpp#L154): From the next start on: a clock.
- [`gt5m::hit(ImGuiKey a, ImGuiKey b, bool repeat = false)`](../../GT5/src/menu/gt5_menu_ui.cpp#L170)
- [`gt5m::keys_now(const PadEdges& pad)`](../../GT5/src/menu/gt5_menu_ui.cpp#L172)
- [`gt5m::hand_now()`](../../GT5/src/menu/gt5_menu_ui.cpp#L196)
- [`gt5m::cap_text(Cap c, Hand h)`](../../GT5/src/menu/gt5_menu_ui.cpp#L197)
- [`gt5m::cap_width(Cap c, Hand h, float k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L214)
- [`gt5m::cap_draw(ImDrawList* dl, Cap c, Hand h, float x, float y, float k, float alpha = 1.0f)`](../../GT5/src/menu/gt5_menu_ui.cpp#L220)
- [`gt5m::hints_draw(ImDrawList* dl, const Hint* h, int n, float x0, float x1, float y)`](../../GT5/src/menu/gt5_menu_ui.cpp#L242): Drawn from x0 on, as small as it takes to end before x1. Returns the one the mouse clicked.
- [`gt5m::sheet(const char* name, const ImRect& r)`](../../GT5/src/menu/gt5_menu_ui.cpp#L277): A window of Dear ImGui's that only draws: where, how big, how far seen through.
- [`gt5m::line_height(const std::vector<Line>& l)`](../../GT5/src/menu/gt5_menu_ui.cpp#L306)
- [`gt5m::lead(ImDrawList* dl, const ImRect& box, const std::vector<Line>& lines, ListView* v, ...)`](../../GT5/src/menu/gt5_menu_ui.cpp#L309): The lines in `box`; what was pressed on which. The mouse takes a line by passing over it, the keys from where that left it.
- [`gt5m::settles(const ListRow& r)`](../../GT5/src/menu/gt5_menu_ui.cpp#L419)
- [`gt5m::settle(bool now)`](../../GT5/src/menu/gt5_menu_ui.cpp#L425)
- [`gt5m::rows_look()`](../../GT5/src/menu/gt5_menu_ui.cpp#L431)
- [`gt5m::open_sub(int sub)`](../../GT5/src/menu/gt5_menu_ui.cpp#L443)
- [`gt5m::open_parts(const ListRow* whole)`](../../GT5/src/menu/gt5_menu_ui.cpp#L464)
- [`gt5m::act(const char* id)`](../../GT5/src/menu/gt5_menu_ui.cpp#L466): What a row without a value does, and the word in its value's place: the key that does the same.
- [`gt5m::key_of(const char* id)`](../../GT5/src/menu/gt5_menu_ui.cpp#L476)
- [`gt5m::tab_page(ImDrawList* dl, const ImRect& box, const Keys& k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L486)
- [`gt5m::save_keys()`](../../GT5/src/menu/gt5_menu_ui.cpp#L555)
- [`gt5m::save_wheel()`](../../GT5/src/menu/gt5_menu_ui.cpp#L561)
- [`gt5m::head_line(const char* name)`](../../GT5/src/menu/gt5_menu_ui.cpp#L572)
- [`gt5m::keys_page(ImDrawList* dl, const ImRect& box, const Keys& k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L574)
- [`gt5m::contains_nocase(const char* text, const char* part)`](../../GT5/src/menu/gt5_menu_ui.cpp#L607): text contains part (both as typed), ignoring case
- [`gt5m::wheel_wait(const gt5_menu_wheel& w, bool have)`](../../GT5/src/menu/gt5_menu_ui.cpp#L620): The button or pedal the menu waits for: what went down since the wait began.
- [`gt5m::wheel_page(ImDrawList* dl, const ImRect& box, const Keys& k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L686)
- [`gt5m::radar_radius(float size)`](../../GT5/src/menu/gt5_menu_ui.cpp#L783)
- [`gt5m::radar_centre(float W, float H, float R, int pos, float x, float y)`](../../GT5/src/menu/gt5_menu_ui.cpp#L788)
- [`gt5m::menu_text(const char* en, const char* zh)`](../../GT5/src/menu/gt5_menu_ui.cpp#L800): \[photo\] \[campath\] Photo Mode's and the camera path's own words in the menu's language (gt5\_photo.h).
- [`gt5m::lang_column()`](../../GT5/src/menu/gt5_menu_ui.cpp#L803): The menu's language as a column of the list's names (gt5\_menu\_rows.h).
- [`gt5m::ui_set_lang(const char* code)`](../../GT5/src/menu/gt5_menu_ui.cpp#L817): A language of the game's (PS3\_LANG), or "" for the system's. English where the menu hasn't it.
- [`gt5m::ui_apply_style(float scale)`](../../GT5/src/menu/gt5_menu_ui.cpp#L835): Photo Mode's panel and the camera path are the only ones left with Dear ImGui's own windows.
- [`gt5m::ui_opened()`](../../GT5/src/menu/gt5_menu_ui.cpp#L850)
- [`gt5m::ui_closing()`](../../GT5/src/menu/gt5_menu_ui.cpp#L869)
- [`gt5m::ui_goto(int page, int sub)`](../../GT5/src/menu/gt5_menu_ui.cpp#L870)
- [`gt5m::ui_goto_row(const char* id)`](../../GT5/src/menu/gt5_menu_ui.cpp#L880)
- [`gt5m::ui_key_taken(const char* name)`](../../GT5/src/menu/gt5_menu_ui.cpp#L889)
- [`gt5m::ui_build(const PadEdges& pad)`](../../GT5/src/menu/gt5_menu_ui.cpp#L897)
- [`gt5m::question(const PadEdges& pad, const char* title, const char* under, const char* const* button, ...)`](../../GT5/src/menu/gt5_menu_ui.cpp#L988): A few words, a dim line under them, and one or two buttons side by side in the middle of the picture. Returns the button pressed, -1 = none, -2 = Esc or Circle.
- [`gt5m::ui_build_quit(const PadEdges& pad)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1031): Before the game quits (Square or Q in the menu, Esc, the window's X, Alt+F4): No has the focus. The game writes its save at its own moments (after a race's results, in the menus)
- [`gt5m::ui_build_ask(const PadEdges& pad)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1043): \[ask\] A message of the PS3's own system: the game's words (or the system's own for an error) and its buttons, with the focus where the game puts the cursor. Circle or Esc closes it only when the game allows that.
- [`gt5m::count_now(bool details)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1078): Twice a second: the pictures that reached the screen in the last half second, whoever made them.
- [`gt5m::P(float v)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1102): The counter is one line in the outermost corner. The game keeps the margin of an old TV free all round: its clock and lap times begin at 2.8 % of the picture's height, so nothing of it is covered.
- [`gt5m::ui_osd_same(bool details)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1106): The number changes twice a second at most. The line of the last pictures changes with each of them: drawn with every picture up to 80 a second, above that with every second or third.
- [`gt5m::ui_build_osd(bool details)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1112)
- [`gt5m::ui_ready()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1156)
- [`gt5m::ui_build_hint(float alpha)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1181): Once in the life of an installation: which key opens the menu.
- [`gt5m::ui_spoken_moves()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1217)
- [`gt5m::spoken(const char* t, bool after)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1218)
- [`gt5m::ui_road_due()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1244)
- [`gt5m::ui_build_road()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1250)
- [`gt5m::ui_build_notices()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1279)
- [`gt5m::sc_cap(ImDrawList* dl, int bit, float x, float y, float a)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1303)
- [`gt5m::ui_build_shortcuts(const unsigned char* at)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1327)
- [`gt5m::ui_song_volume()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1390): the volume was changed (the window's thread)
- [`gt5m::ui_song(bool can, bool race, bool display)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1392): race: the player drives; display: with the race's display on the screen
- [`gt5m::ui_song_beyond_latin()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1461): (Latin with its accents ends below U+0250)
- [`gt5m::song_volume()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1469)
- [`gt5m::song_volume_shown(int v, float t)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1471): it glides to a new volume
- [`gt5m::song_horn(ImDrawList* dl, float x, float y, float m, int v, ImU32 col)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1479): a loudspeaker, y its middle
- [`gt5m::song_head()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1488)
- [`gt5m::grey(int v, float a)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1490)
- [`gt5m::song_lamps(ImDrawList* dl, float x, float y, float w, float h, float t, ImU32 lit, ImU32 unlit)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1494): Six columns of eight lamps that dance. The bars: what is heard now, from the kick drum to the hi-hats; without nonstop music that isn't known and they only dance.
- [`gt5m::song_canvas(float* u, float* top)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1510): a pixel of the 1080 high canvas, and where the picture begins
- [`gt5m::song_left(bool driving, float u)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1518): the race display's left gauge: 33 in from the picture's edge
- [`gt5m::song_glass(ImDrawList* dl, float x, float y, float w, float h, float u, float k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1531): One of the race display's panels: dark glass with a thin bright edge.
- [`gt5m::song_slide(ImDrawList* dl, float px, float x, float y, float room, ImU32 col, const char* s, ...)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1550): A text in a room of its own: one too long for it stands for 2 seconds, slides by to the left with itself behind it, and stands for 5 before it does so again. gone: the seconds since it began.
- [`gt5m::song_race(float k, float t)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1573): Panels in line with the race display's own, above them; the volume is its fuel gauge.
- [`gt5m::song_shop(float k, float t)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1631): A box as the Tuning Shop's: a grey bar with what it is, under it the thing and, in blue, a number.
- [`gt5m::song_tab(ImDrawList* dl, float x, float y, float w, float u, float k)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1676): One of the tabs in the menus' status row, x and w as the game has them (its edge stands 1.3 inside): the sides come out of nothing on the way down, the glass turns light at the bottom.
- [`gt5m::song_bar(float k, float out, float t, float left)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1691): The song as one more tab of the menus' status row, left of its first one; the volume is a gauge like the levels' there. left: where the row begins, from the middle of the picture. out
- [`gt5m::song_menu(float k, float t)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1784): In the menus: the tab where the menu has the row, the box where it hasn't. While the next menu loads there is no row for a moment: the tab goes with it and comes back
- [`gt5m::ui_build_song(bool driving)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1816)
- [`gt5m::ui_build_passcard()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1855)
- [`gt5m::class_colour(int c)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1885): \[classes\] A, B, C; on the radar too: there the car's colour says the class, the marks at the rim how close it is.
- [`gt5m::class_of_car(int entry, ImVec4* body)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1886)
- [`gt5m::ui_build_classes()`](../../GT5/src/menu/gt5_menu_ui.cpp#L1896)
- [`gt5m::ui_build_chat(const Gt5ChatShow& c)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1942): Voting: the three words, a bar and the votes for each, the seconds left. Then: what won, and how much longer it lasts. The words are what the viewers type, the same in every language
- [`gt5m::ui_build_rules(const Gt5RulesShow& r, bool below)`](../../GT5/src/menu/gt5_menu_ui.cpp#L1997)
- [`gt5m::ui_build_car(bool inputs, bool delta)`](../../GT5/src/menu/gt5_menu_ui.cpp#L2021): The car's numbers come from gt5\_telemetry.cpp (read from the game once per update of its driver). Both displays are off unless switched on (GT5\_HUD\_INPUTS, GT5\_HUD\_DELTA) and are not drawn with the HUD hidden.
- [`gt5m::radar_close(const Gt5RadarCar& o)`](../../GT5/src/menu/gt5_menu_ui.cpp#L2084): How close a car is to touching the player's, for the cone: 1 touching, 0 or less not close. Beside: overlapping lengthwise and up to 1.6 m between the sides (the standard look's amber: \|ahead\| \< 4.6, \|right\| \< 3.5)
- [`gt5m::radar_fan(ImDrawList* dl, ImVec2 p, float th, float half, float len, ImVec4 col_in, ImVec4 col_out)`](../../GT5/src/menu/gt5_menu_ui.cpp#L2093): A fan from p toward the angle th (radians as on the screen: 0 right, pi/2 down), half wide to each side, len long: col\_in at p, turning to col\_out and fading to nothing at its end and at its two sides.
- [`gt5m::radar_box(ImDrawList* dl, ImVec2 p, float ux, float uy, float hl, float hw, ImU32 col)`](../../GT5/src/menu/gt5_menu_ui.cpp#L2122): A car as a box with rounded corners around p, its front along (ux, uy) on the screen, half hl long and hw wide.
- [`gt5m::ui_radar_fading()`](../../GT5/src/menu/gt5_menu_ui.cpp#L2136)
- [`gt5m::ui_build_radar(const RadarLook& look, bool on)`](../../GT5/src/menu/gt5_menu_ui.cpp#L2138)

## gt5_menu_vk.cpp

[GT5/src/menu/gt5\_menu\_vk.cpp](../../GT5/src/menu/gt5_menu_vk.cpp), 773 lines

The in-game settings menu drawn with Vulkan (the API in gt5\_menu\_vk.h). The window, the input, the sizes and what is drawn are shared with the Direct3D 12 renderer (gt5\_menu.cpp, gt5\_menu\_ui.cpp); this file has only the drawing. Dear ImGui's Vulkan renderer backend (imgui\_impl\_vulkan, with VK\_NO\_PROTOTYPES: every function from the renderer's loader) is used as it is.

In the log: `[menu]`

- [`gt5m::fail(const char* what, VkResult r)`](../../GT5/src/menu/gt5_menu_vk.cpp#L172)
- [`gt5m::memory_type(uint32_t bits, VkMemoryPropertyFlags want, uint32_t* out)`](../../GT5/src/menu/gt5_menu_vk.cpp#L178)
- [`gt5m::wait_own()`](../../GT5/src/menu/gt5_menu_vk.cpp#L186): Waits for every command buffer of the menu's own that may still run (the overlay's draws).
- [`gt5m::overlay_pass_create()`](../../GT5/src/menu/gt5_menu_vk.cpp#L196): Cleared to transparent, drawn by Dear ImGui, then read by the composite pass (any later submission: the dependencies to and from "outside" cover the other threads' command buffers too).
- [`gt5m::overlay_destroy()`](../../GT5/src/menu/gt5_menu_vk.cpp#L233)
- [`gt5m::overlay_create(uint32_t w, uint32_t h)`](../../GT5/src/menu/gt5_menu_vk.cpp#L243)
- [`gt5m::composite_objects_create()`](../../GT5/src/menu/gt5_menu_vk.cpp#L292)
- [`gt5m::composite_pass_create(VkFormat fmt)`](../../GT5/src/menu/gt5_menu_vk.cpp#L323): The pass over a swap chain image: it comes from the frame's copy (TRANSFER\_DST\_OPTIMAL), keeps what is there, takes the overlay over it, and is left ready to present.
- [`gt5m::composite_pass_destroy()`](../../GT5/src/menu/gt5_menu_vk.cpp#L406)
- [`gt5m::swapchain_release()`](../../GT5/src/menu/gt5_menu_vk.cpp#L414)
- [`gt5m::imgui_loader(const char* name, void*)`](../../GT5/src/menu/gt5_menu_vk.cpp#L426)
- [`gt5m::vk_new_frame()`](../../GT5/src/menu/gt5_menu_vk.cpp#L427)
- [`gt5m::check_result(VkResult r)`](../../GT5/src/menu/gt5_menu_vk.cpp#L428)
- [`gt5m::objects_destroy()`](../../GT5/src/menu/gt5_menu_vk.cpp#L430)
- [`gt5_menu_vk_init(const gt5_menu_vk_init_info* info)`](../../GT5/src/menu/gt5_menu_vk.cpp#L461)
- [`gt5_menu_vk_shutdown(void)`](../../GT5/src/menu/gt5_menu_vk.cpp#L531)
- [`gt5_menu_vk_swapchain(VkFormat format, uint32_t width, uint32_t height, uint32_t count, const VkImage* images)`](../../GT5/src/menu/gt5_menu_vk.cpp#L555)
- [`gt5_menu_vk_frame(void)`](../../GT5/src/menu/gt5_menu_vk.cpp#L603)
- [`look_if_on(VkCommandBuffer cb, uint32_t i)`](../../GT5/src/menu/gt5_menu_vk.cpp#L680): \[look\] The colour look over the finished picture, first of all: the screenshot, the recording and the menu's glass have it.
- [`shot_if_wanted(VkCommandBuffer cb, uint32_t i)`](../../GT5/src/menu/gt5_menu_vk.cpp#L693): \[shot\] The picture as it is now, before the menu and the notices are laid over it. Called from the renderer's C code: nothing may be thrown past here.
- [`rec_if_running(VkCommandBuffer cb, uint32_t i)`](../../GT5/src/menu/gt5_menu_vk.cpp#L706): \[rec\] The recording's picture, taken where the screenshot is. A wish nobody can grant is left standing: core\_build\_frame says so.
- [`photo_if_open(VkCommandBuffer cb, uint32_t i, int made)`](../../GT5/src/menu/gt5_menu_vk.cpp#L719): \[photo\] Photo Mode: this picture is added to the photo, and the photo so far is shown in its place, after the screenshot and the recording (they keep the live picture) and under the menu.
- [`gt5_menu_vk_swapchain_usage(VkImageUsageFlags usage)`](../../GT5/src/menu/gt5_menu_vk.cpp#L737)
- [`gt5_menu_vk_composite(VkCommandBuffer cb, uint32_t image_index, int made)`](../../GT5/src/menu/gt5_menu_vk.cpp#L739)

## gt5_menu_win.h

[GT5/src/menu/gt5\_menu\_win.h](../../GT5/src/menu/gt5_menu_win.h), 111 lines

The window calls the in-game menu makes, on Windows and everywhere else.

On Windows this is \<windows.h\> and \<d3d12.h\>, as the menu's files have always used them. On Linux the same few names exist here: the window messages the menu understands, the key codes, and the calls it makes for the keyboard, the pointer and the window, each with an SDL2 body in gt5\_menu\_sdl.cpp. That file also turns the window's SDL events into those messages, so gt5\_menu.cpp and the pages are the same code on both. The locks, clocks and atomics come from the runtime's win32\_compat.h.

GT5\_MENU\_SDL on Windows: the SDL side built there, for its test (GT5/linux/test\_menu\_sdl.cpp).

- [`OffsetRect(RECT* r, int dx, int dy)`](../../GT5/src/menu/gt5_menu_win.h#L56)

## gt5_menustyle.cpp

[GT5/src/menu/gt5\_menustyle.cpp](../../GT5/src/menu/gt5_menustyle.cpp), 93 lines

Other colours for the game's menus. GT5\_MENU\_STYLE: bright, night, classic; empty = the game's own.

The menus are pictures: the panels, buttons and backdrops are dark drawings, with white or black text in between that the scripts place. A widget's colour alone changes little of that, and another backdrop would leave text on it that can't be read. So the style works on the finished picture: a shade of grey becomes the style's shade for that lightness, and what a colour has beyond grey is laid on top. The shades only ever get lighter from black to white, so whatever could be told apart still can, on every page and in every release. Strong colours (a car, a photo, a warning) are left mostly alone.

The pass is the colour look's: the style is a table like a .cube file's (gt5\_look\_files.cpp puts it there).

- [`gt5look::unit(float v)`](../../GT5/src/menu/gt5_menustyle.cpp#L38)
- [`gt5look::style_of(const char* name)`](../../GT5/src/menu/gt5_menustyle.cpp#L42)
- [`gt5look::style_colour(int style, const float in[3], float out[3])`](../../GT5/src/menu/gt5_menustyle.cpp#L53)
- [`gt5look::style_table(int style, const float* own, unsigned own_n, float own_mix, std::vector<float>* rgb, ...)`](../../GT5/src/menu/gt5_menustyle.cpp#L74)
- [`gt5look::style_menus(long long view_age_ms)`](../../GT5/src/menu/gt5_menustyle.cpp#L90)

## gt5_menustyle.h

[GT5/src/menu/gt5\_menustyle.h](../../GT5/src/menu/gt5_menustyle.h), 24 lines

Other colours for the game's menus (GT5\_MENU\_STYLE): a colour table for the look's pass (gt5\_look\_dx12.h) that is in use while the game shows its menus. No race, replay or start grid is drawn with it.

## gt5_party_ui.cpp

[GT5/src/menu/gt5\_party\_ui.cpp](../../GT5/src/menu/gt5_party_ui.cpp), 195 lines

The party games' panel (GT5\_PARTY): the game and its clock, what one is just now, who leads, and the last piece of news. At the left, above the middle, while the player drives. What it shows comes from gt5\_party.cpp, on every renderer the menu draws on.

- [`gt5m::PS(float v)`](../../GT5/src/menu/gt5_party_ui.cpp#L27)
- [`gt5m::DT(const char* en, const char* zh)`](../../GT5/src/menu/gt5_party_ui.cpp#L30): As gt5\_menu\_ui.cpp's T(): Chinese, or the English looked up in the language's table (GT5/lang/\<code\>.txt).
- [`gt5m::with(const char* f, const char* a, const char* b =)`](../../GT5/src/menu/gt5_party_ui.cpp#L45)
- [`gt5m::clock_text(int ms)`](../../GT5/src/menu/gt5_party_ui.cpp#L51)
- [`gt5m::score_text(const State& s, const Row& r)`](../../GT5/src/menu/gt5_party_ui.cpp#L58)
- [`gt5m::name_of(const State& s, int i)`](../../GT5/src/menu/gt5_party_ui.cpp#L65)
- [`gt5m::first_as(const State& s, uint8_t role)`](../../GT5/src/menu/gt5_party_ui.cpp#L66)
- [`gt5m::title(uint8_t game)`](../../GT5/src/menu/gt5_party_ui.cpp#L68)
- [`gt5m::big(const View& v, ImVec4* col)`](../../GT5/src/menu/gt5_party_ui.cpp#L74): The big line: what one is or does now.
- [`gt5m::news_text(const State& s)`](../../GT5/src/menu/gt5_party_ui.cpp#L96)
- [`gt5m::small_line(const View& v)`](../../GT5/src/menu/gt5_party_ui.cpp#L108)
- [`gt5m::party_hud_on()`](../../GT5/src/menu/gt5_party_ui.cpp#L128)
- [`gt5m::ui_build_party()`](../../GT5/src/menu/gt5_party_ui.cpp#L134)

## gt5_photo.cpp

[GT5/src/menu/gt5\_photo.cpp](../../GT5/src/menu/gt5_photo.cpp), 923 lines

Photo Mode in the free camera, in any race or replay, Arcade included (asked for on 17 Dec 2026; GT5's own Photo Mode is only in GT Mode's replays and Photo Travel). UTF-8.

Settings: `GT5_PHOTO_APERTURE`, `GT5_PHOTO_BORDER`, `GT5_PHOTO_CAPTION`, `GT5_PHOTO_CROP`, `GT5_PHOTO_HOLD`, `GT5_PHOTO_PAN`, `GT5_PHOTO_SAMPLES`, `GT5_PHOTO_SHUTTER`, `GT5_PHOTO_SIZE`

In the log: `[photo]`

- [`rsx_fg_shows(void)`](../../GT5/src/menu/gt5_photo.cpp#L85)
- [`gt5m::TX(const char* en, const char* zh)`](../../GT5/src/menu/gt5_photo.cpp#L166)
- [`gt5m::clampd(double v, double lo, double hi)`](../../GT5/src/menu/gt5_photo.cpp#L173)
- [`gt5m::camera_on()`](../../GT5/src/menu/gt5_photo.cpp#L175)
- [`gt5m::read_settings(bool now)`](../../GT5/src/menu/gt5_photo.cpp#L178): The settings from settings.bat (the F1 rows and the launcher write them), at most twice a second.
- [`gt5m::hud_restore()`](../../GT5/src/menu/gt5_photo.cpp#L207)
- [`gt5m::open_panel()`](../../GT5/src/menu/gt5_photo.cpp#L213)
- [`gt5m::close_panel()`](../../GT5/src/menu/gt5_photo.cpp#L230)
- [`gt5m::taking()`](../../GT5/src/menu/gt5_photo.cpp#L241): While a larger photo is taken, for half a minute and more, none of these does anything: each would be the end of it, without a word. (What ends it is the camera moved, or the panel closed.)
- [`gt5m::step_aperture(int dir, bool wrap)`](../../GT5/src/menu/gt5_photo.cpp#L244): The opening one stop wider (+1: more blur) or narrower (-1), wrapping when asked to; kept in settings.bat.
- [`gt5m::step_size()`](../../GT5/src/menu/gt5_photo.cpp#L259)
- [`gt5m::step_shutter()`](../../GT5/src/menu/gt5_photo.cpp#L269): The shutter's next time, round to "none" after the longest; and the camera's part in it. Only while there is something to streak.
- [`gt5m::swap_with_car()`](../../GT5/src/menu/gt5_photo.cpp#L279)
- [`gt5m::aperture_keep()`](../../GT5/src/menu/gt5_photo.cpp#L291): The opening, the size and the shutter the keys chose, into settings.bat (the menu's thread, as the F1 rows write it). The value goes in before the mark comes off, so read\_settings() never takes the old one back.
- [`gt5m::scale_focus(double k)`](../../GT5/src/menu/gt5_photo.cpp#L322)
- [`gt5m::take()`](../../GT5/src/menu/gt5_photo.cpp#L334)
- [`gt5m::set_lens(unsigned k, double fnum, double focus, unsigned w, unsigned h, int times = 1, ...)`](../../GT5/src/menu/gt5_photo.cpp#L343): The free camera is given picture k's point of the lens. The part of a pixel the picture moves: within one of the photo's, of which a larger one has `times` in the window's; x and y
- [`gt5m::lens_off()`](../../GT5/src/menu/gt5_photo.cpp#L356)
- [`gt5m::memory_free_mb()`](../../GT5/src/menu/gt5_photo.cpp#L366)
- [`gt5m::big_end()`](../../GT5/src/menu/gt5_photo.cpp#L388): The points' pictures, up to a gigabyte, are let go by whoever is the last to have to do with them: big\_end, or the writing thread when it has put its one by (big\_put\_by).
- [`gt5m::big_put_by(bool over)`](../../GT5/src/menu/gt5_photo.cpp#L401)
- [`gt5m::big_ask(int drawn)`](../../GT5/src/menu/gt5_photo.cpp#L411): The renderer is asked for `drawn` times the window's lines.
- [`gt5m::big_less()`](../../GT5/src/menu/gt5_photo.cpp#L423): No room for it, or it isn't drawn so: half of it. If even the window's own lines don't come there is no photo.
- [`gt5m::big_start(int size, unsigned w, unsigned h, unsigned samples)`](../../GT5/src/menu/gt5_photo.cpp#L429)
- [`gt5m::lens_there()`](../../GT5/src/menu/gt5_photo.cpp#L447): The game draws by the point it was given. One that is never asked for (no 3D view is drawn) isn't waited for.
- [`gt5m::big_point(double fnum, double focus, unsigned w, unsigned h, unsigned settle)`](../../GT5/src/menu/gt5_photo.cpp#L455): The next of the photo's points: where in the window's pixel it lies, taken by the step into the window and by moving the picture.
- [`gt5m::big_plan(unsigned w, unsigned h, unsigned samples, unsigned hold, double fnum, double focus, ...)`](../../GT5/src/menu/gt5_photo.cpp#L468): One picture while a larger photo is taken. false: it is over (done, or there is none). lost: what this point was made of so far is gone.
- [`gt5m::photo_key(unsigned vk, bool repeat)`](../../GT5/src/menu/gt5_photo.cpp#L531)
- [`gt5m::photo_take_key()`](../../GT5/src/menu/gt5_photo.cpp#L553)
- [`gt5m::photo_pad(bool usable, unsigned buttons)`](../../GT5/src/menu/gt5_photo.cpp#L560)
- [`gt5m::photo_panel_shown()`](../../GT5/src/menu/gt5_photo.cpp#L594)
- [`gt5m::photo_renderer(PhotoCan can)`](../../GT5/src/menu/gt5_photo.cpp#L604)
- [`gt5m::photo_wanted()`](../../GT5/src/menu/gt5_photo.cpp#L606)
- [`gt5m::photo_plan(unsigned w, unsigned h, gt5photogpu::Frame* f)`](../../GT5/src/menu/gt5_photo.cpp#L608)
- [`gt5m::photo_save_failed()`](../../GT5/src/menu/gt5_photo.cpp#L694)
- [`gt5m::photo_ready(bool can)`](../../GT5/src/menu/gt5_photo.cpp#L706)
- [`gt5m::photo_lost()`](../../GT5/src/menu/gt5_photo.cpp#L710): The average starts again with the next picture. Where that never helps (no room for it on the card) a photo asked for comes to an end: after four seconds or so, one try every few pictures.
- [`gt5m::screen16()`](../../GT5/src/menu/gt5_photo.cpp#L720): The screen's curve back on, at 16 bits: by a table over the root of the light, a step of which is never more than one of the 65536.
- [`gt5m::big_part(const float* rgba, unsigned w, unsigned h, size_t pitch, unsigned point, unsigned times)`](../../GT5/src/menu/gt5_photo.cpp#L731): On a thread of the renderer's: one point's picture of a larger photo. true: the last one, all are there.
- [`gt5m::photo_written(const float* rgba, unsigned w, unsigned h, size_t pitch)`](../../GT5/src/menu/gt5_photo.cpp#L747): On a thread of the renderer's: the photo's rows in light, to the files.
- [`gt5m::photo_shot_framed(const std::filesystem::path& file, const uint8_t* bgr, unsigned w, unsigned h)`](../../GT5/src/menu/gt5_photo.cpp#L829): \[shot\] The screenshot key's picture, written: a framed copy beside it when a crop, a border or a caption is chosen (the screenshot's thread).
- [`gt5m::ui_build_photo()`](../../GT5/src/menu/gt5_photo.cpp#L852)

## gt5_photo.h

[GT5/src/menu/gt5\_photo.h](../../GT5/src/menu/gt5_photo.h), 46 lines

Photo Mode in the free camera (gt5\_photo.cpp) and \[campath\] the free camera's camera path (gt5\_camera\_path.cpp): what the menu's files call. Menu side only (the camera path on Windows alone: gt5\_menu\_sdl.cpp answers for it on Linux); the free camera itself is GT5/src/gt5\_freecam.cpp.

## gt5_photo_dx12.cpp

[GT5/src/menu/gt5\_photo\_dx12.cpp](../../GT5/src/menu/gt5_photo_dx12.cpp), 513 lines

Photo Mode's work on the finished picture (see gt5\_photo\_dx12.h). UTF-8.

In the log: `[photo]`

- [`gt5photogpu::fail(const char* why)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L86)
- [`gt5photogpu::trans(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L92)
- [`gt5photogpu::formats_of(DXGI_FORMAT f, DXGI_FORMAT* typeless, DXGI_FORMAT* plain)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L105): The copy's own format and the plain view it is read through.
- [`gt5photogpu::is_srgb_view(DXGI_FORMAT f)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L119)
- [`gt5photogpu::old_tick()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L124)
- [`gt5photogpu::retire(ID3D12Resource** r)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L131): A texture lists in flight may still read waits a few frames before it goes. false: no place free now.
- [`gt5photogpu::pso_desc(ID3DBlob* ps, DXGI_FORMAT target)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L139)
- [`gt5photogpu::prev_pso_for(DXGI_FORMAT fmt)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L157)
- [`gt5photogpu::no_room(unsigned long long mb)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L169)
- [`gt5photogpu::targets_for(const D3D12_RESOURCE_DESC& bb)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L178): The copy and the average at the back buffer's size. false: not now (try next frame) or never (after fail()).
- [`gt5photogpu::kept_for()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L229)
- [`gt5photogpu::draw_setup(ID3D12GraphicsCommandList* l, ID3D12PipelineState* pso, ...)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L243)
- [`gt5photogpu::run(ID3D12Resource* rb, D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp, UINT64 total, ...)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L258)
- [`gt5photogpu::init(ID3D12Device* dev)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L282)
- [`gt5photogpu::shutdown()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L344)
- [`gt5photogpu::format_ok(DXGI_FORMAT f, const char** why)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L366)
- [`gt5photogpu::busy()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L374)
- [`gt5photogpu::save_pending()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L375)
- [`gt5photogpu::idle()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L377)
- [`gt5photogpu::record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L389)
- [`gt5photogpu::submitted(ID3D12Fence* fence, UINT64 value, Done done)`](../../GT5/src/menu/gt5_photo_dx12.cpp#L488)
- [`gt5photogpu::cancel()`](../../GT5/src/menu/gt5_photo_dx12.cpp#L504)

## gt5_photo_dx12.h

[GT5/src/menu/gt5\_photo\_dx12.h](../../GT5/src/menu/gt5_photo_dx12.h), 34 lines

Photo Mode's work on the finished picture (Direct3D 12): the pictures of a photo are added up in light, the average so far is shown in their place while it grows, and the finished photo is read back for the files. Used by gt5\_menu\_dx12.cpp only; what to do each frame comes from gt5\_photo.cpp.

## gt5_photo_file.cpp

[GT5/src/menu/gt5\_photo\_file.cpp](../../GT5/src/menu/gt5_photo_file.cpp), 371 lines

\[plook\] a framed copy of a picture (see gt5\_photo\_file.h). UTF-8.

The framed copy is made on the CPU, row by row as the file is written: the crop is a part of the picture's rows, the border a fill around them. Only the caption's box is drawn beforehand, over what lies under it. Windows draws the text itself (GDI, the "Segoe UI" font, which brings other scripts' fonts along by itself); elsewhere the menu's own fonts are used, with the reader of font files that Dear ImGui brings along.

- [`gt5photofile::crop_aspect(int crop)`](../../GT5/src/menu/gt5_photo_file.cpp#L37): The shape of a crop, width over height (0 = none).
- [`gt5photofile::wide(const char* s, UINT cp)`](../../GT5/src/menu/gt5_photo_file.cpp#L56)
- [`gt5photofile::utf8(const std::wstring& w)`](../../GT5/src/menu/gt5_photo_file.cpp#L64)
- [`gt5photofile::clean(const char* s)`](../../GT5/src/menu/gt5_photo_file.cpp#L73): settings.bat is UTF-8 (the launcher and the menu write it so); a line typed in another code page by hand is read in Windows' own, as the screenshot folder's name is.
- [`gt5photofile::date_text(const std::tm& when)`](../../GT5/src/menu/gt5_photo_file.cpp#L76): The date (and time) a picture was taken, in the player's own way of writing dates.
- [`gt5photofile::draw_text(Patch* p, const std::string& text, int height_px, Box b, bool right, const uint8_t* rgb, ...)`](../../GT5/src/menu/gt5_photo_file.cpp#L89): One line of text in a box of the patch (b: in its own pixels), by GDI. shadow: a dark copy `step` down and right first (text over the picture itself).
- [`gt5photofile::clean(const char* s)`](../../GT5/src/menu/gt5_photo_file.cpp#L134)
- [`gt5photofile::date_text(const std::tm& when)`](../../GT5/src/menu/gt5_photo_file.cpp#L136)
- [`gt5photofile::Fonts::Fonts(bool heavy, int height_px)`](../../GT5/src/menu/gt5_photo_file.cpp#L151)
- [`gt5photofile::Fonts::px((float)height_px)`](../../GT5/src/menu/gt5_photo_file.cpp#L151)
- [`gt5photofile::Fonts::~Fonts()`](../../GT5/src/menu/gt5_photo_file.cpp#L152)
- [`gt5photofile::Fonts::open(int i)`](../../GT5/src/menu/gt5_photo_file.cpp#L153)
- [`gt5photofile::Fonts::of(int letter, int* glyph)`](../../GT5/src/menu/gt5_photo_file.cpp#L165): the first font that has the letter; else the first there is
- [`gt5photofile::letters(const std::string& s)`](../../GT5/src/menu/gt5_photo_file.cpp#L178)
- [`gt5photofile::draw_text(Patch* p, const std::string& text, int height_px, Box b, bool right, const uint8_t* rgb, ...)`](../../GT5/src/menu/gt5_photo_file.cpp#L190)
- [`gt5photofile::look_from_settings(const char* crop, const char* border, const char* caption, Look* out)`](../../GT5/src/menu/gt5_photo_file.cpp#L244)
- [`gt5photofile::crop_rect(int crop, unsigned w, unsigned h, unsigned* x, unsigned* y, unsigned* cw, unsigned* ch)`](../../GT5/src/menu/gt5_photo_file.cpp#L259)
- [`gt5photofile::caption_text(const Look& look, const std::tm& when)`](../../GT5/src/menu/gt5_photo_file.cpp#L271)
- [`gt5photofile::frame(const Look& look, const Picture& pic, const std::tm& when, Picture* out)`](../../GT5/src/menu/gt5_photo_file.cpp#L279)
- [`gt5photofile::write_framed(const std::filesystem::path& original, const Look& look, const Picture& pic, ...)`](../../GT5/src/menu/gt5_photo_file.cpp#L351)

## gt5_photo_file.h

[GT5/src/menu/gt5\_photo\_file.h](../../GT5/src/menu/gt5_photo_file.h), 46 lines

\[plook\] a framed copy of any picture (a crop to another shape, a border, a caption), always as a file of its own beside the original, which is never changed: for Photo Mode's photo and the screenshot key's picture (gt5\_photo.cpp). Nothing here knows the menu or the GPU, so a small test program can write pictures with it.

- [`gt5photofile::Look::any()`](../../GT5/src/menu/gt5_photo_file.h#L21)

## gt5_photo_gpu.h

[GT5/src/menu/gt5\_photo\_gpu.h](../../GT5/src/menu/gt5_photo_gpu.h), 24 lines

What Photo Mode (gt5\_photo.cpp) asks of a renderer with a finished picture, for both of them (gt5\_photo\_dx12.cpp, gt5\_photo\_vk.cpp).

## gt5_photo_spirv.h

[GT5/src/menu/gt5\_photo\_spirv.h](../../GT5/src/menu/gt5_photo_spirv.h), 70 lines

Photo Mode's shader as SPIR-V, written by GT5/scripts/look\_spirv.py from gt5\_photo\_vk.cpp. Not edited by hand. Source: ca69308644b10407

## gt5_photo_vk.cpp

[GT5/src/menu/gt5\_photo\_vk.cpp](../../GT5/src/menu/gt5_photo_vk.cpp), 372 lines

Photo Mode's work on the finished picture with Vulkan (see gt5\_photo\_vk.h).

One compute pass: the window's picture is copied out of the swap chain's image, added to the average (in light, 32-bit floats), and the average so far is copied back in its place. Compute, because every driver lets a shader read and write these two formats, while blending into floats is something a driver may lack. A photo to be saved is copied into a buffer of its own behind an event, and a thread waits for the card and writes the file (as gt5\_shot\_vk.cpp does with a screenshot). The average takes 16 bytes a pixel, 133 MB at 3840 x 2160; it goes two seconds after Photo Mode closes.

In the log: `[photo]`

- [`gt5photovk::fail(const char* what)`](../../GT5/src/menu/gt5_photo_vk.cpp#L97)
- [`gt5photovk::is_bgra(VkFormat f)`](../../GT5/src/menu/gt5_photo_vk.cpp#L104)
- [`gt5photovk::knows(VkFormat f)`](../../GT5/src/menu/gt5_photo_vk.cpp#L105)
- [`gt5photovk::memory(const VkMemoryRequirements& mr, std::initializer_list<VkMemoryPropertyFlags> kinds, ...)`](../../GT5/src/menu/gt5_photo_vk.cpp#L108): Memory with what is wanted, the first kind of it there is.
- [`gt5photovk::drop(Img* i)`](../../GT5/src/menu/gt5_photo_vk.cpp#L121)
- [`gt5photovk::make(Img* i, VkFormat fmt)`](../../GT5/src/menu/gt5_photo_vk.cpp#L129)
- [`gt5photovk::common()`](../../GT5/src/menu/gt5_photo_vk.cpp#L147): What doesn't depend on the window: once.
- [`gt5photovk::pictures()`](../../GT5/src/menu/gt5_photo_vk.cpp#L172)
- [`gt5photovk::pictures_drop()`](../../GT5/src/menu/gt5_photo_vk.cpp#L195)
- [`gt5photovk::buffer_drop()`](../../GT5/src/menu/gt5_photo_vk.cpp#L197)
- [`gt5photovk::barrier(VkCommandBuffer cb, VkImage img, VkImageLayout a, VkImageLayout b, ...)`](../../GT5/src/menu/gt5_photo_vk.cpp#L205)
- [`gt5photovk::run(const float* px, uint32_t w, uint32_t h, gt5photogpu::Done done)`](../../GT5/src/menu/gt5_photo_vk.cpp#L215)
- [`gt5photovk::read_back(VkCommandBuffer cb, gt5photogpu::Done done)`](../../GT5/src/menu/gt5_photo_vk.cpp#L233): The average into a buffer of its own; a thread takes it from there.
- [`gt5photovk::init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa)`](../../GT5/src/menu/gt5_photo_vk.cpp#L272)
- [`gt5photovk::swapchain(VkFormat fmt, uint32_t w, uint32_t h, VkImageUsageFlags usage)`](../../GT5/src/menu/gt5_photo_vk.cpp#L284)
- [`gt5photovk::record(VkCommandBuffer cb, VkImage img, const gt5photogpu::Frame& f, gt5photogpu::Done done)`](../../GT5/src/menu/gt5_photo_vk.cpp#L294)
- [`gt5photovk::can_save()`](../../GT5/src/menu/gt5_photo_vk.cpp#L346)
- [`gt5photovk::presented()`](../../GT5/src/menu/gt5_photo_vk.cpp#L348)
- [`gt5photovk::shutdown()`](../../GT5/src/menu/gt5_photo_vk.cpp#L356)

## gt5_photo_vk.h

[GT5/src/menu/gt5\_photo\_vk.h](../../GT5/src/menu/gt5_photo_vk.h), 33 lines

Photo Mode's work on the finished picture with Vulkan: what gt5\_photo\_dx12.h is for Direct3D 12. Used by gt5\_menu\_vk.cpp only, on whichever thread presents (one at a time); what to do each frame comes from gt5\_photo.cpp.

## gt5_png.cpp

[GT5/src/menu/gt5\_png.cpp](../../GT5/src/menu/gt5_png.cpp), 402 lines, tried by [test\_png.cpp](../../GT5/linux/test_png.cpp)

PNG files (see gt5\_png.h).

The picture is cut into strips of whole rows. Each is packed on its own by one of a few threads: the rows are told as differences to their neighbours (PNG's filters), then packed (deflate: repeats, and codes by how often each byte comes), and ended on a whole byte, so the strips put behind each other are one stream as any program expects it. A photo of 16 bits a colour is mostly noise in its lower bytes: it is the codes that make it smaller, hardly the repeats, so the search for those gives up early where there are none.

- [`gt5png::Bits::Bits(std::vector<uint8_t>& o)`](../../GT5/src/menu/gt5_png.cpp#L28)
- [`gt5png::Bits::put(uint32_t bits, unsigned count)`](../../GT5/src/menu/gt5_png.cpp#L29): at most 32
- [`gt5png::Bits::align()`](../../GT5/src/menu/gt5_png.cpp#L35)
- [`gt5png::len_code(unsigned len)`](../../GT5/src/menu/gt5_png.cpp#L44)
- [`gt5png::dist_code(unsigned d)`](../../GT5/src/menu/gt5_png.cpp#L45)
- [`gt5png::code_lengths(const uint32_t* freq, int n, int most, uint8_t* len)`](../../GT5/src/menu/gt5_png.cpp#L48): How long each symbol's code is, for how often it comes: Huffman's tree, flattened where it is deeper than `most`.
- [`gt5png::codes(const uint8_t* len, int n, uint16_t* code)`](../../GT5/src/menu/gt5_png.cpp#L79)
- [`gt5png::Packer::four(const uint8_t* p)`](../../GT5/src/menu/gt5_png.cpp#L98)
- [`gt5png::Packer::hash(uint32_t v)`](../../GT5/src/menu/gt5_png.cpp#L99)
- [`gt5png::Packer::raw(Bits& b, const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_png.cpp#L101): as it is
- [`gt5png::Packer::block(Bits& b, const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_png.cpp#L112): the symbols so far, which stand for the n bytes at p
- [`gt5png::Packer::fresh()`](../../GT5/src/menu/gt5_png.cpp#L167)
- [`gt5png::Packer::pack(const uint8_t* p, size_t n, std::vector<uint8_t>* out)`](../../GT5/src/menu/gt5_png.cpp#L170): n bytes, packed, ended on a whole byte; not the stream's end.
- [`gt5png::Crc::Crc()`](../../GT5/src/menu/gt5_png.cpp#L213)
- [`gt5png::Crc::go(uint32_t c, const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_png.cpp#L218)
- [`gt5png::crc_table()`](../../GT5/src/menu/gt5_png.cpp#L228)
- [`gt5png::adler(const uint8_t* p, size_t n)`](../../GT5/src/menu/gt5_png.cpp#L231)
- [`gt5png::adler_join(uint32_t one, uint32_t two, uint64_t n)`](../../GT5/src/menu/gt5_png.cpp#L242): of both behind each other; n: how long the second is
- [`gt5png::paeth(int a, int b, int c)`](../../GT5/src/menu/gt5_png.cpp#L249)
- [`gt5png::filter(const uint8_t* row, const uint8_t* up, size_t n, size_t bpp, uint8_t* out, uint8_t* tmp)`](../../GT5/src/menu/gt5_png.cpp#L255): One row of n bytes (bpp a pixel) below `up`, with the filter that leaves the smallest numbers: out\[0\] its name, then the row.
- [`gt5png::big(std::vector<uint8_t>* v, uint32_t x)`](../../GT5/src/menu/gt5_png.cpp#L278)
- [`gt5png::write(const std::filesystem::path& file, unsigned w, unsigned h, unsigned bits, const Row& fetch)`](../../GT5/src/menu/gt5_png.cpp#L282)
- [`gt5png::guarded(const std::filesystem::path& file, unsigned w, unsigned h, unsigned bits, const Row& row)`](../../GT5/src/menu/gt5_png.cpp#L390): Nothing may be thrown past here: the callers are threads of their own.
- [`gt5png::write8(const std::filesystem::path& file, unsigned w, unsigned h, const Row8& row)`](../../GT5/src/menu/gt5_png.cpp#L398)
- [`gt5png::write16(const std::filesystem::path& file, unsigned w, unsigned h, const Row16& row)`](../../GT5/src/menu/gt5_png.cpp#L399)

## gt5_png.h

[GT5/src/menu/gt5\_png.h](../../GT5/src/menu/gt5_png.h), 20 lines, tried by [test\_png.cpp](../../GT5/linux/test_png.cpp)

A picture as a PNG file, 8 or 16 bits a colour: screenshots, photos and their framed copies, the same on every system. Nothing here knows the menu or the graphics card.

## gt5_shortcuts.h

[GT5/src/menu/gt5\_shortcuts.h](../../GT5/src/menu/gt5_shortcuts.h), 105 lines, tried by [test\_shortcuts.cpp](../../GT5/linux/test_shortcuts.cpp)

The port's own actions on a controller: Select held, then a button (GT5\_PAD\_SHORTCUTS; KDBNR78, 30 Dec 2026).

"" off; "1" on with the buttons below; or a list that changes them, "right:songnext,l1:none". While it is on the game gets Select when it is let go, if nothing else was pressed meanwhile and it wasn't held long: a short press does what it always did, a moment later. A button pressed while Select is down is the port's until it is let go; one that was down before stays the game's (the throttle). Start isn't touched: Select + Start opens the menu. Nothing here draws or acts: gt5\_menu.cpp does, GT5/linux/test\_shortcuts.cpp runs it alone.

- [`gt5m::sc_is(const char* text, const char* word)`](../../GT5/src/menu/gt5_shortcuts.h#L23)
- [`gt5m::shortcut_list(const char* text)`](../../GT5/src/menu/gt5_shortcuts.h#L25)
- [`gt5m::shortcut_map(const char* text, const char* rewind = nullptr)`](../../GT5/src/menu/gt5_shortcuts.h#L53): rewind: the button that winds the race back while it is held (GT5\_REWIND\_PAD), null while there is no rewind. It is there without the others too, and has its button before them.
- [`gt5m::shortcut_step(ShortcutHand& h, const ShortcutMap& m, unsigned short buttons, unsigned long long now, ...)`](../../GT5/src/menu/gt5_shortcuts.h#L71): One report of the controller. can: the game has it (no menu, no dialog in front).

## gt5_shot_dx12.cpp

[GT5/src/menu/gt5\_shot\_dx12.cpp](../../GT5/src/menu/gt5_shot_dx12.cpp), 175 lines

The screenshot key (see gt5\_shot\_dx12.h).

The copy is one CopyTextureRegion of the back buffer into a read-back buffer made for this picture, on the list the menu's file sends anyway. Everything slow happens on a thread of its own: it waits for the GPU, reads the buffer, and writes the file (gt5\_shot\_file.cpp). The game's frame pays for the copy only.

In the log: `[shot]`

- [`gt5shot::trans(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/menu/gt5_shot_dx12.cpp#L32)
- [`gt5shot::run(ID3D12Resource* buf, D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp, UINT64 total, bool bgra, ...)`](../../GT5/src/menu/gt5_shot_dx12.cpp#L44)
- [`gt5shot::busy()`](../../GT5/src/menu/gt5_shot_dx12.cpp#L79)
- [`gt5shot::record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, ...)`](../../GT5/src/menu/gt5_shot_dx12.cpp#L81)
- [`gt5shot::submitted(ID3D12Fence* fence, UINT64 value, const wchar_t* folder, void (*done)(const char* name))`](../../GT5/src/menu/gt5_shot_dx12.cpp#L144)
- [`gt5shot::cancel()`](../../GT5/src/menu/gt5_shot_dx12.cpp#L160)
- [`gt5shot::shutdown()`](../../GT5/src/menu/gt5_shot_dx12.cpp#L168)

## gt5_shot_dx12.h

[GT5/src/menu/gt5\_shot\_dx12.h](../../GT5/src/menu/gt5_shot_dx12.h), 30 lines

The screenshot key: the finished picture (Direct3D 12) as a PNG file. The picture is the one the window gets, at the window picture's own size, with the colour look and without the port's menu and notices, which are laid over it afterwards. Used by gt5\_menu\_dx12.cpp only; nothing here knows the menu.

## gt5_shot_file.cpp

[GT5/src/menu/gt5\_shot\_file.cpp](../../GT5/src/menu/gt5_shot_file.cpp), 81 lines

A screenshot's file (see gt5\_shot\_file.h).

In the log: `[shot]`

- [`gt5shot::utf8(const std::filesystem::path& p)`](../../GT5/src/menu/gt5_shot_file.cpp#L11)
- [`gt5shot::now()`](../../GT5/src/menu/gt5_shot_file.cpp#L24)
- [`gt5shot::free_name(const std::filesystem::path& folder, const std::tm& when, const char* suffix, ...)`](../../GT5/src/menu/gt5_shot_file.cpp#L36)
- [`gt5shot::finish_or_throw(const uint8_t* bgr, unsigned w, unsigned h, const std::filesystem::path& folder, ...)`](../../GT5/src/menu/gt5_shot_file.cpp#L53)
- [`gt5shot::finish(const uint8_t* bgr, unsigned w, unsigned h, const std::filesystem::path& folder, ...)`](../../GT5/src/menu/gt5_shot_file.cpp#L71)

## gt5_shot_file.h

[GT5/src/menu/gt5\_shot\_file.h](../../GT5/src/menu/gt5_shot_file.h), 23 lines

A screenshot's file: its name, the PNG, the framed copy and the word in the corner. Used by both renderers' screenshots (gt5\_shot\_dx12.cpp, gt5\_shot\_vk.cpp), on their own threads; the names are Photo Mode's too.

## gt5_shot_vk.cpp

[GT5/src/menu/gt5\_shot\_vk.cpp](../../GT5/src/menu/gt5_shot_vk.cpp), 178 lines

The screenshot key with Vulkan (see gt5\_shot\_vk.h).

One vkCmdCopyImageToBuffer in the command buffer that puts the picture on the screen anyway, and an event set behind it: the renderer submits that command buffer with a fence of its own, which this file never sees, and an event can be asked about from any thread. Everything slow (waiting for the card, the PNG) happens on a thread of its own. The buffer and the event stay until that command buffer has certainly been used again: 16 pictures later, more than the renderer has under way.

In the log: `[shot]`

- [`gt5shotvk::drop()`](../../GT5/src/menu/gt5_shot_vk.cpp#L40)
- [`gt5shotvk::memory_type(uint32_t bits)`](../../GT5/src/menu/gt5_shot_vk.cpp#L49): Memory the processor reads: cached where there is any (reading the other kind takes seconds for a 4K picture).
- [`gt5shotvk::is_bgra(VkFormat f)`](../../GT5/src/menu/gt5_shot_vk.cpp#L61)
- [`gt5shotvk::run(const uint8_t* px, uint32_t w, uint32_t h, bool bgra, std::filesystem::path folder, ...)`](../../GT5/src/menu/gt5_shot_vk.cpp#L63)
- [`gt5shotvk::init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa)`](../../GT5/src/menu/gt5_shot_vk.cpp#L89)
- [`gt5shotvk::knows(VkFormat f)`](../../GT5/src/menu/gt5_shot_vk.cpp#L100)
- [`gt5shotvk::busy()`](../../GT5/src/menu/gt5_shot_vk.cpp#L107)
- [`gt5shotvk::record(VkCommandBuffer cb, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, ...)`](../../GT5/src/menu/gt5_shot_vk.cpp#L109)
- [`gt5shotvk::presented()`](../../GT5/src/menu/gt5_shot_vk.cpp#L164)
- [`gt5shotvk::shutdown()`](../../GT5/src/menu/gt5_shot_vk.cpp#L170)

## gt5_shot_vk.h

[GT5/src/menu/gt5\_shot\_vk.h](../../GT5/src/menu/gt5_shot_vk.h), 36 lines

The screenshot key on the Vulkan renderer: the finished picture out of the swap chain's image, at the window's size, before the port's menu and notices are laid over it. What gt5\_shot\_dx12.h is for Direct3D 12. Used by gt5\_menu\_vk.cpp only, on whichever thread presents (one at a time).
