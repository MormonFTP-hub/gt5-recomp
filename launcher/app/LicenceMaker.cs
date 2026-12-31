// The licence maker: up to eight tests of one's own, each with a car, a track and a time or a place for gold, silver and bronze; to drive, to
// keep and to share. GT5\scripts\career_licence.py keeps them, takes the times from who drives them and puts them into the game.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace Gt5Launcher
{
    // A medal as it is printed: a disc with a ring, a star on it for a time quicker than the maker's. A large one is a seal, with a chequered band.
    class Coin : FrameworkElement
    {
        static readonly Brush[] fills = { Fill(0xE3AA32), Fill(0xBFC3C6), Fill(0xB87443) }; static readonly Brush ink = Fill(0x1C1917); readonly int kind; readonly bool star;
        static Brush Fill(int c) { var b = new SolidColorBrush(Ui.Rgb(c)); b.Freeze(); return b; }
        public Coin(string medal, double size) { kind = Math.Max(0, Array.IndexOf(new[] { "gold", "silver", "bronze" }, medal)); star = medal == "maker"; Width = Height = size; VerticalAlignment = VerticalAlignment.Center; IsHitTestVisible = false; }
        protected override void OnRender(DrawingContext dc)
        {
            double r = Width / 2; var c = new Point(r, r); if (r > 18)
            {
                for (int i = 0; i < 24; i++) { double a = i * Math.PI / 12; dc.DrawEllipse(fills[kind], null, new Point(r + Math.Cos(a) * r * 0.92, r + Math.Sin(a) * r * 0.92), r * 0.12, r * 0.12); } dc.DrawEllipse(fills[kind], null, c, r * 0.93, r * 0.93);
                dc.PushClip(new EllipseGeometry(c, r * 0.72, r * 0.72)); double q = r * 0.2; for (int y = 0; y < 3; y++) for (int x = -4; x < 4; x++) if (((x + y) & 1) == 0) dc.DrawRectangle(ink, null, new Rect(r + x * q, r + (y - 1.5) * q, q, q)); dc.Pop();
            }
            else dc.DrawEllipse(fills[kind], null, c, r, r); dc.PushOpacity(0.4); dc.DrawEllipse(null, new Pen(ink, Math.Max(1, r * 0.09)), c, r * 0.74, r * 0.74); dc.Pop(); if (!star) return;
            var g = new StreamGeometry(); using (var x = g.Open()) for (int i = 0; i < 10; i++) { double a = -Math.PI / 2 + i * Math.PI / 5, l = r * (i % 2 == 0 ? 0.56 : 0.25); var p = new Point(r + Math.Cos(a) * l, r + Math.Sin(a) * l); if (i == 0) x.BeginFigure(p, true, true); else x.LineTo(p, true, false); } dc.DrawGeometry(ink, null, g);
        }
    }

    static class LicenceMaker
    {
        const string Script = "career_licence.py"; const double W = 976;
        static readonly string[] Papers = { "drive", "career", "cars", "look", "online", "extra" }, Medals = { "gold", "silver", "bronze" };
        static string N(int n) { return Printed.N(n); }
        static string PaperOf(Dictionary<string, object> c) { return Papers[Math.Max(0, Js.Int(c, "id", 0) > 0 ? Js.Int(c, "id", 0) - 1 : Js.Int(c, "from", 0)) % Papers.Length]; }
        public static string Clock(int ms) { return string.Format(CultureInfo.InvariantCulture, "{0}:{1:00}.{2:000}", ms / 60000, ms / 1000 % 60, ms % 1000); }
        static bool Timed(Dictionary<string, object> t) { return ModTools.Str(t, "goal") == "time"; }
        static string Worth(Dictionary<string, object> t, int v) { return Timed(t) ? Clock(v) : "P" + v; }
        static bool Files(Hub A) { try { return Directory.GetFiles(Path.Combine(A.P.Gt5, "career", "licence", "list"), "*.json").Length > 0; } catch { return false; } }

        public static void Show(Shell s, Action<string> shot)
        {
            Open(s); Shots.Wait(300, delegate { return false; }); shot("licence"); Scroll v = null, one; for (int k = 0; (one = Shots.Find<Scroll>(s, k)) != null; k++) v = one;
            if (v != null && v.View.ScrollableHeight > 60) { v.View.ScrollToVerticalOffset(520); s.Settle(); shot("licence_down"); }
            s.CloseAll(); LicenceForm.Show(s, shot);
        }
        public static void Open(Shell s)
        {
            var A = s.A; Layer l = null; A.Cars.Want(); string title = T.Get("g.licence");
            if (A.Cars.List().Count == 0 && !Files(A)) { l = s.Sheet2(title, A.Cars.None(s, delegate { s.Close(l); Open(s); }), 1048, 700, null); return; }
            var p = new StackPanel { Margin = new Thickness(4, 0, 12, 12) }; var scroll = new Scroll(p); Dictionary<string, object> last = null; Action<Answer> show = null; int at = 0, was = -1; Action<int> look = null;
            show = delegate (Answer a)
            {
                if (a != null) { last = a.R; if (Js.Int(last, "id", 0) > 0) at = Js.Int(last, "id", 0); } if (last == null && a == null && SeasonAsk.Failed == "") return; int mark = Kept.Of(s, p); p.Children.Clear();
                if (last == null) { Printed.Trouble(p, null, T.Get("ssn.t.again"), delegate { SeasonAsk.Ask(A, Script, show, "show"); }, T.Get("lic.out"), delegate { SeasonAsk.Ask(A, Script, show, "off"); }); s.Settle(); s.PutFirst(p); was = -1; return; }
                Dictionary<string, object> big = null; foreach (int want in new[] { at, Js.Int(last, "on", 0), -1 }) if (big == null && want != 0) big = ModTools.Rows(last, "list").Find(delegate (Dictionary<string, object> x) { return ModTools.Str(x, "trouble") == "" && (want < 0 || Js.Int(x, "id", 0) == want); });
                int now = Js.Int(big, "id", 0); if (big != null) Large(s, p, big, show); List(s, p, last, now, show, look);
                s.Settle(); if (now != was) { scroll.View.ScrollToVerticalOffset(0); s.PutFirst(p); } else Kept.Back(s, p, mark); was = now;
            };
            look = delegate (int id) { at = id; last.Remove("id"); show(null); };
            Action stop = SeasonAsk.Watch(s, delegate { return l; }, delegate { SeasonAsk.Ask(A, Script, show, "show"); }); l = s.Sheet2(title, scroll, 1048, 700, stop); SeasonAsk.Ask(A, Script, show, "show");
        }

        // ---- The one that is looked at -------------------------------------------------------------------------------------------
        static void Large(Shell s, StackPanel p, Dictionary<string, object> c, Action<Answer> show)
        {
            var A = s.A; int id = Js.Int(c, "id", 0); bool on = ModTools.True(c, "on"); string of = PaperOf(c), name = ModTools.Str(c, "name"), passed = ModTools.Str(c, "passed"); var ink = Paper.On(of); var tests = ModTools.Rows(c, "tests");
            var g = new Grid { Height = 252, Background = Paper.Sheet(of), ClipToBounds = true }; Dictionary<string, object> car = null; foreach (var t in tests) if (car == null) car = Js.Sub(t, "car");
            if (car != null) { var pic = Printed.CarPrint(A, car, 300, 160, 8, 2.4); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Center; pic.Margin = new Thickness(0, 0, 44, 0); g.Children.Add(pic); }
            if (passed != "") { var seal = new Coin(passed, 92) { HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 306, 20), RenderTransformOrigin = new Point(0.5, 0.5), RenderTransform = new RotateTransform(-9) }; g.Children.Add(seal); }
            var text = new StackPanel { Margin = new Thickness(30, 24, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(text);
            string where = passed != "" ? T.Get("lic.passed") : string.Format(T.Get("lic.of"), Js.Int(c, "done", 0), tests.Count); if (on) where += "  \u00B7  " + T.Get("sea.ingame") + ": " + T.Get("cup.where"); var k = Printed.Fit(where, 19, 560, ink); k.Opacity = 0.8; text.Children.Add(k); text.Children.Add(Printed.Fit(name, 70, 560, ink));
            var foot = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(30, 0, 0, 24) }; g.Children.Add(foot); bool can = tests.Exists(delegate (Dictionary<string, object> t) { return Js.Strings(t, "missing").Count == 0; });
            Action<Action> into = delegate (Action go) { SeasonAsk.Ask(A, Script, delegate (Answer b) { show(b); if (b != null) go(); }, "start", N(id)); };
            if (can && !on && A.Game.State != GameState.Idle) foot.Children.Add(Printed.Button(T.Get("lic.into"), Printed.On(ink), delegate { into(delegate { }); })); else if (can) foot.Children.Add(Printed.Drive(s, ink, on, into));
            foot.Children.Add(new Btn(T.Get("b.edit"), Look2.Plain, delegate { LicenceForm.Open(s, Js.Sub(c, "whole"), id, show); }) { Height = 42, Margin = new Thickness(can ? 10 : 0, 0, 0, 0) });
            IconBtn dots = null; dots = new IconBtn(Ui.Dots, T.Get("more"), 38, delegate { s.OpenMenu(Ui.Where(dots, s), 260, Ways(s, c, show)); }) { Paper = ink, Margin = new Thickness(8, 0, 0, 0) }; foot.Children.Add(dots); p.Children.Add(Printed.Sheet(g));
            var w = new WrapPanel { Margin = new Thickness(0, 16, -16, 0) }; p.Children.Add(w); for (int i = 0; i < tests.Count; i++) w.Children.Add(Ticket(A, tests[i], i + 1));
        }
        static List<Entry> Ways(Shell s, Dictionary<string, object> c, Action<Answer> show)
        {
            var A = s.A; int id = Js.Int(c, "id", 0); string name = ModTools.Str(c, "name"); var m = new List<Entry>(); var not = Js.Strings(c, "undriven"); Func<bool> ready = delegate { if (not.Count == 0) return true; A.Say(string.Format(T.Get("lic.first"), string.Join(", ", not.ToArray()))); return false; };
            if (ModTools.True(c, "on")) { m.Add(new Entry(T.Get("lic.out"), delegate { SeasonAsk.Ask(A, Script, show, "off"); })); m.Add(null); }
            m.Add(new Entry(T.Get("rm.code"), delegate { if (ready()) SeasonAsk.Ask(A, Script, delegate (Answer x) { if (x != null && Outside.Copy(ModTools.Str(x.R, "code"))) A.Say(T.Get("copied")); }, "code", N(id)); }));
            m.Add(new Entry(T.Get("rm.save"), delegate { if (!ready()) return; string f = Files2.Save(T.Get("lic.filter") + "|*.gt5licence", name + ".gt5licence"); if (f != null) SeasonAsk.Ask(A, Script, delegate (Answer x) { if (x != null) Files2.Show(f); }, "export", N(id), f); }));
            m.Add(null); m.Add(Delete(s, id, name, show)); return m;
        }
        static Entry Delete(Shell s, int id, string name, Action<Answer> show) { return new Entry(T.Get("b.delete"), delegate { s.Ask(string.Format(T.Get("sure.remove"), name), null, T.Get("b.delete"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(s.A, Script, show, "drop", N(id)); }, null); }); }
        // "2 laps · Rain · From P6 · 4 s behind"
        static string How(Dictionary<string, object> t)
        {
            string l = Printed.How(t); if (ModTools.Str(t, "time") == "evening") l += "  \u00B7  " + T.Get("cr.evening"); if (ModTools.True(t, "roll")) l += "  \u00B7  " + T.Get("rm.s.rolling"); if (Timed(t)) return l;
            l += "  \u00B7  " + string.Format(T.Get("lic.from"), Js.Int(t, "others", 1) + 1); int wait = Js.Int(t, "wait", 0); return wait > 0 ? l + "  \u00B7  " + string.Format(T.Get("lic.behind"), wait) : l;
        }
        // A test as a ticket: dark until it is passed, then on paper with its medal.
        static FrameworkElement Ticket(Hub A, Dictionary<string, object> t, int n)
        {
            string medal = ModTools.Str(t, "medal"); bool done = medal != ""; var ink = done ? Paper.Ink : Ui.Text; var dim = done ? Paper.Ink : Ui.Dim; int best = Js.Int(t, "best", 0); var away = Js.Strings(t, "missing"); var g = new Grid { Width = 480, Height = 138, ClipToBounds = true };
            var pic = Printed.Track(A.P, ModTools.Str(t, "track_label"), 118, 67, 4, n % 2 == 0 ? -2.6 : 2.6); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Top; pic.Margin = new Thickness(0, 14, 16, 0); g.Children.Add(pic);
            var no = Printed.Tight(Ui.Big(N(n), 46, ink)); no.HorizontalAlignment = HorizontalAlignment.Left; no.VerticalAlignment = VerticalAlignment.Top; no.Margin = new Thickness(18, 14, 0, 0); g.Children.Add(no);
            var p = new StackPanel { Margin = new Thickness(62, 12, 0, 0), HorizontalAlignment = HorizontalAlignment.Left, Width = 270 }; g.Children.Add(p); p.Children.Add(Printed.Fit(ModTools.Str(t, "track"), 23, 270, ink)); var how = Ui.Label(How(t), 12.5, dim); how.ToolTip = how.Text; p.Children.Add(how);
            var rules = new List<string>(); foreach (string r in new[] { "road", "clean", "bare" }) if (ModTools.True(t, r)) rules.Add(T.Get("lic." + r)); if (rules.Count > 0) { var l = Ui.Label(string.Join("  \u00B7  ", rules.ToArray()), 12.5, dim); l.TextWrapping = TextWrapping.Wrap; l.MaxHeight = 35; l.ToolTip = l.Text; l.Margin = new Thickness(0, 2, 0, 0); p.Children.Add(l); }
            var aims = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Bottom, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(62, 0, 0, 14) }; g.Children.Add(aims);
            if (away.Count > 0) { var x = Ui.Label(string.Format(T.Get("cup.not"), string.Join(", ", away.ToArray())), 12.5, ink); x.MaxWidth = 400; x.ToolTip = x.Text; aims.Children.Add(x); }
            else if (Js.Int(t, "gold", 0) == 0) { var x = Ui.Label(T.Get("lic.unset"), 12.5, ink); x.MaxWidth = 400; x.ToolTip = x.Text; aims.Children.Add(x); }
            else foreach (string m in Medals) { int v = Js.Int(t, m, 0); if (v == 0) continue; aims.Children.Add(new Coin(m, 13)); var x = Ui.Label(Worth(t, v), 13, ink); x.Margin = new Thickness(6, 0, 13, 0); aims.Children.Add(x); }
            if (best > 0 && away.Count == 0)
            {
                var b = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(0, 0, 16, 10), ToolTip = T.Get(medal == "maker" ? "lic.quicker" : "lic.best"), Background = Ui.None };
                var v = Ui.Big(Worth(t, best), 25, ink); v.VerticalAlignment = VerticalAlignment.Center; if (done && medal != "set") b.Children.Add(new Coin(medal, 24) { Margin = new Thickness(0, 0, 8, 0) }); b.Children.Add(v); g.Children.Add(b);
            }
            return new Border { CornerRadius = new CornerRadius(8), Background = done ? Paper.Sheet("cream") : Ui.Card, Child = g, Margin = new Thickness(0, 0, 16, 16) };
        }

        // ---- The list ------------------------------------------------------------------------------------------------------------
        static void List(Shell s, StackPanel p, Dictionary<string, object> r, int now, Action<Answer> show, Action<int> look)
        {
            var A = s.A; var mine = ModTools.Rows(r, "list"); var ideas = ModTools.Rows(r, "ideas"); var top = new DockPanel { Margin = new Thickness(0, now > 0 ? 14 : 0, 0, 14), LastChildFill = false }; p.Children.Add(top);
            var add = new Btn(T.Get("b.new"), Look2.Main, delegate { LicenceForm.Open(s, null, 0, show); }); DockPanel.SetDock(add, Dock.Right); top.Children.Add(add);
            IconBtn dots = null; dots = new IconBtn(Ui.Dots, T.Get("more"), 34, delegate { s.OpenMenu(Ui.Where(dots, s), 240, new List<Entry> {
                new Entry(T.Get("rm.paste"), delegate { string t = Outside.Paste(); if (!t.Trim().ToUpperInvariant().StartsWith("GT5L-", StringComparison.Ordinal)) { A.Say(T.Get("lic.nocode")); return; } SeasonAsk.Ask(A, Script, show, "open", t.Trim()); }),
                new Entry(T.Get("rm.load"), delegate { string f = Files2.One(T.Get("lic.filter") + "|*.gt5licence"); if (f != null) SeasonAsk.Ask(A, Script, show, "open", f); }) }); }) { Margin = new Thickness(0, 0, 8, 0) }; DockPanel.SetDock(dots, Dock.Right); top.Children.Add(dots);
            var h = Printed.Head(T.Get(mine.Count > 0 ? "lic.yours" : "cup.ready")); h.Margin = new Thickness(0); top.Children.Add(h); var w = new WrapPanel { Margin = new Thickness(0, 0, -16, 0) }; p.Children.Add(w);
            foreach (var c in mine) w.Children.Add(new Card(s, c, Js.Int(c, "id", 0) == now, false, show, look)); if (ideas.Count == 0) return;
            if (mine.Count > 0) { p.Children.Add(Printed.Head(T.Get("cup.ready"))); w = new WrapPanel { Margin = new Thickness(0, 0, -16, 0) }; p.Children.Add(w); } foreach (var c in ideas) w.Children.Add(new Card(s, c, false, true, show, look));
        }
        class Card : Stop
        {
            readonly Border ring; readonly bool chosen;
            public Card(Shell s, Dictionary<string, object> c, bool chosen, bool idea, Action<Answer> show, Action<int> look)
            {
                this.chosen = chosen; int id = Js.Int(c, "id", 0); string trouble = ModTools.Str(c, "trouble"), name = trouble != "" ? T.Get("lic.form") + " " + id : ModTools.Str(c, "name"), of = PaperOf(c), passed = ModTools.Str(c, "passed"); var ink = trouble != "" ? Ui.Text : Paper.On(of); var tests = ModTools.Rows(c, "tests");
                Say = name; Cursor = Cursors.Hand; Width = 314; Height = 160; Margin = new Thickness(0, 0, 16, 16); BorderThickness = new Thickness(0); CornerRadius = new CornerRadius(8); var g = new Grid { ClipToBounds = true, Width = 314, Height = 160 }; g.Children.Add(new Border { CornerRadius = new CornerRadius(8), Background = trouble != "" ? Ui.Card : Paper.Sheet(of) });
                Dictionary<string, object> car = null; foreach (var x in tests) if (car == null) car = Js.Sub(x, "car"); if (car != null) { var pic = Printed.CarPrint(s.A, car, 136, 73, 5, id % 2 == 0 ? 3 : -3); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Bottom; pic.Margin = new Thickness(0, 0, 12, 10); g.Children.Add(pic); }
                var t = new StackPanel { Margin = new Thickness(18, 12, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t); t.Children.Add(Printed.Fit(name, 27, 278, ink));
                string line = trouble != "" ? T.Get("ssn.t." + trouble) : string.Format(T.Get("lic.tests"), tests.Count); if (ModTools.True(c, "on")) line += "  \u00B7  " + T.Get("sea.ingame"); var a = Printed.Wrap(Ui.Bold(line, 13, ink), 278); t.Children.Add(a);
                if (passed != "") g.Children.Add(new Coin(passed, 42) { HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(18, 0, 0, 16) });
                else if (!idea && trouble == "" && Js.Int(c, "done", 0) > 0) { var b = Printed.Tight(Ui.Big(Js.Int(c, "done", 0) + "/" + tests.Count, 36, ink)); b.HorizontalAlignment = HorizontalAlignment.Left; b.VerticalAlignment = VerticalAlignment.Bottom; b.Margin = new Thickness(18, 0, 0, 13); g.Children.Add(b); }
                ring = new Border { CornerRadius = new CornerRadius(8), BorderThickness = new Thickness(2.5) }; g.Children.Add(ring); Child = g; var tip = new List<string>(); foreach (var x in tests) tip.Add(ModTools.Str(x, "track") + ", " + How(x)); if (tip.Count > 0) g.ToolTip = string.Join("\n", tip.ToArray());
                Click += delegate
                {
                    if (trouble == "newer") { s.A.Say(T.Get("ssn.t.newer")); return; } if (trouble != "") { s.OpenMenu(Ui.Where(this, s), 240, new List<Entry> { Delete(s, id, name, show) }); return; } if (!idea) { look(id); return; }
                    s.OpenMenu(Ui.Where(this, s), 240, new List<Entry> { new Entry(T.Get("lic.into"), delegate { SeasonAsk.Ask(s.A, Script, show, "start", "--seed", N(Js.Int(c, "from", 1))); }), new Entry(T.Get("b.edit"), delegate { LicenceForm.Open(s, Js.Sub(c, "whole"), 0, show); }) });
                }; Look();
            }
            protected override void Look() { if (ring != null) ring.BorderBrush = mark ? Ui.Text : chosen ? Ui.Red : over ? Ui.Veil2 : Ui.None; }
        }
    }

    // One licence to be made or changed: its name and how near the medals lie at the left's first part, then each test.
    class LicenceForm
    {
        const string Script = "career_licence.py"; const int Most = 8;
        static readonly string[] Goals = { "time", "place" }, Hows = { "mild", "fair", "strict" }, Times = { "day", "evening", "night" }, Skills = { "easy", "normal", "hard" }, Like = { "same", "near" };
        readonly Shell s; readonly Hub A; readonly Action<Answer> done; readonly int id; Side side; Layer layer; StackPanel ends; readonly Dictionary<string, object> doc;
        List<Dictionary<string, object>> tracks = new List<Dictionary<string, object>>(), tests = new List<Dictionary<string, object>>();

        public static void Show(Shell s, Action<string> shot)
        {
            Answer a = null; SeasonAsk.Ask(s.A, Script, delegate (Answer x) { a = x; }, "show"); Shots.Wait(400, delegate { return a != null; }); if (a == null) return; var l = ModTools.Rows(a.R, "list").FindAll(delegate (Dictionary<string, object> x) { return ModTools.Str(x, "trouble") == ""; }); if (l.Count == 0) l = ModTools.Rows(a.R, "ideas"); if (l.Count == 0) return;
            Open(s, Js.Sub(l[0], "whole"), 0, null); Shots.Wait(300, delegate { return false; }); shot("licence_form"); var d = Shots.Find<Side>(s.Over, 0); if (d != null) foreach (var t in d.Tabs.ToArray()) if (t.Id == "t0" || t.Id == "t1") { d.Open(t.Id); s.Settle(); shot("licence_" + t.Id); } s.CloseAll();
        }
        public static void Open(Shell s, Dictionary<string, object> c, int id, Action<Answer> done) { new LicenceForm(s, c, id, done).Begin(); }
        LicenceForm(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)
        {
            this.s = s; A = s.A; this.id = id; this.done = done; doc = c != null ? new Dictionary<string, object>(c) : new Dictionary<string, object> { { "name", "" }, { "how", "fair" } }; foreach (var x in ModTools.Rows(doc, "tests")) { var t = new Dictionary<string, object>(x); t["was"] = Same(t); tests.Add(t); }
        }
        void Begin()
        {
            var box = new DockPanel(); ends = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 14, 0, 0) }; DockPanel.SetDock(ends, Dock.Bottom); box.Children.Add(ends);
            side = new Side(232, new Thickness(-14, 0, 28, 0), new Thickness(0, -6, 0, 0)); box.Children.Add(side); side.Fill = Fill; s.Of = "licence"; layer = s.Sheet2(T.Get("lic.form"), box, 1048, 640, delegate { layer = null; });
            SeasonAsk.Ask(A, Script, delegate (Answer a) { if (a == null || layer == null) return; tracks = ModTools.Rows(a.R, "tracks"); if (tracks.Count == 0) return; ends.Children.Add(new Btn(T.Get("b.save"), Look2.Main, Keep) { Height = 38 }); Parts("licence"); }, "tracks");
        }
        Dictionary<string, object> TrackOf(string label) { return tracks.Find(delegate (Dictionary<string, object> t) { return ModTools.Str(t, "label") == label; }); }
        string TrackName(string label) { var t = TrackOf(label); return t != null ? ModTools.Str(t, "name") : label; }
        void Parts(string at)
        {
            side.Clear(); side.Part("licence", T.Get("lic.form")); for (int i = 0; i < tests.Count; i++) { side.Part("t" + i, (i + 1) + ".  " + TrackName(ModTools.Str(tests[i], "track"))); var tb = side.Tabs[side.Tabs.Count - 1].Child as TextBlock; if (tb != null && tb.Text.Length > 26) tb.ToolTip = tb.Text; }
            if (tests.Count < Most) side.AtLeft(new Btn(T.Get("lic.add"), Look2.Text, Add) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(6, 8, 0, 0) }); side.Open(at); s.Settle(); s.Put(side.First(), s.ByKeys);
        }
        static bool Wet(string label) { return label.EndsWith("_wet", StringComparison.Ordinal); }
        // A new one goes on with the car of the one before it.
        void Add()
        {
            RaceMaker.PickTrack(s, tracks, "", delegate (Dictionary<string, object> t)
            {
                string l = ModTools.Str(t, "label"); var o = new Dictionary<string, object> { { "goal", "time" }, { "car", "" }, { "colour", 0 }, { "track", l }, { "laps", 1 }, { "rain", Wet(l) }, { "time", "day" } };
                if (tests.Count > 0) { o["car"] = ModTools.Str(tests[tests.Count - 1], "car"); o["colour"] = Js.Int(tests[tests.Count - 1], "colour", 0); } tests.Add(o); A.Later(delegate { Parts("t" + (tests.Count - 1)); });
            });
        }
        void Fill(string at) { if (at == "licence") Licence(); else Test(int.Parse(at.Substring(1), CultureInfo.InvariantCulture)); }
        static Value Choice(string[] names, int at, Action<int> pick) { if (Segments.Fit(names)) { var g = new Segments(names, at); g.Changed += pick; return g; } var d = new Drop(names, at, ""); d.Changed += pick; return d; }
        static Value Switch(Dictionary<string, object> o, string key, Action then) { var v = new OnOff(ModTools.True(o, key), T.Get("on"), T.Get("off")); v.S.Changed += delegate (bool on) { o[key] = on; then(); }; return v; }
        static int At(string[] of, string v, int usual) { int i = Array.IndexOf(of, v); return i < 0 ? usual : i; }

        void Licence()
        {
            var g = new Grid { Height = 150, Margin = new Thickness(0, 6, 0, 10), Background = Paper.Sheet("cream"), ClipToBounds = true }; var row = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }; g.Children.Add(row); int k = 0;
            foreach (var x in tests) { if (k++ >= 5) break; var t = Printed.Track(A.P, ModTools.Str(x, "track"), 136, 77, 5, k % 2 == 0 ? 3 : -2.5); t.Margin = new Thickness(k > 1 ? -8 : 0, k % 2 == 0 ? 20 : -14, 0, 0); row.Children.Add(t); }
            if (tests.Count == 0) foreach (string m in new[] { "silver", "gold", "bronze" }) row.Children.Add(new Coin(m, m == "gold" ? 74 : 56) { Margin = new Thickness(9, 0, 9, 0) }); side.List.Children.Add(Printed.Sheet(g));
            var name = new Field(ModTools.Str(doc, "name"), T.Get("rm.name"), 32); name.Typed += delegate (string v) { doc["name"] = v; }; side.Add("name", T.Get("rm.name"), null, new FieldValue(name, Ui.Col));
            side.Add("how", T.Get("lic.how"), T.Get("lic.how.u"), Choice(new[] { T.Get("ev.easy"), T.Get("ssn.normal"), T.Get("lic.strict") }, At(Hows, ModTools.Str(doc, "how"), 1), delegate (int i) { doc["how"] = Hows[i]; }));
        }
        // What a test for a time is: its maker's time belongs to it only as long as nothing of this changes (career_licence.py: sign).
        static string Same(Dictionary<string, object> t) { var l = new List<string>(); foreach (string k in new[] { "car", "track", "laps", "rain", "time", "roll", "road", "clean", "bare" }) l.Add(t.ContainsKey(k) && !(t[k] is bool && !(bool)t[k]) ? Convert.ToString(t[k], CultureInfo.InvariantCulture) : ""); return string.Join("|", l.ToArray()); }
        void Test(int k)
        {
            if (k >= tests.Count) return; var r = tests[k]; string l = ModTools.Str(r, "track"); var t = TrackOf(l); bool place = ModTools.Str(r, "goal") == "place"; var car = A.Cars.Of(ModTools.Str(r, "car")); int ms = ModTools.Str(r, "was") == Same(r) ? Js.Int(r, "ms", 0) : 0;
            var pic = RaceLook.Scene(A.P, l, null, 734, 150); pic.HorizontalAlignment = HorizontalAlignment.Left; pic.Margin = new Thickness(0, 6, 0, 10); side.List.Children.Add(pic); Action again = delegate { A.Later(side.Again); }, other = delegate { if (Js.Int(r, "ms", 0) > 0) again(); };
            side.Add("goal", T.Get("lic.goal"), place ? null : ms > 0 ? string.Format(T.Get("lic.maker"), LicenceMaker.Clock(ms)) : T.Get("lic.unset"), Choice(new[] { T.Get("lic.time"), T.Get("lic.place") }, place ? 1 : 0, delegate (int i) { r["goal"] = Goals[i]; if (i == 1 && !r.ContainsKey("others")) { r["others"] = 11; r["gold"] = 3; r["cars"] = "same"; r["skill"] = "normal"; r["wait"] = 0; } again(); }));
            if (place)
            {
                int n = Math.Max(1, Js.Int(r, "others", 11)), gold = Math.Min(n, Math.Max(1, Js.Int(r, "gold", 1))); r["gold"] = gold; Slide top = null;
                var others = new Slide(1, 11, 1, n, delegate (double x) { return x.ToString("0"); }); others.Changed += delegate (double x) { r["others"] = (int)x; if (Js.Int(r, "gold", 1) > (int)x) r["gold"] = (int)x; again(); }; side.Add("others", T.Get("cr.rivals"), string.Format(T.Get("lic.from"), n + 1), others);
                if (n > 1) { top = new Slide(1, n, 1, gold, delegate (double x) { return "P" + x.ToString("0"); }); top.Changed += delegate (double x) { r["gold"] = (int)x; }; side.Add("gold", T.Get("lic.gold"), null, top); }
                side.Add("cars", T.Get("rm.cars"), null, Choice(new[] { T.Get("cup.same"), T.Get("cup.near") }, At(Like, ModTools.Str(r, "cars"), 0), delegate (int i) { r["cars"] = Like[i]; }));
                side.Add("skill", T.Get("cr.field"), null, Choice(new[] { T.Get("ssn.easy"), T.Get("ssn.normal"), T.Get("ssn.hard") }, At(Skills, ModTools.Str(r, "skill"), 1), delegate (int i) { r["skill"] = Skills[i]; }));
                var wait = new Slide(0, 60, 1, Js.Int(r, "wait", 0), delegate (double x) { return x.ToString("0") + " s"; }); wait.Changed += delegate (double x) { r["wait"] = (int)x; }; side.Add("wait", T.Get("lic.wait"), null, wait);
            }
            side.Add("car", T.Get("cup.car"), null, new Goes(delegate { A.Cars.Pick(s, T.Get("cup.car"), delegate (Car c) { r["car"] = c.Label; r["colour"] = 0; again(); }); }, car != null ? car.Name : T.Get("cr.choose")));
            side.Add("track", T.Get("rm.track"), null, new Goes(delegate { RaceMaker.PickTrack(s, tracks, l, delegate (Dictionary<string, object> n) { string to = ModTools.Str(n, "label"); r["track"] = to; r["rain"] = Wet(to); r["time"] = "day"; A.Later(delegate { Parts("t" + k); }); }); }, TrackName(l)));
            int laps = Js.Int(r, "laps", 1); var v = new Slide(1, Math.Max(10, laps), 1, laps, delegate (double x) { return x.ToString("0"); }); v.Changed += delegate (double x) { r["laps"] = (int)x; other(); }; side.Add("laps", T.Get("rm.laps"), null, v);
            side.Add("roll", T.Get("rm.s.rolling"), null, Switch(r, "roll", other)); if (ModTools.True(t, "rain")) side.Add("rain", T.Get("sea.rain"), null, Switch(r, "rain", other));
            if (ModTools.True(t, "night")) side.Add("time", T.Get("rm.time"), null, Choice(new[] { T.Get("cr.day"), T.Get("cr.evening"), T.Get("cr.night") }, At(Times, ModTools.Str(r, "time"), 0), delegate (int i) { r["time"] = Times[i]; other(); }));
            side.Add("road", T.Get("lic.road"), T.Get("lic.road.u"), Switch(r, "road", other)); side.Add("clean", T.Get("lic.clean"), T.Get("lic.clean.u"), Switch(r, "clean", other)); side.Add("bare", T.Get("lic.bare"), T.Get("lic.bare.u"), Switch(r, "bare", other));
            var b = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 18, 0, 0) }; side.List.Children.Add(b); Action<int> move = delegate (int by) { tests.RemoveAt(k); tests.Insert(k + by, r); Parts("t" + (k + by)); }; var gap = new Thickness(0, 0, 10, 0);
            if (k > 0) b.Children.Add(new Btn(T.Get("cup.sooner"), Look2.Plain, delegate { move(-1); }) { Margin = gap }); if (k < tests.Count - 1) b.Children.Add(new Btn(T.Get("cup.later"), Look2.Plain, delegate { move(1); }) { Margin = gap });
            if (tests.Count < Most) b.Children.Add(new Btn(T.Get("le.twice"), Look2.Plain, delegate { tests.Insert(k + 1, new Dictionary<string, object>(r)); Parts("t" + (k + 1)); }) { Margin = gap });
            b.Children.Add(new Btn(T.Get("b.remove"), Look2.Plain, delegate { tests.RemoveAt(k); Parts(tests.Count == 0 ? "licence" : "t" + Math.Min(k, tests.Count - 1)); }));
        }
        void Keep()
        {
            string name = ModTools.Str(doc, "name").Trim(); if (name == "") { side.Open("licence"); A.Say(T.Get("rm.noname")); return; } if (tests.Count == 0) { A.Say(T.Get("lic.notest")); return; }
            for (int i = 0; i < tests.Count; i++) if (ModTools.Str(tests[i], "car") == "") { side.Open("t" + i); A.Say(T.Get("cup.nocar")); return; }
            var o = new Dictionary<string, object>(doc); o["name"] = name; o["tests"] = tests;
            string f; try { string dir = Path.Combine(A.P.Root, ".gt5", "races"); Directory.CreateDirectory(dir); f = Path.Combine(dir, "last.gt5licence"); File.WriteAllText(f, new JavaScriptSerializer().Serialize(o), new UTF8Encoding(false)); } catch (Exception e) { A.Say(e.Message); return; }
            SeasonAsk.Ask(A, Script, delegate (Answer a) { if (a == null) return; if (layer != null) s.Close(layer); if (done != null) done(a); }, "keep", f, "--id", Printed.N(id));
        }
    }
}
