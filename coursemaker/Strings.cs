// GT5 Course Maker: every text the program shows, in one table, keyed for translation.
//
// Other languages: coursemaker\lang\<code>.txt (es, pt-br, fr, it, de, zh), built into the exe, one "key<TAB>text"
// per line, \n for a new line inside a text. Keys a file leaves out stay in English. The language is the launcher's
// (GT5_LAUNCHER_LANG in GT5\settings.bat), else Windows' display language; GT5_COURSEMAKER_LANG overrides both.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;

namespace Gt5CourseMaker
{
    static class S
    {
        static readonly Dictionary<string, string> En = new Dictionary<string, string>
        {
            { "app.name", "GT5 Course Maker" },
            { "app.untitled", "Untitled track" },
            { "btn.ok", "OK" }, { "btn.cancel", "Cancel" }, { "btn.close", "Close" },
            { "btn.save", "Save" }, { "btn.dontsave", "Don't save" },
            { "ask.save", "Save the changes to \"{0}\" first?" },

            // Menus
            { "m.file", "&File" }, { "m.edit", "&Edit" }, { "m.view", "&View" }, { "m.help", "&Help" },
            { "m.new", "&New track" }, { "m.open", "&Open..." }, { "m.recent", "Open &recent" },
            { "m.recent.none", "(no tracks yet)" }, { "m.recent.clear", "Clear the list" },
            { "m.save", "&Save" }, { "m.saveas", "Save &as..." },
            { "m.opengame", "Open from &game..." }, { "m.savegame", "Save to g&ame..." },
            { "m.export", "&Export" }, { "m.exportzip", "A track to share (ZIP)..." }, { "m.exportpic", "Picture of the map (PNG)..." }, { "m.exportthumbs", "The game's track pictures (PNG)..." },
            { "m.exit", "E&xit" },
            { "m.undo", "&Undo" }, { "m.redo", "&Redo" }, { "m.undo.what", "&Undo {0}" }, { "m.redo.what", "&Redo {0}" },
            { "m.addsec", "&Add a section" }, { "m.dupsec", "&Duplicate the section" }, { "m.removesec", "Re&move the section" },
            { "m.upsec", "Move the section &up" }, { "m.downsec", "Move the section do&wn" },
            { "m.seed", "New &seed" },
            { "m.makeroad", "Make the road &editable" }, { "m.droproad", "Back to the &preview" },
            { "m.pull", "Road tool: &Pull" }, { "m.smooth", "Road tool: Smoo&th" },
            { "key.del", "Del" },
            { "m.zoomin", "Zoom &in" }, { "m.zoomout", "Zoom &out" }, { "m.fit", "&Fit the track" },
            { "m.grid", "&Grid" }, { "m.corners", "&Corner numbers" }, { "m.seclabels", "&Section labels" },
            { "m.arrows", "&Direction arrows" }, { "m.checks", "C&hecks on the map" }, { "m.profile", "&Elevation profile" },
            { "m.helpitem", "&How it works" }, { "m.about", "&About GT5 Course Maker" },

            // Toolbar
            { "tb.new", "New" }, { "tb.new.tip", "New track (Ctrl+N)" },
            { "tb.open", "Open" }, { "tb.open.tip", "Open a track (Ctrl+O)" },
            { "tb.save", "Save" }, { "tb.save.tip", "Save (Ctrl+S)" },
            { "tb.undo", "Undo" }, { "tb.undo.tip", "Undo (Ctrl+Z)" },
            { "tb.redo", "Redo" }, { "tb.redo.tip", "Redo (Ctrl+Y)" },
            { "tb.add", "Add" }, { "tb.add.tip", "Add a section after the selected one (Insert)" },
            { "tb.seed", "New seed" }, { "tb.seed.tip", "Roll a new seed: a new track from the same settings (Ctrl+R)" },
            { "tb.zoomin.tip", "Zoom in (Ctrl++)" }, { "tb.zoomout.tip", "Zoom out (Ctrl+-)" },
            { "tb.fit", "Fit" }, { "tb.fit.tip", "Show the whole track (Ctrl+0, or double-click the map)" },
            { "tb.opengame", "Open from game" }, { "tb.opengame.tip", "Open one of the tracks saved in the game (Ctrl+Shift+O)" },
            { "tb.savegame", "Save to game" }, { "tb.savegame.tip", "Save this track into the game's track list (Ctrl+Shift+G)" },

            // Status bar
            { "st.ready", "Ready." }, { "st.new", "New track." },
            { "st.opened", "Opened {0}." }, { "st.saved", "Saved {0}." }, { "st.exported", "Saved the picture {0}." },
            { "st.thumbs", "Saved the track pictures." },
            { "st.openedgame", "Opened {0} from the game." }, { "st.savedgame", "Saved into the game as {0}." },
            { "st.undone", "Undone: {0}." }, { "st.redone", "Redone: {0}." },
            { "st.zoom", "{0} %" }, { "st.cursor", "x {0} m, y {1} m" }, { "st.mode", "Preview · {0} · {1}" },
            { "st.mode.road", "Road · {0} · {1}" },
            { "st.maderoad", "The road can now be reshaped: drag it on the map, or up and down in the elevation profile." },
            { "st.droproad", "Back to the preview drawn from the settings." },
            { "st.reshaped", "Road reshaped. Ctrl+Z takes it back." },
            { "st.locked", "The hatched start and pit stretch stays as the game builds it: its gantry, pits and guardrails don't follow the road, so edits stop short of it." },
            { "st.issue", "Check {0} of {1}: {2}" },

            // Settings panel
            { "set.course", "Course" }, { "set.title", "Title" }, { "set.author", "Author" },
            { "set.scenery", "Scenery and layout" }, { "set.theme", "Scenery" }, { "set.layout", "Layout" },
            { "set.theme.tip", "The look of the preview's hills. Saved as a new track, it gets the game's EIFEL CIRCUIT scenery (Eifel looks) or TOSCANA TARMAC (the others); saved over a track, it keeps that track's scenery." },
            { "set.theme.road", "The road's own heights, as stored in the track." },
            { "set.theme.code", "Scenery {0}" },
            { "set.locked", "The road keeps the settings it was made with." },
            { "cv.pitnote", "The hatched stretch around the start and pits stays as the game builds it: the pit buildings, tents, gantry and guardrails there don't follow the road, so edits stop short of it." },
            { "cv.locked", "Start and pits: fixed" },
            { "sg.mapnote", "The map and icon in the game's My Tracks list are drawn again from this road when it is saved, and the length and the other numbers in the list are updated." },
            { "err.rules", "The road doesn't meet the game's rules yet: {0}" },
            { "rule.rows", "the road has too few rows." },
            { "rule.line", "the points of row {0} aren't on one line across the road." },
            { "rule.square", "row {0} isn't square to the road." },
            { "rule.loop", "the loop isn't closed (its last row should be its first)." },
            { "rule.segments", "the road's pieces don't cover every row." },
            { "rule.length", "the stored length ({0} m) isn't the road's length ({1} m)." },
            { "rule.start", "the start or finish is off the road." },
            { "rule.zones", "the road's zones don't run from start to end." },
            { "rule.bounds", "the section boundaries are out of order or off the road." },
            { "rule.p2p", "a point-to-point road needs its start at least {0} m in and its finish at least {1} m before the end." },
            { "rule.locked", "the start and pit stretch has moved, but the game's gantry, pits and guardrails there stay where they were. Undo the edits there." },
            { "set.circuit", "Circuit" }, { "set.p2p", "Point to point" },
            { "set.p2p.exp", "Point to point (experimental)" },
            { "set.p2p.note", "Experimental in the game." },
            { "set.p2p.tip", "Point to point is experimental: the game loads and races it, but its screen counts laps. The start is 299 m in and the finish 200 m before the end; a start at the very beginning hangs the game." },
            { "set.layout.tip", "A circuit is a loop that ends where it starts; point to point runs from a start to a finish, like a rally stage." },
            { "set.lentype", "Length range" }, { "set.lentype.item", "Range {0}" }, { "set.lentype.first", "Range {0} (the game's usual)" },
            { "set.lentype.tip", "Which of the game's four length ranges the track is built in. Tracks made in the game use range 1. Length then picks a point inside the range." },
            { "set.length", "Length" },
            { "set.length.tip", "Where in the length range the track falls, from 0 to 100 %." },
            { "set.length.road", "The road is {0} long." }, { "set.length.preview", "The preview is about {0} km long." },
            { "set.generation", "Generation" }, { "set.seed", "Seed" },
            { "set.seed.tip", "The number the track is built from: the same seed and settings always give the same track." },
            { "set.dice.tip", "Roll a new seed (Ctrl+R)" },
            { "set.random", "New seed each time" },
            { "set.random.tip", "The game picks a new seed every time it builds the track, so it changes on each visit." },
            { "set.conditions", "Conditions" }, { "set.weather", "Weather" }, { "set.time", "Time of day" },
            { "wx.0", "Unspecified" }, { "wx.1", "Sunny" }, { "wx.2", "Wet" }, { "wx.3", "Snow" },
            { "set.weather.tip", "The weather the game gives races on this track (the game's own Course Maker names). Tracks made in the game use Sunny." },
            { "set.width", "Road width" }, { "set.width.note", "Sets every section at once." }, { "set.mixed", "mixed" },

            { "theme.eifel", "Eifel" }, { "theme.eifel.info", "Forest hills in Germany: climbs, dips and blind crests." },
            { "theme.eifel_flat", "Eifel Flat" }, { "theme.eifel_flat.info", "The same forests on level ground." },
            { "theme.andalusia", "Andalusia" }, { "theme.andalusia.info", "Dry, rolling hills in the south of Spain." },
            { "theme.toscana", "Toscana" }, { "theme.toscana.info", "Tuscan countryside: cypresses and gentle slopes." },
            { "theme.death_valley", "Death Valley" }, { "theme.death_valley.info", "Open desert with long sweeping stretches." },

            // Sections panel
            { "sec.heading", "Sections" }, { "sec.count", "{0} of {1}" }, { "sec.name", "Section {0}" },
            { "sec.corner1", "{0} corner" }, { "sec.cornerN", "{0} corners" },
            { "sec.c", "C" }, { "sec.s", "S" }, { "sec.w", "W" }, { "sec.b", "B" },
            { "sec.add.tip", "Add a section after this one (Insert)" }, { "sec.dup.tip", "Duplicate this section (Ctrl+D)" },
            { "sec.remove.tip", "Remove this section (Del)" }, { "sec.up.tip", "Move up (Alt+Up)" }, { "sec.down.tip", "Move down (Alt+Down)" },
            { "sec.curvy", "Curviness" }, { "sec.curvy.lo", "straight" }, { "sec.curvy.hi", "twisty" },
            { "sec.curvy.tip", "How many corners the section has and how far they swing." },
            { "sec.sharp", "Sharpness" }, { "sec.sharp.lo", "sweeping" }, { "sec.sharp.hi", "tight" },
            { "sec.sharp.tip", "How tight the corners are: sweeping bends or hairpins." },
            { "sec.width", "Width" }, { "sec.width.lo", "narrow" }, { "sec.width.hi", "wide" },
            { "sec.width.tip", "The width of the road in this section." },
            { "sec.bank", "Banking" }, { "sec.bank.lo", "flat" }, { "sec.bank.hi", "steep" },
            { "sec.bank.tip", "How much the corners lean in." },
            { "sec.info", "{0} long, from {1}. {2} corners, tightest {3}." },

            // Map
            { "cv.badge", "PREVIEW" },
            { "cv.badgetext.road", "Drag the road to reshape it. The shape is kept unless the track is edited again in the game's own Course Maker, which builds it anew from the settings." },
            { "cv.start", "START" }, { "cv.finish", "FINISH" }, { "cv.startfinish", "START / FINISH" },
            { "cv.hover", "Section {0}  ·  {1}  ·  {2} m up" }, { "cv.radius", "radius {0} m" },
            { "cv.fast", "fast" }, { "cv.medium", "medium" }, { "cv.tight", "tight" },
            { "pf.title", "ELEVATION" }, { "pf.hover", "{0}  ·  {1} m  ·  {2} %" },
            { "pf.summary", "{0} m from the lowest point to the highest, steepest {1} %" },

            // Numbers
            { "st.length", "Length" }, { "st.corners", "Corners" }, { "st.straight", "Longest straight" },
            { "st.height", "Height difference" }, { "st.checks", "Checks" }, { "st.ok", "All clear" },
            { "st.warn1", "to look at" }, { "st.warnN", "to look at" }, { "st.note1", "note" }, { "st.noteN", "notes" },

            // Checks
            { "chk.cross", "The road crosses itself here" },
            { "chk.touch", "Two parts of the road touch here" },
            { "chk.open", "The loop doesn't close" },
            { "chk.tight", "Corner {0} is very tight ({1} m)" },
            { "chk.tightN", "{0} corners are very tight (down to {1} m)" },
            { "chk.steep", "Steepest climb {0} %" },
            { "chk.ends", "Start and finish are close together" },

            // Undo labels
            { "undo.title", "title" }, { "undo.author", "author" }, { "undo.theme", "scenery" }, { "undo.layout", "layout" },
            { "undo.length", "length" }, { "undo.seed", "seed" }, { "undo.random", "new seed each time" },
            { "undo.weather", "weather" }, { "undo.time", "time of day" }, { "undo.width", "road width" },
            { "undo.curvy", "curviness" }, { "undo.sharp", "sharpness" }, { "undo.secwidth", "section width" }, { "undo.bank", "banking" },
            { "undo.add", "add section" }, { "undo.dup", "duplicate section" }, { "undo.remove", "remove section" },
            { "undo.move", "move section" },
            { "undo.pull", "pull the road" }, { "undo.smooth", "smooth the road" }, { "undo.lift", "raise or lower the road" },
            { "undo.makeroad", "make the road editable" }, { "undo.droproad", "back to the preview" },

            // Above the map
            { "ob.road", "ROAD" }, { "ob.pull", "Pull" }, { "ob.smooth", "Smooth" },
            { "ob.tool.tip", "Pull: drag the road and the stretch around it follows. Smooth: rub along the road to even out its bends. (Ctrl+1, Ctrl+2)" },
            { "ob.reach", "Reach" }, { "ob.reach.tip", "How far along the road, either way, a pull or a smoothing reaches." },
            { "ob.make", "Make the road editable" },
            { "ob.make.tip", "Turns the preview into a road of its own that can be dragged into shape (Ctrl+E)." },
            { "ob.drop", "Back to the preview" }, { "ob.drop.tip", "Forget the road and show the preview drawn from the settings again." },
            { "ob.preview", "Preview drawn from the settings and the seed. Make the road editable to shape it by hand." },
            { "ask.drop.title", "Back to the preview" },
            { "ask.drop.game", "This road is the one stored in the game's track. Show the preview drawn from the settings instead? Undo brings the road back." },
            { "ask.drop.edited", "The road has been reshaped by hand. Show the preview drawn from the settings instead? Undo brings the road back." },
            { "ask.drop.yes", "Show the preview" },

            // Files
            { "dlg.filter", "GT5 Course Maker tracks (*.gt5track)|*.gt5track|All files (*.*)|*.*" },
            { "dlg.openfilter", "Tracks (*.gt5track, *.pwy, *.zip)|*.gt5track;*.pwy;*.zip|GT5 Course Maker tracks (*.gt5track)|*.gt5track|The game's track files (*.pwy)|*.pwy|Shared tracks (*.zip)|*.zip|All files (*.*)|*.*" },
            { "dlg.zip", "Shared track (*.zip)|*.zip" },
            { "dlg.png", "PNG picture (*.png)|*.png" },
            { "dlg.open", "Open a track" }, { "dlg.save", "Save the track" },
            { "dlg.thumbs", "The folder for the two pictures (L and M, as the game keeps them):" },
            { "err.missing", "{0} isn't there any more. It may have been moved or deleted." },
            { "err.open", "{0} couldn't be opened.\n\n{1}" },
            { "err.save", "{0} couldn't be saved.\n\n{1}" },
            { "err.opengame", "{0} couldn't be opened.\n\n{1}" },
            { "err.savegame", "{0} couldn't be saved into the game.\n\n{1}" },
            { "err.notproject", "It isn't a GT5 Course Maker track, or it is damaged." },
            { "err.denied", "Windows didn't allow it: the file may be read-only or in a protected folder." },
            { "err.notpwy", "It isn't a GT5 track file, or it is damaged." },
            { "err.pwykey", "This track is from a version of the game whose save key isn't known here. Put that game's decrypted EBOOT.elf in the GT5\\input folder and try again." },
            { "err.notzip", "It isn't a shared track: there is no course.pwy in it." },
            { "err.helper", "The game's track list couldn't take the track:\n\n{0}" },
            { "err.helperslow", "The track helper took too long and was stopped. Nothing more was changed." },
            { "err.savebusy", "Another tool is changing this save right now (the launcher's Tracks or Ghosts window). Try again once it has finished; nothing was changed." },
            { "app.already", "GT5 Course Maker is already open, so that window was brought to the front. Open the track there with File > Open." },
            { "err.general", "Something didn't work as it should:\n\n{0}\n\nYour track is still open; saving it under a new name is a good idea." },

            // The game's files
            { "region.eu", "Europe" }, { "region.us", "North America" }, { "region.asia", "Asia" }, { "region.jp", "Japan" }, { "region.other", "Game" },
            { "og.title", "Open from game" }, { "og.heading", "Tracks saved in the game" }, { "og.open", "Open" },
            { "og.nopic", "no picture" },
            { "og.empty", "No tracks in the game yet. Tracks made in the game's own Course Maker show up here." },
            { "og.nogame", "The game wasn't found next to this program." },
            { "og.nogame.long", "The game wasn't found next to this program. Start GT5 Course Maker from the game's install folder (the launcher does that)." },
            { "og.nosave", "The game has no saved data yet." },
            { "og.nosave.long", "The game has no saved data yet. Play it once, then come back." },
            { "og.note", "Opens the track with its road as the game stores it." },
            { "sg.title", "Save to game" }, { "sg.heading", "Save into the game" }, { "sg.save", "Save" },
            { "sg.summary", "{0}, {1}.\n{2}" },
            { "sg.what.preview", "The road is made from the preview." },
            { "sg.what.made", "The road was made from the preview." },
            { "sg.what.edited", "The road has been reshaped here." },
            { "sg.what.game", "The road is the game's own, unchanged." },
            { "sg.what.circuit", "The road is a real circuit (map data © OpenStreetMap contributors)." },

            // New from a real circuit (Circuits.cs)
            { "m.circuit", "New from a &real circuit..." },
            { "rc.title", "New from a real circuit" }, { "rc.heading", "Real circuits" },
            { "rc.intro", "Real-world circuits from other Gran Turismo games, drawn from OpenStreetMap. Pick one, and one of your own tracks to build it on: the new track keeps that track's scenery and its start and pit area, and the circuit's straightest stretch runs through them." },
            { "rc.base", "Build on" },
            { "rc.base.none", "None of your tracks is a circuit yet. Make one in the game's Course Maker (any scenery, circuit layout), save it, then come back here." },
            { "rc.base.note", "Your track stays as it is. The new one keeps its scenery and settings, and the pits stay beside the start straight." },
            { "rc.build", "Build" }, { "rc.none", "No circuits found." },
            { "rc.credit", "Map data © OpenStreetMap contributors (Open Database License)." },
            { "rc.info", "{0}\n{1}\n{2}, {3} corners, longest straight {5} m\nHeight difference {4} m, road width {7}\nIn {6}" },
            { "rc.data", "Road from OpenStreetMap, heights from {0}." },
            { "rc.data.flat", "Road from OpenStreetMap, kept flat (no clean height data)." },
            { "rc.done", "{0} built on {1}. Save to game adds it as a new track." },
            { "rc.err", "{0} couldn't be built: {1}" },
            { "rc.err.file", "This circuit file can't be read." },
            { "rc.err.base", "That track's road can't be read." },
            { "rc.err.p2p", "Pick a circuit (a loop) to build on." },
            { "rc.start", "Its start and pit area is on the circuit's straightest stretch, {0} m from the real start line." },
            { "rc.err.start", "That track's start area isn't one the game made. Pick a track made in the game's Course Maker." },
            { "rc.err.fit", "it has no straight long enough for that track's start and pit area." },
            { "sg.game", "Game" }, { "sg.as", "Save as" }, { "sg.new", "A new track" }, { "sg.replace", "Replace a track" },
            { "sg.nothing", "There are no tracks in the game to replace." },
            { "sg.full", "The game's track list is full." },
            { "sg.target.new", "Goes into the next free place in the game's track list. Nothing in the game is replaced." },
            { "sg.target.replace", "Replaces {0}. A copy of it is kept in the coursemaker_backups folder first." },
            { "sg.ask", "Replace \"{0}\" ({1}) with this track? A copy of the track that is there now is kept in the GT5 folder's coursemaker_backups." },
            { "sg.replace.yes", "Replace it" },
            { "sg.keepnote", "The road goes in as shaped here. If the track is edited again in the game's own Course Maker, the game builds the road anew from the settings and this shape is gone." },
            { "sg.nohelper", "A new place in the game's track list needs the track helper that comes with the GT5 install (GT5\\scripts\\course_tracks.py) and it wasn't found. Replace one of the game's tracks instead." },
            { "sg.nohelper.short", "A new place needs the install's track helper, which wasn't found. Replace a track instead." },
            { "sg.running", "GT5 is running. Close the game first: it keeps its track list in memory and would write over the change." },
            { "sg.done", "\"{0}\" is in the game as {1}. Start the game and find it in the Course Maker's track list." },
            { "sg.listold", "The game's track list may still show the old title and numbers for this track (the install's track helper wasn't there to update it)." },
            { "sg.notlisted", "This track has no entry in the game's track list, so the game may not show it. Save it as a new track to add it to the list." },
            { "sg.backup", "The track that was there is kept in the GT5 folder's coursemaker_backups." },

            // About and help
            { "about.title", "About GT5 Course Maker" }, { "about.version", "Version {0}" },
            { "about.text", "A track editor for the Gran Turismo 5 PC recompilation: open the tracks made in the game's Course Maker, reshape their road, change their settings, and save them back into the game.\n\nThis is a fan-made tool. It is not made by, or connected with, Sony Interactive Entertainment or Polyphony Digital." },
            { "help.title", "How it works" }, { "help.heading", "Making a track" },
            { "help.text", "A Course Maker track keeps two things: the road itself (every few metres, its centre, edges and verges) and the settings the game made it from: scenery, circuit or point to point, length, seed, and the sections with their curviness, sharpness, width and banking.\n\nOpen a track from the game and the map shows its road as stored. Drag the road to pull it into a new shape (Reach sets how far the pull spreads), rub along it with Smooth, or drag the elevation profile up and down. A new track starts as a preview drawn from the settings; Make the road editable to shape it by hand.\n\nSave to game replaces one of the game's tracks (a copy is kept) or adds a new one. If a track is edited again in the game's own Course Maker, the game builds the road anew from the settings." },
            { "help.keys", "Keys" },
            { "help.keylist", "Ctrl+N / O / S|New, open, save\nCtrl+Z / Ctrl+Y|Undo, redo (as far back as you like)\nCtrl+R|New seed\nCtrl+E|Make the road editable\nCtrl+1 / Ctrl+2|Road tool: pull, smooth\nInsert / Ctrl+D / Del|Add, duplicate, remove a section\nAlt+Up / Alt+Down|Move the section\nPage Up / Page Down|Pick the section before or after\nCtrl++ / Ctrl+- / Ctrl+0|Zoom in, zoom out, fit the track\nArrow keys (on the map)|Move the map\nCtrl+Shift+O / G|Open from the game, save to the game" },
            { "help.mouse", "Mouse" },
            { "help.mouselist", "Mouse wheel|Zoom in or out where the pointer is\nDrag the background|Move the map\nDouble-click the background|Fit the track\nDrag the road|Pull or smooth it (once the road is editable)\nDrag the elevation profile|Raise or lower the road\nRight-click a section|Add, duplicate, remove or move it\nDrop a file on the window|Open it" },

            // The start card on the map, when the program opens
            { "start.title", "Get started" },
            { "start.game", "Open a track from the game" },
            { "start.game.sub", "A track you made in GT5's own Course Maker. Reshape it here and save it back." },
            { "start.circuit", "New from a real circuit" },
            { "start.circuit.sub", "Mount Panorama, Silverstone, Red Bull Ring and more, built on one of your tracks." },
            { "start.preview", "Start from this preview" },
            { "start.preview.sub", "Change the settings on the left, then make the road editable and shape it by hand." },
            { "start.recent", "Recent" },

            // More tooltips
            { "sec.list.tip", "C curviness, S sharpness, W width, B banking. Drag a section to move it; right-click for more." },
            { "st.checks.tip", "Click to show each check on the map in turn." },
            { "sec.kept", "kept with the road" },
            { "pf.tip", "Drag up or down to raise or lower the road here. Reach sets how far along the road it spreads." },
        };

