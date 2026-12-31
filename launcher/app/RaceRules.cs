// Race rules: what happens in a race and when. Each set is a mod with a rules.txt (docs/RACE-RULES.md, src/gt5_rules.h reads it) and is
// switched like every mod. The player's own are written in the PC's text editor; the game takes a saved file at once, also in a race.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;

namespace Gt5Launcher
{
    static class RaceRules
    {
        // The ones that come with the port, the most wanted first.
        static readonly string[] Come = { "rules-speed", "rules-knockout", "rules-slipstream", "rules-lap", "rules-ballast", "rules-road", "rules-strict", "rules-surprise" };
        const string First =
            "# Race rules. The game takes this file as soon as it is saved, also in a race; a mistake is shown there with its line.\r\n" +
            "# Everything a rule can use: " + Hub.Web + "/blob/main/docs/RACE-RULES.md\r\n\r\n" +
            "let hits = 0\r\n\r\nshow \"Hits\" hits\r\n\r\nwhen touched\r\n  hits = hits + 1\r\n  power 60% for 3 s\r\n  say \"Careful\" for 2 s\r\n";

        public static bool Is(string dir) { return File.Exists(Path.Combine(dir, "rules.txt")); }
        public static bool Comes(ModInfo m) { return Array.IndexOf(Come, m.Folder.ToLowerInvariant()) >= 0; }
        // The words as texts.txt beside it has them in the player's language; else as they are.
        public static string Said(string dir, string words)
        {
            try
            {
                string f = Path.Combine(dir, "texts.txt"); int at = Array.IndexOf(T.Codes, T.Lang); if (at < 1 || words == "" || !File.Exists(f) || new FileInfo(f).Length > 1 << 18) return words;
                foreach (string l in File.ReadAllLines(f, Encoding.UTF8)) { string[] w = l.Split('|'); if (w.Length > at && w[0].Trim() == words && w[at].Trim() != "") return w[at].Trim(); }
            }
            catch { }
            return words;
        }

        public static void Show(Shell s, Action<string> shot) { Open(s); shot("rules"); s.CloseAll(); }
        public static void Open(Shell s)
        {
            var A = s.A; var p = new RowList(); Action fill = null;
            fill = delegate
            {
                int mark = Kept.Of(s, p); p.Children.Clear(); var all = A.Mods.List().FindAll(delegate (ModInfo m) { return Is(m.Dir); });
                foreach (var m in all) if (!Comes(m)) One(s, p, m, fill);
                foreach (string n in Come) { var m = all.Find(delegate (ModInfo x) { return x.Folder.Equals(n, StringComparison.OrdinalIgnoreCase); }); if (m != null) One(s, p, m, fill); }
                s.Settle(); Kept.Back(s, p, mark);
            };
            var name = new Field("", T.Get("rr.name"), 60);
            var make = new Btn(T.Get("b.new"), Look2.Plain, delegate { string n = name.Box.Text.Trim(); if (n == "") { name.Box.Focus(); return; } if (New(A, n, First)) name.Box.Text = ""; fill(); }) { Height = 38, Margin = new Thickness(12, 0, 0, 0) };
            var add = new Btn(T.Get("m.add"), Look2.Plain, delegate { if (A.Look) return; string f = Files2.One("Zip|*.zip"); if (f != null) A.Mods.Add(f, fill); }) { Height = 38, Margin = new Thickness(8, 0, 12, 0) };
            var top = new DockPanel { Margin = new Thickness(12, 0, 0, 14) }; DockPanel.SetDock(add, Dock.Right); DockPanel.SetDock(make, Dock.Right); top.Children.Add(add); top.Children.Add(make); top.Children.Add(name);
            var d = new DockPanel(); DockPanel.SetDock(top, Dock.Top); d.Children.Add(top); d.Children.Add(new Scroll(p));
            fill(); s.Sheet2(T.Get("g.rules"), d, 860, 640, null); s.PutFirst(p);
        }
        static void One(Shell s, RowList p, ModInfo m, Action again)
        {
            var A = s.A; var on = new Switch(A.Mods.IsOn(m)); on.Changed += delegate (bool v) { A.Mods.Set(m, v); }; bool ours = Comes(m); string file = Path.Combine(m.Dir, "rules.txt");
            p.Add(m.Name, Said(m.Dir, m.Description), new WithMenu(on, delegate
            {
                var e = new List<Entry>(); if (!ours) e.Add(new Entry(T.Get("b.edit"), delegate { Write(A, file); }));
                e.Add(new Entry(T.Get("b.copy"), delegate { try { New(A, string.Format(T.Get("rr.copy"), m.Name), File.ReadAllText(file), m.Dir); } catch (Exception x) { A.Say(x.Message); } again(); }));
                if (ours) return e; if (Mods.CanShare(m)) e.Add(new Entry(T.Get("b.share"), delegate { A.Mods.Share(m); })); e.Add(new Entry(T.Get("b.folder"), delegate { A.OpenFolder(m.Dir); }));
                e.Add(new Entry(T.Get("b.remove"), delegate { s.Ask(string.Format(T.Get("sure.remove"), m.Name), null, T.Get("b.remove"), T.Get("b.cancel"), delegate { string why = A.Mods.Remove(m); if (why != null) A.Say(why); again(); }, null); })); return e;
            })).Id = m.Folder;
        }
        static void Write(Hub A, string file) { if (!Outside.Open(file)) A.Say(T.Get("e.start")); }
        // A mod of the player's own, open in the editor. Four letters at the end: two players' never have the same name.
        static bool New(Hub A, string title, string rules, string from = null)
        {
            if (A.Look) return false; string part = Regex.Replace(title.ToLowerInvariant(), "[^a-z0-9]+", "-").Trim('-'); if (part.Length > 24) part = part.Substring(0, 24).Trim('-');
            string id = "rules-" + (part == "" ? "" : part + "-") + Guid.NewGuid().ToString("N").Substring(0, 4), dir = Path.Combine(A.P.Mods, id), file = Path.Combine(dir, "rules.txt");
            try
            {
                Directory.CreateDirectory(dir); File.WriteAllText(file, rules, new UTF8Encoding(false));
                string words = from == null ? "" : Path.Combine(from, "texts.txt"); if (words != "" && File.Exists(words)) File.Copy(words, Path.Combine(dir, "texts.txt"));
                var d = new Dictionary<string, object> { { "name", id }, { "title", title }, { "description", "" }, { "default", true } }; Settings.WriteWhole(Path.Combine(dir, "mod.json"), ModFile.Json(d, 0) + "\n");
            }
            catch (Exception e) { A.Say(e.Message); return false; }
            A.Mods.Touch(); Write(A, file); return true;
        }
    }
}
