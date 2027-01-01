// Online > Times: the week's event (one track, one car) and the best laps of every track, each with its ghost to race against; and the
// player's own laps of Time Trial for these lists.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;

namespace Gt5Launcher
{
    class PageTimes
    {
        const string Key = "GT5_GHOST_RACE";
        readonly PageOnline page; bool all; string track = "", car = ""; readonly Dictionary<string, Dictionary<string, object>> had = new Dictionary<string, Dictionary<string, object>>(); int shown = 50; string sending = "";
        readonly List<string> further = new List<string>(); bool asked;          // tracks with laps that aren't among the usual ones
        Hub A { get { return page.A; } }
        League G { get { return A.League; } }
        Shell S { get { return page.Shell; } }
        Side Side { get { return page.Side; } }
        Dictionary<string, object> Week { get { return Js.Sub(G.Day, "week"); } }
        public PageTimes(PageOnline p) { page = p; }
        public void Show(string t) { all = t != ""; track = t; car = ""; shown = 50; }      // (pictures, and "all laps of this track")

        string Path1(int from) { return all ? "/api/list?track=" + track + (car == "" ? "" : "&car=" + car) + "&week=0&from=" + from : "/api/list?track=" + ModTools.Str(Week, "track") + "&week=" + (Js.Int(Week, "n", 0) + 1) + "&from=" + from; }
        public FrameworkElement Top()
        {
            var d = new DockPanel { Margin = new Thickness(12, 4, 12, 12), MinHeight = 38, LastChildFill = false };
            var mine = new Btn(sending != "" ? sending : T.Get("lg.l.mine"), Look2.Plain, delegate { page.Racer(Mine); }); mine.Active = sending == ""; DockPanel.SetDock(mine, Dock.Right); d.Children.Add(mine);
            var which = new Segments(new[] { T.Get("lg.week"), T.Get("lg.l.all") }, all ? 1 : 0) { Width = 320 }; which.Changed += delegate (int i) { all = i == 1; if (all && track == "") track = "suzuka"; shown = 50; A.Later(page.Again); }; d.Children.Add(new Held(which));
            if (!all) return d;
            var names = new List<string>(); var ids = new List<string>(); foreach (var t in League.Tracks) { ids.Add(t[0]); names.Add(t[1]); if (League.Both(t[0])) { ids.Add("r_" + t[0]); names.Add(League.Track("r_" + t[0])); } }
            foreach (string t in further) { ids.Add(t); names.Add(League.Track(t)); }
            var pick = new Drop(names.ToArray(), ids.IndexOf(track), League.Track(track)) { Width = 250 }; pick.Changed += delegate (int i) { track = ids[i]; car = ""; shown = 50; A.Later(page.Again); }; d.Children.Add(new Held(pick) { Margin = new Thickness(12, 0, 0, 0) });
            Dictionary<string, object> l; var cars = had.TryGetValue(all ? track : "", out l) ? ModTools.Rows(l, "cars") : new List<Dictionary<string, object>>();
            if (cars.Count < 2 && car == "") return d;
            var cn = new List<string> { T.Get("lg.l.cars") }; var ci = new List<string> { "" }; foreach (var c in cars) { ci.Add(ModTools.Str(c, "code")); cn.Add(Car(Js.Int(c, "code", 0))); }
            var own = new Drop(cn.ToArray(), Math.Max(0, ci.IndexOf(car)), "") { Width = 250 }; own.Changed += delegate (int i) { car = ci[i]; shown = 50; A.Later(page.Again); }; d.Children.Add(new Held(own) { Margin = new Thickness(12, 0, 0, 0) });
            return d;
        }
        // A car of the list, by its number in the game: the name is this PC's own.
        string Car(int code) { var c = A.Cars.By(code); return c != null ? c.Full : string.Format(T.Get("lg.car"), code); }
        // Which tracks have laps: once, and the names of those this launcher doesn't know from the player's own game.
        void Further()
        {
            if (asked) return; asked = true;
            G.Look("/api/lists", delegate (int st, Dictionary<string, object> d)
            {
                if (st != 200) { asked = false; return; }
                bool own = false;
                foreach (var x in ModTools.Rows(d, "lists")) { string t = ModTools.Str(x, "track"), b = t.StartsWith("r_", StringComparison.Ordinal) ? t.Substring(2) : t; if (t == "" || further.Contains(t) || Array.Exists(League.Tracks, delegate (string[] y) { return y[0] == b && (b == t || League.Both(b)); })) continue; further.Add(t); own |= !League.Listed(t); }
                if (further.Count == 0 || A.Look) return; if (!own) { A.Later(page.Again); return; }
                A.Saves.Ask("ghosts.py", new[] { "courses" }, delegate (Answer a)
                {
                    if (a.Ok) foreach (var k in a.R) { long n; var x = k.Value as Dictionary<string, object>; if (x == null || !long.TryParse(k.Key, NumberStyles.None, CultureInfo.InvariantCulture, out n)) continue; string s = ModTools.Str(x, "name"); if (s != "") League.Own["c" + (n & 0xffffffffL)] = ModTools.True(x, "reverse") ? string.Format(T.Get("lg.reverse"), s) : s; }
                    page.Again();
                });
            });
        }

