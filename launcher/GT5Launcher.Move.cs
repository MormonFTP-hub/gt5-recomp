// GT5 Launcher: the whole install moved to another folder or drive (Help > Move the install...), with
// scripts\move_install.py. Built with GT5Launcher.cs into one exe (build-launcher.ps1 compiles every GT5Launcher*.cs of
// this folder). C# 5 only.
//
// Two steps, each decided by the player. First everything is copied and every copy compared with its original; the old
// folder stays as it is. Then, in the launcher of the new place, it asks whether the old folder may go. Until then the
// player can go back to it by starting the launcher there.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Windows.Forms;

namespace Gt5Launcher
{
    // What .gt5\moved_from.json and the old folder's .gt5\moved_to.txt say (written by move_install.py).
    static class MovedInstall
    {
        public static string Tool(Paths p) { return Path.Combine(p.Gt5, "scripts", "move_install.py"); }
        public static string Runner(Paths p) { return Path.Combine(p.Gt5, "scripts", "move_install.ps1"); }
        static string From(string root) { return Path.Combine(root, ".gt5", "moved_from.json"); }
        static string Asked(string root) { return Path.Combine(root, ".gt5", "moved_asked.txt"); }

        // The folder this install was moved from while it is still there and says it was moved here; else null.
        public static string Old(string root)
        {
            try
            {
                if (!File.Exists(From(root))) return null;
                // The first few letters are enough ("old" is written first): the list of files after it is long.
                string head;
                using (var r = new StreamReader(From(root), Encoding.UTF8)) { var b = new char[4096]; head = new string(b, 0, r.ReadBlock(b, 0, b.Length)); }
                var m = System.Text.RegularExpressions.Regex.Match(head, "^\\{\"old\": \"((?:[^\"\\\\]|\\\\.)*)\"");
                if (!m.Success) return null;
                string old = System.Text.RegularExpressions.Regex.Unescape(m.Groups[1].Value);
                string to = Path.Combine(old, ".gt5", "moved_to.txt");
                if (!Directory.Exists(Path.Combine(old, "GT5")) || !File.Exists(to)) return null;
                return Same(File.ReadAllText(to, Encoding.UTF8).Trim(), root) && !Same(old, root) ? old : null;
            }
            catch { return null; }
        }
        public static bool Same(string a, string b)
        {
            return string.Equals(Path.GetFullPath(a).TrimEnd('\\'), Path.GetFullPath(b).TrimEnd('\\'), StringComparison.OrdinalIgnoreCase);
        }

        // Asked by itself once; after that it is on the Help page.
        public static bool AskNow(string root) { return Old(root) != null && !File.Exists(Asked(root)); }
        public static void WasAsked(string root) { try { File.WriteAllText(Asked(root), "1"); } catch { } }

        // A chosen folder that holds something (a drive, a games folder): the install gets a folder of its own in it.
        public static string Target(string chosen)
        {
            try
            {
                if (Directory.Exists(chosen) && Directory.GetFileSystemEntries(chosen).Length > 0) return Path.Combine(chosen, "GT5-PC");
                if (Path.GetPathRoot(chosen) == chosen) return Path.Combine(chosen, "GT5-PC");
            }
            catch { }
            return chosen;
        }

        static readonly string[] Known = { "inside", "notempty", "letters", "long", "network", "fat", "nodrive", "unfinished", "space", "differs", "changed", "newer", "gone", "open", "left" };
        // The text key for a reason the script gave.
        public static string Why(string why)
        {
            if (why == "space") return "fail.space";
            if (why == "nopython") return "fail.update";
            if (why == "notmoved") return "move.f.gone";
            return Array.IndexOf(Known, why) >= 0 ? "move.f." + why : "fail.other";
        }
        public static string FromLine(string line) { return line.StartsWith("move: ") ? Why(line.Substring(6).Trim()) : null; }
    }

