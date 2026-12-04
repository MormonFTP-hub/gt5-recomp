// GT5 Course Maker: the main window. Menus, toolbar and status bar; settings on the left, sections on the
// right, the map in the middle with the road tools above it and the numbers and the elevation profile under it.
// Every change goes through Edit, which keeps the track before it for Undo (without limit) and redraws.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace Gt5CourseMaker
{
    partial class MainForm : Form, IEditor
    {
        TrackProject project;
        TrackGeometry geo;
        int selected = 0;
        string filePath;
        string savedKey; StoredRoad savedRoad;
        readonly Stack<Snap> undo = new Stack<Snap>(), redo = new Stack<Snap>();
        string lastKey; DateTime lastEdit;
        int issueAt = -1;
        // A drag on the road: the road as it was when the button went down, so the whole drag is one undo step.
        int dragId; StoredRoad pullBase, liftBase; bool smoothing, dragging;

        readonly TrackCanvas canvas;
        readonly OptionsBar options;
        readonly ProfileStrip profile;
        readonly StatsBar stats;
        readonly SettingsPanel settings;
        readonly SectionsPanel sections;
        readonly ToolTip tip = new ToolTip { InitialDelay = 500, ReshowDelay = 200, AutoPopDelay = 12000 };
        readonly MenuStrip menu;
        readonly ToolStrip tools;
        readonly StatusStrip status;
        readonly ToolStripStatusLabel stMsg, stCursor, stZoom, stMode;
        ToolStripMenuItem miUndo, miRedo, miRecent, miAddSec, miDupSec, miRemoveSec, miUpSec, miDownSec, miMakeRoad, miDropRoad, miSeed;
        ToolStripButton tbAddSec, tbSeed;
        ToolStripMenuItem miGrid, miCorners, miSecLabels, miArrows, miChecks, miProfile;
        ToolStripButton tbUndo, tbRedo;
        readonly Panel bottom;
        readonly AppSettings prefs;

        class Snap { public TrackProject P; public string Label; public int Sel; }

        public MainForm(string open)
        {
            prefs = Program.Screenshot ? new AppSettings(null) : AppSettings.Load();
            Text = S.Get("app.name");
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(9f);
            MinimumSize = new Size(1100, 700);
            var ic = Look.AppIcon(); if (ic != null) Icon = ic;
            KeyPreview = true;

            // The middle first: docking lays out the last added control first.
            var centre = new Panel { Dock = DockStyle.Fill, BackColor = Look.Canvas };
            canvas = new TrackCanvas { Dock = DockStyle.Fill };
            options = new OptionsBar(this, tip) { Dock = DockStyle.Top };
            centre.Controls.Add(canvas); centre.Controls.Add(options);
            Controls.Add(centre);
            bottom = new Panel { Dock = DockStyle.Bottom, Height = 66 + 140, BackColor = Look.Panel };
            profile = new ProfileStrip { Dock = DockStyle.Fill };
            stats = new StatsBar { Dock = DockStyle.Top };
            bottom.Controls.Add(profile); bottom.Controls.Add(stats);
            Controls.Add(bottom);
            Controls.Add(new Panel { Dock = DockStyle.Left, Width = 1, BackColor = Look.Line });
            settings = new SettingsPanel(this, tip) { Dock = DockStyle.Left };
            Controls.Add(settings);
            Controls.Add(new Panel { Dock = DockStyle.Right, Width = 1, BackColor = Look.Line });
            var secMenu = SectionMenu();
            sections = new SectionsPanel(this, tip, secMenu) { Dock = DockStyle.Right };
            Controls.Add(sections);

            status = new StatusStrip { Renderer = new DarkRenderer(), BackColor = Look.Nav, SizingGrip = false, Font = Look.F(8.5f) };
            stMsg = new ToolStripStatusLabel(S.Get("st.ready")) { Spring = true, TextAlign = ContentAlignment.MiddleLeft, ForeColor = Look.Dim };
            stMode = new ToolStripStatusLabel("") { ForeColor = Look.Dim, Padding = new Padding(10, 0, 10, 0) };
            stCursor = new ToolStripStatusLabel("") { ForeColor = Look.Dim, Padding = new Padding(10, 0, 10, 0) };
            stZoom = new ToolStripStatusLabel("") { ForeColor = Look.Dim, Padding = new Padding(10, 0, 4, 0) };
            status.Items.AddRange(new ToolStripItem[] { stMsg, stMode, stCursor, stZoom });
            // A message too long for the bar ends in "..." (DarkRenderer) and shows whole when the pointer rests on it.
            status.ShowItemToolTips = true;
            stMsg.TextChanged += delegate { stMsg.ToolTipText = stMsg.Text; };
            Controls.Add(status);
            tools = BuildToolbar();
            Controls.Add(tools);
            menu = BuildMenu();
            Controls.Add(menu);
            MainMenuStrip = menu;

            canvas.SectionClicked += delegate(int i) { if (i >= 0) SelectedSection = i; };
            canvas.HoverChanged += delegate(double s) { profile.HoverS = s; profile.Invalidate(); };
            canvas.ViewChanged += delegate { ShowView(); };
            canvas.RoadPull += OnPull;
            canvas.RoadSmooth += OnSmooth;
            profile.HoverChanged += delegate(double s) { canvas.HoverS = s; canvas.Invalidate(); };
            profile.SectionClicked += delegate(int i) { SelectedSection = i; };
            profile.RoadLift += OnLift;
            stats.ChecksClicked += delegate { NextIssue(); };
            options.MakeRoad += delegate { MakeRoad(); };
            options.DropRoad += delegate { DropRoad(); };
            options.ToolChanged += delegate { ApplyTool(); };
            double reach;
            if (double.TryParse(prefs.Get("road.reach", ""), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out reach))
                options.Reach.Value = Math.Max(options.Reach.Minimum, Math.Min(options.Reach.Maximum, reach));
            ApplyTool();

            Dpi.Grow(this);   // laid out at 100 %: to the screen's scaling, before the saved window size is put back
            prefs.Apply(this);
            ApplyViewPrefs();
            Shown += delegate { Look.DarkTitle(this); };
            HandleCreated += delegate { Look.DarkTitle(this); };
            FormClosing += OnClosing;

            NewTrack(Program.Screenshot ? 2010u : RandomSeed(), false);
            if (!string.IsNullOrEmpty(open)) Shown += delegate { OpenFile(open); };
            else if (!Program.Screenshot) ShowStart();
            canvas.Resize += delegate { PlaceStart(); };
            stats.ChecksHover += delegate(bool on) { tip.SetToolTip(stats, on ? S.Get("st.checks.tip") : null); };
            HookDrop(this);
        }

        // ---- the start card, and tracks dropped on the window ---------------------------------------------------
        StartCard start;
        void ShowStart()
        {
            if (start != null) { canvas.Controls.Remove(start); start.Dispose(); }   // again from the Help menu: a fresh one, with today's recent list
            start = new StartCard(tip, prefs.Recent(), project == null || project.Road == null);
            Dpi.Grow(start);
            start.OpenGame += delegate { OpenFromGame(); };
            start.NewCircuit += delegate { NewFromCircuit(); };
            start.StartPreview += delegate { HideStart(); };
            start.Dismissed += delegate { HideStart(); };
            start.OpenRecent += delegate(string p) { if (AskSave()) OpenFile(p); };
            canvas.Controls.Add(start);
            HookDrop(start);
            PlaceStart();
            canvas.Dimmed = true; canvas.Invalidate();
        }
        // Hidden, not disposed: it may be in the middle of its own click.
        void HideStart()
        {
            if (start == null || !start.Visible) return;
            start.Visible = false;
            canvas.Dimmed = false; canvas.Invalidate();
        }
        void PlaceStart()
        {
            if (start != null) start.Location = new Point(Math.Max(0, (canvas.Width - start.Width) / 2), Math.Max(8, (canvas.Height - start.Height) / 2 - 10));
        }

        void HookDrop(Control c)
        {
            c.AllowDrop = true;
            c.DragEnter += delegate(object s, DragEventArgs e) { e.Effect = Dropped(e.Data) != null ? DragDropEffects.Copy : DragDropEffects.None; };
            c.DragDrop += delegate(object s, DragEventArgs e)
            {
                string f = Dropped(e.Data);
                if (f == null) return;
                Activate();
                BeginInvoke(new Action(delegate { if (AskSave()) OpenFile(f); }));   // after the drop, so Explorer isn't kept waiting
            };
            foreach (Control k in c.Controls) HookDrop(k);
        }
        // A track file dropped on the window: a .gt5track project, a game track (.pwy) or a shared track (.zip).
        static string Dropped(IDataObject d)
        {
            try
            {
                if (d == null || !d.GetDataPresent(DataFormats.FileDrop)) return null;
                var files = d.GetData(DataFormats.FileDrop) as string[];
                if (files == null || files.Length == 0) return null;
                string ext = Path.GetExtension(files[0]).ToLowerInvariant();
                return ext == ".gt5track" || ext == ".pwy" || ext == ".zip" ? files[0] : null;
            }
            catch { return null; }
        }

        // ---- IEditor ----------------------------------------------------------------------------------------
        public TrackProject Project { get { return project; } }
        public TrackGeometry Geometry { get { return geo; } }
        public int SelectedSection
        {
            get { return selected; }
            set
            {
                int v = project == null ? -1 : Math.Max(-1, Math.Min(project.Sections.Count - 1, value));
                if (v == selected && sections.List.Selected == v) return;
                selected = v;
                canvas.Selected = v; profile.Selected = v;
                canvas.Invalidate(); profile.Invalidate();
                sections.Load(project, geo, v);
                UpdateCommands();
            }
        }

        public void Edit(string label, string key, Action<TrackProject> change)
        {
            var before = project.Clone();
            string k0 = project.Key(); var r0 = project.Road;
            change(project);
            if (project.Key() == k0 && ReferenceEquals(project.Road, r0)) return;
            HideStart();
            // Typing and dragging a slider make one undo step, and so does a whole drag on the road.
            bool merge = key != null && key == lastKey && (key.StartsWith("drag:") || (DateTime.Now - lastEdit).TotalMilliseconds < 1500);
            if (!merge) { undo.Push(new Snap { P = before, Label = label, Sel = selected }); redo.Clear(); }
            lastKey = key; lastEdit = DateTime.Now;
            bool refit = false;
            Rebuild(ref refit);
            RefreshAll(refit && !dragging);
        }

        void Rebuild(ref bool refit)
        {
            var old = geo;
            geo = Generator.Build(project);
            // Refit when the track has grown out of the view or changed its whole shape.
            if (old == null) refit = true;
            else
            {
                double ow = old.MaxX - old.MinX, nw = geo.MaxX - geo.MinX, oh = old.MaxY - old.MinY, nh = geo.MaxY - geo.MinY;
                if (Math.Abs(nw - ow) > 0.35 * ow || Math.Abs(nh - oh) > 0.35 * oh) refit = true;
            }
            issueAt = -1;
        }

        bool profileTip;
        void RefreshAll(bool refit)
        {
            if (selected >= project.Sections.Count) selected = project.Sections.Count - 1;
            bool road = project.Road != null;
            canvas.Project = project; canvas.Geo = geo; canvas.Selected = selected;
            if (road != profileTip) { profileTip = road; tip.SetToolTip(profile, road ? S.Get("pf.tip") : null); }
            canvas.RoadEditable = road; profile.RoadEditable = road;
            if (!road) pitNote = false;
            canvas.Badge = ""; canvas.BadgeText = road ? S.Get(pitNote ? "cv.pitnote" : "cv.badgetext.road") : "";
            canvas.TrackChanged(refit);
            profile.Geo = geo; profile.Road = project.Road; profile.Selected = selected; profile.Invalidate();
            stats.Geo = geo; stats.Invalidate();
            settings.Load(project, geo);
            options.Load(project);
            sections.Load(project, geo, selected);
            UpdateTitle(); UpdateCommands(); ShowView();
            stMode.Text = road ? string.Format(S.Get("st.mode.road"), S.Get(project.Circuit ? "set.circuit" : "set.p2p.exp"), geo != null ? Units.Km(geo.Stats.Length) : "")
                               : string.Format(S.Get("st.mode"), Scenery.Find(project.Theme).Name, S.Get(project.Circuit ? "set.circuit" : "set.p2p.exp"));
        }

        // ---- the road ---------------------------------------------------------------------------------------
        void ApplyTool()
        {
            canvas.Tool = options.Tool.Selected == 1 ? RoadTool.Smooth : RoadTool.Pull;
            canvas.Reach = profile.Reach = options.Reach.Value;
            prefs.Set("road.reach", options.Reach.Value.ToString(System.Globalization.CultureInfo.InvariantCulture));
            canvas.Invalidate(); profile.Invalidate();
        }

        // The game's trackside objects near the start (pit buildings, tents, the gantry) stay where they were when
        // the road moves: a calm note when an edit reaches within a few hundred metres of the start or finish.
        bool pitNote;
        const double PitMetres = 300;
        void CheckPit(StoredRoad r, int row, double reach)
        {
            if (pitNote || r == null || r.N < 2) return;
            var c = r.Cumulative();
            double s = c[Math.Max(0, Math.Min(r.N - 1, row))], L = c[r.N - 1];
            foreach (double m in new double[] { r.StartDistance, r.GoalDistance })
            {
                double d = Math.Abs(s - m);
                if (r.Closed) d = Math.Min(d, L - d);
                if (d < reach + PitMetres) { pitNote = true; return; }
            }
        }

        // On the start/finish stretch nothing moves (RoadEdit.Locked): a plain word in the status bar instead.
        bool OnLocked(StoredRoad r, int row, double reach, bool done)
        {
            if (RoadEdit.ReachAt(r, row, reach) > 0) return false;
            if (done) EndDrag();
            stMsg.Text = S.Get("st.locked");
            return true;
        }

        void OnPull(int row, double dx, double dy, bool done)
        {
            if (project.Road == null) return;
            if (OnLocked(pullBase ?? project.Road, row, canvas.Reach, done)) return;
            if (pullBase == null) { pullBase = project.Road; dragId++; dragging = true; CheckPit(pullBase, row, canvas.Reach); }
            var b = pullBase;
            double reach = canvas.Reach;
            if (Math.Abs(dx) + Math.Abs(dy) > 1e-6)
                Edit(S.Get("undo.pull"), "drag:" + dragId, delegate(TrackProject p) { p.Road = RoadEdit.Pull(b, row, dx, dy, reach); });
            if (done) EndDrag();
        }

        void OnSmooth(int row, bool done)
        {
            if (project.Road == null) return;
            if (done) { EndDrag(); return; }
            if (OnLocked(project.Road, row, canvas.Reach, false)) return;
            if (!smoothing) { smoothing = true; dragging = true; dragId++; CheckPit(project.Road, row, canvas.Reach); }
            double reach = canvas.Reach;
            Edit(S.Get("undo.smooth"), "drag:" + dragId, delegate(TrackProject p) { p.Road = RoadEdit.Smooth(p.Road, row, reach, 0.2); });
        }

        void OnLift(int row, double dz, bool done)
        {
            if (project.Road == null) return;
            if (OnLocked(liftBase ?? project.Road, row, profile.Reach, done)) return;
            if (liftBase == null) { liftBase = project.Road; dragId++; dragging = true; CheckPit(liftBase, row, profile.Reach); }
            var b = liftBase;
            double reach = profile.Reach;
            if (Math.Abs(dz) > 1e-6)
                Edit(S.Get("undo.lift"), "drag:" + dragId, delegate(TrackProject p) { p.Road = RoadEdit.Lift(b, row, dz, reach); });
            if (done) EndDrag();
        }

        void EndDrag()
        {
            pullBase = liftBase = null; smoothing = dragging = false; lastKey = null;
            if (project.Road != null && project.Road.Edited) stMsg.Text = S.Get("st.reshaped");
        }

        void MakeRoad()
        {
            if (project.Road != null || geo == null) return;
            var g = geo;
            Edit(S.Get("undo.makeroad"), null, delegate(TrackProject p) { p.Road = RoadEdit.FromPreview(g, p); });
            canvas.Fit(!Program.Screenshot);     // the note about the road takes the top of the map: fit the road below it
            stMsg.Text = S.Get("st.maderoad");
        }

        void DropRoad()
        {
            if (project.Road == null) return;
            if (!project.Road.FromPreview || project.Road.Edited)
            {
                int a = CalmBox.Ask(this, S.Get("ask.drop.title"), S.Get(project.Road.FromPreview ? "ask.drop.edited" : "ask.drop.game"),
                                    new[] { S.Get("ask.drop.yes"), S.Get("btn.cancel") }, 1, false);
                if (a != 0) return;
            }
            Edit(S.Get("undo.droproad"), null, delegate(TrackProject p) { p.Road = null; });
            canvas.Fit(!Program.Screenshot);
            stMsg.Text = S.Get("st.droproad");
        }

        // ---- menus and toolbar ------------------------------------------------------------------------------
        MenuStrip BuildMenu()
        {
            var m = new MenuStrip { Renderer = new DarkRenderer(), BackColor = Look.Nav, ForeColor = Look.Text, Font = Look.F(9f), Padding = new Padding(4, 3, 0, 3) };
            var file = TopMenu(S.Get("m.file"));
            Item(file, S.Get("m.new"), Keys.Control | Keys.N, delegate { if (AskSave()) NewTrack(RandomSeed(), true); });
            Item(file, S.Get("m.open"), Keys.Control | Keys.O, delegate { OpenDialog(); });
            miRecent = new ToolStripMenuItem(S.Get("m.recent")) { ForeColor = Look.Text };
            file.DropDownItems.Add(miRecent);
            file.DropDownOpening += delegate { FillRecent(); };
            file.DropDownItems.Add(new ToolStripSeparator());
            Item(file, S.Get("m.save"), Keys.Control | Keys.S, delegate { Save(false); });
            Item(file, S.Get("m.saveas"), Keys.Control | Keys.Shift | Keys.S, delegate { Save(true); });
            file.DropDownItems.Add(new ToolStripSeparator());
            Item(file, S.Get("m.opengame"), Keys.Control | Keys.Shift | Keys.O, delegate { OpenFromGame(); });
            Item(file, S.Get("m.savegame"), Keys.Control | Keys.Shift | Keys.G, delegate { SaveToGame(); });
            Item(file, S.Get("m.circuit"), Keys.None, delegate { NewFromCircuit(); });
            file.DropDownItems.Add(new ToolStripSeparator());
            var export = new ToolStripMenuItem(S.Get("m.export")) { ForeColor = Look.Text };
            Item(export, S.Get("m.exportzip"), Keys.None, delegate { ExportZip(); });
            Item(export, S.Get("m.exportpic"), Keys.None, delegate { ExportPicture(); });
            Item(export, S.Get("m.exportthumbs"), Keys.None, delegate { ExportThumbs(); });
            file.DropDownItems.Add(export);
            file.DropDownItems.Add(new ToolStripSeparator());
            var exit = Item(file, S.Get("m.exit"), Keys.None, delegate { Close(); });
            exit.ShortcutKeyDisplayString = "Alt+F4";

            var edit = TopMenu(S.Get("m.edit"));
            miUndo = Item(edit, S.Get("m.undo"), Keys.Control | Keys.Z, delegate { Undo(); });
            miRedo = Item(edit, S.Get("m.redo"), Keys.Control | Keys.Y, delegate { Redo(); });
            edit.DropDownItems.Add(new ToolStripSeparator());
            miAddSec = Item(edit, S.Get("m.addsec"), Keys.Control | Keys.Insert, delegate { sections.AddSection(false); });
            miDupSec = Item(edit, S.Get("m.dupsec"), Keys.Control | Keys.D, delegate { sections.AddSection(true); });
            miRemoveSec = Item(edit, S.Get("m.removesec"), Keys.None, delegate { sections.RemoveSection(); });
            miRemoveSec.ShortcutKeyDisplayString = S.Get("key.del");
            miUpSec = Item(edit, S.Get("m.upsec"), Keys.Alt | Keys.Up, delegate { if (selected > 0) sections.MoveSection(selected, selected - 1); });
            miDownSec = Item(edit, S.Get("m.downsec"), Keys.Alt | Keys.Down, delegate { if (selected >= 0 && selected < project.Sections.Count - 1) sections.MoveSection(selected, selected + 1); });
            edit.DropDownItems.Add(new ToolStripSeparator());
            miSeed = Item(edit, S.Get("m.seed"), Keys.Control | Keys.R, delegate { if (project.Road == null) settings.NewSeed(); });
            edit.DropDownItems.Add(new ToolStripSeparator());
            miMakeRoad = Item(edit, S.Get("m.makeroad"), Keys.Control | Keys.E, delegate { MakeRoad(); });
            miDropRoad = Item(edit, S.Get("m.droproad"), Keys.None, delegate { DropRoad(); });
            Item(edit, S.Get("m.pull"), Keys.Control | Keys.D1, delegate { options.Tool.Selected = 0; options.Tool.Invalidate(); ApplyTool(); });
            Item(edit, S.Get("m.smooth"), Keys.Control | Keys.D2, delegate { options.Tool.Selected = 1; options.Tool.Invalidate(); ApplyTool(); });

            var view = TopMenu(S.Get("m.view"));
            var zin = Item(view, S.Get("m.zoomin"), Keys.Control | Keys.Oemplus, delegate { canvas.ZoomBy(1.5); });
            zin.ShortcutKeyDisplayString = "Ctrl++";
            var zout = Item(view, S.Get("m.zoomout"), Keys.Control | Keys.OemMinus, delegate { canvas.ZoomBy(1 / 1.5); });
            zout.ShortcutKeyDisplayString = "Ctrl+-";
            Item(view, S.Get("m.fit"), Keys.Control | Keys.D0, delegate { canvas.Fit(true); });
            view.DropDownItems.Add(new ToolStripSeparator());
            miGrid = Check(view, S.Get("m.grid"), "grid");
            miCorners = Check(view, S.Get("m.corners"), "corners");
            miSecLabels = Check(view, S.Get("m.seclabels"), "sections");
            miArrows = Check(view, S.Get("m.arrows"), "arrows");
            miChecks = Check(view, S.Get("m.checks"), "checks");
            miProfile = Check(view, S.Get("m.profile"), "profile");

            var help = TopMenu(S.Get("m.help"));
            Item(help, S.Get("start.title"), Keys.None, delegate { ShowStart(); });
            Item(help, S.Get("m.helpitem"), Keys.F1, delegate { using (var h = new HelpBox()) h.ShowDialog(this); });
            help.DropDownItems.Add(new ToolStripSeparator());
            Item(help, S.Get("m.about"), Keys.None, delegate { using (var a = new AboutBox()) a.ShowDialog(this); });

            m.Items.AddRange(new ToolStripItem[] { file, edit, view, help });
            return m;
        }

        static ToolStripMenuItem TopMenu(string t) { return new ToolStripMenuItem(t) { ForeColor = Look.Text }; }
        static ToolStripMenuItem Item(ToolStripMenuItem parent, string text, Keys keys, EventHandler click)
        {
            var it = new ToolStripMenuItem(text) { ShortcutKeys = keys, ForeColor = Look.Text };
            it.Click += click;
            parent.DropDownItems.Add(it);
            return it;
        }
        ToolStripMenuItem Check(ToolStripMenuItem parent, string text, string pref)
        {
            var it = new ToolStripMenuItem(text) { CheckOnClick = true, Checked = prefs.Flag("view." + pref, true), ForeColor = Look.Text };
            it.CheckedChanged += delegate { prefs.Set("view." + pref, it.Checked ? "1" : "0"); ApplyViewPrefs(); };
            parent.DropDownItems.Add(it);
            return it;
        }
        void ApplyViewPrefs()
        {
            canvas.ShowGrid = prefs.Flag("view.grid", true); canvas.ShowCorners = prefs.Flag("view.corners", true);
            canvas.ShowSections = prefs.Flag("view.sections", true); canvas.ShowArrows = prefs.Flag("view.arrows", true);
            canvas.ShowChecks = prefs.Flag("view.checks", true);
            bottom.Height = Dpi.S(prefs.Flag("view.profile", true) ? 66 + 140 : 66);   // runs after Dpi.Grow: screen pixels
            profile.Visible = prefs.Flag("view.profile", true);
            canvas.Invalidate();
        }

        ContextMenuStrip SectionMenu()
        {
            var m = new ContextMenuStrip { Renderer = new DarkRenderer(), Font = Look.F(9f) };
            Action<string, EventHandler> add = delegate(string t, EventHandler h) { var it = new ToolStripMenuItem(t) { ForeColor = Look.Text }; it.Click += h; m.Items.Add(it); };
            add(S.Get("m.addsec"), delegate { sections.AddSection(false); });
            add(S.Get("m.dupsec"), delegate { sections.AddSection(true); });
            add(S.Get("m.removesec"), delegate { sections.RemoveSection(); });
            m.Items.Add(new ToolStripSeparator());
            add(S.Get("m.upsec"), delegate { if (selected > 0) sections.MoveSection(selected, selected - 1); });
            add(S.Get("m.downsec"), delegate { if (selected >= 0 && selected < project.Sections.Count - 1) sections.MoveSection(selected, selected + 1); });
            m.Opening += delegate
            {
                m.Items[0].Enabled = m.Items[1].Enabled = project.Sections.Count < Limits.MaxSections;
                m.Items[2].Enabled = project.Sections.Count > Limits.MinSections;
                m.Items[4].Enabled = selected > 0; m.Items[5].Enabled = selected < project.Sections.Count - 1;
            };
            return m;
        }

        ToolStrip BuildToolbar()
        {
            var t = new ToolStrip { Renderer = new DarkRenderer(), BackColor = Look.Nav, GripStyle = ToolStripGripStyle.Hidden, Padding = new Padding(8, 3, 8, 3),
                                    ImageScalingSize = Dpi.S(new Size(20, 20)), Font = Look.F(9f), AutoSize = false, Height = 40 };
            bool font = Look.Icons(10f) != null;
            Func<string, string, string, EventHandler, ToolStripButton> b = delegate(string glyph, string text, string tipText, EventHandler click)
            {
                var it = new ToolStripButton(font ? "" : text) { ToolTipText = tipText, ForeColor = Look.Text, Padding = new Padding(4, 2, 4, 2), AutoSize = true };
                if (font) { it.Image = Glyphs.Make(glyph, Look.Text, Dpi.S(20)); it.DisplayStyle = ToolStripItemDisplayStyle.Image; }
                it.Click += click;
                t.Items.Add(it);
                return it;
            };
            b(Glyphs.New, S.Get("tb.new"), S.Get("tb.new.tip"), delegate { if (AskSave()) NewTrack(RandomSeed(), true); });
            b(Glyphs.Open, S.Get("tb.open"), S.Get("tb.open.tip"), delegate { OpenDialog(); });
            b(Glyphs.Save, S.Get("tb.save"), S.Get("tb.save.tip"), delegate { Save(false); });
            t.Items.Add(new ToolStripSeparator());
            tbUndo = b(Glyphs.Undo, S.Get("tb.undo"), S.Get("tb.undo.tip"), delegate { Undo(); });
            tbRedo = b(Glyphs.Redo, S.Get("tb.redo"), S.Get("tb.redo.tip"), delegate { Redo(); });
            t.Items.Add(new ToolStripSeparator());
            tbAddSec = b(Glyphs.Add, S.Get("tb.add"), S.Get("tb.add.tip"), delegate { sections.AddSection(false); });
            var dice = tbSeed = new ToolStripButton(S.Get("tb.seed")) { ToolTipText = S.Get("tb.seed.tip"), ForeColor = Look.Text, Image = Glyphs.MakeDie(Look.Text, Dpi.S(20)),
                                                              DisplayStyle = ToolStripItemDisplayStyle.ImageAndText, Padding = new Padding(4, 2, 6, 2) };
            dice.Click += delegate { settings.NewSeed(); };
            t.Items.Add(dice);
            t.Items.Add(new ToolStripSeparator());
            b(Glyphs.ZoomIn, "+", S.Get("tb.zoomin.tip"), delegate { canvas.ZoomBy(1.5); });
            b(Glyphs.ZoomOut, "-", S.Get("tb.zoomout.tip"), delegate { canvas.ZoomBy(1 / 1.5); });
            b(Glyphs.Fit, S.Get("tb.fit"), S.Get("tb.fit.tip"), delegate { canvas.Fit(true); });
            var sg = new ToolStripButton(S.Get("tb.savegame")) { ToolTipText = S.Get("tb.savegame.tip"), ForeColor = Look.Text, Alignment = ToolStripItemAlignment.Right,
                                                                 Padding = new Padding(4, 2, 6, 2) };
            if (font) { sg.Image = Glyphs.Make(Glyphs.Upload, Look.Text, Dpi.S(20)); sg.DisplayStyle = ToolStripItemDisplayStyle.ImageAndText; }
            sg.Click += delegate { SaveToGame(); };
            var og = new ToolStripButton(S.Get("tb.opengame")) { ToolTipText = S.Get("tb.opengame.tip"), ForeColor = Look.Text, Alignment = ToolStripItemAlignment.Right,
                                                                 Padding = new Padding(4, 2, 6, 2) };
            if (font) { og.Image = Glyphs.Make(Glyphs.Game, Look.Text, Dpi.S(20)); og.DisplayStyle = ToolStripItemDisplayStyle.ImageAndText; }
            og.Click += delegate { OpenFromGame(); };
            t.Items.Add(sg); t.Items.Add(og);
            return t;
        }

        void UpdateCommands()
        {
            if (miUndo == null || project == null) return;
            miUndo.Enabled = tbUndo.Enabled = undo.Count > 0;
            miRedo.Enabled = tbRedo.Enabled = redo.Count > 0;
            miUndo.Text = undo.Count > 0 ? string.Format(S.Get("m.undo.what"), undo.Peek().Label) : S.Get("m.undo");
            miRedo.Text = redo.Count > 0 ? string.Format(S.Get("m.redo.what"), redo.Peek().Label) : S.Get("m.redo");
            tbUndo.ToolTipText = miUndo.Text.Replace("&", "") + " (Ctrl+Z)"; tbRedo.ToolTipText = miRedo.Text.Replace("&", "") + " (Ctrl+Y)";
            // A track with its own road keeps the settings stored with it: no section or seed changes.
            bool free = project.Road == null;
            miAddSec.Enabled = tbAddSec.Enabled = free && project.Sections.Count < Limits.MaxSections;
            miDupSec.Enabled = free && selected >= 0 && project.Sections.Count < Limits.MaxSections;
            miRemoveSec.Enabled = free && selected >= 0 && project.Sections.Count > Limits.MinSections;
            miUpSec.Enabled = free && selected > 0;
            miDownSec.Enabled = free && selected >= 0 && selected < project.Sections.Count - 1;
            miSeed.Enabled = tbSeed.Enabled = free;
            miMakeRoad.Enabled = project.Road == null;
            miDropRoad.Enabled = project.Road != null;
        }

        protected override bool ProcessCmdKey(ref Message msg, Keys keyData)
        {
            // Keys that also mean something while typing: only when no text field has the focus.
            bool typing = FindFocused() is TextBox;
            if (keyData == Keys.Escape && start != null && start.Visible) { HideStart(); return true; }
            if (!typing)
            {
                if (keyData == Keys.Delete) { sections.RemoveSection(); return true; }
                if (keyData == Keys.Insert) { sections.AddSection(false); return true; }
                if (keyData == Keys.Add || keyData == Keys.Oemplus) { canvas.ZoomBy(1.5); return true; }
                if (keyData == Keys.Subtract || keyData == Keys.OemMinus) { canvas.ZoomBy(1 / 1.5); return true; }
                if (keyData == Keys.Home && !(FindFocused() is ValueSlider)) { canvas.Fit(true); return true; }
                if (keyData == (Keys.Control | Keys.Shift | Keys.Z)) { Redo(); return true; }
                if (keyData == Keys.PageUp && !(FindFocused() is ValueSlider)) { if (selected > 0) SelectedSection = selected - 1; return true; }
                if (keyData == Keys.PageDown && !(FindFocused() is ValueSlider)) { if (selected < project.Sections.Count - 1) SelectedSection = selected + 1; return true; }
            }
            return base.ProcessCmdKey(ref msg, keyData);
        }
        Control FindFocused()
        {
            Control c = this;
            var cc = c as ContainerControl;
            while (cc != null && cc.ActiveControl != null) { c = cc.ActiveControl; cc = c as ContainerControl; }
            return c;
        }

        // ---- undo -------------------------------------------------------------------------------------------
        void Undo()
        {
            if (undo.Count == 0) return;
            var s = undo.Pop();
            redo.Push(new Snap { P = project.Clone(), Label = s.Label, Sel = selected });
            Restore(s);
            stMsg.Text = string.Format(S.Get("st.undone"), s.Label);
        }
        void Redo()
        {
            if (redo.Count == 0) return;
            var s = redo.Pop();
            undo.Push(new Snap { P = project.Clone(), Label = s.Label, Sel = selected });
            Restore(s);
            stMsg.Text = string.Format(S.Get("st.redone"), s.Label);
        }
        void Restore(Snap s)
        {
            project = s.P.Clone();
            selected = Math.Min(s.Sel, project.Sections.Count - 1);
            lastKey = null; pullBase = liftBase = null; smoothing = dragging = false;
            bool refit = false;
            Rebuild(ref refit);
            RefreshAll(refit);
        }

        // ---- files ------------------------------------------------------------------------------------------
        static uint RandomSeed() { return (uint)(Environment.TickCount ^ Guid.NewGuid().GetHashCode()) & 0x7FFFFFFF; }

        void NewTrack(uint seed, bool animate)
        {
            LoadProject(TrackProject.NewDefault(seed), null);
            canvas.Fit(animate);
            stMsg.Text = S.Get("st.new");
        }

        public void LoadProject(TrackProject p, string path)
        {
            project = p; filePath = path;
            HideStart();
            undo.Clear(); redo.Clear(); lastKey = null; pullBase = liftBase = null; smoothing = dragging = false; pitNote = false;
            MarkSaved();
            selected = 0; geo = null;
            bool refit = true;
            Rebuild(ref refit);
            RefreshAll(true);
            canvas.Fit(false);
        }

        void MarkSaved() { savedKey = project.Key(); savedRoad = project.Road; }
        bool Dirty { get { return project != null && (project.Key() != savedKey || !ReferenceEquals(project.Road, savedRoad)); } }
        string DisplayName
        {
            get
            {
                if (filePath != null) return Path.GetFileNameWithoutExtension(filePath);
                return project.Title != "" ? project.Title : S.Get("app.untitled");
            }
        }
        void UpdateTitle() { Text = (Dirty ? "*" : "") + DisplayName + " - " + S.Get("app.name"); }

        // Unsaved changes: save, don't save, or stay. True when it is all right to go on.
        bool AskSave()
        {
            if (!Dirty) return true;
            int a = CalmBox.Ask(this, S.Get("app.name"), string.Format(S.Get("ask.save"), DisplayName),
                                new[] { S.Get("btn.save"), S.Get("btn.dontsave"), S.Get("btn.cancel") }, 0, false);
            if (a == 0) return Save(false);
            return a == 1;
        }

        void OnClosing(object s, FormClosingEventArgs e)
        {
            if (Program.Screenshot) return;
            if (!AskSave()) { e.Cancel = true; return; }
            prefs.Remember(this);
            prefs.Save();
        }

        void OpenDialog()
        {
            if (!AskSave()) return;
            using (var d = new OpenFileDialog { Filter = S.Get("dlg.openfilter"), Title = S.Get("dlg.open") })
            {
                string dir = prefs.Get("lastdir", "");
                if (dir != "" && Directory.Exists(dir)) d.InitialDirectory = dir;
                if (d.ShowDialog(this) == DialogResult.OK) OpenFile(d.FileName);
            }
        }

        // A .gt5track project, a game track file (.pwy), or a shared track (.zip).
        public void OpenFile(string path)
        {
            try
            {
                string ext = Path.GetExtension(path).ToLowerInvariant();
                if (ext == ".pwy" || ext == ".zip")
                {
                    var p = ext == ".pwy" ? PwyFormat.Read(path) : TrackZip.Read(path);
                    LoadProject(p, null);
                }
                else LoadProject(TrackProject.FromJson(File.ReadAllText(path, Encoding.UTF8)), path);
                prefs.AddRecent(path); prefs.Set("lastdir", Path.GetDirectoryName(path));
                if (!Program.Screenshot) prefs.Save();
                stMsg.Text = string.Format(S.Get("st.opened"), Path.GetFileName(path));
            }
            catch (FileNotFoundException) { CalmBox.Problem(this, string.Format(S.Get("err.missing"), Path.GetFileName(path))); prefs.RemoveRecent(path); }
            catch (DirectoryNotFoundException) { CalmBox.Problem(this, string.Format(S.Get("err.missing"), Path.GetFileName(path))); prefs.RemoveRecent(path); }
            catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.open"), Path.GetFileName(path), Plain(ex))); }
        }

        bool Save(bool ask)
        {
            string path = filePath;
            if (ask || path == null)
            {
                using (var d = new SaveFileDialog { Filter = S.Get("dlg.filter"), Title = S.Get("dlg.save"), DefaultExt = "gt5track", AddExtension = true })
                {
                    d.FileName = SafeName(project.Title != "" ? project.Title : S.Get("app.untitled")) + ".gt5track";
                    string dir = prefs.Get("lastdir", "");
                    if (dir != "" && Directory.Exists(dir)) d.InitialDirectory = dir;
                    if (d.ShowDialog(this) != DialogResult.OK) return false;
                    path = d.FileName;
                }
            }
            try
            {
                string tmp = path + ".saving";
                File.WriteAllText(tmp, project.ToJson(geo.Stats), new UTF8Encoding(false));
                if (File.Exists(path)) File.Replace(tmp, path, null); else File.Move(tmp, path);
                filePath = path;
                MarkSaved();
                prefs.AddRecent(path); prefs.Set("lastdir", Path.GetDirectoryName(path)); prefs.Save();
                UpdateTitle();
                stMsg.Text = string.Format(S.Get("st.saved"), Path.GetFileName(path));
                return true;
            }
            catch (Exception ex)
            {
                CalmBox.Problem(this, string.Format(S.Get("err.save"), Path.GetFileName(path), Plain(ex)));
                return false;
            }
        }

        static string SafeName(string s)
        {
            foreach (char c in Path.GetInvalidFileNameChars()) s = s.Replace(c, '_');
            return s.Trim().Length == 0 ? "track" : s.Trim();
        }

        void FillRecent()
        {
            miRecent.DropDownItems.Clear();
            var l = prefs.Recent();
            if (l.Count == 0) { miRecent.DropDownItems.Add(new ToolStripMenuItem(S.Get("m.recent.none")) { Enabled = false }); return; }
            int n = 1;
            foreach (var path in l)
            {
                string p = path;
                var it = new ToolStripMenuItem("&" + n + "  " + Path.GetFileName(p)) { ToolTipText = p, ForeColor = Look.Text };
                it.Click += delegate { if (AskSave()) OpenFile(p); };
                miRecent.DropDownItems.Add(it);
                n++;
            }
            miRecent.DropDownItems.Add(new ToolStripSeparator());
            var clear = new ToolStripMenuItem(S.Get("m.recent.clear")) { ForeColor = Look.Text };
            clear.Click += delegate { prefs.ClearRecent(); prefs.Save(); };
            miRecent.DropDownItems.Add(clear);
        }

        // ---- the game's own files -----------------------------------------------------------------------------
        void OpenFromGame()
        {
            if (!AskSave()) return;
            using (var d = new OpenFromGameDialog())
            {
                if (d.ShowDialog(this) != DialogResult.OK || d.Picked == null) return;
                try
                {
                    var p = PwyFormat.Read(d.Picked.Pwy);
                    p.Origin = d.PickedFolder.TitleId + "/" + d.Picked.Name;
                    LoadProject(p, null);
                    stMsg.Text = string.Format(S.Get("st.openedgame"), d.Picked.Name);
                }
                catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.opengame"), d.Picked.Name, Plain(ex))); }
            }
        }

        void SaveToGame()
        {
            using (var d = new SaveToGameDialog(project, geo))
            {
                if (d.ShowDialog(this) != DialogResult.OK || d.Folder == null || d.Slot < 0) return;
                if (GameStore.GameRunning()) { CalmBox.Tell(this, S.Get("sg.running")); return; }
                var f = d.Folder;
                int slot = d.Slot; bool replace = d.Replace;
                string name = "course" + slot.ToString("0000");
                string notes = "";
                Cursor = Cursors.WaitCursor;
                try
                {
                    string pwy = GameStore.PwyPath(f, slot);
                    var outP = GameSave.ForGame(project, geo, f, replace ? pwy : null);
                    if (replace)
                    {
                        int listed; string backups;
                        GameSave.Replace(outP, f, slot, out listed, out backups);
                        if (listed == 0) notes += "\n\n" + S.Get("sg.notlisted");
                        if (listed < 0) notes += "\n\n" + S.Get("sg.listold");
                        if (backups != null) notes += "\n\n" + S.Get("sg.backup");
                    }
                    else
                    {
                        if (!CourseHelper.Available) { CalmBox.Tell(this, S.Get("sg.nohelper")); return; }
                        string said;
                        int got = GameSave.AddNew(outP, f, out said);
                        if (got < 0) { CalmBox.Problem(this, string.Format(S.Get("err.helper"), said)); return; }
                        name = "course" + got.ToString("0000");
                    }
                    project.Origin = f.TitleId + "/" + name;
                    // A track that lives only in the game is saved now: closing doesn't ask to save it again. One with
                    // its own .gt5track file still asks, since that file doesn't have these changes.
                    if (filePath == null) MarkSaved();
                    UpdateTitle();
                    stMsg.Text = string.Format(S.Get("st.savedgame"), name);
                    bool shaped = project.Road == null || project.Road.Edited || project.Road.FromPreview;
                    CalmBox.Tell(this, string.Format(S.Get("sg.done"), project.Title != "" ? project.Title : S.Get("app.untitled"), name)
                                       + (shaped ? "\n\n" + S.Get("sg.keepnote") : "") + notes);
                }
                catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.savegame"), name, Plain(ex))); }
                finally { Cursor = Cursors.Default; }
            }
        }

        void ExportZip()
        {
            using (var d = new SaveFileDialog { Filter = S.Get("dlg.zip"), Title = S.Get("m.exportzip"), DefaultExt = "zip", FileName = SafeName(DisplayName) + ".zip" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    var outP = GameSave.ForGame(project, geo, GameStore.Folders().Count > 0 ? GameStore.Folders()[0] : null, null);
                    TrackZip.Write(d.FileName, outP, Generator.Build(outP));
                    stMsg.Text = string.Format(S.Get("st.exported"), Path.GetFileName(d.FileName));
                }
                catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.save"), Path.GetFileName(d.FileName), Plain(ex))); }
            }
        }

        void ExportPicture()
        {
            using (var d = new SaveFileDialog { Filter = S.Get("dlg.png"), Title = S.Get("m.exportpic"), DefaultExt = "png", FileName = SafeName(DisplayName) + ".png" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    using (var b = RenderPicture(1920, 1080)) b.Save(d.FileName, ImageFormat.Png);
                    stMsg.Text = string.Format(S.Get("st.exported"), Path.GetFileName(d.FileName));
                }
                catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.save"), Path.GetFileName(d.FileName), Plain(ex))); }
            }
        }

        // The map alone at a set size, fitted, without the hover marker.
        Bitmap RenderPicture(int w, int h)
        {
            var c = new TrackCanvas { Project = project, Geo = geo, Selected = -1, Size = new Size(w, h), ShowGrid = canvas.ShowGrid,
                                      ShowCorners = canvas.ShowCorners, ShowSections = canvas.ShowSections, ShowArrows = canvas.ShowArrows, ShowChecks = false,
                                      Badge = "", BadgeText = "" };
            c.Fit(false);
            var b = new Bitmap(w, h);
            using (var g = Graphics.FromImage(b)) c.Render(g, w, h, true);
            c.Dispose();
            return b;
        }

        void ExportThumbs()
        {
            using (var d = new FolderBrowserDialog { Description = S.Get("dlg.thumbs") })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    Thumbs.Save(geo, d.SelectedPath, SafeName(DisplayName));
                    stMsg.Text = S.Get("st.thumbs");
                }
                catch (Exception ex) { CalmBox.Problem(this, string.Format(S.Get("err.save"), SafeName(DisplayName) + ".png", Plain(ex))); }
            }
        }

        public static string Plain(Exception ex)
        {
            if (ex is UnauthorizedAccessException) return S.Get("err.denied");
            if (ex is NotSupportedException) return ex.Message;
            if (ex is InvalidDataException && ex.Message == S.Get("err.notpwy")) return ex.Message;
            if (ex is IOException) return ex.Message;
            if (ex is InvalidDataException || ex is FormatException || ex is ArgumentException || ex is InvalidOperationException) return S.Get("err.notproject");
            return ex.Message;
        }

        // ---- status bar and checks ----------------------------------------------------------------------------
        void ShowView()
        {
            stZoom.Text = string.Format(S.Get("st.zoom"), Math.Round(canvas.ZoomPercent));
            stCursor.Text = canvas.MouseIn ? string.Format(S.Get("st.cursor"), Math.Round(canvas.MouseX), Math.Round(canvas.MouseY)) : "";
        }

        void NextIssue()
        {
            if (geo == null || geo.Issues.Count == 0) return;
            issueAt = (issueAt + 1) % geo.Issues.Count;
            var iss = geo.Issues[issueAt];
            canvas.ZoomTo(iss.X, iss.Y, 2.5);
            stMsg.Text = string.Format(S.Get("st.issue"), issueAt + 1, geo.Issues.Count, iss.Text);
        }

        // ---- screenshots (--screenshot) -----------------------------------------------------------------------
        public void Shot(string dir, string name)
        {
            for (int i = 0; i < 30; i++) { Application.DoEvents(); System.Threading.Thread.Sleep(10); }
            using (var bmp = new Bitmap(Width, Height))
            {
                DrawToBitmap(bmp, new Rectangle(0, 0, Width, Height));
                bmp.Save(Path.Combine(dir, name + ".png"), ImageFormat.Png);
            }
        }

        public static void ShotOf(Form f, string dir, string name)
        {
            f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-6000, -6000);
            f.Show(); Application.DoEvents();
            using (var bmp = new Bitmap(f.Width, f.Height))
            {
                f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                bmp.Save(Path.Combine(dir, name + ".png"), ImageFormat.Png);
            }
            f.Close();
        }

        public void SaveScreenshots(string dir)
        {
            Directory.CreateDirectory(dir);
            // 0: the start card over the first preview, as the program opens (with two made-up recent tracks).
            string demoDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "GT5 tracks");
            prefs.AddRecent(Path.Combine(demoDir, "Colline Run.gt5track"));
            prefs.AddRecent(Path.Combine(demoDir, "Eifel Sprint.gt5track"));
            ShowStart();
            Shot(dir, "coursemaker_0_start");
            HideStart();

            // 1: a new circuit, first section picked: the preview, before it has a road.
            var p = TrackProject.NewDefault(2010); p.Title = "Eifel Sprint"; p.Author = "Course Maker";
            LoadProject(p, null); SelectedSection = 0; canvas.Fit(false);
            Shot(dir, "coursemaker_1_preview");
            using (var b = Thumbs.Render(geo, Thumbs.LW, Thumbs.LH)) b.Save(Path.Combine(dir, "thumb_L.png"), ImageFormat.Png);
            using (var b = Thumbs.Render(geo, Thumbs.MW, Thumbs.MH)) b.Save(Path.Combine(dir, "thumb_M.png"), ImageFormat.Png);
            using (var b = RenderPicture(1600, 900)) b.Save(Path.Combine(dir, "picture_export.png"), ImageFormat.Png);

            // 2: a track from the game, as stored: its own road; a section picked, the pointer on the road.
            GameTrack gt = null; GameFolder gf = null;
            foreach (var f in GameStore.Folders()) { foreach (var t in GameStore.Tracks(f)) if (t.Problem == null) { gt = t; gf = f; break; } if (gt != null) break; }
            if (gt != null)
            {
                p = PwyFormat.Read(gt.Pwy); p.Origin = gf.TitleId + "/" + gt.Name;
                LoadProject(p, null); SelectedSection = 1;
                stMsg.Text = string.Format(S.Get("st.openedgame"), gt.Name);
                int mi = geo.IndexAt((geo.SectionStart[1] + geo.SectionEnd[1]) / 2);
                canvas.HoverS = geo.S[mi]; profile.HoverS = geo.S[mi];
                Shot(dir, "coursemaker_2_game_track");

                // 3: the same road pulled out by hand, zoomed in on the change (one undo step).
                int row = mi;
                double dx = 0, dy = 0;
                if (row > 0 && row < geo.N - 1)
                {
                    double tx = geo.X[row + 1] - geo.X[row - 1], ty = geo.Y[row + 1] - geo.Y[row - 1], tl = Math.Sqrt(tx * tx + ty * ty);
                    dx = -ty / tl * 140; dy = tx / tl * 140;
                }
                OnPull(row, dx * 0.5, dy * 0.5, false);
                OnPull(row, dx, dy, true);
                int r2 = geo.IndexAt(geo.S[row]);
                canvas.HoverS = geo.S[r2]; profile.HoverS = geo.S[r2];
                canvas.SnapTo(geo.X[r2], geo.Y[r2], 2.2); ShowView();
                Shot(dir, "coursemaker_3_reshaped");
                canvas.Fit(false);
                // a pull near the start and finish: the calm note about the trackside buildings
                OnPull(Math.Min(project.Road.N - 2, 30), 20, 15, true);
                canvas.Fit(false); ShowView();
                Shot(dir, "coursemaker_3b_near_start");
            }

            // 4: Toscana, point to point, evening, a road made from the preview.
            p = TrackProject.NewDefault(4242); p.Theme = "toscana"; p.Circuit = false; p.Title = "Colline Run"; p.LengthType = 1; p.Lengthy = 0.4;
            p.Weather = 2; p.StartMinutes = 18 * 60 + 30;
            LoadProject(p, null); SelectedSection = 1; canvas.HoverS = -1; profile.HoverS = -1;
            MakeRoad();
            Shot(dir, "coursemaker_4_point_to_point_road");

            // 5: everything twisty and tight: the checks show on the map.
            p = TrackProject.NewDefault(9); p.Theme = "death_valley"; p.Title = "Knots"; p.LengthType = 0; p.Lengthy = 0;
            while (p.Sections.Count < 8) p.Sections.Add(new SectionParam());
            foreach (var s in p.Sections) { s.Curvy = 1; s.Sharpness = 1; s.Width = 1; }
            LoadProject(p, null); SelectedSection = 2; stMsg.Text = S.Get("st.ready");
            Shot(dir, "coursemaker_5_checks");

            // 6: the windows.
            ShotOf(new OpenFromGameDialog(), dir, "coursemaker_6_open_from_game");
            ShotOf(new SaveToGameDialog(project, geo), dir, "coursemaker_7_save_to_game");
            ShotOf(new AboutBox(), dir, "coursemaker_8_about");
            ShotOf(new HelpBox(), dir, "coursemaker_9_help");
            ShotOf(CalmBox.Make(S.Get("app.name"), string.Format(S.Get("ask.save"), "Knots"), new[] { S.Get("btn.save"), S.Get("btn.dontsave"), S.Get("btn.cancel") }, 0, false),
                   dir, "coursemaker_10_unsaved");
            CircuitShots(dir);
            // 14: the smallest window (a laptop screen): the settings on the left scroll.
            Size = MinimumSize; canvas.Fit(false);
            Shot(dir, "coursemaker_14_small_window");
        }
    }

    // Window size, recent files and the View menu's choices, kept in %APPDATA%\GT5 Course Maker\settings.txt.
    class AppSettings
    {
        readonly string file;
        readonly Dictionary<string, string> v = new Dictionary<string, string>();
        public AppSettings(string path) { file = path; }

        public static AppSettings Load()
        {
            string dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "GT5 Course Maker");
            var s = new AppSettings(Path.Combine(dir, "settings.txt"));
            try
            {
                if (File.Exists(s.file))
                    foreach (var line in File.ReadAllLines(s.file, Encoding.UTF8))
                    {
                        int i = line.IndexOf('=');
                        if (i > 0) s.v[line.Substring(0, i).Trim()] = line.Substring(i + 1);
                    }
            }
            catch { }
            return s;
        }
        public void Save()
        {
            if (file == null) return;
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(file));
                var sb = new StringBuilder();
                foreach (var kv in v) sb.Append(kv.Key).Append('=').Append(kv.Value).Append("\r\n");
                File.WriteAllText(file, sb.ToString(), new UTF8Encoding(false));
            }
            catch { }
        }
        public string Get(string k, string def) { string s; return v.TryGetValue(k, out s) ? s : def; }
        public void Set(string k, string val) { v[k] = val ?? ""; }
        public bool Flag(string k, bool def) { string s; return v.TryGetValue(k, out s) ? s == "1" : def; }

        public List<string> Recent()
        {
            var l = new List<string>();
            foreach (var s in Get("recent", "").Split('|')) if (s.Trim() != "") l.Add(s);
            return l;
        }
        public void AddRecent(string path)
        {
            var l = Recent();
            l.RemoveAll(delegate(string s) { return string.Equals(s, path, StringComparison.OrdinalIgnoreCase); });
            l.Insert(0, path);
            if (l.Count > 8) l.RemoveRange(8, l.Count - 8);
            Set("recent", string.Join("|", l.ToArray()));
        }
        public void RemoveRecent(string path)
        {
            var l = Recent();
            l.RemoveAll(delegate(string s) { return string.Equals(s, path, StringComparison.OrdinalIgnoreCase); });
            Set("recent", string.Join("|", l.ToArray()));
            Save();
        }
        public void ClearRecent() { Set("recent", ""); }

        // The window where it was, if that place is still on a screen.
        public void Apply(Form f)
        {
            f.StartPosition = FormStartPosition.CenterScreen;
            // On a small screen (a 1366 x 768 laptop) the window starts maximized instead of running off the bottom.
            var wa = Screen.PrimaryScreen.WorkingArea;
            f.MinimumSize = new Size(Math.Min(f.MinimumSize.Width, wa.Width), Math.Min(f.MinimumSize.Height, wa.Height));
            f.Size = new Size(Math.Min(1360, wa.Width), Math.Min(860, wa.Height));
            if ((wa.Width < 1360 || wa.Height < 860) && !Program.Screenshot && Get("win.x", "") == "") f.WindowState = FormWindowState.Maximized;
            int x, y, w, h;
            if (int.TryParse(Get("win.x", ""), out x) && int.TryParse(Get("win.y", ""), out y) &&
                int.TryParse(Get("win.w", ""), out w) && int.TryParse(Get("win.h", ""), out h) && w >= 600 && h >= 400)
            {
                var r = new Rectangle(x, y, w, h);
                foreach (var sc in Screen.AllScreens)
                    if (sc.WorkingArea.IntersectsWith(new Rectangle(r.X + 40, r.Y + 10, Math.Max(1, r.Width - 80), 40)))
                    {
                        f.StartPosition = FormStartPosition.Manual; f.Bounds = r; break;
                    }
            }
            if (Get("win.max", "0") == "1") f.WindowState = FormWindowState.Maximized;
        }
        public void Remember(Form f)
        {
            var r = f.WindowState == FormWindowState.Normal ? f.Bounds : f.RestoreBounds;
            Set("win.x", r.X.ToString()); Set("win.y", r.Y.ToString()); Set("win.w", r.Width.ToString()); Set("win.h", r.Height.ToString());
            Set("win.max", f.WindowState == FormWindowState.Maximized ? "1" : "0");
        }
    }
}