        public bool Empty = true;        // filled while the service hadn't answered yet
        public void Fill()
        {
            shown = 50; Empty = Week == null;
            if (Week == null) { Side.List.Children.Add(new Nothing(G.Lost ? T.Get("lg.offline") : "...", G.Lost ? new Btn(T.Get("lg.again"), Look2.Plain, delegate { G.Ask(true); }) : null) { Margin = new Thickness(0, 110, 0, 0) }); return; }
            if (all) Further(); else Side.List.Children.Add(Event());
            string path = Path1(0); var place = new StackPanel(); Side.List.Children.Add(place);
            G.Look(path, delegate (int st, Dictionary<string, object> d)
            {
                if (Side.List == null || !Side.List.Children.Contains(place)) return;
                if (st != 200) { place.Children.Add(new Nothing(League.Why(st, d), null) { Margin = new Thickness(0, 70, 0, 0) }); return; }
                bool cars = all && car == "" && !had.ContainsKey(track) && ModTools.Rows(d, "cars").Count > 1; if (all && car == "") had[track] = d;
                Rows(place, d); S.Settle(); if (cars && !A.Look) A.Later(page.Again);                       // the list of cars above comes with the first answer
            });
        }
        FrameworkElement Event()
        {
            string t = ModTools.Str(Week, "track"), c = ModTools.Str(Week, "car"); var mine = A.Cars.Of(c); int days = (int)Math.Max(0, (League.Long(Week, "to") - G.Now) / 86400000);
            var d = new DockPanel { Height = 150, Margin = new Thickness(0, 0, 0, 8) }; var pic = RaceLook.Scene(A.P, t, mine, 267, 150); DockPanel.SetDock(pic, Dock.Left); d.Children.Add(pic);
            var p = new StackPanel { Margin = new Thickness(26, 0, 0, 0), VerticalAlignment = VerticalAlignment.Center }; d.Children.Add(p);
            p.Children.Add(Ui.Big(League.Track(t), 30, Ui.Text)); var n = Ui.Label(mine != null ? mine.Full : c, 16, Ui.Text); n.Margin = new Thickness(0, 6, 0, 0); p.Children.Add(n);
            var u = Ui.Label(PageMods.Under("Time Trial", string.Format(T.Get("lg.until"), G.Local(League.Long(Week, "to") - 60000).ToString("g", CultureInfo.CurrentCulture))), 14, Ui.Dim); u.Margin = new Thickness(0, 7, 0, 0); p.Children.Add(u);
            return d;
        }
        void Rows(StackPanel into, Dictionary<string, object> d)
        {
            var l = ModTools.Rows(d, "laps"); string me = ModTools.Str(Js.Sub(G.Me, "me"), "id"); var own = Js.Sub(d, "mine");
            if (l.Count == 0) { into.Children.Add(new Nothing(T.Get("lg.l.none"), null) { Margin = new Thickness(0, 70, 0, 0) }); return; }
            bool cars = all && car == ""; var w = cars ? new double[] { 46, 0, 0, 96, 82, 122 } : new double[] { 46, 0, 96, 82, 132 }; long first = League.Long(l[0], "ms"); bool both = l.Exists(delegate (Dictionary<string, object> x) { return ModTools.Str(x, "ver") != ModTools.Str(l[0], "ver"); });
            into.Children.Add(cars ? TRow.Heads(w, true, "", "<" + T.Get("lg.drivers"), "<" + T.Get("lg.l.car"), T.Get("lg.r.time"), "", "") : TRow.Heads(w, true, "", "<" + T.Get("lg.drivers"), T.Get("lg.r.time"), "", ""));
            Action<Dictionary<string, object>> add = delegate (Dictionary<string, object> x)
            {
                string id = ModTools.Str(x, "id"), who = ModTools.Str(x, "who"), name = ModTools.Str(x, "name"); bool mine = who == me && me != "", ghost = Js.Int(x, "ghost", 0) == 1; long ms = League.Long(x, "ms");
                var time = Lg.N(Js.Lap((int)ms), false); var gap = Lg.N(ms > first ? Lg.Gap(ms - first) : "", true); var date = Lg.N(Js.Int(x, "review", 0) == 1 || Js.Int(x, "held", 0) == 1 ? T.Get("lg.l.review") : PageMods.Under(both && ModTools.Str(x, "ver") != "" ? ModTools.Str(x, "ver") + ".xx" : "", League.Long(x, "at") > 0 ? G.Local(League.Long(x, "at")).ToString("d", CultureInfo.CurrentCulture) : ""), true); date.FontSize = 12.5;
                var row = cars ? new TRow(name, w, mine, true, Lg.Place(Js.Int(x, "place", 0)), Lg.Who(name, mine), Lg.L(Car(Js.Int(x, "code", 0)), false), time, gap, date) : new TRow(name, w, mine, true, Lg.Place(Js.Int(x, "place", 0)), Lg.Who(name, mine), time, gap, date);
                row.With(delegate
                {
                    var m = new List<Entry>(); if (ghost) m.Add(new Entry(T.Get("lg.l.race"), delegate { Race(id, name); })); if (mine && l.Count > 1) m.Add(new Entry(T.Get("lg.l.around"), delegate { Around(d); }));
                    if (mine) m.Add(new Entry(T.Get("b.remove"), delegate { S.Ask(T.Get("lg.l.away"), null, T.Get("b.remove"), T.Get("b.cancel"), delegate { G.Do("/api/lap/remove", new Dictionary<string, object> { { "id", id } }, delegate { page.Again(); }); }, null); }));
                    else if (me != "") m.Add(LeagueSheets.Name(S, who, name)); return m;
                });
                into.Children.Add(row);
            };
            foreach (var x in l) add(x);
            // One's own lap further down.
            if (own != null && Js.Int(own, "place", 0) > l.Count) { var m = new Dictionary<string, object>(own); m["who"] = me; m["name"] = ModTools.Str(Js.Sub(G.Me, "me"), "name"); m["ghost"] = 0; into.Children.Add(new Border { Height = 12 }); add(m); }
            int count = Js.Int(d, "all", 0); if (l.Count >= count || l.Count < 50 || shown >= count) return;
            Btn more = null; more = new Btn(T.Get("more"), Look2.Plain, delegate
            {
                G.Look(Path1(shown), delegate (int st, Dictionary<string, object> e) { if (st != 200) { A.Say(League.Why(st, e)); return; } into.Children.Remove(more); shown += 50; foreach (var x in ModTools.Rows(e, "laps")) add(x); if (shown < count) into.Children.Add(more); S.Settle(); });
            }) { HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 14, 0, 0) };
            into.Children.Add(more);
        }

