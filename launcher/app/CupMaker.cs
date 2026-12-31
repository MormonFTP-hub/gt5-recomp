// The championship maker: a name, a car, the rivals' cars, up to twelve races and what a place gives; to drive, to keep and to share.
// GT5\scripts\career_cup.py keeps them, makes some up, packs one into a code and drives it with the rules of the racing career (Season.cs).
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
    static class CupMaker
    {
        const string Script = "career_cup.py"; const double W = 976;
        static readonly string[] Papers = { "cars", "drive", "online", "look", "career", "extra" };
        static string Me(Hub A) { string n = A.S.Get("PS3_USER_NAME").Trim(); return n != "" ? n : T.Get("ssn.you"); }
        static string N(int n) { return Printed.N(n); }
        // Each one keeps a paper of its own.
        static string PaperOf(Dictionary<string, object> c) { int h = 7; foreach (char x in ModTools.Str(c, "name")) h = (h * 31 + x) & 0xFFFFFF; return Papers[h % Papers.Length]; }

        public static void Show(Shell s, Action<string> shot)
        {
            Open(s); Shots.Wait(300, delegate { return false; }); shot("cup"); Scroll v = null, one; for (int k = 0; (one = Shots.Find<Scroll>(s, k)) != null; k++) v = one;
            if (v != null && v.View.ScrollableHeight > 60) { v.View.ScrollToVerticalOffset(480); s.Settle(); shot("cup_down"); }
            s.CloseAll(); CupForm.Show(s, shot);
        }
        public static void Open(Shell s)
        {
            var A = s.A; Layer l = null; A.Cars.Want(); string title = T.Get("g.cup");
            if (A.Cars.List().Count == 0 && !SeasonAsk.There(A, "cup")) { l = s.Sheet2(title, A.Cars.None(s, delegate { s.Close(l); Open(s); }), 1048, 700, null); return; }
            var p = new StackPanel { Margin = new Thickness(4, 0, 12, 12) }; var scroll = new Scroll(p); Dictionary<string, object> last = null; Action<Answer> show = null; string was = "";
            show = delegate (Answer a)
            {
                if (a != null) last = a.R; if (last == null && a == null && SeasonAsk.Failed == "") return; int mark = Kept.Of(s, p); p.Children.Clear(); string bad = last == null ? "?" : ModTools.Str(last, "trouble");
                if (bad != "") Printed.Trouble(p, last, T.Get("ssn.t.again"), delegate { SeasonAsk.Ask(A, Script, show, "show"); }, T.Get("cup.away"), delegate { s.Ask(T.Get("cup.away"), T.Get("cup.ends"), T.Get("cup.away"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "stop"); }, null); });
                if (last == null) { s.Settle(); s.PutFirst(p); was = "?"; return; }
                bool there = bad == "" && ModTools.True(last, "there"), over = ModTools.True(last, "over"); var slip = Js.Sub(last, "slip"); bool fresh = there && slip != null && !ModTools.True(slip, "seen");
                if (fresh) Printed.Result(p, slip, Me(A), delegate { SeasonAsk.Ask(A, Script, show, "seen"); }); else if (there && over) Over(s, p, last, show); else if (there) Race(s, p, last, show);
                if (there) Table(s, p, last, show, over); if (bad == "" || ModTools.Rows(last, "list").Count > 0) List(s, p, last, show); string now = bad != "" ? bad : fresh ? "slip" : there ? over ? "over" : "race" : "none";
                s.Settle(); if (now != was) { scroll.View.ScrollToVerticalOffset(0); s.PutFirst(p); } else Kept.Back(s, p, mark); was = now;
            };
            Action stop = SeasonAsk.Watch(s, delegate { return l; }, delegate { SeasonAsk.Ask(A, Script, show, "show"); }); l = s.Sheet2(title, scroll, 1048, 700, stop); SeasonAsk.Ask(A, Script, show, "show");
        }

        // ---- The one that is driven ----------------------------------------------------------------------------------------------
        static int Win(Dictionary<string, object> r)
        {
            string name = ""; foreach (var c in ModTools.Rows(r, "list")) if (Js.Int(c, "id", -1) == Js.Int(r, "id", 0)) name = ModTools.Str(c, "points"); var l = Js.Strings(Js.Sub(r, "points"), name); int v; return l.Count > 0 && int.TryParse(l[0], out v) ? v : 20;
        }
        static void Race(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; var x = Js.Sub(r, "next"); if (x == null) return; string of = PaperOf(r); var ink = Paper.On(of); int races = ModTools.Rows(r, "calendar").Count;
            var foot = new StackPanel { Orientation = Orientation.Horizontal }; foot.Children.Add(Printed.Drive(s, ink, ModTools.True(r, "on"), delegate (Action go) { SeasonAsk.Ask(A, Script, delegate (Answer b) { show(b); if (b != null) go(); }, "on"); }));
            IconBtn dots = null; dots = new IconBtn(Ui.Dots, T.Get("more"), 38, delegate
            {
                s.OpenMenu(Ui.Where(dots, s), 260, new List<Entry> {
                    new Entry(T.Get("ssn.skip"), delegate { s.Ask(T.Get("ssn.skip"), T.Get("ssn.skip.t"), T.Get("ssn.skip"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "skip"); }, null); }), null,
                    new Entry(T.Get("cup.again"), delegate { s.Ask(T.Get("cup.again"), T.Get("cup.ends"), T.Get("cup.start"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "again"); }, null); }),
                    new Entry(T.Get("cup.away"), delegate { s.Ask(T.Get("cup.away"), T.Get("cup.ends"), T.Get("cup.away"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "stop"); }, null); }) });
            }) { Paper = ink, Margin = new Thickness(8, 0, 0, 0) }; foot.Children.Add(dots);
            Printed.Next(A, p, x, ModTools.Str(r, "name") + "  \u00B7  " + string.Format(T.Get("cr.raceof"), Js.Int(x, "step", 1), races), of, ModTools.Rows(r, "table"), Win(r), races, foot);
        }
        static void Over(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; int place = Js.Int(r, "place", 0), pts = 0; string of = PaperOf(r); var ink = Paper.On(of); var table = ModTools.Rows(r, "table"); foreach (var x in table) if (Js.Int(x, "n", -1) == 0) pts = Js.Int(x, "points", 0);
            var g = new Grid { Height = 260, Background = Paper.Sheet(of), ClipToBounds = true }; var t = new StackPanel { Margin = new Thickness(30, 24, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t);
            var k = Printed.Fit(ModTools.Str(r, "name"), 19, 470, ink); k.Opacity = 0.8; t.Children.Add(k); t.Children.Add(Printed.Fit(place == 1 ? T.Get("ssn.champion") : "P" + place, place == 1 ? 74 : 96, 470, ink)); var u = Ui.Bold(string.Format(T.Get("ssn.points"), pts), 16, ink); u.HorizontalAlignment = HorizontalAlignment.Left; t.Children.Add(u);
            var foot = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(30, 0, 0, 22) }; g.Children.Add(foot);
            foot.Children.Add(new Btn(T.Get("cup.again"), Printed.On(ink), delegate { SeasonAsk.Ask(A, Script, show, "again"); }) { Height = 38 }); foot.Children.Add(new Btn(T.Get("cup.away"), Look2.Plain, delegate { SeasonAsk.Ask(A, Script, show, "stop"); }) { Height = 38, Margin = new Thickness(10, 0, 0, 0) });
            Printed.Podium(g, table, of, Me(A)); p.Children.Add(Printed.Sheet(g));
        }
        static void Table(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show, bool over)
        {
            var A = s.A; var next = Js.Sub(r, "next"); p.Children.Add(Printed.Calendar(A.P, ModTools.Rows(r, "calendar"), Js.Int(next, "step", -1), W)); var g = new Grid(); g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(560) }); g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(28) }); g.ColumnDefinitions.Add(new ColumnDefinition()); p.Children.Add(g);
            var left = new StackPanel(); g.Children.Add(left); left.Children.Add(Printed.Head(T.Get(over ? "ssn.final" : "ssn.table"))); left.Children.Add(Printed.Table(ModTools.Rows(r, "table"), Me(A), 560));
            var right = new StackPanel(); Grid.SetColumn(right, 2); g.Children.Add(right); right.Children.Add(Printed.Head(T.Get("cr.car"))); var car = Js.Sub(r, "car"); if (car != null) right.Children.Add(new CarTile(A, car, 388, "", Specs(car), false, false, null) { CanStop = false, Margin = new Thickness(0, 0, 0, 14) });
            if (over) return; var v = new OnOff(ModTools.True(r, "on"), T.Get("on"), T.Get("off")) { Width = 150 }; v.S.Changed += delegate (bool on) { SeasonAsk.Ask(A, Script, show, on ? "on" : "off"); }; var l = new RowList { Margin = new Thickness(13, 0, 13, 0) }; var row = l.Add(T.Get("sea.ingame"), T.Get("cup.where"), v); row.Under.ToolTip = row.Under.Text; right.Children.Add(l);
        }
        public static string Specs(Dictionary<string, object> c)
        {
            var l = new List<string>(); int ps = Js.Int(c, "power", 0), kg = Js.Int(c, "weight", 0); if (ps > 0) l.Add(CarLook.Num(ps) + " PS"); if (kg > 0) l.Add(CarLook.Num(kg) + " kg"); return string.Join("  \u00B7  ", l.ToArray());
        }

        // ---- The list ------------------------------------------------------------------------------------------------------------
        static void List(Shell s, StackPanel p, Dictionary<string, object> r, Action<Answer> show)
        {
            var A = s.A; var mine = ModTools.Rows(r, "list"); var ideas = ModTools.Rows(r, "ideas"); bool there = ModTools.True(r, "there");
            var top = new DockPanel { Margin = new Thickness(0, there ? 26 : 0, 0, 14), LastChildFill = false }; p.Children.Add(top);
            var add = new Btn(T.Get("b.new"), Look2.Main, delegate { CupForm.Open(s, null, 0, show); }); DockPanel.SetDock(add, Dock.Right); top.Children.Add(add);
            IconBtn dots = null; dots = new IconBtn(Ui.Dots, T.Get("more"), 34, delegate { s.OpenMenu(Ui.Where(dots, s), 240, new List<Entry> {
                new Entry(T.Get("rm.paste"), delegate { string t = Outside.Paste(); if (!t.Trim().ToUpperInvariant().StartsWith("GT5C-", StringComparison.Ordinal)) { A.Say(T.Get("cup.nocode")); return; } SeasonAsk.Ask(A, Script, show, "open", t.Trim()); }),
                new Entry(T.Get("rm.load"), delegate { string f = Files2.One(T.Get("cup.filter") + "|*.gt5cup"); if (f != null) SeasonAsk.Ask(A, Script, show, "open", f); }) }); }) { Margin = new Thickness(0, 0, 8, 0) }; DockPanel.SetDock(dots, Dock.Right); top.Children.Add(dots);
            var h = Printed.Head(T.Get(mine.Count > 0 ? "cup.yours" : "cup.ready")); h.Margin = new Thickness(0); top.Children.Add(h); var w = new WrapPanel { Margin = new Thickness(0, 0, -16, 0) }; p.Children.Add(w);
            foreach (var c in mine) w.Children.Add(new Card(s, c, there, show, false)); if (ideas.Count == 0) return;
            if (mine.Count > 0) { p.Children.Add(Printed.Head(T.Get("cup.ready"))); w = new WrapPanel { Margin = new Thickness(0, 0, -16, 0) }; p.Children.Add(w); } foreach (var c in ideas) w.Children.Add(new Card(s, c, there, show, true));
        }
        public static string Like(Dictionary<string, object> c) { string k = ModTools.Str(c, "cars"); return T.Get(k == "same" ? "cup.same" : k == "near" ? "cup.near" : "cup.list"); }
        // One of them on its paper: the car, how many races, the best place so far.
        class Card : Stop
        {
            readonly Border ring;
            public Card(Shell s, Dictionary<string, object> c, bool there, Action<Answer> show, bool idea)
            {
                var A = s.A; int id = Js.Int(c, "id", 0); string name = ModTools.Str(c, "name"), of = PaperOf(c); var ink = Paper.On(of); Say = name; Cursor = Cursors.Hand; Width = 314; Height = 172; Margin = new Thickness(0, 0, 16, 16); BorderThickness = new Thickness(0); CornerRadius = new CornerRadius(8); var away = Js.Strings(c, "missing"); var best = Js.Sub(c, "best");
                var g = new Grid { ClipToBounds = true, Width = 314, Height = 172 }; g.Children.Add(new Border { CornerRadius = new CornerRadius(8), Background = Paper.Sheet(of) }); var car = Js.Sub(c, "car");
                if (car != null) { var pic = Printed.CarPrint(A, car, 150, 80, 5, id % 2 == 0 ? 3 : -3); pic.HorizontalAlignment = HorizontalAlignment.Right; pic.VerticalAlignment = VerticalAlignment.Bottom; pic.Margin = new Thickness(0, 0, 12, 12); g.Children.Add(pic); }
                var t = new StackPanel { Margin = new Thickness(18, 12, 0, 0), HorizontalAlignment = HorizontalAlignment.Left }; g.Children.Add(t); t.Children.Add(Printed.Fit(name, 27, 278, ink));
                var a = Ui.Bold(string.Format(T.Get(ModTools.Rows(c, "races").Count == 1 ? "sea.race" : "rr.races"), ModTools.Rows(c, "races").Count) + "  \u00B7  " + Like(c), 13, ink); a.HorizontalAlignment = HorizontalAlignment.Left; a.MaxWidth = 278; t.Children.Add(a);
                if (away.Count > 0) { var no = Printed.Wrap(Ui.Label(string.Format(T.Get("cup.not"), string.Join(", ", away.ToArray())), 12, ink), 112); no.MaxHeight = 66; no.VerticalAlignment = VerticalAlignment.Bottom; no.Margin = new Thickness(18, 0, 0, 14); no.TextTrimming = TextTrimming.CharacterEllipsis; no.ToolTip = no.Text; g.Children.Add(no); }
                else if (best != null) { var b = Printed.Tight(Ui.Big("P" + Js.Int(best, "place", 0), 44, ink)); b.HorizontalAlignment = HorizontalAlignment.Left; b.VerticalAlignment = VerticalAlignment.Bottom; b.Margin = new Thickness(18, 0, 0, 12); b.ToolTip = T.Get("cup.best"); g.Children.Add(b); }
                ring = new Border { CornerRadius = new CornerRadius(8), BorderThickness = new Thickness(2.5) }; g.Children.Add(ring); Child = g;
                var tip = new List<string>(); foreach (var x in ModTools.Rows(c, "races")) tip.Add(ModTools.Str(x, "track") + ", " + Printed.How(x)); g.ToolTip = string.Join("\n", tip.ToArray());
                Action start = delegate { if (idea) SeasonAsk.Ask(A, Script, show, "start", "--seed", N(Js.Int(c, "from", 1))); else SeasonAsk.Ask(A, Script, show, "start", N(id)); };
                Click += delegate
                {
                    var m = new List<Entry>(); if (away.Count == 0) m.Add(new Entry(T.Get("cup.start"), delegate { if (there) s.Ask(name, T.Get("cup.ends"), T.Get("cup.start"), T.Get("b.cancel"), start, null); else start(); }));
                    m.Add(new Entry(T.Get("b.edit"), delegate { CupForm.Open(s, Js.Sub(c, "whole"), id, show); }));
                    if (!idea)
                    {
                        m.Add(null); m.Add(new Entry(T.Get("rm.code"), delegate { SeasonAsk.Ask(A, Script, delegate (Answer x) { if (x != null && Outside.Copy(ModTools.Str(x.R, "code"))) A.Say(T.Get("copied")); }, "code", N(id)); }));
                        m.Add(new Entry(T.Get("rm.save"), delegate { string f = Files2.Save(T.Get("cup.filter") + "|*.gt5cup", name + ".gt5cup"); if (f != null) SeasonAsk.Ask(A, Script, delegate (Answer x) { if (x != null) Files2.Show(f); }, "export", N(id), f); }));
                        m.Add(null); m.Add(new Entry(T.Get("b.delete"), delegate { s.Ask(string.Format(T.Get("sure.remove"), name), null, T.Get("b.delete"), T.Get("b.cancel"), delegate { SeasonAsk.Ask(A, Script, show, "drop", N(id)); }, null); }));
                    }
                    s.OpenMenu(Ui.Where(this, s), 240, m);
                }; Look();
            }
            protected override void Look() { if (ring != null) ring.BorderBrush = mark ? Ui.Text : over ? Ui.Veil2 : Ui.None; }
        }
    }

    // One championship to be made or changed: at the left the championship and its races, at the right what can be set.
    class CupForm
    {
        const string Script = "career_cup.py";
        static readonly string[] Levels = { "auto", "easy", "normal", "hard" }, Points = { "gt", "f1", "even", "win" }, Times = { "day", "evening", "night" };
        readonly Shell s; readonly Hub A; readonly Action<Answer> done; readonly int id; Side side; Layer layer; StackPanel ends;
        List<Dictionary<string, object>> tracks = new List<Dictionary<string, object>>(), races = new List<Dictionary<string, object>>(); List<string> cars = new List<string>(); Dictionary<string, object> doc;

        public static void Show(Shell s, Action<string> shot)
        {
            Answer a = null; SeasonAsk.Ask(s.A, Script, delegate (Answer x) { a = x; }, "show"); Shots.Wait(400, delegate { return a != null; }); if (a == null) return; var l = ModTools.Rows(a.R, "list"); if (l.Count == 0) l = ModTools.Rows(a.R, "ideas"); if (l.Count == 0) return;
            Open(s, Js.Sub(l[0], "whole"), 0, null); Shots.Wait(300, delegate { return false; }); shot("cup_form"); var d = Shots.Find<Side>(s.Over, 0); if (d != null) { d.Open("r0"); s.Settle(); shot("cup_race"); } s.CloseAll();
        }
        public static void Open(Shell s, Dictionary<string, object> c, int id, Action<Answer> done) { new CupForm(s, c, id, done).Begin(); }
        CupForm(Shell s, Dictionary<string, object> c, int id, Action<Answer> done)
        {
            this.s = s; A = s.A; this.id = id; this.done = done; doc = c != null ? new Dictionary<string, object>(c) : new Dictionary<string, object> { { "name", "" }, { "car", "" }, { "colour", 0 }, { "cars", "near" }, { "rivals", "auto" }, { "points", "gt" }, { "wear", false }, { "seed", new Random().Next(1, 1 << 30) } };
            foreach (var x in ModTools.Rows(doc, "races")) races.Add(new Dictionary<string, object>(x)); cars = Js.Strings(doc, "cars"); if (cars.Count > 0) doc["cars"] = "list";
        }
        void Begin()
        {
            var box = new DockPanel(); ends = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 14, 0, 0) }; DockPanel.SetDock(ends, Dock.Bottom); box.Children.Add(ends);
            side = new Side(232, new Thickness(-14, 0, 28, 0), new Thickness(0, -6, 0, 0)); box.Children.Add(side); side.Fill = Fill; s.Of = "cup"; layer = s.Sheet2(T.Get("cup.form"), box, 1048, 640, delegate { layer = null; });
            SeasonAsk.Ask(A, Script, delegate (Answer a)
            {
                if (a == null || layer == null) return; tracks = ModTools.Rows(a.R, "tracks"); if (tracks.Count == 0) return;
                ends.Children.Add(new Btn(T.Get("b.save"), Look2.Plain, delegate { Keep(false); }) { Height = 38, Margin = new Thickness(0, 0, 10, 0) }); ends.Children.Add(new Btn(T.Get("cup.start"), Look2.Main, delegate { Keep(true); }) { Height = 38 }); Parts("cup");
            }, "tracks");
        }
        void Parts(string at)
        {
            side.Clear(); side.Part("cup", T.Get("cup.form")); for (int i = 0; i < races.Count; i++) { side.Part("r" + i, (i + 1) + ".  " + TrackName(ModTools.Str(races[i], "track"))); var tb = side.Tabs[side.Tabs.Count - 1].Child as TextBlock; if (tb != null && tb.Text.Length > 26) tb.ToolTip = tb.Text; }
            if (races.Count < 12) side.AtLeft(new Btn(T.Get("rm.add"), Look2.Text, Add) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(6, 8, 0, 0) }); side.Open(at); s.Settle(); s.Put(side.First(), s.ByKeys);
        }
        Dictionary<string, object> TrackOf(string label) { return tracks.Find(delegate (Dictionary<string, object> t) { return ModTools.Str(t, "label") == label; }); }
        string TrackName(string label) { var t = TrackOf(label); return t != null ? ModTools.Str(t, "name") : label; }
        static bool Wet(string label) { return label.EndsWith("_wet", StringComparison.Ordinal); }
        void Add()
        {
            RaceMaker.PickTrack(s, tracks, "", delegate (Dictionary<string, object> t)
            {
                string l = ModTools.Str(t, "label"); races.Add(new Dictionary<string, object> { { "track", l }, { "laps", Js.Int(t, "usual", 3) }, { "rain", Wet(l) }, { "time", "day" } }); A.Later(delegate { Parts("r" + (races.Count - 1)); });
            });
        }
        void Fill(string id) { if (id == "cup") Cup(); else Race(int.Parse(id.Substring(1), CultureInfo.InvariantCulture)); }
        static Value Choice(string[] names, int at, Action<int> pick) { if (Segments.Fit(names)) { var g = new Segments(names, at); g.Changed += pick; return g; } var d = new Drop(names, at, ""); d.Changed += pick; return d; }

        void Cup()
        {
            var car = A.Cars.Of(ModTools.Str(doc, "car")); var g = new Grid { Height = 150, Margin = new Thickness(0, 6, 0, 10), Background = Paper.Sheet("cream"), ClipToBounds = true }; if (car != null) { var pic = new Border { Width = 190, Height = 101, Background = CarLook.Floor, ClipToBounds = true }; CarLook.Put(pic, A.P, car, 190, 101, Js.Int(doc, "colour", -1)); var f = Printed.Frame(pic, 190, 101, 6, -2.5); f.HorizontalAlignment = HorizontalAlignment.Left; f.Margin = new Thickness(26, 0, 0, 0); f.VerticalAlignment = VerticalAlignment.Center; g.Children.Add(f); }
            var row = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 20, 0) }; g.Children.Add(row); int k = 0;
            foreach (var x in races) { if (k++ >= 4) break; var t = Printed.Track(A.P, ModTools.Str(x, "track"), 112, 63, 4, k % 2 == 0 ? 3 : -2); t.Margin = new Thickness(k > 1 ? -14 : 0, k % 2 == 0 ? 18 : -12, 0, 0); row.Children.Add(t); } side.List.Children.Add(Printed.Sheet(g));
            var name = new Field(ModTools.Str(doc, "name"), T.Get("rm.name"), 32); name.Typed += delegate (string v) { doc["name"] = v; }; side.Add("name", T.Get("rm.name"), null, new FieldValue(name, Ui.Col));
            side.Add("car", T.Get("cup.car"), null, new Goes(delegate { A.Cars.Pick(s, T.Get("cup.car"), delegate (Car c) { doc["car"] = c.Label; doc["colour"] = 0; if (ModTools.Str(doc, "name").Trim() == "") doc["name"] = c.Name.Length > 32 ? c.Name.Substring(0, 32) : c.Name; A.Later(side.Again); }); }, car != null ? car.Name : T.Get("cr.choose")));
            string[] like = { "same", "near", "list" }; side.Add("cars", T.Get("rm.cars"), null, Choice(new[] { T.Get("cup.same"), T.Get("cup.near"), T.Get("cup.list") }, Math.Max(0, Array.IndexOf(like, ModTools.Str(doc, "cars"))), delegate (int i) { doc["cars"] = like[i]; A.Later(side.Again); }));
            if (ModTools.Str(doc, "cars") == "list") side.Add("list", T.Get("cup.list"), null, new Goes(Cars, cars.Count == 0 ? T.Get("rm.none") : string.Format(T.Get("rm.ncars"), cars.Count)));
            side.Add("rivals", T.Get("cr.field"), null, Choice(new[] { T.Get("ssn.auto"), T.Get("ssn.easy"), T.Get("ssn.normal"), T.Get("ssn.hard") }, Math.Max(0, Array.IndexOf(Levels, ModTools.Str(doc, "rivals"))), delegate (int i) { doc["rivals"] = Levels[i]; }));
            var pts = new Drop(new[] { "20 \u00B7 16 \u00B7 13 \u00B7 11 \u00B7 9 \u00B7 7", "25 \u00B7 18 \u00B7 15 \u00B7 12 \u00B7 10 \u00B7 8", "12 \u00B7 11 \u00B7 10 \u00B7 9 \u00B7 8 \u00B7 7", "10 \u00B7 6 \u00B7 4 \u00B7 3 \u00B7 2 \u00B7 1" }, Math.Max(0, Array.IndexOf(Points, ModTools.Str(doc, "points"))), ""); pts.Changed += delegate (int i) { doc["points"] = Points[i]; }; side.Add("points", T.Get("cup.points"), null, pts);
            var wear = new OnOff(ModTools.True(doc, "wear"), T.Get("on"), T.Get("off")); wear.S.Changed += delegate (bool on) { doc["wear"] = on; }; side.Add("wear", T.Get("cup.wear"), null, wear);
        }
        void Cars()
        {
            CarBook b = null; b = new CarBook(A, delegate (Car c) { return c.Kg == 0 || c.Kg > 300; }); b.First = delegate (Car c) { return cars.Contains(c.Label); };
            b.Made = delegate (Car c) { return new CarGrid.Item { C = c, Tick = cars.Contains(c.Label), Corner = c.Ps > 0 ? CarLook.Num(c.Ps) + " PS" : "" }; }; b.Fill(true);
            b.Grid.Pick += delegate (CarGrid.Item x) { if (!cars.Remove(x.C.Label)) { if (cars.Count >= 11) { A.Say(string.Format(T.Get("rm.full"), 11)); return; } cars.Add(x.C.Label); } b.Mark(); };
            s.Of = "cup"; s.Sheet2(T.Get("rm.cars"), b, 1048, 640, delegate { side.Again(); }); s.Put(b.Grid, s.ByKeys);
        }
        void Race(int k)
        {
            if (k >= races.Count) return; var r = races[k]; string l = ModTools.Str(r, "track"); var t = TrackOf(l); var pic = RaceLook.Scene(A.P, l, null, 734, 190); pic.HorizontalAlignment = HorizontalAlignment.Left; pic.Margin = new Thickness(0, 6, 0, 10); side.List.Children.Add(pic);
            side.Add("track", T.Get("rm.track"), null, new Goes(delegate { RaceMaker.PickTrack(s, tracks, l, delegate (Dictionary<string, object> n) { string to = ModTools.Str(n, "label"); r["track"] = to; r["laps"] = Js.Int(n, "usual", 3); r["rain"] = Wet(to); r["time"] = "day"; A.Later(delegate { Parts("r" + k); }); }); }, TrackName(l)));
            int laps = Js.Int(r, "laps", 3); var v = new Slide(1, Math.Max(40, laps), 1, laps, delegate (double x) { return x.ToString("0"); }); v.Changed += delegate (double x) { r["laps"] = (int)x; }; side.Add("laps", T.Get("rm.laps"), null, v);
            if (ModTools.True(t, "rain")) { var o = new OnOff(ModTools.True(r, "rain"), T.Get("on"), T.Get("off")); o.S.Changed += delegate (bool on) { r["rain"] = on; }; side.Add("rain", T.Get("sea.rain"), null, o); }
            if (ModTools.True(t, "night")) side.Add("time", T.Get("rm.time"), null, Choice(new[] { T.Get("cr.day"), T.Get("cr.evening"), T.Get("cr.night") }, Math.Max(0, Array.IndexOf(Times, ModTools.Str(r, "time"))), delegate (int i) { r["time"] = Times[i]; }));
            var b = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 18, 0, 0) }; side.List.Children.Add(b); Action<int> move = delegate (int by) { races.RemoveAt(k); races.Insert(k + by, r); Parts("r" + (k + by)); };
            if (k > 0) b.Children.Add(new Btn(T.Get("cup.sooner"), Look2.Plain, delegate { move(-1); }) { Margin = new Thickness(0, 0, 10, 0) }); if (k < races.Count - 1) b.Children.Add(new Btn(T.Get("cup.later"), Look2.Plain, delegate { move(1); }) { Margin = new Thickness(0, 0, 10, 0) });
            b.Children.Add(new Btn(T.Get("b.remove"), Look2.Plain, delegate { races.RemoveAt(k); Parts(races.Count == 0 ? "cup" : "r" + Math.Min(k, races.Count - 1)); }));
        }
        void Keep(bool start)
        {
            string name = ModTools.Str(doc, "name").Trim(); if (ModTools.Str(doc, "car") == "") { side.Open("cup"); A.Say(T.Get("cup.nocar")); return; } if (races.Count == 0) { A.Say(T.Get("cup.norace")); return; } if (name == "") { side.Open("cup"); A.Say(T.Get("rm.noname")); return; }
            var o = new Dictionary<string, object>(doc); o["name"] = name; o["races"] = races; if (ModTools.Str(doc, "cars") == "list") { if (cars.Count == 0) { side.Open("cup"); A.Say(T.Get("rm.nocars")); return; } o["cars"] = cars; }
            string f; try { string dir = Path.Combine(A.P.Root, ".gt5", "races"); Directory.CreateDirectory(dir); f = Path.Combine(dir, "last.gt5cup"); File.WriteAllText(f, new JavaScriptSerializer().Serialize(o), new UTF8Encoding(false)); } catch (Exception e) { A.Say(e.Message); return; }
            Action<Answer> end = delegate (Answer a) { if (a == null) return; if (layer != null) s.Close(layer); if (done != null) done(a); };
            SeasonAsk.Ask(A, Script, delegate (Answer a)
            {
                if (a == null) return; if (!start) { end(a); return; } string n = Printed.N(Js.Int(a.R, "id", 0)); Action go = delegate { SeasonAsk.Ask(A, Script, end, "start", n); };
                if (ModTools.True(a.R, "there") && !ModTools.True(a.R, "over")) s.Ask(name, T.Get("cup.ends"), T.Get("cup.start"), T.Get("b.cancel"), go, delegate { end(a); }); else go();
            }, "keep", f, "--id", Printed.N(id));
        }
    }
}
