// The livery editor's window: the car all over it, and over the car the layers at the left, what can be added at the foot (each opens a drawer of
// drawings), and at the right what the picked layer has. Everything is changed on the car itself.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using System.Windows.Threading;
using Path = System.IO.Path;

namespace Gt5Launcher
{
    class PaintEditor
    {
        public readonly PaintDoc D; public PaintStage Stage; public Layer L; readonly Shell s; readonly Hub A; readonly PaintBody body; readonly StackPanel list = new StackPanel(), props = new StackPanel { Width = 220 }; Border left, right, drawer, line; Grid all; StackPanel kinds; PaintTurn turn; IconBtn back, forth; TextBlock title;
        readonly Dictionary<string, PaintKind> tile = new Dictionary<string, PaintKind>(); readonly HashSet<int> open = new HashSet<int>(); string drawn = "", number = "27"; bool swap, gone, paint; int which, design = -1, mix, tried = -1; Color a = Ui.Rgb(0xE1222B), b = Ui.Rgb(0xF7F7F4); PaintLook small, side;
        public Action<PaintDoc> Saved = delegate { }, Left = delegate { };
        public PaintEditor(Shell s, PaintDoc d, PaintBody body) { this.s = s; A = s.A; D = d; this.body = body; }
        // What isn't saved is kept every few seconds, and when the window goes without a question (the launcher is closed).
        public string Draft; string draft1 = ""; bool dropped; DispatcherTimer keeps;
        void Keep()
        {
            if (A.Look && !A.Writes) return; try { if (!D.Changed || dropped) { PaintDraft.Drop(Draft); Draft = null; draft1 = ""; return; } string t = D.Text(); if (t == draft1) return; if (Draft == null) Draft = PaintDraft.Room(A.P); PaintDraft.Keep(Draft, D); draft1 = t; } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); }
        }

        static Border Glass(UIElement inside, Thickness air) { return new Border { Background = Ui.Glass, CornerRadius = new CornerRadius(10), Padding = air, Child = inside }; }
        public void Show()
        {
            Stage = new PaintStage(D, body) { PadLeft = 232, PadRight = 256, PadBottom = 84, CornerRadius = new CornerRadius(9), AllowDrop = true }; Stage.Goes = Goes; Stage.Chose += delegate { paint = false; swap = false; Fill(); }; Stage.Done += Rows; Stage.Moved += Follow; Stage.Menu = delegate (Point p) { Menu(new Rect(Stage.TranslatePoint(p, s), new Size(1, 1))); };
            Stage.Words += delegate { foreach (var c in props.Children) { var f = c as Field; if (f == null) continue; s.Put(f, false); f.Box.Focus(); f.Box.SelectAll(); return; } }; Stage.Drop += delegate (object o, DragEventArgs e) { var f = e.Data.GetData(DataFormats.FileDrop) as string[]; if (f != null) foreach (string x in f) Own(x); };
            all = new Grid(); all.Children.Add(Stage);

            title = Ui.Big(D.Title != "" ? D.Title : D.CarName != "" ? D.CarName : T.Get("le.new"), 25, Ui.Text); title.MaxWidth = 520; title.HorizontalAlignment = HorizontalAlignment.Left; title.VerticalAlignment = VerticalAlignment.Top; title.Margin = new Thickness(20, 13, 0, 0); title.IsHitTestVisible = false; all.Children.Add(title);
            var ends = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(0, 12, 12, 0) }; all.Children.Add(ends);
            back = new IconBtn(PaintIcons.Back, T.Get("le.undo"), 36, delegate { Undo(false); }); forth = new IconBtn(PaintIcons.Forth, T.Get("le.redo"), 36, delegate { Undo(true); }); var save = new Btn(T.Get("b.save"), Look2.Main, delegate { Save(null); }) { Height = 36, Margin = new Thickness(10, 0, 8, 0) }; foreach (var x in new Stop[] { back, forth, save, new IconBtn(Ui.Cross, T.Get("w.close"), 36, delegate { Leave(); }) }) { x.ToolTip = x is IconBtn ? x.Say : null; ends.Children.Add(x); }

            left = Glass(new Scroll(list), new Thickness(6)); left.Width = 216; left.HorizontalAlignment = HorizontalAlignment.Left; left.VerticalAlignment = VerticalAlignment.Top; left.Margin = new Thickness(12, 58, 0, 118); list.Margin = new Thickness(0, 0, 6, 0); all.Children.Add(left);
            line = new Border { Height = 3, Background = Ui.Red, CornerRadius = new CornerRadius(1.5), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Width = 200, Visibility = Visibility.Collapsed, IsHitTestVisible = false }; all.Children.Add(line);
            right = Glass(new Scroll(props), new Thickness(12, 10, 8, 10)); right.Width = 244; right.HorizontalAlignment = HorizontalAlignment.Right; right.VerticalAlignment = VerticalAlignment.Top; right.Margin = new Thickness(0, 58, 12, 14); props.HorizontalAlignment = HorizontalAlignment.Left; all.Children.Add(right);

            turn = new PaintTurn(Stage) { HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(14, 0, 0, 14) }; all.Children.Add(turn); Stage.Turned = turn.InvalidateVisual;
            kinds = new StackPanel { Orientation = Orientation.Horizontal }; foreach (string k in new[] { "design", "stripe", "shape", "pattern", "sticker", "number", "text", "picture" }) { string kind = k; var t = new PaintKind(T.Get(k == "pattern" || k == "sticker" ? "pt." + k : "le." + k), Sample(k), delegate { if (kind == "picture") Browse(); else Open(drawn == kind && !swap ? "" : kind, false); }); tile[k] = t; kinds.Children.Add(t); }
            var foot = Glass(kinds, new Thickness(6)); foot.HorizontalAlignment = HorizontalAlignment.Center; foot.VerticalAlignment = VerticalAlignment.Bottom; foot.Margin = new Thickness(0, 0, 0, 12); all.Children.Add(foot); foot.SizeChanged += delegate { Aside(foot); }; Stage.SizeChanged += delegate { Aside(foot); };
            drawer = Glass(null, new Thickness(12, 12, 8, 7)); drawer.HorizontalAlignment = HorizontalAlignment.Center; drawer.VerticalAlignment = VerticalAlignment.Bottom; drawer.Margin = new Thickness(0, 0, 0, 96); drawer.Visibility = Visibility.Collapsed; all.Children.Add(drawer);

            Fill(); L = s.Sheet3(D.CarName != "" ? D.CarName : T.Get("le.new"), all, Ui.Text, 2600, 1800, delegate { gone = true; if (keeps != null) keeps.Stop(); Keep(); Left(D); }); if (!Ui.Still) { keeps = new DispatcherTimer { Interval = TimeSpan.FromSeconds(8) }; keeps.Tick += delegate { Keep(); }; keeps.Start(); } L.Box.VerticalAlignment = VerticalAlignment.Stretch; L.Box.Margin = new Thickness(14); var frame = L.Box as Border; var in1 = frame == null ? null : frame.Child as Grid; if (in1 != null && in1.Children.Count > 1) in1.Children.RemoveAt(1);
            L.Stays = true; L.Keys = Keys; L.Back = Step; s.Put(Stage, s.ByKeys); Stage.SizeChanged += delegate { if (!sized && Stage.ActualWidth > 50) { sized = true; Stage.Whole1(); } }; if (D.L.Count == 0 && !D.Painted) Open("design", false);
        }
        bool sized;
        // In the middle, but in a narrow window not under what the picked layer has.
        void Aside(FrameworkElement foot) { double over = (Stage.ActualWidth + foot.ActualWidth) / 2 - (Stage.ActualWidth - 256 - 10); var m = new Thickness(0, 0, over > 0 ? 2 * over : 0, 12); if (foot.Margin != m) foot.Margin = m; }

        // -- closing --
        bool Step()
        {
            if (Stage.Pipette != null) { Stage.Pipette = null; return true; } if (Stage.Hold > 0) { Stage.Held(0); return true; } if (drawn != "") { Open("", false); s.Put(Stage, s.ByKeys); return true; } if (s.Current != Stage && s.ByKeys) { s.Put(Stage, true); return true; } if (D.Sel.Count > 0) { D.Pick(null, false, false); paint = false; Fill(); return true; } Leave(); return true;
        }
        public void Leave()
        {
            if (!D.Changed) { s.Close(L); return; } bool stay = false; Layer q = null; q = s.Ask(T.Get("le.keep"), null, T.Get("b.save"), T.Get("le.drop"), delegate { Save(delegate { s.Close(L); }); }, delegate { if (stay) return; dropped = true; s.Close(L); }); q.Stays = true; q.Back = delegate { stay = true; s.Close(q); return true; };
        }
        public void Save(Action then)
        {
            Func<string, bool> go = delegate (string n)
            {
                try { if (D.Dir == null) { D.Dir = Liveries.Room(A.P, n); D.Title = n; title.Text = n; } if (!A.Look) { D.Write(); try { File.WriteAllBytes(Path.Combine(D.Dir, "card.png"), PaintCars.Png(Stage.Card(672, 378))); } catch { } } D.Changed = false; Keep(); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); A.Say(T.Get("e.oops")); return false; }
                Saved(D); if (then != null) then(); return true;
            };
            if (D.Dir != null) { go(D.Title); return; } Sheets.Type(s, T.Get("le.name"), D.Title != "" ? D.Title : D.CarName, "", 60, T.Get("b.save"), delegate (string n) { A.Later(delegate { go(n); }); return true; });
        }

        // -- the steps, the keys --
        void Undo(bool on) { Stage.Held(0); if (on ? D.Forth() : D.Back()) { tried = -1; Fill(); } }
        void Arrows() { back.IsEnabled = D.CanBack; back.Opacity = D.CanBack ? 1 : 0.35; forth.IsEnabled = D.CanForth; forth.Opacity = D.CanForth ? 1 : 0.35; }
        bool Goes(NavKey k)
        {
            Stop to = null; if (k == NavKey.Left) to = First(left); else if (k == NavKey.Down) to = drawn != "" ? First(drawer) : First(kinds); else if (k == NavKey.Right) to = right.Visibility == Visibility.Visible ? First(right) : back; else if (k == NavKey.Up) to = back.IsEnabled ? back : null; if (to == null) return true; s.Put(to, true); return true;
        }
        static Stop First(FrameworkElement e) { var l = new List<Stop>(); Ui.Stops(e, l); return l.Count > 0 ? l[0] : null; }
        static List<PaintLayer> clip = new List<PaintLayer>();
        public bool Keys(Key k, bool ctrl, bool shift)
        {
            if (ctrl) switch (k)
            {
                case Key.Z: Undo(shift); return true; case Key.Y: Undo(true); return true; case Key.S: Save(null); return true; case Key.D: Twice(); return true; case Key.G: if (shift) Untie(); else Tie(); return true; case Key.A: D.Sel.Clear(); foreach (var p in D.L) if (!p.Locked && !p.Off) D.Sel.Add(p); paint = false; Fill(); return true;
                case Key.C: case Key.X: if (D.Sel.Count > 0) { clip = D.Sel.ConvertAll(delegate (PaintLayer p) { return p.Copy(); }); if (k == Key.X) { D.Remove(); Fill(); } } return true;
                case Key.V: if (clip.Count == 0) return true; D.Twice(clip.FindAll(delegate (PaintLayer p) { return p.Kind != "picture" || D.Picture(p.What) != null; }), 0.04); Fill(); return true;
            }
            // With the mouse a layer is moved by the arrows right away; with the keyboard after Enter.
            if (s.Current == Stage && !s.ByKeys && Stage.Hold == 0 && D.Sel.Count > 0 && (k == Key.Left || k == Key.Right || k == Key.Up || k == Key.Down)) { Stage.Held(1); Stage.Key(k, ctrl, shift); Stage.Held(0); return true; }
            if (k == Key.OemOpenBrackets || k == Key.OemCloseBrackets) { D.Order(k == Key.OemCloseBrackets ? 1 : -1); Fill(); return true; } if (ctrl) return s.Current == Stage && Stage.Key(k, ctrl, shift);
            if (k == Key.Delete && D.Sel.Count > 0) { D.Remove(); Stage.Held(0); Fill(); return true; } if (k >= Key.D1 && k <= Key.D5) { Stage.See(new[] { PaintSide.Left, PaintSide.Right, PaintSide.Top, PaintSide.Front, PaintSide.Back }[k - Key.D1]); return true; }
            return s.Current == Stage && Stage.Key(k, ctrl, shift);
        }
        void Menu(Rect at)
        {
            var m = new List<Entry>(); m.Add(new Entry(T.Get("le.twice"), Twice)); bool one = D.Sel.Count == 1, tied = D.Sel.Count > 0 && D.Sel.TrueForAll(delegate (PaintLayer p) { return p.Group > 0 && p.Group == D.Sel[0].Group; }); if (D.Sel.Count > 1 && !tied) m.Add(new Entry(T.Get("pt.tie"), Tie)); if (tied) m.Add(new Entry(T.Get("pt.untie"), Untie)); m.Add(new Entry(T.Get("le.up"), delegate { D.Order(1); Fill(); })); m.Add(new Entry(T.Get("le.down"), delegate { D.Order(-1); Fill(); }));
            if (one && D.Now.On != "around") m.Add(new Entry(T.Get("pt.around"), delegate { var p = D.Now; Change("", delegate { if (!p.Side.Flank) { p.X = (body.Lo[2] + body.Hi[2]) / 2; p.Y = body.Height / 2; } p.On = "around"; p.Both = false; }); Fill(); })); else if (one) m.Add(new Entry(T.Get("pt.sides"), delegate { var p = D.Now; Change("", delegate { p.On = "left"; p.Both = true; }); Fill(); }));
            if (one) { var p = D.Now; m.Add(new Entry(T.Get(p.Cut ? "pt.uncut" : "pt.cut"), delegate { Change("", delegate { p.Cut = !p.Cut; }); Fill(); })); } m.Add(null); m.Add(new Entry(T.Get("b.delete"), delegate { D.Remove(); Fill(); })); s.OpenMenu(at, 220, m);
        }
        void Twice() { D.Twice(new List<PaintLayer>(D.Sel), 0.05); Fill(); } void Tie() { D.Bind(); Fill(); } void Untie() { D.Unbind(); Fill(); }

        // -- everything as it is now --
        void Change(string what, Action x) { D.Step(what); x(); tried = -1; Stage.Again(false); Arrows(); }
        void Each(string what, Action<PaintLayer> x) { Change(what, delegate { foreach (var p in D.Sel) if (!p.Locked) x(p); }); }
        public void Fill() { if (gone) return; Rows(); Props(); Stage.Again(false); }
        void Follow() { Numbers(); Arrows(); }

        // -- the layers --
        readonly List<PaintRow> rows = new List<PaintRow>();
        string Name(PaintLayer p) { return p.Text != "" && (p.Kind == "text" || p.Kind == "number") ? p.Text : p.Kind == "picture" ? Path.GetFileNameWithoutExtension(p.What) : T.Get(p.Kind == "pattern" || p.Kind == "sticker" ? "pt." + p.Kind : "le." + p.Kind); }
        void Rows()
        {
            Arrows(); int had = s.Current is PaintRow ? rows.IndexOf((PaintRow)s.Current) : -1; bool keys = s.ByKeys; list.Children.Clear(); rows.Clear();
            for (int i = D.L.Count - 1; i >= 0; i--)
            {
                var p = D.L[i]; if (p.Group == 0) { Row(p, 0, i); continue; } int lo = i; while (lo > 0 && D.L[lo - 1].Group == p.Group) lo--; int g = p.Group; bool wide = open.Contains(g); var many = D.L.GetRange(lo, i - lo + 1); bool off = many.TrueForAll(delegate (PaintLayer q) { return q.Off; }), held = many.TrueForAll(delegate (PaintLayer q) { return q.Locked; });
                var r = new PaintRow(many.TrueForAll(delegate (PaintLayer q) { return q.Name == "design"; }) ? T.Get("le.design") : T.Get("pt.group"), Side(many), null, off, held, 0, delegate { Change("", delegate { foreach (var q in many) q.Off = !off; }); Fill(); }, delegate { Change("", delegate { foreach (var q in many) q.Locked = !held; }); Fill(); }, delegate { if (!open.Remove(g)) open.Add(g); Rows(); }, wide) { P = p, Whole = true, Lo = lo, Hi = i, Chosen = D.Sel.Count > 1 && many.TrueForAll(D.Sel.Contains) }; Put(r); if (wide) for (int k = i; k >= lo; k--) Row(D.L[k], 14, k); i = lo;
            }
            var c = new PaintRow(T.Get("pt.paint"), Flat(D.Painted ? D.Coat : Color.FromArgb(0, 0, 0, 0)), null, false, false, 0, null, null, null, false) { Chosen = paint && D.Sel.Count == 0, Lo = -1, Hi = -1 }; c.Picks = delegate { D.Pick(null, false, false); paint = true; Fill(); }; list.Children.Add(c); rows.Add(c); if (had >= 0) s.Put(rows[Math.Min(had, rows.Count - 1)], keys);
        }
        void Row(PaintLayer p, double inset, int at) { var t = p.Copy(); if (t.Kind == "stripe") t.W = Math.Min(t.W, t.H * 3.2); Put(new PaintRow(Name(p), PaintArt.Small(t, D, 72, 44), Under(p), p.Off, p.Locked, inset, delegate { Change("", delegate { p.Off = !p.Off; }); Fill(); }, delegate { Change("", delegate { p.Locked = !p.Locked; }); Fill(); }, null, false) { P = p, Lo = at, Hi = at, Quiet = inset > 0 && D.Sel.Count > 1, Chosen = D.Sel.Contains(p) }); }
        void Put(PaintRow r)
        {
            rows.Add(r); list.Children.Add(r); r.Menu = delegate { Rect at = Ui.Where(r, s); if (!at.IsEmpty) Menu(new Rect(at.Right + 6, at.Top - 4, 1, 1)); }; r.Drags = Carry; r.Moves = delegate (int way) { D.Pick(r.P, false, !r.Whole); D.Order(way); Fill(); return true; }; r.Twice = delegate { Stage.Face(r.P); };
            r.Picks = delegate (bool ctrl, bool shift) { paint = false; swap = false; if (shift && D.Sel.Count > 0) { int from = D.L.IndexOf(D.Sel[0]), to = D.L.IndexOf(r.P), lo = Math.Min(from, to), hi = Math.Max(from, to); D.Sel.Clear(); for (int i = lo; i <= hi; i++) foreach (var m in D.Mates(D.L[i])) if (!D.Sel.Contains(m)) D.Sel.Add(m); } else D.Pick(r.P, ctrl, !r.Whole); Fill(); };
        }
        void Carry(PaintRow r, MouseEventArgs e, int what)
        {
            double y = e.GetPosition(list).Y; int to = 0; double at = 0; PaintLayer over = null; foreach (var x in rows) { double top = x.TranslatePoint(new Point(0, 0), list).Y; if (x.Lo < 0) { if (to == 0 && at == 0) at = top; break; } if (y < top + x.ActualHeight / 2) { to = x.Hi + 1; at = top; over = x.P; break; } to = x.Lo; at = top + x.ActualHeight; over = null; }
            if (what == 1) { line.Visibility = Visibility.Visible; Point q = list.TranslatePoint(new Point(2, at - 2), all); line.Margin = new Thickness(q.X, Math.Max(58, q.Y), 0, 0); return; } line.Visibility = Visibility.Collapsed; if (!r.Chosen) D.Pick(r.P, false, !r.Whole); var moved = new List<PaintLayer>(D.Sel); D.Drop(to); paint = false;
            // Out of its group, or into the one it was let go in.
            int lo = D.L.IndexOf(moved[0]), hi = D.L.IndexOf(moved[moved.Count - 1]), g = lo > 0 && hi + 1 < D.L.Count && D.L[lo - 1].Group == D.L[hi + 1].Group ? D.L[lo - 1].Group : 0; bool whole = moved.TrueForAll(delegate (PaintLayer m) { return m.Group == moved[0].Group; }) && moved[0].Group > 0 && D.Mates(moved[0]).Count == moved.Count; if (!whole || g > 0) foreach (var m in moved) m.Group = g; Fill();
        }
        // What a small drawing lies on: something it can be seen on.
        static Brush Under(PaintLayer p) { return p.Kind == "picture" || p.Kind == "sticker" ? null : p.Kind == "number" && p.What != "none" ? null : Lum(p.A) < 0.13 ? Ui.Knob : null; }
        static ImageSource Flat(Color c) { var g = new DrawingGroup(); using (var dc = g.Open()) dc.DrawRectangle(c.A == 0 ? PaintSwatch.Back(Color.FromArgb(0, 0, 0, 0)) : new SolidColorBrush(c), null, new Rect(0, 0, 42, 28)); g.Freeze(); return new DrawingImage(g); }
        // Some layers on the car, small: from its left side, or a little from the front.
        ImageSource Side(IList<PaintLayer> l) { if (side == null) { side = new PaintLook(body) { Yaw = 58, Pitch = 16, Far = body.Length * 1.32, Ty = body.Height * 0.42, Tz = (body.Lo[2] + body.Hi[2]) / 2 }; side.Size(84, 56); side.Stand(0, 0); } side.Wear(D); side.Draw(PaintArt.Rays(D, l, 40), false); return side.Bitmap(); }
        ImageSource Car(IList<PaintLayer> l, Color coat) { const int W = 236, H = 132; if (small == null) { small = new PaintLook(body) { Yaw = 42, Pitch = 15, Far = body.Length * 1.42 + 0.2, Ty = body.Height * 0.42, Tz = (body.Lo[2] + body.Hi[2]) / 2 }; small.Size(W, H); small.Stand(0, 0); } small.Coat = coat; small.Draw(PaintArt.Rays(D, l, 90), false); return small.Bitmap(); }

        // -- the drawers --
        ImageSource Sample(string k)
        {
            var p = new PaintLayer { Kind = k, A = Ui.Rgb(0xF6F0E4), B = Ui.Rgb(0xE1222B), W = 0.5, H = 0.3 };
            if (k == "design") { p.Kind = "pattern"; p.What = "flames"; p.A = Ui.Rgb(0xF7A81B); return PaintArt.Small(p, null, 48, 30); } if (k == "stripe") p.What = "sweep"; else if (k == "shape") { p.What = "star"; p.A = Ui.Rgb(0xFFDD2E); p.W = 0.3; } else if (k == "pattern") { p.What = "shards"; }
            else if (k == "sticker") p = PaintStickers.New("chili"); else if (k == "number") { p.What = "disc"; p.Text = "7"; p.Font = "#block"; p.B = Ui.Rgb(0x15181F); p.W = 0.3; } else if (k == "text") { p.Text = "Abc"; p.Font = "Segoe Script"; p.W = 0.3 * PaintArt.Ratio(p, null); } else return Landscape(); return PaintArt.Small(p, null, 48, 30);
        }
        static ImageSource Landscape() { var g = new DrawingGroup(); using (var dc = g.Open()) { dc.DrawRoundedRectangle(new SolidColorBrush(Ui.Rgb(0x7FD0F2)), null, new Rect(0, 0, 44, 30), 4, 4); dc.DrawEllipse(new SolidColorBrush(Ui.Rgb(0xFFDD2E)), null, new Point(33, 9), 4.5, 4.5); dc.DrawGeometry(new SolidColorBrush(Ui.Rgb(0x3FA84A)), null, Geometry.Parse("M0,26 L14,11 L24,21 L30,16 L44,27 C44,29 43,30 40,30 L4,30 C1,30 0,29 0,26 Z")); } return new DrawingImage(g); }
        public void Open(string kind, bool change)
        {
            foreach (var x in tile) x.Value.Active = x.Key == kind && !change; if (kind == "" || drawn != kind || swap != change) drawer.Child = null; drawn = kind; swap = change; if (kind == "") { drawer.Visibility = Visibility.Collapsed; Stage.Room(84); return; } var w = new WrapPanel(); double each = 58; var top = new StackPanel(); FrameworkElement now = null; double high = 0;
            Color x1 = a, x2 = b; if (swap && D.Now != null) { x1 = D.Now.A; x2 = D.Now.B; } var dark = Lum(x1) < 0.13 ? Ui.Knob : null;
            if (kind == "design")
            {
                for (int i = 0; i < PaintDesigns.All.Length; i++) { int k = i; each = 122; int[] c = PaintDesigns.Colours(i, mix); w.Children.Add(new PaintTile(Car(PaintDesigns.Of(i, body, c, number), Ui.Rgb(c[0])), T.Get("le.design") + " " + (i + 1), 122, 70, 1, null, delegate { Design(k); }) { Chosen = i == design && tried == D.Steps }); }
                var m = new WrapPanel { Margin = new Thickness(0, 0, 0, 8) }; for (int i = 0; i < PaintDesigns.Four.Length; i++) { int k = i; m.Children.Add(new PaintTile(Four(PaintDesigns.Colours(design < 0 ? 0 : design, i)), T.Get("le.pair") + " " + (i + 1), 38, 24, 1.5, null, delegate { mix = k; if (design >= 0 && tried == D.Steps) Design(design); else Open("design", false); }) { Chosen = i == mix }); } top.Children.Add(m); high = 168;
            }
            else if (kind == "font") { each = 116; string words = D.Now != null && D.Now.Text != "" ? D.Now.Text : "Abc"; if (words.Length > 12) words = words.Substring(0, 12); foreach (string f in Fonts(D.Now)) { string font = f; Tile(w, new PaintLayer { Kind = "text", Text = words, Font = f, A = Ui.CText, H = 0.2 }, 116, 46, null, delegate { Words(D.Now, D.Now.Text, font); Fill(); Open("font", true); }, null, D.Now != null && D.Now.Font == f); } high = 154; }
            else if (kind == "number" && !swap)
            {
                each = 74; foreach (string pl in PaintArt.Plates) foreach (string f in pl == "none" ? PaintArt.Digits : new[] { "#block" }) { var p = Number(pl, f); Tile(w, p, 74, 58, null, delegate { Add(p.Copy()); }, p, false); } high = 126;
            }
            else if (kind == "text") { each = 90; foreach (string f in PaintArt.There) { var p = new PaintLayer { Kind = "text", Text = "Abc", Font = f, A = a, B = b, H = 0.16 }; p.W = p.H * PaintArt.Ratio(p, null); var q = p.Copy(); q.A = Ui.CText; Tile(w, q, 90, 46, null, delegate { Add(p.Copy()); Stage.Held(0); A.Later(Stage_Words); }, p, false); } high = 102; }
            else
            {
                var names = kind == "stripe" ? PaintArt.Stripes : kind == "shape" ? PaintArt.Shapes : kind == "pattern" ? PaintArt.Patterns : kind == "sticker" ? PaintStickers.Names : PaintArt.Plates;
                each = kind == "stripe" ? 104 : kind == "pattern" ? 84 : 58; foreach (string n in names) { string what = n; var p = New(kind, n, x1, x2); bool on = swap && D.Now != null && D.Now.What == n; Tile(w, p, kind == "stripe" ? 104 : kind == "pattern" ? 84 : 58, kind == "stripe" ? 38 : kind == "pattern" ? 52 : 54, kind == "sticker" ? Ui.Knob : dark, delegate { if (swap) Swap(what); else Add(New(kind, what, a, b)); }, swap ? null : p, on); } high = kind == "stripe" ? 130 : 118;
            }
            top.Children.Add(new Scroll(w) { MaxHeight = high }); double room = Math.Max(420, (all.ActualWidth > 0 ? all.ActualWidth : 1300) - 520); int cols = Math.Min(w.Children.Count, (int)(Math.Min(room, 780) / (each + 5))); w.Width = cols * (each + 5) + 0.5; top.Width = w.Width + 8; Stage.Room(84 + 24 + Math.Min(high, Math.Ceiling((double)w.Children.Count / Math.Max(1, cols)) * 60) + (kind == "design" ? 40 : 0)); w.HorizontalAlignment = HorizontalAlignment.Left; drawer.Child = top; drawer.Visibility = Visibility.Visible; if (now != null) now.BringIntoView();
        }
        void Stage_Words() { foreach (var c in props.Children) { var f = c as Field; if (f == null) continue; f.Box.Focus(); f.Box.SelectAll(); return; } }
        void Tile(WrapPanel w, PaintLayer p, double wide, double high, Brush back, Action act, PaintLayer takes, bool on) { p = p.Copy(); if (p.W <= 0 || p.Kind == "text") p.W = p.H * PaintArt.Ratio(p, D); var t = new PaintTile(PaintArt.Small(p, D, (wide - 14) * 1.5, (high - 14) * 1.5), Name(p), wide, high, 7, back, act) { Chosen = on }; if (takes != null) t.Drags = delegate (MouseEventArgs e) { Open("", false); Stage.Take(takes.Copy(), D.Add, e); }; t.Chosen = on; if (on) t.BorderBrush = Ui.Red; w.Children.Add(t); }
        static double Lum(Color c) { return PaintLook.Lin[c.R] * 0.21 + PaintLook.Lin[c.G] * 0.72 + PaintLook.Lin[c.B] * 0.07; }
        static ImageSource Four(int[] c) { var g = new DrawingGroup(); using (var dc = g.Open()) for (int i = 0; i < 4; i++) dc.DrawRectangle(new SolidColorBrush(Ui.Rgb(c[i])), null, new Rect(i == 0 ? 0 : 7 + i * 7, 0, i == 0 ? 14 : 7, 19)); return new DrawingImage(g); }
        static List<string> Fonts(PaintLayer p) { var l = new List<string>(); if (p != null && p.Kind == "number" || p != null && p.Text != "" && System.Text.RegularExpressions.Regex.IsMatch(p.Text, "^[0-9]+$")) l.AddRange(PaintArt.Digits); l.AddRange(PaintArt.There); return l; }
        PaintLayer New(string kind, string what, Color x, Color y)
        {
            if (kind == "sticker") return PaintStickers.New(what); if (kind == "number") { var q = Number(what, D.Now != null && D.Now.Kind == "number" ? D.Now.Font : "#block"); if (D.Now != null && D.Now.Kind == "number") { q.A = D.Now.A; q.B = D.Now.B; q.Text = D.Now.Text; if (what == "none") q.W = q.H * PaintArt.Ratio(q, null); } return q; } var p = new PaintLayer { Kind = kind, What = what, A = x, B = y }; double r = PaintArt.Ratio(p, null);
            if (kind == "stripe") { p.W = r >= 7 ? 2.0 : 1.4; p.H = p.W / r; } else if (kind == "pattern") { p.W = 1.6; p.H = 1.6 / r; } else { p.H = r > 1.6 ? 0.26 : 0.36; p.W = p.H * r; } return p;
        }
        PaintLayer Number(string plate, string font) { var p = new PaintLayer { Kind = "number", What = plate, Text = number, Font = font, A = plate == "none" ? a : Ui.Rgb(0xF7F7F4), B = Ui.Rgb(0x15181F), H = 0.42 }; p.W = p.H * PaintArt.Ratio(p, null); return p; }
        void Add(PaintLayer p) { Stage.Set(p); if (D.Add(p) == null) return; paint = false; tried = -1; Open("", false); Fill(); s.Put(Stage, s.ByKeys); }
        void Swap(string what) { var p = D.Now; if (p == null) return; string kind = p.Kind; Change("", delegate { double r = PaintArt.Ratio(p, D); p.What = what; double k = PaintArt.Ratio(p, D) / r; if (kind == "sticker" || kind == "number" || kind == "shape") p.W *= k; }); Fill(); Open(kind, true); }
        // A click on another design takes the one before off again, as long as nothing was done to it.
        void Design(int k)
        {
            if (tried == D.Steps && design >= 0) D.Back(); design = k; int[] c = PaintDesigns.Colours(k, mix); D.Step(""); D.Calm(); D.L.InsertRange(0, Group(PaintDesigns.Of(k, body, c, number))); D.Coat = Ui.Rgb(c[0]); D.Painted = true; D.Sel.Clear(); paint = false; a = Ui.Rgb(c[1]); b = Ui.Rgb(c[2]); tried = D.Steps; Fill(); Open("design", false);
        }
        List<PaintLayer> Group(List<PaintLayer> l) { int g = 0; foreach (var p in D.L) g = Math.Max(g, p.Group); foreach (var p in l) p.Group = g + 1; return l; }
        void Browse() { Open("", false); if (A.Look) return; var f = Files2.Open("PNG, JPG, WebP|*.png;*.jpg;*.jpeg;*.webp;*.bmp;*.gif;*.tif;*.tiff", true); if (f != null) foreach (string x in f) Own(x); }
        void Own(string file) { string n = D.Bring(file); if (n == null) { A.Say(T.Get("pt.nopic")); return; } var p = new PaintLayer { Kind = "picture", What = n, H = 0.4 }; double r = PaintArt.Ratio(p, D); p.W = p.H * r; if (p.W > 1.4) { p.W = 1.4; p.H = 1.4 / r; } Add(p); }

        // -- what the picked one has --
        PaintNumber[] nums; bool exact;
        void Words(PaintLayer p, string t, string font)
        {
            Change("words", delegate { double r = PaintArt.Ratio(p, D); p.Text = t; p.Font = font; if (p.Kind == "text" || p.What == "none") p.W *= PaintArt.Ratio(p, D) / r; if (p.Kind == "number" && t != "") number = t; });
        }
        IconBtn Icon(string data, string say, bool on, Action act) { var i = new IconBtn(data, say, 32, act) { ToolTip = say, Margin = new Thickness(0, 0, 3, 0) }; if (on) i.Paper = Ui.Text; if (on) i.Background = Ui.Red; if (on) i.MouseLeave += delegate { i.Background = Ui.Red; }; return i; }
        void Props()
        {
            props.Children.Clear(); nums = null; var p = D.Now; right.Visibility = D.Sel.Count > 0 || paint ? Visibility.Visible : Visibility.Collapsed; if (D.Sel.Count == 0 && !paint) { if (swap) Open("", false); return; }
            if (paint && D.Sel.Count == 0)
            {
                var own = new Btn(T.Get("pt.own"), D.Painted ? Look2.Plain : Look2.Light, delegate { Change("", delegate { D.Painted = false; D.Coat = PaintDoc.Own; }); Fill(); }) { Margin = new Thickness(0, 0, 0, 10), Width = 220 }; props.Children.Add(own); var pc = new PaintColours(D.Painted ? D.Coat : Color.FromArgb(0, 0, 0, 0), false); pc.Changed += delegate (Color c) { bool was = D.Painted; Change("paint", delegate { D.Painted = true; D.Coat = c; }); if (!was) Fill(); else Rows(); }; props.Children.Add(pc); return;
            }
            var bar = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(-3, 0, 0, 8) }; bool flanks = D.Sel.Exists(delegate (PaintLayer q) { return q.On != "around"; }), both = D.Sel.TrueForAll(delegate (PaintLayer q) { return q.Both || q.On == "around"; }); if (flanks) bar.Children.Add(Icon(PaintIcons.Both, T.Get("pt.sides"), both, delegate { Each("", delegate (PaintLayer q) { if (q.On != "around") q.Both = !both; }); Fill(); }));
            bar.Children.Add(Icon(PaintIcons.Flip, T.Get("le.mirror"), p != null && p.Flip, delegate { Each("", delegate (PaintLayer q) { q.Flip = !q.Flip; }); Fill(); })); bar.Children.Add(Icon(PaintIcons.Twice, T.Get("le.twice"), false, Twice)); if (D.Sel.Count > 1) { bool tied = D.Sel.TrueForAll(delegate (PaintLayer q) { return q.Group > 0 && q.Group == D.Sel[0].Group; }); bar.Children.Add(Icon(PaintIcons.Tie, T.Get(tied ? "pt.untie" : "pt.tie"), tied, delegate { if (tied) Untie(); else Tie(); })); }
            else bar.Children.Add(Icon(PaintIcons.Cut, T.Get("pt.cut"), p.Cut, delegate { Change("", delegate { p.Cut = !p.Cut; }); Fill(); })); bar.Children.Add(Icon(PaintIcons.Bin, T.Get("b.delete"), false, delegate { D.Remove(); Fill(); s.Put(Stage, s.ByKeys); })); props.Children.Add(bar);
            if (p != null)
            {
                if (p.Kind == "text" || p.Kind == "number") { var f = new Field(p.Text, "", p.Letters) { Height = 36, Margin = new Thickness(0, 0, 0, 6), Say = T.Get("le." + p.Kind), Background = Ui.Hot }; f.Typed += delegate (string t) { if (t.Trim() == "") return; Words(p, t, p.Font); Rows(); }; props.Children.Add(f); }
                if (p.Kind != "picture") { var two = new Grid { Margin = new Thickness(0, 0, 0, 8) }; two.ColumnDefinitions.Add(new ColumnDefinition()); int n = 0; if (p.Kind != "text") Choice(two, p, p.Kind, n++); if (p.Kind == "text" || p.Kind == "number") Choice(two, p, "font", n++); if (n > 1) two.ColumnDefinitions.Add(new ColumnDefinition()); props.Children.Add(two); }
            }
            var any = D.Sel.FindAll(delegate (PaintLayer q) { return q.Kind != "picture"; }); if (any.Count > 0)
            {
                var q0 = p ?? any[0]; var names = new List<string>(); var get = new List<Func<PaintLayer, Color>>(); var set = new List<Action<PaintLayer, Color>>(); names.Add("le.colour"); get.Add(delegate (PaintLayer q) { return q.A; }); set.Add(delegate (PaintLayer q, Color c) { q.A = c; if (q == p) a = c; }); bool second = p == null || p.Kind == "pattern" || p.Kind == "sticker" || p.Fade != "" || p.Kind == "number" && p.What != "none"; if (second) { names.Add("le.second"); get.Add(delegate (PaintLayer q) { return q.B; }); set.Add(delegate (PaintLayer q, Color c) { q.B = c; if (q == p && q.Kind == "pattern") b = c; }); }
                if (p != null && p.Edge > 0) { names.Add("le.edge"); get.Add(delegate (PaintLayer q) { return q.Line; }); set.Add(delegate (PaintLayer q, Color c) { q.Line = c; }); } if (which >= names.Count) which = 0; var dots = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 0, 0, 8) }; var sw = new List<PaintSwatch>(); PaintColours pc = null; bool none = p != null && (p.Fade != "" || p.Kind == "pattern"), some = which == 1 && none;
                for (int i = 0; i < names.Count; i++) { int k = i; var x = new PaintSwatch(T.Get(names[i]), get[i](q0), delegate { which = k; Props(); }) { Active = i == which }; sw.Add(x); dots.Children.Add(x); } var take = Icon(PaintIcons.Pipette, T.Get("pt.pipette"), false, delegate { Stage.Pipette = delegate (Color c) { Each("", delegate (PaintLayer q) { set[which](q, c); }); Fill(); }; }); dots.Children.Add(take); props.Children.Add(dots);
                pc = new PaintColours(get[which](q0), some); pc.Changed += delegate (Color c) { int k = which; Each("colour" + k, delegate (PaintLayer q) { set[k](q, c); }); sw[k].Colour = c; Later(); }; props.Children.Add(pc);
            }
            var see = new PaintBar(T.Get("le.see"), 0, 100, 1, (p ?? D.Sel[0]).See * 100, delegate (double v) { return v.ToString("0", CultureInfo.CurrentCulture) + " %"; }); see.Changed += delegate (double v) { Each("see", delegate (PaintLayer q) { q.See = v / 100; }); }; props.Children.Add(see); if (p == null) return;
            if (p.Kind != "picture" && p.Kind != "pattern")
            {
                var e = new PaintBar(T.Get("le.edge"), 0, 20, 0.5, p.Edge * 100, delegate (double v) { return v.ToString("0.#", CultureInfo.CurrentCulture) + " %"; }); e.Changed += delegate (double v) { bool had = p.Edge > 0; Change("edge", delegate { p.Edge = v / 100; }); if (had != p.Edge > 0 && Mouse.LeftButton != MouseButtonState.Pressed) { if (!had) which = 9; Props(); } else if (had != p.Edge > 0) again = true; Later(); }; e.PreviewMouseLeftButtonUp += delegate { if (again) { again = false; A.Later(delegate { which = p.Edge > 0 ? 9 : 0; if (which == 9) which = 2; if (D.Now == p) Props(); }); } }; props.Children.Add(e);
            }
            if (p.Kind == "shape" || p.Kind == "stripe" || p.Kind == "text" || p.Kind == "number")
            {
                var fade = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 2, 0, 6) }; foreach (string f in new[] { "", "along", "across", "round" }) { string x = f; var g = p.Copy(); g.Kind = "shape"; g.What = "round"; g.W = g.H = 1; g.Fade = f; g.Edge = 0; g.Lean = 0; if (f == "") g.B = g.A; else if (p.Fade == "" ) g.B = Color.FromArgb(0, 255, 255, 255); var t = new PaintTile(PaintArt.Small(g, null, 60, 40), T.Get("pt.fade"), 51, 34, 5, null, delegate { Change("", delegate { if (p.Fade == "" && x != "" && !(p.Kind == "number" && p.What != "none")) p.B = Color.FromArgb(0, 255, 255, 255); p.Fade = x; }); which = x == "" ? 0 : 1; Fill(); }) { Chosen = p.Fade == f }; if (p.Fade == f) t.BorderBrush = Ui.Red; fade.Children.Add(t); } props.Children.Add(fade);
            }
            var six = new System.Windows.Controls.Primitives.UniformGrid { Columns = 3, Width = 224, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(0, 2, 0, 0) }; string cm = "";
            nums = new[] { new PaintNumber("X", T.Get("le.move"), 0, 1, cm), new PaintNumber("Y", T.Get("le.move"), 0, 1, cm), new PaintNumber("°", T.Get("le.turn"), 0, 1, ""), new PaintNumber("W", T.Get("le.size"), 0, 1, cm), new PaintNumber("H", T.Get("le.size"), 0, 1, cm), new PaintNumber("/", T.Get("pt.lean"), 0, 1, "") }; Numbers();
            for (int i = 0; i < 6; i++) { int k = i; nums[i].Changed += delegate (double v) { Change("n" + k, delegate { if (k == 0) p.X = v / 100; else if (k == 1) p.Y = v / 100; else if (k == 2) p.Turn = PaintLayer.Around(v); else if (k == 3) p.W = Math.Max(0.5, v) / 100; else if (k == 4) p.H = Math.Max(0.5, v) / 100; else p.Lean = Math.Max(-70, Math.Min(70, v)); }); Numbers(); }; six.Children.Add(nums[i]); } props.Children.Add(six);
        }
        bool again, later;
        // The thumbnails after a colour that is still being dragged.
        void Later() { if (later) return; later = true; A.Later(delegate { later = false; if (!gone) Rows(); }); }
        void Numbers() { var p = D.Now; if (p == null || nums == null) return; double[] v = { p.X * 100, p.Y * 100, p.Turn, p.W * 100, p.H * 100, p.Lean }; for (int i = 0; i < 6; i++) nums[i].Now = Math.Round(v[i] * 10) / 10; }
        // What it looks like, one step on or back at its sides; a click shows them all.
        void Choice(Grid g, PaintLayer p, string kind, int at)
        {
            var q = p.Copy(); if (kind == "font") q = new PaintLayer { Kind = "text", Text = p.Kind == "number" ? "27" : "Abc", Font = p.Font, H = 0.2 }; q.Edge = kind == "font" ? 0 : p.Edge; q.Turn = q.Lean = 0; if (kind == "font") { q.A = Ui.CText; q.W = q.H * PaintArt.Ratio(q, null); } else if (kind != "stripe" && kind != "pattern") { q.H = 0.2; q.W = 0.2 * PaintArt.Ratio(q, D); } else { q.H = 0.2; q.W = Math.Min(1, 0.2 * PaintArt.Ratio(q, D)); }
            var t = new PaintTile(PaintArt.Small(q, D, 150, 60), T.Get(kind == "font" ? "le.font" : "le.look"), double.NaN, 46, 7, kind == "sticker" ? Ui.Knob : Lum(q.A) < 0.03 && kind != "font" ? Ui.Knob : null, delegate { Open(drawn == kind && swap ? "" : kind, !(drawn == kind && swap)); }) { Margin = new Thickness(at == 0 ? 0 : 3, 0, at == 0 && p.Kind == "number" ? 3 : 0, 0) }; Grid.SetColumn(t, at); g.Children.Add(t);
        }

        // For the pictures of the windows, and the tests.
        public static void Show(Shell s, Action<string> shot)
        {
            // (GT5_LAUNCHER_CAR: with a car of this PC's own disc in it, for looking only)
            string model = Environment.GetEnvironmentVariable("GT5_LAUNCHER_CAR"); var known = string.IsNullOrEmpty(model) ? null : PaintCars.Find(s.A.P, model, ""); var body = known == null ? PaintBody.Coupe() : PaintCars.Body(known); if (body == null) return; var d = new PaintDoc { CarName = "Coupe" }; var e = new PaintEditor(s, d, body); e.Show(); s.Settle(); e.Stage.Whole1(); e.Open("design", false); shot("paint_new"); e.Design(2); e.Open("", false); e.Open("sticker", false); shot("paint_stickers"); e.Add(PaintStickers.New("tyrecat")); var p = d.Now; p.On = "left"; p.Turn = 0; p.Both = true; p.X = -1.20; p.Y = 0.72; p.W = p.H = 0.24; p.Edge = 0.04; e.Fill(); shot("paint_sticker");
            var t = new PaintLayer { Kind = "text", Text = "Night Garage", Font = "Segoe Script", A = Ui.Rgb(0x5B2A1D), H = 0.13 }; t.W = t.H * PaintArt.Ratio(t, null); e.Add(t); t.X = 0.02; t.Y = 0.30; e.Fill(); e.Stage.See(PaintSide.Left); shot("paint_text"); e.Open("font", true); shot("paint_fonts"); e.Open("", false); e.open.Add(1); d.Pick(d.L[2], false, false); e.Stage.Look(150, 30, 0); e.Fill(); shot("paint_group"); d.Pick(d.L[1], false, true); e.Stage.Look(40, 12, 0); e.Fill(); shot("paint_stripe"); d.Pick(d.L[5], false, true); e.Fill(); shot("paint_stripe2"); d.Pick(null, false, false); e.paint = true; e.Stage.Look(-50, 14, 0); e.Fill(); shot("paint_paint"); s.CloseAll(); s.Sheet2("Coupe", new PaintWait(), 520, -240, null); shot("paint_wait"); s.CloseAll();
        }
    }
}
