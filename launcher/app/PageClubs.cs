// Online > Clubs: a small group with races of its own: when they are, the points, who is in it. Joined by a code that a member passes on.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;

namespace Gt5Launcher
{
    class PageClubs
    {
        readonly PageOnline page; string open = "";
        Hub A { get { return page.A; } }
        League G { get { return A.League; } }
        Shell S { get { return page.Shell; } }
        Side Side { get { return page.Side; } }
        public PageClubs(PageOnline p) { page = p; }

        List<Dictionary<string, object>> Mine { get { return ModTools.Rows(G.Me, "clubs"); } }
        Dictionary<string, object> Chosen()
        {
            var l = Mine; foreach (var c in l) if (ModTools.Str(c, "id") == open) return c;
            if (l.Count == 0) { open = ""; return null; } open = ModTools.Str(l[0], "id"); return l[0];
        }
        Btn[] Doors(bool first) { return new[] { new Btn(T.Get("lg.b.join"), Look2.Plain, delegate { page.Racer(ByCode); }), new Btn(T.Get("lg.b.new"), first ? Look2.Main : Look2.Plain, delegate { page.Racer(New); }) }; }
        public FrameworkElement Top()
        {
            var c = Chosen(); if (c == null) return null; var l = Mine;
            var d = new DockPanel { Margin = new Thickness(12, 4, 12, 14), MinHeight = 38, LastChildFill = false }; var b = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
            foreach (var x in Doors(false)) { x.Margin = new Thickness(8, 0, 0, 0); b.Children.Add(x); } DockPanel.SetDock(b, Dock.Right); d.Children.Add(b);
            if (l.Count == 1) { d.Children.Add(Head(c)); return d; }
            var which = new Drop(l.ConvertAll(delegate (Dictionary<string, object> x) { return ModTools.Str(x, "name"); }).ToArray(), l.IndexOf(c), "") { Width = 300 };
            which.Changed += delegate (int i) { open = ModTools.Str(l[i], "id"); A.Later(page.Again); }; d.Children.Add(new Held(which)); return d;
        }
        static FrameworkElement Head(Dictionary<string, object> c)
        {
            var p = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center }; p.Children.Add(Ui.Bold(ModTools.Str(c, "name"), 19, Ui.Text));
            var t = Ui.Label(ModTools.Str(c, "tag"), 14, Ui.Dim); t.Margin = new Thickness(12, 3, 0, 0); p.Children.Add(t); return p;
        }