    partial class LauncherForm
    {
        static string Gb(string bytes)
        {
            long n;
            return long.TryParse(bytes, out n) ? Math.Max(1, (long)Math.Round(n / 1e9)).ToString() : "?";
        }

        bool MoveCan()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return false; }
            if (GameRunning() || running) { strip.Note("move.title", "fail.game"); return false; }
            if (!File.Exists(MovedInstall.Runner(P)) || !ModTools.Ready(P, MovedInstall.Tool(P))) { strip.Note("move.title", "fail.update"); return false; }
            return !VersionUnfinished("cut");
        }

        void OpenMove()
        {
            if (!MoveCan()) return;
            string to;
            using (var dlg = new FolderBrowserDialog { Description = T.Get("move.pick"), ShowNewFolderButton = true })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK) return;
                to = MovedInstall.Target(dlg.SelectedPath);
            }
            status.Text = T.Get("sp.working");
            ModTools.Run(this, P, new List<string> { MovedInstall.Tool(P), "--json", "check", to }, delegate (int code, string o, string e)
            {
                status.Text = "";
                var r = ModTools.Json(o);
                if (r == null) { strip.Note("move.title", "fail.other"); return; }
                if (!ModTools.True(r, "ok")) { strip.Note("move.title", MovedInstall.Why(ModTools.Str(r, "why"))); return; }
                string there = ModTools.Str(r, "to");
                strip.Ask(string.Format(T.Get("move.ask"), there), string.Format(T.Get("move.ask.text"), Gb(ModTools.Str(r, "need"))), "move.yes", "ask.notnow",
                          delegate { RunMove(there); }, null);
            });
        }

        void RunMove(string to)
        {
            if (!MoveCan()) return;
            var j = new HelperJob { TitleKey = "move.title", StartKey = "st.prepare", Script = MovedInstall.Runner(P), Log = "move", DoneKey = "move.copied", AutoHide = false };
            j.Args.Add("-What"); j.Args.Add("copy"); j.Args.Add("-To"); j.Args.Add(to);
            j.Explain = delegate (string l, bool worked) { return worked ? null : MovedInstall.FromLine(l); };
            j.Ended = delegate (bool ok)
            {
                if (!ok)
                {
                    // Cancel ends the script where it is: what it had copied goes (only a folder that says it is that).
                    if (Directory.Exists(to + ".moving"))
                        ModTools.Run(this, P, new List<string> { MovedInstall.Tool(P), "--json", "clean", to }, delegate { });
                    return;
                }
                strip.Ask(string.Format(T.Get("move.there"), to), "move.there.text", "move.open", "ask.notnow", delegate { OpenMoved(to); }, null);
            };
            StartJob(j);
        }

        void OpenMoved(string to)
        {
            try { Process.Start(new ProcessStartInfo(Path.Combine(to, "GT5Launcher.exe")) { WorkingDirectory = to, UseShellExecute = true }); }
            catch { strip.Note("move.title", "fail.start"); return; }
            BeginInvoke((MethodInvoker)delegate { Close(); });
        }

        // In the new place: the old folder, once by itself at the start and from then on from the Help page.
        void AskOldFolder(bool atStart)
        {
            string old = MovedInstall.Old(P.Root);
            if (old == null || strip.Busy) return;
            if (atStart && !MovedInstall.AskNow(P.Root)) return;
            if (!atStart && !MoveCan()) return;
            MovedInstall.WasAsked(P.Root);
            strip.Ask("move.old.ask", string.Format(T.Get("move.old.text"), old), "move.old.yes", "ask.keep", DeleteOldFolder, null);
        }

        void DeleteOldFolder()
        {
            if (!MoveCan()) return;
            var j = new HelperJob { TitleKey = "move.old.title", StartKey = "st.prepare", Script = MovedInstall.Runner(P), Log = "move_old", DoneKey = "move.old.done", AutoHide = false };
            j.Args.Add("-What"); j.Args.Add("delete-old");
            j.Explain = delegate (string l, bool worked) { return MovedInstall.FromLine(l); };
            StartJob(j);
        }
    }
}
