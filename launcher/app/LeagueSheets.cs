// The windows of the races: a result, the drivers in the order of their rating or of the season's points, and what the stewards look at.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;

namespace Gt5Launcher
{
    static class LeagueSheets
    {
        public static Scroll Lately;        // the rows of the last result (pictures of its lower end)
        static StackPanel Rows1() { return new StackPanel { Margin = new Thickness(13.5, 0, 13.5, 8) }; }
        static void Say(Grid at, string text) { at.Children.Clear(); at.Children.Add(new Nothing(text, null)); }

        // -- a result --
        public static void Result(Shell s, string race, string k)
        {
            var G = s.A.League; var place = new Grid(); bool closed = false; Say(place, "..."); var r0 = race; Action read = null;
            s.Of = ""; var l = s.Sheet2(T.Get("lg.result"), place, 900, 620, delegate { closed = true; });
            read = delegate
            {
                G.Get("/api/race?id=" + Uri.EscapeDataString(r0) + "&k=" + Uri.EscapeDataString(k), delegate (int st, Dictionary<string, object> d)
                {
                    if (closed) return; if (st != 200) { Say(place, League.Why(st, d)); return; }
                    string state = ModTools.Str(d, "state");
                    if (state == "open" || state == "wait") { Say(place, string.Format(T.Get("lg.r.open"), Js.Int(d, "said", 0))); s.A.After(10000, delegate { if (!closed) read(); }); return; }
                    place.Children.Clear(); place.Children.Add(Shown(s, d, read)); s.Settle(); s.PutFirst(place);
                });
            };
            read();
        }
        static string Broken(string why)
        {
            switch (why)
            {
                case "": return ""; case "car": case "grip": return T.Get("lg.y.car"); case "pilot": return T.Get("lg.y.pilot"); case "odd": return T.Get("lg.y.odd");
                case "alone": case "reports": case "disagree": case "cut": return T.Get("lg.void"); default: return T.Get("lg.y.rules");
            }
        }
        static FrameworkElement Shown(Shell s, Dictionary<string, object> d, Action again)
        {
            var A = s.A; var G = A.League; var race = Js.Sub(d, "race"); var order = ModTools.Rows(d, "order"); string me = ModTools.Str(Js.Sub(G.Me, "me"), "id"), track = ModTools.Str(race, "track"), why = ModTools.Str(d, "why");
            Dictionary<string, object> mine = null; long win = 0; int laps = 0; foreach (var x in order) { if (me != "" && ModTools.Str(x, "id") == me) mine = x; if (win == 0 && Js.Int(x, "out", 0) == 0) { win = League.Long(x, "ms"); laps = Js.Int(x, "laps", 0); } }
            var p = Rows1(); var scroll = Lately = new Scroll(p) { Margin = new Thickness(-14, 0, -18, 0) };
            var top = new DockPanel { Height = 126, Margin = new Thickness(0, 2, 0, 14) }; var pic = RaceLook.Scene(A.P, track, null, 224, 126); DockPanel.SetDock(pic, Dock.Left); top.Children.Add(pic); p.Children.Add(top);
            var t = new StackPanel { Margin = new Thickness(24, 0, 0, 0), VerticalAlignment = VerticalAlignment.Center }; top.Children.Add(t);
            t.Children.Add(Ui.Big(League.Track(track), 25, Ui.Text)); var u = Ui.Label(PageMods.Under(Lg.When(G, League.Long(race, "at")), Lg.Rules(race)), 13.5, Ui.Dim); u.Margin = new Thickness(0, 5, 0, 12); t.Children.Add(u);
            if (why != "") { var v = Ui.Label(T.Get("lg.v." + why), 15, Ui.Text); t.Children.Add(v); }
            else if (mine != null)
            {
                var f = new StackPanel { Orientation = Orientation.Horizontal }; t.Children.Add(f);
                Action<string, FrameworkElement, FrameworkElement> fig = delegate (string what, FrameworkElement big, FrameworkElement by)
                {
                    var c = new StackPanel { Margin = new Thickness(0, 0, 38, 0) }; var h = new StackPanel { Orientation = Orientation.Horizontal, Height = 28 }; h.Children.Add(big); if (by != null) { by.Margin = new Thickness(10, 0, 0, 0); h.Children.Add(by); }
                    c.Children.Add(h); c.Children.Add(Ui.Label(what, 12.5, Ui.Dim)); f.Children.Add(c);
                };
                fig(string.Format(T.Get("lg.r.of"), order.Count), Ui.Big(Js.Int(mine, "out", 0) == 1 ? T.Get("lg.r.out") : Lg.Nth(Js.Int(mine, "place", 0)), 25, Ui.Text), null);
                fig(T.Get("lg.rating"), Ui.Big(Js.Int(mine, "r1", 0).ToString(CultureInfo.CurrentCulture), 25, Ui.Text), Lg.Change(Js.Int(mine, "r1", 0) - Js.Int(mine, "r0", 0), 14));
                fig(T.Get("lg.safety"), Ui.Big(Js.Int(mine, "s1", 0).ToString(CultureInfo.CurrentCulture), 25, Ui.Text), Lg.Change(Js.Int(mine, "s1", 0) - Js.Int(mine, "s0", 0), 14));
                if (Js.Int(mine, "points", 0) > 0) fig(T.Get("lg.points"), Ui.Big("+" + Js.Int(mine, "points", 0), 25, Ui.Text), null);
                string bad = ModTools.Str(mine, "why"); if (bad != "") { u.Text = Broken(bad); u.Foreground = Ui.Text; }
                // The best lap of the race beside the world's.
                var lap = Js.Sub(d, "lap");
                if (lap != null) fig(string.Format(T.Get("lg.r.world"), Lg.Nth(Js.Int(lap, "place", 1))), Ui.Big(Js.Lap(Js.Int(lap, "ms", 0)), 25, Ui.Text), null);
            }
            var w = new double[] { 40, 0, 104, 92, 78, 62, 62 };
            p.Children.Add(TRow.Heads(w, true, "", "<" + T.Get("lg.drivers"), T.Get("lg.r.time"), T.Get("lg.r.best"), T.Get("lg.r.hits"), T.Get("lg.rating"), T.Get("lg.points")));
            foreach (var x in order)
            {
                string name = ModTools.Str(x, "name"), id = ModTools.Str(x, "id"), no = ModTools.Str(x, "why"); bool own = x == mine, out1 = Js.Int(x, "out", 0) == 1; long ms = League.Long(x, "ms"); int hits = Js.Int(x, "hits", 0), points = Js.Int(x, "points", 0), behind = laps - Js.Int(x, "laps", 0);
                string time = out1 ? T.Get("lg.r.out") : ms <= 0 ? "" : behind > 0 ? "+" + string.Format(T.Get(behind == 1 ? "lg.r.lap" : "cr.laps"), behind) : ms == win ? Js.Lap((int)ms) : Lg.Gap(ms - win);
                var row = new TRow(name, w, own, true, Lg.Place(out1 ? 0 : Js.Int(x, "place", 0)), Lg.Who(name, own), Lg.N(time, false), Lg.N(Js.Lap(Js.Int(x, "best", 0)), true), Lg.N(hits > 0 ? hits.ToString(CultureInfo.CurrentCulture) : "", true),
                    no != "" ? Lg.N("\u2013", true) : Lg.Change(Js.Int(x, "r1", 0) - Js.Int(x, "r0", 0), 14), Lg.N(points > 0 ? "+" + points : "", true));
                if (no != "" && why == "") row.ToolTip = Broken(no); if (!own && id != "" && me != "") row.With(delegate { return new[] { Name(s, id, name) }; }); p.Children.Add(row);
            }
            var con = ModTools.Rows(d, "hits");
            if (con.Count > 0)
            {
                var h = Ui.Big(T.Get("lg.r.yours"), 21, Ui.Text); h.Margin = new Thickness(0, 24, 0, 6); p.Children.Add(h);
                foreach (var x in con)
                {
                    int hit = Js.Int(x, "id", 0), share = Js.Int(x, "share", 0); string v = ModTools.Str(x, "verdict"), who = ModTools.Str(x, "with"); Value val;
                    if (v != "" && v != "none") val = new Word(T.Get(v == "both" ? "lg.c.both" : share >= 50 ? "lg.c.you" : "lg.c.them")); else if (v == "none") val = new Word(T.Get("lg.c.none")); else if (Js.Int(x, "asked", 0) == 1) val = new Word(T.Get("lg.c.asked"));
                    else if (Js.Int(x, "can", 0) == 1) val = new Buttons(new Btn(T.Get("lg.c.ask"), Look2.Plain, delegate { G.Do("/api/ask", new Dictionary<string, object> { { "hit", hit } }, delegate { again(); }); })); else val = new Word("");
                    var row = new Row(string.Format(T.Get("lg.c.with"), who == "" ? T.Get("lg.gone") : who), PageMods.Under(Lg.Clock(League.Long(x, "t")), string.Format(T.Get("lg.c.share"), share), string.Format(T.Get("lg.c.points"), League.Num(x, "mine").ToString("0.#", CultureInfo.CurrentCulture))), val);
                    p.Children.Add(row); p.Children.Add(new Border { Height = 1, Background = Ui.Line });
                }
            }
            return scroll;
        }
        // "A name that hurts": three who say so, and it is a number until somebody has looked.
        public static Entry Name(Shell s, string id, string name)
        {
            return new Entry(T.Get("lg.name"), delegate { s.Ask(string.Format(T.Get("lg.name.sure"), name), null, T.Get("b.report"), T.Get("b.cancel"), delegate { s.A.League.Do("/api/report", new Dictionary<string, object> { { "id", id } }, delegate { s.Say(T.Get("lg.thanks")); }); }, null); });
        }

