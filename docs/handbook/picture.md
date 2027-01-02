# What the picture is made of

Light, shadows, rain, trees, crowd, car models, photos, anti-aliasing. 38 files, 683 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [gt5\_smaa.cpp](#gt5_smaacpp) | SMAA 1x: the game's own anti-aliasing (LD\_AA=smaa, the menu's "SMAA"), Direct3D 12. |
| [gt5\_smaa\_spirv.h](#gt5_smaa_spirvh) | SMAA's three compute passes as SPIR-V, written by GT5/scripts/smaa\_spirv.py from smaa\_vk.hlsl and third\_party/smaa/SMAA.hlsl (MIT, its LICENSE.txt). |
| [gt5\_smaa\_vk.cpp](#gt5_smaa_vkcpp) | SMAA 1x for the Vulkan renderer (LD\_AA=smaa), Windows, Linux and the Steam Deck. |
| [gt5\_bspeclight.cpp](#gt5_bspeclightcpp) | "Watching B-Spec" (want 61, 17 Dec 2026). GT5\_BSPEC\_LIGHT=1 |
| [gt5\_bumps.h](#gt5_bumpsh) | Stronger bumps (GT5\_BUMPS=150, 200, 300; 100 = the game as it is) |
| [gt5\_cardirt.cpp](#gt5_cardirtcpp) | How fast cars get dirty and how far, and how easily a contact leaves marks. |
| [gt5\_carlod.cpp](#gt5_carlodcpp) | Car detail: how far away GT5 switches the cars to their simpler models. |
| [gt5\_carshadow.cpp](#gt5_carshadowcpp) | Car shadows only for the nearest cars. Called from gt5\_carlod.cpp's car\_render. |
| [gt5\_crowdsheet.cpp](#gt5_crowdsheetcpp) | The spectators' sheet, drawn thirty times a second instead of in every picture. |
| [gt5\_daylight.cpp](#gt5_daylightcpp) | "Time of day" (PS3\_DAYLIGHT): every track at dawn, by day, at dusk or at night. Off (the track's own light) unless chosen; nothing of the game is touched then. |
| [gt5\_daylight\_rule.h](#gt5_daylight_ruleh) | "Time of day" (PS3\_DAYLIGHT): the parts without a game around them. gt5\_daylight.cpp uses them, linux/test\_daylight.cpp checks them. |
| [gt5\_deck\_shadows.h](#gt5_deck_shadowsh) | The Steam Deck settings (linux/play.sh) shorten the sun's shadows because the cars cast none there. Cars that cast one again need the game's own reach |
| [gt5\_envshadow.cpp](#gt5_envshadowcpp) | The sun shadow map and the cars' reflection cube drawn less often, for slow processors. Written from the game's code alone |
| [gt5\_extradetail.cpp](#gt5_extradetailcpp) | What a race measures once a second, and what may change while it runs. |
| [gt5\_extradetail.h](#gt5_extradetailh) | When a race may have more than a PS3 drew while it runs (trees in the mirrors, smoke) |
| [gt5\_headlamps.cpp](#gt5_headlampscpp) | A car's headlights on whatever the light on the track (PS3\_HEADLIGHTS; the row "Headlights"). Off (the game's own way) unless chosen. |
| [gt5\_highlights.cpp](#gt5_highlightscpp) | GT5\_HIGHLIGHTS=1 (off by default): after a race its best moments are short videos in screenshots\\clips, five at most |
| [gt5\_highlights.h](#gt5_highlightsh) | GT5\_HIGHLIGHTS=1: after a race its best moments are there as short videos (screenshots\\clips, five at most). See gt5\_highlights.cpp. |
| [gt5\_oldshadow.h](#gt5_oldshadowh) | What stands upright on a track of an earlier game throws a shadow (used by gt5\_nearparts.cpp; tested in linux/test\_nearparts.cpp). |
| [gt5\_photo\_math.h](#gt5_photo_mathh) | The arithmetic of Photo Mode's lens and of the camera path, with nothing of Windows, the game or the GPU in it, so a small test program can check it. |
| [gt5\_rain.cpp](#gt5_raincpp) | Rain on any track (GT5\_RAIN=rain, changing, dry; not set = every race has the weather GT5 gave it). |
| [gt5\_roundtrees.cpp](#gt5_roundtreescpp) | "Round trees" (GT5\_ROUND\_TREES, on unless 0): the trees along a track are full from every side. |
| [gt5\_roundtrees.h](#gt5_roundtreesh) | "Round trees" (GT5\_ROUND\_TREES): the parts without a game around them. |
| [gt5\_roundtrees\_api.h](#gt5_roundtrees_apih) | See gt5\_roundtrees.cpp |
| [gt5\_scenery.cpp](#gt5_scenerycpp) | The models along a track are there before they are needed, and stay (23 Dec 2026). |
| [gt5\_scenery.h](#gt5_sceneryh) | See gt5\_scenery.cpp |
| [gt5\_shaderahead.cpp](#gt5_shaderaheadcpp) | The shader programs of a file the game has just loaded, told to the renderer at once. |
| [gt5\_shadowgrid.h](#gt5_shadowgridh) | The layers of the sun's shadow map on a grid that stays where it is in the world. |
| [gt5\_shadowreach.cpp](#gt5_shadowreachcpp) | PS3\_SHADOW\_REACH: how far the sun's shadows reach and how sharp they are close up |
| [gt5\_smoke.cpp](#gt5_smokecpp) | More tyre smoke and dust straight into the picture while this PC has time to spare. |
| [gt5\_smoke.h](#gt5_smokeh) | How much tyre smoke is drawn straight into the picture (gt5\_smoke.cpp): its steps and its finder, for gt5\_extradetail.cpp and linux/test\_smoke.cpp. |
| [gt5\_sunglare.cpp](#gt5_sunglarecpp) | PS3\_SUN\_GLARE: the game's sun glare (its bloom and lens flare) at a chosen strength, for tracks where the sun washes the picture out (KDBNR78, Discord 1-2 Dec ... |
| [gt5\_texcars.cpp](#gt5_texcarscpp) | Which car a saved texture belongs to, for the launcher's HD pack maker ("Standard cars only", "Cars only") and its liveries (GT5TexPack.cs). |
| [gt5\_trees.cpp](#gt5_treescpp) | Trees farther away in the mirrors and in the road's reflection while this PC has time to spare. |
| [gt5\_trees.h](#gt5_treesh) | Trees farther away in the mirrors and in the road's reflection (gt5\_trees.cpp) |
| [upscale\_dlss.cpp](#upscale_dlsscpp) | gt5\_upscale\_dlss.dll: NVIDIA DLSS behind gt5\_upscale.h: Super Resolution and DLAA (the upscaler's calls) and DLSS Frame Generation (the fg\_ calls, interface ... |
| [upscale\_fsr.cpp](#upscale_fsrcpp) | gt5\_upscale\_fsr.dll: AMD FSR behind gt5\_upscale.h: the upscaler (anti-aliasing at the picture's own size, "Native AA", or the picture drawn smaller and ... |
| [upscale\_xess.cpp](#upscale_xesscpp) | gt5\_upscale\_xess.dll: Intel XeSS Super Resolution behind gt5\_upscale.h: anti-aliasing at the picture's own size, or the picture drawn smaller and rebuilt. |

## gt5_smaa.cpp

[GT5/src/aa/gt5\_smaa.cpp](../../GT5/src/aa/gt5_smaa.cpp), 572 lines

SMAA 1x: the game's own anti-aliasing (LD\_AA=smaa, the menu's "SMAA"), Direct3D 12.

Jorge Jimenez et al.'s reference SMAA (third\_party/smaa: SMAA.hlsl, AreaTex.h, SearchTex.h; MIT, unmodified) as three compute passes over the 3D scene, before the game's own exposure, bloom and HUD: 1. luma edge detection the scene -\> edges (R8G8) 2. blending weights edges + the two lookup textures -\> weights (R8G8B8A8) 3. neighbourhood blending the scene + weights -\> the picture the game's copy reads Unlike DLSS and FSR it works on each frame alone: no jitter, no history, no motion vectors, so nothing smears in motion. It smooths the stair steps the game's own sample grid leaves (1080p mode's 2x1 grid leaves the near-horizontal edges of the PS3 picture as they are).

In the log: `[smaa]`

- [`fail(const char* fmt, ...)`](../../GT5/src/aa/gt5_smaa.cpp#L70)
- [`drop(T*& p)`](../../GT5/src/aa/gt5_smaa.cpp#L78)
- [`slot(UINT i)`](../../GT5/src/aa/gt5_smaa.cpp#L83)
- [`view_srv(UINT i, ID3D12Resource* r, DXGI_FORMAT f)`](../../GT5/src/aa/gt5_smaa.cpp#L90)
- [`view_uav(UINT i, ID3D12Resource* r, DXGI_FORMAT f)`](../../GT5/src/aa/gt5_smaa.cpp#L100)
- [`make_tex(unsigned w, unsigned h, DXGI_FORMAT f, bool writable, D3D12_RESOURCE_STATES st)`](../../GT5/src/aa/gt5_smaa.cpp#L108)
- [`transition(D3D12_RESOURCE_BARRIER& b, ID3D12Resource* r, D3D12_RESOURCE_STATES from, ...)`](../../GT5/src/aa/gt5_smaa.cpp#L122)
- [`typed_store(DXGI_FORMAT f)`](../../GT5/src/aa/gt5_smaa.cpp#L132)
- [`shader_source()`](../../GT5/src/aa/gt5_smaa.cpp#L200)
- [`fnv1a(const void* p, size_t n, unsigned long long h = 1469598103934665603ull)`](../../GT5/src/aa/gt5_smaa.cpp#L211)
- [`cache_read(unsigned long long hash, std::string blobs[P_COUNT])`](../../GT5/src/aa/gt5_smaa.cpp#L222)
- [`cache_write(unsigned long long hash, const std::string blobs[P_COUNT])`](../../GT5/src/aa/gt5_smaa.cpp#L239)
- [`compile_passes(std::string blobs[P_COUNT])`](../../GT5/src/aa/gt5_smaa.cpp#L253)
- [`make_pipelines()`](../../GT5/src/aa/gt5_smaa.cpp#L285): Root signature, the three pipelines and the descriptor table: once per run.
- [`make_luts(ID3D12GraphicsCommandList* list)`](../../GT5/src/aa/gt5_smaa.cpp#L352): The two lookup textures, uploaded once: the copies are recorded into the list create() was given.
- [`drop_sized()`](../../GT5/src/aa/gt5_smaa.cpp#L402)
- [`smaa_init(ID3D12Device* device, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/aa/gt5_smaa.cpp#L411)
- [`smaa_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode mode, unsigned* render_w, ...)`](../../GT5/src/aa/gt5_smaa.cpp#L434)
- [`smaa_create(ID3D12GraphicsCommandList* list, unsigned render_w, unsigned render_h, unsigned out_w, ...)`](../../GT5/src/aa/gt5_smaa.cpp#L442)
- [`smaa_evaluate(const gt5_upscale_frame* f)`](../../GT5/src/aa/gt5_smaa.cpp#L481)
- [`smaa_destroy(void)`](../../GT5/src/aa/gt5_smaa.cpp#L544)
- [`smaa_shutdown(ID3D12Device* device)`](../../GT5/src/aa/gt5_smaa.cpp#L549)
- [`smaa_last_error(void)`](../../GT5/src/aa/gt5_smaa.cpp#L559)
- [`gt5_smaa_get(void)`](../../GT5/src/aa/gt5_smaa.cpp#L570): The built-in back end (rsx\_upscale.c). The runtime library's stand-in (rsx\_smaa\_none.c) returns NULL.

## gt5_smaa_spirv.h

[GT5/src/aa/gt5\_smaa\_spirv.h](../../GT5/src/aa/gt5_smaa_spirv.h), 410 lines

SMAA's three compute passes as SPIR-V, written by GT5/scripts/smaa\_spirv.py from smaa\_vk.hlsl and third\_party/smaa/SMAA.hlsl (MIT, its LICENSE.txt). Not edited by hand. Sources: 71069fc60a49fbda

## gt5_smaa_vk.cpp

[GT5/src/aa/gt5\_smaa\_vk.cpp](../../GT5/src/aa/gt5_smaa_vk.cpp), 456 lines

SMAA 1x for the Vulkan renderer (LD\_AA=smaa), Windows, Linux and the Steam Deck.

What gt5\_smaa.cpp is for Direct3D 12, with the same passes, preset and lookup textures (third\_party/smaa, MIT, unmodified): luma edges, blending weights, neighbourhood blending, over the 3D scene at its own size, all of its samples, before the game's own copy of it, its exposure, bloom and HUD. Each frame alone: no jitter, no history, no motion vectors.

It is a back end behind the renderer's Vulkan upscaler interface (gt5\_upscale\_vk.h), built in rather than a plug-in: gt5\_smaa\_get\_vk() here, and a stand-in that answers NULL in the runtime library (libs/video/rsx\_smaa\_vk\_none.c). The shaders are SPIR-V made ahead of time (gt5\_smaa\_spirv.h, GT5/scripts/smaa\_spirv.py): nothing is compiled in the game. Every image stays in VK\_IMAGE\_LAYOUT\_GENERAL, as the renderer's do.

In the log: `[smaa]`

- [`fail(const char* fmt, ...)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L72)
- [`memory_type(unsigned bits, VkMemoryPropertyFlags want)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L80)
- [`drop(Image& i)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L87)
- [`make(Image& i, unsigned w, unsigned h, VkFormat fmt, VkImageUsageFlags usage)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L95)
- [`first_layout(VkCommandBuffer cmd, VkImage img)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L120): A new image's first layout.
- [`after(VkCommandBuffer cmd, VkPipelineStageFlags stage, VkAccessFlags wrote)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L133)
- [`make_pipelines()`](../../GT5/src/aa/gt5_smaa_vk.cpp#L142): Samplers, set layout, the three pipelines and the set: once per run.
- [`make_luts(VkCommandBuffer cmd)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L202): The two lookup textures, uploaded once: the copies are recorded into the command buffer create() was given.
- [`drop_sized()`](../../GT5/src/aa/gt5_smaa_vk.cpp#L246)
- [`write_set(VkImageView out)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L255): The set names what is there now. Only while no command buffer that used it runs: after create (the renderer has waited before it), at the first evaluate.
- [`time_begin(VkCommandBuffer cmd)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L275): A pair of timestamps round the passes, read when its turn comes again: by then its picture is long done, or it is left out. Said once a minute or so.
- [`none_instance(unsigned* count, const char* const** names)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L296)
- [`none_device(VkInstance, VkPhysicalDevice, PFN_vkGetInstanceProcAddr, unsigned* count, ...)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L297)
- [`smaa_init(const gt5_vk_device* d, const wchar_t*, gt5_upscale_caps* caps)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L300)
- [`smaa_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode, unsigned* render_w, unsigned* render_h)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L340)
- [`smaa_create(VkCommandBuffer cmd, unsigned render_w, unsigned render_h, unsigned out_w, unsigned out_h, ...)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L347)
- [`smaa_evaluate(const gt5_upscale_vk_frame* f)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L381)
- [`smaa_destroy(void)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L423)
- [`smaa_shutdown(void)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L428)
- [`smaa_last_error(void)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L444)
- [`gt5_smaa_get_vk(void)`](../../GT5/src/aa/gt5_smaa_vk.cpp#L455): The built-in back end (rsx\_vulkan\_backend.c). The runtime library's stand-in (rsx\_smaa\_vk\_none.c) returns NULL.

## gt5_bspeclight.cpp

[GT5/src/gt5\_bspeclight.cpp](../../GT5/src/gt5_bspeclight.cpp), 168 lines

"Watching B-Spec" (want 61, 17 Dec 2026). GT5\_BSPEC\_LIGHT=1 (off by default; launcher and F1: Performance page) makes a race that nobody drives lighter while it is on the screen: - the 30 fps game (its own half rate, as Frame rate 30: real speed, a third less work for the processor), - watch mode (libs\\video, LD\_WATCH): lower priority, nothing drawn while minimized; with the 30 fps game it draws every one of its frames, without the 30 fps switch one frame in LD\_WATCH\_DRAW, so about 30 a second, - simpler cars and track, shorter shadows, at most two shadow layers (caps in gt5\_carlod.cpp, apart from automatic detail's: the lowest of the player's, automatic detail's and these is drawn). Everything goes back to the player's own settings the moment someone drives, the race is paused, a replay starts or the race leaves the screen. Nothing here writes a setting: settings.bat stays the player's.

Settings: `GT5_BSPEC_LIGHT`

In the log: `[bspec-light]`

- [`now_ms()`](../../GT5/src/gt5_bspeclight.cpp#L64)
- [`wanted()`](../../GT5/src/gt5_bspeclight.cpp#L70)
- [`can_tell()`](../../GT5/src/gt5_bspeclight.cpp#L72)
- [`set_on(bool on, long long t, const char* why)`](../../GT5/src/gt5_bspeclight.cpp#L74)
- [`watcher()`](../../GT5/src/gt5_bspeclight.cpp#L87)
- [`start_if_wanted()`](../../GT5/src/gt5_bspeclight.cpp#L146)
- [`setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_bspeclight.cpp#L151)
- [`loaded()`](../../GT5/src/gt5_bspeclight.cpp#L153)
- [`gt5_bspeclight_wanted(void)`](../../GT5/src/gt5_bspeclight.cpp#L164): gt5\_telemetry.cpp (its refresh): 1 = read the car's data, Watching B-Spec needs to know when the player drives.
- [`gt5_bspeclight_found(void)`](../../GT5/src/gt5_bspeclight.cpp#L167): For the in-game menu and features.txt: whether this version can tell a race nobody drives.

## gt5_bumps.h

[GT5/src/gt5\_bumps.h](../../GT5/src/gt5_bumps.h), 129 lines, tried by [test\_bumps.cpp](../../GT5/linux/test_bumps.cpp)

Stronger bumps (GT5\_BUMPS=150, 200, 300; 100 = the game as it is): what bumps, kerbs, gear changes and hits add to the telemetry (shakers, motion seats), the vibration of the controller and the steering wheel's force. No game in here, so a small test can drive it (GT5/linux/test\_bumps.cpp). gt5\_telemetry.cpp feeds it with every update of the player's car.

- [`gt5bumps::clamp(float v, float lo, float hi)`](../../GT5/src/gt5_bumps.h#L36)
- [`gt5bumps::Bumps::step(const In& c, float strength)`](../../GT5/src/gt5_bumps.h#L39)

## gt5_cardirt.cpp

[GT5/src/gt5\_cardirt.cpp](../../GT5/src/gt5_cardirt.cpp), 111 lines

How fast cars get dirty and how far, and how easily a contact leaves marks.

GT5 paints dirt and scratches into a small picture laid over each car (its file for it: car\_dirt.cxx), once a picture for every car it keeps one for. The function (2.11 0x002CC620) first adds the dirt: for each wheel its speed x the ground's own amount x a rate, five times that in full rain; what has gathered is painted in portions of 0.2, until 40 in all for the colour and 0.6 for how dull the paint gets. Then it takes the contacts since the last picture: each of 300 or more leaves one to four marks whose size grows with it, up to 0.15.

These numbers lie together in memory, the same in all versions of the game, and are read each time. They are changed here just before the function runs, so a choice counts from the next picture on, and the game's own come back with "Original".

Settings: `GT5_CAR_DIRT`, `GT5_CAR_MARKS`, `GT5_DIRT_LIMIT`

In the log: `[car-dirt]`

- [`rd32(uint32_t a)`](../../GT5/src/gt5_cardirt.cpp#L42)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_cardirt.cpp#L43)
- [`f_of(uint32_t w)`](../../GT5/src/gt5_cardirt.cpp#L44)
- [`w_of(float f)`](../../GT5/src/gt5_cardirt.cpp#L45)
- [`block()`](../../GT5/src/gt5_cardirt.cpp#L49)
- [`apply(uint32_t a)`](../../GT5/src/gt5_cardirt.cpp#L64)
- [`gt5_cardirt_found(void)`](../../GT5/src/gt5_cardirt.cpp#L90): North America's 2.11 and 2.17 have the function and keep the numbers elsewhere.
- [`gt5_pre_car_dirt(ppu_context*)`](../../GT5/src/gt5_cardirt.cpp#L98): src/native/ppu\_natives.txt, wrap:car\_dirt: the function above is about to run for a car.
- [`gt5_hook_car_dirt(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_cardirt.cpp#L110)

## gt5_carlod.cpp

[GT5/src/gt5\_carlod.cpp](../../GT5/src/gt5_carlod.cpp), 1518 lines

Car detail: how far away GT5 switches the cars to their simpler models.

Settings: `PS3_CAR_DETAIL`, `PS3_CAR_NO_REFLECT`, `PS3_CAR_NO_SHADOW`, `PS3_CAR_SHADOW_DIST`, `PS3_CAR_SHADOW_FADE`, `PS3_CAR_SHADOW_NEAR`, `PS3_CAR_SHADOW_ROUGH`, `PS3_DETAIL_DIST`, `PS3_DRAW_DIST`, `PS3_LIGHT_SHADOWS`, `PS3_NO_CROWD`, `PS3_NO_WINDOW_FX`, `PS3_SHADOW_CASCADES`, `PS3_SHADOW_DIST`, `PS3_SHADOW_REACH`, `PS3_WORLD_DETAIL`, `PS3_WORLD_ROUGHEST`

In the log: `[ab]`, `[carlod]`, `[carlod-probe]`, `[world-probe]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L162)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_carlod.cpp#L169)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L175)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_carlod.cpp#L183)
- [`s16(uint32_t w)`](../../GT5/src/gt5_carlod.cpp#L190)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L191)
- [`wr8(uint32_t ea, uint8_t v)`](../../GT5/src/gt5_carlod.cpp#L192)
- [`fbits(float f)`](../../GT5/src/gt5_carlod.cpp#L193)
- [`plausible(float f)`](../../GT5/src/gt5_carlod.cpp#L194)
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L196)
- [`heap_ptr(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L199): A guest object pointer worth reading through (the game's heap is at 0x60000000.. in this port).
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_carlod.cpp#L202): The first aligned word at or after `from` holding `value`, or 0.
- [`find_vtables(const char* name, uint32_t* out, int max)`](../../GT5/src/gt5_carlod.cpp#L215): The vtables ({0, type information, slots...}) of the class with this C++ type name. The byte before the name is not checked: GT5 packs some names right after other data (GTCourse's EnvironmentParameterInterface is one).
- [`count_words(uint32_t value)`](../../GT5/src/gt5_carlod.cpp#L236)
- [`find_code(const Pat* pat, int n, uint32_t* at)`](../../GT5/src/gt5_carlod.cpp#L249): Where `pat` occurs in the image: the number of places, the first in \*at.
- [`bl_target(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L264): The target of "bl" at ea, or 0.
- [`calls_into(uint32_t code, int n, uint32_t inside)`](../../GT5/src/gt5_carlod.cpp#L275): Does the code at `code` call (bl) into the function that holds `inside` within its first n instructions? A call counts when no blr sits between its target and `inside`.
- [`find_lod_words()`](../../GT5/src/gt5_carlod.cpp#L413): The two LOD words, by the pickers' code. False when they aren't found exactly once.
- [`find_small_factor(uint32_t normal_opd)`](../../GT5/src/gt5_carlod.cpp#L452): The small-car factor; `normal_opd` = CallNormalRender's descriptor (its code calls the test directly, and its TOC is the game's).
- [`find_rough_bit()`](../../GT5/src/gt5_carlod.cpp#L476): \[rough\] The interpreters' level-of-detail command (1.00 0x01031BB0 / 0x010337A4, 2.11 0x00ECEC7C / 0x00ED057C): ld r0,0x30(rA); rldicl r9,r0,2,63 (the LOD-on bit)
- [`probe_note(int i, float k, float t, float small)`](../../GT5/src/gt5_carlod.cpp#L502): GT5\_CARLOD\_PROBE: a line every 600 car draws (at most 100 lines).
- [`car_render(int i, ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L515)
- [`car_render_n(ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L601)
- [`set32(Saved& sv, uint32_t ea, uint32_t v)`](../../GT5/src/gt5_carlod.cpp#L611)
- [`set8(Saved& sv, uint32_t ea, uint8_t v)`](../../GT5/src/gt5_carlod.cpp#L617)
- [`restore(const Saved& sv)`](../../GT5/src/gt5_carlod.cpp#L623)
- [`param_of(const Slot& s, uint32_t r3)`](../../GT5/src/gt5_carlod.cpp#L633): The parameter object the push will read: the track's is inside the interface (+0x10), the stage's is a pointer (\*(interface + 0x14)).
- [`world_probe_note(const Slot& s, uint32_t param, float k_after)`](../../GT5/src/gt5_carlod.cpp#L642): GT5\_WORLD\_PROBE: a line every 600 wrapped calls of a kind (at most 100 lines).
- [`extra_took_view(float k, float t, float base_view)`](../../GT5/src/gt5_carlod.cpp#L668): \[extra\] Whether the push that left these two words took the view's block (`lod`), whose base is given.
- [`env_push(int i, ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L673)
- [`env_push_n(ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L785)
- [`find_typeinfo(const char* name)`](../../GT5/src/gt5_carlod.cpp#L790): The type information object of the class with this C++ type name (exactly one), or 0.
- [`find_group(uint32_t ti, uint32_t off)`](../../GT5/src/gt5_carlod.cpp#L809): The address point of the vtable group of `ti` whose offset-to-top is -off (a secondary vtable), or 0.
- [`vmi_base_offset(uint32_t ti, uint32_t base_ti)`](../../GT5/src/gt5_carlod.cpp#L820): The offset of base class `base_ti` in a \_\_vmi\_class\_type\_info {vptr, name, flags, count, {base, off\<\<8\|fl}...}; -1 when it isn't a direct base.
- [`branch_target(uint32_t ea)`](../../GT5/src/gt5_carlod.cpp#L829): b / bl (not absolute)
- [`through_stub(uint32_t t)`](../../GT5/src/gt5_carlod.cpp#L838): Through a TOC-switching stub (std r2,40(r1); addis r2,r2,X; addi r2,r2,Y; b target) if there is one.
- [`reaches(uint32_t code, int depth, uint32_t inside)`](../../GT5/src/gt5_carlod.cpp#L848): Does code at `code` reach the function holding `inside` (bl, tail b, stubs; `depth` levels; a target holds `inside` when it starts at most 0x200 bytes before it with no blr between)?
- [`find_push()`](../../GT5/src/gt5_carlod.cpp#L887): The end of the push (Europe 1.00 0x004C24F4): lfs f3,0x10(r31); lfs f4,0x14(r31); bl mesh; \[ld r2,0x28(r1)\]; lbz r3,0x18(r31)
- [`find_slots()`](../../GT5/src/gt5_carlod.cpp#L945): Each interface: the GlobalEnvironment group's slot \[2\] (the thunk) and the primary vtable's entry for the same body. A call passes through exactly one of the two.
- [`world_has_track()`](../../GT5/src/gt5_carlod.cpp#L987)
- [`detail_dist()`](../../GT5/src/gt5_carlod.cpp#L995): \[dist\] PS3\_DETAIL\_DIST as a factor: 1.0 (unset, 100 or not a number) .. 4.0.
- [`world_refresh()`](../../GT5/src/gt5_carlod.cpp#L1003): Reads the track's settings and, the first time one of them is set, points the descriptors at the wrapper.
- [`skip_call(int i, ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L1074): \[skip\]
- [`skip_call_n(ppu_context* ctx)`](../../GT5/src/gt5_carlod.cpp#L1151)
- [`find_window_gate(uint32_t code)`](../../GT5/src/gt5_carlod.cpp#L1159): The windows' effect gate, from the call's own code: the Impl (lwz rX,4(r3)), then - near it - the window manager (lwz rY,D
- [`find_skip_calls()`](../../GT5/src/gt5_carlod.cpp#L1184)
- [`skip_refresh()`](../../GT5/src/gt5_carlod.cpp#L1215)
- [`carlod_refresh()`](../../GT5/src/gt5_carlod.cpp#L1250): Reads PS3\_CAR\_DETAIL and, the first time it isn't 100, points the descriptors at the wrappers (one aligned word each: a render call on another thread sees the old or the new one). The wrappers stay once they are in
- [`carlod_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_carlod.cpp#L1312)
- [`gt5_carlod_loaded()`](../../GT5/src/gt5_carlod.cpp#L1318)
- [`gt5_car_detail_found(void)`](../../GT5/src/gt5_carlod.cpp#L1397): For the in-game menu: whether the car detail can be changed in this executable.
- [`gt5_car_passes_found(void)`](../../GT5/src/gt5_carlod.cpp#L1399): Bit 0: the cars can be left out of the shadow pass here; bit 1: out of the reflection pass.
- [`gt5_car_shadow_rough_found(void)`](../../GT5/src/gt5_carlod.cpp#L1401): \[rough\] Whether the cars can be drawn at their roughest level in the shadow pass here (PS3\_CAR\_SHADOW\_ROUGH).
- [`gt5_carlod_gov_rough(int on)`](../../GT5/src/gt5_carlod.cpp#L1403): \[rough\]\[gov\] gt5\_governor.cpp's cap: the cars' roughest models in the shadow pass (read while the caps are read).
- [`gt5_world_detail_found(void)`](../../GT5/src/gt5_carlod.cpp#L1406): Whether the track's level of detail can be changed here (the cars' render calls are needed with it: they take the track's factor out again).
- [`gt5_world_shadow_found(void)`](../../GT5/src/gt5_carlod.cpp#L1409): Bit 0: the track's shadow distance / layers and the roughest-models switch can be changed here; bit 1: the extra lights' shadow count too.
- [`gt5_skip_found(void)`](../../GT5/src/gt5_carlod.cpp#L1415): Bit 0: the spectators can be left out here; bit 1: the car windows' effect (with its gate found, so the switch can act here at all).
- [`wrap_for_caps(const char* who)`](../../GT5/src/gt5_carlod.cpp#L1421): \[gov\]\[bspec-light\] The cars' render calls and the track's per-view calls pointed at the wrappers here, as a setting of the player's would (one aligned word each; they stay), so caps set from now on are read.
- [`gt5_carlod_gov_attach(int on)`](../../GT5/src/gt5_carlod.cpp#L1450): \[gov\] gt5\_governor.cpp (automatic detail), on the race thread. on = 1: the cars' render calls and the track's per-view calls are pointed at the wrappers here, as a setting of the player's would
- [`gt5_carlod_light(int on, float car, float world, float shadow_dist, int layers)`](../../GT5/src/gt5_carlod.cpp#L1458): \[bspec-light\] gt5\_bspeclight.cpp: on = 1 with its caps (as PS3\_CAR\_DETAIL / PS3\_WORLD\_DETAIL / PS3\_SHADOW\_DIST / 100, 0 = none; layers as PS3\_SHADOW\_CASCADES 1..8, -1 = none), on = 0: none of them read any more.
- [`gt5_carlod_gov_caps(float car, float shadow_car, float shadow_dist, int layers, int no_car_shadow, ...)`](../../GT5/src/gt5_carlod.cpp#L1474): \[gov\] The caps, as the lower detail the governor wants (only where it is lower than the player's own)
- [`gt5_carlod_gov_world(float f)`](../../GT5/src/gt5_carlod.cpp#L1490): \[heavy\] gt5\_governor.cpp (lighter detail on heavy tracks): a cap on the track's own detail, as PS3\_WORLD\_DETAIL / 100 (0 = none). Read where the player's own is, per call, the lower of the two
- [`gt5_carlod_extra(float factor)`](../../GT5/src/gt5_carlod.cpp#L1497): \[extra\] gt5\_extradetail.cpp, at the refresh: how much farther out than the player's setting the detailed models go (1..2). 0: the cars' or the track's level words aren't found here, nothing can be raised.
- [`triple_larger(float larger)`](../../GT5/src/gt5_carlod.cpp#L1509)
- [`gt5_carlod_gov_draws(void)`](../../GT5/src/gt5_carlod.cpp#L1517): \[gov\] The cars' render calls so far (normal and with wheels, outermost; counted only while the caps are read).

## gt5_carshadow.cpp

[GT5/src/gt5\_carshadow.cpp](../../GT5/src/gt5_carshadow.cpp), 1086 lines

Car shadows only for the nearest cars. Called from gt5\_carlod.cpp's car\_render.

Settings: `PS3_CAR_SHADOW_DIST`, `PS3_CAR_SHADOW_FADE`, `PS3_CAR_SHADOW_NEAR`

In the log: `[ab]`, `[carshadow]`, `[carshadow-probe]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_carshadow.cpp#L118)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_carshadow.cpp#L125)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_carshadow.cpp#L133): \[fade\]
- [`mat_mul(const float* a, const float* b, float* out)`](../../GT5/src/gt5_carshadow.cpp#L143): \[fade\] out = a x b, 4x4 column-major as the game's matrix stack multiplies (the current matrix times the argument: out\[4j + r\] = sum\_k a\[4k + r\] b\[4j + k\]).
- [`s16(uint32_t w)`](../../GT5/src/gt5_carshadow.cpp#L150)
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_carshadow.cpp#L151)
- [`data_ptr(uint32_t ea)`](../../GT5/src/gt5_carshadow.cpp#L152)
- [`heap_ptr(uint32_t ea)`](../../GT5/src/gt5_carshadow.cpp#L154): A guest object pointer worth reading through (the game's heap is at 0x60000000.. in this port).
- [`branch_target(uint32_t ea, uint32_t w)`](../../GT5/src/gt5_carshadow.cpp#L156)
- [`now_s()`](../../GT5/src/gt5_carshadow.cpp#L163)
- [`find_car_matrix(uint32_t code, uint32_t toc)`](../../GT5/src/gt5_carshadow.cpp#L189): In the shadow call's first 0x100 instructions: lwz r3,4(rX); addi r3,r3,M; clrldi r3,r3,32; bl multiply, the multiply being lis r9,HI; mr r4,r3; addi r9,r9,LO
- [`find_wheels(uint32_t code)`](../../GT5/src/gt5_carshadow.cpp#L238): \[fade\] The per-view wheel set-up the shadow call runs after its box test (1.00 0x002F6B74, Asia 2.01 0x00370618, 2.11 0x002B8D04, 2.17 0x002B9410), called as lwz r3,4(rX); lwz r4,D(r3)
- [`find_view_copy()`](../../GT5/src/gt5_carshadow.cpp#L289): The one function that copies the current matrix into the stored view: lwz r11,D1(r3) ... addi r8,r3,D2 within 5 words, 4 lvx + 4 stvx
- [`fade_lost()`](../../GT5/src/gt5_carshadow.cpp#L433): \[fade\] A shrink still open when the next call comes (the game left that call another way, so carlod never called gt5\_carshadow\_fade\_end): its camera put back if the matrix still holds what was written
- [`dither_ready()`](../../GT5/src/gt5_carshadow.cpp#L444): \[dither\] Whether this call's fade may be the lighter one (PS3\_CAR\_SHADOW\_FADE=2), on the calls' thread: the renderer must draw it
- [`read_camera(float* m)`](../../GT5/src/gt5_carshadow.cpp#L484): The current matrix of the stack: the camera's view while the shadow pass runs (column-major, translation in elements 12..14; the probe of 1 Dec showed words 3, 7 and 11 zero and the stored view equal to it).
- [`car_pos(uint32_t impl, float* p)`](../../GT5/src/gt5_carshadow.cpp#L495)
- [`eye_pos(const float* m, const float* p, float scale, float* v)`](../../GT5/src/gt5_carshadow.cpp#L508): The car's position in the camera's space (metres, divided by the camera matrix's scale).
- [`col_len(const float* m, int c)`](../../GT5/src/gt5_carshadow.cpp#L513)
- [`cam_scale(const float* m)`](../../GT5/src/gt5_carshadow.cpp#L514)
- [`cam_eye(const float* m, float s, float* p)`](../../GT5/src/gt5_carshadow.cpp#L518): \[cut\] The camera's place in the world, metres: the view is R p + t with R = s Q (Q a rotation), so the eye is at -Q^T t / s = -R^T t / s^2 (column-major: R\[i\]\[c\] = m\[4c + i\]).
- [`camera_cut(const View* v, const float* cam, float scale, double t)`](../../GT5/src/gt5_carshadow.cpp#L524): \[cut\] Whether the camera jumped since the view's last ranking (kCutTurn, kCutMove, kCutGap).
- [`view_of(uint32_t key, double t)`](../../GT5/src/gt5_carshadow.cpp#L540)
- [`car_of(View* v, uint32_t impl, double t)`](../../GT5/src/gt5_carshadow.cpp#L572)
- [`fade_scale(float f)`](../../GT5/src/gt5_carshadow.cpp#L593): \[fade\] The scale a car's shadow call is drawn at for a fade value f: eased at both ends (smoothstep).
- [`rank(View* v, const float* cam, double t, int near_n, float dist, bool fade_on)`](../../GT5/src/gt5_carshadow.cpp#L595)
- [`probe_tick(double t)`](../../GT5/src/gt5_carshadow.cpp#L759)
- [`note_bad_camera()`](../../GT5/src/gt5_carshadow.cpp#L801)
- [`gt5_carshadow_init(uint32_t code, uint32_t toc)`](../../GT5/src/gt5_carshadow.cpp#L817)
- [`gt5_carshadow_refresh(void)`](../../GT5/src/gt5_carshadow.cpp#L843): Reads the settings (gt5\_carlod.cpp's callbacks call it).
- [`gt5_carshadow_active(void)`](../../GT5/src/gt5_carshadow.cpp#L898): Whether gt5\_carlod.cpp should ask (and so wrap its shadow call even with PS3\_CAR\_DETAIL at 100).
- [`gt5_carshadow_found(void)`](../../GT5/src/gt5_carshadow.cpp#L904): For the in-game menu: whether the two rows can act here.
- [`gt5_carshadow_gov_near(int n)`](../../GT5/src/gt5_carshadow.cpp#L909): \[gov\] gt5\_governor.cpp's cap, through gt5\_carlod\_gov\_caps (which also makes car\_render ask here while it is set): your car and at most n nearest cast shadows, -1 = no cap.
- [`gt5_carshadow_skip(ppu_context* ctx)`](../../GT5/src/gt5_carshadow.cpp#L917): From gt5\_carlod.cpp's car\_render, for CallShadowRender (r3 = the call object, r4 = the render context), before the game's render. 1 = leave this car out of this shadow layer.
- [`gt5_carshadow_fade_begin(ppu_context* ctx)`](../../GT5/src/gt5_carshadow.cpp#L989): \[fade\] From gt5\_carlod.cpp's car\_render right after gt5\_carshadow\_skip gave 0, outermost call only, before the game's render
- [`gt5_carshadow_fade_end(ppu_context* ctx)`](../../GT5/src/gt5_carshadow.cpp#L1052): \[fade\] After the game's render of a call fade\_begin shrank (or \[dither\] marked)

## gt5_crowdsheet.cpp

[GT5/src/gt5\_crowdsheet.cpp](../../GT5/src/gt5_crowdsheet.cpp), 112 lines

The spectators' sheet, drawn thirty times a second instead of in every picture.

GT5's stands are flat cards with one picture on them: a sheet of 512x128 with 15 spectators, whom the game draws anew, as 15 small models with joints, in every picture (GTCourse::AudienceManager). That is 0.7 to 0.9 ms of the thread that draws (players' logs, 2.11), about 45 car jobs, as many draws and a chain of smaller copies of the sheet.

In the log: `[crowd-sheet]`

- [`on()`](../../GT5/src/gt5_crowdsheet.cpp#L39)
- [`now()`](../../GT5/src/gt5_crowdsheet.cpp#L50)
- [`old_version()`](../../GT5/src/gt5_crowdsheet.cpp#L59): 1.00: other first pictures, everybody moves in every picture
- [`rd32(uint32_t a)`](../../GT5/src/gt5_crowdsheet.cpp#L69)
- [`in_ram(uint32_t a, uint32_t n)`](../../GT5/src/gt5_crowdsheet.cpp#L70)
- [`leave_out(uint32_t self)`](../../GT5/src/gt5_crowdsheet.cpp#L77)
- [`gt5_pre_crowd_sheet(ppu_context* ctx)`](../../GT5/src/gt5_crowdsheet.cpp#L100): "Draw the spectators' sheet": r3 -\> the AudienceManager (src/native/ppu\_natives.txt, wrap:crowd\_sheet). The game's thread that draws calls it once a picture.
- [`gt5_hook_crowd_sheet(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_crowdsheet.cpp#L111)

## gt5_daylight.cpp

[GT5/src/gt5\_daylight.cpp](../../GT5/src/gt5_daylight.cpp), 724 lines, tried by [test\_daylight.cpp](../../GT5/linux/test_daylight.cpp)

"Time of day" (PS3\_DAYLIGHT): every track at dawn, by day, at dusk or at night. Off (the track's own light) unless chosen; nothing of the game is touched then.

Settings: `PS3_DAYLIGHT`

In the log: `[daylight]`

- [`now_us()`](../../GT5/src/gt5_daylight.cpp#L122)
- [`rd32(uint32_t a)`](../../GT5/src/gt5_daylight.cpp#L123)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_daylight.cpp#L124)
- [`rdf(uint32_t a)`](../../GT5/src/gt5_daylight.cpp#L125)
- [`wrf(uint32_t a, float f)`](../../GT5/src/gt5_daylight.cpp#L126)
- [`guest(uint64_t a)`](../../GT5/src/gt5_daylight.cpp#L127)
- [`bright(const float c[3])`](../../GT5/src/gt5_daylight.cpp#L128)
- [`sane(float v)`](../../GT5/src/gt5_daylight.cpp#L129)
- [`release_of(uint32_t lod)`](../../GT5/src/gt5_daylight.cpp#L131)
- [`hour_now()`](../../GT5/src/gt5_daylight.cpp#L137): \< 0: the track's own
- [`pass_time(int64_t now)`](../../GT5/src/gt5_daylight.cpp#L145): The hour moves on while a track is drawn: an hour a minute, not while a menu or a pause holds the picture's thread.
- [`tell(float hour, const float dir[3], const float sun[3], const float sky[3], float gain, ...)`](../../GT5/src/gt5_daylight.cpp#L156): The renderer's part, and the hour's light for the hooks. gain: see rsx\_dl\_set\_hour. cover: the clouds of "Wet road", 0..1. real: this is the track's sun and sky.
- [`tell_off()`](../../GT5/src/gt5_daylight.cpp#L172)
- [`has_own_night(uint32_t param)`](../../GT5/src/gt5_daylight.cpp#L178)
- [`scale_all(uint32_t param, const float sun[3], const float sky[3], const float pseudo[3], int* fresh)`](../../GT5/src/gt5_daylight.cpp#L180)
- [`clock_asked(int i, ppu_context* ctx)`](../../GT5/src/gt5_daylight.cpp#L197)
- [`clock_n(ppu_context* ctx)`](../../GT5/src/gt5_daylight.cpp#L207)
- [`clock_ready(uint32_t opd)`](../../GT5/src/gt5_daylight.cpp#L210)
- [`lamps_for_track()`](../../GT5/src/gt5_daylight.cpp#L247)
- [`road_file(unsigned course)`](../../GT5/src/gt5_daylight.cpp#L258)
- [`open_file(const std::filesystem::path& p, bool write)`](../../GT5/src/gt5_daylight.cpp#L264)
- [`road_load(unsigned course, std::vector<Vec>* road)`](../../GT5/src/gt5_daylight.cpp#L272)
- [`road_save(unsigned course, const std::vector<Vec>& road)`](../../GT5/src/gt5_daylight.cpp#L287)
- [`world(const float p[3])`](../../GT5/src/gt5_daylight.cpp#L301): The race's world for replays and cameras is y up; the cars' own is z up.
- [`learn(const Gt5RadarWorld& w)`](../../GT5/src/gt5_daylight.cpp#L303)
- [`car_lamp(rsx_dl_lamp* l, Vec p, Vec to, float side, float width)`](../../GT5/src/gt5_daylight.cpp#L352)
- [`place_lamps(double dt)`](../../GT5/src/gt5_daylight.cpp#L366): Which lamps shine now: the player's two, the nearest cars', and the nearest of the track's.
- [`setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_daylight.cpp#L417)
- [`loaded()`](../../GT5/src/gt5_daylight.cpp#L436)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_daylight.cpp#L445)
- [`gt5_daylight_wanted(void)`](../../GT5/src/gt5_daylight.cpp#L454)
- [`gt5_daylight_found(void)`](../../GT5/src/gt5_daylight.cpp#L455)
- [`gt5_daylight_track_ready(void (*refresh)(void))`](../../GT5/src/gt5_daylight.cpp#L457): gt5\_carlod.cpp, once at the start: the track's per-view call is known here. It asks gt5\_daylight\_wanted() itself.
- [`gt5_daylight_dark(void)`](../../GT5/src/gt5_daylight.cpp#L463): gt5\_headlamps.cpp: 1 = it is dark by this setting on a track that never is, all cars have their lamps on.
- [`gt5_daylight_course(uint32_t param, uint32_t lod)`](../../GT5/src/gt5_daylight.cpp#L472): gt5\_carlod.cpp, before every view of the track is prepared, on the thread that draws. param: the track's settings; lod: where they keep their level of detail, which tells the releases apart.
- [`gt5_daylight_camera(const float v[16])`](../../GT5/src/gt5_daylight.cpp#L562): gt5\_freecam.cpp: the race view's camera as drawn (row major; the third column points back).
- [`gt5_daylight_frame(void)`](../../GT5/src/gt5_daylight.cpp#L579): Once a picture on the window's thread.
- [`gt5_daylight_second(int race, float full, float card)`](../../GT5/src/gt5_daylight.cpp#L600): gt5\_extradetail.cpp, once a second in a race: how much of its rate the picture reaches, and the card's share of the second.
- [`gt5_pre_haze_make(ppu_context* ctx)`](../../GT5/src/gt5_daylight.cpp#L616)
- [`gt5_hook_haze_make(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_daylight.cpp#L630)
- [`tell_exposure(uint32_t e, float level, float most)`](../../GT5/src/gt5_daylight.cpp#L647): What the exposure does with it, for the log: now and then while a track is drawn with an hour of ours.
- [`gt5_pre_exposure_update(ppu_context* ctx)`](../../GT5/src/gt5_daylight.cpp#L661): wrap:exposure\_update: r3 the picture's effects. +0x4C is it on, +0x68 the most it may be; behind them the level the goal is multiplied by.
- [`gt5_hook_exposure_update(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_daylight.cpp#L687)
- [`gt5_pre_scene_update(ppu_context* ctx)`](../../GT5/src/gt5_daylight.cpp#L697): wrap:scene\_update: r5 the drive's surroundings; one of its methods hands out the clock, and a clock's method +0x18 the milliseconds of the day. Without a clock the scene goes by an hour of its own.
- [`gt5_hook_scene_update(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_daylight.cpp#L723)

## gt5_daylight_rule.h

[GT5/src/gt5\_daylight\_rule.h](../../GT5/src/gt5_daylight_rule.h), 173 lines

"Time of day" (PS3\_DAYLIGHT): the parts without a game around them. gt5\_daylight.cpp uses them, linux/test\_daylight.cpp checks them. What an hour does to the light is in the runtime's rsx\_daylight\_math.h.

- [`gt5day::choice(const char* v)`](../../GT5/src/gt5_daylight_rule.h#L22)
- [`gt5day::f32(uint32_t v)`](../../GT5/src/gt5_daylight_rule.h#L42)
- [`gt5day::bits(float f)`](../../GT5/src/gt5_daylight_rule.h#L43)
- [`gt5day::Keep::forget()`](../../GT5/src/gt5_daylight_rule.h#L47)
- [`gt5day::Keep::own(size_t i, uint32_t ea, Rd rd, Wr)`](../../GT5/src/gt5_daylight_rule.h#L50)
- [`gt5day::Keep::scale(size_t i, uint32_t ea, float factor, Rd rd, Wr wr)`](../../GT5/src/gt5_daylight_rule.h#L58): factor 1: the game's own number is put back. true: the game had written since last time.
- [`gt5day::operator-(Vec a, Vec b)`](../../GT5/src/gt5_daylight_rule.h#L86)
- [`gt5day::operator+(Vec a, Vec b)`](../../GT5/src/gt5_daylight_rule.h#L87)
- [`gt5day::operator*(Vec a, float k)`](../../GT5/src/gt5_daylight_rule.h#L88)
- [`gt5day::dot(Vec a, Vec b)`](../../GT5/src/gt5_daylight_rule.h#L89)
- [`gt5day::length(Vec a)`](../../GT5/src/gt5_daylight_rule.h#L90)
- [`gt5day::unit(Vec a)`](../../GT5/src/gt5_daylight_rule.h#L91)
- [`gt5day::Trail::clear()`](../../GT5/src/gt5_daylight_rule.h#L97)
- [`gt5day::Trail::add(Vec p)`](../../GT5/src/gt5_daylight_rule.h#L99): true: the lap is closed; from() is where on the way it began.
- [`gt5day::Trail::from()`](../../GT5/src/gt5_daylight_rule.h#L121)
- [`gt5day::Trail::heading()`](../../GT5/src/gt5_daylight_rule.h#L122)
- [`gt5day::lamps_along(const std::vector<Vec>& road, bool closed, float every = 34.0f, float beside = 8.5f, ...)`](../../GT5/src/gt5_daylight_rule.h#L131): Lamps beside a way, left and right in turn. closed: the way comes back to its beginning.
- [`gt5day::lamps_near(const std::vector<Lamp>& all, Vec to, int most, Near* out)`](../../GT5/src/gt5_daylight_rule.h#L155)

## gt5_deck_shadows.h

[GT5/src/gt5\_deck\_shadows.h](../../GT5/src/gt5_deck_shadows.h), 17 lines

The Steam Deck settings (linux/play.sh) shorten the sun's shadows because the cars cast none there. Cars that cast one again need the game's own reach: half of it ends just ahead of the player's car, and in the cockpit before that (xuyi224). gt5\_carlod.cpp sets the reach, gt5\_governor.cpp has to know the same.

Settings: `PS3_CAR_NO_SHADOW`

- [`gt5_deck_shadows(double* dist, int* layers)`](../../GT5/src/gt5_deck_shadows.h#L10): dist: PS3\_SHADOW\_DIST, layers: PS3\_SHADOW\_CASCADES (-1 = the game's), as they were read.

## gt5_envshadow.cpp

[GT5/src/gt5\_envshadow.cpp](../../GT5/src/gt5_envshadow.cpp), 1723 lines

The sun shadow map and the cars' reflection cube drawn less often, for slow processors. Written from the game's code alone: never seen working in a race when it was released (v0.1.187).

Two scene passes besides the main view, Europe 1.00 addresses in the comments (tools/mir\_static\_check.py and tools/mir\_thunk\_check.py find the same shapes in all five executables; their outputs are the .txt files next to them).

Settings: `GT5_AUTO_DETAIL`, `GT5_HEAVY_TRACKS`, `GT5_HIGH_REFLECT`, `LD_REFLECTIONS`, `LD_SHADOWS`, `PS3_ENVMAP_RATE`, `PS3_SHADOW_CASCADES`, `PS3_SHADOW_FAR_RATE`, `PS3_SHADOW_RATE`, `PS3_SHADOW_STEADY`, `PS3_TRACK_SHADOWS`

In the log: `[ab]`, `[envshadow]`, `[envshadow-probe]`, `[shadow-probe]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L199)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_envshadow.cpp#L200)
- [`wr64(uint32_t ea, uint64_t v)`](../../GT5/src/gt5_envshadow.cpp#L201)
- [`rd8(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L202)
- [`wr8(uint32_t ea, uint8_t v)`](../../GT5/src/gt5_envshadow.cpp#L203)
- [`s16(uint32_t w)`](../../GT5/src/gt5_envshadow.cpp#L204)
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L205)
- [`data_ptr(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L206)
- [`heap_ptr(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L209): A guest object pointer worth reading through: the game's heap is at 0x60000000.. in this port (runtime vm.h), so data\_ptr's bound would turn the render context away (it did in v0.1.215's probe line); as gt5\_carlod.cpp.
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_envshadow.cpp#L211)
- [`find_vtables(const char* name, uint32_t* out, int max)`](../../GT5/src/gt5_envshadow.cpp#L223): As gt5\_carlod.cpp's find\_vtables.
- [`count_words(uint32_t value)`](../../GT5/src/gt5_envshadow.cpp#L244)
- [`branch_target(uint32_t ea, uint32_t w)`](../../GT5/src/gt5_envshadow.cpp#L251)
- [`call_target(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L259): The target of "bl" at ea (0 if not one), through a TOC-switching stub.
- [`drain(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L277)
- [`now_s()`](../../GT5/src/gt5_envshadow.cpp#L286)
- [`due(double* last, int rate)`](../../GT5/src/gt5_envshadow.cpp#L293): At most 60/rate runs a second (0.8 of the interval, so a 30 fps game at rate 2 still runs every 2nd frame).
- [`run_of(uint32_t pass, double t)`](../../GT5/src/gt5_envshadow.cpp#L367)
- [`ctx_impl(const ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L393): \[ctx\] The context's data (its first word), 0 when it does not look like one.
- [`ctx_read(uint32_t impl, uint32_t* out)`](../../GT5/src/gt5_envshadow.cpp#L400)
- [`ctx_note(ShadowRun* r, uint32_t impl, const uint32_t* before)`](../../GT5/src/gt5_envshadow.cpp#L407): After a real run: the words it changed and their values. The shadow object must lie in the pass object (it is this + 0x20 in the releases looked at)
- [`ctx_put_back(const ShadowRun* r, uint32_t impl)`](../../GT5/src/gt5_envshadow.cpp#L430): A frame without the pass: the context as the last run left it (the words it changed).
- [`set_shadow_tex(const ppu_context* from, uint32_t tex)`](../../GT5/src/gt5_envshadow.cpp#L440): The game's setter of the shadow-map sampler, called from here on the render thread (a copy of the caller's registers with a frame of its own below the caller's, as gt5\_modfiles.cpp's call()).
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L459)
- [`fmt12(char* out, size_t n, uint32_t ea)`](../../GT5/src/gt5_envshadow.cpp#L468): \[space\] Words 0-11 of a matrix (the rotation part in either order, and one of its translations).
- [`probe_space_line(uint32_t impl)`](../../GT5/src/gt5_envshadow.cpp#L479)
- [`scene_of(const ppu_context* ctx, uint32_t pass, uint32_t* i, uint32_t* n)`](../../GT5/src/gt5_envshadow.cpp#L525): The scene whose loop is calling PassShadow::render(pass), 0 when it does not look like it. i = PassShadow's index, n = the number of passes.
- [`list_move(uint32_t scene, uint32_t from, uint32_t to)`](../../GT5/src/gt5_envshadow.cpp#L538)
- [`track_order(const ppu_context* ctx, bool early, bool gov)`](../../GT5/src/gt5_envshadow.cpp#L551): On the render thread, while the scene's loop stands at PassShadow (index i): it reads the entries behind i afresh for each pass. early: PassShadowLV right behind PassShadow; else back where the game has it.
- [`lv_release()`](../../GT5/src/gt5_envshadow.cpp#L598)
- [`lv_layer_begin(int k)`](../../GT5/src/gt5_envshadow.cpp#L605): PassShadowLV's layer k starts (PassShadowBase's loop is the same code for both passes).
- [`lv_render(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L615): PassShadowLV::render(this r3, context r4) = PassShadowBase slot 2 through its descriptor.
- [`wrap_passes()`](../../GT5/src/gt5_envshadow.cpp#L638): The two shadow passes' descriptors pointed at shadow\_render and lv\_render (one aligned word each). Once repointed they stay: with nothing to do the wrappers only call the game's passes.
- [`probe_line(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L646)
- [`probe_run_line(const ShadowRun* r, uint32_t impl, const uint32_t* before)`](../../GT5/src/gt5_envshadow.cpp#L669): \[probe\] The first runs and frames without the pass in detail (at most 12 lines of each kind in a session).
- [`probe_skip_line(const ShadowRun* r, uint32_t impl, uint32_t obj_before, int cascades_before, ...)`](../../GT5/src/gt5_envshadow.cpp#L680)
- [`now_ns()`](../../GT5/src/gt5_envshadow.cpp#L736)
- [`layer_release()`](../../GT5/src/gt5_envshadow.cpp#L743): \[far\] The left-out layer's clear flag and caster list back (only where they still hold what was written).
- [`layer_close(uint64_t t)`](../../GT5/src/gt5_envshadow.cpp#L753): \[layers\] The current layer's time into its sums.
- [`layer_probe_line()`](../../GT5/src/gt5_envshadow.cpp#L759)
- [`layer_begin(uint32_t obj, int k)`](../../GT5/src/gt5_envshadow.cpp#L796): A layer starts: the getter (obj, k) is about to run. Everything the layer reads after it is decided here.
- [`layers_run_start(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L847): Around a real run of the pass.
- [`layers_run_end()`](../../GT5/src/gt5_envshadow.cpp#L883)
- [`one_log(uint32_t obj)`](../../GT5/src/gt5_envshadow.cpp#L901)
- [`find_one_map(uint32_t code)`](../../GT5/src/gt5_envshadow.cpp#L917)
- [`sliver_look(const ppu_context* ctx, uint32_t pass)`](../../GT5/src/gt5_envshadow.cpp#L932)
- [`shadow_render(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L954): PassShadow::render(this r3, context r4). Left out: return (it returns nothing; its own early return when the context has no scene, 0x0093925C -\> 0x00939AD8, does the same), after the sampler is set as the pass would.
- [`find_shadow_tex(uint32_t code, uint32_t toc)`](../../GT5/src/gt5_envshadow.cpp#L1047): \[steady\] In PassShadowBase slot 2 (code, its TOC): a call of the sampler's setter T (one of T's first 4 words is stw r4,D(r3), D 0x800..0xFFF) after an mr r3,rX, rX the render state (lwz rX,d(r2), or addi rX,rY,lo after ...
- [`find_space_bits(uint32_t bcode, uint32_t btoc)`](../../GT5/src/gt5_envshadow.cpp#L1125): \[space\] D and G (see s\_obj\_data\_off). Probe only: a scan of the image for the getter.
- [`find_layer_getter(uint32_t bcode)`](../../GT5/src/gt5_envshadow.cpp#L1158): \[far\] \[layers\] The layer loop's viewport getter: a call in PassShadowBase slot 2 (bcode) to lwz r9,D(r3); slwi r4,r4,8; li r0,0; add r4,r4,r9; stw r0,0(r5); clrldi r4,r4,32; lwz r0,0xE8(r4); stw r0,0(r6)
- [`find_lv_pass(uint32_t bopd, uint32_t bcode)`](../../GT5/src/gt5_envshadow.cpp#L1188): \[track\] PassShadowLV: the vtable whose slot 2 is PassShadowBase's (bopd -\> bcode).
- [`find_shadow_pass()`](../../GT5/src/gt5_envshadow.cpp#L1205)
- [`track_wanted()`](../../GT5/src/gt5_envshadow.cpp#L1242): \[track\] Not chosen: with Ultra shadows, the player's or the ones this PC has by itself (gt5\_auto.cpp; nothing before its first word).
- [`envshadow_refresh()`](../../GT5/src/gt5_envshadow.cpp#L1252)
- [`envshadow_setting_changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_envshadow.cpp#L1342)
- [`race_envshadow_loaded()`](../../GT5/src/gt5_envshadow.cpp#L1344)
- [`gt5_envshadow_found(void)`](../../GT5/src/gt5_envshadow.cpp#L1379): For the in-game menu: bit 0 the shadow rate can be set here, bit 1 sun shadows can be switched off (PS3\_SHADOW\_CASCADES=0), bit 2 the reflection rate, bit 3 the far layers' rate (\[far\]), bit 4 the scenery's shadows on ...
- [`gt5_envshadow_refresh(void)`](../../GT5/src/gt5_envshadow.cpp#L1387): For gt5\_carlod.cpp's PS3\_SHADOW\_CASCADES callback: read the settings again (\[off\]; that key has no callback here).
- [`gt5_envshadow_gov_attach(void)`](../../GT5/src/gt5_envshadow.cpp#L1392): \[gov\] gt5\_governor.cpp (automatic detail), on the race thread: the shadow pass pointed at shadow\_render, as PS3\_SHADOW\_RATE would (one aligned word; it stays, and at rate 1 only calls the game's pass).
- [`gt5_envshadow_gov_rate(int rate)`](../../GT5/src/gt5_envshadow.cpp#L1404): \[gov\] The sun shadows redrawn at most every rate/60 s while the governor holds them down (1 = the player's own).
- [`gt5_envshadow_gov_far(int n)`](../../GT5/src/gt5_envshadow.cpp#L1411): \[far\]\[gov\] The far layers drawn on every nth run only while the governor holds them down (1 = the player's own). The pass is pointed at shadow\_render here if nothing else did yet (one aligned word; it stays).
- [`gt5_envshadow_car_begin(void)`](../../GT5/src/gt5_envshadow.cpp#L1425): \[layers\] gt5\_carlod.cpp around each car's shadow call (outermost): the time it took, in the layer being drawn.
- [`gt5_envshadow_car_end(uint64_t t0)`](../../GT5/src/gt5_envshadow.cpp#L1426)
- [`gt5_pre_shadow_layer(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L1435): \[far\] \[layers\] src/native/ppu\_natives.txt (wrap:shadow\_layer) puts these around the lifted viewport getter of the shadow object's layers (one caller: PassShadowBase's layer loop). Always 0: the getter runs as it is.
- [`gt5_hook_shadow_layer(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1442)
- [`grid_fine()`](../../GT5/src/gt5_envshadow.cpp#L1445): \[grid\] The shadows are finer than the PS3's: a wider square around a layer costs nothing one can see.
- [`grid_read(uint32_t ea, double* m)`](../../GT5/src/gt5_envshadow.cpp#L1460)
- [`grid_write(uint32_t ea, const double* m)`](../../GT5/src/gt5_envshadow.cpp#L1461)
- [`fit_log(uint32_t data, int count)`](../../GT5/src/gt5_envshadow.cpp#L1464): GT5\_SHADOW\_FIT\_LOG=\<file\> (tests): every fit of the sun's layers as the game made it, one record a run of the pass
- [`gt5_hook_shadow_fit(ppu_context*, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1477): src/native/ppu\_natives.txt (hook:shadow\_fit): the game has fitted the layers of the shadow object r3.
- [`turns_wanted()`](../../GT5/src/gt5_envshadow.cpp#L1542): Do the faces take turns now? -1: they would, but this is the other half of a comparison.
- [`gt5_pre_env_face(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L1564): \[turns\] One face, and its smaller levels. Non-zero = left out.
- [`gt5_hook_env_face(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1571)
- [`gt5_pre_env_mip(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L1572)
- [`gt5_hook_env_mip(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1579)
- [`gt5_pre_env_render(ppu_context* ctx)`](../../GT5/src/gt5_envshadow.cpp#L1584): \[env\] src/native/ppu\_natives.txt (wrap:env\_render) puts these around the lifted DynamicEnvMapRender slot 0, so the per-view render's direct call comes here first. Non-zero = left out
- [`gt5_hook_env_render(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1638)
- [`scene_entries(uint32_t scene, F fn)`](../../GT5/src/gt5_envshadow.cpp#L1651): fn(category, node, list) for every entry of a scene until it says false
- [`scenery_wanted()`](../../GT5/src/gt5_envshadow.cpp#L1664)
- [`gt5_pre_course_setup(ppu_context*)`](../../GT5/src/gt5_envshadow.cpp#L1680)
- [`gt5_hook_course_setup(ppu_context*, uint64_t r3, uint64_t r4, uint64_t, uint64_t)`](../../GT5/src/gt5_envshadow.cpp#L1681)

## gt5_extradetail.cpp

[GT5/src/gt5\_extradetail.cpp](../../GT5/src/gt5_extradetail.cpp), 162 lines, tried by [test\_extradetail.cpp](../../GT5/linux/test_extradetail.cpp)

What a race measures once a second, and what may change while it runs.

Settings: `GT5_SMOKE_FULL`, `PS3_CAR_DETAIL`, `PS3_WORLD_DETAIL`, `PS3_WORLD_ROUGHEST`

In the log: `[extra-detail]`

- [`settings_allow()`](../../GT5/src/gt5_extradetail.cpp#L57): What the settings leave to the rule.
- [`look()`](../../GT5/src/gt5_extradetail.cpp#L72)
- [`beat()`](../../GT5/src/gt5_extradetail.cpp#L126): At every vblank beat.
- [`busy(double busiest)`](../../GT5/src/gt5_extradetail.cpp#L153): Every period of the thread statistics: the busiest thread, 100 = one processor.

## gt5_extradetail.h

[GT5/src/gt5\_extradetail.h](../../GT5/src/gt5_extradetail.h), 96 lines, tried by [test\_extradetail.cpp](../../GT5/linux/test_extradetail.cpp)

When a race may have more than a PS3 drew while it runs (trees in the mirrors, smoke): the rule of gt5\_extradetail.cpp on its own, for linux/test\_extradetail.cpp.

- [`gt5_extradetail_rule::tick(const second& s)`](../../GT5/src/gt5_extradetail.h#L42): Once a second. Returns true when the step changed.

## gt5_headlamps.cpp

[GT5/src/gt5\_headlamps.cpp](../../GT5/src/gt5_headlamps.cpp), 135 lines

A car's headlights on whatever the light on the track (PS3\_HEADLIGHTS; the row "Headlights"). Off (the game's own way) unless chosen.

Settings: `PS3_HEADLIGHTS`, `PS3_HEADLIGHT_POWER`

In the log: `[headlights]`

- [`rd32(uint32_t a)`](../../GT5/src/gt5_headlamps.cpp#L48)
- [`guest(uint64_t a)`](../../GT5/src/gt5_headlamps.cpp#L49)
- [`rd64(uint32_t a)`](../../GT5/src/gt5_headlamps.cpp#L51)
- [`field(uint32_t w, unsigned mb)`](../../GT5/src/gt5_headlamps.cpp#L54): rldicl r3,r3,sh,mb: which bit it brings to the bottom; -1: something else
- [`loaded()`](../../GT5/src/gt5_headlamps.cpp#L56)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_headlamps.cpp#L69)
- [`gt5_headlamps_found(void)`](../../GT5/src/gt5_headlamps.cpp#L74): For the menu: whether this copy of the game can have it.
- [`gt5_headlamps_power_found(void)`](../../GT5/src/gt5_headlamps.cpp#L75)
- [`gt5_pre_addlight_gain(ppu_context* ctx)`](../../GT5/src/gt5_headlamps.cpp#L79): src/native/ppu\_natives.txt, wrap:addlight\_gain: r3 the drawing state, f1 to f3 the gain. The pass's call is the one that puts one number into all three
- [`gt5_hook_addlight_gain(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_headlamps.cpp#L101)
- [`gt5_hook_car_light_mode(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_headlamps.cpp#L105): src/native/ppu\_natives.txt, hook:car\_light\_mode: runs after the captured car's "which light mode" (r3 on entry the car's view: its +8 the car's record, +0x14 its captured state; the result the mode).

## gt5_highlights.cpp

[GT5/src/gt5\_highlights.cpp](../../GT5/src/gt5_highlights.cpp), 409 lines

GT5\_HIGHLIGHTS=1 (off by default): after a race its best moments are short videos in screenshots\\clips, five at most: overtakes, close fights, contacts, the fastest corner, the finish.

Settings: `GT5_HIGHLIGHTS`

In the log: `[highlights]`

- [`now_s()`](../../GT5/src/gt5_highlights.cpp#L84)
- [`remove_file(const std::wstring& f)`](../../GT5/src/gt5_highlights.cpp#L89)
- [`folders()`](../../GT5/src/gt5_highlights.cpp#L95)
- [`note(const wchar_t* name, const Race& race, const moments::Clip& c)`](../../GT5/src/gt5_highlights.cpp#L112): A line for the launcher's list. The file starts over when it is long: a clip without its line only has no track there.
- [`finish_race(Race& race)`](../../GT5/src/gt5_highlights.cpp#L126)
- [`finisher()`](../../GT5/src/gt5_highlights.cpp#L162)
- [`drop(size_t i)`](../../GT5/src/gt5_highlights.cpp#L184): Under s\_m from here on; what is to be cut goes into ask, and to the recorder once s\_m is free (its answer may come at once).
- [`keep(const std::vector<moments::Clip>& clips, std::vector<Ask>& ask)`](../../GT5/src/gt5_highlights.cpp#L190)
- [`throw_away()`](../../GT5/src/gt5_highlights.cpp#L211)
- [`send(const std::vector<Ask>& ask)`](../../GT5/src/gt5_highlights.cpp#L216)
- [`own_time()`](../../GT5/src/gt5_highlights.cpp#L222): The recorder's clock as the watch's; below 0: nothing is recorded now.
- [`close_race()`](../../GT5/src/gt5_highlights.cpp#L234): The race is over and every clip has been cut: the finisher's from here.
- [`piece(const gt5rec::Piece& p)`](../../GT5/src/gt5_highlights.cpp#L259): The recorder's answer, from a thread of its own.
- [`read_setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_highlights.cpp#L275)
- [`gt5_highlights_start(void)`](../../GT5/src/gt5_highlights.cpp#L284)
- [`gt5_highlights_wanted(void)`](../../GT5/src/gt5_highlights.cpp#L293)
- [`gt5_highlights_update(const Gt5CarState* st, const int* order, int n, const float* away_m, unsigned course)`](../../GT5/src/gt5_highlights.cpp#L295)
- [`gt5_highlights_ring(void)`](../../GT5/src/gt5_highlights.cpp#L332)
- [`gt5_highlights_ring_start(void)`](../../GT5/src/gt5_highlights.cpp#L368)
- [`gt5_highlights_flush(void)`](../../GT5/src/gt5_highlights.cpp#L382)
- [`gt5_highlights_shutdown(void)`](../../GT5/src/gt5_highlights.cpp#L395)

## gt5_highlights.h

[GT5/src/gt5\_highlights.h](../../GT5/src/gt5_highlights.h), 24 lines

GT5\_HIGHLIGHTS=1: after a race its best moments are there as short videos (screenshots\\clips, five at most). See gt5\_highlights.cpp. Windows only, as the video recorder is.

## gt5_oldshadow.h

[GT5/src/gt5\_oldshadow.h](../../GT5/src/gt5_oldshadow.h), 140 lines

What stands upright on a track of an earlier game throws a shadow (used by gt5\_nearparts.cpp; tested in linux/test\_nearparts.cpp).

The game draws its shadow map from parts of the track made for it: bit 0x0800 of a part's first word, layer 1 for what darkens the cars, and the small script of a piece names them for a shadow pass. The tracks of earlier games have neither, so a car stays bright beside a wall, under a bridge and below trees. Here each solid part that stands upright or looks down (a tunnel's ceiling) gets the mark and its piece's script a list for the pass: the second half of the shadow map only, drawn after the road and before the cars, as on the game's own tracks. The road keeps the shadows painted on it.

- [`oldshadow::Result::bytes()`](../../GT5/src/gt5_oldshadow.h#L29)
- [`oldshadow::upright(const Mem& m, uint32_t part, uint32_t formats, uint32_t n_formats, const Place& place)`](../../GT5/src/gt5_oldshadow.h#L36): Mostly upright, or facing down? A wall, a tree, a building, a ceiling, the underside of a bridge; not the road, a meadow or a slope.
- [`oldshadow::solids(const std::vector<uint8_t>& s, std::vector<uint32_t>* out)`](../../GT5/src/gt5_oldshadow.h#L61): The parts a script draws in the pictures' pass for solid parts. false: something in it this file doesn't know.
- [`oldshadow::with_shadow(std::vector<uint8_t>* s, const std::vector<uint32_t>& parts)`](../../GT5/src/gt5_oldshadow.h#L82): The same script with a list for the shadow pass behind it; in the pass's first half (layer 0, the road's shadows) still nothing.
- [`oldshadow::moved(const Mem& m, uint32_t course)`](../../GT5/src/gt5_oldshadow.h#L97): Has the model its addresses? (In the file, and until the game has worked through it, there are offsets from the model's beginning.)
- [`oldshadow::look(const Mem& m, uint32_t course, Result* out)`](../../GT5/src/gt5_oldshadow.h#L104): Mem: ok(ea, bytes), rd32(ea), rd16(ea), rdf(ea). Works on a model with offsets, too; changing one may wait only for its addresses.

## gt5_photo_math.h

[GT5/src/gt5\_photo\_math.h](../../GT5/src/gt5_photo_math.h), 133 lines

The arithmetic of Photo Mode's lens and of the camera path, with nothing of Windows, the game or the GPU in it, so a small test program can check it.

- [`gt5photomath::halton(unsigned i, unsigned base)`](../../GT5/src/gt5_photo_math.h#L24): The radical inverse of i in a base: the Halton sequence's numbers, spread evenly over 0..1 however many are taken (the first pictures already cover the whole opening, so the preview looks right early).
- [`gt5photomath::square_to_disc(double x, double y, double* dx, double* dy)`](../../GT5/src/gt5_photo_math.h#L37): A point of the unit square to a point of the unit disc, keeping the even spread (Shirley and Chiu's concentric map): x, y in 0..1, out in -1..1 with dx\*dx + dy\*dy \<= 1.
- [`gt5photomath::focal_m(double fov_deg)`](../../GT5/src/gt5_photo_math.h#L49): The focal length in metres of a lens with this field of view (degrees, top to bottom) on a 35 mm frame.
- [`gt5photomath::aperture_radius_m(double fov_deg, double fnum)`](../../GT5/src/gt5_photo_math.h#L57): The opening's radius in metres for an f-number (0 or less: a pinhole, no blur).
- [`gt5photomath::lens_sample(unsigned k, double radius_m, double* ox, double* oy, double* px, double* py)`](../../GT5/src/gt5_photo_math.h#L65): Picture k of a photo: where on the opening the eye is (metres along the camera's right and up), and the fraction of a pixel the picture moves (-0.5..0.5 each). Picture 0 is the middle of the opening and no move
- [`gt5photomath::point_offset(int x, int drawn, int part)`](../../GT5/src/gt5_photo_math.h#L79): A photo with more points than the window has pixels, `drawn` times `part` of them in a pixel each way
- [`gt5photomath::projection_rows(const float m[16])`](../../GT5/src/gt5_photo_math.h#L87): Which way a projection matrix (16 floats, m\[row \* 4 + column\]) carries w: 1 when its w is the last column (row vectors, v \* M, as the free camera's views are), 0 when it is the last row (column vectors, M \* v).
- [`gt5photomath::shift_projection(float m[16], double sx, double sy, int rows)`](../../GT5/src/gt5_photo_math.h#L94): The picture moved by (sx, sy) in the screen's -1..1 units: x' = x + sx w, y' = y + sy w.
- [`gt5photomath::lens_shift(double p00, double p11, double ox, double oy, double focus_m, double px, double py, ...)`](../../GT5/src/gt5_photo_math.h#L111): The shift that keeps the focus plane in place for an eye moved by (ox, oy) metres, plus the pixel move (px, py in pixels, w x h the picture), for a projection whose scales are p00 and p11.
- [`gt5photomath::srgb_to_linear(double c)`](../../GT5/src/gt5_photo_math.h#L121): The screen's colour curve (sRGB) and back: the pictures are added up in light, not in screen values, so a blurred bright light comes out as bright as through a lens.
- [`gt5photomath::linear_to_srgb(double c)`](../../GT5/src/gt5_photo_math.h#L125)

## gt5_rain.cpp

[GT5/src/gt5\_rain.cpp](../../GT5/src/gt5_rain.cpp), 120 lines, tried by [test\_rain.cpp](../../GT5/linux/test_rain.cpp)

Rain on any track (GT5\_RAIN=rain, changing, dry; not set = every race has the weather GT5 gave it).

GT5 lets it rain on the few tracks that have a wet version. Nothing in the race asks the track, though: the weather is worked out from the race's own numbers, the clock and a random number, and from the weather how much water lies on the road and how warm it is; that goes to every car's tyres on every track. The drops on the glass follow the weather too. What a dry track lacks is in its own files: a grey sky, fog and a road that looks wet. gt5\_wet.cpp ("Wet road") adds the sky and the road.

Settings: `GT5_RAIN`

In the log: `[rain]`

- [`rd32(const uint8_t* p)`](../../GT5/src/gt5_rain.cpp#L49)
- [`wr32(uint8_t* p, uint32_t v)`](../../GT5/src/gt5_rain.cpp#L50)
- [`wanted()`](../../GT5/src/gt5_rain.cpp#L53)
- [`change(uint8_t* d, Want w, float* water)`](../../GT5/src/gt5_rain.cpp#L60)
- [`gt5_pre_race_live(ppu_context* ctx)`](../../GT5/src/gt5_rain.cpp#L95): wrap:race\_live in src/native/ppu\_natives.txt: r3 the race, r4 its numbers (a word that leads to them).
- [`gt5_hook_race_live(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_rain.cpp#L117)
- [`gt5_rain_found(void)`](../../GT5/src/gt5_rain.cpp#L119)

## gt5_roundtrees.cpp

[GT5/src/gt5\_roundtrees.cpp](../../GT5/src/gt5_roundtrees.cpp), 389 lines, tried by [test\_roundtrees.cpp](../../GT5/linux/test_roundtrees.cpp)

"Round trees" (GT5\_ROUND\_TREES, on unless 0): the trees along a track are full from every side.

In the track's model a tree is one or two upright cards crossed at the trunk. The model's shapes are read from the disc in pieces while one drives (gt5\_scenery.cpp); each time one is there, a function of the game puts its addresses into the model's list of parts (wrap:tree\_part). In front of that this module looks at the shape: are there trees in it? Then the part gets corners and triangles of the port's own, made from the game's (gt5\_roundtrees.h), and the game goes on with them. It draws them itself, with its own material and light, in the picture, in mirrors and in reflections; no renderer knows of it.

Settings: `GT5_ROUND_TREES`, `PS3_WORLD_DETAIL`

In the log: `[round-trees]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_roundtrees.cpp#L42)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_roundtrees.cpp#L43)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_roundtrees.cpp#L44)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_roundtrees.cpp#L45)
- [`wrf(uint32_t ea, float f)`](../../GT5/src/gt5_roundtrees.cpp#L46)
- [`ram(uint32_t ea, uint32_t bytes = 4)`](../../GT5/src/gt5_roundtrees.cpp#L47)
- [`place(const Track& t, uint32_t v)`](../../GT5/src/gt5_roundtrees.cpp#L85): Addresses in a file count from its start until the game has gone over them.
- [`word(const Track& t, uint32_t v)`](../../GT5/src/gt5_roundtrees.cpp#L86)
- [`material(const Track& t, uint32_t number)`](../../GT5/src/gt5_roundtrees.cpp#L96)
- [`format(const Track& t, uint32_t number, Format* f)`](../../GT5/src/gt5_roundtrees.cpp#L123)
- [`box(uint32_t ea, V3* lo, V3* hi)`](../../GT5/src/gt5_roundtrees.cpp#L149): The box round a part.
- [`widen(uint32_t ea, V3 lo, V3 hi)`](../../GT5/src/gt5_roundtrees.cpp#L162): It has to hold the round trees too, or trees at the picture's edge go.
- [`roads(Track& t)`](../../GT5/src/gt5_roundtrees.cpp#L176): Where the road is: flat solid parts with more than one layer; and other flat ground of a small size, for a second look.
- [`picture(Track& t, int number)`](../../GT5/src/gt5_roundtrees.cpp#L198)
- [`room(Track& t, uint32_t bytes)`](../../GT5/src/gt5_roundtrees.cpp#L226)
- [`part_there(Track& t, uint32_t entry, uint32_t number)`](../../GT5/src/gt5_roundtrees.cpp#L240): One part's shape is there: entry {+0xC corners, +0x10 indices}.
- [`say(const Track& t)`](../../GT5/src/gt5_roundtrees.cpp#L301)
- [`track_of(uint32_t file)`](../../GT5/src/gt5_roundtrees.cpp#L310)
- [`setting(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_roundtrees.cpp#L334)
- [`loaded()`](../../GT5/src/gt5_roundtrees.cpp#L339)
- [`AtLoad::AtLoad()`](../../GT5/src/gt5_roundtrees.cpp#L345)
- [`gt5_roundtrees_found(void)`](../../GT5/src/gt5_roundtrees.cpp#L349)
- [`gt5_roundtrees_ended(uint32_t heap)`](../../GT5/src/gt5_roundtrees.cpp#L351)
- [`gt5_roundtrees_second(int race, float full, float card)`](../../GT5/src/gt5_roundtrees.cpp#L362): A card that can't keep up has fewer round trees from the next track on; never while one drives.
- [`gt5_pre_tree_part(ppu_context* ctx)`](../../GT5/src/gt5_roundtrees.cpp#L373)
- [`gt5_hook_tree_part(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_roundtrees.cpp#L388)

## gt5_roundtrees.h

[GT5/src/gt5\_roundtrees.h](../../GT5/src/gt5_roundtrees.h), 925 lines, tried by [test\_roundtrees.cpp](../../GT5/linux/test_roundtrees.cpp)

"Round trees" (GT5\_ROUND\_TREES): the parts without a game around them. gt5\_roundtrees.cpp hands in what lies in the game's memory, linux/test\_roundtrees.cpp checks them.

On most tracks a tree is one or two upright cards in the track's model, cut out of a picture, with the baked light in their corners. From a part of the model with such cards comes the same part with full trees in their place: more cards around the trunk, all of them bent, so that it is a tree from every side:

- [`roundtrees::operator+(V3 a, V3 b)`](../../GT5/src/gt5_roundtrees.h#L40)
- [`roundtrees::operator-(V3 a, V3 b)`](../../GT5/src/gt5_roundtrees.h#L41)
- [`roundtrees::operator*(V3 a, float k)`](../../GT5/src/gt5_roundtrees.h#L42)
- [`roundtrees::dot(V3 a, V3 b)`](../../GT5/src/gt5_roundtrees.h#L43)
- [`roundtrees::cross(V3 a, V3 b)`](../../GT5/src/gt5_roundtrees.h#L44)
- [`roundtrees::length(V3 a)`](../../GT5/src/gt5_roundtrees.h#L45)
- [`roundtrees::clamp(float v, float lo, float hi)`](../../GT5/src/gt5_roundtrees.h#L46)
- [`roundtrees::Picture::at(float u, float v)`](../../GT5/src/gt5_roundtrees.h#L53)
- [`roundtrees::dxt_bytes(int w, int h, int format)`](../../GT5/src/gt5_roundtrees.h#L63): The game's packed pictures: 0x86, 0x87 and 0x88 are DXT1, DXT3 and DXT5.
- [`roundtrees::read_dxt(const uint8_t* d, size_t have, int w, int h, int format, Picture* out)`](../../GT5/src/gt5_roundtrees.h#L64)
- [`roundtrees::Element::there()`](../../GT5/src/gt5_roundtrees.h#L101): One value of a corner. type: 1 parts of 32767, 2 float, 3 half, 4 parts of 255, 6 three packed into 11, 11 and 10 bits.
- [`roundtrees::Format::bytes(const Element& e)`](../../GT5/src/gt5_roundtrees.h#L105)
- [`roundtrees::Format::fits(const Element& e, int stride_)`](../../GT5/src/gt5_roundtrees.h#L106)
- [`roundtrees::Format::ok()`](../../GT5/src/gt5_roundtrees.h#L107)
- [`roundtrees::half_to_float(uint16_t h)`](../../GT5/src/gt5_roundtrees.h#L115)
- [`roundtrees::float_to_half(float f)`](../../GT5/src/gt5_roundtrees.h#L121)
- [`roundtrees::read(const uint8_t* corner, const Element& e, float out[4])`](../../GT5/src/gt5_roundtrees.h#L135)
- [`roundtrees::write(uint8_t* corner, const Element& e, const float v[4])`](../../GT5/src/gt5_roundtrees.h#L152)
- [`roundtrees::Look::leaves()`](../../GT5/src/gt5_roundtrees.h#L176): Green or brown, not grey, not white; full of holes and with an uneven edge.
- [`roundtrees::look_at(const Picture& p, float u0, float v0, float u1, float v1, int ref)`](../../GT5/src/gt5_roundtrees.h#L182)
- [`roundtrees::outline_of(const Picture& p, const Map& map, int ref)`](../../GT5/src/gt5_roundtrees.h#L208): The leaves on one wing: map(a, b, &u, &v) says where on the picture it is, a and b from 0 to 1 outward and up.
- [`roundtrees::Tree::to(V3 p)`](../../GT5/src/gt5_roundtrees.h#L273)
- [`roundtrees::Tree::from(V3 p)`](../../GT5/src/gt5_roundtrees.h#L274)
- [`roundtrees::Tree::turned(V3 d)`](../../GT5/src/gt5_roundtrees.h#L275)
- [`roundtrees::detail::Joined::Joined(int n)`](../../GT5/src/gt5_roundtrees.h#L288)
- [`roundtrees::detail::Joined::of(int a)`](../../GT5/src/gt5_roundtrees.h#L289)
- [`roundtrees::detail::Joined::join(int a, int b)`](../../GT5/src/gt5_roundtrees.h#L290)
- [`roundtrees::detail::Piece::cx()`](../../GT5/src/gt5_roundtrees.h#L299)
- [`roundtrees::detail::Piece::cz()`](../../GT5/src/gt5_roundtrees.h#L300)
- [`roundtrees::detail::position(const Part& p, int i)`](../../GT5/src/gt5_roundtrees.h#L303)
- [`roundtrees::detail::add_plane(std::vector<Plane>& all, float x, float z, float d, float area)`](../../GT5/src/gt5_roundtrees.h#L305)
- [`roundtrees::find(const Part& part, int* left)`](../../GT5/src/gt5_roundtrees.h#L317): The trees of a part. left: how many looked like trees and are made another way than I know.
- [`roundtrees::sample(const Wing& w, int side, float r, float y)`](../../GT5/src/gt5_roundtrees.h#L453): The value at (r, y) in the wing's plane: inside a triangle of that side, else at the nearest one.
- [`roundtrees::place(const Wing& w, int side, float r, float y, float* u, float* v)`](../../GT5/src/gt5_roundtrees.h#L477): Where on the picture a spot of the wing lies.
- [`roundtrees::width_at(const float* w, float b)`](../../GT5/src/gt5_roundtrees.h#L493)
- [`roundtrees::take_apart(const Part& part, Tree* tree)`](../../GT5/src/gt5_roundtrees.h#L501): false: made in a way I don't know, it stays as it is.
- [`roundtrees::crown_of(const Tree& t)`](../../GT5/src/gt5_roundtrees.h#L625)
- [`roundtrees::kind_of(const Tree& t)`](../../GT5/src/gt5_roundtrees.h#L642)
- [`roundtrees::light_at(const Tree& t, float x, float y, float z, float ox, float oz)`](../../GT5/src/gt5_roundtrees.h#L656): What the cards say about a place beside the trunk: x, z from the trunk in metres, y up; towards which side it looks (out). Each card counts the more, the nearer it stands to that direction.
- [`roundtrees::detail::Out::corner(const Tree& t, const Wing& w, V3 q, int s_, float r, float y, const Corner& c, V3 normal)`](../../GT5/src/gt5_roundtrees.h#L689): q: in the tree's own directions; r and y: which spot of the wing's side s it shows.
- [`roundtrees::detail::Out::triangle(int a, int b, int c)`](../../GT5/src/gt5_roundtrees.h#L714)
- [`roundtrees::detail::Out::at(int k)`](../../GT5/src/gt5_roundtrees.h#L715)
- [`roundtrees::detail::Out::square(int a, int b, int c, int d, V3 out)`](../../GT5/src/gt5_roundtrees.h#L717): Four corners of a net, seen from where `out` points.
- [`roundtrees::detail::rows_of(const float* w, float reach, int rows, std::vector<float>* width)`](../../GT5/src/gt5_roundtrees.h#L730): The heights a wing is cut at, so that few straight pieces hold all its leaves. rows: how many at most.
- [`roundtrees::detail::two_sided(Out& o, const std::vector<int>& net, int columns, V3 out)`](../../GT5/src/gt5_roundtrees.h#L758): A flat piece seen from both sides: with fronts only it is there twice.
- [`roundtrees::detail::dice(const Tree& t, int k)`](../../GT5/src/gt5_roundtrees.h#L768): The same number for the same tree at every load.
- [`roundtrees::detail::star(Out& o, const Tree& t, int level)`](../../GT5/src/gt5_roundtrees.h#L776): More wings: between two of the tree's own one from their pictures, all of them bent, so that none closes to a line.
- [`roundtrees::detail::seen_area(const uint8_t* corners, const Format& f, const uint16_t* index, size_t n, double share)`](../../GT5/src/gt5_roundtrees.h#L804): How much of it is drawn when it is seen level, the mean of all directions. share: of its triangles that show their fronts.
- [`roundtrees::build(const Part& part, const std::function<int(const V3& foot, float height)>& level, ...)`](../../GT5/src/gt5_roundtrees.h#L820): A part with full trees in place of its cards. level: how much a tree at that spot may have: 0 nothing, it stays as it is; 1 few corners; 2 all. false: no tree in it.
- [`roundtrees::Road::key(int x, int z)`](../../GT5/src/gt5_roundtrees.h#L901)
- [`roundtrees::Road::add(float x0, float z0, float x1, float z1)`](../../GT5/src/gt5_roundtrees.h#L902)
- [`roundtrees::Road::from(float x, float z)`](../../GT5/src/gt5_roundtrees.h#L911): 1000: further than 64 m.

## gt5_roundtrees_api.h

[GT5/src/gt5\_roundtrees\_api.h](../../GT5/src/gt5_roundtrees_api.h), 8 lines

See gt5\_roundtrees.cpp

## gt5_scenery.cpp

[GT5/src/gt5\_scenery.cpp](../../GT5/src/gt5_scenery.cpp), 616 lines, tried by [test\_scenery.cpp](../../GT5/linux/test_scenery.cpp)

The models along a track are there before they are needed, and stay (23 Dec 2026).

The game reads the detailed models of a track while driving, in pieces of some 70 KB, into a store that was made for the console: with 12 cars room for some 440 pieces. Once a picture its loader looks at the store. Models near the camera are asked for, two pieces at a time are read, each a step further a picture; and when fewer pieces are free than are waiting, every model goes that wasn't in the picture for three rounds. Three rounds were 100 ms on the console and are 12 ms at 240 pictures a second, and a PC that draws few pictures reads slowly. Scenery that is missing or comes late is that.

In the log: `[scenery]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_scenery.cpp#L48)
- [`rd16(uint32_t ea)`](../../GT5/src/gt5_scenery.cpp#L49)
- [`half(uint32_t ea)`](../../GT5/src/gt5_scenery.cpp#L50)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_scenery.cpp#L51)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_scenery.cpp#L52)
- [`wr16(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_scenery.cpp#L53)
- [`ok(uint32_t ea)`](../../GT5/src/gt5_scenery.cpp#L54)
- [`number(const char* name, int unset)`](../../GT5/src/gt5_scenery.cpp#L56)
- [`mode()`](../../GT5/src/gt5_scenery.cpp#L57)
- [`on()`](../../GT5/src/gt5_scenery.cpp#L58): looks and counts
- [`act()`](../../GT5/src/gt5_scenery.cpp#L59): and does it another way
- [`read_track(uint32_t file, Track* t)`](../../GT5/src/gt5_scenery.cpp#L69)
- [`now_us()`](../../GT5/src/gt5_scenery.cpp#L95)
- [`place()`](../../GT5/src/gt5_scenery.cpp#L127)
- [`model(uint32_t k)`](../../GT5/src/gt5_scenery.cpp#L137)
- [`there(uint32_t loader, uint32_t k)`](../../GT5/src/gt5_scenery.cpp#L139): All of a model's pieces are read. A piece has its place as soon as its read begins; until it is done it is the one of a read.
- [`missing(uint32_t k)`](../../GT5/src/gt5_scenery.cpp#L152): How many of its pieces nobody has asked for yet (a neighbour may have the others already).
- [`say(const char* when)`](../../GT5/src/gt5_scenery.cpp#L160)
- [`textures(uint32_t file, uint32_t* count)`](../../GT5/src/gt5_scenery.cpp#L177): How much graphics memory all of a track's textures take that are read while driving. Its file: +72 -\> {+22 how many, +28 -\> 32 bytes each {+4 bytes of its small sizes, +24 -\> {+12 bytes of its large ones, unpacked}, 0
- [`begin(uint32_t loader, uint32_t file)`](../../GT5/src/gt5_scenery.cpp#L199): Another track, or the same one made again.
- [`ahead(uint32_t loader, uint32_t free_, uint32_t from)`](../../GT5/src/gt5_scenery.cpp#L217): Models that nobody asked for yet, from the most urgent one outward: into the game's own list, behind everything it wants itself. At most four a round, so that the two reads don't run dry.
- [`reads(uint32_t loader)`](../../GT5/src/gt5_scenery.cpp#L255)
- [`gt5_scenery_clock(int64_t (*us)())`](../../GT5/src/gt5_scenery.cpp#L267)
- [`gt5_scenery_numbers(gt5_scenery_state* o)`](../../GT5/src/gt5_scenery.cpp#L268)
- [`course_file(const ppu_context* ctx, uint32_t pc)`](../../GT5/src/gt5_scenery.cpp#L275): The file of the track that is being put together: read from the game's own code behind its question for "the largest free piece" of main memory (it goes on to ask how large a piece of this track is, and has the file in ...
- [`gt5_scenery_need(const ppu_context* ctx, uint32_t pc)`](../../GT5/src/gt5_scenery.cpp#L306): How much memory all pieces of its models take.
- [`gt5_scenery_tex_need(const ppu_context* ctx, uint32_t pc)`](../../GT5/src/gt5_scenery.cpp#L316): The same for its textures, in graphics memory.
- [`bytes_of(uint32_t entry)`](../../GT5/src/gt5_scenery.cpp#L334)
- [`each_texture(uint32_t store, F f)`](../../GT5/src/gt5_scenery.cpp#L336): Every texture in the store, in the order the game goes through them: f(its place, its entry). false: not the lists as I know them.
- [`textures_back()`](../../GT5/src/gt5_scenery.cpp#L350): A few times a second: which of those thrown out are there again?
- [`gt5_scenery_tex_numbers(uint32_t* gone, uint32_t* kept, uint32_t* again)`](../../GT5/src/gt5_scenery.cpp#L362)
- [`gt5_pre_tex_clean(ppu_context* ctx)`](../../GT5/src/gt5_scenery.cpp#L364)
- [`gt5_hook_tex_clean(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_scenery.cpp#L404)
- [`places()`](../../GT5/src/gt5_scenery.cpp#L416)
- [`gt5_pre_tex_note(ppu_context* ctx)`](../../GT5/src/gt5_scenery.cpp#L418)
- [`gt5_hook_tex_note(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_scenery.cpp#L449)
- [`gt5_scenery_tex_places()`](../../GT5/src/gt5_scenery.cpp#L450)
- [`gt5_pre_tex_table(ppu_context* ctx)`](../../GT5/src/gt5_scenery.cpp#L454): The store's account of its graphics memory is made: r6 the entries, 0x800, one for each texture and one for each gap; the game doesn't look whether one is left either. A power of two
- [`gt5_hook_tex_table(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_scenery.cpp#L459)
- [`key_of(uint32_t entry)`](../../GT5/src/gt5_scenery.cpp#L466)
- [`textures_missing(uint32_t store, uint32_t table, std::vector<uint32_t>* out)`](../../GT5/src/gt5_scenery.cpp#L468): Those that aren't there. false: there is no room for all, or it isn't a store as I know it.
- [`gt5_pre_tex_round(ppu_context* ctx)`](../../GT5/src/gt5_scenery.cpp#L489)
- [`gt5_hook_tex_round(ppu_context*, uint64_t, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_scenery.cpp#L522)
- [`gt5_pre_scenery(ppu_context* ctx)`](../../GT5/src/gt5_scenery.cpp#L524)
- [`gt5_hook_scenery(ppu_context* ctx, uint64_t r3, uint64_t, uint64_t, uint64_t)`](../../GT5/src/gt5_scenery.cpp#L592)

## gt5_scenery.h

[GT5/src/gt5\_scenery.h](../../GT5/src/gt5_scenery.h), 12 lines, tried by [test\_scenery.cpp](../../GT5/linux/test_scenery.cpp)

See gt5\_scenery.cpp

## gt5_shaderahead.cpp

[GT5/src/gt5\_shaderahead.cpp](../../GT5/src/gt5_shaderahead.cpp), 150 lines, tried by [test\_shaderahead.cpp](../../GT5/linux/test_shaderahead.cpp)

The shader programs of a file the game has just loaded, told to the renderer at once.

Every car, wheel, track and sky brings its programs in a container ("SHDS", libs/video/rsx\_shds.h). A new program was compiled when something was first drawn with it: a car appeared piece by piece, or the picture stood still. The renderer can make a shader from the program alone (libs/video/rsx\_general\_d3d12.inc), so it only has to hear of it in time: a car's file is in memory a good while before the car is drawn.

In the log: `[ahead]`

- [`rd32(uint32_t a)`](../../GT5/src/gt5_shaderahead.cpp#L37)
- [`rd16(uint32_t a)`](../../GT5/src/gt5_shaderahead.cpp#L38)
- [`wr32(uint32_t a, uint32_t v)`](../../GT5/src/gt5_shaderahead.cpp#L39)
- [`good(uint32_t a)`](../../GT5/src/gt5_shaderahead.cpp#L40)
- [`run(int k, ppu_context* ctx)`](../../GT5/src/gt5_shaderahead.cpp#L45)
- [`vertex_program(ppu_context* ctx)`](../../GT5/src/gt5_shaderahead.cpp#L54)
- [`fragment_program(ppu_context* ctx)`](../../GT5/src/gt5_shaderahead.cpp#L63)
- [`find(uint32_t opd[2])`](../../GT5/src/gt5_shaderahead.cpp#L80): The two descriptors: 0 = not found.
- [`loaded(void)`](../../GT5/src/gt5_shaderahead.cpp#L126)
- [`Start::Start()`](../../GT5/src/gt5_shaderahead.cpp#L140)
- [`gt5_shaderahead_test_find(uint32_t opd[2])`](../../GT5/src/gt5_shaderahead.cpp#L148)
- [`gt5_shaderahead_test_loaded(void)`](../../GT5/src/gt5_shaderahead.cpp#L149)

## gt5_shadowgrid.h

[GT5/src/gt5\_shadowgrid.h](../../GT5/src/gt5_shadowgrid.h), 204 lines, tried by [test\_shadowgrid.cpp](../../GT5/linux/test_shadowgrid.cpp)

The layers of the sun's shadow map on a grid that stays where it is in the world. The arithmetic alone, for gt5\_envshadow.cpp (\[grid\], PS3\_SHADOW\_STEADY) and linux/test\_shadowgrid.cpp.

The game fits each layer to what the camera sees, as tightly as it can, anew for every picture: the map turns, moves and changes its size with the camera. The edge of a shadow that stands still falls on other texels in every picture, and crawls: a point on an edge changes by 6 % a picture on average at High quality while driving through a bend, one in ten by 15 % (reckoned for a view of 60 degrees, 120 pictures a second). A finer map makes it less, not better.

- [`gt5_shadow_grid::dot(const double* a, const double* b)`](../../GT5/src/gt5_shadowgrid.h#L37)
- [`gt5_shadow_grid::unit(double* a)`](../../GT5/src/gt5_shadowgrid.h#L38)
- [`gt5_shadow_grid::cross(const double* a, const double* b, double* c)`](../../GT5/src/gt5_shadowgrid.h#L39)
- [`gt5_shadow_grid::row(const mat m, int r, double* v)`](../../GT5/src/gt5_shadowgrid.h#L43)
- [`gt5_shadow_grid::mul(const mat a, const mat b, mat c)`](../../GT5/src/gt5_shadowgrid.h#L44): c = a b; c is neither of them
- [`gt5_shadow_grid::invert(const mat m, mat out)`](../../GT5/src/gt5_shadowgrid.h#L49)
- [`gt5_shadow_grid::affine(const mat m)`](../../GT5/src/gt5_shadowgrid.h#L65)
- [`gt5_shadow_grid::plain(const mat m)`](../../GT5/src/gt5_shadowgrid.h#L67): Only a size and a place for each direction.
- [`gt5_shadow_grid::base(const mat p, const mat light, mat b)`](../../GT5/src/gt5_shadowgrid.h#L74): From the matrices' start to a layer's picture: its projection, or that times the light's view where the projection alone doesn't turn.
- [`gt5_shadow_grid::look(const mat p, const mat light, const mat view)`](../../GT5/src/gt5_shadowgrid.h#L81): Once a picture, with the first layer: where the matrices start. The light stands still while the camera turns, so of the two readings the one whose light direction stays is right. Six answers in a row decide.
- [`gt5_shadow_grid::tell(const mat p, const mat light, const mat view, const double* at)`](../../GT5/src/gt5_shadowgrid.h#L105): The same at once, from a place that is surely in a layer (camera's frame: x right, y up, z back): the reading that has it there.
- [`gt5_shadow_grid::put(int k, mat p, const mat light, mat r, const mat view, int w, int h, ...)`](../../GT5/src/gt5_shadowgrid.h#L123): Layer k: p its projection, r the matrix that finds a place in it, both changed; light its view; view the camera's; w x h its texels. ball
- [`gt5_shadow_grid::forget()`](../../GT5/src/gt5_shadowgrid.h#L202)

## gt5_shadowreach.cpp

[GT5/src/gt5\_shadowreach.cpp](../../GT5/src/gt5_shadowreach.cpp), 108 lines

PS3\_SHADOW\_REACH: how far the sun's shadows reach and how sharp they are close up (Tenzor, 25 Nov 2026: "can shadow cascade range and resolution be increased?"; JohnnyGusta). Job wlook, item 48 of the 17 Dec list. The numbers only: gt5\_carlod.cpp's track wrapper (env\_push) writes them around the per-view call that copies the track's shadow blocks into the view, and puts the game's back after it, as it does for PS3\_SHADOW\_DIST.

Settings: `PS3_SHADOW_REACH`

In the log: `[reach]`

- [`mode_of(const char* v)`](../../GT5/src/gt5_shadowreach.cpp#L38)
- [`plausible(float v)`](../../GT5/src/gt5_shadowreach.cpp#L47)
- [`gt5_shadowreach_refresh(void)`](../../GT5/src/gt5_shadowreach.cpp#L52): Reads PS3\_SHADOW\_REACH again; 1 when it asks for anything (gt5\_carlod.cpp then wraps the track's call).
- [`gt5_shadowreach_on(void)`](../../GT5/src/gt5_shadowreach.cpp#L67)
- [`gt5_shadowreach_block(float far_in, const float split_in[3], int n, int shorter, float* far_out, ...)`](../../GT5/src/gt5_shadowreach.cpp#L73): One shadow block: its far distance, splitDist\[0..2\] and its layer count (after PS3\_SHADOW\_CASCADES). The new values go to far\_out / split\_out (copies of the inputs where nothing changes). Returns a mask of what changed

## gt5_smoke.cpp

[GT5/src/gt5\_smoke.cpp](../../GT5/src/gt5_smoke.cpp), 211 lines, tried by [test\_smoke.cpp](../../GT5/linux/test_smoke.cpp)

More tyre smoke and dust straight into the picture while this PC has time to spare.

GT5 draws smoke and dust straight into the picture only while there is little of it. The smokeRender job adds up how much of the screen all puffs cover, in screens of 1280x1080, and picks where they are drawn: up to 0.8 screens the picture itself up to 2.4 / 3.75 / 6.7 / more a picture of 640x360 / 512x288 / 384x216 / 256x144, stretched over the screen The last ones are where a big cloud turned into coarse blocks with a rim around the cars in front of it. A PS3's card had no time for more. The first number is a constant plus smokeSubBufferThreshold, a number of the track's in the smoke's own object, and the others are worked out from the two: (first \* 1280\*1080 - 552960) / (width \* height).

Settings: `GT5_SMOKE_FULL`

In the log: `[smoke]`

- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_smoke.cpp#L57)
- [`rd32(uint32_t ea)`](../../GT5/src/gt5_smoke.cpp#L62)
- [`heap(uint32_t ea)`](../../GT5/src/gt5_smoke.cpp#L68)
- [`extra()`](../../GT5/src/gt5_smoke.cpp#L70)
- [`draw(ppu_context* ctx, uint32_t self, void (*fn)(ppu_context*))`](../../GT5/src/gt5_smoke.cpp#L84)
- [`wrap_draw(ppu_context* ctx)`](../../GT5/src/gt5_smoke.cpp#L113)
- [`wrap_forward(ppu_context* ctx)`](../../GT5/src/gt5_smoke.cpp#L114)
- [`loaded()`](../../GT5/src/gt5_smoke.cpp#L129)
- [`gt5_smoke_step(int step)`](../../GT5/src/gt5_smoke.cpp#L152): gt5\_extradetail.cpp: the step it is at. Returns 0 when this executable's smoke isn't as known.
- [`gt5_smoke_find(void)`](../../GT5/src/gt5_smoke.cpp#L158)

## gt5_smoke.h

[GT5/src/gt5\_smoke.h](../../GT5/src/gt5_smoke.h), 21 lines, tried by [test\_smoke.cpp](../../GT5/linux/test_smoke.cpp)

How much tyre smoke is drawn straight into the picture (gt5\_smoke.cpp): its steps and its finder, for gt5\_extradetail.cpp and linux/test\_smoke.cpp.

- [`gt5_smoke_extra(int step)`](../../GT5/src/gt5_smoke.h#L9): What is added to the game's 0.8 screens at each step of extra detail: 1.2, 1.6 and 2 screens. Not more: the limits of the smaller pictures go up with it six times as fast (gt5\_smoke\_limit).
- [`gt5_smoke_limit(float first, int w, int h)`](../../GT5/src/gt5_smoke.h#L11): The game's own sum: up to how many screens of smoke a picture of w x h is used, when up to `first` go into the picture.

## gt5_sunglare.cpp

[GT5/src/gt5\_sunglare.cpp](../../GT5/src/gt5_sunglare.cpp), 262 lines

PS3\_SUN\_GLARE: the game's sun glare (its bloom and lens flare) at a chosen strength, for tracks where the sun washes the picture out (KDBNR78, Discord 1-2 Dec 2026: "the sun shines so hard"). Job wlook, item 50 of the 17 Dec list. Research and tools: wip\_v0102\\wants1217\\wlook (tools\\glare\_check.py).

Settings: `PS3_SUN_GLARE`

In the log: `[sunglare]`, `[sunglare-probe]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_sunglare.cpp#L56)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_sunglare.cpp#L57)
- [`s16(uint32_t w)`](../../GT5/src/gt5_sunglare.cpp#L58)
- [`in_image(uint32_t ea)`](../../GT5/src/gt5_sunglare.cpp#L59)
- [`heap_ptr(uint32_t ea)`](../../GT5/src/gt5_sunglare.cpp#L60)
- [`u2f(uint32_t u)`](../../GT5/src/gt5_sunglare.cpp#L61)
- [`f2u(float f)`](../../GT5/src/gt5_sunglare.cpp#L62)
- [`find_word(uint32_t value, uint32_t from)`](../../GT5/src/gt5_sunglare.cpp#L64)
- [`find_vtables(const char* name, uint32_t* out, int max)`](../../GT5/src/gt5_sunglare.cpp#L76): As gt5\_envshadow.cpp's (and gt5\_carlod.cpp's) find\_vtables: the vtables of the class with this type name.
- [`count_words(uint32_t value)`](../../GT5/src/gt5_sunglare.cpp#L97)
- [`find_fields(uint32_t code)`](../../GT5/src/gt5_sunglare.cpp#L124): In slot 0's first 0x100 instructions (see the head of the file): the weights loop and the lens flare call.
- [`plausible(float v)`](../../GT5/src/gt5_sunglare.cpp#L147)
- [`probe_line(uint32_t self)`](../../GT5/src/gt5_sunglare.cpp#L151)
- [`glare_render(ppu_context* ctx)`](../../GT5/src/gt5_sunglare.cpp#L163)
- [`refresh()`](../../GT5/src/gt5_sunglare.cpp#L203)
- [`changed(const char*, const char*, const char*, void*)`](../../GT5/src/gt5_sunglare.cpp#L229)
- [`sunglare_loaded()`](../../GT5/src/gt5_sunglare.cpp#L231)
- [`gt5_sunglare_found(void)`](../../GT5/src/gt5_sunglare.cpp#L261): For the menus: 1 when the game's glare was found (the row is shown).

## gt5_texcars.cpp

[GT5/src/gt5\_texcars.cpp](../../GT5/src/gt5_texcars.cpp), 135 lines

Which car a saved texture belongs to, for the launcher's HD pack maker ("Standard cars only", "Cars only") and its liveries (GT5TexPack.cs). Only while PS3\_TEX\_DUMP=1 (Save the game's textures); off, nothing here runs but one test per path the game looks up.

Settings: `PS3_TEX_DUMP`

In the log: `[texcars]`

- [`now_ms()`](../../GT5/src/gt5_texcars.cpp#L44)
- [`car_path(const char* p, char* part, size_t part_cap, char* id, size_t id_cap)`](../../GT5/src/gt5_texcars.cpp#L51): "car/\<part\>/\<id\>..." -\> part and id (letters and digits only, as the game's car ids are). false: not a car's file.
- [`owner(char* out, int cap)`](../../GT5/src/gt5_texcars.cpp#L71): The dump's question (rsx\_texpack.c, the render thread): whose is the texture being saved now?
- [`start()`](../../GT5/src/gt5_texcars.cpp#L89)
- [`gt5_texcars_path_watch(void)`](../../GT5/src/gt5_texcars.cpp#L101)
- [`gt5_texcars_path_seen(const char* path)`](../../GT5/src/gt5_texcars.cpp#L105): Every path the game looks up (gt5\_modfiles.cpp's alias hook: the game holds its device list's lock, so only a lock of our own and a copy here; owners.txt is written by the texture pack's file thread).

## gt5_trees.cpp

[GT5/src/gt5\_trees.cpp](../../GT5/src/gt5_trees.cpp), 351 lines, tried by [test\_trees.cpp](../../GT5/linux/test_trees.cpp)

Trees farther away in the mirrors and in the road's reflection while this PC has time to spare.

GT5 draws the trees beside a track out to a distance of the track's own for each picture they are in (the game's defaults, which its tracks can change): 1000 m in the view, 100 m in the mirrors, 100 m in the cars' paint, 250 m in a road that mirrors its surroundings. Behind the car the trees so end a hundred metres back. That is a PS3's time, not a look: in the view the same trees stand ten times as far.

Here the mirrors' and the road's distance are raised around the one call that draws the trees and put back after it. How far is gt5\_extradetail.cpp's to say: the mirrors 2, 3 and 4 times as far at its three steps, the road's reflection half as much more, never farther than the view's own; the game's distances at none (a PC that is busy, lost frames).

Settings: `PS3_MIRROR_TREES`

In the log: `[trees]`

- [`rd32(uint32_t ea)`](../../GT5/src/gt5_trees.cpp#L63)
- [`wr32(uint32_t ea, uint32_t v)`](../../GT5/src/gt5_trees.cpp#L69)
- [`rdf(uint32_t ea)`](../../GT5/src/gt5_trees.cpp#L74)
- [`bits(float f)`](../../GT5/src/gt5_trees.cpp#L75)
- [`heap(uint32_t ea)`](../../GT5/src/gt5_trees.cpp#L76)
- [`factor(int* step)`](../../GT5/src/gt5_trees.cpp#L79): The mirrors' factor: the setting's, or the step's.
- [`work_memory()`](../../GT5/src/gt5_trees.cpp#L92)
- [`run(ppu_context* ctx)`](../../GT5/src/gt5_trees.cpp#L100)
- [`say(uint32_t self, uint32_t pass, float mirror)`](../../GT5/src/gt5_trees.cpp#L113)
- [`wrap_draw(ppu_context* ctx)`](../../GT5/src/gt5_trees.cpp#L137)
- [`loaded()`](../../GT5/src/gt5_trees.cpp#L206)
- [`branch_to(uint32_t ea)`](../../GT5/src/gt5_trees.cpp#L220): where a `b` or `bl` at ea goes
- [`gt5_trees_step(int step)`](../../GT5/src/gt5_trees.cpp#L228): gt5\_extradetail.cpp: the step it is at. Returns 0 when this executable's trees aren't as known.
- [`gt5_trees_find(void)`](../../GT5/src/gt5_trees.cpp#L234)

## gt5_trees.h

[GT5/src/gt5\_trees.h](../../GT5/src/gt5_trees.h), 61 lines, tried by [test\_trees.cpp](../../GT5/linux/test_trees.cpp)

Trees farther away in the mirrors and in the road's reflection (gt5\_trees.cpp): its places and the sums about the trees' memory, for gt5\_extradetail.cpp and linux/test\_trees.cpp.

- [`gt5_trees_mirror(int step)`](../../GT5/src/gt5_trees.h#L8): The mirrors' tree distance at each step of extra detail: twice, three and four times the track's.
- [`gt5_trees_road(float mirror)`](../../GT5/src/gt5_trees.h#L10): The road's reflection starts at 250 m where the mirrors start at 100: half as much more.
- [`gt5_trees_room::at(uint32_t object, uint32_t which_half)`](../../GT5/src/gt5_trees.h#L34): Before a draw: a new object is a new race, the other half of the memory a new frame. Returns true for a new race.
- [`gt5_trees_room::give(int who, int64_t left, int share, int sets)`](../../GT5/src/gt5_trees.h#L47): What this picture may use of the `left` bytes, for each of its `sets` of trees; 0 = leave everything as the game has it. `share`: the game gives it left / share.

## upscale_dlss.cpp

[GT5/src/upscale/upscale\_dlss.cpp](../../GT5/src/upscale/upscale_dlss.cpp), 1012 lines

gt5\_upscale\_dlss.dll: NVIDIA DLSS behind gt5\_upscale.h: Super Resolution and DLAA (the upscaler's calls) and DLSS Frame Generation (the fg\_ calls, interface version 2).

This file is the project's own; what it includes and links (nvsdk\_ngx\*.h, nvsdk\_ngx\_d.lib) is NVIDIA's DLSS SDK, which is NOT part of the project: scripts\\add\_dlss.ps1 fetches it from NVIDIA's repository on the player's PC, after showing NVIDIA's licence, and builds this DLL there. nvngx\_dlss.dll and nvngx\_dlssg.dll (NVIDIA's, signed) sit next to it. The game loads gt5\_upscale\_dlss.dll if it is there and never needs it.

NGX rules kept here: one thread (the renderer's), LDR colour by leaving IsHDR off, vectors at render size in pixels, no sharpening (deprecated in DLSS), features released by destroy() / fg\_destroy() only.

- [`set_error(const char* what, NVSDK_NGX_Result r)`](../../GT5/src/upscale/upscale_dlss.cpp#L61)
- [`quality_of(gt5_upscale_mode m)`](../../GT5/src/upscale/upscale_dlss.cpp#L69)
- [`find_dirs()`](../../GT5/src/upscale/upscale_dlss.cpp#L83): The folder this DLL is in (NVIDIA's DLLs sit beside it), and GT5\_NGX\_DIR if set (tests): both are given to NGX as places to look, after the game's own folder.
- [`fg_addon()`](../../GT5/src/upscale/upscale_dlss.cpp#L101): An add-on of the player's own beside gt5.exe that lets DLSS Frame Generation run on an RTX 20 or 30 (dlssg\_sm86, github.com/sdli1995/dlssg\_for\_sm86; KDBNR78, 26 Dec 2026). It isn't ours and never comes with the port.
- [`find_ngx_file(const wchar_t* name, char* version, size_t cap)`](../../GT5/src/upscale/upscale_dlss.cpp#L112)
- [`dlss_init(ID3D12Device* device, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/upscale/upscale_dlss.cpp#L141)
- [`dlss_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode mode, unsigned* render_w, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L197)
- [`dlss_destroy()`](../../GT5/src/upscale/upscale_dlss.cpp#L209)
- [`dlss_create(ID3D12GraphicsCommandList* list, unsigned render_w, unsigned render_h, unsigned out_w, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L215)
- [`dlss_evaluate(const gt5_upscale_frame* fr)`](../../GT5/src/upscale/upscale_dlss.cpp#L251)
- [`gpu_scheduling_on()`](../../GT5/src/upscale/upscale_dlss.cpp#L277): Is Windows' hardware-accelerated GPU scheduling on for this card? (NVIDIA asks for it.) -1 when it cannot be told.
- [`dlss_fg_caps(gt5_fg_caps* caps)`](../../GT5/src/upscale/upscale_dlss.cpp#L292)
- [`dlss_fg_destroy()`](../../GT5/src/upscale/upscale_dlss.cpp#L341)
- [`dlss_fg_create(ID3D12GraphicsCommandList* list, unsigned out_w, unsigned out_h, unsigned rect_w, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L348)
- [`mat_identity(float m[4][4])`](../../GT5/src/upscale/upscale_dlss.cpp#L394)
- [`mat_given(const float* m)`](../../GT5/src/upscale/upscale_dlss.cpp#L395)
- [`dlss_fg_evaluate(const gt5_fg_frame* fr)`](../../GT5/src/upscale/upscale_dlss.cpp#L397)
- [`dlss_fg_state(gt5_fg_state* st)`](../../GT5/src/upscale/upscale_dlss.cpp#L493)
- [`dlss_shutdown(ID3D12Device* device)`](../../GT5/src/upscale/upscale_dlss.cpp#L500)
- [`dlss_last_error()`](../../GT5/src/upscale/upscale_dlss.cpp#L509)
- [`gt5_upscale_get(void)`](../../GT5/src/upscale/upscale_dlss.cpp#L518)
- [`vkdlss::add_ext(int which, const char* name)`](../../GT5/src/upscale/upscale_dlss.cpp#L557)
- [`vkdlss::data_dir()`](../../GT5/src/upscale/upscale_dlss.cpp#L568): The folder NGX may write its logs to when asked before init (the game's logs folder, as the loader uses).
- [`vkdlss::discovery(NVSDK_NGX_FeatureDiscoveryInfo* d, NVSDK_NGX_Feature f, NVSDK_NGX_FeatureCommonInfo* info)`](../../GT5/src/upscale/upscale_dlss.cpp#L581)
- [`vkdlss::vk_instance_extensions(unsigned* count, const char* const** names)`](../../GT5/src/upscale/upscale_dlss.cpp#L597)
- [`vkdlss::vk_device_extensions(VkInstance instance, VkPhysicalDevice phys, PFN_vkGetInstanceProcAddr gipa, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L613)
- [`vkdlss::vk_init(const gt5_vk_device* dev, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/upscale/upscale_dlss.cpp#L631)
- [`vkdlss::vk_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode mode, unsigned* render_w, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L694)
- [`vkdlss::vk_destroy()`](../../GT5/src/upscale/upscale_dlss.cpp#L706)
- [`vkdlss::vk_create(VkCommandBuffer cmd, unsigned render_w, unsigned render_h, unsigned out_w, unsigned out_h, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L712)
- [`vkdlss::res_of(const gt5_vk_image& im, bool write)`](../../GT5/src/upscale/upscale_dlss.cpp#L747)
- [`vkdlss::vk_evaluate(const gt5_upscale_vk_frame* fr)`](../../GT5/src/upscale/upscale_dlss.cpp#L753)
- [`vkdlss::vk_gpu_scheduling_on()`](../../GT5/src/upscale/upscale_dlss.cpp#L784): Hardware-accelerated GPU scheduling, for this card (the LUID Vulkan 1.1 gives): -1 when it cannot be told.
- [`vkdlss::vk_fg_caps(gt5_fg_caps* caps)`](../../GT5/src/upscale/upscale_dlss.cpp#L808)
- [`vkdlss::vk_fg_destroy()`](../../GT5/src/upscale/upscale_dlss.cpp#L851)
- [`vkdlss::vk_fg_create(VkCommandBuffer cmd, unsigned out_w, unsigned out_h, unsigned rect_w, unsigned rect_h, ...)`](../../GT5/src/upscale/upscale_dlss.cpp#L858)
- [`vkdlss::vk_fg_evaluate(const gt5_fg_vk_frame* fr)`](../../GT5/src/upscale/upscale_dlss.cpp#L901)
- [`vkdlss::vk_fg_state(gt5_fg_state* st)`](../../GT5/src/upscale/upscale_dlss.cpp#L986)
- [`vkdlss::vk_shutdown()`](../../GT5/src/upscale/upscale_dlss.cpp#L993)
- [`gt5_upscale_get_vk(void)`](../../GT5/src/upscale/upscale_dlss.cpp#L1010)

## upscale_fsr.cpp

[GT5/src/upscale/upscale\_fsr.cpp](../../GT5/src/upscale/upscale_fsr.cpp), 984 lines

gt5\_upscale\_fsr.dll: AMD FSR behind gt5\_upscale.h: the upscaler (anti-aliasing at the picture's own size, "Native AA", or the picture drawn smaller and rebuilt; Direct3D 12 only) and FSR 3 frame generation (the fg\_ calls of interface version 2, Direct3D 12 and Vulkan).

Settings: `GT5_FSR_UP_VERSION`

In the log: `[fsr]`

- [`rc_name(ffxReturnCode_t r)`](../../GT5/src/upscale/upscale_fsr.cpp#L80)
- [`set_error(const char* what, ffxReturnCode_t r)`](../../GT5/src/upscale/upscale_fsr.cpp#L94)
- [`ffx_message(uint32_t type, const wchar_t* message)`](../../GT5/src/upscale/upscale_fsr.cpp#L96)
- [`signed_by_amd(const wchar_t* path)`](../../GT5/src/upscale/upscale_fsr.cpp#L102): AMD's DLL must be AMD's: Authenticode valid and the signer's name AMD's.
- [`find_dir(wchar_t* out)`](../../GT5/src/upscale/upscale_fsr.cpp#L126): The folder AMD's loader is in (and the effects' DLLs beside it): this DLL's own, or GT5\_FSR\_DIR (tests).
- [`pick_version(ID3D12Device* device, uint64_t desc_type, const char* what, const char* env, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L157): Which versions of one effect AMD's DLLs offer on this card, and which one this plug-in takes
- [`fsr_start(ID3D12Device* device)`](../../GT5/src/upscale/upscale_fsr.cpp#L199): Once (AMD's DLLs stay loaded): the loader, then each effect whose DLL is there and AMD's. s\_why / s\_up\_why say why an effect is not to be had.
- [`fsr_init(ID3D12Device* device, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/upscale/upscale_fsr.cpp#L265)
- [`fsr_fg_caps(gt5_fg_caps* caps)`](../../GT5/src/upscale/upscale_fsr.cpp#L283)
- [`fsr_fg_destroy()`](../../GT5/src/upscale/upscale_fsr.cpp#L296)
- [`fsr_fg_create(ID3D12GraphicsCommandList* list, unsigned out_w, unsigned out_h, unsigned rect_w, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L311)
- [`res(ID3D12Resource* r, uint32_t state)`](../../GT5/src/upscale/upscale_fsr.cpp#L365): One of the renderer's textures as AMD's API wants it described. A typeless 8-bit colour texture is read as UNORM.
- [`fsr_fg_evaluate(const gt5_fg_frame* fr)`](../../GT5/src/upscale/upscale_fsr.cpp#L372)
- [`fsr_fg_state(gt5_fg_state* st)`](../../GT5/src/upscale/upscale_fsr.cpp#L446)
- [`ffx_quality(gt5_upscale_mode m)`](../../GT5/src/upscale/upscale_fsr.cpp#L468)
- [`fsr_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode mode, unsigned* render_w, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L480): The render size: AMD's own query when it answers, else its documented ratios (1.0, 1.5, 1.7, 2.0, 3.0).
- [`fsr_destroy()`](../../GT5/src/upscale/upscale_fsr.cpp#L500)
- [`fsr_back_to_31(const char* what, ffxReturnCode_t rc)`](../../GT5/src/upscale/upscale_fsr.cpp#L509): The newest version AMD offers for this card (FSR 4 on a Radeon RX 9000) was asked for and doesn't work here: 3.1 from now on. False when 3.1 is what is in use already, or isn't offered.
- [`fsr_create(ID3D12GraphicsCommandList* list, unsigned render_w, unsigned render_h, unsigned out_w, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L518)
- [`fsr_evaluate(const gt5_upscale_frame* fr)`](../../GT5/src/upscale/upscale_fsr.cpp#L569)
- [`fsr_shutdown(ID3D12Device* device)`](../../GT5/src/upscale/upscale_fsr.cpp#L616)
- [`fsr_last_error()`](../../GT5/src/upscale/upscale_fsr.cpp#L625)
- [`gt5_upscale_get(void)`](../../GT5/src/upscale/upscale_fsr.cpp#L634)
- [`gt5_upscale_in_use(void)`](../../GT5/src/upscale/upscale_fsr.cpp#L637): The upscaler now in use, as AMD names it ("3.1.5", "4.0.3"), for the line under Anti-aliasing in the F1 menu (gt5\_upscale.h, GT5\_UPSCALE\_IN\_USE\_NAME); "" while none is made.
- [`vkfsr::find_vk_dir(wchar_t* out)`](../../GT5/src/upscale/upscale_fsr.cpp#L682)
- [`vkfsr::vk_instance_extensions(unsigned* count, const char* const** names)`](../../GT5/src/upscale/upscale_fsr.cpp#L709)
- [`vkfsr::vk_device_extensions(VkInstance, VkPhysicalDevice, PFN_vkGetInstanceProcAddr, unsigned* count, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L715)
- [`vkfsr::vk_init(const gt5_vk_device* dev, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/upscale/upscale_fsr.cpp#L722)
- [`vkfsr::vk_fg_caps(gt5_fg_caps* caps)`](../../GT5/src/upscale/upscale_fsr.cpp#L800)
- [`vkfsr::vk_fg_destroy()`](../../GT5/src/upscale/upscale_fsr.cpp#L813)
- [`vkfsr::vk_fg_create(VkCommandBuffer cmd, unsigned out_w, unsigned out_h, unsigned rect_w, unsigned rect_h, ...)`](../../GT5/src/upscale/upscale_fsr.cpp#L827)
- [`vkfsr::res_vk(const gt5_vk_image& im)`](../../GT5/src/upscale/upscale_fsr.cpp#L881): One of the renderer's images as AMD's API wants it: the image, its description, the GENERAL layout.
- [`vkfsr::vk_fg_evaluate(const gt5_fg_vk_frame* fr)`](../../GT5/src/upscale/upscale_fsr.cpp#L892)
- [`vkfsr::vk_fg_state(gt5_fg_state* st)`](../../GT5/src/upscale/upscale_fsr.cpp#L962)
- [`vkfsr::vk_shutdown()`](../../GT5/src/upscale/upscale_fsr.cpp#L969)
- [`gt5_upscale_get_vk(void)`](../../GT5/src/upscale/upscale_fsr.cpp#L982)

## upscale_xess.cpp

[GT5/src/upscale/upscale\_xess.cpp](../../GT5/src/upscale/upscale_xess.cpp), 299 lines

gt5\_upscale\_xess.dll: Intel XeSS Super Resolution behind gt5\_upscale.h: anti-aliasing at the picture's own size, or the picture drawn smaller and rebuilt. Direct3D 12, any graphics card with shader model 6.4 (Intel's own version on an Arc, the general one on every other card). No frame generation: Intel's wants the swap chain, which this renderer keeps to itself.

This file is the project's own; what it includes (xess\\xess.h, xess\\xess\_d3d12.h) and loads at run time (libxess.dll, signed by Intel) is Intel's XeSS SDK, which is NOT part of the project: scripts\\add\_xess.ps1 fetches it from Intel's repository on the player's PC, when the player picks XeSS, and builds this DLL there. libxess.dll sits next to it. The game loads gt5\_upscale\_xess.dll if it is there and never needs it. Nothing of Intel's is linked: the functions are taken from libxess.dll by name.

In the log: `[xess]`

- [`rc_name(xess_result_t r)`](../../GT5/src/upscale/upscale_xess.cpp#L58)
- [`set_error(const char* what, xess_result_t r)`](../../GT5/src/upscale/upscale_xess.cpp#L79)
- [`xess_message(const char* message, xess_logging_level_t level)`](../../GT5/src/upscale/upscale_xess.cpp#L81)
- [`signed_by_intel(const wchar_t* path)`](../../GT5/src/upscale/upscale_xess.cpp#L87): Intel's DLL must be Intel's: Authenticode valid and the signer's name Intel's.
- [`find_lib(wchar_t* out)`](../../GT5/src/upscale/upscale_xess.cpp#L111): libxess.dll: beside this DLL, or in GT5\_XESS\_DIR (tests).
- [`take(F& f, const char* name)`](../../GT5/src/upscale/upscale_xess.cpp#L129)
- [`new_context()`](../../GT5/src/upscale/upscale_xess.cpp#L131)
- [`xess_start(ID3D12Device* device)`](../../GT5/src/upscale/upscale_xess.cpp#L140)
- [`xe_init(ID3D12Device* device, const wchar_t* dir, gt5_upscale_caps* caps)`](../../GT5/src/upscale/upscale_xess.cpp#L171)
- [`quality_of(gt5_upscale_mode m)`](../../GT5/src/upscale/upscale_xess.cpp#L184)
- [`xe_optimal(unsigned out_w, unsigned out_h, gt5_upscale_mode mode, unsigned* render_w, ...)`](../../GT5/src/upscale/upscale_xess.cpp#L196): The render size, by Intel's own word (1.7, 2.0, 2.3 and 3.0 times smaller each way for the four modes now).
- [`xe_destroy()`](../../GT5/src/upscale/upscale_xess.cpp#L208)
- [`xe_create(ID3D12GraphicsCommandList* list, unsigned render_w, unsigned render_h, unsigned out_w, ...)`](../../GT5/src/upscale/upscale_xess.cpp#L216)
- [`half(float v)`](../../GT5/src/upscale/upscale_xess.cpp#L244): the range it takes
- [`xe_evaluate(const gt5_upscale_frame* fr)`](../../GT5/src/upscale/upscale_xess.cpp#L246)
- [`xe_shutdown(ID3D12Device* device)`](../../GT5/src/upscale/upscale_xess.cpp#L278)
- [`xe_last_error()`](../../GT5/src/upscale/upscale_xess.cpp#L287)
- [`gt5_upscale_get(void)`](../../GT5/src/upscale/upscale_xess.cpp#L296)
- [`gt5_upscale_in_use(void)`](../../GT5/src/upscale/upscale_xess.cpp#L298): The version in use, for the line under Upscaling (gt5\_upscale.h, GT5\_UPSCALE\_IN\_USE\_NAME); "" while none is made.
