# Which file reads which setting

Every setting by its name in `settings.bat`, and the source files that know it. What a setting does: [SETTINGS.md](../SETTINGS.md). [The handbook](README.md)

| Setting | Files |
|---|---|
| `GT5_ARRAY_GUARD` | [gt5\_arrayguard.cpp](engine.md#gt5_arrayguardcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp) |
| `GT5_AUTOPILOT` | [gt5\_autopilot.cpp](driving.md#gt5_autopilotcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp) |
| `GT5_AUTOPILOT_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs), [LiveDrive.cs](launcher.md#livedrivecs) |
| `GT5_AUTO_DETAIL` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [Settings.cs](launcher.md#settingscs) |
| `GT5_BACKGROUND` | [test\_idlerate.cpp](building.md#test_idleratecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_idlerate.cpp](engine.md#gt5_idleratecpp), [Settings.cs](launcher.md#settingscs) |
| `GT5_BSPEC_LIGHT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_bspeclight.cpp](picture.md#gt5_bspeclightcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [Care.cs](launcher.md#carecs), [Settings.cs](launcher.md#settingscs) |
| `GT5_BUMPS` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveDrive.cs](launcher.md#livedrivecs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_BUTTON_SYMBOLS` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_glyphs.cpp](menus.md#gt5_glyphscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_CAMERA_PATH` | [gt5\_camera\_path.cpp](menus.md#gt5_camera_pathcpp), [Settings.cs](launcher.md#settingscs) |
| `GT5_CAMERA_PATH_SECS` | [gt5\_camera\_path.cpp](menus.md#gt5_camera_pathcpp) |
| `GT5_CARS` | [Settings.cs](launcher.md#settingscs) |
| `GT5_CAR_AHEAD` | [test\_carahead.c](building.md#test_caraheadc), [gt5\_carahead.cpp](races.md#gt5_caraheadcpp) |
| `GT5_CAR_DIRT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_cardirt.cpp](picture.md#gt5_cardirtcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_CAR_LIST` | [save\_tracker.py](scripts.md#save_trackerpy), [gt5\_carstats.cpp](races.md#gt5_carstatscpp) |
| `GT5_CAR_MARKS` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_cardirt.cpp](picture.md#gt5_cardirtcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_CHAT` | [test\_chat\_link.cpp](building.md#test_chat_linkcpp), [gt5\_chat.cpp](online.md#gt5_chatcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_CHAT_CHANNEL` | [test\_chat\_link.cpp](building.md#test_chat_linkcpp), [gt5\_chat.cpp](online.md#gt5_chatcpp), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_CLASSES` | [test\_passcard.cpp](building.md#test_passcardcpp), [gt5\_classes.cpp](engine.md#gt5_classescpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_passcard.cpp](menus.md#gt5_passcardcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [ModRaces.cs](launcher.md#modracescs) |
| `GT5_COOL` | [gt5\_cpuline.cpp](engine.md#gt5_cpulinecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_idlerate.cpp](engine.md#gt5_idleratecpp), [Settings.cs](launcher.md#settingscs) |
| `GT5_CPU_LOG` | [gt5\_cpuline.cpp](engine.md#gt5_cpulinecpp) |
| `GT5_CURSOR_HIDE` | [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `GT5_DAMAGE` | [test\_damage.cpp](building.md#test_damagecpp), [gt5\_damage.cpp](engine.md#gt5_damagecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_DAMAGE_CAR` | [gt5\_damage.cpp](engine.md#gt5_damagecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_DASHBOARD` | [test\_dashboard.cpp](building.md#test_dashboardcpp), [save\_sync.py](scripts.md#save_syncpy), [gt5\_dashboard.cpp](menus.md#gt5_dashboardcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [PhoneDash.cs](launcher.md#phonedashcs) |
| `GT5_DASHBOARD_PORT` | [test\_dashboard.cpp](building.md#test_dashboardcpp), [save\_sync.py](scripts.md#save_syncpy), [gt5\_dashboard.cpp](menus.md#gt5_dashboardcpp), [PhoneDash.cs](launcher.md#phonedashcs) |
| `GT5_DETAIL` | [settings\_menu.py](scripts.md#settings_menupy), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_skincar.cpp](races.md#gt5_skincarcpp), [Care.cs](launcher.md#carecs), [FirstStart.cs](launcher.md#firststartcs) |
| `GT5_DIRECTOR` | [gt5\_director.cpp](engine.md#gt5_directorcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_DIRT_LIMIT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_cardirt.cpp](picture.md#gt5_cardirtcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_DISCORD_APP` | [gt5\_discord.cpp](online.md#gt5_discordcpp), [Settings.cs](launcher.md#settingscs) |
| `GT5_DISC_COPY` | [gt5\_disccopy.cpp](engine.md#gt5_disccopycpp), [DiscCopies.cs](launcher.md#disccopiescs) |
| `GT5_DRAWLESS` | [native\_w018CAD00.c](natives.md#native_w018cad00c) |
| `GT5_ENDURANCE` | [test\_endurance.cpp](building.md#test_endurancecpp), [gt5\_endurance.cpp](races.md#gt5_endurancecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_ENGINEER` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_ENGINEER_VOICE` | [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_ENGINE_SOUND` | [gt5\_enginesound.cpp](sound.md#gt5_enginesoundcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_EVENTS_LOG` | [gt5\_modevents.cpp](races.md#gt5_modeventscpp) |
| `GT5_FAST_LOAD` | [test\_loadwait.cpp](building.md#test_loadwaitcpp), [gt5\_loadwait.cpp](engine.md#gt5_loadwaitcpp) |
| `GT5_FINE_GLASS` | [gt5\_fineglass.cpp](cameras.md#gt5_fineglasscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_FREECAM` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [settings\_inventory.py](scripts.md#settings_inventorypy), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp) |
| `GT5_FREECAM_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_FSR_UP_VERSION` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [upscale\_fsr.cpp](picture.md#upscale_fsrcpp), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs) |
| `GT5_GAME_30FPS` | [gt5\_framerate.cpp](engine.md#gt5_frameratecpp) |
| `GT5_GHOST_RACE` | [test\_ghostrace.cpp](building.md#test_ghostracecpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_ghostrace.cpp](races.md#gt5_ghostracecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [GhostRace.cs](launcher.md#ghostracecs), [PageTimes.cs](launcher.md#pagetimescs) |
| `GT5_GRIP_COMFORT` | [gt5\_grip.cpp](driving.md#gt5_gripcpp), [SaveLaps.cs](launcher.md#savelapscs) |
| `GT5_GRIP_RACING` | [gt5\_grip.cpp](driving.md#gt5_gripcpp), [SaveLaps.cs](launcher.md#savelapscs) |
| `GT5_GRIP_SPORTS` | [test\_volread.cpp](building.md#test_volreadcpp), [gt5\_grip.cpp](driving.md#gt5_gripcpp), [SaveLaps.cs](launcher.md#savelapscs) |
| `GT5_HARDCORE` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_hardcore.cpp](driving.md#gt5_hardcorecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [CareerHome.cs](launcher.md#careerhomecs), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_HARD_MODE` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_hardmode.cpp](driving.md#gt5_hardmodecpp), [gt5\_modevents.cpp](races.md#gt5_modeventscpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [CareerHome.cs](launcher.md#careerhomecs), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_HEAVY_TRACKS` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_HEAVY_TRACK_LIST` | [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `GT5_HIGHLIGHTS` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_highlights.cpp](picture.md#gt5_highlightscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [Vertical.cs](launcher.md#verticalcs) |
| `GT5_HIGH_REFLECT` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `GT5_HUD_DELTA` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_DRIFT` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_drift\_ui.cpp](menus.md#gt5_drift_uicpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_HUD_FUEL` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_HIDDEN` | [settings\_inventory.py](scripts.md#settings_inventorypy), [vertical.py](scripts.md#verticalpy), [Vertical.cs](launcher.md#verticalcs) |
| `GT5_HUD_INPUTS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_HUD_LAYOUT` | [test\_hudlay.cpp](building.md#test_hudlaycpp), [vertical.py](scripts.md#verticalpy), [gt5\_hud\_layout.cpp](menus.md#gt5_hud_layoutcpp), [Clicks.cs](launcher.md#clickscs), [Vertical.cs](launcher.md#verticalcs) |
| `GT5_HUD_LAYOUT_WAS` | [test\_hudlay.cpp](building.md#test_hudlaycpp), [gt5\_hud\_layout.cpp](menus.md#gt5_hud_layoutcpp) |
| `GT5_HUD_METER` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_hud.cpp](menus.md#gt5_hudcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_NAMES` | [test\_passcard.cpp](building.md#test_passcardcpp), [gt5\_passcard.cpp](menus.md#gt5_passcardcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_OVERTAKE` | [test\_passcard.cpp](building.md#test_passcardcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_passcard.cpp](menus.md#gt5_passcardcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [renderer\_parity.py](scripts.md#renderer_paritypy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_KEEP` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_HUD_RADAR_POS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_RANGE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_SIZE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_STYLE` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_X` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_RADAR_Y` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu.cpp](menus.md#gt5_menucpp), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_SECTORS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_HUD_THEME` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [vertical.py](scripts.md#verticalpy), [gt5\_chat.cpp](online.md#gt5_chatcpp), [gt5\_hud\_layout.cpp](menus.md#gt5_hud_layoutcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [LiveMore.cs](launcher.md#livemorecs), [Vertical.cs](launcher.md#verticalcs) |
| `GT5_HUD_TYRES` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_HUD_WIDE` | [save\_sync.py](scripts.md#save_syncpy), [vertical.py](scripts.md#verticalpy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_hud.cpp](menus.md#gt5_hudcpp), [gt5\_hud\_edit\_ui.h](menus.md#gt5_hud_edit_uih), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp) |
| `GT5_JOB_WAIT` | [gt5\_jobwait.cpp](engine.md#gt5_jobwaitcpp) |
| `GT5_LAN` | [test\_league\_file.cpp](building.md#test_league_filecpp), [test\_party\_room.cpp](building.md#test_party_roomcpp), [test\_room.cpp](building.md#test_roomcpp), [test\_tyrehook.cpp](building.md#test_tyrehookcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_autopilot.cpp](driving.md#gt5_autopilotcpp), [gt5\_carstats.cpp](races.md#gt5_carstatscpp), [gt5\_chat.cpp](online.md#gt5_chatcpp), [gt5\_damage.cpp](engine.md#gt5_damagecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_grip.cpp](driving.md#gt5_gripcpp), [gt5\_league.cpp](engine.md#gt5_leaguecpp), [gt5\_lobbycar.cpp](races.md#gt5_lobbycarcpp), [gt5\_owncar.cpp](races.md#gt5_owncarcpp), [gt5\_party.cpp](online.md#gt5_partycpp), [gt5\_racecars.cpp](races.md#gt5_racecarscpp), [gt5\_rewind\_game.h](engine.md#gt5_rewind_gameh), [gt5\_rival.cpp](engine.md#gt5_rivalcpp), [gt5\_room.cpp](online.md#gt5_roomcpp), [gt5\_rules.cpp](engine.md#gt5_rulescpp), [gt5\_tyres.cpp](engine.md#gt5_tyrescpp), [Clicks.cs](launcher.md#clickscs), [Lan.cs](launcher.md#lancs), [PageOnline.cs](launcher.md#pageonlinecs), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs) |
| `GT5_LAN_ID` | [Lan.cs](launcher.md#lancs) |
| `GT5_LAN_IP` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [Lan.cs](launcher.md#lancs), [PageOnline.cs](launcher.md#pageonlinecs) |
| `GT5_LAN_PASSWORD` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [PageOnline.cs](launcher.md#pageonlinecs) |
| `GT5_LAN_PEERS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [PageOnline.cs](launcher.md#pageonlinecs) |
| `GT5_LAP_LINES` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_lapline.cpp](menus.md#gt5_laplinecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [LapCompare.cs](launcher.md#lapcomparecs) |
| `GT5_LAP_POST` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [SaveLaps.cs](launcher.md#savelapscs), [Settings.cs](launcher.md#settingscs) |
| `GT5_LAUNCHER_ART` | [RealArt.cs](launcher.md#realartcs) |
| `GT5_LAUNCHER_AUTOCHECK` | [Hub.cs](launcher.md#hubcs) |
| `GT5_LAUNCHER_HIDE` | [Game.cs](launcher.md#gamecs) |
| `GT5_LAUNCHER_LANG` | [settings\_menu.py](scripts.md#settings_menupy), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_cpuguard.c](engine.md#gt5_cpuguardc), [gt5\_onegame.c](engine.md#gt5_onegamec), [gt5\_rules.cpp](engine.md#gt5_rulescpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Strings.cs](coursemaker.md#stringscs), [Hub.cs](launcher.md#hubcs), [Rows.cs](launcher.md#rowscs), [Texts.cs](launcher.md#textscs) |
| `GT5_LAUNCHER_PICTURE` | [PagePlay.cs](launcher.md#pageplaycs), [Rows.cs](launcher.md#rowscs) |
| `GT5_LAUNCHER_REV` | [Care.cs](launcher.md#carecs), [Settings.cs](launcher.md#settingscs) |
| `GT5_LAUNCHER_TEST` | [Hub.cs](launcher.md#hubcs), [Settings.cs](launcher.md#settingscs) |
| `GT5_LAUNCH_WINDOW` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Game.cs](launcher.md#gamecs) |
| `GT5_LOBBY_CAR` | [gt5\_lobbycar.cpp](races.md#gt5_lobbycarcpp) |
| `GT5_LOGOS` | [test\_loadwait.cpp](building.md#test_loadwaitcpp), [gt5\_loadwait.cpp](engine.md#gt5_loadwaitcpp) |
| `GT5_LOOK` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_LOOK_BRIGHT` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs) |
| `GT5_LOOK_COLOUR` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs) |
| `GT5_LOOK_CONTRAST` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs) |
| `GT5_LOOK_FILE` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Rows.cs](launcher.md#rowscs) |
| `GT5_LOOK_GRAIN` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp) |
| `GT5_LOOK_LUT` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Rows.cs](launcher.md#rowscs) |
| `GT5_LOOK_LUT_MIX` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp) |
| `GT5_LOOK_PIXELS` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp) |
| `GT5_LOOK_SHARPEN` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_LOOK_VIGNETTE` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp) |
| `GT5_LOOK_WARM` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs) |
| `GT5_MENU_CLOCK` | [test\_menuclock.cpp](building.md#test_menuclockcpp), [gt5\_menuclock.cpp](menus.md#gt5_menuclockcpp) |
| `GT5_MENU_FILL` | [test\_menufill.cpp](building.md#test_menufillcpp), [save\_sync.py](scripts.md#save_syncpy), [gt5\_menufill.cpp](menus.md#gt5_menufillcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_MENU_FPS` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_idlerate.cpp](engine.md#gt5_idleratecpp), [Care.cs](launcher.md#carecs), [Settings.cs](launcher.md#settingscs) |
| `GT5_MENU_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [KeyBinds.cs](launcher.md#keybindscs), [PartKeys.cs](launcher.md#partkeyscs) |
| `GT5_MENU_LANG` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_cpuguard.c](engine.md#gt5_cpuguardc), [gt5\_onegame.c](engine.md#gt5_onegamec), [gt5\_rules.cpp](engine.md#gt5_rulescpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Rows.cs](launcher.md#rowscs), [Settings.cs](launcher.md#settingscs) |
| `GT5_MENU_PAD` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp) |
| `GT5_MENU_SCALE` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_MENU_STYLE` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_look\_files.cpp](menus.md#gt5_look_filescpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveLooks.cs](launcher.md#livelookscs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_MODEL_FIRST` | [gt5\_modelfirst.cpp](engine.md#gt5_modelfirstcpp) |
| `GT5_MODS_DUMP` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `GT5_MODS_FETCH` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `GT5_MODS_LOG` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `GT5_MODS_STREAM` | [seasonal\_page.py](scripts.md#seasonal_pagepy), [gt5\_modfiles.cpp](races.md#gt5_modfilescpp) |
| `GT5_MOD_` | [mod\_profile.py](scripts.md#mod_profilepy), [mod\_tool.py](scripts.md#mod_toolpy), [rpcs3\_mods.py](scripts.md#rpcs3_modspy), [gt5\_modjson.h](races.md#gt5_modjsonh), [ModFile.cs](launcher.md#modfilecs), [ModRaces.cs](launcher.md#modracescs), [Mods.cs](launcher.md#modscs), [Settings.cs](launcher.md#settingscs) |
| `GT5_MUSIC` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [save\_sync.py](scripts.md#save_syncpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_music.cpp](sound.md#gt5_musiccpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveMore.cs](launcher.md#livemorecs), [Mods.cs](launcher.md#modscs), [MusicLayout.cs](launcher.md#musiclayoutcs), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs) |
| `GT5_MUSIC_DEALER_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [Clicks.cs](launcher.md#clickscs), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_DEALER_KEEP` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [Clicks.cs](launcher.md#clickscs), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_DIR` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [save\_sync.py](scripts.md#save_syncpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [LiveMore.cs](launcher.md#livemorecs), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_FINISH_AT` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_FINISH_DIR` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs), [Shots.cs](launcher.md#shotscs) |
| `GT5_MUSIC_GTAUTO_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_GTAUTO_KEEP` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_MENU_DIR` | [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs), [Shots.cs](launcher.md#shotscs) |
| `GT5_MUSIC_NEXT_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_MUSIC_NONSTOP` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_MUSIC_NONSTOP_VOLUME` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp) |
| `GT5_MUSIC_POSTRACE_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_PRERACE_DIR` | [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_PREV_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_MUSIC_RACE_DIR` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_music.cpp](sound.md#gt5_musiccpp), [Clicks.cs](launcher.md#clickscs), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_REWARD_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_REWARD_KEEP` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_SHUFFLE` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [MusicLayout.cs](launcher.md#musiclayoutcs) |
| `GT5_MUSIC_SLIDESHOW_DIR` | [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_TUNING_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_TUNING_KEEP` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs), [Shots.cs](launcher.md#shotscs) |
| `GT5_MUSIC_USEDCAR_DIR` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUSIC_USEDCAR_KEEP` | [gt5\_music.cpp](sound.md#gt5_musiccpp), [MusicLayout.cs](launcher.md#musiclayoutcs), [PartMusic.cs](launcher.md#partmusiccs) |
| `GT5_MUTE_BACKGROUND` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_NATIVE_GEO` | [native\_geo\_switch.c](natives.md#native_geo_switchc) |
| `GT5_NATIVE_MIXER` | [native\_mixer.c](natives.md#native_mixerc) |
| `GT5_NATIVE_SND` | [native\_snd.c](natives.md#native_sndc) |
| `GT5_ONEMAKE_FIX` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_onemake.cpp](races.md#gt5_onemakecpp) |
| `GT5_OPEN_ROOFS` | [gt5\_openroof.cpp](engine.md#gt5_openroofcpp), [ModCars.cs](launcher.md#modcarscs) |
| `GT5_ORBIT_CAM` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_OSD` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_PAD_LATE` | [gt5\_padtime.cpp](driving.md#gt5_padtimecpp) |
| `GT5_PAD_SHORTCUTS` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_PAGE_SPEED` | [test\_loadwait.cpp](building.md#test_loadwaitcpp), [gt5\_loadwait.cpp](engine.md#gt5_loadwaitcpp) |
| `GT5_PARTIES` | [Settings.cs](launcher.md#settingscs) |
| `GT5_PARTY` | [test\_party\_room.cpp](building.md#test_party_roomcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_party.cpp](online.md#gt5_partycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [PageOnline.cs](launcher.md#pageonlinecs) |
| `GT5_PHOTO_APERTURE` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_BORDER` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_photo.cpp](menus.md#gt5_photocpp), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_PHOTO_CAPTION` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_CROP` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_photo.cpp](menus.md#gt5_photocpp), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_PHOTO_DIR` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [Settings.cs](launcher.md#settingscs) |
| `GT5_PHOTO_HOLD` | [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_PAN` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_SAMPLES` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_SHUTTER` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PHOTO_SIZE` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_photo.cpp](menus.md#gt5_photocpp) |
| `GT5_PICTURE_SHIFT` | [gt5\_stillpicture.cpp](engine.md#gt5_stillpicturecpp) |
| `GT5_PREPARE_SHADERS` | [Game.cs](launcher.md#gamecs), [Settings.cs](launcher.md#settingscs) |
| `GT5_PRESET` | [settings\_menu.py](scripts.md#settings_menupy), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy) |
| `GT5_PSP_CARS` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_pspcars.cpp](races.md#gt5_pspcarscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [PspCars.cs](launcher.md#pspcarscs) |
| `GT5_RACE_LAPS` | [test\_endurance.cpp](building.md#test_endurancecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_modevents.cpp](races.md#gt5_modeventscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [ModCars.cs](launcher.md#modcarscs) |
| `GT5_RACE_SAVE` | [test\_racesave.cpp](building.md#test_racesavecpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_racesave.cpp](races.md#gt5_racesavecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_RADAR_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_RADAR_WAS` | [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `GT5_RAIN` | [test\_rain.cpp](building.md#test_raincpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_rain.cpp](picture.md#gt5_raincpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveDrive.cs](launcher.md#livedrivecs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_REC_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_RENDERER` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Care.cs](launcher.md#carecs), [Game.cs](launcher.md#gamecs) |
| `GT5_REVS` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_showcar.cpp](building.md#test_showcarcpp), [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_hud.cpp](menus.md#gt5_hudcpp), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_REVS_LIGHTS` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_showcar.cpp](building.md#test_showcarcpp), [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_REVS_VOLUME` | [test\_showcar.cpp](building.md#test_showcarcpp), [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_REWIND` | [test\_rewind\_parts.cpp](building.md#test_rewind_partscpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_rewind.cpp](engine.md#gt5_rewindcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_REWIND_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_REWIND_PAD` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_RIVAL` | [test\_rewind\_parts.cpp](building.md#test_rewind_partscpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_rival.cpp](engine.md#gt5_rivalcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_ROOM_CARD` | [test\_room.cpp](building.md#test_roomcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_room.cpp](online.md#gt5_roomcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [PlayerCard.cs](launcher.md#playercardcs) |
| `GT5_ROUND_TREES` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_roundtrees.cpp](picture.md#gt5_roundtreescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_SHARP_CARS` | [gt5\_skincar.cpp](races.md#gt5_skincarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [ModPacks.cs](launcher.md#modpackscs) |
| `GT5_SHOT_DIR` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [CareerCard.cs](launcher.md#careercardcs), [Live.cs](launcher.md#livecs), [PaintPost.cs](launcher.md#paintpostcs), [Vertical.cs](launcher.md#verticalcs) |
| `GT5_SHOT_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_SMOKE_FULL` | [test\_auto.cpp](building.md#test_autocpp), [test\_extradetail.cpp](building.md#test_extradetailcpp), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_extradetail.cpp](picture.md#gt5_extradetailcpp), [gt5\_smoke.cpp](picture.md#gt5_smokecpp) |
| `GT5_SONG_CARD` | [gt5\_menufill.cpp](menus.md#gt5_menufillcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_SOUND_ORIGINAL` | [gt5\_modfiles.cpp](races.md#gt5_modfilescpp), [ModCars.cs](launcher.md#modcarscs), [Settings.cs](launcher.md#settingscs) |
| `GT5_SPEED` | [test\_highfps.cpp](building.md#test_highfpscpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_moves.cpp](building.md#test_movescpp), [test\_stepblend.cpp](building.md#test_stepblendcpp), [renderer\_parity.py](scripts.md#renderer_paritypy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_highfps.cpp](engine.md#gt5_highfpscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Care.cs](launcher.md#carecs) |
| `GT5_SPLIT_BOTS` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_splitbots.cpp](cameras.md#gt5_splitbotscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_SPOTTER` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_SPOTTER_KEY` | [gt5\_menu.cpp](menus.md#gt5_menucpp), [KeyBinds.cs](launcher.md#keybindscs) |
| `GT5_SPOTTER_VOLUME` | [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_SPOTTER_WAS` | [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `GT5_STD_COCKPIT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_stdcockpit.cpp](cameras.md#gt5_stdcockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_TELEMETRY` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveDrive.cs](launcher.md#livedrivecs), [LiveMore.cs](launcher.md#livemorecs) |
| `GT5_TELEMETRY_ADDR` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [LiveDrive.cs](launcher.md#livedrivecs), [Settings.cs](launcher.md#settingscs) |
| `GT5_TELEMETRY_ANY` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp) |
| `GT5_TEXPACK_ONLY` | [ModPacks.cs](launcher.md#modpackscs) |
| `GT5_TEXPACK_SCALE` | [ModPacks.cs](launcher.md#modpackscs) |
| `GT5_TEXPACK_UPSCALER` | [LiveHd.cs](launcher.md#livehdcs), [ModPacks.cs](launcher.md#modpackscs) |
| `GT5_TICK_PRIO` | [gt5\_ticks.cpp](engine.md#gt5_tickscpp) |
| `GT5_TYRES` | [test\_rewind\_parts.cpp](building.md#test_rewind_partscpp), [test\_tyrehook.cpp](building.md#test_tyrehookcpp), [gt5\_tyres.cpp](engine.md#gt5_tyrescpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_TYRE_WEAR` | [test\_rewind\_parts.cpp](building.md#test_rewind_partscpp), [test\_tyrehook.cpp](building.md#test_tyrehookcpp), [gt5\_tyres.cpp](engine.md#gt5_tyrescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `GT5_UNIT_POWER` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_units.cpp](menus.md#gt5_unitscpp) |
| `GT5_UNIT_SPEED` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_dashboard.cpp](menus.md#gt5_dashboardcpp), [gt5\_units.cpp](menus.md#gt5_unitscpp), [CareerCard.cs](launcher.md#careercardcs), [LapCompare.cs](launcher.md#lapcomparecs), [PhoneDash.cs](launcher.md#phonedashcs), [SaveCars.cs](launcher.md#savecarscs) |
| `GT5_UNIT_TORQUE` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_units.cpp](menus.md#gt5_unitscpp) |
| `GT5_UNPACK` | [gt5\_skincar.cpp](races.md#gt5_skincarcpp), [gt5\_unpack.cpp](engine.md#gt5_unpackcpp) |
| `GT5_UNPARK` | [gt5\_squeeze.cpp](engine.md#gt5_squeezecpp) |
| `GT5_VIBRATION_STEADY` | [gt5\_vibration.cpp](driving.md#gt5_vibrationcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_VOICE` | [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [LiveHud.cs](launcher.md#livehudcs) |
| `GT5_VOLUME` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [save\_sync.py](scripts.md#save_syncpy), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `GT5_WET` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_wet.cpp](engine.md#gt5_wetcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveDrive.cs](launcher.md#livedrivecs) |
| `LD_AA` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Care.cs](launcher.md#carecs), [FirstStart.cs](launcher.md#firststartcs), [Parts.cs](launcher.md#partscs), [Reports.cs](launcher.md#reportscs), [Rows.cs](launcher.md#rowscs) |
| `LD_AA_PLAIN` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Care.cs](launcher.md#carecs), [Rows.cs](launcher.md#rowscs) |
| `LD_ANISO` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [FirstStart.cs](launcher.md#firststartcs), [Rows.cs](launcher.md#rowscs) |
| `LD_CONV_FILTER` | [Settings.cs](launcher.md#settingscs) |
| `LD_DLSS_PRESET` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `LD_DLSS_SCALE` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [Settings.cs](launcher.md#settingscs) |
| `LD_FG_METHOD` | [Care.cs](launcher.md#carecs), [Parts.cs](launcher.md#partscs), [Rows.cs](launcher.md#rowscs) |
| `LD_FILL` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [Settings.cs](launcher.md#settingscs) |
| `LD_FINER` | [gt5\_auto.cpp](engine.md#gt5_autocpp) |
| `LD_FRAMEGEN` | [test\_chat\_link.cpp](building.md#test_chat_linkcpp), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_chat.cpp](online.md#gt5_chatcpp), [Care.cs](launcher.md#carecs), [Reports.cs](launcher.md#reportscs) |
| `LD_FRAMEGEN_FILL` | [Settings.cs](launcher.md#settingscs) |
| `LD_FRAMEGEN_MULT` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [settings\_inventory.py](scripts.md#settings_inventorypy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [Care.cs](launcher.md#carecs) |
| `LD_GRAIN` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `LD_HDR` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Reports.cs](launcher.md#reportscs) |
| `LD_HDR_PAPER` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `LD_HDR_PEAK` | [Settings.cs](launcher.md#settingscs) |
| `LD_PRESENT_SYNC` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `LD_REFLECTIONS` | [settings\_menu.py](scripts.md#settings_menupy), [test\_auto.cpp](building.md#test_autocpp), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Reports.cs](launcher.md#reportscs), [Rows.cs](launcher.md#rowscs) |
| `LD_RES_FILL` | [test\_auto.cpp](building.md#test_autocpp), [gt5\_auto.cpp](engine.md#gt5_autocpp), [Settings.cs](launcher.md#settingscs) |
| `LD_RES_FIRST` | [settings\_menu.py](scripts.md#settings_menupy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [Care.cs](launcher.md#carecs), [FirstStart.cs](launcher.md#firststartcs), [Rows.cs](launcher.md#rowscs) |
| `LD_RES_TARGET` | [settings\_menu.py](scripts.md#settings_menupy), [test\_auto.cpp](building.md#test_autocpp), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Care.cs](launcher.md#carecs), [FirstStart.cs](launcher.md#firststartcs), [Reports.cs](launcher.md#reportscs), [Rows.cs](launcher.md#rowscs) |
| `LD_SHADERS` | [Settings.cs](launcher.md#settingscs) |
| `LD_SHADOWS` | [settings\_menu.py](scripts.md#settings_menupy), [test\_auto.cpp](building.md#test_autocpp), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Care.cs](launcher.md#carecs), [Clicks.cs](launcher.md#clickscs), [PageSettings.cs](launcher.md#pagesettingscs), [Reports.cs](launcher.md#reportscs), [Rows.cs](launcher.md#rowscs) |
| `LD_TEX_DETAIL` | [gt5\_skincar.cpp](races.md#gt5_skincarcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `LD_TEX_FILTER` | [Settings.cs](launcher.md#settingscs) |
| `LD_WATCH` | [Care.cs](launcher.md#carecs), [Settings.cs](launcher.md#settingscs) |
| `LD_WATCH_DRAW` | [Settings.cs](launcher.md#settingscs) |
| `LD_WATCH_PRIORITY` | [Care.cs](launcher.md#carecs), [Settings.cs](launcher.md#settingscs) |
| `PAD_BACKGROUND` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_CURSOR_CLIP` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_DS_HAPTICS` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [Shots.cs](launcher.md#shotscs) |
| `PAD_DS_TRIGGERS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_ENGINE` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_GEARS` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_HITS` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_KERBS` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Shots.cs](launcher.md#shotscs) |
| `PAD_HAP_ROAD` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_SLIPSTREAM` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_HAP_TYRES` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_RUMBLE_BOTH` | [Settings.cs](launcher.md#settingscs) |
| `PAD_RUMBLE_STRENGTH` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [ControlFiles.cs](launcher.md#controlfilescs) |
| `PAD_STICK_DEADZONE` | [ControlFiles.cs](launcher.md#controlfilescs) |
| `PAD_STICK_RANGE` | [ControlFiles.cs](launcher.md#controlfilescs) |
| `PAD_TRIGGERS` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PAD_XB_TRIGGERS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_ASPECT` | [racerun.ps1](scripts.md#racerunps1), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_features.cpp](engine.md#gt5_featurescpp) |
| `PS3_AUDIO_CHANNELS` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_CAR_DETAIL` | [test\_extradetail.cpp](building.md#test_extradetailcpp), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_extradetail.cpp](picture.md#gt5_extradetailcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_CAR_NO_REFLECT` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp) |
| `PS3_CAR_NO_SHADOW` | [settings\_menu.py](scripts.md#settings_menupy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_deck\_shadows.h](picture.md#gt5_deck_shadowsh), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_CAR_SHADOW_DIST` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp) |
| `PS3_CAR_SHADOW_FADE` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp) |
| `PS3_CAR_SHADOW_NEAR` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_carshadow.cpp](picture.md#gt5_carshadowcpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_CAR_SHADOW_ROUGH` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_CHASE_DIST` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_CHASE_HEIGHT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_CHASE_MOVE` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_chaseswing.cpp](cameras.md#gt5_chaseswingcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_FOV` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_HEAD` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_HEIGHT` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_LEVEL` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_LOOK` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_SEAT` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_COCKPIT_STEADY` | [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_DAYLIGHT` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_daylight.cpp](picture.md#gt5_daylightcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_DETAIL_DIST` | [settings\_menu.py](scripts.md#settings_menupy), [test\_auto.cpp](building.md#test_autocpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Clicks.cs](launcher.md#clickscs), [Rows.cs](launcher.md#rowscs) |
| `PS3_DRAW_DIST` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_ENVMAP_RATE` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [Settings.cs](launcher.md#settingscs) |
| `PS3_HEADLIGHTS` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_headlamps.cpp](picture.md#gt5_headlampscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_HEADLIGHT_POWER` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_headlamps.cpp](picture.md#gt5_headlampscpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_HEADTRACK` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_headtrack.cpp](cameras.md#gt5_headtrackcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs), [LiveDrive.cs](launcher.md#livedrivecs) |
| `PS3_HEADTRACK_PORT` | [gt5\_headtrack.cpp](cameras.md#gt5_headtrackcpp), [LiveDrive.cs](launcher.md#livedrivecs) |
| `PS3_KEYS` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Clicks.cs](launcher.md#clickscs), [KeyBinds.cs](launcher.md#keybindscs), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs) |
| `PS3_KEYS_STEER` | [gt5\_telemetry.cpp](driving.md#gt5_telemetrycpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_KEYS_STEER_SENS` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_LANG` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_rules.cpp](building.md#test_rulescpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_onegame.c](engine.md#gt5_onegamec), [gt5\_rules.cpp](engine.md#gt5_rulescpp), [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Strings.cs](coursemaker.md#stringscs), [Hub.cs](launcher.md#hubcs), [LapCompare.cs](launcher.md#lapcomparecs), [Rows.cs](launcher.md#rowscs), [Settings.cs](launcher.md#settingscs), [Texts.cs](launcher.md#textscs) |
| `PS3_LIGHT_SHADOWS` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_MIRROR_TREES` | [gt5\_trees.cpp](picture.md#gt5_treescpp) |
| `PS3_MONITOR` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu.cpp](menus.md#gt5_menucpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Care.cs](launcher.md#carecs), [Rows.cs](launcher.md#rowscs), [Settings.cs](launcher.md#settingscs) |
| `PS3_MOUSE_STEER` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_MOUSE_STEER_CENTER` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_MOUSE_STEER_SENS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_MUTE` | [test\_showcar.cpp](building.md#test_showcarcpp), [gt5\_showcar.cpp](races.md#gt5_showcarcpp), [gt5\_spotter.cpp](sound.md#gt5_spottercpp), [LiveMore.cs](launcher.md#livemorecs) |
| `PS3_NO_CROWD` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_NO_INTERIOR` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_racecars.cpp](races.md#gt5_racecarscpp) |
| `PS3_NO_MIRROR` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_mirror.cpp](cameras.md#gt5_mirrorcpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_NO_WINDOW_FX` | [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_NP_COUNTRY` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Rows.cs](launcher.md#rowscs) |
| `PS3_OUTSIDE_FOV` | [save\_sync.py](scripts.md#save_syncpy), [gt5\_cockpit.cpp](cameras.md#gt5_cockpitcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_PAD_STEER` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_PAD_STEER_LOCK` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_RACE_CARS` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_racecars.cpp](races.md#gt5_racecarscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_SHADOW_CASCADES` | [settings\_menu.py](scripts.md#settings_menupy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_SHADOW_DIST` | [settings\_menu.py](scripts.md#settings_menupy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_SHADOW_FAR_RATE` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_SHADOW_RATE` | [renderer\_parity.py](scripts.md#renderer_paritypy), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp) |
| `PS3_SHADOW_REACH` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_shadowreach.cpp](picture.md#gt5_shadowreachcpp) |
| `PS3_SHADOW_STEADY` | [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp) |
| `PS3_SKIP_INTRO` | [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_SPIN_SLEEP` | [Settings.cs](launcher.md#settingscs) |
| `PS3_SUN_GLARE` | [gt5\_sunglare.cpp](picture.md#gt5_sunglarecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_TEX_DUMP` | [gt5\_texcars.cpp](picture.md#gt5_texcarscpp), [LiveHd.cs](launcher.md#livehdcs), [LiveryHome.cs](launcher.md#liveryhomecs), [ModPacks.cs](launcher.md#modpackscs), [OwnPictures.cs](launcher.md#ownpicturescs) |
| `PS3_THREAD_STATS` | [test\_threadstats.cpp](building.md#test_threadstatscpp), [gt5\_threadstats.cpp](engine.md#gt5_threadstatscpp) |
| `PS3_TILT_STEER` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_TILT_STEER_ANGLE` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_TRACK_SHADOWS` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_envshadow.cpp](picture.md#gt5_envshadowcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Rows.cs](launcher.md#rowscs) |
| `PS3_TRIPLE` | [settings\_menu.py](scripts.md#settings_menupy), [test\_menu\_pages.cpp](building.md#test_menu_pagescpp), [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [Gallery.cs](launcher.md#gallerycs), [Rows.cs](launcher.md#rowscs) |
| `PS3_TRIPLE_ANGLE` | [test\_triple.cpp](building.md#test_triplecpp), [gt5\_triple.cpp](engine.md#gt5_triplecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_TRIPLE_BEZEL` | [test\_triple.cpp](building.md#test_triplecpp), [gt5\_triple.cpp](engine.md#gt5_triplecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_TRIPLE_DISTANCE` | [test\_triple.cpp](building.md#test_triplecpp), [gt5\_triple.cpp](engine.md#gt5_triplecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_TRIPLE_WIDTH` | [test\_triple.cpp](building.md#test_triplecpp), [gt5\_triple.cpp](engine.md#gt5_triplecpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_USER_NAME` | [save\_sync.py](scripts.md#save_syncpy), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_carstats.cpp](races.md#gt5_carstatscpp), [CareerCard.cs](launcher.md#careercardcs), [Clicks.cs](launcher.md#clickscs), [CupMaker.cs](launcher.md#cupmakercs), [Hub.cs](launcher.md#hubcs), [Lan.cs](launcher.md#lancs), [League.cs](launcher.md#leaguecs), [PageClubs.cs](launcher.md#pageclubscs), [PageOnline.cs](launcher.md#pageonlinecs), [PageSave.cs](launcher.md#pagesavecs), [PageTimes.cs](launcher.md#pagetimescs), [PaintPost.cs](launcher.md#paintpostcs), [Party.cs](launcher.md#partycs), [PlayerCard.cs](launcher.md#playercardcs), [Poster.cs](launcher.md#postercs), [Season.cs](launcher.md#seasoncs), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs) |
| `PS3_VIDEO_MODE` | [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_auto.cpp](engine.md#gt5_autocpp), [Care.cs](launcher.md#carecs), [Clicks.cs](launcher.md#clickscs) |
| `PS3_WHEEL` | [test\_menu\_rows.cpp](building.md#test_menu_rowscpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Rows.cs](launcher.md#rowscs), [Settings.cs](launcher.md#settingscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_BRAKE_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_BUTTONS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Clicks.cs](launcher.md#clickscs), [Settings.cs](launcher.md#settingscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_BUTTON_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_CLUTCH_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_FEEL` | [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [Gallery.cs](launcher.md#gallerycs) |
| `PS3_WHEEL_FFB` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [ControlFiles.cs](launcher.md#controlfilescs), [Gallery.cs](launcher.md#gallerycs), [PartWheel.cs](launcher.md#partwheelcs), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_WHEEL_FFB_INVERT` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [ControlFiles.cs](launcher.md#controlfilescs), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_WHEEL_MODEL` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [PartKeys.cs](launcher.md#partkeyscs), [PartWheel.cs](launcher.md#partwheelcs), [Shots.cs](launcher.md#shotscs) |
| `PS3_WHEEL_PEDALS` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Clicks.cs](launcher.md#clickscs), [Settings.cs](launcher.md#settingscs), [Shots.cs](launcher.md#shotscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_PEDAL_DEADZONE` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [ControlFiles.cs](launcher.md#controlfilescs), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_WHEEL_PEDAL_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Shots.cs](launcher.md#shotscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_RANGE` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh), [ControlFiles.cs](launcher.md#controlfilescs), [WheelMath.cs](launcher.md#wheelmathcs) |
| `PS3_WHEEL_SHIFTER_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Shots.cs](launcher.md#shotscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WHEEL_THROTTLE_DEVICE` | [linux\_settings\_gen.py](scripts.md#linux_settings_genpy), [gt5\_menu\_rows.cpp](menus.md#gt5_menu_rowscpp), [gt5\_menu\_ui.cpp](menus.md#gt5_menu_uicpp), [Clicks.cs](launcher.md#clickscs), [WheelMath.cs](launcher.md#wheelmathcs), [WheelWork.cs](launcher.md#wheelworkcs) |
| `PS3_WINDOW_SIZE` | [test\_menu\_sdl.cpp](building.md#test_menu_sdlcpp), [racerun.ps1](scripts.md#racerunps1), [test\_linux\_settings.py](scripts.md#test_linux_settingspy), [gt5\_menu.cpp](menus.md#gt5_menucpp) |
| `PS3_WORLD_DETAIL` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_extradetail.cpp](picture.md#gt5_extradetailcpp), [gt5\_features.cpp](engine.md#gt5_featurescpp), [gt5\_roundtrees.cpp](picture.md#gt5_roundtreescpp), [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
| `PS3_WORLD_ROUGHEST` | [gt5\_auto.cpp](engine.md#gt5_autocpp), [gt5\_carlod.cpp](picture.md#gt5_carlodcpp), [gt5\_extradetail.cpp](picture.md#gt5_extradetailcpp), [gt5\_governor.cpp](engine.md#gt5_governorcpp), [Settings.cs](launcher.md#settingscs) |
| `PS3_YIELD_NAP` | [Settings.cs](launcher.md#settingscs) |
| `RSX_SCENE` | [gt5\_menu\_list.h](menus.md#gt5_menu_listh) |