        static Dictionary<string, string> local;

        public static string Get(string key)
        {
            string s;
            if (local != null && local.TryGetValue(key, out s)) return s;
            return En.TryGetValue(key, out s) ? s : key;
        }

        public static string Lang = "en";

        // The launcher's language (its setting, else Windows'), as the launcher picks it; GT5_COURSEMAKER_LANG first.
        public static void LoadLanguage(string gt5Dir)
        {
            local = null; Lang = "en";
            try
            {
                string code = Environment.GetEnvironmentVariable("GT5_COURSEMAKER_LANG");
                if (string.IsNullOrEmpty(code) && gt5Dir != null)
                {
                    string bat = Path.Combine(gt5Dir, "settings.bat");
                    if (File.Exists(bat))
                        foreach (var line in File.ReadAllLines(bat))
                        {
                            var m = System.Text.RegularExpressions.Regex.Match(line, "^\\s*@?set\\s+(?:\"GT5_LAUNCHER_LANG=([^\"]*)\"|GT5_LAUNCHER_LANG=(.*))$",
                                                                               System.Text.RegularExpressions.RegexOptions.IgnoreCase);
                            if (m.Success) code = (m.Groups[1].Success ? m.Groups[1].Value : m.Groups[2].Value).Trim();
                        }
                }
                if (string.IsNullOrEmpty(code))
                {
                    code = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName;
                    if (code == "pt") code = "pt-br";
                }
                code = code.Trim().ToLowerInvariant();
                if (code == "" || code == "en" || code == "en-gb") return;
                using (var st = typeof(S).Assembly.GetManifestResourceStream("cm." + code + ".txt"))
                {
                    if (st == null) return;
                    var d = new Dictionary<string, string>();
                    using (var r = new StreamReader(st, new UTF8Encoding(false)))
                    {
                        string line;
                        while ((line = r.ReadLine()) != null)
                        {
                            int t = line.IndexOf('\t');
                            if (t <= 0 || line.StartsWith("#")) continue;
                            string v = Unesc(line.Substring(t + 1));
                            if (v.Trim() != "") d[line.Substring(0, t).Trim()] = v;
                        }
                    }
                    local = d; Lang = code;
                }
            }
            catch { local = null; Lang = "en"; }
        }

        static string Unesc(string s)
        {
            var sb = new StringBuilder();
            for (int i = 0; i < s.Length; i++)
            {
                if (s[i] == '\\' && i + 1 < s.Length)
                {
                    char c = s[++i];
                    sb.Append(c == 'n' ? '\n' : c == 't' ? '\t' : c);
                }
                else sb.Append(s[i]);
            }
            return sb.ToString();
        }
    }
}
