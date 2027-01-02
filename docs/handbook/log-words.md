# Which file writes which line of the log

Lines in `logs/play.err` begin with a word in square brackets. [The handbook](README.md)

| Word | Files |
|---|---|
| `[ab]` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `[ahead]` | [gt5\_shaderahead.cpp](picture.md#gt5_shaderaheadcpp) |
| `[array-guard]` | [gt5\_arrayguard.cpp](engine.md#gt5_arrayguardcpp) |
| `[aud]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[audio]` | [audiolevel.py](scripts.md#audiolevelpy) |
| `[auto]` | [gt5\_auto.cpp](engine.md#gt5_autocpp) |
| `[autopilot]` | [gt5\_autopilot.cpp](driving.md#gt5_autopilotcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `[background]` | [gt5\_idlerate.cpp](engine.md#gt5_idleratecpp) |
| `[benchmark]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[bspec-light]` | [gt5\_bspeclight.cpp](picture.md#gt5_bspeclightcpp) |
| `[bumps]` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `[busy]` | [test\_busy.cpp](building.md#test_busycpp), [gt5\_busy.cpp](engine.md#gt5_busycpp) |
| `[cad00]` | [native\_cad00.c](natives.md#native_cad00c) |
| `[campath]` | [gt5\_camera\_path.cpp](menus.md#gt5_camera_pathcpp) |
| `[car-ahead]` | [gt5\_carahead.cpp](races.md#gt5_caraheadcpp) |
| `[car-dirt]` | [gt5\_cardirt.cpp](picture.md#gt5_cardirtcpp) |
| `[car-keep]` | [native\_carkeep.h](natives.md#native_carkeeph) |
| `[car-rec]` | [native\_carrec.h](natives.md#native_carrech) |
| `[car-store]` | [native\_carkeep.h](natives.md#native_carkeeph), [native\_carstore.h](natives.md#native_carstoreh) |
| `[car-workers]` | [gt5\_carworkers.cpp](engine.md#gt5_carworkerscpp) |
| `[carcolours]` | [gt5\_carstats.cpp](races.md#gt5_carstatscpp) |
| `[career]` | [gt5\_career.cpp](races.md#gt5_careercpp) |
| `[carlist]` | [gt5\_carstats.cpp](races.md#gt5_carstatscpp) |
| `[carlod]` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp) |
| `[carlod-probe]` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp) |
| `[carshadow]` | [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp) |
| `[carshadow-probe]` | [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp) |
| `[carstats]` | [gt5\_carstats.cpp](races.md#gt5_carstatscpp), [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[chasecam]` | [gt5\_chaseswing.cpp](cameras.md#gt5_chaseswingcpp), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp) |
| `[chat]` | [gt5\_chat.cpp](online.md#gt5_chatcpp) |
| `[chip]` | [gt5\_threadstats.cpp](engine.md#gt5_threadstatscpp) |
| `[classes]` | [gt5\_classes.cpp](engine.md#gt5_classescpp) |
| `[cmd-pool]` | [gt5\_cmdpool.cpp](engine.md#gt5_cmdpoolcpp) |
| `[cockpit]` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp) |
| `[cockpit-probe]` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp) |
| `[collect]` | [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[course]` | [gt5\_courseroom.cpp](races.md#gt5_courseroomcpp) |
| `[cover]` | [gt5\_cover.cpp](menus.md#gt5_covercpp) |
| `[cpu]` | [gt5\_cpuguard.c](engine.md#gt5_cpuguardc), [gt5\_cpuline.cpp](engine.md#gt5_cpulinecpp), [gt5\_cpuline.h](engine.md#gt5_cpulineh), [gt5\_cpus.cpp](engine.md#gt5_cpuscpp), [Reports.cs](launcher.md#reportscs) |
| `[crowd-sheet]` | [gt5\_crowdsheet.cpp](picture.md#gt5_crowdsheetcpp) |
| `[cull]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-alloc]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-cmds]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-code]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-copy]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-index]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-prof]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-skin]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-small]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-vtx]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-x]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[cull-xf]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[damage]` | [gt5\_damage.cpp](engine.md#gt5_damagecpp) |
| `[dashboard]` | [gt5\_dashboard.cpp](menus.md#gt5_dashboardcpp) |
| `[daylight]` | [gt5\_daylight.cpp](picture.md#gt5_daylightcpp) |
| `[deck-gpu]` | [deck\_gpu.sh](building.md#deck_gpush) |
| `[direct-bi]` | [gt5\_direct\_bi.c](natives.md#gt5_direct_bic), [gt5\_direct\_bi.h](natives.md#gt5_direct_bih) |
| `[director]` | [gt5\_director.cpp](engine.md#gt5_directorcpp) |
| `[disc-copy]` | [gt5\_disccopy.cpp](engine.md#gt5_disccopycpp) |
| `[discord]` | [gt5\_discord.cpp](online.md#gt5_discordcpp) |
| `[drawless]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[drift]` | [gt5\_drift\_ui.cpp](menus.md#gt5_drift_uicpp) |
| `[drivers]` | [gt5\_drivers.cpp](engine.md#gt5_driverscpp) |
| `[dry-glass]` | [gt5\_dryglass.cpp](cameras.md#gt5_dryglasscpp) |
| `[ehcatch]` | [gt5\_ehcatch.cpp](engine.md#gt5_ehcatchcpp) |
| `[end]` | [look\_spirv.py](scripts.md#look_spirvpy) |
| `[endurance]` | [gt5\_endurance.cpp](races.md#gt5_endurancecpp) |
| `[engine]` | [gt5\_enginesound.cpp](sound.md#gt5_enginesoundcpp) |
| `[engineer]` | [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `[envshadow]` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `[envshadow-probe]` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `[events]` | [gt5\_modevents.cpp](races.md#gt5_modeventscpp) |
| `[exit-chain]` | [gt5\_ehcatch.cpp](engine.md#gt5_ehcatchcpp) |
| `[extra-detail]` | [gt5\_extradetail.cpp](picture.md#gt5_extradetailcpp) |
| `[features]` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_features.h](engine.md#gt5_featuresh) |
| `[find]` | [gt5\_find.cpp](engine.md#gt5_findcpp), [gt5\_find.h](engine.md#gt5_findh) |
| `[fine-glass]` | [gt5\_fineglass.cpp](cameras.md#gt5_fineglasscpp) |
| `[frame-rate]` | [gt5\_autorate.cpp](engine.md#gt5_autoratecpp), [gt5\_framerate.cpp](engine.md#gt5_frameratecpp), [gt5\_highfps.cpp](engine.md#gt5_highfpscpp), [gt5\_stepblend.cpp](driving.md#gt5_stepblendcpp) |
| `[freecam]` | [gt5\_freecam.cpp](cameras.md#gt5_freecamcpp) |
| `[freecam-probe]` | [gt5\_freecam.cpp](cameras.md#gt5_freecamcpp) |
| `[freeze]` | [Reports.cs](launcher.md#reportscs) |
| `[fsr]` | [upscale\_fsr.cpp](picture.md#upscale_fsrcpp) |
| `[ghosts]` | [gt5\_ghostrace.cpp](races.md#gt5_ghostracecpp), [gt5\_ghostrace\_ui.cpp](menus.md#gt5_ghostrace_uicpp) |
| `[glyphs]` | [gt5\_glyphs.cpp](menus.md#gt5_glyphscpp) |
| `[gov]` | [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `[gov-log]` | [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `[gpu]` | [Reports.cs](launcher.md#reportscs) |
| `[grass]` | [native\_grass.c](natives.md#native_grassc) |
| `[grid]` | [native\_w01603480.c](natives.md#native_w01603480c) |
| `[grip]` | [gt5\_grip.cpp](driving.md#gt5_gripcpp) |
| `[hard]` | [gt5\_hardmode.cpp](driving.md#gt5_hardmodecpp) |
| `[hardcore]` | [gt5\_hardcore.cpp](driving.md#gt5_hardcorecpp) |
| `[headlights]` | [gt5\_headlamps.cpp](picture.md#gt5_headlampscpp) |
| `[headtrack]` | [gt5\_headtrack.cpp](cameras.md#gt5_headtrackcpp) |
| `[heap-hist]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[heap-oom]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[heap-top]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[heavy]` | [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `[high-rate]` | [gt5\_highfps.cpp](engine.md#gt5_highfpscpp) |
| `[highlights]` | [gt5\_highlights.cpp](picture.md#gt5_highlightscpp) |
| `[horn]` | [save\_edit.py](scripts.md#save_editpy), [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[hud]` | [gt5\_hud.cpp](menus.md#gt5_hudcpp) |
| `[hudlay]` | [gt5\_hud.cpp](menus.md#gt5_hudcpp), [gt5\_hud\_layout.cpp](menus.md#gt5_hud_layoutcpp) |
| `[huge-code]` | [huge\_code.c](building.md#huge_codec) |
| `[huge-mem]` | [gt5\_threadstats.cpp](engine.md#gt5_threadstatscpp) |
| `[hunt]` | [GT5TexPack.cs](launcher.md#gt5texpackcs) |
| `[idle]` | [gt5\_idlerate.cpp](engine.md#gt5_idleratecpp) |
| `[job-dump]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[job-stop]` | [gt5\_cmdpool.cpp](engine.md#gt5_cmdpoolcpp) |
| `[job-wait]` | [gt5\_jobwait.cpp](engine.md#gt5_jobwaitcpp) |
| `[keep-paint]` | [save\_edit.py](scripts.md#save_editpy) |
| `[land]` | [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[laps]` | [gt5\_lapline.cpp](menus.md#gt5_laplinecpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `[launcher]` | [Work.cs](launcher.md#workcs) |
| `[league]` | [gt5\_league.cpp](engine.md#gt5_leaguecpp) |
| `[list-wait]` | [gt5\_listwait.cpp](engine.md#gt5_listwaitcpp) |
| `[lists]` | [gt5\_carstats.cpp](races.md#gt5_carstatscpp), [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[live]` | [gt5\_courselive.cpp](races.md#gt5_courselivecpp) |
| `[livery]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp), [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[load]` | [test\_loadwait.cpp](building.md#test_loadwaitcpp), [gt5\_loadwait.cpp](engine.md#gt5_loadwaitcpp) |
| `[lobby-car]` | [gt5\_lobbycar.cpp](races.md#gt5_lobbycarcpp) |
| `[look]` | [gt5\_look\_dx12.cpp](menus.md#gt5_look_dx12cpp), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_look\_vk.cpp](menus.md#gt5_look_vkcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `[memory]` | [gt5\_memroom.cpp](online.md#gt5_memroomcpp), [gt5\_memwatch.cpp](engine.md#gt5_memwatchcpp), [gt5\_raceroom.cpp](races.md#gt5_raceroomcpp) |
| `[menu]` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_dx12.cpp](menus.md#gt5_menu_dx12cpp), [gt5\_menu\_sdl.cpp](menus.md#gt5_menu_sdlcpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [gt5\_menu\_vk.cpp](menus.md#gt5_menu_vkcpp) |
| `[menu-clock]` | [gt5\_menuclock.cpp](menus.md#gt5_menuclockcpp) |
| `[menufill]` | [gt5\_menufill.cpp](menus.md#gt5_menufillcpp) |
| `[mirror]` | [gt5\_mirror.cpp](cameras.md#gt5_mirrorcpp) |
| `[model-first]` | [gt5\_modelfirst.cpp](engine.md#gt5_modelfirstcpp) |
| `[modfiles]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `[mods]` | [mods.py](scripts.md#modspy), [gt5\_carstats.cpp](races.md#gt5_carstatscpp), [gt5\_moddata.cpp](races.md#gt5_moddatacpp) |
| `[moves]` | [gt5\_moves.cpp](driving.md#gt5_movescpp) |
| `[music]` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `[nat]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[native-geo]` | [native\_common.h](natives.md#native_commonh), [native\_geo.h](natives.md#native_geoh), [native\_geo\_switch.c](natives.md#native_geo_switchc) |
| `[native-geo-stat]` | [native\_geo\_switch.c](natives.md#native_geo_switchc) |
| `[native-mixer]` | [native\_mixer.c](natives.md#native_mixerc) |
| `[native-snd]` | [native\_j5DA19516.c](natives.md#native_j5da19516c), [native\_snd.c](natives.md#native_sndc) |
| `[near-parts]` | [gt5\_nearparts.cpp](engine.md#gt5_nearpartscpp) |
| `[null-call]` | [gt5\_savever.cpp](races.md#gt5_savevercpp) |
| `[nx]` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `[old-shadows]` | [gt5\_nearparts.cpp](engine.md#gt5_nearpartscpp) |
| `[one]` | [gt5\_onegame.c](engine.md#gt5_onegamec) |
| `[one-make]` | [gt5\_onemake.cpp](races.md#gt5_onemakecpp) |
| `[openroof]` | [gt5\_openroof.cpp](engine.md#gt5_openroofcpp), [gt5\_openroof.h](engine.md#gt5_openroofh) |
| `[orbit]` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp) |
| `[outfov-probe]` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp) |
| `[own-core]` | [gt5\_owncore.cpp](engine.md#gt5_owncorecpp) |
| `[owncar]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp), [gt5\_owncar.cpp](races.md#gt5_owncarcpp), [gt5\_owncar.h](races.md#gt5_owncarh) |
| `[pad]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[pad-dump]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[pad-out]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[pad-time]` | [gt5\_padtime.cpp](driving.md#gt5_padtimecpp) |
| `[padsteer]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[parked]` | [gt5\_squeeze.cpp](engine.md#gt5_squeezecpp) |
| `[party]` | [gt5\_party.cpp](online.md#gt5_partycpp) |
| `[passcard]` | [gt5\_passcard.cpp](menus.md#gt5_passcardcpp) |
| `[photo]` | [gt5\_photo.cpp](menus.md#gt5_photocpp), [gt5\_photo\_dx12.cpp](menus.md#gt5_photo_dx12cpp), [gt5\_photo\_vk.cpp](menus.md#gt5_photo_vkcpp) |
| `[pool-marks]` | [gt5\_poolmarks.cpp](engine.md#gt5_poolmarkscpp) |
| `[ppu]` | [gt5\_longjmp.cpp](engine.md#gt5_longjmpcpp) |
| `[ppu-native]` | [ppu\_native\_patch.py](scripts.md#ppu_native_patchpy), [ppu\_native.cpp](natives.md#ppu_nativecpp), [ppu\_native.h](natives.md#ppu_nativeh) |
| `[ppu-opt]` | [ppu\_opt.cpp](scripts.md#ppu_optcpp), [ppu\_opt.py](scripts.md#ppu_optpy) |
| `[pspcars]` | [gt5\_pspcars.cpp](races.md#gt5_pspcarscpp) |
| `[pure-call]` | [gt5\_purecall.cpp](engine.md#gt5_purecallcpp) |
| `[quit]` | [gt5\_menu\_sdl.cpp](menus.md#gt5_menu_sdlcpp) |
| `[race-cars]` | [gt5\_racecars.cpp](races.md#gt5_racecarscpp) |
| `[race-clock]` | [gt5\_ticks.cpp](engine.md#gt5_tickscpp) |
| `[race-probe]` | [gt5\_racecars.cpp](races.md#gt5_racecarscpp) |
| `[racesave]` | [gt5\_racesave.cpp](races.md#gt5_racesavecpp) |
| `[racesave-test]` | [gt5\_racesave.cpp](races.md#gt5_racesavecpp) |
| `[radar]` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `[rain]` | [gt5\_rain.cpp](picture.md#gt5_raincpp) |
| `[reach]` | [gt5\_shadowreach.cpp](picture.md#gt5_shadowreachcpp) |
| `[rec]` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_rec\_dx12.cpp](films.md#gt5_rec_dx12cpp), [gt5\_rec\_small.h](films.md#gt5_rec_smallh), [gt5\_rec\_vk.cpp](films.md#gt5_rec_vkcpp) |
| `[replay]` | [test\_replayend.cpp](building.md#test_replayendcpp), [gt5\_replayend.cpp](races.md#gt5_replayendcpp) |
| `[replay-log]` | [gt5\_padmap.cpp](driving.md#gt5_padmapcpp) |
| `[revs]` | [gt5\_showcar.cpp](races.md#gt5_showcarcpp) |
| `[rewind]` | [gt5\_rewind.cpp](engine.md#gt5_rewindcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `[rewind-test]` | [gt5\_rewind.cpp](engine.md#gt5_rewindcpp) |
| `[rig]` | [gt5\_rigstate.cpp](engine.md#gt5_rigstatecpp) |
| `[rig-probe]` | [gt5\_rigstate.cpp](engine.md#gt5_rigstatecpp) |
| `[ring-wait]` | [gt5\_ringwait.cpp](engine.md#gt5_ringwaitcpp) |
| `[rival]` | [gt5\_rival.cpp](engine.md#gt5_rivalcpp) |
| `[room]` | [gt5\_room.cpp](online.md#gt5_roomcpp) |
| `[round-trees]` | [gt5\_roundtrees.cpp](picture.md#gt5_roundtreescpp) |
| `[rsx]` | [Reports.cs](launcher.md#reportscs) |
| `[rules]` | [gt5\_rules.cpp](engine.md#gt5_rulescpp) |
| `[save]` | [gt5\_savever.cpp](races.md#gt5_savevercpp) |
| `[scene-job]` | [native\_skept.h](natives.md#native_skepth) |
| `[scenery]` | [gt5\_scenery.cpp](picture.md#gt5_scenerycpp) |
| `[script-error]` | [gt5\_ehcatch.cpp](engine.md#gt5_ehcatchcpp) |
| `[session]` | [gt5\_sessionwait.cpp](engine.md#gt5_sessionwaitcpp) |
| `[setjmp]` | [gt5\_longjmp.cpp](engine.md#gt5_longjmpcpp) |
| `[sgen]` | [native\_sgen.h](natives.md#native_sgenh), [sgen\_gen.py](natives.md#sgen_genpy) |
| `[shader-prep]` | [gt5\_volread.cpp](engine.md#gt5_volreadcpp) |
| `[shadow-probe]` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `[shortcuts]` | [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `[shot]` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_shot\_dx12.cpp](menus.md#gt5_shot_dx12cpp), [gt5\_shot\_file.cpp](menus.md#gt5_shot_filecpp), [gt5\_shot\_vk.cpp](menus.md#gt5_shot_vkcpp) |
| `[shutter]` | [gt5\_shutter.cpp](engine.md#gt5_shuttercpp) |
| `[skincar]` | [gt5\_skincar.cpp](races.md#gt5_skincarcpp) |
| `[smaa]` | [play.sh](building.md#playsh), [gt5\_smaa.cpp](picture.md#gt5_smaacpp), [gt5\_smaa\_vk.cpp](picture.md#gt5_smaa_vkcpp) |
| `[smoke]` | [gt5\_smoke.cpp](picture.md#gt5_smokecpp) |
| `[song]` | [gt5\_menufill.cpp](menus.md#gt5_menufillcpp) |
| `[sound-original]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `[split-bots]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp), [gt5\_splitbots.cpp](cameras.md#gt5_splitbotscpp) |
| `[spotter]` | [gt5\_spotter.cpp](sound.md#gt5_spottercpp) |
| `[spu-native]` | [spu\_native\_patch.py](scripts.md#spu_native_patchpy), [spu\_native.c](natives.md#spu_nativec), [spu\_native.h](natives.md#spu_nativeh) |
| `[spu-static]` | [test\_spu\_job\_pointers.py](scripts.md#test_spu_job_pointerspy) |
| `[std-cockpit]` | [gt5\_stdcockpit.cpp](cameras.md#gt5_stdcockpitcpp) |
| `[still-picture]` | [gt5\_stillpicture.cpp](engine.md#gt5_stillpicturecpp) |
| `[sunglare]` | [gt5\_sunglare.cpp](picture.md#gt5_sunglarecpp) |
| `[sunglare-probe]` | [gt5\_sunglare.cpp](picture.md#gt5_sunglarecpp) |
| `[swapsound]` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `[telemetry]` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `[texcars]` | [gt5\_texcars.cpp](picture.md#gt5_texcarscpp) |
| `[threads]` | [thread\_stack.c](building.md#thread_stackc), [gt5\_threadstats.cpp](engine.md#gt5_threadstatscpp) |
| `[throw]` | [gt5\_debug.cpp](engine.md#gt5_debugcpp) |
| `[ticks]` | [gt5\_ticks.cpp](engine.md#gt5_tickscpp) |
| `[ticks-ab]` | [gt5\_ticks.cpp](engine.md#gt5_tickscpp) |
| `[tl]` | [test\_timeline.cpp](building.md#test_timelinecpp), [timeline\_report.py](scripts.md#timeline_reportpy), [gt5\_timeline.cpp](races.md#gt5_timelinecpp) |
| `[tree-job]` | [native\_trees.c](natives.md#native_treesc) |
| `[trees]` | [gt5\_trees.cpp](picture.md#gt5_treescpp) |
| `[triple]` | [gt5\_triple.cpp](engine.md#gt5_triplecpp) |
| `[tyres]` | [gt5\_tyres.cpp](engine.md#gt5_tyrescpp) |
| `[units]` | [gt5\_units.cpp](menus.md#gt5_unitscpp) |
| `[unpack]` | [gt5\_unpack.cpp](engine.md#gt5_unpackcpp) |
| `[vibration]` | [gt5\_vibration.cpp](driving.md#gt5_vibrationcpp) |
| `[wet]` | [gt5\_wet.cpp](engine.md#gt5_wetcpp) |
| `[wgen]` | [native\_wgen.h](natives.md#native_wgenh), [wgen\_gen.py](natives.md#wgen_genpy), [wgen\_j75BFE68A.c](natives.md#wgen_j75bfe68ac), [wgen\_jD58063CD.c](natives.md#wgen_jd58063cdc), [wgen\_jEB79FDFC.c](natives.md#wgen_jeb79fdfcc), [wgen\_jFE031AF6.c](natives.md#wgen_jfe031af6c), [wgen\_w01606C00.c](natives.md#wgen_w01606c00c), [wgen\_w0163C080.c](natives.md#wgen_w0163c080c), [wgen\_w01695680.c](natives.md#wgen_w01695680c), [wgen\_w018CAD00.c](natives.md#wgen_w018cad00c) |
| `[wgen-hb]` | [native\_wgen.h](natives.md#native_wgenh) |
| `[wgen-rt]` | [native\_wgen.h](natives.md#native_wgenh) |
| `[widescreen]` | [gt5\_widescreen.cpp](cameras.md#gt5_widescreencpp) |
| `[win]` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_sdl.cpp](menus.md#gt5_menu_sdlcpp), [Reports.cs](launcher.md#reportscs) |
| `[world-probe]` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp) |
| `[xess]` | [upscale\_xess.cpp](picture.md#upscale_xesscpp) |