        public void Fill()
        {
            var c = Chosen();
            if (c == null)
            {
                if (G.Lost && G.Me == null) { Side.List.Children.Add(new Nothing(T.Get("lg.offline"), new Btn(T.Get("lg.again"), Look2.Plain, delegate { G.Ask(true); })) { Margin = new Thickness(0, 110, 0, 0) }); return; }
                var p = new StackPanel { HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 112, 0, 0) }; string me = A.S.Get("PS3_USER_NAME").Trim(); p.Children.Add(People.Table(me == "" ? "User" : me, 6, 44));
                var t = Ui.Bold(T.Get("lg.b.none"), 19, Ui.Text); t.HorizontalAlignment = HorizontalAlignment.Center; t.Margin = new Thickness(0, 20, 0, 22); p.Children.Add(t);
                var b = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center }; foreach (var x in Doors(true)) { x.Margin = new Thickness(5, 0, 5, 0); b.Children.Add(x); } p.Children.Add(b); Side.List.Children.Add(p); return;
            }
            string id = open; var place = new RowList { Margin = new Thickness(0) }; Side.List.Children.Add(place);
            G.Look("/api/club?id=" + id, delegate (int st, Dictionary<string, object> d)
            {
                if (Side.List == null || !Side.List.Children.Contains(place)) return;
                if (st != 200) { place.Children.Add(new Nothing(League.Why(st, d), null) { Margin = new Thickness(0, 90, 0, 0) }); return; }
                Shown(place, d); S.Settle();
            });
        }
        void Post(string id, Dictionary<string, object> b, Action done) { b["id"] = id; G.Do("/api/club", b, delegate { G.AskMe(); if (done != null) done(); page.Again(); }); }
        static Dictionary<string, object> Op(string op, params object[] more) { var d = new Dictionary<string, object> { { "op", op } }; for (int i = 0; i + 1 < more.Length; i += 2) d[(string)more[i]] = more[i + 1]; return d; }
        void Title(RowList p, string s, params FrameworkElement[] right)
        {
            var d = new DockPanel { Margin = new Thickness(0, p.Children.Count == 0 ? 0 : 26, 0, 6), MinHeight = 38 }; for (int i = right.Length - 1; i >= 0; i--) { DockPanel.SetDock(right[i], Dock.Right); right[i].Margin = new Thickness(8, 0, 0, 0); d.Children.Add(right[i]); }
            d.Children.Add(Ui.Big(s, 21, Ui.Text)); p.Children.Add(d);
        }
        void Shown(RowList p, Dictionary<string, object> d)
        {
            var c = Js.Sub(d, "club"); string id = ModTools.Str(c, "id"), name = ModTools.Str(c, "name"), code = ModTools.Str(c, "code"), me = ModTools.Str(Js.Sub(G.Me, "me"), "id"); bool boss = Js.Int(c, "owner", 0) == 1, helps = Js.Int(c, "helper", 0) == 1;
            // -- the races --
            var races = ModTools.Rows(d, "races"); Title(p, T.Get("lg.b.races"), helps ? new FrameworkElement[] { new Btn(T.Get("lg.b.race"), Look2.Main, delegate { Race(id); }) } : new FrameworkElement[0]);
            if (races.Count == 0) p.Children.Add(Low(T.Get("lg.b.norace")));
            foreach (var r in races)
            {
                string race = ModTools.Str(r, "id"), track = ModTools.Str(r, "track"); int n = Js.Int(r, "in", 0); bool mine = G.Entered(race); var look = Ui.Label(string.Format(T.Get(n == 1 ? "lg.in.one" : "lg.in"), n), 14, Ui.Dim); look.Margin = new Thickness(0, 0, 18, 0);
                Value v = new Buttons(new Btn(T.Get(mine ? "lg.withdraw" : "lg.enter"), Look2.Plain, delegate { if (mine) G.Leave(race); else page.Racer(delegate { G.Enter(race, null); }); }));
                if (helps) v = new WithMenu(v, delegate { return new[] { new Entry(T.Get("lg.b.unrace"), delegate { S.Ask(T.Get("lg.b.unrace.q"), null, T.Get("lg.b.unrace"), T.Get("b.cancel"), delegate { Post(id, Op("unrace", "race", race), null); }, null); }) }; });
                p.Add(Lg.When(G, League.Long(r, "at")) + "   " + League.Track(track), Lg.Rules(r), new Beside(look, v)).Picture(GamePics.Photo(A.P, track));
            }
            foreach (var r in ModTools.Rows(d, "done"))
            {
                string race = ModTools.Str(r, "id"), k = ModTools.Str(r, "k");
                p.Add(League.Track(ModTools.Str(r, "track")), PageMods.Under(Lg.When(G, League.Long(r, "at")), Lg.Pp(ModTools.Str(r, "cls"))), new Goes(delegate { LeagueSheets.Result(S, race, k); }, ModTools.Str(r, "why") != "" ? T.Get("lg.void") : T.Get("lg.result")));
            }
            // -- the points --
            var table = ModTools.Rows(d, "table");
            if (table.Count > 0)
            {
                Title(p, T.Get("lg.b.table")); var w = new double[] { 46, 0, 90, 90, 90 }; p.Children.Add(TRow.Heads(w, false, "", "<" + T.Get("lg.drivers"), T.Get("lg.points"), T.Get("lg.races"), T.Get("lg.wins")));
                foreach (var x in table) { bool own = ModTools.Str(x, "id") == me; string n = ModTools.Str(x, "name"); p.Children.Add(new TRow(n, w, own, false, Lg.Place(Js.Int(x, "place", 0)), Lg.Who(n, own), Lg.N(ModTools.Str(x, "points"), false), Lg.N(ModTools.Str(x, "races"), true), Lg.N(ModTools.Str(x, "wins"), true))); }
            }
            // -- the members --
            var l = ModTools.Rows(d, "members"); Btn more = null; var right = new List<FrameworkElement>();
            if (code != "") right.Add(new Btn(T.Get("on.invite"), Look2.Plain, delegate { Sheets.Code(S, T.Get("on.invite"), code, string.Format(T.Get("lg.b.line"), name, code)); }));
            more = new Btn(T.Get("more"), Look2.Plain, delegate
            {
                var m = new List<Entry>(); if (boss) { m.Add(new Entry(T.Get("lg.b.rename"), delegate { Names(T.Get("lg.b.rename"), name, ModTools.Str(c, "tag"), T.Get("b.ok"), delegate (string a, string b, Action shut) { Post(id, Op("rename", "name", a, "tag", b), shut); }); })); m.Add(new Entry(T.Get("lg.b.code"), delegate { S.Ask(T.Get("lg.b.code.q"), null, T.Get("lg.b.code"), T.Get("b.cancel"), delegate { Post(id, Op("code"), null); }, null); })); }
                m.Add(new Entry(T.Get("lg.b.leave"), delegate { S.Ask(string.Format(T.Get("lg.b.leave.q"), name), null, T.Get("lg.b.leave"), T.Get("b.cancel"), delegate { Post(id, Op("leave"), null); }, null); }));
                if (boss) m.Add(new Entry(T.Get("lg.b.close"), delegate { S.Ask(string.Format(T.Get("lg.b.close.q"), name), null, T.Get("lg.b.close"), T.Get("b.cancel"), delegate { Post(id, Op("close"), null); }, null); }));
                Rect r = Ui.Where(more, S); S.OpenMenu(new Rect(r.Right - 220, r.Top, 220, r.Height), 220, m);
            }); right.Add(more);
            Title(p, string.Format(T.Get("lg.b.members"), l.Count), right.ToArray()); var q = new double[] { 0, 130, 96, 82, 82 }; p.Children.Add(TRow.Heads(q, true, "<" + T.Get("lg.drivers"), "", T.Get("lg.rating"), T.Get("lg.safety"), T.Get("lg.races")));
            foreach (var x in l)
            {
                string who = ModTools.Str(x, "id"), n = ModTools.Str(x, "name"), role = ModTools.Str(x, "role"); bool own = who == me; var row = new TRow(n, q, own, true, Lg.Who(n, own), Lg.N(role == "" ? "" : T.Get("lg.b." + role), true), Lg.Rating(x), Lg.Safety(x), Lg.N(ModTools.Str(x, "races"), true));
                if (!own) row.With(delegate
                {
                    var m = new List<Entry>();
                    if (boss) { m.Add(new Entry(T.Get(role == "helper" ? "lg.b.nohelp" : "lg.b.help"), delegate { Post(id, Op("helper", "player", who, "on", role == "helper" ? 0 : 1), null); })); m.Add(new Entry(T.Get("lg.b.give"), delegate { S.Ask(string.Format(T.Get("lg.b.give.q"), n), null, T.Get("lg.b.give"), T.Get("b.cancel"), delegate { Post(id, Op("give", "player", who), null); }, null); })); }
                    if (helps && role != "owner") m.Add(new Entry(T.Get("b.remove"), delegate { S.Ask(string.Format(T.Get("sure.remove"), n), null, T.Get("b.remove"), T.Get("b.cancel"), delegate { Post(id, Op("drop", "player", who), null); }, null); }));
                    m.Add(LeagueSheets.Name(S, who, n)); return m;
                });
                p.Children.Add(row);
            }
        }
        static FrameworkElement Low(string s) { var t = Ui.Label(s, 14, Ui.Dim); t.HorizontalAlignment = HorizontalAlignment.Left; t.Margin = new Thickness(0, 6, 0, 8); return t; }

        // -- the windows --
        void ByCode()
        {
            Sheets.Type(S, T.Get("lg.b.join"), "", T.Get("on.code.its"), 6, T.Get("on.join"), delegate (string t) { G.Do("/api/club", Op("join", "code", t.Trim().ToUpperInvariant()), delegate (Dictionary<string, object> d) { Into(d); }); return true; });
        }
        void Into(Dictionary<string, object> d) { open = ModTools.Str(Js.Sub(d, "club"), "id"); G.AskMe(); A.After(400, page.Again); }
        void New() { Names(T.Get("lg.b.new"), "", "", T.Get("on.create"), delegate (string a, string b, Action shut) { G.Do("/api/club", Op("make", "name", a, "tag", b), delegate (Dictionary<string, object> d) { shut(); Into(d); }); }); }
        void Names(string title, string name, string tag, string button, Action<string, string, Action> take)
        {
            Layer l = null; var n = new Field(name, "", 24); var t = new Field(tag, "", 4); t.Box.CharacterCasing = CharacterCasing.Upper; Action go = delegate { take(n.Box.Text.Trim(), t.Box.Text.Trim(), delegate { S.Close(l); }); }; n.Entered += go; t.Entered += go;
            var p = new RowList(); p.Add(T.Get("lg.b.name"), null, new FieldValue(n, Ui.Col)); p.Add(T.Get("lg.b.tag"), null, new FieldValue(t, Ui.Col));
            var d = new StackPanel(); d.Children.Add(p); d.Children.Add(new Btn(button, Look2.Main, go) { HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 22, 10, 0) }); l = S.Sheet2(title, d, 640, -560, null); A.Later(delegate { n.Box.Focus(); });
        }
        // A race of the club: where, with what, when, and again every week.
        static int[] track = { 1, 0 }; static int cls = 1, laps = 5, weeks = 1, hour = 21, minute = 0;
        public void Race(string id)
        {
            string[] kinds = { "street", "sport", "super", "hyper", "race" }; var tracks = League.Tracks; Layer l = null; var p = new RowList(); int day = 0; Row turn = null;
            var names = new string[tracks.Length]; for (int i = 0; i < names.Length; i++) names[i] = tracks[i][1]; track[0] = Math.Min(track[0], names.Length - 1);
            var way = new Segments(new[] { T.Get("lg.b.forward"), T.Get("lg.b.reverse") }, track[1]); way.Changed += delegate (int i) { track[1] = i; };
            var where = new Drop(names, track[0], ""); where.Changed += delegate (int i) { track[0] = i; bool both = League.Both(tracks[i][0]); if (!both) track[1] = 0; turn.Visibility = both ? Visibility.Visible : Visibility.Collapsed; };
            var what = new Drop(Array.ConvertAll(kinds, delegate (string k) { return T.Get("lg.k." + k) + "   " + Lg.Pp(k); }), cls, ""); what.Changed += delegate (int i) { cls = i; };
            var far = new Slide(1, 30, 1, laps, delegate (double v) { return v.ToString("0", CultureInfo.CurrentCulture); }); far.Changed += delegate (double v) { laps = (int)v; };
            DateTime now = G.Local(G.Now); if (now.AddMinutes(20) > now.Date.AddHours(hour).AddMinutes(minute)) day = 1; int first = day; var days = new string[28 - first]; for (int i = 0; i < days.Length; i++) days[i] = i + first == 0 ? T.Get("lg.b.today") : i + first == 1 ? T.Get("lg.tomorrow") : Lg.Weekday(now.Date.AddDays(i + first));
            var on = new Drop(days, 0, ""); on.Changed += delegate (int i) { day = i + first; };
            var clock = new string[96]; for (int i = 0; i < 96; i++) clock[i] = now.Date.AddMinutes(i * 15).ToString("t", CultureInfo.CurrentCulture); var at = new Drop(clock, hour * 4 + minute / 15, ""); at.Changed += delegate (int i) { hour = i / 4; minute = i % 4 * 15; };
            var often = new Slide(1, 8, 1, weeks, delegate (double v) { return v < 2 ? T.Get("lg.b.once") : string.Format(T.Get("lg.b.weeks"), (int)v); }); often.Changed += delegate (double v) { weeks = (int)v; };
            p.Add(T.Get("lg.b.track"), null, where); turn = p.Add(T.Get("lg.b.way"), null, way); if (!League.Both(tracks[track[0]][0])) turn.Visibility = Visibility.Collapsed; p.Add(T.Get("lg.b.class"), null, what); p.Add(T.Get("rm.laps"), null, far); p.Add(T.Get("lg.b.day"), null, on); p.Add(T.Get("lg.b.time"), null, at); p.Add(T.Get("lg.b.often"), null, often);
            Btn go = null; go = new Btn(T.Get("lg.b.set"), Look2.Main, delegate
            {
                var when = new List<long>(); for (int w = 0; w < weeks; w++) when.Add(G.Now + (long)(now.Date.AddDays(day + w * 7).AddHours(hour).AddMinutes(minute).ToUniversalTime() - G.Local(G.Now).ToUniversalTime()).TotalMilliseconds);
                if (when[0] < G.Now + 16 * 60000) { S.Say(T.Get("lg.b.early")); return; }
                S.Close(l); string t = (track[1] == 1 ? "r_" : "") + tracks[track[0]][0]; Action<int> next = null;
                next = delegate (int i) { if (i >= when.Count) { G.AskMe(); page.Again(); return; } var b = Op("race", "at", when[i] / 60000 * 60000 + (when[i] % 60000 >= 30000 ? 60000 : 0), "track", t, "cls", kinds[cls], "laps", laps); b["id"] = id; G.Post("/api/club", b, delegate (int st, Dictionary<string, object> d) { if (st == 200) { next(i + 1); return; } A.Say(League.Why(st, d)); page.Again(); }); }; next(0);
            });
            var o = new StackPanel(); o.Children.Add(p); go.HorizontalAlignment = HorizontalAlignment.Right; go.Margin = new Thickness(0, 22, 10, 0); o.Children.Add(go); l = S.Sheet2(T.Get("lg.b.race"), o, 660, -620, null);
        }
    }
}
