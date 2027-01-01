// Updates: every version with what it brought, the newer one with its button, test builds and the way back. The notes are the releases' own
// from GitHub (Updates.cs asks for them anyway), read here as plain text.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Documents;

namespace Gt5Launcher
{
    // A version on GitHub.
    class Release
    {
        public string Tag = "", Title = "", Notes = ""; public DateTime When; public bool Test;
        // Its name without the number in front: "v1.6.4: Clear windscreens" and "Test build 68 (23 Dec): a rare freeze" both say the rest.
        public static string Short(string name, string tag)
        {
            int at = (name ?? "").IndexOf(':');
            string s = at > 0 && at < 34 && (name.StartsWith(tag, StringComparison.OrdinalIgnoreCase) || Regex.IsMatch(name, @"^(v\d|test build)", RegexOptions.IgnoreCase)) ? name.Substring(at + 1) : name ?? "";
            s = s.Trim(); if (s == "" || s.Equals(tag, StringComparison.OrdinalIgnoreCase)) return "";
            return char.ToUpper(s[0], CultureInfo.InvariantCulture) + s.Substring(1);
        }
    }

    static class UpdatesSheet
    {
        // After an update the version above PLAY says once that there is something to read. .gt5\notes-read.txt has the version it was said of.
        static string told;
        static string File1(Hub A) { return Path.Combine(A.P.Root, ".gt5", "notes-read.txt"); }
        public static Release Unread(Hub A)
        {
            if (A.Look && !Pretend || string.IsNullOrEmpty(A.P.Root)) return null; string inst = A.P.InstalledVersion();
            var r = A.Up.Releases.Find(delegate (Release x) { return x.Tag.Equals(inst, StringComparison.OrdinalIgnoreCase); }); if (r == null || r.Notes == "") return null;
            if (Pretend) return r;
            try
            {
                if (told == null) told = File.Exists(File1(A)) ? File.ReadAllText(File1(A)).Trim() : "";
                // Nothing said yet: a new install has nothing to compare with, one that was updated has.
                if (told == "" && !File.Exists(Path.Combine(A.P.Logs, "update.log"))) Seen(A, inst);
            }
            catch { return null; }
            return told == inst ? null : r;
        }
        static void Seen(Hub A, string v) { told = v; try { Directory.CreateDirectory(Path.GetDirectoryName(File1(A))); File.WriteAllText(File1(A), v); } catch { } }
        public static bool Pretend;            // pictures
        // The version above PLAY was pressed.
        public static void Press(Hub A) { var r = Unread(A); if (r == null) { Open(A); return; } if (!Pretend) Seen(A, r.Tag); Read(A, r); A.Shell.RefreshAll(); }

        public static void Open(Hub A)
        {
            var s = A.Shell; Layer l = null; string last = null, lastTop = null;
            var d = new DockPanel(); var top = new RowList(); DockPanel.SetDock(top, Dock.Top); d.Children.Add(top);
            var list = new RowList(); var all = new Scroll(list); d.Children.Add(all);
            Action<string> go = delegate (string extra) { s.Close(l); s.Go("play"); A.Up.Run(extra); };     // the Play page shows how far it is
            Action draw = delegate
            {
                string extra, to = A.Up.Offer(out extra), inst = A.P.InstalledVersion(), before = A.Up.Before();
                if (A.Up.Busy || A.Busy || Updater.Pending(A.P) || A.Game.State != GameState.Idle) to = before = "";
                // Built again only when it is another: the row marked by the keys stays marked.
                if (before != lastTop)
                {
                    lastTop = before; top.Children.Clear();
                    var tests = new Switch(A.TestBuilds); tests.Changed += delegate (bool on) { A.TestBuilds = on; }; top.Add(T.Get("h.tests"), null, tests);
                    if (before != "")
                        top.Add(string.Format(T.Get("h.back"), Updater.Say(before)), null, new Goes(delegate
                        {
                            s.Ask(string.Format(T.Get("h.back"), Updater.Say(before)), null, T.Get("b.ok"), T.Get("b.cancel"), delegate { go("-Back"); }, null);
                        }));
                }
                // The versions again only when they are others: the list stays where it was scrolled to.
                bool none = A.Up.Releases.Count == 0; string are = to + "|" + extra + "|" + inst + (none ? "|" + (A.Up.Error != "") : ""); foreach (var r in A.Up.Releases) if (Shown(A, r, inst)) are += "|" + r.Tag;
                if (are == last) return;
                last = are; list.Children.Clear();
                if (none && A.Up.Error != "") list.Children.Add(Words(T.Get("up.net"), 14, Ui.Dim, new Thickness(0, 12, 0, 0), false));
                foreach (var r in A.Up.Releases)
                {
                    if (!Shown(A, r, inst)) continue; var one = r;
                    bool here = r.Tag.Equals(inst, StringComparison.OrdinalIgnoreCase);
                    var read = new Goes(delegate { Read(A, one); }, here ? T.Get("m.here") : Day(r.When)); string x = extra;
                    var row = list.Add(Updater.Say(r.Tag), r.Title, to != "" && r.Tag.Equals(to, StringComparison.OrdinalIgnoreCase) ? new WithBtn(read, new Btn(T.Get("b.update"), Look2.Main, delegate { go(x); })) : (Value)read);
                    if (row.Under != null) { row.Under.TextWrapping = TextWrapping.Wrap; row.Under.TextTrimming = TextTrimming.None; row.Under.Margin = new Thickness(0, 3, 0, 9); row.Name1.Margin = new Thickness(0, 9, 0, 0); }
                }
            };
            Action again = delegate { if (l != null) draw(); };
            l = s.Sheet2(T.Get("h.updates"), d, 760, 600, delegate { A.Up.Changed -= again; l = null; });
            draw(); A.Up.Changed += again; A.Up.Check();
            var stops = new List<Stop>(); Ui.Stops(d, stops); if (stops.Count > 0) s.Put(stops[0], s.ByKeys);
        }
        // Test builds only for those who want them, and the one that is installed.
        static bool Shown(Hub A, Release r, string inst) { return !r.Test || A.TestBuilds || r.Tag.Equals(inst, StringComparison.OrdinalIgnoreCase); }
        static string Day(DateTime t) { return t == DateTime.MinValue ? "" : t.ToLocalTime().ToString("d", CultureInfo.CurrentCulture); }

