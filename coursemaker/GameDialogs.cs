// GT5 Course Maker: Open from game, Save to game, About and the help window.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Windows.Forms;

namespace Gt5CourseMaker
{
    class DarkDialog : Form
    {
        protected readonly Panel Bar;
        protected override bool ShowWithoutActivation { get { return Program.Screenshot; } }   // --screenshot: off screen, never takes the focus
        public DarkDialog(string title, int w, int h)
        {
            Text = title;
            FormBorderStyle = FormBorderStyle.FixedDialog; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent;
            BackColor = Look.Panel; ForeColor = Look.Text; Font = Look.F(9.5f);
            ClientSize = new Size(w, h);
            Bar = new Panel { Dock = DockStyle.Bottom, Height = 60, BackColor = Look.Nav };
            Controls.Add(Bar);
            KeyPreview = true;
            KeyDown += delegate(object s, KeyEventArgs e) { if (e.KeyCode == Keys.Escape) { DialogResult = DialogResult.Cancel; Close(); } };
            HandleCreated += delegate { Look.DarkTitle(this); };
            var ic = Look.AppIcon(); if (ic != null) Icon = ic;
        }
        protected FlatButton BarButton(string text, bool primary, int right)
        {
            int bw = Math.Max(104, TextRenderer.MeasureText(text, Look.F(9.5f)).Width + 30);
            var b = new FlatButton(text, primary ? Look.Blue : Look.PanelHi, primary ? Look.BlueHot : Look.Hot)
            { Size = new Size(bw, 34), Location = new Point(ClientSize.Width - right - bw, 13) };
            Bar.Controls.Add(b);
            return b;
        }
    }

    // Tiles with the game's pictures of its tracks.
    class TrackGrid : Control
    {
        public List<GameTrack> Tracks = new List<GameTrack>();
        readonly Dictionary<string, Image> pics = new Dictionary<string, Image>();
        public int Selected = -1;
        public string Empty = "";
        public event EventHandler Activated, SelectedChanged;
        int scroll, hot = -1;
        const int TW = 222, TH = 176, Gap = 14;

