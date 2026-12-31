// The racing career: seasons of race weekends against the same rivals, with an own car or in a team's. GT5\scripts\career_season.py has the
// rules, keeps the state (career\season\state.json) and writes the races; the next one stands in GT Mode's first A-Spec event, its practice
// behind it. This window shows the next race large, the table, the cars of the season, and after the last race what comes next.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Effects;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace Gt5Launcher
{
    // What the season's and the championship's windows ask of their scripts: one after the other, and what went wrong in words.
    static class SeasonAsk
    {
        static readonly Queue<Action> line = new Queue<Action>(); static bool asking;
        static void Next() { if (!asking && line.Count > 0) { asking = true; line.Dequeue()(); } }
        public static void Ask(Hub A, string script, Action<Answer> ok, params string[] args)
        {
            line.Enqueue(delegate { A.Saves.Ask(script, With(args), delegate (Answer a) { Done(); if (a.Ok) { ok(a); return; } Failed = a.Why == "look" ? "" : Why(a); if (Failed != "" && args[0] != "show") A.Say(Failed); ok(null); }); }); Next();
        }
        // What goes into the save itself: with a backup, and not while the game runs. It writes the career's files too, so it waits its turn like the others.
        public static void Change(Hub A, string script, Action<Answer> ok, params string[] args)
        {
            line.Enqueue(delegate { A.Saves.Change(script, With(args), delegate (Answer a) { Done(); ok(a); }, Done); }); Next();
        }
        static void Done() { asking = false; Next(); }
        // A window that stays open beside the game: what was driven meanwhile comes into it, once nothing lies over it. Gives what stops the watch.
        public static Action Watch(Shell s, Func<Layer> window, Action again)
        {
            string f = System.IO.Path.Combine(s.A.P.Gt5, "career", "results.txt"); Func<DateTime> time = delegate { try { return System.IO.File.GetLastWriteTimeUtc(f); } catch { return DateTime.MinValue; } }; DateTime was = time();
            var t = new DispatcherTimer { Interval = TimeSpan.FromSeconds(s.A.Look ? 0.2 : 2) }; t.Tick += delegate { DateTime now = time(); if (now == was || asking || s.TopLayer != window()) return; was = now; again(); }; t.Start(); return t.Stop;
        }
        public static string Failed = "";                                           // why the last one that failed did ("show": the page itself says it)
        public static bool There(Hub A, string kind) { string f = System.IO.Path.Combine(A.P.Gt5, "career", kind, "state."); return System.IO.File.Exists(f + "json") || System.IO.File.Exists(f + "bak"); }
        static string[] With(string[] args) { var l = new List<string>(args); l.Add("--lang"); l.Add(T.Lang); return l.ToArray(); }
        static string Why(Answer a)
        {
            switch (a.Why)
            {
                case "notgame": return T.Get("cr.notgame");
                case "money": case "full": case "needed": case "class": return T.Get("ssn.f." + a.Why);
                case "tracks": case "code": return T.Get("cup.f." + a.Why);
                case "order": case "none": case "there": return T.Get("ssn.f.changed");
                case "newer": return T.Get("ssn.t.newer"); case "undriven": return T.Get("lic.unset");
            }
            return SaveWork.Line(a);
        }
    }

    // What both draw on paper.
    static class Printed
    {
        public static TextBlock Wrap(TextBlock t, double w) { t.TextWrapping = TextWrapping.Wrap; t.TextTrimming = TextTrimming.None; if (w > 0) t.MaxWidth = w; t.HorizontalAlignment = HorizontalAlignment.Left; return t; }
        // One that can't go on here: why, in a line, and the ways out of it. r null: nothing could be asked.
        public static void Trouble(StackPanel p, Dictionary<string, object> r, string again, Action retry, string end, Action stop)
        {
            string why = r == null ? "" : ModTools.Str(r, "trouble"), under = why == "cars" ? string.Join(", ", Js.Strings(r, "missing").ToArray()) : why == "newer" ? T.Get("ssn.t.stays") : why == "unread" ? T.Get("ssn.t.kept") : "";
            var g = new Grid { MinHeight = 236, Background = Paper.Sheet("cream"), ClipToBounds = true }; var t = new StackPanel { Margin = new Thickness(30, 26, 30, 88), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t);
            var h = Wrap(Ui.Big(why == "" ? SeasonAsk.Failed : T.Get("ssn.t." + why), 36, Paper.Ink), 880); h.LineHeight = 39; h.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; t.Children.Add(h);
            if (under != "") { var u = Wrap(Ui.Label(under, 15.5, Paper.Ink), 880); u.Margin = new Thickness(0, 12, 0, 0); u.MaxHeight = 66; u.TextTrimming = TextTrimming.CharacterEllipsis; u.ToolTip = under; t.Children.Add(u); }
            var b = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(30, 0, 0, 24) }; g.Children.Add(b);
            b.Children.Add(new Btn(again, Printed.On(Paper.Ink), retry) { Height = 38, Margin = new Thickness(0, 0, 10, 0) }); if (why != "newer") b.Children.Add(new Btn(end, Look2.Plain, stop) { Height = 38 }); p.Children.Add(Sheet(g));
        }
        // Large letters that stay on one line: a long name is set smaller.
        public static TextBlock Fit(string s, double size, double w, Brush ink)
        {
            var t = Ui.Big(s, size, ink); t.HorizontalAlignment = HorizontalAlignment.Left; t.TextTrimming = TextTrimming.None;
            for (;;) { t.Measure(new Size(double.PositiveInfinity, double.PositiveInfinity)); if (t.DesiredSize.Width <= w || t.FontSize <= 17) break; t.FontSize -= 1; }
            t.MaxWidth = w; t.TextTrimming = TextTrimming.CharacterEllipsis; t.ToolTip = t.DesiredSize.Width > w ? s : null; return t;
        }
        public static FrameworkElement Figure(string value, string unit, string name, Brush ink)
        {
            var v = Ui.Big(value, 25, ink); if (unit != "") v.Inlines.Add(new System.Windows.Documents.Run(" " + unit) { FontSize = 15 });
            var n = Ui.Label(name, 12.5, ink); n.Opacity = 0.76; var p = new StackPanel { Margin = new Thickness(0, 0, 26, 0) }; p.Children.Add(v); p.Children.Add(n); return p;
        }
        // A picture as a print: cream edge, a little crooked, its shadow on the paper.
        public static Border Frame(FrameworkElement inside, double w, double h, double edge, double turn)
        {
            var b = new Border { Width = w + 2 * edge, Height = h + 2 * edge, Background = Paper.Cream, Padding = new Thickness(edge), CornerRadius = new CornerRadius(1.5), IsHitTestVisible = false, RenderTransformOrigin = new Point(0.5, 0.5), RenderTransform = new RotateTransform(turn), Child = inside };
            b.Effect = new DropShadowEffect { BlurRadius = 20, ShadowDepth = 6, Direction = 290, Opacity = 0.42, Color = Colors.Black, RenderingBias = RenderingBias.Performance }; return b;
        }
        // The track: its photo, the map over it.
        public static Border Track(Paths p, string track, double w, double h, double edge, double turn)
        {
            var g = new Grid { Width = w, Height = h, ClipToBounds = true, Background = Ui.Card }; var photo = GamePics.Photo(p, track); var map = GamePics.Map(p, track);
            if (photo != null) { g.Background = new ImageBrush(photo) { Stretch = Stretch.UniformToFill }; g.Children.Add(new Border { Background = new LinearGradientBrush(Color.FromArgb(0, 12, 11, 10), Color.FromArgb(150, 12, 11, 10), 35) }); }
            if (map != null)
            {
                var i = new Image { Source = map, Stretch = Stretch.Uniform, Width = photo == null ? w * 0.8 : w * 0.36, HorizontalAlignment = photo == null ? HorizontalAlignment.Center : HorizontalAlignment.Right, VerticalAlignment = photo == null ? VerticalAlignment.Center : VerticalAlignment.Top, Margin = new Thickness(photo == null ? 0 : 6) };
                RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); g.Children.Add(i);
            }
            return Frame(g, w, h, edge, turn);
        }
        public static Border CarPrint(Hub A, Dictionary<string, object> car, double w, double h, double edge, double turn)
        {
            var b = new Border { Width = w, Height = h, Background = CarLook.Floor, ClipToBounds = true }; CarLook.Put(b, A.P, A.Cars.Of(ModTools.Str(car, "label")), w, h, Js.Int(car, "colour", -1)); return Frame(b, w, h, edge, turn);
        }
        public static Border Face(int n, double size) { return new Border { Width = size, Height = size, CornerRadius = new CornerRadius(size > 40 ? 8 : 5), Background = Helmet.Back(n), Child = new Helmet(n, size * 0.8, false) { VerticalAlignment = VerticalAlignment.Center, HorizontalAlignment = HorizontalAlignment.Center } }; }
        // Large figures without the air a line of text has above and below.
        public static TextBlock Tight(TextBlock t) { t.LineHeight = t.FontSize; t.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; return t; }
        public static Btn Button(string s, Look2 look, Action a) { var b = new Btn(s, look, a) { Height = 42, MinWidth = 124 }; ((TextBlock)b.Child).FontSize = 16; return b; }
        public static Look2 On(Brush ink) { return ink == Paper.Ink ? Look2.Ink : Look2.Light; }
        // What lies on paper, with round corners.
        public static Border Sheet(Grid g) { var b = new Border { CornerRadius = new CornerRadius(8), Background = g.Background, Child = g, Height = g.Height }; g.Background = null; return b; }
        public static Border Line(Brush ink) { return new Border { Height = 1, Background = ink, Opacity = 0.28, Margin = new Thickness(0, 7, 0, 7) }; }
        public static string N(int n) { return n.ToString(CultureInfo.InvariantCulture); }
        public static string Cr(int n) { return CarLook.Num(n) + " Cr."; }
        public static Grid Two(FrameworkElement a, FrameworkElement b)
        {
            var g = new Grid(); g.ColumnDefinitions.Add(new ColumnDefinition()); g.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto }); g.Children.Add(a); if (b != null) { b.Margin = new Thickness(12, 0, 0, 0); Grid.SetColumn(b, 1); g.Children.Add(b); } return g;
        }
        // The table: place, helmet, name, how the last race went, points. One's own line lies on red paper.
        public static FrameworkElement Table(List<Dictionary<string, object>> rows, string me, double w)
        {
            var p = new StackPanel { Width = w }; int at = 0;
            foreach (var r in rows)
            {
                at++; int n = Js.Int(r, "n", 0), last = Js.Int(r, "last", 0); var ink = n == 0 ? Paper.Cream : Ui.Text; var dim = n == 0 ? Paper.Cream : Ui.Dim;
                var g = new Grid { Height = 31 }; foreach (double c in new[] { 34.0, 36, 0, 46, 58 }) g.ColumnDefinitions.Add(new ColumnDefinition { Width = c > 0 ? new GridLength(c) : new GridLength(1, GridUnitType.Star) });
                Action<FrameworkElement, int, HorizontalAlignment> put = delegate (FrameworkElement e, int c, HorizontalAlignment a) { e.HorizontalAlignment = a; Grid.SetColumn(e, c); g.Children.Add(e); };
                put(Ui.Big(N(at), 17, ink), 0, HorizontalAlignment.Center); put(new Helmet(n, 24, false) { VerticalAlignment = VerticalAlignment.Center }, 1, HorizontalAlignment.Left);
                var name = new TextBlock { FontSize = 14, Foreground = ink, VerticalAlignment = VerticalAlignment.Center, TextTrimming = TextTrimming.CharacterEllipsis }; name.Inlines.Add(new System.Windows.Documents.Run(n == 0 ? me : ModTools.Str(r, "name")) { FontWeight = FontWeights.SemiBold });
                string team = ModTools.Str(r, "team"); if (team != "") name.Inlines.Add(new System.Windows.Documents.Run("   " + team) { FontSize = 12.5, Foreground = dim }); if (ModTools.Str(r, "car") != "") name.ToolTip = ModTools.Str(r, "car");
                put(name, 2, HorizontalAlignment.Left); if (last > 0) put(Ui.Label("P" + last, 12.5, dim), 3, HorizontalAlignment.Right); var pt = Ui.Big(Js.Int(r, "points", 0).ToString(CultureInfo.CurrentCulture), 18, ink); pt.Margin = new Thickness(0, 3, 12, 0); put(pt, 4, HorizontalAlignment.Right);
                p.Children.Add(new Border { Child = g, CornerRadius = new CornerRadius(5), Background = n == 0 ? Paper.Sheet("career") : at % 2 == 1 ? Ui.Card : Ui.None });
            }
            return p;
        }
        // The season at a glance: a small card for each race, the place on it once it is driven.
        public static FrameworkElement Calendar(Paths p, List<Dictionary<string, object>> rounds, int next, double w)
        {
            const double gap = 8; int n = Math.Max(1, rounds.Count), per = n > 10 ? (n + 1) / 2 : n; double one = Math.Floor((w - gap * (per - 1)) / per); var all = new WrapPanel { Width = w + gap, Margin = new Thickness(0, 14, -gap, 0) };
            foreach (var r in rounds)
            {
                int pos = Js.Int(r, "pos", 0), step = Js.Int(r, "step", 0); bool now = step == next, guest = ModTools.Str(r, "kind") == "guest", out1 = r.ContainsKey("pos") && pos == 0; var g = new Grid { Height = 78, ClipToBounds = true };
                var ink = guest ? Paper.Ink : Ui.Text; var map = GamePics.Map(p, ModTools.Str(r, "track_label"));
                if (map != null) { var i = new Image { Source = map, Stretch = Stretch.Uniform, Margin = new Thickness(6, 4, 6, 24), Opacity = pos > 0 || out1 ? 0.22 : now ? 0.95 : 0.6 }; RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); g.Children.Add(i); }
                if (pos > 0 || out1) { var t = Ui.Big(pos > 0 ? "P" + pos : "\u2013", 32, pos == 1 ? guest ? Paper.Ink : Ui.RedHot : ink); t.HorizontalAlignment = HorizontalAlignment.Center; t.Margin = new Thickness(0, 0, 0, 20); g.Children.Add(t); }
                var name = Ui.Label(ModTools.Str(r, "track"), 11.5, guest ? Paper.Ink : now ? Ui.Text : Ui.Dim); name.VerticalAlignment = VerticalAlignment.Bottom; name.Margin = new Thickness(8, 0, 6, 7); name.ToolTip = name.Text; g.Children.Add(name);
                string tip = ModTools.Str(r, "track") + "\n" + How(r) + (guest ? "\n" + T.Get("ssn.guest") : "");
                all.Children.Add(new Border { Width = one, Margin = new Thickness(0, 0, gap, gap), CornerRadius = new CornerRadius(7), Background = guest ? Paper.Sheet("look") : Ui.Card, BorderThickness = new Thickness(2), BorderBrush = now ? Ui.Red : Ui.None, Child = g, ToolTip = tip });
            }
            return all;
        }
        // "3 laps · Rain · Night"
        public static string How(Dictionary<string, object> r)
        {
            string s = CareerRaces.Laps(r); if (ModTools.True(r, "wet")) s += "  \u00B7  " + T.Get("sea.rain"); if (ModTools.True(r, "night")) s += "  \u00B7  " + T.Get("cr.night"); else if (ModTools.True(r, "dusk")) s += "  \u00B7  " + T.Get("ssn.dusk"); return s;
        }
        public static FrameworkElement Head(string s) { var t = Ui.Big(s, 24, Ui.Text); t.HorizontalAlignment = HorizontalAlignment.Left; t.Margin = new Thickness(0, 26, 0, 12); return t; }
        // Somebody and what they say.
        public static FrameworkElement Says(Dictionary<string, object> who, string more, Brush ink, Brush dim, double w)
        {
            var d = new DockPanel(); var f = Face(Js.Int(who, "n", 1), 58); f.Margin = new Thickness(0, 0, 16, 0); f.VerticalAlignment = VerticalAlignment.Top; DockPanel.SetDock(f, Dock.Left); d.Children.Add(f);
            var p = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; p.Children.Add(Wrap(Ui.Label("\u201C" + ModTools.Str(who, "says") + "\u201D", 16.5, ink), w - 74));
            var n = Ui.Label(ModTools.Str(who, "name") + (more != "" ? "  \u00B7  " + more : ""), 13, dim); n.Margin = new Thickness(0, 3, 0, 0); p.Children.Add(n); d.Children.Add(p); return d;
        }
        // ---- The next race as a poster, and who has something to say about it ---------------------------------------------------
        public static void Next(Hub A, StackPanel p, Dictionary<string, object> x, string first, string of, List<Dictionary<string, object>> table, int win, int races, FrameworkElement ways)
        {
            var ink = Paper.On(of); var who = Js.Sub(x, "who"); var car = Js.Sub(x, "car"); bool guest = ModTools.Str(x, "kind") == "guest"; var g = new Grid { Height = 292, Background = Paper.Sheet(of), ClipToBounds = true };
            var pic = Track(A.P, ModTools.Str(x, "track_label"), 372, 209, 8, 2.2); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Top; pic.Margin = new Thickness(0, 24, 62, 0); g.Children.Add(pic);
            var mine = CarPrint(A, car, 214, 114, 6, -3.4); mine.HorizontalAlignment = HorizontalAlignment.Right; mine.VerticalAlignment = VerticalAlignment.Bottom; mine.Margin = new Thickness(0, 0, 318, 16); g.Children.Add(mine);
            // The last race, and the title still open for the player: said on the picture.
            int mine1 = 0, top = 0; foreach (var e in table) { int pt = Js.Int(e, "points", 0); if (Js.Int(e, "n", -1) == 0) mine1 = pt; else top = Math.Max(top, pt); }
            if (Js.Int(x, "step", 0) == races && Math.Abs(top - mine1) <= win) g.Children.Add(new Border { Background = Ui.Red, Padding = new Thickness(14, 5, 14, 6), HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 34, 28), RenderTransformOrigin = new Point(0.5, 0.5), RenderTransform = new RotateTransform(-3), Child = Ui.Big(T.Get("ssn.decides"), 20, Paper.Cream) });
            var t = new StackPanel { Margin = new Thickness(30, 24, 0, 0), Width = 470, HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t);
            var k = Fit(first, 17, 470, ink); k.Opacity = 0.8; t.Children.Add(k); var name = Fit(ModTools.Str(x, "track"), 54, 450, ink); name.Margin = new Thickness(-2, 2, 0, 0); t.Children.Add(name);
            var how = Ui.Bold(How(x) + (guest ? "  \u00B7  " + string.Format(T.Get("ssn.guestof"), ModTools.Str(x, "team")) : ""), 16, ink); how.HorizontalAlignment = HorizontalAlignment.Left; how.Margin = new Thickness(0, 2, 0, 0); t.Children.Add(how);
            var prizes = Js.Strings(x, "prizes"); var w = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 18, 0, 0) }; w.Children.Add(Figure(N(Js.Int(x, "start", 1)), "/ " + N(Js.Int(x, "of", 12)), T.Get("ssn.start"), ink));
            int prize; if (prizes.Count > 0 && int.TryParse(prizes[0], NumberStyles.Any, CultureInfo.InvariantCulture, out prize)) w.Children.Add(Figure(CarLook.Num(prize), "Cr.", T.Get("cr.prize"), ink)); if (Js.Int(x, "costs", 0) > 0) w.Children.Add(Figure(CarLook.Num(Js.Int(x, "costs", 0)), "Cr.", T.Get("ssn.costs"), ink)); t.Children.Add(w);
            ways.HorizontalAlignment = HorizontalAlignment.Left; ways.VerticalAlignment = VerticalAlignment.Bottom; ways.Margin = new Thickness(30, 0, 0, 24); ways.Height = 42; g.Children.Add(ways); p.Children.Add(Sheet(g));
            int ahead = Js.Int(who, "ahead", 0), behind = Js.Int(who, "behind", 0); string duel = ahead + behind > 0 ? string.Format(T.Get("ssn.duel"), ahead, behind) : ModTools.Str(who, "team");
            if (who != null) p.Children.Add(new Border { Background = Ui.Card, CornerRadius = new CornerRadius(8), Padding = new Thickness(14, 12, 18, 12), Margin = new Thickness(0, 12, 0, 0), Child = Says(who, duel, Ui.Text, Ui.Dim, 936) });
        }

        // ---- After a race: how it went, and what it brought --------------------------------------------------------------------
        public static void Result(StackPanel p, Dictionary<string, object> q, string me, Action on)
        {
            int pos = Js.Int(q, "pos", 0), start = Js.Int(q, "start", 0); var ink = Paper.Ink; var g = new Grid { Height = 292, Background = Paper.Sheet("cream"), ClipToBounds = true };
            var big = Tight(Ui.Big("P" + pos, 168, pos <= 3 ? Ui.Red : ink)); big.HorizontalAlignment = HorizontalAlignment.Left; big.VerticalAlignment = VerticalAlignment.Top; big.Margin = new Thickness(28, 16, 0, 0); g.Children.Add(big);
            var under = Ui.Bold(string.Format(T.Get("ssn.from"), start) + "  \u00B7  " + string.Format(T.Get("ssn.plus"), Js.Int(q, "points", 0)), 15, ink); under.HorizontalAlignment = HorizontalAlignment.Left; under.VerticalAlignment = VerticalAlignment.Top; under.Margin = new Thickness(32, 188, 0, 0); g.Children.Add(under);
            var next = Button(T.Get("b.next"), Look2.Ink, on); next.HorizontalAlignment = HorizontalAlignment.Left; next.VerticalAlignment = VerticalAlignment.Bottom; next.Margin = new Thickness(30, 0, 0, 24); g.Children.Add(next);

            var mid = new StackPanel { Width = 356, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(316, 24, 0, 0) }; g.Children.Add(mid); mid.Children.Add(Fit(ModTools.Str(q, "track"), 30, 356, ink));
            var stand = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 14, 0, 16) }; mid.Children.Add(stand); int at = 0;
            foreach (var d in ModTools.Rows(q, "podium"))
            {
                int n = Js.Int(d, "n", 0); at++; var one = new StackPanel { Width = 110, Margin = new Thickness(0, 0, 10, 0) }; var f = new Grid { Height = 74 }; f.Children.Add(new Border { CornerRadius = new CornerRadius(6), Background = Helmet.Back(n), Child = new Helmet(n, 58, false) { VerticalAlignment = VerticalAlignment.Center, HorizontalAlignment = HorizontalAlignment.Center } });
                f.Children.Add(new Border { Background = Paper.Cream, CornerRadius = new CornerRadius(3), Width = 20, Height = 20, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(6), Child = Centre(Ui.Big(N(at), 15, Paper.Ink)) }); one.Children.Add(f);
                var name = Ui.Bold(n == 0 ? me : ModTools.Str(d, "name"), 12.5, n == 0 ? Ui.Red : ink); name.Margin = new Thickness(1, 5, 0, 0); one.Children.Add(name); stand.Children.Add(one);
            }
            var who = Js.Sub(q, "who"); if (who != null) mid.Children.Add(Says(who, "", ink, ink, 356));

            if (Js.Int(q, "money", 0) == 0) { p.Children.Add(Sheet(g)); return; }
            // The bill: what came in, what went out, what is left.
            var bill = new StackPanel { Margin = new Thickness(18, 16, 18, 14) }; bill.Children.Add(Ui.Big(T.Get("ssn.bill"), 19, ink)); bill.Children.Add(Line(ink));
            Action<string, int> row = delegate (string n, int v) { if (v == 0) return; var a = Ui.Label(n, 13.5, ink); var b = Ui.Label((v < 0 ? "\u2212" : "") + CarLook.Num(Math.Abs(v)), 13.5, ink); var two = Two(a, b); two.Height = 23; bill.Children.Add(two); };
            row(T.Get("cr.prize"), Js.Int(q, "prize", 0)); row(T.Get("ssn.wage"), Js.Int(q, "wage", 0)); foreach (var x in ModTools.Rows(q, "sponsors")) row(ModTools.Str(x, "name"), Js.Int(x, "pay", 0)); row(T.Get("ssn.costs"), -Js.Int(q, "costs", 0));
            bill.Children.Add(Line(ink)); var sum = Two(Ui.Bold(T.Get("ssn.money"), 14, ink), Ui.Big(Cr(Js.Int(q, "money", 0)), 19, ink)); bill.Children.Add(sum);
            var paper = new Border { Width = 236, Background = Brushes.White, Child = bill, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(0, 22, 26, 0), RenderTransform = new RotateTransform(1.4), RenderTransformOrigin = new Point(0.5, 0), Effect = new DropShadowEffect { BlurRadius = 14, ShadowDepth = 4, Direction = 290, Opacity = 0.3, Color = Colors.Black, RenderingBias = RenderingBias.Performance } };
            g.Children.Add(paper); p.Children.Add(Sheet(g));
        }
        static T1 Centre<T1>(T1 e) where T1 : FrameworkElement { e.HorizontalAlignment = HorizontalAlignment.Center; e.VerticalAlignment = VerticalAlignment.Center; return e; }

        // The first three of a season on their steps.
        public static void Podium(Grid g, List<Dictionary<string, object>> table, string of, string me)
        {
            var stand = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 30, 0) }; g.Children.Add(stand); int[] order = { 1, 0, 2 }; double[] high = { 74, 112, 54 };
            for (int i = 0; i < 3; i++) if (order[i] < table.Count)
            {
                int n = Js.Int(table[order[i]], "n", 0); var one = new StackPanel { Width = 138, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, i < 2 ? 4 : 0, 0) }; one.Children.Add(new Helmet(n, 66, false) { HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 0, 0, 4) });
                var step = new StackPanel { Margin = new Thickness(6, 8, 6, 0) }; var num = Ui.Big(N(order[i] + 1), 26, Paper.Ink); num.HorizontalAlignment = HorizontalAlignment.Center; step.Children.Add(num); var nm = Ui.Bold(n == 0 ? me : ModTools.Str(table[order[i]], "name"), 13, n == 0 ? Ui.Red : Paper.Ink); nm.HorizontalAlignment = HorizontalAlignment.Center; if (high[i] > 70) { step.Children.Add(nm); } else { step.Margin = new Thickness(6, 2, 6, 0); num.FontSize = 20; step.Children.Add(nm); }
                one.Children.Add(new Border { Height = high[i], Background = of == "cream" ? Paper.Sheet("extra") : Paper.Sheet("cream"), Child = step }); stand.Children.Add(one);
            }
        }
        // Drive: the game starts, or says that the race is ready in it.
        public static FrameworkElement Drive(Shell s, Brush ink, bool on, Action<Action> turnOn)
        {
            var A = s.A; if (A.Game.State != GameState.Idle) { var t = Ui.Bold(T.Get("ssn.ready"), 15, ink); t.VerticalAlignment = VerticalAlignment.Center; return t; }
            Action go = delegate { s.CloseAll(); A.ShowPlay(); A.Game.Play(); };
            return Button(T.Get("ssn.drive"), On(ink), delegate { if (on) go(); else turnOn(go); });
        }
    }

    // A car as a tile that can be pressed: what can be done with it opens as a small menu.
    class CarTile : Stop
    {
        readonly Border ring; public bool Chosen;
        public CarTile(Hub A, Dictionary<string, object> c, double w, string price, string under, bool pale, bool chosen, Action<CarTile> press)
        {
            Chosen = chosen; Say = ModTools.Str(c, "name"); Width = w; BorderThickness = new Thickness(0); Margin = new Thickness(0, 0, 14, 16); if (press != null) { Cursor = Cursors.Hand; Click += delegate { press(this); }; } double h = Math.Round(w * 0.5);
            var g = new Grid { Height = h }; var pic = new Border { Width = w, Height = h, CornerRadius = new CornerRadius(8), Background = CarLook.Floor, ClipToBounds = true }; CarLook.Put(pic, A.P, A.Cars.Of(ModTools.Str(c, "label")), w, h, Js.Int(c, "colour", -1)); if (pale) pic.Opacity = 0.45; g.Children.Add(pic);
            if (price != "") g.Children.Add(new Border { Background = Paper.Cream, CornerRadius = new CornerRadius(2), Padding = new Thickness(8, 1, 8, 2), Margin = new Thickness(0, 9, 9, 0), HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Top, RenderTransform = new RotateTransform(2.5), Child = Ui.Big(price, 16, Paper.Ink) });
            int cond = Js.Int(c, "cond", -1); if (cond >= 0)
            {
                var rail = new Grid { Height = 5, Width = w - 24, VerticalAlignment = VerticalAlignment.Bottom, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(12, 0, 0, 10), ToolTip = T.Get("ssn.cond") + " " + cond + "%" }; rail.Children.Add(new Border { CornerRadius = new CornerRadius(2.5), Background = Ui.Hot });
                rail.Children.Add(new Border { CornerRadius = new CornerRadius(2.5), Background = cond < 40 ? Ui.RedHot : Ui.Text, HorizontalAlignment = HorizontalAlignment.Left, Width = (w - 24) * Math.Max(0.03, cond / 100.0) }); g.Children.Add(rail);
                var pc = Ui.Label(cond + "%", 12, cond < 40 ? Ui.RedHot : Ui.Text); pc.HorizontalAlignment = HorizontalAlignment.Left; pc.VerticalAlignment = VerticalAlignment.Bottom; pc.Margin = new Thickness(12, 0, 0, 18); g.Children.Add(pc);
            }
            ring = new Border { CornerRadius = new CornerRadius(8), BorderThickness = new Thickness(2) }; g.Children.Add(ring);
            var p = new StackPanel(); p.Children.Add(g); var n = Ui.Bold(ModTools.Str(c, "name"), 13, pale ? Ui.Dim : Ui.Text); n.ToolTip = n.Text; n.Margin = new Thickness(2, 7, 0, 0); p.Children.Add(n); var u = Ui.Label(under, 12.5, Ui.Dim); u.Margin = new Thickness(2, 1, 0, 0); p.Children.Add(u); Child = p; Look();
        }
        protected override void Look() { if (ring != null) ring.BorderBrush = mark ? Ui.Text : Chosen ? Ui.Red : over && Cursor == Cursors.Hand ? Ui.Dim : Ui.None; }
    }

    static class Season
    {
        const string Script = "career_season.py"; const double W = 976;
        static readonly string[] Rivals1 = { "auto", "easy", "normal", "hard" }, Lengths = { "short", "normal", "long" };

        // Each class prints on its own paper.
        static string PaperOf(string kind) { return kind == "touring" ? "cars" : kind == "gt" ? "online" : kind == "endurance" ? "drive" : kind == "proto" ? "cream" : "look"; }
        static string ClassOf(Dictionary<string, object> r, string kind) { return ModTools.Str(Js.Sub(r, "classes"), kind); }
        static string Specs(Dictionary<string, object> c)
        {
            var l = new List<string>(); int ps = Js.Int(c, "power", 0), kg = Js.Int(c, "weight", 0); if (ps > 0) l.Add(CarLook.Num(ps) + " PS"); if (kg > 0) l.Add(CarLook.Num(kg) + " kg"); return string.Join("  \u00B7  ", l.ToArray());
        }
        static string Goal(Dictionary<string, object> s) { int g = Js.Int(s, "goal", 0); return g <= 1 ? T.Get("ssn.goal1") : string.Format(T.Get("ssn.goal"), g); }
        static string Me(Hub A) { string n = A.S.Get("PS3_USER_NAME").Trim(); return n != "" ? n : T.Get("ssn.you"); }
        static string N(int n) { return Printed.N(n); }

        // For the pictures of the windows: as the answers have it, and further down.
        public static void Show(Shell s, Action<string> shot)
        {
            Open(s); Shots.Wait(300, delegate { return false; }); shot("season"); Scroll v = null, one; for (int k = 0; (one = Shots.Find<Scroll>(s, k)) != null; k++) v = one; if (v != null) { var sc = v.View; for (int i = 1; i < 4 && sc.ScrollableHeight > 60; i++) { double to = i * 500; if (to - 440 > sc.ScrollableHeight) break; sc.ScrollToVerticalOffset(to); s.Settle(); shot("season_down" + i); } } s.CloseAll();
        }

        public static void Open(Shell s)
        {
            var A = s.A; Layer l = null; A.Cars.Want(); string title = T.Get("g.season");
            if (A.Cars.List().Count == 0 && !SeasonAsk.There(A, "season")) { l = s.Sheet2(title, A.Cars.None(s, delegate { s.Close(l); Open(s); }), 1048, 700, null); return; }
            var p = new StackPanel { Margin = new Thickness(4, 0, 12, 12) }; var scroll = new Scroll(p); Dictionary<string, object> last = null; Action<Answer> show = null; string was = "";
            show = delegate (Answer a)
            {
                if (a != null) last = a.R; if (last == null && a == null && SeasonAsk.Failed == "") return; int mark = Kept.Of(s, p); p.Children.Clear();
                if (last == null || ModTools.Str(last, "trouble") != "")
                {
                    Printed.Trouble(p, last, T.Get("ssn.t.again"), delegate { SeasonAsk.Ask(A, Script, show, "show"); }, T.Get("ssn.stop"), delegate { AskEnd(s, show); }); s.Settle(); s.PutFirst(p); was = "trouble"; return;
                }
                var slip = Js.Sub(last, "slip"); bool there = ModTools.True(last, "there"), fresh = there && slip != null && !ModTools.True(slip, "seen"), over = ModTools.True(last, "over"); string now = !there ? "none" : fresh ? "slip" : over ? "over" : "race";
                if (!there) None(s, p, last, show); else if (fresh) { Printed.Result(p, slip, Me(A), delegate { SeasonAsk.Ask(A, Script, show, "seen"); }); Down(s, p, last, show, true); } else if (over) Over(s, p, last, show); else { Race(s, p, last, show); Down(s, p, last, show, false); }
                s.Settle(); if (now != was) { scroll.View.ScrollToVerticalOffset(0); s.PutFirst(p); } else Kept.Back(s, p, mark); was = now;
            };
            Action stop = SeasonAsk.Watch(s, delegate { return l; }, delegate { SeasonAsk.Ask(A, Script, show, "show"); }); l = s.Sheet2(title, scroll, 1048, 700, stop); SeasonAsk.Ask(A, Script, show, "show");
        }

        // ---- The start: three old cars, one is to be chosen --------------------------------------------------------------------
        static void None(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; var ink = Paper.On("look"); var g = new Grid { Height = 214, Background = Paper.Sheet("look"), ClipToBounds = true }; var t = new StackPanel { Margin = new Thickness(30, 24, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t);
            var h = Printed.Wrap(Ui.Big(T.Get("ssn.begin.t"), 42, ink), 470); h.LineHeight = 44; h.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; if (T.Get("ssn.begin.t").Length > 40) { h.FontSize = 35; h.LineHeight = 38; } t.Children.Add(h);
            var u = Printed.Wrap(Ui.Label(string.Format(T.Get("ssn.begin.u"), Printed.Cr(Js.Int(r, "money", 0))), 15.5, ink), 470); u.Margin = new Thickness(0, 12, 0, 0); t.Children.Add(u);
            t.VerticalAlignment = VerticalAlignment.Center; t.Margin = new Thickness(30, 0, 0, 8); var a = Printed.Track(A.P, "autumn", 250, 141, 7, 4); a.HorizontalAlignment = HorizontalAlignment.Right; a.VerticalAlignment = VerticalAlignment.Top; a.Margin = new Thickness(0, 26, 26, 0); g.Children.Add(a);
            var b = Printed.Track(A.P, "tsukuba", 236, 133, 7, -4); b.HorizontalAlignment = HorizontalAlignment.Right; b.VerticalAlignment = VerticalAlignment.Top; b.Margin = new Thickness(0, 34, 208, 0); g.Children.Add(b);
            p.Children.Add(Printed.Sheet(g)); p.Children.Add(Printed.Head(T.Get("ssn.first")));
            var w = new Grid(); int i = 0; foreach (var c in ModTools.Rows(r, "first"))
            {
                int k = i++; w.ColumnDefinitions.Add(new ColumnDefinition()); var one = new StackPanel { Margin = new Thickness(0, 0, k < 2 ? 14 : 0, 0) }; Grid.SetColumn(one, k); w.Children.Add(one);
                one.Children.Add(new CarTile(A, c, 314, "", Specs(c) + "  \u00B7  " + CarLook.Num(Js.Int(c, "km", 0)) + " km", false, false, null) { CanStop = false, Margin = new Thickness(0) });
                one.Children.Add(new Btn(T.Get("ssn.begin"), Look2.Main, delegate { SeasonAsk.Ask(A, Script, show, "start", "--car", N(k), "--seed", N(Js.Int(r, "seed", 1))); }) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(0, 12, 0, 0) });
            }
            p.Children.Add(w); var x = Ui.Label(T.Get("ssn.apart"), 13, Ui.Dim); x.HorizontalAlignment = HorizontalAlignment.Left; x.Margin = new Thickness(0, 22, 0, 0); p.Children.Add(x);
        }

        // ---- The next race -------------------------------------------------------------------------------------------------------
        static void Race(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; var x = Js.Sub(r, "next"); if (x == null) return; string of = PaperOf(ModTools.Str(x, "class")); var ink = Paper.On(of); var rounds = ModTools.Rows(r, "calendar");
            string first = string.Format(T.Get("ssn.season"), Js.Int(r, "year", 1)) + "  \u00B7  " + string.Format(T.Get("cr.raceof"), Js.Int(x, "step", 1), rounds.Count) + "  \u00B7  " + ClassOf(r, ModTools.Str(x, "class"));
            var foot = new StackPanel { Orientation = Orientation.Horizontal }; foot.Children.Add(Printed.Drive(s, ink, ModTools.True(r, "on"), delegate (Action go) { SeasonAsk.Ask(A, Script, delegate (Answer b) { show(b); if (b != null) go(); }, "on"); }));
            IconBtn dots = null; dots = new IconBtn(Ui.Dots, T.Get("more"), 38, delegate
            {
                var m = new List<Entry> { new Entry(T.Get("ssn.skip"), delegate { s.Ask(T.Get("ssn.skip"), T.Get("ssn.skip.t"), T.Get("ssn.skip"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "skip"); }, null); }), null, End(s, show) };
                s.OpenMenu(Ui.Where(dots, s), 260, m);
            }) { Paper = ink, Margin = new Thickness(8, 0, 0, 0) }; foot.Children.Add(dots);
            Printed.Next(A, p, x, first, of, ModTools.Rows(r, "table"), 20, rounds.Count, foot);
        }
        static Entry End(Shell s, Action<Answer> show) { return new Entry(T.Get("ssn.stop"), delegate { AskEnd(s, show); }); }
        static void AskEnd(Shell s, Action<Answer> show) { s.Ask(T.Get("ssn.stop"), T.Get("ssn.stop.t"), T.Get("ssn.stop"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(s.A, Script, show, "stop"); }, null); }

        // ---- Below: the calendar, the table, what one drives for, the cars ------------------------------------------------------
        static void Down(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show, bool result)
        {
            var A = s.A; var next = Js.Sub(r, "next"); int step = Js.Int(next, "step", -1); var call = Js.Sub(r, "call"); if (call != null && !result) p.Children.Add(Call(s, r, call, show));
            p.Children.Add(Printed.Calendar(A.P, ModTools.Rows(r, "calendar"), step, W));
            var g = new Grid(); g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(560) }); g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(28) }); g.ColumnDefinitions.Add(new ColumnDefinition()); p.Children.Add(g);
            var left = new StackPanel(); g.Children.Add(left); left.Children.Add(Printed.Head(T.Get("ssn.table"))); left.Children.Add(Printed.Table(ModTools.Rows(r, "table"), Me(A), 560));
            var right = new StackPanel(); Grid.SetColumn(right, 2); g.Children.Add(right); right.Children.Add(Printed.Head(Printed.Cr(Js.Int(r, "money", 0))));
            var seat = Js.Sub(r, "seat"); if (seat != null) right.Children.Add(Seat(A, seat)); else foreach (var c in ModTools.Rows(r, "cars")) if (ModTools.True(c, "drives")) right.Children.Add(Own(s, c, show));
            var sp = ModTools.Rows(r, "sponsors"); var of = ModTools.Rows(r, "offers"); if (sp.Count + of.Count > 0) { var h = Printed.Head(T.Get("ssn.sponsors")); h.Margin = new Thickness(0, 20, 0, 6); right.Children.Add(h); }
            foreach (var x in sp) right.Children.Add(Sponsor(s, x, 0, false, show)); int i = 0, most = Js.Int(r, "places", 1); foreach (var x in of) { i++; right.Children.Add(Sponsor(s, x, i, sp.Count < most, show)); }
            var news = Js.Strings(r, "news"); if (news.Count > 0)
            {
                left.Children.Add(Printed.Head(T.Get("ssn.news"))); int k = 0;
                foreach (string n in news) { if (k++ >= 6) break; var line = Printed.Wrap(Ui.Label(n, 14, k <= 2 ? Ui.Text : Ui.Dim), 540); line.Margin = new Thickness(0, 0, 0, 7); left.Children.Add(line); }
            }
            var cars = new WrapPanel { Margin = new Thickness(0, 0, -14, 0) }; var have = ModTools.Rows(r, "cars"); bool more = have.Count > 1 || have.Count > 0 && seat != null; if (more) { p.Children.Add(Printed.Head(T.Get("ssn.garage"))); p.Children.Add(cars); }
            if (more) foreach (var c in have)
            {
                var car = c; string id = N(Js.Int(c, "id", 0)); bool drives = ModTools.True(c, "drives"), fits = ModTools.True(c, "fits"); var m = new List<Entry>(); int repair = Js.Int(c, "repair", 0);
                if (!drives && fits && seat == null) m.Add(new Entry(T.Get("ssn.ride"), delegate { SeasonAsk.Ask(A, Script, show, "ride", id); }));
                if (repair > 0) m.Add(new Entry(T.Get("ssn.repair"), null) { Do = delegate { SeasonAsk.Ask(A, Script, show, "repair", id); }, Right = delegate { return Printed.Cr(repair); } });
                if (ModTools.True(c, "sells")) m.Add(new Entry(T.Get("ssn.sell"), null) { Do = delegate { SeasonAsk.Ask(A, Script, show, "sell", id); }, Right = delegate { return Printed.Cr(Js.Int(car, "value", 0)); } });
                cars.Children.Add(new CarTile(A, c, 232, "", drives ? T.Get("ssn.driven") : fits ? Specs(c) : T.Get("ssn.f.class"), !fits, drives, delegate (CarTile t) { if (m.Count > 0) s.OpenMenu(Ui.Where(t, s), 280, m); }));
            }
            var market = ModTools.Rows(r, "market"); if (market.Count > 0) { p.Children.Add(Printed.Head(T.Get("ssn.market"))); var w = new WrapPanel { Margin = new Thickness(0, 0, -14, 0) }; p.Children.Add(w); int k = 0;
                foreach (var c in market) { int n = k++; int price = Js.Int(c, "price", 0); bool fits = ModTools.True(c, "fits"), yours = ModTools.True(c, "yours"); w.Children.Add(new CarTile(A, c, 232, Printed.Cr(price), yours ? T.Get("ssn.again") : fits ? Specs(c) : T.Get("ssn.f.class"), !fits, false, delegate (CarTile t) {
                    s.OpenMenu(Ui.Where(t, s), 280, new List<Entry> { new Entry(T.Get("ssn.buy"), null) { Do = delegate { SeasonAsk.Ask(A, Script, show, "buy", N(n)); }, Right = delegate { return Printed.Cr(price); } } }); })); } }
            if (ModTools.Rows(r, "history").Count > 0) Past(s, p, r, show);
            Ways(s, p, r, show);
        }
        // The team one drives for.
        static FrameworkElement Seat(Hub A, Dictionary<string, object> q)
        {
            int c = Js.Int(q, "colour", 0x22334B); var ink = Paper.On(c); var g = new Grid { Height = 176, Background = Paper.Sheet(c), ClipToBounds = true }; var car = Printed.CarPrint(A, Js.Sub(q, "car"), 178, 96, 5, 3); car.HorizontalAlignment = HorizontalAlignment.Right; car.VerticalAlignment = VerticalAlignment.Bottom; car.Margin = new Thickness(0, 0, 14, 14); g.Children.Add(car);
            var t = new StackPanel { Margin = new Thickness(18, 12, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t); t.Children.Add(Printed.Fit(ModTools.Str(q, "team"), 32, 350, ink));
            var goal = Ui.Bold(Goal(q), 14, ink); goal.HorizontalAlignment = HorizontalAlignment.Left; t.Children.Add(goal); var w = Printed.Figure(CarLook.Num(Js.Int(q, "wage", 0)), "Cr.", T.Get("ssn.perrace"), ink); w.Margin = new Thickness(0, 14, 0, 0); t.Children.Add(w); return Printed.Sheet(g);
        }
        // One's own car: what it is, how it is, and the workshop.
        static FrameworkElement Own(Shell s, Dictionary<string, object> c, Action<Answer> show)
        {
            var A = s.A; int cond = Js.Int(c, "cond", 100), repair = Js.Int(c, "repair", 0); var g = new Grid { Height = 208 }; var pic = new Border { Width = 388, Height = 208, CornerRadius = new CornerRadius(8), Background = CarLook.Floor, ClipToBounds = true, HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(pic); CarLook.Put(pic, A.P, A.Cars.Of(ModTools.Str(c, "label")), 388, 208, Js.Int(c, "colour", -1));
            var t = new StackPanel { Margin = new Thickness(16, 12, 16, 0), VerticalAlignment = VerticalAlignment.Top }; var n = Ui.Bold(ModTools.Str(c, "name"), 14.5, Ui.Text); n.ToolTip = n.Text; t.Children.Add(n); t.Children.Add(Ui.Label(Specs(c), 12.5, Ui.Dim)); g.Children.Add(t);
            var b = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Bottom, Height = 36, Margin = new Thickness(16, 0, 0, 12) }; g.Children.Add(b);
            var bar = new StackPanel { Width = 128, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 20, 0) }; bar.Children.Add(Ui.Label(T.Get("ssn.cond") + "  " + cond + "%", 12.5, cond < 40 ? Ui.RedHot : Ui.Text)); var rail = new Grid { Height = 5, Margin = new Thickness(0, 5, 0, 0) }; rail.Children.Add(new Border { CornerRadius = new CornerRadius(2.5), Background = Ui.Hot }); rail.Children.Add(new Border { CornerRadius = new CornerRadius(2.5), Background = cond < 40 ? Ui.RedHot : Ui.Text, HorizontalAlignment = HorizontalAlignment.Left, Width = 128 * Math.Max(0.03, cond / 100.0) }); bar.Children.Add(rail); b.Children.Add(bar);
            if (repair > 0) g.Children.Add(new Btn(T.Get("ssn.repair") + "  " + Printed.Cr(repair), cond < 40 ? Look2.Main : Look2.Plain, delegate { SeasonAsk.Ask(A, Script, show, "repair", N(Js.Int(c, "id", 0))); }) { HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 12, 12) }); return g;
        }
        // n: 0 one that pays already, else the number of the offer.
        static FrameworkElement Sponsor(Shell s, Dictionary<string, object> x, int n, bool room, Action<Answer> show)
        {
            var t = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; t.Children.Add(Ui.Bold(ModTools.Str(x, "name"), 14, n == 0 ? Ui.Text : Ui.Dim)); int need = Js.Int(x, "need", 1), have = Js.Int(x, "have", 0); var u = Ui.Label(ModTools.Str(x, "wish") + (n == 0 && need > 1 ? "  " + have + " / " + need : need > 1 ? "  \u00D7" + need : ""), 12.5, Ui.Dim); u.ToolTip = u.Text; t.Children.Add(u);
            var right = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center }; right.Children.Add(Ui.Big(Printed.Cr(Js.Int(x, "pay", 0)), 17, n == 0 ? Ui.Text : Ui.Dim)); if (n > 0 && room) right.Children.Add(new Btn(T.Get("ssn.sign"), Look2.Plain, delegate { SeasonAsk.Ask(s.A, Script, show, "sign", N(n - 1)); }) { Height = 30, Margin = new Thickness(12, 0, 0, 0) });
            var g = Printed.Two(t, right); g.Height = 50; var b = new StackPanel(); b.Children.Add(g); b.Children.Add(new Border { Height = 1, Background = Ui.Line }); return b;
        }
        // A team wants one for the rest of the season.
        static FrameworkElement Call(Shell s, Dictionary<string, object> r, Dictionary<string, object> q, Action<Answer> show)
        {
            int c = Js.Int(q, "colour", 0x22334B); var ink = Paper.On(c); var g = new Grid { Height = 132, Background = Paper.Sheet(c), ClipToBounds = true }; var car = Printed.CarPrint(s.A, Js.Sub(q, "car"), 178, 94, 5, -2.5); car.HorizontalAlignment = HorizontalAlignment.Left; car.Margin = new Thickness(26, 0, 0, 0); car.VerticalAlignment = VerticalAlignment.Center; g.Children.Add(car);
            var t = new StackPanel { Margin = new Thickness(244, 0, 330, 0), VerticalAlignment = VerticalAlignment.Center }; g.Children.Add(t); t.Children.Add(Printed.Fit(string.Format(T.Get("ssn.call"), ModTools.Str(q, "team")), 29, 400, ink)); t.Children.Add(Ui.Label(T.Get("ssn.call.t"), 14, ink));
            var u = Ui.Bold(Goal(q) + "  \u00B7  " + Printed.Cr(Js.Int(q, "wage", 0)) + " " + T.Get("ssn.perrace").ToLower(CultureInfo.CurrentCulture), 14, ink); u.Margin = new Thickness(0, 6, 0, 0); u.ToolTip = u.Text; t.Children.Add(u);
            var b = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 0, 26, 0) }; g.Children.Add(b); b.Children.Add(new Btn(T.Get("b.accept"), Printed.On(ink), delegate { SeasonAsk.Ask(s.A, Script, show, "answer", "yes"); }) { Height = 38 }); b.Children.Add(new Btn(T.Get("ssn.no"), Look2.Plain, delegate { SeasonAsk.Ask(s.A, Script, show, "answer", "no"); }) { Height = 38, Margin = new Thickness(10, 0, 0, 0) });
            var all = Printed.Sheet(g); all.Margin = new Thickness(0, 12, 0, 0); return all;
        }

        // ---- The season is over: how it ended, and the offers for the next ------------------------------------------------------
        static void Over(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; int place = Js.Int(r, "place", 0), year = Js.Int(r, "year", 1); string kind = ModTools.Str(r, "class"), of = PaperOf(kind); var ink = Paper.On(of); var g = new Grid { Height = 236, Background = Paper.Sheet(of), ClipToBounds = true };
            var t = new StackPanel { Margin = new Thickness(30, 24, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t); var k = Ui.Big(string.Format(T.Get("ssn.season"), year) + "  \u00B7  " + ClassOf(r, kind), 17, ink); k.Opacity = 0.8; k.HorizontalAlignment = HorizontalAlignment.Left; t.Children.Add(k);
            t.Children.Add(Printed.Fit(place == 1 ? T.Get("ssn.champion") : "P" + place, place == 1 ? 78 : 104, 470, ink)); var table = ModTools.Rows(r, "table"); int pts = 0; foreach (var x in table) if (Js.Int(x, "n", -1) == 0) pts = Js.Int(x, "points", 0);
            var u = Ui.Bold(string.Format(T.Get("ssn.points"), pts) + "  \u00B7  " + Printed.Cr(Js.Int(r, "money", 0)), 16, ink); u.HorizontalAlignment = HorizontalAlignment.Left; t.Children.Add(u);
            Printed.Podium(g, table, of, Me(A));
            p.Children.Add(Printed.Sheet(g));
            foreach (var h in ModTools.Rows(r, "history")) if (Js.Int(h, "year", 0) == year && Js.Int(h, "place", 0) == 1 && !ModTools.True(h, "given")) p.Children.Add(Gift(s, h, show));

            p.Children.Add(Printed.Head(T.Get("ssn.what"))); var w = new WrapPanel { Margin = new Thickness(0, 0, -16, 0) }; p.Children.Add(w); int at = 0;
            foreach (var c in ModTools.Rows(r, "choices")) w.Children.Add(Choice(s, r, c, at++, show));
            var down = new Grid(); down.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(560) }); down.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(28) }); down.ColumnDefinitions.Add(new ColumnDefinition()); p.Children.Add(down);
            var l = new StackPanel(); down.Children.Add(l); l.Children.Add(Printed.Head(T.Get("ssn.final"))); l.Children.Add(Printed.Table(table, Me(A), 560)); var rt = new StackPanel(); Grid.SetColumn(rt, 2); down.Children.Add(rt); rt.Children.Add(Printed.Head(T.Get("ssn.news")));
            int q = 0; foreach (string n in Js.Strings(r, "news")) { if (q++ >= 11) break; var line = Printed.Wrap(Ui.Label(n, 14, q <= 4 ? Ui.Text : Ui.Dim), 380); line.Margin = new Thickness(0, 0, 0, 8); rt.Children.Add(line); }
            Past(s, p, r, show); Ways(s, p, r, show);
        }
        // A title brings its car into the real garage, once.
        static FrameworkElement Gift(Shell s, Dictionary<string, object> h, Action<Answer> show)
        {
            var car = Js.Sub(h, "car"); var d = new DockPanel(); if (car == null) return d; var c = new Border { Width = 118, Height = 62, CornerRadius = new CornerRadius(6), Background = CarLook.Floor, ClipToBounds = true, Margin = new Thickness(0, 0, 16, 0) }; CarLook.Put(c, s.A.P, s.A.Cars.Of(ModTools.Str(car, "label")), 118, 62, Js.Int(car, "colour", -1)); DockPanel.SetDock(c, Dock.Left); d.Children.Add(c);
            var b = new Btn(T.Get("cr.take"), Look2.Main, delegate { SeasonAsk.Change(s.A, Script, delegate (Answer a) { if (a == null) return; s.A.Say(T.Get("sea.gift")); show(a); }, "claim", N(Js.Int(h, "year", 0))); }) { Margin = new Thickness(12, 0, 0, 0) }; DockPanel.SetDock(b, Dock.Right); d.Children.Add(b);
            var t = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; t.Children.Add(Ui.Bold(ModTools.Str(car, "name"), 14.5, Ui.Text)); t.Children.Add(Ui.Label(T.Get("ssn.gift"), 13, Ui.Dim)); d.Children.Add(t); return new Border { Background = Ui.Card, CornerRadius = new CornerRadius(8), Padding = new Thickness(12), Margin = new Thickness(0, 12, 0, 0), Child = d };
        }
        // An offer for the next season: a team's on its own paper, one's own car on the cream one.
        static FrameworkElement Choice(Shell s, Dictionary<string, object> r, Dictionary<string, object> c, int n, Action<Answer> show)
        {
            bool team = ModTools.Str(c, "kind") == "seat"; int col = Js.Int(c, "colour", 0), price = Js.Int(c, "price", 0); var ink = team ? Paper.On(col) : Paper.Ink; var g = new Grid { Height = 208, Background = team ? Paper.Sheet(col) : Paper.Sheet("cream"), ClipToBounds = true }; var car = Js.Sub(c, "car");
            var pic = Printed.CarPrint(s.A, car, 186, 99, 6, n % 2 == 0 ? 3 : -2.6); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Top; pic.Margin = new Thickness(0, 60, 18, 0); g.Children.Add(pic);
            var t = new StackPanel { Margin = new Thickness(22, 15, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t); t.Children.Add(Printed.Fit(team ? ModTools.Str(c, "team") : T.Get("ssn.own"), 32, 430, ink)); string of = ClassOf(r, ModTools.Str(c, "class"));
            var a = Ui.Bold(of + (team ? "  \u00B7  " + Goal(c) : ""), 14.5, ink); a.HorizontalAlignment = HorizontalAlignment.Left; a.MaxWidth = 430; t.Children.Add(a); var f = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 14, 0, 0) }; t.Children.Add(f);
            if (team) f.Children.Add(Printed.Figure(CarLook.Num(Js.Int(c, "wage", 0)), "Cr.", T.Get("ssn.perrace"), ink)); else if (price > 0) f.Children.Add(Printed.Figure(CarLook.Num(price), "Cr.", T.Get("ssn.buy"), ink)); else f.Children.Add(Printed.Figure(CarLook.Num(Js.Int(car, "power", 0)), "PS", T.Get("ssn.isyours"), ink));
            if (team && ModTools.Str(c, "takes") != "") g.ToolTip = string.Format(T.Get("ssn.takes"), ModTools.Str(c, "takes")); else if (!team) g.ToolTip = ModTools.Str(car, "name");
            var b = new Btn(T.Get(team ? "ssn.sign" : "ssn.enter"), Printed.On(ink), delegate { SeasonAsk.Ask(s.A, Script, show, "choose", N(n)); }) { Height = 38, MinWidth = 104, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(22, 0, 0, 20) }; g.Children.Add(b);
            var all = Printed.Sheet(g); all.Width = 480; all.Margin = new Thickness(0, 0, 16, 16); return all;
        }
        // The seasons so far, the last one first.
        static void Past(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var l = ModTools.Rows(r, "history"); if (l.Count == 0) return; p.Children.Add(Printed.Head(T.Get("ssn.past"))); var w = new WrapPanel { Margin = new Thickness(0, 0, -12, 0) }; p.Children.Add(w); l.Reverse();
            foreach (var h in l)
            {
                int place = Js.Int(h, "place", 0), year = Js.Int(h, "year", 0); string of = PaperOf(ModTools.Str(h, "class")); var ink = Paper.On(of); var g = new Grid { Height = 104, Background = Paper.Sheet(of), ClipToBounds = true };
                var a = Ui.Big(string.Format(T.Get("ssn.season"), year), 14, ink); a.Opacity = 0.8; a.VerticalAlignment = VerticalAlignment.Top; a.Margin = new Thickness(14, 9, 0, 0); g.Children.Add(a); var b = Printed.Tight(Ui.Big("P" + place, 46, ink)); b.Margin = new Thickness(13, 2, 0, 0); b.HorizontalAlignment = HorizontalAlignment.Left; g.Children.Add(b);
                string cl = ClassOf(r, ModTools.Str(h, "class")); var c = Ui.Label(cl, cl.Length > 18 ? 11.5 : 12.5, ink); c.VerticalAlignment = VerticalAlignment.Bottom; c.Margin = new Thickness(14, 0, 8, 9); g.Children.Add(c);
                bool take = place == 1 && !ModTools.True(h, "given") && year < Js.Int(r, "year", 0); var it = new Tile(string.Format(T.Get("ssn.season"), year) + ", P" + place, g, take, delegate { SeasonAsk.Change(s.A, Script, delegate (Answer x) { if (x == null) return; s.A.Say(T.Get("sea.gift")); show(x); }, "claim", N(year)); }) { Width = 153, Margin = new Thickness(0, 0, 11, 12) };
                if (take) { var tag = new Border { Background = Paper.Cream, CornerRadius = new CornerRadius(2), Padding = new Thickness(7, 1, 7, 2), HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(0, 9, 8, 0), RenderTransform = new RotateTransform(3), Child = Ui.Big(T.Get("cr.car"), 13, Paper.Ink) }; g.Children.Add(tag); it.ToolTip = T.Get("cr.take"); }
                string first = ModTools.Str(h, "first"); if (!take) it.ToolTip = place == 1 ? T.Get("ssn.champion") : "P1: " + first; w.Children.Add(it);
            }
        }
        class Tile : Stop
        {
            public Tile(string say, FrameworkElement inside, bool press, Action a) { Say = say; Child = inside; CanStop = press; CornerRadius = new CornerRadius(4); BorderThickness = new Thickness(2); if (press) { Cursor = Cursors.Hand; Click += a; } }
        }
        // How it is set: in the game or not, the rivals, the length.
        static void Ways(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; var l = new RowList { Margin = new Thickness(13, 16, 13, 0) }; p.Children.Add(l);
            if (!ModTools.True(r, "over")) { var v = new OnOff(ModTools.True(r, "on"), T.Get("on"), T.Get("off")); v.S.Changed += delegate (bool on) { SeasonAsk.Ask(A, Script, show, on ? "on" : "off"); }; l.Add(T.Get("sea.ingame"), T.Get("ssn.where"), v); }
            var a = new Segments(new[] { T.Get("ssn.auto"), T.Get("ssn.easy"), T.Get("ssn.normal"), T.Get("ssn.hard") }, Math.Max(0, Array.IndexOf(Rivals1, ModTools.Str(r, "rivals")))); a.Changed += delegate (int i) { SeasonAsk.Ask(A, Script, show, "set", "--rivals", Rivals1[i]); }; l.Add(T.Get("cr.field"), null, a);
            var b = new Segments(new[] { T.Get("ssn.short"), T.Get("ssn.normal"), T.Get("ssn.long") }, Math.Max(0, Array.IndexOf(Lengths, ModTools.Str(r, "length")))); b.Changed += delegate (int i) { SeasonAsk.Ask(A, Script, show, "set", "--length", Lengths[i]); }; l.Add(T.Get("g.endurance"), null, b);
            if (ModTools.True(r, "over")) { var e = End(s, show); p.Children.Add(new Btn(e.Name, Look2.Plain, e.Do) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(0, 18, 0, 0) }); }
        }
    }
}