        // -- the drivers --
        public static void Ratings(Shell s)
        {
            var G = s.A.League; var p = Rows1(); bool closed = false; int from = 0, shown = 0; bool season = false; string me = ModTools.Str(Js.Sub(G.Me, "me"), "id"); Action read = null; Btn more = null;
            var which = new Segments(new[] { T.Get("lg.rating"), T.Get("lg.season") }, 0) { HorizontalAlignment = HorizontalAlignment.Left, Width = 340 }; var side = Ui.Label("", 13.5, Ui.Dim); side.HorizontalAlignment = HorizontalAlignment.Right;
            var bar = new Held(which) { HorizontalAlignment = HorizontalAlignment.Left }; var top = new Grid { Margin = new Thickness(0, 0, 0, 8) }; top.Children.Add(bar); top.Children.Add(side);
            var d1 = new DockPanel(); DockPanel.SetDock(top, Dock.Top); d1.Children.Add(top); d1.Children.Add(new Scroll(p) { Margin = new Thickness(-14, 0, -18, 0) });
            read = delegate
            {
                bool now = season; int at = from; G.Look("/api/drivers?" + (now ? "by=season&" : "") + "from=" + at, delegate (int st, Dictionary<string, object> d)
                {
                    if (closed || now != season || at != from) return; if (at == 0) { p.Children.Clear(); shown = 0; } else p.Children.Remove(more);
                    if (st != 200) { p.Children.Add(new Nothing(League.Why(st, d), null) { Margin = new Thickness(0, 90, 0, 0) }); return; }
                    var l = ModTools.Rows(d, "drivers"); var se = Js.Sub(d, "season"); side.Text = now && se != null ? string.Format(T.Get("lg.until"), G.Local(League.Long(se, "to") - 60000).ToString("M", CultureInfo.CurrentCulture)) : "";
                    if (l.Count == 0 && at == 0) { p.Children.Add(new Nothing(T.Get("lg.nobody"), null) { Margin = new Thickness(0, 90, 0, 0) }); return; }
                    var w = now ? new double[] { 46, 0, 90, 90, 90 } : new double[] { 46, 0, 96, 82, 82, 82 };
                    if (at == 0) p.Children.Add(now ? TRow.Heads(w, true, "", "<" + T.Get("lg.drivers"), T.Get("lg.points"), T.Get("lg.races"), T.Get("lg.wins")) : TRow.Heads(w, true, "", "<" + T.Get("lg.drivers"), T.Get("lg.rating"), T.Get("lg.safety"), T.Get("lg.races"), T.Get("lg.wins")));
                    Action<Dictionary<string, object>> add = delegate (Dictionary<string, object> x)
                    {
                        string id = ModTools.Str(x, "id"), name = ModTools.Str(x, "name"), ra = Js.Int(x, "races", 0).ToString(CultureInfo.CurrentCulture), wi = Js.Int(x, "wins", 0).ToString(CultureInfo.CurrentCulture); bool own = id == me; var no = Lg.Place(Js.Int(x, "place", 0));
                        var row = now ? new TRow(name, w, own, true, no, Lg.Who(name, own), Lg.N(Js.Int(x, "points", 0).ToString(CultureInfo.CurrentCulture), false), Lg.N(ra, true), Lg.N(wi, true)) : new TRow(name, w, own, true, no, Lg.Who(name, own), Lg.Rating(x), Lg.Safety(x), Lg.N(ra, true), Lg.N(wi, true));
                        if (!own && me != "") row.With(delegate { return new[] { Name(s, id, name) }; }); p.Children.Add(row);
                    };
                    foreach (var x in l) add(x); shown += l.Count; var mine = Js.Sub(d, "mine"); if (at == 0 && mine != null && Js.Int(mine, "place", 0) > shown) add(mine);
                    if (shown < Js.Int(d, "all", 0)) { more = new Btn(T.Get("more"), Look2.Plain, delegate { from = shown; read(); }) { HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 14, 0, 0) }; p.Children.Add(more); }
                    s.Settle();
                });
            };
            which.Changed += delegate (int i) { season = i == 1; from = 0; read(); };
            s.Sheet2(T.Get("lg.ratings"), d1, 860, 620, delegate { closed = true; }); read();
        }