        public TrackGrid()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            TabStop = true;
        }
        int Cols { get { return Math.Max(1, (Width - Gap) / (TW + Gap)); } }
        int Rows { get { return (Tracks.Count + Cols - 1) / Cols; } }
        int MaxScroll { get { return Math.Max(0, Rows * (TH + Gap) + Gap - Height); } }
        Rectangle Tile(int i)
        {
            int c = i % Cols, r = i / Cols;
            int x0 = (Width - (Cols * (TW + Gap) - Gap)) / 2;
            return new Rectangle(x0 + c * (TW + Gap), Gap + r * (TH + Gap) - scroll, TW, TH);
        }
        Image Pic(GameTrack t)
        {
            string p = t.ThumbL ?? t.ThumbM;
            if (p == null) return null;
            Image im;
            if (!pics.TryGetValue(p, out im)) { im = GameStore.LoadImage(p); pics[p] = im; }
            return im;
        }
        protected override void Dispose(bool disposing)
        {
            if (disposing) foreach (var im in pics.Values) if (im != null) im.Dispose();
            base.Dispose(disposing);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Look.Field);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            if (Tracks.Count == 0)
            {
                Look.Draw(g, Empty, Look.F(10f), new Rectangle(40, 0, Width - 80, Height), Look.Dim, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak);
                return;
            }
            for (int i = 0; i < Tracks.Count; i++)
            {
                var r = Tile(i);
                if (r.Bottom < 0 || r.Y > Height) continue;
                var t = Tracks[i];
                Look.FillRound(g, i == Selected ? Look.Hot : i == hot ? Look.PanelHi : Look.Panel, r, 8);
                if (i == Selected) Look.DrawRound(g, Look.Blue, new RectangleF(r.X + 0.5f, r.Y + 0.5f, r.Width - 1, r.Height - 1), 8, 2f);
                var pr = new Rectangle(r.X + 10, r.Y + 10, r.Width - 20, (r.Width - 20) * 9 / 16);
                using (var b = new LinearGradientBrush(pr, Color.FromArgb(70, 84, 110), Color.FromArgb(44, 52, 70), 90f)) g.FillRectangle(b, pr);
                var im = Pic(t);
                if (im != null) g.DrawImage(im, pr);
                else Look.Draw(g, S.Get("og.nopic"), Look.F(8.5f), pr, Look.Dim, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
                Look.Draw(g, t.Title, Look.F(9.5f, FontStyle.Bold), new Rectangle(r.X + 12, pr.Bottom + 8, r.Width - 24, 18), Look.Text,
                          TextFormatFlags.Left | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix);
                string sub = t.Problem ?? (t.Name + "  ·  " + Units.Km(t.Length) + "  ·  " + t.When.ToString("d MMM yyyy"));
                Look.Draw(g, sub, Look.F(8.5f), new Rectangle(r.X + 12, pr.Bottom + 28, r.Width - 24, 16), t.Problem != null ? Look.Amber : Look.Dim,
                          TextFormatFlags.Left | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix);
            }
        }
        protected override void OnMouseWheel(MouseEventArgs e) { base.OnMouseWheel(e); scroll = Math.Max(0, Math.Min(MaxScroll, scroll - e.Delta / 2)); Invalidate(); }
        int At(Point p) { for (int i = 0; i < Tracks.Count; i++) if (Tile(i).Contains(p)) return i; return -1; }
        protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); int h = At(e.Location); if (h != hot) { hot = h; Invalidate(); } }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = -1; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e); Focus();
            int i = At(e.Location);
            if (i != Selected) { Selected = i; Invalidate(); if (SelectedChanged != null) SelectedChanged(this, EventArgs.Empty); }
        }
        protected override void OnMouseDoubleClick(MouseEventArgs e)
        {
            base.OnMouseDoubleClick(e);
            if (At(e.Location) >= 0 && Activated != null) Activated(this, EventArgs.Empty);
        }
    }

    class OpenFromGameDialog : DarkDialog
    {
        public GameTrack Picked;
        public GameFolder PickedFolder;
        readonly List<GameFolder> folders;
        readonly TrackGrid grid;
        readonly FlatButton open;
        readonly Label where;
        readonly ChoiceBox game;

        public OpenFromGameDialog() : base(S.Get("og.title"), 780, 560)
        {
            folders = GameStore.Folders();
            Controls.Add(new Label { Text = S.Get("og.heading"), Font = Look.F(13f, FontStyle.Bold), AutoSize = true, Location = new Point(22, 18) });
            where = new Label { ForeColor = Look.Dim, AutoSize = false, Location = new Point(22, 52), Size = new Size(480, 20) };
            Controls.Add(where);
            game = new ChoiceBox { Location = new Point(ClientSize.Width - 22 - 250, 20), Size = new Size(250, 28), Visible = folders.Count > 1 };
            foreach (var f in folders) game.Items.Add(f.Label);
            game.SelectedChanged += delegate { Fill(); };
            Controls.Add(game);
            grid = new TrackGrid { Location = new Point(22, 82), Size = new Size(ClientSize.Width - 44, ClientSize.Height - 82 - 60 - 16) };
            Controls.Add(grid);
            var cancel = BarButton(S.Get("btn.cancel"), false, 22);
            open = BarButton(S.Get("og.open"), true, 22 + cancel.Width + 10);
            cancel.Click += delegate { DialogResult = DialogResult.Cancel; Close(); };
            open.Click += delegate { Choose(); };
            grid.Activated += delegate { Choose(); };
            grid.SelectedChanged += delegate { open.Enabled = grid.Selected >= 0; };
            var note = new Label { Text = S.Get("og.note"), ForeColor = Look.Dim, Font = Look.F(8.5f), AutoSize = false,
                                   Location = new Point(22, 8), Size = new Size(ClientSize.Width - open.Width - cancel.Width - 70, 44), TextAlign = ContentAlignment.MiddleLeft };
            Bar.Controls.Add(note);
            Fill();
        }

        void Fill()
        {
            GameFolder f = folders.Count > 0 ? folders[Math.Max(0, game.Selected)] : null;
            PickedFolder = f;
            if (GameStore.Gt5Dir == null) { where.Text = S.Get("og.nogame"); grid.Empty = S.Get("og.nogame.long"); }
            else if (f == null) { where.Text = S.Get("og.nosave"); grid.Empty = S.Get("og.nosave.long"); }
            else
            {
                where.Text = f.Label + "   " + Path.Combine("hdd0", Path.Combine("game", Path.Combine(f.TitleId, Path.Combine("USRDIR", "course"))));
                grid.Empty = S.Get("og.empty");
            }
            grid.Tracks = GameStore.Tracks(f);
            grid.Selected = grid.Tracks.Count > 0 ? 0 : -1;
            open.Enabled = grid.Selected >= 0;
            grid.Invalidate();
        }

        void Choose()
        {
            if (grid.Selected < 0) return;
            var t = grid.Tracks[grid.Selected];
            if (t.Problem != null) { CalmBox.Problem(this, string.Format(S.Get("err.opengame"), t.Name, t.Problem)); return; }
            Picked = t;
            DialogResult = DialogResult.OK; Close();
        }
    }

    // Where the track goes: over one of the game's tracks (the one it was opened from, at first), or into a new place
    // in the game's track list (that needs the install's track helper, which adds the list entry).
    class SaveToGameDialog : DarkDialog
    {
        public GameFolder Folder;
        public int Slot = -1;
        public bool Replace;
        readonly List<GameFolder> folders;
        readonly ChoiceBox game, replaceWhich;
        readonly Segmented mode;
        readonly Label target, keepNote;
        readonly FlatButton save;
        readonly TrackProject project;
        List<GameTrack> tracks = new List<GameTrack>();
        readonly Bitmap thumb;
        bool loading;

        public SaveToGameDialog(TrackProject p, TrackGeometry g) : base(S.Get("sg.title"), 660, 550)
        {
            project = p;
            folders = GameStore.Folders();
            thumb = Thumbs.Render(g, Thumbs.LW, Thumbs.LH);
            Controls.Add(new Label { Text = S.Get("sg.heading"), Font = Look.F(13f, FontStyle.Bold), AutoSize = true, Location = new Point(22, 18) });
            var pic = new Control { Location = new Point(22, 60), Size = new Size(Thumbs.LW / 2 + 40, (Thumbs.LW / 2 + 40) * 9 / 16) };
            pic.Paint += delegate(object s, PaintEventArgs e)
            {
                var gr = e.Graphics; gr.SmoothingMode = SmoothingMode.AntiAlias; gr.InterpolationMode = InterpolationMode.HighQualityBicubic;
                var r = new Rectangle(0, 0, pic.Width, pic.Height);
                using (var b = new LinearGradientBrush(r, Color.FromArgb(70, 84, 110), Color.FromArgb(44, 52, 70), 90f)) gr.FillRectangle(b, r);
                gr.DrawImage(thumb, r);
            };
            Controls.Add(pic);
            int x = pic.Right + 22, w = ClientSize.Width - x - 22, y = 62;
            Controls.Add(new Label { Text = p.Title == "" ? S.Get("app.untitled") : p.Title, Font = Look.F(11f, FontStyle.Bold), AutoSize = false,
                                     Location = new Point(x, y), Size = new Size(w, 22), UseMnemonic = false });
            y += 26;
            string what = p.Road != null ? S.Get(p.Road.Circuit != null ? "sg.what.circuit" : p.Road.FromPreview ? "sg.what.made" : p.Road.Edited ? "sg.what.edited" : "sg.what.game") : S.Get("sg.what.preview");
            Controls.Add(new Label { Text = string.Format(S.Get("sg.summary"), S.Get(p.Circuit ? "set.circuit" : "set.p2p.exp"), Units.Km(g.Length), what),
                                     ForeColor = Look.Dim, AutoSize = false, Location = new Point(x, y), Size = new Size(w, 60) });
            y = 210;
            Controls.Add(new Caption(S.Get("sg.game")) { Location = new Point(22, y), Size = new Size(120, 28) });
            game = new ChoiceBox { Location = new Point(150, y), Size = new Size(ClientSize.Width - 172, 28) };
            foreach (var f in folders) game.Items.Add(f.Label);
            Controls.Add(game); y += 40;
            Controls.Add(new Caption(S.Get("sg.as")) { Location = new Point(22, y), Size = new Size(120, 30) });
            mode = new Segmented { Options = new[] { S.Get("sg.replace"), S.Get("sg.new") }, Location = new Point(150, y), Size = new Size(ClientSize.Width - 172, 30) };
            Controls.Add(mode); y += 40;
            replaceWhich = new ChoiceBox { Location = new Point(150, y), Size = new Size(ClientSize.Width - 172, 28) };
            Controls.Add(replaceWhich); y += 38;
            target = new Label { ForeColor = Look.Dim, AutoSize = false, Location = new Point(150, y), Size = new Size(ClientSize.Width - 172, 40), UseMnemonic = false };
            Controls.Add(target); y += 44;
            bool shaped = p.Road == null || p.Road.Edited || p.Road.FromPreview;
            keepNote = new Label { Text = shaped ? S.Get("sg.keepnote") : "", ForeColor = Look.Amber, Font = Look.F(8.5f), AutoSize = false,
                                   Location = new Point(22, y), Size = new Size(ClientSize.Width - 44, 40) };
            Controls.Add(keepNote); y += 46;
            Controls.Add(new Label { Text = S.Get("sg.mapnote"), ForeColor = Look.Dim, Font = Look.F(8.5f), AutoSize = false,
                                     Location = new Point(22, y), Size = new Size(ClientSize.Width - 44, 40) });

            var cancel = BarButton(S.Get("btn.cancel"), false, 22);
            save = BarButton(S.Get("sg.save"), true, 22 + cancel.Width + 10);
            cancel.Click += delegate { DialogResult = DialogResult.Cancel; Close(); };
            save.Click += delegate { Confirm(); };
            AcceptButton = save;
            game.SelectedChanged += delegate { Fill(); };
            mode.SelectedChanged += delegate { if (!loading) Show2(); };
            replaceWhich.SelectedChanged += delegate { if (!loading) Show2(); };

            // At first: the game folder and the track this one was opened from.
            string[] origin = (p.Origin ?? "").Split('/');
            for (int i = 0; i < folders.Count; i++) if (origin.Length == 2 && folders[i].TitleId == origin[0]) game.Selected = i;
            Fill();
        }

        protected override void Dispose(bool disposing) { if (disposing) thumb.Dispose(); base.Dispose(disposing); }

        void Fill()
        {
            loading = true;
            Folder = folders.Count > 0 ? folders[Math.Max(0, game.Selected)] : null;
            tracks = GameStore.Tracks(Folder);
            replaceWhich.Items.Clear();
            int pick = 0;
            string[] origin = (project.Origin ?? "").Split('/');
            for (int i = 0; i < tracks.Count; i++)
            {
                var t = tracks[i];
                replaceWhich.Items.Add(t.Name + "   " + t.Title + (t.Problem == null ? "   " + Units.Km(t.Length) : ""));
                if (Folder != null && origin.Length == 2 && origin[0] == Folder.TitleId && origin[1] == t.Name) pick = i;
            }
            replaceWhich.Selected = pick; replaceWhich.Invalidate();
            // A new place needs the helper; without one (or with no track to replace) only the other way is open.
            mode.Selected = tracks.Count == 0 ? 1 : 0;
            if (project.Road != null && project.Road.Circuit != null && CourseHelper.Available) mode.Selected = 1;  // a real circuit: keep the base track, add it beside
            mode.Invalidate();
            loading = false;
            Show2();
        }

        void Show2()
        {
            if (mode.Selected == 1 && !CourseHelper.Available && tracks.Count > 0) { mode.Selected = 0; mode.Invalidate(); }
            Replace = mode.Selected == 0;
            replaceWhich.Visible = Replace && tracks.Count > 0;
            Slot = -1;
            if (Folder == null) target.Text = S.Get(GameStore.Gt5Dir == null ? "og.nogame" : "og.nosave");
            else if (Replace && tracks.Count == 0) target.Text = S.Get("sg.nothing");
            else if (Replace)
            {
                var t = tracks[Math.Max(0, Math.Min(tracks.Count - 1, replaceWhich.Selected))];
                Slot = t.Slot;
                target.Text = string.Format(S.Get("sg.target.replace"), t.Name);
            }
            else if (!CourseHelper.Available) target.Text = S.Get("sg.nohelper.short");
            else
            {
                Slot = GameStore.FreeSlot(Folder);
                target.Text = Slot < 0 ? S.Get("sg.full") : S.Get("sg.target.new");
            }
            save.Enabled = Slot >= 0;
        }

        void Confirm()
        {
            if (Slot < 0) return;
            if (Replace && File.Exists(GameStore.PwyPath(Folder, Slot)))
            {
                var t = tracks.Find(delegate(GameTrack q) { return q.Slot == Slot; });
                int a = CalmBox.Ask(this, S.Get("sg.title"), string.Format(S.Get("sg.ask"), t != null ? t.Title : "course" + Slot.ToString("0000"), "course" + Slot.ToString("0000")),
                                    new[] { S.Get("sg.replace.yes"), S.Get("btn.cancel") }, 1, false);
                if (a != 0) return;
            }
            DialogResult = DialogResult.OK; Close();
        }
    }

    class AboutBox : DarkDialog
    {
        public AboutBox() : base(S.Get("about.title"), 500, 330)
        {
            var logo = new Control { Location = new Point(26, 26), Size = new Size(64, 64) };
            logo.Paint += delegate(object s, PaintEventArgs e)
            {
                e.Graphics.Clear(Look.Panel);
                var ic = Look.AppIcon();
                if (ic != null) { e.Graphics.DrawIcon(ic, new Rectangle(0, 0, 64, 64)); ic.Dispose(); }
            };
            Controls.Add(logo);
            Controls.Add(new Label { Text = S.Get("app.name"), Font = Look.F(15f, FontStyle.Bold), AutoSize = true, Location = new Point(106, 28) });
            Controls.Add(new Label { Text = string.Format(S.Get("about.version"), Program.Version), ForeColor = Look.Dim, AutoSize = true, Location = new Point(108, 62) });
            Controls.Add(new Label { Text = S.Get("about.text"), AutoSize = false, Location = new Point(28, 108), Size = new Size(ClientSize.Width - 56, 150), ForeColor = Look.Text });
            var close = BarButton(S.Get("btn.close"), true, 22);
            close.Click += delegate { Close(); };
            AcceptButton = close;
        }
    }

    class HelpBox : DarkDialog
    {
        public HelpBox() : base(S.Get("help.title"), 620, 560)
        {
            Controls.Add(new Label { Text = S.Get("help.heading"), Font = Look.F(13f, FontStyle.Bold), AutoSize = true, Location = new Point(22, 18) });
            Controls.Add(new Label { Text = S.Get("help.text"), AutoSize = false, Location = new Point(24, 56), Size = new Size(ClientSize.Width - 48, 190), ForeColor = Look.Text });
            Controls.Add(new Heading(S.Get("help.keys")) { Location = new Point(24, 252), Size = new Size(ClientSize.Width - 48, 24) });
            string[] keys = S.Get("help.keylist").Split('\n');
            int y = 284;
            foreach (var k in keys)
            {
                var parts = k.Split('|');
                if (parts.Length < 2) continue;
                Controls.Add(new Label { Text = parts[0], Font = Look.F(9f, FontStyle.Bold), ForeColor = Look.BlueHot, AutoSize = false, Location = new Point(24, y), Size = new Size(170, 19) });
                Controls.Add(new Label { Text = parts[1], ForeColor = Look.Dim, AutoSize = false, Location = new Point(200, y), Size = new Size(ClientSize.Width - 224, 19) });
                y += 19;
            }
            var close = BarButton(S.Get("btn.close"), true, 22);
            close.Click += delegate { Close(); };
            AcceptButton = close;
        }
    }
}
