// Online > Races: what is driven next and how many are in, with one button to be in it; from ten minutes before the start the way into the
// room, step by step; and the player's own last races. (League.cs does the work.)
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;

namespace Gt5Launcher
{
    class PageRaces
    {
        readonly PageOnline page; TextBlock count, counting; DispatcherTimer second;
        Hub A { get { return page.A; } }
        League G { get { return A.League; } }
        Shell S { get { return page.Shell; } }
        Side Side { get { return page.Side; } }
        public PageRaces(PageOnline p) { page = p; }

        // -- above the rows: the driver --
        public FrameworkElement Top()
        {
            var d = new DockPanel { Margin = new Thickness(12, 4, 12, 14), MinHeight = 38 }; var right = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(16, 0, -1.5, 0) };
            if (G.At != "")
            {
                right.Children.Add(new Btn(T.Get("on.leave"), Look2.Plain, Out)); DockPanel.SetDock(right, Dock.Right); d.Children.Add(right);
                var r = Js.Sub(G.Room, "race"); if (r == null) { d.Children.Add(Ui.Bold("...", 19, Ui.Text)); return d; }
                var h = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; h.Children.Add(Ui.Bold(League.Track(ModTools.Str(r, "track")), 19, Ui.Text)); var u = Ui.Label(Lg.Rules(r), 13.5, Ui.Dim); u.Margin = new Thickness(0, 3, 0, 0); h.Children.Add(u); d.Children.Add(h); return d;
            }
            if (G.Lost && G.Races.Count == 0) return null;
            int cases = Js.Int(G.Me, "cases", 0), wait = Js.Int(Js.Sub(G.Day, "quick"), "waiting", 0);
            if (cases > 0) right.Children.Add(new Btn(T.Get("lg.stewards") + "  " + cases, Look2.Plain, delegate { LeagueSheets.Stewards(S); }));
            right.Children.Add(new Btn(T.Get("lg.ratings"), Look2.Plain, delegate { LeagueSheets.Ratings(S); }) { Margin = new Thickness(8, 0, 0, 0) });
            right.Children.Add(new Btn(wait > 0 ? string.Format(T.Get("lg.now.n"), wait) : T.Get("lg.now"), Look2.Main, delegate { page.Racer(delegate { G.Enter("now", G.Come); }); }) { Margin = new Thickness(8, 0, 0, 0) });
            DockPanel.SetDock(right, Dock.Right); d.Children.Add(right);
            var me = Js.Sub(G.Me, "me"); if (me == null) { d.Children.Add(new Border()); return d; }
            var p = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center }; string name = ModTools.Str(me, "name");
            var f = People.One(name, 30); f.Margin = new Thickness(0, 0, 11, 0); p.Children.Add(f); p.Children.Add(Ui.Bold(name, 17, Ui.Text));
            Action<string, FrameworkElement> say = delegate (string what, FrameworkElement e) { var t = Ui.Label(what, 13, Ui.Dim); t.Margin = new Thickness(26, 0, 8, 0); p.Children.Add(t); p.Children.Add(e); };
            say(T.Get("lg.rating"), Lg.Rating(me)); say(T.Get("lg.safety"), Lg.Safety(me));
            var s = Js.Sub(G.Me, "season"); if (Js.Int(s, "place", 0) > 0) say(T.Get("lg.season"), Ui.Label(Lg.Nth(Js.Int(s, "place", 0)), 14, Ui.Text));
            d.Children.Add(p); return d;
        }
        void Out()
        {
            var r = Js.Sub(G.Room, "race"); if (r == null || G.Now > League.Long(r, "at")) { G.Stop(); return; }
            string id = G.At; S.Ask(T.Get("lg.out"), null, T.Get("on.leave"), T.Get("b.cancel"), delegate { G.Leave(id); }, null);
        }

        // -- the rows --
        public void Fill()
        {
            count = null; if (G.At != "") { Waiting(); Clock(); return; }
            var all = G.Races;
            if (all.Count == 0)
            {
                if (G.Day == null && !G.Lost) { Side.List.Children.Add(new Nothing("...", null) { Margin = new Thickness(0, 120, 0, 0) }); return; }
                Side.List.Children.Add(new Nothing(T.Get(G.Lost ? "lg.offline" : "lg.none"), new Btn(T.Get("lg.again"), Look2.Plain, delegate { G.Ask(true); })) { Margin = new Thickness(0, 110, 0, 0) }); return;
            }
            string note = G.Lost ? T.Get("lg.offline") : G.Note; if (note != "") { var n = Ui.Label(note, 14, Ui.Text); n.Margin = new Thickness(0, 0, 0, 12); Side.List.Children.Add(n); }
            // The one that comes first: the next this player is in when it is within two hours, else the next one.
            var first = all[0]; foreach (var r in all) if (G.Entered(ModTools.Str(r, "id")) && League.Long(r, "at") < G.Now + 7200000) { first = r; break; }
            Side.List.Children.Add(Next(first));
            foreach (var r in all) if (r != first) Later(r);
            var last = ModTools.Rows(G.Me, "last"); if (last.Count > 0) { Side.Head(T.Get("lg.yours")); for (int i = 0; i < last.Count && i < 6; i++) Mine(last[i]); }
            var done = ModTools.Rows(G.Day, "results"); if (done.Count > 0) { Side.Head(T.Get("lg.results")); for (int i = 0; i < done.Count && i < 4; i++) Done(done[i]); }
            Clock();
        }
        Btn Button(Dictionary<string, object> r, Look2 look)
        {
            string id = ModTools.Str(r, "id"); long now = G.Now; bool open = now >= League.Long(r, "opens");
            if (G.Entered(id) && open) return new Btn(T.Get("lg.go"), Look2.Main, delegate { page.Racer(delegate { G.Come(id); }); });
            if (G.Entered(id)) return new Btn(T.Get("lg.withdraw"), Look2.Plain, delegate { G.Leave(id); });
            return new Btn(T.Get("lg.enter"), look, delegate { page.Racer(delegate { G.Enter(id, open ? (Action<string>)G.Come : null); }); });
        }
        FrameworkElement Next(Dictionary<string, object> r)
        {
            string track = ModTools.Str(r, "track"), id = ModTools.Str(r, "id"); long at = League.Long(r, "at"); int n = G.In(r);
            var d = new DockPanel { Margin = new Thickness(0, 0, 0, 16), Height = 190 }; var pic = RaceLook.Scene(A.P, track, null, 338, 190); DockPanel.SetDock(pic, Dock.Left); d.Children.Add(pic);
            var g = new Grid { Margin = new Thickness(26, 2, 0, 2) }; var p = new StackPanel { VerticalAlignment = VerticalAlignment.Top }; g.Children.Add(p);
            var t = new StackPanel { Orientation = Orientation.Horizontal }; t.Children.Add(Ui.Big(Lg.When(G, at), 40, Ui.Text));
            counting = Ui.Label("", 15, Ui.Dim); counting.Margin = new Thickness(16, 9, 0, 0); t.Children.Add(counting); to = at; p.Children.Add(t);
            var name = Ui.Big(League.Track(track), 25, Ui.Text); name.Margin = new Thickness(0, 4, 0, 0); p.Children.Add(name);
            var rules = Ui.Label(Lg.Rules(r), 14, Ui.Dim); rules.Margin = new Thickness(0, 7, 0, 0); p.Children.Add(rules);
            var b = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Bottom }; g.Children.Add(b); var go = Button(r, Look2.Main); go.Margin = new Thickness(-1.5, 0, 0, 0); b.Children.Add(go);
            var i = Ui.Label(string.Format(T.Get(n == 1 ? "lg.in.one" : "lg.in"), n), 14, Ui.Text); i.Margin = new Thickness(18, 0, 0, 0); b.Children.Add(i);
            if (G.Entered(id)) { var y = Ui.Label(T.Get("lg.you"), 14, Ui.Dim); y.Margin = new Thickness(16, 0, 0, 0); b.Children.Add(y); }
            d.Children.Add(g); return d;
        }
        void Later(Dictionary<string, object> r)
        {
            string id = ModTools.Str(r, "id"), track = ModTools.Str(r, "track"), club = ""; int n = G.In(r); bool mine = G.Entered(id);
            foreach (var c in ModTools.Rows(G.Me, "clubs")) if (ModTools.Str(c, "id") == ModTools.Str(r, "club")) club = ModTools.Str(c, "name");
            var look = Ui.Label(PageMods.Under(string.Format(T.Get(n == 1 ? "lg.in.one" : "lg.in"), n), mine ? T.Get("lg.you") : ""), 14, mine ? Ui.Text : Ui.Dim); look.Margin = new Thickness(0, 0, 18, 0);
            Side.Add("r" + id, Lg.When(G, League.Long(r, "at")) + "   " + League.Track(track), PageMods.Under(club, Lg.Rules(r)), new Beside(look, new Buttons(Button(r, Look2.Plain)))).Picture(GamePics.Photo(A.P, track));
        }
        void Mine(Dictionary<string, object> x)
        {
            string race = ModTools.Str(x, "race"), k = ModTools.Str(x, "k"), why = ModTools.Str(x, "why"), track = ModTools.Str(x, "track"); int place = Js.Int(x, "place", 0);
            var c = Lg.Change(League.Num(x, "r1") - League.Num(x, "r0"), 14); c.Margin = new Thickness(0, 0, 12, 0); if (why != "") { c.Text = T.Get("lg.void"); c.Foreground = Ui.Dim; }
            var w = new Goes(delegate { LeagueSheets.Result(S, race, k); });
            Side.Add("m" + race, (place > 0 ? Lg.Nth(place) + "   " : "") + League.Track(track), PageMods.Under(Lg.When(G, League.Long(x, "at")), Lg.Pp(ModTools.Str(x, "cls"))), new Pressed(c, w));
        }
        void Done(Dictionary<string, object> x)
        {
            string race = ModTools.Str(x, "race"), k = ModTools.Str(x, "k"); int n = Js.Int(x, "n", 0);
            var c = Ui.Label(string.Format(T.Get("lg.won"), ModTools.Str(x, "winner")), 14, Ui.Dim); c.Margin = new Thickness(0, 0, 12, 0);
            Side.Add("d" + race + k, League.Track(ModTools.Str(x, "track")), PageMods.Under(Lg.When(G, League.Long(x, "at")), Lg.Pp(ModTools.Str(x, "cls")), string.Format(T.Get("lg.cars"), n)), new Pressed(c, new Goes(delegate { LeagueSheets.Result(S, race, k); })));
        }

        // -- the time that runs --
        long to;
        void Clock() { Show(); if (Ui.Still) return; if (second == null) { second = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) }; second.Tick += delegate { if (page.IsVisible && Side.At == "races") Show(); else second.Stop(); }; } second.Start(); }
        void Show()
        {
            long now = G.Now; if (counting != null) counting.Text = to > now ? Lg.In(to - now) : "";
            if (count == null) return; var r = Js.Sub(G.Room, "race"); long at = League.Long(r, "at"), opens = League.Long(r, "opens"); bool early = at > 0 && now < opens;
            count.Text = at == 0 ? "\u2013:\u2013\u2013" : Lg.Clock((early ? opens : at) - now); counting.Text = at == 0 ? T.Get("lg.w.second") : early ? T.Get("lg.w.opens") : now < at ? T.Get("lg.w.starts") : T.Get("lg.w.under");
            if (now >= at && at > 0) count.Text = Lg.When(G, at);
        }

        // -- the way into the room --
        void Waiting()
        {
            var g = new Grid { Margin = new Thickness(0, 2, 0, 0) }; g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(392) }); g.ColumnDefinitions.Add(new ColumnDefinition()); Side.List.Children.Add(g);
            var p = new StackPanel { Margin = new Thickness(0, 0, 34, 0) }; g.Children.Add(p); to = 0;
            counting = Ui.Label("", 14, Ui.Dim); p.Children.Add(counting); count = Ui.Big("", 62, Ui.Text); count.Margin = new Thickness(0, 0, 0, 6); p.Children.Add(count);
            Steps(p);
            var w = new StackPanel(); Grid.SetColumn(w, 1); g.Children.Add(w); var col = new double[] { 0, 92, 74, 62 }; var who = ModTools.Rows(G.Room, "drivers"); string me = ModTools.Str(Js.Sub(G.Me, "me"), "id");
            w.Children.Add(TRow.Heads(col, false, "<" + T.Get("lg.drivers"), T.Get("lg.rating"), T.Get("lg.safety"), ""));
            foreach (var x in who)
            {
                bool here = Js.Int(x, "here", 0) == 1; string name = ModTools.Str(x, "name"); var row = new TRow(name, col, ModTools.Str(x, "id") == me, false, Lg.Who(name, ModTools.Str(x, "id") == me), Lg.Rating(x), Lg.Safety(x), Lg.N(here ? T.Get("lg.here") : "", true)) { CanStop = false };
                if (!here) row.Opacity = 0.5; w.Children.Add(row);
            }
        }
        // Drivers, room, game, race: a tick at what is done, and what happens at the one after it.
        void Steps(StackPanel into)
        {
            string ph = ModTools.Str(G.Room, "phase"); bool room = ph == "hosting" || ph == "join" || ph == "over", in1 = G.Joined && room, up = in1 && (A.Look || A.Game.Up) && !G.Restart; int play = -1, there = 0, all = 0;
            foreach (var m in A.Party.Members) { string st = ModTools.Str(m, "state"); all++; if (st == "you") play = Js.Int(m, "play", -1); if (st == "you" || st == "direct" || st == "relayed") there++; }
            int here = 0; foreach (var x in ModTools.Rows(G.Room, "drivers")) here += Js.Int(x, "here", 0); bool over = r1();
            Step1(into, here > 1 ? string.Format(T.Get("lg.s.here"), here) : ph == "solo" ? T.Get("lg.s.solo") : T.Get("lg.s.wait"), here > 1, true);
            if (ph == "solo") { string t = ModTools.Str(Js.Sub(G.Room, "race"), "track"); into.Children.Add(new Btn(T.Get("lg.s.ghosts"), Look2.Plain, delegate { page.Times.Around(t); }) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(33, 2, 0, 8) }); }
            Step1(into, in1 ? (all > 1 ? string.Format(T.Get("lg.s.linked"), there, all) : T.Get("lg.s.in")) : G.Host ? T.Get("lg.s.make") : ph == "join" ? T.Get("lg.s.join") : T.Get("lg.s.room"), in1, here > 1);
            Step1(into, T.Get(G.Restart ? "lg.s.close" : up ? "lg.s.up" : "lg.s.game"), up, in1);
            Step1(into, play == 3 ? T.Get("lg.s.there") : G.Host ? "Online Race  \u203a  LAN Battle  \u203a  Create New" : "Online Race  \u203a  LAN Battle", play == 3, up);
            if (over && begun()) Step1(into, T.Get("lg.s.result"), false, true);
        }
        bool r1() { var r = Js.Sub(G.Room, "race"); return r != null && League.Long(r, "at") > 0 && G.Now > League.Long(r, "at"); }
        bool begun() { return ModTools.Str(G.Room, "phase") == "over"; }
        static void Step1(StackPanel into, string text, bool done, bool now)
        {
            var d = new DockPanel { MinHeight = 37 }; var i = new Border { Width = 22, Height = 22, CornerRadius = new CornerRadius(11), BorderThickness = new Thickness(1.6), BorderBrush = done ? Ui.Text : now ? Ui.Red : Ui.Off, Background = done ? Ui.Text : Ui.None, Margin = new Thickness(0, 0, 13, 0), VerticalAlignment = VerticalAlignment.Center };
            if (done) { var k = Ui.Icon(Ui.Tick, Ui.Bg, 2.2); k.Width = k.Height = 13; k.Stretch = Stretch.Uniform; i.Child = k; }
            DockPanel.SetDock(i, Dock.Left); d.Children.Add(i); var t = done || !now ? Ui.Label(text, 14.5, now || done ? Ui.Text : Ui.Dim) : Ui.Bold(text, 14.5, Ui.Text); if (done) t.Foreground = Ui.Dim; t.TextWrapping = TextWrapping.Wrap; t.TextTrimming = TextTrimming.None; d.Children.Add(t); into.Children.Add(d);
        }
    }

    // Something said beside an arrow; the row is still pressed anywhere.
    class Pressed : Goes
    {
        public Pressed(FrameworkElement look, Goes g) : base(g.Do) { var p = (StackPanel)Child; p.Children.Insert(0, look); }
    }
}