        // Seven of a track at once: the ones around one's own place, or the last of the first page. For a race nobody else came to as well.
        public void Around(string t) { G.Look("/api/list?track=" + t + "&week=0&from=0", delegate (int st, Dictionary<string, object> d) { if (st == 200) Around(d); else A.Say(League.Why(st, d)); }); }
        void Around(Dictionary<string, object> d)
        {
            string me = ModTools.Str(Js.Sub(G.Me, "me"), "id"); var near = Js.Strings(Js.Sub(d, "mine"), "near"); var l = ModTools.Rows(d, "laps").FindAll(delegate (Dictionary<string, object> x) { return Js.Int(x, "ghost", 0) == 1 && ModTools.Str(x, "who") != me; });
            var some = l.FindAll(delegate (Dictionary<string, object> x) { return near.Contains(ModTools.Str(x, "id")); }); if (some.Count == 0) some = l.Count > 7 ? l.GetRange(l.Count - 7, 7) : l;
            if (some.Count == 0) { A.Say(T.Get("lg.l.none")); return; } int i = 0; came = 0; Action next = null; next = delegate { if (i >= some.Count) { if (came > 0) A.Say(T.Get("lg.l.added7")); return; } var x = some[i++]; Race(ModTools.Str(x, "id"), ModTools.Str(x, "name"), next); }; next();
        }
        // Into the ghosts that drive along (GhostRace.cs), under the name it has in the list. then: more are to come, whether this one came or not.
        int came;
        void Race(string id, string name, Action then = null)
        {
            G.Ghost(id, delegate (string f)
            {
                A.Saves.Ask("ghostrace.py", new[] { "add", "file", f, "--name=" + name }, delegate (Answer a)
                {
                    try { File.Delete(f); } catch { }
                    // The service hears about it when the file opened, or when the file itself is no good: never when something went wrong here.
                    if (G.Named && (a.Ok || ModTools.True(a.R, "bad"))) G.Post("/api/lap/check", new Dictionary<string, object> { { "id", id }, { "ok", a.Ok ? 1 : 0 } }, delegate { });
                    if (!a.Ok) { A.Say(SaveWork.Line(a)); if (then != null) then(); return; }
                    came++; foreach (var r in SettingsTable.Rows) if (r.Key == Key && !A.Rows.IsOn(r)) { A.S.Set(Key, "1"); A.Saved(Key); }
                    if (then != null) then(); else S.Say(T.Get(ModTools.True(a.R, "new") ? "lg.l.added" : "sv.f.again"));
                });
            }, then);
        }