        static void Read(Hub A, Release r)
        {
            var p = new StackPanel { Margin = new Thickness(0, 0, 14, 0) };
            if (r.Title != "") p.Children.Add(Words(r.Title, 17, Ui.Text, new Thickness(0, 0, 0, 12), true));
            foreach (var n in Notes(r.Notes))
            {
                if (n.Level < 0) { p.Children.Add(Words(n.Text, 15, Ui.Text, new Thickness(0, 14, 0, 4), true)); continue; }
                var t = Words(n.Text, 14, Ui.Text, new Thickness(n.Dot ? 16 + n.Level * 18 : 0, 3, 0, 5), false);
                if (!n.Dot) { p.Children.Add(t); continue; }
                var g = new Grid(); g.Children.Add(new TextBlock { Text = "\u2022", FontSize = 14, Foreground = Ui.Dim, Margin = new Thickness(n.Level * 18 + 2, 3, 0, 0) }); g.Children.Add(t); p.Children.Add(g);
            }
            A.Shell.Sheet2(Updater.Say(r.Tag), new Scroll(p), 760, 600, null);
        }
        static TextBlock Words(string s, double size, System.Windows.Media.Brush ink, Thickness m, bool head)
        {
            var t = new TextBlock { FontSize = size, Foreground = ink, Margin = m, TextWrapping = TextWrapping.Wrap, LineHeight = size * 1.5 };
            if (head) { t.FontWeight = FontWeights.SemiBold; t.Text = s.Replace("**", ""); return t; }
            string[] parts = Regex.Split(s, @"\*\*"); for (int i = 0; i < parts.Length; i++) if (parts[i] != "") t.Inlines.Add(new Run(parts[i]) { FontWeight = i % 2 == 1 && i < parts.Length - 1 ? FontWeights.SemiBold : FontWeights.Normal });
            return t;
        }

        public class Note { public string Text = ""; public int Level; public bool Dot; }      // Level -1: a heading
        // The notes without what only GitHub's page needs: the day and "What's new" over them, how to update below the line, links, pictures, signs.
        public static List<Note> Notes(string md)
        {
            var r = new List<Note>();
            foreach (string raw in (md ?? "").Replace("\r", "").Split('\n'))
            {
                string s = raw.TrimEnd(); if (Regex.IsMatch(s, @"^\s*(---+|\*\*\*+)$")) break;
                if (s.Trim() == "" || s.TrimStart().StartsWith("<", StringComparison.Ordinal) || s.TrimStart().StartsWith("![", StringComparison.Ordinal)) continue;
                var m = Regex.Match(s, @"^(\s*)[-*]\s+(.*)$"); var n = new Note();
                if (m.Success) { n.Dot = true; n.Level = Math.Min(3, m.Groups[1].Value.Replace("\t", "  ").Length / 2); s = m.Groups[2].Value; }
                else if (s.StartsWith("#", StringComparison.Ordinal))
                {
                    s = s.TrimStart('#', ' '); n.Level = -1;
                    if (Regex.IsMatch(s, @"^(what's new|\d{1,2} \w+ \d{4})$", RegexOptions.IgnoreCase)) continue;
                }
                s = Regex.Replace(s, @"!\[[^\]]*\]\([^)]*\)", ""); s = Regex.Replace(s, @"\[([^\]]+)\]\([^)]*\)", "$1");
                s = Regex.Replace(s, @"(?<!\*)\*(?!\*)([^*]+)\*(?!\*)", "$1").Replace("`", "");
                s = Regex.Replace(s, @"[\uD800-\uDFFF\u2600-\u27BF\uFE0F\u200D]", "").Trim();
                if (s == "") continue;
                // A line that is bold from end to end heads what follows.
                if (!n.Dot && n.Level == 0 && Regex.IsMatch(s, @"^\*\*[^*]+\*\*:?$")) n.Level = -1;
                n.Text = s; r.Add(n);
            }
            return r;
        }
    }
}