        // -- the stewards --
        // One contact after the other, from above, without names: who caused it?
        public static void Stewards(Shell s)
        {
            var G = s.A.League; var place = new Grid(); bool closed = false; ClipView view = null; Say(place, "...");
            s.Sheet2(T.Get("lg.stewards"), place, 860, 640, delegate { closed = true; if (view != null) view.Stop(); });
            List<Dictionary<string, object>> l = null; int at = 0; Action show = null;
            show = delegate
            {
                if (view != null) view.Stop(); if (at >= l.Count) { Say(place, T.Get("lg.j.none")); G.AskMe(); return; }
                var x = l[at]; int id = Js.Int(x, "id", 0); view = new ClipView(ModTools.Str(x, "clip")); var d = new DockPanel();
                var head = new DockPanel { Margin = new Thickness(0, 0, 0, 12) }; var n = Ui.Label((at + 1) + " / " + l.Count, 13.5, Ui.Dim); DockPanel.SetDock(n, Dock.Right); head.Children.Add(n);
                head.Children.Add(Ui.Label(PageMods.Under(League.Track(ModTools.Str(x, "track")), Lg.Clock(League.Long(x, "t")), string.Format(T.Get("lg.j.fast"), Math.Round(League.Num(x, "v") * 3.6).ToString(CultureInfo.CurrentCulture))), 14.5, Ui.Text)); DockPanel.SetDock(head, Dock.Top); d.Children.Add(head);
                var foot = new DockPanel { Margin = new Thickness(0, 16, 0, 0), LastChildFill = false }; DockPanel.SetDock(foot, Dock.Bottom); d.Children.Add(foot);
                var q = Ui.Bold(T.Get("lg.j.who"), 15.5, Ui.Text); DockPanel.SetDock(q, Dock.Left); foot.Children.Add(q);
                Action<string> vote = delegate (string v) { G.Do("/api/vote", new Dictionary<string, object> { { "hit", id }, { "v", v } }, delegate { at++; show(); }); };
                var b = new StackPanel { Orientation = Orientation.Horizontal }; DockPanel.SetDock(b, Dock.Right); foot.Children.Add(b);
                Action<string, string, Brush> one = delegate (string v, string text, Brush c)
                {
                    var e = new Btn(text, v == "skip" ? Look2.Text : Look2.Plain, delegate { vote(v); }) { Margin = new Thickness(8, 0, 0, 0) };
                    if (c != null) b.Children.Add(new Border { Width = 13, Height = 13, CornerRadius = new CornerRadius(3), Background = c, Margin = new Thickness(16, 0, -2, 0), VerticalAlignment = VerticalAlignment.Center }); b.Children.Add(e);
                };
                one("a", T.Get("lg.j.a"), ClipView.First); one("b", T.Get("lg.j.b"), ClipView.Second); one("both", T.Get("lg.c.both"), null); one("skip", T.Get("lg.j.skip"), null);
                d.Children.Add(view); place.Children.Clear(); place.Children.Add(d); s.Settle(); s.PutFirst(foot); view.Start();
            };
            G.Get("/api/cases", delegate (int st, Dictionary<string, object> d)
            {
                if (closed) return; if (st != 200) { Say(place, League.Why(st, d)); return; }
                l = ModTools.Rows(d, "cases"); show();
            });
        }
    }

    // Twelve seconds of a contact from above (gt5_league.h: Clip): eight bytes of head, then for each tenth of a second and each of the two
    // cars its place (int16 x and z in twentieths of a metre), way (256: once round), speed (half metres a second), brake and throttle.
    class ClipView : Border
    {
        public static readonly Brush First = Fix(0xE9B949), Second = Fix(0x5AA9E6); static readonly Brush Tar = Fix(0x24221F), Trail1 = Fix(0x7A6330), Trail2 = Fix(0x35607F), Stopped = Fix(0xE0412F);
        static Brush Fix(int c) { var b = new SolidColorBrush(Ui.Rgb(c)); b.Freeze(); return b; }
        readonly byte[] d; readonly int n; double at; readonly DispatcherTimer timer; DateTime last; readonly Look1 look;
        public ClipView(string clip)
        {
            try { d = Convert.FromBase64String(clip); } catch { d = new byte[0]; } if (d.Length < 8 + 16 || d[0] != 1 || d[1] != 2) d = new byte[8]; n = (d.Length - 8) / 16;
            Background = Tar; CornerRadius = new CornerRadius(8); ClipToBounds = true; Child = look = new Look1(this); at = Ui.Still ? Math.Min(n - 1, 84) : 0;
            if (Ui.Still) return; timer = new DispatcherTimer(DispatcherPriority.Render) { Interval = TimeSpan.FromMilliseconds(30) };
            timer.Tick += delegate { var t = DateTime.UtcNow; at += (t - last).TotalSeconds * 10; last = t; if (at > n + 12) at = 0; look.InvalidateVisual(); };      // (a second at rest, then again from the start)
        }
        public void Start() { last = DateTime.UtcNow; if (timer != null) timer.Start(); }
        public void Stop() { if (timer != null) timer.Stop(); }
        double S16(int o) { return BitConverter.ToInt16(d, o) / 20.0; }
        Point P(int i, int c) { int o = 8 + (i * 2 + c) * 8; return new Point(S16(o), S16(o + 2)); }
        class Look1 : FrameworkElement
        {
            readonly ClipView v; public Look1(ClipView v) { this.v = v; }
            protected override void OnRender(DrawingContext g)
            {
                double w = ActualWidth, h = ActualHeight; if (v.n < 2 || w < 40 || h < 40) return; double t = Math.Min(v.at, v.n - 1.001); int i = (int)t; double f = t - i;
                Func<int, Point> now = delegate (int c) { Point a = v.P(i, c), b = v.P(i + 1, c); return new Point(a.X + (b.X - a.X) * f, a.Y + (b.Y - a.Y) * f); };
                Point p0 = now(0), p1 = now(1); double cx = (p0.X + p1.X) / 2, cy = (p0.Y + p1.Y) / 2, apart = Math.Max(26, Math.Max(Math.Abs(p0.X - p1.X) * h / w, Math.Abs(p0.Y - p1.Y)) + 16), z = h / apart / 1.25;
                Func<Point, Point> to = delegate (Point p) { return new Point(w / 2 + (p.X - cx) * z, h / 2 + (p.Y - cy) * z); };
                // A grid of ten metres shows how fast they move.
                var line = new Pen(Ui.Line, 1); for (double x = Math.Floor((cx - w / 2 / z) / 10) * 10; x < cx + w / 2 / z; x += 10) g.DrawLine(line, to(new Point(x, cy - h / z)), to(new Point(x, cy + h / z)));
                for (double y = Math.Floor((cy - h / 2 / z) / 10) * 10; y < cy + h / 2 / z; y += 10) g.DrawLine(line, to(new Point(cx - w / z, y)), to(new Point(cx + w / z, y)));
                for (int c = 0; c < 2; c++) for (int k = Math.Max(1, i - 40); k <= i; k++) g.DrawLine(new Pen(c == 0 ? Trail1 : Trail2, 3), to(v.P(k - 1, c)), to(v.P(k, c)));
                for (int c = 0; c < 2; c++)
                {
                    int o = 8 + (i * 2 + c) * 8; double turn = v.d[o + 4] * 360 / 256.0, speed = v.d[o + 5] / 2.0 * 3.6, brake = v.d[o + 6] / 255.0, gas = v.d[o + 7] / 255.0; var p = to(c == 0 ? p0 : p1);
                    g.PushTransform(new TranslateTransform(p.X, p.Y)); g.PushTransform(new RotateTransform(turn)); double a = 4.5 * z, b = 1.85 * z;
                    g.DrawRoundedRectangle(c == 0 ? First : Second, null, new Rect(-a / 2, -b / 2, a, b), b * 0.28, b * 0.28); g.DrawRectangle(Tar, null, new Rect(a * 0.08, -b * 0.36, a * 0.14, b * 0.72));
                    if (brake > 0.05) { g.DrawRectangle(Stopped, null, new Rect(-a / 2 - z * 0.25, -b * 0.42, z * 0.4, b * 0.26)); g.DrawRectangle(Stopped, null, new Rect(-a / 2 - z * 0.25, b * 0.16, z * 0.4, b * 0.26)); } g.Pop(); g.Pop();
                    // Speed, throttle and brake of each at the lower edge.
                    double x0 = c == 0 ? 18 : w - 18 - 150, y0 = h - 34; Text(g, Math.Round(speed).ToString(CultureInfo.CurrentCulture) + " km/h", x0, y0 - 20, c == 0 ? First : Second);
                    g.DrawRectangle(Ui.Off, null, new Rect(x0, y0 + 6, 150, 5)); g.DrawRectangle(Ui.Text, null, new Rect(x0, y0 + 6, 150 * gas, 5)); g.DrawRectangle(Ui.Off, null, new Rect(x0, y0 + 15, 150, 5)); g.DrawRectangle(Stopped, null, new Rect(x0, y0 + 15, 150 * brake, 5));
                }
                g.DrawRectangle(Ui.Off, null, new Rect(0, h - 3, w, 3)); g.DrawRectangle(Ui.Text, null, new Rect(0, h - 3, w * t / (v.n - 1), 3));
            }
            static void Text(DrawingContext g, string s, double x, double y, Brush b)
            {
                #pragma warning disable 618
                g.DrawText(new FormattedText(s, CultureInfo.CurrentCulture, FlowDirection.LeftToRight, new Typeface(Ui.Sign, FontStyles.Normal, FontWeights.Bold, FontStretches.Condensed), 19, b), new Point(x, y));
                #pragma warning restore 618
            }
        }
    }
}