        // The ghosts of the save that belong into the lists, the best of each track and car: sent one after the other.
        void Mine()
        {
            A.Saves.Ask("ghosts.py", new[] { "list" }, delegate (Answer a)
            {
                if (!a.Ok) { if (a.Why != "look") A.Say(SaveWork.Line(a)); return; }
                var best = new Dictionary<string, Dictionary<string, object>>(); var known = new Dictionary<int, string>(); foreach (var c in A.Cars.List()) if (c.Code > 0) known[c.Code] = c.Label;
                foreach (var g in ModTools.Rows(a.R, "ghosts"))
                {
                    string t = ModTools.Str(g, "course_label"), its; int ms = Js.Int(g, "time_ms", 0); if (t == "" || t.StartsWith("template", StringComparison.Ordinal) || ms <= 0 || ModTools.True(g, "changed") || !ModTools.True(g, "file_exists") || !known.TryGetValue(Js.Int(g, "car_code", 0), out its)) continue;
                    if (ModTools.True(g, "reverse") && !t.StartsWith("r_", StringComparison.Ordinal)) t = "r_" + t;
                    string its1 = League.List(t, League.Long(g, "course_code") & 0xffffffffL); if (its1 != t && ModTools.Str(g, "course") != "") League.Own[its1] = ModTools.Str(g, "course"); t = its1;
                    g["t"] = t; g["c"] = its; Dictionary<string, object> was; if (!best.TryGetValue(t + " " + its, out was) || ms < Js.Int(was, "time_ms", 0)) best[t + " " + its] = g;
                }
                var l = new List<Dictionary<string, object>>(best.Values); if (l.Count == 0) { A.Say(T.Get(known.Count == 0 ? "lg.l.nocars" : "sv.h.none")); return; }
                Choose(l);
            });
        }
        // Ticked: what isn't there yet.
        void Choose(List<Dictionary<string, object>> l)
        {
            var on = new List<Dictionary<string, object>>(); foreach (var g in l) if (!Sent(g)) on.Add(g); var p = new RowList(); Btn go = null; Layer sheet = null;
            Action count = delegate { go.Words = string.Format(T.Get("lg.l.send"), on.Count); go.Active = on.Count > 0; };
            go = new Btn("", Look2.Main, delegate { S.Close(sheet); Send(on, 0, 0, 0, 0); }) { HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 16, 12, 0) }; count();
            foreach (var g in l)
            {
                var one = g; var sw = new Switch(on.Contains(g)); sw.Changed += delegate (bool b) { if (b) on.Add(one); else on.Remove(one); count(); };
                p.Add(League.Track(ModTools.Str(g, "t")), PageMods.Under(Car(Js.Int(g, "car_code", 0)), Js.Lap(Js.Int(g, "time_ms", 0))), sw);
            }
            var d = new DockPanel(); DockPanel.SetDock(go, Dock.Bottom); d.Children.Add(go); d.Children.Add(new Scroll(p)); sheet = S.Sheet2(T.Get("lg.l.mine"), d, 720, 560, null);
        }
        string List1 { get { return Path.Combine(A.P.Gt5, "league", "laps.txt"); } }
        static string Of(Dictionary<string, object> g) { return ModTools.Str(g, "t") + " " + ModTools.Str(g, "c") + " " + Js.Int(g, "time_ms", 0); }
        bool Sent(Dictionary<string, object> g) { try { return File.Exists(List1) && Array.IndexOf(File.ReadAllLines(List1), Of(g)) >= 0; } catch { return false; } }
        // good: in the lists now; named: with another name in them, so they stay here; left: not sent, or not taken.
        void Send(List<Dictionary<string, object>> l, int i, int good, int named, int left)
        {
            if (i >= l.Count)
            {
                sending = ""; string s = string.Format(T.Get("lg.l.sent"), good); if (named > 0) s += " " + (A.Party.Hidden ? T.Get("lg.l.named") : string.Format(T.Get("lg.l.other"), named)); if (left > 0) s += " " + string.Format(T.Get("lg.l.left"), left);
                A.Say(s); G.Ask(true); page.Again(); return;
            }
            sending = (i + 1) + " / " + l.Count; page.Again(); var g = l[i]; string f = Path.Combine(A.P.Gt5, "league", "send.gt5ghost"); try { File.Delete(f); } catch { }       // (of a run that broke off: another lap)
            // A hidden player's lap goes out without the name in it.
            A.Saves.Ask("ghosts.py", new[] { "export", ModTools.Str(g, "slot"), f, "--check", "--name=" + (A.Party.Hidden ? "" : A.S.Get("PS3_USER_NAME").Trim()) }, delegate (Answer a)
            {
                if (!a.Ok || !File.Exists(f)) { bool other = (a.Text ?? "").Contains("carries the driver's name"); Send(l, i + 1, good, named + (other ? 1 : 0), left + (other ? 0 : 1)); return; }
                G.Lap(f, delegate (int st, Dictionary<string, object> d)
                {
                    try { File.Delete(f); } catch { }
                    if (st == 0 || st == 429) { sending = ""; page.Again(); A.Say(League.Why(st, d)); return; }
                    if (st == 200 || st == 409) try { File.AppendAllText(List1, Of(g) + "\r\n"); } catch { }
                    Send(l, i + 1, good + (st == 200 && ModTools.True(d, "kept") ? 1 : 0), named, left + (st == 200 ? 0 : 1));
                });
            });
        }
    }
}
