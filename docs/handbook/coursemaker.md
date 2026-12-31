# The Course Maker

The track editor. 39 files, 928 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [Build.cs](#buildcs) | GT5 Course Maker: from a Shape to the road the game stores (rows, segments, zones; Road.cs) and back. |
| [Circuits.cs](#circuitscs) | GT5 Course Maker: real circuits, as tracks to drive and to change. |
| [Doc.cs](#doccs) | GT5 Course Maker: the track on the table. Every change goes through here, so each can be undone, keeps the game's rules, and reaches the map, the 3D view and ... |
| [Editor.cs](#editorcs) | GT5 Course Maker: the page a track is made on: the map and the 3D view side by side, the tools on the left, the hills below. |
| [FromPicture.cs](#frompicturecs) | GT5 Course Maker: the window between a picture of a map and a road: what was found is drawn over the picture |
| [GameStore.cs](#gamestorecs) | GT5 Course Maker: the player's tracks in the game's own folders, and the small pictures the game shows for them. |
| [Generator.cs](#generatorcs) | GT5 Course Maker: the preview. The game builds the real track from the settings and the seed with its own generator |
| [Gl.cs](#glcs) | GT5 Course Maker: OpenGL 3.3 straight from Windows' opengl32.dll, no library. |
| [Land.cs](#landcs) | GT5 Course Maker: the game's own country. A scenery is one piece of land with fixed hills, and the game bends it only a little to meet a road |
| [Live.cs](#livecs) | GT5 Course Maker: the track in the running game. The editor leaves the road in GT5\\coursemaker\\live\\ and says what it wants |
| [Look.cs](#lookcs) | GT5 Course Maker: colours, type and the few controls the window is made of. The same family as the launcher |
| [MapView.cs](#mapviewcs) | GT5 Course Maker: the map, a sheet of paper. A line drawn on it becomes the road; after that the road can be taken hold of anywhere and pulled. |
| [Model.cs](#modelcs) | GT5 Course Maker: the track as the editor keeps it. The names follow the game's own classes |
| [Pad.cs](#padcs) | GT5 Course Maker: a controller, and moving from control to control with it or with the arrow keys. |
| [Pieces.cs](#piecescs) | GT5 Course Maker: ready pieces to drop on the road. Each changes the corner points (or the heights) at that place of the lap |
| [Plants.cs](#plantscs) | GT5 Course Maker: trees, bushes and grass for the 3D view, and the textures it needs, all made here at the start |
| [Prefs.cs](#prefscs) | GT5 Course Maker: where the program keeps its own things |
| [Program.cs](#programcs) | GT5 Course Maker: a track editor for the Gran Turismo 5 PC recompilation. |
| [PwyFormat.cs](#pwyformatcs) | GT5 Course Maker: the game's own track file (hdd0\\game\\\<title id\>\\USRDIR\\course\\courseNNNN.pwy). |
| [Road.cs](#roadcs) | GT5 Course Maker: the road the game races, as its track file stores it, and the changes made to it here. |
| [RoadTest.cs](#roadtestcs) | GT5 Course Maker: --selftest's part for drawn roads. Random lines, drawn the way people draw (neat, shaky, crossing themselves, not closed, far too tight) ... |
| [SaveLock.cs](#savelockcs) | GT5 Course Maker: one program at a time changes a save. GT5 Course Maker and the install's helpers (GT5\\scripts\\course\_tracks.py and ghosts.py, which the ... |
| [SelfTest.cs](#selftestcs) | GT5 Course Maker: the checks behind --selftest: plain text, one line each. |
| [Shaders.cs](#shaderscs) | GT5 Course Maker: the 3D view's shaders. All light is worked out in plain (linear) numbers and turned into screen colours at the end of each one, so the edges ... |
| [Shape.cs](#shapecs) | GT5 Course Maker: the track as it is edited. A Shape is a chain of corner points, each with the radius its bend should have, plus the heights and the road's ... |
| [Shell.cs](#shellcs) | GT5 Course Maker: what the window holds: the start screen or the editor, small windows over them, a line of news at the bottom. |
| [Shots.cs](#shotscs) | GT5 Course Maker: --screenshot: the window in its states, drawn off screen: no window opens, nothing of the player's is read or kept. |
| [Stage.cs](#stagecs) | GT5 Course Maker: the track as it will look in the game: the camera, the ride, and taking hold of the road in 3D. |
| [StartPage.cs](#startpagecs) | GT5 Course Maker: the first screen: four ways to begin, and the player's tracks. Also the small windows those ways need. |
| [Strings.cs](#stringscs) | GT5 Course Maker: every text the program shows, in one table, keyed for translation. |
| [Strip.cs](#stripcs) | GT5 Course Maker: the hills, seen from the side: the lap laid out flat along the bottom of the window. Pull the line up or down. |
| [Stroke.cs](#strokecs) | GT5 Course Maker: a line drawn by hand (or traced from a picture) becomes a Shape. |
| [Theme.cs](#themecs) | GT5 Course Maker: the game's sceneries as the 3D view draws them. The game builds its country from its own files |
| [Tracer.cs](#tracercs) | GT5 Course Maker: finds the track in a picture of a map: a screenshot, a photo of a sheet, a sketch. |
| [Units.cs](#unitscs) | GT5 Course Maker: the building units of the game's sceneries. |
| [View3D.cs](#view3dcs) | GT5 Course Maker: draws a World (World.cs) with OpenGL into a buffer and hands the finished picture over as plain dots. |
| [World.cs](#worldcs) | GT5 Course Maker: the country around a road, as triangles for the 3D view (View3D.cs draws them). |
| [Worlds.cs](#worldscs) | GT5 Course Maker: builds the 3D world of the newest road on a thread of its own. |
| [build-coursemaker.ps1](#build-coursemakerps1) | Builds GT5CourseMaker.exe (the track editor) in the install folder, with the C\# compiler that comes with Windows (.NET Framework 4): nothing is downloaded. |

## Build.cs

[coursemaker/Build.cs](../../coursemaker/Build.cs), 627 lines

GT5 Course Maker: from a Shape to the road the game stores (rows, segments, zones; Road.cs) and back.

The rows are laid out as the game lays out its own: 4 m apart on straights and 2 m in bends, five points each, with row 0 at the start of the straight that holds the start line, a wide verge on the pits' side there, heights without kinks, bends leaning in and out gently. Zones follow the pattern of the game's own tracks: tiles of about 100 or 200 m between the section bounds, bigger scenery where bends begin, small ones in sharp bends.

- [`Gt5Builder.UnitEnd(Lap lap)`](../../coursemaker/Build.cs#L18)
- [`Gt5Builder.Pit(Lap lap, double s)`](../../coursemaker/Build.cs#L21): How far the wide verge reaches along the lap, 0..1.
- [`Gt5Builder.Width(Lap lap, double s)`](../../coursemaker/Build.cs#L30): The road's width at s: as asked, but never less than the start needs there.
- [`Gt5Builder.Heights(Lap lap, int count)`](../../coursemaker/Build.cs#L40): The heights the road gets, count of them evenly along the lap: as asked for, without slopes or crests a car would jump off, and gentle at the start.
- [`Gt5Builder.Ease(double[] h, double ds, double radius, bool loop)`](../../coursemaker/Build.cs#L58): Crests and dips no sharper than the radius.
- [`Gt5Builder.Ground(Lap lap, Land land, int count)`](../../coursemaker/Build.cs#L80): The ground under the road, count places along the lap: the highest across its width, verges and lean counted in.
- [`Gt5Builder.Lie(Lap lap, Land land, int count, double[] up)`](../../coursemaker/Build.cs#L93): The smoothest line that stays just above the ground: no steeper than asked for, gentle at the start, round over crests and through dips. up: what the player wants on top of that, in metres.
- [`Gt5Builder.Settle(double[] h, double[] ground, double[] g, double ds, bool loop)`](../../coursemaker/Build.cs#L99)
- [`Gt5Builder.Limit(double[] h, double[] g, bool loop)`](../../coursemaker/Build.cs#L118): The nearest heights that never rise or fall faster than g: halfway between the highest and the lowest such line.
- [`Gt5Builder.Box(double[] h, int half, bool loop)`](../../coursemaker/Build.cs#L129)
- [`Gt5Builder.Lean(Lap lap, int count)`](../../coursemaker/Build.cs#L144): How the road leans at s, as the rise per metre to the left (a left bend leans left: below 0).
- [`Gt5Builder.Road(Shape s, Lap lap, uint seed, int sections)`](../../coursemaker/Build.cs#L163)
- [`Gt5Builder.First(StoredRoad r)`](../../coursemaker/Build.cs#L196)
- [`Gt5Builder.Ends(StoredRoad r)`](../../coursemaker/Build.cs#L198): Where the start and, on a one-way road, the finish are; what is left between the units of both ends here.
- [`Gt5Builder.Spread(StoredRoad r, int sections, double end)`](../../coursemaker/Build.cs#L203)
- [`Gt5Builder.Suit(StoredRoad was, ulong place, uint seed)`](../../coursemaker/Build.cs#L206): A road in another scenery, or one whose units the game couldn't build: the rows stay, the units are chosen anew.
- [`Gt5Builder.At(double[] cum, Lap lap, StoredRoad r, double s)`](../../coursemaker/Build.cs#L214): The length along the finished rows at the place s of the lap.
- [`Gt5Builder.Reach(Lap lap, int part, double s, double side)`](../../coursemaker/Build.cs#L232): How far the ground may reach to one side at s (side + left): on the inside of a bend it ends well before the bend's middle, and it narrows to that on the way there.
- [`Gt5Builder.Row(Lap lap, int part, double s, double[] h, double[] lean)`](../../coursemaker/Build.cs#L248)
- [`Gt5Builder.Dice(uint seed, int a, int b)`](../../coursemaker/Build.cs#L268)
- [`Gt5Builder.On(List<RoadZone> z, Unit u, double s)`](../../coursemaker/Build.cs#L271)
- [`Gt5Builder.Bends(Lap lap, double f)`](../../coursemaker/Build.cs#L272)
- [`Gt5Builder.Bends(StoredRoad r)`](../../coursemaker/Build.cs#L276)
- [`Gt5Builder.Zones(StoredRoad r, List<RoadZone> own, double f, List<Bend> bends, double end, uint seed)`](../../coursemaker/Build.cs#L285): end: where the last unit of a one-way road begins, the road's end on a loop. own: a game track's own zones, in metres of the lap (times f: of the rows); they stay where they still fit.
- [`Gt5Builder.Fill(List<RoadZone> z, List<RoadZone> own, double f, ulong place, double from, double to, ...)`](../../coursemaker/Build.cs#L327): From..to with the plain units that were there, new ones where theirs would be stretched or squeezed too far.
- [`Gt5Builder.Tile(List<RoadZone> z, ulong place, double from, double to, uint seed, int run)`](../../coursemaker/Build.cs#L343): The scenery's plain units one after another, stretched together to fill from..to; more long ones than short ones, never the same twice in a row.
- [`Gt5Builder.FixZones(StoredRoad r)`](../../coursemaker/Build.cs#L361): The run of units covers the road from 0 to its end without gaps, those above end on it, the bounds rise.
- [`Gt5Builder.Carry(Shape was, Lap wasLap, Shape now, Lap nowLap)`](../../coursemaker/Build.cs#L387): Heights, widths and a game track's own zones stay with the bends they lie at when the lap changes.
- [`Gt5Builder.Move(Shape s, Lap lap, ulong place)`](../../coursemaker/Build.cs#L445): The same shape in another scenery: where row 0 lies follows its start unit, and its units are its own.
- [`Gt5Builder.Samples(double length)`](../../coursemaker/Build.cs#L450)
- [`Gt5Builder.Spread(Shape s, Lap lap)`](../../coursemaker/Build.cs#L453): A shape's heights and widths written out at the usual spacing, so a part of them can be changed.
- [`Gt5Builder.Hill(double x, double y, uint seed)`](../../coursemaker/Build.cs#L467): Rolling country: a height for every place on the map, so two parts of the road near each other lie alike.
- [`Gt5Builder.Hills(Shape s, Lap lap, double metres, uint seed)`](../../coursemaker/Build.cs#L478)
- [`Gt5Builder.FromRoad(StoredRoad r)`](../../coursemaker/Build.cs#L494): Null when the road isn't made of straights and bends (an old hand-pulled one): the caller fits it like a drawn line.
- [`Gt5Builder.Tangent(Lap lap, int id)`](../../coursemaker/Build.cs#L594)
- [`Gt5Builder.Sq(double v)`](../../coursemaker/Build.cs#L595)
- [`Gt5Builder.Head(StoredRoad r, int k)`](../../coursemaker/Build.cs#L596)
- [`Gt5Builder.Close(StoredRoad r, double x, double y, int from, int to)`](../../coursemaker/Build.cs#L597)
- [`Gt5Builder.Place(StoredRoad r, double[] c, double s, out double x, out double y)`](../../coursemaker/Build.cs#L608)
- [`Gt5Builder.Way(StoredRoad r, int a, int b, bool start, float radius)`](../../coursemaker/Build.cs#L616): The place and direction at the start (or end) of rows a..b, the direction along the bend itself, not the step's.

## Circuits.cs

[coursemaker/Circuits.cs](../../coursemaker/Circuits.cs), 147 lines

GT5 Course Maker: real circuits, as tracks to drive and to change.

The circuits come as small JSON files (coursemaker\\circuits\\\<id\>.json, also built into the exe): the centre line of the race layout from OpenStreetMap (map data (c) OpenStreetMap contributors, Open Database License), a road width per point, heights from a public elevation model, and the corners. No game data is in them. ToShape makes corner points of them, so a real circuit can be edited like a drawn one.

- [`Gt5RealCircuits.All()`](../../coursemaker/Circuits.cs#L33): Built into the exe (circuit.\<id\>.json), then any files next to it (coursemaker\\circuits), which win.
- [`Gt5RealCircuits.Folders()`](../../coursemaker/Circuits.cs#L62)
- [`Gt5RealCircuits.Parse(string json)`](../../coursemaker/Circuits.cs#L80)
- [`Gt5RealCircuits.Get(Dictionary<string, object> d, string k)`](../../coursemaker/Circuits.cs#L109)
- [`Gt5RealCircuits.Str(Dictionary<string, object> d, string k)`](../../coursemaker/Circuits.cs#L110)
- [`Gt5RealCircuits.Num(Dictionary<string, object> d, string k)`](../../coursemaker/Circuits.cs#L111)
- [`Gt5RealCircuits.D(object o)`](../../coursemaker/Circuits.cs#L112)
- [`Gt5RealCircuits.ToShape(RealCircuit c, out double off)`](../../coursemaker/Circuits.cs#L117): The centre line is followed like a drawn one, as closely as straights and bends can (about a metre on average). off: how far the finished road strays from the real one, at most.
- [`Gt5RealCircuits.Drape(RealCircuit c, Shape s, Lap lap)`](../../coursemaker/Circuits.cs#L131): The real heights and widths, at the nearest real point.

## Doc.cs

[coursemaker/Doc.cs](../../coursemaker/Doc.cs), 298 lines

GT5 Course Maker: the track on the table. Every change goes through here, so each can be undone, keeps the game's rules, and reaches the map, the 3D view and the running game as the same road.

A track opened from the game keeps its road exactly as it is (byte for byte) until it is reshaped here.

- [`Gt5Doc.Saved()`](../../coursemaker/Doc.cs#L31)
- [`Gt5Doc.Same(State a)`](../../coursemaker/Doc.cs#L35)
- [`Gt5Doc.Blank(Theme t)`](../../coursemaker/Doc.cs#L38)
- [`Gt5Doc.Leave(string was, string code)`](../../coursemaker/Doc.cs#L44)
- [`Gt5Doc.Open(TrackProject p, string file)`](../../coursemaker/Doc.cs#L45)
- [`Gt5Doc.Ground(State s)`](../../coursemaker/Doc.cs#L65)
- [`Gt5Doc.Landed()`](../../coursemaker/Doc.cs#L73): The land was read while a track was open.
- [`Gt5Doc.In(Theme t)`](../../coursemaker/Doc.cs#L75): The road as it would be in another scenery.
- [`Gt5Doc.Use(Shape shape, Theme t, string title, uint seed)`](../../coursemaker/Doc.cs#L76)
- [`Gt5Doc.Use(Shape shape, Theme t, string title, uint seed, string circuit)`](../../coursemaker/Doc.cs#L77): a new track from a ready shape; circuit: the real one it was made from
- [`Gt5Doc.Start(State s, string file)`](../../coursemaker/Doc.cs#L81)
- [`Gt5Doc.Sections(double length)`](../../coursemaker/Doc.cs#L83)
- [`Gt5Doc.Place(TrackProject p, ref ulong place)`](../../coursemaker/Doc.cs#L85): The scenery the road is built in: the project's, and where the game couldn't build this road there, the nearest it can.
- [`Gt5Doc.Make(State s)`](../../coursemaker/Doc.cs#L89)
- [`Gt5Doc.Begin()`](../../coursemaker/Doc.cs#L104): Begin, then Drag as often as the mouse moves (each time from where it began), then End. Without a Begin a change stands alone; key: changes of the same kind right after each other are undone together.
- [`Gt5Doc.Reshape(Action<Shape> change, int fixedId, bool carry, string key)`](../../coursemaker/Doc.cs#L110): The road's shape: change gets a copy to work on. fixedId: the corner that stays under the mouse. False: no road can be made of that.
- [`Gt5Doc.Take(State b, Shape c, int fixedId, bool carry, string key)`](../../coursemaker/Doc.cs#L114)
- [`Gt5Doc.Replace(Shape f, string key)`](../../coursemaker/Doc.cs#L122)
- [`Gt5Doc.Tune(Action<Shape, Lap> change, string key)`](../../coursemaker/Doc.cs#L124): Heights and widths only: the corners stay.
- [`Gt5Doc.Set(Action<TrackProject> change, string key)`](../../coursemaker/Doc.cs#L129): Everything that isn't the road: the name, the place, the hour.
- [`Gt5Doc.Own(TrackProject p)`](../../coursemaker/Doc.cs#L135)
- [`Gt5Doc.Put(State before, State s, string key)`](../../coursemaker/Doc.cs#L136)
- [`Gt5Doc.End()`](../../coursemaker/Doc.cs#L144)
- [`Gt5Doc.Cancel()`](../../coursemaker/Doc.cs#L149)
- [`Gt5Doc.Undo()`](../../coursemaker/Doc.cs#L150)
- [`Gt5Doc.Redo()`](../../coursemaker/Doc.cs#L151)
- [`Gt5Doc.Bump(double s, double at, double reach, double length, bool closed)`](../../coursemaker/Doc.cs#L155): A bump of the size of 1 at the place, gone at reach metres.
- [`Gt5Doc.Raise(double at, double metres, double reach)`](../../coursemaker/Doc.cs#L156)
- [`Gt5Doc.Widen(double at, double width, double reach)`](../../coursemaker/Doc.cs#L160)
- [`Gt5Doc.WidthAll(double width)`](../../coursemaker/Doc.cs#L164)
- [`Gt5Doc.Roll(double v)`](../../coursemaker/Doc.cs#L167)
- [`Gt5Doc.Resize(double length)`](../../coursemaker/Doc.cs#L168)
- [`Gt5Doc.Turn()`](../../coursemaker/Doc.cs#L174): The other way round.
- [`Gt5Doc.StartAt(double s)`](../../coursemaker/Doc.cs#L180): The start line, to the straight nearest to that place of the lap.
- [`Gt5Doc.Highest()`](../../coursemaker/Doc.cs#L186)
- [`Gt5Doc.Counts(Part p)`](../../coursemaker/Doc.cs#L188): Corners a driver would count: slight bends have no number.
- [`Gt5Doc.Corners()`](../../coursemaker/Doc.cs#L189)
- [`Gt5Doc.Number(int id)`](../../coursemaker/Doc.cs#L190)
- [`Gt5Lines.Drape(Shape s, Lap l, StoredRoad r)`](../../coursemaker/Doc.cs#L197): Heights and widths of the new lap from the nearest place of rows that were there before.
- [`Gt5Lines.Follow(StoredRoad r)`](../../coursemaker/Doc.cs#L211)
- [`Gt5Lines.Old(TrackProject p)`](../../coursemaker/Doc.cs#L218): A project from before the editor drew roads by hand: only its settings were kept, the line follows from them.
- [`Gt5Lines.Dice(uint seed, double km, double curvy)`](../../coursemaker/Doc.cs#L224): The dice: a circuit from a number. km: about how long; curvy: 0..1.
- [`Gt5Lines.Far(double[] a, double[] b)`](../../coursemaker/Doc.cs#L242)
- [`Gt5Lines.Bend(double[] a, double[] b, double[] c)`](../../coursemaker/Doc.cs#L243)
- [`Gt5Lines.Gap(double[] a, double[] b, double[] c, double[] d)`](../../coursemaker/Doc.cs#L245): How near two lines that don't meet come.
- [`Gt5Lines.Side(double[] a, double[] b, double[] p)`](../../coursemaker/Doc.cs#L250)
- [`Gt5Lines.To(double[] p, double[] a, double[] b)`](../../coursemaker/Doc.cs#L251)
- [`Gt5Lines.Good(List<double[]> p)`](../../coursemaker/Doc.cs#L252)
- [`Gt5Lines.Outline(Rng r, double curvy)`](../../coursemaker/Doc.cs#L263): The straights of a circuit: an outer loop, then stretches of it led inwards: a dent, a finger with two hairpins or a square corner, a kink, a chicane.
- [`Gt5Lines.Patch(Shape s, Lap l, StoredRoad was, IList<double[]> drawn)`](../../coursemaker/Doc.cs#L286): A piece of the lap drawn anew: the line from one place of the road to another takes the place of what lies between.

## Editor.cs

[coursemaker/Editor.cs](../../coursemaker/Editor.cs), 225 lines

GT5 Course Maker: the page a track is made on: the map and the 3D view side by side, the tools on the left, the hills below.

- [`Gt5RailBtn.Tap()`](../../coursemaker/Editor.cs#L15)
- [`Gt5RailBtn.RailBtn(string iconName, string word)`](../../coursemaker/Editor.cs#L17)
- [`Gt5RailBtn.Show()`](../../coursemaker/Editor.cs#L24)
- [`Gt5RailBtn.OnCreateAutomationPeer()`](../../coursemaker/Editor.cs#L25)
- [`Gt5PieceTile.Tap()`](../../coursemaker/Editor.cs#L31)
- [`Gt5PieceTile.PieceTile(Piece p)`](../../coursemaker/Editor.cs#L33)
- [`Gt5PieceTile.OnMouseEnter(MouseEventArgs e)`](../../coursemaker/Editor.cs#L35)
- [`Gt5PieceTile.OnMouseLeave(MouseEventArgs e)`](../../coursemaker/Editor.cs#L36)
- [`Gt5PieceTile.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../coursemaker/Editor.cs#L37)
- [`Gt5PieceTile.OnRender(DrawingContext g)`](../../coursemaker/Editor.cs#L38)
- [`Gt5Editor.Named()`](../../coursemaker/Editor.cs#L53)
- [`Gt5Editor.Editor(Shell sh)`](../../coursemaker/Editor.cs#L54)
- [`Gt5Editor.Show(int which)`](../../coursemaker/Editor.cs#L103)
- [`Gt5Editor.Lay()`](../../coursemaker/Editor.cs#L105): A new track is one large sheet of paper; the rest comes with the road.
- [`Gt5Editor.Again()`](../../coursemaker/Editor.cs#L113)
- [`Gt5Editor.Carry(Piece p)`](../../coursemaker/Editor.cs#L114)
- [`Gt5Editor.Use(Tool t)`](../../coursemaker/Editor.cs#L115)
- [`Gt5Editor.Clock(double t)`](../../coursemaker/Editor.cs#L116)
- [`Gt5Editor.Rode()`](../../coursemaker/Editor.cs#L117)
- [`Gt5Editor.Game(string what, bool good)`](../../coursemaker/Editor.cs#L122)
- [`Gt5Editor.LiveText(string s)`](../../coursemaker/Editor.cs#L124)
- [`Gt5Editor.CarAt(double[] xy, double[] xyz)`](../../coursemaker/Editor.cs#L125)
- [`Gt5Editor.Facts()`](../../coursemaker/Editor.cs#L128): As many of the facts as there is room for.
- [`Gt5Editor.Left()`](../../coursemaker/Editor.cs#L135)
- [`Gt5Editor.Head()`](../../coursemaker/Editor.cs#L137)
- [`Gt5Editor.Row(string word, string lo, string hi, out TextBlock value)`](../../coursemaker/Editor.cs#L145)
- [`Gt5Editor.Hold(Slide s, Action<double> f)`](../../coursemaker/Editor.cs#L149)
- [`Gt5Editor.Cards()`](../../coursemaker/Editor.cs#L151)
- [`Gt5Editor.Cards2()`](../../coursemaker/Editor.cs#L179)
- [`Gt5Editor.Along(int d)`](../../coursemaker/Editor.cs#L192)
- [`Gt5Editor.At(double s)`](../../coursemaker/Editor.cs#L197)
- [`Gt5Editor.Watch(double s)`](../../coursemaker/Editor.cs#L198)
- [`Gt5Editor.Leave()`](../../coursemaker/Editor.cs#L199)
- [`Gt5Editor.Nudge(int x, int y)`](../../coursemaker/Editor.cs#L200)
- [`Gt5Editor.PutDown()`](../../coursemaker/Editor.cs#L206): The piece in hand, put down at the place.
- [`Gt5Editor.Key2(KeyEventArgs e)`](../../coursemaker/Editor.cs#L209)

## FromPicture.cs

[coursemaker/FromPicture.cs](../../coursemaker/FromPicture.cs), 69 lines

GT5 Course Maker: the window between a picture of a map and a road: what was found is drawn over the picture; a click on the picture says where the road is when it isn't that; one slider sets how long the lap is.

- [`Gt5PictureBox2.Paper.Paper()`](../../coursemaker/FromPicture.cs#L21)
- [`Gt5PictureBox2.Paper.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../coursemaker/FromPicture.cs#L23)
- [`Gt5PictureBox2.Paper.OnRender(DrawingContext g)`](../../coursemaker/FromPicture.cs#L24)
- [`Gt5PictureBox2.PictureBox2(Shell s)`](../../coursemaker/FromPicture.cs#L33)
- [`Gt5PictureBox2.Say()`](../../coursemaker/FromPicture.cs#L41)
- [`Gt5PictureBox2.Show(string file)`](../../coursemaker/FromPicture.cs#L42)
- [`Gt5PictureBox2.Show(BitmapSource b, string name)`](../../coursemaker/FromPicture.cs#L46)
- [`Gt5PictureBox2.Find(int x, int y)`](../../coursemaker/FromPicture.cs#L50)
- [`Gt5PictureBox2.InMetres(List<double[]> line, bool closed, double metres)`](../../coursemaker/FromPicture.cs#L57): The line as metres, its middle at 0, north up.
- [`Gt5PictureBox2.Take()`](../../coursemaker/FromPicture.cs#L61)
- [`Gt5PictureBox2.Over()`](../../coursemaker/FromPicture.cs#L66): The picture lies under the map: the player draws over it.

## GameStore.cs

[coursemaker/GameStore.cs](../../coursemaker/GameStore.cs), 521 lines

GT5 Course Maker: the player's tracks in the game's own folders, and the small pictures the game shows for them. A saved track is hdd0\\game\\\<title id\>\\USRDIR\\course\\courseNNNN.pwy, with PNG pictures of the same name in course\\L (384 x 216) and course\\M (192 x 108).

- [`Gt5GameTrack.Describe()`](../../coursemaker/GameStore.cs#L48)
- [`Gt5GameStore.Find(string given)`](../../coursemaker/GameStore.cs#L70): Where the game is: --game \<folder\>, else next to this program (the install folder has GT5 in it).
- [`Gt5GameStore.Folders()`](../../coursemaker/GameStore.cs#L91)
- [`Gt5GameStore.Tracks(GameFolder f)`](../../coursemaker/GameStore.cs#L118)
- [`Gt5GameStore.FreeSlot(GameFolder f)`](../../coursemaker/GameStore.cs#L139): The first number with no track: course0001, course0002, ...
- [`Gt5GameStore.PwyPath(GameFolder f, int slot)`](../../coursemaker/GameStore.cs#L147)
- [`Gt5GameStore.LoadImage(string path)`](../../coursemaker/GameStore.cs#L150): A picture file read without keeping it locked.
- [`Gt5GameStore.ThumbPath(GameFolder f, int slot, string size)`](../../coursemaker/GameStore.cs#L157)
- [`Gt5GameStore.Backup(GameFolder f, int slot)`](../../coursemaker/GameStore.cs#L163): A copy of a track and its pictures before they are replaced: \<GT5 folder\>\\coursemaker\_backups\\\<title id\>.
- [`Gt5GameStore.GameRunning()`](../../coursemaker/GameStore.cs#L180): The game keeps its track list in memory and writes it back, so the save is changed only while it is closed.
- [`Gt5GameStore.Eboot()`](../../coursemaker/GameStore.cs#L187): The decrypted EBOOT.elf the install keeps (its save key, for regions without a built-in one).
- [`Gt5GameSave.ForGame(TrackProject project, GameFolder f)`](../../coursemaker/GameStore.cs#L202): The track as it goes to the game: the section boundaries match the sections, the parts nobody knows come from a track the game made (when there is one).
- [`Gt5GameSave.Replace(TrackProject p, GameFolder f, int slot, out int listed, out string backups)`](../../coursemaker/GameStore.cs#L213): Over an existing place: a copy of what is there first, then the track and its two pictures, then its entry in the game's track list brought up to date (by the install's helper, when there is one). listed
- [`Gt5GameSave.AddNew(TrackProject p, GameFolder f, out string said)`](../../coursemaker/GameStore.cs#L232): Into the next free place, through the helper, which adds the track-list entry. The place, or -1.
- [`Gt5GameSave.RefreshListEntry(GameFolder f, int slot)`](../../coursemaker/GameStore.cs#L250): The game's track list keeps each track's title, length and numbers: brought up to date from the file just written (the helper reads the track and writes it back, which updates its list entry).
- [`Gt5TrackZip.Write(string path, TrackProject p)`](../../coursemaker/GameStore.cs#L278)
- [`Gt5TrackZip.Put(System.IO.Compression.ZipArchive z, string name, byte[] data)`](../../coursemaker/GameStore.cs#L307)
- [`Gt5TrackZip.Read(string path)`](../../coursemaker/GameStore.cs#L314): The track in a shared zip (the course.pwy in it, plain or still encrypted).
- [`Gt5CourseHelper.Look()`](../../coursemaker/GameStore.cs#L338)
- [`Gt5CourseHelper.Quote(string a)`](../../coursemaker/GameStore.cs#L369)
- [`Gt5CourseHelper.Words(string said)`](../../coursemaker/GameStore.cs#L386): Runs the helper for one game folder; the answer is what it printed (its own plain sentences). What the helper's no means, in the player's language (course\_tracks.py says it in English).
- [`Gt5CourseHelper.Run(GameFolder f, out string said, params string[] args)`](../../coursemaker/GameStore.cs#L391)
- [`Gt5Thumbs.Clamp01(double v)`](../../coursemaker/GameStore.cs#L437)
- [`Gt5Thumbs.Render(StoredRoad g, int w, int h)`](../../coursemaker/GameStore.cs#L439)
- [`Gt5Thumbs.Save(StoredRoad g, string courseDir, string baseName)`](../../coursemaker/GameStore.cs#L510): Both pictures, as courseNNNN.png in course\\L and course\\M.

## Generator.cs

[coursemaker/Generator.cs](../../coursemaker/Generator.cs), 408 lines

GT5 Course Maker: the preview. The game builds the real track from the settings and the seed with its own generator; this one draws a track of the same kind from the same numbers, so changes can be seen at once: each section's curviness sets how many corners it has and how far they swing, its sharpness how tight they are, its width the road, the scenery the hills. The same seed always gives the same preview.

How: corner points are laid around a centre in angle order (a loop never crosses itself that way), each section owning its own slice and its own random numbers, so editing one section leaves the others alone. Every corner is then rounded with an arc, which leaves straights between them, like a real circuit.

- [`Gt5TrackGeometry.AllocEdges()`](../../coursemaker/Generator.cs#L48)
- [`Gt5TrackGeometry.IndexAt(double s)`](../../coursemaker/Generator.cs#L57): The sample nearest to a distance along the track.
- [`Gt5Generator.Vtx.Vtx(double x, double y, int sec)`](../../coursemaker/Generator.cs#L72)
- [`Gt5Generator.Build(TrackProject p)`](../../coursemaker/Generator.cs#L74)
- [`Gt5Generator.Finish(TrackGeometry g, TrackProject p)`](../../coursemaker/Generator.cs#L90)
- [`Gt5Generator.Corners(TrackProject p)`](../../coursemaker/Generator.cs#L103)
- [`Gt5Generator.Perimeter(List<Vtx> v, bool closed)`](../../coursemaker/Generator.cs#L158)
- [`Gt5Generator.Scale(List<Vtx> v, double f)`](../../coursemaker/Generator.cs#L166)
- [`Gt5Generator.Dist(Vtx a, Vtx b)`](../../coursemaker/Generator.cs#L167)
- [`Gt5Generator.Trace(List<Vtx> v, TrackProject p)`](../../coursemaker/Generator.cs#L172)
- [`Gt5Generator.Elevation(TrackGeometry g, TrackProject p)`](../../coursemaker/Generator.cs#L303)
- [`Gt5Generator.Grade(TrackGeometry g)`](../../coursemaker/Generator.cs#L331)
- [`Gt5Generator.Analyse(TrackGeometry g, TrackProject p)`](../../coursemaker/Generator.cs#L344)
- [`Gt5Generator.FinishChecks(TrackGeometry g, TrackProject p)`](../../coursemaker/Generator.cs#L397)

## Gl.cs

[coursemaker/Gl.cs](../../coursemaker/Gl.cs), 193 lines

GT5 Course Maker: OpenGL 3.3 straight from Windows' opengl32.dll, no library. The 3D view draws into a buffer of its own (View3D.cs), so the only window it needs is one of 16 x 16 dots that is never shown.

- [`Gt5Gl.NamedAttribute.NamedAttribute(string n)`](../../coursemaker/Gl.cs#L90)
- [`Gt5Gl.Start(out string why)`](../../coursemaker/Gl.cs#L121): Called once, on the thread that draws. False: no OpenGL 3.3 here; why says what was missing.
- [`Gt5Gl.Bad(IntPtr p)`](../../coursemaker/Gl.cs#L157)
- [`Gt5Gl.Text(int what)`](../../coursemaker/Gl.cs#L158)
- [`Gt5Gl.Stop()`](../../coursemaker/Gl.cs#L159)
- [`Gt5Gl.One(VIA gen)`](../../coursemaker/Gl.cs#L168)
- [`Gt5Gl.NewTexture()`](../../coursemaker/Gl.cs#L169)
- [`Gt5Gl.GetInt(int p)`](../../coursemaker/Gl.cs#L170)
- [`Gt5Gl.Program(string vs, string fs, string name)`](../../coursemaker/Gl.cs#L172)
- [`Gt5Gl.Compile(int type, string src, string name)`](../../coursemaker/Gl.cs#L183)

## Land.cs

[coursemaker/Land.cs](../../coursemaker/Land.cs), 294 lines

GT5 Course Maker: the game's own country. A scenery is one piece of land with fixed hills, and the game bends it only a little to meet a road: a road well above it stands on a bank, one below it is buried or walled in. So a road made here lies on it. Its heights are read out of the player's own game (GT5\\coursemaker\\land\\\<scenery\>.land; the game's program writes them, LandPass below starts it). Without those files the hills are invented.

The file is the game's: "SDEF", then the names and kinds of its fields, then the values.

- [`Gt5Land.Forget()`](../../coursemaker/Land.cs#L32)
- [`Gt5Land.Of(ulong place)`](../../coursemaker/Land.cs#L34): The land of a scenery; null: not known here.
- [`Gt5Land.Of(string c)`](../../coursemaker/Land.cs#L38)
- [`Gt5Land.Reader.Reader(byte[] d)`](../../coursemaker/Land.cs#L56)
- [`Gt5Land.Reader.Int()`](../../coursemaker/Land.cs#L57)
- [`Gt5Land.Reader.Many(int each)`](../../coursemaker/Land.cs#L58)
- [`Gt5Land.Reader.Name()`](../../coursemaker/Land.cs#L59)
- [`Gt5Land.Reader.What()`](../../coursemaker/Land.cs#L60)
- [`Gt5Land.Reader.Value(Kind k)`](../../coursemaker/Land.cs#L61)
- [`Gt5Land.Reader.Read()`](../../coursemaker/Land.cs#L76)
- [`Gt5Land.Land(string code, byte[] file)`](../../coursemaker/Land.cs#L82)
- [`Gt5Land.At(double x, double z)`](../../coursemaker/Land.cs#L99): As the game takes them, straight from one point of the grid to the next. Outside of it: the edge's.
- [`Gt5Land.Soft(double x, double z)`](../../coursemaker/Land.cs#L105): Rounded, for the eye.
- [`Gt5Land.Row(int i, int j, double v)`](../../coursemaker/Land.cs#L110)
- [`Gt5Land.Curve(double a, double b, double c, double d, double t)`](../../coursemaker/Land.cs#L111)
- [`Gt5Land.In(double x, double z)`](../../coursemaker/Land.cs#L117)
- [`Gt5Land.Side(int a, int b, double x, double z)`](../../coursemaker/Land.cs#L126)
- [`Gt5Land.Edgeward(double x, double z)`](../../coursemaker/Land.cs#L128): Metres to the area's edge; below 0 outside of it.
- [`Gt5Land.Room(double x, double z)`](../../coursemaker/Land.cs#L133)
- [`Gt5Land.Places(Lap l, int n)`](../../coursemaker/Land.cs#L134)
- [`Gt5Land.Holds(double[] p, double dx, double dz)`](../../coursemaker/Land.cs#L135)
- [`Gt5Land.Many(Lap l)`](../../coursemaker/Land.cs#L136)
- [`Gt5Land.Beyond(Lap l)`](../../coursemaker/Land.cs#L138): How far a road goes beyond where it may be, at its worst place.
- [`Gt5Land.Holds(Lap l)`](../../coursemaker/Land.cs#L139)
- [`Gt5Land.Takes(Lap l, Lap was)`](../../coursemaker/Land.cs#L141): A changed road may stay as far out as it was, no farther.
- [`Gt5Land.Wrong(StoredRoad r)`](../../coursemaker/Land.cs#L144): How much of a stored road (0..1) the game would bury, or stand on a tower: roads from before the land was known.
- [`Gt5Land.Put(Shape s, Lap l, uint seed)`](../../coursemaker/Land.cs#L148): The shape as it lies on this land: moved to a good place, or only into the area when it was drawn here; heights from then on are metres above what the land asks for (Builder.Heights).
- [`Gt5Land.Scale(Shape c, double by)`](../../coursemaker/Land.cs#L179)
- [`Gt5Land.Find(Shape c, Lap l, uint seed)`](../../coursemaker/Land.cs#L181): Moves the corner points; false: the road doesn't fit.
- [`Gt5Land.Paper(Action ready)`](../../coursemaker/Land.cs#L216)
- [`Gt5Land.Print()`](../../coursemaker/Land.cs#L222)
- [`Gt5Land.Trail(double[,] v, int a, int b, double dx, double dz, double at, StreamGeometryContext to)`](../../coursemaker/Land.cs#L242): One height's lines: the pieces in each square of the grid, joined end to end.
- [`Gt5LandPass.Start(Prefs pref, System.Windows.Threading.Dispatcher ui, Action done)`](../../coursemaker/Land.cs#L269)

## Live.cs

[coursemaker/Live.cs](../../coursemaker/Live.cs), 136 lines

GT5 Course Maker: the track in the running game. The editor leaves the road in GT5\\coursemaker\\live\\ and says what it wants; the game builds it, drives on it and writes back where its car is. Files are written beside and renamed, so neither reads half of one. editor.txt alive=\<unix seconds\>, once a second track.pwy the road (PwyFormat.Payload) want.txt seq, do=show, at (metres from row 0, -1: the car stays), view=car\|keep game.txt alive, seq (last one done), state, why, mine (one of the player's own tracks), shown (the road is one sent here), x y z speed along

- [`Gt5LiveFolder.LiveFolder(string gt5)`](../../coursemaker/Live.cs#L22)
- [`Gt5LiveFolder.Unix()`](../../coursemaker/Live.cs#L23)
- [`Gt5LiveFolder.Put(string file, byte[] b)`](../../coursemaker/Live.cs#L24)
- [`Gt5LiveFolder.Text(string file, string s)`](../../coursemaker/Live.cs#L28)
- [`Gt5LiveFolder.Begin()`](../../coursemaker/Live.cs#L30): What an earlier time left is taken away before the game is told that the editor is there: whatever it finds after that is meant.
- [`Gt5LiveFolder.Alive()`](../../coursemaker/Live.cs#L31)
- [`Gt5LiveFolder.Gone()`](../../coursemaker/Live.cs#L32)
- [`Gt5LiveFolder.Send(byte[] road, double at, string view)`](../../coursemaker/Live.cs#L33)
- [`Gt5LiveFolder.Read(string name)`](../../coursemaker/Live.cs#L38)
- [`Gt5LiveFolder.Num(Dictionary<string, string> d, string k, double none)`](../../coursemaker/Live.cs#L47)
- [`Gt5LiveFolder.Str(Dictionary<string, string> d, string k)`](../../coursemaker/Live.cs#L48)
- [`Gt5Live.Live(Shell s)`](../../coursemaker/Live.cs#L55)
- [`Gt5Live.Press()`](../../coursemaker/Live.cs#L58)
- [`Gt5Live.Stop()`](../../coursemaker/Live.cs#L65)
- [`Gt5Live.Close()`](../../coursemaker/Live.cs#L66)
- [`Gt5Live.DriveFrom(double s)`](../../coursemaker/Live.cs#L68): The car goes to that place of the lap.
- [`Gt5Live.Send(double at, string view)`](../../coursemaker/Live.cs#L69)
- [`Gt5Live.Hears()`](../../coursemaker/Live.cs#L70)
- [`Gt5Live.Tick()`](../../coursemaker/Live.cs#L72)
- [`Gt5Live.Listen()`](../../coursemaker/Live.cs#L83)
- [`Gt5Live.Road(double x, double z)`](../../coursemaker/Live.cs#L95): Which way the road goes there: for a car that stands.
- [`Gt5Live.Between()`](../../coursemaker/Live.cs#L96)
- [`Gt5Live.Dot()`](../../coursemaker/Live.cs#L97)
- [`Gt5Live.Go()`](../../coursemaker/Live.cs#L99): The road goes into a race on one of the player's own tracks in the same scenery: without one there, this track is saved first.
- [`Gt5Live.Owns()`](../../coursemaker/Live.cs#L102)
- [`Gt5Live.Own(ulong code)`](../../coursemaker/Live.cs#L107)
- [`Gt5Live.Why(string why)`](../../coursemaker/Live.cs#L108)
- [`Gt5Live.Start()`](../../coursemaker/Live.cs#L115): The game, started the way the launcher starts it.
- [`Gt5Live.GoodProcessors()`](../../coursemaker/Live.cs#L125): Processors the launcher's check found to miscompute (.gt5\\pc-check.json) are kept from the game. 0: all are fine.

## Look.cs

[coursemaker/Look.cs](../../coursemaker/Look.cs), 190 lines

GT5 Course Maker: colours, type and the few controls the window is made of. The same family as the launcher: near-black, white, one red, titles in condensed Bahnschrift, coloured paper where something is drawn.

- [`Gt5Ui.Bars(FrameworkElement e)`](../../coursemaker/Look.cs#L20): Thin dark scroll bars.
- [`Gt5Ui.Rgb(int v)`](../../coursemaker/Look.cs#L33)
- [`Gt5Ui.Fix(Color c)`](../../coursemaker/Look.cs#L34)
- [`Gt5Ui.Line2(Color c, double w)`](../../coursemaker/Look.cs#L35)
- [`Gt5Ui.Label(string s, double size, Brush b)`](../../coursemaker/Look.cs#L37)
- [`Gt5Ui.Bold(string s, double size, Brush b)`](../../coursemaker/Look.cs#L38)
- [`Gt5Ui.Title(string s, double size, Brush b)`](../../coursemaker/Look.cs#L39)
- [`Gt5Ui.Write(string s, double size, Brush b, bool head)`](../../coursemaker/Look.cs#L40)
- [`Gt5Ui.Icon(string name, Brush b, double size)`](../../coursemaker/Look.cs#L66)
- [`Gt5Ui.Paint(DependencyObject e, Brush b)`](../../coursemaker/Look.cs#L78): an icon or a text in another colour
- [`Gt5Ui.Paint2(UIElement e, Brush b)`](../../coursemaker/Look.cs#L83)
- [`Gt5Ui.Fade(UIElement e, double to, int ms)`](../../coursemaker/Look.cs#L85)
- [`Gt5Ui.Art(string name)`](../../coursemaker/Look.cs#L88): the drawings built into the program (coursemaker\\art)
- [`Gt5Ui.Put(Panel p, T e)`](../../coursemaker/Look.cs#L94)
- [`Gt5Ui.At(T e, HorizontalAlignment h, VerticalAlignment v, double l, double t, double r, double b)`](../../coursemaker/Look.cs#L95)
- [`Gt5Ui.Km(double metres)`](../../coursemaker/Look.cs#L96)
- [`Gt5Btn.Btn(string iconName, string label, Kind k)`](../../coursemaker/Look.cs#L105)
- [`Gt5Btn.Press()`](../../coursemaker/Look.cs#L117)
- [`Gt5Btn.Tap()`](../../coursemaker/Look.cs#L118)
- [`Gt5Btn.Icon(string name)`](../../coursemaker/Look.cs#L120)
- [`Gt5Btn.Show()`](../../coursemaker/Look.cs#L123)
- [`Gt5Btn.OnCreateAutomationPeer()`](../../coursemaker/Look.cs#L130)
- [`Gt5Btn.Peer.Peer(Btn b)`](../../coursemaker/Look.cs#L133)
- [`Gt5Btn.Peer.GetAutomationControlTypeCore()`](../../coursemaker/Look.cs#L134)
- [`Gt5Btn.Peer.IsControlElementCore()`](../../coursemaker/Look.cs#L135)
- [`Gt5Btn.Peer.GetPattern(PatternInterface i)`](../../coursemaker/Look.cs#L136)
- [`Gt5Btn.Peer.Invoke()`](../../coursemaker/Look.cs#L137)
- [`Gt5Slide.Slide(string name)`](../../coursemaker/Look.cs#L145)
- [`Gt5Slide.OnRender(DrawingContext d)`](../../coursemaker/Look.cs#L148)
- [`Gt5Slide.Take(Point p)`](../../coursemaker/Look.cs#L154)
- [`Gt5Slide.OnMouseEnter(MouseEventArgs e)`](../../coursemaker/Look.cs#L155)
- [`Gt5Slide.OnMouseLeave(MouseEventArgs e)`](../../coursemaker/Look.cs#L156)
- [`Gt5Slide.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../coursemaker/Look.cs#L157)
- [`Gt5Slide.OnMouseMove(MouseEventArgs e)`](../../coursemaker/Look.cs#L158)
- [`Gt5Slide.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../coursemaker/Look.cs#L159)
- [`Gt5Slide.OnLostMouseCapture(MouseEventArgs e)`](../../coursemaker/Look.cs#L160): another window came in front: as if it was let go
- [`Gt5Slide.Turn(int d)`](../../coursemaker/Look.cs#L161)
- [`Gt5Slide.OnKeyDown(KeyEventArgs e)`](../../coursemaker/Look.cs#L162)
- [`Gt5Slide.OnCreateAutomationPeer()`](../../coursemaker/Look.cs#L167)
- [`Gt5Slide.Peer.Peer(Slide s)`](../../coursemaker/Look.cs#L168)
- [`Gt5Slide.Peer.GetAutomationControlTypeCore()`](../../coursemaker/Look.cs#L168)
- [`Gt5Slide.Peer.IsControlElementCore()`](../../coursemaker/Look.cs#L168)
- [`Gt5Pick.Pick(string[] icons, string[] words, Kind k)`](../../coursemaker/Look.cs#L175)
- [`Gt5Pick.Allow(int i, bool on)`](../../coursemaker/Look.cs#L181)
- [`Gt5Card.Card(double pad)`](../../coursemaker/Look.cs#L187)

## MapView.cs

[coursemaker/MapView.cs](../../coursemaker/MapView.cs), 391 lines

GT5 Course Maker: the map, a sheet of paper. A line drawn on it becomes the road; after that the road can be taken hold of anywhere and pulled. What can't be built stays at the last place that can.

- [`Gt5MapView.MapView(Doc d)`](../../coursemaker/MapView.cs#L29)
- [`Gt5MapView.Lay(BitmapSource b, double metres)`](../../coursemaker/MapView.cs#L40): A picture to draw over: so many metres a dot.
- [`Gt5MapView.Middle(Land c)`](../../coursemaker/MapView.cs#L42)
- [`Gt5MapView.At(double x, double y)`](../../coursemaker/MapView.cs#L44)
- [`Gt5MapView.Of(Point p)`](../../coursemaker/MapView.cs#L45)
- [`Gt5MapView.Fit()`](../../coursemaker/MapView.cs#L46)
- [`Gt5MapView.Closer(double f, Point at)`](../../coursemaker/MapView.cs#L53)
- [`Gt5MapView.Choose(int id)`](../../coursemaker/MapView.cs#L54)
- [`Gt5MapView.Demo(List<double[]> l)`](../../coursemaker/MapView.cs#L56): For pictures: a line half drawn; a piece held over the road.
- [`Gt5MapView.DemoPiece(double part)`](../../coursemaker/MapView.cs#L57)
- [`Gt5MapView.Take(int id)`](../../coursemaker/MapView.cs#L58)
- [`Gt5MapView.Near(Point p, out double off)`](../../coursemaker/MapView.cs#L61)
- [`Gt5MapView.What(Point p, out int id, out double s)`](../../coursemaker/MapView.cs#L64): What lies under the mouse for the Shape tool.
- [`Gt5MapView.Flag()`](../../coursemaker/MapView.cs#L74)
- [`Gt5MapView.Handle(out Point h)`](../../coursemaker/MapView.cs#L76): The handle that makes the chosen corner tighter or wider: inside the bend.
- [`Gt5MapView.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../coursemaker/MapView.cs#L81)
- [`Gt5MapView.OnMouseRightButtonDown(MouseButtonEventArgs e)`](../../coursemaker/MapView.cs#L103)
- [`Gt5MapView.OnMouseDown(MouseButtonEventArgs e)`](../../coursemaker/MapView.cs#L104)
- [`Gt5MapView.OnMouseUp(MouseButtonEventArgs e)`](../../coursemaker/MapView.cs#L105)
- [`Gt5MapView.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../coursemaker/MapView.cs#L106)
- [`Gt5MapView.OnLostMouseCapture(MouseEventArgs e)`](../../coursemaker/MapView.cs#L107)
- [`Gt5MapView.OnMouseLeave(MouseEventArgs e)`](../../coursemaker/MapView.cs#L108)
- [`Gt5MapView.OnMouseWheel(MouseWheelEventArgs e)`](../../coursemaker/MapView.cs#L109)
- [`Gt5MapView.OnMouseMove(MouseEventArgs e)`](../../coursemaker/MapView.cs#L111)
- [`Gt5MapView.Move(Point p)`](../../coursemaker/MapView.cs#L112)
- [`Gt5MapView.Pull(int id, double x, double y)`](../../coursemaker/MapView.cs#L135): The bend follows the mouse: its middle, not its corner point.
- [`Gt5MapView.New(double s, double dx, double dy)`](../../coursemaker/MapView.cs#L145)
- [`Gt5MapView.Drag3(ref int id, double s, double dx, double dy)`](../../coursemaker/MapView.cs#L152): The same from the 3D view: the corner, or the place of a straight, moved by so much.
- [`Gt5MapView.Finish()`](../../coursemaker/MapView.cs#L157)
- [`Gt5MapView.Hover(Point p)`](../../coursemaker/MapView.cs#L164)
- [`Gt5MapView.Try(Point p, double s)`](../../coursemaker/MapView.cs#L173)
- [`Gt5MapView.DropAt(Point p)`](../../coursemaker/MapView.cs#L177)
- [`Gt5MapView.Stroked()`](../../coursemaker/MapView.cs#L185): A finished line: the road, or a new piece of it when it starts and ends on it.
- [`Gt5MapView.Inside(Shape s)`](../../coursemaker/MapView.cs#L196)
- [`Gt5MapView.Line(List<double[]> l, bool closed)`](../../coursemaker/MapView.cs#L197)
- [`Gt5MapView.Settle()`](../../coursemaker/MapView.cs#L204): The road may be larger than the line was: all of it stays in sight.
- [`Gt5MapView.OnKeyDown(KeyEventArgs e)`](../../coursemaker/MapView.cs#L207)
- [`Gt5MapView.Nudge(double x, double y)`](../../coursemaker/MapView.cs#L219): The chosen corner, a few dots further.
- [`Gt5MapView.Next(int d)`](../../coursemaker/MapView.cs#L221): The corner after the chosen one, or before it.
- [`Gt5MapView.See(double s)`](../../coursemaker/MapView.cs#L223): That place of the lap stays inside the map.
- [`Gt5MapView.Stick(double x, double y, double zoom, double dt)`](../../coursemaker/MapView.cs#L224)
- [`Gt5MapView.DropHere(double s)`](../../coursemaker/MapView.cs#L225)
- [`Gt5MapView.OnKeyUp(KeyEventArgs e)`](../../coursemaker/MapView.cs#L226)
- [`Gt5MapView.Remove()`](../../coursemaker/MapView.cs#L227)
- [`Gt5MapView.Rebuild()`](../../coursemaker/MapView.cs#L230)
- [`Gt5MapView.Ribbon(StoredRoad r, int a, int b)`](../../coursemaker/MapView.cs#L246)
- [`Gt5MapView.Grain()`](../../coursemaker/MapView.cs#L254)
- [`Gt5MapView.OnRender(DrawingContext g)`](../../coursemaker/MapView.cs#L262)
- [`Gt5MapView.Hills(DrawingContext g, Land c, double W, double H)`](../../coursemaker/MapView.cs#L293)
- [`Gt5MapView.Metres(double W, double H)`](../../coursemaker/MapView.cs#L301)
- [`Gt5MapView.Sheet(Land c, double W, double H)`](../../coursemaker/MapView.cs#L303)
- [`Gt5MapView.Trees(DrawingContext g)`](../../coursemaker/MapView.cs#L312)
- [`Gt5MapView.Mix(Color a, Color b, double f)`](../../coursemaker/MapView.cs#L321)
- [`Gt5MapView.Tone(double f)`](../../coursemaker/MapView.cs#L322)
- [`Gt5MapView.Heights(DrawingContext g, double w)`](../../coursemaker/MapView.cs#L323)
- [`Gt5MapView.Start(DrawingContext g)`](../../coursemaker/MapView.cs#L328)
- [`Gt5MapView.Checks(DrawingContext g, double at, bool way)`](../../coursemaker/MapView.cs#L333)
- [`Gt5MapView.Corners(DrawingContext g)`](../../coursemaker/MapView.cs#L340)
- [`Gt5MapView.Pill(DrawingContext g, string s, Point at)`](../../coursemaker/MapView.cs#L354)
- [`Gt5MapView.Spot(DrawingContext g)`](../../coursemaker/MapView.cs#L355)
- [`Gt5MapView.HeightAt(double s)`](../../coursemaker/MapView.cs#L361)
- [`Gt5MapView.Lowest()`](../../coursemaker/MapView.cs#L362)
- [`Gt5MapView.Ghost(DrawingContext g, Transform m)`](../../coursemaker/MapView.cs#L363)
- [`Gt5MapView.Dot(DrawingContext g, double s)`](../../coursemaker/MapView.cs#L368)
- [`Gt5MapView.CarAt(DrawingContext g, double x, double y, double heading)`](../../coursemaker/MapView.cs#L369)
- [`Gt5MapView.Pencil(DrawingContext g)`](../../coursemaker/MapView.cs#L373)
- [`Gt5MapView.Empty(DrawingContext g)`](../../coursemaker/MapView.cs#L378)
- [`Gt5MapView.Scale(DrawingContext g)`](../../coursemaker/MapView.cs#L384)

## Model.cs

[coursemaker/Model.cs](../../coursemaker/Model.cs), 400 lines

GT5 Course Maker: the track as the editor keeps it. The names follow the game's own classes: CoursePathway (title, author, scenery, the stored road) and CourseGenerateParam (kind, lengthType, lengthy, seed, useRandomSeed, weather, startDateTime and the sections, each with width, curvy, sharpness and bank\_angularity, all from 0 to 1 as the game keeps them). A project is saved as a .gt5track file: plain JSON, readable in any text editor.

- [`Gt5TrackStats.Of(StoredRoad r)`](../../coursemaker/Model.cs#L20)
- [`Gt5Limits.WidthMetres(double w)`](../../coursemaker/Model.cs#L39): The preview's road width for the game's 0..1 width (0.5 is about 14 m in a track the game made).
- [`Gt5Limits.PreviewKm(int type, double lengthy)`](../../coursemaker/Model.cs#L41): The preview's length for the game's length settings (a lengthType 0, lengthy 0.5 circuit came out at 4.6 km).
- [`Gt5SectionParam.Clone()`](../../coursemaker/Model.cs#L47)
- [`Gt5TrackProject.NewDefault(uint seed)`](../../coursemaker/Model.cs#L65)
- [`Gt5TrackProject.PackTime(DateTime t)`](../../coursemaker/Model.cs#L84): The game's packed time: year-1970 (6 bits), month (4), day (5), hour (5), minute (6), second (6).
- [`Gt5TrackProject.Clone()`](../../coursemaker/Model.cs#L99): A copy for Undo. The road is shared: roads are never changed in place.
- [`Gt5TrackProject.Key()`](../../coursemaker/Model.cs#L108): Everything but the road, to tell whether an edit changed anything.
- [`Gt5TrackProject.ToJson(TrackStats st)`](../../coursemaker/Model.cs#L119)
- [`Gt5TrackProject.WriteRoad(JsonWriter w, StoredRoad r)`](../../coursemaker/Model.cs#L151)
- [`Gt5TrackProject.Hex(byte[] b)`](../../coursemaker/Model.cs#L178)
- [`Gt5TrackProject.Unhex(string s)`](../../coursemaker/Model.cs#L179)
- [`Gt5TrackProject.FromJson(string json)`](../../coursemaker/Model.cs#L186)
- [`Gt5TrackProject.ReadRoad(Dictionary<string, object> d)`](../../coursemaker/Model.cs#L236)
- [`Gt5TrackProject.Nums(object o)`](../../coursemaker/Model.cs#L286)
- [`Gt5TrackProject.ToD(object o)`](../../coursemaker/Model.cs#L296): JavaScriptSerializer hands numbers back as decimal, and decimal -\> double in .NET Framework is not always the nearest double: going through the text is, so a number written with "R" reads back exactly.
- [`Gt5TrackProject.Get(Dictionary<string, object> d, string k)`](../../coursemaker/Model.cs#L301)
- [`Gt5TrackProject.Str(Dictionary<string, object> d, string k, string def)`](../../coursemaker/Model.cs#L302)
- [`Gt5TrackProject.Num(Dictionary<string, object> d, string k, double def)`](../../coursemaker/Model.cs#L303)
- [`Gt5TrackProject.Clamp(double v, double a, double b)`](../../coursemaker/Model.cs#L309)
- [`Gt5JsonWriter.Key(string k)`](../../coursemaker/Model.cs#L319)
- [`Gt5JsonWriter.Begin()`](../../coursemaker/Model.cs#L326)
- [`Gt5JsonWriter.Obj(string k)`](../../coursemaker/Model.cs#L327)
- [`Gt5JsonWriter.Item()`](../../coursemaker/Model.cs#L328)
- [`Gt5JsonWriter.End()`](../../coursemaker/Model.cs#L329)
- [`Gt5JsonWriter.Arr(string k)`](../../coursemaker/Model.cs#L330)
- [`Gt5JsonWriter.EndArr()`](../../coursemaker/Model.cs#L331)
- [`Gt5JsonWriter.Str(string k, string v)`](../../coursemaker/Model.cs#L332)
- [`Gt5JsonWriter.Num(string k, double v)`](../../coursemaker/Model.cs#L333)
- [`Gt5JsonWriter.Bool(string k, bool v)`](../../coursemaker/Model.cs#L334)
- [`Gt5JsonWriter.Floats(string k, List<float> v)`](../../coursemaker/Model.cs#L335)
- [`Gt5JsonWriter.Inline(double[] v)`](../../coursemaker/Model.cs#L341)
- [`Gt5JsonWriter.InlineF(float[] v)`](../../coursemaker/Model.cs#L347)
- [`Gt5JsonWriter.N(double v)`](../../coursemaker/Model.cs#L353)
- [`Gt5JsonWriter.ToString()`](../../coursemaker/Model.cs#L354)
- [`Gt5JsonWriter.Quote(string s)`](../../coursemaker/Model.cs#L356)
- [`Gt5Rng.Rng(uint seed)`](../../coursemaker/Model.cs#L378)
- [`Gt5Rng.NextU()`](../../coursemaker/Model.cs#L383)
- [`Gt5Rng.Next()`](../../coursemaker/Model.cs#L390)
- [`Gt5Rng.Range(double lo, double hi)`](../../coursemaker/Model.cs#L391)
- [`Gt5Rng.Mix(uint x, uint y)`](../../coursemaker/Model.cs#L392)

## Pad.cs

[coursemaker/Pad.cs](../../coursemaker/Pad.cs), 121 lines

GT5 Course Maker: a controller, and moving from control to control with it or with the arrow keys.

- [`Gt5Stops.Of(FrameworkElement root)`](../../coursemaker/Pad.cs#L17)
- [`Gt5Stops.Look(DependencyObject e, List<FrameworkElement> l)`](../../coursemaker/Pad.cs#L18)
- [`Gt5Stops.First(FrameworkElement root)`](../../coursemaker/Pad.cs#L25): Where to begin: the button that matters, else the first that isn't the small one in the corner.
- [`Gt5Stops.Place(FrameworkElement f, FrameworkElement root)`](../../coursemaker/Pad.cs#L29)
- [`Gt5Stops.Next(FrameworkElement root, FrameworkElement from, int dx, int dy)`](../../coursemaker/Pad.cs#L30)
- [`Gt5PadReader.Start()`](../../coursemaker/Pad.cs#L66)
- [`Gt5PadReader.Stop()`](../../coursemaker/Pad.cs#L67)
- [`Gt5PadReader.Go()`](../../coursemaker/Pad.cs#L68)
- [`Gt5PadReader.Xbox(int i, out PadState s)`](../../coursemaker/Pad.cs#L83)
- [`Gt5PadReader.Sony(int i, out PadState s)`](../../coursemaker/Pad.cs#L89)
- [`Gt5PadReader.Stick(double x, double y, out double ox, out double oy)`](../../coursemaker/Pad.cs#L96): Nothing near the middle, gentle after it.
- [`Gt5Pilot.Pilot(Shell s)`](../../coursemaker/Pad.cs#L103)
- [`Gt5Pilot.Rest()`](../../coursemaker/Pad.cs#L104)
- [`Gt5Pilot.Step(PadState s, double dt)`](../../coursemaker/Pad.cs#L105)

## Pieces.cs

[coursemaker/Pieces.cs](../../coursemaker/Pieces.cs), 55 lines

GT5 Course Maker: ready pieces to drop on the road. Each changes the corner points (or the heights) at that place of the lap; Shape.Fit makes the rest keep the rules.

- [`Gt5Piece.Put(Shape c, Lap l, double s, bool left, out int held)`](../../coursemaker/Pieces.cs#L13)
- [`Gt5Piece.Points(Shape c, Lap l, double s, bool left, params double[] p)`](../../coursemaker/Pieces.cs#L16): Corner points on the straight at s: pairs of metres along and to the side, with radius and lean.
- [`Gt5Piece.Bend(Shape c, Lap l, double s)`](../../coursemaker/Pieces.cs#L24)
- [`Gt5Piece.Lift(Shape c, Lap l, double s, double metres, double reach)`](../../coursemaker/Pieces.cs#L25)
- [`Gt5Piece.Hollow(Shape c, Lap l, double s, double metres, double reach)`](../../coursemaker/Pieces.cs#L28): The road can't go down into the land: it rises before the dip and after it.

## Plants.cs

[coursemaker/Plants.cs](../../coursemaker/Plants.cs), 214 lines

GT5 Course Maker: trees, bushes and grass for the 3D view, and the textures it needs, all made here at the start: leaves are drawn dot by dot, a tree is a trunk with leaf cards around it. Nothing is read from the game or from a file.

- [`Gt5Plants.Make(Plant p, uint seed)`](../../coursemaker/Plants.cs#L17): A tree as triangles: place, normal, { u, v, how deep in the crown (0 inside .. 1 outside), leaf picture (-1: bark) }.
- [`Gt5Plants.Leaves(int which)`](../../coursemaker/Plants.cs#L81): Leaf pictures: 0 broad leaves, 1 needles, 2 a tuft of grass, 3 fine clumps. Bytes are R G B A; the green is a grey the shader colours.
- [`Gt5Plants.Stamp(byte[] d, int n, double cx, double cy, double ax, double ay, double l, double w, double v)`](../../coursemaker/Plants.cs#L118)
- [`Gt5Plants.Rough()`](../../coursemaker/Plants.cs#L133): Four different kinds of unevenness that repeat without a seam: fine grain, soft clouds, cracks and pebbles, broad patches.
- [`Gt5Plants.Tile(int x, int y, int n, int c, uint seed)`](../../coursemaker/Plants.cs#L155)
- [`Gt5Plants.Board(int which, string title)`](../../coursemaker/Plants.cs#L163): The boards: 0 the banner with the track's name, 1-6 by the road, 7 a board's back, 8 and 9 arrows, 10-12 metres to the bend.
- [`Gt5Plants.Fit(Graphics g, string t, RectangleF r, Color c)`](../../coursemaker/Plants.cs#L199)
- [`Gt5Plants.Family()`](../../coursemaker/Plants.cs#L211)

## Prefs.cs

[coursemaker/Prefs.cs](../../coursemaker/Prefs.cs), 93 lines

GT5 Course Maker: where the program keeps its own things: the window's place and choices (settings.txt) and the player's tracks (tracks\\\<number\>.gt5track), in %APPDATA%\\GT5 Course Maker. A track in work is written there by itself.

- [`Gt5Prefs.Prefs(string path)`](../../coursemaker/Prefs.cs#L17)
- [`Gt5Prefs.Load()`](../../coursemaker/Prefs.cs#L18)
- [`Gt5Prefs.Save()`](../../coursemaker/Prefs.cs#L24)
- [`Gt5Prefs.Get(string k, string def)`](../../coursemaker/Prefs.cs#L29)
- [`Gt5Prefs.Set(string k, string val)`](../../coursemaker/Prefs.cs#L30)
- [`Gt5Prefs.Num(string k)`](../../coursemaker/Prefs.cs#L31)
- [`Gt5Prefs.Apply(Window w)`](../../coursemaker/Prefs.cs#L34): The window where it was, if that place is still on a screen. ("w2." = this window's units, the older version's were dots.)
- [`Gt5Prefs.Remember(Window w)`](../../coursemaker/Prefs.cs#L42)
- [`Gt5Prefs.OldRecent()`](../../coursemaker/Prefs.cs#L48): Tracks saved by the older version, wherever they are: copied to the others once.
- [`Gt5Library.NewFile()`](../../coursemaker/Prefs.cs#L57)
- [`Gt5Library.Write(string file, TrackProject p)`](../../coursemaker/Prefs.cs#L58)
- [`Gt5Library.All()`](../../coursemaker/Prefs.cs#L62)
- [`Gt5Library.InGame()`](../../coursemaker/Prefs.cs#L68)
- [`Gt5Library.TakeOld(Prefs prefs)`](../../coursemaker/Prefs.cs#L73)
- [`Gt5Reader.Any(string file)`](../../coursemaker/Prefs.cs#L84)

## Program.cs

[coursemaker/Program.cs](../../coursemaker/Program.cs), 86 lines

GT5 Course Maker: a track editor for the Gran Turismo 5 PC recompilation. Built on your PC by coursemaker\\build-coursemaker.ps1 with the C\# compiler that comes with Windows (.NET Framework 4), so nothing prebuilt is downloaded. C\# 5 only: that is what that compiler takes.

GT5CourseMaker.exe \[track.gt5track\] open the editor (with that track) --game \<folder\> the GT5 folder (with hdd0 in it), when it isn't next to the program --screenshot \<folder\> pictures of the window in its states, as PNG, then exit; no window opens --selftest \<file\> checks of the game's files and the road maths, written to \<file\> --only land with --selftest: only the roads on the sceneries' land --write-test with --selftest: also replace and add tracks, in a temporary copy of the --game folder's saves (course and db folders), deleted afterwards

## PwyFormat.cs

[coursemaker/PwyFormat.cs](../../coursemaker/PwyFormat.cs), 403 lines

GT5 Course Maker: the game's own track file (hdd0\\game\\\<title id\>\\USRDIR\\course\\courseNNNN.pwy).

Three layers, outermost first (worked out from the game's own code): 1. The cipher the game puts on every file in its USRDIR data: byte p of the file is XORed with T17\[p%17\] ^ T19\[p%19\] ^ T23\[p%23\] ^ T29\[p%29\]. The four tables come from a key (a text and four numbers) that differs by region; the game's own program (GT5\\input\\EBOOT.elf) holds it. 2. A small frame: 0x0E, u32 size, two tag bytes, u32 n, n bytes, a trailing byte. 3. The CoursePathway, big-endian: title, author, scenery, length, the stored road (rows of five points across the road), its segments and zones, and the CourseGenerateParam the game's Course Maker made it from. Reading and writing an unchanged file gives the same bytes back (--selftest checks it).

- [`Gt5PwyKey.PwyKey(string name, string text, uint w0, uint w1, uint w2, uint w3)`](../../coursemaker/PwyFormat.cs#L22)
- [`Gt5PwyFormat.Keys()`](../../coursemaker/PwyFormat.cs#L36)
- [`Gt5PwyFormat.CrcMsb(uint c, byte[] data)`](../../coursemaker/PwyFormat.cs#L62)
- [`Gt5PwyFormat.MulX(uint x, uint poly)`](../../coursemaker/PwyFormat.cs#L78)
- [`Gt5PwyFormat.Stream(PwyKey key)`](../../coursemaker/PwyFormat.cs#L83)
- [`Gt5PwyFormat.Crypt(byte[] data, PwyKey key)`](../../coursemaker/PwyFormat.cs#L106): The same both ways: XOR with the key stream at the byte's place in the file.
- [`Gt5PwyFormat.KeyFromEboot(string path)`](../../coursemaker/PwyFormat.cs#L116): The key in a decrypted EBOOT.elf: found through its pointer to the "GT.VOL" text, as the game's boot settings are {key\*, "BCES-00569", "BCES00569", "GT.VOL", ...} and the key {char\* text, u32\* 4 numbers}.
- [`Gt5PwyFormat.Find(byte[] d, byte[] p, int from)`](../../coursemaker/PwyFormat.cs#L169)
- [`Gt5PwyFormat.Be16(byte[] d, int o)`](../../coursemaker/PwyFormat.cs#L179)
- [`Gt5PwyFormat.Be32(byte[] d, int o)`](../../coursemaker/PwyFormat.cs#L180)
- [`Gt5PwyFormat.Be64(byte[] d, int o)`](../../coursemaker/PwyFormat.cs#L181)
- [`Gt5PwyFormat.Read(string path)`](../../coursemaker/PwyFormat.cs#L184)
- [`Gt5PwyFormat.Decrypt(byte[] raw, out PwyKey used)`](../../coursemaker/PwyFormat.cs#L191): Tries each key: the right one gives the frame's first byte and its size.
- [`Gt5PwyFormat.Rd.Rd(byte[] d, int o)`](../../coursemaker/PwyFormat.cs#L208)
- [`Gt5PwyFormat.Rd.U32()`](../../coursemaker/PwyFormat.cs#L209)
- [`Gt5PwyFormat.Rd.U64()`](../../coursemaker/PwyFormat.cs#L210)
- [`Gt5PwyFormat.Rd.F32()`](../../coursemaker/PwyFormat.cs#L211)
- [`Gt5PwyFormat.Rd.Str()`](../../coursemaker/PwyFormat.cs#L212)
- [`Gt5PwyFormat.Parse(byte[] plain)`](../../coursemaker/PwyFormat.cs#L223)
- [`Gt5PwyFormat.Wr.U32(uint v)`](../../coursemaker/PwyFormat.cs#L292)
- [`Gt5PwyFormat.Wr.U64(ulong v)`](../../coursemaker/PwyFormat.cs#L293)
- [`Gt5PwyFormat.Wr.F32(float f)`](../../coursemaker/PwyFormat.cs#L294)
- [`Gt5PwyFormat.Wr.Str(string s)`](../../coursemaker/PwyFormat.cs#L295)
- [`Gt5PwyFormat.Pad4(int n)`](../../coursemaker/PwyFormat.cs#L302)
- [`Gt5PwyFormat.BuildPlain(TrackProject p)`](../../coursemaker/PwyFormat.cs#L304)
- [`Gt5PwyFormat.Payload(TrackProject p)`](../../coursemaker/PwyFormat.cs#L351): The pathway alone, as the running game takes and gives it (coursemaker\\live): no frame, no cipher.
- [`Gt5PwyFormat.FromPayload(byte[] payload)`](../../coursemaker/PwyFormat.cs#L355)
- [`Gt5PwyFormat.Write(string path, TrackProject p, PwyKey key)`](../../coursemaker/PwyFormat.cs#L362): Writes the track with the key of the file it replaces (or of this install's game), through a temporary file.
- [`Gt5PwyFormat.KeyFor(GameFolder f, string existing)`](../../coursemaker/PwyFormat.cs#L371): The key a file in this game folder uses: the one that opens a track already there, else the region's.
- [`Gt5PwyFormat.RoundTrip(string path)`](../../coursemaker/PwyFormat.cs#L390): For --selftest: an unchanged track written back gives the very same bytes.

## Road.cs

[coursemaker/Road.cs](../../coursemaker/Road.cs), 171 lines

GT5 Course Maker: the road the game races, as its track file stores it, and the changes made to it here.

The file keeps the road as rows across it, a few metres apart, each with five points: the outer edge of the left verge, the left road edge, the centre, the right road edge and the outer edge of the right verge (left as seen in the direction of travel). x and z are flat on the ground, y is the height. On a loop the last row is the first one again. Segments group the rows into straights (radius 0) and corners (radius, negative to the right); zones mark stretches along the road in metres; section bounds are where the editor's sections meet.

A StoredRoad is never changed once made: each edit makes a new one, so Undo can keep the old ones cheaply.

- [`Gt5RoadSegment.Copy()`](../../coursemaker/Road.cs#L15)
- [`Gt5RoadZone.Copy()`](../../coursemaker/Road.cs#L16)
- [`Gt5StoredRoad.Copy()`](../../coursemaker/Road.cs#L39): A copy that shares the rows (they are never changed in place).
- [`Gt5StoredRoad.Cumulative()`](../../coursemaker/Road.cs#L50)
- [`Gt5RoadGeometry.Angle(double a)`](../../coursemaker/Road.cs#L64)
- [`Gt5RoadEdit.Adopt(StoredRoad mine, StoredRoad theirs)`](../../coursemaker/Road.cs#L71): The parts of a track file whose meaning isn't known, from one of the game's own.
- [`Gt5RoadEdit.ForSave(StoredRoad road, TrackProject p)`](../../coursemaker/Road.cs#L78): Just before writing: one section boundary fewer than there are sections (spread evenly along the road if the counts differ). The road's date stays as it is.
- [`Gt5RoadEdit.Check(StoredRoad r)`](../../coursemaker/Road.cs#L92): The game's rules for a stored road (FORMAT.md, "Editing rules for the editor"). Returns plain problems, none when the road is fine.
- [`Gt5RoadEdit.Require(StoredRoad r)`](../../coursemaker/Road.cs#L164): Before anything is written: stop with a plain message when the road breaks a rule.

## RoadTest.cs

[coursemaker/RoadTest.cs](../../coursemaker/RoadTest.cs), 122 lines

GT5 Course Maker: --selftest's part for drawn roads. Random lines, drawn the way people draw (neat, shaky, crossing themselves, not closed, far too tight), must all become roads that keep the game's rules, and stay so when edited.

- [`Gt5RoadTest.Line(Rng r, int kind)`](../../coursemaker/RoadTest.cs#L11)
- [`Gt5RoadTest.Run(int count, StringBuilder log)`](../../coursemaker/RoadTest.cs#L55)
- [`Gt5RoadTest.Rules(Shape s, Lap lap, uint seed)`](../../coursemaker/RoadTest.cs#L98): The game's rules, and what a car needs: no kink, no wall.

## SaveLock.cs

[coursemaker/SaveLock.cs](../../coursemaker/SaveLock.cs), 71 lines

GT5 Course Maker: one program at a time changes a save. GT5 Course Maker and the install's helpers (GT5\\scripts\\course\_tracks.py and ghosts.py, which the launcher's Tracks and Ghosts windows run) lock the first byte of \<USRDIR\>\\save\_tools.lock while they write to that save. A helper this program runs while it holds the lock is told so (GT5\_SAVE\_LOCK\_HELD) and goes ahead.

- [`Gt5SaveLock.SaveLock(string path, FileStream fs)`](../../coursemaker/SaveLock.cs#L22)
- [`Gt5SaveLock.PathFor(string usrDir)`](../../coursemaker/SaveLock.cs#L24)
- [`Gt5SaveLock.Take(string usrDir)`](../../coursemaker/SaveLock.cs#L27): Waits up to 20 s for another program to finish; then a plain IOException (nothing has been changed yet).
- [`Gt5SaveLock.HeldPath(string usrDir)`](../../coursemaker/SaveLock.cs#L52): The lock file's path when this program holds the lock for that save (for the helpers it runs), else null.
- [`Gt5SaveLock.Dispose()`](../../coursemaker/SaveLock.cs#L58)

## SelfTest.cs

[coursemaker/SelfTest.cs](../../coursemaker/SelfTest.cs), 428 lines

GT5 Course Maker: the checks behind --selftest: plain text, one line each.

- [`Gt5SelfTest.Line(string what, bool ok)`](../../coursemaker/SelfTest.cs#L14)
- [`Gt5SelfTest.Info(string what)`](../../coursemaker/SelfTest.cs#L15)
- [`Gt5SelfTest.Same(byte[] a, byte[] b)`](../../coursemaker/SelfTest.cs#L16)
- [`Gt5SelfTest.Run()`](../../coursemaker/SelfTest.cs#L18)
- [`Gt5SelfTest.Short(StoredRoad r)`](../../coursemaker/SelfTest.cs#L51): A track made by hand whose first straight is shorter than the editor's rule: the editor makes it longer at the first change.
- [`Gt5SelfTest.Off(StoredRoad r, Lap l)`](../../coursemaker/SelfTest.cs#L52)
- [`Gt5SelfTest.Files()`](../../coursemaker/SelfTest.cs#L55): Projects without a road (from before roads were drawn here), circuits and the dice.
- [`Gt5SelfTest.Traced()`](../../coursemaker/SelfTest.cs#L63): Maps of the circuits, drawn in four ways, are traced and become roads again.
- [`Gt5SelfTest.Beside(List<double[]> a, List<double[]> b)`](../../coursemaker/SelfTest.cs#L76)
- [`Gt5SelfTest.Made(IFormatProvider inv)`](../../coursemaker/SelfTest.cs#L77)
- [`Gt5SelfTest.OnLand(Land g, Doc d, out double under, out double bank, out double steep)`](../../coursemaker/SelfTest.cs#L88): A finished road against the scenery's own land: how far it dips under it, how much of it stands how high, how steep it gets, all of it in the area.
- [`Gt5SelfTest.Lands()`](../../coursemaker/SelfTest.cs#L98)
- [`Gt5SelfTest.Built(Doc d)`](../../coursemaker/SelfTest.cs#L121)
- [`Gt5SelfTest.Middle(Doc d, out double x, out double y)`](../../coursemaker/SelfTest.cs#L122)
- [`Gt5SelfTest.Made(Theme t, uint i)`](../../coursemaker/SelfTest.cs#L123)
- [`Gt5SelfTest.Show(System.Windows.FrameworkElement e, double w, double h)`](../../coursemaker/SelfTest.cs#L124)
- [`Gt5SelfTest.OnTheLand(IFormatProvider inv)`](../../coursemaker/SelfTest.cs#L126): What the player does with a road on the land: what was drawn, built or brought along is still there afterwards.
- [`Gt5SelfTest.Made2(uint i)`](../../coursemaker/SelfTest.cs#L162)
- [`Gt5SelfTest.Tall(Doc d, double at)`](../../coursemaker/SelfTest.cs#L163)
- [`Gt5SelfTest.Close(StoredRoad r, float[] q)`](../../coursemaker/SelfTest.cs#L164)
- [`Gt5SelfTest.Places(IFormatProvider inv)`](../../coursemaker/SelfTest.cs#L166): Each scenery builds with units of its own: loops and one-way roads made there, changed there, and brought there from every other one.
- [`Gt5SelfTest.OneWay(Shape s)`](../../coursemaker/SelfTest.cs#L193)
- [`Gt5SelfTest.Misplaced(StoredRoad r, ref double least, ref double most)`](../../coursemaker/SelfTest.cs#L194)
- [`Gt5SelfTest.Drop(Doc d, Piece p, double s, bool left)`](../../coursemaker/SelfTest.cs#L207)
- [`Gt5SelfTest.FakeGame.FakeGame(string g)`](../../coursemaker/SelfTest.cs#L213)
- [`Gt5SelfTest.FakeGame.Start()`](../../coursemaker/SelfTest.cs#L214)
- [`Gt5SelfTest.FakeGame.End()`](../../coursemaker/SelfTest.cs#L215)
- [`Gt5SelfTest.FakeGame.Go()`](../../coursemaker/SelfTest.cs#L216)
- [`Gt5SelfTest.FakeGame.Say(string s)`](../../coursemaker/SelfTest.cs#L233)
- [`Gt5SelfTest.Until(System.Windows.Threading.Dispatcher d, double seconds, Func<bool> done)`](../../coursemaker/SelfTest.cs#L235)
- [`Gt5SelfTest.Metres(string s)`](../../coursemaker/SelfTest.cs#L239)
- [`Gt5SelfTest.Controls(Shell sh)`](../../coursemaker/SelfTest.cs#L242): The editor itself, without a window: a line drawn, kept, shown in the stand-in game, changed there. The window without a mouse
- [`Gt5SelfTest.Window()`](../../coursemaker/SelfTest.cs#L259)
- [`Gt5SelfTest.Saved(TrackProject p)`](../../coursemaker/SelfTest.cs#L285)
- [`Gt5SelfTest.SaveChecks()`](../../coursemaker/SelfTest.cs#L287)
- [`Gt5SelfTest.UseCopy()`](../../coursemaker/SelfTest.cs#L329): --write-test changes a copy: each game folder's course and db folders (and the install's EBOOT.elf, for a region's key) in a temporary folder that GameStore then uses. Returns that folder, deleted after the test.
- [`Gt5SelfTest.CopyTree(string from, string to)`](../../coursemaker/SelfTest.cs#L353)
- [`Gt5SelfTest.AsSaved(TrackProject p, TrackProject back)`](../../coursemaker/SelfTest.cs#L365): Saving into the game: over a track, and into a new place (with the install's helper). On a copy (UseCopy).
- [`Gt5SelfTest.WriteTests()`](../../coursemaker/SelfTest.cs#L377)

## Shaders.cs

[coursemaker/Shaders.cs](../../coursemaker/Shaders.cs), 187 lines

GT5 Course Maker: the 3D view's shaders. All light is worked out in plain (linear) numbers and turned into screen colours at the end of each one, so the edges can be smoothed by the graphics card.

- [`Gt5Shaders.Ground()`](../../coursemaker/Shaders.cs#L175)
- [`Gt5Shaders.Solid()`](../../coursemaker/Shaders.cs#L176)
- [`Gt5Shaders.Tree()`](../../coursemaker/Shaders.cs#L177)
- [`Gt5Shaders.Card()`](../../coursemaker/Shaders.cs#L178)
- [`Gt5Shaders.Tuft()`](../../coursemaker/Shaders.cs#L179)
- [`Gt5Shaders.Sky()`](../../coursemaker/Shaders.cs#L180)
- [`Gt5Shaders.Sea()`](../../coursemaker/Shaders.cs#L181)
- [`Gt5Shaders.Dark()`](../../coursemaker/Shaders.cs#L182)
- [`Gt5Shaders.DarkTree()`](../../coursemaker/Shaders.cs#L183)
- [`Gt5Shaders.Plain()`](../../coursemaker/Shaders.cs#L184)

## Shape.cs

[coursemaker/Shape.cs](../../coursemaker/Shape.cs), 539 lines

GT5 Course Maker: the track as it is edited. A Shape is a chain of corner points, each with the radius its bend should have, plus the heights and the road's width along the lap. The road itself follows from it: straights between the points, an arc at each point, which is also how the game stores the roads it makes.

Fit() moves whatever can't be built to the nearest thing that can: bends no tighter than MinRadius, a straight long enough for the start and pits, parts of the road that don't touch or cross. A Shape is never changed once it is shown: each edit works on a copy, so Undo can keep the old ones.

Map metres: X to the east, Y to the north (the game's z is -Y). s runs along the lap from row 0, where the scenery's start unit begins (Units.cs).

- [`Gt5Node.Copy()`](../../coursemaker/Shape.cs#L20)
- [`Gt5Shape.Copy()`](../../coursemaker/Shape.cs#L57)
- [`Gt5Shape.Add(double x, double y, double r)`](../../coursemaker/Shape.cs#L65)
- [`Gt5Shape.Insert(int at, double x, double y, double r)`](../../coursemaker/Shape.cs#L66)
- [`Gt5Shape.IndexOf(int id)`](../../coursemaker/Shape.cs#L67)
- [`Gt5Shape.Find(int id)`](../../coursemaker/Shape.cs#L68)
- [`Gt5Shape.Next(int i)`](../../coursemaker/Shape.cs#L69)
- [`Gt5Shape.Prev(int i)`](../../coursemaker/Shape.cs#L70)
- [`Gt5Shape.Turn(int i)`](../../coursemaker/Shape.cs#L73): The turn at corner i: + to the left; 0 at an open road's ends.
- [`Gt5Shape.Tightest(double turn)`](../../coursemaker/Shape.cs#L81): The tightest a bend may be: MinRadius, and never so short that it is no bend at all.
- [`Gt5Shape.Dist(Node a, Node b)`](../../coursemaker/Shape.cs#L82)
- [`Gt5Shape.Sample(double[] v, double s, double length, bool closed, double none)`](../../coursemaker/Shape.cs#L84)
- [`Gt5Shape.Fit(int held)`](../../coursemaker/Shape.cs#L99): held: the corner under the mouse stays where it is. Null when no road can be made of it.
- [`Gt5Shape.ScaleBy(double f)`](../../coursemaker/Shape.cs#L123)
- [`Gt5Shape.PickStart()`](../../coursemaker/Shape.cs#L132): The longest straight takes the start.
- [`Gt5Shape.Tidy(int held)`](../../coursemaker/Shape.cs#L143): Corners that hardly turn go; a corner that turns back on itself becomes two.
- [`Gt5Shape.Remove(int i)`](../../coursemaker/Shape.cs#L183)
- [`Gt5Shape.Room(int held)`](../../coursemaker/Shape.cs#L190): Neighbouring corners too close for their tightest bends (or for the start straight) move apart along the straight.
- [`Gt5Shape.Spread(Lap lap, int held, double gain)`](../../coursemaker/Shape.cs#L215): Parts of the road that come too close push each other away. -1: they cross.
- [`Gt5Shape.Right(double[] x, double[] y, double[] pit, int i, int j)`](../../coursemaker/Shape.cs#L268): The room the pits need when j lies to the right of the road at i.
- [`Gt5Shape.Share(double[] px, double[] py, int a, double f, double x, double y)`](../../coursemaker/Shape.cs#L276): The strongest push at each corner counts, not the sum of all of them.
- [`Gt5Shape.Strong(double[] px, double[] py, int i, double x, double y)`](../../coursemaker/Shape.cs#L281)
- [`Gt5Shape.Key(double x, double y, double cell)`](../../coursemaker/Shape.cs#L286)
- [`Gt5Shape.Crosses(double[] x, double[] y, bool closed)`](../../coursemaker/Shape.cs#L289): The first step of a line that crosses another one, or -1. other: the one it crosses.
- [`Gt5Shape.Crosses(double[] x, double[] y, bool closed, out int other)`](../../coursemaker/Shape.cs#L290)
- [`Gt5Shape.Cut(double ax, double ay, double bx, double by, double cx, double cy, double dx, double dy)`](../../coursemaker/Shape.cs#L317)
- [`Gt5Shape.Good(Lap lap)`](../../coursemaker/Shape.cs#L325)
- [`Gt5Shape.Clear(Lap lap)`](../../coursemaker/Shape.cs#L334): How much more room than needed the closest two parts of the road have (below 0: too close; -1000: they cross).
- [`Gt5Lap.Lap(Shape s)`](../../coursemaker/Shape.cs#L378)
- [`Gt5Lap.Lap(Shape s, bool start)`](../../coursemaker/Shape.cs#L381): start: false = only the parts, from corner 0 on (used to choose the start straight).
- [`Gt5Lap.Radius(int id)`](../../coursemaker/Shape.cs#L454)
- [`Gt5Lap.Apex(int id)`](../../coursemaker/Shape.cs#L455)
- [`Gt5Lap.Wrap(double s)`](../../coursemaker/Shape.cs#L456)
- [`Gt5Lap.PartAt(double s)`](../../coursemaker/Shape.cs#L458)
- [`Gt5Lap.At(double s, out double x, out double y, out double tx, out double ty, out double k)`](../../coursemaker/Shape.cs#L467): The place s metres along: x, y, the direction there, and the bend (1 / radius, + to the left).
- [`Gt5Lap.On(Part p, double s, out double x, out double y, out double tx, out double ty, out double k)`](../../coursemaker/Shape.cs#L472)
- [`Gt5Lap.Weights(int m, double ds, double[] x, double[] y, int[] a, double[] f)`](../../coursemaker/Shape.cs#L487): Samples along the lap with the two corners each lies between and how near it is to the second.
- [`Gt5Lap.Nearest(double px, double py, out double off)`](../../coursemaker/Shape.cs#L511): The place on the lap nearest to a point: metres along, and how far off (+ to the left).
- [`Gt5Lap.Bend(int id)`](../../coursemaker/Shape.cs#L536)

## Shell.cs

[coursemaker/Shell.cs](../../coursemaker/Shell.cs), 239 lines

GT5 Course Maker: what the window holds: the start screen or the editor, small windows over them, a line of news at the bottom. It works without a window too (pictures, checks).

- [`Gt5Sheet.Tap()`](../../coursemaker/Shell.cs#L21)
- [`Gt5Sheet.Sheet()`](../../coursemaker/Shell.cs#L23)
- [`Gt5Sheet.Road(StoredRoad r)`](../../coursemaker/Shell.cs#L24)
- [`Gt5Sheet.Points(List<Point> l, bool closed, double at)`](../../coursemaker/Shell.cs#L25)
- [`Gt5Sheet.Say(string name, string sub)`](../../coursemaker/Shell.cs#L29)
- [`Gt5Sheet.OnMouseEnter(MouseEventArgs e)`](../../coursemaker/Shell.cs#L32)
- [`Gt5Sheet.OnMouseLeave(MouseEventArgs e)`](../../coursemaker/Shell.cs#L33)
- [`Gt5Sheet.OnMouseMove(MouseEventArgs e)`](../../coursemaker/Shell.cs#L34)
- [`Gt5Sheet.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../coursemaker/Shell.cs#L35)
- [`Gt5Sheet.OnKeyDown(KeyEventArgs e)`](../../coursemaker/Shell.cs#L36)
- [`Gt5Sheet.OnRender(DrawingContext g)`](../../coursemaker/Shell.cs#L37)
- [`Gt5Sheet.OnCreateAutomationPeer()`](../../coursemaker/Shell.cs#L55)
- [`Gt5Shell.Shell(Prefs pref)`](../../coursemaker/Shell.cs#L62)
- [`Gt5Shell.Dropped(DragEventArgs e)`](../../coursemaker/Shell.cs#L73)
- [`Gt5Shell.IsPicture(string f)`](../../coursemaker/Shell.cs#L74)
- [`Gt5Shell.Home()`](../../coursemaker/Shell.cs#L78)
- [`Gt5Shell.Edit()`](../../coursemaker/Shell.cs#L79)
- [`Gt5Shell.New()`](../../coursemaker/Shell.cs#L80)
- [`Gt5Shell.Take(Shape s, string title, uint seed, string circuit)`](../../coursemaker/Shell.cs#L81)
- [`Gt5Shell.Open(Kept k)`](../../coursemaker/Shell.cs#L82)
- [`Gt5Shell.Open(string file)`](../../coursemaker/Shell.cs#L83)
- [`Gt5Shell.OpenAsk()`](../../coursemaker/Shell.cs#L91)
- [`Gt5Shell.From(string picture)`](../../coursemaker/Shell.cs#L92)
- [`Gt5Shell.Keep(bool now)`](../../coursemaker/Shell.cs#L95): The track in work is written down by itself, a moment after each change.
- [`Gt5Shell.Loaded2()`](../../coursemaker/Shell.cs#L101)
- [`Gt5Shell.Say(string s)`](../../coursemaker/Shell.cs#L104)
- [`Gt5Shell.Say(string s, string button, Action does)`](../../coursemaker/Shell.cs#L105)
- [`Gt5Shell.Quiet()`](../../coursemaker/Shell.cs#L109)
- [`Gt5Shell.Plain(Exception e)`](../../coursemaker/Shell.cs#L110)
- [`Gt5Shell.Trouble(Exception e)`](../../coursemaker/Shell.cs#L111)
- [`Gt5Shell.Trouble(string s)`](../../coursemaker/Shell.cs#L112)
- [`Gt5Shell.Show(FrameworkElement card, Action escape)`](../../coursemaker/Shell.cs#L115): a small window: smaller, never cut off \*/ over.Visibility = Visibility.Visible; over.Opacity = 0; Ui.Fade(over, 1, 110); KeyboardNavigation.SetTabNavigation(over, KeyboardNavigationMode.Cycle)
- [`Gt5Shell.Close()`](../../coursemaker/Shell.cs#L116)
- [`Gt5Shell.Box(string title, double width)`](../../coursemaker/Shell.cs#L118)
- [`Gt5Shell.Foot(params Btn[] b)`](../../coursemaker/Shell.cs#L119)
- [`Gt5Shell.Ask(string title, string text, string[] buttons, int main, Action<int> then)`](../../coursemaker/Shell.cs#L120)
- [`Gt5Shell.Type(string title, string text, string button, Action<string> then)`](../../coursemaker/Shell.cs#L124)
- [`Gt5Shell.Field(string text, int max)`](../../coursemaker/Shell.cs#L128)
- [`Gt5Shell.More(FrameworkElement at)`](../../coursemaker/Shell.cs#L131)
- [`Gt5Shell.MoreItems()`](../../coursemaker/Shell.cs#L137)
- [`Gt5Shell.AskFile(string title, string filter)`](../../coursemaker/Shell.cs#L141)
- [`Gt5Shell.AskPicture()`](../../coursemaker/Shell.cs#L142)
- [`Gt5Shell.AskSave(string title, string filter, string ext)`](../../coursemaker/Shell.cs#L143)
- [`Gt5Shell.SaveAs()`](../../coursemaker/Shell.cs#L144)
- [`Gt5Shell.Share()`](../../coursemaker/Shell.cs#L145)
- [`Gt5Shell.Author()`](../../coursemaker/Shell.cs#L146)
- [`Gt5Shell.Picture()`](../../coursemaker/Shell.cs#L148): The 3D view as a picture, 1920 x 1080 with the track's name.
- [`Gt5Shell.KeysBox()`](../../coursemaker/Shell.cs#L152)
- [`Gt5Shell.KeysOf(string head, string list, double wide)`](../../coursemaker/Shell.cs#L157)
- [`Gt5Shell.Places()`](../../coursemaker/Shell.cs#L164)
- [`Gt5Shell.Make1()`](../../coursemaker/Shell.cs#L172)
- [`Gt5Shell.PlacePicture(StoredRoad r, Theme t, uint seed, int minutes, int w, int h)`](../../coursemaker/Shell.cs#L174): The road in that place, seen from beside its start.
- [`Gt5Shell.SaveToGame()`](../../coursemaker/Shell.cs#L181)
- [`Gt5Shell.Go(FrameworkElement e)`](../../coursemaker/Shell.cs#L189)
- [`Gt5Shell.Step(int x, int y)`](../../coursemaker/Shell.cs#L190)
- [`Gt5Shell.Slid(int x)`](../../coursemaker/Shell.cs#L191)
- [`Gt5Shell.Tap()`](../../coursemaker/Shell.cs#L192)
- [`Gt5Shell.Back()`](../../coursemaker/Shell.cs#L193)
- [`Gt5Shell.ReadPad()`](../../coursemaker/Shell.cs#L198): The controller is this window's only while it is in front: in the game it steers.
- [`Gt5Shell.Keys(object s, KeyEventArgs e)`](../../coursemaker/Shell.cs#L200)
- [`Gt5Shell.Saved(bool ok)`](../../coursemaker/Shell.cs#L215)
- [`Gt5Shell.Shut()`](../../coursemaker/Shell.cs#L216)
- [`Gt5Win.Win(string open)`](../../coursemaker/Shell.cs#L223)
- [`Gt5Win.Landed()`](../../coursemaker/Shell.cs#L231): The sceneries' land has just been read: not in the middle of a pull.
- [`Gt5Win.Full()`](../../coursemaker/Shell.cs#L236)

## Shots.cs

[coursemaker/Shots.cs](../../coursemaker/Shots.cs), 70 lines

GT5 Course Maker: --screenshot: the window in its states, drawn off screen: no window opens, nothing of the player's is read or kept.

- [`Gt5Shots.Want(string name)`](../../coursemaker/Shots.cs#L15)
- [`Gt5Shots.Settle()`](../../coursemaker/Shots.cs#L16)
- [`Gt5Shots.Take(string name)`](../../coursemaker/Shots.cs#L17)
- [`Gt5Shots.Take(string name, double k)`](../../coursemaker/Shots.cs#L18)
- [`Gt5Shots.Hand(double size)`](../../coursemaker/Shots.cs#L23): A line as a hand draws it.
- [`Gt5Shots.Curve(double[][] p, double size, double shake)`](../../coursemaker/Shots.cs#L24)
- [`Gt5Shots.Run(string to, string what)`](../../coursemaker/Shots.cs#L28)
- [`Gt5Shots.Fresh()`](../../coursemaker/Shots.cs#L62)
- [`Gt5Shots.Over(double part)`](../../coursemaker/Shots.cs#L63)
- [`Gt5Shots.Mine()`](../../coursemaker/Shots.cs#L64)

## Stage.cs

[coursemaker/Stage.cs](../../coursemaker/Stage.cs), 234 lines

GT5 Course Maker: the track as it will look in the game: the camera, the ride, and taking hold of the road in 3D.

- [`Gt5Stage.Stage(Doc d, MapView map)`](../../coursemaker/Stage.cs#L24)
- [`Gt5Stage.Rebuild(bool dragging)`](../../coursemaker/Stage.cs#L36)
- [`Gt5Stage.Fresh()`](../../coursemaker/Stage.cs#L41)
- [`Gt5Stage.Whole(bool now)`](../../coursemaker/Stage.cs#L47): All of the track in sight.
- [`Gt5Stage.Arrive()`](../../coursemaker/Stage.cs#L51)
- [`Gt5Stage.GoTo(double s, double away, bool now)`](../../coursemaker/Stage.cs#L53): The eye goes to a place of the lap, beside the road.
- [`Gt5Stage.InSight(World w, double s)`](../../coursemaker/Stage.cs#L58): From a treetop or behind a hill there is nothing to see of the road: the eye moves round and up until the road there and ahead is in sight.
- [`Gt5Stage.Sees(World w, List<Tree> trees, double ex, double ey, double ez, double[] p)`](../../coursemaker/Stage.cs#L70)
- [`Gt5Stage.Orbit()`](../../coursemaker/Stage.cs#L78)
- [`Gt5Stage.Ride()`](../../coursemaker/Stage.cs#L81)
- [`Gt5Stage.StopRide()`](../../coursemaker/Stage.cs#L82)
- [`Gt5Stage.Tell()`](../../coursemaker/Stage.cs#L83)
- [`Gt5Stage.Line(double s)`](../../coursemaker/Stage.cs#L84): towards the inside of the bend
- [`Gt5Stage.Driver(double s, double v)`](../../coursemaker/Stage.cs#L85)
- [`Gt5Stage.Drive(double dt)`](../../coursemaker/Stage.cs#L90)
- [`Gt5Stage.RideTo(double part)`](../../coursemaker/Stage.cs#L97): For pictures: the ride at that place.
- [`Gt5Stage.Tick()`](../../coursemaker/Stage.cs#L100)
- [`Gt5Stage.Send(Eye e, bool fine)`](../../coursemaker/Stage.cs#L110)
- [`Gt5Stage.Shot(Eye e, int w, int h, double k)`](../../coursemaker/Stage.cs#L116)
- [`Gt5Stage.Took(double ms, bool fine)`](../../coursemaker/Stage.cs#L122)
- [`Gt5Stage.Now(double k)`](../../coursemaker/Stage.cs#L128): Picture mode: drawn at once.
- [`Gt5Stage.Again()`](../../coursemaker/Stage.cs#L132)
- [`Gt5Stage.Photo(int w, int h)`](../../coursemaker/Stage.cs#L133)
- [`Gt5Stage.Plain(Eye e, int w, int h)`](../../coursemaker/Stage.cs#L136): Without a graphics driver that can do the 3D view: the road as a drawing, from the same eye.
- [`Gt5Stage.P2(Eye e, int w, int h, float[] r, int k, out Point p)`](../../coursemaker/Stage.cs#L150)
- [`Gt5Stage.Marker(double x, double y, double z, double heading)`](../../coursemaker/Stage.cs#L153): The car in the game: a red car under a pin that shows from far off.
- [`Gt5Stage.Pin(Mesh m, double x, double y, double z, double r, double h, float[] c)`](../../coursemaker/Stage.cs#L158)
- [`Gt5Stage.Brick(Mesh m, double x, double y, double z, double dx, double dz, double l, double w, double h, ...)`](../../coursemaker/Stage.cs#L162)
- [`Gt5Stage.Pick(Point p, out double depth)`](../../coursemaker/Stage.cs#L171): The place of the lap under the mouse, or -1. The world's metres.
- [`Gt5Stage.OnLevel(Point p, double h, out double x, out double y)`](../../coursemaker/Stage.cs#L178): Where the mouse points at on a level of that height.
- [`Gt5Stage.Down(object s, MouseButtonEventArgs e)`](../../coursemaker/Stage.cs#L181)
- [`Gt5Stage.Start(MouseButtonEventArgs e, Hold h)`](../../coursemaker/Stage.cs#L186)
- [`Gt5Stage.Take(Point p, double q, double far)`](../../coursemaker/Stage.cs#L187)
- [`Gt5Stage.Move(Point p)`](../../coursemaker/Stage.cs#L191)
- [`Gt5Stage.Go(double x, double z)`](../../coursemaker/Stage.cs#L209)
- [`Gt5Stage.Up()`](../../coursemaker/Stage.cs#L210)
- [`Gt5Stage.Zoom(double f, Point p)`](../../coursemaker/Stage.cs#L211)
- [`Gt5Stage.Is(params Key[] k)`](../../coursemaker/Stage.cs#L215)
- [`Gt5Stage.Fly(double dt)`](../../coursemaker/Stage.cs#L216)
- [`Gt5Stage.Stick(double x, double y, double turn, double tilt, double zoom, double dt)`](../../coursemaker/Stage.cs#L222): A controller's sticks: over the land, round, closer and away; on the ride a look to the side.
- [`Gt5Stage.Look(double x, double y)`](../../coursemaker/Stage.cs#L226)
- [`Gt5Stage.Hold2()`](../../coursemaker/Stage.cs#L227)
- [`Gt5Stage.Keys(object s, KeyEventArgs e)`](../../coursemaker/Stage.cs#L230)
- [`Gt5Stage.Close()`](../../coursemaker/Stage.cs#L231)

## StartPage.cs

[coursemaker/StartPage.cs](../../coursemaker/StartPage.cs), 118 lines

GT5 Course Maker: the first screen: four ways to begin, and the player's tracks. Also the small windows those ways need.

- [`Gt5Way.Tap()`](../../coursemaker/StartPage.cs#L16)
- [`Gt5Way.Way(string art, string name, string sub)`](../../coursemaker/StartPage.cs#L18)
- [`Gt5Way.Edge()`](../../coursemaker/StartPage.cs#L24)
- [`Gt5Way.OnCreateAutomationPeer()`](../../coursemaker/StartPage.cs#L25)
- [`Gt5StartPage.StartPage(Shell s)`](../../coursemaker/StartPage.cs#L31)
- [`Gt5StartPage.Fill()`](../../coursemaker/StartPage.cs#L40): My tracks: those made here, then those in the game. Read on a thread: the game's may take a moment.
- [`Gt5StartPage.Show(List<Kept> own, List<Kept> game)`](../../coursemaker/StartPage.cs#L44)
- [`Gt5StartPage.Add(Kept k, string where)`](../../coursemaker/StartPage.cs#L48)
- [`Gt5RealBox.RealBox(Shell s)`](../../coursemaker/StartPage.cs#L58)
- [`Gt5RealBox.Show()`](../../coursemaker/StartPage.cs#L59)
- [`Gt5DiceBox.DiceBox(Shell s)`](../../coursemaker/StartPage.cs#L74)
- [`Gt5DiceBox.Roll(bool other)`](../../coursemaker/StartPage.cs#L81)
- [`Gt5DiceBox.With(uint s)`](../../coursemaker/StartPage.cs#L82)
- [`Gt5DiceBox.Show()`](../../coursemaker/StartPage.cs#L83)
- [`Gt5SaveBox.SaveBox(Shell s)`](../../coursemaker/StartPage.cs#L90)
- [`Gt5SaveBox.List()`](../../coursemaker/StartPage.cs#L96)
- [`Gt5SaveBox.Show()`](../../coursemaker/StartPage.cs#L102)
- [`Gt5SaveBox.Go()`](../../coursemaker/StartPage.cs#L103)

## Strings.cs

[coursemaker/Strings.cs](../../coursemaker/Strings.cs), 315 lines

GT5 Course Maker: every text the program shows, in one table, keyed for translation.

Other languages: coursemaker\\lang\\\<code\>.txt (es, pt-br, fr, it, de, ru, zh), built into the exe, one "key\<TAB\>text" per line, \\n for a new line inside a text. Keys a file leaves out stay in English. The language is the launcher's (GT5\_LAUNCHER\_LANG in GT5\\settings.bat), else Windows' display language; GT5\_COURSEMAKER\_LANG overrides both.

Settings: `GT5_LAUNCHER_LANG`, `PS3_LANG`

- [`Gt5S.Get(string key)`](../../coursemaker/Strings.cs#L225)
- [`Gt5S.Faults(string code)`](../../coursemaker/Strings.cs#L234): What a language file lacks or has wrong, for the self test.
- [`Gt5S.LoadLanguage(string gt5Dir)`](../../coursemaker/Strings.cs#L241): The launcher's language, as the launcher picks it: its own setting, the game's (PS3\_LANG), else Windows'; GT5\_COURSEMAKER\_LANG first.
- [`Gt5S.Setting(string[] lines, string key)`](../../coursemaker/Strings.cs#L287): A setting in settings.bat's lines: the last one, "" when it isn't there.
- [`Gt5S.Unesc(string s)`](../../coursemaker/Strings.cs#L299)

## Strip.cs

[coursemaker/Strip.cs](../../coursemaker/Strip.cs), 81 lines

GT5 Course Maker: the hills, seen from the side: the lap laid out flat along the bottom of the window. Pull the line up or down.

- [`Gt5Strip.Strip(Doc d)`](../../coursemaker/Strip.cs#L15)
- [`Gt5Strip.SAt(double x)`](../../coursemaker/Strip.cs#L19)
- [`Gt5Strip.XAt(double s)`](../../coursemaker/Strip.cs#L20)
- [`Gt5Strip.Range()`](../../coursemaker/Strip.cs#L21)
- [`Gt5Strip.Earth()`](../../coursemaker/Strip.cs#L24)
- [`Gt5Strip.YAt(double h)`](../../coursemaker/Strip.cs#L28)
- [`Gt5Strip.OnMouseLeftButtonDown(MouseButtonEventArgs e)`](../../coursemaker/Strip.cs#L30)
- [`Gt5Strip.OnMouseMove(MouseEventArgs e)`](../../coursemaker/Strip.cs#L31)
- [`Gt5Strip.Hold(double part, double y)`](../../coursemaker/Strip.cs#L32): for the self test
- [`Gt5Strip.Let()`](../../coursemaker/Strip.cs#L33)
- [`Gt5Strip.Move(Point p)`](../../coursemaker/Strip.cs#L34)
- [`Gt5Strip.OnMouseLeftButtonUp(MouseButtonEventArgs e)`](../../coursemaker/Strip.cs#L40)
- [`Gt5Strip.OnLostMouseCapture(MouseEventArgs e)`](../../coursemaker/Strip.cs#L41)
- [`Gt5Strip.OnMouseLeave(MouseEventArgs e)`](../../coursemaker/Strip.cs#L42)
- [`Gt5Strip.OnKeyDown(KeyEventArgs e)`](../../coursemaker/Strip.cs#L43)
- [`Gt5Strip.OnRender(DrawingContext g)`](../../coursemaker/Strip.cs#L50)
- [`Gt5Strip.Mark(DrawingContext g, double s, Brush b, bool say, double[] cum, double total)`](../../coursemaker/Strip.cs#L72)

## Stroke.cs

[coursemaker/Stroke.cs](../../coursemaker/Stroke.cs), 493 lines

GT5 Course Maker: a line drawn by hand (or traced from a picture) becomes a Shape.

The line is evened out, joined to a lap, freed of crossings and smoothed. Its direction along the way is then split into stretches that turn evenly (straights and bends) with as few of them as describe it well; where two straights meet lies a corner point. Shape.Fit makes the result buildable. When that fails the line is smoothed further and tried again, so every line that is long enough becomes a road.

- [`Gt5Stroke.Road(IList<double[]> drawn, bool closed, double width, double detail)`](../../coursemaker/Stroke.cs#L15): detail: 1 = as drawn; more = simpler, rounder. Null only for a line too short to mean anything.
- [`Gt5Stroke.Even(IList<double[]> d, out double[] x, out double[] y)`](../../coursemaker/Stroke.cs#L46)
- [`Gt5Stroke.Length(double[] x, double[] y, bool closed)`](../../coursemaker/Stroke.cs#L60)
- [`Gt5Stroke.Resample(ref double[] x, ref double[] y, bool closed, int count)`](../../coursemaker/Stroke.cs#L69): Evenly spaced points. count 0: about one every 8 m, 160 to 900.
- [`Gt5Stroke.Join(ref double[] x, ref double[] y)`](../../coursemaker/Stroke.cs#L92): Most hands draw past the start or stop short of it: the lap is cut where its two ends come closest.
- [`Gt5Stroke.Uncross(ref double[] x, ref double[] y, bool closed)`](../../coursemaker/Stroke.cs#L122): Where the line crosses itself the way between the two crossing points is driven the other way round: the same line, touching there instead of crossing. Each one makes the line shorter, so this ends.
- [`Gt5Stroke.Smooth(double[] x, double[] y, bool closed, double sigma)`](../../coursemaker/Stroke.cs#L148)
- [`Gt5Stroke.Grow(double[] x, double[] y)`](../../coursemaker/Stroke.cs#L175): A small drawing has no room for the start straight without losing its shape: it is made bigger, about its middle.
- [`Gt5Stroke.Flattest(double[] x, double[] y, double want, out int at, out double lift)`](../../coursemaker/Stroke.cs#L193): Where the lap is nearest to a straight of that length: how far off it is, where it begins, and the way to its middle line.
- [`Gt5Stroke.Flatten(double[] x, double[] y)`](../../coursemaker/Stroke.cs#L215): The start and pits need a long straight: the stretch of the lap that is nearly one already becomes one.
- [`Gt5Stroke.Gather(Shape s)`](../../coursemaker/Stroke.cs#L244): Corner points closer together than the tightest bends allow are one bend that was drawn too small: a single corner takes their place, or the two of a hairpin.
- [`Gt5Stroke.Corners(double[] x, double[] y, bool closed, double price)`](../../coursemaker/Stroke.cs#L301): The line in stretches of even turning, and from them the corner points. price: what one more stretch must save.
- [`Gt5Stroke.IsStraight(Run r, double ds)`](../../coursemaker/Stroke.cs#L397)
- [`Gt5Stroke.At(double[] x, double[] y, int i, double head, double r)`](../../coursemaker/Stroke.cs#L398)
- [`Gt5Stroke.Meet(Shape s, double[] a, double[] b)`](../../coursemaker/Stroke.cs#L401): The corner point where two of the lines meet. Lines that hardly differ make none.
- [`Gt5Stroke.Line(int a, int b, double[] s1, double[] su, double[] suu, double[] st, double[] stt, ...)`](../../coursemaker/Stroke.cs#L418)
- [`Gt5Stroke.Bend(double[] x, double[] y, int i, int n)`](../../coursemaker/Stroke.cs#L426)
- [`Gt5Stroke.Turn(ref double[] v, int by)`](../../coursemaker/Stroke.cs#L431)
- [`Gt5Stroke.Settle(Shape s, double[] x, double[] y)`](../../coursemaker/Stroke.cs#L434): The corner points move until the road lies on the line as well as it can.
- [`Gt5Stroke.StartHere(Shape s)`](../../coursemaker/Stroke.cs#L469): The start wants the longest straight there is. When none is long enough, the corners along the flattest way go.

## Theme.cs

[coursemaker/Theme.cs](../../coursemaker/Theme.cs), 96 lines

GT5 Course Maker: the game's sceneries as the 3D view draws them. The game builds its country from its own files; these are looks made to resemble it (colours, trees, hills, what stands beside the road), one per scenery of the game.

- [`Gt5Plant.Plant(string n, double h, double trunk, double w, int shape, int leaf, int cards, double size, ...)`](../../coursemaker/Theme.cs#L13)
- [`Gt5Theme.Within(int minutes)`](../../coursemaker/Theme.cs#L44)
- [`Gt5Theme.Rgb(uint c)`](../../coursemaker/Theme.cs#L47)
- [`Gt5Theme.Lin(double v)`](../../coursemaker/Theme.cs#L48)
- [`Gt5Theme.Usable(string code)`](../../coursemaker/Theme.cs#L77): The ones a track can be made in: those whose building units are known. The scenery of that name, or the first one where tracks can't be built there yet.
- [`Gt5Theme.Find(string code)`](../../coursemaker/Theme.cs#L79)
- [`Gt5Theme.ByTemplate(ulong code)`](../../coursemaker/Theme.cs#L86): The nearest look for a scenery of the game.

## Tracer.cs

[coursemaker/Tracer.cs](../../coursemaker/Tracer.cs), 239 lines

GT5 Course Maker: finds the track in a picture of a map: a screenshot, a photo of a sheet, a sketch. Several ways to tell the line from the rest are tried (darker or lighter than around it, each of the picture's main colours, the most colourful); of each, the large connected shapes are thinned to a line, and the line that looks most like a track wins: long, even in width, back at its start.

- [`Gt5Tracer.Trace(byte[] px, int w, int h, int cx, int cy)`](../../coursemaker/Tracer.cs#L15): px: B G R A. cx, cy: the player pointed at the road there, or -1. Dots of the picture, y down.
- [`Gt5Tracer.Middle(Found f, int w, int h)`](../../coursemaker/Tracer.cs#L44): The line drawn to the middle of what it follows: of a grainy road the thinned line cuts corners.
- [`Gt5Tracer.Ridge(float[] y, float[] u, float[] v, int w, int h, Found f)`](../../coursemaker/Tracer.cs#L60): A line differs from both its sides in the same way; the edge of a sheet or of a wood lies between its two sides.
- [`Gt5Tracer.Share(bool[] mask, int w, int h, Found f)`](../../coursemaker/Tracer.cs#L70): How much of what is drawn along the line belongs to it: beside one edge of a road the other edge is left over.
- [`Gt5Tracer.Blur(float[] a, int w, int h)`](../../coursemaker/Tracer.cs#L76)
- [`Gt5Tracer.Mean(float[] a, int w, int h, int r)`](../../coursemaker/Tracer.cs#L80)
- [`Gt5Tracer.Otsu(float[] a)`](../../coursemaker/Tracer.cs#L85)
- [`Gt5Tracer.Over(float[] a, double t)`](../../coursemaker/Tracer.cs#L89)
- [`Gt5Tracer.Back(float[] y, float[] u, float[] v, int w, int h)`](../../coursemaker/Tracer.cs#L91): How far each dot is from the background: the colour most dots near the picture's edge have.
- [`Gt5Tracer.Clusters(float[] y, float[] u, float[] v, int w, int h, List<KeyValuePair<string, bool[]>> masks)`](../../coursemaker/Tracer.cs#L97): The picture's main colours, one mask each.
- [`Gt5Tracer.Dist(double[] c, double y, double u, double v)`](../../coursemaker/Tracer.cs#L104)
- [`Gt5Tracer.Near(double[][] c, double y, double u, double v)`](../../coursemaker/Tracer.cs#L105)
- [`Gt5Tracer.Depth(bool[] m, int w, int h, bool set)`](../../coursemaker/Tracer.cs#L108): How far each dot is from one that isn't set (3-4 chamfer, in dots).
- [`Gt5Tracer.Look(bool[] mask, int w, int h, int close, int cx, int cy, bool share)`](../../coursemaker/Tracer.cs#L116): The best line in the large shapes of a mask.
- [`Gt5Tracer.One(int[] label, int[] p, int W, int H, double size)`](../../coursemaker/Tracer.cs#L132)
- [`Gt5Tracer.Tips(List<int> line, bool[] thin, float[] depth, int w, double most)`](../../coursemaker/Tracer.cs#L144): A hairpin so tight that its two sides are one blob is a dead end in the thinned lines, wider than the road: the road goes there and back.
- [`Gt5Tracer.Fill(int[] label, int[] p, int W, int w, int h)`](../../coursemaker/Tracer.cs#L153)
- [`Gt5Tracer.Holes(bool[] m, int w, int h, int least)`](../../coursemaker/Tracer.cs#L155): Small holes (dashes down the middle, specks) are filled, or the thin line would run round each.
- [`Gt5Tracer.Thin(bool[] m, int w, int h)`](../../coursemaker/Tracer.cs#L160): Zhang and Suen's thinning, on the dots that are left only.
- [`Gt5Tracer.Net.Net(bool[] map, int W, int H, double shortest)`](../../coursemaker/Tracer.cs#L180)
- [`Gt5Tracer.Net.Around(int i)`](../../coursemaker/Tracer.cs#L181)
- [`Gt5Tracer.Net.Best(out bool closed)`](../../coursemaker/Tracer.cs#L182)
- [`Gt5Tracer.Net.Prune()`](../../coursemaker/Tracer.cs#L188)
- [`Gt5Tracer.Net.Corner(int[] a)`](../../coursemaker/Tracer.cs#L189): its two neighbours touch each other: no way goes through it
- [`Gt5Tracer.Net.Longest()`](../../coursemaker/Tracer.cs#L191): The two dots farthest apart along the lines.
- [`Gt5Tracer.Net.Far(int s, out int[] from)`](../../coursemaker/Tracer.cs#L195)
- [`Gt5Tracer.Net.Split()`](../../coursemaker/Tracer.cs#L198)
- [`Gt5Tracer.Net.Contract()`](../../coursemaker/Tracer.cs#L208): Two crossings that lie closer together than the road is wide are one: thinning makes two of a slanting crossing.
- [`Gt5Tracer.Net.Apart(int a, int b)`](../../coursemaker/Tracer.cs#L213): How large the two crossings would be as one.
- [`Gt5Tracer.Net.Toward(Way y, bool atA)`](../../coursemaker/Tracer.cs#L214)
- [`Gt5Tracer.Net.Mid(int c, int k)`](../../coursemaker/Tracer.cs#L215)
- [`Gt5Tracer.Net.Round()`](../../coursemaker/Tracer.cs#L217): The way round that goes straight on at every crossing (a track that crosses itself, a pit lane beside it), or the longest without a crossing twice.
- [`Gt5Tracer.Net.Deeper(List<int> path, HashSet<int> on, int at, int home, double len, ref double top, ...)`](../../coursemaker/Tracer.cs#L231)
- [`Gt5Tracer.Net.Join(List<int> path)`](../../coursemaker/Tracer.cs#L235)

## Units.cs

[coursemaker/Units.cs](../../coursemaker/Units.cs), 152 lines

GT5 Course Maker: the building units of the game's sceneries. A track's zones say which unit stands where along the road, by its number in the scenery's own list. The game takes the number as it is: one the scenery doesn't have never finishes loading. So each scenery has its list here, as the game keeps it: role/length/line per number, in metres, line = from the unit's beginning to the line it belongs to. ^ = stands on the others (stands, houses, trees) instead of between them, \~ = the game's own maker never lays it; read from roads that maker made.

- [`Gt5Draw.Draw(Unit[] units, string text, bool part)`](../../coursemaker/Units.cs#L31)
- [`Gt5Draw.By(double dice)`](../../coursemaker/Units.cs#L41)
- [`Gt5Units.Row(uint place, bool whole, string kinds, bool zero = false)`](../../coursemaker/Units.cs#L68): What stands on the others, as the game's own maker lays it: read from 24 roads of its own in each scenery. Liege has nothing. whole: from the road's first metre to its last; zero: from the first metre on a one-way road
- [`Gt5Units.Bend(uint place, double widest, double chance, string right, string left, double after, ...)`](../../coursemaker/Units.cs#L69)
- [`Gt5Units.Sight(uint place, double chance, string kinds)`](../../coursemaker/Units.cs#L74)
- [`Gt5Units.On(ulong place)`](../../coursemaker/Units.cs#L88)
- [`Gt5Units.Of(ulong place)`](../../coursemaker/Units.cs#L91): The scenery's units; null for one whose list isn't known.
- [`Gt5Units.Read(string text)`](../../coursemaker/Units.cs#L101)
- [`Gt5Units.With(ulong place, int role)`](../../coursemaker/Units.cs#L113)
- [`Gt5Units.Can(ulong place, bool loop)`](../../coursemaker/Units.cs#L114)
- [`Gt5Units.Start(ulong place, bool loop)`](../../coursemaker/Units.cs#L116): The unit the start line belongs to.
- [`Gt5Units.Role(ulong place, uint kind)`](../../coursemaker/Units.cs#L117)
- [`Gt5Units.Above(ulong place, uint kind)`](../../coursemaker/Units.cs#L120): Units that stand on top of the others instead of between them.
- [`Gt5Units.Marked(ulong place)`](../../coursemaker/Units.cs#L121): whether it is known which stand on others
- [`Gt5Units.Finish(ulong place, double length, double from)`](../../coursemaker/Units.cs#L124): Where the last unit of a one-way road of that length begins; from: the end of its first. On a short road it gets shorter, so most of the road lies before the finish.
- [`Gt5Units.Run(StoredRoad r)`](../../coursemaker/Units.cs#L130): Which zones follow one another from the road's beginning to its end, the others lie on them. The game writes the first kind first.
- [`Gt5Units.Fit(StoredRoad r)`](../../coursemaker/Units.cs#L139): Whether the game can build the road: only units the scenery has, and those a start needs, each once and at its end.

## View3D.cs

[coursemaker/View3D.cs](../../coursemaker/View3D.cs), 377 lines

GT5 Course Maker: draws a World (World.cs) with OpenGL into a buffer and hands the finished picture over as plain dots. It runs on a thread of its own, so the window never waits for the graphics card; the picture mode uses the same way, which is why it can show the 3D view without a window.

- [`Gt5Eye.Copy()`](../../coursemaker/View3D.cs#L13)
- [`Gt5Eye.Way(out double x, out double y, out double z)`](../../coursemaker/View3D.cs#L14)
- [`Gt5Eye.Look(double x, double y, double z)`](../../coursemaker/View3D.cs#L15)
- [`Gt5View3D.Get()`](../../coursemaker/View3D.cs#L31)
- [`Gt5View3D.Run()`](../../coursemaker/View3D.cs#L33)
- [`Gt5View3D.Wait()`](../../coursemaker/View3D.cs#L34)
- [`Gt5View3D.Post(Frame f)`](../../coursemaker/View3D.cs#L37): The newest wish is drawn; older ones not begun yet are dropped.
- [`Gt5View3D.Now(Frame f)`](../../coursemaker/View3D.cs#L38): draws and waits (picture mode, thumbnails)
- [`Gt5View3D.Close()`](../../coursemaker/View3D.cs#L47)
- [`Gt5View3D.Loop()`](../../coursemaker/View3D.cs#L49)
- [`Gt5View3D.U(int p, string n)`](../../coursemaker/View3D.cs#L75)
- [`Gt5View3D.F(int p, string n, double v)`](../../coursemaker/View3D.cs#L76)
- [`Gt5View3D.V3(int p, string n, double x, double y, double z)`](../../coursemaker/View3D.cs#L77)
- [`Gt5View3D.V3(int p, string n, float[] c)`](../../coursemaker/View3D.cs#L78)
- [`Gt5View3D.Setup()`](../../coursemaker/View3D.cs#L80)
- [`Gt5View3D.Filter(int t, bool mip, int aniso, bool repeat)`](../../coursemaker/View3D.cs#L97)
- [`Gt5View3D.Upload(Shape3 s, Mesh m, int usage)`](../../coursemaker/View3D.cs#L104)
- [`Gt5View3D.At(int i, int n, int stride, int off)`](../../coursemaker/View3D.cs#L112)
- [`Gt5View3D.Instances(int vao, int vb)`](../../coursemaker/View3D.cs#L113)
- [`Gt5View3D.Show(World w)`](../../coursemaker/View3D.cs#L115)
- [`Gt5View3D.MakeKinds(Theme t)`](../../coursemaker/View3D.cs#L134): The theme's trees, and a picture of each for those far away.
- [`Gt5View3D.Bind(int unit, int target, int tex)`](../../coursemaker/View3D.cs#L165)
- [`Gt5View3D.Size(int w, int h, double scale)`](../../coursemaker/View3D.cs#L167)
- [`Gt5View3D.Target(int fb, int tex, int w, int h)`](../../coursemaker/View3D.cs#L184)
- [`Gt5View3D.Mix(double[] a, double[] b, double f)`](../../coursemaker/View3D.cs#L192)
- [`Gt5View3D.Times(double[] a, double f)`](../../coursemaker/View3D.cs#L193)
- [`Gt5View3D.Lum(double[] c)`](../../coursemaker/View3D.cs#L194)
- [`Gt5View3D.Soft(double a, double b, double v)`](../../coursemaker/View3D.cs#L195)
- [`Gt5View3D.Along(double[] at, double[] v, double x)`](../../coursemaker/View3D.cs#L200)
- [`Gt5View3D.SunAt(Theme t, double hour, out double x, out double y, out double z)`](../../coursemaker/View3D.cs#L201)
- [`Gt5View3D.Weather(Theme t, double minutes, int weather)`](../../coursemaker/View3D.cs#L215)
- [`Gt5View3D.Mul(float[] a, float[] b)`](../../coursemaker/View3D.cs#L237)
- [`Gt5View3D.LookAlong(double ex, double ey, double ez, double fx, double fy, double fz, double ux, double uy, ...)`](../../coursemaker/View3D.cs#L243)
- [`Gt5View3D.Place(Eye e, int w, int h, double x, double y, double z, out double px, out double py)`](../../coursemaker/View3D.cs#L250): Where a place appears in a picture of that size; false: behind the eye.
- [`Gt5View3D.Ray(Eye e, int w, int h, double px, double py, out double x, out double y, out double z)`](../../coursemaker/View3D.cs#L257): The way from the eye through a dot of the picture.
- [`Gt5View3D.Draw(Frame f)`](../../coursemaker/View3D.cs#L264)
- [`Gt5View3D.Mesh3(Shape3 s)`](../../coursemaker/View3D.cs#L344)
- [`Gt5View3D.Sort(World w, Eye e, double fx, double fy, double fz, double half, double full, double dark)`](../../coursemaker/View3D.cs#L346)
- [`Gt5View3D.Put(float[] a, int i, Tree t)`](../../coursemaker/View3D.cs#L361)
- [`Gt5View3D.Invert(float[] m)`](../../coursemaker/View3D.cs#L363)

## World.cs

[coursemaker/World.cs](../../coursemaker/World.cs), 829 lines

GT5 Course Maker: the country around a road, as triangles for the 3D view (View3D.cs draws them).

The road is taken from the very rows the game gets, so what is seen here is what is driven there. The land follows the road: level beside it, on to hills of its own further off. Along the road stand what the game puts there: rails, the start gantry, pits, bales or tyres outside sharp bends, boards, trees.

World metres are the game's: x, y up, z.

- [`Gt5Mesh.Add(double x, double y, double z, double nx, double ny, double nz, double a, double b, ...)`](../../coursemaker/World.cs#L18)
- [`Gt5Mesh.Tri(int a, int b, int c)`](../../coursemaker/World.cs#L23)
- [`Gt5Mesh.Quad(int a, int b, int c, int d)`](../../coursemaker/World.cs#L24)
- [`Gt5World.Build(StoredRoad road, Theme t, uint seed, string title, bool all)`](../../coursemaker/World.cs#L46): all = false: while the road is being pulled; the trees are the ones of the world before, where they aren't in the way.
- [`Gt5World.Build(StoredRoad road, Theme t, uint seed, string title, bool all, World before)`](../../coursemaker/World.cs#L47)
- [`Gt5World.Rows()`](../../coursemaker/World.cs#L59)
- [`Gt5World.Hyp(double a, double b)`](../../coursemaker/World.cs#L86)
- [`Gt5World.Before(int i)`](../../coursemaker/World.cs#L87)
- [`Gt5World.After(int i)`](../../coursemaker/World.cs#L88)
- [`Gt5World.Side(int i, double o, out double x, out double y, out double z)`](../../coursemaker/World.cs#L90): A place beside the road at row i: o metres to the left of the centre (right: below 0), on the road's own slope.
- [`Gt5World.RowAt(double s)`](../../coursemaker/World.cs#L98)
- [`Gt5World.Off(double s)`](../../coursemaker/World.cs#L99): a one-way road has nothing before its start and past its end
- [`Gt5World.Wrap(double s)`](../../coursemaker/World.cs#L100)
- [`Gt5World.On(double s, double o, out double x, out double y, out double z, out double dx, ...)`](../../coursemaker/World.cs#L103): A place on the road for the camera or a car: metres along, metres to the left.
- [`Gt5World.HalfWidth(double s)`](../../coursemaker/World.cs#L112)
- [`Gt5World.Noise(double x, double y, uint seed)`](../../coursemaker/World.cs#L115)
- [`Gt5World.Hash(int x, int y, uint s)`](../../coursemaker/World.cs#L122)
- [`Gt5World.Own(double x, double z)`](../../coursemaker/World.cs#L127): the hills the country has without a road
- [`Gt5World.Smooth(double a, double b, double v)`](../../coursemaker/World.cs#L139)
- [`Gt5World.Ground2(bool all)`](../../coursemaker/World.cs#L143)
- [`Gt5World.SeaSide(double x, double z)`](../../coursemaker/World.cs#L207)
- [`Gt5World.Height(double x, double z)`](../../coursemaker/World.cs#L209)
- [`Gt5World.Near(double x, double z)`](../../coursemaker/World.cs#L216)
- [`Gt5World.Woods(double x, double z)`](../../coursemaker/World.cs#L223)
- [`Gt5World.Woods(Theme t, uint seed, double x, double z)`](../../coursemaker/World.cs#L224): how much of a wood a place is, 0..1
- [`Gt5World.FarLand()`](../../coursemaker/World.cs#L231): The hills on the horizon.
- [`Gt5World.Lines(double from, double step, int count, double a, double b)`](../../coursemaker/World.cs#L267)
- [`Gt5World.RoadMesh()`](../../coursemaker/World.cs#L275)
- [`Gt5World.Mix(double a, double b, double f)`](../../coursemaker/World.cs#L312)
- [`Gt5World.DrivenLine()`](../../coursemaker/World.cs#L315): Where most drive, -1 (right edge) .. 1 (left edge): wide before and after a bend, inside in its middle.
- [`Gt5World.Dist(int late, int early, int m)`](../../coursemaker/World.cs#L335)
- [`Gt5World.KerbSides(double[] l, double[] r)`](../../coursemaker/World.cs#L338): Kerbs: inside each bend from a little before to a little after, outside where it opens.
- [`Gt5World.Face(double[] a, double[] b, double[] c, double[] d, float[] col, double mat)`](../../coursemaker/World.cs#L358)
- [`Gt5World.Board(double[] a, double[] b, double[] c, double[] d, int which, double u1)`](../../coursemaker/World.cs#L368): a lower left ... d upper left, as read from the front
- [`Gt5World.Box(double x, double y, double z, double ax, double az, double hl, double hw, double h, ...)`](../../coursemaker/World.cs#L377): A box: middle of its foot, half sizes along (ax, az) and across, its height.
- [`Gt5World.Beam(double[] a, double[] b, double r, float[] col, double mat)`](../../coursemaker/World.cs#L384): a square bar from a to b
- [`Gt5World.Start()`](../../coursemaker/World.cs#L397): The start: gantry over the line, pits on the right, a stand on the left, a low wall between road and pits.
- [`Gt5World.Gantry(int i, bool lights)`](../../coursemaker/World.cs#L405)
- [`Gt5World.Pits(int i)`](../../coursemaker/World.cs#L439)
- [`Gt5World.Tents()`](../../coursemaker/World.cs#L487): Mount Aso and Alaska: no pits, but a wall of printed cloth along the road, and tents behind it.
- [`Gt5World.Crowds()`](../../coursemaker/World.cs#L504): Groups of spectators behind the fence, a wall of printed cloth in front of some of them.
- [`Gt5World.Lamps()`](../../coursemaker/World.cs#L522): Tall lamps on both sides of the start, and people behind the rail.
- [`Gt5World.Station()`](../../coursemaker/World.cs#L539): The filling station beside Toscana's start: a striped roof on pillars, pumps, a stone house behind it.
- [`Gt5World.At(int i, double o)`](../../coursemaker/World.cs#L557)
- [`Gt5World.Up(double[] a, double h)`](../../coursemaker/World.cs#L558)
- [`Gt5World.Near2(double x, double z, int not)`](../../coursemaker/World.cs#L560): How near another part of the road is, metres to its centre.
- [`Gt5World.Wall(int a, int b, double oa, double ob, double h, double thick, float[] col)`](../../coursemaker/World.cs#L566)
- [`Gt5World.Person(double x, double y, double z, double fx, double fz, int seed, double sitting)`](../../coursemaker/World.cs#L571)
- [`Gt5World.Rails(bool all)`](../../coursemaker/World.cs#L587): What stands along the road: a steel rail outside bends, along the start and on stretches in between (Toscana, Liege); a wooden fence (Mount Aso); a net on thin posts (Alaska)
- [`Gt5World.Need(int i, int side)`](../../coursemaker/World.cs#L640): the outside of a bend, some way before and after too
- [`Gt5World.Rail(int a, int b, int side, double up, float[] col)`](../../coursemaker/World.cs#L647)
- [`Gt5World.Bends()`](../../coursemaker/World.cs#L667): Sharp bends: bales or tyres outside, arrows, boards counting down to them. And boards along the straights.
- [`Gt5World.Houses()`](../../coursemaker/World.cs#L724)
- [`Gt5World.House(double x, double z, double ax, double az, double l, double w, double h, float[] wall, ...)`](../../coursemaker/World.cs#L745)
- [`Gt5World.Wood()`](../../coursemaker/World.cs#L767)
- [`Gt5World.Built(double x, double z)`](../../coursemaker/World.cs#L801)
- [`Gt5World.Grass()`](../../coursemaker/World.cs#L803)

## Worlds.cs

[coursemaker/Worlds.cs](../../coursemaker/Worlds.cs), 58 lines

GT5 Course Maker: builds the 3D world of the newest road on a thread of its own. While the road is being pulled the newest wish wins and only the road and the land are made anew; when it rests, all of it.

- [`Gt5Worlds.Want(StoredRoad r, Theme t, uint seed, string title, bool all)`](../../coursemaker/Worlds.cs#L17)
- [`Gt5Worlds.Make(StoredRoad r, Theme t, uint seed, string title)`](../../coursemaker/Worlds.cs#L26)
- [`Gt5Worlds.Close()`](../../coursemaker/Worlds.cs#L27)
- [`Gt5Worlds.Loop()`](../../coursemaker/Worlds.cs#L29)
- [`Gt5Pace.Pace(World w)`](../../coursemaker/Worlds.cs#L44)
- [`Gt5Pace.At(double s)`](../../coursemaker/Worlds.cs#L55)

## build-coursemaker.ps1

[coursemaker/build-coursemaker.ps1](../../coursemaker/build-coursemaker.ps1), 63 lines

Builds GT5CourseMaker.exe (the track editor) in the install folder, with the C\# compiler that comes with Windows (.NET Framework 4): nothing is downloaded. The launcher's build script builds it too; it can also be run by itself: powershell -ExecutionPolicy Bypass -File coursemaker\\build-coursemaker.ps1 \[-Out \<exe path\>\]
