# The launcher

The Windows program that sets everything up. 135 files, 3253 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [GT5Link.cs](#gt5linkcs) | GT5Link.exe: GT5 Recomp online parties. It carries the game's LAN play between the PCs of one party of the lobby (https://gt5-lobby.lack-age-im.workers.dev) ... |
| [GT5TexPack.cs](#gt5texpackcs) | GT5 Recomp's texture tool. A console program the launcher's Mods page runs through GT5\\scripts\\texpack.ps1 (which builds it beside GT5Launcher.exe with the C\# ... |
| [Art.cs](#artcs) | The pictures on the mods' cards: launcher\\art\\\<id\>.jpg, built into the exe by build-launcher.ps1. |
| [CarParts.cs](#carpartscs) | What the windows about cars are made of: a car's photo on its card, the book of all cars (photos, makers at the left, a search, an order), an engine's curves ... |
| [Care.cs](#carecs) | What the launcher puts right in settings.bat by itself: the first start on this PC, choices of older launchers, and values this PC can't use. |
| [CareerCard.cs](#careercardcs) | Mods \> Career card: a picture of the player's career out of the save (career\_card.py reads it, nothing is changed), to copy or to keep |
| [CareerHome.cs](#careerhomecs) | The career once more: Shuffled career (the A-Spec and B-Spec events in other places, from a number) and New Game+ (the events start over, the garage stays ... |
| [Cars.cs](#carscs) | The cars of the game by name, with all that is known of them, for every window that picks one. |
| [Clicks.cs](#clickscs) | --screenshot \<folder\> click: the whole launcher used by itself, without a window anybody could see. |
| [Collections.cs](#collectionscs) | Collections: goals for the garage ("5 x Mini", "Every RX-7"), each with a prize. |
| [ControlFiles.cs](#controlfilescs) | GT5\\controls: one wheel's or one controller's own buttons, axes and curves, as small text files the game's input layer reads when it starts (runtime ... |
| [CupMaker.cs](#cupmakercs) | The championship maker: a name, a car, the rivals' cars, up to twelve races and what a place gives; to drive, to keep and to share. |
| [Devices.cs](#devicescs) | What is plugged in to play with (Windows' list of game controllers and Raw Input), and the pad that steers the launcher itself. |
| [DiscCopies.cs](#disccopiescs) | What older versions copied from the disc's data while you played (scripts/disc\_copies.py): offered once at a start when it is much, and under ? |
| [EventHome.cs](#eventhomecs) | The event editor: what the races of the career pay and how they are driven, for all of them or for one A-Spec event. |
| [FirstStart.cs](#firststartcs) | What suits this PC at the first start. |
| [Gallery.cs](#gallerycs) | Every mod and extra as a card: a drawn picture (Art.cs), a name, one line, and its switch where one is enough. A press opens it |
| [Game.cs](#gamecs) | Starting the game: everything that has to be right before it, put right without a word where that is possible; the game itself, watched while it runs |
| [GamePics.cs](#gamepicscs) | The game's own small pictures: a photo of each car, a map and a photo of each track. |
| [GhostRace.cs](#ghostracecs) | Race the ghosts (GT5\_GHOST\_RACE): the laps that drive along with the player, and where new ones come from: the save, a code, a file. |
| [HelpMenu.cs](#helpmenucs) | The small menu behind "?". |
| [Hub.cs](#hubcs) | Everything the launcher knows and can do, in one place, without a window: the pages (Page\*.cs) and the tests use the same. |
| [Install.cs](#installcs) | Where things are in an install folder, what this PC has, and what an update or a version change left behind. |
| [Jobs.cs](#jobscs) | Helper scripts, run with no window. |
| [KeyBinds.cs](#keybindscs) | PS3\_KEYS: which key does what. |
| [Lan.cs](#lancs) | LAN play: this PC races others on one network, in the Master Mod's LAN Battle. |
| [LapCompare.cs](#lapcomparecs) | Lap comparison: two laps of a track over each other. The game keeps them (GT5\_LAP\_LINES, GT5\\src\\gt5\_lapline.cpp), GT5\\scripts\\lap\_lines.py says which there ... |
| [League.cs](#leaguecs) | Ranked races (league\\src\\worker.js is the service): who this player is, what is on today, the way into the room of a race, and the result. Who |
| [LeagueLook.cs](#leaguelookcs) | What the pages of the races are made of: a line of a table with its columns, the letters for rating and safety, and how times are said. |
| [LeagueSheets.cs](#leaguesheetscs) | The windows of the races: a result, the drivers in the order of their rating or of the season's points, and what the stewards look at. |
| [LicenceMaker.cs](#licencemakercs) | The licence maker: up to eight tests of one's own, each with a car, a track and a time or a place for gold, silver and bronze; to drive, to keep and to share. |
| [Live.cs](#livecs) | What a mod does, shown on its card: a picture of a race at the left with the mod in it as it is set now, and what can be picked at the right. |
| [LiveDrive.cs](#livedrivecs) | The cards of head tracking, telemetry, rain, bumps and the autopilot (Live.cs). Two of them try things out without the game |
| [LiveHd.cs](#livehdcs) | The card of the HD textures (Live.cs): the player's own textures before and after, and the three steps to them - collect while driving, make, use. |
| [LiveHud.cs](#livehudcs) | The race display's own parts on a race that goes on: the radar, the spotter's lights, the engineer's card, the extra boxes, the drift score. |
| [LiveLooks.cs](#livelookscs) | The colour looks and the menus' styles on a picture: the player's newest one of the game, or the drawn race. |
| [LiveMore.cs](#livemorecs) | More of what stands on a mod's card (Live.cs): the player's songs, the free camera and its keys, the photo's shape and border, whole layouts of the race ... |
| [LiveryDesigns.cs](#liverydesignscs) | The livery editor's ready designs: two shapes in two colours that lie over each other, drawn into a box of 100 x 100 and stretched over the sheet. |
| [LiveryEditor.cs](#liveryeditorcs) | Mods: the livery editor. The car's own texture lies below; shapes, stripes, numbers, words and the player's pictures go on top of it. |
| [LiveryHome.cs](#liveryhomecs) | The liveries' own page: each one on its car, and a new one for any car there is. A livery is a folder in GT5\\liveries |
| [LiverySheet.cs](#liverysheetcs) | What the livery editor (LiveryEditor.cs) works with: the car's own textures as the game saved them (GT5\\textures\\dump), the pieces that lie on one, how each is ... |
| [ModCars.cs](#modcarscs) | The mods about cars: a car's figures, another car's engine, cars that keep the game's own engine sound; and changes to the events. |
| [ModFile.cs](#modfilecs) | A mod.json the launcher's own windows write (car stats, engine swaps, event changes). Whatever else is in the file, written by hand, stays. |
| [ModPacks.cs](#modpackscs) | Mods \> Create: sharper textures made from the game's own, liveries, and sets of mods. |
| [ModRaces.cs](#modracescs) | Mods \> Create: a race of one's own, the old Seasonal Events, and the Course Maker's tracks. |
| [ModRows.cs](#modrowscs) | The rows of the pages Downloads and Installed: each with its picture (a card's own, the preview that came with a mod, or its first letter), and the two big ... |
| [ModTools.cs](#modtoolscs) | Mods as GT5\\scripts\\mods.py and rpcs3\_mods.py know them. |
| [Mods.cs](#modscs) | The mods, without a window: what is installed (mods in GT5\\mods, the GT5 Master Mod and what goes over it, texture packs, themes), on and off, the order ... |
| [Moved.cs](#movedcs) | An install that was moved to another drive or folder. |
| [MusicLayout.cs](#musiclayoutcs) | A folder of music in the layout people share. |
| [Net.cs](#netcs) | Small questions to a service on the net (the time trial's board, the parties): a line of JSON there and one back. |
| [OldGame.cs](#oldgamecs) | The game that has this install's files, as it says itself in GT5\\hdd1\\gt5.lock (src/gt5\_onegame.c) |
| [OldWindows.cs](#oldwindowscs) | Windows' own folder window, which is a Windows Forms one: laid out for 100 % and drawn by Windows at the screen's scale. |
| [OneCarRun.cs](#onecarruncs) | One-car run: ten races, each against a stronger field, with one car of the garage; the first race not won ends it, all ten won bring a stronger car. |
| [OpenParts.cs](#openpartscs) | The rows that open something of their own. |
| [Outside.cs](#outsidecs) | What goes out of the program: Windows' own file windows, the clipboard, Explorer and the browser. |
| [OwnCars.cs](#owncarscs) | A car of the player's own: a folder in GT5\\mods with a car.txt (gt5\_owncar.h reads it), a mod.json for its switch, and what the player adds |
| [OwnPictures.cs](#ownpicturescs) | The player's own pictures in place of the game's: what the game saved of itself while it ran (textures\\\\dump) as small pictures, the last seen first |
| [PageClubs.cs](#pageclubscs) | Online \> Clubs: a small group with races of its own: when they are, the points, who is in it. Joined by a code that a member passes on. |
| [PageMods.cs](#pagemodscs) | Mods: every one of the port's own as a card (Gallery.cs), what others made to download, and what is installed, with switches. |
| [PageOnline.cs](#pageonlinecs) | Online: the ranked races with their times and clubs (PageRaces.cs, PageTimes.cs, PageClubs.cs), the open parties or the one this PC is in, LAN play, and the ... |
| [PagePlay.cs](#pageplaycs) | Play: the game's own picture of the last race, PLAY, the version, and an update when there is one. |
| [PageRaces.cs](#pageracescs) | Online \> Races: what is driven next and how many are in, with one button to be in it; from ten minutes before the start the way into the room, step by step |
| [PageSave.cs](#pagesavecs) | Save: the profiles (one of them is in the game), their backups, and saves of RPCS3 or out of a zip. |
| [PageSettings.cs](#pagesettingscs) | Settings: Graphics, Controls and Game with at most nine rows each, and the long list of everything with a search line. |
| [PageTimes.cs](#pagetimescs) | Online \> Times: the week's event (one track, one car) and the best laps of every track, each with its ghost to race against |
| [PaintArt.cs](#paintartcs) | What a layer of a livery looks like: shapes, stripes, patterns, stickers, numbers, words, pictures. |
| [PaintBake.cs](#paintbakecs) | A livery made ready for the game: the car's skin laid flat (the places of its dirt picture), every point of it asked the same question as a point of the screen ... |
| [PaintBody.cs](#paintbodycs) | The livery editor's car: its outside as triangles. A body file has places, normals, the places of the dirt picture (a livery lies there in the game, too) and ... |
| [PaintCars.cs](#paintcarscs) | The cars the livery editor paints: the body of the car the player picked, out of the player's own disc. |
| [PaintDds.cs](#paintddscs) | Packed pictures: the car's own ones are opened (as the game stores them), the livery's is made for the game (a .dds of 4 x 4 blocks with all its smaller sizes ... |
| [PaintDesigns.cs](#paintdesignscs) | Whole designs for a car, to begin with: each is a handful of layers fitted to the body at hand, in four colours that go together. |
| [PaintEditor.cs](#painteditorcs) | The livery editor's window: the car all over it, and over the car the layers at the left, what can be added at the foot (each opens a drawer of drawings), and ... |
| [PaintLayer.cs](#paintlayercs) | A livery of layers. A layer is a slide projector: it shines from one side of the car (left, right, top, front, back) or from both through everything (around) ... |
| [PaintLook.cs](#paintlookcs) | The livery editor's car as a picture, drawn by the processor. |
| [PaintParts.cs](#paintpartscs) | The small controls of the livery editor: a bar that is a slider, swatches with a palette and a field of all colours, a number that is dragged or typed, the ... |
| [PaintPost.cs](#paintpostcs) | Liveries given away and taken in (what travels: PaintShare.cs). The card: photographs of the car on cream paper, its name and its paints below |
| [PaintShare.cs](#paintsharecs) | A livery to give away and to take in: as a picture that carries it, as one small file, or as a line of text. All three hold the same pack: |
| [PaintStage.cs](#paintstagecs) | The livery editor's stage: the car, turned and painted with the mouse. What is picked has a frame that lies on the body |
| [PaintStickers.cs](#paintstickerscs) | The stickers of the livery editor: our own small drawings. Each is a list of pieces, the lowest first: colour what colour: A, B the layer's own two |
| [PaintWorn.cs](#paintworncs) | What the game sees of the liveries that are worn: a picture for each car (textures\\replace\\(Liveries on cars)) and the list of these cars ... |
| [PartCurves.cs](#partcurvescs) | The curve of a wheel's or a controller's axis: four or five numbers of its file in GT5\\controls and the line they make. |
| [PartKeys.cs](#partkeyscs) | The keyboard: which key does what (KeySet has the rules), and the port's own keys. |
| [PartMusic.cs](#partmusiccs) | The player's own music: which folder plays where (GT5\_MUSIC\_\*\_DIR), and all of it as a small file for others (MusicLayout, without a song in it). |
| [PartPad.cs](#partpadcs) | The controller: which of its buttons is which of the PlayStation's, and the curves of its sticks and triggers. In a file of GT5\\controls |
| [PartVersion.cs](#partversioncs) | "?" \> Game version: which of Sony's versions of the game is here, another one, and packages of the player's own. |
| [PartWheel.cs](#partwheelcs) | The wheel: which part of which controller steers, brakes and shifts, its buttons and its curves. |
| [Parts.cs](#partscs) | NVIDIA DLSS, AMD FSR and Intel XeSS: files the port doesn't carry. |
| [Party.cs](#partycs) | Online parties from the lobby (a small service on the net): GT5Link.exe joins one and carries the game's LAN play between the members' PCs. |
| [People.cs](#peoplecs) | The people of the page Online: a round letter for each, the seats of a party, and the row of someone in it. |
| [PhoneDash.cs](#phonedashcs) | Phone dashboard: the page the game hands out in the home network (GT5\\src\\gt5\_dashboard.cpp). |
| [PinkSlip.cs](#pinkslipcs) | Pink slips: two of a party race for each other's car. The lobby keeps where the two are (/api/slip) |
| [PlayerCard.cs](#playercardcs) | Mods \> Player card: what the others in a LAN room or an online party see of this player on "Basic Info" |
| [Poster.cs](#postercs) | The launcher's printed side: coloured paper, framed prints of the drawn pictures (Art.cs), the band at the top of a page, the large poster on the Mods page ... |
| [Program.cs](#programcs) | The start: which of its jobs this program was started for. |
| [PspCars.cs](#pspcarscs) | The PSP's cars (the game keeps them for Arcade Mode): into GT Mode as Special Car Coupons, once each, and which of them Arcade Mode has. |
| [PspDriver.cs](#pspdrivercs) | A PSP on the USB cable for the game's Portable Garage: gives it Windows' own WinUSB driver (--psp-driver), with no window. |
| [RaceHome.cs](#racehomecs) | The race maker's first page: the races one has made, and ready ones to begin with: fields that make a close race, on a track they suit. |
| [RaceRules.cs](#racerulescs) | Race rules: what happens in a race and when. Each set is a mod with a rules.txt (docs/RACE-RULES.md, src/gt5\_rules.h reads it) and is switched like every mod. |
| [RealArt.cs](#realartcs) | "Pictures: From my game" (GT5\_LAUNCHER\_ART=game): the cards show a track and a car of the player's own disc in the place of the drawings, put together here ... |
| [Reporter.cs](#reportercs) | The report a player can save (Reports.cs makes it) and the page it is sent in on. Nothing is ever sent by the launcher. |
| [Reports.cs](#reportscs) | How a run ended, and the report about it. |
| [Rivals.cs](#rivalscs) | Rivals: twelve drivers to beat one after the other, each car for the taking once its driver is beaten. |
| [Rows.cs](#rowscs) | What the rows of the settings pages do. Which rows there are, their names and values are written in one place for this launcher and the game's own menu ... |
| [SaveCard.cs](#savecardcs) | Save: a save at a glance. The one in the game is a card (who drives, levels, credits, cars, when it was played last, with the pictures the game drew of the ... |
| [SaveCars.cs](#savecarscs) | Edit save \> Cars: the garage, the gifts, every car of the game with where it is had, and the used car dealer's next days. |
| [SaveEdit.cs](#saveeditcs) | The window "Edit save": its parts at the left, each read from the save when it opens. |
| [SaveLaps.cs](#savelapscs) | Edit save \> Laps (one of them to the time trial on Discord), Ghosts (as a code or a file) and Pictures (the game's profile pictures). |
| [SaveSync.cs](#savesynccs) | Save sync: the same save on several PCs, through a folder they share. GT5\\scripts\\save\_sync.py does all the work and keeps the backups |
| [SaveWork.cs](#saveworkcs) | The saves. GT5\\scripts does all of the work on them (save\_profiles, save\_backup, save\_import, save\_edit, car\_share, career\_tool, ghosts) and keeps a backup of ... |
| [Saves.cs](#savescs) | Save profiles and trophies. |
| [Season.cs](#seasoncs) | The racing career: seasons of race weekends against the same rivals, with an own car or in a team's. |
| [SeasonalHome.cs](#seasonalhomecs) | Seasonal Events: this week's on top, the others under it, each with its first track and its prize car; a click opens one |
| [Settings.cs](#settingscs) | GT5\\settings.bat: read, changed by hand meanwhile, written whole. |
| [Shell.cs](#shellcs) | The inside of the launcher's window: title line with the tabs, the page, its foot with PLAY (Strip.cs), and what opens over a page (lists, questions, small ... |
| [Shots.cs](#shotscs) | --screenshot \<folder\>: every page and state as a picture, without a window: the same Shell, laid out and drawn in memory. more words |
| [Side.cs](#sidecs) | What the longer pages are made of: the parts at the left with their rows at the right (Side), a long table (BigList), and the small things that stand at the ... |
| [SteamAdd.cs](#steamaddcs) | Add to Steam: this launcher in Steam's list, with pictures of its own, and out of it again. GT5\\scripts\\steam\_add.py does it. |
| [Strip.cs](#stripcs) | The bottom of every page: PLAY, always at the same place at the right, and beside it what is going on. |
| [Texts.cs](#textscs) | Every text of the launcher, each language beside the other: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian. |
| [TextsLeague.cs](#textsleaguecs) | The words of the ranked races (League.cs and its pages). Languages in the order of Texts.cs |
| [TextsMods.cs](#textsmodscs) | The words on the mods' cards (Gallery.cs): "g.\<card\>" its name, "g.\<card\>.l" its one line, at most seven words in English. |
| [TextsSeason.cs](#textsseasoncs) | The words of the racing career's window (Season.cs), of the championship maker's (CupMaker.cs) and of the licence maker's (LicenceMaker.cs). |
| [Traffic.cs](#trafficcs) | Traffic: one lap of the Nürburgring in the player's own car, through slow cars spread over the first kilometres. |
| [Ui.cs](#uics) | The launcher's look: colours, letters and the few controls every page is made of. WPF from code, no XAML. |
| [Updates.cs](#updatescs) | Updates of the port: what GitHub has, whether it is newer than what is installed, and installing it while the launcher goes on (Updating.cs reads how far it ... |
| [Updating.cs](#updatingcs) | What the long scripts say while they work, as one figure from 0 to 1 that goes by time |
| [Version.cs](#versioncs) | The game's own version (1.00 on the disc, 2.xx with Sony's updates) and its packages |
| [Vertical.cs](#verticalcs) | Mods \> Highlights and Vertical video: the clips of the last races and the videos the player recorded, as pictures. A press plays one in the PC's own player |
| [WheelMath.cs](#wheelmathcs) | How the game reads a wheel, its pedals and its shifter: the switches of settings.bat with the lines of a file in GT5\\controls (WheelSetup), and what ... |
| [WheelRead.cs](#wheelreadcs) | Reading the game controllers: DirectInput 8, in a process of its own that the launcher starts (--wheel-reader). |
| [WheelWork.cs](#wheelworkcs) | Setting up a wheel, its pedals and its shifter: which part of which controller is what, found by moving it. Written at once |
| [Window.cs](#windowcs) | The window around the Shell: no frame of Windows' own, but moved, sized, snapped and maximised as any other; the keys and the controller. |
| [Work.cs](#workcs) | One helper script at a time, run with no window (Jobs.cs): what it is doing, how far it is, and how it ended. |
| [build-launcher.ps1](#build-launcherps1) | Builds GT5Launcher.exe (the settings / play / update window) in the install folder, with the C\# compiler that comes with Windows (.NET Framework 4) |

## GT5Link.cs

[launcher/GT5Link.cs](../../launcher/GT5Link.cs), 2978 lines

GT5Link.exe: GT5 Recomp online parties. It carries the game's LAN play between the PCs of one party of the lobby (https://gt5-lobby.lack-age-im.workers.dev), peer to peer, without a VPN. Design: lobby\\PLAN.md.

Slot N of a party plays as 127.77.0.N: the launcher starts the game with PS3\_NET\_BIND\_IP=127.77.0.N and PS3\_NET\_PEERS=127.77.0.1..16. On each PC this program stands in for the other members: it binds their addresses at the ports their games listen on (each link announces its own game's ports to the others) and carries what the game sends them through one UDP socket to their link, which hands it to their game from this player's address. TCP connections travel as reliable streams over the same socket. Frames are signed and encrypted with the party's key, which the lobby gives to members only.

## GT5TexPack.cs

[launcher/GT5TexPack.cs](../../launcher/GT5TexPack.cs), 3559 lines

GT5 Recomp's texture tool. A console program the launcher's Mods page runs through GT5\\scripts\\texpack.ps1 (which builds it beside GT5Launcher.exe with the C\# compiler that comes with Windows; nothing is downloaded). It only ever reads the textures THIS PC's game saved (GT5\\textures\\dump, PS3\_TEX\_DUMP=1) and the player's own pictures, and writes into GT5\\textures\\replace, GT5\\liveries and GT5\\themes. Nothing of the game is in it or in what it shares.

In the log: `[hunt]`

- [`GT5Tex.Program.Main(string[] args)`](../../launcher/GT5TexPack.cs#L54)
- [`GT5Tex.Say.Add(string phase, double pct, string words)`](../../launcher/GT5TexPack.cs#L72)
- [`GT5Tex.Say.Short(string s)`](../../launcher/GT5TexPack.cs#L77)
- [`GT5Tex.Say.MB(double bytes)`](../../launcher/GT5TexPack.cs#L78)
- [`GT5Tex.Dirs.From(Args a)`](../../launcher/GT5TexPack.cs#L89)
- [`GT5Tex.Args.Args(string[] a, int from)`](../../launcher/GT5TexPack.cs#L115)
- [`GT5Tex.Args.Get(string k, string def)`](../../launcher/GT5TexPack.cs#L128)
- [`GT5Tex.Args.Int(string k, int def)`](../../launcher/GT5TexPack.cs#L129)
- [`GT5Tex.Args.Has(string k)`](../../launcher/GT5TexPack.cs#L130)
- [`GT5Tex.Cli.Run(string[] args)`](../../launcher/GT5TexPack.cs#L135)
- [`GT5Tex.Src.Parse(FileInfo f)`](../../launcher/GT5TexPack.cs#L215)
- [`GT5Tex.Src.All(string dump)`](../../launcher/GT5TexPack.cs#L228)
- [`GT5Tex.Pic.Rd32(byte[] b, int o)`](../../launcher/GT5TexPack.cs#L249)
- [`GT5Tex.Pic.Four(char a, char b, char c, char d)`](../../launcher/GT5TexPack.cs#L250)
- [`GT5Tex.Pic.Load(string path, out int w, out int h, out int fmt)`](../../launcher/GT5TexPack.cs#L253): The top level of a DDS (DXT1/3/5 or 32-bit) or a PNG, as RGBA8. fmt: what the file holds (RGBA, BC1, BC2, BC3).
- [`GT5Tex.Pic.LoadDds(byte[] b, out int w, out int h, out int fmt)`](../../launcher/GT5TexPack.cs#L260)
- [`GT5Tex.Pic.LoadPng(string path, out int w, out int h, int maxSide = MaxSide)`](../../launcher/GT5TexPack.cs#L318): maxSide: a picture with a longer side is refused from its header, before anything is decoded (a livery picture from someone else of 30000 x 30000 was decoded whole: out of memory).
- [`GT5Tex.Pic.Draw(Image img, out int w, out int h)`](../../launcher/GT5TexPack.cs#L334)
- [`GT5Tex.Pic.FromBitmap(Bitmap bmp)`](../../launcher/GT5TexPack.cs#L349)
- [`GT5Tex.Pic.SavePng(string path, byte[] rgba, int w, int h)`](../../launcher/GT5TexPack.cs#L368)
- [`GT5Tex.Pic.SaveDds(string path, List<byte[]> levels, int w, int h, int fmt)`](../../launcher/GT5TexPack.cs#L391): A DDS of BC1 or BC3 levels (each level's blocks, top first), as the port's loader reads it (rsx\_texpack.c).
- [`GT5Tex.Files.Replace(string tmp, string path)`](../../launcher/GT5TexPack.cs#L412)
- [`GT5Tex.Files.DeleteTmp(string dir)`](../../launcher/GT5TexPack.cs#L417)
- [`GT5Tex.Files.Clean(string s)`](../../launcher/GT5TexPack.cs#L423): A name for a folder: letters, digits, space, - \_ . ( ) only.
- [`GT5Tex.Files.Concat(Enumerable.Range(1, 9).SelectMany(i => new[)`](../../launcher/GT5TexPack.cs#L437)
- [`GT5Tex.Files.Concat(new[)`](../../launcher/GT5TexPack.cs#L437)
- [`GT5Tex.Files.Device(string name)`](../../launcher/GT5TexPack.cs#L439)
- [`GT5Tex.Files.SharedLines(string path)`](../../launcher/GT5TexPack.cs#L447): \[hunt\] The lines of a text file the game may have open for writing: it keeps owners.txt open while it saves textures, and File.ReadAllLines (which lets no one else write) then failed with "being used by another ...
- [`GT5Tex.Files.FreeBytes(string path)`](../../launcher/GT5TexPack.cs#L460)
- [`GT5Tex.Files.DirBytes(string dir)`](../../launcher/GT5TexPack.cs#L471)
- [`GT5Tex.Bc.Colours(byte[] b, int o, byte[,] col, bool bc1)`](../../launcher/GT5TexPack.cs#L483)
- [`GT5Tex.Bc.Decode(byte[] src, int off, int w, int h, int fmt)`](../../launcher/GT5TexPack.cs#L511)
- [`GT5Tex.Bc.Encode(byte[] rgba, int w, int h, int fmt)`](../../launcher/GT5TexPack.cs#L557)
- [`GT5Tex.Bc.To565(float r, float g, float b)`](../../launcher/GT5TexPack.cs#L585)
- [`GT5Tex.Bc.From565(int c, float[] o, int at)`](../../launcher/GT5TexPack.cs#L590)
- [`GT5Tex.Bc.Clamp(float v, float lo, float hi)`](../../launcher/GT5TexPack.cs#L594)
- [`GT5Tex.Bc.ColourBlock(float[] px, bool punch, byte[] o, int at)`](../../launcher/GT5TexPack.cs#L596)
- [`GT5Tex.Bc.One(int top)`](../../launcher/GT5TexPack.cs#L685)
- [`GT5Tex.Bc.Plain(float[] px, float r, float g, float b, float[] ends, int[] idx, bool one, ref int c0, ...)`](../../launcher/GT5TexPack.cs#L700)
- [`GT5Tex.Bc.Weight0(int i, int steps)`](../../launcher/GT5TexPack.cs#L722): Palette index -\> share of end 0 (4-colour: 0 1 2/3 1/3; 3-colour: 0 1 1/2).
- [`GT5Tex.Bc.Palette(float[] e, int steps, float[] pal)`](../../launcher/GT5TexPack.cs#L727)
- [`GT5Tex.Bc.Pick(float[] px, float[] pal, int steps, bool punch, int[] idx)`](../../launcher/GT5TexPack.cs#L735)
- [`GT5Tex.Bc.AlphaBlock(byte[] a, byte[] o, int at)`](../../launcher/GT5TexPack.cs#L751)
- [`GT5Tex.Bc.Fit(byte[] a, int[] pal, int[] idx)`](../../launcher/GT5TexPack.cs#L781)
- [`GT5Tex.Kind.Tiles(byte[] p, int w, int h, bool horiz)`](../../launcher/GT5TexPack.cs#L799): Does the texture tile along x (horiz) or y? Its opposite edges match about as well as neighbouring texels do.
- [`GT5Tex.Kind.Diff(byte[] p, int a, int b)`](../../launcher/GT5TexPack.cs#L817)
- [`GT5Tex.Kind.Normal(byte[] p, int w, int h)`](../../launcher/GT5TexPack.cs#L825): A normal map: almost every texel's (2c - 1) has a length near 1, one channel
- [`GT5Tex.Kind.Normal(byte[] p, int w, int h, bool middle)`](../../launcher/GT5TexPack.cs#L827): middle false: the rule up to "GT5TexPack 2", which took such plain colours for one and bent them.
- [`GT5Tex.Kind.Data(byte[] p, int w, int h)`](../../launcher/GT5TexPack.cs#L848): A texture of packed data rather than a picture (a normal map kept in two channels, a mask): two of its colour channels never change. Brightness detail would bend its values, so it gets none.
- [`GT5Tex.Kind.Alpha(byte[] p, int w, int h, bool car)`](../../launcher/GT5TexPack.cs#L863): 0 no alpha (all 255), 1 cut-out (a fence, a tree: 0 or 255 all over but at the edges), 2 anything else: kept as it is. car: never a cut-out. A car's alpha is a number the game reads
- [`GT5Tex.Kind.Alpha(byte[] p, int w, int h, bool car, int solid)`](../../launcher/GT5TexPack.cs#L865): solid: from which alpha on a texel is all there.
- [`GT5Tex.Kind.Leaves(byte[] p, int w, int h, bool car)`](../../launcher/GT5TexPack.cs#L883): Leaves drawn at 244 to 254: a cut-out for the smaller levels only (they thinned out far away). At its own size every value stays, because "not a car's" is never sure
- [`GT5Tex.Kind.Table(int w, int h)`](../../launcher/GT5TexPack.cs#L886): Too thin to be a picture: rows of numbers the game looks up (a paint's colours by angle: 64x4). Never made bigger.
- [`GT5Tex.Kind.Light(byte[] p, int w, int h, int white = 250)`](../../launcher/GT5TexPack.cs#L893): Where the sun falls on a track's road and walls, worked out beforehand: every stretch of ground has its piece of it, side by side in any order, and the white square in the top right corner is for all that lies in the ...
- [`GT5Tex.Kind.Cut(byte[] p, int w, int h, int bc, bool car)`](../../launcher/GT5TexPack.cs#L902): Is it cut out where it is drawn smaller, too?
- [`GT5Tex.Kind.AlphaOf2(byte[] p, int w, int h)`](../../launcher/GT5TexPack.cs#L905): What versions up to "GT5TexPack 2" took the alpha for (Mend finds what they made wrong by it).
- [`GT5Tex.Up.Lanczos(double x)`](../../launcher/GT5TexPack.cs#L922)
- [`GT5Tex.Up.Make(int n, int s, bool wrap)`](../../launcher/GT5TexPack.cs#L935): For each output position along an axis of n source texels made n\*s: six source indices and weights, and the two source texels around it (for the no-ringing hold).
- [`GT5Tex.Up.Edge(int i, int n, bool wrap)`](../../launcher/GT5TexPack.cs#L955)
- [`GT5Tex.Up.Builtin(byte[] src, int w, int h, int s, bool wrapX, bool wrapY, bool normal, int alpha, bool bc, ...)`](../../launcher/GT5TexPack.cs#L962): src: RGBA8 w x h. Returns RGBA8 (w\*s) x (h\*s).
- [`GT5Tex.Up.B8(float v)`](../../launcher/GT5TexPack.cs#L1035)
- [`GT5Tex.Up.Ends(byte[] src, int w, Taps tx, Taps ty, int x, int y)`](../../launcher/GT5TexPack.cs#L1037): The four texels around a new one: each of them 0 or 255?
- [`GT5Tex.Up.End(byte a)`](../../launcher/GT5TexPack.cs#L1042)
- [`GT5Tex.Up.Edges.Edges(float[] f, int w, int h, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1049)
- [`GT5Tex.Up.Edges.Least(float[] a, int w, int h, int R, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1086)
- [`GT5Tex.Up.Edges.Blur(float[] a, int w, int h, double sig, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1093)
- [`GT5Tex.Up.Edges.Table()`](../../launcher/GT5TexPack.cs#L1104)
- [`GT5Tex.Up.Edges.At(float[] a, int w, int i00, int i10, int i01, int i11, float fx, float fy)`](../../launcher/GT5TexPack.cs#L1105)
- [`GT5Tex.Up.Edges.Along(float[] o, float[] f, int w, int h, int s, int W, int H, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1111): On a clean edge the new texel is taken from the source texels along it, not from a square around it: no stairs.
- [`GT5Tex.Up.Edges.Grain(float[] o, int w, int h, int s, int W, int H, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1149): Rough surfaces (asphalt, grass, gravel, cloth) look soft made bigger: the finest detail of such a texture is repeated one size smaller, as such surfaces have it, as strong as the place has detail of its own.
- [`GT5Tex.Up.Edges.Of(int x, int y, int w, int h, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1167): At a texel; a texture that doesn't tile is mirrored at its edges.
- [`GT5Tex.Up.Edges.Mid(int x, int y, int w, int h, bool wx, bool wy)`](../../launcher/GT5TexPack.cs#L1168)
- [`GT5Tex.Up.Edges.Fold(int i, int n, bool wrap)`](../../launcher/GT5TexPack.cs#L1173)
- [`GT5Tex.Up.Hold(float[] o, float[] f, int w, int W, int H, Taps tx, Taps ty)`](../../launcher/GT5TexPack.cs#L1177): No ringing: each new texel is held between the smallest and largest of the four source texels around it.
- [`GT5Tex.Up.Sharpen(float[] o, int W, int H, int s)`](../../launcher/GT5TexPack.cs#L1197): Detail: brightness minus a blur of it (about one source texel wide), added to the colour; Hold keeps it from overshooting.
- [`GT5Tex.Up.Bleed(float[] f, int w, int h)`](../../launcher/GT5TexPack.cs#L1232): Fully clear black texels (DXT1's clear colour) take the colour of the texels next to them, so filtering doesn't pull black into a cut-out's edge.
- [`GT5Tex.Up.Deblock(float[] f, int w, int h)`](../../launcher/GT5TexPack.cs#L1275): DXT's 4x4 blocks: a step across a block's edge that is small (under 6 of 255 in every channel) and has smooth texels on both sides is shared out over the two texels at the edge. Large steps (real edges) stay.
- [`GT5Tex.Up.Px(bool horiz, int k, int i, int w)`](../../launcher/GT5TexPack.cs#L1300)
- [`GT5Tex.Up.Half(byte[] p, int w, int h)`](../../launcher/GT5TexPack.cs#L1303): Plain 2x2 averages: Real-ESRGAN's x4 made into x2.
- [`GT5Tex.Sample.Make(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1321)
- [`GT5Tex.Sample.Look(Src s)`](../../launcher/GT5TexPack.cs#L1355): A texture worth looking at, and the place in it with the most to see; null for data, plain ones and cut-outs.
- [`GT5Tex.Sample.Cut(byte[] p, int w, int h, int x0, int y0, double k)`](../../launcher/GT5TexPack.cs#L1376): The place at x, y (in the game's texels), smoothed as the game smooths a texture close up.
- [`GT5Tex.Mips.Chain(byte[] top, int w, int h, bool cutout, out List<int[]> sizes)`](../../launcher/GT5TexPack.cs#L1400): Every level below the top, by 2x2 averages (the last row or column again for an odd size), as the port makes them for a file without, and as the game's own are. The alpha of a cut-out too
- [`GT5Tex.Mips.ForDds(byte[] top, int w, int h, int fmt, bool cutout, out List<int[]> sizes)`](../../launcher/GT5TexPack.cs#L1429): The levels as a DDS gets them. A DXT1 texel is there or not: in a smaller level from an average of 80 of 255 on, which comes closest to the game's own
- [`GT5Tex.Owners.Load(Dirs d)`](../../launcher/GT5TexPack.cs#L1447)
- [`GT5Tex.Owners.IsCar(string hash)`](../../launcher/GT5TexPack.cs#L1467)
- [`GT5Tex.Owners.IsStandard(string hash)`](../../launcher/GT5TexPack.cs#L1468)
- [`GT5Tex.PackMaker.PackName(int scale)`](../../launcher/GT5TexPack.cs#L1482)
- [`GT5Tex.PackMaker.GameMade(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1487): Standard cars' pictures the game made sharper by itself (GT5\\src\\gt5\_skincar.cpp, one file a car in textures\\made: 64 bytes, then 32 for each picture with its name first).
- [`GT5Tex.PackMaker.Pick(Dirs d, string only, Owners own, out int rect, out int small, out int other)`](../../launcher/GT5TexPack.cs#L1509): The saved textures this pack would make bigger, and why the others are left.
- [`GT5Tex.PackMaker.LeaveTo(Dirs d, ICollection<string> hashes, string why)`](../../launcher/GT5TexPack.cs#L1530): Two files for one texture: the game takes a DDS over a PNG, else the first it finds, and the order it finds them in depends on the drive (name order on NTFS, the order they were written on exFAT).
- [`GT5Tex.PackMaker.OwnFile(string pack, string f)`](../../launcher/GT5TexPack.cs#L1560)
- [`GT5Tex.PackMaker.DeleteOwn(string pack, string f)`](../../launcher/GT5TexPack.cs#L1564)
- [`GT5Tex.PackMaker.OtherPackHashes(Dirs d, string self)`](../../launcher/GT5TexPack.cs#L1573)
- [`GT5Tex.PackMaker.Room(string dir, IEnumerable<Src> next, int scale, int max, double extra)`](../../launcher/GT5TexPack.cs#L1594)
- [`GT5Tex.PackMaker.Scale(Src s, int scale, int max)`](../../launcher/GT5TexPack.cs#L1603)
- [`GT5Tex.PackMaker.Cost(Src s, int k, out double disk, out double vram)`](../../launcher/GT5TexPack.cs#L1612): Bytes on disk and in video memory once made: BC1 half a byte a texel, BC3 one, a PNG four in video memory (the port unpacks it) and about two on disk; every level below adds a third.
- [`GT5Tex.PackMaker.Estimate(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1620)
- [`GT5Tex.PackMaker.Manifest.Read(string path)`](../../launcher/GT5TexPack.cs#L1648)
- [`GT5Tex.PackMaker.Done(string pack)`](../../launcher/GT5TexPack.cs#L1669)
- [`GT5Tex.PackMaker.Make(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1670)
- [`GT5Tex.PackMaker.MakeOne(Src s, int scale, int max, string dir, bool car, byte[] esrganRgb, out double len)`](../../launcher/GT5TexPack.cs#L1830): One texture made bigger with the built-in upscaler (or with colour from Real-ESRGAN: esrganRgb, already the right size), its mip levels made and written in its own format. Returns the file name
- [`GT5Tex.PackMaker.Write(string hash, int bc, byte[] rgba, int W, int H, bool cutout, string dir, string tag, ...)`](../../launcher/GT5TexPack.cs#L1855): An RGBA8 picture to \<hash\>\_\<W\>x\<H\>\_\<tag\>.dds\|png in dir: BC1 / BC3 with every mip level, or a PNG for a 32-bit texture (the port makes its mip levels).
- [`GT5Tex.PackMaker.Remove(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1873)
- [`GT5Tex.Mend.Before(string head)`](../../launcher/GT5TexPack.cs#L1914): The version before 4 that wrote this head of a pack.txt; null for any other, a name nobody knows, or none: such a pack is left alone.
- [`GT5Tex.Mend.Renamed(string head)`](../../launcher/GT5TexPack.cs#L1915)
- [`GT5Tex.Mend.Run(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L1922): The packs in use only: one that is unticked is looked through once it is ticked again.
- [`GT5Tex.Mend.Behind()`](../../launcher/GT5TexPack.cs#L1958): Behind everything else on the PC: idle time, the slow lane to the drive, half of the processors. (Not Windows' background mode: that leaves a program 32 MB of memory at hand, and this one needs hundreds.)
- [`GT5Tex.Mend.Wait(Dirs d, bool wait)`](../../launcher/GT5TexPack.cs#L1974)
- [`GT5Tex.Mend.Patient(Action a)`](../../launcher/GT5TexPack.cs#L1987): Again for up to 3 s: the launcher may be reading the file.
- [`GT5Tex.Mend.Free(string file)`](../../launcher/GT5TexPack.cs#L1988)
- [`GT5Tex.Mend.Put(string man, List<string> lines, DateTime when)`](../../launcher/GT5TexPack.cs#L1990): pack.txt written whole, or a line more. Its time stays: the launcher counts the textures saved since then, and what is younger is the player's.
- [`GT5Tex.Mend.Note(string man, string line, DateTime when)`](../../launcher/GT5TexPack.cs#L1996)
- [`GT5Tex.Mend.Date(string file, DateTime when)`](../../launcher/GT5TexPack.cs#L1997)
- [`GT5Tex.Mend.Theirs(string file, DateTime when)`](../../launcher/GT5TexPack.cs#L1999): The tool writes a picture's line after the picture. One younger than pack.txt was changed since: it is the player's own work.
- [`GT5Tex.Mend.Wrong(byte[] px, int w, int h, int bc, bool car)`](../../launcher/GT5TexPack.cs#L2002): What the version before made wrong of a texture; null: nothing.
- [`GT5Tex.Mend.Gone(string file)`](../../launcher/GT5TexPack.cs#L2038)
- [`GT5Tex.Mend.Levels(string file, DateTime when)`](../../launcher/GT5TexPack.cs#L2053): The smaller levels of a cut-out, made again from the picture's own top level: that stays byte for byte, with the colour Real-ESRGAN gave it, and the saved texture needn't be there
- [`GT5Tex.Mend.Empty(byte[] p, int i)`](../../launcher/GT5TexPack.cs#L2079)
- [`GT5Tex.Mend.Tables(string pack, Dictionary<string, Src> dump)`](../../launcher/GT5TexPack.cs#L2084)
- [`GT5Tex.Mend.Look(Dirs d, string pack, Owners own, bool wait)`](../../launcher/GT5TexPack.cs#L2108): Takes out what else is wrong in it, and writes down what has to be made again. What was found right stands in "pack.txt.seen4": ended in the middle, the next look goes on from there.
- [`GT5Tex.Mend.Dump(Dirs d)`](../../launcher/GT5TexPack.cs#L2175)
- [`GT5Tex.Mend.Again(Dirs d, string pack, Owners own, bool wait, HashSet<string> game)`](../../launcher/GT5TexPack.cs#L2183): Makes them again, with the pack's own settings.
- [`GT5Tex.Mend.Worn(Dirs d, string pack, Owners own, bool wait)`](../../launcher/GT5TexPack.cs#L2253): The liveries' pack: the player's pictures are laid over the game's texture again where that was made wrong. A livery whose picture or saved texture isn't there any more stays as it is.
- [`GT5Tex.Esrgan.Find(Dirs d)`](../../launcher/GT5TexPack.cs#L2298): GT5\\deps\\esrgan\\realesrgan-ncnn-vulkan.exe (fetched), or the folder in GT5\\deps\\esrgan\\path.txt (the player's copy).
- [`GT5Tex.Esrgan.Means(byte[] p, int w, int h, int cell)`](../../launcher/GT5TexPack.cs#L2318): The mean colour of each square of a picture: what is four times as large must have the same ones. On some graphics cards single pictures come back black or in wrong colours, with exit code 0.
- [`GT5Tex.Esrgan.Broken(int[] was, int[] now)`](../../launcher/GT5TexPack.cs#L2331)
- [`GT5Tex.Esrgan.MakeAll(Dirs d, string exe, List<Src> todo, int scale, int max, string dir, Owners own, ...)`](../../launcher/GT5TexPack.cs#L2339)
- [`GT5Tex.Esrgan.Edge(int i, int n, bool wrap)`](../../launcher/GT5TexPack.cs#L2436)
- [`GT5Tex.Liveries.On(Dirs d)`](../../launcher/GT5TexPack.cs#L2453)
- [`GT5Tex.Liveries.Hashes(Dirs d)`](../../launcher/GT5TexPack.cs#L2462): The hashes that have a livery picture (HD packs leave them to the livery).
- [`GT5Tex.Liveries.New(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2474)
- [`GT5Tex.Liveries.Make(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2539)
- [`GT5Tex.Liveries.SizeProblem(int w, int h, int ow, int oh)`](../../launcher/GT5TexPack.cs#L2597)
- [`GT5Tex.Liveries.TemplateScale(int w, int h, int scale)`](../../launcher/GT5TexPack.cs#L2607): The size a template is made at: scale times the texture's, halved until it fits the store.
- [`GT5Tex.Liveries.Lay(Src s, byte[] baseP, int w, int h, byte[] over, int ow, int oh, bool car, string outDir, ...)`](../../launcher/GT5TexPack.cs#L2615): One picture laid over the game's texture and written as the game reads it.
- [`GT5Tex.Liveries.PictureOf(string dir, string hash)`](../../launcher/GT5TexPack.cs#L2624): The picture a livery has for a texture, null for none.
- [`GT5Tex.Liveries.Over(byte[] b, byte[] o)`](../../launcher/GT5TexPack.cs#L2632): The livery picture over the game's: straight alpha "over" on the colour; the texture's own alpha stays (it may be a cut-out or a mask the game reads).
- [`GT5Tex.Liveries.Zip(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2642)
- [`GT5Tex.Liveries.Install(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2661)
- [`GT5Tex.Liveries.Unpack(ZipArchive z, string prefix, string dir, string[] ext, bool keepTree)`](../../launcher/GT5TexPack.cs#L2685): Files of a zip below prefix ("" = anywhere; the folders are flattened to their name), allowed endings only, nothing outside dir. Returns how many.
- [`GT5Tex.Liveries.Extract(ZipArchiveEntry e, string to)`](../../launcher/GT5TexPack.cs#L2720)
- [`GT5Tex.Liveries.ReadSmall(ZipArchiveEntry e)`](../../launcher/GT5TexPack.cs#L2751): \[hunt\] A small text file of a zip (livery.json, theme.json): at most 1 MB, or an error.
- [`GT5Tex.Themes.Install(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2784)
- [`GT5Tex.Themes.Remove(Dirs d, Args a)`](../../launcher/GT5TexPack.cs#L2859)
- [`GT5Tex.Themes.List(Dirs d)`](../../launcher/GT5TexPack.cs#L2898)
- [`GT5Tex.Json.Str(string json, string key)`](../../launcher/GT5TexPack.cs#L2910)
- [`GT5Tex.Json.Esc(string s)`](../../launcher/GT5TexPack.cs#L2916)
- [`GT5Tex.SelfTest.Check(bool ok, string what)`](../../launcher/GT5TexPack.cs#L2923)
- [`GT5Tex.SelfTest.Make(int w, int h, Paint p)`](../../launcher/GT5TexPack.cs#L2926)
- [`GT5Tex.SelfTest.C(double v)`](../../launcher/GT5TexPack.cs#L2932)
- [`GT5Tex.SelfTest.DumpDds(string dir, string hash, byte[] rgba, int w, int h, int fmt)`](../../launcher/GT5TexPack.cs#L2935): As the game's dump writes one: DXT data with no mip levels.
- [`GT5Tex.SelfTest.Psnr(byte[] a, byte[] b, int ch)`](../../launcher/GT5TexPack.cs#L2941)
- [`GT5Tex.SelfTest.Down(byte[] p, int w, int h, int s)`](../../launcher/GT5TexPack.cs#L2947)
- [`GT5Tex.SelfTest.Sha(string f)`](../../launcher/GT5TexPack.cs#L2959)
- [`GT5Tex.SelfTest.DdsLevels(string f, out int w, out int h, out int fmt, out int mips)`](../../launcher/GT5TexPack.cs#L2960)
- [`GT5Tex.SelfTest.DdsLevel(string f, int[] lv, int fmt)`](../../launcher/GT5TexPack.cs#L2970)
- [`GT5Tex.SelfTest.Run(Args a)`](../../launcher/GT5TexPack.cs#L2972)
- [`GT5Tex.SelfTest.Sha2(byte[] b)`](../../launcher/GT5TexPack.cs#L3524)
- [`GT5Tex.SelfTest.ZeroPng(string path, int w, int h)`](../../launcher/GT5TexPack.cs#L3526): \[hunt\] A PNG of w x h black RGBA texels written straight (rows of zeros deflate to almost nothing).
- [`GT5Tex.SelfTest.Cover(byte[] p)`](../../launcher/GT5TexPack.cs#L3556)

## Art.cs

[launcher/app/Art.cs](../../launcher/app/Art.cs), 63 lines

The pictures on the mods' cards: launcher\\art\\\<id\>.jpg, built into the exe by build-launcher.ps1.

- [`Art.Has(string id)`](../../launcher/app/Art.cs#L15)
- [`Art.Picture(string id)`](../../launcher/app/Art.cs#L18): A drawing for a page's band or the Play page, whole; null: there is none.
- [`Art.Whole(string id)`](../../launcher/app/Art.cs#L28): A picture in its own size (the career card's paper).
- [`Art.Brush(string id, double wide, Visual where)`](../../launcher/app/Art.cs#L39): wide: in the units of the page; where: something in the window, for how many pixels those are.

## CarParts.cs

[launcher/app/CarParts.cs](../../launcher/app/CarParts.cs), 364 lines

What the windows about cars are made of: a car's photo on its card, the book of all cars (photos, makers at the left, a search, an order), an engine's curves before and after, and figures that say what changed.

- [`CarLook.Photo(Paths p, Car c, double w, double h)`](../../launcher/app/CarParts.cs#L32): A car in its studio. Without its picture: the first letters of its name, large and quiet.
- [`CarLook.Photo(Paths p, Car c, double w, double h, double round)`](../../launcher/app/CarParts.cs#L33)
- [`CarLook.Own(BitmapSource pic, double w, double h)`](../../launcher/app/CarParts.cs#L38)
- [`CarLook.Row(Paths p, IList<Car> cars, double w, double h)`](../../launcher/app/CarParts.cs#L43): Several cars beside each other, for what is about all of them.
- [`CarLook.Put(Border b, Paths p, Car c, double w, double h, int colour = -1)`](../../launcher/app/CarParts.cs#L54)
- [`CarLook.Short(Car c)`](../../launcher/app/CarParts.cs#L63)
- [`CarLook.Num(double v)`](../../launcher/app/CarParts.cs#L64)
- [`CarLook.Line(Car c)`](../../launcher/app/CarParts.cs#L66): "280 PS · 1,540 kg · FR"
- [`CarLook.Figure(string value, string unit, string name)`](../../launcher/app/CarParts.cs#L73): A figure with its name under it: "280 PS" / "Power".
- [`CarLook.Change(double was, double now, string unit, string name, bool lessIsMore)`](../../launcher/app/CarParts.cs#L80): "103 → 500 PS", and by how much under it.
- [`Curve.Curve(bool power)`](../../launcher/app/CarParts.cs#L99)
- [`Curve.Set(int i, string name, double[] rpm, double[] torque, double factor)`](../../launcher/app/CarParts.cs#L101): The curve of the database is torque; power is made of it (PS = kgfm × rpm / 716.2), and both are drawn to the figure the game shows.
- [`Curve.Of(double[] x, double[] v, double r)`](../../launcher/app/CarParts.cs#L108)
- [`Curve.Text(string s, double size, Brush b, bool bold)`](../../launcher/app/CarParts.cs#L114)
- [`Curve.Step(double top)`](../../launcher/app/CarParts.cs#L120)
- [`Curve.HitTestCore(PointHitTestParameters p)`](../../launcher/app/CarParts.cs#L121)
- [`Curve.OnMouseMove(MouseEventArgs e)`](../../launcher/app/CarParts.cs#L122)
- [`Curve.OnMouseLeave(MouseEventArgs e)`](../../launcher/app/CarParts.cs#L123)
- [`Curve.OnRender(DrawingContext d)`](../../launcher/app/CarParts.cs#L124)
- [`CarGrid.CarGrid(Paths p)`](../../launcher/app/CarParts.cs#L178)
- [`CarGrid.CarGrid(Paths p, double least)`](../../launcher/app/CarParts.cs#L179)
- [`CarGrid.Set(List<Item> l, bool top)`](../../launcher/app/CarParts.cs#L192)
- [`CarGrid.Again()`](../../launcher/app/CarParts.cs#L193)
- [`CarGrid.Remake(Func<Item, Item> f)`](../../launcher/app/CarParts.cs#L194)
- [`CarGrid.Draw()`](../../launcher/app/CarParts.cs#L196)
- [`CarGrid.Look()`](../../launcher/app/CarParts.cs#L214)
- [`CarGrid.On(NavKey k)`](../../launcher/app/CarParts.cs#L215)
- [`CarGrid.Choose(int k)`](../../launcher/app/CarParts.cs#L225)
- [`CarGrid.OnMouseWheel(MouseWheelEventArgs e)`](../../launcher/app/CarParts.cs#L226)
- [`CarGrid.Tile.Tile(CarGrid g)`](../../launcher/app/CarParts.cs#L234)
- [`CarGrid.Tile.Back()`](../../launcher/app/CarParts.cs#L245)
- [`CarGrid.Tile.Show(Item x, int k, bool mark, double w, double h)`](../../launcher/app/CarParts.cs#L246)
- [`CarCard.CarCard(Paths p, CarGrid.Item x, Action a)`](../../launcher/app/CarParts.cs#L260)
- [`CarCard.CarCard(Paths p, CarGrid.Item x, Action a, double w)`](../../launcher/app/CarParts.cs#L261)
- [`CarCard.Look()`](../../launcher/app/CarParts.cs#L270)
- [`CarCard.OpenMenu()`](../../launcher/app/CarParts.cs#L271)
- [`CarCard.OnMouseRightButtonUp(MouseButtonEventArgs e)`](../../launcher/app/CarParts.cs#L272)
- [`CarCard.Corner(Grid g, string text)`](../../launcher/app/CarParts.cs#L274): A few words in a picture's corner.
- [`CarCard.Head(string text)`](../../launcher/app/CarParts.cs#L275)
- [`CarBook.Mark()`](../../launcher/app/CarParts.cs#L285): the same cars in the same places, ticked anew
- [`CarBook.CarBook(Hub a, Func<Car, bool> may, params UIElement[] beside)`](../../launcher/app/CarParts.cs#L287)
- [`CarBook.By(Car c)`](../../launcher/app/CarParts.cs#L303): Two tuners who built a car together ("Amuse/Opera Performance"): it stands with the first.
- [`CarBook.Makers()`](../../launcher/app/CarParts.cs#L304)
- [`CarBook.Fill(bool top)`](../../launcher/app/CarParts.cs#L311)
- [`CarBook.Open(Shell s, string title, Func<Car, bool> may, Action<Car> pick)`](../../launcher/app/CarParts.cs#L326): One car out of all of them, in a window of its own.
- [`CarBook.Open(Shell s, string title, Func<Car, bool> may, Action<Car> pick, Func<Car, CarGrid.Item> made)`](../../launcher/app/CarParts.cs#L327)
- [`Held.Held(Value v)`](../../launcher/app/CarParts.cs#L340)
- [`Held.On(NavKey k)`](../../launcher/app/CarParts.cs#L341)
- [`Held.Look()`](../../launcher/app/CarParts.cs#L342)
- [`CarsComing.CarsComing(Cars cars, Shell s, Action again)`](../../launcher/app/CarParts.cs#L348)

## Care.cs

[launcher/app/Care.cs](../../launcher/app/Care.cs), 186 lines

What the launcher puts right in settings.bat by itself: the first start on this PC, choices of older launchers, and values this PC can't use.

Settings: `GT5_BSPEC_LIGHT`, `GT5_DETAIL`, `GT5_LAUNCHER_REV`, `GT5_MENU_FPS`, `GT5_RENDERER`, `GT5_SPEED`, `LD_AA`, `LD_AA_PLAIN`, `LD_FG_METHOD`, `LD_FRAMEGEN`, `LD_FRAMEGEN_MULT`, `LD_RES_FIRST`, `LD_RES_TARGET`, `LD_SHADOWS`, `LD_WATCH`, `LD_WATCH_PRIORITY`, `PS3_MONITOR`, `PS3_VIDEO_MODE`

- [`Care.Care(Paths p, Settings s, GpuInfo g)`](../../launcher/app/Care.cs#L20)
- [`Care.VulkanBuilt()`](../../launcher/app/Care.cs#L21)
- [`Care.Start(bool look)`](../../launcher/app/Care.cs#L23)
- [`Care.Keep()`](../../launcher/app/Care.cs#L33): settings.bat as this start finds it, in backups\\settings, when it is another than the last one kept: what a stray press or a stop in the middle took can be looked up again. The newest 30 stay.
- [`Care.Older()`](../../launcher/app/Care.cs#L49): Choices older launchers left, changed once (GT5\_LAUNCHER\_REV says up to where).
- [`Care.First()`](../../launcher/app/Care.cs#L99): The launcher's first start on a new install. Nothing set is the best picture for the card (the game's own rule); written is only where Automatic resolution starts, and on the weakest PCs fewer things to draw.
- [`Care.Values(bool look)`](../../launcher/app/Care.cs#L128): Values this launcher can't show as they are, put the way it writes them. At start and after each read.
- [`Care.NormalizeFrameGen()`](../../launcher/app/Care.cs#L164): Frame generation as older versions wrote it (a multiplier alone meant "on", and LD\_FRAMEGEN could name the generator), put the way the game's menu writes it
- [`Care.IsOn(string v)`](../../launcher/app/Care.cs#L178)

## CareerCard.cs

[launcher/app/CareerCard.cs](../../launcher/app/CareerCard.cs), 160 lines

Mods \> Career card: a picture of the player's career out of the save (career\_card.py reads it, nothing is changed), to copy or to keep: 1200 x 630 for a link or a chat, 1080 x 1350 for a phone. The car's picture is the one the game drew of it in the garage.

Settings: `GT5_SHOT_DIR`, `GT5_UNIT_SPEED`, `PS3_USER_NAME`

- [`Career.Solid(int c)`](../../launcher/app/CareerCard.cs#L22)
- [`Career.Put(Canvas c, string s, double x, double y, double size, Brush b, FontFamily f, double room, ...)`](../../launcher/app/CareerCard.cs#L25): Text at a place, made smaller where it is too wide for it. y is its middle; where: 0 from x on, 0.5 around x, 1 up to x.
- [`Career.Clear(BitmapSource s)`](../../launcher/app/CareerCard.cs#L34): The game's picture isn't quite clear around the car: what is nearly nothing becomes nothing, or its edge shows on the paper.
- [`Career.Stage(Canvas c, Rect car, double nameX, double nameY, double size, double room)`](../../launcher/app/CareerCard.cs#L42): The car on its stage, its name on the sign.
- [`Career.Distance(long km, string unit)`](../../launcher/app/CareerCard.cs#L63)
- [`Career.Draw(bool tall, string unit)`](../../launcher/app/CareerCard.cs#L68)
- [`Career.N(int v)`](../../launcher/app/CareerCard.cs#L98)
- [`CareerCard.Read(string b64)`](../../launcher/app/CareerCard.cs#L103)
- [`CareerCard.Png(BitmapSource b)`](../../launcher/app/CareerCard.cs#L108)
- [`CareerCard.Open(Shell s)`](../../launcher/app/CareerCard.cs#L110)
- [`CareerCard.Inside(Shell s, Dictionary<string, object> r, Func<bool> here)`](../../launcher/app/CareerCard.cs#L121)

## CareerHome.cs

[launcher/app/CareerHome.cs](../../launcher/app/CareerHome.cs), 105 lines

The career once more: Shuffled career (the A-Spec and B-Spec events in other places, from a number) and New Game+ (the events start over, the garage stays, with the mods that make a second career another one). GT5\\scripts\\career\_tool.py does both and says first what will be.

Settings: `GT5_HARDCORE`, `GT5_HARD_MODE`

- [`ShuffledCareer.Show(Shell s, Action<string> shot)`](../../launcher/app/CareerHome.cs#L16)
- [`ShuffledCareer.Called(int place)`](../../launcher/app/CareerHome.cs#L17)
- [`ShuffledCareer.N(int v)`](../../launcher/app/CareerHome.cs#L18)
- [`ShuffledCareer.Open(Shell s)`](../../launcher/app/CareerHome.cs#L20)
- [`NewCareer.Show(Shell s, Action<string> shot)`](../../launcher/app/CareerHome.cs#L65)
- [`NewCareer.Side(string head, WrapPanel w)`](../../launcher/app/CareerHome.cs#L66)
- [`NewCareer.Open(Shell s)`](../../launcher/app/CareerHome.cs#L68)

## Cars.cs

[launcher/app/Cars.cs](../../launcher/app/Cars.cs), 219 lines

The cars of the game by name, with all that is known of them, for every window that picks one. The game writes the lists out of the player's own disc (GT5\\mods\\car\_facts.txt, car\_specs.txt, car\_labels.txt, car\_codes.txt and pictures.pak): beside its first start, or right here, without a window, when a window of the launcher needs them before that (CarsPass).

- [`Cars.Cars(Hub a)`](../../launcher/app/Cars.cs#L45)
- [`Cars.File1(string name)`](../../launcher/app/Cars.cs#L46)
- [`Cars.Sig()`](../../launcher/app/Cars.cs#L47)
- [`Cars.List()`](../../launcher/app/Cars.cs#L49)
- [`Cars.Take(Car c)`](../../launcher/app/Cars.cs#L75): (the game's own colour charts are no cars)
- [`Cars.Sort()`](../../launcher/app/Cars.cs#L77)
- [`Cars.ByName(Car a, Car b)`](../../launcher/app/Cars.cs#L79): By name, a year before the name left aside ("2010 Carl Edwards \#99 ..." stands among the C).
- [`Cars.Key(Car c)`](../../launcher/app/Cars.cs#L80)
- [`Cars.Lines(string name)`](../../launcher/app/Cars.cs#L81)
- [`Cars.Whole(string s)`](../../launcher/app/Cars.cs#L87)
- [`Cars.Num(string s)`](../../launcher/app/Cars.cs#L88)
- [`Cars.Of(string label)`](../../launcher/app/Cars.cs#L89)
- [`Cars.OfModel(string number)`](../../launcher/app/Cars.cs#L91): The car whose files have this number. A model can be in the game as several cars (another country's name): the first of them.
- [`Cars.Name(string label)`](../../launcher/app/Cars.cs#L92)
- [`Cars.LabelOf(int code)`](../../launcher/app/Cars.cs#L94): The label of a car the save knows by its number; null: not known yet.
- [`Cars.By(int code)`](../../launcher/app/Cars.cs#L95)
- [`Cars.Nice(string label)`](../../launcher/app/Cars.cs#L98): "\_500\_f\_68" -\> "500 F '68", for as long as the game's own name isn't known.
- [`Cars.Want()`](../../launcher/app/Cars.cs#L116): A window that needs the cars opens: what isn't there yet is read from the disc now.
- [`Cars.LineOf(Car c)`](../../launcher/app/Cars.cs#L137)
- [`Cars.None(Shell s)`](../../launcher/app/Cars.cs#L139): Said where the cars would be until they are there: how far the reading is, or, where it can't be done here, that a start of the game does it.
- [`Cars.None(Shell s, Action again)`](../../launcher/app/Cars.cs#L141): again: opens the window once more when the cars are there.
- [`Cars.Pick(Shell s, string title, Action<Car> pick)`](../../launcher/app/Cars.cs#L148): One car out of all of them.
- [`CarsPass.CarsPass(Hub a)`](../../launcher/app/Cars.cs#L158)
- [`CarsPass.Fetch(List<string> models, Action then)`](../../launcher/app/Cars.cs#L165)
- [`CarsPass.Ended()`](../../launcher/app/Cars.cs#L170)
- [`CarsPass.Start()`](../../launcher/app/Cars.cs#L172)
- [`CarsPass.Wait()`](../../launcher/app/Cars.cs#L200)
- [`CarsPass.Stop()`](../../launcher/app/Cars.cs#L211): The game is about to start, or the launcher closes.

## Clicks.cs

[launcher/app/Clicks.cs](../../launcher/app/Clicks.cs), 463 lines

--screenshot \<folder\> click: the whole launcher used by itself, without a window anybody could see. The Shell stands in a window that is only there for messages; the mouse's and the keyboard's events are raised in the program. Every tab is opened, every value changed and changed back, by mouse and by keys, and settings.bat has to be the same afterwards. What went wrong is written to clicks.txt.

Settings: `GT5_HUD_LAYOUT`, `GT5_LAN`, `GT5_MUSIC_DEALER_DIR`, `GT5_MUSIC_DEALER_KEEP`, `GT5_MUSIC_RACE_DIR`, `LD_SHADOWS`, `PS3_DETAIL_DIST`, `PS3_KEYS`, `PS3_USER_NAME`, `PS3_VIDEO_MODE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_THROTTLE_DEVICE`

- [`Clicks.Bad(string s)`](../../launcher/app/Clicks.cs#L23)
- [`Clicks.Said(string s)`](../../launcher/app/Clicks.cs#L24)
- [`Clicks.Run(string dir, bool online)`](../../launcher/app/Clicks.cs#L26)
- [`Clicks.Lay()`](../../launcher/app/Clicks.cs#L78)
- [`Clicks.Click(FrameworkElement e, string what)`](../../launcher/app/Clicks.cs#L82): In the middle of an element. What lies over it there gets it, as with a real mouse: then it is said.
- [`Clicks.Click(FrameworkElement e, double across, string what)`](../../launcher/app/Clicks.cs#L83)
- [`Clicks.In(DependencyObject at)`](../../launcher/app/Clicks.cs#L99)
- [`Clicks.Some(string dir)`](../../launcher/app/Clicks.cs#L102): A picture as a player could choose it.
- [`Clicks.RowOf(string id)`](../../launcher/app/Clicks.cs#L112)
- [`Clicks.Settings1(string file, string start)`](../../launcher/app/Clicks.cs#L113)
- [`Clicks.One(string id, string what, string file, string start)`](../../launcher/app/Clicks.cs#L128)
- [`Clicks.Parts1(string file, string start, string id, int many)`](../../launcher/app/Clicks.cs#L186): The parts of a row: the button is there while it is on, the window has them all, each turned and put back.
- [`Clicks.Turns(Value v)`](../../launcher/app/Clicks.cs#L214): (one with a button beside it while it is on)
- [`Clicks.Types(string id, string what, string file, string start)`](../../launcher/app/Clicks.cs#L216): A line to type in: written once it is left, and nothing left in the file when it is empty again.
- [`Clicks.Pick(string what, string not)`](../../launcher/app/Clicks.cs#L230): Another line of the open list.
- [`Clicks.Differ(string a, string b)`](../../launcher/app/Clicks.cs#L236)
- [`Clicks.Reach()`](../../launcher/app/Clicks.cs#L245)
- [`Clicks.Walk(string what, Stop first, string t)`](../../launcher/app/Clicks.cs#L262): t: the tab it is in, which Back has to stay in; null: a window over it, which Back would close.
- [`Clicks.Windows1()`](../../launcher/app/Clicks.cs#L285): The windows over the pages: everything in them too, and Back closes them.
- [`Clicks.Online1()`](../../launcher/app/Clicks.cs#L308)
- [`Clicks.Cards()`](../../launcher/app/Clicks.cs#L325): The mods' cards: every one reached by keys, opened with the mouse and closed again, its switch on and back.
- [`Clicks.Controls()`](../../launcher/app/Clicks.cs#L346): Keyboard, controller and wheel: every part reached; a key taken and given back; a pedal and a button found by moving them.
- [`Clicks.Turns()`](../../launcher/app/Clicks.cs#L377): The scripts of the racing career write the same files: the next one is asked when the one before has answered, whatever it said.
- [`Clicks.Driven()`](../../launcher/app/Clicks.cs#L385): A race that ends while the window is open is in it soon after, but not while something lies over it, and not once it is closed.
- [`Clicks.Licence1()`](../../launcher/app/Clicks.cs#L401): The licence maker's form: every row of a test does what it says, and what is written is what was chosen.
- [`Clicks.Reset()`](../../launcher/app/Clicks.cs#L428): Reset: a switch of a menu, one of none, a key, a name, a line of the player's own.
- [`Clicks.Same(string s)`](../../launcher/app/Clicks.cs#L440): A mod in mods\\ is on without a line, and after its switch with one: the same.
- [`Clicks.Is(string key, string want)`](../../launcher/app/Clicks.cs#L441)
- [`Clicks.File1(string kind, string want)`](../../launcher/app/Clicks.cs#L442)
- [`Clicks.Tabs()`](../../launcher/app/Clicks.cs#L448): The shoulder buttons go through the tabs, and the pad's presses come out as they went in.

## Collections.cs

[launcher/app/Collections.cs](../../launcher/app/Collections.cs), 104 lines

Collections: goals for the garage ("5 x Mini", "Every RX-7"), each with a prize. GT5\\scripts\\car\_goals.py has the rules, counts the cars of the save and gives the prizes; a goal opens on its cars: the player's own first, then the ones that are missing, with what they cost.

- [`Collections.Show(Shell s, Action<string> shot)`](../../launcher/app/Collections.cs#L14)
- [`Collections.Ready(Dictionary<string, object> g)`](../../launcher/app/Collections.cs#L18)
- [`Collections.Far(Dictionary<string, object> g)`](../../launcher/app/Collections.cs#L19)
- [`Collections.Prize(Dictionary<string, object> g, Hub A)`](../../launcher/app/Collections.cs#L20)
- [`Collections.Open(Shell s)`](../../launcher/app/Collections.cs#L22)
- [`Collections.Rail(double part, double h)`](../../launcher/app/Collections.cs#L41): How far: a rail as wide as there is room.
- [`Collections.Faces(Hub A, Dictionary<string, object> g)`](../../launcher/app/Collections.cs#L47): The three cars that stand for a goal: the player's own first.
- [`Collections.Goal.Goal(Hub A, Dictionary<string, object> g, string name, Action open)`](../../launcher/app/Collections.cs#L55)
- [`Collections.Goal.Look()`](../../launcher/app/Collections.cs#L64)
- [`Collections.One(Shell s, Dictionary<string, object> g, Action<Dictionary<string, object>> show)`](../../launcher/app/Collections.cs#L67): One goal: what it brings, and all its cars.
- [`Collections.Name(Dictionary<string, object> g)`](../../launcher/app/Collections.cs#L87)

## ControlFiles.cs

[launcher/app/ControlFiles.cs](../../launcher/app/ControlFiles.cs), 275 lines

GT5\\controls: one wheel's or one controller's own buttons, axes and curves, as small text files the game's input layer reads when it starts (runtime libs\\input\\input\_layer.c has the format: "key = value" lines, \# comments). A line is changed on its own; every other line of the file stays as it is. Without a window.

Settings: `PAD_RUMBLE_STRENGTH`, `PAD_STICK_DEADZONE`, `PAD_STICK_RANGE`, `PS3_WHEEL_FFB`, `PS3_WHEEL_FFB_INVERT`, `PS3_WHEEL_PEDAL_DEADZONE`, `PS3_WHEEL_RANGE`

- [`ControlFor.All(bool wheel)`](../../launcher/app/ControlFiles.cs#L17)
- [`ControlFor.One(bool wheel, int vid, int pid)`](../../launcher/app/ControlFiles.cs#L18)
- [`ControlFor.Same(ControlFor o)`](../../launcher/app/ControlFiles.cs#L19)
- [`ControlFiles.ControlFiles(string gt5, Devices d)`](../../launcher/app/ControlFiles.cs#L29)
- [`ControlFiles.All()`](../../launcher/app/ControlFiles.cs#L32): The \*.txt files in the order the game reads them (letters compared lower case): the first that fits counts.
- [`ControlFiles.Text(string file)`](../../launcher/app/ControlFiles.cs#L44)
- [`ControlFiles.Write(string file, string text)`](../../launcher/app/ControlFiles.cs#L45)
- [`ControlFiles.Read(string text)`](../../launcher/app/ControlFiles.cs#L60): The device line, as the game reads it (input\_layer.c parse\_device). null: not such a file, or the test wheel's.
- [`ControlFiles.Own(ControlFor d)`](../../launcher/app/ControlFiles.cs#L87): The file for exactly that device ("": none), and the one the game takes for it: its own, else the one for every such device.
- [`ControlFiles.Used(ControlFor d)`](../../launcher/app/ControlFiles.cs#L88)
- [`ControlFiles.Saved(bool wheel)`](../../launcher/app/ControlFiles.cs#L90): The devices with a file of their own.
- [`ControlFiles.NewName(ControlFor d)`](../../launcher/app/ControlFiles.cs#L96)
- [`ControlFiles.Key(string key)`](../../launcher/app/ControlFiles.cs#L105): A line's name by the one way of writing it that is used here.
- [`ControlFiles.Lines(string text)`](../../launcher/app/ControlFiles.cs#L123)
- [`ControlFiles.With(string text, string key, string value)`](../../launcher/app/ControlFiles.cs#L136): The text with the line for key set to value ("": taken out), every other line as it was.
- [`ControlFiles.Begin(ControlFor d)`](../../launcher/app/ControlFiles.cs#L154): A device's file as it would begin: as the one for every such device, which it takes the place of.
- [`ControlFiles.Clean(string s)`](../../launcher/app/ControlFiles.cs#L160)
- [`ControlFiles.Set(ControlFor d, string key, string value)`](../../launcher/app/ControlFiles.cs#L162): One line of the device's own file; without one it is made. A file made here that says nothing any more goes again.
- [`ControlFiles.Word(string key)`](../../launcher/app/ControlFiles.cs#L178)
- [`ControlFiles.FileOf(string[] w)`](../../launcher/app/ControlFiles.cs#L179)
- [`ControlFiles.Says(string key)`](../../launcher/app/ControlFiles.cs#L181): What the file in use says for that setting; null: nothing, so settings.bat counts.
- [`ControlFiles.Take(string key, string value)`](../../launcher/app/ControlFiles.cs#L191): The same setting changed: where it stands now. False: not in a file. "" takes the file's word out, so that settings.bat counts again.
- [`ControlFiles.Import(string path)`](../../launcher/app/ControlFiles.cs#L201): A friend's file for the device its device line names; the one there before stays as \<name\>.bak. null: not such a file.
- [`ControlFiles.Curve(string line)`](../../launcher/app/ControlFiles.cs#L215)
- [`ControlFiles.Num(double v)`](../../launcher/app/ControlFiles.cs#L228)
- [`ControlFiles.Curve(double[] v, bool pedal)`](../../launcher/app/ControlFiles.cs#L229)
- [`ControlFiles.CurveAsItIs(string axis, Func<string, string> get)`](../../launcher/app/ControlFiles.cs#L235): What the game does without a curve: the pedals' dead zone (PS3\_WHEEL\_PEDAL\_DEADZONE, 2 %), the sticks' (PAD\_STICK\_DEADZONE, 8 %, below 0 a start instead, and PAD\_STICK\_RANGE)
- [`ControlFiles.Number(string s, out double d)`](../../launcher/app/ControlFiles.cs#L247)
- [`ControlFiles.At(string kind, double a, double[] c)`](../../launcher/app/ControlFiles.cs#L249): The curve at a (0..1), as input\_layer.c works it out. kind: "steer", "pedal", "stick".

## CupMaker.cs

[launcher/app/CupMaker.cs](../../launcher/app/CupMaker.cs), 227 lines

The championship maker: a name, a car, the rivals' cars, up to twelve races and what a place gives; to drive, to keep and to share. GT5\\scripts\\career\_cup.py keeps them, makes some up, packs one into a code and drives it with the rules of the racing career (Season.cs).

Settings: `PS3_USER_NAME`

- [`CupMaker.Me(Hub A)`](../../launcher/app/CupMaker.cs#L20)
- [`CupMaker.N(int n)`](../../launcher/app/CupMaker.cs#L21)
- [`CupMaker.PaperOf(Dictionary<string, object> c)`](../../launcher/app/CupMaker.cs#L23): Each one keeps a paper of its own.
- [`CupMaker.Show(Shell s, Action<string> shot)`](../../launcher/app/CupMaker.cs#L25)
- [`CupMaker.Open(Shell s)`](../../launcher/app/CupMaker.cs#L31)
- [`CupMaker.Win(Dictionary<string, object> r)`](../../launcher/app/CupMaker.cs#L50)
- [`CupMaker.Race(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/CupMaker.cs#L54)
- [`CupMaker.Over(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/CupMaker.cs#L67)
- [`CupMaker.Table(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show, bool over)`](../../launcher/app/CupMaker.cs#L76)
- [`CupMaker.Specs(Dictionary<string, object> c)`](../../launcher/app/CupMaker.cs#L83)
- [`CupMaker.List(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/CupMaker.cs#L89)
- [`CupMaker.Like(Dictionary<string, object> c)`](../../launcher/app/CupMaker.cs#L101)
- [`CupMaker.Card.Card(Shell s, Dictionary<string, object> c, bool there, Action<Answer> show, bool idea)`](../../launcher/app/CupMaker.cs#L106)
- [`CupMaker.Card.Look()`](../../launcher/app/CupMaker.cs#L131)
- [`CupForm.Show(Shell s, Action<string> shot)`](../../launcher/app/CupMaker.cs#L143)
- [`CupForm.Open(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)`](../../launcher/app/CupMaker.cs#L148)
- [`CupForm.CupForm(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)`](../../launcher/app/CupMaker.cs#L149)
- [`CupForm.Begin()`](../../launcher/app/CupMaker.cs#L154)
- [`CupForm.Parts(string at)`](../../launcher/app/CupMaker.cs#L164)
- [`CupForm.TrackOf(string label)`](../../launcher/app/CupMaker.cs#L169)
- [`CupForm.TrackName(string label)`](../../launcher/app/CupMaker.cs#L170)
- [`CupForm.Wet(string label)`](../../launcher/app/CupMaker.cs#L171)
- [`CupForm.Add()`](../../launcher/app/CupMaker.cs#L172)
- [`CupForm.Fill(string id)`](../../launcher/app/CupMaker.cs#L179)
- [`CupForm.Choice(string[] names, int at, Action<int> pick)`](../../launcher/app/CupMaker.cs#L180)
- [`CupForm.Cup()`](../../launcher/app/CupMaker.cs#L182)
- [`CupForm.Cars()`](../../launcher/app/CupMaker.cs#L195)
- [`CupForm.Race(int k)`](../../launcher/app/CupMaker.cs#L202)
- [`CupForm.Keep(bool start)`](../../launcher/app/CupMaker.cs#L213)

## Devices.cs

[launcher/app/Devices.cs](../../launcher/app/Devices.cs), 253 lines

What is plugged in to play with (Windows' list of game controllers and Raw Input), and the pad that steers the launcher itself.

- [`Devices.List()`](../../launcher/app/Devices.cs#L34)
- [`Devices.IsWheel(Dev d)`](../../launcher/app/Devices.cs#L56)
- [`Devices.NameOf(Dev d)`](../../launcher/app/Devices.cs#L57)
- [`Devices.Made(string name)`](../../launcher/app/Devices.cs#L73)
- [`Devices.Pads()`](../../launcher/app/Devices.cs#L79): Every kind of controller that is connected, wheels apart.
- [`Devices.For(bool aWheel)`](../../launcher/app/Devices.cs#L88): The connected wheel or controller as a file in GT5\\controls names it; null: none.
- [`Devices.Look()`](../../launcher/app/Devices.cs#L94): Looked up at most every two seconds: a page asks for it many times over. GT5\_LAUNCHER\_WHEEL / \_PAD=\<name\> (tests, pictures; 0: none).
- [`Devices.Again()`](../../launcher/app/Devices.cs#L127)
- [`Pad.SonyAt()`](../../launcher/app/Devices.cs#L151): Which of Windows' joysticks is a Sony pad, -1 none. A wheel can be the first of them, and its pedal at rest reads as "down".
- [`Pad.IsSony(int maker)`](../../launcher/app/Devices.cs#L160)
- [`Pad.Read(int i, out XState s)`](../../launcher/app/Devices.cs#L163)
- [`Pad.Xbox()`](../../launcher/app/Devices.cs#L174)
- [`Pad.Pad(Devices d)`](../../launcher/app/Devices.cs#L180)
- [`Pad.Fresh()`](../../launcher/app/Devices.cs#L182): The launcher has just come to the front, or the game has just ended.
- [`Pad.Bit(NavKey k)`](../../launcher/app/Devices.cs#L185): Bits in the order of NavKey.
- [`Pad.Now(int t)`](../../launcher/app/Devices.cs#L186)
- [`Pad.Poll()`](../../launcher/app/Devices.cs#L232): The presses since the last call.
- [`Pad.Take(uint now, int t)`](../../launcher/app/Devices.cs#L234): (apart, for the tests)

## DiscCopies.cs

[launcher/app/DiscCopies.cs](../../launcher/app/DiscCopies.cs), 70 lines

What older versions copied from the disc's data while you played (scripts/disc\_copies.py): offered once at a start when it is much, and under ? \> Folders from then on until it is gone.

Settings: `GT5_DISC_COPY`

- [`DiscCopies.DiscCopies(Hub a)`](../../launcher/app/DiscCopies.cs#L13)
- [`DiscCopies.Can()`](../../launcher/app/DiscCopies.cs#L37)
- [`DiscCopies.AtStart()`](../../launcher/app/DiscCopies.cs#L39)
- [`DiscCopies.Open()`](../../launcher/app/DiscCopies.cs#L40)
- [`DiscCopies.Look(bool atStart)`](../../launcher/app/DiscCopies.cs#L46)
- [`DiscCopies.Ask(string size)`](../../launcher/app/DiscCopies.cs#L59)
- [`DiscCopies.Delete(string size)`](../../launcher/app/DiscCopies.cs#L60)

## EventHome.cs

[launcher/app/EventHome.cs](../../launcher/app/EventHome.cs), 112 lines

The event editor: what the races of the career pay and how they are driven, for all of them or for one A-Spec event. It writes the "events" part of GT5\\mods\\event-changes\\mod.json (src\\gt5\_modevents.cpp reads it each time the game opens an event): "\*" and "aspec\_race/\*" for all, "aspec\_race/r\<file\>" for one. GT5\\scripts\\race\_maker.py knows the events with their level and tracks.

- [`EventChanges.Show(Shell s, Action<string> shot)`](../../launcher/app/EventHome.cs#L16)
- [`EventChanges.Key(Dictionary<string, object> p)`](../../launcher/app/EventHome.cs#L20)
- [`EventChanges.Called(Hub A, Dictionary<string, object> p)`](../../launcher/app/EventHome.cs#L22): As the game calls it, or its place where the names aren't read yet.
- [`EventChanges.Said(string v)`](../../launcher/app/EventHome.cs#L24): "x2" as it is shown.
- [`EventChanges.Pick(Hub A, RowList p, string name, string[] vals, string[] names, string now, bool own, ...)`](../../launcher/app/EventHome.cs#L26): A field with its ready values and, at the end, one of the player's own.
- [`EventChanges.Rows(Hub A, ModFile m, RowList p, string key, bool races, Action again)`](../../launcher/app/EventHome.cs#L39)
- [`EventChanges.Line(ModFile m, string key)`](../../launcher/app/EventHome.cs#L53): What is changed about an event, in a line.
- [`EventChanges.Card.Card(Hub A, ModFile m, Dictionary<string, object> p, Action open)`](../../launcher/app/EventHome.cs#L61)
- [`EventChanges.Card.Look()`](../../launcher/app/EventHome.cs#L69)
- [`EventChanges.Real(string t)`](../../launcher/app/EventHome.cs#L72): "r\_mini": the track driven the other way round.
- [`EventChanges.Open(Shell s)`](../../launcher/app/EventHome.cs#L74)
- [`EventChanges.One(Shell s, ModFile m, Dictionary<string, object> e, Action then)`](../../launcher/app/EventHome.cs#L97)

## FirstStart.cs

[launcher/app/FirstStart.cs](../../launcher/app/FirstStart.cs), 388 lines

What suits this PC at the first start.

Settings: `GT5_DETAIL`, `LD_AA`, `LD_ANISO`, `LD_RES_FIRST`, `LD_RES_TARGET`

- [`TuneRules.CpuIndex(string name, int mhz)`](../../launcher/app/FirstStart.cs#L33): How fast one core of this processor runs the game, an i5-9400F = 100, from its name (the rated clock only for a name it doesn't know). Rough on purpose: it picks a step, the last drive's numbers correct it.
- [`TuneRules.CpuTier(TunePc pc)`](../../launcher/app/FirstStart.cs#L103): 0 very light work only ... 4 plenty. Threads count too: the game keeps about six busy.
- [`TuneRules.GpuTier(TunePc pc)`](../../launcher/app/FirstStart.cs#L117): 0 integrated or very old ... 4 high end, from the name; the card's own memory where the name says nothing.
- [`TuneRules.FirstLines(TunePc pc)`](../../launcher/app/FirstStart.cs#L187): A new install's resolution: the screen's own height when the card is surely strong enough at the settings every install starts with (no upscaler counted on, 60 frames a second also in rain), else 1080.
- [`TuneRules.FirstAa(TunePc pc)`](../../launcher/app/FirstStart.cs#L197): A new install's anti-aliasing: SMAA, except on the weakest cards (most graphics built into processors).
- [`TuneRules.CardIndex(TunePc pc)`](../../launcher/app/FirstStart.cs#L218): The card's place in that list, or by its class where it isn't in it; 0 = nothing known.
- [`TuneRules.WeakLines(TunePc pc)`](../../launcher/app/FirstStart.cs#L231): The lines a weaker card surely has time for 60 times a second. A GTX 1650 takes 5.7 ms a picture at 1080p in players' logs, a quarter of it whatever the lines.
- [`TuneRules.First(TunePc pc)`](../../launcher/app/FirstStart.cs#L239): A new install's settings, those that aren't the game's own: the key and its value.
- [`TuneProbe.Read(string monitor)`](../../launcher/app/FirstStart.cs#L299): monitor: PS3\_MONITOR (the n of \\\\.\\DISPLAYn), "" = the main screen.
- [`TuneProbe.Cores()`](../../launcher/app/FirstStart.cs#L322): Physical cores: one RelationProcessorCore record each.
- [`TuneProbe.ReadGpu(TunePc pc)`](../../launcher/app/FirstStart.cs#L349): The card with the most memory of its own (the one games run on); GT5\_LAUNCHER\_GPU (testing) names one.
- [`TuneProbe.ReadScreen(TunePc pc, string monitor)`](../../launcher/app/FirstStart.cs#L377)

## Gallery.cs

[launcher/app/Gallery.cs](../../launcher/app/Gallery.cs), 316 lines

Every mod and extra as a card: a drawn picture (Art.cs), a name, one line, and its switch where one is enough. A press opens it: the picture large, its settings, and the button for its window. A new one is one entry in All, its two texts in TextsMods.cs and its picture.

Settings: `GT5_BUMPS`, `GT5_CAR_DIRT`, `GT5_CAR_MARKS`, `GT5_CHAT`, `GT5_CHAT_CHANNEL`, `GT5_CLASSES`, `GT5_DAMAGE`, `GT5_DAMAGE_CAR`, `GT5_DIRECTOR`, `GT5_DIRT_LIMIT`, `GT5_ENDURANCE`, `GT5_ENGINEER`, `GT5_ENGINEER_VOICE`, `GT5_ENGINE_SOUND`, `GT5_FINE_GLASS`, `GT5_GHOST_RACE`, `GT5_HARDCORE`, `GT5_HARD_MODE`, `GT5_HIGHLIGHTS`, `GT5_HUD_DELTA`, `GT5_HUD_DRIFT`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_METER`, `GT5_HUD_NAMES`, `GT5_HUD_OVERTAKE`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_KEEP`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_STYLE`, `GT5_HUD_SECTORS`, `GT5_HUD_TYRES`, `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_SHARPEN`, `GT5_LOOK_WARM`, `GT5_MENU_STYLE`, `GT5_MUSIC`, `GT5_MUSIC_NONSTOP`, `GT5_MUSIC_SHUFFLE`, `GT5_PARTY`, `GT5_PSP_CARS`, `GT5_RACE_LAPS`, `GT5_RACE_SAVE`, `GT5_RAIN`, `GT5_REVS`, `GT5_REVS_LIGHTS`, `GT5_REVS_VOLUME`, `GT5_REWIND`, `GT5_REWIND_PAD`, `GT5_RIVAL`, `GT5_ROOM_CARD`, `GT5_ROUND_TREES`, `GT5_SHARP_CARS`, `GT5_SONG_CARD`, `GT5_SPLIT_BOTS`, `GT5_SPOTTER`, `GT5_SPOTTER_VOLUME`, `GT5_STD_COCKPIT`, `GT5_TELEMETRY`, `GT5_TYRES`, `GT5_TYRE_WEAR`, `GT5_WET`, `LD_TEX_DETAIL`, `PAD_DS_HAPTICS`, `PS3_AUDIO_CHANNELS`, `PS3_DAYLIGHT`, `PS3_HEADLIGHTS`, `PS3_HEADLIGHT_POWER`, `PS3_HEADTRACK`, `PS3_RACE_CARS`, `PS3_TRIPLE`, `PS3_TRIPLE_ANGLE`, `PS3_TRIPLE_BEZEL`, `PS3_TRIPLE_DISTANCE`, `PS3_TRIPLE_WIDTH`, `PS3_WHEEL_FEEL`, `PS3_WHEEL_FFB`

- [`Gallery.Set(string id, string page, string on, params string[] keys)`](../../launcher/app/Gallery.cs#L36)
- [`Gallery.Win(string id, string page, Action<Page> open)`](../../launcher/app/Gallery.cs#L37)
- [`Gallery.Key(string id, string page, params string[] facts)`](../../launcher/app/Gallery.cs#L38)
- [`Gallery.Liked(Hub A)`](../../launcher/app/Gallery.cs#L135)
- [`Gallery.By(string id)`](../../launcher/app/Gallery.cs#L139)
- [`Gallery.Called(string name)`](../../launcher/app/Gallery.cs#L140)
- [`Gallery.Ranked(Hub A)`](../../launcher/app/Gallery.cs#L141)
- [`Gallery.Master(Hub A)`](../../launcher/app/Gallery.cs#L142)
- [`Gallery.Online(Page p, string part)`](../../launcher/app/Gallery.cs#L143)
- [`Gallery.May(Hub A, ModCard c)`](../../launcher/app/Gallery.cs#L147): Whether it is shown. Not where this version of the game lacks all its card would set: the game says at each start what works (logs\\features.txt, gt5\_features.cpp).
- [`Gallery.Works(Paths p)`](../../launcher/app/Gallery.cs#L155)
- [`Gallery.Of(Hub A, string page, string looked)`](../../launcher/app/Gallery.cs#L175): The cards of one page ("all": of each), that fit the words looked for.
- [`Gallery.Row(string key)`](../../launcher/app/Gallery.cs#L189)
- [`Gallery.Made(Hub A, ModCard c)`](../../launcher/app/Gallery.cs#L190)
- [`Gallery.IsOn(Hub A, ModCard c)`](../../launcher/app/Gallery.cs#L192): null: it has none.
- [`Gallery.Turn(Hub A, ModCard c, bool on)`](../../launcher/app/Gallery.cs#L200)
- [`Gallery.Show(Page p, ModCard c, Action closed)`](../../launcher/app/Gallery.cs#L207)
- [`Photo.MeasureOverride(Size s)`](../../launcher/app/Gallery.cs#L264)
- [`Photo.ArrangeOverride(Size s)`](../../launcher/app/Gallery.cs#L265)
- [`CardBox.CardBox(Page p, ModCard c, Action opened)`](../../launcher/app/Gallery.cs#L276)
- [`CardBox.Draw()`](../../launcher/app/Gallery.cs#L293)
- [`CardBox.Fresh()`](../../launcher/app/Gallery.cs#L295): As things are now.
- [`CardBox.Cap(string key)`](../../launcher/app/Gallery.cs#L304): The key that does it in the game.
- [`CardBox.Look()`](../../launcher/app/Gallery.cs#L306)

## Game.cs

[launcher/app/Game.cs](../../launcher/app/Game.cs), 604 lines

Starting the game: everything that has to be right before it, put right without a word where that is possible; the game itself, watched while it runs; and how it ended. One line with one button (Trouble) is all a player sees of it, and only when the game can't start or stopped by itself.

Settings: `GT5_LAUNCHER_HIDE`, `GT5_LAUNCH_WINDOW`, `GT5_PREPARE_SHADERS`, `GT5_RENDERER`

- [`Game.Game(Hub a)`](../../launcher/app/Game.cs#L43)
- [`Game.Set(GameState s)`](../../launcher/app/Game.cs#L44)
- [`Game.VulkanBuilt(Paths p)`](../../launcher/app/Game.cs#L48): build\\SDL2.dll next to gt5.exe: the exe has the Vulkan renderer (GT5's CMakeLists copies it in when it does and removes it when it doesn't).
- [`Game.VulkanChosen()`](../../launcher/app/Game.cs#L49)
- [`Game.Running()`](../../launcher/app/Game.cs#L51)
- [`Game.Running(List<int> not)`](../../launcher/app/Game.cs#L52)
- [`Game.Lands(Process pr)`](../../launcher/app/Game.cs#L66): The Course Maker's own reading of the disc (coursemaker\\Land.cs), a few seconds: not the game either.
- [`Game.Stopper()`](../../launcher/app/Game.cs#L75): Null when the game can start. What can be put right by itself is no trouble (Play does it).
- [`Game.Half(bool stops)`](../../launcher/app/Game.cs#L89): An update that isn't finished. The game of before still starts, as long as it is there: without a way to github.com it is all there is.
- [`Game.Install()`](../../launcher/app/Game.cs#L91): The installer beside the launcher: it finds what is missing and goes on from there.
- [`Game.Now()`](../../launcher/app/Game.cs#L102): The line as it stands: what stops the game first, then the last run.
- [`Game.Play()`](../../launcher/app/Game.cs#L106): Everything in order, one after the other; each step that takes time comes back here when it is done.
- [`Game.Answers(Process g)`](../../launcher/app/Game.cs#L137)
- [`Game.Gone(Process g)`](../../launcher/app/Game.cs#L138)
- [`Game.Old()`](../../launcher/app/Game.cs#L145): PLAY while a game runs brings it to the front. One that doesn't answer may be closing, and writing its save (12 s at most), or still be starting (a minute): it gets that long.
- [`Game.Stays(Action end)`](../../launcher/app/Game.cs#L175)
- [`Game.ShowStaysTest()`](../../launcher/app/Game.cs#L176)
- [`Game.End(Process g)`](../../launcher/app/Game.cs#L178): Only the very process that gt5.lock names, and only when that is the one the player was told of.
- [`Game.Again(int tries)`](../../launcher/app/Game.cs#L191): Once this launcher's own watch over it has ended too.
- [`Game.JoinVol()`](../../launcher/app/Game.cs#L192)
- [`Game.FinishModChange()`](../../launcher/app/Game.cs#L204)
- [`Game.StopPrepare()`](../../launcher/app/Game.cs#L226): gt5.exe --prepare-shaders before the game. DirectX 12 only: the Vulkan renderer has its own made-ahead list. Only when its stamp says something changed; its words go to GT5\\logs\\prepare.log.
- [`Game.OffBad(Action start)`](../../launcher/app/Game.cs#L243): Keeps the processors that calculate wrongly out of what is started: the set is inherited.
- [`Game.PrepareFirst()`](../../launcher/app/Game.cs#L252)
- [`Game.Start(string bat)`](../../launcher/app/Game.cs#L283)
- [`Game.Window1(Process g)`](../../launcher/app/Game.cs#L310): Its first window, waited for a minute; none when it ends before, also in the moment it is asked (that throws).
- [`Game.Watch(Process cmd, DateTime start, string mode, bool place, bool hide, List<int> not)`](../../launcher/app/Game.cs#L326): On a thread of its own from the start to the end of the game.
- [`Game.Tell(RunVerdict v)`](../../launcher/app/Game.cs#L405)
- [`Game.Forget()`](../../launcher/app/Game.cs#L423)
- [`Game.Froze(bool frozen)`](../../launcher/app/Game.cs#L424)
- [`Game.LookBack()`](../../launcher/app/Game.cs#L437): At start: the last run, when it crashed, froze, lost its graphics or showed nothing in the last three days and its line wasn't waved away or used.
- [`Game.ShowTest(RunEnd k)`](../../launcher/app/Game.cs#L455)
- [`Game.ToFront()`](../../launcher/app/Game.cs#L466)
- [`Game.WindowsSaysWhy(DateTime since)`](../../launcher/app/Game.cs#L479): Why Windows ended the game, when it recorded it while the game ran: an Application Error for gt5.exe (the exception and the module it was in) or Microsoft Defender acting on a GT5 file.
- [`Game.ApplyWindowMode(IntPtr hwnd, string mode)`](../../launcher/app/Game.cs#L518)
- [`Game.PrepareWanted()`](../../launcher/app/Game.cs#L537): Only when something changed since the step last ran: its stamp (GT5\\scratch\\rsx\_shader\_cache\_v2\\prepared.txt, second line, written by gt5.exe --prepare-shaders) names gt5.exe, settings.bat and the shipped shader list by ...
- [`Game.GoodProcessors()`](../../launcher/app/Game.cs#L557)
- [`Game.KeepOffBadProcessors()`](../../launcher/app/Game.cs#L589)

## GamePics.cs

[launcher/app/GamePics.cs](../../launcher/app/GamePics.cs), 176 lines

The game's own small pictures: a photo of each car, a map and a photo of each track. The game writes them out of the player's own disc into one file on this PC (GT5\\mods\\pictures.pak, src\\gt5\_lists.h says how it is laid out) beside its first start, or when a window here asks for the cars (Cars.cs). Without that file a car shows its first letters and the windows work as before.

- [`GamePics.FileOf(Paths p)`](../../launcher/app/GamePics.cs#L24)
- [`GamePics.Look(Paths p)`](../../launcher/app/GamePics.cs#L25)
- [`GamePics.Colour(string name)`](../../launcher/app/GamePics.cs#L51)
- [`GamePics.Colours(Paths p, string label)`](../../launcher/app/GamePics.cs#L56)
- [`GamePics.Car(Paths p, string label, int colour)`](../../launcher/app/GamePics.cs#L57)
- [`GamePics.Any(Paths p)`](../../launcher/app/GamePics.cs#L58)
- [`GamePics.Event(Paths p, int file)`](../../launcher/app/GamePics.cs#L62)
- [`GamePics.Has(Paths p, string name)`](../../launcher/app/GamePics.cs#L82)
- [`GamePics.Car(Paths p, string label)`](../../launcher/app/GamePics.cs#L83)
- [`GamePics.Map(Paths p, string track)`](../../launcher/app/GamePics.cs#L84)
- [`GamePics.Photo(Paths p, string track)`](../../launcher/app/GamePics.cs#L86): (the game keeps a photo with a clear edge around it: 480 x 270 out of 680 x 320)
- [`GamePics.Track(Paths p, string kind, string t)`](../../launcher/app/GamePics.cs#L92): A version of a track (wet, day and night, driven the other way) has the picture of the track where it has none of its own.
- [`GamePics.Get(Paths p, string name)`](../../launcher/app/GamePics.cs#L107)
- [`GamePics.U16(byte[] d, int o)`](../../launcher/app/GamePics.cs#L125)
- [`GamePics.U32(byte[] d, int o)`](../../launcher/app/GamePics.cs#L126)
- [`GamePics.Read(byte[] d)`](../../launcher/app/GamePics.cs#L127)
- [`GamePics.Colour(byte[] c, int at, int v)`](../../launcher/app/GamePics.cs#L161)
- [`GamePics.Frame(BitmapSource b, double w, double h, double round)`](../../launcher/app/GamePics.cs#L168): A picture in a rounded frame; without one the frame itself.

## GhostRace.cs

[launcher/app/GhostRace.cs](../../launcher/app/GhostRace.cs), 105 lines

Race the ghosts (GT5\_GHOST\_RACE): the laps that drive along with the player, and where new ones come from: the save, a code, a file. GT5\\scripts\\ghostrace.py keeps them in GT5\\ghostrace; the game reads them when a drive begins, so this works while it runs.

Settings: `GT5_GHOST_RACE`

- [`GhostRace.GhostRace(Shell s)`](../../launcher/app/GhostRace.cs#L17)
- [`GhostRace.Open(Shell s)`](../../launcher/app/GhostRace.cs#L18)
- [`GhostRace.Put(FrameworkElement e)`](../../launcher/app/GhostRace.cs#L25)
- [`GhostRace.Read()`](../../launcher/app/GhostRace.cs#L26)
- [`GhostRace.Show(List<Dictionary<string, object>> all)`](../../launcher/app/GhostRace.cs#L38): By track, the fastest first; those that don't drive say so.
- [`GhostRace.Make()`](../../launcher/app/GhostRace.cs#L51)
- [`GhostRace.Add(Look2 look)`](../../launcher/app/GhostRace.cs#L58)
- [`GhostRace.Mine()`](../../launcher/app/GhostRace.cs#L72): The ghosts of the save, as Time Trial has them.
- [`GhostRace.Take(string kind, string what)`](../../launcher/app/GhostRace.cs#L86)
- [`GhostRace.Change(string[] args, Action<Answer> ok)`](../../launcher/app/GhostRace.cs#L95)

## HelpMenu.cs

[launcher/app/HelpMenu.cs](../../launcher/app/HelpMenu.cs), 48 lines

The small menu behind "?".

- [`HelpMenu.Open(Shell s)`](../../launcher/app/HelpMenu.cs#L11)
- [`HelpMenu.Folders(Shell s)`](../../launcher/app/HelpMenu.cs#L31)

## Hub.cs

[launcher/app/Hub.cs](../../launcher/app/Hub.cs), 152 lines

Everything the launcher knows and can do, in one place, without a window: the pages (Page\*.cs) and the tests use the same.

Settings: `GT5_LAUNCHER_AUTOCHECK`, `GT5_LAUNCHER_LANG`, `GT5_LAUNCHER_TEST`, `PS3_LANG`, `PS3_USER_NAME`

- [`Hub.Hub(Paths p, bool look)`](../../launcher/app/Hub.cs#L45)
- [`Hub.Begin()`](../../launcher/app/Hub.cs#L60): What the start of the launcher sets right or looks up, once its window is there.
- [`Hub.Later(Action a)`](../../launcher/app/Hub.cs#L73)
- [`Hub.Say(string line)`](../../launcher/app/Hub.cs#L75): One line at the bottom for a few seconds: why a press did nothing.
- [`Hub.Save()`](../../launcher/app/Hub.cs#L78)
- [`Hub.SaveSoon()`](../../launcher/app/Hub.cs#L81)
- [`Hub.Saved(string key)`](../../launcher/app/Hub.cs#L88): A row was changed: written at once.
- [`Hub.Reload()`](../../launcher/app/Hub.cs#L96): The file changed meanwhile (the game's own menu, an editor): read again.
- [`Hub.Run(HelperJob j)`](../../launcher/app/Hub.cs#L114)
- [`Hub.Run(HelperJob j, int tries)`](../../launcher/app/Hub.cs#L115)
- [`Hub.After(int ms, Action a)`](../../launcher/app/Hub.cs#L122)
- [`Hub.Free()`](../../launcher/app/Hub.cs#L129): The game's files can be changed now; else one line says why not.
- [`Hub.Script(string name)`](../../launcher/app/Hub.cs#L137)
- [`Hub.Open(string what)`](../../launcher/app/Hub.cs#L139)
- [`Hub.OpenFolder(string dir)`](../../launcher/app/Hub.cs#L143)
- [`Hub.ShowPlay()`](../../launcher/app/Hub.cs#L147)
- [`Hub.OpenPart(string id)`](../../launcher/app/Hub.cs#L149): A row that opens something of its own.

## Install.cs

[launcher/app/Install.cs](../../launcher/app/Install.cs), 407 lines

Where things are in an install folder, what this PC has, and what an update or a version change left behind.

- [`Paths.Paths()`](../../launcher/app/Install.cs#L24)
- [`Paths.Paths(string dir)`](../../launcher/app/Install.cs#L25)
- [`Paths.VolInPieces()`](../../launcher/app/Install.cs#L48): GT.VOL in pieces (GT.VOL.66600, .66601, ...): a dump made to a FAT32 drive.
- [`Paths.InstalledVersion()`](../../launcher/app/Install.cs#L49)
- [`Paths.Updates()`](../../launcher/app/Install.cs#L55): Updates come through git. Its folder (.git) is hidden, so a copy made in Explorer can lack it: update.ps1 fetches it again when the folder says it had one (Get-LostVersions there). A ZIP from GitHub never had one.
- [`Paths.Channel()`](../../launcher/app/Install.cs#L62): stable, weekly or test; an install that never chose follows test (every release, as updates always gave).
- [`Paths.KeptVersion(out bool ready)`](../../launcher/app/Install.cs#L74): The build update.ps1 keeps for going back (.gt5\\previous.txt): its version, and whether gt5.previous.exe is still that build (then going back takes seconds; otherwise that version is built again).
- [`GpuInfo.Named(string part)`](../../launcher/app/Install.cs#L104)
- [`GpuInfo.LookForAddOn(string exe)`](../../launcher/app/Install.cs#L141)
- [`GpuInfo.Read()`](../../launcher/app/Install.cs#L147)
- [`VersionChange.FileOf(Paths p)`](../../launcher/app/Install.cs#L217)
- [`VersionChange.Pending(Paths p)`](../../launcher/app/Install.cs#L219): (stage "done": the game is whole, only what was kept still has to go)
- [`VersionChange.Read(Paths p)`](../../launcher/app/Install.cs#L222): null: no change is open. A note that can't be read counts as a change that was cut short.
- [`VersionChange.Alive(string owner)`](../../launcher/app/Install.cs#L247): "\<process id\> \<its start time in ticks\>": the window that works on it is still there.
- [`VersionChange.Told(string line, string how, ref string from, ref bool rebuild)`](../../launcher/app/Install.cs#L262): What to tell the player once the version before is back; how: "failed" (the build), "notin" (an update didn't install), "stopped" (Cancel) or "cut" (the launcher or the PC went off meanwhile). null: not that line.
- [`Screens.All()`](../../launcher/app/Install.cs#L311): GT5\_LAUNCHER\_SCREENS=3840x2160@240,1920x1080@60 (tests and pictures): as if these were the screens, the first the main one.
- [`Screens.First()`](../../launcher/app/Install.cs#L337)
- [`Screens.Triple(Screen1 at)`](../../launcher/app/Install.cs#L344): Three screens side by side from this one on: three equal ones, or one desktop as wide (the game's own rule: libs/video/display\_aspect.c).
- [`Screens.Chosen(string monitor)`](../../launcher/app/Install.cs#L364): The one the game will open on: the chosen monitor, else the main one.
- [`Screens.Hdr(Screen1 s)`](../../launcher/app/Install.cs#L378)
- [`Screens.Of(IntPtr window)`](../../launcher/app/Install.cs#L399)

## Jobs.cs

[launcher/app/Jobs.cs](../../launcher/app/Jobs.cs), 205 lines

Helper scripts, run with no window.

- [`HelperProcess.Quote(string a)`](../../launcher/app/Jobs.cs#L80): One argument as the command line takes it (quotes, and backslashes before a quote or the end doubled).
- [`HelperProcess.CommandLine(string script, IList<string> args)`](../../launcher/app/Jobs.cs#L95)
- [`HelperProcess.Start(string script, IList<string> args, string dir, IDictionary<string, string> env)`](../../launcher/app/Jobs.cs#L103): Throws when powershell.exe can't be started.
- [`HelperProcess.Read(StreamReader r, int stream)`](../../launcher/app/Jobs.cs#L133)
- [`HelperProcess.Post(int s, int k, string t)`](../../launcher/app/Jobs.cs#L161)
- [`HelperProcess.Take()`](../../launcher/app/Jobs.cs#L163)
- [`HelperProcess.Stop()`](../../launcher/app/Jobs.cs#L186): Ends the script and everything it started.
- [`HelperProcess.Close()`](../../launcher/app/Jobs.cs#L198)

## KeyBinds.cs

[launcher/app/KeyBinds.cs](../../launcher/app/KeyBinds.cs), 244 lines

PS3\_KEYS: which key does what.

Settings: `GT5_AUTOPILOT_KEY`, `GT5_FREECAM_KEY`, `GT5_HUD_KEY`, `GT5_MENU_KEY`, `GT5_MUSIC_NEXT_KEY`, `GT5_MUSIC_PREV_KEY`, `GT5_RADAR_KEY`, `GT5_REWIND_KEY`, `GT5_SHOT_KEY`, `GT5_SPOTTER_KEY`, `PS3_KEYS`

- [`KeyBinds.MakeKnown()`](../../launcher/app/KeyBinds.cs#L47)
- [`KeyBinds.Canon(string name)`](../../launcher/app/KeyBinds.cs#L58): A key name in the game's spelling, or null for one it doesn't know (and Esc, the quit key).
- [`KeyBinds.FromKey(int vk, long lParam)`](../../launcher/app/KeyBinds.cs#L65): The name of a key pressed in the launcher (a WM\_KEYDOWN/WM\_SYSKEYDOWN), or null.
- [`KeyBinds.Pretty(string k)`](../../launcher/app/KeyBinds.cs#L79)
- [`KeyBinds.Default(string b)`](../../launcher/app/KeyBinds.cs#L97)
- [`KeyBinds.Defaults()`](../../launcher/app/KeyBinds.cs#L105)
- [`KeyBinds.Parse(string s)`](../../launcher/app/KeyBinds.cs#L112)
- [`KeyBinds.Format(Dictionary<string, List<string>> map)`](../../launcher/app/KeyBinds.cs#L138)
- [`KeySet.KeySet(Settings s, Action save)`](../../launcher/app/KeyBinds.cs#L167)
- [`KeySet.Read()`](../../launcher/app/KeyBinds.cs#L168)
- [`KeySet.OwnRow(string id)`](../../launcher/app/KeyBinds.cs#L169)
- [`KeySet.Key(string[] row)`](../../launcher/app/KeyBinds.cs#L171)
- [`KeySet.Nothing(string[] row)`](../../launcher/app/KeyBinds.cs#L178)
- [`KeySet.Of(string id)`](../../launcher/app/KeyBinds.cs#L181): The keys of one button or function, by the names a player reads.
- [`KeySet.Takes(string id)`](../../launcher/app/KeyBinds.cs#L190): several keys, and a mouse button
- [`KeySet.Full(string id)`](../../launcher/app/KeyBinds.cs#L191)
- [`KeySet.Changed(string id)`](../../launcher/app/KeyBinds.cs#L192)
- [`KeySet.Same(List<string> a, List<string> b)`](../../launcher/app/KeyBinds.cs#L198)
- [`KeySet.Take(string id, string k, bool add)`](../../launcher/app/KeyBinds.cs#L201): The key k for id; add: next to the ones there. False: that key can't be used there.
- [`KeySet.CanClear(string id)`](../../launcher/app/KeyBinds.cs#L224)
- [`KeySet.Clear(string id)`](../../launcher/app/KeyBinds.cs#L225)
- [`KeySet.Default(string id)`](../../launcher/app/KeyBinds.cs#L232): The key it comes with, which leaves the place it has now.
- [`KeySet.Reset()`](../../launcher/app/KeyBinds.cs#L240)
- [`KeySet.Write()`](../../launcher/app/KeyBinds.cs#L241)

## Lan.cs

[launcher/app/Lan.cs](../../launcher/app/Lan.cs), 97 lines

LAN play: this PC races others on one network, in the Master Mod's LAN Battle. play.bat turns GT5\_LAN, GT5\_LAN\_IP, GT5\_LAN\_PEERS and GT5\_LAN\_ID into the game's network settings; the game tells players apart by that id alone.

Settings: `GT5_LAN`, `GT5_LAN_ID`, `GT5_LAN_IP`, `PS3_USER_NAME`

- [`Lan.Lan(Hub a)`](../../launcher/app/Lan.cs#L15)
- [`Lan.Ready()`](../../launcher/app/Lan.cs#L18)
- [`Lan.Addresses()`](../../launcher/app/Lan.cs#L39): This PC's networks: every adapter that is up, with its IPv4 addresses (not loopback, not the 169.254 ones Windows gives itself when nothing answered). The screenshot pages show an example address instead of this PC's.
- [`Lan.Prepare()`](../../launcher/app/Lan.cs#L66): Before Play with LAN play on: an address when none is chosen yet (the first network), and the player's id on the network (GT5\_LAN\_ID, play.bat's PS3\_NP\_ONLINE\_ID)
- [`Lan.Id(string userName, string num)`](../../launcher/app/Lan.cs#L85): The id on the network: the player name in the letters an id may have, then "-" and a number that differs per PC (the address's last number on a LAN, the player number in an online party), 16 characters at most.

## LapCompare.cs

[launcher/app/LapCompare.cs](../../launcher/app/LapCompare.cs), 371 lines

Lap comparison: two laps of a track over each other. The game keeps them (GT5\_LAP\_LINES, GT5\\src\\gt5\_lapline.cpp), GT5\\scripts\\lap\_lines.py says which there are. They are set against each other place by place: where was the other lap when it came by here?

Settings: `GT5_LAP_LINES`, `GT5_UNIT_SPEED`, `PS3_LANG`

- [`LapFile.LapFile(int n)`](../../launcher/app/LapCompare.cs#L19)
- [`LapFile.Read(string file)`](../../launcher/app/LapCompare.cs#L20)
- [`LapPair.Of(double[] v, double at)`](../../launcher/app/LapCompare.cs#L47)
- [`LapPair.LapPair(LapFile a, LapFile b)`](../../launcher/app/LapCompare.cs#L48)
- [`LapView.LapView()`](../../launcher/app/LapCompare.cs#L90)
- [`LapView.Fixed(Color c)`](../../launcher/app/LapCompare.cs#L91)
- [`LapView.On(NavKey k)`](../../launcher/app/LapCompare.cs#L93)
- [`LapView.Look()`](../../launcher/app/LapCompare.cs#L99)
- [`LapView.OnMouseMove(MouseEventArgs e)`](../../launcher/app/LapCompare.cs#L100)
- [`LapView.OnMouseLeave(MouseEventArgs e)`](../../launcher/app/LapCompare.cs#L112)
- [`LapView.Words(string s, double size, Brush b, bool bold)`](../../launcher/app/LapCompare.cs#L115)
- [`LapView.Put(DrawingContext g, string s, double size, Brush b, double x, double y, double where, ...)`](../../launcher/app/LapCompare.cs#L122): x: the left edge (0), the middle (0.5) or the right one (1) of the words.
- [`LapView.Of(Brush b, double w)`](../../launcher/app/LapCompare.cs#L123)
- [`LapView.Curve(int n, Func<int, Point> at)`](../../launcher/app/LapCompare.cs#L124)
- [`LapView.Sign(double s)`](../../launcher/app/LapCompare.cs#L128)
- [`LapView.Of(double gain)`](../../launcher/app/LapCompare.cs#L129)
- [`LapView.OnRender(DrawingContext g)`](../../launcher/app/LapCompare.cs#L131)
- [`LapView.PointAt(double metres)`](../../launcher/app/LapCompare.cs#L218)
- [`LapView.Now(LapFile l, double at, double vs)`](../../launcher/app/LapCompare.cs#L219)
- [`LapView.Area(int n, Func<double, double> X, Func<int, double> y, double zero)`](../../launcher/app/LapCompare.cs#L220)
- [`DropStop.DropStop(Drop d, string say)`](../../launcher/app/LapCompare.cs#L232)
- [`DropStop.On(NavKey k)`](../../launcher/app/LapCompare.cs#L233)
- [`LapCompare.Open(Shell s)`](../../launcher/app/LapCompare.cs#L243)
- [`LapCompare.List(string show)`](../../launcher/app/LapCompare.cs#L251): show: the track to begin with (its number), "": the one driven last.
- [`LapCompare.Line(Answer a)`](../../launcher/app/LapCompare.cs#L255)
- [`LapCompare.Stand(List<Dictionary<string, object>> l, string show)`](../../launcher/app/LapCompare.cs#L258)
- [`LapCompare.First()`](../../launcher/app/LapCompare.cs#L265): The lap driven last against the best of the others.
- [`LapCompare.Num(Dictionary<string, object> d, string k)`](../../launcher/app/LapCompare.cs#L272)
- [`LapCompare.Time(double ms)`](../../launcher/app/LapCompare.cs#L273)
- [`LapCompare.Name(Dictionary<string, object> x)`](../../launcher/app/LapCompare.cs#L274)
- [`LapCompare.Fill(int stop)`](../../launcher/app/LapCompare.cs#L284): stop: which place the keys are on afterwards.
- [`LapCompare.Head(Grid top, int column, string word, Brush dot, List<string> names, int at, Action<int> pick)`](../../launcher/app/LapCompare.cs#L319)
- [`LapCompare.More()`](../../launcher/app/LapCompare.cs#L327)
- [`LapCompare.Add()`](../../launcher/app/LapCompare.cs#L331)
- [`LapCompare.Share()`](../../launcher/app/LapCompare.cs#L336)
- [`LapCompare.Made(double corners, double off, int brakes)`](../../launcher/app/LapCompare.cs#L343): For the pictures: two laps nobody drove, on a track there isn't.
- [`LapCompare.Show(Shell s, Action<string> shot)`](../../launcher/app/LapCompare.cs#L356)

## League.cs

[launcher/app/League.cs](../../launcher/app/League.cs), 476 lines

Ranked races (league\\src\\worker.js is the service): who this player is, what is on today, the way into the room of a race, and the result. Who: a key made on this PC when the player signs up (GT5\\league\\me.key). Every call that changes something is signed with it; there is no account, no password and no address. Whoever has the file is the driver. The way in: from the player's word on (Go) this asks the service every few seconds what to do: open a room (a party that is in no list), join one, or wait. The settings of the race go to GT5\\league\\race.txt, and the game starts (src\\gt5\_league.cpp takes it from there). The result: the game writes GT5\\league\\out\\\*.json; it is signed and sent from here, again and again until the service has it.

Settings: `PS3_USER_NAME`

- [`League.League(Hub a)`](../../launcher/app/League.cs#L37)
- [`League.File1(string n)`](../../launcher/app/League.cs#L45)
- [`League.Read(string s)`](../../launcher/app/League.cs#L46)
- [`League.Json(object o)`](../../launcher/app/League.cs#L47)
- [`League.Long(Dictionary<string, object> d, string k)`](../../launcher/app/League.cs#L48)
- [`League.Num(Dictionary<string, object> d, string k)`](../../launcher/app/League.cs#L49)
- [`League.Here()`](../../launcher/app/League.cs#L53)
- [`League.Local(long ms)`](../../launcher/app/League.cs#L55)
- [`League.Key(bool make)`](../../launcher/app/League.cs#L61): make: the player signs up. Nothing else ever makes a driver.
- [`League.Hex(byte[] b)`](../../launcher/app/League.cs#L86)
- [`League.Exec(string method, string path, byte[] body, bool sign, IDictionary<string, string> more)`](../../launcher/app/League.cs#L90)
- [`League.Once(string method, string path, byte[] body, bool sign, IDictionary<string, string> more)`](../../launcher/app/League.cs#L99)
- [`League.Call(string method, string path, byte[] body, bool sign, IDictionary<string, string> more, ...)`](../../launcher/app/League.cs#L131): done on the window's thread: the status (0: not reached) and the answer.
- [`League.Get(string path, Action<int, Dictionary<string, object>> done)`](../../launcher/app/League.cs#L141)
- [`League.Post(string path, Dictionary<string, object> body, Action<int, Dictionary<string, object>> done)`](../../launcher/app/League.cs#L142)
- [`League.Look(string path, Action<int, Dictionary<string, object>> done)`](../../launcher/app/League.cs#L148)
- [`League.Do(string path, Dictionary<string, object> body, Action<Dictionary<string, object>> ok)`](../../launcher/app/League.cs#L154): The same with the line about what went wrong already said.
- [`League.Why(int status, Dictionary<string, object> d)`](../../launcher/app/League.cs#L155)
- [`League.Ask(bool now)`](../../launcher/app/League.cs#L171)
- [`League.AskMe()`](../../launcher/app/League.cs#L185)
- [`League.Entered(string race)`](../../launcher/app/League.cs#L197)
- [`League.In(Dictionary<string, object> race)`](../../launcher/app/League.cs#L199): How many of them this player can meet: only the same version of the game comes together.
- [`League.Part()`](../../launcher/app/League.cs#L202): Where the player lives, by the clock: people near each other come into one room when there are enough.
- [`League.Sign(Action then)`](../../launcher/app/League.cs#L215): The driver, made or brought up to date with the name and the choice whether to show it. then: once the service knows them.
- [`League.Forget(Action then)`](../../launcher/app/League.cs#L223): Everything about the driver, here as well: nothing of it may go out later and nothing makes a new one.
- [`League.Enter(string race, Action<string> then)`](../../launcher/app/League.cs#L234)
- [`League.Leave(string race)`](../../launcher/app/League.cs#L247)
- [`League.Go(string race)`](../../launcher/app/League.cs#L251): The player is there and wants to drive: from here on everything goes by itself.
- [`League.Stop()`](../../launcher/app/League.cs#L259): Out again: the party of the race as well. The game goes on for whoever plays.
- [`League.Until(Dictionary<string, object> r)`](../../launcher/app/League.cs#L271): When a race is over for certain: the service waits for nothing any more.
- [`League.Step()`](../../launcher/app/League.cs#L272)
- [`League.Write()`](../../launcher/app/League.cs#L318): The race for the game (gt5\_league.h: read\_race).
- [`League.Begin()`](../../launcher/app/League.cs#L332)
- [`League.Run()`](../../launcher/app/League.cs#L338)
- [`League.Tick()`](../../launcher/app/League.cs#L345)
- [`League.Soon()`](../../launcher/app/League.cs#L362): Out of sight it asks rarely, unless a race of this player is near (it may have been called off, or moved).
- [`League.Come(string id)`](../../launcher/app/League.cs#L364): To the race, out of another party first.
- [`League.Send()`](../../launcher/app/League.cs#L377)
- [`League.Away(string f)`](../../launcher/app/League.cs#L399): Kept for a while: a question about a result can be looked up.
- [`League.Follow(string race, int n)`](../../launcher/app/League.cs#L409): Sent: the others' reports come in within a few minutes.
- [`League.End()`](../../launcher/app/League.cs#L419): The party of the race ends once nobody of it is in the game's room any more.
- [`League.Lap(string file, Action<int, Dictionary<string, object>> done)`](../../launcher/app/League.cs#L423): A ghost file for the world's list. The file says which track and car it is.
- [`League.Ghost(string id, Action<string> done)`](../../launcher/app/League.cs#L428)
- [`League.Say()`](../../launcher/app/League.cs#L438)
- [`League.Wait(bool on)`](../../launcher/app/League.cs#L439)
- [`League.LastRace()`](../../launcher/app/League.cs#L440)
- [`League.Listed(string t)`](../../launcher/app/League.cs#L461)
- [`League.List(string label, long number)`](../../launcher/app/League.cs#L463): The list of a lap: its track's label, or the number where there is none or the label has two.
- [`League.Both(string t)`](../../launcher/app/League.cs#L465): The ones that are driven the other way round too.
- [`League.Track(string t)`](../../launcher/app/League.cs#L466)
- [`League.Tyre(int n)`](../../launcher/app/League.cs#L473)

## LeagueLook.cs

[launcher/app/LeagueLook.cs](../../launcher/app/LeagueLook.cs), 117 lines

What the pages of the races are made of: a line of a table with its columns, the letters for rating and safety, and how times are said.

- [`TRow.TRow(string say, double[] w, bool own, bool withDots, params FrameworkElement[] cells)`](../../launcher/app/LeagueLook.cs#L17): w: the columns' widths, 0 takes what is left. own: the player's own line.
- [`TRow.Columns(double[] w, bool withDots)`](../../launcher/app/LeagueLook.cs#L24)
- [`TRow.Heads(double[] w, bool withDots, params string[] names)`](../../launcher/app/LeagueLook.cs#L30): The names of the columns above them; one that begins with "\<" stands at the left.
- [`TRow.With(Func<IList<Entry>> menu)`](../../launcher/app/LeagueLook.cs#L39)
- [`TRow.Does(Action a)`](../../launcher/app/LeagueLook.cs#L40)
- [`TRow.Look()`](../../launcher/app/LeagueLook.cs#L41)
- [`TRow.Open()`](../../launcher/app/LeagueLook.cs#L42)
- [`TRow.On(NavKey k)`](../../launcher/app/LeagueLook.cs#L47)
- [`TRow.OnMouseRightButtonUp(MouseButtonEventArgs e)`](../../launcher/app/LeagueLook.cs#L48)
- [`Lg.Fix(int c)`](../../launcher/app/LeagueLook.cs#L54)
- [`Lg.Badge(string letter, int n)`](../../launcher/app/LeagueLook.cs#L58): The letter on its own colour, the number behind it. Nobody has a letter before the third race.
- [`Lg.Rating(Dictionary<string, object> d)`](../../launcher/app/LeagueLook.cs#L67)
- [`Lg.Safety(Dictionary<string, object> d)`](../../launcher/app/LeagueLook.cs#L68)
- [`Lg.Change(double d, double size)`](../../launcher/app/LeagueLook.cs#L70): What a race changed: "+12", "−3".
- [`Lg.N(string s, bool dim)`](../../launcher/app/LeagueLook.cs#L75)
- [`Lg.L(string s, bool bold)`](../../launcher/app/LeagueLook.cs#L76)
- [`Lg.Place(int n)`](../../launcher/app/LeagueLook.cs#L77)
- [`Lg.Who(string name, bool own)`](../../launcher/app/LeagueLook.cs#L82): The face (a letter) and the name.
- [`Lg.Gap(long ms)`](../../launcher/app/LeagueLook.cs#L87)
- [`Lg.When(League g, long at)`](../../launcher/app/LeagueLook.cs#L95): "18:00", "Tomorrow 01:00", "Friday 21:00", "12 January 21:00".
- [`Lg.Weekday(DateTime d)`](../../launcher/app/LeagueLook.cs#L100)
- [`Lg.Cap(string s)`](../../launcher/app/LeagueLook.cs#L101)
- [`Lg.In(long ms)`](../../launcher/app/LeagueLook.cs#L102)
- [`Lg.Clock(long ms)`](../../launcher/app/LeagueLook.cs#L107)
- [`Lg.Rules(Dictionary<string, object> r)`](../../launcher/app/LeagueLook.cs#L109): "500 PP · Sports soft · 5 laps · Rolling start".
- [`Lg.Pp(string cls)`](../../launcher/app/LeagueLook.cs#L113)
- [`Lg.Nth(int n)`](../../launcher/app/LeagueLook.cs#L114)

## LeagueSheets.cs

[launcher/app/LeagueSheets.cs](../../launcher/app/LeagueSheets.cs), 218 lines

The windows of the races: a result, the drivers in the order of their rating or of the season's points, and what the stewards look at.

- [`LeagueSheets.Rows1()`](../../launcher/app/LeagueSheets.cs#L16)
- [`LeagueSheets.Say(Grid at, string text)`](../../launcher/app/LeagueSheets.cs#L17)
- [`LeagueSheets.Result(Shell s, string race, string k)`](../../launcher/app/LeagueSheets.cs#L20)
- [`LeagueSheets.Broken(string why)`](../../launcher/app/LeagueSheets.cs#L36)
- [`LeagueSheets.Shown(Shell s, Dictionary<string, object> d, Action again)`](../../launcher/app/LeagueSheets.cs#L44)
- [`LeagueSheets.Name(Shell s, string id, string name)`](../../launcher/app/LeagueSheets.cs#L96): "A name that hurts": three who say so, and it is a number until somebody has looked.
- [`LeagueSheets.Ratings(Shell s)`](../../launcher/app/LeagueSheets.cs#L102)
- [`LeagueSheets.Stewards(Shell s)`](../../launcher/app/LeagueSheets.cs#L135): One contact after the other, from above, without names: who caused it?
- [`ClipView.Fix(int c)`](../../launcher/app/LeagueSheets.cs#L171)
- [`ClipView.ClipView(string clip)`](../../launcher/app/LeagueSheets.cs#L173)
- [`ClipView.Start()`](../../launcher/app/LeagueSheets.cs#L180)
- [`ClipView.Stop()`](../../launcher/app/LeagueSheets.cs#L181)
- [`ClipView.S16(int o)`](../../launcher/app/LeagueSheets.cs#L182)
- [`ClipView.P(int i, int c)`](../../launcher/app/LeagueSheets.cs#L183)
- [`ClipView.Look1.Look1(ClipView v)`](../../launcher/app/LeagueSheets.cs#L186)
- [`ClipView.Look1.OnRender(DrawingContext g)`](../../launcher/app/LeagueSheets.cs#L187)
- [`ClipView.Look1.Text(DrawingContext g, string s, double x, double y, Brush b)`](../../launcher/app/LeagueSheets.cs#L209)

## LicenceMaker.cs

[launcher/app/LicenceMaker.cs](../../launcher/app/LicenceMaker.cs), 245 lines

The licence maker: up to eight tests of one's own, each with a car, a track and a time or a place for gold, silver and bronze; to drive, to keep and to share. GT5\\scripts\\career\_licence.py keeps them, takes the times from who drives them and puts them into the game.

- [`Coin.Fill(int c)`](../../launcher/app/LicenceMaker.cs#L20)
- [`Coin.Coin(string medal, double size)`](../../launcher/app/LicenceMaker.cs#L21)
- [`Coin.OnRender(DrawingContext dc)`](../../launcher/app/LicenceMaker.cs#L22)
- [`LicenceMaker.N(int n)`](../../launcher/app/LicenceMaker.cs#L38)
- [`LicenceMaker.PaperOf(Dictionary<string, object> c)`](../../launcher/app/LicenceMaker.cs#L39)
- [`LicenceMaker.Clock(int ms)`](../../launcher/app/LicenceMaker.cs#L40)
- [`LicenceMaker.Timed(Dictionary<string, object> t)`](../../launcher/app/LicenceMaker.cs#L41)
- [`LicenceMaker.Worth(Dictionary<string, object> t, int v)`](../../launcher/app/LicenceMaker.cs#L42)
- [`LicenceMaker.Files(Hub A)`](../../launcher/app/LicenceMaker.cs#L43)
- [`LicenceMaker.Show(Shell s, Action<string> shot)`](../../launcher/app/LicenceMaker.cs#L45)
- [`LicenceMaker.Open(Shell s)`](../../launcher/app/LicenceMaker.cs#L51)
- [`LicenceMaker.Large(Shell s, StackPanel p, Dictionary<string, object> c, Action<Answer> show)`](../../launcher/app/LicenceMaker.cs#L69)
- [`LicenceMaker.Ways(Shell s, Dictionary<string, object> c, Action<Answer> show)`](../../launcher/app/LicenceMaker.cs#L84)
- [`LicenceMaker.Delete(Shell s, int id, string name, Action<Answer> show)`](../../launcher/app/LicenceMaker.cs#L92)
- [`LicenceMaker.How(Dictionary<string, object> t)`](../../launcher/app/LicenceMaker.cs#L94): "2 laps · Rain · From P6 · 4 s behind"
- [`LicenceMaker.Ticket(Hub A, Dictionary<string, object> t, int n)`](../../launcher/app/LicenceMaker.cs#L100): A test as a ticket: dark until it is passed, then on paper with its medal.
- [`LicenceMaker.List(Shell s, StackPanel p, Dictionary<string, object> r, int now, Action<Answer> show, ...)`](../../launcher/app/LicenceMaker.cs#L120)
- [`LicenceMaker.Card.Card(Shell s, Dictionary<string, object> c, bool chosen, bool idea, Action<Answer> show, ...)`](../../launcher/app/LicenceMaker.cs#L134)
- [`LicenceMaker.Card.Look()`](../../launcher/app/LicenceMaker.cs#L150)
- [`LicenceForm.Show(Shell s, Action<string> shot)`](../../launcher/app/LicenceMaker.cs#L162)
- [`LicenceForm.Open(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)`](../../launcher/app/LicenceMaker.cs#L167)
- [`LicenceForm.LicenceForm(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)`](../../launcher/app/LicenceMaker.cs#L168)
- [`LicenceForm.Begin()`](../../launcher/app/LicenceMaker.cs#L172)
- [`LicenceForm.TrackOf(string label)`](../../launcher/app/LicenceMaker.cs#L178)
- [`LicenceForm.TrackName(string label)`](../../launcher/app/LicenceMaker.cs#L179)
- [`LicenceForm.Parts(string at)`](../../launcher/app/LicenceMaker.cs#L180)
- [`LicenceForm.Wet(string label)`](../../launcher/app/LicenceMaker.cs#L185)
- [`LicenceForm.Add()`](../../launcher/app/LicenceMaker.cs#L187): A new one goes on with the car of the one before it.
- [`LicenceForm.Fill(string at)`](../../launcher/app/LicenceMaker.cs#L195)
- [`LicenceForm.Choice(string[] names, int at, Action<int> pick)`](../../launcher/app/LicenceMaker.cs#L196)
- [`LicenceForm.Switch(Dictionary<string, object> o, string key, Action then)`](../../launcher/app/LicenceMaker.cs#L197)
- [`LicenceForm.At(string[] of, string v, int usual)`](../../launcher/app/LicenceMaker.cs#L198)
- [`LicenceForm.Licence()`](../../launcher/app/LicenceMaker.cs#L200)
- [`LicenceForm.Same(Dictionary<string, object> t)`](../../launcher/app/LicenceMaker.cs#L209): What a test for a time is: its maker's time belongs to it only as long as nothing of this changes (career\_licence.py: sign).
- [`LicenceForm.Test(int k)`](../../launcher/app/LicenceMaker.cs#L210)
- [`LicenceForm.Keep()`](../../launcher/app/LicenceMaker.cs#L235)

## Live.cs

[launcher/app/Live.cs](../../launcher/app/Live.cs), 309 lines

What a mod does, shown on its card: a picture of a race at the left with the mod in it as it is set now, and what can be picked at the right. Of makes one (null: this mod has none), Fresh has it look at the settings again. Pictures and tests: nothing moves.

Settings: `GT5_SHOT_DIR`

- [`Live.Of(Page p, ModCard c, double width, Action changed)`](../../launcher/app/Live.cs#L19): changed: called after a pick of its own, as after one in the rows below it.
- [`Live.Covers(string id, string key)`](../../launcher/app/Live.cs#L25): Is this setting one that the view has itself? Its row says nothing new then.
- [`Live.Fresh(FrameworkElement e)`](../../launcher/app/Live.cs#L26)
- [`Live.Make(Page p, string id)`](../../launcher/app/Live.cs#L28)
- [`Live.Show(Shell s, Page p, Action<string> shot)`](../../launcher/app/Live.cs#L51): For the pictures (Shots.cs): some of them with something picked.
- [`LiveView.Start(Page p, double width, Action changed)`](../../launcher/app/Live.cs#L79)
- [`LiveView.Put(FrameworkElement stage, FrameworkElement side)`](../../launcher/app/Live.cs#L86)
- [`LiveView.Set(string key, string value)`](../../launcher/app/Live.cs#L94): A setting picked here.
- [`LiveView.Peek(string key, string value, bool on)`](../../launcher/app/Live.cs#L96): What stands under the mouse or the keys is shown before it is picked.
- [`LiveView.Show()`](../../launcher/app/Live.cs#L97)
- [`LiveView.Set1(string key)`](../../launcher/app/Live.cs#L98)
- [`LiveView.Now(string key)`](../../launcher/app/Live.cs#L99)
- [`LiveView.Each(int row)`](../../launcher/app/Live.cs#L101): The width of one of so many tiles beside each other.
- [`LiveView.ValueName(string key, string value)`](../../launcher/app/Live.cs#L102)
- [`Tile.Tile(string s, double w, double h, Brush b, Action a)`](../../launcher/app/Live.cs#L114)
- [`Tile.Look()`](../../launcher/app/Live.cs#L124)
- [`Scene.B(int rgb)`](../../launcher/app/Live.cs#L136)
- [`Scene.B(int rgb, double a)`](../../launcher/app/Live.cs#L137)
- [`Scene.Down(params object[] at)`](../../launcher/app/Live.cs#L138): colour, place, colour, place...
- [`Scene.Poly(params double[] p)`](../../launcher/app/Live.cs#L144)
- [`Scene.Of(string kind)`](../../launcher/app/Live.cs#L151): kind: "" a sunny race; "road" the same without the player's car; "bare" without any; "wet" with rain on the way.
- [`Scene.Near(string kind, double x, double y, double w, int wide)`](../../launcher/app/Live.cs#L159): A piece of it, w wide from x, y on, drawn anew that large.
- [`Scene.Mid(double t)`](../../launcher/app/Live.cs#L166): The road at a place t of its way from the horizon (0) to the picture's lower edge (1): a gentle bend to the left far away.
- [`Scene.Half(double t)`](../../launcher/app/Live.cs#L167)
- [`Scene.Y(double t)`](../../launcher/app/Live.cs#L168)
- [`Scene.Band(double from, double to, double t0, double t1)`](../../launcher/app/Live.cs#L169): from, to: in halves of the road's width, -1 its left edge
- [`Scene.Draw(DrawingContext dc, string kind)`](../../launcher/app/Live.cs#L181)
- [`Scene.Board(DrawingContext dc, double t0, double t1, double at, Brush b)`](../../launcher/app/Live.cs#L233)
- [`Scene.Car(DrawingContext dc, double x, double y, double k, int paint, bool wet, int own)`](../../launcher/app/Live.cs#L241): A car from behind, 100 wide at k = 1, on the ground at x, y.
- [`Scene.Own(Hub A)`](../../launcher/app/Live.cs#L268): The player's newest picture of the game (their screenshots), else null. Never in the launcher's own pictures.
- [`Scene.Game(Hub A)`](../../launcher/app/Live.cs#L287)
- [`Scene.Points(BitmapSource s, int w, int h)`](../../launcher/app/Live.cs#L300): Cut to 16:9 in the middle and made w x h, four bytes a point.
- [`Scene.Picture(byte[] b, int w, int h)`](../../launcher/app/Live.cs#L306)

## LiveDrive.cs

[launcher/app/LiveDrive.cs](../../launcher/app/LiveDrive.cs), 349 lines

The cards of head tracking, telemetry, rain, bumps and the autopilot (Live.cs). Two of them try things out without the game: the head tracker's own data turns the view here, and a made-up drive goes to the player's dashboard as the game would send it.

Settings: `GT5_AUTOPILOT_KEY`, `GT5_BUMPS`, `GT5_RAIN`, `GT5_TELEMETRY`, `GT5_TELEMETRY_ADDR`, `GT5_WET`, `PS3_HEADTRACK`, `PS3_HEADTRACK_PORT`

- [`LiveHead.Build()`](../../launcher/app/LiveDrive.cs#L23)
- [`LiveHead.Close()`](../../launcher/app/LiveDrive.cs#L30)
- [`LiveHead.Listen()`](../../launcher/app/LiveDrive.cs#L32): On this PC only (no question from the firewall), and never while the game is there: the port is its own then.
- [`LiveHead.Fresh()`](../../launcher/app/LiveDrive.cs#L47)
- [`LiveHead.Fill()`](../../launcher/app/LiveDrive.cs#L48)
- [`LiveHead.Line(string s)`](../../launcher/app/LiveDrive.cs#L60)
- [`HeadStage.HeadStage()`](../../launcher/app/LiveDrive.cs#L66)
- [`HeadStage.Take(double[] v)`](../../launcher/app/LiveDrive.cs#L67)
- [`HeadStage.Step()`](../../launcher/app/LiveDrive.cs#L68)
- [`HeadStage.Hold(double v, double most)`](../../launcher/app/LiveDrive.cs#L73)
- [`HeadStage.OnRender(DrawingContext dc)`](../../launcher/app/LiveDrive.cs#L74)
- [`HeadStage.Shape(DrawingContext dc, int from, int to, string path)`](../../launcher/app/LiveDrive.cs#L87)
- [`HeadStage.Inside(DrawingContext dc)`](../../launcher/app/LiveDrive.cs#L89): Sitting at the left: the roof, the two pillars, the doors, the dashboard with its dials, the wheel, the mirror.
- [`LiveData.Pick.Look()`](../../launcher/app/LiveDrive.cs#L115)
- [`LiveData.LiveData()`](../../launcher/app/LiveDrive.cs#L116)
- [`LiveData.Build()`](../../launcher/app/LiveDrive.cs#L117)
- [`LiveData.Where(string kind, out string ip, out int port)`](../../launcher/app/LiveDrive.cs#L131): Where it goes: what the setting says, else this PC and the format's own port.
- [`LiveData.Fresh()`](../../launcher/app/LiveDrive.cs#L136)
- [`LiveData.Press()`](../../launcher/app/LiveDrive.cs#L141)
- [`LiveData.Word(TryDrive r)`](../../launcher/app/LiveDrive.cs#L147)
- [`LiveData.End()`](../../launcher/app/LiveDrive.cs#L148)
- [`Drive.Kmh(double t)`](../../launcher/app/LiveDrive.cs#L155)
- [`Drive.At(double t)`](../../launcher/app/LiveDrive.cs#L156)
- [`TryDrive.TryDrive(string kind, string ip, int port)`](../../launcher/app/LiveDrive.cs#L169)
- [`TryDrive.Send()`](../../launcher/app/LiveDrive.cs#L175)
- [`TryDrive.Close()`](../../launcher/app/LiveDrive.cs#L192)
- [`TryDrive.F(byte[] b, int at, double v)`](../../launcher/app/LiveDrive.cs#L194)
- [`TryDrive.I(byte[] b, int at, uint v)`](../../launcher/app/LiveDrive.cs#L195)
- [`TryDrive.H(byte[] b, int at, int v)`](../../launcher/app/LiveDrive.cs#L196)
- [`TryDrive.Dirt(Drive d, double t)`](../../launcher/app/LiveDrive.cs#L197)
- [`TryDrive.Gauge(Drive d, double t)`](../../launcher/app/LiveDrive.cs#L202)
- [`TryDrive.Gt7(Drive d, int size, uint id, uint seed)`](../../launcher/app/LiveDrive.cs#L206)
- [`TryDrive.Turn(uint v, int n)`](../../launcher/app/LiveDrive.cs#L213)
- [`TryDrive.Seal(byte[] p, uint seed)`](../../launcher/app/LiveDrive.cs#L215): Salsa20, as the packet is encrypted (gt5\_gt7.h, seal).
- [`DashStage.DashStage()`](../../launcher/app/LiveDrive.cs#L227)
- [`DashStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveDrive.cs#L228)
- [`LiveRain.Build()`](../../launcher/app/LiveDrive.cs#L244)
- [`LiveRain.Fresh()`](../../launcher/app/LiveDrive.cs#L250)
- [`RainStage.RainStage()`](../../launcher/app/LiveDrive.cs#L256)
- [`RainStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveDrive.cs#L257)
- [`RainStage.Water(DrawingContext dc, double a)`](../../launcher/app/LiveDrive.cs#L260)
- [`RainStage.Paint(DrawingContext dc, double t, double much, double big)`](../../launcher/app/LiveDrive.cs#L269): Each drop comes, runs down a little and goes; what is behind it stands in it upside down.
- [`LiveBumps.Build()`](../../launcher/app/LiveDrive.cs#L285)
- [`LiveBumps.Fresh()`](../../launcher/app/LiveDrive.cs#L291)
- [`BumpStage.BumpStage()`](../../launcher/app/LiveDrive.cs#L296)
- [`BumpStage.Of(string v)`](../../launcher/app/LiveDrive.cs#L297)
- [`BumpStage.Kerb(double t)`](../../launcher/app/LiveDrive.cs#L299): Every six seconds: a kerb, a gear change, a hit. How much of each there is at the time t, 0..1.
- [`BumpStage.Shift(double t)`](../../launcher/app/LiveDrive.cs#L300)
- [`BumpStage.Hit(double t)`](../../launcher/app/LiveDrive.cs#L301)
- [`BumpStage.Feel(double t, double k)`](../../launcher/app/LiveDrive.cs#L303): As gt5\_bumps.h adds it; what the game sends itself below that.
- [`BumpStage.Trace(DrawingContext dc, double t, double k, double x0, double x1, double mid, int ink, ...)`](../../launcher/app/LiveDrive.cs#L304)
- [`BumpStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveDrive.cs#L309)
- [`LiveAuto.Build()`](../../launcher/app/LiveDrive.cs#L327)
- [`LiveAuto.Fresh()`](../../launcher/app/LiveDrive.cs#L328)
- [`AutoStage.AutoStage()`](../../launcher/app/LiveDrive.cs#L338)
- [`AutoStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveDrive.cs#L339)

## LiveHd.cs

[launcher/app/LiveHd.cs](../../launcher/app/LiveHd.cs), 123 lines

The card of the HD textures (Live.cs): the player's own textures before and after, and the three steps to them - collect while driving, make, use. The pictures come from GT5TexPack (sample), into GT5\\scratch\\hd\_sample; without a texture yet a drawing stands there.

Settings: `GT5_TEXPACK_UPSCALER`, `PS3_TEX_DUMP`

- [`LiveHd.Build()`](../../launcher/app/LiveHd.cs#L26)
- [`LiveHd.Arrow(string path, int by)`](../../launcher/app/LiveHd.cs#L36)
- [`LiveHd.Picture()`](../../launcher/app/LiveHd.cs#L41)
- [`LiveHd.Example()`](../../launcher/app/LiveHd.cs#L48): Nothing saved yet: a piece of the drawn race, small and made larger, and as sharp as it can be.
- [`LiveHd.Fresh()`](../../launcher/app/LiveHd.cs#L53)
- [`LiveHd.Count()`](../../launcher/app/LiveHd.cs#L55)
- [`LiveHd.Of(string gt5, string only, bool game, List<KeyValuePair<string, bool>> packs)`](../../launcher/app/LiveHd.cs#L61)
- [`LiveHd.Fill()`](../../launcher/app/LiveHd.cs#L70)
- [`LiveHd.N(int n)`](../../launcher/app/LiveHd.cs#L81)
- [`LiveHd.Step(int n, FrameworkElement what, string below, bool next)`](../../launcher/app/LiveHd.cs#L82)
- [`LiveHd.Make()`](../../launcher/app/LiveHd.cs#L85): With what was picked in the mod's window the last time.
- [`LiveHd.Samples(State s)`](../../launcher/app/LiveHd.cs#L93)
- [`LiveHd.Show2(string dir)`](../../launcher/app/LiveHd.cs#L110)
- [`LiveHd.Load(string f)`](../../launcher/app/LiveHd.cs#L120)

## LiveHud.cs

[launcher/app/LiveHud.cs](../../launcher/app/LiveHud.cs), 434 lines

The race display's own parts on a race that goes on: the radar, the spotter's lights, the engineer's card, the extra boxes, the drift score. Drawn as the game draws them (GT5/src/menu: gt5\_menu\_ui.cpp, gt5\_spotter\_ui.h, gt5\_drift\_ui.cpp), twice as large.

Settings: `GT5_ENGINEER`, `GT5_ENGINEER_VOICE`, `GT5_HUD_DELTA`, `GT5_HUD_FUEL`, `GT5_HUD_INPUTS`, `GT5_HUD_METER`, `GT5_HUD_NAMES`, `GT5_HUD_OVERTAKE`, `GT5_HUD_RADAR`, `GT5_HUD_RADAR_POS`, `GT5_HUD_RADAR_RANGE`, `GT5_HUD_RADAR_SIZE`, `GT5_HUD_RADAR_STYLE`, `GT5_HUD_RADAR_X`, `GT5_HUD_RADAR_Y`, `GT5_HUD_SECTORS`, `GT5_SPOTTER`, `GT5_SPOTTER_VOLUME`, `GT5_VOICE`

- [`Moving.Moving()`](../../launcher/app/LiveHud.cs#L19)
- [`Moving.OnRender(DrawingContext dc)`](../../launcher/app/LiveHud.cs#L27)
- [`Moving.Ink(int rgb, double a)`](../../launcher/app/LiveHud.cs#L35)
- [`Moving.Ink(Color c, double a)`](../../launcher/app/LiveHud.cs#L36)
- [`Moving.Unit(double v)`](../../launcher/app/LiveHud.cs#L37)
- [`Moving.Soft(double v)`](../../launcher/app/LiveHud.cs#L38)
- [`Moving.Mix(Color a, Color b, double u)`](../../launcher/app/LiveHud.cs#L39)
- [`Moving.Words(string s, double size, Brush b, bool bold, double most)`](../../launcher/app/LiveHud.cs#L40)
- [`Moving.Say(DrawingContext dc, string s, double size, Brush b, double x, double y, double where, ...)`](../../launcher/app/LiveHud.cs#L48): where: 0 x is the left edge, 0.5 the middle, 1 the right one. Returns the width.
- [`Moving.Arc(DrawingContext dc, Point c, double r, double a, double b, Brush ink, double wide)`](../../launcher/app/LiveHud.cs#L50): Part of a ring, clockwise from the angle a to b (radians, 0 at the right).
- [`Moving.Box(DrawingContext dc, double x, double y, double w, double h, double a)`](../../launcher/app/LiveHud.cs#L56)
- [`Other.Other(double a, double r, int p)`](../../launcher/app/LiveHud.cs#L59)
- [`Racers.At(double t, bool few)`](../../launcher/app/LiveHud.cs#L65)
- [`Racers.Close(Other o)`](../../launcher/app/LiveHud.cs#L72): 1: about to touch, 0 or less: not close (gt5\_menu\_ui.cpp: radar\_close).
- [`Racers.Draw(DrawingContext dc, List<Other> cars, bool wet)`](../../launcher/app/LiveHud.cs#L74): The cars as the player's camera sees them, six metres behind their own.
- [`Racers.Unit(double v)`](../../launcher/app/LiveHud.cs#L86)
- [`Racers.Own(DrawingContext dc, bool wet)`](../../launcher/app/LiveHud.cs#L87)
- [`RadarPicture.Heat(double n)`](../../launcher/app/LiveHud.cs#L93)
- [`RadarPicture.Round(Color a, double a0, Color b, double b1, double at)`](../../launcher/app/LiveHud.cs#L94)
- [`RadarPicture.Draw(DrawingContext dc, Point c, double R, double range, string look, List<Other> cars)`](../../launcher/app/LiveHud.cs#L96): cars: with how far the radar looks in metres; look: "", cross, minimal.
- [`RadarPicture.Car(DrawingContext dc, double x, double y, double hl, double hw, Color c, bool glass)`](../../launcher/app/LiveHud.cs#L135)
- [`LiveHud.LiveHud(string id)`](../../launcher/app/LiveHud.cs#L148)
- [`LiveHud.Get(string key)`](../../launcher/app/LiveHud.cs#L155)
- [`LiveHud.Build()`](../../launcher/app/LiveHud.cs#L159)
- [`LiveHud.Head(Panel to, string key)`](../../launcher/app/LiveHud.cs#L207)
- [`LiveHud.Tiles(Panel to, string key, string[] all, int row, double tall, Func<string, ImageSource> pic)`](../../launcher/app/LiveHud.cs#L208)
- [`LiveHud.Pick(string key, string v)`](../../launcher/app/LiveHud.cs#L219): A look picked for something that is off switches it on.
- [`LiveHud.Fresh()`](../../launcher/app/LiveHud.cs#L225)
- [`LiveHud.Show()`](../../launcher/app/LiveHud.cs#L233): Shown before it is picked: from a moment on where there is something to see.
- [`LiveHud.VoiceRow(Panel to)`](../../launcher/app/LiveHud.cs#L236)
- [`LiveHud.FillVoices()`](../../launcher/app/LiveHud.cs#L237)
- [`LiveHud.Hear(string s, double side)`](../../launcher/app/LiveHud.cs#L252)
- [`LiveHud.Best()`](../../launcher/app/LiveHud.cs#L256)
- [`LiveHud.Runs(string[][] l)`](../../launcher/app/LiveHud.cs#L267)
- [`LiveHud.Speaker(DrawingContext dc, double x, double y, double k, Brush b)`](../../launcher/app/LiveHud.cs#L278)
- [`LiveHud.CallPicture(DrawingContext dc, string v)`](../../launcher/app/LiveHud.cs#L283)
- [`Pictures.Of(double w, double h, Action<DrawingContext> draw)`](../../launcher/app/LiveHud.cs#L296)
- [`Flip.Flip(string s, Action<bool> turned)`](../../launcher/app/LiveHud.cs#L303)
- [`Flip.Look()`](../../launcher/app/LiveHud.cs#L311)
- [`Said1.Said1(string s, bool act, Action a)`](../../launcher/app/LiveHud.cs#L318)
- [`Said1.Look()`](../../launcher/app/LiveHud.cs#L323)
- [`HudStage.HudStage(LiveHud o)`](../../launcher/app/LiveHud.cs#L329)
- [`HudStage.Num(string key, double none)`](../../launcher/app/LiveHud.cs#L330)
- [`HudStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveHud.cs#L331)
- [`HudStage.Radar(DrawingContext dc, List<Other> cars)`](../../launcher/app/LiveHud.cs#L339)
- [`HudStage.Calls(DrawingContext dc, List<Other> cars)`](../../launcher/app/LiveHud.cs#L347)
- [`HudStage.Card(DrawingContext dc, double t)`](../../launcher/app/LiveHud.cs#L366)
- [`HudStage.Boxes(DrawingContext dc, double t)`](../../launcher/app/LiveHud.cs#L379)
- [`HudStage.Drift(DrawingContext dc, double t)`](../../launcher/app/LiveHud.cs#L415): A run of three drifts, right, left, right, then it is banked; ten seconds.

## LiveLooks.cs

[launcher/app/LiveLooks.cs](../../launcher/app/LiveLooks.cs), 216 lines

The colour looks and the menus' styles on a picture: the player's newest one of the game, or the drawn race.

Settings: `GT5_LOOK`, `GT5_LOOK_BRIGHT`, `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`, `GT5_LOOK_WARM`, `GT5_MENU_STYLE`

- [`Grade.G(string n, float curve, float black, float white, float l0, float l1, float l2, float h0, ...)`](../../launcher/app/LiveLooks.cs#L18)
- [`Grade.Of(string name)`](../../launcher/app/LiveLooks.cs#L37)
- [`Grade.Unit(float v)`](../../launcher/app/LiveLooks.cs#L38)
- [`Grade.Colour(float r, float g, float b, float[] o)`](../../launcher/app/LiveLooks.cs#L39)
- [`Sliders.Of(Settings s)`](../../launcher/app/LiveLooks.cs#L55)
- [`Sliders.Do(ref float r, ref float g, ref float b)`](../../launcher/app/LiveLooks.cs#L61)
- [`Sliders.One(float c, float l)`](../../launcher/app/LiveLooks.cs#L65)
- [`LiveLooks.Build()`](../../launcher/app/LiveLooks.cs#L73)
- [`LiveLooks.Fresh()`](../../launcher/app/LiveLooks.cs#L87)
- [`LiveLooks.Do(byte[] from, int w, int h, Grade g, Sliders s)`](../../launcher/app/LiveLooks.cs#L94): Four bytes a point, blue first.
- [`LiveLooks.B(float v)`](../../launcher/app/LiveLooks.cs#L110)
- [`MenuShades.Unit(float v)`](../../launcher/app/LiveLooks.cs#L123)
- [`MenuShades.Do(byte[] from, string name)`](../../launcher/app/LiveLooks.cs#L124)
- [`LiveMenus.Build()`](../../launcher/app/LiveLooks.cs#L142)
- [`LiveMenus.Fresh()`](../../launcher/app/LiveLooks.cs#L148)
- [`LiveMenus.Page1()`](../../launcher/app/LiveLooks.cs#L151): A menu page as the game has them: dark, panels in rows, white and black text, one lit, a photo.
- [`Split.Split()`](../../launcher/app/LiveLooks.cs#L183)
- [`Split.Word(string s, HorizontalAlignment side)`](../../launcher/app/LiveLooks.cs#L198)
- [`Split.To(double x)`](../../launcher/app/LiveLooks.cs#L201)
- [`Split.Place()`](../../launcher/app/LiveLooks.cs#L202)
- [`Split.On(NavKey k)`](../../launcher/app/LiveLooks.cs#L208)

## LiveMore.cs

[launcher/app/LiveMore.cs](../../launcher/app/LiveMore.cs), 403 lines

More of what stands on a mod's card (Live.cs): the player's songs, the free camera and its keys, the photo's shape and border, whole layouts of the race display, dirt and drops. And the voice of the spotter and the engineer, to hear it before a race.

Settings: `GT5_BUMPS`, `GT5_CAR_DIRT`, `GT5_CAR_MARKS`, `GT5_DIRT_LIMIT`, `GT5_FINE_GLASS`, `GT5_HUD_THEME`, `GT5_LOOK`, `GT5_MENU_STYLE`, `GT5_MUSIC`, `GT5_MUSIC_DIR`, `GT5_PHOTO_BORDER`, `GT5_PHOTO_CROP`, `GT5_RAIN`, `GT5_TELEMETRY`, `PS3_MUTE`

- [`LiveMore.Render(int w, int h, Action<DrawingContext> draw)`](../../launcher/app/LiveMore.cs#L25)
- [`LiveMore.Blur(BitmapSource s, int by)`](../../launcher/app/LiveMore.cs#L27): Small and large again: soft, as out of a lens's focus.
- [`LiveMore.Scaled(BitmapSource s, int w, int h)`](../../launcher/app/LiveMore.cs#L32)
- [`LiveMore.Cap(DrawingContext dc, string s, double x, double y, double size, bool lit)`](../../launcher/app/LiveMore.cs#L34): A key's cap; Ok-coloured while it is held.
- [`LiveMore.Keys(string s)`](../../launcher/app/LiveMore.cs#L39)
- [`LiveMore.Step(int n, FrameworkElement what, string below, bool next)`](../../launcher/app/LiveMore.cs#L46): The step's number (red: this one now), what does it, a word below.
- [`LiveMore.Centre(TextBlock t)`](../../launcher/app/LiveMore.cs#L54)
- [`LiveMusic.Build()`](../../launcher/app/LiveMore.cs#L64)
- [`LiveMusic.Over(object s, DragEventArgs e)`](../../launcher/app/LiveMore.cs#L70)
- [`LiveMusic.Fresh()`](../../launcher/app/LiveMore.cs#L71)
- [`LiveMusic.Song(string f)`](../../launcher/app/LiveMore.cs#L72)
- [`LiveMusic.Find(string dir, int deep, List<string> into)`](../../launcher/app/LiveMore.cs#L73)
- [`LiveMusic.Look()`](../../launcher/app/LiveMore.cs#L78): A folder can be large or far away: looked through on the side.
- [`LiveMusic.Fill()`](../../launcher/app/LiveMore.cs#L84)
- [`LiveMusic.Button(string key, Look2 l, Action a)`](../../launcher/app/LiveMore.cs#L106)
- [`LiveMusic.On()`](../../launcher/app/LiveMore.cs#L108): Songs brought here mean: play them.
- [`LiveMusic.Add(string[] from)`](../../launcher/app/LiveMore.cs#L109)
- [`LiveFree.Build()`](../../launcher/app/LiveMore.cs#L143)
- [`LiveFree.Put(Grid g, FrameworkElement e, int row, int col)`](../../launcher/app/LiveMore.cs#L153)
- [`LiveFree.Fresh()`](../../launcher/app/LiveMore.cs#L154)
- [`FreeStage.FreeStage()`](../../launcher/app/LiveMore.cs#L158)
- [`FreeStage.Draw(DrawingContext dc, double t)`](../../launcher/app/LiveMore.cs#L159)
- [`LivePhoto.Build()`](../../launcher/app/LiveMore.cs#L178)
- [`LivePhoto.Make(Panel to, string head, string[] all, int row, double tall, List<Tile> tiles, string key, ...)`](../../launcher/app/LiveMore.cs#L184)
- [`LivePhoto.Ratio(string v, double none)`](../../launcher/app/LiveMore.cs#L190)
- [`LivePhoto.Drawn()`](../../launcher/app/LiveMore.cs#L192): The race with the far end out of focus, as a photo with an open lens.
- [`LivePhoto.Fresh()`](../../launcher/app/LiveMore.cs#L197)
- [`LiveLayout.Build()`](../../launcher/app/LiveMore.cs#L214)
- [`LiveLayout.Fresh()`](../../launcher/app/LiveMore.cs#L221)
- [`LiveLayout.Piece.Piece(string k, double ax, double ay, double x0, double y0, double x1, double y1)`](../../launcher/app/LiveMore.cs#L224): GT5's own pieces where the layout puts them (1920 x 1080; GT5/src/gt5\_hud\_layout.cpp: k\_pieces, k\_builtin). A player's own one: its file.
- [`LiveLayout.Made(string id)`](../../launcher/app/LiveMore.cs#L225)
- [`LiveLayout.Draw(DrawingContext dc, Piece p)`](../../launcher/app/LiveMore.cs#L246)
- [`LiveCar.LiveCar(string id)`](../../launcher/app/LiveMore.cs#L269)
- [`LiveCar.Build()`](../../launcher/app/LiveMore.cs#L270)
- [`LiveCar.Add(Panel to, string key, string[] all, int row, Func<string, BitmapSource> of)`](../../launcher/app/LiveMore.cs#L280)
- [`LiveCar.Fresh()`](../../launcher/app/LiveMore.cs#L287)
- [`LiveCar.Muddy(string dirt, string marks, int wide)`](../../launcher/app/LiveMore.cs#L294): The car after a race of an hour or so.
- [`LiveCar.Glass(bool fine)`](../../launcher/app/LiveMore.cs#L311): Drops on a windscreen: as the game has them (a coarse picture) and drawn fine.
- [`Voice.Names()`](../../launcher/app/LiveMore.cs#L337): This PC's voices for the launcher's language, by the names Windows gives them.
- [`Voice.Short(string n)`](../../launcher/app/LiveMore.cs#L351): "Microsoft Zira - English (United States)": Zira.
- [`Voice.Call(object o, string name, BindingFlags how, params object[] a)`](../../launcher/app/LiveMore.cs#L352)
- [`Voice.New(string id)`](../../launcher/app/LiveMore.cs#L353)
- [`Voice.Say(string s, string own, double loud, double side)`](../../launcher/app/LiveMore.cs#L357): side: -1 from the left, 1 from the right. One at a time; nothing where a voice can't be had.
- [`Voice.Note(double side, double loud)`](../../launcher/app/LiveMore.cs#L362)
- [`Voice.Play(byte[] wav)`](../../launcher/app/LiveMore.cs#L363)
- [`Voice.Speak(string s, string own)`](../../launcher/app/LiveMore.cs#L364)
- [`Voice.Two.Two(double hz, bool high)`](../../launcher/app/LiveMore.cs#L376)
- [`Voice.Two.Run(double x)`](../../launcher/app/LiveMore.cs#L377)
- [`Voice.Radio(short[] s, double loud, double side)`](../../launcher/app/LiveMore.cs#L380): The same steps as the game's radio(): a narrow band, evened out, a soft click before and after.
- [`Voice.Cut(double v)`](../../launcher/app/LiveMore.cs#L389)
- [`Voice.Notes(double side, double loud)`](../../launcher/app/LiveMore.cs#L391): Two soft notes going up: a car beside you.
- [`Voice.Wav(short[] s)`](../../launcher/app/LiveMore.cs#L397)

## LiveryDesigns.cs

[launcher/app/LiveryDesigns.cs](../../launcher/app/LiveryDesigns.cs), 78 lines

The livery editor's ready designs: two shapes in two colours that lie over each other, drawn into a box of 100 x 100 and stretched over the sheet. All of them are made here from numbers; none is a picture.

- [`LivDesign.Of(string s)`](../../launcher/app/LiveryDesigns.cs#L20)
- [`LivDesign.P(string d)`](../../launcher/app/LiveryDesigns.cs#L22)
- [`LivDesign.N(double v)`](../../launcher/app/LiveryDesigns.cs#L23)
- [`LivDesign.At(double x, double y)`](../../launcher/app/LiveryDesigns.cs#L24)
- [`LivDesign.Band(Func<double, double> y, Func<double, double> half)`](../../launcher/app/LiveryDesigns.cs#L26): A band that follows a line: y(x) is its middle, half(x) how far it reaches to either side.
- [`LivDesign.Blob(Random r, double x, double y, double w, double h)`](../../launcher/app/LiveryDesigns.cs#L31): A blob: a closed soft line through points around a middle.
- [`LivDesign.Make(string s)`](../../launcher/app/LiveryDesigns.cs#L37)
- [`LivDesign.Cut(Geometry g)`](../../launcher/app/LiveryDesigns.cs#L75): Nothing beyond the box.

## LiveryEditor.cs

[launcher/app/LiveryEditor.cs](../../launcher/app/LiveryEditor.cs), 635 lines

Mods: the livery editor. The car's own texture lies below; shapes, stripes, numbers, words and the player's pictures go on top of it. LiverySheet.cs has the pieces and the files; this is the window: choosing the texture, the board they are moved on, and what a piece has.

- [`LivBoard.LivBoard(LivDoc d)`](../../launcher/app/LiveryEditor.cs#L29)
- [`LivBoard.Again()`](../../launcher/app/LiveryEditor.cs#L37)
- [`LivBoard.Choose(LivPiece p)`](../../launcher/app/LiveryEditor.cs#L38)
- [`LivBoard.Held(int h)`](../../launcher/app/LiveryEditor.cs#L39)
- [`LivBoard.Fit()`](../../launcher/app/LiveryEditor.cs#L46)
- [`LivBoard.Zoom(double k)`](../../launcher/app/LiveryEditor.cs#L51)
- [`LivBoard.Zoom(double k, Point at)`](../../launcher/app/LiveryEditor.cs#L52)
- [`LivBoard.See(Point p)`](../../launcher/app/LiveryEditor.cs#L56)
- [`LivBoard.On1(Point p)`](../../launcher/app/LiveryEditor.cs#L57)
- [`LivBoard.Handle(LivPiece p, int i)`](../../launcher/app/LiveryEditor.cs#L60)
- [`LivBoard.Knob(LivPiece p)`](../../launcher/app/LiveryEditor.cs#L61)
- [`LivBoard.What(Point at)`](../../launcher/app/LiveryEditor.cs#L67)
- [`LivBoard.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/LiveryEditor.cs#L75)
- [`LivBoard.Down(Point at, int clicks)`](../../launcher/app/LiveryEditor.cs#L80)
- [`LivBoard.OnMouseMove(MouseEventArgs e)`](../../launcher/app/LiveryEditor.cs#L92)
- [`LivBoard.Drag(Point at, bool shift)`](../../launcher/app/LiveryEditor.cs#L98)
- [`LivBoard.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/LiveryEditor.cs#L127)
- [`LivBoard.Up()`](../../launcher/app/LiveryEditor.cs#L128)
- [`LivBoard.OnMouseDown(MouseButtonEventArgs e)`](../../launcher/app/LiveryEditor.cs#L129)
- [`LivBoard.OnMouseUp(MouseButtonEventArgs e)`](../../launcher/app/LiveryEditor.cs#L134)
- [`LivBoard.OnMouseWheel(MouseWheelEventArgs e)`](../../launcher/app/LiveryEditor.cs#L135)
- [`LivBoard.Nudge(double dx, double dy)`](../../launcher/app/LiveryEditor.cs#L139): dx, dy: to the right and down.
- [`LivBoard.Grow(double k)`](../../launcher/app/LiveryEditor.cs#L140)
- [`LivBoard.Spin(double d)`](../../launcher/app/LiveryEditor.cs#L141)
- [`LivBoard.Key(Key k, bool ctrl, bool shift)`](../../launcher/app/LiveryEditor.cs#L142)
- [`LivBoard.On(NavKey k)`](../../launcher/app/LiveryEditor.cs#L155)
- [`LivBoard.Paper.Fix(Pen p)`](../../launcher/app/LiveryEditor.cs#L173)
- [`LivBoard.Paper.Paper(LivBoard b)`](../../launcher/app/LiveryEditor.cs#L174)
- [`LivBoard.Paper.OnRender(DrawingContext dc)`](../../launcher/app/LiveryEditor.cs#L175)
- [`LivMini.LivMini(LivPiece p, double w, double h, Func<string, BitmapSource> pic)`](../../launcher/app/LiveryEditor.cs#L198)
- [`LivMini.OnRender(DrawingContext dc)`](../../launcher/app/LiveryEditor.cs#L199)
- [`LivProp.LivProp(string name, Value v)`](../../launcher/app/LiveryEditor.cs#L208)
- [`LivProp.Look()`](../../launcher/app/LiveryEditor.cs#L213)
- [`LivProp.On(NavKey k)`](../../launcher/app/LiveryEditor.cs#L214)
- [`LivPicks.LivPicks(FrameworkElement[] pics, int chosen, double cell)`](../../launcher/app/LiveryEditor.cs#L220)
- [`LivPicks.Show()`](../../launcher/app/LiveryEditor.cs#L232)
- [`LivPicks.Pick(int i)`](../../launcher/app/LiveryEditor.cs#L233)
- [`LivPicks.On(NavKey k)`](../../launcher/app/LiveryEditor.cs#L234)
- [`LivColours.LivColours(Color c)`](../../launcher/app/LiveryEditor.cs#L243)
- [`LivColours.Take(Color c)`](../../launcher/app/LiveryEditor.cs#L255)
- [`LivColours.Show(int on)`](../../launcher/app/LiveryEditor.cs#L260)
- [`LivColours.Pick(int i)`](../../launcher/app/LiveryEditor.cs#L261)
- [`LivColours.Other()`](../../launcher/app/LiveryEditor.cs#L262)
- [`LivColours.On(NavKey k)`](../../launcher/app/LiveryEditor.cs#L267)
- [`LivSlot.LivSlot(LivPiece p, bool chosen, Func<string, BitmapSource> pic, Action see)`](../../launcher/app/LiveryEditor.cs#L279)
- [`LivSlot.Open()`](../../launcher/app/LiveryEditor.cs#L289)
- [`LivSlot.Look()`](../../launcher/app/LiveryEditor.cs#L290)
- [`LivSlot.On(NavKey k)`](../../launcher/app/LiveryEditor.cs#L291)
- [`LiveryEditor.LiveryEditor(Shell s, LivDoc d, List<CarSheet> all)`](../../launcher/app/LiveryEditor.cs#L299)
- [`LiveryEditor.Open(Shell s)`](../../launcher/app/LiveryEditor.cs#L302): What the card opens: the liveries there are, and a new one.
- [`LiveryEditor.Show()`](../../launcher/app/LiveryEditor.cs#L305)
- [`LiveryEditor.Search()`](../../launcher/app/LiveryEditor.cs#L331): The same texture in other sizes, looked for while the player is at it.
- [`LiveryEditor.Tile.Tile(string word, LivMini m, Action a)`](../../launcher/app/LiveryEditor.cs#L340)
- [`LiveryEditor.Tile.Look()`](../../launcher/app/LiveryEditor.cs#L346)
- [`LiveryEditor.Landscape()`](../../launcher/app/LiveryEditor.cs#L348)
- [`LiveryEditor.Sample(string k)`](../../launcher/app/LiveryEditor.cs#L359)
- [`LiveryEditor.Prop(string name, Value v)`](../../launcher/app/LiveryEditor.cs#L372)
- [`LiveryEditor.Change(string what, Action a)`](../../launcher/app/LiveryEditor.cs#L373)
- [`LiveryEditor.Arrows()`](../../launcher/app/LiveryEditor.cs#L374)
- [`LiveryEditor.Undo(bool on)`](../../launcher/app/LiveryEditor.cs#L375)
- [`LiveryEditor.Fill()`](../../launcher/app/LiveryEditor.cs#L376)
- [`LiveryEditor.Two(int[] x)`](../../launcher/app/LiveryEditor.cs#L425): Two colours beside each other.
- [`LiveryEditor.Begin()`](../../launcher/app/LiveryEditor.cs#L432)
- [`LiveryEditor.Put(int k)`](../../launcher/app/LiveryEditor.cs#L439)
- [`LiveryEditor.Ready.Ready(LivDoc d, string what, int[] pair, Action a)`](../../launcher/app/LiveryEditor.cs#L448)
- [`LiveryEditor.Ready.Look()`](../../launcher/app/LiveryEditor.cs#L453)
- [`LiveryEditor.Ready.Pic.Pic(Ready r)`](../../launcher/app/LiveryEditor.cs#L456)
- [`LiveryEditor.Ready.Pic.OnRender(DrawingContext dc)`](../../launcher/app/LiveryEditor.cs#L457)
- [`LiveryEditor.Has(string font)`](../../launcher/app/LiveryEditor.cs#L465)
- [`LiveryEditor.Slots()`](../../launcher/app/LiveryEditor.cs#L468)
- [`LiveryEditor.Entries(LivPiece p)`](../../launcher/app/LiveryEditor.cs#L480)
- [`LiveryEditor.Add(string kind)`](../../launcher/app/LiveryEditor.cs#L490)
- [`LiveryEditor.Keys(Key k, bool ctrl, bool shift)`](../../launcher/app/LiveryEditor.cs#L501)
- [`LiveryEditor.Clean(string n)`](../../launcher/app/LiveryEditor.cs#L515)
- [`LiveryEditor.Save()`](../../launcher/app/LiveryEditor.cs#L520)
- [`LiveryEditor.Write()`](../../launcher/app/LiveryEditor.cs#L530)
- [`LiveryEditor.Closed()`](../../launcher/app/LiveryEditor.cs#L544)
- [`LiverySheets.LiverySheets(Shell s, string dir)`](../../launcher/app/LiveryEditor.cs#L561)
- [`LiverySheets.Open()`](../../launcher/app/LiveryEditor.cs#L564): A new livery, or one there is: the only texture it has opens at once.
- [`LiverySheets.Take(CarSheet c)`](../../launcher/app/LiveryEditor.cs#L577)
- [`LiverySheets.Fill()`](../../launcher/app/LiveryEditor.cs#L583)
- [`LiverySheets.Inside(CarSheet c)`](../../launcher/app/LiveryEditor.cs#L602)
- [`LiverySheets.Group(string name, List<CarSheet> of)`](../../launcher/app/LiveryEditor.cs#L603)
- [`LiverySheets.Work()`](../../launcher/app/LiveryEditor.cs#L613): One picture after the other, beside everything else.
- [`LiverySheets.Pic1.Pic1(LiverySheets o, CarSheet c)`](../../launcher/app/LiveryEditor.cs#L623)
- [`LiverySheets.Pic1.Read()`](../../launcher/app/LiveryEditor.cs#L629)
- [`LiverySheets.Pic1.Show(BitmapSource b)`](../../launcher/app/LiveryEditor.cs#L630)
- [`LiverySheets.Pic1.Look()`](../../launcher/app/LiveryEditor.cs#L631)

## LiveryHome.cs

[launcher/app/LiveryHome.cs](../../launcher/app/LiveryHome.cs), 307 lines

The liveries' own page: each one on its car, and a new one for any car there is. A livery is a folder in GT5\\liveries; one that is not worn lies in GT5\\liveries\\off (GT5TexPack leaves that out). Two kinds: layers on the car (PaintLayer.cs), and the older ones on a sheet the game has saved (LiveryEditor.cs), which a paint program can change too: the menu beside "New livery".

Settings: `PS3_TEX_DUMP`

- [`Liveries.Liveries(Shell s)`](../../launcher/app/LiveryHome.cs#L20)
- [`Liveries.Open(Shell s)`](../../launcher/app/LiveryHome.cs#L21)
- [`Liveries.Owner(Hub a, string number)`](../../launcher/app/LiveryHome.cs#L24): Which car a number in owners.txt or livery.json is: its model's (car/hq/\<number\>).
- [`Liveries.Root(Paths p)`](../../launcher/app/LiveryHome.cs#L25)
- [`Liveries.Room(Paths p, string name)`](../../launcher/app/LiveryHome.cs#L27): A folder for a new one: its name, as far as a folder can have it.
- [`Liveries.Read(Paths p)`](../../launcher/app/LiveryHome.cs#L32)
- [`Liveries.Look(One x, List<CarSheet> all)`](../../launcher/app/LiveryHome.cs#L53): The livery as it lies on its largest sheet, small. null: the game hasn't saved that texture here.
- [`Liveries.Pic(string f)`](../../launcher/app/LiveryHome.cs#L58)
- [`Liveries.Look(LivDoc d)`](../../launcher/app/LiveryHome.cs#L59)
- [`Liveries.Wear(Paths p, string dir)`](../../launcher/app/LiveryHome.cs#L68): A livery on the car: any other one of the same car (the older kind: with the same textures) comes off. The names of those ("": none), or null when a folder could not be moved.
- [`Liveries.Done(string off)`](../../launcher/app/LiveryHome.cs#L78)
- [`Liveries.Same(string a, string b)`](../../launcher/app/LiveryHome.cs#L79)
- [`Liveries.Move(string dir, string to)`](../../launcher/app/LiveryHome.cs#L80)
- [`Liveries.Go(List<CarSheet> sheets, List<One> made)`](../../launcher/app/LiveryHome.cs#L83)
- [`Liveries.Again()`](../../launcher/app/LiveryHome.cs#L91)
- [`Liveries.Collect(bool on)`](../../launcher/app/LiveryHome.cs#L99)
- [`Liveries.Fill()`](../../launcher/app/LiveryHome.cs#L101)
- [`Liveries.New()`](../../launcher/app/LiveryHome.cs#L116)
- [`Liveries.Paint(PaintDoc d)`](../../launcher/app/LiveryHome.cs#L117)
- [`Liveries.Paint(PaintDoc d, string draft)`](../../launcher/app/LiveryHome.cs#L118)
- [`Liveries.Over(One x)`](../../launcher/app/LiveryHome.cs#L127): The same one for another car.
- [`Liveries.Program()`](../../launcher/app/LiveryHome.cs#L137)
- [`Liveries.New(string car)`](../../launcher/app/LiveryHome.cs#L155)
- [`Liveries.Steps()`](../../launcher/app/LiveryHome.cs#L158): How a car comes into the list. The first thing to press turns the collecting on; from then on it says what is left to do.
- [`Liveries.More()`](../../launcher/app/LiveryHome.cs#L178)
- [`Liveries.Wide(FrameworkElement p)`](../../launcher/app/LiveryHome.cs#L181): As many cards beside each other as fit, and as wide as the row then allows.
- [`Liveries.Card(One x, double wide)`](../../launcher/app/LiveryHome.cs#L182)
- [`Liveries.Try(Action a, Action then)`](../../launcher/app/LiveryHome.cs#L204)
- [`Liveries.Twice(One x)`](../../launcher/app/LiveryHome.cs#L205)
- [`Liveries.Edit(One x)`](../../launcher/app/LiveryHome.cs#L218)
- [`Liveries.Worn(string dir)`](../../launcher/app/LiveryHome.cs#L223): A livery was saved: on the car, unless it lay beside it. What it takes the place of comes off.
- [`Liveries.After(One x, string off)`](../../launcher/app/LiveryHome.cs#L228): One came onto its car or off it. off: null when there is nothing to say.
- [`Liveries.Made(string off)`](../../launcher/app/LiveryHome.cs#L230): Into the game, or out of it.
- [`Liveries.Come(Shell s, PaintDoc d, Action again)`](../../launcher/app/LiveryHome.cs#L232): One from somebody else: beside the cars first, and on its car as soon as that is there.
- [`Liveries.Shown(PaintDoc d, PaintBody b)`](../../launcher/app/LiveryHome.cs#L242)
- [`Liveries.Come(PaintDoc d)`](../../launcher/app/LiveryHome.cs#L243)
- [`Liveries.Share(One x)`](../../launcher/app/LiveryHome.cs#L244)
- [`Liveries.Pose(Liveries w, List<Car> cars, List<One> of)`](../../launcher/app/LiveryHome.cs#L252): For the pictures of the windows: made-up sheets of real cars, and made-up liveries on the made-up car.
- [`Liveries.Show(Shell s, Action<string> shot, Func<int, int, string, int, CarSheet> sheet)`](../../launcher/app/LiveryHome.cs#L257)
- [`PaintShow.PaintShow()`](../../launcher/app/LiveryHome.cs#L273)
- [`PaintShow.Make()`](../../launcher/app/LiveryHome.cs#L274)
- [`PaintShow.Place(int i, double w, double h)`](../../launcher/app/LiveryHome.cs#L280): One large, two small ones beside it.
- [`PaintShow.One(int i)`](../../launcher/app/LiveryHome.cs#L281)
- [`PaintShow.OnRender(DrawingContext dc)`](../../launcher/app/LiveryHome.cs#L286)
- [`LivShow.OnRender(DrawingContext dc)`](../../launcher/app/LiveryHome.cs#L295)

## LiverySheet.cs

[launcher/app/LiverySheet.cs](../../launcher/app/LiverySheet.cs), 458 lines

What the livery editor (LiveryEditor.cs) works with: the car's own textures as the game saved them (GT5\\textures\\dump), the pieces that lie on one, how each is drawn, and the files of a livery. Nothing of the game's goes into those: the sheet is only looked at. GT5\\liveries\\\<name\>\\\<hash\>\_\<w\>x\<h\>.png the pieces alone, clear everywhere else; GT5TexPack livery-make lays it over the game's GT5\\liveries\\\<name\>\\layers\\\<hash\>.json the pieces, to go on with later, and the player's pictures beside it (neither is shared)

- [`CarSheet.Of(string file)`](../../launcher/app/LiverySheet.cs#L24)
- [`CarSheet.All(string gt5)`](../../launcher/app/LiverySheet.cs#L31): Every saved texture, with the car it was seen on (owners.txt: "T \<hash\> \<car\> \<part\>").
- [`CarSheet.Pose(BitmapSource b)`](../../launcher/app/LiverySheet.cs#L54): (pictures and tests)
- [`CarSheet.Whole()`](../../launcher/app/LiverySheet.cs#L55)
- [`CarSheet.Small()`](../../launcher/app/LiverySheet.cs#L56)
- [`CarSheet.Read(int step)`](../../launcher/app/LiverySheet.cs#L58): step 4: one point for each block of 4 x 4.
- [`CarSheet.U32(byte[] b, int o)`](../../launcher/app/LiverySheet.cs#L75)
- [`CarSheet.Dxt(byte[] b, int step, ref int w, ref int h)`](../../launcher/app/LiverySheet.cs#L77): The first level of a DXT1, 3 or 5 file, without its alpha (on a car that is often no transparency but a mask).
- [`CarSheet.Sign()`](../../launcher/app/LiverySheet.cs#L115)
- [`CarSheet.Again(List<CarSheet> all)`](../../launcher/app/LiverySheet.cs#L129)
- [`LivPiece.Copy()`](../../launcher/app/LiverySheet.cs#L160)
- [`LivPiece.Out()`](../../launcher/app/LiverySheet.cs#L161)
- [`LivPiece.In(Dictionary<string, object> d)`](../../launcher/app/LiverySheet.cs#L167)
- [`LivPiece.Beside(string n)`](../../launcher/app/LiverySheet.cs#L179): A name and nothing more: no drive, no folder, no part of a file (a:b), none that Windows keeps for itself.
- [`LivPiece.Round(double v)`](../../launcher/app/LiverySheet.cs#L180)
- [`LivPiece.Num(Dictionary<string, object> d, string k, double def)`](../../launcher/app/LiverySheet.cs#L181)
- [`LivPiece.Hex(Color c)`](../../launcher/app/LiverySheet.cs#L185)
- [`LivPiece.Hex(string s, out Color c)`](../../launcher/app/LiverySheet.cs#L186)
- [`LivPiece.Place()`](../../launcher/app/LiverySheet.cs#L195)
- [`LivPiece.Hit(Point p, double near)`](../../launcher/app/LiverySheet.cs#L196)
- [`LivPiece.Shape(string s)`](../../launcher/app/LiverySheet.cs#L199)
- [`LivPiece.Fit(Geometry g, Rect from, Rect to)`](../../launcher/app/LiverySheet.cs#L224)
- [`LivPiece.Letters(string s)`](../../launcher/app/LiverySheet.cs#L230)
- [`LivPiece.Ratio()`](../../launcher/app/LiverySheet.cs#L239): Width by height, for letters as they are.
- [`LivPiece.Paint(DrawingContext dc, Geometry g, Brush fill, Color edge, double width)`](../../launcher/app/LiverySheet.cs#L244)
- [`LivPiece.Draw(DrawingContext dc, Func<string, BitmapSource> picture)`](../../launcher/app/LiverySheet.cs#L249)
- [`LivDoc.Js1()`](../../launcher/app/LiverySheet.cs#L285)
- [`LivDoc.LivDoc(string dir, CarSheet s)`](../../launcher/app/LiverySheet.cs#L287)
- [`LivDoc.Layers(string dir)`](../../launcher/app/LiverySheet.cs#L288)
- [`LivDoc.Own(string dir, string hash)`](../../launcher/app/LiverySheet.cs#L289)
- [`LivDoc.Load()`](../../launcher/app/LiverySheet.cs#L292): A sheet opened: its pieces. A livery painted in another program, or someone else's, has only the finished picture: that becomes one piece.
- [`LivDoc.Fits()`](../../launcher/app/LiverySheet.cs#L303): More than can be held: nothing is loaded.
- [`LivDoc.Shrink(int w, int h)`](../../launcher/app/LiverySheet.cs#L308)
- [`LivDoc.Finished(string dir, string hash)`](../../launcher/app/LiverySheet.cs#L309)
- [`LivDoc.Finisheds(string dir, string hash)`](../../launcher/app/LiverySheet.cs#L310)
- [`LivDoc.Of(string dir)`](../../launcher/app/LiverySheet.cs#L316): The textures a livery changes, without those that only repeat one of them in another size.
- [`LivDoc.Bring(string file)`](../../launcher/app/LiverySheet.cs#L331): Its name here, or null when it is no picture.
- [`LivDoc.Picture(byte[] b)`](../../launcher/app/LiverySheet.cs#L344)
- [`LivDoc.Pic(string name)`](../../launcher/app/LiverySheet.cs#L352)
- [`LivDoc.PoseCopy(string name, BitmapSource b)`](../../launcher/app/LiverySheet.cs#L358)
- [`LivDoc.Text(List<CarSheet> again = null)`](../../launcher/app/LiverySheet.cs#L361)
- [`LivDoc.Take(string t)`](../../launcher/app/LiverySheet.cs#L367)
- [`LivDoc.Step(string what)`](../../launcher/app/LiverySheet.cs#L374): Before something changes. what: a slider that moves on, or a key held down, is one step.
- [`LivDoc.Back()`](../../launcher/app/LiverySheet.cs#L382)
- [`LivDoc.Forth()`](../../launcher/app/LiverySheet.cs#L383)
- [`LivDoc.Go(List<string> from, List<string> to)`](../../launcher/app/LiverySheet.cs#L384)
- [`LivDoc.Add(string kind, Point at, string what)`](../../launcher/app/LiverySheet.cs#L391)
- [`LivDoc.Ready(string design, int[] pair, string number)`](../../launcher/app/LiverySheet.cs#L404): One to begin with: a design in two colours that go together, and a number on it. All of it is one step back.
- [`LivDoc.Words(LivPiece p, string text, string font)`](../../launcher/app/LiverySheet.cs#L410): Other words: as high as before, and as wide as they are.
- [`LivDoc.Order(LivPiece p, int d)`](../../launcher/app/LiverySheet.cs#L414)
- [`LivDoc.Remove(LivPiece p)`](../../launcher/app/LiverySheet.cs#L415)
- [`LivDoc.Twice(LivPiece p)`](../../launcher/app/LiverySheet.cs#L416)
- [`LivDoc.Times(int w, int h)`](../../launcher/app/LiverySheet.cs#L419)
- [`LivDoc.Render(int w, int h)`](../../launcher/app/LiverySheet.cs#L420)
- [`LivDoc.Write(string file, byte[] b)`](../../launcher/app/LiverySheet.cs#L431)
- [`LivDoc.Png(BitmapSource b)`](../../launcher/app/LiverySheet.cs#L432)
- [`LivDoc.Save(List<CarSheet> again)`](../../launcher/app/LiverySheet.cs#L438): The livery's files. again: the same sheet in other sizes, which gets the same pieces.

## ModCars.cs

[launcher/app/ModCars.cs](../../launcher/app/ModCars.cs), 396 lines

The mods about cars: a car's figures, another car's engine, cars that keep the game's own engine sound; and changes to the events. Each writes its own mod (car-stats, engine-swap, event-changes) or setting as soon as something is changed.

Settings: `GT5_OPEN_ROOFS`, `GT5_RACE_LAPS`, `GT5_SOUND_ORIGINAL`

- [`CarMod.NameOf(string label)`](../../launcher/app/ModCars.cs#L23)
- [`CarMod.Open()`](../../launcher/app/ModCars.cs#L25)
- [`CarMod.Made(string label, Action again)`](../../launcher/app/ModCars.cs#L51)
- [`CarMod.Pick(Action again)`](../../launcher/app/ModCars.cs#L58)
- [`CarMod.Save()`](../../launcher/app/ModCars.cs#L59)
- [`CarMod.Typed(Hub A, string now, string hint, Action<string> take, double most = 0)`](../../launcher/app/ModCars.cs#L60): most: the game holds no more (a car's power has 16 bits)
- [`CarMod.Short(string key)`](../../launcher/app/ModCars.cs#L73)
- [`CarMod.After(double was, string v)`](../../launcher/app/ModCars.cs#L75): What a figure becomes: "900" sets, "x1.5" multiplies, "+20" and "-20" add.
- [`CarMod.Like(Hub A, double strength, string but)`](../../launcher/app/ModCars.cs#L81): The car of the game that is about as strong for its weight: "like a ...". null: none is as strong.
- [`CarMod.LikeRow(Hub A, double strength, string but)`](../../launcher/app/ModCars.cs#L88): "About as fast as a", with that car's photo.
- [`CarFile.CarFile(Shell s, Car c)`](../../launcher/app/ModCars.cs#L105)
- [`CarFile.Open(string title, Action closed)`](../../launcher/app/ModCars.cs#L106)
- [`CarFile.Again()`](../../launcher/app/ModCars.cs#L111)
- [`CarFile.At(Car c, bool power)`](../../launcher/app/ModCars.cs#L123): The two charts beside each other: the car as it is, and as it becomes. The game's curves lie some percent off the figures it shows (a car of 700 PS has 803 at the top of its curve): drawn at the figures it shows.
- [`CarFile.Charts(Car a, double fa, Car b, double fb, string nameB)`](../../launcher/app/ModCars.cs#L128)
- [`CarFile.Figures()`](../../launcher/app/ModCars.cs#L135)
- [`CarFile.Under(string text)`](../../launcher/app/ModCars.cs#L136)
- [`CarStats.Show(Shell s, Action<string> shot)`](../../launcher/app/ModCars.cs#L145)
- [`CarStats.Open(Shell s)`](../../launcher/app/ModCars.cs#L151)
- [`EngineSwaps.Show(Shell s, Action<string> shot)`](../../launcher/app/ModCars.cs#L203)
- [`EngineSwaps.Open(Shell s)`](../../launcher/app/ModCars.cs#L212)
- [`EngineSwaps.Engine(Car c)`](../../launcher/app/ModCars.cs#L237)
- [`EngineSwaps.Put(CarMod m, string car, string engine)`](../../launcher/app/ModCars.cs#L238)
- [`EngineSwaps.Kilos(Car c)`](../../launcher/app/ModCars.cs#L249): What an engine weighs, from its size: the game says it of none. Real ones of 0.5 to 8 litres lie within about a fifth of it. 0: nobody knows.
- [`EngineSwaps.With(Car a, Car b, string field)`](../../launcher/app/ModCars.cs#L257): The car's weight, or how much of it is on the front wheels, with that engine; "": as it was. An engine sits a little behind the front wheels, in the middle or behind the rear ones.
- [`EngineSwaps.Sheet(CarMod m, string car, Action again)`](../../launcher/app/ModCars.cs#L266)
- [`EngineSounds.Show(Shell s, Action<string> shot)`](../../launcher/app/ModCars.cs#L301)
- [`EngineSounds.Chosen(string v)`](../../launcher/app/ModCars.cs#L303)
- [`EngineSounds.Of(Car c)`](../../launcher/app/ModCars.cs#L309)
- [`EngineSounds.Open(Shell s)`](../../launcher/app/ModCars.cs#L310)
- [`OpenRoofs.Show(Shell s, Action<string> shot)`](../../launcher/app/ModCars.cs#L327)
- [`OpenRoofs.Why(Hub A, string model)`](../../launcher/app/ModCars.cs#L330)
- [`OpenRoofs.Open(Shell s)`](../../launcher/app/ModCars.cs#L335)
- [`Kept.Of(Shell s, FrameworkElement place)`](../../launcher/app/ModCars.cs#L354)
- [`Kept.Back(Shell s, FrameworkElement place, int at)`](../../launcher/app/ModCars.cs#L355)
- [`EventChanges.MoveLaps(Paths p, Settings s)`](../../launcher/app/ModCars.cs#L367): The laps were in this mod until 23 Dec 2026 and are the setting GT5\_RACE\_LAPS now: an old value is brought over. True when the setting changed.

## ModFile.cs

[launcher/app/ModFile.cs](../../launcher/app/ModFile.cs), 132 lines

A mod.json the launcher's own windows write (car stats, engine swaps, event changes). Whatever else is in the file, written by hand, stays.

Settings: `GT5_MOD_`

- [`ModFile.ModFile(Hub a, string name, string part, bool goes)`](../../launcher/app/ModFile.cs#L18): part: "cars" or "events". goes: without anything in it the file goes too.
- [`ModFile.Read(string text)`](../../launcher/app/ModFile.cs#L27)
- [`ModFile.Empty(Dictionary<string, object> d, string part)`](../../launcher/app/ModFile.cs#L29): What is left when nothing is changed any more: the head every mod.json has. Anything else in it is somebody's.
- [`ModFile.Of(string key)`](../../launcher/app/ModFile.cs#L44): The fields of one car (or event file); an empty set when it has none.
- [`ModFile.Has(string key)`](../../launcher/app/ModFile.cs#L45)
- [`ModFile.Get(string key, string field)`](../../launcher/app/ModFile.cs#L46)
- [`ModFile.Set(string key, string field, string value, bool text)`](../../launcher/app/ModFile.cs#L48): "": the field goes, and the car with its last one. value: as Change.Read gives it, or a name (text).
- [`ModFile.Remove(string key)`](../../launcher/app/ModFile.cs#L54)
- [`ModFile.Save()`](../../launcher/app/ModFile.cs#L57): null when it is written, else why not.
- [`ModFile.Json(object o, int deep)`](../../launcher/app/ModFile.cs#L81): The file as one reads it: a line for each car.
- [`ModFile.Quote(string s)`](../../launcher/app/ModFile.cs#L98)
- [`Change.Read(string typed)`](../../launcher/app/ModFile.cs#L111): What was typed, in that form; percent becomes a factor ("+10%" is x1.1). null: not one.
- [`Change.Lit(string v)`](../../launcher/app/ModFile.cs#L124): A plain number is a number in the file, the others are text.

## ModPacks.cs

[launcher/app/ModPacks.cs](../../launcher/app/ModPacks.cs), 331 lines

Mods \> Create: sharper textures made from the game's own, liveries, and sets of mods. texpack.ps1 and add\_esrgan.ps1 make the pictures, mod\_profile.py keeps the sets.

Settings: `GT5_SHARP_CARS`, `GT5_TEXPACK_ONLY`, `GT5_TEXPACK_SCALE`, `GT5_TEXPACK_UPSCALER`, `PS3_TEX_DUMP`

- [`HdRepair.HdRepair(string gt5, Func<bool> busy, Func<string> cars, Action<Action> later, Action<int, ...)`](../../launcher/app/ModPacks.cs#L25)
- [`HdRepair.Needed(string gt5)`](../../launcher/app/ModPacks.cs#L31): Has a pack in use something to put right? Its pack.txt says which version made it, and what is still to be made again.
- [`HdRepair.Look()`](../../launcher/app/ModPacks.cs#L49)
- [`HdRepair.Start()`](../../launcher/app/ModPacks.cs#L55)
- [`HdRepair.Stop()`](../../launcher/app/ModPacks.cs#L76): The packs' files are needed now.
- [`HdRepair.Soon()`](../../launcher/app/ModPacks.cs#L83)
- [`HdTextures.Open(Shell s)`](../../launcher/app/ModPacks.cs#L89)
- [`HdTextures.Only(Settings s)`](../../launcher/app/ModPacks.cs#L140): The game makes the pictures of standard cars sharper by itself (GT5\_SHARP\_CARS, gt5\_skincar.cpp), so a pack leaves out what lies in textures\\made. "standard" is from before that: it had them in a pack of their own.
- [`HdTextures.GameMakes(Settings s)`](../../launcher/app/ModPacks.cs#L141)
- [`HdTextures.Size(double b)`](../../launcher/app/ModPacks.cs#L142)
- [`HdTextures.GetEsrgan(Hub A, string folder)`](../../launcher/app/ModPacks.cs#L147)
- [`HdTextures.Pack.Of(string gt5, string only, bool game)`](../../launcher/app/ModPacks.cs#L163)
- [`HdTextures.Pack.Of(string gt5, string only, bool game, DateTime since)`](../../launcher/app/ModPacks.cs#L165): New: how many of them were saved after that time.
- [`HdTextures.Pack.GameMade(string dir)`](../../launcher/app/ModPacks.cs#L190): The names of the pictures the game made (gt5\_skin\_file.h: 64 bytes, then 32 for each with its name first), as GT5TexPack reads them.
- [`HdTextures.Pack.Points(int w, int h, int k)`](../../launcher/app/ModPacks.cs#L206)
- [`HdTextures.Pack.Owners(string own, HashSet<string> car)`](../../launcher/app/ModPacks.cs#L208): owners.txt (the game, while it saves): "T \<hash\> \<car\> \<part\>" a car's texture.
- [`HdTextures.Pack.Lines(string f)`](../../launcher/app/ModPacks.cs#L213): The game keeps owners.txt open while it saves.
- [`TexturePicture.Parse(string fileName, out string hash, out int w, out int h, out bool rect)`](../../launcher/app/ModPacks.cs#L230)
- [`TexturePicture.Flip(string file)`](../../launcher/app/ModPacks.cs#L242): Upside down, as some of the game's own are stored.
- [`TexturePicture.Make(string textureFile, string picture, string packDir, out string error)`](../../launcher/app/ModPacks.cs#L251): The file written, or null with the reason.
- [`ModSets.Ask(Hub A, string[] args, Action<Dictionary<string, object>> ok)`](../../launcher/app/ModPacks.cs#L292): mod\_profile.py with the mods that are on now, as the launcher has them; "--" first, for a name that starts with "-".
- [`ModSets.Open(Shell s)`](../../launcher/app/ModPacks.cs#L303)

## ModRaces.cs

[launcher/app/ModRaces.cs](../../launcher/app/ModRaces.cs), 456 lines

Mods \> Create: a race of one's own, the old Seasonal Events, and the Course Maker's tracks. The scripts race\_maker.py, seasonal.py and course\_tracks.py check and write everything; a race is the JSON they read (a .gt5race file).

Settings: `GT5_CLASSES`, `GT5_MOD_`

- [`Js.Int(Dictionary<string, object> d, string k, int def)`](../../launcher/app/ModRaces.cs#L20)
- [`Js.Strings(Dictionary<string, object> d, string k)`](../../launcher/app/ModRaces.cs#L26)
- [`Js.Sub(Dictionary<string, object> d, string k)`](../../launcher/app/ModRaces.cs#L32)
- [`Js.Lap(int ms)`](../../launcher/app/ModRaces.cs#L33)
- [`Js.Money(int n)`](../../launcher/app/ModRaces.cs#L34)
- [`Js.Why(Dictionary<string, object> r, string o, string e)`](../../launcher/app/ModRaces.cs#L36): The words for what went wrong: the launcher's own when it has them, else the script's sentence.
- [`Js.Ask(Hub A, string script, List<string> args, Action<Dictionary<string, object>> ok, ...)`](../../launcher/app/ModRaces.cs#L45): One script at a time, its answer when it is one that says ok. no: another answer that is dealt with (true).
- [`RaceDoc.NewRace(string track)`](../../launcher/app/ModRaces.cs#L72)
- [`RaceDoc.From(Dictionary<string, object> d)`](../../launcher/app/ModRaces.cs#L77): As race\_maker.py answers it: what is missing has its usual value.
- [`RaceDoc.Out()`](../../launcher/app/ModRaces.cs#L87)
- [`RaceDoc.ByPower(List<Car> cars, int most, string drive)`](../../launcher/app/ModRaces.cs#L94): The 16 strongest cars under a power limit, with that drive: the ones nearest the limit make a race.
- [`RaceMaker.Open(Shell s)`](../../launcher/app/ModRaces.cs#L113)
- [`RaceMaker.New(Shell s, RaceDoc d)`](../../launcher/app/ModRaces.cs#L114)
- [`RaceMaker.Lucky(Shell s, RaceDoc d)`](../../launcher/app/ModRaces.cs#L116): A surprise: the game's own track list is read first, then any of them is drawn, with what that track has (Draw).
- [`RaceMaker.Draw(Dictionary<string, object> r, List<Dictionary<string, object>> tracks, Random rnd)`](../../launcher/app/ModRaces.cs#L117)
- [`RaceMaker.Edit(Shell s, ModInfo m)`](../../launcher/app/ModRaces.cs#L125): A race mod that is there, to be changed: its mod.json has the race.
- [`RaceMaker.RaceMaker(Shell s)`](../../launcher/app/ModRaces.cs#L135)
- [`RaceMaker.Show(RaceDoc d)`](../../launcher/app/ModRaces.cs#L137)
- [`RaceMaker.Ready()`](../../launcher/app/ModRaces.cs#L158)
- [`RaceMaker.Parts(string at)`](../../launcher/app/ModRaces.cs#L169)
- [`RaceMaker.TrackOf(string label)`](../../launcher/app/ModRaces.cs#L176)
- [`RaceMaker.TrackName(string label)`](../../launcher/app/ModRaces.cs#L177)
- [`RaceMaker.Fill(string id)`](../../launcher/app/ModRaces.cs#L179)
- [`RaceMaker.Choice(string[] names, int at, Action<int> pick)`](../../launcher/app/ModRaces.cs#L180)
- [`RaceMaker.Names(string pre, string[] vals)`](../../launcher/app/ModRaces.cs#L185)
- [`RaceMaker.Strip()`](../../launcher/app/ModRaces.cs#L188): The cars of the field beside each other, and how strong they are.
- [`RaceMaker.Event()`](../../launcher/app/ModRaces.cs#L200)
- [`RaceMaker.Limit(string id, string rule, string name, int most)`](../../launcher/app/ModRaces.cs#L217)
- [`RaceMaker.Fits()`](../../launcher/app/ModRaces.cs#L227): The events a race of this many rounds can stand in for.
- [`RaceMaker.PlaceName(Dictionary<string, object> p)`](../../launcher/app/ModRaces.cs#L228)
- [`RaceMaker.PickCars()`](../../launcher/app/ModRaces.cs#L234)
- [`RaceMaker.Race(int k)`](../../launcher/app/ModRaces.cs#L250)
- [`RaceMaker.PickTrack(Shell s, List<Dictionary<string, object>> tracks, string now, Action<Dictionary<string, ...)`](../../launcher/app/ModRaces.cs#L288): Every track of the game with its picture.
- [`RaceMaker.Temp()`](../../launcher/app/ModRaces.cs#L300)
- [`RaceMaker.Whole()`](../../launcher/app/ModRaces.cs#L306)
- [`RaceMaker.Switches(Hub A, Dictionary<string, object> r)`](../../launcher/app/ModRaces.cs#L314): A race mod that was put in is on, whatever a mod of its name was set to before.
- [`RaceMaker.Counted()`](../../launcher/app/ModRaces.cs#L323)
- [`RaceMaker.Install(bool over)`](../../launcher/app/ModRaces.cs#L324)
- [`RaceMaker.MyGame()`](../../launcher/app/ModRaces.cs#L336)
- [`RaceMaker.Menu()`](../../launcher/app/ModRaces.cs#L337)
- [`Tracks.Usr(Hub A, out string id)`](../../launcher/app/ModRaces.cs#L369): The game's data folder in hdd0\\game; null when it isn't there yet.
- [`Tracks.Maker(Hub A)`](../../launcher/app/ModRaces.cs#L380)
- [`Tracks.Open(Shell s)`](../../launcher/app/ModRaces.cs#L382)
- [`Tracks.Rows(string json)`](../../launcher/app/ModRaces.cs#L430)
- [`Tracks.Km(Dictionary<string, object> r)`](../../launcher/app/ModRaces.cs#L443): The game keeps metres.
- [`Tracks.Pic(string file)`](../../launcher/app/ModRaces.cs#L449)

## ModRows.cs

[launcher/app/ModRows.cs](../../launcher/app/ModRows.cs), 67 lines

The rows of the pages Downloads and Installed: each with its picture (a card's own, the preview that came with a mod, or its first letter), and the two big mods to download as wide cards.

- [`ArtRow.ArtRow(string name, string under, Value v, string art, string file, Visual where)`](../../launcher/app/ModRows.cs#L16): art: a card's picture; file: a picture of the mod's own; else the first letter.
- [`ArtRow.Read(string file)`](../../launcher/app/ModRows.cs#L25)
- [`ArtRow.Preview(string dir)`](../../launcher/app/ModRows.cs#L30)
- [`ArtRow.ArtOf(ModInfo m)`](../../launcher/app/ModRows.cs#L36): The card whose window made it.
- [`BigCard.BigCard(string art, string name, string line, string by, string[] brings, FrameworkElement end, ...)`](../../launcher/app/ModRows.cs#L50)

## ModTools.cs

[launcher/app/ModTools.cs](../../launcher/app/ModTools.cs), 264 lines

Mods as GT5\\scripts\\mods.py and rpcs3\_mods.py know them.

- [`ModValue.From(Dictionary<string, object> d)`](../../launcher/app/ModTools.cs#L40)
- [`ModValue.ListFrom(Dictionary<string, object> d)`](../../launcher/app/ModTools.cs#L59)
- [`ModValue.Good(string s)`](../../launcher/app/ModTools.cs#L73): A number the patch takes.
- [`ModValue.Index(string val)`](../../launcher/app/ModTools.cs#L79)
- [`ModTools.Py(Paths P)`](../../launcher/app/ModTools.cs#L92)
- [`ModTools.Script(Paths P)`](../../launcher/app/ModTools.cs#L93)
- [`ModTools.PatchFile(Paths P)`](../../launcher/app/ModTools.cs#L94)
- [`ModTools.Tool(Paths P)`](../../launcher/app/ModTools.cs#L96): mod\_tool.py: mods as zips and what each mod does on this copy of the game.
- [`ModTools.Rows(Dictionary<string, object> r, string k)`](../../launcher/app/ModTools.cs#L98): The list of objects at k in a script's answer (empty when there is none).
- [`ModTools.Ready(Paths P, string script)`](../../launcher/app/ModTools.cs#L107)
- [`ModTools.Json(string output)`](../../launcher/app/ModTools.cs#L110): The JSON object a tool printed: over several lines (everything from the first line that opens one), or its last line that is one. Else null.
- [`ModTools.Object1(string s)`](../../launcher/app/ModTools.cs#L124)
- [`ModTools.Why(Dictionary<string, object> r, string prefix, string otherKey, string o, string e)`](../../launcher/app/ModTools.cs#L127): What a tool said went wrong, as the words for "why" (prefix + why) when the launcher has them, else its own sentence.
- [`ModTools.Str(Dictionary<string, object> d, string k)`](../../launcher/app/ModTools.cs#L136)
- [`ModTools.True(Dictionary<string, object> d, string k)`](../../launcher/app/ModTools.cs#L141)
- [`ModTools.Has(Dictionary<string, object> d, string k)`](../../launcher/app/ModTools.cs#L147): "patches" / "data" in mod.json: {EBOOT SHA-1: \[...\]}, with something in it.
- [`ModTools.LastLine(string a, string b)`](../../launcher/app/ModTools.cs#L161)
- [`ModTools.Quote(string a)`](../../launcher/app/ModTools.cs#L172)
- [`ModTools.Run(object owner, Paths P, List<string> args, Action<int, string, string> done)`](../../launcher/app/ModTools.cs#L188): (exit code, its output, its errors); -1 when Python couldn't start. Answered on the thread that asked.
- [`ModTools.Exec(Paths P, List<string> args, out int code, out string o, out string e)`](../../launcher/app/ModTools.cs#L202): The same, waited for: on a thread of the caller's choosing.
- [`ModTools.Download(Paths P)`](../../launcher/app/ModTools.cs#L230): null when the list arrived, else why not.
- [`ModTools.AddArgs(Paths P, string name, Dictionary<string, string> values)`](../../launcher/app/ModTools.cs#L255): rpcs3\_mods.py --add for one patch, with its settings.

## Mods.cs

[launcher/app/Mods.cs](../../launcher/app/Mods.cs), 915 lines

The mods, without a window: what is installed (mods in GT5\\mods, the GT5 Master Mod and what goes over it, texture packs, themes), on and off, the order, adding a file of any of these kinds, sharing, and the lists of what can be had (the shared mods' list, RPCS3's patches, the Master Mod's newest version). The scripts in GT5\\scripts do the work and check the files.

Settings: `GT5_MOD_`, `GT5_MUSIC`

- [`Mods.Mods(Hub a)`](../../launcher/app/Mods.cs#L27)
- [`Mods.Now()`](../../launcher/app/Mods.cs#L28)
- [`Mods.Touch()`](../../launcher/app/Mods.cs#L29)
- [`Mods.Ready(string script)`](../../launcher/app/Mods.cs#L30)
- [`Mods.List()`](../../launcher/app/Mods.cs#L35): In the game's order (GT5\\mods\\order.txt, top first): where two mods change the same thing the higher one wins.
- [`Mods.Read()`](../../launcher/app/Mods.cs#L43)
- [`Mods.Short(string s, int n)`](../../launcher/app/Mods.cs#L77)
- [`Mods.InOrder(List<ModInfo> mods)`](../../launcher/app/Mods.cs#L80)
- [`Mods.Move(ModInfo m, int by)`](../../launcher/app/Mods.cs#L99)
- [`Mods.Files()`](../../launcher/app/Mods.cs#L111): The mods there and when each last changed, and when the order did.
- [`Mods.IsOn(ModInfo m)`](../../launcher/app/Mods.cs#L128)
- [`Mods.Set(ModInfo m, bool on)`](../../launcher/app/Mods.cs#L129)
- [`Mods.On()`](../../launcher/app/Mods.cs#L131): The folders of the mods that are on.
- [`Mods.SetAll(Dictionary<string, object> sw)`](../../launcher/app/Mods.cs#L133): A set of mods taken (mod\_profile.py use): the switches it answered.
- [`Mods.Remove(ModInfo m)`](../../launcher/app/Mods.cs#L143): null when it went, else why not.
- [`Mods.Build()`](../../launcher/app/Mods.cs#L157): The mods that change the game's code are built into it (update.ps1 -Mods; about ten minutes).
- [`Mods.Build(string how)`](../../launcher/app/Mods.cs#L158)
- [`Mods.Ask()`](../../launcher/app/Mods.cs#L171)
- [`Mods.Of(ModInfo m)`](../../launcher/app/Mods.cs#L192)
- [`Mods.Fits(ModInfo m)`](../../launcher/app/Mods.cs#L193)
- [`Mods.Broken(ModInfo m)`](../../launcher/app/Mods.cs#L194)
- [`Mods.NeedsBuild(ModInfo m)`](../../launcher/app/Mods.cs#L195)
- [`Mods.SetValue(ModInfo m, ModValue v, string value)`](../../launcher/app/Mods.cs#L198): An RPCS3 patch's own setting: the mod is made again with it.
- [`Mods.CanShare(ModInfo m)`](../../launcher/app/Mods.cs#L216): The mod as a zip for others. Not an RPCS3 patch (its authors' work), nor one with a files folder (a zip doesn't carry it).
- [`Mods.Share(ModInfo m)`](../../launcher/app/Mods.cs#L218)
- [`Mods.Add()`](../../launcher/app/Mods.cs#L241)
- [`Mods.KindOf(List<string> names)`](../../launcher/app/Mods.cs#L250): What a zip is, by the names in it: "mod", "game" (a mod of the game's files, or the Sound mod), "livery", "theme", "textures".
- [`Mods.Add(string zip, Action after = null)`](../../launcher/app/Mods.cs#L266): after: once it is in GT5\\mods (only for a mod of the port's own kind).
- [`Mods.Start(HelperJob j)`](../../launcher/app/Mods.cs#L285)
- [`Mods.Install(string zip, bool replace, string sha, Action<string> done, Action after = null)`](../../launcher/app/Mods.cs#L288): mod\_tool.py checks a mod's zip against this copy of the game and puts it in GT5\\mods. sha: a zip from the list, which has to be that file.
- [`Mods.Usr(out string mod)`](../../launcher/app/Mods.cs#L318): The update data a mod is in (its USRDIR), and the mod's name; null when there is none.
- [`Mods.Master(string mod)`](../../launcher/app/Mods.cs#L336)
- [`Mods.GameModName(out string version)`](../../launcher/app/Mods.cs#L338): Its name for the list, and its version: "GT5 Master Mod" and "2.0.1"; both "" when none is installed.
- [`Mods.Addon(string name, out string zip)`](../../launcher/app/Mods.cs#L347): "" when it can't be had here, "none" when its file is still missing, "on", "off". zip: the Master Mod's own, for its Debug camera.
- [`Mods.SetDebugCamera(bool on)`](../../launcher/app/Mods.cs#L377)
- [`Mods.SetSounds(bool on)`](../../launcher/app/Mods.cs#L378)
- [`Mods.SetAddon(string name, bool on)`](../../launcher/app/Mods.cs#L379)
- [`Mods.GameMod(string zip, Action<bool> then)`](../../launcher/app/Mods.cs#L391): A zip of the game's files put over the game's update data; null: the one there taken out.
- [`Mods.AddonWhy(string l, bool worked)`](../../launcher/app/Mods.cs#L411): install\_mod.ps1's words for an add-on, as a text of ours.
- [`Mods.AskMaster()`](../../launcher/app/Mods.cs#L423)
- [`Mods.TakeMaster(string shown)`](../../launcher/app/Mods.cs#L443)
- [`Mods.GetMaster()`](../../launcher/app/Mods.cs#L456): In one go: the game to 2.11 when it isn't there, the newest Master Mod for this copy of the game, then the build for 2.11.
- [`Mods.FetchMaster(bool build, double first, double last)`](../../launcher/app/Mods.cs#L465)
- [`Mods.MasterIn()`](../../launcher/app/Mods.cs#L488): It is in, and the game is built for it.
- [`Mods.CutShort()`](../../launcher/app/Mods.cs#L492): A change of the game's files that was cut short (Cancel, a crash, a power cut): "mod", the add-on's name, or null. install\_mod.ps1 has an "unfinished:" line in its list from the first file to the last
- [`Mods.Textures(string sub)`](../../launcher/app/Mods.cs#L520)
- [`Mods.Folders(string root, string with)`](../../launcher/app/Mods.cs#L521)
- [`Mods.Packs()`](../../launcher/app/Mods.cs#L529): Each pack and whether the game uses it.
- [`Mods.SetPack(string name, bool on)`](../../launcher/app/Mods.cs#L537)
- [`Mods.RemovePack(string name, bool on)`](../../launcher/app/Mods.cs#L546)
- [`Mods.TexPack(string title, Action<bool> after, params string[] args)`](../../launcher/app/Mods.cs#L555): texpack.ps1 with these words. after: once it has ended, with whether it worked.
- [`Mods.TexWhy(string l, bool worked)`](../../launcher/app/Mods.cs#L564)
- [`Mods.Themes()`](../../launcher/app/Mods.cs#L578)
- [`Mods.MusicKey(string place)`](../../launcher/app/Mods.cs#L581)
- [`Mods.AddTheme(string zip)`](../../launcher/app/Mods.cs#L582)
- [`Mods.RemoveTheme(string name)`](../../launcher/app/Mods.cs#L602)
- [`Mods.Liveries()`](../../launcher/app/Mods.cs#L612)
- [`Mods.AskIndex()`](../../launcher/app/Mods.cs#L635)
- [`Mods.TakeIndex(string json)`](../../launcher/app/Mods.cs#L655)
- [`Mods.IndexPicture(Dictionary<string, object> e)`](../../launcher/app/Mods.cs#L676)
- [`Mods.Of(Dictionary<string, object> d, string k, int n)`](../../launcher/app/Mods.cs#L693)
- [`Mods.Words(Dictionary<string, object> d, string k)`](../../launcher/app/Mods.cs#L694)
- [`Mods.Https(string url)`](../../launcher/app/Mods.cs#L700)
- [`Mods.Listed()`](../../launcher/app/Mods.cs#L704)
- [`Mods.WriteListed(Dictionary<string, Dictionary<string, object>> all)`](../../launcher/app/Mods.cs#L715)
- [`Mods.Owns()`](../../launcher/app/Mods.cs#L723)
- [`Mods.Here(Dictionary<string, object> e, out bool newer)`](../../launcher/app/Mods.cs#L735)
- [`Mods.Touched(string dir, string at)`](../../launcher/app/Mods.cs#L753): Someone changed it since it was put here (at: the moment, "" for one from before it was noted: then its files weren't all written at once).
- [`Mods.Get(Dictionary<string, object> e, bool sure = false)`](../../launcher/app/Mods.cs#L764)
- [`Mods.Download(string url, string dir, string file, long size, string want)`](../../launcher/app/Mods.cs#L799): null when the file is there and is the one the list names.
- [`Mods.Patches(Action<string> done)`](../../launcher/app/Mods.cs#L836): The list file is there (fetched when it is missing or older than a week); done: null, or why not.
- [`Mods.AskPatches()`](../../launcher/app/Mods.cs#L843)
- [`Mods.ReadPatches()`](../../launcher/app/Mods.cs#L855)
- [`Mods.TakePatches(string json)`](../../launcher/app/Mods.cs#L859)
- [`Mods.AddPatch(Dictionary<string, object> r)`](../../launcher/app/Mods.cs#L864)
- [`Mods.PatchHere(Dictionary<string, object> r)`](../../launcher/app/Mods.cs#L877): One of the patches is in GT5\\mods.
- [`Files2.Open(string filter, bool many, string at = null)`](../../launcher/app/Mods.cs#L887)
- [`Files2.One(string filter, string at = null)`](../../launcher/app/Mods.cs#L893)
- [`Files2.Save(string filter, string name)`](../../launcher/app/Mods.cs#L894)
- [`Files2.Folder(string at)`](../../launcher/app/Mods.cs#L901)
- [`Files2.Show(string file)`](../../launcher/app/Mods.cs#L912)

## Moved.cs

[launcher/app/Moved.cs](../../launcher/app/Moved.cs), 227 lines

An install that was moved to another drive or folder.

- [`MovedInstall.Tool(Paths p)`](../../launcher/app/Moved.cs#L15)
- [`MovedInstall.Runner(Paths p)`](../../launcher/app/Moved.cs#L16)
- [`MovedInstall.From(string root)`](../../launcher/app/Moved.cs#L17)
- [`MovedInstall.Asked(string root)`](../../launcher/app/Moved.cs#L18)
- [`MovedInstall.Old(string root)`](../../launcher/app/Moved.cs#L21): The folder this install was moved from while it is still there and says it was moved here; else null.
- [`MovedInstall.Same(string a, string b)`](../../launcher/app/Moved.cs#L38)
- [`MovedInstall.AskNow(string root)`](../../launcher/app/Moved.cs#L44): Asked by itself once; after that it is on the Help page.
- [`MovedInstall.WasAsked(string root)`](../../launcher/app/Moved.cs#L45)
- [`MovedInstall.Target(string chosen)`](../../launcher/app/Moved.cs#L48): A chosen folder that holds something (a drive, a games folder): the install gets a folder of its own in it.
- [`MovedInstall.Why(string why)`](../../launcher/app/Moved.cs#L61): The text key for a reason the script gave.
- [`MovedInstall.FromLine(string line)`](../../launcher/app/Moved.cs#L68)
- [`OwnFolder.Repair(string root)`](../../launcher/app/Moved.cs#L77)
- [`OwnFolder.Is(string a, string b)`](../../launcher/app/Moved.cs#L108)
- [`OwnFolder.Value(string text, string key)`](../../launcher/app/Moved.cs#L109)
- [`OwnFolder.Line(string text, string key, string value)`](../../launcher/app/Moved.cs#L114)
- [`OwnFolder.Renamed(string text, string old, string root)`](../../launcher/app/Moved.cs#L119): The old folder's name as a whole one, with \\ or /, in any letter case. A path that is there in the old folder but not in this one stays.
- [`OwnFolder.There(string p)`](../../launcher/app/Moved.cs#L132)
- [`OwnFolder.Files(string root, string old)`](../../launcher/app/Moved.cs#L133)
- [`OwnFolder.Text(string file, Encoding other, out Encoding e)`](../../launcher/app/Moved.cs#L149)
- [`MoveWork.MoveWork(Hub a)`](../../launcher/app/Moved.cs#L160)
- [`MoveWork.Can()`](../../launcher/app/Moved.cs#L163)
- [`MoveWork.Tool(Action<Dictionary<string, object>> then, params string[] args)`](../../launcher/app/Moved.cs#L169)
- [`MoveWork.Move()`](../../launcher/app/Moved.cs#L174)
- [`MoveWork.Check(string to)`](../../launcher/app/Moved.cs#L180)
- [`MoveWork.Copy(string to)`](../../launcher/app/Moved.cs#L190)
- [`MoveWork.There(string to)`](../../launcher/app/Moved.cs#L204)
- [`MoveWork.Old(bool atStart)`](../../launcher/app/Moved.cs#L211): In the new place: the old folder, once by itself at a start and from then on under Folders.

## MusicLayout.cs

[launcher/app/MusicLayout.cs](../../launcher/app/MusicLayout.cs), 147 lines

A folder of music in the layout people share.

Settings: `GT5_MUSIC`, `GT5_MUSIC_DEALER_DIR`, `GT5_MUSIC_DEALER_KEEP`, `GT5_MUSIC_DIR`, `GT5_MUSIC_FINISH_AT`, `GT5_MUSIC_FINISH_DIR`, `GT5_MUSIC_GTAUTO_DIR`, `GT5_MUSIC_GTAUTO_KEEP`, `GT5_MUSIC_MENU_DIR`, `GT5_MUSIC_POSTRACE_DIR`, `GT5_MUSIC_PRERACE_DIR`, `GT5_MUSIC_RACE_DIR`, `GT5_MUSIC_REWARD_DIR`, `GT5_MUSIC_REWARD_KEEP`, `GT5_MUSIC_SHUFFLE`, `GT5_MUSIC_SLIDESHOW_DIR`, `GT5_MUSIC_TUNING_DIR`, `GT5_MUSIC_TUNING_KEEP`, `GT5_MUSIC_USEDCAR_DIR`, `GT5_MUSIC_USEDCAR_KEEP`

- [`MusicLayout.Base(string gt5, string musicDir)`](../../launcher/app/MusicLayout.cs#L40): The music folder as the game finds it: GT5\_MUSIC\_DIR, or "music"; relative to the GT5 folder.
- [`MusicLayout.Relative(string gt5, string musicBase, string value, out bool outside)`](../../launcher/app/MusicLayout.cs#L48): A folder setting as the layout writes it: relative to the music folder, else its own name only.
- [`MusicLayout.Clean(string v)`](../../launcher/app/MusicLayout.cs#L64): A folder name from a layout made safe: its parts below the music folder only (no drive, no "..", no characters Windows doesn't take in a name). "" = none.
- [`MusicLayout.Text(Func<string, string> get, string gt5, out int outsideCount)`](../../launcher/app/MusicLayout.cs#L77)
- [`MusicLayout.Apply(string text, Func<string, string> get, Action<string, string> set, string gt5)`](../../launcher/app/MusicLayout.cs#L100): Reads a layout into the settings (set), relative to the music folder as GT5\_MUSIC\_DIR names it (kept as the player wrote it: relative stays relative). Makes the folders. Not a layout (no header line): nothing changes.

## Net.cs

[launcher/app/Net.cs](../../launcher/app/Net.cs), 51 lines

Small questions to a service on the net (the time trial's board, the parties): a line of JSON there and one back.

- [`Net.Call(Hub A, string method, string url, Dictionary<string, object> body, string token, ...)`](../../launcher/app/Net.cs#L15): done on the window's thread: the HTTP status (0: not reached) and the answer, empty when there is none.
- [`Net.Exec(string method, string url, string json, string token, out Dictionary<string, ...)`](../../launcher/app/Net.cs#L25)

## OldGame.cs

[launcher/app/OldGame.cs](../../launcher/app/OldGame.cs), 61 lines

The game that has this install's files, as it says itself in GT5\\hdd1\\gt5.lock (src/gt5\_onegame.c): "\<process id\> \<start time\>" and, on the next line, its program's path. The file is there exactly as long as that process.

- [`OldGame.Read(Paths p)`](../../launcher/app/OldGame.cs#L22): null: no such file, or not one the game wrote.
- [`OldGame.Open()`](../../launcher/app/OldGame.cs#L40): The very process the file names: opened first, then its program's path and its start time compared, all on the one handle. Zero: it is another.
- [`OldGame.CanEnd()`](../../launcher/app/OldGame.cs#L50)
- [`OldGame.End()`](../../launcher/app/OldGame.cs#L52): Ends that process and nothing else. 23: the game's own exit code for it (play.bat hands it on).

## OldWindows.cs

[launcher/app/OldWindows.cs](../../launcher/app/OldWindows.cs), 23 lines

Windows' own folder window, which is a Windows Forms one: laid out for 100 % and drawn by Windows at the screen's scale.

- [`OldWindows.Begin()`](../../launcher/app/OldWindows.cs#L12)
- [`OldWindows.End()`](../../launcher/app/OldWindows.cs#L20)

## OneCarRun.cs

[launcher/app/OneCarRun.cs](../../launcher/app/OneCarRun.cs), 98 lines

One-car run: ten races, each against a stronger field, with one car of the garage; the first race not won ends it, all ten won bring a stronger car. GT5\\scripts\\career\_race.py makes the races and reads how far each run went.

- [`OneCarRun.Show(Shell s, Action<string> shot)`](../../launcher/app/OneCarRun.cs#L14)
- [`OneCarRun.Open(Shell s)`](../../launcher/app/OneCarRun.cs#L15)
- [`OneCarRun.Row(List<Dictionary<string, object>> races, int next)`](../../launcher/app/OneCarRun.cs#L50): How far the run is: a mark for each race.
- [`OneCarRun.Card(Paths p, Dictionary<string, object> r, bool now)`](../../launcher/app/OneCarRun.cs#L55)
- [`OneCarRun.End(Paths p, Car car, string head, string name, string under)`](../../launcher/app/OneCarRun.cs#L63)
- [`OneCarRun.Empty(Shell s, Action<Answer> show)`](../../launcher/app/OneCarRun.cs#L69): No run yet: what it is, and the one thing to do.
- [`GarageBook.Open(Shell s, Action<int> pick)`](../../launcher/app/OneCarRun.cs#L80)

## OpenParts.cs

[launcher/app/OpenParts.cs](../../launcher/app/OpenParts.cs), 51 lines

The rows that open something of their own.

- [`OpenParts.Open(Hub A, string id)`](../../launcher/app/OpenParts.cs#L9)
- [`OpenParts.Parts(Hub A, string id)`](../../launcher/app/OpenParts.cs#L24): The parts of a row (settings.toml, place = "parts") in a window as high as they are.
- [`OpenParts.Reset(Hub A)`](../../launcher/app/OpenParts.cs#L44): Every row as it comes. A wheel's or controller's own file keeps its buttons; what a row of Settings shows from it goes back too.

## Outside.cs

[launcher/app/Outside.cs](../../launcher/app/Outside.cs), 58 lines

What goes out of the program: Windows' own file windows, the clipboard, Explorer and the browser. A test answers in their place (Test), so that nothing opens and nobody's clipboard changes.

- [`Outside.Light(System.Windows.DependencyObject o)`](../../launcher/app/Outside.cs#L17)
- [`Outside.Copy(string text)`](../../launcher/app/Outside.cs#L23)
- [`Outside.Copy(System.Windows.Media.Imaging.BitmapSource b, byte[] png)`](../../launcher/app/Outside.cs#L29): A picture: as Windows' own bitmap, and as a PNG for the programs that take one.
- [`Outside.Paste()`](../../launcher/app/Outside.cs#L34)
- [`Outside.Open(string what)`](../../launcher/app/Outside.cs#L40): A web page or a file, with whatever opens it on this PC.
- [`Outside.Folder(string dir)`](../../launcher/app/Outside.cs#L45)
- [`Outside.Show(string file)`](../../launcher/app/Outside.cs#L51): The file, marked in its folder.

## OwnCars.cs

[launcher/app/OwnCars.cs](../../launcher/app/OwnCars.cs), 206 lines

A car of the player's own: a folder in GT5\\mods with a car.txt (gt5\_owncar.h reads it), a mod.json for its switch, and what the player adds: thumb.png, badge.png, body.glb. It begins as a car of the game; what isn't filled in stays that car's.

- [`CarText.CarText(string dir)`](../../launcher/app/OwnCars.cs#L20)
- [`CarText.Read()`](../../launcher/app/OwnCars.cs#L22): null when it is read (or there is none), else why not: then nothing here writes over it.
- [`CarText.KeyOf(string line)`](../../launcher/app/OwnCars.cs#L28)
- [`CarText.Get(string key)`](../../launcher/app/OwnCars.cs#L29)
- [`CarText.Set(string key, string value)`](../../launcher/app/OwnCars.cs#L31): null when it is written, else why not.
- [`OwnCars.May()`](../../launcher/app/OwnCars.cs#L43): the game keeps the save with it (gt5\_owncar\_save.h)
- [`OwnCars.Is(string dir)`](../../launcher/app/OwnCars.cs#L44)
- [`OwnCars.Theirs(Car c)`](../../launcher/app/OwnCars.cs#L45): a car of the game's
- [`OwnCars.All(Hub A)`](../../launcher/app/OwnCars.cs#L47)
- [`OwnCars.Made(string dir)`](../../launcher/app/OwnCars.cs#L49): Where the game's side keeps what it made for a car (gt5\_owncar.h, plain\_id): GT5\\owncars\\\<the car's id\>.
- [`OwnCars.Hash(string s)`](../../launcher/app/OwnCars.cs#L50)
- [`OwnCars.PlainId(string s)`](../../launcher/app/OwnCars.cs#L51)
- [`OwnCars.Picture(string dir)`](../../launcher/app/OwnCars.cs#L60): The car's own picture, or the one drawn from its body.glb.
- [`OwnCars.Thumb(string dir)`](../../launcher/app/OwnCars.cs#L64)
- [`OwnCars.Show(Shell s, Action<string> shot)`](../../launcher/app/OwnCars.cs#L70)
- [`OwnCars.Open(Shell s)`](../../launcher/app/OwnCars.cs#L76)
- [`OwnCars.One(Shell s, ModInfo m, Action again)`](../../launcher/app/OwnCars.cs#L90)
- [`OwnCars.Add(Hub A, Action again)`](../../launcher/app/OwnCars.cs#L103): A car somebody shared: the zip the menu's Share makes.
- [`OwnCars.Remove(Shell s, ModInfo m, string name, Car donor, Action again)`](../../launcher/app/OwnCars.cs#L104)
- [`OwnCars.New(Shell s, Action again)`](../../launcher/app/OwnCars.cs#L110): The car it begins as, then its folder. Four letters at the end: two players' cars never have the same one.
- [`OwnCars.Edit(Shell s, ModInfo m, Action again)`](../../launcher/app/OwnCars.cs#L128)
- [`OwnCars.Sheet(Shell s, ModInfo m, string dir, string donor, Action again)`](../../launcher/app/OwnCars.cs#L130)
- [`OwnCars.Why(string dir)`](../../launcher/app/OwnCars.cs#L171): Why the game's side could not take body.glb (gt5\_owncar.cpp writes it); null: nothing is wrong, or it isn't known yet.
- [`OwnCars.FileRow(Hub A, CarFile w, string dir, string name)`](../../launcher/app/OwnCars.cs#L180)
- [`OwnCars.Png(string from, string to)`](../../launcher/app/OwnCars.cs#L193): Any picture as a PNG of a sane size.
- [`OwnCars.Title(Hub A, string dir, string name)`](../../launcher/app/OwnCars.cs#L200): The list of installed mods shows the car's name.

## OwnPictures.cs

[launcher/app/OwnPictures.cs](../../launcher/app/OwnPictures.cs), 184 lines

The player's own pictures in place of the game's: what the game saved of itself while it ran (textures\\\\dump) as small pictures, the last seen first; one is picked, then the picture for it, and both are shown. The file is made by TexturePicture (ModPacks.cs).

Settings: `PS3_TEX_DUMP`

- [`OwnPictures.Dir(Hub A)`](../../launcher/app/OwnPictures.cs#L21)
- [`OwnPictures.Dump(Hub A)`](../../launcher/app/OwnPictures.cs#L22)
- [`OwnPictures.Open(Shell s)`](../../launcher/app/OwnPictures.cs#L24)
- [`OwnPictures.Word(string key)`](../../launcher/app/OwnPictures.cs#L90)
- [`OwnPictures.Head(string s, FrameworkElement right)`](../../launcher/app/OwnPictures.cs#L91)
- [`OwnPictures.Tile(BitmapSource b, double w, double h, Action click, Action<string> drop)`](../../launcher/app/OwnPictures.cs#L97): drop: a picture let go over it.
- [`OwnPictures.Made(Shell s, FileInfo tex, string pic, Action fill, Action<FileInfo> show)`](../../launcher/app/OwnPictures.cs#L111)
- [`OwnPictures.Look(Shell s, FileInfo f, Action fill, Action<FileInfo> show)`](../../launcher/app/OwnPictures.cs#L118): The game's and the player's, one over the other.
- [`Texture.Saved(string dump, string name)`](../../launcher/app/OwnPictures.cs#L144): The game's own for a file named by the same hash.
- [`Texture.Whole(string f)`](../../launcher/app/OwnPictures.cs#L149)
- [`Texture.Small(string f, int side)`](../../launcher/app/OwnPictures.cs#L151): At most about that wide; null for one there is nothing to see on (a plain one, a normal map, a mask).
- [`Texture.Png(string f, int wide)`](../../launcher/app/OwnPictures.cs#L162)
- [`Texture.Dds(byte[] b, int step, out int w, out int h)`](../../launcher/app/OwnPictures.cs#L167): step 1: every point; step 4: one for each block of 4 x 4 (its mean).

## PageClubs.cs

[launcher/app/PageClubs.cs](../../launcher/app/PageClubs.cs), 156 lines

Online \> Clubs: a small group with races of its own: when they are, the points, who is in it. Joined by a code that a member passes on.

Settings: `PS3_USER_NAME`

- [`PageClubs.PageClubs(PageOnline p)`](../../launcher/app/PageClubs.cs#L17)
- [`PageClubs.Chosen()`](../../launcher/app/PageClubs.cs#L20)
- [`PageClubs.Doors(bool first)`](../../launcher/app/PageClubs.cs#L25)
- [`PageClubs.Top()`](../../launcher/app/PageClubs.cs#L26)
- [`PageClubs.Head(Dictionary<string, object> c)`](../../launcher/app/PageClubs.cs#L35)
- [`PageClubs.Fill()`](../../launcher/app/PageClubs.cs#L41)
- [`PageClubs.Post(string id, Dictionary<string, object> b, Action done)`](../../launcher/app/PageClubs.cs#L59)
- [`PageClubs.Op(string op, params object[] more)`](../../launcher/app/PageClubs.cs#L60)
- [`PageClubs.Title(RowList p, string s, params FrameworkElement[] right)`](../../launcher/app/PageClubs.cs#L61)
- [`PageClubs.Shown(RowList p, Dictionary<string, object> d)`](../../launcher/app/PageClubs.cs#L66)
- [`PageClubs.Low(string s)`](../../launcher/app/PageClubs.cs#L115)
- [`PageClubs.ByCode()`](../../launcher/app/PageClubs.cs#L118)
- [`PageClubs.Into(Dictionary<string, object> d)`](../../launcher/app/PageClubs.cs#L122)
- [`PageClubs.New()`](../../launcher/app/PageClubs.cs#L123)
- [`PageClubs.Names(string title, string name, string tag, string button, Action<string, string, Action> take)`](../../launcher/app/PageClubs.cs#L124)
- [`PageClubs.Race(string id)`](../../launcher/app/PageClubs.cs#L132)

## PageMods.cs

[launcher/app/PageMods.cs](../../launcher/app/PageMods.cs), 270 lines

Mods: every one of the port's own as a card (Gallery.cs), what others made to download, and what is installed, with switches.

- [`PageMods.Shown()`](../../launcher/app/PageMods.cs#L16)
- [`PageMods.Refresh()`](../../launcher/app/PageMods.cs#L22)
- [`PageMods.First()`](../../launcher/app/PageMods.cs#L23)
- [`PageMods.Back()`](../../launcher/app/PageMods.cs#L24)
- [`PageMods.Make()`](../../launcher/app/PageMods.cs#L27)
- [`PageMods.Head(string id)`](../../launcher/app/PageMods.cs#L40): What is printed above the parts: a poster of the liked ones, or the part's own paper.
- [`PageMods.Top(string id)`](../../launcher/app/PageMods.cs#L51)
- [`PageMods.Under(params string[] parts)`](../../launcher/app/PageMods.cs#L55)
- [`PageMods.Row4()`](../../launcher/app/PageMods.cs#L58)
- [`PageMods.Cards(string id)`](../../launcher/app/PageMods.cs#L60)
- [`PageMods.Fresh()`](../../launcher/app/PageMods.cs#L75): Everything as it is now. Cards stay where they are unless another one has come.
- [`PageMods.Installed()`](../../launcher/app/PageMods.cs#L84)
- [`PageMods.Sure(string what, string text, Action yes)`](../../launcher/app/PageMods.cs#L126)
- [`PageMods.One(ModInfo m, int i, int n)`](../../launcher/app/PageMods.cs#L128)
- [`PageMods.Values(ModInfo m)`](../../launcher/app/PageMods.cs#L149): An RPCS3 patch's own numbers.
- [`PageMods.Fits(params string[] in1)`](../../launcher/app/PageMods.cs#L168)
- [`PageMods.Get(bool here, string id, string word, Action a)`](../../launcher/app/PageMods.cs#L174)
- [`PageMods.End(bool here, string word, bool main, Action a)`](../../launcher/app/PageMods.cs#L181): What stands at the end of a wide card.
- [`PageMods.Sound()`](../../launcher/app/PageMods.cs#L187): The Sound Mod's zip can't be fetched from here: its page, then the file.
- [`PageMods.Browse()`](../../launcher/app/PageMods.cs#L195)
- [`Tools.All(Page p)`](../../launcher/app/PageMods.cs#L230)
- [`Tools.Shuffled(Page p)`](../../launcher/app/PageMods.cs#L253): The career's events in other places (CareerHome.cs).
- [`Tools.For(Page p, ModInfo m)`](../../launcher/app/PageMods.cs#L255): The window a mod of the port's own was made in.

## PageOnline.cs

[launcher/app/PageOnline.cs](../../launcher/app/PageOnline.cs), 274 lines

Online: the ranked races with their times and clubs (PageRaces.cs, PageTimes.cs, PageClubs.cs), the open parties or the one this PC is in, LAN play, and the player (name, race code).

Settings: `GT5_LAN`, `GT5_LAN_IP`, `GT5_LAN_PASSWORD`, `GT5_LAN_PEERS`, `GT5_PARTY`, `PS3_USER_NAME`

- [`PageOnline.Ranked(string part)`](../../launcher/app/PageOnline.cs#L20)
- [`PageOnline.Open(string part)`](../../launcher/app/PageOnline.cs#L21)
- [`PageOnline.Shown()`](../../launcher/app/PageOnline.cs#L23)
- [`PageOnline.Hidden()`](../../launcher/app/PageOnline.cs#L24)
- [`PageOnline.Refresh()`](../../launcher/app/PageOnline.cs#L25)
- [`PageOnline.First()`](../../launcher/app/PageOnline.cs#L26)
- [`PageOnline.Back()`](../../launcher/app/PageOnline.cs#L27)
- [`PageOnline.Make()`](../../launcher/app/PageOnline.cs#L29)
- [`PageOnline.Again()`](../../launcher/app/PageOnline.cs#L44): The same part with what is known now; the keys and the place in it stay.
- [`PageOnline.Racer(Action then)`](../../launcher/app/PageOnline.cs#L53): What a race asks for: the mod that LAN play comes with, and a name.
- [`PageOnline.Look()`](../../launcher/app/PageOnline.cs#L58)
- [`PageOnline.Code(string text, string its)`](../../launcher/app/PageOnline.cs#L65)
- [`PageOnline.Parties1()`](../../launcher/app/PageOnline.cs#L67): Joined, left, or something in it is another: the head of the page as well.
- [`PageOnline.Bar(string words, bool bold, string under, params Btn[] b)`](../../launcher/app/PageOnline.cs#L77)
- [`PageOnline.ListTop()`](../../launcher/app/PageOnline.cs#L89)
- [`PageOnline.Nobody()`](../../launcher/app/PageOnline.cs#L95): Nobody there: a table with one's own seat taken, and what fills the others.
- [`PageOnline.Parties()`](../../launcher/app/PageOnline.cs#L107)
- [`PageOnline.Into(string code, bool locked)`](../../launcher/app/PageOnline.cs#L124)
- [`PageOnline.Named(Action then)`](../../launcher/app/PageOnline.cs#L130): The others see the name: asked for once, when there is none yet.
- [`PageOnline.ByCode()`](../../launcher/app/PageOnline.cs#L135)
- [`PageOnline.Under(string title, FrameworkElement rows, string button, Action go)`](../../launcher/app/PageOnline.cs#L146)
- [`PageOnline.New()`](../../launcher/app/PageOnline.cs#L152)
- [`PageOnline.InTop()`](../../launcher/app/PageOnline.cs#L164)
- [`PageOnline.Invite()`](../../launcher/app/PageOnline.cs#L176)
- [`PageOnline.Members()`](../../launcher/app/PageOnline.cs#L177)
- [`PageOnline.Games()`](../../launcher/app/PageOnline.cs#L195): The host's choice; the others play along with it.
- [`PageOnline.Alone()`](../../launcher/app/PageOnline.cs#L204): Nobody else yet: the code, large, for a friend to type in.
- [`PageOnline.LanRows()`](../../launcher/app/PageOnline.cs#L213)
- [`PageOnline.Copy(string what)`](../../launcher/app/PageOnline.cs#L233)
- [`PageOnline.PlayerRows()`](../../launcher/app/PageOnline.cs#L236)
- [`PageOnline.PlayerMore()`](../../launcher/app/PageOnline.cs#L242)
- [`PageOnline.Compare()`](../../launcher/app/PageOnline.cs#L252)
- [`PageOnline.Differ(Dictionary<string, object> r)`](../../launcher/app/PageOnline.cs#L260)

## PagePlay.cs

[launcher/app/PagePlay.cs](../../launcher/app/PagePlay.cs), 243 lines

Play: the game's own picture of the last race, PLAY, the version, and an update when there is one. One line with one button only when the game can't start, or when the last run ended by itself. Before the game's first start: the five settings everyone looks for then.

Settings: `GT5_LAUNCHER_PICTURE`

- [`PagePlay.Shown()`](../../launcher/app/PagePlay.cs#L29)
- [`PagePlay.First1()`](../../launcher/app/PagePlay.cs#L40)
- [`PagePlay.Basics()`](../../launcher/app/PagePlay.cs#L41)
- [`PagePlay.Hidden()`](../../launcher/app/PagePlay.cs#L53)
- [`PagePlay.First()`](../../launcher/app/PagePlay.cs#L54)
- [`PagePlay.Make()`](../../launcher/app/PagePlay.cs#L56)
- [`PagePlay.Pins()`](../../launcher/app/PagePlay.cs#L100): As many of the liked ones as have room; another four every day.
- [`PagePlay.Again()`](../../launcher/app/PagePlay.cs#L107)
- [`PagePlay.UpdatePart(Hub a)`](../../launcher/app/PagePlay.cs#L110): How far an update is, 0 to 1, and as a word.
- [`PagePlay.UpdateNow(Hub a)`](../../launcher/app/PagePlay.cs#L111)
- [`PagePlay.Refresh()`](../../launcher/app/PagePlay.cs#L113)
- [`PagePlay.There(Hub a, string name)`](../../launcher/app/PagePlay.cs#L144)
- [`PagePlay.Which(Hub a)`](../../launcher/app/PagePlay.cs#L148)
- [`PagePlay.TakeOwn(Hub a)`](../../launcher/app/PagePlay.cs#L156): The player's own: asked for, and a copy kept in the install, upright and no larger than any screen needs it. false: none was taken.
- [`PagePlay.Load(string f, int wide)`](../../launcher/app/PagePlay.cs#L184)
- [`PagePlay.Down1(params object[] at)`](../../launcher/app/PagePlay.cs#L199)
- [`PagePlay.Picture()`](../../launcher/app/PagePlay.cs#L205)
- [`PagePlay.Hour()`](../../launcher/app/PagePlay.cs#L227)
- [`PagePlay.Put(BitmapSource b)`](../../launcher/app/PagePlay.cs#L228)
- [`PagePlay.Put(BitmapSource b, bool drawn)`](../../launcher/app/PagePlay.cs#L229)

## PageRaces.cs

[launcher/app/PageRaces.cs](../../launcher/app/PageRaces.cs), 168 lines

Online \> Races: what is driven next and how many are in, with one button to be in it; from ten minutes before the start the way into the room, step by step; and the player's own last races. (League.cs does the work.)

- [`PageRaces.PageRaces(PageOnline p)`](../../launcher/app/PageRaces.cs#L20)
- [`PageRaces.Top()`](../../launcher/app/PageRaces.cs#L23)
- [`PageRaces.Out()`](../../launcher/app/PageRaces.cs#L46)
- [`PageRaces.Fill()`](../../launcher/app/PageRaces.cs#L53)
- [`PageRaces.Button(Dictionary<string, object> r, Look2 look)`](../../launcher/app/PageRaces.cs#L71)
- [`PageRaces.Next(Dictionary<string, object> r)`](../../launcher/app/PageRaces.cs#L78)
- [`PageRaces.Later(Dictionary<string, object> r)`](../../launcher/app/PageRaces.cs#L92)
- [`PageRaces.Mine(Dictionary<string, object> x)`](../../launcher/app/PageRaces.cs#L99)
- [`PageRaces.Done(Dictionary<string, object> x)`](../../launcher/app/PageRaces.cs#L106)
- [`PageRaces.Clock()`](../../launcher/app/PageRaces.cs#L115)
- [`PageRaces.Show()`](../../launcher/app/PageRaces.cs#L116)
- [`PageRaces.Waiting()`](../../launcher/app/PageRaces.cs#L125)
- [`PageRaces.Steps(StackPanel into)`](../../launcher/app/PageRaces.cs#L140): Drivers, room, game, race: a tick at what is done, and what happens at the one after it.
- [`PageRaces.r1()`](../../launcher/app/PageRaces.cs#L152)
- [`PageRaces.begun()`](../../launcher/app/PageRaces.cs#L153)
- [`PageRaces.Step1(StackPanel into, string text, bool done, bool now)`](../../launcher/app/PageRaces.cs#L154)
- [`Pressed.Pressed(FrameworkElement look, Goes g)`](../../launcher/app/PageRaces.cs#L165)

## PageSave.cs

[launcher/app/PageSave.cs](../../launcher/app/PageSave.cs), 192 lines

Save: the profiles (one of them is in the game), their backups, and saves of RPCS3 or out of a zip.

Settings: `PS3_USER_NAME`

- [`PageSave.Open(string part)`](../../launcher/app/PageSave.cs#L18)
- [`PageSave.Shown()`](../../launcher/app/PageSave.cs#L20)
- [`PageSave.Refresh()`](../../launcher/app/PageSave.cs#L21)
- [`PageSave.First()`](../../launcher/app/PageSave.cs#L22)
- [`PageSave.Back()`](../../launcher/app/PageSave.cs#L23)
- [`PageSave.Make()`](../../launcher/app/PageSave.cs#L25)
- [`PageSave.Read()`](../../launcher/app/PageSave.cs#L35): The part in sight, asked for once more. What was there stays until the answer comes.
- [`PageSave.Top(string id)`](../../launcher/app/PageSave.cs#L45)
- [`PageSave.Have(string part)`](../../launcher/app/PageSave.cs#L54): The answer for this part; null: none yet, or it says itself why there is nothing.
- [`PageSave.None(string text)`](../../launcher/app/PageSave.cs#L61)
- [`PageSave.None(string text, Btn b)`](../../launcher/app/PageSave.cs#L62)
- [`PageSave.Failed(Answer a)`](../../launcher/app/PageSave.cs#L64): Nothing is being changed here, so a save that isn't readable is what there is to say.
- [`PageSave.Size(double b)`](../../launcher/app/PageSave.cs#L65)
- [`PageSave.Num(Dictionary<string, object> d, string k)`](../../launcher/app/PageSave.cs#L66)
- [`PageSave.Day(string s)`](../../launcher/app/PageSave.cs#L67)
- [`PageSave.Profiles()`](../../launcher/app/PageSave.cs#L70)
- [`PageSave.D(string why)`](../../launcher/app/PageSave.cs#L94)
- [`PageSave.Under(List<Entry> m)`](../../launcher/app/PageSave.cs#L96): What can be done with the save in the game.
- [`PageSave.Empty(string name, string id, List<Entry> m)`](../../launcher/app/PageSave.cs#L105): No save yet: the game makes one, or it comes from somewhere else.
- [`PageSave.New(string what, string title)`](../../launcher/app/PageSave.cs#L115): A name, then a new save beside the others: an empty one (the game starts over in it) or a copy.
- [`PageSave.Plus()`](../../launcher/app/PageSave.cs#L123): New Game+: the events, and the rest when it is wanted, to be done again; the garage stays.
- [`PageSave.BackUp()`](../../launcher/app/PageSave.cs#L127): A name when the player wants one; without it the list has its date.
- [`PageSave.Reason(string r)`](../../launcher/app/PageSave.cs#L133): Why a backup was made, when it wasn't the player: the notes of save\_backup.py's callers.
- [`PageSave.Backups()`](../../launcher/app/PageSave.cs#L140)
- [`PageSave.Region(string title)`](../../launcher/app/PageSave.cs#L158): The release a title number belongs to: BCES00569 Europe, BCUS98114 US, BCJS30001 Japan, BCAS20108 Asia.
- [`PageSave.Folder()`](../../launcher/app/PageSave.cs#L163)
- [`PageSave.ChooseZip()`](../../launcher/app/PageSave.cs#L164)
- [`PageSave.LookIn(string d)`](../../launcher/app/PageSave.cs#L165)
- [`PageSave.Import()`](../../launcher/app/PageSave.cs#L166)

## PageSettings.cs

[launcher/app/PageSettings.cs](../../launcher/app/PageSettings.cs), 113 lines

Settings: Graphics, Controls and Game with at most nine rows each, and the long list of everything with a search line.

Settings: `LD_SHADOWS`

- [`PageSettings.Shown()`](../../launcher/app/PageSettings.cs#L17)
- [`PageSettings.Refresh()`](../../launcher/app/PageSettings.cs#L18)
- [`PageSettings.First()`](../../launcher/app/PageSettings.cs#L19)
- [`PageSettings.Back()`](../../launcher/app/PageSettings.cs#L20)
- [`PageSettings.Make()`](../../launcher/app/PageSettings.cs#L22)
- [`PageSettings.Find()`](../../launcher/app/PageSettings.cs#L37)
- [`PageSettings.Open(string id)`](../../launcher/app/PageSettings.cs#L38)
- [`PageSettings.Fill(string id)`](../../launcher/app/PageSettings.cs#L41)
- [`PageSettings.Everything()`](../../launcher/app/PageSettings.cs#L61)
- [`PageSettings.Whole(SetRow part)`](../../launcher/app/PageSettings.cs#L69): A part of a row stands under that row's name.
- [`PageSettings.OfMods(SetRow r)`](../../launcher/app/PageSettings.cs#L71): A mod's settings are on its card (Gallery.cs); only the search finds them here too.
- [`PageSettings.Rest()`](../../launcher/app/PageSettings.cs#L72)
- [`PageSettings.Matches(SetRow r, string words, string group)`](../../launcher/app/PageSettings.cs#L80): Every word typed is in the name, the heading or a value, in the player's language or in English; marks over letters don't count.
- [`PageSettings.Matches(string all, string words)`](../../launcher/app/PageSettings.cs#L86)
- [`PageSettings.Add(SetRow r)`](../../launcher/app/PageSettings.cs#L92)
- [`PageSettings.After()`](../../launcher/app/PageSettings.cs#L103)

## PageTimes.cs

[launcher/app/PageTimes.cs](../../launcher/app/PageTimes.cs), 195 lines

Online \> Times: the week's event (one track, one car) and the best laps of every track, each with its ghost to race against; and the player's own laps of Time Trial for these lists.

Settings: `GT5_GHOST_RACE`, `PS3_USER_NAME`

- [`PageTimes.PageTimes(PageOnline p)`](../../launcher/app/PageTimes.cs#L22)
- [`PageTimes.Show(string t)`](../../launcher/app/PageTimes.cs#L23): (pictures, and "all laps of this track")
- [`PageTimes.Path1(int from)`](../../launcher/app/PageTimes.cs#L25)
- [`PageTimes.Top()`](../../launcher/app/PageTimes.cs#L26)
- [`PageTimes.Car(int code)`](../../launcher/app/PageTimes.cs#L42): A car of the list, by its number in the game: the name is this PC's own.
- [`PageTimes.Further()`](../../launcher/app/PageTimes.cs#L44): Which tracks have laps: once, and the names of those this launcher doesn't know from the player's own game.
- [`PageTimes.Fill()`](../../launcher/app/PageTimes.cs#L60)
- [`PageTimes.Event()`](../../launcher/app/PageTimes.cs#L73)
- [`PageTimes.Rows(StackPanel into, Dictionary<string, object> d)`](../../launcher/app/PageTimes.cs#L82)
- [`PageTimes.Around(string t)`](../../launcher/app/PageTimes.cs#L113): Seven of a track at once: the ones around one's own place, or the last of the first page. For a race nobody else came to as well.
- [`PageTimes.Around(Dictionary<string, object> d)`](../../launcher/app/PageTimes.cs#L114)
- [`PageTimes.Race(string id, string name, Action then = null)`](../../launcher/app/PageTimes.cs#L121): Into the ghosts that drive along (GhostRace.cs), under the name it has in the list. then: more are to come, say nothing.
- [`PageTimes.Mine()`](../../launcher/app/PageTimes.cs#L138): The ghosts of the save that belong into the lists, the best of each track and car: sent one after the other.
- [`PageTimes.Choose(List<Dictionary<string, object>> l)`](../../launcher/app/PageTimes.cs#L156): Ticked: what isn't there yet.
- [`PageTimes.Of(Dictionary<string, object> g)`](../../launcher/app/PageTimes.cs#L169)
- [`PageTimes.Sent(Dictionary<string, object> g)`](../../launcher/app/PageTimes.cs#L170)
- [`PageTimes.Send(List<Dictionary<string, object>> l, int i, int good, int named, int left)`](../../launcher/app/PageTimes.cs#L172): good: in the lists now; named: with another name in them, so they stay here; left: not sent, or not taken.

## PaintArt.cs

[launcher/app/PaintArt.cs](../../launcher/app/PaintArt.cs), 205 lines

What a layer of a livery looks like: shapes, stripes, patterns, stickers, numbers, words, pictures. Everything here is drawn by us, in a box of 100 x 100 (stickers can be wider); the layer stretches it. No makes, no logos.

- [`PaintArt.Names(string[] a)`](../../launcher/app/PaintArt.cs#L34)
- [`PaintArt.N(double v)`](../../launcher/app/PaintArt.cs#L35)
- [`PaintArt.At(double x, double y)`](../../launcher/app/PaintArt.cs#L36)
- [`PaintArt.Box(double x, double y, double w, double h)`](../../launcher/app/PaintArt.cs#L37)
- [`PaintArt.Disc(double x, double y, double rx, double ry)`](../../launcher/app/PaintArt.cs#L38)
- [`PaintArt.Teeth(int n, double r, double cut)`](../../launcher/app/PaintArt.cs#L39)
- [`PaintArt.Band(Func<double, double> y, Func<double, double> half)`](../../launcher/app/PaintArt.cs#L40)
- [`PaintArt.One(string kind, string s)`](../../launcher/app/PaintArt.cs#L41)
- [`PaintArt.Cut(string d)`](../../launcher/app/PaintArt.cs#L66)
- [`PaintArt.Cut(Geometry g)`](../../launcher/app/PaintArt.cs#L67)
- [`PaintArt.Pattern(string s)`](../../launcher/app/PaintArt.cs#L71)
- [`PaintArt.Own(string font)`](../../launcher/app/PaintArt.cs#L98)
- [`PaintArt.Has(string font)`](../../launcher/app/PaintArt.cs#L100): One of ours. A livery can come from anybody, and Windows takes the name of a font for a place too: \\\\somebody\\share\\\#font would be fetched there.
- [`PaintArt.Digit(char c, string font)`](../../launcher/app/PaintArt.cs#L102)
- [`PaintArt.Digit1(char c, string font)`](../../launcher/app/PaintArt.cs#L106)
- [`PaintArt.Letters(string s, string font)`](../../launcher/app/PaintArt.cs#L115)
- [`PaintArt.Ratio(PaintLayer p, PaintDoc d)`](../../launcher/app/PaintArt.cs#L133): Width by height as it comes.
- [`PaintArt.Fit(Geometry g, Rect from, Rect to)`](../../launcher/app/PaintArt.cs#L140)
- [`PaintArt.Fill(PaintLayer p)`](../../launcher/app/PaintArt.cs#L144)
- [`PaintArt.Put(DrawingContext dc, Geometry g, Brush fill, Color line, double width)`](../../launcher/app/PaintArt.cs#L149)
- [`PaintArt.Draw(DrawingContext dc, PaintLayer p, PaintDoc d, double w, double h)`](../../launcher/app/PaintArt.cs#L153)
- [`PaintArt.Key(PaintLayer p, int w, int h)`](../../launcher/app/PaintArt.cs#L176)
- [`PaintArt.Size(PaintLayer p, PaintDoc d, double dense, double most1, out int pw, out int ph)`](../../launcher/app/PaintArt.cs#L178)
- [`PaintArt.Of(PaintLayer p, PaintDoc d, double dense)`](../../launcher/app/PaintArt.cs#L183)
- [`PaintArt.Of(PaintLayer p, PaintDoc d, double dense, double most)`](../../launcher/app/PaintArt.cs#L184)
- [`PaintArt.Rays(PaintDoc d, IList<PaintLayer> layers, double dense)`](../../launcher/app/PaintArt.cs#L192): The layers of a livery, ready to shine. dense: points of their pictures to a metre.
- [`PaintArt.Small(PaintLayer p, PaintDoc d, double w, double h)`](../../launcher/app/PaintArt.cs#L199): A small drawing of one, for lists and drawers.

## PaintBake.cs

[launcher/app/PaintBake.cs](../../launcher/app/PaintBake.cs), 71 lines

A livery made ready for the game: the car's skin laid flat (the places of its dirt picture), every point of it asked the same question as a point of the screen (PaintLook.Layers), packed as a .dds. Red, green, blue: the livery's colour times how much of it is there; the rest: how much of the car's own paint stays (GT5\\scripts\\livery\_car.py says how the game puts the two together).

- [`PaintBake.Table()`](../../launcher/app/PaintBake.cs#L15)
- [`PaintBake.Point(float r, float g, float b, float stays)`](../../launcher/app/PaintBake.cs#L16)
- [`PaintBake.Clip(float c)`](../../launcher/app/PaintBake.cs#L17)
- [`PaintBake.Flat(PaintDoc d, PaintBody b, int side)`](../../launcher/app/PaintBake.cs#L20): The flat skin, side x side.
- [`PaintBake.Grow(int[] o, bool[] done, int side, int none)`](../../launcher/app/PaintBake.cs#L52): Beyond the edge of each piece its colour goes on for some points (a smaller size of the picture mixes them); the rest is what is there without a livery.
- [`PaintBake.Make(PaintDoc d, PaintBody b, int side)`](../../launcher/app/PaintBake.cs#L68)

## PaintBody.cs

[launcher/app/PaintBody.cs](../../launcher/app/PaintBody.cs), 183 lines

The livery editor's car: its outside as triangles. A body file has places, normals, the places of the dirt picture (a livery lies there in the game, too) and what each corner is made of. One of ours, a made-up coupe, is in the launcher. Those of the player's own cars are made on this PC from the player's own disc (GT5\\scripts\\livery\_car.py), have the car's own colours and pictures too, and stay in GT5\\liveries\\.cars. Axes: +x the car's left, +y up, +z the front, metres, the ground at y = 0.

- [`PaintStuff.Across(float u)`](../../launcher/app/PaintBody.cs#L20)
- [`PaintStuff.Down(float v)`](../../launcher/app/PaintBody.cs#L20)
- [`PaintBody.Coupe()`](../../launcher/app/PaintBody.cs#L35)
- [`PaintBody.Read(byte[] file)`](../../launcher/app/PaintBody.cs#L41): null: not one of these files.
- [`PaintBody.Read2(byte[] d)`](../../launcher/app/PaintBody.cs#L70): One of the player's own cars.
- [`PaintBody.Takes(int corner)`](../../launcher/app/PaintBody.cs#L95)
- [`PaintBody.Corner(Turned o, double x, double r, double a, double nx, double nr, double na, byte m)`](../../launcher/app/PaintBody.cs#L99)
- [`PaintBody.Lathe(Turned o, double[] xr, byte m, int many)`](../../launcher/app/PaintBody.cs#L105): A line of (x outward, radius) turned about the axle.
- [`PaintBody.Wheels(List<float> p, List<float> q, List<float> u, List<byte> m, List<int> t)`](../../launcher/app/PaintBody.cs#L116)
- [`PaintBody.Breathe()`](../../launcher/app/PaintBody.cs#L146): How much of the sky each corner sees: a few steps through a coarse grid of what is filled. It makes the arches and the underside dark.

## PaintCars.cs

[launcher/app/PaintCars.cs](../../launcher/app/PaintCars.cs), 87 lines

The cars the livery editor paints: the body of the car the player picked, out of the player's own disc. It is made once for each car, in GT5\\liveries\\.cars\\\<number\>: gt5.exe writes the game's file there (race, from.txt: CarsPass.Fetch), livery\_car.py makes of it what the editor shows (body), what the game shows (model) and car.txt, the name of the picture the game asks for on that car's paint.

- [`PaintCars.Root(Paths p)`](../../launcher/app/PaintCars.cs#L22)
- [`PaintCars.Good(string model)`](../../launcher/app/PaintCars.cs#L23)
- [`PaintCars.From(Paths p)`](../../launcher/app/PaintCars.cs#L25): The game files the lists of the cars are from: a car made from other ones (another version of the game, a mod in it) is made again.
- [`PaintCars.Find(Paths p, string model, string from)`](../../launcher/app/PaintCars.cs#L30): null: not made yet, or from other files.
- [`PaintCars.Body(PaintCar c)`](../../launcher/app/PaintCars.cs#L40)
- [`PaintCars.Get(Shell s, string model, string name, Action<PaintBody> then)`](../../launcher/app/PaintCars.cs#L46): The body of this car, on the window's thread; made first where it isn't there yet. Where that can't be done it says so, and nothing opens.
- [`PaintCars.Open(Hub A, PaintCar k, Action<PaintBody> then, Action not)`](../../launcher/app/PaintCars.cs#L53)
- [`PaintCars.Make(Hub A, List<string> models, Action then)`](../../launcher/app/PaintCars.cs#L59): These cars, one after the other. then: whatever came of it.
- [`PaintCars.Png(BitmapSource b)`](../../launcher/app/PaintCars.cs#L70)
- [`PaintWait.PaintWait()`](../../launcher/app/PaintCars.cs#L78)
- [`PaintWait.OnRender(DrawingContext dc)`](../../launcher/app/PaintCars.cs#L79)

## PaintDds.cs

[launcher/app/PaintDds.cs](../../launcher/app/PaintDds.cs), 93 lines

Packed pictures: the car's own ones are opened (as the game stores them), the livery's is made for the game (a .dds of 4 x 4 blocks with all its smaller sizes, textures\\replace).

- [`PaintDds.Rgb(int c)`](../../launcher/app/PaintDds.cs#L12)
- [`PaintDds.Mix(int a, int b, int p, int q)`](../../launcher/app/PaintDds.cs#L13)
- [`PaintDds.Open(byte[] d, int at, int size, int w, int h, int kind, bool clear)`](../../launcher/app/PaintDds.cs#L15): A picture of the car: 0x85 points in the order of a Z, 0x86 to 0x88 blocks. clear: keep how much of it is there (colours times that). null: not one.
- [`PaintDds.Net(int[] p)`](../../launcher/app/PaintDds.cs#L42): A net: how bright its picture is says where something is, if it can't say it another way.
- [`PaintDds.Best(int top)`](../../launcher/app/PaintDds.cs#L46): For each brightness the two steps whose mix (two thirds of the one) comes nearest.
- [`PaintDds.Wide(int v, int top)`](../../launcher/app/PaintDds.cs#L47)
- [`PaintDds.Pack(int[] px, int side)`](../../launcher/app/PaintDds.cs#L48)
- [`PaintDds.Half(int[] p, int w, int n)`](../../launcher/app/PaintDds.cs#L59)
- [`PaintDds.Block(int[] q, byte[] d, int at)`](../../launcher/app/PaintDds.cs#L63)
- [`PaintDds.End(byte[] d, int at, int c0, int c1, uint bits)`](../../launcher/app/PaintDds.cs#L81)
- [`PaintDds.Near(float r, float g, float b)`](../../launcher/app/PaintDds.cs#L82)
- [`PaintDds.Step(float v, int top)`](../../launcher/app/PaintDds.cs#L83)
- [`PaintDds.Pick(int[] q, int c0, int c1, out long err)`](../../launcher/app/PaintDds.cs#L84)
- [`PaintDds.Off(int p, int q)`](../../launcher/app/PaintDds.cs#L89)
- [`PaintDds.Put(int rgb, int a)`](../../launcher/app/PaintDds.cs#L90)

## PaintDesigns.cs

[launcher/app/PaintDesigns.cs](../../launcher/app/PaintDesigns.cs), 86 lines

Whole designs for a car, to begin with: each is a handful of layers fitted to the body at hand, in four colours that go together. They are ordinary layers afterwards. Ours; none of them is a racing team's.

- [`PaintDesigns.Colours(int design, int mix)`](../../launcher/app/PaintDesigns.cs#L17)
- [`PaintDesigns.Maker.Maker(PaintBody b, int[] c, string no)`](../../launcher/app/PaintDesigns.cs#L22)
- [`PaintDesigns.Maker.Put(string kind, string what, string on, double x, double y, double w, double h, int colour)`](../../launcher/app/PaintDesigns.cs#L23)
- [`PaintDesigns.Maker.Number(string plate, string font, double size, int paper, int ink, bool bonnet)`](../../launcher/app/PaintDesigns.cs#L28): A round number on both doors, one on the bonnet.
- [`PaintDesigns.Maker.Apart(int want, int on)`](../../launcher/app/PaintDesigns.cs#L34): The colour asked for, or the one of the four that can be read there.
- [`PaintDesigns.Maker.Light(int c)`](../../launcher/app/PaintDesigns.cs#L35)
- [`PaintDesigns.Maker.Dark(int c)`](../../launcher/app/PaintDesigns.cs#L36)
- [`PaintDesigns.Maker.Far(int a, int b)`](../../launcher/app/PaintDesigns.cs#L37)
- [`PaintDesigns.Maker.Fit(PaintLayer p, double high)`](../../launcher/app/PaintDesigns.cs#L38)
- [`PaintDesigns.Maker.Over(string what, double wide, int colour, double x)`](../../launcher/app/PaintDesigns.cs#L40): From the nose over the roof to the tail.
- [`PaintDesigns.Of(int k, PaintBody b, int[] c, string no)`](../../launcher/app/PaintDesigns.cs#L46): On a car painted in the first of the four colours. no: the number on it.
- [`PaintDesigns.L1(Maker m)`](../../launcher/app/PaintDesigns.cs#L82)
- [`PaintDesigns.PaintMix(int a, int b, double k)`](../../launcher/app/PaintDesigns.cs#L83)

## PaintEditor.cs

[launcher/app/PaintEditor.cs](../../launcher/app/PaintEditor.cs), 261 lines

The livery editor's window: the car all over it, and over the car the layers at the left, what can be added at the foot (each opens a drawer of drawings), and at the right what the picked layer has. Everything is changed on the car itself.

- [`PaintEditor.PaintEditor(Shell s, PaintDoc d, PaintBody body)`](../../launcher/app/PaintEditor.cs#L23)
- [`PaintEditor.Keep()`](../../launcher/app/PaintEditor.cs#L26)
- [`PaintEditor.Glass(UIElement inside, Thickness air)`](../../launcher/app/PaintEditor.cs#L31)
- [`PaintEditor.Show()`](../../launcher/app/PaintEditor.cs#L32)
- [`PaintEditor.Aside(FrameworkElement foot)`](../../launcher/app/PaintEditor.cs#L56): In the middle, but in a narrow window not under what the picked layer has.
- [`PaintEditor.Step()`](../../launcher/app/PaintEditor.cs#L59)
- [`PaintEditor.Leave()`](../../launcher/app/PaintEditor.cs#L63)
- [`PaintEditor.Save(Action then)`](../../launcher/app/PaintEditor.cs#L67)
- [`PaintEditor.Undo(bool on)`](../../launcher/app/PaintEditor.cs#L78)
- [`PaintEditor.Arrows()`](../../launcher/app/PaintEditor.cs#L79)
- [`PaintEditor.Goes(NavKey k)`](../../launcher/app/PaintEditor.cs#L80)
- [`PaintEditor.First(FrameworkElement e)`](../../launcher/app/PaintEditor.cs#L84)
- [`PaintEditor.Keys(Key k, bool ctrl, bool shift)`](../../launcher/app/PaintEditor.cs#L86)
- [`PaintEditor.Menu(Rect at)`](../../launcher/app/PaintEditor.cs#L100)
- [`PaintEditor.Twice()`](../../launcher/app/PaintEditor.cs#L106)
- [`PaintEditor.Tie()`](../../launcher/app/PaintEditor.cs#L106)
- [`PaintEditor.Untie()`](../../launcher/app/PaintEditor.cs#L106)
- [`PaintEditor.Change(string what, Action x)`](../../launcher/app/PaintEditor.cs#L109)
- [`PaintEditor.Each(string what, Action<PaintLayer> x)`](../../launcher/app/PaintEditor.cs#L110)
- [`PaintEditor.Fill()`](../../launcher/app/PaintEditor.cs#L111)
- [`PaintEditor.Follow()`](../../launcher/app/PaintEditor.cs#L112)
- [`PaintEditor.Name(PaintLayer p)`](../../launcher/app/PaintEditor.cs#L116)
- [`PaintEditor.Rows()`](../../launcher/app/PaintEditor.cs#L117)
- [`PaintEditor.Row(PaintLayer p, double inset, int at)`](../../launcher/app/PaintEditor.cs#L127)
- [`PaintEditor.Put(PaintRow r)`](../../launcher/app/PaintEditor.cs#L128)
- [`PaintEditor.Carry(PaintRow r, MouseEventArgs e, int what)`](../../launcher/app/PaintEditor.cs#L133)
- [`PaintEditor.Under(PaintLayer p)`](../../launcher/app/PaintEditor.cs#L141): What a small drawing lies on: something it can be seen on.
- [`PaintEditor.Flat(Color c)`](../../launcher/app/PaintEditor.cs#L142)
- [`PaintEditor.Side(IList<PaintLayer> l)`](../../launcher/app/PaintEditor.cs#L144): Some layers on the car, small: from its left side, or a little from the front.
- [`PaintEditor.Car(IList<PaintLayer> l, Color coat)`](../../launcher/app/PaintEditor.cs#L145)
- [`PaintEditor.Sample(string k)`](../../launcher/app/PaintEditor.cs#L148)
- [`PaintEditor.Landscape()`](../../launcher/app/PaintEditor.cs#L154)
- [`PaintEditor.Open(string kind, bool change)`](../../launcher/app/PaintEditor.cs#L155)
- [`PaintEditor.Stage_Words()`](../../launcher/app/PaintEditor.cs#L177)
- [`PaintEditor.Tile(WrapPanel w, PaintLayer p, double wide, double high, Brush back, Action act, ...)`](../../launcher/app/PaintEditor.cs#L178)
- [`PaintEditor.Lum(Color c)`](../../launcher/app/PaintEditor.cs#L179)
- [`PaintEditor.Four(int[] c)`](../../launcher/app/PaintEditor.cs#L180)
- [`PaintEditor.Fonts(PaintLayer p)`](../../launcher/app/PaintEditor.cs#L181)
- [`PaintEditor.New(string kind, string what, Color x, Color y)`](../../launcher/app/PaintEditor.cs#L182)
- [`PaintEditor.Number(string plate, string font)`](../../launcher/app/PaintEditor.cs#L187)
- [`PaintEditor.Add(PaintLayer p)`](../../launcher/app/PaintEditor.cs#L188)
- [`PaintEditor.Swap(string what)`](../../launcher/app/PaintEditor.cs#L189)
- [`PaintEditor.Design(int k)`](../../launcher/app/PaintEditor.cs#L191): A click on another design takes the one before off again, as long as nothing was done to it.
- [`PaintEditor.Group(List<PaintLayer> l)`](../../launcher/app/PaintEditor.cs#L195)
- [`PaintEditor.Browse()`](../../launcher/app/PaintEditor.cs#L196)
- [`PaintEditor.Own(string file)`](../../launcher/app/PaintEditor.cs#L197)
- [`PaintEditor.Words(PaintLayer p, string t, string font)`](../../launcher/app/PaintEditor.cs#L201)
- [`PaintEditor.Icon(string data, string say, bool on, Action act)`](../../launcher/app/PaintEditor.cs#L205)
- [`PaintEditor.Props()`](../../launcher/app/PaintEditor.cs#L206)
- [`PaintEditor.Later()`](../../launcher/app/PaintEditor.cs#L243): The thumbnails after a colour that is still being dragged.
- [`PaintEditor.Numbers()`](../../launcher/app/PaintEditor.cs#L244)
- [`PaintEditor.Choice(Grid g, PaintLayer p, string kind, int at)`](../../launcher/app/PaintEditor.cs#L246): What it looks like, one step on or back at its sides; a click shows them all.
- [`PaintEditor.Show(Shell s, Action<string> shot)`](../../launcher/app/PaintEditor.cs#L253): For the pictures of the windows, and the tests.

## PaintLayer.cs

[launcher/app/PaintLayer.cs](../../launcher/app/PaintLayer.cs), 275 lines

A livery of layers. A layer is a slide projector: it shines from one side of the car (left, right, top, front, back) or from both through everything (around), at a place in metres from the car's middle and the ground, so it is the same on every car. A livery is a folder in GT5\\liveries with livery.json (these layers) and the player's own pictures beside it; nothing of the game's is in it.

- [`PaintSide.PaintSide(string n, double[] d, double[] r, double[] v, int way)`](../../launcher/app/PaintLayer.cs#L20)
- [`PaintSide.Of(string n)`](../../launcher/app/PaintLayer.cs#L25)
- [`PaintSide.On(double x, double y, double z)`](../../launcher/app/PaintLayer.cs#L29): The place of a point of the car on it: x and y of a layer.
- [`PaintSide.At(double x, double y, double deep)`](../../launcher/app/PaintLayer.cs#L31): The other way round, at a distance towards who looks.
- [`PaintSide.Facing(double nx, double ny, double nz)`](../../launcher/app/PaintLayer.cs#L33): The side a surface belongs to.
- [`PaintLayer.Copy()`](../../launcher/app/PaintLayer.cs#L48)
- [`PaintLayer.Out()`](../../launcher/app/PaintLayer.cs#L51)
- [`PaintLayer.In(Dictionary<string, object> d)`](../../launcher/app/PaintLayer.cs#L58): null: nothing that could be drawn. What isn't known is left out, what is too much is made less.
- [`PaintLayer.Word(Dictionary<string, object> d, string k)`](../../launcher/app/PaintLayer.cs#L67)
- [`PaintLayer.Line1(string s, int most)`](../../launcher/app/PaintLayer.cs#L68)
- [`PaintLayer.R(double v)`](../../launcher/app/PaintLayer.cs#L69)
- [`PaintLayer.N(Dictionary<string, object> d, string k, double def, double lo, double hi)`](../../launcher/app/PaintLayer.cs#L70)
- [`PaintLayer.Around(double t)`](../../launcher/app/PaintLayer.cs#L71)
- [`PaintLayer.Hex(Color c)`](../../launcher/app/PaintLayer.cs#L73): \#RRGGBB; "none": nothing there (a fade that goes out).
- [`PaintLayer.Hex(string s, out Color c)`](../../launcher/app/PaintLayer.cs#L74)
- [`PaintLayer.Out(double hx, double hy)`](../../launcher/app/PaintLayer.cs#L82): A place in it (0, 0 its middle, 1 a half of its width or height, y down) on its side: x and y of the side.
- [`PaintLayer.Into(Point p)`](../../launcher/app/PaintLayer.cs#L87): And back, in halves of its size.
- [`PaintLayer.Twin()`](../../launcher/app/PaintLayer.cs#L92): The same on the other side of the car, where it would be a layer of its own.
- [`PaintLayer.Ray(PaintPic pic)`](../../launcher/app/PaintLayer.cs#L96)
- [`PaintDoc.Text()`](../../launcher/app/PaintLayer.cs#L115)
- [`PaintDoc.Take(string text)`](../../launcher/app/PaintLayer.cs#L121): False: it isn't a livery of layers.
- [`PaintDoc.Plain(string s, int most)`](../../launcher/app/PaintLayer.cs#L128)
- [`PaintDoc.Json(string dir)`](../../launcher/app/PaintLayer.cs#L130): livery.json; "": there is none, or it is far larger than one can be.
- [`PaintDoc.Is(string dir)`](../../launcher/app/PaintLayer.cs#L131)
- [`PaintDoc.Read(string dir)`](../../launcher/app/PaintLayer.cs#L133): null: it can't be read, or it is more than this can hold: too many layers, a picture that is too large, too many pictures.
- [`PaintDoc.Step(string what)`](../../launcher/app/PaintLayer.cs#L137): Before something changes. The same word again within a moment is one step (a slider, a key that is held).
- [`PaintDoc.State()`](../../launcher/app/PaintLayer.cs#L141)
- [`PaintDoc.State(string t)`](../../launcher/app/PaintLayer.cs#L142)
- [`PaintDoc.Back()`](../../launcher/app/PaintLayer.cs#L148)
- [`PaintDoc.Forth()`](../../launcher/app/PaintLayer.cs#L149)
- [`PaintDoc.Calm()`](../../launcher/app/PaintLayer.cs#L150)
- [`PaintDoc.Mates(PaintLayer p)`](../../launcher/app/PaintLayer.cs#L154)
- [`PaintDoc.Pick(PaintLayer p, bool more, bool alone)`](../../launcher/app/PaintLayer.cs#L155)
- [`PaintDoc.Sort()`](../../launcher/app/PaintLayer.cs#L160)
- [`PaintDoc.Add(PaintLayer p)`](../../launcher/app/PaintLayer.cs#L161)
- [`PaintDoc.Add(IList<PaintLayer> many, bool under)`](../../launcher/app/PaintLayer.cs#L162)
- [`PaintDoc.Free()`](../../launcher/app/PaintLayer.cs#L166)
- [`PaintDoc.Remove()`](../../launcher/app/PaintLayer.cs#L167)
- [`PaintDoc.Twice(IList<PaintLayer> of, double beside)`](../../launcher/app/PaintLayer.cs#L169): Copies, a little beside the ones they are of.
- [`PaintDoc.Bind()`](../../launcher/app/PaintLayer.cs#L174)
- [`PaintDoc.Unbind()`](../../launcher/app/PaintLayer.cs#L175)
- [`PaintDoc.Order(int way)`](../../launcher/app/PaintLayer.cs#L177): One place up or down; over a group in one go.
- [`PaintDoc.Drop(int to)`](../../launcher/app/PaintLayer.cs#L184): The picked ones to a place of the list (counted from the lowest one, before they are taken out).
- [`PaintDoc.Good(string file)`](../../launcher/app/PaintLayer.cs#L190)
- [`PaintDoc.Bad(string name)`](../../launcher/app/PaintLayer.cs#L192): The names Windows keeps for itself.
- [`PaintDoc.Picture(string file)`](../../launcher/app/PaintLayer.cs#L193)
- [`PaintDoc.Fits()`](../../launcher/app/PaintLayer.cs#L198): Its pictures as their files say they are, before one of them is opened.
- [`PaintDoc.Measure(byte[] f, out int w, out int h)`](../../launcher/app/PaintLayer.cs#L203): How large a PNG says it is. False: it isn't one.
- [`PaintDoc.Png(byte[] f)`](../../launcher/app/PaintLayer.cs#L207)
- [`PaintDoc.Decode(byte[] data, int most)`](../../launcher/app/PaintLayer.cs#L213): Any picture, not larger than that on its longer side.
- [`PaintDoc.Decode(byte[] data, int most, long points)`](../../launcher/app/PaintLayer.cs#L214)
- [`PaintDoc.Bring(string path)`](../../launcher/app/PaintLayer.cs#L221): A picture of the player's comes in. Its name here, or null.
- [`PaintDoc.Room(BitmapSource b)`](../../launcher/app/PaintLayer.cs#L231): As large as there is room for beside the others: a livery that is saved can be opened again.
- [`PaintDoc.Trim(BitmapSource b)`](../../launcher/app/PaintLayer.cs#L237): Without the clear border around it.
- [`PaintDoc.Write()`](../../launcher/app/PaintLayer.cs#L242)
- [`PaintDoc.Fit(double[] to)`](../../launcher/app/PaintLayer.cs#L249): The same livery on a body of another size.
- [`PaintDraft.Root(Paths p)`](../../launcher/app/PaintLayer.cs#L260)
- [`PaintDraft.Room(Paths p)`](../../launcher/app/PaintLayer.cs#L261)
- [`PaintDraft.All(Paths p)`](../../launcher/app/PaintLayer.cs#L262)
- [`PaintDraft.Keep(string dir, PaintDoc d)`](../../launcher/app/PaintLayer.cs#L263)
- [`PaintDraft.Open(string dir)`](../../launcher/app/PaintLayer.cs#L268): Ready to be painted on.
- [`PaintDraft.Drop(string dir)`](../../launcher/app/PaintLayer.cs#L272)

## PaintLook.cs

[launcher/app/PaintLook.cs](../../launcher/app/PaintLook.cs), 330 lines

The livery editor's car as a picture, drawn by the processor. First what stands where (a place, a normal, a material for every point of the screen), then the layers on it, straight from where they shine from: they are as sharp as the screen. Turning the car makes both, moving a layer only the second. The unwrapped picture for the game (PaintBake) goes through the same Layers(): what is seen is what is made.

- [`PaintPic.PaintPic(BitmapSource b)`](../../launcher/app/PaintLook.cs#L17)
- [`PaintPic.PaintPic(int[] p, int w, int h)`](../../launcher/app/PaintLook.cs#L21)
- [`PaintPic.Take(int[] p, int w, int h)`](../../launcher/app/PaintLook.cs#L23)
- [`PaintPic.There(float u, float v, float k)`](../../launcher/app/PaintLook.cs#L44): Only how much, 0 to 255.
- [`PaintPic.At(float u, float v, float k, float[] c)`](../../launcher/app/PaintLook.cs#L50): At u, v (0 to 1), of the size for k texels of the largest one to a point. Into c: blue, green, red, how much; as on a screen, times how much.
- [`PaintLook.Wear(PaintDoc d)`](../../launcher/app/PaintLook.cs#L74)
- [`PaintLook.Table()`](../../launcher/app/PaintLook.cs#L78)
- [`PaintLook.Back()`](../../launcher/app/PaintLook.cs#L79): light to screen, with a soft shoulder for what is brighter than white
- [`PaintLook.Screen(float c)`](../../launcher/app/PaintLook.cs#L83)
- [`PaintLook.Linear(float b255)`](../../launcher/app/PaintLook.cs#L84)
- [`PaintLook.PaintLook(PaintBody b)`](../../launcher/app/PaintLook.cs#L86)
- [`PaintLook.Size(int w, int h)`](../../launcher/app/PaintLook.cs#L87)
- [`PaintLook.Floor()`](../../launcher/app/PaintLook.cs#L94)
- [`PaintLook.Shade(double x, double z)`](../../launcher/app/PaintLook.cs#L109)
- [`PaintLook.Aim()`](../../launcher/app/PaintLook.cs#L116)
- [`PaintLook.See(double x, double y, double z, out Point at)`](../../launcher/app/PaintLook.cs#L123): A place of the car on the screen. False: behind the eye.
- [`PaintLook.Sight(double x, double y, double[] o, double[] d)`](../../launcher/app/PaintLook.cs#L128): The line of sight through a point of the screen: from o, along d.
- [`PaintLook.Eye(int i)`](../../launcher/app/PaintLook.cs#L132)
- [`PaintLook.Stand(double jx, double jy)`](../../launcher/app/PaintLook.cs#L135)
- [`PaintLook.Sort(int bands)`](../../launcher/app/PaintLook.cs#L154)
- [`PaintLook.Put(List<int>[,] o, int p, int i, float lo, float hi, int bands)`](../../launcher/app/PaintLook.cs#L170): (a strip has the points whose middles lie between its lines; what lies between two of them touches none)
- [`PaintLook.Join(List<int>[,] of, int k, int parts, ref int[] o)`](../../launcher/app/PaintLook.cs#L171)
- [`PaintLook.Fill(int strip, int y0, int y1)`](../../launcher/app/PaintLook.cs#L172)
- [`PaintLook.Mirror(int strip, int y0, int y1)`](../../launcher/app/PaintLook.cs#L184): The car upside down in the floor, only where there is nothing yet.
- [`PaintLook.Side(int v, float i)`](../../launcher/app/PaintLook.cs#L197)
- [`PaintLook.One(int i, float ax, float ay, float ia, float bx, float by, float ib, float cx, float cy, ...)`](../../launcher/app/PaintLook.cs#L198)
- [`PaintLook.Hole(int i, float g, float h, float ia, float ib, float ic, float z, float k)`](../../launcher/app/PaintLook.cs#L216)
- [`PaintLook.Print(PaintStuff s, int a, int b, int c, float q0, float q1, float q2, float k, float[] t)`](../../launcher/app/PaintLook.cs#L222): Its colour at a place of a triangle. k: points of the picture to one of the screen.
- [`PaintLook.Grain(PaintStuff s, int a, int b, int c, bool under)`](../../launcher/app/PaintLook.cs#L227)
- [`PaintLook.Soft(double v, double edge, double wide)`](../../launcher/app/PaintLook.cs#L233)
- [`PaintLook.Bright()`](../../launcher/app/PaintLook.cs#L235)
- [`PaintLook.Env(double x, double y, double z)`](../../launcher/app/PaintLook.cs#L236)
- [`PaintLook.Ground(int y0, int rows, int nx, float[] c, float[] f)`](../../launcher/app/PaintLook.cs#L244): The floor and the wall at every fourth point: they change slowly. far: how clearly the floor shows a reflection there.
- [`PaintLook.Rest(int strip, int y0, int y1)`](../../launcher/app/PaintLook.cs#L257)
- [`PaintLook.Layers(PaintRay[] all, float x, float y, float z, float nx, float ny, float nz, float mp, ...)`](../../launcher/app/PaintLook.cs#L285)
- [`PaintLook.Draw(PaintRay[] all, bool add)`](../../launcher/app/PaintLook.cs#L297): Into Out, a picture as Windows has it. add: another one of several, for smooth edges.
- [`PaintLook.Picture(PaintRay[] all, int w, int h, int times)`](../../launcher/app/PaintLook.cs#L324): Everything at once: a finished picture with smooth edges.
- [`PaintLook.Next(PaintRay[] all, int i)`](../../launcher/app/PaintLook.cs#L325)
- [`PaintLook.Bitmap()`](../../launcher/app/PaintLook.cs#L326)
- [`PaintLook.On(double x, double y, out int at)`](../../launcher/app/PaintLook.cs#L327)

## PaintParts.cs

[launcher/app/PaintParts.cs](../../launcher/app/PaintParts.cs), 196 lines

The small controls of the livery editor: a bar that is a slider, swatches with a palette and a field of all colours, a number that is dragged or typed, the lines of the list of layers, the tiles, and the little car that turns the large one.

- [`PaintBar.PaintBar(string name, double lo, double hi, double step, double v, Func<double, string> say)`](../../launcher/app/PaintParts.cs#L28)
- [`PaintBar.At(double k)`](../../launcher/app/PaintParts.cs#L35)
- [`PaintBar.To(double x)`](../../launcher/app/PaintParts.cs#L36)
- [`PaintBar.Show()`](../../launcher/app/PaintParts.cs#L37)
- [`PaintBar.Look()`](../../launcher/app/PaintParts.cs#L38)
- [`PaintBar.On(NavKey k)`](../../launcher/app/PaintParts.cs#L39)
- [`PaintNumber.PaintNumber(string letter, string name, double v, double step, string unit)`](../../launcher/app/PaintParts.cs#L46)
- [`PaintNumber.Show()`](../../launcher/app/PaintParts.cs#L54)
- [`PaintNumber.To(double x)`](../../launcher/app/PaintParts.cs#L55)
- [`PaintNumber.Type()`](../../launcher/app/PaintParts.cs#L56)
- [`PaintNumber.End(bool take)`](../../launcher/app/PaintParts.cs#L61)
- [`PaintNumber.Look()`](../../launcher/app/PaintParts.cs#L62)
- [`PaintNumber.On(NavKey k)`](../../launcher/app/PaintParts.cs#L63)
- [`PaintSwatch.PaintSwatch(string name, Color c, Action pick)`](../../launcher/app/PaintParts.cs#L70)
- [`PaintSwatch.Look()`](../../launcher/app/PaintParts.cs#L73)
- [`PaintSwatch.Back(Color c)`](../../launcher/app/PaintParts.cs#L75): The colour, or the squares that stand for none.
- [`PaintColours.PaintColours(Color c, bool none)`](../../launcher/app/PaintParts.cs#L86)
- [`PaintColours.Take(Color c)`](../../launcher/app/PaintParts.cs#L88)
- [`PaintColours.Of(int i)`](../../launcher/app/PaintParts.cs#L90)
- [`PaintColours.Hsv(Color c, out double h, out double s, out double v)`](../../launcher/app/PaintParts.cs#L91)
- [`PaintColours.Rgb(double h, double s, double v)`](../../launcher/app/PaintParts.cs#L92)
- [`PaintColours.Board.Board(PaintColours p)`](../../launcher/app/PaintParts.cs#L96)
- [`PaintColours.Board.Cell(int i)`](../../launcher/app/PaintParts.cs#L98)
- [`PaintColours.Board.OnRender(DrawingContext dc)`](../../launcher/app/PaintParts.cs#L99)
- [`PaintColours.Board.Hit(Point q)`](../../launcher/app/PaintParts.cs#L100)
- [`PaintColours.Board.Look()`](../../launcher/app/PaintParts.cs#L101)
- [`PaintColours.Board.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L102)
- [`PaintColours.Board.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L103)
- [`PaintColours.Board.On(NavKey k)`](../../launcher/app/PaintParts.cs#L104)
- [`PaintColours.All.All(PaintColours p)`](../../launcher/app/PaintParts.cs#L109)
- [`PaintColours.All.Again()`](../../launcher/app/PaintParts.cs#L115)
- [`PaintColours.All.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L116)
- [`PaintColours.All.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L117)
- [`PaintColours.All.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L118)
- [`PaintColours.All.At(Point q)`](../../launcher/app/PaintParts.cs#L119)
- [`PaintColours.All.Type()`](../../launcher/app/PaintParts.cs#L120)
- [`PaintColours.All.Look()`](../../launcher/app/PaintParts.cs#L121)
- [`PaintColours.All.On(NavKey k)`](../../launcher/app/PaintParts.cs#L122)
- [`PaintColours.Pins.Pins(PaintColours p)`](../../launcher/app/PaintParts.cs#L126)
- [`PaintColours.Pins.OnRender(DrawingContext dc)`](../../launcher/app/PaintParts.cs#L127)
- [`PaintTile.PaintTile(ImageSource pic, string say, double w, double h, double air, Brush back, Action a)`](../../launcher/app/PaintParts.cs#L135)
- [`PaintTile.Look()`](../../launcher/app/PaintParts.cs#L139)
- [`PaintTile.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L140)
- [`PaintTile.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L141)
- [`PaintTile.OnMouseLeave(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L142)
- [`PaintKind.PaintKind(string word, ImageSource pic, Action a)`](../../launcher/app/PaintParts.cs#L149)
- [`PaintKind.Look()`](../../launcher/app/PaintParts.cs#L153)
- [`PaintRow.PaintRow(string name, ImageSource pic, Brush back, bool off, bool locked, double inset, Action see, ...)`](../../launcher/app/PaintParts.cs#L160)
- [`PaintRow.Look()`](../../launcher/app/PaintParts.cs#L167)
- [`PaintRow.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L168)
- [`PaintRow.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L169)
- [`PaintRow.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L170)
- [`PaintRow.OnMouseRightButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L171)
- [`PaintRow.On(NavKey k)`](../../launcher/app/PaintParts.cs#L172)
- [`PaintTurn.PaintTurn(PaintStage s)`](../../launcher/app/PaintParts.cs#L179)
- [`PaintTurn.Look()`](../../launcher/app/PaintParts.cs#L180)
- [`PaintTurn.Hit(Point p)`](../../launcher/app/PaintParts.cs#L181)
- [`PaintTurn.OnRender(DrawingContext dc)`](../../launcher/app/PaintParts.cs#L185)
- [`PaintTurn.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintParts.cs#L191)
- [`PaintTurn.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintParts.cs#L192)
- [`PaintTurn.On(NavKey k)`](../../launcher/app/PaintParts.cs#L193)

## PaintPost.cs

[launcher/app/PaintPost.cs](../../launcher/app/PaintPost.cs), 129 lines

Liveries given away and taken in (what travels: PaintShare.cs). The card: photographs of the car on cream paper, its name and its paints below; the same card is what is sent, and what is shown before a livery is taken in. It is drawn here both times, the sender's picture is never opened.

Settings: `GT5_SHOT_DIR`, `PS3_USER_NAME`

- [`PaintPost.On(PaintDoc d, PaintBody b)`](../../launcher/app/PaintPost.cs#L21): The livery on a body of another size than its own; the one that is given stays as it is.
- [`PaintPost.Photos(PaintDoc d, PaintBody b)`](../../launcher/app/PaintPost.cs#L22)
- [`PaintPost.Card(BitmapSource[] photos, PaintDoc d)`](../../launcher/app/PaintPost.cs#L38)
- [`PaintPost.Say(DrawingContext c, string s, double x, double y, double size, double room, bool loud, ...)`](../../launcher/app/PaintPost.cs#L50): One line; smaller until it fits.
- [`PaintPost.Words(string s, double size, bool loud)`](../../launcher/app/PaintPost.cs#L55)
- [`PaintPost.Paints(PaintDoc d)`](../../launcher/app/PaintPost.cs#L57): The paints that cover most of it, at most six; the last one first.
- [`PaintPost.Body(Hub A, string model)`](../../launcher/app/PaintPost.cs#L66)
- [`PaintPost.Aside(Shell s, string title, Action work, Action<Grid, Layer> then)`](../../launcher/app/PaintPost.cs#L69): Something that takes a moment, beside the window; then: on the window's thread. A PaintBad says its own line.
- [`PaintPost.Around(Image see, params FrameworkElement[] foot)`](../../launcher/app/PaintPost.cs#L76)
- [`PaintPost.Give(Shell s, PaintDoc d)`](../../launcher/app/PaintPost.cs#L83)
- [`PaintPost.Named(PaintDoc d)`](../../launcher/app/PaintPost.cs#L104)
- [`PaintPost.Show(Shell s, Action<string> shot)`](../../launcher/app/PaintPost.cs#L107): For the pictures of the windows.
- [`PaintPost.Ours(string file)`](../../launcher/app/PaintPost.cs#L115)
- [`PaintPost.Take(Shell s, string file, Action<PaintDoc> then)`](../../launcher/app/PaintPost.cs#L116)
- [`PaintPost.Add(Shell s, string file)`](../../launcher/app/PaintPost.cs#L117)
- [`PaintPost.Paste(Shell s, Action<PaintDoc> then)`](../../launcher/app/PaintPost.cs#L118)
- [`PaintPost.Take(Shell s, Func<PaintDoc> from, Action<PaintDoc> then)`](../../launcher/app/PaintPost.cs#L119)

## PaintShare.cs

[launcher/app/PaintShare.cs](../../launcher/app/PaintShare.cs), 136 lines

A livery to give away and to take in: as a picture that carries it, as one small file, or as a line of text. All three hold the same pack:

"GT5P", 1, the CRC-32 of the rest, then deflated: length, livery.json; how many pictures, and for each: length, PNG

Whoever sends one may have put anything into it. So there are no names of files in it (its pictures are numbered), every length is held against a limit before anything is read, the sizes of its pictures before they are opened, of a PNG only what draws goes on to Windows, and nothing is written before all of it was good. What is wrong with one ends as one line (PaintBad). What the sender had hidden stays with the sender.

- [`PaintBad.PaintBad(string line)`](../../launcher/app/PaintShare.cs#L20): Why it can't be opened: the name of the line that says it.
- [`PaintShare.Name(int i)`](../../launcher/app/PaintShare.cs#L31)
- [`PaintShare.Small(PaintDoc d)`](../../launcher/app/PaintShare.cs#L33): The player's own pictures that can be seen on it, by name; all of them smaller where they would be too much together.
- [`PaintShare.Same(string a, string b)`](../../launcher/app/PaintShare.cs#L47)
- [`PaintShare.Pack(PaintDoc d, List<KeyValuePair<string, byte[]>> small)`](../../launcher/app/PaintShare.cs#L48)
- [`PaintShare.Into(byte[] png, byte[] pack)`](../../launcher/app/PaintShare.cs#L59): The picture with the pack in it, just before its end.
- [`PaintShare.Code(byte[] pack)`](../../launcher/app/PaintShare.cs#L64): "": too long for a message.
- [`PaintShare.File1(string path)`](../../launcher/app/PaintShare.cs#L67)
- [`PaintShare.Any(byte[] f)`](../../launcher/app/PaintShare.cs#L72)
- [`PaintShare.Words(string s)`](../../launcher/app/PaintShare.cs#L74): The code, wherever in a text it stands and however it was broken into lines.
- [`PaintShare.Open(byte[] f)`](../../launcher/app/PaintShare.cs#L80)
- [`PaintShare.Read(byte[] f)`](../../launcher/app/PaintShare.cs#L81)
- [`PaintShare.Clean(byte[] f, out int w, out int h)`](../../launcher/app/PaintShare.cs#L99): Only the parts that draw it, each held against its own sum; everything else that may be in one (texts, a camera's notes, colour tables) goes.
- [`PaintShare.Out(byte[] f)`](../../launcher/app/PaintShare.cs#L117): What a picture carries.
- [`PaintShare.Starts(byte[] f, byte[] with)`](../../launcher/app/PaintShare.cs#L123)
- [`PaintShare.Get(byte[] f, int at)`](../../launcher/app/PaintShare.cs#L124)
- [`PaintShare.Set(byte[] f, int at, uint v)`](../../launcher/app/PaintShare.cs#L125)
- [`PaintShare.Int(Stream z, int v)`](../../launcher/app/PaintShare.cs#L126)
- [`PaintShare.Put(Stream z, byte[] b)`](../../launcher/app/PaintShare.cs#L127)
- [`PaintShare.Int(Stream z)`](../../launcher/app/PaintShare.cs#L128)
- [`PaintShare.Take(Stream z, int most)`](../../launcher/app/PaintShare.cs#L129)
- [`PaintShare.Bytes(Stream z, int n)`](../../launcher/app/PaintShare.cs#L130)
- [`PaintShare.Table()`](../../launcher/app/PaintShare.cs#L132)
- [`PaintShare.Crc(byte[] f, int at, int n)`](../../launcher/app/PaintShare.cs#L133)

## PaintStage.cs

[launcher/app/PaintStage.cs](../../launcher/app/PaintStage.cs), 292 lines

The livery editor's stage: the car, turned and painted with the mouse. What is picked has a frame that lies on the body; it is moved over the car from the door to the roof, stretched at its sides, sized at its corners, turned at its knob, and it holds on to the car's middle, the axles and the other layers. With the keyboard and a controller Ok takes hold of it: move, size, turn, then the car itself.

- [`PaintDeep.PaintDeep(PaintBody b)`](../../launcher/app/PaintStage.cs#L19)
- [`PaintDeep.Smooth(float[] o)`](../../launcher/app/PaintStage.cs#L35)
- [`PaintDeep.At(PaintSide s, double x, double y, double none)`](../../launcher/app/PaintStage.cs#L39)
- [`PaintDeep.Usual(PaintSide s)`](../../launcher/app/PaintStage.cs#L44)
- [`PaintStage.PaintStage(PaintDoc d, PaintBody b)`](../../launcher/app/PaintStage.cs#L53)
- [`PaintStage.Again(bool turn)`](../../launcher/app/PaintStage.cs#L63)
- [`PaintStage.Work()`](../../launcher/app/PaintStage.cs#L70)
- [`PaintStage.Work(bool full)`](../../launcher/app/PaintStage.cs#L71)
- [`PaintStage.Blit()`](../../launcher/app/PaintStage.cs#L79)
- [`PaintStage.Card(int w, int h)`](../../launcher/app/PaintStage.cs#L80)
- [`PaintStage.Card(PaintDoc d, PaintBody b, double yaw, int w, int h)`](../../launcher/app/PaintStage.cs#L81)
- [`PaintStage.Look(double yaw, double pitch, double far)`](../../launcher/app/PaintStage.cs#L88)
- [`PaintStage.Whole1()`](../../launcher/app/PaintStage.cs#L94)
- [`PaintStage.See(PaintSide s)`](../../launcher/app/PaintStage.cs#L95)
- [`PaintStage.Face(PaintLayer p)`](../../launcher/app/PaintStage.cs#L97): Turned so far that what is picked can be seen.
- [`PaintStage.Turn(double dx, double dy)`](../../launcher/app/PaintStage.cs#L98)
- [`PaintStage.Near(double k, Point at)`](../../launcher/app/PaintStage.cs#L99)
- [`PaintStage.Seen(PaintLayer p, out bool twin)`](../../launcher/app/PaintStage.cs#L106)
- [`PaintStage.Flat(PaintLayer q)`](../../launcher/app/PaintStage.cs#L110)
- [`PaintStage.Facing(PaintLayer q)`](../../launcher/app/PaintStage.cs#L112): How much it looks at the eye: 1 straight, below 0 away.
- [`PaintStage.Give(PaintLayer p, PaintLayer q, bool twin)`](../../launcher/app/PaintStage.cs#L113)
- [`PaintStage.Place(PaintLayer q, double hx, double hy, double flat, out Point at)`](../../launcher/app/PaintStage.cs#L115): A place of it on the screen: 0, 0 its middle, 1 its edge.
- [`PaintStage.Onto(Point at, PaintSide s, double flat, out Point p)`](../../launcher/app/PaintStage.cs#L117): A point of the screen on the flat place a side has there: x and y of the side.
- [`PaintStage.Knob(PaintLayer q, double flat, out Point k)`](../../launcher/app/PaintStage.cs#L122)
- [`PaintStage.Under(Point at)`](../../launcher/app/PaintStage.cs#L129): The layer under a point of the screen; what can be seen there goes before an empty corner.
- [`PaintStage.What(Point at)`](../../launcher/app/PaintStage.cs#L139)
- [`PaintStage.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/PaintStage.cs#L145)
- [`PaintStage.Down(Point at, int clicks)`](../../launcher/app/PaintStage.cs#L149)
- [`PaintStage.Mix(float[] c)`](../../launcher/app/PaintStage.cs#L162)
- [`PaintStage.OnMouseMove(MouseEventArgs e)`](../../launcher/app/PaintStage.cs#L163)
- [`PaintStage.Slant(int i)`](../../launcher/app/PaintStage.cs#L168)
- [`PaintStage.OnMouseLeave(MouseEventArgs e)`](../../launcher/app/PaintStage.cs#L169)
- [`PaintStage.Drag(Point at, bool shift, bool free)`](../../launcher/app/PaintStage.cs#L170)
- [`PaintStage.Carry(Point at, PaintLayer q, bool shift, bool free)`](../../launcher/app/PaintStage.cs#L190): Over the car: from the door to the bonnet or the roof it changes its side, and stays upright for who looks.
- [`PaintStage.Bounds(PaintLayer q, out double x0, out double x1, out double y0, out double y1)`](../../launcher/app/PaintStage.cs#L208)
- [`PaintStage.Snap(PaintLayer q)`](../../launcher/app/PaintStage.cs#L209)
- [`PaintStage.Best(double[] mine, List<double> all, double near, out double at)`](../../launcher/app/PaintStage.cs#L217)
- [`PaintStage.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/PaintStage.cs#L218)
- [`PaintStage.Up()`](../../launcher/app/PaintStage.cs#L219)
- [`PaintStage.OnMouseDown(MouseButtonEventArgs e)`](../../launcher/app/PaintStage.cs#L220)
- [`PaintStage.OnMouseUp(MouseButtonEventArgs e)`](../../launcher/app/PaintStage.cs#L222)
- [`PaintStage.OnMouseWheel(MouseWheelEventArgs e)`](../../launcher/app/PaintStage.cs#L226)
- [`PaintStage.Take(PaintLayer p, Func<PaintLayer, PaintLayer> add, MouseEventArgs e)`](../../launcher/app/PaintStage.cs#L229): One out of a drawer, taken with the mouse: it hangs on the pointer from here on.
- [`PaintStage.Set(PaintLayer p)`](../../launcher/app/PaintStage.cs#L232)
- [`PaintStage.Room(double bottom)`](../../launcher/app/PaintStage.cs#L240): The foot of the window is taken by something that high: the car goes up, and away if it stood whole.
- [`PaintStage.Set(PaintLayer p, Point at)`](../../launcher/app/PaintStage.cs#L241)
- [`PaintStage.Held(int h)`](../../launcher/app/PaintStage.cs#L249)
- [`PaintStage.Each(string what, Action<PaintLayer> a)`](../../launcher/app/PaintStage.cs#L250)
- [`PaintStage.Nudge(double right, double up)`](../../launcher/app/PaintStage.cs#L251)
- [`PaintStage.Grow(double w, double h)`](../../launcher/app/PaintStage.cs#L252)
- [`PaintStage.Roll(double d)`](../../launcher/app/PaintStage.cs#L253)
- [`PaintStage.On(NavKey k)`](../../launcher/app/PaintStage.cs#L254)
- [`PaintStage.Key(Key k, bool ctrl, bool shift)`](../../launcher/app/PaintStage.cs#L260)
- [`PaintStage.Marks.P(Color c, double w)`](../../launcher/app/PaintStage.cs#L270)
- [`PaintStage.Marks.Marks(PaintStage s)`](../../launcher/app/PaintStage.cs#L271)
- [`PaintStage.Marks.OnRender(DrawingContext dc)`](../../launcher/app/PaintStage.cs#L272)
- [`PaintStage.Marks.Line1(DrawingContext dc, Guide g)`](../../launcher/app/PaintStage.cs#L277)
- [`PaintStage.Marks.Frame(DrawingContext dc, PaintLayer p, Pen pen, bool handles)`](../../launcher/app/PaintStage.cs#L281)

## PaintStickers.cs

[launcher/app/PaintStickers.cs](../../launcher/app/PaintStickers.cs), 473 lines

The stickers of the livery editor: our own small drawings. Each is a list of pieces, the lowest first: colour what colour: A, B the layer's own two; K ink, W paper; or RRGGBB. With \~n it is a line of that width. what: a path, or c x y r (circle), e x y rx ry (ellipse), r x y w h round (box), l angle x y \<what\> (turned about x, y) A box of 100 high and 100 x the ratio wide.

- [`PaintStickers.Make()`](../../launcher/app/PaintStickers.cs#L434)
- [`PaintStickers.Make1()`](../../launcher/app/PaintStickers.cs#L435)
- [`PaintStickers.Of(string name)`](../../launcher/app/PaintStickers.cs#L440)
- [`PaintStickers.Ratio(string name)`](../../launcher/app/PaintStickers.cs#L441)
- [`PaintStickers.New(string name)`](../../launcher/app/PaintStickers.cs#L442)
- [`PaintStickers.D(string s)`](../../launcher/app/PaintStickers.cs#L443)
- [`PaintStickers.What(string s)`](../../launcher/app/PaintStickers.cs#L444)
- [`PaintStickers.Items(One o)`](../../launcher/app/PaintStickers.cs#L454)
- [`PaintStickers.Draw(DrawingContext dc, string name, Rect box, Color a, Color b, Color line, double edge)`](../../launcher/app/PaintStickers.cs#L460): edge: a border of that width all around it, as a cut-out sticker has it.

## PaintWorn.cs

[launcher/app/PaintWorn.cs](../../launcher/app/PaintWorn.cs), 90 lines

What the game sees of the liveries that are worn: a picture for each car (textures\\replace\\(Liveries on cars)) and the list of these cars (liveries\\.cars\\worn.txt, read by gt5\_modfiles.cpp). Brought up to date after every change and before the game starts, on a thread of its own; what is still right stays. A car wears one livery: of two, the one saved last.

- [`PaintWorn.Folder(Paths p)`](../../launcher/app/PaintWorn.cs#L16)
- [`PaintWorn.Jobs(Paths p, List<string> lost)`](../../launcher/app/PaintWorn.cs#L20): Each car with the livery it wears. lost: cars that have to be read from the disc first.
- [`PaintWorn.Stamps(Paths p)`](../../launcher/app/PaintWorn.cs#L35)
- [`PaintWorn.List(Paths p)`](../../launcher/app/PaintWorn.cs#L36)
- [`PaintWorn.Read(string f)`](../../launcher/app/PaintWorn.cs#L37)
- [`PaintWorn.Text(Paths p, List<Job> l)`](../../launcher/app/PaintWorn.cs#L38)
- [`PaintWorn.Had(string f)`](../../launcher/app/PaintWorn.cs#L39)
- [`PaintWorn.Due(Paths p)`](../../launcher/app/PaintWorn.cs#L42): Something isn't as it should be.
- [`PaintWorn.Work(Paths p, List<string> lost)`](../../launcher/app/PaintWorn.cs#L47)
- [`PaintWorn.Make(Hub A, Action done)`](../../launcher/app/PaintWorn.cs#L66): done: on the window's thread, once everything that was changed until now is in. A car that has to be read from the disc is read, when nothing is in the way.
- [`PaintWorn.Fetch(Hub A, List<string> lost)`](../../launcher/app/PaintWorn.cs#L80)
- [`PaintWorn.First(Hub A, Action then)`](../../launcher/app/PaintWorn.cs#L84)

## PartCurves.cs

[launcher/app/PartCurves.cs](../../launcher/app/PartCurves.cs), 92 lines

The curve of a wheel's or a controller's axis: four or five numbers of its file in GT5\\controls and the line they make.

- [`CurveView.OnRender(DrawingContext g)`](../../launcher/app/PartCurves.cs#L17)
- [`Curves.Curves(Hub a, Side s, List<Axis> l, Func<ControlFor> device, Func<string, double> live)`](../../launcher/app/PartCurves.cs#L43)
- [`Curves.Flush()`](../../launcher/app/PartCurves.cs#L48)
- [`Curves.Tick()`](../../launcher/app/PartCurves.cs#L49)
- [`Curves.Top()`](../../launcher/app/PartCurves.cs#L52): Above the rows: which axis, and its line.
- [`Curves.Go(int i)`](../../launcher/app/PartCurves.cs#L63)
- [`Curves.AsItIs()`](../../launcher/app/PartCurves.cs#L64)
- [`Curves.Same(double[] a, double[] b, bool pedal)`](../../launcher/app/PartCurves.cs#L65)
- [`Curves.Rows()`](../../launcher/app/PartCurves.cs#L67)

## PartKeys.cs

[launcher/app/PartKeys.cs](../../launcher/app/PartKeys.cs), 91 lines

The keyboard: which key does what (KeySet has the rules), and the port's own keys.

Settings: `GT5_MENU_KEY`, `PS3_WHEEL_MODEL`

- [`KeysPart.Open(Hub A)`](../../launcher/app/PartKeys.cs#L22)
- [`KeysPart.KeysPart(Hub a)`](../../launcher/app/PartKeys.cs#L23)
- [`KeysPart.Fill(string part)`](../../launcher/app/PartKeys.cs#L42)
- [`KeysPart.Add(string id, string name, string beside)`](../../launcher/app/PartKeys.cs#L50)
- [`KeysPart.Show()`](../../launcher/app/PartKeys.cs#L65)
- [`KeysPart.Stop()`](../../launcher/app/PartKeys.cs#L75)
- [`KeysPart.Wait(string id, bool more)`](../../launcher/app/PartKeys.cs#L76)
- [`KeysPart.Take(string k)`](../../launcher/app/PartKeys.cs#L82): k: the game's name of the key; null: one it doesn't know; Esc ends the waiting (it is the game's quit key).

## PartMusic.cs

[launcher/app/PartMusic.cs](../../launcher/app/PartMusic.cs), 119 lines

The player's own music: which folder plays where (GT5\_MUSIC\_\*\_DIR), and all of it as a small file for others (MusicLayout, without a song in it).

Settings: `GT5_MUSIC_DEALER_DIR`, `GT5_MUSIC_DEALER_KEEP`, `GT5_MUSIC_DIR`, `GT5_MUSIC_FINISH_AT`, `GT5_MUSIC_FINISH_DIR`, `GT5_MUSIC_GTAUTO_DIR`, `GT5_MUSIC_GTAUTO_KEEP`, `GT5_MUSIC_MENU_DIR`, `GT5_MUSIC_POSTRACE_DIR`, `GT5_MUSIC_PRERACE_DIR`, `GT5_MUSIC_RACE_DIR`, `GT5_MUSIC_REWARD_DIR`, `GT5_MUSIC_REWARD_KEEP`, `GT5_MUSIC_SLIDESHOW_DIR`, `GT5_MUSIC_TUNING_DIR`, `GT5_MUSIC_TUNING_KEEP`, `GT5_MUSIC_USEDCAR_DIR`, `GT5_MUSIC_USEDCAR_KEEP`

- [`MusicPart.Open(Hub A)`](../../launcher/app/PartMusic.cs#L26)
- [`MusicPart.MusicPart(Hub a)`](../../launcher/app/PartMusic.cs#L27)
- [`MusicPart.Name(string gt5, string dirSetting, string folder)`](../../launcher/app/PartMusic.cs#L43): How settings.bat names a folder: one inside the music folder the way that one is named, another with its whole path.
- [`MusicPart.Full(string v)`](../../launcher/app/PartMusic.cs#L49)
- [`MusicPart.Fill(string part)`](../../launcher/app/PartMusic.cs#L51)
- [`MusicPart.Set(string key, string keep, string to)`](../../launcher/app/PartMusic.cs#L87)
- [`MusicPart.Change()`](../../launcher/app/PartMusic.cs#L93)
- [`MusicPart.Export()`](../../launcher/app/PartMusic.cs#L100)
- [`MusicPart.Import()`](../../launcher/app/PartMusic.cs#L107)

## PartPad.cs

[launcher/app/PartPad.cs](../../launcher/app/PartPad.cs), 130 lines

The controller: which of its buttons is which of the PlayStation's, and the curves of its sticks and triggers. In a file of GT5\\controls: one for every controller, or one for this model where the player has several.

- [`PadPart.Open(Hub A)`](../../launcher/app/PartPad.cs#L20)
- [`PadPart.PadPart(Hub a)`](../../launcher/app/PartPad.cs#L21)
- [`PadPart.Lines()`](../../launcher/app/PartPad.cs#L49)
- [`PadPart.Fill(string part)`](../../launcher/app/PartPad.cs#L50)
- [`PadPart.Taken(Dictionary<string, string> l, string b)`](../../launcher/app/PartPad.cs#L66): A button that a line gave to another one leaves the one it had before (input\_layer.c).
- [`PadPart.Set(string b, string v)`](../../launcher/app/PartPad.cs#L71)
- [`PadPart.Export()`](../../launcher/app/PartPad.cs#L85)
- [`PadPart.Reset()`](../../launcher/app/PartPad.cs#L86)
- [`ControlShare.At(Side side, Action import, Action export, Action reset, out Btn e, out Btn r)`](../../launcher/app/PartPad.cs#L102)
- [`ControlShare.Export(Hub A, string name, string text)`](../../launcher/app/PartPad.cs#L110)
- [`ControlShare.Import(Hub A, Func<ControlFor, bool> had, Action<ControlFor> done)`](../../launcher/app/PartPad.cs#L118): had: something of the player's would no longer count; asked first.

## PartVersion.cs

[launcher/app/PartVersion.cs](../../launcher/app/PartVersion.cs), 99 lines

"?" \> Game version: which of Sony's versions of the game is here, another one, and packages of the player's own.

- [`GameVersions.Read(string text)`](../../launcher/app/PartVersion.cs#L15)
- [`GameVersions.Plain(string v)`](../../launcher/app/PartVersion.cs#L32)
- [`GameVersions.Offered()`](../../launcher/app/PartVersion.cs#L34): The versions the port was tried with, and the one that is here. The others in between: game\_version.ps1 -To.
- [`GameVersions.Region()`](../../launcher/app/PartVersion.cs#L38)
- [`VersionPart.Open(Hub A)`](../../launcher/app/PartVersion.cs#L53)

## PartWheel.cs

[launcher/app/PartWheel.cs](../../launcher/app/PartWheel.cs), 230 lines

The wheel: which part of which controller steers, brakes and shifts, its buttons and its curves. The controllers are read in a process of their own while this is open (WheelReader); WheelWork has the rules.

Settings: `PS3_WHEEL_FFB`, `PS3_WHEEL_MODEL`

- [`Meter.Meter()`](../../launcher/app/PartWheel.cs#L18)
- [`Meter.OnRender(DrawingContext g)`](../../launcher/app/PartWheel.cs#L20)
- [`Gauge.Gauge(Catch c)`](../../launcher/app/PartWheel.cs#L33)
- [`Gauge.On(NavKey k)`](../../launcher/app/PartWheel.cs#L40)
- [`WheelPart.Open(Hub A)`](../../launcher/app/PartWheel.cs#L57)
- [`WheelPart.WheelPart(Hub a)`](../../launcher/app/PartWheel.cs#L60)
- [`WheelPart.Close()`](../../launcher/app/PartWheel.cs#L82)
- [`WheelPart.Device()`](../../launcher/app/PartWheel.cs#L88)
- [`WheelPart.Live(string axis)`](../../launcher/app/PartWheel.cs#L89)
- [`WheelPart.Fill(string part)`](../../launcher/app/PartWheel.cs#L96)
- [`WheelPart.Join(string[] a, params string[] b)`](../../launcher/app/PartWheel.cs#L117)
- [`WheelPart.Part1(string x)`](../../launcher/app/PartWheel.cs#L120): Steering, a pedal, the shifter: how it stands now and the button that sets it.
- [`WheelPart.Button(string b)`](../../launcher/app/PartWheel.cs#L137)
- [`WheelPart.Hat(string b)`](../../launcher/app/PartWheel.cs#L146): The d-pad comes from the wheel's own unless buttons were named for it.
- [`WheelPart.Set(string part)`](../../launcher/app/PartWheel.cs#L148)
- [`WheelPart.Changed()`](../../launcher/app/PartWheel.cs#L156)
- [`WheelPart.Show()`](../../launcher/app/PartWheel.cs#L163)
- [`WheelPart.Live()`](../../launcher/app/PartWheel.cs#L177)
- [`WheelPart.Tick()`](../../launcher/app/PartWheel.cs#L192)
- [`WheelPart.Test()`](../../launcher/app/PartWheel.cs#L202): A gentle push both ways: 15 % of the wheel's full force at most (a direct-drive wheel's full force is a lot), less where less is set.
- [`WheelPart.Import()`](../../launcher/app/PartWheel.cs#L217)
- [`WheelPart.Export()`](../../launcher/app/PartWheel.cs#L222)
- [`WheelPart.Reset()`](../../launcher/app/PartWheel.cs#L223)

## Parts.cs

[launcher/app/Parts.cs](../../launcher/app/Parts.cs), 92 lines

NVIDIA DLSS, AMD FSR and Intel XeSS: files the port doesn't carry. Picking a value that needs them gets them (GT5\\\\scripts\\\\add\_dlss.ps1, add\_fsr.ps1, add\_xess.ps1).

Settings: `LD_AA`, `LD_FG_METHOD`

- [`Addon.Present()`](../../launcher/app/Parts.cs#L14)
- [`Parts.Parts(Hub a)`](../../launcher/app/Parts.cs#L21)
- [`Parts.Of(string id)`](../../launcher/app/Parts.cs#L50)
- [`Parts.For(string key, string value)`](../../launcher/app/Parts.cs#L53): What a value needs that isn't here yet; null: nothing.
- [`Parts.DlssLicence(string script)`](../../launcher/app/Parts.cs#L63): The release add\_dlss.ps1 fetches is pinned in the script itself ($Pin = @{ ... Tag = 'v310.9.16' ... }): the link names that one.
- [`Parts.Get(Addon a, Action ok, Action not)`](../../launcher/app/Parts.cs#L75)

## Party.cs

[launcher/app/Party.cs](../../launcher/app/Party.cs), 400 lines

Online parties from the lobby (a small service on the net): GT5Link.exe joins one and carries the game's LAN play between the members' PCs. The game plays as 127.77.0.\<player\> through .gt5\\party\\play-party.bat, which is play.bat with the party's LAN values after its settings.bat line (settings.bat sets the launcher's own, so the environment can't carry them). GT5Link runs hidden on its own: the launcher can close and open again and finds it by link.run (process id and start time). Leaving is its quit file.

Settings: `PS3_USER_NAME`

- [`Party.Party(Hub a)`](../../launcher/app/Party.cs#L24)
- [`Party.At(string name)`](../../launcher/app/Party.cs#L30)
- [`Party.Str(Dictionary<string, object> d, string k)`](../../launcher/app/Party.cs#L40)
- [`Party.Num(Dictionary<string, object> d, string k, int dflt)`](../../launcher/app/Party.cs#L41)
- [`Party.Yes(Dictionary<string, object> d, string k)`](../../launcher/app/Party.cs#L42)
- [`Party.Sub(Dictionary<string, object> d, string k)`](../../launcher/app/Party.cs#L43)
- [`Party.Game(out string region)`](../../launcher/app/Party.cs#L58): The Master Mod's LAN play is what a party plays: "EU 2.11 + Master Mod 2.0.0" from its mod\_installed.txt (mod: GT5\_2.11\_Master\_Mod\_2.0.0\_(EU-BCES00569)), and the region. Everybody in a party needs the same one.
- [`Party.Player()`](../../launcher/app/Party.cs#L85): The player's name as the others see it. A mod that changes car stats or replaces files of the game is on: it ends in "-mod", the same name the game shows (src/gt5\_carstats.cpp), at most 16 characters.
- [`Party.StatsOn()`](../../launcher/app/Party.cs#L86)
- [`Party.Tag(string n, bool mod)`](../../launcher/app/Party.cs#L87)
- [`Party.Ask()`](../../launcher/app/Party.cs#L100)
- [`Party.Take(Dictionary<string, object> d)`](../../launcher/app/Party.cs#L106)
- [`Party.Full(Dictionary<string, object> p)`](../../launcher/app/Party.cs#L121)
- [`Party.Other(Dictionary<string, object> p, string mine)`](../../launcher/app/Party.cs#L122)
- [`Party.Play(Dictionary<string, object> m)`](../../launcher/app/Party.cs#L126): A member's "play" from GT5Link: 3 in a race room, 2 in LAN Battle, 1 in the game, 0 not in it; an older link says nothing.
- [`Party.Place(Dictionary<string, object> m)`](../../launcher/app/Party.cs#L127)
- [`Party.Join(string code, string password)`](../../launcher/app/Party.cs#L135)
- [`Party.Create(string name, int slots, string password, string note, bool listed, bool cruise)`](../../launcher/app/Party.cs#L142)
- [`Party.Quote(string s)`](../../launcher/app/Party.cs#L154)
- [`Party.Start(List<string> args)`](../../launcher/app/Party.cs#L155)
- [`Party.Made(List<string> args)`](../../launcher/app/Party.cs#L173)
- [`Party.MakeLink()`](../../launcher/app/Party.cs#L190)
- [`Party.Starting()`](../../launcher/app/Party.cs#L199)
- [`Party.Launch(string args)`](../../launcher/app/Party.cs#L200)
- [`Party.Resume()`](../../launcher/app/Party.cs#L214): The launcher opened: the link that is already running, or, when it isn't but the party's session is still there (the PC restarted or slept), the link again: the same player number.
- [`Party.Back()`](../../launcher/app/Party.cs#L226)
- [`Party.Watch()`](../../launcher/app/Party.cs#L234)
- [`Party.Tick()`](../../launcher/app/Party.cs#L240)
- [`Party.Slow()`](../../launcher/app/Party.cs#L275): Never "connecting" for ever: past 45 seconds it can't be reached (an older GT5Link never says so).
- [`Party.NameOf(int slot)`](../../launcher/app/Party.cs#L288)
- [`Party.Way(Dictionary<string, object> m)`](../../launcher/app/Party.cs#L292): How a member is reached: "" when directly.
- [`Party.Kick(int slot)`](../../launcher/app/Party.cs#L303)
- [`Party.CheckHost()`](../../launcher/app/Party.cs#L310)
- [`Party.Invite()`](../../launcher/app/Party.cs#L312)
- [`Party.Leave()`](../../launcher/app/Party.cs#L314)
- [`Party.End(Dictionary<string, object> st)`](../../launcher/app/Party.cs#L333)
- [`Party.Words(string err)`](../../launcher/app/Party.cs#L348): The lobby's English answers (lobby\\src\\worker.js); another one as it is.
- [`Party.Bat()`](../../launcher/app/Party.cs#L369): play.bat for this party: the same file with HERE set to the GT5 folder (it runs from .gt5\\party) and the party's LAN values after the settings.bat line. Null when play.bat doesn't have those lines.
- [`Party.Lines(List<string> l, string gt5, string addr, List<string> peers, string id, int slot)`](../../launcher/app/Party.cs#L387)

## People.cs

[launcher/app/People.cs](../../launcher/app/People.cs), 71 lines

The people of the page Online: a round letter for each, the seats of a party, and the row of someone in it.

- [`People.Tone(string name)`](../../launcher/app/People.cs#L16): Always the same colour for the same name.
- [`People.One(string name, double size)`](../../launcher/app/People.cs#L22): name "": someone who doesn't show it.
- [`People.Seat(double size)`](../../launcher/app/People.cs#L28)
- [`People.Seats(IList<string> who, int slots, double size, int most)`](../../launcher/app/People.cs#L31): Who is there, one over the edge of the other, and "3 / 8".
- [`People.Table(string me, int seats, double size)`](../../launcher/app/People.cs#L41): One seat taken, the others free.
- [`Beside.Beside(FrameworkElement look, Value inner)`](../../launcher/app/People.cs#L53)
- [`Beside.Mark(bool on)`](../../launcher/app/People.cs#L57)
- [`Beside.On(NavKey k)`](../../launcher/app/People.cs#L58)
- [`PersonRow.PersonRow(string name, string under, Value v)`](../../launcher/app/People.cs#L65)

## PhoneDash.cs

[launcher/app/PhoneDash.cs](../../launcher/app/PhoneDash.cs), 322 lines

Phone dashboard: the page the game hands out in the home network (GT5\\src\\gt5\_dashboard.cpp). Here it is switched on, its address is shown with a code for the phone's camera, and Windows' firewall lets the phone in once the player says so.

Settings: `GT5_DASHBOARD`, `GT5_DASHBOARD_PORT`, `GT5_UNIT_SPEED`

- [`PhoneDash.Open(Shell s)`](../../launcher/app/PhoneDash.cs#L27)
- [`PhoneDash.Fill()`](../../launcher/app/PhoneDash.cs#L35)
- [`PhoneDash.Networks(bool look)`](../../launcher/app/PhoneDash.cs#L73): This PC's addresses in a home network: first the one the way out goes through (not a VPN's), 192.168.x before the others.
- [`PhoneDash.Look()`](../../launcher/app/PhoneDash.cs#L102)
- [`PhoneDash.Ask(string exe, int port)`](../../launcher/app/PhoneDash.cs#L110): What Windows' own list of rules says about the game's program (reading it needs no rights). Can't be read: nothing is said.
- [`PhoneDash.Get(object o, string name)`](../../launcher/app/PhoneDash.cs#L131)
- [`PhoneDash.Command(string exe, int port, bool blocked)`](../../launcher/app/PhoneDash.cs#L135): The rule: this program, this port, only from the same network. Windows asks the player once whether it may be written. An old "no" of the player's for the game goes first: it would count for more.
- [`PhoneDash.LetIn()`](../../launcher/app/PhoneDash.cs#L140)
- [`PhoneDash.Miles(Hub A)`](../../launcher/app/PhoneDash.cs#L158)
- [`PhoneDash.Phone(bool miles)`](../../launcher/app/PhoneDash.cs#L160): What the phone shows, drawn: the same places and colours as the page's own (gt5\_dashboard\_page.h).
- [`PhoneDash.Code(string text, double size)`](../../launcher/app/PhoneDash.cs#L179)
- [`PhoneDash.Show(Shell s, Action<string> shot)`](../../launcher/app/PhoneDash.cs#L199): For the pictures.
- [`Qr.Make(string text)`](../../launcher/app/PhoneDash.cs#L212)
- [`Qr.Put(List<bool> l, int v, int n)`](../../launcher/app/PhoneDash.cs#L248)
- [`Qr.Eye(bool[,] m, bool[,] used, int y0, int x0)`](../../launcher/app/PhoneDash.cs#L249)
- [`Qr.Turns(int mask, int y, int x)`](../../launcher/app/PhoneDash.cs#L258)
- [`Qr.Format(bool[,] m, int mask)`](../../launcher/app/PhoneDash.cs#L273): Which correction and which mask, twice.
- [`Qr.Penalty(bool[,] m)`](../../launcher/app/PhoneDash.cs#L285): What the eye of a camera finds hard: long stripes, blocks, what looks like a corner, too dark or too light.
- [`Qr.Rest(byte[] d)`](../../launcher/app/PhoneDash.cs#L306): Reed and Solomon's check bytes.

## PinkSlip.cs

[launcher/app/PinkSlip.cs](../../launcher/app/PinkSlip.cs), 231 lines

Pink slips: two of a party race for each other's car. The lobby keeps where the two are (/api/slip); car\_share.py moves the car, as a code only the winner is given. Nobody but the two can say who won, and both have to say the same before a car moves.

- [`PinkSlip.PinkSlip(Hub a)`](../../launcher/app/PinkSlip.cs#L23)
- [`PinkSlip.Str(Dictionary<string, object> d, string k)`](../../launcher/app/PinkSlip.cs#L29)
- [`PinkSlip.Load(string f)`](../../launcher/app/PinkSlip.cs#L30)
- [`PinkSlip.NameOf(int slot)`](../../launcher/app/PinkSlip.cs#L33)
- [`PinkSlip.Of(string k)`](../../launcher/app/PinkSlip.cs#L34)
- [`PinkSlip.Car(int slot)`](../../launcher/app/PinkSlip.cs#L39)
- [`PinkSlip.Agreed(int slot)`](../../launcher/app/PinkSlip.cs#L40)
- [`PinkSlip.Words(Dictionary<string, object> c)`](../../launcher/app/PinkSlip.cs#L42)
- [`PinkSlip.Noted(string k)`](../../launcher/app/PinkSlip.cs#L46): -- what this PC did for this slip, written the moment it happened: "car" and "name" put up, "given" the code the car left as, "took" the code a car came from. With them a second press only tells the lobby again
- [`PinkSlip.Note(string slipId, params string[] kv)`](../../launcher/app/PinkSlip.cs#L47)
- [`PinkSlip.Lobby(string op, Dictionary<string, object> extra, Action<bool> after)`](../../launcher/app/PinkSlip.cs#L55)
- [`PinkSlip.Look()`](../../launcher/app/PinkSlip.cs#L70)
- [`PinkSlip.Garage()`](../../launcher/app/PinkSlip.cs#L71)
- [`PinkSlip.ForSlip(Dictionary<string, object> c)`](../../launcher/app/PinkSlip.cs#L78)
- [`PinkSlip.Put(string op)`](../../launcher/app/PinkSlip.cs#L79)
- [`PinkSlip.Give()`](../../launcher/app/PinkSlip.cs#L86): The loser: the car leaves as a code (a backup first, by the script), then the code goes to the lobby.
- [`PinkSlip.Take()`](../../launcher/app/PinkSlip.cs#L102): The winner: the code only the winner is shown, and only the car that was put up.
- [`PinkSlip.Open(Shell s)`](../../launcher/app/PinkSlip.cs#L111)
- [`PinkSlip.Stand(Dictionary<string, object> slip, List<Dictionary<string, object>> members, int me)`](../../launcher/app/PinkSlip.cs#L113): Pictures and tests: how it stands, without a lobby.
- [`PinkSlip.Show(Shell s)`](../../launcher/app/PinkSlip.cs#L114)
- [`PinkSlip.Sign()`](../../launcher/app/PinkSlip.cs#L124)
- [`PinkSlip.Fill(Shell s, StackPanel box)`](../../launcher/app/PinkSlip.cs#L125)
- [`PinkSlip.Corner(string who, Dictionary<string, object> car, string id, string none)`](../../launcher/app/PinkSlip.cs#L202): One of the two: who, and the car put up. id: a car of this garage, which has the game's own picture.
- [`PinkSlip.Choose(Shell s)`](../../launcher/app/PinkSlip.cs#L220): Only what can be given away.

## PlayerCard.cs

[launcher/app/PlayerCard.cs](../../launcher/app/PlayerCard.cs), 138 lines

Mods \> Player card: what the others in a LAN room or an online party see of this player on "Basic Info" (GT5\_ROOM\_CARD; the game's side is GT5/src/gt5\_room.cpp). Kept beside settings.bat in player\\: card.txt (UTF-8, "flag=" and "text=") and card.bmp, 192 x 108 and 24 bits.

Settings: `GT5_ROOM_CARD`, `PS3_USER_NAME`

- [`PlayerCard.Open(Shell s)`](../../launcher/app/PlayerCard.cs#L21)
- [`PlayerCard.Card.Card(Shell s, Action again)`](../../launcher/app/PlayerCard.cs#L36)
- [`PlayerCard.Card.Levels()`](../../launcher/app/PlayerCard.cs#L47): From the save in the game, as the room shows them.
- [`PlayerCard.Card.View(BitmapSource pic, bool on)`](../../launcher/app/PlayerCard.cs#L57): As the others see it.
- [`PlayerCard.Card.Into(StackPanel p, Action more)`](../../launcher/app/PlayerCard.cs#L75): more: rows of the page's own, after these.
- [`PlayerCard.Card.Land(string code)`](../../launcher/app/PlayerCard.cs#L100): The country's name in the language Windows speaks.
- [`PlayerCard.Card.Write()`](../../launcher/app/PlayerCard.cs#L101)
- [`PlayerCard.Card.Do(Action what)`](../../launcher/app/PlayerCard.cs#L102)
- [`PlayerCard.Card.Pick()`](../../launcher/app/PlayerCard.cs#L108)
- [`PlayerCard.Card.Now()`](../../launcher/app/PlayerCard.cs#L114)
- [`PlayerCard.Small(byte[] file)`](../../launcher/app/PlayerCard.cs#L122): The middle of a picture at 16 : 9, as a plain .bmp of W x H.

## Poster.cs

[launcher/app/Poster.cs](../../launcher/app/Poster.cs), 236 lines

The launcher's printed side: coloured paper, framed prints of the drawn pictures (Art.cs), the band at the top of a page, the large poster on the Mods page, and the driver on the Play page.

Settings: `PS3_USER_NAME`

- [`Paper.Solid(int c)`](../../launcher/app/Poster.cs#L28)
- [`Paper.Of(string id)`](../../launcher/app/Poster.cs#L29)
- [`Paper.On(string id)`](../../launcher/app/Poster.cs#L31): What is written on it: cream, or ink where the paper is light.
- [`Paper.Sheet(string id)`](../../launcher/app/Poster.cs#L33)
- [`Paper.Sheet(int colour)`](../../launcher/app/Poster.cs#L35): A paper of any colour (a team's), and what is legible on it.
- [`Paper.On(int c)`](../../launcher/app/Poster.cs#L36)
- [`Paper.Sheet(string id, int c)`](../../launcher/app/Poster.cs#L37)
- [`Paper.Part(int c, double v)`](../../launcher/app/Poster.cs#L55)
- [`Print.Print(double wide, double edge, double turn)`](../../launcher/app/Poster.cs#L62)
- [`Print.Print(string id, double wide, double edge, double turn, Visual where)`](../../launcher/app/Poster.cs#L68)
- [`Print.With(string id)`](../../launcher/app/Poster.cs#L69)
- [`Print.Show(string id, Visual where)`](../../launcher/app/Poster.cs#L70)
- [`Band.Band(string id, string title)`](../../launcher/app/Poster.cs#L78)
- [`Band.Band(string id, string title, List<string> prints, Visual where)`](../../launcher/app/Poster.cs#L88): The Mods page's: its cards' own prints at the right, the parts are below it.
- [`Band.Turn(string id, string title)`](../../launcher/app/Poster.cs#L93)
- [`Hero.Hero(Page p, List<ModCard> l, Action opened)`](../../launcher/app/Poster.cs#L106)
- [`Hero.Go(int i, int way)`](../../launcher/app/Poster.cs#L122)
- [`Hero.On(NavKey k)`](../../launcher/app/Poster.cs#L155)
- [`Hero.Look()`](../../launcher/app/Poster.cs#L161)
- [`Pinned.Pinned(Page p, ModCard c, double wide, double turn)`](../../launcher/app/Poster.cs#L168)
- [`Pinned.Look()`](../../launcher/app/Poster.cs#L174)
- [`Lift.To(FrameworkElement e, double size, double y)`](../../launcher/app/Poster.cs#L186)
- [`Driver.Driver(Shell s)`](../../launcher/app/Poster.cs#L203)
- [`Driver.Stamp(Hub A)`](../../launcher/app/Poster.cs#L204)
- [`Driver.Fresh()`](../../launcher/app/Poster.cs#L209)
- [`Driver.Fill(Dictionary<string, object> r)`](../../launcher/app/Poster.cs#L216)
- [`Driver.Look()`](../../launcher/app/Poster.cs#L233)

## Program.cs

[launcher/app/Program.cs](../../launcher/app/Program.cs), 237 lines

The start: which of its jobs this program was started for.

## PspCars.cs

[launcher/app/PspCars.cs](../../launcher/app/PspCars.cs), 125 lines

The PSP's cars (the game keeps them for Arcade Mode): into GT Mode as Special Car Coupons, once each, and which of them Arcade Mode has. GT5\\scripts\\psp\_cars.py does the work on the save.

Settings: `GT5_PSP_CARS`

- [`PspCars.PspCars(Shell s)`](../../launcher/app/PspCars.cs#L16)
- [`PspCars.Open(Shell s)`](../../launcher/app/PspCars.cs#L17)
- [`PspCars.Show(Shell s, Action<string> shot)`](../../launcher/app/PspCars.cs#L23)
- [`PspCars.Put(FrameworkElement e)`](../../launcher/app/PspCars.cs#L31)
- [`PspCars.Read()`](../../launcher/app/PspCars.cs#L32)
- [`PspCars.None()`](../../launcher/app/PspCars.cs#L46): Nothing brought over yet: how it goes.
- [`PspCars.Start()`](../../launcher/app/PspCars.cs#L58): What is ticked as the page opens: nothing, or what Arcade Mode has.
- [`PspCars.Free(Dictionary<string, object> c)`](../../launcher/app/PspCars.cs#L59)
- [`PspCars.Made(Dictionary<string, object> c)`](../../launcher/app/PspCars.cs#L60)
- [`PspCars.Fill(bool top)`](../../launcher/app/PspCars.cs#L67)
- [`PspCars.Count()`](../../launcher/app/PspCars.cs#L73)
- [`PspCars.Make()`](../../launcher/app/PspCars.cs#L79)
- [`PspCars.Go()`](../../launcher/app/PspCars.cs#L99)
- [`PspCars.Arcade()`](../../launcher/app/PspCars.cs#L106): First the ones that leave Arcade Mode, then the ones that come: there is room for them.
- [`PspCars.Change(string[] args, string say, string number, Action then)`](../../launcher/app/PspCars.cs#L113)

## PspDriver.cs

[launcher/app/PspDriver.cs](../../launcher/app/PspDriver.cs), 165 lines

A PSP on the USB cable for the game's Portable Garage: gives it Windows' own WinUSB driver (--psp-driver), with no window.

- [`PspDriver.Run(string[] args)`](../../launcher/app/PspDriver.cs#L65)
- [`PspDriver.Admin()`](../../launcher/app/PspDriver.cs#L71)
- [`PspDriver.Property(IntPtr set, ref DevInfo dev, uint prop)`](../../launcher/app/PspDriver.cs#L73)
- [`PspDriver.Pick(IntPtr set, IntPtr dev, out DrvInfo found)`](../../launcher/app/PspDriver.cs#L80): Windows' WinUSB driver in the list for this device, or for none at all (the check).
- [`PspDriver.DriverIds(IntPtr set, IntPtr dev, ref DrvInfo d)`](../../launcher/app/PspDriver.cs#L98): SP\_DRVINFO\_DETAIL\_DATA\_W, read by place: section, file and description, then the hardware ids.
- [`PspDriver.Check()`](../../launcher/app/PspDriver.cs#L113)
- [`PspDriver.Install()`](../../launcher/app/PspDriver.cs#L122)

## RaceHome.cs

[launcher/app/RaceHome.cs](../../launcher/app/RaceHome.cs), 103 lines

The race maker's first page: the races one has made, and ready ones to begin with: fields that make a close race, on a track they suit.

- [`RaceHome.Any(string s, params string[] of)`](../../launcher/app/RaceHome.cs#L15)
- [`RaceHome.In(Car c, params string[] of)`](../../launcher/app/RaceHome.cs#L16)
- [`RaceHome.Race1(Car c)`](../../launcher/app/RaceHome.cs#L17)
- [`RaceHome.Field(List<Car> all, Predicate<Car> of, int seed, int Many = 16)`](../../launcher/app/RaceHome.cs#L34): Out of the cars of a kind the sixteen in a row of strength that are closest together; of the same name only one.
- [`RaceHome.Made(string name, string track, int laps, string time, string weather, List<Car> cars)`](../../launcher/app/RaceHome.cs#L44)
- [`RaceHome.Show(Shell s, Action<string> shot)`](../../launcher/app/RaceHome.cs#L52)
- [`RaceHome.Open(Shell s)`](../../launcher/app/RaceHome.cs#L53)
- [`RaceHome.Track(string t)`](../../launcher/app/RaceHome.cs#L84)
- [`RaceHome.Luck(Hub A)`](../../launcher/app/RaceHome.cs#L86): A race nobody chose: any track, any strength, cars that are about as strong.
- [`RaceHome.Mine(Shell s, ModInfo m, Action again)`](../../launcher/app/RaceHome.cs#L91)

## RaceRules.cs

[launcher/app/RaceRules.cs](../../launcher/app/RaceRules.cs), 82 lines

Race rules: what happens in a race and when. Each set is a mod with a rules.txt (docs/RACE-RULES.md, src/gt5\_rules.h reads it) and is switched like every mod. The player's own are written in the PC's text editor; the game takes a saved file at once, also in a race.

- [`RaceRules.Is(string dir)`](../../launcher/app/RaceRules.cs#L22)
- [`RaceRules.Comes(ModInfo m)`](../../launcher/app/RaceRules.cs#L23)
- [`RaceRules.Said(string dir, string words)`](../../launcher/app/RaceRules.cs#L25): The words as texts.txt beside it has them in the player's language; else as they are.
- [`RaceRules.Show(Shell s, Action<string> shot)`](../../launcher/app/RaceRules.cs#L36)
- [`RaceRules.Open(Shell s)`](../../launcher/app/RaceRules.cs#L37)
- [`RaceRules.One(Shell s, RowList p, ModInfo m, Action again)`](../../launcher/app/RaceRules.cs#L54)
- [`RaceRules.Write(Hub A, string file)`](../../launcher/app/RaceRules.cs#L65)
- [`RaceRules.New(Hub A, string title, string rules, string from = null)`](../../launcher/app/RaceRules.cs#L67): A mod of the player's own, open in the editor. Four letters at the end: two players' never have the same name.

## RealArt.cs

[launcher/app/RealArt.cs](../../launcher/app/RealArt.cs), 111 lines

"Pictures: From my game" (GT5\_LAUNCHER\_ART=game): the cards show a track and a car of the player's own disc in the place of the drawings, put together here like a photo: the track out of focus, the car in front of it. Nothing of the game is part of the launcher.

Settings: `GT5_LAUNCHER_ART`

- [`RealArt.Of(Hub a)`](../../launcher/app/RealArt.cs#L16)
- [`RealArt.Row(string id)`](../../launcher/app/RealArt.cs#L34)
- [`RealArt.Card(string id, int w)`](../../launcher/app/RealArt.cs#L41): The card's picture, w pixels wide and 9/16 of it high; null: the drawing.
- [`RealArt.Band(string id)`](../../launcher/app/RealArt.cs#L49): The drawing at the right of a page's band.
- [`RealArt.Home(string hour)`](../../launcher/app/RealArt.cs#L55): The Play page before there is a picture of the player's own race.
- [`RealArt.Photo(BitmapSource track, BitmapSource car, int w, int h)`](../../launcher/app/RealArt.cs#L62)
- [`RealArt.Photo(BitmapSource track, BitmapSource car, int w, int h, double share, double foot)`](../../launcher/app/RealArt.cs#L64): The track fills it; with a car in front it is out of focus. share: how much of the width the car has; foot: where it stands, from the top.
- [`RealArt.Clear(BitmapSource car)`](../../launcher/app/RealArt.cs#L96): The game's photo of a car has a breath of black all over it, for the game's own dark pages: taken off, what is darker (the shadow under it) stays.

## Reporter.cs

[launcher/app/Reporter.cs](../../launcher/app/Reporter.cs), 44 lines

The report a player can save (Reports.cs makes it) and the page it is sent in on. Nothing is ever sent by the launcher.

- [`Reporter.Reporter(Hub a)`](../../launcher/app/Reporter.cs#L13)
- [`Reporter.Make(RunVerdict v)`](../../launcher/app/Reporter.cs#L16): One ZIP on the desktop, shown in Explorer; page: then GitHub's form with a title, the version and the PC's parts in it.
- [`Reporter.Save()`](../../launcher/app/Reporter.cs#L17)
- [`Reporter.Make(RunVerdict v, bool page)`](../../launcher/app/Reporter.cs#L18)

## Reports.cs

[launcher/app/Reports.cs](../../launcher/app/Reports.cs), 1369 lines

How a run ended, and the report about it.

Settings: `LD_AA`, `LD_FRAMEGEN`, `LD_HDR`, `LD_REFLECTIONS`, `LD_RES_TARGET`, `LD_SHADOWS`

In the log: `[cpu]`, `[freeze]`, `[gpu]`, `[rsx]`, `[win]`

- [`GameReport.Get(string key)`](../../launcher/app/Reports.cs#L60)
- [`HangWatch.HangWatch(string path)`](../../launcher/app/Reports.cs#L82)
- [`HangWatch.Poll()`](../../launcher/app/Reports.cs#L83)
- [`StartTrouble.Look(Seen s, string l)`](../../launcher/app/Reports.cs#L158)
- [`StartTrouble.FirstStall(string l)`](../../launcher/app/Reports.cs#L167): The game's report "stopped before the first picture" in play.err (runtime freeze\_report.inc).
- [`StartTrouble.MissingRuntime(Paths p)`](../../launcher/app/Reports.cs#L173): The runtime files neither Windows nor gt5.exe's folder has ("" when all are there).
- [`StartTrouble.SfoValue(string path, string key)`](../../launcher/app/Reports.cs#L190): A string value of a PARAM.SFO ("" when it can't be read).
- [`StartTrouble.ModOtherVersion(Paths p)`](../../launcher/app/Reports.cs#L214): A game whose installed mod (USRDIR\\mod\_installed.txt) was made for another game update than the one it is at now: { the game's update, the mod's }, else null.
- [`StartTrouble.OverlayOf(string file)`](../../launcher/app/Reports.cs#L240)
- [`StartTrouble.Why(Paths p, RunVerdict v, bool vulkan, GpuInfo gpu)`](../../launcher/app/Reports.cs#L248): The key and its {0} for a run, or null. vulkan: the Vulkan renderer is the one chosen; gpu: this PC's cards.
- [`StartTrouble.Line(Paths p, RunVerdict v, bool vulkan, GpuInfo gpu, out string key)`](../../launcher/app/Reports.cs#L284): The report line's sentence, or null (the line keeps its own).
- [`ProblemReport.AgainSeconds(string l)`](../../launcher/app/Reports.cs#L316): "\[HANG\] flips again (flip 1826) after 18 s without one": 18 (0 when the line doesn't say).
- [`ProblemReport.RunKey(string err)`](../../launcher/app/Reports.cs#L337): Which run: play.err's first 4 KB (its thread ids and times differ every run), and its time when shorter.
- [`ProblemReport.Classify(string err, int? code, double seconds)`](../../launcher/app/Reports.cs#L352): How a run ended from its log and exit code alone (as before the game wrote report files of its own).
- [`ProblemReport.LastRun(Paths p)`](../../launcher/app/Reports.cs#L360): The last run (play.err), looked at later: at the launcher's start, or for a report saved from Help.
- [`ProblemReport.Classify(Paths p, string err, int? code, double seconds, DateTime since)`](../../launcher/app/Reports.cs#L370): p given: the game's own report files of the run count too (FindReports: the ones play.err names, and the others written at or after since that weren't dealt with before).
- [`ProblemReport.CpuLine(string l)`](../../launcher/app/Reports.cs#L482): src/gt5\_cpuguard.c's line when it stopped the game at its start: "\[cpu\] built for avx2; this processor lacks AVX2 ... (it has ...)
- [`ProblemReport.CpuRefused(Paths p)`](../../launcher/app/Reports.cs#L489): That line in play.err's first lines, and gt5.exe not built since: what CpuLine says, else 0. (update.ps1's Test-OtherCpuBuild asks the same, so Update now builds the game again even on the same version.)
- [`ProblemReport.KindText(RunVerdict v)`](../../launcher/app/Reports.cs#L508)
- [`ProblemReport.ReportKey(string name)`](../../launcher/app/Reports.cs#L515)
- [`ProblemReport.FindReports(Paths p, DateTime since, ICollection<string> named, bool skipSeen)`](../../launcher/app/Reports.cs#L520): The report files in GT5\\logs of one run: those named (by file name, from play.err's "\[freeze\] report written:" lines) and those written at or after since
- [`ProblemReport.ReadReport(FileInfo f, DateTime made)`](../../launcher/app/Reports.cs#L554): Its header ("key: value" lines after the first, to the first "== " section) and whether it has an "== after" section. One that can't be read (still being written, say) keeps only its name: it still goes in the ZIP.
- [`ProblemReport.RunReports(Paths p, RunVerdict v)`](../../launcher/app/Reports.cs#L580): A verdict's report files: the ones it was given (Classify), else for a line shown while the game ran, the ones written since that run started.
- [`ProblemReport.MarkOldReports(Paths p, DateTime before)`](../../launcher/app/Reports.cs#L587): A new run starts: the report files already there belong to runs before it (dealt with: MarkSeen).
- [`ProblemReport.LogReports(Paths p, RunVerdict v, string when)`](../../launcher/app/Reports.cs#L602): launcher.log: each report file of the game a verdict found (its name and kind: no folder).
- [`ProblemReport.CodeText(int c)`](../../launcher/app/Reports.cs#L608)
- [`ProblemReport.ReadBytes(Stream s, int n)`](../../launcher/app/Reports.cs#L614)
- [`ProblemReport.ReadLines(string path)`](../../launcher/app/Reports.cs#L625): A log's lines: each one UTF-8 when it is, else in Windows' own code page (the game writes paths through both), without NULs. Of a huge log, the first 16 MB and the last 48 MB. Open while the game writes it.
- [`ProblemReport.Split(byte[] b, List<string> into, bool skipFirst)`](../../launcher/app/Reports.cs#L647)
- [`ProblemReport.Decode(byte[] b, int at, int n)`](../../launcher/app/Reports.cs#L661)
- [`ProblemReport.ReadText(string path)`](../../launcher/app/Reports.cs#L675)
- [`ProblemReport.Tail(string path, int count)`](../../launcher/app/Reports.cs#L681)
- [`ProblemReport.Excerpt(List<string> lines, long fullChars, int head, int tail)`](../../launcher/app/Reports.cs#L694): The parts of a log that matter, when the whole is too long: the start (version, graphics card, settings), every crash and freeze report whole, the lines naming the PC's parts and settings wherever they are, and the end.
- [`ProblemReport.InstallDir(Paths p)`](../../launcher/app/Reports.cs#L734): The folder a report keeps as %INSTALL%: the install folder, or a bare GT5 folder by itself.
- [`ProblemReport.Save(Paths p, RunVerdict v, string dir, Scrubber sc)`](../../launcher/app/Reports.cs#L741): The report as one ZIP named GT5-report-\<date\>-\<time\>.zip in dir (null: the desktop, else GT5\\logs\\reports); its path. sc null: this PC's names and folders are taken out.
- [`ProblemReport.Entries(Paths p, RunVerdict v, Scrubber sc, long full, int head, int tail)`](../../launcher/app/Reports.cs#L775)
- [`ProblemReport.Bounded(List<string> lines, long chars)`](../../launcher/app/Reports.cs#L823): A report file within chars characters: whole when it fits, else its start (the header and the first sections: two thirds) and its end (a third), what is left out counted where it was.
- [`ProblemReport.Summary(Paths p, RunVerdict v)`](../../launcher/app/Reports.cs#L857)
- [`ProblemReport.WindowsName(bool build)`](../../launcher/app/Reports.cs#L896)
- [`ProblemReport.CpuName()`](../../launcher/app/Reports.cs#L914)
- [`ProblemReport.MemoryText()`](../../launcher/app/Reports.cs#L928)
- [`ProblemReport.Setup(Paths p, Settings s)`](../../launcher/app/Reports.cs#L941): What a stop is compared by from one run to the next: the version, each graphics card with its driver, and the settings the card feels most.
- [`ProblemReport.Graphics()`](../../launcher/app/Reports.cs#L956): Each graphics card with its driver version (Windows' list of display drivers), else the names DXGI gives.
- [`ProblemReport.Clip(string s, int n)`](../../launcher/app/Reports.cs#L984)
- [`ProblemReport.IssueUrl(Paths p, RunVerdict v, GpuInfo g)`](../../launcher/app/Reports.cs#L989): GitHub's new-issue form for a problem, with a title and the version and the PC's parts filled in, and when the game left a report file of its own, a few words from its header (NoteText), else the log's own lines saying ...
- [`ProblemReport.CrashText(Scrubber sc, RunVerdict v)`](../../launcher/app/Reports.cs#L1019): The log's lines that name the place a crash happened (\[CRASH\], \[ABORT\], \[sweep\], and \[exit\]: who ended the process), through the scrubber, anything like a path left out; 600 characters at most.
- [`ProblemReport.NoteText(Scrubber sc, List<GameReport> reports)`](../../launcher/app/Reports.cs#L1038): The newest report file that says how the run ended: its kind, summary, where, renderer and release, one a line, through the scrubber, anything like a path left out; 600 characters at most. "" when there is none.
- [`ProblemReport.SeenFile(Paths p)`](../../launcher/app/Reports.cs#L1060)
- [`ProblemReport.Seen(Paths p, string key)`](../../launcher/app/Reports.cs#L1061)
- [`ProblemReport.SeenKeys(Paths p)`](../../launcher/app/Reports.cs#L1067)
- [`ProblemReport.MarkSeen(Paths p, string key)`](../../launcher/app/Reports.cs#L1073)
- [`ProblemReport.MarkSeen(Paths p, RunVerdict v)`](../../launcher/app/Reports.cs#L1078): A run's line used or dismissed: the run, and the game's report files of it.
- [`ProblemReport.MarkSeen(Paths p, List<string> keys)`](../../launcher/app/Reports.cs#L1085): (60 kept: a run and its up to 3 report files, and up to 10 report files at once marked at a new run's start.)
- [`ProblemReport.Log(Paths p, string line)`](../../launcher/app/Reports.cs#L1103): GT5\\logs\\launcher.log: what the launcher saw of each run (start, end, exit code), a few lines a run; it goes into the report.
- [`Scrubber.ThisPc(string install)`](../../launcher/app/Reports.cs#L1142)
- [`Scrubber.Scrubber(string install, string profile, string user, string[] pcs)`](../../launcher/app/Reports.cs#L1159)
- [`Scrubber.Apply(string text)`](../../launcher/app/Reports.cs#L1186)
- [`Scrubber.Add(string pattern, string to)`](../../launcher/app/Reports.cs#L1192)
- [`Scrubber.Add(string pattern, MatchEvaluator ev)`](../../launcher/app/Reports.cs#L1193)
- [`Scrubber.Folder(string path, string to)`](../../launcher/app/Reports.cs#L1196): A folder's path as a pattern: either slash, doubled ones too (as in JSON), any case.
- [`Scrubber.Forms(string path)`](../../launcher/app/Reports.cs#L1206): The path as given, its short (8.3) and long forms: longest first.
- [`Scrubber.Name(string n, string to)`](../../launcher/app/Reports.cs#L1220): A name anywhere, as a whole word (a name in another script: wherever it is).
- [`Scrubber.InUserFolder(Match m)`](../../launcher/app/Reports.cs#L1233)
- [`Scrubber.KeepFile(Match m)`](../../launcher/app/Reports.cs#L1247): \<folder\>, with the file name when the path ends in one.
- [`MiniZip.ReadAll(Stream s, byte[] b, int n)`](../../launcher/app/Reports.cs#L1260)
- [`MiniZip.Central(FileStream fs, List<string> names)`](../../launcher/app/Reports.cs#L1268): Each entry: \[method, crc, packed size, size, local header offset, flags\]; its name in names.
- [`MiniZip.Names(string path)`](../../launcher/app/Reports.cs#L1302)
- [`MiniZip.Crc(byte[] d)`](../../launcher/app/Reports.cs#L1316)
- [`MiniZip.Write(string path, List<KeyValuePair<string, byte[]>> files)`](../../launcher/app/Reports.cs#L1329)

## Rivals.cs

[launcher/app/Rivals.cs](../../launcher/app/Rivals.cs), 199 lines

Rivals: twelve drivers to beat one after the other, each car for the taking once its driver is beaten. GT5\\scripts\\career\_race.py makes the races and reads who won; the race that is next stands in GT Mode's first A-Spec event, and the game takes it from there by itself.

- [`CareerRaces.Next()`](../../launcher/app/Rivals.cs#L21)
- [`CareerRaces.Ask(Hub A, Action<Answer> ok, params string[] args)`](../../launcher/app/Rivals.cs#L22)
- [`CareerRaces.One(Hub A, Action<Answer> ok, string[] args)`](../../launcher/app/Rivals.cs#L26)
- [`CareerRaces.Change(Hub A, Action<Answer> ok, params string[] args)`](../../launcher/app/Rivals.cs#L36)
- [`CareerRaces.Switch(Hub A, RowList p, string kind, bool on, Action<Answer> then)`](../../launcher/app/Rivals.cs#L38): The switch, with the place in the game under it.
- [`CareerRaces.Laps(Dictionary<string, object> r)`](../../launcher/app/Rivals.cs#L44)
- [`RaceLook.Map(Paths p, string track, double w, double h)`](../../launcher/app/Rivals.cs#L54): The map on its own card; without the picture the card holds the name alone.
- [`RaceLook.Fade()`](../../launcher/app/Rivals.cs#L62)
- [`RaceLook.Scene(Paths p, string track, Car car, double w, double h)`](../../launcher/app/Rivals.cs#L64): A track: its photo with the map in a corner, or the map alone; with a car: the car on it. What is there is drawn.
- [`RaceLook.Bar(string name, int of100, double w)`](../../launcher/app/Rivals.cs#L78)
- [`RaceLook.Time(long ms)`](../../launcher/app/Rivals.cs#L84)
- [`RaceLook.InGame(Shell s, StackPanel into, string kind, bool on, Action<Answer> then)`](../../launcher/app/Rivals.cs#L86): The place in the game with the switch, and the way there while the game isn't running.
- [`Helmet.Of(int n)`](../../launcher/app/Rivals.cs#L103)
- [`Helmet.B(int c)`](../../launcher/app/Rivals.cs#L108)
- [`Helmet.Back(int n)`](../../launcher/app/Rivals.cs#L109)
- [`Helmet.Helmet(int n, double size, bool pale)`](../../launcher/app/Rivals.cs#L110)
- [`Helmet.OnRender(DrawingContext g)`](../../launcher/app/Rivals.cs#L111)
- [`Rivals.Face.Face(int n, string name, string state, bool there, bool now, double w, Action a)`](../../launcher/app/Rivals.cs#L134)
- [`Rivals.Face.Look()`](../../launcher/app/Rivals.cs#L141)
- [`Rivals.Show(Shell s, Action<string> shot)`](../../launcher/app/Rivals.cs#L143)
- [`Rivals.Open(Shell s)`](../../launcher/app/Rivals.cs#L145)
- [`Rivals.Hero(Shell s, Dictionary<string, object> r, bool there, int next, int all, Action<Answer> show, ...)`](../../launcher/app/Rivals.cs#L173): The one who is looked at: the car, who it is, the race, and what to do now.

## Rows.cs

[launcher/app/Rows.cs](../../launcher/app/Rows.cs), 484 lines

What the rows of the settings pages do. Which rows there are, their names and values are written in one place for this launcher and the game's own menu (GT5/config/settings.toml; SettingsTable.cs is made from it): nothing here knows a setting by name except where only this PC knows the values (its screens' sizes and rates, its monitors) or a value needs something fetched first.

Settings: `GT5_LAUNCHER_LANG`, `GT5_LAUNCHER_PICTURE`, `GT5_LOOK_FILE`, `GT5_LOOK_LUT`, `GT5_MENU_LANG`, `LD_AA`, `LD_AA_PLAIN`, `LD_ANISO`, `LD_FG_METHOD`, `LD_REFLECTIONS`, `LD_RES_FIRST`, `LD_RES_TARGET`, `LD_SHADOWS`, `PS3_DETAIL_DIST`, `PS3_LANG`, `PS3_MONITOR`, `PS3_NP_COUNTRY`, `PS3_TRACK_SHADOWS`, `PS3_TRIPLE`, `PS3_WHEEL`

- [`Pick.Pick(string name, params string[][] sets)`](../../launcher/app/Rows.cs#L35)
- [`Rows.Rows(Hub a)`](../../launcher/app/Rows.cs#L41)
- [`Rows.There(string when)`](../../launcher/app/Rows.cs#L45): The words of When: all have to hold; "!" in front of one: not.
- [`Rows.Here()`](../../launcher/app/Rows.cs#L54)
- [`Rows.OneOf(string v, string list)`](../../launcher/app/Rows.cs#L55)
- [`Rows.First(string list)`](../../launcher/app/Rows.cs#L61)
- [`Rows.Holds(string w)`](../../launcher/app/Rows.cs#L62)
- [`Rows.OnePicture()`](../../launcher/app/Rows.cs#L93): Frame generation can only put one picture between two here, as the game decides it (rsx\_framegen.c: fg\_method\_read, rsx\_fg\_most): NVIDIA's on an RTX 40 (an RTX 50 makes up to three), and AMD's.
- [`Rows.Of(string place)`](../../launcher/app/Rows.cs#L103)
- [`Rows.Word(string english)`](../../launcher/app/Rows.cs#L111): A word both menus use (SettingsTable.Words), by its English one.
- [`Rows.Pair(string s)`](../../launcher/app/Rows.cs#L118)
- [`Rows.Picks(SetRow r)`](../../launcher/app/Rows.cs#L119)
- [`Rows.Chosen(Pick p)`](../../launcher/app/Rows.cs#L150): One of its switches is really set: it isn't only in force because nothing is.
- [`Rows.Stood(List<Pick> l)`](../../launcher/app/Rows.cs#L152): One in the list already stands for what is set.
- [`Rows.Of(SetRow r, SetChoice c)`](../../launcher/app/Rows.cs#L153)
- [`Rows.Country(string code)`](../../launcher/app/Rows.cs#L161): "es": "ES España", as Windows writes the country in its own language.
- [`Rows.In(Pick p)`](../../launcher/app/Rows.cs#L167): It is the one in force.
- [`Rows.At(SetRow r, List<Pick> l)`](../../launcher/app/Rows.cs#L173): The first whose switches all stand as it would set them; -1: none (a value written by hand).
- [`Rows.Unset(string v)`](../../launcher/app/Rows.cs#L184)
- [`Rows.QualityRow()`](../../launcher/app/Rows.cs#L187)
- [`Rows.ByItself(string key)`](../../launcher/app/Rows.cs#L190): What a switch that isn't set comes to: what the game found right for this PC in the last races (scratch\\measured\_pc.txt), before the first one what it starts with on such a card
- [`Rows.Measured()`](../../launcher/app/Rows.cs#L207): Lines, shadows, reflections, distance, filter; null: no race measured yet.
- [`Rows.OfQuality(string key)`](../../launcher/app/Rows.cs#L222): What the card's own step of Quality gives a switch; null: Quality has nothing to do with it.
- [`Rows.Quality(List<Pick> l)`](../../launcher/app/Rows.cs#L229)
- [`Rows.AtHere(SetRow r)`](../../launcher/app/Rows.cs#L246): What stands for a value the list of this PC doesn't hold as such: an automatic one shows what it comes to.
- [`Rows.Else(SetRow r)`](../../launcher/app/Rows.cs#L263): The words at the right of a row when none of the list is chosen.
- [`Rows.Number(string v, SetRow r)`](../../launcher/app/Rows.cs#L269): "85 %", "200 nits", "40°", "2x".
- [`Rows.Resolutions(string key)`](../../launcher/app/Rows.cs#L273): Nothing set is the screen's own size, or what of it this PC keeps up with; a stronger card can draw above it.
- [`Rows.Rates(string key)`](../../launcher/app/Rows.cs#L291)
- [`Rows.Now(string key)`](../../launcher/app/Rows.cs#L303): A setting the file of the connected wheel or controller has a word in counts there (ControlFiles.Says).
- [`Rows.Put(string key, string v)`](../../launcher/app/Rows.cs#L304)
- [`Rows.Controllers(string key)`](../../launcher/app/Rows.cs#L306): What the player drives with. Only with a wheel plugged in is there something to choose.
- [`Rows.Looks(List<Pick> l)`](../../launcher/app/Rows.cs#L316): The player's own colour looks (GT5\\looks) after the ones that come with the port: a .txt or a .cube file.
- [`Rows.Huds(List<Pick> l, string key)`](../../launcher/app/Rows.cs#L324): The player's own HUDs (GT5\\hud). The game's rule for a name: letters, digits, blanks, - \_ and . (not first), and not one of its own.
- [`Rows.Files(string dir, string what)`](../../launcher/app/Rows.cs#L335)
- [`Rows.Monitors(string key)`](../../launcher/app/Rows.cs#L339)
- [`Rows.Languages(string key)`](../../launcher/app/Rows.cs#L353)
- [`Rows.Turn(SetRow r, bool on, string on1)`](../../launcher/app/Rows.cs#L367): On or off from somewhere else. on1: what on is, for a setting of more than two values.
- [`Rows.Make(SetRow r, Action done)`](../../launcher/app/Rows.cs#L374): done: called after each change.
- [`Rows.ByShadows()`](../../launcher/app/Rows.cs#L417)
- [`Rows.IsOn(SetRow r)`](../../launcher/app/Rows.cs#L418)
- [`Rows.Upscaler(string v)`](../../launcher/app/Rows.cs#L429): Upscaling and anti-aliasing are one switch of the game's: an upscaler puts the player's anti-aliasing aside (LD\_AA\_PLAIN), Off brings it back.
- [`Rows.Upscaling(string to)`](../../launcher/app/Rows.cs#L430)
- [`Rows.Choose(SetRow r, Pick p, Action done, Action back)`](../../launcher/app/Rows.cs#L438): A value picked. One that needs NVIDIA's, AMD's or Intel's files gets them first (back: it didn't come to it).
- [`Rows.Changed(SetRow r)`](../../launcher/app/Rows.cs#L461): Not as it comes: the round arrow in its row.
- [`Rows.Undo(SetRow r)`](../../launcher/app/Rows.cs#L473): Back to how it comes: every switch any of its values sets is no longer set.

## SaveCard.cs

[launcher/app/SaveCard.cs](../../launcher/app/SaveCard.cs), 162 lines

Save: a save at a glance. The one in the game is a card (who drives, levels, credits, cars, when it was played last, with the pictures the game drew of the cars in the garage); every other one, and each backup, is a row with its car. save\_look.py reads them, nothing is written.

- [`SaveLook.Of(Dictionary<string, object> d, Hub A)`](../../launcher/app/SaveCard.cs#L24)
- [`SaveLook.Picture(string b64)`](../../launcher/app/SaveCard.cs#L39)
- [`SaveLook.CarsOf(int n)`](../../launcher/app/SaveCard.cs#L46)
- [`SaveLook.When(DateTime d)`](../../launcher/app/SaveCard.cs#L48): "Today 21:04", "Yesterday 21:04", or the date.
- [`Stage.Lit()`](../../launcher/app/SaveCard.cs#L60)
- [`Stage.Clear(BitmapSource p)`](../../launcher/app/SaveCard.cs#L65)
- [`Stage.Stage(BitmapSource p, CornerRadius r, double low = 0)`](../../launcher/app/SaveCard.cs#L68): low: room below a clear picture, for the car's name.
- [`Face.Face(BitmapSource p, string name, double size)`](../../launcher/app/SaveCard.cs#L81)
- [`CardBtn.CardBtn(string s, Action a)`](../../launcher/app/SaveCard.cs#L92)
- [`CardBtn.Look()`](../../launcher/app/SaveCard.cs#L93)
- [`SaveCard.Fact(string label, string value, double size)`](../../launcher/app/SaveCard.cs#L100)
- [`SaveCard.Three(params FrameworkElement[] e)`](../../launcher/app/SaveCard.cs#L105)
- [`SaveCard.N(int v)`](../../launcher/app/SaveCard.cs#L106)
- [`SaveCard.SaveCard(SaveLook k, string player, string profile, Action cars, FrameworkElement below)`](../../launcher/app/SaveCard.cs#L109): cars: opens the garage. below: what can be done with the save.
- [`SaveCard.Others.Others(List<SaveLook.Car> cars, Action open)`](../../launcher/app/SaveCard.cs#L141)
- [`SaveCard.Others.Look()`](../../launcher/app/SaveCard.cs#L148)
- [`SaveRow.SaveRow(SaveLook k, string name, string under, Value v)`](../../launcher/app/SaveCard.cs#L155)

## SaveCars.cs

[launcher/app/SaveCars.cs](../../launcher/app/SaveCars.cs), 396 lines

Edit save \> Cars: the garage, the gifts, every car of the game with where it is had, and the used car dealer's next days.

Settings: `GT5_UNIT_SPEED`

- [`Codes.Of(string text)`](../../launcher/app/SaveCars.cs#L15)
- [`Codes.Ask(Shell s, string title, Action<string> take)`](../../launcher/app/SaveCars.cs#L25): A line to type one in; take gets it once it can be one.
- [`Orders.Sort(List<Line> l, string by)`](../../launcher/app/SaveCars.cs#L35)
- [`Orders.FileOf(Paths p)`](../../launcher/app/SaveCars.cs#L43)
- [`Orders.Lines(Paths p)`](../../launcher/app/SaveCars.cs#L44)
- [`Orders.Of(Paths p, string list, string[] all)`](../../launcher/app/SaveCars.cs#L45)
- [`Orders.Keep(Paths p, string list, string by)`](../../launcher/app/SaveCars.cs#L50)
- [`Orders.Ids(IEnumerable<int> ids)`](../../launcher/app/SaveCars.cs#L56): "3,7-900", as save\_edit.py takes numbers. (One by one a full box of gifts is too long for a command line.)
- [`CarsPart.Read()`](../../launcher/app/SaveCars.cs#L74)
- [`CarsPart.Not(Answer a)`](../../launcher/app/SaveCars.cs#L81)
- [`CarsPart.Around(FrameworkElement e, FrameworkElement right, FrameworkElement under)`](../../launcher/app/SaveCars.cs#L83): The four pages above, a button beside them.
- [`CarsPart.Menu(string text, Func<IList<Entry>> items)`](../../launcher/app/SaveCars.cs#L96): A button that opens a small menu under it.
- [`CarsPart.Back()`](../../launcher/app/SaveCars.cs#L102)
- [`CarsPart.Many(string name, string[] orders, List<Line> lines, Action<List<Line>, int> remove)`](../../launcher/app/SaveCars.cs#L104): The table with its order beside the search; while lines are selected, what can be done with them stands there.
- [`CarsPart.Select(Line x)`](../../launcher/app/SaveCars.cs#L140): In the menu of a line: it is the first one selected, the others follow.
- [`CarsPart.Year(string name, int year)`](../../launcher/app/SaveCars.cs#L144)
- [`CarsPart.Garage(Dictionary<string, object> r)`](../../launcher/app/SaveCars.cs#L147)
- [`CarsPart.One(Line x)`](../../launcher/app/SaveCars.cs#L189): One car: the picture the game drew of it, what it is, and what can be done with it.
- [`CarsPart.Clean(string s)`](../../launcher/app/SaveCars.cs#L214)
- [`CarsPart.Send(string id, string name, bool give)`](../../launcher/app/SaveCars.cs#L215)
- [`CarsPart.Take(string[] what, bool again)`](../../launcher/app/SaveCars.cs#L226)
- [`CarsPart.Paint(string id, string name)`](../../launcher/app/SaveCars.cs#L235)
- [`CarsPart.Gifts(Dictionary<string, object> r)`](../../launcher/app/SaveCars.cs#L252)
- [`CarsPart.Max(List<int> l)`](../../launcher/app/SaveCars.cs#L288)
- [`CarsPart.PickCar()`](../../launcher/app/SaveCars.cs#L289)
- [`CarsPart.Gift1(string label, string name)`](../../launcher/app/SaveCars.cs#L302)
- [`CarsPart.PickHorn()`](../../launcher/app/SaveCars.cs#L303)
- [`CarsPart.All(Dictionary<string, object> r)`](../../launcher/app/SaveCars.cs#L312)
- [`CarsPart.Ways(Line x, int days)`](../../launcher/app/SaveCars.cs#L328)
- [`CarsPart.Say(string s)`](../../launcher/app/SaveCars.cs#L337)
- [`CarsPart.Cat(int i)`](../../launcher/app/SaveCars.cs#L338)
- [`CarsPart.Medal(Dictionary<string, object> w)`](../../launcher/app/SaveCars.cs#L339)
- [`CarsPart.Way(Dictionary<string, object> w, int days)`](../../launcher/app/SaveCars.cs#L341): One way to get a car, as save\_tracker.py tells it.
- [`CarsPart.When(int n)`](../../launcher/app/SaveCars.cs#L373)
- [`CarsPart.Km(Dictionary<string, object> c)`](../../launcher/app/SaveCars.cs#L374)
- [`CarsPart.Used(Dictionary<string, object> r)`](../../launcher/app/SaveCars.cs#L377)

## SaveEdit.cs

[launcher/app/SaveEdit.cs](../../launcher/app/SaveEdit.cs), 296 lines

The window "Edit save": its parts at the left, each read from the save when it opens. What is only a number or a name (credits, licences, drivers) is written together when the part is left; everything else at once. Each writing makes one backup.

- [`SaveEdit.Open(Shell s, string part)`](../../launcher/app/SaveEdit.cs#L22)
- [`SaveEdit.SaveEdit(Shell s, string part)`](../../launcher/app/SaveEdit.cs#L23)
- [`SaveEdit.Add(string id, SavePart p)`](../../launcher/app/SaveEdit.cs#L33)
- [`SaveEdit.Leave()`](../../launcher/app/SaveEdit.cs#L34)
- [`SavePart.Open()`](../../launcher/app/SaveEdit.cs#L43)
- [`SavePart.Leave()`](../../launcher/app/SaveEdit.cs#L47)
- [`SavePart.Back()`](../../launcher/app/SaveEdit.cs#L48): the part's own way back, before the window closes
- [`SavePart.Put(FrameworkElement e)`](../../launcher/app/SaveEdit.cs#L49)
- [`SavePart.Ask(string script, string[] args, Action<Answer> got)`](../../launcher/app/SaveEdit.cs#L50)
- [`SavePart.Ask(string script, string[] args, Action<Answer> got, Action<Answer> not)`](../../launcher/app/SaveEdit.cs#L51)
- [`SavePart.Change(string script, IList<string> args, Action<Answer> ok)`](../../launcher/app/SaveEdit.cs#L61): Writes, and shows the part again as it is then.
- [`SavePart.May()`](../../launcher/app/SaveEdit.cs#L63): A change that is written later: said at once when it can't be.
- [`SavePart.Text(Dictionary<string, object> d, string k)`](../../launcher/app/SaveEdit.cs#L64)
- [`MoneyPart.Read()`](../../launcher/app/SaveEdit.cs#L73)
- [`MoneyPart.Show()`](../../launcher/app/SaveEdit.cs#L82)
- [`MoneyPart.Leave()`](../../launcher/app/SaveEdit.cs#L99)
- [`LicencePart.Read()`](../../launcher/app/SaveEdit.cs#L114)
- [`LicencePart.Show()`](../../launcher/app/SaveEdit.cs#L128)
- [`LicencePart.Leave()`](../../launcher/app/SaveEdit.cs#L140)
- [`Medals.Brush1(byte r, byte g, byte b)`](../../launcher/app/SaveEdit.cs#L152)
- [`Medals.Medals(int[] v, Func<bool> may)`](../../launcher/app/SaveEdit.cs#L154)
- [`Medals.Next()`](../../launcher/app/SaveEdit.cs#L167)
- [`Medals.All(int r)`](../../launcher/app/SaveEdit.cs#L168)
- [`Medals.Show()`](../../launcher/app/SaveEdit.cs#L169)
- [`Medals.Mark(bool m)`](../../launcher/app/SaveEdit.cs#L170)
- [`Medals.Walks(NavKey k)`](../../launcher/app/SaveEdit.cs#L171)
- [`Medals.On(NavKey k)`](../../launcher/app/SaveEdit.cs#L172)
- [`DriverPart.Read()`](../../launcher/app/SaveEdit.cs#L185)
- [`DriverPart.Leave()`](../../launcher/app/SaveEdit.cs#L199)
- [`TrophyPart.Read()`](../../launcher/app/SaveEdit.cs#L212)
- [`TrophyPart.Show(Dictionary<string, object> r)`](../../launcher/app/SaveEdit.cs#L216)
- [`TrophyPart.Trophies(Dictionary<string, object> r)`](../../launcher/app/SaveEdit.cs#L225)
- [`TrophyPart.Png(byte[] b)`](../../launcher/app/SaveEdit.cs#L241)
- [`TrophyPart.Left(Dictionary<string, object> s)`](../../launcher/app/SaveEdit.cs#L247): What is left for one, where the save says it.
- [`TrophyPart.Series(Dictionary<string, object> r)`](../../launcher/app/SaveEdit.cs#L264)
- [`MedalCount.MedalCount(Dictionary<string, object> m)`](../../launcher/app/SaveEdit.cs#L276)
- [`MedalCount.On(NavKey k)`](../../launcher/app/SaveEdit.cs#L286)
- [`Bar.Bar(Value v)`](../../launcher/app/SaveEdit.cs#L292)
- [`Bar.On(NavKey k)`](../../launcher/app/SaveEdit.cs#L293)

## SaveLaps.cs

[launcher/app/SaveLaps.cs](../../launcher/app/SaveLaps.cs), 314 lines

Edit save \> Laps (one of them to the time trial on Discord), Ghosts (as a code or a file) and Pictures (the game's profile pictures).

Settings: `GT5_GRIP_COMFORT`, `GT5_GRIP_RACING`, `GT5_GRIP_SPORTS`, `GT5_LAP_POST`

- [`Lap.FileOf(Paths p)`](../../launcher/app/SaveLaps.cs#L21)
- [`Lap.Read(string file, int max)`](../../launcher/app/SaveLaps.cs#L23): The newest first. A time that is there already is left out: a replay writes the lap again, without its marks.
- [`LapsPart.Read()`](../../launcher/app/SaveLaps.cs#L52)
- [`LapsPart.Trial(Dictionary<string, object> d)`](../../launcher/app/SaveLaps.cs#L61): What runs on Discord now: the time trial, and the monthly cup when there is one.
- [`LapsPart.Show()`](../../launcher/app/SaveLaps.cs#L63)
- [`LapsPart.Course(Lap l)`](../../launcher/app/SaveLaps.cs#L78)
- [`LapsPart.Track(Lap l)`](../../launcher/app/SaveLaps.cs#L79)
- [`LapsPart.Elsewhere(Lap l, Dictionary<string, object> that)`](../../launcher/app/SaveLaps.cs#L81): The game named the lap's track, and it isn't that one's.
- [`LapsPart.Where(Lap l)`](../../launcher/app/SaveLaps.cs#L87): Where a lap goes: to the time trial, or to the cup when it is from the cup's track.
- [`LapsPart.Send(Lap l)`](../../launcher/app/SaveLaps.cs#L88)
- [`LapsPart.Said(int status, Dictionary<string, object> d)`](../../launcher/app/SaveLaps.cs#L116)
- [`LapsPart.AskLink()`](../../launcher/app/SaveLaps.cs#L119)
- [`LapsPart.Unlink()`](../../launcher/app/SaveLaps.cs#L132)
- [`LapsPart.Link()`](../../launcher/app/SaveLaps.cs#L133)
- [`LapsPart.Keep()`](../../launcher/app/SaveLaps.cs#L145)
- [`GhostsPart.Read()`](../../launcher/app/SaveLaps.cs#L155)
- [`GhostsPart.Show(Dictionary<string, object> r)`](../../launcher/app/SaveLaps.cs#L156)
- [`GhostsPart.Day(string s)`](../../launcher/app/SaveLaps.cs#L177)
- [`GhostsPart.Remove(Line x)`](../../launcher/app/SaveLaps.cs#L178)
- [`GhostsPart.TimeRow.TimeRow(string time, string name, string under, Value v)`](../../launcher/app/SaveLaps.cs#L182)
- [`GhostsPart.Add()`](../../launcher/app/SaveLaps.cs#L188)
- [`GhostsPart.Share(Line x)`](../../launcher/app/SaveLaps.cs#L201): Not with another tyre grip than the game's: the lap would be no fair one to beat.
- [`ProfilePictures.Names(string dir)`](../../launcher/app/SaveLaps.cs#L216)
- [`ProfilePictures.Read(string file)`](../../launcher/app/SaveLaps.cs#L233): Read whole, so its file stays free; null: it isn't one.
- [`ProfilePictures.Fit(System.Drawing.Image src, int w, int h)`](../../launcher/app/SaveLaps.cs#L238): The middle square of it, w x h; see-through is black, as in the game's own.
- [`ProfilePictures.Jpeg(Bitmap b, string to, string scratch)`](../../launcher/app/SaveLaps.cs#L249)
- [`ProfilePictures.Replace(string dir, string keep, string n, string file)`](../../launcher/app/SaveLaps.cs#L257): Another picture in the place of one, in the sizes the game's have. False: the file is no picture.
- [`ProfilePictures.Restore(string dir, string keep, string n)`](../../launcher/app/SaveLaps.cs#L273)
- [`PicturesPart.Read()`](../../launcher/app/SaveLaps.cs#L280)
- [`PicturesPart.Do(Func<bool> what)`](../../launcher/app/SaveLaps.cs#L298)
- [`PicturesPart.Square(string file)`](../../launcher/app/SaveLaps.cs#L303)

## SaveSync.cs

[launcher/app/SaveSync.cs](../../launcher/app/SaveSync.cs), 141 lines

Save sync: the same save on several PCs, through a folder they share. GT5\\scripts\\save\_sync.py does all the work and keeps the backups; here are its window, what happens before Play and after the game, and the question when two PCs went on from the same save.

- [`SaveSync.On(Paths p)`](../../launcher/app/SaveSync.cs#L16)
- [`SaveSync.Open(Shell s)`](../../launcher/app/SaveSync.cs#L19)
- [`SaveSync.Read(Hub A)`](../../launcher/app/SaveSync.cs#L25)
- [`SaveSync.B(string key, Action a)`](../../launcher/app/SaveSync.cs#L26)
- [`SaveSync.Stand(Dictionary<string, object> r)`](../../launcher/app/SaveSync.cs#L28)
- [`SaveSync.When(Dictionary<string, object> r, string k)`](../../launcher/app/SaveSync.cs#L53)
- [`SaveSync.Choose(Hub A)`](../../launcher/app/SaveSync.cs#L58)
- [`SaveSync.Use(Hub A, string folder)`](../../launcher/app/SaveSync.cs#L59)
- [`SaveSync.Now(Hub A)`](../../launcher/app/SaveSync.cs#L60)
- [`SaveSync.First(Hub A, Action then)`](../../launcher/app/SaveSync.cs#L65): True: it is at work, and goes on with then itself.
- [`SaveSync.Started()`](../../launcher/app/SaveSync.cs#L74)
- [`SaveSync.After(Hub A)`](../../launcher/app/SaveSync.cs#L76)
- [`SaveSync.Done(Hub A, Answer a, Action then)`](../../launcher/app/SaveSync.cs#L79): What the script did. then: the game, that waits for it; null: none does.
- [`SaveSync.Wrong(Hub A, Answer a, Action then)`](../../launcher/app/SaveSync.cs#L95): It couldn't: the game starts all the same, with the save that is here, unless that save isn't whole yet.
- [`SaveSync.Line(Answer a)`](../../launcher/app/SaveSync.cs#L102)
- [`SaveSync.Which(Hub A, List<Dictionary<string, object>> saves, Action then)`](../../launcher/app/SaveSync.cs#L106)
- [`SaveSync.Show(Shell s, Action<string> shot)`](../../launcher/app/SaveSync.cs#L129): For the pictures.

## SaveWork.cs

[launcher/app/SaveWork.cs](../../launcher/app/SaveWork.cs), 142 lines

The saves. GT5\\scripts does all of the work on them (save\_profiles, save\_backup, save\_import, save\_edit, car\_share, career\_tool, ghosts) and keeps a backup of what it changes; here they are only called, one at a time, never while the game runs on the save.

- [`SaveWork.SaveWork(Hub a)`](../../launcher/app/SaveWork.cs#L25)
- [`SaveWork.FinishSwitch(Action then)`](../../launcher/app/SaveWork.cs#L29): A switch a crash or a power cut stopped half-way (save\_profiles\\switch.json): finished at the launcher's start and before Play (then: what to do once it is done). Never while the game runs on it.
- [`SaveWork.Ask(string script, IList<string> args, Action<Answer> done)`](../../launcher/app/SaveWork.cs#L45): Asks one of them something. The answer always comes, later.
- [`SaveWork.Change(string script, IList<string> args, Action<Answer> ok, Action no)`](../../launcher/app/SaveWork.cs#L75): The same for something that writes: not while the game runs or something else is at work; what went wrong is one line. no: it wasn't done.
- [`SaveWork.Change(string script, IList<string> args, Action<Answer> ok, Action no, Func<Answer, bool> not)`](../../launcher/app/SaveWork.cs#L77): not: an answer that is dealt with (true).
- [`SaveWork.Then(Action a)`](../../launcher/app/SaveWork.cs#L91)
- [`SaveWork.Quiet()`](../../launcher/app/SaveWork.cs#L92)
- [`SaveWork.Line(Answer a)`](../../launcher/app/SaveWork.cs#L95): What went wrong, in one line. Nothing of the save has changed then; the scripts see to that.
- [`SaveWork.OfGhosts(string t)`](../../launcher/app/SaveWork.cs#L116): ghosts.py and ghostrace.py have sentences only.
- [`SaveWork.Give(string key, string json)`](../../launcher/app/SaveWork.cs#L126): For the pictures and the tests: answers out of a file, "script command" -\> what it says.
- [`SaveWork.Canned(string script, IList<string> args)`](../../launcher/app/SaveWork.cs#L127)

## Saves.cs

[launcher/app/Saves.cs](../../launcher/app/Saves.cs), 251 lines

Save profiles and trophies.

- [`SaveProfiles.Script(Paths P)`](../../launcher/app/Saves.cs#L25)
- [`SaveProfiles.Folder(Paths P)`](../../launcher/app/Saves.cs#L26)
- [`SaveProfiles.Unfinished(Paths P)`](../../launcher/app/Saves.cs#L27)
- [`SaveProfiles.GameFilesAside(Paths P)`](../../launcher/app/Saves.cs#L33): The game's own files (the update's EBOOT.BIN, the DLC vouchers, the add-on list) that an older version put aside in a profile with the save while the game has none: the script's "repair" puts them back.
- [`SaveProfiles.Read(Paths P, out string active)`](../../launcher/app/Saves.cs#L58): How many profiles there are, and the name of the one in the game (0 and "" before the first one is made).
- [`TrophySet.Be(byte[] d, int o, int n)`](../../launcher/app/Saves.cs#L96)
- [`TrophySet.Entries(byte[] d)`](../../launcher/app/Saves.cs#L104): The files inside a TROPHY.TRP: name -\> {offset, size}. Null when it isn't one.
- [`TrophySet.Text(byte[] d, Dictionary<string, long[]> e, string name)`](../../launcher/app/Saves.cs#L123)
- [`TrophySet.Tag(string xml, string tag)`](../../launcher/app/Saves.cs#L130)
- [`TrophySet.Files(Paths p)`](../../launcher/app/Saves.cs#L137): The trophy files this install has: a game update's (GT5\\hdd0\\game\\\<id\>\\TROPDIR) before the disc's.
- [`TrophySet.LangFiles(string lang)`](../../launcher/app/Saves.cs#L157): The PS3's number for each language of the launcher (TROP\_\<nn\>.SFM), the closest ones first.
- [`TrophySet.Load(Paths p, string lang, bool pictures)`](../../launcher/app/Saves.cs#L174): The set with what is earned, or null when the install has no trophy file that can be read. pictures: also each trophy's picture (the window wants them; the Play page's one line doesn't).
- [`TrophySet.ReadEarned(Paths p, string commId)`](../../launcher/app/Saves.cs#L215): GT5\\gamedata\\trophies\\\<set\>.json, written by the game: { "trophies": \[ { "id": 15, "timestamp": 1795058439 }, ... \] }.

## Season.cs

[launcher/app/Season.cs](../../launcher/app/Season.cs), 457 lines

The racing career: seasons of race weekends against the same rivals, with an own car or in a team's. GT5\\scripts\\career\_season.py has the rules, keeps the state (career\\season\\state.json) and writes the races; the next one stands in GT Mode's first A-Spec event, its practice behind it. This window shows the next race large, the table, the cars of the season, and after the last race what comes next.

Settings: `PS3_USER_NAME`

- [`SeasonAsk.Next()`](../../launcher/app/Season.cs#L21)
- [`SeasonAsk.Ask(Hub A, string script, Action<Answer> ok, params string[] args)`](../../launcher/app/Season.cs#L22)
- [`SeasonAsk.Change(Hub A, string script, Action<Answer> ok, params string[] args)`](../../launcher/app/Season.cs#L27): What goes into the save itself: with a backup, and not while the game runs. It writes the career's files too, so it waits its turn like the others.
- [`SeasonAsk.Done()`](../../launcher/app/Season.cs#L31)
- [`SeasonAsk.Watch(Shell s, Func<Layer> window, Action again)`](../../launcher/app/Season.cs#L33): A window that stays open beside the game: what was driven meanwhile comes into it, once nothing lies over it. Gives what stops the watch.
- [`SeasonAsk.There(Hub A, string kind)`](../../launcher/app/Season.cs#L39)
- [`SeasonAsk.With(string[] args)`](../../launcher/app/Season.cs#L40)
- [`SeasonAsk.Why(Answer a)`](../../launcher/app/Season.cs#L41)
- [`Printed.Wrap(TextBlock t, double w)`](../../launcher/app/Season.cs#L58)
- [`Printed.Trouble(StackPanel p, Dictionary<string, object> r, string again, Action retry, string end, ...)`](../../launcher/app/Season.cs#L60): One that can't go on here: why, in a line, and the ways out of it. r null: nothing could be asked.
- [`Printed.Fit(string s, double size, double w, Brush ink)`](../../launcher/app/Season.cs#L70): Large letters that stay on one line: a long name is set smaller.
- [`Printed.Figure(string value, string unit, string name, Brush ink)`](../../launcher/app/Season.cs#L76)
- [`Printed.Frame(FrameworkElement inside, double w, double h, double edge, double turn)`](../../launcher/app/Season.cs#L82): A picture as a print: cream edge, a little crooked, its shadow on the paper.
- [`Printed.Track(Paths p, string track, double w, double h, double edge, double turn)`](../../launcher/app/Season.cs#L88): The track: its photo, the map over it.
- [`Printed.CarPrint(Hub A, Dictionary<string, object> car, double w, double h, double edge, double turn)`](../../launcher/app/Season.cs#L99)
- [`Printed.Face(int n, double size)`](../../launcher/app/Season.cs#L103)
- [`Printed.Tight(TextBlock t)`](../../launcher/app/Season.cs#L105): Large figures without the air a line of text has above and below.
- [`Printed.Button(string s, Look2 look, Action a)`](../../launcher/app/Season.cs#L106)
- [`Printed.On(Brush ink)`](../../launcher/app/Season.cs#L107)
- [`Printed.Sheet(Grid g)`](../../launcher/app/Season.cs#L109): What lies on paper, with round corners.
- [`Printed.Line(Brush ink)`](../../launcher/app/Season.cs#L110)
- [`Printed.N(int n)`](../../launcher/app/Season.cs#L111)
- [`Printed.Cr(int n)`](../../launcher/app/Season.cs#L112)
- [`Printed.Two(FrameworkElement a, FrameworkElement b)`](../../launcher/app/Season.cs#L113)
- [`Printed.Table(List<Dictionary<string, object>> rows, string me, double w)`](../../launcher/app/Season.cs#L118): The table: place, helmet, name, how the last race went, points. One's own line lies on red paper.
- [`Printed.Calendar(Paths p, List<Dictionary<string, object>> rounds, int next, double w)`](../../launcher/app/Season.cs#L135): The season at a glance: a small card for each race, the place on it once it is driven.
- [`Printed.How(Dictionary<string, object> r)`](../../launcher/app/Season.cs#L151): "3 laps · Rain · Night"
- [`Printed.Head(string s)`](../../launcher/app/Season.cs#L155)
- [`Printed.Says(Dictionary<string, object> who, string more, Brush ink, Brush dim, double w)`](../../launcher/app/Season.cs#L157): Somebody and what they say.
- [`Printed.Next(Hub A, StackPanel p, Dictionary<string, object> x, string first, string of, ...)`](../../launcher/app/Season.cs#L164)
- [`Printed.Result(StackPanel p, Dictionary<string, object> q, string me, Action on)`](../../launcher/app/Season.cs#L183)
- [`Printed.Centre(T1 e)`](../../launcher/app/Season.cs#L209)
- [`Printed.Podium(Grid g, List<Dictionary<string, object>> table, string of, string me)`](../../launcher/app/Season.cs#L212): The first three of a season on their steps.
- [`Printed.Drive(Shell s, Brush ink, bool on, Action<Action> turnOn)`](../../launcher/app/Season.cs#L223): Drive: the game starts, or says that the race is ready in it.
- [`CarTile.CarTile(Hub A, Dictionary<string, object> c, double w, string price, string under, bool pale, ...)`](../../launcher/app/Season.cs#L235)
- [`CarTile.Look()`](../../launcher/app/Season.cs#L249)
- [`Season.PaperOf(string kind)`](../../launcher/app/Season.cs#L258): Each class prints on its own paper.
- [`Season.ClassOf(Dictionary<string, object> r, string kind)`](../../launcher/app/Season.cs#L259)
- [`Season.Specs(Dictionary<string, object> c)`](../../launcher/app/Season.cs#L260)
- [`Season.Goal(Dictionary<string, object> s)`](../../launcher/app/Season.cs#L264)
- [`Season.Me(Hub A)`](../../launcher/app/Season.cs#L265)
- [`Season.N(int n)`](../../launcher/app/Season.cs#L266)
- [`Season.Show(Shell s, Action<string> shot)`](../../launcher/app/Season.cs#L269): For the pictures of the windows: as the answers have it, and further down.
- [`Season.Open(Shell s)`](../../launcher/app/Season.cs#L274)
- [`Season.None(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/Season.cs#L294)
- [`Season.Race(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/Season.cs#L312)
- [`Season.End(Shell s, Action<Answer> show)`](../../launcher/app/Season.cs#L324)
- [`Season.AskEnd(Shell s, Action<Answer> show)`](../../launcher/app/Season.cs#L325)
- [`Season.Down(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show, bool result)`](../../launcher/app/Season.cs#L328)
- [`Season.Seat(Hub A, Dictionary<string, object> q)`](../../launcher/app/Season.cs#L359): The team one drives for.
- [`Season.Own(Shell s, Dictionary<string, object> c, Action<Answer> show)`](../../launcher/app/Season.cs#L366): One's own car: what it is, how it is, and the workshop.
- [`Season.Sponsor(Shell s, Dictionary<string, object> x, int n, bool room, Action<Answer> show)`](../../launcher/app/Season.cs#L375): n: 0 one that pays already, else the number of the offer.
- [`Season.Call(Shell s, Dictionary<string, object> r, Dictionary<string, object> q, Action<Answer> show)`](../../launcher/app/Season.cs#L382): A team wants one for the rest of the season.
- [`Season.Over(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/Season.cs#L392)
- [`Season.Gift(Shell s, Dictionary<string, object> h, Action<Answer> show)`](../../launcher/app/Season.cs#L410): A title brings its car into the real garage, once.
- [`Season.Choice(Shell s, Dictionary<string, object> r, Dictionary<string, object> c, int n, ...)`](../../launcher/app/Season.cs#L417): An offer for the next season: a team's on its own paper, one's own car on the cream one.
- [`Season.Past(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/Season.cs#L429): The seasons so far, the last one first.
- [`Season.Tile.Tile(string say, FrameworkElement inside, bool press, Action a)`](../../launcher/app/Season.cs#L444)
- [`Season.Ways(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)`](../../launcher/app/Season.cs#L447): How it is set: in the game or not, the rivals, the length.

## SeasonalHome.cs

[launcher/app/SeasonalHome.cs](../../launcher/app/SeasonalHome.cs), 137 lines

Seasonal Events: this week's on top, the others under it, each with its first track and its prize car; a click opens one: its races, what is won, the best laps, the opponents. GT5\\scripts\\seasonal.py has the packs, puts them in the game and keeps the results.

- [`Seasonal.Seasonal(Shell s)`](../../launcher/app/SeasonalHome.cs#L17)
- [`Seasonal.Open(Shell s)`](../../launcher/app/SeasonalHome.cs#L18)
- [`Seasonal.Show(Shell s, Action<string> shot)`](../../launcher/app/SeasonalHome.cs#L19)
- [`Seasonal.Go()`](../../launcher/app/SeasonalHome.cs#L21)
- [`Seasonal.Read()`](../../launcher/app/SeasonalHome.cs#L26)
- [`Seasonal.Id(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L36)
- [`Seasonal.Title(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L38): The restriction the original had in its name ("420PP ...") says nothing on 1.00: the rules under the name say what counts.
- [`Seasonal.Of(List<Dictionary<string, object>> l, string id, string key)`](../../launcher/app/SeasonalHome.cs#L39)
- [`Seasonal.Won(Dictionary<string, object> r)`](../../launcher/app/SeasonalHome.cs#L40)
- [`Seasonal.Races(int n)`](../../launcher/app/SeasonalHome.cs#L41)
- [`Seasonal.Rules(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L42)
- [`Seasonal.Track(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L49)
- [`Seasonal.Face(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L51): The car that stands for a pack: its prize, or the first opponent.
- [`Seasonal.Fill()`](../../launcher/app/SeasonalHome.cs#L53)
- [`Seasonal.Hero(Dictionary<string, object> x)`](../../launcher/app/SeasonalHome.cs#L66): This week's: wide, with its name on the picture and what to do with it.
- [`Seasonal.Pack(string id)`](../../launcher/app/SeasonalHome.cs#L83)
- [`Seasonal.Dim(string t)`](../../launcher/app/SeasonalHome.cs#L112)
- [`Seasonal.Race(string id, Dictionary<string, object> race, Dictionary<string, object> done, int n, ...)`](../../launcher/app/SeasonalHome.cs#L113)
- [`Seasonal.Do(string what, string id)`](../../launcher/app/SeasonalHome.cs#L126)

## Settings.cs

[launcher/app/Settings.cs](../../launcher/app/Settings.cs), 300 lines

GT5\\settings.bat: read, changed by hand meanwhile, written whole.

Settings: `GT5_BACKGROUND`, `GT5_CAMERA_PATH`, `GT5_CARS`, `GT5_COOL`, `GT5_DISCORD_APP`, `GT5_FSR_UP_VERSION`, `GT5_LAN`, `GT5_LAP_POST`, `GT5_LAUNCHER_REV`, `GT5_LAUNCHER_TEST`, `GT5_MENU_LANG`, `GT5_MOD_`, `GT5_MUSIC`, `GT5_PARTIES`, `GT5_PHOTO_DIR`, `GT5_SOUND_ORIGINAL`, `GT5_TELEMETRY_ADDR`, `LD_CONV_FILTER`, `LD_DLSS_SCALE`, `LD_FILL`, `LD_FRAMEGEN_FILL`, `LD_HDR_PEAK`, `LD_RES_FILL`, `LD_SHADERS`, `LD_TEX_FILTER`, `LD_WATCH`, `LD_WATCH_DRAW`, `LD_WATCH_PRIORITY`, `PAD_RUMBLE_BOTH`, `PS3_ENVMAP_RATE`, `PS3_KEYS`, `PS3_LANG`, `PS3_MONITOR`, `PS3_SPIN_SLEEP`, `PS3_USER_NAME`, `PS3_WHEEL`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_PEDALS`, `PS3_WORLD_ROUGHEST`, `PS3_YIELD_NAP`

- [`Settings.Default(string k)`](../../launcher/app/Settings.cs#L23)
- [`Settings.Always(string k)`](../../launcher/app/Settings.cs#L28)
- [`Settings.Place(string k)`](../../launcher/app/Settings.cs#L29)
- [`Settings.Settings(string path)`](../../launcher/app/Settings.cs#L55)
- [`Settings.SpeedLinesInFile()`](../../launcher/app/Settings.cs#L69)
- [`Settings.Stamp()`](../../launcher/app/Settings.cs#L85)
- [`Settings.ChangedOnDisk()`](../../launcher/app/Settings.cs#L89)
- [`Settings.Reload()`](../../launcher/app/Settings.cs#L94): The file as it is now: every key takes the file's value (or its default when the file has none), except one the launcher changed and hasn't written yet (there is none normally: each change is written at once).
- [`Settings.IsSpeedKey(string k)`](../../launcher/app/Settings.cs#L112)
- [`Settings.LauncherLine(string t)`](../../launcher/app/Settings.cs#L118): Lines the launcher writes itself (now or in earlier versions), so not the player's own.
- [`Settings.Read(string path)`](../../launcher/app/Settings.cs#L129)
- [`Settings.Read(string path, List<string> own)`](../../launcher/app/Settings.cs#L138): The set lines of a settings.bat; any other line of the player's own goes to `own` as written. A key set twice takes the later value, as cmd does: a line added at the end of the file wins.
- [`Settings.Lines(string path)`](../../launcher/app/Settings.cs#L163): UTF-8, as the launcher and the game write it; a file from an editor that saves in the Windows code page keeps its umlauts.
- [`Settings.ByHand()`](../../launcher/app/Settings.cs#L178)
- [`Settings.Managed(string k)`](../../launcher/app/Settings.cs#L190)
- [`Settings.Merge(Dictionary<string, string> disk)`](../../launcher/app/Settings.cs#L195): Takes in what was edited by hand since the last read or write: a key the launcher changed keeps the launcher's value, any other key takes the file's, and a line of the player's own that was deleted by hand stays deleted.
- [`Settings.ReadNow(List<string> own)`](../../launcher/app/Settings.cs#L213)
- [`Settings.WriteWhole(string path, string text)`](../../launcher/app/Settings.cs#L226)
- [`Settings.WriteWhole(string path, byte[] b)`](../../launcher/app/Settings.cs#L227)
- [`Settings.Get(string k)`](../../launcher/app/Settings.cs#L246)
- [`Settings.Set(string k, string v)`](../../launcher/app/Settings.cs#L247)
- [`Settings.Resets(string k)`](../../launcher/app/Settings.cs#L253)
- [`Settings.Reset()`](../../launcher/app/Settings.cs#L260)
- [`Settings.Save()`](../../launcher/app/Settings.cs#L265)

## Shell.cs

[launcher/app/Shell.cs](../../launcher/app/Shell.cs), 532 lines

The inside of the launcher's window: title line with the tabs, the page, its foot with PLAY (Strip.cs), and what opens over a page (lists, questions, small menus). It also moves between the stops for the arrow keys and the controller.

- [`Page.Shown()`](../../launcher/app/Shell.cs#L21): each time the tab comes up
- [`Page.Hidden()`](../../launcher/app/Shell.cs#L22)
- [`Page.Refresh()`](../../launcher/app/Shell.cs#L23): the settings file changed, a helper ended, the language changed
- [`Page.Back()`](../../launcher/app/Shell.cs#L24): the page's own way back (from a row to the list at the left)
- [`Page.First()`](../../launcher/app/Shell.cs#L25)
- [`Shell.Shell(Hub a)`](../../launcher/app/Shell.cs#L58)
- [`Shell.Make(string id)`](../../launcher/app/Shell.cs#L83)
- [`Shell.Rebuild()`](../../launcher/app/Shell.cs#L95): All of it in the language of now, on the page it was on.
- [`Shell.Build()`](../../launcher/app/Shell.cs#L105)
- [`Shell.PageOf(string id)`](../../launcher/app/Shell.cs#L122)
- [`Shell.Go(string id)`](../../launcher/app/Shell.cs#L125)
- [`Shell.RefreshAll()`](../../launcher/app/Shell.cs#L145)
- [`Shell.Settle()`](../../launcher/app/Shell.cs#L148): Everything in its place now (a page just built has no sizes yet).
- [`Shell.Say(string line)`](../../launcher/app/Shell.cs#L154)
- [`Shell.Unsay()`](../../launcher/app/Shell.cs#L164)
- [`Shell.Holds(Visual root, Visual v)`](../../launcher/app/Shell.cs#L169)
- [`Shell.Put(Stop s, bool draw)`](../../launcher/app/Shell.cs#L171)
- [`Shell.TakeMouse(string button)`](../../launcher/app/Shell.cs#L184)
- [`Shell.Held(Key k, bool held)`](../../launcher/app/Shell.cs#L188): held: the key repeats. True: that press is dealt with.
- [`Shell.Press(Key k, ModifierKeys mod, TextBox box)`](../../launcher/app/Shell.cs#L190): One key of the keyboard. box: the line that is being typed in. True: it is dealt with.
- [`Shell.End(TextBox box, bool stay)`](../../launcher/app/Shell.cs#L220)
- [`Shell.Along(bool on)`](../../launcher/app/Shell.cs#L229): Tab and Shift+Tab: the next stop in the order of the page.
- [`Shell.Find()`](../../launcher/app/Shell.cs#L237)
- [`Shell.FocusOn(Stop s)`](../../launcher/app/Shell.cs#L238)
- [`Shell.MouseTakesOver()`](../../launcher/app/Shell.cs#L239)
- [`Shell.All()`](../../launcher/app/Shell.cs#L241)
- [`Shell.Do(NavKey k)`](../../launcher/app/Shell.cs#L250): One key or button. True when it did something.
- [`Shell.FirstOf(List<Stop> l)`](../../launcher/app/Shell.cs#L272)
- [`Shell.PutFirst(FrameworkElement place)`](../../launcher/app/Shell.cs#L274): A window's content came later than the window: to its first stop, unless something is open over it.
- [`Shell.Step(int d)`](../../launcher/app/Shell.cs#L280)
- [`Shell.GoBack()`](../../launcher/app/Shell.cs#L288)
- [`Shell.Near(Stop from, NavKey k)`](../../launcher/app/Shell.cs#L300): The nearest stop in a direction: what lies straight ahead first, then what is a little to the side.
- [`Shell.Open(FrameworkElement box, bool shade, bool stays, Action closed)`](../../launcher/app/Shell.cs#L334)
- [`Shell.Close(Layer l)`](../../launcher/app/Shell.cs#L355)
- [`Shell.CloseAll()`](../../launcher/app/Shell.cs#L365)
- [`Shell.Sheet(UIElement child, double radius)`](../../launcher/app/Shell.cs#L371)
- [`Shell.OpenList(FrameworkElement by, string[] names, int chosen, Action<int> pick)`](../../launcher/app/Shell.cs#L378): A list below (or above) the value it belongs to.
- [`Shell.OpenMenu(Rect at, double width, IList<Entry> items)`](../../launcher/app/Shell.cs#L406): A small menu: words, each does something. A null name is a line between.
- [`Shell.Ask(string title, string text, string yes, string no, Action onYes, Action onNo)`](../../launcher/app/Shell.cs#L429): A question or a note: a title, a sentence at most, one or two words to answer with.
- [`Shell.Ask(string title, string text, string yes, string no, Action onYes, Action onNo, string more, ...)`](../../launcher/app/Shell.cs#L431): more: a word at the left that opens something and leaves the question there (a licence).
- [`Shell.Note(string title, string text)`](../../launcher/app/Shell.cs#L452)
- [`Shell.Sheet2(string title, FrameworkElement inside, double w, double h, Action closed)`](../../launcher/app/Shell.cs#L457)
- [`Shell.Sheet3(string title, FrameworkElement inside, Brush ink, double w, double h, Action closed)`](../../launcher/app/Shell.cs#L479): One without a line of its own: what is in it goes up to the edges (a mod's sheet with its printed head).
- [`Entry.Entry(string n, Action a)`](../../launcher/app/Shell.cs#L495)
- [`Entry.Entry(string n, Action flip, Func<string> right)`](../../launcher/app/Shell.cs#L496)
- [`Item.Item(string s, bool chosen)`](../../launcher/app/Shell.cs#L504)
- [`Item.Item(string s, bool chosen, Func<string> r)`](../../launcher/app/Shell.cs#L505)
- [`Item.Right(string s)`](../../launcher/app/Shell.cs#L514)
- [`Item.Look()`](../../launcher/app/Shell.cs#L515)
- [`Ui2.Shown(DependencyObject d, DependencyObject root)`](../../launcher/app/Shell.cs#L521)
- [`TextElement2.SetFont(DependencyObject d, FontFamily f)`](../../launcher/app/Shell.cs#L529)

## Shots.cs

[launcher/app/Shots.cs](../../launcher/app/Shots.cs), 408 lines

--screenshot \<folder\>: every page and state as a picture, without a window: the same Shell, laid out and drawn in memory. more words: "online" asks GitHub first (an update shows as it would), "all" draws every language, "check" looks each picture over for text that is cut off or lies on other text and writes what it finds to check.txt, "only=mods\_,card\_" just those whose names begin so, "150" / "200" draw at that Windows scale, "click" uses everything once instead (Clicks.cs), "click:online" only what is under Online.

Settings: `GT5_FSR_UP_VERSION`, `GT5_LAN`, `GT5_MUSIC`, `GT5_MUSIC_FINISH_DIR`, `GT5_MUSIC_MENU_DIR`, `GT5_MUSIC_TUNING_KEEP`, `PAD_DS_HAPTICS`, `PAD_HAP_KERBS`, `PS3_KEYS`, `PS3_USER_NAME`, `PS3_WHEEL_MODEL`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_SHIFTER_DEVICE`

- [`Shots.Run(string[] args)`](../../launcher/app/Shots.cs#L27)
- [`Shots.Wait(int ms, Func<bool> done)`](../../launcher/app/Shots.cs#L54)
- [`Shots.Pump()`](../../launcher/app/Shots.cs#L60)
- [`Shots.New(Hub hub)`](../../launcher/app/Shots.cs#L62)
- [`Shots.New(Hub hub, double w, double h)`](../../launcher/app/Shots.cs#L63)
- [`Shots.Lay(Shell s)`](../../launcher/app/Shots.cs#L71)
- [`Shots.Pages(Hub hub)`](../../launcher/app/Shots.cs#L73)
- [`Shots.Sizes(Hub hub)`](../../launcher/app/Shots.cs#L126): The pages in the smallest window, on a large screen, and the Mods page gone down.
- [`Shots.CarWindows(Shell s)`](../../launcher/app/Shots.cs#L137): The windows of the career's and the cars' mods, with what lies behind their first page (the word "cars": only these).
- [`Shots.Pc(Shell s)`](../../launcher/app/Shots.cs#L144): The windows behind the cards for this PC (the word "pc": only these).
- [`Shots.Sheet(int w, int h, string car, int colour)`](../../launcher/app/Shots.cs#L153): The livery editor over a sheet drawn here: choosing a texture, a few pieces, one of them held with the controller.
- [`Shots.Livery(Shell s)`](../../launcher/app/Shots.cs#L170)
- [`Shots.Share(Shell s)`](../../launcher/app/Shots.cs#L184): Sharing: what is made of races and of the save. The word "share": only these.
- [`Shots.Work(Shell s)`](../../launcher/app/Shots.cs#L191): Something long on its way, stopped with an error, and finished: on the Play page and on another one.
- [`Shots.D(string json)`](../../launcher/app/Shots.cs#L207): Online with made-up people: the list, a party as its host and as a guest, its windows, a pink slip at each step, LAN and the player.
- [`Shots.Some(Party party)`](../../launcher/app/Shots.cs#L208)
- [`Shots.Inside(Party party, bool host)`](../../launcher/app/Shots.cs#L217)
- [`Shots.Online(Shell s)`](../../launcher/app/Shots.cs#L221)
- [`Shots.Ranked(Shell s, PageOnline p)`](../../launcher/app/Shots.cs#L251): The ranked races, with made-up drivers (GT5\_LEAGUE\_ANSWERS: a file of the service's answers, league\\stand\_in.mjs --write).
- [`Shots.Made()`](../../launcher/app/Shots.cs#L262): Made-up controllers: a wheel, its pedals and a shifter, each on a USB of its own.
- [`Shots.Parts(Shell s, Side side, string name)`](../../launcher/app/Shots.cs#L273)
- [`Shots.Controls(Shell s)`](../../launcher/app/Shots.cs#L275): Keyboard, controller and wheel, every part of them, and waiting for a key and for a pedal.
- [`Shots.Edit(Shell s)`](../../launcher/app/Shots.cs#L291): Edit save: every part, the pages of Cars and of Trophies, and what opens out of them.
- [`Shots.Inside(Shell s, string name)`](../../launcher/app/Shots.cs#L317): A window in the window: as it opens, and each of its parts.
- [`Shots.Find(DependencyObject at, int skip)`](../../launcher/app/Shots.cs#L331)
- [`Shots.Collect(DependencyObject at, List<T1> into)`](../../launcher/app/Shots.cs#L335)
- [`Shots.Shot(Shell s, string name)`](../../launcher/app/Shots.cs#L341)
- [`Shots.Save(FrameworkElement e, string file)`](../../launcher/app/Shots.cs#L352)
- [`Shots.Look(Shell s)`](../../launcher/app/Shots.cs#L364): Text that doesn't fit its place, or lies on other text. What scrolls out of sight or is covered by a menu doesn't count.
- [`Shots.Words(DependencyObject at, Shell root, Rect clip, List<Word> into, int layer)`](../../launcher/app/Shots.cs#L389)

## Side.cs

[launcher/app/Side.cs](../../launcher/app/Side.cs), 526 lines

What the longer pages are made of: the parts at the left with their rows at the right (Side), a long table (BigList), and the small things that stand at the right of a row in it (a switch with a menu, a word, an arrow that opens something).

- [`Side.Side(double width, Thickness leftAt, Thickness rightAt)`](../../launcher/app/Side.cs#L29)
- [`Side.Side(string id, string title)`](../../launcher/app/Side.cs#L37): A page of a tab: the band at the top (Poster.cs) with its parts as labels on it, what they hold below.
- [`Side.OfPage(string id, string title)`](../../launcher/app/Side.cs#L45)
- [`Side.Slides()`](../../launcher/app/Side.cs#L49)
- [`Side.ToTop()`](../../launcher/app/Side.cs#L60): The keys are on something above the list: what had been scrolled under it comes out again.
- [`Side.Up()`](../../launcher/app/Side.cs#L61)
- [`Side.Part(string id, string name)`](../../launcher/app/Side.cs#L64)
- [`Side.Clear()`](../../launcher/app/Side.cs#L70)
- [`Side.AtLeft(FrameworkElement e)`](../../launcher/app/Side.cs#L71)
- [`Side.Open(string id)`](../../launcher/app/Side.cs#L74)
- [`Side.Settle()`](../../launcher/app/Side.cs#L90)
- [`Side.Again()`](../../launcher/app/Side.cs#L92): The rows once more; the focus and the place stay.
- [`Side.Head(string text)`](../../launcher/app/Side.cs#L105)
- [`Side.Add(Row r)`](../../launcher/app/Side.cs#L109)
- [`Side.Add(string id, string name, string under, Value v)`](../../launcher/app/Side.cs#L115)
- [`Side.First()`](../../launcher/app/Side.cs#L118)
- [`Side.Back()`](../../launcher/app/Side.cs#L120): From a row to the list at the left first.
- [`WithMenu.WithMenu(Value inner, Func<IList<Entry>> menu)`](../../launcher/app/Side.cs#L135)
- [`WithMenu.Open()`](../../launcher/app/Side.cs#L143)
- [`WithMenu.Mark(bool on)`](../../launcher/app/Side.cs#L150)
- [`WithMenu.On(NavKey k)`](../../launcher/app/Side.cs#L151)
- [`WithBtn.WithBtn(Value inner, Btn b)`](../../launcher/app/Side.cs#L167)
- [`WithBtn.Mark(bool on)`](../../launcher/app/Side.cs#L172)
- [`WithBtn.On(NavKey k)`](../../launcher/app/Side.cs#L173)
- [`Word.Word(string s)`](../../launcher/app/Side.cs#L186)
- [`Word.On(NavKey k)`](../../launcher/app/Side.cs#L187)
- [`Catch.Catch(string beside, double width, Action press)`](../../launcher/app/Side.cs#L197)
- [`Catch.Show(string s, bool waits)`](../../launcher/app/Side.cs#L207)
- [`Catch.Draw()`](../../launcher/app/Side.cs#L210)
- [`Catch.On(NavKey k)`](../../launcher/app/Side.cs#L211)
- [`Catch.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/Side.cs#L213)
- [`Goes.Goes(Action a)`](../../launcher/app/Side.cs#L220)
- [`Goes.Goes(Action a, string word)`](../../launcher/app/Side.cs#L221)
- [`Goes.On(NavKey k)`](../../launcher/app/Side.cs#L228)
- [`RowList.RowList()`](../../launcher/app/Side.cs#L234)
- [`RowList.Add(string name, string under, Value v)`](../../launcher/app/Side.cs#L235)
- [`RowList.Typed(string text, string hint, int max, Func<string, bool> take)`](../../launcher/app/Side.cs#L242): A line to type in. take: false puts back what was there.
- [`Nothing.Nothing(string text, Btn b)`](../../launcher/app/Side.cs#L252)
- [`Nothing.Nothing(string text, Btn b, string art, Btn second = null)`](../../launcher/app/Side.cs#L254): art: a print above the words (Art.cs).
- [`Selection.May(Line x)`](../../launcher/app/Side.cs#L285)
- [`Selection.Has(Line x)`](../../launcher/app/Side.cs#L286)
- [`Selection.From(string id)`](../../launcher/app/Side.cs#L287)
- [`Selection.Flip(Line x)`](../../launcher/app/Side.cs#L288)
- [`Selection.To(List<Line> l, int at, int to)`](../../launcher/app/Side.cs#L290): Everything from where one was last to this line; the stretch before it counts no more. at: where one is when nothing was selected yet.
- [`Selection.All(List<Line> l)`](../../launcher/app/Side.cs#L297)
- [`Selection.End()`](../../launcher/app/Side.cs#L298)
- [`Selection.Of(List<Line> l)`](../../launcher/app/Side.cs#L299)
- [`Selection.Count(List<Line> l)`](../../launcher/app/Side.cs#L301): The things, not the lines.
- [`BigList.BigList()`](../../launcher/app/Side.cs#L322)
- [`BigList.Set(List<Line> l)`](../../launcher/app/Side.cs#L337)
- [`BigList.Sift()`](../../launcher/app/Side.cs#L339)
- [`BigList.First1()`](../../launcher/app/Side.cs#L353)
- [`BigList.Plain(string s)`](../../launcher/app/Side.cs#L355): Lower case, without the marks over letters.
- [`BigList.Again()`](../../launcher/app/Side.cs#L362)
- [`BigList.Top()`](../../launcher/app/Side.cs#L363)
- [`BigList.Draw()`](../../launcher/app/Side.cs#L365)
- [`BigList.Look()`](../../launcher/app/Side.cs#L383)
- [`BigList.To(int k)`](../../launcher/app/Side.cs#L384)
- [`BigList.On(NavKey k)`](../../launcher/app/Side.cs#L391)
- [`BigList.Told()`](../../launcher/app/Side.cs#L407)
- [`BigList.Flip(int k)`](../../launcher/app/Side.cs#L408)
- [`BigList.Reach(int k)`](../../launcher/app/Side.cs#L414)
- [`BigList.SelectAll()`](../../launcher/app/Side.cs#L415)
- [`BigList.EndSelecting()`](../../launcher/app/Side.cs#L416)
- [`BigList.Hit(int k, bool ctrl, bool shift)`](../../launcher/app/Side.cs#L418): A click with Ctrl or Shift held.
- [`BigList.Press(Key k, bool ctrl, bool shift)`](../../launcher/app/Side.cs#L420): Ctrl+A, Ctrl+Space, Shift+Up and Shift+Down.
- [`BigList.HasMenu(int k)`](../../launcher/app/Side.cs#L430)
- [`BigList.Choose(int k)`](../../launcher/app/Side.cs#L432)
- [`BigList.OpenMenu()`](../../launcher/app/Side.cs#L433)
- [`BigList.OnMouseWheel(MouseWheelEventArgs e)`](../../launcher/app/Side.cs#L440)
- [`BigList.Cell.Cell(BigList l)`](../../launcher/app/Side.cs#L450)
- [`BigList.Cell.Back()`](../../launcher/app/Side.cs#L469)
- [`BigList.Cell.Show(Line x, int k, bool mark)`](../../launcher/app/Side.cs#L470)
- [`Sheets.Type(Shell s, string title, string text, string hint, int max, string button, Func<string, ...)`](../../launcher/app/Side.cs#L490): One line to type in and a button. take: false leaves it open. empty: nothing typed is an answer too.
- [`Sheets.Code(Shell s, string title, string code, string line)`](../../launcher/app/Side.cs#L501): A code for a friend, and a button that copies the line to send.
- [`Table.Table(params UIElement[] beside)`](../../launcher/app/Side.cs#L515)

## SteamAdd.cs

[launcher/app/SteamAdd.cs](../../launcher/app/SteamAdd.cs), 62 lines

Add to Steam: this launcher in Steam's list, with pictures of its own, and out of it again. GT5\\scripts\\steam\_add.py does it.

- [`SteamAdd.Open(Shell s)`](../../launcher/app/SteamAdd.cs#L17)
- [`SteamAdd.Stand(string state)`](../../launcher/app/SteamAdd.cs#L23)
- [`SteamAdd.Do(string what)`](../../launcher/app/SteamAdd.cs#L37)
- [`SteamAdd.Line(Answer a)`](../../launcher/app/SteamAdd.cs#L42)
- [`SteamAdd.Picture()`](../../launcher/app/SteamAdd.cs#L43)
- [`SteamAdd.Show(Shell s, Action<string> shot)`](../../launcher/app/SteamAdd.cs#L56): For the pictures.

## Strip.cs

[launcher/app/Strip.cs](../../launcher/app/Strip.cs), 133 lines

The bottom of every page: PLAY, always at the same place at the right, and beside it what is going on. On the Play page the left side is the page's own (its version, an update); everywhere else it says what is being worked on, or what stands in the game's way.

- [`Foot.Foot(Shell s)`](../../launcher/app/Strip.cs#L20)
- [`Foot.Press()`](../../launcher/app/Strip.cs#L30)
- [`Foot.Refresh()`](../../launcher/app/Strip.cs#L36)
- [`Strip.Strip(Shell s)`](../../launcher/app/Strip.cs#L59)
- [`Strip.Cross()`](../../launcher/app/Strip.cs#L75)
- [`Strip.Refresh(string other)`](../../launcher/app/Strip.cs#L77): other: what the foot has to say when nothing is being done here.
- [`Strip.OnRenderSizeChanged(SizeChangedInfo i)`](../../launcher/app/Strip.cs#L93)
- [`PlayBtn.PlayBtn()`](../../launcher/app/Strip.cs#L104)
- [`PlayBtn.Show(string word, double p, bool working)`](../../launcher/app/Strip.cs#L113)
- [`PlayBtn.Look()`](../../launcher/app/Strip.cs#L121)

## Texts.cs

[launcher/app/Texts.cs](../../launcher/app/Texts.cs), 1112 lines

Every text of the launcher, each language beside the other: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian. (The names and values of the settings come with SettingsTable.cs.)

Settings: `GT5_LAUNCHER_LANG`, `PS3_LANG`

- [`T.Get(string key)`](../../launcher/app/Texts.cs#L1061)
- [`T.Has(string key)`](../../launcher/app/Texts.cs#L1068)
- [`T.English(string key)`](../../launcher/app/Texts.cs#L1069)
- [`T.Of(string[] v)`](../../launcher/app/Texts.cs#L1071): The one of several languages' words that fits; an empty one: English.
- [`T.Follow(Settings s)`](../../launcher/app/Texts.cs#L1079): The language chosen for the game is the launcher's too, where the launcher has it; GT5\_LAUNCHER\_LANG in settings.bat names another. Nothing chosen: Windows' own.
- [`T.Use(string code)`](../../launcher/app/Texts.cs#L1086)
- [`T.FromGame(string g)`](../../launcher/app/Texts.cs#L1091)
- [`T.WindowsGame()`](../../launcher/app/Texts.cs#L1099): Windows' language as the game names it (what it takes when none is chosen).

## TextsLeague.cs

[launcher/app/TextsLeague.cs](../../launcher/app/TextsLeague.cs), 226 lines

The words of the ranked races (League.cs and its pages). Languages in the order of Texts.cs: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian.

## TextsMods.cs

[launcher/app/TextsMods.cs](../../launcher/app/TextsMods.cs), 679 lines

The words on the mods' cards (Gallery.cs): "g.\<card\>" its name, "g.\<card\>.l" its one line, at most seven words in English. The languages stand in the order of Texts.cs: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian.

## TextsSeason.cs

[launcher/app/TextsSeason.cs](../../launcher/app/TextsSeason.cs), 165 lines

The words of the racing career's window (Season.cs), of the championship maker's (CupMaker.cs) and of the licence maker's (LicenceMaker.cs). The languages stand in the order of Texts.cs: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian.

## Traffic.cs

[launcher/app/Traffic.cs](../../launcher/app/Traffic.cs), 63 lines

Traffic: one lap of the Nürburgring in the player's own car, through slow cars spread over the first kilometres. GT5\\scripts\\career\_race.py makes the race and reads the times.

- [`Traffic.Show(Shell s, Action<string> shot)`](../../launcher/app/Traffic.cs#L15)
- [`Traffic.Scene(Shell s, int many, string time)`](../../launcher/app/Traffic.cs#L18): The picture of the lap: the track, the light of the hour, and as many cars as there will be.
- [`Traffic.Open(Shell s)`](../../launcher/app/Traffic.cs#L34)
- [`Traffic.Choice(Hub A, RowList p, string name, string[] ids, string[] names, string arg, string now, ...)`](../../launcher/app/Traffic.cs#L57)

## Ui.cs

[launcher/app/Ui.cs](../../launcher/app/Ui.cs), 616 lines

The launcher's look: colours, letters and the few controls every page is made of. WPF from code, no XAML.

A control the keyboard and the controller can reach is a Stop. The Shell (Shell.cs) moves between them and keeps which one is current itself, so a page works the same in a window, in a picture (--screenshot) and in the tests.

- [`Ui.ZoomFor(double w, double h)`](../../launcher/app/Ui.cs#L25)
- [`Ui.Rgb(int v)`](../../launcher/app/Ui.cs#L39)
- [`Ui.Fix(Color c)`](../../launcher/app/Ui.cs#L40)
- [`Ui.Label(string s, double size, Brush b)`](../../launcher/app/Ui.cs#L42)
- [`Ui.Bold(string s, double size, Brush b)`](../../launcher/app/Ui.cs#L46)
- [`Ui.Mark(double high)`](../../launcher/app/Ui.cs#L49): The launcher's mark, drawn by moonphase: an outlined 5 and two triangles. In the units of that drawing, 200 high.
- [`Ui.Big(string s, double size, Brush b)`](../../launcher/app/Ui.cs#L60)
- [`Ui.Icon(string data, Brush b, double thick)`](../../launcher/app/Ui.cs#L63): A line drawing in a box of 16 x 16.
- [`Ui.Fade(UIElement e, double to, int ms)`](../../launcher/app/Ui.cs#L73)
- [`Ui.Stops(DependencyObject at, List<Stop> into)`](../../launcher/app/Ui.cs#L80): The stops below an element, in the order they are drawn. (Not IsVisible: that says false without a window.)
- [`Ui.Above(DependencyObject d)`](../../launcher/app/Ui.cs#L88)
- [`Ui.Where(FrameworkElement e, Visual root)`](../../launcher/app/Ui.cs#L93)
- [`Ui.Ends(Rect r, double width)`](../../launcher/app/Ui.cs#L99): Where a menu of that width goes that ends where its button ends. The button may be gone already: a list that fills itself anew while one clicks.
- [`Ui.Ends(Rect r, double width, double back)`](../../launcher/app/Ui.cs#L100)
- [`Stop.Stop()`](../../launcher/app/Ui.cs#L112)
- [`Stop.Mark(bool on)`](../../launcher/app/Ui.cs#L118)
- [`Stop.On(NavKey k)`](../../launcher/app/Ui.cs#L120): Left and right change a value, Ok presses. False: not for me.
- [`Stop.Press()`](../../launcher/app/Ui.cs#L121)
- [`Stop.Look()`](../../launcher/app/Ui.cs#L122)
- [`Stop.OnMouseEnter(MouseEventArgs e)`](../../launcher/app/Ui.cs#L124)
- [`Stop.OnMouseLeave(MouseEventArgs e)`](../../launcher/app/Ui.cs#L125)
- [`Stop.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../launcher/app/Ui.cs#L126)
- [`Stop.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/Ui.cs#L133)
- [`Stop.OnCreateAutomationPeer()`](../../launcher/app/Ui.cs#L139)
- [`Stop.Peer.Peer(Stop s)`](../../launcher/app/Ui.cs#L144)
- [`Stop.Peer.GetNameCore()`](../../launcher/app/Ui.cs#L145)
- [`Stop.Peer.GetClassNameCore()`](../../launcher/app/Ui.cs#L146)
- [`Stop.Peer.GetAutomationControlTypeCore()`](../../launcher/app/Ui.cs#L147)
- [`Stop.Peer.GetPattern(PatternInterface p)`](../../launcher/app/Ui.cs#L148)
- [`Stop.Peer.Invoke()`](../../launcher/app/Ui.cs#L149)
- [`Btn.Btn(string s, Look2 l)`](../../launcher/app/Ui.cs#L161)
- [`Btn.Btn(string s, Look2 l, Action a)`](../../launcher/app/Ui.cs#L172)
- [`Btn.Look()`](../../launcher/app/Ui.cs#L175)
- [`IconBtn.IconBtn(string data, string say, double size, Action a)`](../../launcher/app/Ui.cs#L191)
- [`IconBtn.Look()`](../../launcher/app/Ui.cs#L197)
- [`Tab.Tab(string id, string s, bool side)`](../../launcher/app/Ui.cs#L214)
- [`Tab.Tab(string id, string s, TabLook l)`](../../launcher/app/Ui.cs#L215)
- [`Tab.Look()`](../../launcher/app/Ui.cs#L233)
- [`Value.Mark(bool on)`](../../launcher/app/Ui.cs#L250): the row it stands in is the current stop
- [`Value.Walks(NavKey k)`](../../launcher/app/Ui.cs#L251): left or right goes to another place inside it
- [`Value.Value()`](../../launcher/app/Ui.cs#L252)
- [`Switch.Switch(bool v)`](../../launcher/app/Ui.cs#L261)
- [`Switch.Show(bool move)`](../../launcher/app/Ui.cs#L268)
- [`Switch.Flip()`](../../launcher/app/Ui.cs#L275)
- [`Switch.On(NavKey k)`](../../launcher/app/Ui.cs#L276)
- [`Switch.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/Ui.cs#L282)
- [`OnOff.OnOff(bool v, string on, string off)`](../../launcher/app/Ui.cs#L290)
- [`OnOff.On(NavKey k)`](../../launcher/app/Ui.cs#L300)
- [`OnOff.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/Ui.cs#L302)
- [`Segments.Segments(string[] names, int chosen)`](../../launcher/app/Ui.cs#L312)
- [`Segments.Fit(IList<string> names)`](../../launcher/app/Ui.cs#L332): They have room beside each other in the width every value has.
- [`Segments.Show()`](../../launcher/app/Ui.cs#L342)
- [`Segments.Pick(int i)`](../../launcher/app/Ui.cs#L350)
- [`Segments.On(NavKey k)`](../../launcher/app/Ui.cs#L351)
- [`Drop.Drop(string[] names, int chosen, string empty)`](../../launcher/app/Ui.cs#L370)
- [`Drop.Set(string[] n, int chosen)`](../../launcher/app/Ui.cs#L383)
- [`Drop.Show()`](../../launcher/app/Ui.cs#L384)
- [`Drop.Pick(int i)`](../../launcher/app/Ui.cs#L385)
- [`Drop.Open()`](../../launcher/app/Ui.cs#L386)
- [`Drop.On(NavKey k)`](../../launcher/app/Ui.cs#L393)
- [`Drop.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../launcher/app/Ui.cs#L401)
- [`Slide.Slide(double min, double max, double step, double v, Func<double, string> say)`](../../launcher/app/Ui.cs#L416)
- [`Slide.Fit(double x)`](../../launcher/app/Ui.cs#L432)
- [`Slide.To(double x)`](../../launcher/app/Ui.cs#L433)
- [`Slide.Take(double x)`](../../launcher/app/Ui.cs#L434)
- [`Slide.Show()`](../../launcher/app/Ui.cs#L436)
- [`Slide.On(NavKey k)`](../../launcher/app/Ui.cs#L441)
- [`Fact.Fact(string s)`](../../launcher/app/Ui.cs#L454)
- [`Fact.On(NavKey k)`](../../launcher/app/Ui.cs#L455)
- [`Buttons.Buttons(params Btn[] b)`](../../launcher/app/Ui.cs#L464)
- [`Buttons.Mark(bool on)`](../../launcher/app/Ui.cs#L470)
- [`Buttons.On(NavKey k)`](../../launcher/app/Ui.cs#L471)
- [`Row.Row(string name, string under, Value v)`](../../launcher/app/Ui.cs#L492)
- [`Row.Picture(ImageSource b)`](../../launcher/app/Ui.cs#L514): A small picture before the name; null: the empty place for one.
- [`Row.Icon(ImageSource b, bool on)`](../../launcher/app/Ui.cs#L516): The same for a square one; on: false: not had yet, so paler.
- [`Row.Back()`](../../launcher/app/Ui.cs#L519)
- [`Row.Look()`](../../launcher/app/Ui.cs#L520)
- [`Row.On(NavKey k)`](../../launcher/app/Ui.cs#L526)
- [`Field.Field(string text, string hint1, int max)`](../../launcher/app/Ui.cs#L544)
- [`Field.Hint()`](../../launcher/app/Ui.cs#L558)
- [`Field.End()`](../../launcher/app/Ui.cs#L559)
- [`Field.Finish()`](../../launcher/app/Ui.cs#L560)
- [`Field.On(NavKey k)`](../../launcher/app/Ui.cs#L561)
- [`FieldValue.FieldValue(Field f, double w)`](../../launcher/app/Ui.cs#L572)
- [`FieldValue.On(NavKey k)`](../../launcher/app/Ui.cs#L573)
- [`Scroll.Scroll(UIElement content)`](../../launcher/app/Ui.cs#L582)
- [`Scroll.ArrangeOverride(Size s)`](../../launcher/app/Ui.cs#L594)
- [`Scroll.Place()`](../../launcher/app/Ui.cs#L595)
- [`Scroll.Show(FrameworkElement e)`](../../launcher/app/Ui.cs#L604): The element whole in view, with a little air.

## Updates.cs

[launcher/app/Updates.cs](../../launcher/app/Updates.cs), 392 lines

Updates of the port: what GitHub has, whether it is newer than what is installed, and installing it while the launcher goes on (Updating.cs reads how far it is; UpdateWindow.cs is the window older launchers and the installer show for it).

- [`Updater.Updater(Hub a)`](../../launcher/app/Updates.cs#L30)
- [`Updater.Pending(Paths p)`](../../launcher/app/Updates.cs#L34): The update that was stopped while it converted or built the game (the window closed, the PC went off): the folder already carries the new version's name with the old game in it.
- [`Updater.Half(Paths p)`](../../launcher/app/Updates.cs#L36): The version it was on its way to, as update.ps1 calls it ("v1.0.2", "test build 71"); null when there is none.
- [`Updater.Finish()`](../../launcher/app/Updates.cs#L52)
- [`Updater.Goal()`](../../launcher/app/Updates.cs#L53)
- [`Updater.Edited()`](../../launcher/app/Updates.cs#L64): Changes to the port's files that don't fit the new version: update.ps1, an older one's too, takes them back and keeps them in backups\\my-edits-\<time\>.patch.
- [`Updater.LookAside()`](../../launcher/app/Updates.cs#L75)
- [`Updater.ShowAside(Action seen, string file)`](../../launcher/app/Updates.cs#L89)
- [`Updater.Parse(string s)`](../../launcher/app/Updates.cs#L97)
- [`Updater.Newer(string a, string b)`](../../launcher/app/Updates.cs#L103): a newer than b
- [`Updater.TestNumber(string tag)`](../../launcher/app/Updates.cs#L110)
- [`Updater.IsTest(string v)`](../../launcher/app/Updates.cs#L111)
- [`Updater.Say(string v)`](../../launcher/app/Updates.cs#L113): A version as a player reads it: 1.0.2, Test build 68, Development build abc123; nothing when none is recorded.
- [`Updater.Offer(out string extra)`](../../launcher/app/Updates.cs#L122): What there is to install: the tag, or "" when this install is up to date. A release taken back (channels.json "pulled") is left for the one the channel gives now. extra: what update.ps1 is told.
- [`Updater.Offer()`](../../launcher/app/Updates.cs#L132)
- [`Updater.Before()`](../../launcher/app/Updates.cs#L134): The version this install had before, when it can go back to it.
- [`Updater.Check()`](../../launcher/app/Updates.cs#L144)
- [`Updater.Str(Dictionary<string, object> d, string k)`](../../launcher/app/Updates.cs#L160)
- [`Updater.Ask(string channel)`](../../launcher/app/Updates.cs#L161)
- [`Updater.ReadChannels(string json, List<string> pulled)`](../../launcher/app/Updates.cs#L211): channels.json: the release each channel gives (one with none of its own gives the next faster one's: stable -\> weekly -\> test), or null when there is no file or it names no release yet
- [`Updater.IsBig(List<string> tags, string from, string to)`](../../launcher/app/Updates.cs#L239)
- [`Updater.ReadBig(string json)`](../../launcher/app/Updates.cs#L245)
- [`Updater.IsBigNow(string extra)`](../../launcher/app/Updates.cs#L257)
- [`Updater.WantMinutes()`](../../launcher/app/Updates.cs#L271)
- [`Updater.Span(int mins)`](../../launcher/app/Updates.cs#L276)
- [`Updater.BigMinutes()`](../../launcher/app/Updates.cs#L280)
- [`Updater.Run(string extra)`](../../launcher/app/Updates.cs#L308): extra: an update.ps1 option ("-Test", "-Back"), or null for the release. One question, and only for an update that takes long: how long, now or later.
- [`Updater.Asked(string options)`](../../launcher/app/Updates.cs#L310): By the command line, with update.ps1's own words ("-Test", "-Mods"; "-BigOk": the question was asked already).
- [`Updater.Run(string extra, bool agreed, bool finish)`](../../launcher/app/Updates.cs#L315)
- [`Updater.AskBig(string extra, int mins)`](../../launcher/app/Updates.cs#L344)
- [`Updater.Note(string l)`](../../launcher/app/Updates.cs#L349)
- [`Updater.CloseLog()`](../../launcher/app/Updates.cs#L350)
- [`Updater.Tick()`](../../launcher/app/Updates.cs#L352)
- [`Updater.Stopped(Paths p, UpdateSteps s)`](../../launcher/app/Updates.cs#L372)
- [`Updater.Restart()`](../../launcher/app/Updates.cs#L382)
- [`Updater.Kill()`](../../launcher/app/Updates.cs#L389): The launcher closes: the update ends with it, and Finish goes on with it at the next start.

## Updating.cs

[launcher/app/Updating.cs](../../launcher/app/Updating.cs), 241 lines

What the long scripts say while they work, as one figure from 0 to 1 that goes by time: an update (and why it stopped when it did), another version of the game, the Master Mod, the game built again.

- [`StepBar.StepBar(DateTime now)`](../../launcher/app/Updating.cs#L18)
- [`StepBar.Line(string line, DateTime now)`](../../launcher/app/Updating.cs#L19)
- [`StepBar.Step(double l, double h, double secs, DateTime now)`](../../launcher/app/Updating.cs#L20)
- [`StepBar.Step(string key, double l, double h, double secs, DateTime now)`](../../launcher/app/Updating.cs#L21)
- [`StepBar.At(double part, DateTime now)`](../../launcher/app/Updating.cs#L22)
- [`StepBar.Rest(double part, double secs, DateTime now)`](../../launcher/app/Updating.cs#L24): From here on it doesn't count any more: what is left of the step goes by its time.
- [`StepBar.Part(DateTime now)`](../../launcher/app/Updating.cs#L25)
- [`StepBar.Num(Match m, int i)`](../../launcher/app/Updating.cs#L31)
- [`StepBar.Linked(string t)`](../../launcher/app/Updating.cs#L33): gt5.exe is linked: the build's last step, whatever its count (ninja's total can have a few that never come: "\[260/263\]").
- [`StepBar.Waits(string t)`](../../launcher/app/Updating.cs#L35): build\_run.ps1: how much of the build the one long step is that says nothing until it is done.
- [`StepBar.Of(double n, double of)`](../../launcher/app/Updating.cs#L36)
- [`VersionSteps.VersionSteps(DateTime now)`](../../launcher/app/Updating.cs#L49)
- [`VersionSteps.Line(string line, DateTime now)`](../../launcher/app/Updating.cs#L50)
- [`MasterSteps.MasterSteps(DateTime now)`](../../launcher/app/Updating.cs#L65)
- [`MasterSteps.Line(string line, DateTime now)`](../../launcher/app/Updating.cs#L66)
- [`SetupSteps.SetupSteps(DateTime now)`](../../launcher/app/Updating.cs#L85)
- [`SetupSteps.Go(string key, double a, double b, DateTime now)`](../../launcher/app/Updating.cs#L95): A step between two moments of the whole, in seconds from its beginning.
- [`SetupSteps.Line(string line, DateTime now)`](../../launcher/app/Updating.cs#L96)
- [`UpdateSteps.UpdateSteps(DateTime now)`](../../launcher/app/Updating.cs#L174)
- [`UpdateSteps.Line(string line, DateTime now)`](../../launcher/app/Updating.cs#L176)
- [`UpdateSteps.Why()`](../../launcher/app/Updating.cs#L223): The text for how it ended (T.Get): the player's game open, no way to github.com, or anything else.
- [`UpdateSteps.NetKind(string line)`](../../launcher/app/Updating.cs#L231): What git said when it couldn't fetch: "cert" when something on the way replaced GitHub's certificate (an antivirus that reads encrypted connections, a company's network), "cut" when the connection ended in the middle ...

## Version.cs

[launcher/app/Version.cs](../../launcher/app/Version.cs), 204 lines

The game's own version (1.00 on the disc, 2.xx with Sony's updates) and its packages: which one is there, changing it, and finishing or taking back a change that was cut short.

- [`VersionWork.VersionWork(Hub a)`](../../launcher/app/Version.cs#L15)
- [`VersionWork.Forget()`](../../launcher/app/Version.cs#L20)
- [`VersionWork.Read()`](../../launcher/app/Version.cs#L21)
- [`VersionWork.Sfo(string file, string key)`](../../launcher/app/Version.cs#L37): A string of a PARAM.SFO, "" when it can't be read.
- [`VersionWork.Show(Action<GameVersions> then)`](../../launcher/app/Version.cs#L62): What game\_version.ps1 -Show says about it, asked beside the window.
- [`VersionWork.Packages(string[] files)`](../../launcher/app/Version.cs#L82): Sony's packages (updates, DLC), by the port's own unpacker (install\_pkg.ps1).
- [`VersionWork.To(string ver, StepBar bar, Action<bool, bool> then)`](../../launcher/app/Version.cs#L98): To another version: downloads Sony's updates or puts the disc's version back (game\_version.ps1), then builds the game for it. then: instead of the build, with (it worked, the game still needs building).
- [`VersionWork.Go(HelperJob j, string[] args, Func<string, string> why, Action<bool, bool> then)`](../../launcher/app/Version.cs#L113)
- [`VersionWork.Installed(bool ok)`](../../launcher/app/Version.cs#L138)
- [`VersionWork.Build(Action<bool> then)`](../../launcher/app/Version.cs#L140): setup.ps1 does whatever is still to do: for a new game executable, convert it and build the game. from: how far the whole is by then.
- [`VersionWork.Build(double first, Action<bool> then)`](../../launcher/app/Version.cs#L141)
- [`VersionWork.NotDone(string from, bool rebuild)`](../../launcher/app/Version.cs#L153): A change of version, or its build, didn't get to its end. from: the version its script has put back ("" when the script was stopped, by Cancel say: then that is done here). false: nothing was kept to go back to.
- [`VersionWork.Back(string what, string how)`](../../launcher/app/Version.cs#L161): version\_change.ps1 puts the version before back (-Back), or does what is right for a change that was cut short (-Settle). It renames what was kept, so it takes moments; it has no Cancel.
- [`VersionWork.LeftOver()`](../../launcher/app/Version.cs#L176): The change is done and the PC went off while what was kept was being deleted: the rest goes now.
- [`VersionWork.Unfinished(string how)`](../../launcher/app/Version.cs#L189): At start, and before anything that needs the game whole: a change of version that isn't done. One cut short while its files were put in place goes back by itself; where only the build is left the player chooses. false

## Vertical.cs

[launcher/app/Vertical.cs](../../launcher/app/Vertical.cs), 217 lines

Mods \> Highlights and Vertical video: the clips of the last races and the videos the player recorded, as pictures. A press plays one in the PC's own player; its menu makes a tall one of it for phones (vertical.py, beside the others in screenshots\\vertical).

Settings: `GT5_HIGHLIGHTS`, `GT5_HUD_HIDDEN`, `GT5_HUD_LAYOUT`, `GT5_HUD_THEME`, `GT5_SHOT_DIR`

- [`VideoPicture.Of(string file, int w, int h)`](../../launcher/app/Vertical.cs#L29)
- [`VerticalVideo.Dir(Hub A, string key, string own)`](../../launcher/app/Vertical.cs#L49)
- [`VerticalVideo.NameOf(string file)`](../../launcher/app/Vertical.cs#L51): A clip's name ends with what it shows (gt5\_highlights.cpp).
- [`VerticalVideo.All(Hub A)`](../../launcher/app/Vertical.cs#L56)
- [`VerticalVideo.Tile.Tile(Video v, Func<IList<Entry>> menu)`](../../launcher/app/Vertical.cs#L101)
- [`VerticalVideo.Tile.Badge(Grid g, string text, HorizontalAlignment x, VerticalAlignment y)`](../../launcher/app/Vertical.cs#L120)
- [`VerticalVideo.Tile.Where(string track)`](../../launcher/app/Vertical.cs#L125): The track below, the day on the picture; without a track the day is below.
- [`VerticalVideo.Tile.Take(BitmapSource p)`](../../launcher/app/Vertical.cs#L126)
- [`VerticalVideo.Tile.Menu()`](../../launcher/app/Vertical.cs#L131)
- [`VerticalVideo.Tile.Look()`](../../launcher/app/Vertical.cs#L136)
- [`VerticalVideo.Tile.On(NavKey k)`](../../launcher/app/Vertical.cs#L138): The menu without a mouse: Delete, or the button that puts a setting back.
- [`VerticalVideo.Open(Shell s)`](../../launcher/app/Vertical.cs#L141)
- [`VerticalVideo.Pictures(List<Tile> tiles, Func<bool> open)`](../../launcher/app/Vertical.cs#L177): One after the other on a thread of its own: Windows makes them the first time, which takes a moment each.
- [`VerticalVideo.Delete(Hub A, Video v)`](../../launcher/app/Vertical.cs#L193)
- [`VerticalVideo.Ask(Shell s, Video v)`](../../launcher/app/Vertical.cs#L199): With position and times cut out of the display over the picture: on where GT5's own display is on and stands where GT5 has it.
- [`VerticalVideo.Make(Shell s, Video v, bool hud)`](../../launcher/app/Vertical.cs#L207)

## WheelMath.cs

[launcher/app/WheelMath.cs](../../launcher/app/WheelMath.cs), 383 lines

How the game reads a wheel, its pedals and its shifter: the switches of settings.bat with the lines of a file in GT5\\controls (WheelSetup), and what wheel\_host\_win.c makes of them with the controllers there are (WheelMath). Without a window.

Settings: `PS3_KEYS_STEER`, `PS3_MOUSE_STEER`, `PS3_PAD_STEER`, `PS3_TILT_STEER`, `PS3_WHEEL`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_BUTTON_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE`, `PS3_WHEEL_FFB`, `PS3_WHEEL_FFB_INVERT`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEADZONE`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_RANGE`, `PS3_WHEEL_SHIFTER_DEVICE`, `PS3_WHEEL_THROTTLE_DEVICE`

- [`WheelSetup.From(Func<string, string> get, Dictionary<string, string> prof)`](../../launcher/app/WheelMath.cs#L30): get: a switch's value; prof: the wheel's profile lines (ReadProfile), or null.
- [`WheelSetup.Val(Dictionary<string, string> d, string k)`](../../launcher/app/WheelMath.cs#L75)
- [`WheelSetup.AxisWord(string s)`](../../launcher/app/WheelMath.cs#L78): "RZinv", "rz inverted", "Slider", "none" -\> "RZ", "S0", "NONE"; "" = not an axis
- [`WheelSetup.PedalsWords()`](../../launcher/app/WheelMath.cs#L86)
- [`WheelSetup.SetWord(string words, string name, string value)`](../../launcher/app/WheelMath.cs#L98): Words like PS3\_WHEEL\_BUTTONS' with one set ("gear1", "5"; "" takes it out), the others as they were.
- [`WheelSetup.GetWord(string words, string name)`](../../launcher/app/WheelMath.cs#L112)
- [`WheelMath.Matches(DiDevice d, string match)`](../../launcher/app/WheelMath.cs#L137)
- [`WheelMath.On(string v)`](../../launcher/app/WheelMath.cs#L144)
- [`WheelMath.GameWheel(List<DiDevice> devs, WheelSetup w, Func<string, string> get)`](../../launcher/app/WheelMath.cs#L148): The device the game takes as the wheel (read\_settings, enum\_cb), null = none. PS3\_WHEEL off, or mouse, stick or tilt steering: none.
- [`WheelMath.Find(List<DiDevice> devs, string match, DiDevice wheel)`](../../launcher/app/WheelMath.cs#L181): A device of its own the game finds for a setting: the first listed that matches, never the wheel itself.
- [`WheelMath.ModelPedals(int vid, int pid)`](../../launcher/app/WheelMath.cs#L189): The pedals' default axes on the wheel itself, by model (map\_model\_defaults): throttle, brake, clutch.
- [`WheelMath.AxisIndex(string s)`](../../launcher/app/WheelMath.cs#L202)
- [`WheelMath.Separate(string match, DiDevice wheel)`](../../launcher/app/WheelMath.cs#L204)
- [`WheelMath.Source(WheelSetup w, int p, DiDevice wheel)`](../../launcher/app/WheelMath.cs#L207): Where pedal p is read from (pedal\_src): 0..2 = its own device, 3 = the pedals' device, -1 = the wheel.
- [`WheelMath.TakeRest(DiDevice d)`](../../launcher/app/WheelMath.cs#L216): Where the axes rest (the game: the first reading with an axis off the middle, wheel\_host\_win.c dev\_poll).
- [`WheelMath.Resolve(WheelSetup w, List<DiDevice> devs, DiDevice wheel)`](../../launcher/app/WheelMath.cs#L225): Every pedal as the game will read it with the devices connected now (build\_map, pedals\_settle, pedals\_map\_device, pedals\_settle\_devices, pedals\_decide).
- [`WheelMath.Mid(int[] rest, int a)`](../../launcher/app/WheelMath.cs#L316)
- [`WheelMath.Pedal(PedalRead r, int deadZonePct)`](../../launcher/app/WheelMath.cs#L319): One pedal's value as the game makes it (pedal()), 0 = released, 1 = all the way down.
- [`WheelMath.PedalValue(int v, int rest, bool inv, bool split, int splitAt, bool below, int deadZonePct)`](../../launcher/app/WheelMath.cs#L325)
- [`WheelMath.Steer(int v)`](../../launcher/app/WheelMath.cs#L343)
- [`WheelMath.NeedsInv(int rest, int pressed)`](../../launcher/app/WheelMath.cs#L346): A pedal pushed from rest to pressed: whether it needs "inv" for the game to read it released at rest.
- [`WheelMath.ThrottleInvCombined(int p, int rest, int pressed)`](../../launcher/app/WheelMath.cs#L354): Throttle and brake on one axis resting in the middle (combined pedals), one of them pushed from rest to pressed: whether the throttle needs "inv" (the throttle is the side below the rest point unless it has "inv").
- [`WheelMath.RestsMid(int rest)`](../../launcher/app/WheelMath.cs#L361)
- [`WheelMath.Moved(List<DiDevice> devs, Dictionary<DiDevice, int[]> bases, float min, out int axis, ...)`](../../launcher/app/WheelMath.cs#L364): Of the axes that moved since base, the one that moved most past min (0..1 of the travel), else null.

## WheelRead.cs

[launcher/app/WheelRead.cs](../../launcher/app/WheelRead.cs), 715 lines

Reading the game controllers: DirectInput 8, in a process of its own that the launcher starts (--wheel-reader).

- [`ComObj.ComObj(IntPtr p)`](../../launcher/app/WheelRead.cs#L32)
- [`ComObj.Fn(int slot)`](../../launcher/app/WheelRead.cs#L33)
- [`ComObj.Release()`](../../launcher/app/WheelRead.cs#L44)
- [`DiRoot.DiRoot(IntPtr p)`](../../launcher/app/WheelRead.cs#L56)
- [`DiRoot.CreateDevice(ref Guid rguid, out IntPtr dev, IntPtr outer)`](../../launcher/app/WheelRead.cs#L57)
- [`DiRoot.EnumDevices(int devType, DInput.EnumCb cb, IntPtr pvRef, int flags)`](../../launcher/app/WheelRead.cs#L58)
- [`DiDev.DiDev(IntPtr p)`](../../launcher/app/WheelRead.cs#L64)
- [`DiDev.GetCapabilities(IntPtr caps)`](../../launcher/app/WheelRead.cs#L65)
- [`DiDev.SetProperty(IntPtr prop, IntPtr header)`](../../launcher/app/WheelRead.cs#L66)
- [`DiDev.Acquire()`](../../launcher/app/WheelRead.cs#L67)
- [`DiDev.Unacquire()`](../../launcher/app/WheelRead.cs#L68)
- [`DiDev.GetDeviceState(int size, IntPtr data)`](../../launcher/app/WheelRead.cs#L69)
- [`DiDev.SetDataFormat(IntPtr format)`](../../launcher/app/WheelRead.cs#L70)
- [`DiDev.SetCooperativeLevel(IntPtr hwnd, int flags)`](../../launcher/app/WheelRead.cs#L71)
- [`DiDev.GetObjectInfo(IntPtr info, int obj, int how)`](../../launcher/app/WheelRead.cs#L72)
- [`DiDev.CreateEffect(ref Guid rguid, IntPtr effect, out IntPtr fx, IntPtr outer)`](../../launcher/app/WheelRead.cs#L73)
- [`DiDev.SendForceFeedbackCommand(int flags)`](../../launcher/app/WheelRead.cs#L74)
- [`DiDev.Poll()`](../../launcher/app/WheelRead.cs#L75)
- [`DiFx.DiFx(IntPtr p)`](../../launcher/app/WheelRead.cs#L80)
- [`DiFx.SetParameters(IntPtr effect, int flags)`](../../launcher/app/WheelRead.cs#L81)
- [`DiFx.Start(int iterations, int flags)`](../../launcher/app/WheelRead.cs#L82)
- [`DiFx.Stop()`](../../launcher/app/WheelRead.cs#L83)
- [`DiFx.Unload()`](../../launcher/app/WheelRead.cs#L84)
- [`DiDevice.ToString()`](../../launcher/app/WheelRead.cs#L108)
- [`DiDevice.Take(DiDevice n)`](../../launcher/app/WheelRead.cs#L110): What a newer list says of the same controller (its readings and its rest stay).
- [`DInput.Add(IntPtr p, int off)`](../../launcher/app/WheelRead.cs#L130)
- [`DInput.Alloc(int n)`](../../launcher/app/WheelRead.cs#L131)
- [`DInput.ReadGuid(IntPtr p, int off)`](../../launcher/app/WheelRead.cs#L137)
- [`DInput.Start()`](../../launcher/app/WheelRead.cs#L144)
- [`DInput.MakeFormat()`](../../launcher/app/WheelRead.cs#L164): c\_dfDIJoystick2's first part (the game's format): X Y Z Rx Ry Rz, two sliders, four POVs, 128 buttons, each optional and of any instance, at DIJOYSTATE2's offsets. Allocated once, for the launcher's lifetime.
- [`DInput.Enumerate()`](../../launcher/app/WheelRead.cs#L198): Every attached game controller, in DirectInput's order (the order the game looks at them in).
- [`DInput.PropDword(DiDev dev, int prop, int value)`](../../launcher/app/WheelRead.cs#L227)
- [`DInput.Open(DiDevice d, IntPtr hwnd)`](../../launcher/app/WheelRead.cs#L236): Opened to be read only (not exclusive, in the background), with the game's range: 0-65535, no dead zone.
- [`DInput.Read(DiDevice d)`](../../launcher/app/WheelRead.cs#L281)
- [`DInput.Close(DiDevice d)`](../../launcher/app/WheelRead.cs#L299)
- [`DInput.Push(DiDevice d, IntPtr hwnd, int pct)`](../../launcher/app/WheelRead.cs#L310): A gentle push to one side, then the other (0.4 s each, at pct % of the wheel's full force), on a press only. The wheel is taken exclusively for that and given back. "" when it went, else what stopped it.
- [`WheelReaderHost.Run(string[] args)`](../../launcher/app/WheelRead.cs#L394)
- [`WheelReaderHost.Clean(string s)`](../../launcher/app/WheelRead.cs#L420)
- [`WheelReaderHost.Label(DiDevice d)`](../../launcher/app/WheelRead.cs#L421)
- [`WheelReaderHost.Send(string line)`](../../launcher/app/WheelRead.cs#L422)
- [`WheelReaderHost.At(string what, string who)`](../../launcher/app/WheelRead.cs#L426)
- [`WheelReaderHost.Tick()`](../../launcher/app/WheelRead.cs#L428)
- [`WheelReaderHost.StateLine(DiDevice d)`](../../launcher/app/WheelRead.cs#L460)
- [`WheelReaderHost.Join(int[] v)`](../../launcher/app/WheelRead.cs#L467)
- [`WheelReaderHost.Scan()`](../../launcher/app/WheelRead.cs#L474)
- [`WheelReaderHost.Command(string c)`](../../launcher/app/WheelRead.cs#L517)
- [`WheelReader.WheelReader(Action<string> log)`](../../launcher/app/WheelRead.cs#L555)
- [`WheelReader.Start()`](../../launcher/app/WheelRead.cs#L560)
- [`WheelReader.Stop()`](../../launcher/app/WheelRead.cs#L567)
- [`WheelReader.Work()`](../../launcher/app/WheelRead.cs#L578)
- [`WheelReader.Line(string l, List<DiDevice> next)`](../../launcher/app/WheelRead.cs#L629)
- [`WheelReader.Num(string s)`](../../launcher/app/WheelRead.cs#L675)
- [`WheelReader.Devices()`](../../launcher/app/WheelRead.cs#L678): The controllers of the newest list, each a copy of its own for the window.
- [`WheelReader.Read(DiDevice d)`](../../launcher/app/WheelRead.cs#L684): The newest reading of d into d.
- [`WheelReader.Push(DiDevice d, int pct)`](../../launcher/app/WheelRead.cs#L699): Test's push (DInput.Push, in the helper): waits for its end.

## WheelWork.cs

[launcher/app/WheelWork.cs](../../launcher/app/WheelWork.cs), 337 lines

Setting up a wheel, its pedals and its shifter: which part of which controller is what, found by moving it. Written at once: into settings.bat's switches, as the game's own menu does. Without a window: PartWheel.cs shows it, the tests move made-up controllers.

Settings: `PS3_WHEEL`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_BUTTON_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE`, `PS3_WHEEL_PEDALS`, `PS3_WHEEL_PEDAL_DEVICE`, `PS3_WHEEL_SHIFTER_DEVICE`, `PS3_WHEEL_THROTTLE_DEVICE`

- [`WheelWork.WheelWork(Func<string, string> get, Action<string, string> set, ControlFiles files)`](../../launcher/app/WheelWork.cs#L27)
- [`WheelWork.Read()`](../../launcher/app/WheelWork.cs#L30): The switches and the wheel's file as they are now, and what the game makes of them.
- [`WheelWork.Device()`](../../launcher/app/WheelWork.cs#L39)
- [`WheelWork.List(List<DiDevice> now)`](../../launcher/app/WheelWork.cs#L41): What Windows lists now. One that was there before keeps its readings.
- [`WheelWork.Tick(Func<DiDevice, bool> read)`](../../launcher/app/WheelWork.cs#L48): The newest readings (read: fills one in). A split axis or a clutch that rests in the middle is only known once the axes rest.
- [`WheelWork.Begin(string part)`](../../launcher/app/WheelWork.cs#L61)
- [`WheelWork.Stop()`](../../launcher/app/WheelWork.cs#L67)
- [`WheelWork.End(string line)`](../../launcher/app/WheelWork.cs#L68)
- [`WheelWork.Snapshot()`](../../launcher/app/WheelWork.cs#L69)
- [`WheelWork.Pressed(out DiDevice on)`](../../launcher/app/WheelWork.cs#L75): A button pressed since then (not one that was held), else -1.
- [`WheelWork.Watch()`](../../launcher/app/WheelWork.cs#L87)
- [`WheelWork.MatchOf(DiDevice d)`](../../launcher/app/WheelWork.cs#L106): What a \*\_DEVICE switch names a controller by: its name, or its VID:PID (which the game matches as well) when the name is empty or can't go through settings.bat unchanged
- [`WheelWork.Own(string from)`](../../launcher/app/WheelWork.cs#L113)
- [`WheelWork.TakeSteer(DiDevice d, int axis)`](../../launcher/app/WheelWork.cs#L115)
- [`WheelWork.TakePedal(int p, DiDevice d, int axis, int from)`](../../launcher/app/WheelWork.cs#L121)
- [`WheelWork.TakeGear(DiDevice on, int btn)`](../../launcher/app/WheelWork.cs#L145): 1st to 6th and reverse, one after the other, all from one shifter.
- [`WheelWork.TakeButton(string name, DiDevice d, int btn)`](../../launcher/app/WheelWork.cs#L162)
- [`WheelWork.ShifterDev()`](../../launcher/app/WheelWork.cs#L177)
- [`WheelWork.ButtonsDev()`](../../launcher/app/WheelWork.cs#L179)
- [`WheelWork.Usual(string name)`](../../launcher/app/WheelWork.cs#L185)
- [`WheelWork.Last(string words, string name)`](../../launcher/app/WheelWork.cs#L192)
- [`WheelWork.Word(string name)`](../../launcher/app/WheelWork.cs#L200): The button that gives name: "3", "s3" (the shifter's), "" for none.
- [`WheelWork.Down(string name)`](../../launcher/app/WheelWork.cs#L209)
- [`WheelWork.GearIn()`](../../launcher/app/WheelWork.cs#L217): The gear that is in, "" for none.
- [`WheelWork.SteerNow()`](../../launcher/app/WheelWork.cs#L231): -1..1; NaN: not read
- [`WheelWork.PedalNow(int p)`](../../launcher/app/WheelWork.cs#L236)
- [`WheelWork.From(string part, out bool there)`](../../launcher/app/WheelWork.cs#L238): The controller a part comes from when it isn't the wheel itself; there: it is connected.
- [`WheelWork.Touched(string part)`](../../launcher/app/WheelWork.cs#L254)
- [`WheelWork.Back(string part)`](../../launcher/app/WheelWork.cs#L263): As it comes: out of the switches, and out of the wheel's file.
- [`WheelWork.Drop(string line)`](../../launcher/app/WheelWork.cs#L281)
- [`WheelWork.None(string part)`](../../launcher/app/WheelWork.cs#L283): No such pedal, no button for it.
- [`WheelWork.CanReverse(int p)`](../../launcher/app/WheelWork.cs#L290)
- [`WheelWork.Reverse(int p)`](../../launcher/app/WheelWork.cs#L291)
- [`WheelWork.Reset()`](../../launcher/app/WheelWork.cs#L300): Everything as it comes. The wheel's file stays beside as .bak.
- [`WheelWork.Export()`](../../launcher/app/WheelWork.cs#L311): The wheel as a file: what its own says, with the switches' words over it, as the game reads it.
- [`WheelWork.Yield(Dictionary<string, string> lines)`](../../launcher/app/WheelWork.cs#L323): A file was taken in: what it says counts, not the switches' words for the same parts.

## Window.cs

[launcher/app/Window.cs](../../launcher/app/Window.cs), 157 lines

The window around the Shell: no frame of Windows' own, but moved, sized, snapped and maximised as any other; the keys and the controller.

- [`MainWindow.MainWindow(Hub a, string page)`](../../launcher/app/Window.cs#L31)
- [`MainWindow.Zoom()`](../../launcher/app/Window.cs#L61): The larger the window, the larger everything in it: on a big screen it isn't a small page in a corner.
- [`MainWindow.Edge()`](../../launcher/app/Window.cs#L66)
- [`MainWindow.Picture()`](../../launcher/app/Window.cs#L71)
- [`MainWindow.OnSourceInitialized(EventArgs e)`](../../launcher/app/Window.cs#L75)
- [`MainWindow.ToFront()`](../../launcher/app/Window.cs#L83)
- [`MainWindow.Mouse1(object s, MouseEventArgs e)`](../../launcher/app/Window.cs#L94)
- [`MainWindow.Key(object s, KeyEventArgs e)`](../../launcher/app/Window.cs#L100)
- [`MainWindow.Place()`](../../launcher/app/Window.cs#L109)
- [`MainWindow.KeepPlace()`](../../launcher/app/Window.cs#L125)
- [`MainWindow.OnClosing(System.ComponentModel.CancelEventArgs e)`](../../launcher/app/Window.cs#L139): The window closes while something is being installed: it would go on with no window at all. Asked first; when Windows itself closes, what runs is ended with it.

## Work.cs

[launcher/app/Work.cs](../../launcher/app/Work.cs), 422 lines

One helper script at a time, run with no window (Jobs.cs): what it is doing, how far it is, and how it ended. The strip at the bottom of the window, or the PLAY button on the Play page, shows it.

In the log: `[launcher]`

- [`JobRunner.Pose(HelperJob j)`](../../launcher/app/Work.cs#L49)
- [`JobRunner.Pose(string failed)`](../../launcher/app/Work.cs#L50)
- [`JobRunner.Run(HelperJob j)`](../../launcher/app/Work.cs#L68)
- [`JobRunner.Cancel()`](../../launcher/app/Work.cs#L91)
- [`JobRunner.Kill()`](../../launcher/app/Work.cs#L100): The launcher closes for another reason (Windows shutting down): end the script and all it started.
- [`JobRunner.StartLog()`](../../launcher/app/Work.cs#L102)
- [`JobRunner.CloseLog()`](../../launcher/app/Work.cs#L117)
- [`JobRunner.AddLine(string l)`](../../launcher/app/Work.cs#L124)
- [`JobRunner.Take(HelperProcess.Item it)`](../../launcher/app/Work.cs#L131)
- [`JobRunner.Phase(string key)`](../../launcher/app/Work.cs#L141)
- [`JobRunner.PhaseOf(string step)`](../../launcher/app/Work.cs#L147)
- [`JobRunner.Mb(double v, string unit)`](../../launcher/app/Work.cs#L158)
- [`JobRunner.Parse(string text)`](../../launcher/app/Work.cs#L165): What the script is doing, from its own output: the "== step" lines the GT5 scripts print, git's progress, the build's \[n/m\] count, "x MB of y MB".
- [`JobRunner.StartWatch(string path)`](../../launcher/app/Work.cs#L256): The size of WatchPath, on a thread of its own once a second (a folder being downloaded into can hold thousands of files).
- [`JobRunner.SizeOf(string path)`](../../launcher/app/Work.cs#L272)
- [`JobRunner.Tick()`](../../launcher/app/Work.cs#L285)
- [`JobRunner.Finish()`](../../launcher/app/Work.cs#L307)
- [`JobRunner.Inside(string path, string root)`](../../launcher/app/Work.cs#L340)
- [`JobRunner.DeleteTree(string dir)`](../../launcher/app/Work.cs#L352): git leaves its files read-only, which Directory.Delete won't remove; a process that was just ended can hold a file a moment longer.
- [`JobRunner.Explained(bool worked)`](../../launcher/app/Work.cs#L367): The sentence for the end: the job's own reading of the output first, then what the GT5 scripts say when they stop (in their own words, which stay in Details and the log).
- [`JobRunner.Has(string l, string what)`](../../launcher/app/Work.cs#L401)
- [`JobRunner.ByPhase()`](../../launcher/app/Work.cs#L403)
- [`JobRunner.End(bool good, string sentence)`](../../launcher/app/Work.cs#L410)

## build-launcher.ps1

[launcher/build-launcher.ps1](../../launcher/build-launcher.ps1), 138 lines

Builds GT5Launcher.exe (the settings / play / update window) in the install folder, with the C\# compiler that comes with Windows (.NET Framework 4): nothing is downloaded. build.cmd runs this after every game build, so the launcher is rebuilt with each update; it can also be run by itself: powershell -ExecutionPolicy Bypass -File launcher\\build-launcher.ps1 \[-Shortcut\] -Shortcut also puts "Gran Turismo 5 (PC)" on the desktop. An existing shortcut of that name that starts this install's GT5\\play.bat is switched to the launcher.
