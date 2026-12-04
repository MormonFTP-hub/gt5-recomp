// GT5 Course Maker: the settings on the left and the sections on the right. Neither changes the track itself:
// each change goes through IEditor.Edit, which keeps it for Undo and redraws everything.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace Gt5CourseMaker
{
    interface IEditor
    {
        TrackProject Project { get; }
        TrackGeometry Geometry { get; }
        int SelectedSection { get; set; }
        // label: what Undo will say; key: changes with the same key in a row (a slider being dragged) are one Undo step.
        void Edit(string label, string key, Action<TrackProject> change);
    }

    class SettingsPanel : Panel
    {
        readonly IEditor ed;
        readonly TextField title, author;
        readonly ChoiceBox theme, weather, lengthType;
        readonly Label themeInfo, lengthNote, timeText, layoutNote;
        readonly Segmented layout;
        readonly ValueSlider length, time, width;
        readonly NumBox lengthNum, seed, widthNum;
        readonly FlatButton dice;
        readonly Toggle randomSeed;
        readonly ToolTip tip;
        bool loading;
        int dieFace = 5;
        const int X0 = 16, LabelW = 88;

        public SettingsPanel(IEditor editor, ToolTip tips)
        {
            ed = editor; tip = tips;
            BackColor = Look.Panel; Width = 312;
            int y = 12, cw = Width - X0 * 2;
            int fx = X0 + LabelW, fw = cw - LabelW;

            Add(new Heading(S.Get("set.course")), X0, ref y, cw, 24, 6);
            title = new TextField();
            Row(S.Get("set.title"), title, ref y);
            title.Box.MaxLength = 40;
            title.Box.TextChanged += delegate { if (!loading) { string t = title.Box.Text; ed.Edit(S.Get("undo.title"), "title", delegate(TrackProject p) { p.Title = t; }); } };
            author = new TextField();
            Row(S.Get("set.author"), author, ref y);
            author.Box.MaxLength = 40;
            author.Box.TextChanged += delegate { if (!loading) { string t = author.Box.Text; ed.Edit(S.Get("undo.author"), "author", delegate(TrackProject p) { p.Author = t; }); } };

            y += 8;
            Add(new Heading(S.Get("set.scenery")), X0, ref y, cw, 24, 6);
            theme = new ChoiceBox { Swatches = new List<Color>() };
            foreach (var sc in Scenery.All) { theme.Items.Add(sc.Name); theme.Swatches.Add(Look.Mix(sc.Ground, Color.White, 0.45)); }
            Row(S.Get("set.theme"), theme, ref y);
            theme.SelectedChanged += delegate
            {
                if (loading || !theme.UserChange) return;
                string code = Scenery.All[theme.Selected].Code;
                ed.Edit(S.Get("undo.theme"), null, delegate(TrackProject p) { p.Theme = code; });
            };
            tip.SetToolTip(theme, S.Get("set.theme.tip"));
            themeInfo = new Label { ForeColor = Look.Faint, Font = Look.F(8.5f), AutoSize = false, Location = new Point(fx, y - 4), Size = new Size(fw, 34) };
            Controls.Add(themeInfo); y += 32;
            layout = new Segmented { Options = new[] { S.Get("set.circuit"), S.Get("set.p2p") } };
            Row(S.Get("set.layout"), layout, ref y);
            layout.SelectedChanged += delegate
            {
                if (loading || !layout.UserChange) return;
                bool c = layout.Selected == 0;
                ed.Edit(S.Get("undo.layout"), null, delegate(TrackProject p) { p.Circuit = c; });
            };
            tip.SetToolTip(layout, S.Get("set.layout.tip"));
            // point to point is experimental in the game (VALIDATION.md): said under the choice while it is picked
            layoutNote = new Label { ForeColor = Look.Amber, Font = Look.F(8.5f), AutoSize = false, Location = new Point(fx, y - 6), Size = new Size(fw, 18) };
            Controls.Add(layoutNote); y += 16;
            tip.SetToolTip(layoutNote, S.Get("set.p2p.tip"));

            lengthType = new ChoiceBox();
            for (int i = 0; i < Limits.LengthTypes; i++) lengthType.Items.Add(string.Format(S.Get("set.lentype.item"), i));
            Row(S.Get("set.lentype"), lengthType, ref y);
            lengthType.SelectedChanged += delegate
            {
                if (loading || !lengthType.UserChange) return;
                int v = lengthType.Selected;
                ed.Edit(S.Get("undo.length"), null, delegate(TrackProject p) { p.LengthType = v; });
            };
            tip.SetToolTip(lengthType, S.Get("set.lentype.tip"));
            length = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 };
            lengthNum = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            SliderRow(S.Get("set.length"), length, lengthNum, ref y);
            lengthNote = new Label { ForeColor = Look.Faint, Font = Look.F(8.5f), AutoSize = false, Location = new Point(fx, y - 6), Size = new Size(fw, 18) };
            Controls.Add(lengthNote); y += 16;
            length.ValueChanged += delegate { if (!loading && length.UserChange) SetLength(length.Value); };
            lengthNum.ValueChanged += delegate { if (!loading && lengthNum.UserChange) SetLength(lengthNum.Value); };
            tip.SetToolTip(length, S.Get("set.length.tip"));

            y += 8;
            Add(new Heading(S.Get("set.generation")), X0, ref y, cw, 24, 6);
            seed = new NumBox { Minimum = 0, Maximum = 4294967295.0, Decimals = 0, Increment = 1 };
            Controls.Add(new Caption(S.Get("set.seed")) { Location = new Point(X0, y), Size = new Size(LabelW, 28) });
            seed.Location = new Point(fx, y); seed.Size = new Size(fw - 40, 28);
            Controls.Add(seed);
            dice = new FlatButton("", Look.PanelHi, Look.Hot) { Location = new Point(fx + fw - 34, y), Size = new Size(34, 28) };
            dice.Paint += delegate(object s, PaintEventArgs e) { Look.Die(e.Graphics, new RectangleF(9, 6, 16, 16), Look.Text, Look.PanelHi, dieFace); };
            dice.Click += delegate { NewSeed(); };
            tip.SetToolTip(dice, S.Get("set.dice.tip"));
            Controls.Add(dice);
            y += 36;
            seed.ValueChanged += delegate
            {
                if (loading || !seed.UserChange) return;
                uint v = (uint)seed.Value;
                ed.Edit(S.Get("undo.seed"), "seed", delegate(TrackProject p) { p.Seed = v; });
            };
            tip.SetToolTip(seed, S.Get("set.seed.tip"));
            randomSeed = new Toggle(S.Get("set.random")) { Location = new Point(fx, y), Size = new Size(fw, 24) };
            Controls.Add(randomSeed); y += 32;
            randomSeed.CheckedChanged += delegate
            {
                if (loading || !randomSeed.UserChange) return;
                bool v = randomSeed.Checked;
                ed.Edit(S.Get("undo.random"), null, delegate(TrackProject p) { p.UseRandomSeed = v; });
            };
            tip.SetToolTip(randomSeed, S.Get("set.random.tip"));

            y += 8;
            Add(new Heading(S.Get("set.conditions")), X0, ref y, cw, 24, 6);
            weather = new ChoiceBox();
            for (int i = 0; i < Limits.Weathers; i++) weather.Items.Add(string.Format(S.Get("wx.item"), i));
            Row(S.Get("set.weather"), weather, ref y);
            weather.SelectedChanged += delegate
            {
                if (loading || !weather.UserChange) return;
                int w = weather.Selected;
                ed.Edit(S.Get("undo.weather"), null, delegate(TrackProject p) { p.Weather = w; });
            };
            tip.SetToolTip(weather, S.Get("set.weather.tip"));
            time = new ValueSlider { Minimum = 0, Maximum = 23 * 60 + 45, Step = 15, Accent = Look.Amber };
            timeText = new Label { ForeColor = Look.Text, Font = Look.F(9.5f), AutoSize = false, TextAlign = ContentAlignment.MiddleRight };
            SliderRow(S.Get("set.time"), time, timeText, ref y);
            time.ValueChanged += delegate
            {
                ShowTime();
                if (loading || !time.UserChange) return;
                int v = (int)time.Value;
                ed.Edit(S.Get("undo.time"), "time", delegate(TrackProject p) { p.StartMinutes = v; });
            };
            width = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 };
            widthNum = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            SliderRow(S.Get("set.width"), width, widthNum, ref y);
            var wnote = new Label { Text = S.Get("set.width.note"), ForeColor = Look.Faint, Font = Look.F(8.5f), AutoSize = false, Location = new Point(fx, y - 6), Size = new Size(fw, 18) };
            Controls.Add(wnote); y += 16;
            width.ValueChanged += delegate { if (!loading && width.UserChange) SetWidth(width.Value); };
            widthNum.ValueChanged += delegate { if (!loading && widthNum.UserChange) SetWidth(widthNum.Value); };
            tip.SetToolTip(width, S.Get("sec.width.tip"));
            AutoScrollMinSize = new Size(0, y + 12);
        }

        void Add(Control c, int x, ref int y, int w, int h, int after)
        {
            c.Location = new Point(x, y); c.Size = new Size(w, h); Controls.Add(c); y += h + after;
        }
        void Row(string label, Control c, ref int y)
        {
            Controls.Add(new Caption(label) { Location = new Point(X0, y), Size = new Size(LabelW, c.Height) });
            c.Location = new Point(X0 + LabelW, y); c.Width = Width - X0 * 2 - LabelW;
            Controls.Add(c); y += c.Height + 8;
        }
        void SliderRow(string label, ValueSlider s, Control box, ref int y)
        {
            int cw = Width - X0 * 2 - LabelW, bw = 76;
            Controls.Add(new Caption(label) { Location = new Point(X0, y), Size = new Size(LabelW, 28) });
            s.Location = new Point(X0 + LabelW - 8, y + 3); s.Size = new Size(cw - bw, 22);
            box.Location = new Point(X0 + LabelW + cw - bw + 6, y); box.Size = new Size(bw - 6, 28);
            Controls.Add(s); Controls.Add(box); y += 36;
        }

        void SetLength(double pct)
        {
            double v = Math.Round(pct) / 100;
            ed.Edit(S.Get("undo.length"), "length", delegate(TrackProject p) { p.Lengthy = v; });
        }
        void SetWidth(double pct)
        {
            double v = Math.Round(pct) / 100;
            ed.Edit(S.Get("undo.width"), "allwidth", delegate(TrackProject p) { foreach (var s in p.Sections) s.Width = v; });
        }
        public void NewSeed()
        {
            uint v = (uint)(Environment.TickCount ^ Guid.NewGuid().GetHashCode()) & 0x7FFFFFFF;
            dieFace = 1 + (int)(v % 6);
            ed.Edit(S.Get("undo.seed"), null, delegate(TrackProject p) { p.Seed = v; });
            dice.Invalidate();
        }
        void ShowTime()
        {
            int m = (int)time.Value;
            timeText.Text = (m / 60).ToString("00") + ":" + (m % 60).ToString("00");
        }

        // Fill the fields from the track (after Open, Undo, Redo).
        public void Load(TrackProject p, TrackGeometry g)
        {
            loading = true;
            try
            {
                if (title.Box.Text != p.Title) title.Box.Text = p.Title;
                if (author.Box.Text != p.Author) author.Box.Text = p.Author;
                var sc = Scenery.Find(p.Theme);
                theme.Items.Clear(); theme.Swatches.Clear();
                if (p.Road != null)
                {
                    // a stored road keeps the game's scenery: show its name, never a preview guess
                    theme.Items.Add(Scenery.GameName(p.Road.TemplateCode)); theme.Swatches.Add(Look.Faint);
                    theme.Selected = 0;
                }
                else
                {
                    foreach (var s2 in Scenery.All) { theme.Items.Add(s2.Name); theme.Swatches.Add(Look.Mix(s2.Ground, Color.White, 0.45)); }
                    theme.Selected = Array.IndexOf(Scenery.All, sc);
                }
                theme.Enabled = p.Road == null; theme.Invalidate();
                themeInfo.Text = p.Road != null ? S.Get("set.locked") : S.Get(sc.InfoKey);
                // A track with its own road keeps the settings stored with it (the game keeps them with the road).
                foreach (Control c in new Control[] { lengthType, length, lengthNum, seed, dice, randomSeed, weather, time, width, widthNum })
                    if (c.Enabled != (p.Road == null)) { c.Enabled = p.Road == null; c.Invalidate(); }
                layout.Selected = p.Circuit ? 0 : 1;
                layout.Enabled = p.Road == null; layout.Invalidate();
                layoutNote.Text = p.Circuit ? "" : S.Get("set.p2p.note");
                lengthType.Selected = p.LengthType;
                length.Value = Math.Round(p.Lengthy * 100); lengthNum.Value = Math.Round(p.Lengthy * 100);
                lengthNote.Text = p.Road != null && g != null ? string.Format(S.Get("set.length.road"), Units.Km(g.Stats.Length))
                                                              : string.Format(S.Get("set.length.preview"), p.PreviewKm.ToString("0.0"));
                seed.Value = p.Seed;
                randomSeed.Checked = p.UseRandomSeed;
                weather.Selected = Math.Max(0, Math.Min(Limits.Weathers - 1, p.Weather));
                time.Value = p.StartMinutes; ShowTime();
                bool same = true;
                foreach (var s in p.Sections) if (s.Width != p.Sections[0].Width) same = false;
                width.Value = Math.Round(p.Sections[0].Width * 100);
                widthNum.Placeholder = same ? null : S.Get("set.mixed");
                widthNum.Value = Math.Round(p.Sections[0].Width * 100); widthNum.ShowText();
            }
            finally { loading = false; }
        }
    }

    // Above the map: what the map shows, and the road tools when the track has a road of its own.
    class OptionsBar : Control
    {
        readonly IEditor ed;
        public readonly Segmented Tool;
        public readonly ValueSlider Reach;
        readonly Label reachText, chip;
        public readonly FlatButton Make, Drop;
        public event EventHandler MakeRoad, DropRoad, ToolChanged;

        public OptionsBar(IEditor editor, ToolTip tip)
        {
            ed = editor;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            BackColor = Look.Panel; Height = 46;
            chip = new Label { AutoSize = false, Size = new Size(70, 22), Location = new Point(12, 12), TextAlign = ContentAlignment.MiddleCenter,
                               Font = Look.F(8f, FontStyle.Bold), ForeColor = Color.White, BackColor = Look.Blue };
            Controls.Add(chip);
            Tool = new Segmented { Options = new[] { S.Get("ob.pull"), S.Get("ob.smooth") }, Location = new Point(94, 8), Size = new Size(170, 30) };
            tip.SetToolTip(Tool, S.Get("ob.tool.tip"));
            Tool.SelectedChanged += delegate { if (ToolChanged != null) ToolChanged(this, EventArgs.Empty); };
            Controls.Add(Tool);
            var cap = new Caption(S.Get("ob.reach")) { Location = new Point(276, 8), Size = new Size(48, 30) };
            Controls.Add(cap);
            Reach = new ValueSlider { Minimum = 40, Maximum = 1000, Step = 10, Value = 250, Location = new Point(318, 12), Size = new Size(130, 22) };
            tip.SetToolTip(Reach, S.Get("ob.reach.tip"));
            Controls.Add(Reach);
            reachText = new Label { AutoSize = false, Location = new Point(450, 8), Size = new Size(56, 30), ForeColor = Look.Text, TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(reachText);
            Reach.ValueChanged += delegate { reachText.Text = Reach.Value + " m"; if (ToolChanged != null) ToolChanged(this, EventArgs.Empty); };
            reachText.Text = Reach.Value + " m";
            Make = new FlatButton(S.Get("ob.make"), Look.Blue, Look.BlueHot) { Size = new Size(190, 30) };
            tip.SetToolTip(Make, S.Get("ob.make.tip"));
            Make.Click += delegate { if (MakeRoad != null) MakeRoad(this, EventArgs.Empty); };
            Controls.Add(Make);
            Drop = new FlatButton(S.Get("ob.drop"), Look.PanelHi, Look.Hot) { Size = new Size(150, 30) };
            tip.SetToolTip(Drop, S.Get("ob.drop.tip"));
            Drop.Click += delegate { if (DropRoad != null) DropRoad(this, EventArgs.Empty); };
            Controls.Add(Drop);
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            if (Make == null) return;
            Make.Location = new Point(Width - Make.Width - 12, 8);
            Drop.Location = new Point(Width - Drop.Width - 12, 8);
        }

        public void Load(TrackProject p)
        {
            bool road = p.Road != null;
            chip.Text = road ? S.Get("ob.road") : S.Get("cv.badge");
            chip.BackColor = road ? Color.FromArgb(46, 160, 110) : Look.Blue;
            Tool.Visible = Reach.Visible = reachText.Visible = road;
            foreach (Control c in Controls) if (c is Caption) c.Visible = road;
            Make.Visible = !road; Drop.Visible = road;
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Look.Panel);
            if (!Make.Visible) { using (var pen = new Pen(Look.Line)) g.DrawLine(pen, 0, Height - 1, Width, Height - 1); return; }
            Look.Draw(g, S.Get("ob.preview"), Look.F(9f), new Rectangle(94, 0, Math.Max(10, Make.Left - 104), Height), Look.Dim,
                      TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.EndEllipsis | TextFormatFlags.WordBreak);
            using (var pen = new Pen(Look.Line)) g.DrawLine(pen, 0, Height - 1, Width, Height - 1);
        }
    }

    // The list of sections: one row each, coloured as on the map. Click picks, drag moves, right click for more.
    class SectionList : Control
    {
        public TrackProject Project;
        public TrackGeometry Geo;
        public int Selected = -1;
        public event Action<int> Picked;
        public event Action<int, int> Moved;
        public ContextMenuStrip Menu;
        const int RowH = 44;
        int scroll, hot = -1, dragFrom = -1, dropAt = -1;
        Point downAt; bool down;

        public SectionList()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            TabStop = true;
        }
        int Count { get { return Project == null ? 0 : Project.Sections.Count; } }
        int MaxScroll { get { return Math.Max(0, Count * RowH - Height); } }
        public void EnsureVisible(int i)
        {
            if (i < 0) return;
            if (i * RowH < scroll) scroll = i * RowH;
            if ((i + 1) * RowH > scroll + Height) scroll = (i + 1) * RowH - Height;
            scroll = Math.Max(0, Math.Min(MaxScroll, scroll));
            Invalidate();
        }
        int RowAt(int y) { int i = (y + scroll) / RowH; return y < 0 || i >= Count ? -1 : i; }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Look.Field);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            if (Project == null) return;
            scroll = Math.Max(0, Math.Min(MaxScroll, scroll));
            for (int i = 0; i < Count; i++)
            {
                int y = i * RowH - scroll;
                if (y + RowH < 0 || y > Height) continue;
                var s = Project.Sections[i];
                var r = new Rectangle(0, y, Width, RowH);
                if (i == Selected) { using (var b = new SolidBrush(Look.Hot)) g.FillRectangle(b, r); }
                else if (i == hot) { using (var b = new SolidBrush(Color.FromArgb(26, 29, 39))) g.FillRectangle(b, r); }
                using (var b = new SolidBrush(Look.Section(i))) g.FillRectangle(b, 0, y + 6, i == Selected ? 5 : 3, RowH - 12);
                Look.Draw(g, string.Format(S.Get("sec.name"), i + 1), Look.F(9.5f, FontStyle.Bold), new Rectangle(16, y + 5, Width - 110, 18),
                          i == Selected ? Color.White : Look.Text, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
                if (Geo != null && i < Geo.SectionStart.Length)
                {
                    double len = Geo.SectionEnd[i] - Geo.SectionStart[i];
                    int corners = 0;
                    foreach (var c in Geo.Corners) if (c.Section == i) corners++;
                    string right = Units.Metres(len) + "  ·  " + string.Format(S.Get(corners == 1 ? "sec.corner1" : "sec.cornerN"), corners);
                    Look.Draw(g, right, Look.F(8.5f), new Rectangle(Width - 170, y + 5, 160, 18), Look.Dim, TextFormatFlags.Right | TextFormatFlags.VerticalCenter);
                }
                // Four little bars: curviness, sharpness, width, banking.
                double[] v = { s.Curvy, s.Sharpness, s.Width, s.Bank };
                string[] k = { S.Get("sec.c"), S.Get("sec.s"), S.Get("sec.w"), S.Get("sec.b") };
                float bx = 16, bw = (Width - 16 - 14 - 3 * 12) / 4f;
                for (int j = 0; j < 4; j++)
                {
                    float x = bx + j * (bw + 12);
                    Look.Draw(g, k[j], Look.F(7.5f), new Rectangle((int)x, y + 25, 14, 14), Look.Faint, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
                    var track = new RectangleF(x + 13, y + 30, bw - 13, 4);
                    Look.FillRound(g, Look.Line, track, 2);
                    Look.FillRound(g, Look.Mix(Look.Section(i), Look.Line, i == Selected ? 0 : 0.35), new RectangleF(track.X, track.Y, (float)(track.Width * Math.Max(0.04, v[j])), 4), 2);
                }
                using (var pen = new Pen(Look.Bg)) g.DrawLine(pen, 0, y + RowH - 1, Width, y + RowH - 1);
            }
            if (dropAt >= 0 && dragFrom >= 0)
            {
                int y = dropAt * RowH - scroll;
                using (var pen = new Pen(Look.BlueHot, 3f)) g.DrawLine(pen, 4, y, Width - 4, y);
            }
            if (MaxScroll > 0)
            {
                float h = Height * Height / (float)(Count * RowH), y = scroll / (float)MaxScroll * (Height - h);
                Look.FillRound(g, Look.Line, new RectangleF(Width - 5, y + 2, 3, h - 4), 1.5f);
            }
            if (Focused) using (var pen = new Pen(Color.FromArgb(90, Look.Blue))) g.DrawRectangle(pen, 0, 0, Width - 1, Height - 1);
        }

        protected override void OnMouseWheel(MouseEventArgs e)
        {
            base.OnMouseWheel(e);
            scroll = Math.Max(0, Math.Min(MaxScroll, scroll - e.Delta / 120 * RowH));
            Invalidate();
        }
        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            Focus();
            int i = RowAt(e.Y);
            if (i >= 0 && Picked != null) Picked(i);
            if (e.Button == MouseButtons.Left && i >= 0) { down = true; downAt = e.Location; dragFrom = -1; }
            if (e.Button == MouseButtons.Right && i >= 0 && Menu != null) Menu.Show(this, e.Location);
        }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            if (down && dragFrom < 0 && Math.Abs(e.Y - downAt.Y) > 5) { dragFrom = RowAt(downAt.Y); Cursor = Cursors.SizeNS; }
            if (dragFrom >= 0)
            {
                int at = Math.Max(0, Math.Min(Count, (e.Y + scroll + RowH / 2) / RowH));
                if (at != dropAt) { dropAt = at; Invalidate(); }
                return;
            }
            int h = RowAt(e.Y);
            if (h != hot) { hot = h; Invalidate(); }
        }
        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (dragFrom >= 0 && dropAt >= 0)
            {
                int to = dropAt > dragFrom ? dropAt - 1 : dropAt;
                if (to != dragFrom && Moved != null) Moved(dragFrom, to);
            }
            down = false; dragFrom = dropAt = -1; Cursor = Cursors.Default; Invalidate();
        }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = -1; Invalidate(); }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override bool IsInputKey(Keys k) { var c = k & Keys.KeyCode; return c == Keys.Up || c == Keys.Down || base.IsInputKey(k); }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (e.Modifiers != Keys.None || Picked == null) return;
            if (e.KeyCode == Keys.Up && Selected > 0) { Picked(Selected - 1); e.Handled = true; }
            if (e.KeyCode == Keys.Down && Selected < Count - 1) { Picked(Selected + 1); e.Handled = true; }
        }
    }

    class SectionsPanel : Panel
    {
        readonly IEditor ed;
        readonly Heading head, editHead;
        public readonly SectionList List;
        public readonly FlatButton AddB, DupB, RemoveB, UpB, DownB;
        readonly ValueSlider curvy, sharp, width, bank;
        readonly NumBox curvyN, sharpN, widthN, bankN;
        readonly Label info;
        readonly Panel editor;
        bool loading;
        const int X0 = 14;

        public SectionsPanel(IEditor editor0, ToolTip tip, ContextMenuStrip menu)
        {
            ed = editor0;
            BackColor = Look.Panel; Width = 340;
            head = new Heading(S.Get("sec.heading")) { Location = new Point(X0, 12), Size = new Size(Width - 2 * X0, 24) };
            Controls.Add(head);
            List = new SectionList { Location = new Point(X0, 42), Size = new Size(Width - 2 * X0, 240), Menu = menu };
            Controls.Add(List);
            List.Picked += delegate(int i) { ed.SelectedSection = i; };
            List.Moved += delegate(int a, int b) { MoveSection(a, b); };

            AddB = FlatButton.Icon(Glyphs.Add, "+", tip, S.Get("sec.add.tip"));
            DupB = FlatButton.Icon(Glyphs.Copy, "=", tip, S.Get("sec.dup.tip"));
            RemoveB = FlatButton.Icon(Glyphs.Remove, "-", tip, S.Get("sec.remove.tip"));
            UpB = FlatButton.Icon(Glyphs.Up, "^", tip, S.Get("sec.up.tip"));
            DownB = FlatButton.Icon(Glyphs.Down, "v", tip, S.Get("sec.down.tip"));
            AddB.Click += delegate { AddSection(false); };
            DupB.Click += delegate { AddSection(true); };
            RemoveB.Click += delegate { RemoveSection(); };
            UpB.Click += delegate { int i = ed.SelectedSection; if (i > 0) MoveSection(i, i - 1); };
            DownB.Click += delegate { int i = ed.SelectedSection; if (i >= 0 && i < ed.Project.Sections.Count - 1) MoveSection(i, i + 1); };
            foreach (var b in new[] { AddB, DupB, RemoveB, UpB, DownB }) Controls.Add(b);

            editor = new Panel { BackColor = Look.Panel, Size = new Size(Width, 268) };
            Controls.Add(editor);
            int y = 0;
            editHead = new Heading("") { Location = new Point(X0, y), Size = new Size(Width - 2 * X0, 24) };
            editor.Controls.Add(editHead); y += 32;
            curvy = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 }; curvyN = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            Slider(S.Get("sec.curvy"), S.Get("sec.curvy.lo"), S.Get("sec.curvy.hi"), curvy, curvyN, ref y, tip, S.Get("sec.curvy.tip"));
            sharp = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 }; sharpN = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            Slider(S.Get("sec.sharp"), S.Get("sec.sharp.lo"), S.Get("sec.sharp.hi"), sharp, sharpN, ref y, tip, S.Get("sec.sharp.tip"));
            width = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 }; widthN = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            Slider(S.Get("sec.width"), S.Get("sec.width.lo"), S.Get("sec.width.hi"), width, widthN, ref y, tip, S.Get("sec.width.tip"));
            bank = new ValueSlider { Minimum = 0, Maximum = 100, Step = 1 }; bankN = new NumBox { Minimum = 0, Maximum = 100, Unit = "%" };
            Slider(S.Get("sec.bank"), S.Get("sec.bank.lo"), S.Get("sec.bank.hi"), bank, bankN, ref y, tip, S.Get("sec.bank.tip"));
            info = new Label { ForeColor = Look.Dim, Font = Look.F(8.5f), AutoSize = false, Location = new Point(X0, y), Size = new Size(Width - 2 * X0, 18) };
            editor.Controls.Add(info);

            Hook(curvy, curvyN, "curvy", S.Get("undo.curvy"), delegate(SectionParam s, double v) { s.Curvy = v / 100; });
            Hook(sharp, sharpN, "sharp", S.Get("undo.sharp"), delegate(SectionParam s, double v) { s.Sharpness = v / 100; });
            Hook(width, widthN, "width", S.Get("undo.secwidth"), delegate(SectionParam s, double v) { s.Width = v / 100; });
            Hook(bank, bankN, "bank", S.Get("undo.bank"), delegate(SectionParam s, double v) { s.Bank = v / 100; });
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            if (editor == null) return;
            int eh = editor.Height;
            int listH = Math.Max(120, Height - 42 - 44 - eh - 8);
            List.Size = new Size(Width - 2 * X0, listH);
            int by = 42 + listH + 8, bx = X0;
            foreach (var b in new[] { AddB, DupB, RemoveB }) { b.Location = new Point(bx, by); bx += b.Width + 6; }
            bx = Width - X0 - DownB.Width;
            DownB.Location = new Point(bx, by); UpB.Location = new Point(bx - UpB.Width - 6, by);
            editor.Location = new Point(0, by + 44);
        }

        void Slider(string label, string lo, string hi, ValueSlider s, NumBox n, ref int y, ToolTip tip, string tipText)
        {
            int w = Width - 2 * X0, bw = 70;
            editor.Controls.Add(new Caption(label) { Location = new Point(X0, y), Size = new Size(w - bw, 18) });
            n.Location = new Point(X0 + w - bw, y + 8); n.Size = new Size(bw, 28);
            s.Location = new Point(X0 - 8, y + 20); s.Size = new Size(w - bw + 4, 22);
            editor.Controls.Add(s); editor.Controls.Add(n);
            var l1 = new Label { Text = lo, ForeColor = Look.Faint, Font = Look.F(7.5f), AutoSize = false, Location = new Point(X0, y + 41), Size = new Size((w - bw) / 2, 14) };
            var l2 = new Label { Text = hi, ForeColor = Look.Faint, Font = Look.F(7.5f), AutoSize = false, Location = new Point(X0 + (w - bw) / 2, y + 41), Size = new Size((w - bw) / 2 - 6, 14), TextAlign = ContentAlignment.TopRight };
            editor.Controls.Add(l1); editor.Controls.Add(l2);
            tip.SetToolTip(s, tipText); tip.SetToolTip(n, tipText);
            y += 60;
        }

        void Hook(ValueSlider s, NumBox n, string key, string label, Action<SectionParam, double> set)
        {
            Action<double> apply = delegate(double v)
            {
                int i = ed.SelectedSection;
                if (i < 0) return;
                ed.Edit(label, key + i, delegate(TrackProject p) { if (i < p.Sections.Count) set(p.Sections[i], v); });
            };
            s.ValueChanged += delegate { if (!loading && s.UserChange) apply(s.Value); };
            n.ValueChanged += delegate { if (!loading && n.UserChange) apply(n.Value); };
        }

        public void AddSection(bool duplicate)
        {
            var p = ed.Project;
            if (p.Sections.Count >= Limits.MaxSections || p.Road != null) return;
            int at =ed.SelectedSection < 0 ? p.Sections.Count - 1 : ed.SelectedSection;
            ed.Edit(S.Get(duplicate ? "undo.dup" : "undo.add"), null, delegate(TrackProject q)
            {
                SectionParam s = duplicate && at >= 0 ? q.Sections[at].Clone() : new SectionParam { Width = q.Sections[Math.Max(0, at)].Width };
                q.Sections.Insert(at + 1, s);
            });
            ed.SelectedSection = at + 1;
        }
        public void RemoveSection()
        {
            var p = ed.Project;
            int i = ed.SelectedSection;
            if (i < 0 || p.Sections.Count <= Limits.MinSections || p.Road != null) return;
            ed.Edit(S.Get("undo.remove"), null, delegate(TrackProject q) { q.Sections.RemoveAt(i); });
            ed.SelectedSection = Math.Min(i, ed.Project.Sections.Count - 1);
        }
        public void MoveSection(int from, int to)
        {
            if (from == to || from < 0 || to < 0 || ed.Project.Road != null) return;
            ed.Edit(S.Get("undo.move"), null, delegate(TrackProject q)
            {
                var s = q.Sections[from]; q.Sections.RemoveAt(from); q.Sections.Insert(to, s);
            });
            ed.SelectedSection = to;
        }

        public void Load(TrackProject p, TrackGeometry g, int sel)
        {
            loading = true;
            try
            {
                List.Project = p; List.Geo = g; List.Selected = sel;
                List.EnsureVisible(sel); List.Invalidate();
                head.Extra = string.Format(S.Get("sec.count"), p.Sections.Count, Limits.MaxSections); head.Invalidate();
                bool free = p.Road == null;     // a track with its own road keeps its stored sections
                AddB.Enabled = free && p.Sections.Count < Limits.MaxSections;
                DupB.Enabled = free && sel >= 0 && p.Sections.Count < Limits.MaxSections;
                RemoveB.Enabled = free && sel >= 0 && p.Sections.Count > Limits.MinSections;
                UpB.Enabled = free && sel > 0; DownB.Enabled = free && sel >= 0 && sel < p.Sections.Count - 1;
                foreach (Control c in new Control[] { curvy, sharp, width, bank, curvyN, sharpN, widthN, bankN }) c.Enabled = free;
                editor.Visible = sel >= 0;
                if (sel < 0) return;
                var s = p.Sections[sel];
                editHead.Text = string.Format(S.Get("sec.name"), sel + 1); editHead.Invalidate();
                curvy.Value = Math.Round(s.Curvy * 100); curvyN.Value = Math.Round(s.Curvy * 100);
                sharp.Value = Math.Round(s.Sharpness * 100); sharpN.Value = Math.Round(s.Sharpness * 100);
                width.Value = Math.Round(s.Width * 100); widthN.Value = Math.Round(s.Width * 100);
                bank.Value = Math.Round(s.Bank * 100); bankN.Value = Math.Round(s.Bank * 100);
                foreach (var sl in new[] { curvy, sharp, width, bank }) sl.Accent = Look.Section(sel);
                if (g != null && sel < g.SectionStart.Length)
                {
                    int corners = 0; double tight = double.MaxValue;
                    foreach (var c in g.Corners) if (c.Section == sel) { corners++; tight = Math.Min(tight, c.Radius); }
                    info.Text = string.Format(S.Get("sec.info"), Units.Metres(g.SectionEnd[sel] - g.SectionStart[sel]), Units.Km(g.SectionStart[sel]),
                                              corners, corners > 0 ? Units.Metres(tight) : "-");
                }
            }
            finally { loading = false; }
        }
    }
}
